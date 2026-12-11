# Distributed Systems Fundamentals — Decision Guide

**Phase 03 · Guide 01 | Enterprise Engineering Knowledge Base**

Baseline: C# 14 / .NET 10, ASP.NET Core, SQL Server 2022 (compatibility 160), Redis. Status: proposed architecture and unexecuted educational laboratories. This guide follows Phase 02's [enterprise backend capstone](backend-enterprise-reference-architecture-decision-guide.md), [transaction management](backend-application-transaction-management-decision-guide.md), [event sourcing](backend-domain-events-event-sourcing-decision-guide.md), [concurrency](backend-concurrency-asynchronous-programming-decision-guide.md) and [resilience](backend-performance-resilience-decision-guide.md). It is not a production banking implementation or a consensus library.

## 01 — Core principles and mental models

A distributed system consists of independently executing components that communicate over a network to provide a coherent service. A process boundary is a failure boundary, not merely a class boundary. Even a modular monolith using a separate SQL Server and Redis is distributed at its infrastructure boundaries. A single database authority does not imply a single physical machine.

| Property | Centralized execution | Distributed execution |
|---|---|---|
| Shared state | Local memory or one authority | Messages, replicated state, independent owners |
| Ordering | Local synchronization | Partial order, protocol-defined order |
| Failure | Often directly observable | Remote state may remain unknown |
| Atomicity | Local locks/transactions | Protocol or business workflow needed across owners |
| Scaling | Larger machine, local parallelism | Partitioning, replication, independent capacity |
| Debugging | Local stack and state | Traces, histories, durable receipts, clocks |
| Security | Local trust boundary | Authenticate peers and authorize each action |

### Safety, liveness and business correctness

Safety: nothing forbidden happens (no duplicate debit, no two conflicting committed values). Liveness: something desirable eventually happens under stated assumptions (a valid request eventually completes when a majority is reachable and the system stabilizes). Availability is not the same as durability, fault tolerance, latency, or disaster recovery. A service that returns quick errors may be responsive but is not available in the formal CAP sense for those operations. Define success, eligibility, time bound and consistency independently in an SLO.

A banking command must preserve its invariants even when its caller disappears. A timeout is evidence of missing timely response, not proof of remote failure. Exactly-once business effect is achieved within a defined authoritative boundary via stable identity and atomic deduplication; it does not imply exactly-once network delivery.

### The eight fallacies of distributed computing

| False assumption | Counterexample | Design response |
|---|---|---|
| Network reliable | Packet loss or partition | Deadlines, safe retry, durable recovery |
| Latency zero | Inter-region RTT | Batch, colocate, avoid chatty calls |
| Bandwidth infinite | Replication competes with traffic | Bound payloads, backpressure |
| Network secure | Untrusted peer or intercepted traffic | TLS, workload identity, authorization |
| Topology fixed | Failover, DNS changes | Discovery and reconnect |
| One administrator | Multiple organizations and providers | Contracts, ownership and escalation |
| Transport free | Egress, CPU, serialization | Cost and latency budgets |
| Network homogeneous | Mixed versions and protocols | Compatibility and explicit contracts |

### Failure taxonomy

Crash-stop: node stops permanently in model. Crash-recovery: node returns with durable state, possibly missing volatile state. Omission: send or receive omitted. Timing: work arrives outside deadline. Partition: some peers cannot communicate, potentially asymmetrically. Byzantine: arbitrary behavior, including contradictory responses; ordinary Raft and database failover protocols generally assume non-Byzantine participants. A slow process, GC pause, overloaded queue or broken link can appear identical to a failed peer from one observer.

```mermaid
sequenceDiagram
 participant C as Client
 participant A as API
 participant D as SQL authority
 C->>A: POST request K
 A->>D: Atomic transaction K
 D->>D: Commit receipt and postings
 D--xA: Response lost
 A--xC: Deadline expires
 C->>A: Retry same K and payload
 A->>D: Resolve K
 D-->>A: Original receipt
 A-->>C: Same committed result
```

## 02 — Architecture and internal mechanisms

### 2.1 Network communication

DNS resolves a name to endpoints; TCP supplies an ordered byte stream per connection, not application message boundaries, durable delivery, global ordering or an execution guarantee. TLS authenticates the configured peer and protects traffic; HTTP adds request semantics. HTTP/2 multiplexes streams but does not eliminate all transport or application contention. UDP has no inherent delivery or order guarantee; QUIC builds reliable streams over UDP. A successful socket write or broker acknowledgement is not proof of a financial commit. Define schema, message ID, tenant, correlation, causation, version, deadline, authentication and response semantics. Use bounded queues and payloads. Avoid assuming that retries on a new connection preserve the ordering of calls on the old connection.

```mermaid
flowchart LR
 C[Client] --> G[Gateway]
 G --> A[API replica A]
 G --> B[API replica B]
 A --> S[(SQL authority)]
 B --> S
 A -. derived reads .-> R[(Redis)]
 B -. derived reads .-> R
 S --> O[Durable outbox]
 O --> P[Projection worker]
 P --> Q[(Read model)]
```

### 2.2 Physical clocks

UTC wall time answers when an event was observed. Offset is difference relative to a reference; skew often means difference between clocks (terminology varies); drift is the rate at which offset changes. An oscillator at 20 ppm can accumulate 20 microseconds per second, 72 ms per hour, 1.728 s per day without correction. Two clocks drifting oppositely at 20 ppm can diverge by 3.456 s/day. NTP estimates offset and round-trip delay; asymmetric paths bias the estimate. With client send t1, server receive t2, server send t3, client receive t4:

- offset estimate = ((t2−t1)+(t3−t4))/2
- delay estimate = (t4−t1)−(t3−t2)

Example t1=1000, t2=1040, t3=1045, t4=1075 ms gives offset 5 ms, delay 70 ms. This is not a bound on true offset without additional assumptions. NTP may slew or step clock time; UTC is inappropriate for measuring local elapsed time. Use Stopwatch or TimeProvider.GetTimestamp/GetElapsedTime; timestamps from different hosts have no shared origin. UTC timestamps remain useful for audit, retention, business deadlines and reporting, with clock uncertainty, timezone and business calendar explicitly recorded. Never use client time as the authority for lease expiration or payment ordering.

### 2.3 Causality and happened-before

Define a → b if a precedes b in the same process, a sends a message received at b, or a → c and c → b. Concurrent events have neither relation. This is a strict partial order, not necessarily physical simultaneity. Local event ordering assumes one modeled process sequence (serialize concurrent local updates before assigning logical time).

```mermaid
sequenceDiagram
 participant A
 participant B
 participant C
 Note over A: a1: L=1 V=[1,0,0]
 Note over C: c1: L=1 V=[0,0,1]
 A->>B: a2: L=2 V=[2,0,0]
 Note over B: b1 receive: L=3 V=[2,1,0]
 B->>C: b2: L=4 V=[2,2,0]
 Note over C: c2 receive: L=5 V=[2,2,2]
```

Lamport algorithm: increment local counter before local/send event; receive sets max(local, received)+1. If a → b then L(a)<L(b), but converse is false. Tie-break `(counter,nodeId)` produces a total order consistent with causality, not a shared agreement on committed operations or a real-time ordering. A node cannot know all earlier messages have arrived just from this timestamp.

Vector clock: fixed membership of n components; increment own component on local/send event, merge componentwise maximum on receive then increment own. V(a)<V(b) iff every component ≤ and at least one strictly <. In the standard complete model, this characterizes causality. Incomparable vectors identify concurrency. a2=[2,0,0] and c1=[0,0,1] are concurrent despite different Lamport values. b1 precedes c2 because [2,1,0] is dominated by [2,2,2]. Equal vectors identify the same logical timestamp, not necessarily equal payloads in an invalid implementation. Metadata grows O(n); dynamic membership, process reincarnation, snapshots and garbage collection need protocol design. Hybrid logical clocks combine physical and logical information but do not independently establish linearizability.

### 2.4 CAP and PACELC

CAP (Gilbert and Lynch formalization): during a network partition, a replicated read/write object cannot simultaneously guarantee atomic consistency (linearizability) and availability (every request to a non-failing node eventually receives a response as specified). Partition tolerance is a failure assumption, not a feature to switch off in a real network. CAP consistency differs from ACID's invariant-preserving consistency. CAP is not a claim that only two properties can ever hold, nor a blanket label for an entire database product. Choose behavior per operation and topology.

```mermaid
flowchart TD
 P{Network partition?} -->|Yes| Q{Must preserve linearizable operation?}
 Q -->|Yes| C[Reject or defer on isolated side]
 Q -->|No| A[Accept weaker consistency with defined merge]
 P -->|No| E{Latency versus coordination cost?}
 E --> L[Local or asynchronous path]
 E --> S[Synchronous coordination]
```

Example: initial balance 1000; isolated A and B each approve debit 800 based on old state. Merging yields −600 if both effects applied. Last-write-wins conceals one obligation instead of solving it. A CP-like command policy stops writes without safe authority; an AP-like dashboard may show stale balances with observation timestamps. Escrow can allow independent spending from preallocated non-overlapping rights, e.g. A=600 B=400, but rights transfers require coordination and neither region can spend beyond its allocation. PACELC (Abadi) describes the additional tradeoff: if Partition, Availability versus Consistency; Else, Latency versus Consistency. It is a design lens, not an exhaustive formal classification of every operation.

### 2.5 Consistency models and session guarantees

| Model | Required property | Counterexample/implication |
|---|---|---|
| Linearizability | Each operation appears atomic between invocation and response, respecting real-time precedence | Completed write x=1 then later read x=0 is invalid |
| Sequential consistency | One legal total order respecting each process program order | Can order a later real-time read before another client's completed write |
| Causal consistency | Causally related writes observed in causal order | Reply cannot appear before referenced original in a causal session |
| Eventual consistency | With no new updates and successful propagation, replicas converge under defined resolution | No bound on staleness by itself |
| Bounded staleness | Explicit time or version bound under documented assumptions | Reject or route elsewhere if bound cannot be met |
| Read-your-writes | Session sees its own completed writes or newer | Route to authority or use version token |
| Monotonic reads | Session never goes backward in observed versions | Switching replica must preserve minimum version |
| Monotonic writes | Session writes applied in session order | Sequence and enforce dependencies |
| Writes-follow-reads | Write reflects causal dependencies of prior reads | Carry dependency/version context |

Linearizability is a property of concurrent object histories; serializability is equivalence to some serial transaction history. Strict serializability additionally respects real-time transaction precedence. SQL isolation names, snapshot reads, and replicas do not automatically establish system-wide linearizability. A single authoritative SQL writer with a carefully defined transactional interface can enforce local invariants; its read APIs and failover guarantees still need separate analysis. A snapshot can be consistent but stale. Eventual convergence is not sufficient for account debit authorization.

### 2.6 Replication, quorum and consensus

Leader-follower: leader orders changes, followers apply log; synchronous acknowledgement policy trades latency and availability for durability; asynchronous followers can lag or lose acknowledged writes on failover. Multi-leader: multiple writers require conflict prevention/resolution; leaderless: clients coordinate replicas and versions. Distinguish replica receipt, durable flush, apply and visibility. Replication is not backup (deletion replicates too). A shard partitions different data; a replica duplicates data.

For fixed membership N, write quorum W and read quorum R intersect when R+W>N. Two write quorums intersect if 2W>N. Example N=5 W=3 R=3: minimum overlap 1; tolerate two unavailable nodes for majority progress assuming reachable responsive peers. N=4 W=2 R=2 can be disjoint. N=3 W=2 R=2 intersection alone does not establish linearizability: stale coordinator, partial writes, concurrent writes, sloppy quorums, membership changes and read selection rules matter. Consensus requires a protocol, not merely counting acknowledgements. Read repair and anti-entropy help convergence, not necessarily atomic visibility.

```mermaid
flowchart LR
 subgraph M[Majority partition]
 A[Node A] --- B[Node B]
 B --- C[Node C]
 end
 subgraph m[Minority partition]
 D[Node D] --- E[Node E]
 end
 C -. disconnected .- D
```

Consensus: agreement (no conflicting decisions), validity (decision meets proposal rules), termination under assumptions. Raft divides time into terms; a candidate requests votes; majority elects leader, followers accept log entries subject to term and log matching; leader commits an entry from its current term after majority replication, allowing earlier entries to become committed; state machines apply committed entries in order. Election restriction protects committed history. Terms, votedFor and log require durable persistence. ReadIndex or equivalent verified leadership is needed for linearizable reads; an isolated former leader cannot assume authority. Membership changes require safe overlapping configuration protocols. Raft is crash-fault tolerant, not Byzantine fault tolerant. FLP establishes impossibility of guaranteed deterministic consensus termination in a fully asynchronous model with even one crash; practical protocols rely on eventual synchrony, randomized timing or other assumptions for progress, not on violating safety.

```mermaid
stateDiagram-v2
 [*] --> Follower
 Follower --> Candidate: election timeout
 Candidate --> Leader: majority votes
 Candidate --> Follower: higher term observed
 Leader --> Follower: higher term observed
 Candidate --> Candidate: new election term
```

### 2.7 Failure detection, coordination and split brain

Heartbeat timeout establishes suspicion, not knowledge. At 1-second heartbeat and three missed intervals detection is roughly 3 seconds plus scheduling/network variation. Short timeouts increase false suspicions; long timeouts delay recovery. Phi accrual detectors express suspicion based on observed arrival distribution; tune against tail latency. Separate failure detection from authority allocation. A lease is time-bounded permission under clock assumptions; a paused holder may resume after expiry. Fencing tokens are monotonically increasing authority epochs checked by every protected resource at effect time. A token counter lost on restore/failover can violate monotonicity: use durable authority and explicit recovery epochs. A Redis SET NX PX lease and compare-and-delete can reduce duplicate work, not protect a ledger independently. Redis WAIT improves acknowledgement coverage but does not turn asynchronous failover into strong consistency.

```mermaid
sequenceDiagram
 participant A as Paused worker
 participant B as New worker
 participant S as SQL resource
 A->>S: Acquire fence 41
 Note over A: Pause past expiry
 B->>S: Acquire fence 42
 B->>S: Apply using 42
 S-->>B: Accepted
 A->>S: Apply using 41
 S-->>A: Rejected
```

## 03 — Capability comparison matrices

| Mechanism | Safety scope | Availability tradeoff | Example |
|---|---|---|---|
| Local SQL transaction | One database authority | Unavailable if authority inaccessible | Internal transfer |
| Synchronous replication | Documented acknowledgement boundary | Slow or unavailable when required replicas absent | HA database |
| Async replication | Eventual propagation | Local writes can continue, failover loss possible | Reporting replica |
| Majority consensus | Agreed log under protocol assumptions | Minority cannot commit | Coordination metadata |
| Redis lease | Advisory ownership under configured assumptions | Expiry and failover can permit overlap | Cache refresh |
| Fencing | Protected resource checks epoch | Requires authoritative token source | Settlement worker |
| Outbox/inbox | Atomic local intent/effect | Delayed delivery | Payment notification |
| Saga | Business-defined eventual workflow | Pending/unknown intermediate states | External settlement |
| Escrow | Preallocated rights | Region exhausts local rights | Offline bounded spending |
| CRDT | Convergence for supported merge semantics | Concurrent updates accepted | Nonfinancial preference set |

| Requirement | Choose | Avoid |
|---|---|---|
| Measure elapsed duration | Stopwatch/TimeProvider | subtracting remote wall times |
| Causal annotation | Vector clock with stable membership | timestamp sorting as proof |
| Total committed order | Established consensus/transaction authority | Lamport tie-break alone |
| Read after command | Primary or minimum-version token | random stale replica |
| High read availability | Explicit stale derived view | cached authorization |
| Money movement | Single authoritative atomic boundary | last-write-wins balances |
| External unknown | Durable status and original reference | new payment on timeout |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Identify business operation] --> B{Can divergent results violate invariant?}
 B -->|Yes| C{Can invariant fit one authority?}
 C -->|Yes| D[Local ACID and stable receipt]
 C -->|No| E[Redesign ownership or escrow or durable Saga]
 B -->|No| F{Stale state acceptable?}
 F -->|Yes| G[Async read model with freshness contract]
 F -->|No| H[Route to verified authority or wait for version]
 D --> I[Partition: deny or defer if authority unavailable]
 E --> J[Explicit pending and unknown outcomes]
```

Selection procedure: write invariants and failure model first; define linearization or commit point; choose replication and acknowledgement semantics; state the behavior of each operation during partitions; establish identity, retention and replay contract; budget end-to-end deadlines; define RPO/RTO and verification evidence. Prefer proven coordination systems rather than building Raft or custom distributed locks for money. Use a design review for quorum changes, failover, restore and cross-region writes. Record tradeoffs in ADR, then test actual deployment topology.

## 05 — Practical implementation examples and laboratories

The labs are cumulative where stated. Run only in disposable local infrastructure. Synthetic SGD minor units; no real account data, external payment rails or production credentials. The API is intentionally unauthenticated and binds to loopback; tenant 1 is fixed. Never expose it to a public network. Docker, .NET 10 SDK, sqlcmd (or SSMS), Redis CLI and xUnit are prerequisites. Pin reviewed package and image versions/digests in real CI; examples use version families and mutable development tags. SQL Server container requires supported architecture and adequate RAM; on ARM hosts use a supported remote disposable x64 environment if necessary. The guide supplies source snippets and assembly steps, not a separate compiled repository.

### Lab A — Environment and clock measurements

```bash
mkdir DistributedLab && cd DistributedLab
dotnet new sln --name DistributedLab
dotnet new web -n Node -f net10.0
dotnet new classlib -n Clocks -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Node Clocks Tests
dotnet add Node reference Clocks
dotnet add Tests reference Clocks
dotnet add Node package Microsoft.Data.SqlClient
dotnet add Node package StackExchange.Redis
```

Set `LangVersion` to `14.0` in Directory.Build.props if explicit pinning is desired; net10.0 defaults to C# 14. Use an isolated shell to set a strong disposable SQL password, not a checked-in value:

```bash
read -rs SQL_PASSWORD; export SQL_PASSWORD
docker run -d --name ds-sql -p 127.0.0.1:14333:1433 \
  -e ACCEPT_EULA=Y -e MSSQL_SA_PASSWORD="$SQL_PASSWORD" \
  mcr.microsoft.com/mssql/server:2022-latest
docker network create ds-lab
docker run -d --name ds-redis --network ds-lab \
  -p 127.0.0.1:16379:6379 redis:7-alpine
```

Wait for database readiness with a bounded connection probe, not a fixed sleep. Configure `ConnectionStrings__Bank` with `Server=127.0.0.1,14333;Database=DistributedDecisionLab;User ID=sa;Password=...;Encrypt=True;TrustServerCertificate=True;Connect Timeout=3;Max Pool Size=30`. TrustServerCertificate and sa are isolated-lab shortcuts only; use validated TLS and restricted principals in deployments. Set `ConnectionStrings__Redis=127.0.0.1:16379,abortConnect=false`. Redis in this fixture is unauthenticated and loopback-only from host; the Docker network must contain only lab containers. Clean up with `docker rm -f ds-sql ds-redis ds-replica` (omit nonexistent names) and `docker network rm ds-lab` when finished; deletion destroys the fixture.

Clock example (Clocks/ClockProbe.cs):

```csharp
using System.Diagnostics;
namespace Clocks;
public static class ClockProbe
{
    public static async Task<(TimeSpan Wall, TimeSpan Elapsed)> Measure(
        TimeProvider time, CancellationToken ct)
    {
        var wall = time.GetUtcNow();
        var start = time.GetTimestamp();
        await Task.Delay(TimeSpan.FromMilliseconds(100), time, ct);
        return (time.GetUtcNow() - wall, time.GetElapsedTime(start));
    }
}
```

Exercise: sample both results for 100 requests, observe scheduling delay and compare host synchronization status (`w32tm /query /status` on Windows or `chronyc tracking` when chrony installed on Linux). Do not change the host clock. Simulate clock offset by adding +150 ms to node A wall observations and −150 ms to B; a real 100 ms A→B message then appears to arrive 200 ms before send. The monotonic elapsed measurement on a single host remains meaningful. Use FakeTimeProvider for deadline unit tests; it does not move SQL or Redis clocks. Test NTP arithmetic from section 02 with asymmetric delay assumptions.

### Lab B — Logical clocks and causal histories

Create `Clocks/LogicalClock.cs`. The lock serializes modeled local events. Returned arrays are detached copies; the incoming message must not be mutated concurrently by caller. Fixed three-member identity mapping is required; process restart resets state in this demonstration, not safe for a durable distributed protocol.

```csharp
namespace Clocks;
public sealed record Stamp(long Lamport, long[] Vector);
public sealed class LogicalClock(int index, int size)
{
    private readonly Lock gate = new();
    private readonly long[] vector = new long[size];
    private long lamport;
    public Stamp Tick(Stamp? received = null)
    {
        lock (gate)
        {
            if (index < 0 || index >= size) throw new InvalidOperationException();
            if (received is not null)
            {
                if (received.Vector.Length != size || received.Lamport < 0 ||
                    received.Vector.Any(v => v < 0))
                    throw new ArgumentException("Invalid stamp");
                lamport = Math.Max(lamport, received.Lamport);
                for (int i = 0; i < size; i++)
                    vector[i] = Math.Max(vector[i], received.Vector[i]);
            }
            lamport = checked(lamport + 1);
            vector[index] = checked(vector[index] + 1);
            return new Stamp(lamport, (long[])vector.Clone());
        }
    }
    public static string Compare(long[] a, long[] b)
    {
        if (a.Length != b.Length) throw new ArgumentException();
        bool less = false, greater = false;
        for (int i = 0; i < a.Length; i++)
        {
            less |= a[i] < b[i]; greater |= a[i] > b[i];
        }
        return (less, greater) switch
        {
            (true, true) => "concurrent", (true, false) => "before",
            (false, true) => "after", _ => "equal"
        };
    }
}
```

`Tests/ClockTests.cs`:

```csharp
using Clocks;
using Xunit;
public class ClockTests
{
    [Fact] public void CausalityAndConcurrency()
    {
        var a = new LogicalClock(0, 3);
        var b = new LogicalClock(1, 3);
        var c = new LogicalClock(2, 3);
        a.Tick(); var c1 = c.Tick(); var a2 = a.Tick();
        var b1 = b.Tick(a2); var b2 = b.Tick(); var c2 = c.Tick(b2);
        Assert.Equal(new long[]{2,2,2}, c2.Vector);
        Assert.Equal(5L, c2.Lamport);
        Assert.Equal("concurrent", LogicalClock.Compare(a2.Vector,c1.Vector));
        Assert.Equal("before", LogicalClock.Compare(b1.Vector,c2.Vector));
    }
    [Fact] public async Task LocalTicksDoNotLoseUpdates()
    {
        var a = new LogicalClock(0,3);
        var results = await Task.WhenAll(Enumerable.Range(0,1000)
            .Select(_ => Task.Run(() => a.Tick())));
        Assert.Equal(1000, results.Select(x => x.Lamport).Distinct().Count());
        Assert.Equal(1000L, results.Max(x => x.Vector[0]));
    }
}
```

Run `dotnet test`. Expected results: two passing tests, not measured here. Experiment with delayed/duplicate messages: duplicate receive events advance the local clock; logical clocks are not deduplication. Add a message identifier and durable inbox if application effects must be deduplicated. Do not trust remote stamps as authorization; untrusted clock values can cause overflow or metadata abuse. For overflow this simple lab throws; production must fail closed and have a recovery/epoch strategy.

### Lab C — Simulate partitions and quorum intersection

This deterministic model assumes fixed membership, no Byzantine faults, and a symmetric partition. It is not consensus or a network simulator. Enumerate sets to prove intersection rather than inferring consistency from a successful count.

```csharp
using Xunit;
public class QuorumTests
{
    static IEnumerable<int> Sets(int n,int k) => Enumerable.Range(0,1<<n)
        .Where(x => System.Numerics.BitOperations.PopCount((uint)x)==k);
    [Theory]
    [InlineData(5,3,3,true)]
    [InlineData(4,2,2,false)]
    [InlineData(3,2,1,false)]
    public void ReadWriteIntersection(int n,int r,int w,bool expected)
    {
        bool intersects = Sets(n,r).All(a => Sets(n,w).All(b => (a&b)!=0));
        Assert.Equal(expected,intersects);
    }
    [Fact] public void OnlyMajoritySideCanFormMajority()
    {
        int majority = 3;
        Assert.True(3>=majority); Assert.False(2>=majority);
    }
}
```

Paper experiment: N=3, leader A sends uncommitted x=1 to B; response never reaches client. If A and B are unavailable, C cannot obtain majority. If B and C are reachable, election and log rules determine leader, not wall time. Contrast with naive last-write-wins replicas A/B independently accepting 800 debits. A read quorum intersects a write quorum but must distinguish committed values from pending values and handle concurrent proposals. Exercise: enumerate all 3-of-5 sets (10 each), measure minimum intersection, then repeat with membership changed from {A,B,C} to {C,D,E}: majorities {A,B} and {D,E} are disjoint, so configuration transition requires coordination. Do not implement a real leader election by using these tests.

### Lab D — Authoritative SQL schema and atomic financial commands

Run the following script in the isolated SQL instance. `GO` is a client batch separator, not SQL sent directly via SqlCommand. Recreate the database/container between independent tests (do not reset live data).

```sql
CREATE DATABASE DistributedDecisionLab;
GO
ALTER DATABASE DistributedDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE DistributedDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 OpeningMinor bigint NOT NULL CHECK(OpeningMinor>=0),
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.StreamHead(TenantId int PRIMARY KEY, Position bigint NOT NULL);
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 Position bigint NOT NULL, SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 CONSTRAINT PK_Receipt PRIMARY KEY(TenantId,RequestId),
 CONSTRAINT UQ_ReceiptPosition UNIQUE(TenantId,Position),
 CONSTRAINT CK_DifferentAccounts CHECK(SourceId<>DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 Leg tinyint NOT NULL CHECK(Leg IN(1,2)), AccountId int NOT NULL,
 DeltaMinor bigint NOT NULL CHECK(DeltaMinor<>0),
 PRIMARY KEY(TenantId,RequestId,Leg),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, Position bigint NOT NULL,
 EventId uniqueidentifier NOT NULL UNIQUE, RequestId uniqueidentifier NOT NULL,
 CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(TenantId,Position), UNIQUE(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId));
CREATE TABLE dbo.Checkpoint(TenantId int PRIMARY KEY, Position bigint NOT NULL);
CREATE TABLE dbo.Inbox(TenantId int NOT NULL, EventId uniqueidentifier NOT NULL,
 PRIMARY KEY(TenantId,EventId));
CREATE TABLE dbo.ReadBalance(TenantId int NOT NULL, AccountId int NOT NULL,
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0), PRIMARY KEY(TenantId,AccountId));
INSERT dbo.Account VALUES(1,1,100000,100000),(1,2,50000,50000),
 (2,1,100000,100000),(2,2,50000,50000);
INSERT dbo.StreamHead VALUES(1,0),(2,0);
INSERT dbo.Checkpoint VALUES(1,0),(2,0);
INSERT dbo.ReadBalance SELECT TenantId,AccountId,BalanceMinor FROM dbo.Account;
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int,@RequestId uniqueidentifier,@SourceId int,@DestinationId int,
 @AmountMinor bigint,@FailAfterDebit bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Outer transaction forbidden',1;
 IF @RequestId IS NULL OR @SourceId IS NULL OR @DestinationId IS NULL OR
    @AmountMinor IS NULL OR @AmountMinor<=0 OR @AmountMinor>100000000 OR
    @SourceId=@DestinationId THROW 51001,'Invalid instruction',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @head bigint,@pos bigint,@s int,@d int,@amt bigint;
  -- Serialize all writers for a tenant: deliberately simple, not scalable for hot tenants.
  SELECT @head=Position FROM dbo.StreamHead WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId;
  IF @head IS NULL THROW 51002,'Unknown tenant',1;
  SELECT @pos=Position,@s=SourceId,@d=DestinationId,@amt=AmountMinor
    FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId;
  IF @pos IS NOT NULL
  BEGIN
   IF @s<>@SourceId OR @d<>@DestinationId OR @amt<>@AmountMinor
     THROW 51003,'Request identity conflict',1;
   COMMIT;
   SELECT @pos AS Position, CAST(1 AS bit) AS Replayed;
   RETURN;
  END;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId=@DestinationId)
    THROW 51004,'Unknown destination',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@AmountMinor
   WHERE TenantId=@TenantId AND AccountId=@SourceId AND BalanceMinor>=@AmountMinor;
  IF @@ROWCOUNT<>1 THROW 51005,'Source missing or insufficient funds',1;
  IF @FailAfterDebit=1 THROW 51006,'Injected failure',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@AmountMinor
   WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  IF @@ROWCOUNT<>1 THROW 51004,'Unknown destination',1;
  SET @pos=@head+1;
  INSERT dbo.Receipt VALUES(@TenantId,@RequestId,@pos,@SourceId,@DestinationId,@AmountMinor);
  INSERT dbo.Posting VALUES(@TenantId,@RequestId,1,@SourceId,-@AmountMinor),
   (@TenantId,@RequestId,2,@DestinationId,@AmountMinor);
  INSERT dbo.Outbox(TenantId,Position,EventId,RequestId)
   VALUES(@TenantId,@pos,NEWID(),@RequestId);
  UPDATE dbo.StreamHead SET Position=@pos WHERE TenantId=@TenantId;
  COMMIT;
  SELECT @pos AS Position,CAST(0 AS bit) AS Replayed;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

The tenant stream head lock serializes command acceptance and provides a contiguous committed position (unlike an identity or sequence allocation, which can leave gaps and commit out of allocation order). All financial writers must follow this protocol; restrict direct writes. A rejected request does not persist a terminal receipt in this lab; a later replay may succeed if funds change. Production must explicitly define rejection durability, actor scoping, approval and retention. Integer overflow produces transaction failure rather than silent corruption; bound account balances and numeric arithmetic according to actual policy. No external settlement, full general ledger, authentication or account closure is implemented.

### Lab E — Two ASP.NET Core nodes, lost replies and replay

Replace `Node/Program.cs` with the following code; `Clocks` project namespace is from Lab B. Two API instances share SQL but have separate process-local logical clocks. The communication endpoint is deliberately manual: use the returned stamp as the next receive payload. Never expose the simulated fault header or clock receiver to untrusted clients. The read path uses explicit tenant predicates. No automatic SQL retry is used; unknown results are retried by the caller with the same identity.

```csharp
using System.Data;
using Microsoft.Data.SqlClient;
using StackExchange.Redis;
using Clocks;
var builder = WebApplication.CreateBuilder(args);
var sql = builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Bank connection missing");
var redis = builder.Configuration.GetConnectionString("Redis") ?? "localhost:16379";
var index = builder.Configuration.GetValue("NodeIndex",0);
var clock = new LogicalClock(index,3);
// Lazy connection: the financial command does not require Redis startup.
var cache = new Lazy<Task<ConnectionMultiplexer>>(() => ConnectionMultiplexer.ConnectAsync(redis));
builder.Services.AddProblemDetails();
var app = builder.Build();
app.UseExceptionHandler();
const int tenant = 1;
app.MapPost("/clock/tick", () => clock.Tick());
app.MapPost("/clock/receive", (Stamp stamp) => clock.Tick(stamp));
app.MapGet("/clock/wall", () => new { node=index, utc=DateTimeOffset.UtcNow });
app.MapPost("/transfers", async (Transfer input, HttpContext http, CancellationToken ct) =>
{
    if (input.RequestId == Guid.Empty || input.AmountMinor <= 0 || input.AmountMinor > 100000000 ||
        input.SourceId <= 0 || input.DestinationId <= 0 || input.SourceId == input.DestinationId)
        return Results.BadRequest(new { code="request.invalid" });
    try
    {
        await using var cn = new SqlConnection(sql);
        await cn.OpenAsync(ct);
        await using var cmd = new SqlCommand("dbo.PostTransfer",cn)
            { CommandType=CommandType.StoredProcedure, CommandTimeout=5 };
        cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=tenant;
        cmd.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=input.RequestId;
        cmd.Parameters.Add("@SourceId",SqlDbType.Int).Value=input.SourceId;
        cmd.Parameters.Add("@DestinationId",SqlDbType.Int).Value=input.DestinationId;
        cmd.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=input.AmountMinor;
        await using var row=await cmd.ExecuteReaderAsync(ct);
        if (!await row.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt");
        var pos=row.GetInt64(0); var replay=row.GetBoolean(1);
        // Simulated lost acknowledgement, after SQL has committed and returned.
        if (http.Request.Headers["X-Lab-Lost-Reply"] == "1")
            return Results.Problem(statusCode:503,title:"Outcome unknown",
                extensions:new Dictionary<string,object?>{{"code","payment.outcome_unknown"}});
        return Results.Ok(new { input.RequestId, position=pos, replay });
    }
    catch(SqlException e) when(e.Number is 51001 or 51002 or 51003 or 51004 or 51005)
    {
        return Results.Problem(statusCode:e.Number==51001?400:409,
            title:"Instruction rejected",extensions:new Dictionary<string,object?>{{"code",$"payment.{e.Number}"}});
    }
    catch(SqlException)
    {
        return Results.Problem(statusCode:503,title:"Outcome not established",
            extensions:new Dictionary<string,object?>{{"code","payment.outcome_unknown"}});
    }
});
app.MapGet("/receipts/{id:guid}", async (Guid id,CancellationToken ct) =>
{
    await using var cn=new SqlConnection(sql); await cn.OpenAsync(ct);
    await using var cmd=new SqlCommand("SELECT Position,SourceId,DestinationId,AmountMinor FROM dbo.Receipt WHERE TenantId=@t AND RequestId=@id",cn);
    cmd.Parameters.Add("@t",SqlDbType.Int).Value=tenant;
    cmd.Parameters.Add("@id",SqlDbType.UniqueIdentifier).Value=id;
    await using var row=await cmd.ExecuteReaderAsync(ct);
    if(!await row.ReadAsync(ct)) return Results.NotFound();
    return Results.Ok(new {id,position=row.GetInt64(0),sourceId=row.GetInt32(1),destinationId=row.GetInt32(2),amountMinor=row.GetInt64(3)});
});
app.MapGet("/projection/{id:int}", async (int id,long? minPosition,CancellationToken ct) =>
{
    if(minPosition is < 0) return Results.BadRequest();
    await using var cn=new SqlConnection(sql); await cn.OpenAsync(ct);
    // Checkpoint and value observed coherently under one serializable read transaction.
    await using var tx=(SqlTransaction)await cn.BeginTransactionAsync(IsolationLevel.Serializable,ct);
    await using var cmd=new SqlCommand("SELECT Position FROM dbo.Checkpoint WHERE TenantId=@t; SELECT BalanceMinor FROM dbo.ReadBalance WHERE TenantId=@t AND AccountId=@a;",cn,tx);
    cmd.Parameters.Add("@t",SqlDbType.Int).Value=tenant;
    cmd.Parameters.Add("@a",SqlDbType.Int).Value=id;
    long pos; long? amount=null;
    await using(var row=await cmd.ExecuteReaderAsync(ct))
    {
        if(!await row.ReadAsync(ct)) throw new InvalidOperationException();
        pos=row.GetInt64(0); await row.NextResultAsync(ct);
        if(await row.ReadAsync(ct)) amount=row.GetInt64(0);
    }
    await tx.CommitAsync(ct);
    if(pos<(minPosition??0)) return Results.Json(new {state="pending",position=pos},statusCode:202);
    return amount is null?Results.NotFound():Results.Ok(new {id,position=pos,balanceMinor=amount.Value});
});
app.MapGet("/redis/probe", async () =>
{
    try
    {
        var mux=await cache.Value; var db=mux.GetDatabase();
        await db.StringSetAsync("ds:lab:probe","ok",TimeSpan.FromSeconds(30));
        return Results.Ok(new {value=(string?)await db.StringGetAsync("ds:lab:probe")});
    }
    catch(RedisException) { return Results.StatusCode(503); }
});
app.Run();
public record Transfer(Guid RequestId,int SourceId,int DestinationId,long AmountMinor);
```

The sample uses a lazy Redis connection solely for a diagnostic endpoint. A faulted lazy initialization can remain faulted; production should own a reconnectable singleton, bounded timeouts, disposal, and cache fallback controls. SqlClient cancellation or client disconnect may escape the handler and no response may be delivered; clients must treat any interrupted write as uncertain. A receipt 404 is not conclusive while an original transaction could still commit, nor after unsafe failover. A stable replay against the valid authority is the recovery path. Use server-side restricted identity and explicit authentication in production as in Backend Guide 16.

Start two processes in separate shells using same SQL/Redis configuration:

```bash
NodeIndex=0 dotnet run --project Node --no-launch-profile --urls http://127.0.0.1:5081
# another shell
NodeIndex=1 dotnet run --project Node --no-launch-profile --urls http://127.0.0.1:5082
```

```bash
K=11111111-1111-4111-8111-111111111111
BODY="{\"requestId\":\"$K\",\"sourceId\":1,\"destinationId\":2,\"amountMinor\":12500}"
curl -sS -H 'Content-Type: application/json' -H 'X-Lab-Lost-Reply: 1' \
  -d "$BODY" http://127.0.0.1:5081/transfers
curl -sS -H 'Content-Type: application/json' -d "$BODY" http://127.0.0.1:5082/transfers
curl -sS http://127.0.0.1:5082/receipts/$K
curl -sS 'http://127.0.0.1:5082/projection/1?minPosition=1'
```

Expected from clean fixture: first 503, replay 200 with position 1 and replay true, receipt amount 12500, projection 202 at position 0 until Lab F. Source 87500, destination 62500, one receipt, two postings, one outbox row. Repeat with amount 12501 and same key: 409; no additional effects. To test real response loss, use a controlled local proxy to cut the downstream response after independent SQL commit observation; the header only simulates outcome classification, not TCP behavior. Do not assume any given proxy cut proves commit; verify SQL.

### Lab F — Durable projection and read-your-writes

Run after Lab D. This local projector consumes a retained SQL event journal, not an actual broker; it is a stepping stone toward an inbox/outbox messaging architecture. The cursor only advances when the effect and inbox commit; no duplicate effects across two competing projectors. Process only one position per transaction. Fixed account universe and all events retained.

```sql
CREATE OR ALTER PROCEDURE dbo.ApplyNext @TenantId int,@FailAfterDebit bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Outer transaction forbidden',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @last bigint,@next bigint,@event uniqueidentifier,@s int,@d int,@amt bigint;
  SELECT @last=Position FROM dbo.Checkpoint WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId;
  IF @last IS NULL THROW 51002,'Unknown tenant',1;
  SET @next=@last+1;
  SELECT @event=o.EventId,@s=r.SourceId,@d=r.DestinationId,@amt=r.AmountMinor
  FROM dbo.Outbox o JOIN dbo.Receipt r ON r.TenantId=o.TenantId AND r.RequestId=o.RequestId
  WHERE o.TenantId=@TenantId AND o.Position=@next;
  IF @event IS NULL BEGIN COMMIT; RETURN; END;
  INSERT dbo.Inbox VALUES(@TenantId,@event);
  UPDATE dbo.ReadBalance SET BalanceMinor=BalanceMinor-@amt WHERE TenantId=@TenantId AND AccountId=@s;
  IF @@ROWCOUNT<>1 THROW 51007,'Projection source missing',1;
  IF @FailAfterDebit=1 THROW 51006,'Injected failure',1;
  UPDATE dbo.ReadBalance SET BalanceMinor=BalanceMinor+@amt WHERE TenantId=@TenantId AND AccountId=@d;
  IF @@ROWCOUNT<>1 THROW 51007,'Projection destination missing',1;
  UPDATE dbo.Checkpoint SET Position=@next WHERE TenantId=@TenantId;
  COMMIT;
 END TRY BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK; THROW;
 END CATCH
END;
GO
EXEC dbo.ApplyNext 1,1; -- expect error and rollback
GO
SELECT * FROM dbo.Checkpoint; SELECT * FROM dbo.Inbox;
EXEC dbo.ApplyNext 1;
EXEC dbo.ApplyNext 1; -- no next event: no effect
```

Repeat the minPosition GET; expect 200, position 1 and balance 87500. A client maintains the highest observed version per tenant and passes it on subsequent reads (read-your-writes and monotonic reads for this read model). Token cannot be trusted for authorization and must be bounded to prevent resource exhaustion. Return pending with Retry-After policy or route to authority; do not loop indefinitely. If tenant stream head is greater than checkpoint but next event absent, alert and investigate retention/gap/corruption. A single check can race with new commits; read coherent evidence or repeat with bounded verification. A version token is scoped to stream and generation; after restore or rebuild, include an epoch and validate it. To rebuild offline stop all writers/projectors, reset projection from opening balances and clear inbox/checkpoint in a controlled transaction, replay full retained journal, compare against authoritative state, then resume. Online rebuild needs shadow generations and a cutover watermark; see Backend Guide 09.

### Lab G — SQL multi-session concurrency and partial failures

Reset fixture before each case. Open two independent SQL sessions. Execute different request IDs for two 80000-minor transfers from account 1 to 2. One succeeds, one receives 51005. Both compete for the stream lock. For deterministic blocking use session A to begin a transaction and hold `SELECT Position FROM dbo.StreamHead WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=1;` then run the procedure in session B, inspect `sys.dm_exec_requests` with appropriate diagnostic permissions, and roll back A. The production procedure rejects ambient transactions, so do not call it inside A's test transaction. Use `SET LOCK_TIMEOUT 2000` in B for bounded timeout exercise; reset afterward (`SET LOCK_TIMEOUT -1`).

```sql
-- Session A, clean fixture (run concurrently with B)
EXEC dbo.PostTransfer 1,'aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa',1,2,80000;
-- Session B
EXEC dbo.PostTransfer 1,'bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb',1,2,80000;
-- Independent verification after both finish
SELECT * FROM dbo.Account WHERE TenantId=1;
SELECT * FROM dbo.Receipt WHERE TenantId=1;
```

Expected source 20000, destination 130000, one receipt and two signed postings. Next reset fixture; submit same request ID and payload from two API processes concurrently (shell background processes or independent HTTP clients). Verify identical position and one business effect. Inject failure with `EXEC dbo.PostTransfer 1,'cccccccc-cccc-4ccc-8ccc-cccccccccccc',1,2,12500,1;` in clean fixture, then verify unchanged account, zero receipt, zero outbox, head 0. Retry with flag 0 and same identity; expect success. The fault flag is only SQL-lab accessible. Stop one API process mid-request: either no effect or one committed effect; never two after replay. Stop SQL container in disposable environment and ensure financial commands do not fall back to Redis or another unverified writer. Restart same database authority and reconcile before resuming; container stop/restart is not an HA failover test.

### Lab H — Redis replication, stale reads and advisory locks

Start replica on same isolated Docker network:

```bash
docker run -d --name ds-replica --network ds-lab \
  -p 127.0.0.1:16380:6379 redis:7-alpine \
  redis-server --replicaof ds-redis 6379
redis-cli -p 16380 INFO replication
redis-cli -p 16379 SET ds:display:balance 100000
redis-cli -p 16380 GET ds:display:balance
```

Wait for initial sync (`master_link_status:up`); verify value. Disconnect replica from `ds-lab`, leaving host port behavior platform-dependent; if unreachable, use `docker exec ds-replica redis-cli` to inspect locally. Update primary, query replica. With default stale-data serving configuration replica can return old value; otherwise it can reject. Reconnect network and observe convergence, potentially full resync. Commands:

```bash
docker network disconnect ds-lab ds-replica
redis-cli -p 16379 SET ds:display:balance 20000
docker exec ds-replica redis-cli GET ds:display:balance
docker network connect ds-lab ds-replica
```

`WAIT` refers to preceding writes on the **same client connection**, so use one interactive session:

```text
redis-cli -p 16379
SET ds:display:balance 30000
WAIT 1 1000
```

Result 1 means at least one replica acknowledged the relevant replication offset; 0 means threshold not reached within timeout, not that write rolled back. It is not a durable commit or linearizable failover guarantee. Exercise with replica disconnected. No Sentinel/Cluster failover configured; do not infer failover safety. In a separate disposable topology, test acknowledged-write survival on actual failover per approved configuration. Do not promote a stale replica for monetary authority.

Advisory lease example: `SET ds:refresh:1 random-unique-token NX PX 5000`. Release with compare-and-delete Lua script on same Redis authority:

```lua
if redis.call('get', KEYS[1]) == ARGV[1] then
  return redis.call('del', KEYS[1])
end
return 0
```

Pause holder longer than TTL, acquire a new token, then attempt old release; new lease survives. Old holder can still execute external work, so resource fencing is mandatory for protected effects. Redis INCR alone is not a safe fencing source across asynchronous failover/restore. Use Redis only to suppress redundant cache refresh; its failure must not grant financial permissions.

### Lab I — Fenced coordination with an authoritative resource

This independent SQL lab uses a per-job ownership record and single durable effect. A worker's lease is checked under the same lock as the effect; the SQL clock is authoritative within this model, but UTC jumps can affect availability and lease timing. Fence prevents stale holder after reassignment even if old process resumes. Production restore/failover requires epoch management to avoid reusing authority tokens.

```sql
CREATE TABLE dbo.Job(
 JobId int PRIMARY KEY, Fence bigint NOT NULL, Owner uniqueidentifier NULL,
 LeaseUntil datetime2(3) NULL, Done bit NOT NULL);
CREATE TABLE dbo.JobEffect(JobId int PRIMARY KEY REFERENCES dbo.Job(JobId), Fence bigint NOT NULL);
INSERT dbo.Job VALUES(1,0,NULL,NULL,0);
GO
CREATE OR ALTER PROCEDURE dbo.AcquireJob @JobId int,@Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @Owner IS NULL THROW 51008,'Owner required',1;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Outer transaction forbidden',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @f bigint,@until datetime2(3),@done bit;
  SELECT @f=Fence,@until=LeaseUntil,@done=Done FROM dbo.Job WITH(UPDLOCK,HOLDLOCK) WHERE JobId=@JobId;
  DECLARE @now datetime2(3)=SYSUTCDATETIME();
  IF @f IS NULL OR @done=1 OR @until>@now BEGIN COMMIT; RETURN; END;
  SET @f=@f+1;
  UPDATE dbo.Job SET Fence=@f,Owner=@Owner,LeaseUntil=DATEADD(second,5,@now) WHERE JobId=@JobId;
  COMMIT; SELECT @f AS Fence;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.CompleteJob @JobId int,@Owner uniqueidentifier,@Fence bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Outer transaction forbidden',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @f bigint,@o uniqueidentifier,@until datetime2(3),@done bit;
  SELECT @f=Fence,@o=Owner,@until=LeaseUntil,@done=Done FROM dbo.Job WITH(UPDLOCK,HOLDLOCK) WHERE JobId=@JobId;
  IF @f IS NULL OR @Fence IS NULL OR @Owner IS NULL OR @o IS NULL OR @until IS NULL OR
     @f<>@Fence OR @o<>@Owner OR @done=1 OR @until<=SYSUTCDATETIME()
      THROW 51009,'Stale or completed lease',1;
  INSERT dbo.JobEffect VALUES(@JobId,@Fence);
  UPDATE dbo.Job SET Done=1 WHERE JobId=@JobId;
  COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
EXEC dbo.AcquireJob 1,'aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa';
WAITFOR DELAY '00:00:06';
EXEC dbo.AcquireJob 1,'bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb';
-- Old completion must fail with 51009.
EXEC dbo.CompleteJob 1,'aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa',1;
GO
-- Run promptly after second acquire (or repeat clean fixture with longer lab lease).
EXEC dbo.CompleteJob 1,'bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb',2;
SELECT * FROM dbo.JobEffect;
```

Expected one effect, fence 2. If human delay exceeds lease, B correctly fails too; increase test lease consistently or orchestrate commands in script. Duplicate completion returns conflict; production may expose a durable completion receipt rather than a conflict. A fence only protects resources that check it; cannot fence an external payment API unless its contract supports equivalent ownership/deduplication. For long jobs renew only current unexpired lease, checkpoint bounded work and reconcile unknown effects before reclaim. See Backend Guide 15 for richer job lifecycle.

### Lab J — Verification, fault matrix and load experiments

Run unit tests from B/C; run SQL cases with a fresh fixture and capture command inputs, outputs and independent database state. This query checks actual account movements against committed receipt semantics; use a quiescent database or one consistent transaction snapshot for all related queries.

```sql
-- Expected exact signed legs; no result means no discrepancies in these checks.
WITH Expected AS(
 SELECT TenantId,RequestId,CAST(1 AS tinyint) Leg,SourceId AccountId,-AmountMinor DeltaMinor FROM dbo.Receipt
 UNION ALL
 SELECT TenantId,RequestId,CAST(2 AS tinyint),DestinationId,AmountMinor FROM dbo.Receipt
)
SELECT 'missing_or_wrong' Issue,e.* FROM Expected e
WHERE NOT EXISTS(SELECT 1 FROM dbo.Posting p WHERE p.TenantId=e.TenantId AND p.RequestId=e.RequestId AND p.Leg=e.Leg AND p.AccountId=e.AccountId AND p.DeltaMinor=e.DeltaMinor)
UNION ALL
SELECT 'unexpected',p.* FROM dbo.Posting p
WHERE NOT EXISTS(SELECT 1 FROM Expected e WHERE p.TenantId=e.TenantId AND p.RequestId=e.RequestId AND p.Leg=e.Leg AND p.AccountId=e.AccountId AND p.DeltaMinor=e.DeltaMinor);
WITH Movements AS(
 SELECT TenantId,SourceId AccountId,-CAST(AmountMinor AS decimal(38,0)) Delta FROM dbo.Receipt
 UNION ALL SELECT TenantId,DestinationId,CAST(AmountMinor AS decimal(38,0)) FROM dbo.Receipt
), Totals AS(SELECT TenantId,AccountId,SUM(Delta) Delta FROM Movements GROUP BY TenantId,AccountId)
SELECT a.* FROM dbo.Account a LEFT JOIN Totals m ON m.TenantId=a.TenantId AND m.AccountId=a.AccountId
WHERE CAST(a.BalanceMinor AS decimal(38,0))<>a.OpeningMinor+COALESCE(m.Delta,0);
SELECT r.* FROM dbo.Receipt r LEFT JOIN dbo.Outbox o ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId
WHERE o.EventId IS NULL OR o.Position<>r.Position;
SELECT h.TenantId,h.Position AS Head,c.Position AS Applied FROM dbo.StreamHead h JOIN dbo.Checkpoint c ON c.TenantId=h.TenantId;
-- Only compare when projector caught up and writers stopped.
SELECT a.TenantId,a.AccountId,a.BalanceMinor,p.BalanceMinor AS Projected
FROM dbo.Account a FULL JOIN dbo.ReadBalance p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
WHERE a.AccountId IS NULL OR p.AccountId IS NULL OR a.BalanceMinor<>p.BalanceMinor;
```

A receipt is not independent evidence of original intent: also compare every receipt to the test harness's original request manifest, expected accepted/rejected sets and exact payload. Test unexpected receipts, missing receipts and incorrect amounts even if total money conserved. For external settlement add bank statements, rail references, suspense accounts, fees, currency and value dates.

Example k6 read workload (`read.js`), run after Lab F against loopback only:

```javascript
import http from 'k6/http';
import {check} from 'k6';
export const options={scenarios:{reads:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'30s',preAllocatedVUs:20,maxVUs:100}},thresholds:{http_req_failed:['rate<0.01'],http_req_duration:['p(95)<200'],dropped_iterations:['count==0']}};
export default function(){
  const r=http.get('http://127.0.0.1:5081/projection/1?minPosition=1');
  check(r,{'current projection':x=>x.status===200 && x.json('position')>=1});
}
```

Add a `checks` threshold if check failures must gate release; `http_req_failed` does not classify 202 as an error by default. Run `k6 run read.js`; collect offered rate, achieved throughput, p50/p95/p99, dropped iterations, SQL CPU, waits and pool occupancy. Repeat with node B, then both, compare constant offered traffic; compare after disconnecting Redis (financial endpoints do not use it), pause projector and verify pending version behavior. For command benchmarks use unique request IDs with deterministic funded workload or alternate transfers under known initial balances; track business rejection separately from technical errors. Reset data per experiment. Never report expected outcomes as measured results. Fault injection ladder: simulated lost reply → stop API → delayed projection → Redis partition → SQL unavailable → restore isolated fixture. Define stop conditions (unexpected postings, resource exhaustion, unrelated traffic), collect evidence and clean up. Real multi-node consensus, cross-region partition and SQL AG failover require separate infrastructure and are not implemented here.

## 06 — Enterprise banking scenarios

### 6.1 Multi-region digital banking

Singapore primary owns SGD internal postings; a secondary region hosts derived dashboards. During WAN isolation, secondary dashboard may display last-known state and age; it must not accept a new debit against that view. Route commands to verified authority when reachable; otherwise reject with stable retry guidance or durably accept an *unexecuted* instruction if business explicitly permits delayed acceptance. Do not represent a queued instruction as a committed transfer. On failover ensure old authority cannot accept writes, assess replication loss, obtain approved new epoch and reconcile. Acknowledged receipt loss under asynchronous failover threatens idempotency: require business-approved RPO, retention and external reconciliation before replay.

### 6.2 Cross-bank payment and settlement

```mermaid
stateDiagram-v2
 [*] --> Accepted
 Accepted --> Reserved
 Reserved --> SubmissionPending
 SubmissionPending --> Unknown: timeout or lost reply
 SubmissionPending --> Confirmed: definitive success
 SubmissionPending --> Rejected: definitive rejection
 Unknown --> Confirmed: verify original reference
 Unknown --> Rejected: verify definitive rejection
 Confirmed --> CapturePending
 Rejected --> ReleasePending
 CapturePending --> Captured: local atomic capture
 ReleasePending --> Released: local atomic release
 Captured --> Reconciled
 Released --> Reconciled
```

Stable payment identity and external rail reference survive every attempt. Reservation and outbox commit atomically; rail submit is not in the SQL transaction. If timeout occurs, keep reservation and query authoritative rail status, respecting rail-specific deduplication window and finality. Do not submit a new reference until definitive failure or controlled investigation permits it. Capture and release are separate idempotent transitions, protected from race by version and state predicates. Compensating entries are new audited financial facts, not deletion of history. Use maker-checker, entitlements and risk screening before payment acceptance; the lab does not implement these. Settlement and GL require independent confirmation, accounting rules and reconciliation. See Backend Guide 20 for the integrated maker-checker model.

### 6.3 Reporting, notifications and causal sessions

When a customer initiates a transfer, return durable receipt and committed stream position. A reporting service may lag; client carries position and generation to avoid reading its own earlier state. Notifications must not announce settlement merely because an accepted event exists. Consumers deduplicate by event ID and enforce expected per-stream sequence where required. An event handler must distinguish duplicate, next event, gap, incompatible version and poison event. Buffer gaps within bounded capacity or replay missing events; alert when oldest gap age exceeds SLO. Do not order unrelated tenants globally unless there is an explicit business need. A single global sequencer becomes a scaling and availability bottleneck.

### 6.4 Offline and active-active branch processing

If branch must operate offline, design explicit bounded rights (escrow). Suppose global available 1000, rights A=600, B=400; A spends 550, B spends 350, remaining rights total 100. Local approval safe only if all debit paths consume allocated rights atomically and rights cannot be duplicated by restore, failover or concurrent transfer. Reallocation must decrement source allocation before granting destination rights via safe protocol; unknown rights transfer must not double allocate. Offline cash exposure, revocation delay, regulatory constraints, reconciliation and manual exception handling need approval. General-purpose CRDT counters do not guarantee nonnegative balances unless designed to enforce rights.

### 6.5 Operational scenario matrix

| Failure | Correct command behavior | Read behavior | Recovery evidence |
|---|---|---|---|
| API crash before commit | Retry original identity | Old or current as contracted | Receipt + postings |
| API crash after commit | Same identity resolves original | May lag | Receipt payload match |
| SQL authority unreachable | Reject/defer, never alternate writer without authority | Explicit stale view if allowed | Verified leadership, reconciliation |
| Redis partition | No correctness dependency | Bounded stale/fallback | Cache age, origin budget |
| Projection stall | Commands continue if independent | Pending for minimum version | Head/checkpoint and gap age |
| Worker pause | Reject stale fence | Not applicable | Current fence and durable effect |
| External rail timeout | Keep unknown state/reservation | Display pending | Provider status and statements |
| Region restore | Prevent stale authority | Mark epoch invalid | RPO, restored receipts, reconciliation |

## 07 — Performance, security and operations

### 7.1 Worked calculations (illustrative, not measurements)

**Network:** fiber propagation speed approximately 200,000 km/s. 6,000 km one-way path has theoretical propagation floor 30 ms one way, 60 ms RTT, excluding routing, switching, TLS, queuing and serialization. Four sequential 60 ms RTTs add at least 240 ms; parallel calls may reduce elapsed latency but consume more resources and amplify tails. 1 MiB at 100 Mbit/s needs 83.9 ms serialization time, ignoring framing. Compress only when CPU, security and payload characteristics justify it.

**Quorum latency:** N=5, leader local durable flush 4 ms; follower durable acknowledgements arrive at 8, 12, 70, 90 ms after proposal. Majority includes leader plus two followers; ideal acknowledgement floor max(4,12)=12 ms from proposal, excluding apply/client overhead. All five acknowledgement policy waits at least 90 ms. If only leader and one follower reachable, majority cannot commit. A Raft protocol may require extra work; do not treat this as guaranteed latency.

**Independent node availability:** N=3, independent availability p=.99. Majority available = 3p²(1−p)+p³ = .999702 (99.9702%). N=5 majority = sum over k=3..5 of C(5,k)p^k(1−p)^(5−k) ≈ 99.999015%. These models ignore correlated region failures, network reachability, leader election, storage faults and maintenance; not an SLA. Two services both required, each 99.9% independently available, combined .999²=99.8001%. Shared dependencies invalidate independence assumption.

**Tail fan-out:** if ten independent required dependencies each finish within threshold 99% of time, probability all do = .99^10≈90.44%. Prefer set-based calls and bounded parallelism; do not hedge financial writes.

**Little's Law:** arrival 800 requests/s, mean elapsed 150 ms, average in-flight 120. Two database calls per request holding connection 25 ms each → average occupied connections 40. At 4 ms CPU/request → 3.2 cores demand, about 5 idealized cores at 70% utilization. Include retries, worker traffic, quotas and failover reserves. 8 replicas with 30 connection pool max and 2 surge replicas → ceiling 300, not measured occupancy. A per-node limiter is not a fleet-wide limit.

**Backlog recovery:** event rate 500/s, projector capacity 750/s, outage 5 min creates 150,000 events; spare 250/s drains in 600 s (10 min) assuming constant rates. At capacity ≤ arrival backlog cannot drain. 800 bytes/event retained for 7 days at 500/s ≈ 241.92 GB raw, excluding indexes, copies, storage overhead. Long retention trades replay ability against cost/privacy.

**Retry amplification:** three independent layers, each 3 attempts, worst-case 27 downstream calls per operation. One retry owner with max 3 total attempts and independent retryable probability .1 yields expected attempts 1+.1+.01=1.11. Real outages correlated; budgets and circuit breakers are necessary. Full jitter delay sampled uniformly from [0,min(cap,base×2^n)]. Avoid retry on invalid credentials, business rejections, permanent incompatibilities, and unverified non-idempotent outcomes. A deadline ends waiting, not necessarily execution.

**Clock/lease budget:** heartbeat period 1 s, suspicion after 3 missing beats; if GC pause 4 s then false suspicion likely. A 5-second lease with 1-second renewal cannot guarantee ownership if scheduler/network pauses exceed budget. Fencing prevents stale effects; do not extend lease blindly with client time. Measure p99.9 renewal duration and clock uncertainty; use conservative time margins and stop work on lost ownership. SQL time is authority in lab, not proof of global monotonic clock across failover.

**SLO:** 99.9% eligible command availability over 30 days permits 10,000 bad requests out of 10 million; a 1.44% short-window bad rate burns at 14.4×. Distinguish definitive business rejections from system errors; define pending duration separately. Financial integrity incidents have zero tolerance independent of availability budget. RPO is permissible data loss, RTO is restoration duration; measure actual recovery and do not equate them with SLO.

### 7.2 Security controls and trust boundaries

Use TLS with trusted certificates, managed identities/workload federation and least privilege. Authenticate peers independently of trace headers or logical clocks. Tenant identity from trusted principal and server entitlement mapping, not arbitrary header. Protect receipt and query endpoints from cross-tenant access; actor-scoped replay and authorization checks must apply to reads and writes. Bound stamp size, member index, request payload and version token. Reject malformed messages; never trust arbitrary remote clocks to acquire authority. Encrypt and restrict durable event and audit stores; use approved retention/deletion policy and avoid putting sensitive data into trace baggage. Rotate secrets and signing keys with rehearsed overlap. Redis network isolation, ACLs, TLS and resource limits required for production. Restrict SQL stored procedure EXECUTE and deny direct mutations; separate projector permissions, migration identity, diagnostic reader and operator roles. Audit denied and successful sensitive operations independently of sampled telemetry. Time sync infrastructure itself is security-sensitive; authenticate sources as supported and monitor offset.

### 7.3 Observability and incident diagnosis

Track command accepted/replayed/rejected/unknown counts, latency histograms and oldest unresolved outcome age. Use low-cardinality dimensions (operation, region, outcome category); never use request IDs as metric labels. Trace ID is not business identity. Log stable operation code, safe correlation and durable position, never tokens or raw sensitive payload. Track SQL lock waits, transaction log, replication lag/commit mode, connection occupancy, Redis replication offset/link status, outbox age, head/checkpoint and clock offset. Use monotonic elapsed for local durations and avoid subtracting cross-host timestamps without uncertainty. A stale metric snapshot showing zero lag is not evidence of health: record observation timestamp and alert on absent data. Preserve durable receipts and independent financial reconciliation even if telemetry down.

```sql
SELECT session_id,blocking_session_id,wait_type,wait_time,status
FROM sys.dm_exec_requests WHERE database_id=DB_ID();
SELECT h.TenantId,h.Position Head,c.Position Applied,h.Position-c.Position Lag
FROM dbo.StreamHead h JOIN dbo.Checkpoint c ON c.TenantId=h.TenantId;
```

DMVs require appropriate privileges (SQL Server 2022 may require VIEW SERVER PERFORMANCE STATE for server-scoped diagnostics). Use Query Store for historical aggregates and targeted Extended Events for deadlocks; do not confuse these with per-request traces. Use `dotnet-counters monitor --process-id <pid> --counters System.Runtime,Microsoft.AspNetCore.Hosting` and `dotnet-stack report --process-id <pid>` with compatible tooling; observe ThreadPool queue, CPU, GC and blocked workers. Redis `INFO replication`, `INFO stats`, `INFO memory` and `LATENCY` diagnostics provide topology and performance clues; avoid MONITOR on busy production server without explicit approval.

### 7.4 Operational runbooks

| Incident | Detect | Contain | Recover and verify |
|---|---|---|---|
| Unknown commit | Timeout after write | Stop new-key retries | Resolve original receipt on verified authority, compare payload, reconcile |
| Network partition | Peer reachability divergence | Disable unsafe writer promotion | Restore link, verify membership/epoch and committed history |
| Clock anomaly | Offset exceeds policy | Stop clock-sensitive issuance | Restore time sync, inspect leases and audit ordering |
| Split brain suspicion | Conflicting authorities | Fence both as required; isolate stale side | Establish approved authority, reconcile histories before reopening |
| SQL blocking | High lock waits and tail latency | Bound admission, identify owner | Correct long transactions, validate receipts and query plans |
| Redis lag/outage | Link down or old data | Limit origin fallback, stale view only if approved | Resync, validate generation and freshness; no financial writes via cache |
| Projection gap | Head ahead and missing next | Stop cursor advancement | Restore missing event or approved rebuild; reconcile exact balances |
| Stale worker | Fence rejections | Stop worker and prevent unguarded effects | Verify current owner and exactly one durable effect |
| Regional failover | Loss of primary | Enforce write isolation and recovery policy | Assess RPO, restore authority epoch, verify idempotency records |
| Reconciliation mismatch | Independent verifier flags | Pause affected financial flow | Preserve evidence, authorized correction, independent sign-off |

Incident owner records UTC and uncertainty, affected tenants, command IDs under restricted access, scope, hypotheses, actions and evidence. No blind `KILL`, force failover, cache flush or manual ledger update. Prefer reversible mitigations; obtain approved operator authority. Postmortem must distinguish confirmed cause from correlation, assign corrective actions and verify by repeatable failure tests.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure mode | Preferred practice |
|---|---|---|
| Network treated as local method | Partial failure ignored | Explicit deadlines and unknown outcome |
| Timeout means rollback | Duplicate payment | Durable identity and verification |
| Retry with new request ID | Double effect | Stable identity and payload match |
| Return success before durable acceptance | Lost obligation | Commit receipt before acknowledgement |
| TCP ACK means business commit | False success | Application receipt |
| Global order by UTC | Clock skew | Authority sequence or causal order |
| Stopwatch compare across hosts | Invalid duration | Local monotonic intervals |
| NTP means exact time | False ordering | Offset/uncertainty monitoring |
| Lamport converse | Misclassified causality | Vector clocks where appropriate |
| Vector clock as deduplication | Duplicate effects | Durable inbox |
| Reset node identity on restart | Ambiguous history | Durable counters/epochs |
| Unbounded dynamic vectors | Metadata growth | Membership and compaction policy |
| CAP pick any two | Misleading design | Partition behavior per operation |
| CAP C equals ACID C | Incorrect guarantee | Separate consistency definitions |
| CP means always unavailable | Unnecessary rejection | Majority/authority routing |
| AP means always fast | Queues and delays ignored | Measure latency and overload |
| Eventual means bounded delay | Stale promises | Explicit freshness contract |
| Last-write-wins money | Lost obligations | Atomic ledger or rights |
| Quorum count equals consensus | Conflicting history | Proven protocol |
| Ignore membership changes | Disjoint majorities | Safe configuration transition |
| Stale leader serves current reads | Linearizability violation | Verify leadership or route |
| Heartbeat equals proof | False authority | Suspicion separate from election |
| Lease alone ensures safety | Paused holder resumes | Resource fencing |
| Redis INCR as permanent fence | Counter rollback | Durable epochs |
| Redis WAIT equals durable consensus | Failover loss | Document exact acknowledgement |
| Replication is backup | Replicated corruption | Independent tested backups |
| Read model authorizes debit | Stale available funds | SQL conditional transaction |
| Global sequence for every tenant | Hot bottleneck | Per-stream ordering |
| Identity allocation order = commit order | Projection gaps | Transactional position or gap-aware log |
| Advance checkpoint before effect | Lost event | Atomic inbox/effect/checkpoint |
| Skip poison financial event | Hidden discrepancy | Quarantine and reconcile |
| Treat stale 404 as definitive | Duplicate external instruction | Verified authority and identity |
| Unbounded retries | Cascading overload | Shared attempt/deadline budget |
| Unbounded queue | Memory and latency blowout | Admission and backpressure |
| Single global availability metric | Hidden tenant outage | Per-operation eligibility and segmented SLO |
| Balance total alone | Wrong account or amount | Exact receipt-to-posting verification |
| Logs as authoritative ledger | Sampled/missing records | Durable financial evidence |
| Auto failover without RPO review | Lost acknowledged writes | Approved failover policy |
| Handwritten consensus in payment service | Unproven safety | Established tested system |

## 09 — Testing and validation

Use deterministic unit tests, history-based checks, real-provider SQL integration, two-node component tests, and controlled fault experiments. Record invoked/completed operations, arguments, responses and local observation intervals. For a small history, enumerate legal sequential histories respecting real-time precedence and object specification; unknown/incomplete operations may be completed or omitted as allowed by the formal checker, not casually treated as failures. A test finding a counterexample disproves a guarantee; passing finite histories does not prove general correctness. For consensus use established protocol test suites, model checking (TLA+), fault injection and rigorous review; this guide's quorum arithmetic does not test Raft.

| ID | Scenario | Required outcome |
|---|---|---|
| T01 | NTP example | offset 5 ms, delay 70 ms |
| T02 | Backward UTC simulation | monotonic elapsed remains valid |
| T03 | Clock drift 20 ppm/day | 1.728 s modeled |
| T04 | Lamport receive | max+1 |
| T05 | Vector merge | expected [2,2,2] |
| T06 | Concurrent vectors | incomparable |
| T07 | Different vector size | reject |
| T08 | Local concurrent ticks | 1000 distinct timestamps |
| T09 | Duplicate clock message | new receive event, no dedup claim |
| T10 | Counter overflow | fail closed; no wrap |
| T11 | Restart with same identity | document unsupported history continuity |
| T12 | N5 R3 W3 | every pair intersects |
| T13 | N4 R2 W2 | disjoint pair exists |
| T14 | Membership replacement | detect disjoint old/new majorities |
| T15 | Majority partition | only majority can form required quorum |
| T16 | Minority writes | reject in actual protocol test |
| T17 | Old leader read | no unverified linearizable response |
| T18 | Same request sequential replay | same receipt position |
| T19 | Same request concurrent replay | one effect |
| T20 | Same key changed payload | 409/no mutation |
| T21 | Competing debits | one accepted, no overdraft |
| T22 | Source missing | rejection/no effect |
| T23 | Destination missing | rejection/no effect |
| T24 | Negative amount | rejection |
| T25 | Same account | rejection |
| T26 | Cross-tenant SQL key | no cross-tenant mutation |
| T27 | Failure after debit | atomic rollback |
| T28 | Lost reply simulation | replay original receipt |
| T29 | Actual response cut | zero or one effect then stable replay |
| T30 | SQL stopped | no cache-based financial approval |
| T31 | Redis stopped | financial path independent |
| T32 | Replica disconnect | stale or unavailable per configuration |
| T33 | WAIT insufficient replica count | original write not assumed rolled back |
| T34 | Lease expiry and new owner | old release cannot delete new token |
| T35 | Stale fence | rejected |
| T36 | Duplicate job completion | one durable effect |
| T37 | Projection before apply | pending for minPosition |
| T38 | Projection after apply | exact balance and position |
| T39 | Projector rollback | inbox and checkpoint unchanged |
| T40 | Two projectors | one effect per committed position |
| T41 | Missing event | do not skip; alert |
| T42 | Projection rebuild | exact authoritative comparison |
| T43 | Same total wrong amount | independent manifest detects mismatch |
| T44 | Missing outbox | reconciliation detects |
| T45 | Restore old epoch | reject stale authority; extension test |
| T46 | External timeout | retain reservation; extension test |
| T47 | Tenant authorization | negative tests in secured extension |
| T48 | Telemetry blackout | durable effects unaffected |
| T49 | Sustained load | bounded error/latency and no integrity defect |
| T50 | Recovery after backlog | checkpoint catches up without duplicates |

T01–T15 include analytical and unit examples; T18–T44 have executable snippets or procedures with manual orchestration; T16–T17, T45–T48 require additional deployment or instrumentation. None has been run in this environment. Use Testcontainers to provision disposable SQL/Redis in CI; pin tested versions, await readiness, isolate database per test collection, dispose containers even on assertion failure. Testcontainers real-provider fixtures from Backend Guide 18 can be adapted. Architecture checks: Clocks assembly must not reference SqlClient, ASP.NET Core or Redis; financial port must not depend on cache. Example assertion `Assert.DoesNotContain(typeof(Clocks.LogicalClock).Assembly.GetReferencedAssemblies(), a => a.Name == "Microsoft.Data.SqlClient");` Extend with project dependency checks and forbidden call analyzers. Main Node single-project sample is educational, split domain/application/infrastructure in real solution.

### Test evidence and chaos protocol

1. Define hypothesis and steady-state business invariants.
2. Capture exact environment, software versions, configuration, dataset, clock sync and baseline results.
3. Introduce one bounded fault only in isolated environment; record duration, observation gaps and stop criteria.
4. Observe response status, durable receipts, postings, replica behavior and ownership.
5. Restore dependency, replay original requests, reconcile and compare against independent manifest.
6. Preserve results including failures; never convert flaky retry passes into evidence of safety.

Benchmark matrix: same workload one vs two API instances; read authority vs projection; Redis connected vs partitioned; tenant stream contention one vs multiple tenants; short vs long network delay; projection batch size 1 vs measured alternatives. Report p50/p95/p99, offered and achieved rate, business goodput, errors, unknown age, retries, CPU, memory, SQL waits and replication lag. Compare equivalent correctness semantics; a faster stale read is not equivalent to linearizable read. Use fixed datasets, warmup and repeated trials, open-loop arrival rates and dropped-iteration reporting. No measured results included.

## 10 — Production readiness checklist

- [ ] Document business invariants and authority per command.
- [ ] Define linearization/commit point and response meaning.
- [ ] Explicitly classify pending, rejected, committed and unknown.
- [ ] Define fault model including asymmetric partitions.
- [ ] Specify behavior when minority or authority unavailable.
- [ ] Document consistency per operation and read model.
- [ ] Verify session guarantees across replica changes.
- [ ] Use stable request identity and canonical payload comparison.
- [ ] Approve receipt retention and terminal rejection policy.
- [ ] Establish actor and tenant-scoped authorization.
- [ ] Verify transaction ownership and constraints.
- [ ] Prohibit direct financial writes outside authorized path.
- [ ] Persist outbox in same local transaction.
- [ ] Persist consumer effect/inbox/checkpoint atomically.
- [ ] Define event ordering and version contracts.
- [ ] Define poison event/gap recovery.
- [ ] Prevent stale leaders and workers from effects.
- [ ] Validate fencing and recovery epochs after restore.
- [ ] Use established consensus and safe membership protocols.
- [ ] Document replication acknowledgement semantics.
- [ ] Approve RPO/RTO and failover authority.
- [ ] Test backups and restoration independently of replication.
- [ ] Monitor NTP offset and synchronization source.
- [ ] Use monotonic elapsed timers for local deadlines.
- [ ] Bound retries, deadlines and concurrency fleet-wide.
- [ ] Bound queues and payloads; define admission policy.
- [ ] Protect TLS, identity and secret rotation.
- [ ] Restrict cache to approved derived representations.
- [ ] Test cache outage without financial corruption.
- [ ] Define rail idempotency and definitive outcome verification.
- [ ] Verify reservations/capture/release semantics.
- [ ] Reconcile per-instruction amounts, accounts and postings.
- [ ] Independently verify settlement and ledger completeness.
- [ ] Define SLI eligibility, SLO, SLA and error budget.
- [ ] Alert on financial mismatch independent of availability.
- [ ] Monitor lag, clocks, leases and unknown outcomes.
- [ ] Execute multi-session and partition tests.
- [ ] Execute controlled failover and chaos tests.
- [ ] Measure capacity and failure reserves.
- [ ] Approve incident runbooks and ownership.
- [ ] Retain evidence and reviewed ADRs.
- [ ] Obtain engineering, security and financial risk approval.

## 11 — Architecture Decision Record

**ADR-DS-001 — Distributed correctness before availability optimization**

Status: Proposed. Context: Phase 02's modular banking backend now needs multiple API replicas, delayed projections, regional recovery and distributed coordination. Financial authorization and settlement must preserve explicit invariants even under network failures. Physical clocks and caches cannot establish authoritative state. Design baseline is single authoritative SQL financial write boundary, replicated infrastructure only with documented and tested guarantees, and independently scalable read/worker paths.

Decision: classify every operation by consistency requirement and permitted partition behavior; use short local ACID transactions with durable identities for internal transfers; allow eventual consistency for explicitly approved derived views and provide minimum-version tokens. Use monotonic time for local intervals, UTC for audit with uncertainty, logical clocks for causal annotations only. Use established consensus/coordination mechanisms where necessary; leases require resource-side fencing. Redis is advisory and disposable. Use transactional outbox/inbox, idempotent consumers and durable Saga for external coordination. Reject or defer commands when no valid authority exists; never fabricate success. Unknown external outcomes remain unresolved until verified. Preserve independent financial reconciliation.

Alternatives: (1) Active-active last-write-wins financial writes — rejected because conflicts may destroy obligations; (2) synchronous global coordination for all operations — rejected as default due to latency and availability cost, may be required for selected invariants; (3) Redis as sole financial authority/lock — rejected because failover and stale holders are not sufficient correctness mechanisms; (4) escrow/rights — viable only with explicit risk and rights-transfer protocol; (5) custom consensus — rejected for production absent exceptional justification and formal verification.

Consequences: simpler local invariant enforcement, potential unavailable writes during partitions, per-tenant serialization hotspot in educational implementation, delayed dashboards, operational burden of reconciliation and version/epoch management. Need real identity integration, protected audit, external settlement, broker transport, HA topology, load budgets, restore/failover tests and approved financial accounting before production. Review when independent regional write requirement, RPO change, sustained contention, new regulation or topology change occurs. Owners: architecture, payments/ledger domain, platform/SRE, security, financial risk. Evidence: test matrix, fault histories, workload measurements, recovery records, reconciliation and approval.

Reusable ADR template: ID/title; status/date/owners; context and invariant; fault assumptions; alternatives; selected authority and consistency; partition behavior; acknowledgement/identity contract; latency/availability/RPO/RTO tradeoffs; security; verification; consequences; rollback; review triggers.

## 12 — Official technical references

Selected Redis and Microsoft architecture references were retrieved during authoring. Remaining links are official documentation or original publication starting points; not every link was individually opened or checked. Read version-specific documentation before implementing. The document paraphrases technical concepts and supplies original educational examples.

### Foundational papers and standards

1. Leslie Lamport, [Time, Clocks, and the Ordering of Events in a Distributed System (1978)](https://doi.org/10.1145/359545.359563).
2. Gilbert and Lynch, [Brewer's conjecture and the feasibility of consistent, available, partition-tolerant web services (2002)](https://doi.org/10.1145/564585.564601).
3. Abadi, [Consistency Tradeoffs in Modern Distributed Database System Design: CAP is Only Part of the Story (2012)](https://doi.org/10.1109/MC.2012.33).
4. Herlihy and Wing, [Linearizability: A Correctness Condition for Concurrent Objects (1990)](https://doi.org/10.1145/78969.78972).
5. Lamport, [How to Make a Multiprocessor Computer That Correctly Executes Multiprocess Programs (1979)](https://doi.org/10.1109/TC.1979.1675439).
6. Fischer, Lynch, Paterson, [Impossibility of Distributed Consensus with One Faulty Process (1985)](https://doi.org/10.1145/3149.214121).
7. Ongaro and Ousterhout, [In Search of an Understandable Consensus Algorithm (Raft)](https://raft.github.io/).
8. IETF [RFC 5905 — Network Time Protocol Version 4](https://www.rfc-editor.org/rfc/rfc5905).
9. IETF [RFC 9110 — HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110).
10. IETF [RFC 9293 — Transmission Control Protocol](https://www.rfc-editor.org/rfc/rfc9293).
11. IETF [RFC 9000 — QUIC](https://www.rfc-editor.org/rfc/rfc9000).
12. W3C [Trace Context](https://www.w3.org/TR/trace-context/).

### Microsoft architecture and implementation

13. [Azure Architecture Center — Leader Election](https://learn.microsoft.com/azure/architecture/patterns/leader-election).
14. [Saga distributed transactions pattern](https://learn.microsoft.com/azure/architecture/patterns/saga).
15. [Cloud design patterns](https://learn.microsoft.com/azure/architecture/patterns/).
16. [Minimize coordination](https://learn.microsoft.com/azure/architecture/guide/design-principles/minimize-coordination).
17. [Well-Architected reliability patterns](https://learn.microsoft.com/azure/well-architected/resiliency/reliability-patterns).
18. [Cache-aside](https://learn.microsoft.com/azure/architecture/patterns/cache-aside).
19. [Retry pattern](https://learn.microsoft.com/azure/architecture/patterns/retry).
20. [Circuit Breaker](https://learn.microsoft.com/azure/architecture/patterns/circuit-breaker).
21. [Compensating Transaction](https://learn.microsoft.com/azure/architecture/patterns/compensating-transaction).
22. [CQRS](https://learn.microsoft.com/azure/architecture/patterns/cqrs).
23. [Event Sourcing](https://learn.microsoft.com/azure/architecture/patterns/event-sourcing).
24. [Cosmos DB consistency levels](https://learn.microsoft.com/azure/cosmos-db/consistency-levels) — concrete product guarantees, not universal model definitions.
25. [.NET TimeProvider](https://learn.microsoft.com/dotnet/standard/datetime/timeprovider-overview).
26. [.NET Stopwatch](https://learn.microsoft.com/dotnet/api/system.diagnostics.stopwatch).
27. [C# lock statement](https://learn.microsoft.com/dotnet/csharp/language-reference/statements/lock).
28. [ASP.NET Core Minimal APIs](https://learn.microsoft.com/aspnet/core/fundamentals/minimal-apis/overview).
29. [HTTP resilience](https://learn.microsoft.com/dotnet/core/resilience/http-resilience).
30. [SQL Server transaction locking and row versioning](https://learn.microsoft.com/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide).
31. [SQL Server availability groups overview](https://learn.microsoft.com/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server).
32. [Availability modes](https://learn.microsoft.com/sql/database-engine/availability-groups/windows/availability-modes-always-on-availability-groups).
33. [EF Core connection resiliency](https://learn.microsoft.com/ef/core/miscellaneous/connection-resiliency).
34. [SqlClient connection pooling](https://learn.microsoft.com/sql/connect/ado-net/sql-server-connection-pooling).
35. [.NET distributed tracing](https://learn.microsoft.com/dotnet/core/diagnostics/distributed-tracing).
36. [Debug ThreadPool starvation](https://learn.microsoft.com/dotnet/core/diagnostics/debug-threadpool-starvation).
37. [ASP.NET Core integration testing](https://learn.microsoft.com/aspnet/core/test/integration-tests).

### Redis and testing

38. [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/).
39. [Redis WAIT](https://redis.io/docs/latest/commands/wait/).
40. [Redis distributed locks](https://redis.io/docs/latest/develop/clients/patterns/distributed-locks/).
41. [Testcontainers for .NET](https://dotnet.testcontainers.org/).
42. [k6 documentation](https://grafana.com/docs/k6/latest/).
43. [TLA+](https://lamport.azurewebsites.net/tla/tla.html).

**Validation status:** Markdown structure, section count and fence pairing checked mechanically. C# compilation, SQL execution, Docker/Redis replication experiments, Mermaid rendering, network fault tests, benchmarks and runtime tests not performed in the authoring environment (SDK and Docker unavailable). All numeric examples are analytic or expected outcomes, not empirical results. The API and SQL lab are a deliberately small teaching fixture; not a production consensus, replication, authentication, external settlement, or HA implementation.
