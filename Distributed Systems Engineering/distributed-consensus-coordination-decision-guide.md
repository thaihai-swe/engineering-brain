# Distributed Consensus & Coordination Decision Guide

**Phase 03 — Distributed Systems Engineering · Guide 04 / 18**  
**Baseline:** C# 14, .NET 10, ASP.NET Core 10, SQL Server 2022 (compatibility 160), Redis; educational crash-fault simulations, not a production consensus implementation.  
**Status:** proposed engineering guidance; 9 December 2026.

Companion reading: [Fundamentals](distributed-systems-fundamentals-decision-guide.md), [Communication](distributed-communication-network-protocols-decision-guide.md), [Replication](distributed-data-replication-consistency-decision-guide.md), [Backend capstone](backend-enterprise-reference-architecture-decision-guide.md), [Background jobs](backend-background-jobs-scheduling-decision-guide.md).

## 01 — Core principles and mental models

Consensus is agreement on a value or ordered sequence despite failures. Coordination uses that agreement to allocate authority, publish configuration or serialize decisions. Replication alone copies data; it does not establish which copy is authoritative. A lock is not a transaction, an election is not a commit, and a lease is not evidence that an old owner has stopped running.

### Properties and assumptions

| Property | Meaning | Failure example |
|---|---|---|
| Agreement | No two correct participants decide different values for the same instance | Two leaders commit incompatible transfers at index 7 |
| Validity | Decision satisfies the protocol's specified proposal validity rule | Inventing a value never proposed (under simple crash consensus validity) |
| Integrity | A participant decides at most once per instance | Rewriting a decided slot |
| Termination | Correct participants eventually decide under stated progress assumptions | Endless elections |
| Safety | No forbidden execution prefix occurs | Two incompatible committed histories |
| Liveness | Desired progress eventually happens under stated assumptions | Majority reachable but no stable leader |

Validity has different formal definitions in Byzantine protocols; application authorization is additional. Consensus on an invalid business instruction does not make it valid. A replicated state machine must execute the same deterministic transition on the same initial state and ordered inputs. External calls, randomness, clock reads and generated IDs must be captured as explicit inputs or handled outside deterministic application.

**FLP:** in a fully asynchronous deterministic message-passing model with even one possible crash, no consensus algorithm guarantees termination in every admissible execution. This is not a statement that practical consensus is impossible. Randomization or eventual timing assumptions permit progress without relaxing safety. Partial synchrony (Dwork, Lynch, Stockmeyer) allows bounds that become effective after an unknown stabilization time, or bounds that exist but are unknown. After stabilization and with a healthy quorum, elections can stabilize. Before then, timeouts are suspicions, not proof of death.

Failure detectors: completeness concerns eventually suspecting failed participants; accuracy concerns avoiding false suspicions of correct participants. An eventually perfect detector can make mistakes before stabilization. Heartbeats observe reachability from one viewpoint. GC pauses, disk stalls, asymmetric partitions and scheduler delay look like crashes. Phi accrual detectors estimate suspicion from interarrival distributions, not a certainty of failure. Never promote a financial writer solely because a heartbeat timed out.

| Model | Fault | Typical quorum requirement |
|---|---|---|
| Crash-stop | Node halts permanently | Majority of fixed N; N >= 2f+1 for f crashes |
| Crash-recovery | Node restarts with durable protocol state | Same majority arithmetic, plus persistence assumptions |
| Byzantine | Arbitrary or malicious behavior | Classical partially synchronous PBFT-style N >= 3f+1, commit quorums 2f+1 under that model |

TLS authenticates peers but does not make Raft Byzantine tolerant. Byzantine quorum intersection contains at least f+1 members when N=3f+1, so at least one is honest; signatures, protocol phases and view changes still matter. Do not generalize these bounds to every network or cryptographic model.

```mermaid
flowchart LR
 A[Client proposal] --> L[Leader or proposer]
 L --> Q[Protocol quorum]
 Q --> C[Committed decision]
 C --> S[Deterministic state machine]
 S --> R[Durable application receipt]
 R --> A
```

## 02 — Architecture and internal mechanisms

### Paxos and Multi-Paxos

Single-decree Paxos uses proposers, acceptors and learners (roles may coexist). Ballot identifiers must be globally unique and ordered, e.g. counter plus node ID. Acceptors durably remember highest promise and accepted ballot/value before acknowledging. Phase 1: proposer asks a majority to promise not to accept lower ballots, obtaining previous accepted values. It must select the highest accepted ballot's value among replies, or its own proposal if none. Phase 2: acceptors accept a proposal if its ballot is not below their promise. A majority accepting the same proposal chooses the value; learners may discover it later. A chosen value survives future successful ballots by intersection and adoption, not by timestamps. Competing proposers can repeatedly preempt one another; stable leadership improves progress.

Worked example N=3: A and B accept `(7, debit K)`; C never receives it. New proposer at ballot 8 obtains promises from B and C. B reports `(7,K)`; new proposer must carry K, not its preferred debit J. Even if the old client never got a reply, K may already be chosen. Application receipt lookup is necessary.

Multi-Paxos repeats consensus per log slot, amortizing phase 1 under stable leadership with an appropriate ballot protocol. Recover gaps and previously accepted values before application; do not execute slot 9 ahead of unknown slot 8. Flexible Paxos uses cross-phase intersection rather than requiring every pair of same-phase quorums to intersect, with different recovery/availability trade-offs; use published protocol, not arbitrary quorum tuning.

```mermaid
sequenceDiagram
 participant P as Proposer
 participant A as Acceptor A
 participant B as Acceptor B
 participant C as Acceptor C
 P->>A: Prepare ballot 8
 P->>B: Prepare ballot 8
 A-->>P: Promise, accepted 7 K
 B-->>P: Promise, none
 P->>A: Accept 8 K
 P->>C: Accept 8 K
 A-->>P: Accepted
 C-->>P: Accepted
 Note over P,C: Majority chooses K
```

### Raft

Raft organizes consensus around election, replication and safety. Persistent state: currentTerm, votedFor, log entries (term/index/command). Volatile state: commitIndex and lastApplied; leader maintains nextIndex and matchIndex per follower. Snapshot metadata and application durability must support consistent restart. A follower receiving a higher term steps down (or updates its term); candidates increment term, vote for themselves, send RequestVote. Each node votes once per term, granting only to a candidate with an at-least-as-up-to-date log: compare last term first, then last index. Majority elects leader. Randomized election timeouts reduce simultaneous campaigns. Pre-vote and check-quorum are useful implementation extensions, not substitutes for the voting rules.

AppendEntries carries previous index and term, entries and leader commit. Follower rejects mismatching prefix, leader backs up nextIndex (conflict hints optimize). On valid append, divergent **uncommitted** suffix is replaced; matching entries remain. Heartbeats carry no new entries but still establish leader contact. Leader may advance commit by majority replication of an entry from its **current term**; earlier entries become committed through that prefix. Followers advance commit to the minimum of leader commit and last index established by that append; apply in order. Never use mere majority presence of a prior-term entry as sufficient direct commit proof. Leader completeness follows from election restriction and commit rules. A successful response must correspond to the required application durability, not merely receipt of AppendEntries.

```mermaid
stateDiagram-v2
 [*] --> Follower
 Follower --> Candidate: election timeout
 Candidate --> Leader: majority votes
 Candidate --> Candidate: new election term
 Candidate --> Follower: valid leader contact or higher term
 Leader --> Follower: higher term
```

```mermaid
sequenceDiagram
 participant U as Client
 participant L as Leader term 5
 participant F as Follower 1
 participant G as Follower 2
 U->>L: command K
 Note over L: persist entry 12 term 5
 L->>F: AppendEntries prev 11
 L->>G: AppendEntries prev 11
 F-->>L: persisted 12
 Note over L: majority including self; commit 12
 Note over L: apply 12, record result
 L-->>U: receipt K
 L->>F: leaderCommit 12
 L->>G: leaderCommit 12
```

#### Worked log repair

Leader log `(1,t1),(2,t2),(3,t4)`; follower `(1,t1),(2,t2),(3,t3),(4,t3)`. Append with prev=(3,t4) fails. Retry prev=(2,t2), entry=(3,t4) succeeds and truncates conflicting suffix. If follower had committed index 3 with term 3 this would violate protocol safety; treat as corruption, not routine repair. A leader in term 4 committing index 3 can commit the prefix. A follower's disk acknowledgement is distinct from application visibility.

#### Snapshots and compaction

Take consistent application snapshot through lastApplied, include lastIncludedIndex/Term, configuration and deduplication state. Persist snapshot atomically with recovery metadata before deleting prefix; retain needed suffix. Lagging follower whose nextIndex precedes retained log needs InstallSnapshot; verify checksum, authenticate sender, install atomically and replay suffix only if boundary matches. Do not compact receipts before the supported replay horizon. Snapshot transfer competes with heartbeats and normal replication; throttle and retain enough logs for ordinary recovery. Snapshot/restore into a new cluster creates an authority transition; a revision or term alone may regress across disaster recovery.

#### Membership and joint consensus

For fixed membership N, q=floor(N/2)+1. For any two subsets of sizes a,b, minimum intersection max(0,a+b-N). Changing membership directly can produce disjoint majorities: old {A,B,C}, new {C,D,E}; {A,B} and {D,E} never meet. Joint configuration requires separate majorities of old and new sets, followed by committing the final configuration using the protocol's transition rules. Add learners, catch them up before voting, serialize configuration changes, never remove failed nodes by editing local files independently. Different Raft implementations use different safe reconfiguration protocols; follow their supported APIs.

```mermaid
flowchart LR
 O[Old ABC] --> J[Joint ABC and CDE]
 J --> N[New CDE]
 J --> X[Require two old and two new votes]
```

#### Linearizable reads

A leader label does not establish current authority. A partitioned old leader can serve stale local state. A log-based read can be ordered through consensus. ReadIndex-style read: establish current-term commitment, confirm leadership with quorum for a read context, obtain safe read index, wait until local application reaches it, then read consistent state. A follower can request a safe index from leader and wait to apply it. A lease read avoids some quorum exchanges only with protocol-specific timing bounds and carefully defined lease renewal and election behavior. Wall-clock expiry by itself is insufficient. A serializable/local read in etcd terminology can be stale; this terminology is not SQL transaction isolation. Watches are not linearizable reads; reconnect from revision and resync after compaction.

### Zab and coordination systems

ZooKeeper Atomic Broadcast (Zab) provides primary-order broadcast with discovery, synchronization and broadcast phases, using epochs and zxids (epoch/counter ordering). A new primary synchronizes history before broadcasting. ZooKeeper exposes hierarchical znodes, versions, ephemeral nodes tied to sessions, sequential nodes and watches. Lock recipe: create ephemeral sequential contender, list children, own if lowest; otherwise watch predecessor, recheck after notification/session events. Ordinary reads can be stale; use documented synchronization semantics and do not claim every read linearizable. Watches are signals, not durable queues.

etcd uses Raft for ordered KV operations. Compare-and-swap transactions can condition a write on key creation/modification revision or value; lease ties lifetime to keys. Use documented lock/election recipes and verify ownership at the protected resource. Revision is useful as an ordered token within a continuous cluster history, not a universal cross-restore epoch. Watch delivery can lag; compacted revision requires a fresh snapshot and resumed watch. Consul uses Raft among servers for authoritative state, gossip for membership/health dissemination, sessions and KV acquire/release for advisory coordination. Default/consistent/stale read modes have distinct guarantees; gossip health is not a quorum decision. Consul session invalidation and lock-delay reduce overlap, not an external resource fence.

### Locks, leases and fencing

A distributed mutex is a protocol promise about admission. A lease expires under the service's rules; a paused client may still execute after expiry. Random ownership token prevents accidentally releasing another owner's lock, but cannot order holders. A fencing token is monotonically increasing in the protected resource's authority scope. Resource rejects stale tokens atomically with mutation. For one-time jobs, check exact current owner/fence, lease validity and durable completion identity; for repeated writes use fence plus per-operation identity/sequence. Merely checking fence in application before a remote mutation is a TOCTOU race.

```mermaid
sequenceDiagram
 participant A as Worker A
 participant B as Worker B
 participant S as SQL authority
 A->>S: claim fence 41
 Note over A: paused beyond lease
 B->>S: claim fence 42
 A->>S: complete fence 41
 S-->>A: reject stale fence
 B->>S: complete fence 42
 S-->>B: commit once
```

Redis single-instance lock: SET key random-token NX PX ttl; release via compare-and-delete Lua. Async primary replication can lose lock before promotion. Redlock attempts acquisition on majority of independent Redis masters within TTL, subtracts elapsed time/drift allowance, releases partial acquisitions, and assumes bounded timing for mutual exclusion during validity interval. Debate: timing bounds, process pauses, partitions, persistence/restart and lack of inherent monotonic fences make it unsuitable as sole correctness boundary for irreversible money movement. Even a consensus-backed lease needs external fencing. Use Redis as advisory duplicate-work suppression; never substitute it for SQL transaction guards. Resource-side token enforcement must survive recovery and restore; a durable authority epoch must advance using a non-regressing control plane before reopening writes after data-loss recovery.

### Split brain and scheduling

Split brain means competing authorities can act on the same resource. Quorum leadership prevents incompatible protocol commits under assumptions, but stale external side effects can still occur. Use single write routing, authenticated authority, fencing, durable idempotency and controlled promotion. Distributed scheduling separates schedule occurrence identity `(tenant, business date, schedule version)` from execution attempts; store occurrence durably, claim with lease, renew if needed, complete with fence and business effects in one transaction. Avoid using distributed locks for every HTTP request or treating lock expiry as completion.

## 03 — Capability comparison matrices

| Protocol | Main abstraction | Fault model | Progress mechanism | Typical use |
|---|---|---|---|---|
| Paxos | Single decision | Crash | Stable proposer, quorum | Foundation |
| Multi-Paxos | Ordered slots | Crash | Amortized prepare | Replicated log |
| Raft | Replicated log | Crash | Elected leader | KV/configuration |
| Zab | Primary-order broadcast | Crash | Epoch recovery | ZooKeeper |
| PBFT family | Replicated state | Byzantine | View change and authenticated quorums | Adversarial trust domains |

| Mechanism | Scope | Safe external money mutation alone? | Trade-off |
|---|---|---|---|
| SQL transaction + conditional DML | One DB | Yes for modeled local invariants | Shared authoritative store |
| SQL transaction-owned application lock | DB resource namespace | Only with correct transaction and data guards | Lock contention |
| etcd transaction | etcd KV | No | Strong metadata coordination |
| ZooKeeper ephemeral sequential lock | Session/ensemble | No | Watch and session management |
| Consul session lock | Consul KV | No | Discovery integration |
| Redis NX lease | One instance | No | Cheap advisory lease |
| Redlock | Independent instances | No | Timing assumptions and multiple round trips |
| Fenced SQL claim | Job and SQL effect | Yes within modeled DB boundary | Durable ownership and contention |

| Read path | Freshness | Cost |
|---|---|---|
| Local follower read | May lag | Low |
| ReadIndex + apply barrier | Linearizable under protocol | Quorum RTT + lag |
| Leader lease read | Protocol-defined | Lower RTT, stronger timing assumptions |
| Log-ordered read | Consensus order | Log write/commit overhead |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Need coordinate work] --> B{Effect in one SQL DB?}
 B -->|Yes| C[Use local transaction and constraints]
 B -->|No| D{Need shared configuration or election?}
 D -->|Yes| E[Use supported consensus service]
 D -->|No| F{Only duplicate work cost?}
 F -->|Yes| G[Advisory lease with TTL]
 F -->|No| H[Durable workflow and resource fencing]
 E --> H
 H --> I[Idempotent effect and reconciliation]
```

Start with the invariant, not a preferred lock service. If two accounts and their postings reside in the same transaction, conditional SQL is simpler than external distributed locking. Use etcd/ZooKeeper/Consul for configuration, membership or control-plane coordination only where operational ownership exists. If an external provider cannot enforce fences, use its stable idempotency reference and status verification; if neither exists, automatic retry may be unsafe. For independent regional authority, partition by ownership or preallocated rights, not by uncoordinated balance copies.

Selection checklist: fault model; consistency target; quorum placement across failure domains; durability of promises/log; membership procedure; clock assumptions; effect boundary; replay contract; recovery epoch; operator skills; latency and throughput budgets. Reject any design lacking a documented response to ambiguous commit.

## 05 — Practical implementation examples and laboratories

### Lab A — Environment and deterministic simulation contract

Use disposable local environment only. .NET 10 SDK, SQL Server 2022 Developer for nonproduction, Redis 7+, optional Docker, etcdctl and k6. Apple Silicon users should use a supported remote x64 SQL Server host rather than assume SQL Server Linux containers are supported natively on ARM. Use pinned approved image digests and packages in actual CI; commands below are illustrative setup, no package versions verified. Never expose these endpoints or passwords publicly.

```bash
mkdir ConsensusLab && cd ConsensusLab
dotnet new sln -n ConsensusLab
dotnet new classlib -n Sim -f net10.0
dotnet new web -n Node -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Sim Node Tests
dotnet add Tests reference Sim
dotnet add Node package Microsoft.Data.SqlClient
dotnet add Node package StackExchange.Redis
```

Simulation uses deterministic delivery chosen by test harness, no sleeping, fixed identities, bounded small state space. Separate simulator from production code. For a full protocol exercise model network queue of messages with sender/receiver/term, drop/duplicate/delay/reorder, disk state, crash/restart and virtual ticks. Safety assertion after each event; liveness only under stable connectivity and fair delivery. Save seed and event schedule on failure. The following labs implement selected protocol kernels, not a complete networked Raft/Paxos implementation.

### Lab B — Single-decree Paxos deterministic kernel

`Sim/Paxos.cs` (single-threaded scheduler, integer ballots uniquely allocated by harness, in-memory acceptor state represents simulated durable storage; no actual disk/network). Proposer must not reuse a ballot with another value.

```csharp
namespace Sim;
public sealed record Accepted(long Ballot, string Value);
public sealed class Acceptor
{
    public long Promised { get; private set; } = -1;
    public Accepted? Last { get; private set; }
    public (bool Ok, Accepted? Prior) Prepare(long ballot)
    {
        if (ballot < Promised) return (false, null);
        Promised = ballot;
        return (true, Last);
    }
    public bool Accept(long ballot, string value)
    {
        if (ballot < Promised) return false;
        if (Last is { } old && old.Ballot == ballot && old.Value != value)
            throw new InvalidOperationException("Ballot reused");
        Promised = ballot;
        Last = new(ballot, value);
        return true;
    }
}
public static class PaxosRound
{
    public static string? Run(Acceptor[] nodes, long ballot, string proposed,
        int[] prepareReachable, int[] acceptReachable)
    {
        int q = nodes.Length / 2 + 1;
        var replies = prepareReachable.Distinct()
            .Select(i => nodes[i].Prepare(ballot)).Where(x => x.Ok).ToArray();
        if (replies.Length < q) return null;
        string value = replies.Select(x => x.Prior).OfType<Accepted>()
            .OrderByDescending(x => x.Ballot).FirstOrDefault()?.Value ?? proposed;
        return acceptReachable.Distinct().Count(i => nodes[i].Accept(ballot, value)) >= q
            ? value : null;
    }
}
```

```csharp
using Sim;
using Xunit;
public class PaxosTests
{
    [Fact] public void ChosenValueSurvivesLeaderLoss()
    {
        Acceptor[] a = [new(), new(), new()];
        Assert.Equal("K", PaxosRound.Run(a, 7, "K", [0,1], [0,1]));
        Assert.Equal("K", PaxosRound.Run(a, 8, "J", [1,2], [1,2]));
        Assert.False(a[1].Accept(7, "K"));
    }
    [Fact] public void MinorityCannotChoose()
    {
        Acceptor[] a = [new(),new(),new()];
        Assert.Null(PaxosRound.Run(a, 1, "K", [0], [0]));
    }
    [Fact] public void ExhaustiveMajorityPairsPreserveDecision()
    {
        int[][] qs = [[0,1],[0,2],[1,2]];
        foreach (var first in qs)
        foreach (var second in qs)
        {
            Acceptor[] a = [new(),new(),new()];
            Assert.Equal("K", PaxosRound.Run(a, 1, "K", first, first));
            Assert.Equal("K", PaxosRound.Run(a, 2, "J", second, second));
        }
    }
}
```

Test additional schedules: phase-2 minority acceptance followed by different higher ballot; lost chosen response; old ballot delayed after higher promise; restart preserving promise and accepted state; deliberately erase promise to demonstrate why disk matters. This kernel does not implement learner notification, retransmission, adversarial validation or liveness. Null means no quorum confirmation, not proof no value accepted.

### Lab C — Raft election/log/commit and joint-quorum simulator

`Sim/RaftKernel.cs`. The harness supplies legitimate messages from an elected leader; this is a kernel, not a standalone consensus service. Index zero is sentinel; no snapshots in kernel. Persistent fields modeled in memory. All calls serialized by scheduler.

```csharp
namespace Sim;
public sealed record Entry(long Term, string Command);
public sealed class RaftNode
{
    public long Term { get; private set; }
    public int? VotedFor { get; private set; }
    public List<Entry> Log { get; } = [new(0, "sentinel")];
    public int Commit { get; private set; }
    private void Observe(long term)
    {
        if (term > Term) { Term = term; VotedFor = null; }
    }
    public bool Vote(long term, int candidate, long lastTerm, int lastIndex)
    {
        Observe(term);
        if (term != Term || (VotedFor is not null && VotedFor != candidate)) return false;
        var localTerm = Log[^1].Term;
        if (lastTerm < localTerm || (lastTerm == localTerm && lastIndex < Log.Count-1))
            return false;
        VotedFor = candidate;
        return true;
    }
    public bool Append(long term, int prev, long prevTerm, Entry[] entries, int leaderCommit)
    {
        Observe(term);
        if (term != Term || prev < 0 || prev >= Log.Count || Log[prev].Term != prevTerm)
            return false;
        for (int j=0; j<entries.Length; j++)
        {
            int i=prev+j+1;
            if (i<Log.Count && Log[i].Term != entries[j].Term)
            {
                if (i<=Commit) throw new InvalidOperationException("Committed conflict");
                Log.RemoveRange(i, Log.Count-i);
            }
            if (i==Log.Count) Log.Add(entries[j]);
            else if (Log[i] != entries[j]) throw new InvalidOperationException("Invalid history");
        }
        Commit=Math.Max(Commit, Math.Min(leaderCommit,prev+entries.Length));
        return true;
    }
}
public static class Quorum
{
    public static bool Majority(IEnumerable<int> members, IEnumerable<int> votes)
    {
        var m=members.ToHashSet();
        return m.Count>0 && m.Intersect(votes).Count()>=m.Count/2+1;
    }
    public static bool Joint(int[] oldMembers,int[] newMembers,int[] votes) =>
        Majority(oldMembers,votes) && Majority(newMembers,votes);
    public static int AdvanceCommit(IReadOnlyList<Entry> log,long term,int current,
        int[] matchIndexes)
    {
        // matchIndexes: one entry per configured voter, including leader's durable index.
        for(int i=log.Count-1;i>current;i--)
            if(log[i].Term==term && matchIndexes.Count(x=>x>=i)>=matchIndexes.Length/2+1)
                return i;
        return current;
    }
}
```

```csharp
using Sim;
using Xunit;
public class RaftTests
{
    [Fact] public void VoteOnlyOnceAndRejectStaleLog()
    {
        var n=new RaftNode();
        Assert.True(n.Append(2,0,0,[new(2,"K")],0));
        Assert.False(n.Vote(3,1,1,99));
        Assert.True(n.Vote(3,2,2,1));
        Assert.False(n.Vote(3,3,2,1));
    }
    [Fact] public void RepairUncommittedSuffix()
    {
        var n=new RaftNode();
        Assert.True(n.Append(3,0,0,[new(1,"A"),new(3,"old")],1));
        Assert.False(n.Append(4,2,4,[],1));
        Assert.True(n.Append(4,1,1,[new(4,"new")],2));
        Assert.Equal("new",n.Log[2].Command);
        Assert.Equal(2,n.Commit);
    }
    [Fact] public void CurrentTermCommitRule()
    {
        Entry[] log=[new(0,""),new(2,"old"),new(4,"noop")];
        Assert.Equal(0,Quorum.AdvanceCommit(log,4,0,[2,1,1]));
        Assert.Equal(2,Quorum.AdvanceCommit(log,4,0,[2,2,1]));
    }
    [Fact] public void JointRequiresBothMajorities()
    {
        Assert.False(Quorum.Joint([0,1,2],[2,3,4],[0,1]));
        Assert.False(Quorum.Joint([0,1,2],[2,3,4],[3,4]));
        Assert.True(Quorum.Joint([0,1,2],[2,3,4],[1,2,3]));
    }
}
```

Extend with deterministic event queue: schedule election A term 1, deliver vote responses from A/B, isolate A, elect B/C term 2, append K to B/C, deliver delayed term-1 append to C and assert rejection; heal A and repair suffix. Record committed histories; compare common committed prefixes across all nodes at every event. Model crash recovery with copies of persistent fields, not fresh nodes. This skeleton omits full election orchestration, message correlation, commit propagation, apply state machine, snapshot installation, joint configuration state, ReadIndex and durable storage; do not deploy it. A property test of a kernel is not a proof of full protocol correctness.

### Lab D — SQL-authoritative settlement job and fence

The executable teaching boundary is a single SQL database, not an implementation of consensus. All API replicas use the same writable primary. Seed two accounts and a durable settlement obligation. The job's immutable instruction is the deduplication identity. Use integer SGD minor units (no exchange rates or fees). Production entitlements, external clearing, full accounting, restore epochs and HA provisioning are outside this lab. Execute in a fresh disposable database via SSMS or sqlcmd; never use these fault switches in production.

```sql
CREATE DATABASE ConsensusDecisionLab;
GO
ALTER DATABASE ConsensusDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE ConsensusDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 OpeningMinor bigint NOT NULL CHECK(OpeningMinor>=0),
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Job(
 TenantId int NOT NULL, JobId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 1000000000),
 State char(1) NOT NULL DEFAULT 'R' CHECK(State IN('R','L','S','D')),
 DueUtc datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
 Owner uniqueidentifier NULL, LeaseUntil datetime2(7) NULL,
 Fence bigint NOT NULL DEFAULT 0 CHECK(Fence>=0),
 Attempt int NOT NULL DEFAULT 0 CHECK(Attempt>=0),
 CONSTRAINT PK_Job PRIMARY KEY(TenantId,JobId),
 CONSTRAINT CK_Different CHECK(SourceId<>DestinationId),
 CONSTRAINT FK_Job_Source FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account,
 CONSTRAINT FK_Job_Dest FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account);
CREATE INDEX IX_Job_Due ON dbo.Job(TenantId,State,DueUtc,JobId);
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, JobId uniqueidentifier NOT NULL,
 Fence bigint NOT NULL, CompletedUtc datetime2(7) NOT NULL,
 PRIMARY KEY(TenantId,JobId),
 FOREIGN KEY(TenantId,JobId) REFERENCES dbo.Job);
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, JobId uniqueidentifier NOT NULL,
 AccountId int NOT NULL, SignedMinor bigint NOT NULL CHECK(SignedMinor<>0),
 PRIMARY KEY(TenantId,JobId,AccountId),
 FOREIGN KEY(TenantId,JobId) REFERENCES dbo.Receipt,
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account);
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, JobId uniqueidentifier NOT NULL,
 EventId uniqueidentifier NOT NULL UNIQUE, CreatedUtc datetime2(7) NOT NULL,
 PRIMARY KEY(TenantId,JobId), FOREIGN KEY(TenantId,JobId) REFERENCES dbo.Receipt);
INSERT dbo.Account VALUES(1,1,100000,100000),(1,2,50000,50000),
 (2,1,100000,100000),(2,2,50000,50000);
INSERT dbo.Job(TenantId,JobId,SourceId,DestinationId,AmountMinor)
VALUES(1,'00000000-0000-0000-0000-000000000001',1,2,12500);
GO
CREATE OR ALTER PROCEDURE dbo.ClaimJob
 @TenantId int,@JobId uniqueidentifier,@Owner uniqueidentifier,@LeaseSeconds int=15
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)<>0 THROW 51000,'Transaction ownership',1;
 IF @Owner IS NULL OR @LeaseSeconds IS NULL OR @LeaseSeconds NOT BETWEEN 1 AND 300
  THROW 51001,'Invalid lease',1;
 DECLARE @state char(1),@until datetime2(7),@due datetime2(7),@fence bigint,@attempt int;
 BEGIN TRY
  BEGIN TRAN;
  SELECT @state=State,@until=LeaseUntil,@due=DueUtc,@fence=Fence,@attempt=Attempt
   FROM dbo.Job WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND JobId=@JobId;
  DECLARE @now datetime2(7)=SYSUTCDATETIME(); -- sample AFTER waiting for row lock
  IF @state IS NULL THROW 51002,'Missing job',1;
  IF NOT (@state='R' AND @due<=@now OR @state='L' AND @until<=@now)
   THROW 51003,'Not eligible',1;
  IF @attempt>=5
  BEGIN
   UPDATE dbo.Job SET State='D',Owner=NULL,LeaseUntil=NULL WHERE TenantId=@TenantId AND JobId=@JobId;
   COMMIT;
   SELECT CAST(NULL AS bigint) AS Fence,CAST(NULL AS datetime2(7)) AS LeaseUntil,'Dead' AS State;
   RETURN;
  END;
  SET @fence=@fence+1; SET @until=DATEADD(second,@LeaseSeconds,@now);
  UPDATE dbo.Job SET State='L',Owner=@Owner,Fence=@fence,LeaseUntil=@until,Attempt=Attempt+1
   WHERE TenantId=@TenantId AND JobId=@JobId;
  COMMIT;
  SELECT @fence AS Fence,@until AS LeaseUntil,'Leased' AS State;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK; THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.CompleteJob
 @TenantId int,@JobId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint,@FailAfterDebit bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)<>0 THROW 51000,'Transaction ownership',1;
 IF @Owner IS NULL OR @Fence IS NULL OR @Fence<=0 THROW 51001,'Invalid owner',1;
 DECLARE @state char(1),@actualOwner uniqueidentifier,@actualFence bigint,@until datetime2(7),
  @src int,@dst int,@amount bigint,@lo int,@hi int,@dummy bigint;
 BEGIN TRY
  BEGIN TRAN;
  SELECT @state=State,@actualOwner=Owner,@actualFence=Fence,@until=LeaseUntil,
   @src=SourceId,@dst=DestinationId,@amount=AmountMinor
   FROM dbo.Job WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND JobId=@JobId;
  IF @state IS NULL THROW 51002,'Missing job',1;
  -- Idempotent replay only for the original successful holder; separate authorized lookup for others.
  IF @state='S' AND @actualFence=@Fence AND @actualOwner=@Owner
  BEGIN
   COMMIT;
   SELECT JobId,Fence,CompletedUtc FROM dbo.Receipt WHERE TenantId=@TenantId AND JobId=@JobId;
   RETURN;
  END;
  IF @state<>'L' OR @actualFence<>@Fence OR @actualOwner IS NULL OR @actualOwner<>@Owner
   OR @until IS NULL OR @until<=SYSUTCDATETIME() THROW 51004,'Stale ownership',1;
  SET @lo=CASE WHEN @src<@dst THEN @src ELSE @dst END;
  SET @hi=CASE WHEN @src<@dst THEN @dst ELSE @src END;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND AccountId=@lo;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND AccountId=@hi;
  -- Recheck time after account contention. Holding job lock prevents re-claim until commit.
  IF @until<=SYSUTCDATETIME() THROW 51004,'Lease expired while waiting',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@amount
   WHERE TenantId=@TenantId AND AccountId=@src AND BalanceMinor>=@amount;
  IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
  IF @FailAfterDebit=1 THROW 51006,'Injected rollback',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@amount
   WHERE TenantId=@TenantId AND AccountId=@dst;
  IF @@ROWCOUNT<>1 THROW 51007,'Missing destination',1;
  INSERT dbo.Receipt VALUES(@TenantId,@JobId,@Fence,SYSUTCDATETIME());
  INSERT dbo.Posting VALUES(@TenantId,@JobId,@src,-@amount),(@TenantId,@JobId,@dst,@amount);
  INSERT dbo.Outbox VALUES(@TenantId,@JobId,NEWID(),SYSUTCDATETIME());
  UPDATE dbo.Job SET State='S' WHERE TenantId=@TenantId AND JobId=@JobId;
  COMMIT;
  SELECT JobId,Fence,CompletedUtc FROM dbo.Receipt WHERE TenantId=@TenantId AND JobId=@JobId;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK; THROW;
 END CATCH
END;
GO
```

Completion holds the same job lock as claim; even if wall time crosses expiry after final check, a competing holder cannot acquire the job until commit. This is a SQL serialization guarantee, not a hard real-time deadline. Clock jumps can shorten/extend eligibility; safety relies on current fence and serialized effect, not perfect clocks. Fence is per job, not globally unique. Job identity is immutable and never reused. Recreating a deleted job or restoring an older backup can regress the fence; production must introduce a non-regressing recovery epoch and reject previous-epoch requests. The example does not implement that control plane. No external payment rail may be called inside this SQL transaction. `D` means exhausted technical claims, not proof an external payment failed. Insufficient funds currently leaves job leased until expiry; production should record a classified business rejection with owner validation and explicit review/redrive policy. No lease renew or automatic polling is implemented in core; add a guarded renew operation only while current lease is unexpired, same owner/fence and job lock held. Restrict application principal to EXECUTE on procedures and authorized read views; fixture admin owns schema and fault injection. Do not grant direct UPDATE to workers.

### Lab E — Two ASP.NET Core nodes and advisory Redis lease

`Node/Program.cs`: loopback-only test host, fixed tenant 1 and trusted test callers. Owner ID is a per-attempt random UUID, not a security credential. Production use authenticated workload identity and resource authorization; never let clients set tenant, fence or fault switches without policy. Configure `ConnectionStrings__Bank` using local user secrets/environment; SQL connection encryption and trust configuration must match approved server certificates. Use `Microsoft.Data.SqlClient` and parameterized calls. No EF tracking is necessary for commands. Explicit cancellation can stop waiting without proving rollback.

```csharp
using System.Data;
using Microsoft.Data.SqlClient;
using StackExchange.Redis;
var builder=WebApplication.CreateBuilder(args);
var cs=builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Bank connection required");
builder.Services.AddSingleton(new Store(cs));
var app=builder.Build();
app.MapPost("/jobs/{id:guid}/claim", async (Guid id, Claim input, Store db, CancellationToken ct) =>
{
    try { return Results.Ok(await db.Claim(id,input.Owner,ct)); }
    catch(SqlException e) when(e.Number is 51002 or 51003 or 51001)
    { return Results.Problem(statusCode:e.Number==51002?404:409,title:"Claim rejected"); }
    catch(SqlException) { return Results.Problem(statusCode:503,title:"Claim outcome unknown"); }
});
app.MapPost("/jobs/{id:guid}/complete", async (Guid id, Completion input, Store db,CancellationToken ct) =>
{
    try { return Results.Ok(await db.Complete(id,input,ct)); }
    catch(SqlException e) when(e.Number is 51002 or 51004 or 51005 or 51001)
    { return Results.Problem(statusCode:e.Number==51002?404:409,title:"Completion rejected"); }
    catch(SqlException) { return Results.Problem(statusCode:503,title:"Verify durable outcome"); }
});
app.MapGet("/jobs/{id:guid}",async (Guid id,Store db,CancellationToken ct)=>
{
    var receipt=await db.Read(id,ct);
    return receipt is null?Results.NotFound():Results.Ok(receipt);
});
app.Run();
public record Claim(Guid Owner);
public record Completion(Guid Owner,long Fence);
public record Lease(long? Fence,DateTime? LeaseUntil,string State);
public record Receipt(Guid JobId,long Fence,DateTime CompletedUtc);
public sealed class Store(string cs)
{
    private async Task<SqlConnection> Open(CancellationToken ct)
    {
        var c=new SqlConnection(cs);
        try { await c.OpenAsync(ct); return c; }
        catch { await c.DisposeAsync(); throw; }
    }
    private static SqlCommand Proc(SqlConnection c,string name,Guid id)
    {
        var cmd=new SqlCommand(name,c){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
        cmd.Parameters.Add("@JobId",SqlDbType.UniqueIdentifier).Value=id;
        return cmd;
    }
    public async Task<Lease> Claim(Guid id,Guid owner,CancellationToken ct)
    {
        await using var c=await Open(ct);
        await using var cmd=Proc(c,"dbo.ClaimJob",id);
        cmd.Parameters.Add("@Owner",SqlDbType.UniqueIdentifier).Value=owner;
        await using var r=await cmd.ExecuteReaderAsync(ct);
        if(!await r.ReadAsync(ct)) throw new InvalidOperationException("Missing claim result");
        return new(r.IsDBNull(0)?null:r.GetInt64(0),r.IsDBNull(1)?null:r.GetDateTime(1),r.GetString(2));
    }
    public async Task<Receipt> Complete(Guid id,Completion input,CancellationToken ct)
    {
        await using var c=await Open(ct);
        await using var cmd=Proc(c,"dbo.CompleteJob",id);
        cmd.Parameters.Add("@Owner",SqlDbType.UniqueIdentifier).Value=input.Owner;
        cmd.Parameters.Add("@Fence",SqlDbType.BigInt).Value=input.Fence;
        await using var r=await cmd.ExecuteReaderAsync(ct);
        if(!await r.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt");
        return new(r.GetGuid(0),r.GetInt64(1),r.GetDateTime(2));
    }
    public async Task<Receipt?> Read(Guid id,CancellationToken ct)
    {
        await using var c=await Open(ct);
        await using var cmd=new SqlCommand("SELECT JobId,Fence,CompletedUtc FROM dbo.Receipt WHERE TenantId=1 AND JobId=@id",c);
        cmd.Parameters.Add("@id",SqlDbType.UniqueIdentifier).Value=id;
        await using var r=await cmd.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct)?new(r.GetGuid(0),r.GetInt64(1),r.GetDateTime(2)):null;
    }
}
```

Run two terminals with `dotnet run --project Node --no-launch-profile --urls http://127.0.0.1:5101` and port 5102. Set trusted test connection string first. Claim from A with owner UUID, retain fence, complete from B using same owner/fence (illustrates process-independent authority). A missing receipt means not observed committed yet, not safe proof of no commit if work in flight. A lost claim response leaves a lease until expiry; do not blindly assume ownership. Production add authorized claim status query and stable claim request identity. No automatic retries on mutating endpoints. Map cancellation separately in production; client may see no response.

Advisory Redis adapter (separate optional class in Node): acquire with random token, release conditionally. Do not grant permission based on this result; SQL claim remains mandatory. A Redis outage may skip advisory optimization subject to SQL admission budget. Bound connections via shared multiplexer; timeout may have ambiguous SET result, TTL eventually releases.

```csharp
using StackExchange.Redis;
public sealed class AdvisoryLease(IDatabase db)
{
    public async Task<string?> TryAcquire(string key,TimeSpan ttl)
    {
        string token=Guid.NewGuid().ToString("N");
        return await db.StringSetAsync(key,token,ttl,when:When.NotExists)?token:null;
    }
    public async Task Release(string key,string token)
    {
        const string script="""
        if redis.call('get',KEYS[1]) == ARGV[1] then
          return redis.call('del',KEYS[1])
        else return 0 end
        """;
        await db.ScriptEvaluateAsync(script,[new RedisKey(key)],[new RedisValue(token)]);
    }
}
```

Test Redis separately: `SET lab:job tokenA NX PX 1000`, wait past TTL, `SET lab:job tokenB NX PX 30000`; compare-delete using tokenA returns 0 and tokenB remains. This proves release safety only, not external effect safety. Stop Redis during SQL complete: receipt/postings still commit because core command path never calls Redis.

### Lab F — Multi-session concurrency and fencing experiment

Use separate SQL sessions, same database. Fresh job fixture per experiment, never reset live rows to simulate recovery. In session A claim, record fence 1; let lease expire via bounded test wait (or fixture-admin move expiry into past under job lock in isolated test). Session B claims fence 2. A attempts completion with fence 1, expects 51004; B completes with fence 2, then repeats identical request, expects same receipt. Query accounts: 87500 and 62500; exactly two postings, one receipt, one outbox. Repeat with fault injection before commit; assert unchanged balances, no receipt or outbox; retry same unexpired fence succeeds after removing fault. If expiry occurred, reclaim using a new owner and fence. Example:

```sql
DECLARE @id uniqueidentifier='00000000-0000-0000-0000-000000000001';
EXEC dbo.ClaimJob 1,@id,'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa',1;
-- session B only after expiry:
-- EXEC dbo.ClaimJob 1,@id,'bbbbbbbb-bbbb-bbbb-bbbb-bbbbbbbbbbbb',30;
-- session A attempts old fence:
-- EXEC dbo.CompleteJob 1,@id,'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa',1;
-- session B completes using observed fence:
-- EXEC dbo.CompleteJob 1,@id,'bbbbbbbb-bbbb-bbbb-bbbb-bbbbbbbbbbbb',2;
```

For deterministic contention, hold `SELECT ... WITH(UPDLOCK,HOLDLOCK)` in explicit transaction on job or account in session A, invoke competing operation from B, observe blocking from third session; release in finally/rollback. Test claim clock sampled after lock wait. For competing debits insert two distinct job IDs each for 80000 from account 1, start independent sessions with separate claims, complete concurrently; exactly one can succeed with initial 100000. SQL deadlocks are still possible with other workloads; use bounded retry only after classification and original identity. Capture `xml_deadlock_report` via system_health or approved targeted Extended Events session.

### Lab G — Real coordination service exercises (separate optional environment)

Use approved three-node etcd deployment with persistent volumes, mutual TLS, distinct failure domains. Do not expose a plaintext development cluster. Commands assume `ETCDCTL_ENDPOINTS`, `ETCDCTL_CACERT`, `ETCDCTL_CERT`, `ETCDCTL_KEY` already configured and test namespace. Verify version-specific CLI options using `etcdctl --help`. These are experiments against an existing cluster, not complete provisioning.

```bash
etcdctl endpoint status --write-out=table
etcdctl endpoint health
etcdctl put /lab/config/current v1
etcdctl get /lab/config/current --consistency=l --write-out=json
etcdctl get /lab/config/current --consistency=s --write-out=json
etcdctl watch /lab/config/current
# separate terminal, interactive transaction:
etcdctl txn --interactive
# compare: value("/lab/config/current") = "v1"
# success: put /lab/config/current v2
# failure: get /lab/config/current
# enter blank lines between sections according to CLI prompts
```

Run `etcdctl lease grant 15`, capture lease ID, attach a lab key via `put ... --lease=<id>` and observe expiration. Use `lease keep-alive` to renew in a separate experiment. Run `etcdctl lock /lab/lock` in two terminals; second waits; terminate first and observe recovery. Record creation revision of ownership key via JSON read; compare only within same cluster history and scope. Use official SDK transaction compare when acting on etcd data; external SQL resource must install and verify its own authority. Do not blindly pass arbitrary client revision to SQL as a trusted fence.

ZooKeeper exercise: use a three-node ensemble and zkCli (approved TLS/auth/ACL settings). Create `/lab`, create ephemeral sequential children `/lab/lock-` from two sessions, list children, watch predecessor, close owner session and re-list. Verify session expiration, not mere TCP disconnection, removes ephemeral node. Observe zxid/version with `stat`; never confuse znode data version with globally monotonic ownership across deletion/recreation. Consul exercise: use authenticated three-server cluster; `consul operator raft list-peers`, `consul members`, create session via documented HTTP API, acquire KV with session, destroy session and observe lock release. Compare stale and consistent reads; keep gossip and Raft views separate. Exercise permissions scoped to lab prefixes; revoke/delete fixtures afterward. No C# production client SDK chosen for these services because package support/version must be evaluated per organization.

### Lab H — Failure injection, snapshot and read safety

In disposable environments only, isolate one voter using network proxy or container network disconnect, leaving majority connected; confirm majority progresses and minority cannot commit. Repeat isolating majority; no new commits, service should reject or time out. Heal network; check logs and state converge. Pause a worker beyond lease, then resume after replacement. Kill process after SQL complete returns but before response delivery (client proxy can drop response); verify receipt via second node. Do not simulate successful commit by throwing before commit. Kill leader during append, then during committed response; distinguish uncommitted from committed operation through authoritative lookup. Restore a snapshot to isolated cluster; verify old tokens are rejected before serving traffic (production epoch control required; not implemented). Snapshot exercise: capture state and last included term/index, compare hash, truncate prefix only after durable checkpoint, restore and replay known suffix in deterministic harness. Reject snapshot with older applied boundary. Read safety experiment: partition old leader, new leader commits value; local stale read may return prior value, quorum-confirmed read must fail on minority. Model read index with a test barrier: if safe index 12 and lastApplied 10, wait for 11 and 12 before reading; do not serve on timeout. Do not claim this barrier alone implements ReadIndex.

### Lab I — Independent reconciliation and architecture checks

Run queries after workers quiesce or against a consistent snapshot; use independent fixture manifest to catch omitted jobs and incorrect instruction values. These checks are intentionally stronger than total balance conservation.

```sql
-- Expected exactly zero rows from every exception query.
SELECT j.TenantId,j.JobId FROM dbo.Job j
LEFT JOIN dbo.Receipt r ON r.TenantId=j.TenantId AND r.JobId=j.JobId
LEFT JOIN dbo.Outbox o ON o.TenantId=j.TenantId AND o.JobId=j.JobId
WHERE (j.State='S' AND (r.JobId IS NULL OR o.JobId IS NULL OR r.Fence<>j.Fence))
   OR (j.State<>'S' AND (r.JobId IS NOT NULL OR o.JobId IS NOT NULL));
SELECT j.TenantId,j.JobId FROM dbo.Job j
LEFT JOIN dbo.Posting p ON p.TenantId=j.TenantId AND p.JobId=j.JobId
WHERE j.State='S'
GROUP BY j.TenantId,j.JobId,j.SourceId,j.DestinationId,j.AmountMinor
HAVING COUNT(p.AccountId)<>2 OR SUM(p.SignedMinor)<>0
 OR SUM(CASE WHEN p.AccountId=j.SourceId AND p.SignedMinor=-j.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.AccountId=j.DestinationId AND p.SignedMinor=j.AmountMinor THEN 1 ELSE 0 END)<>1;
SELECT a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor+COALESCE(SUM(p.SignedMinor),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor
HAVING a.BalanceMinor<>a.OpeningMinor+COALESCE(SUM(p.SignedMinor),0);
```

Fixture manifest expects job ID 1 with amount 12500, tenant 1, source 1/destination 2, one completed effect (compare externally maintained manifest, not just job rows). For production, match external rail acknowledgements, reversals, fees, currency and accounting periods; no unexplained gaps. Architecture test: simulation project must not reference networking, SqlClient or Redis; production API must not reference Sim. Verify via project reference graph and assembly dependency tests; transitive dependency checks require build tooling. Example xUnit test in Tests:

```csharp
[Fact]
public void SimulatorHasNoInfrastructureReferences()
{
    var names=typeof(Sim.RaftNode).Assembly.GetReferencedAssemblies()
        .Select(x=>x.Name ?? "");
    Assert.DoesNotContain(names,n=>n.Contains("SqlClient") || n.Contains("StackExchange.Redis"));
}
```

This direct-reference check is deliberately narrow; supplement CI project graph, namespace/analyzer rules and negative tests. SQL permissions test using a restricted principal: direct table mutation must fail; allowed stored procedure must enforce tenant mapping (lab fixed tenant only). Test malicious fence value, null owner, stale owner, cross-tenant lookup, replay after successful completion. In production owner authentication and authorization cannot be replaced by UUID secrecy.

### Lab J — Benchmark and chaos harness

Benchmark kernels separately from network consensus: use BenchmarkDotNet `[MemoryDiagnoser]`, measure vote, prefix compare, append batch and quorum size, recreate state for mutating benchmark; warmup and repeated independent runs, no debugger. Then use real cluster and vary RTT, fsync latency, request size, batch size, read mode and concurrency. Do not benchmark toy kernel and extrapolate to a real cluster. Example k6 read-only workload for known receipt after completion:

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options={scenarios:{reads:{executor:'constant-arrival-rate',rate:100,
  timeUnit:'1s',duration:'60s',preAllocatedVUs:20,maxVUs:100}},
  thresholds:{http_req_failed:['rate<0.001'],http_req_duration:['p(99)<250'],
  dropped_iterations:['count==0'],checks:['rate==1']}};
export default function(){
 const r=http.get('http://127.0.0.1:5101/jobs/00000000-0000-0000-0000-000000000001');
 check(r,{'receipt exists':x=>x.status===200,'stable fence':x=>x.status===200 && x.json('fence')>0});
}
```

Write workload uses independently preseeded jobs and known manifest, never unlimited repeats against one completed job as a proxy for new settlement throughput. Report attempts, unique effects, p50/p95/p99, errors, dropped iterations, commit/apply lag, fsync, queue depth, leader changes, stale-fence rejections, reconciliation discrepancies. Compare baseline vs candidate at same offered load, data, topology, warmup and fault schedule. Test single fault then combinations; stop on any integrity violation, unexpected scope or sustained saturation. Preserve logs and restore lab. No measured results are supplied.

## 06 — Enterprise banking scenarios

| Scenario | Design | Safety criterion | Degradation |
|---|---|---|---|
| EOD settlement worker election | Durable SQL job per business date, lease + fence | One posting effect per instruction | Resume after expiry; alert on due lag |
| Payment authority across regions | Supported database HA and exclusive writer | No overlapping authority; no unverified stale funds | Reject writes without authority |
| Rate/configuration changes | Consensus KV + versioned approved configuration | Signed approval, monotonic version | Last approved safe config only |
| Account statement | Derived projection with checkpoint | Correct committed prefix | Mark stale or return pending |
| External payment rail | Durable saga and provider idempotency | Unknown result retains obligation | Reconcile original reference |
| Branch offline spending | Preallocated rights | Sum of rights never exceeds funded limit | Reject beyond allocation |
| Fraud rules rollout | Versioned config and audited activation | Fail closed on mandatory control failure | Manual approved review |

A regional partition with S$1,000 balance and two S$800 withdrawals must never let both approve based on copies. Region A with verified authority may commit S$800; B rejects or durably accepts only a pending instruction without promising funds. If business needs disconnected spending, allocate exclusive rights e.g. S$600 and S$400; neither may approve S$800. A CRDT merge, LWW or later reconciliation cannot undo externally paid obligations. Keep payment and ledger in the same transaction until a redesigned distributed invariant is approved. Consensus metadata is not a substitute for the ledger transaction.

External settlement sequence: reserve funds and durable instruction; submit stable provider reference outside SQL transaction; on timeout mark Unknown, keep reservation; verify provider status; capture or release once with local transaction, then reconcile. A new elected worker must reuse the original reference, not treat a new fence as a new payment identity. If provider cannot deduplicate or query authoritative status, route unknown outcome to controlled manual recovery. Audit actor, authorization policy, version, epoch, fence, request and receipt; never log secrets or full financial payloads.

## 07 — Performance, security and operations

### Worked capacity and availability models

1. Majority size: N=5, q=3, tolerate 2 unavailable voters by count. N=4 also tolerates only 1; even cluster size can increase cost without increasing tolerance. With N=5, quorum intersection >=1. Place voters across independent failure domains, e.g. 2/2/1 across three zones; losing any one zone leaves >=3. A two-region 3/2 split cannot survive loss of the three-voter region.
2. Independent availability: for p=0.99, N=3, probability >=2 alive = 3p²(1-p)+p³=0.999702. N=5 yields 0.9999901494. These are mathematical upper-level node-count models, not SLA; shared failures, network and election time matter.
3. Commit latency: if leader fsync 2 ms and follower acknowledgement times 5, 8, 40, 70 ms (including remote persistence), a five-voter majority with leader needs fastest two follower acks; overlapping operations yield lower-bound model max(2,8)=8 ms before apply and reply. Sequential work or batching increases/changes latency. Tail delays matter when one fast follower fails.
4. WAN placement: 80 ms RTT + 4 ms remote durable write gives ~84 ms quorum path when remote acknowledgement is required. With 2 ms local processing and client RTT 20 ms, modeled response ~106 ms, excluding queueing. Do not infer throughput as reciprocal if pipelined.
5. Batch throughput: one 8 ms serialized commit cycle with 32 entries yields 4,000 entries/s ideal; 512-byte payloads => 2.048 MB/s before replication overhead; actual fsync, apply and network constrain.
6. Replication bandwidth: leader sending 2,000 commands/s × 1 KiB × 4 followers = 8,192,000 B/s (~65.5 Mbit/s) plus metadata and retransmits. Quorum acknowledgement does not eliminate replication to remaining followers.
7. Log retention: 2,000/s × 1 KiB × 3,600 s = 7.37 GB raw/hour per replica. Add framing, indexes, snapshots, compaction overhead and disk headroom; never fill disk to maximize retention.
8. Snapshot transfer: 20 GB at effective 100 MB/s takes 200 s minimum; if log grows 5 MB/s during transfer, another 1 GB of suffix accumulates. Catch-up at 15 MB/s effective apply while 5 MB/s new writes => 100 s after snapshot; model total 300 s.
9. Election timing: choose heartbeat and randomized timeout using measured inter-node RTT, fsync and scheduler tails. Illustrative heartbeat 100 ms, election 500–900 ms for a stable low-latency lab, not universal defaults. Failover time includes detection, election, log recovery, routing and application readiness. Example 0.7+0.1+0.4+1.5=2.7 s ideal, not guaranteed RTO.
10. Lease renewal budget: TTL 15 s, renewal every 5 s, tolerate one missed renewal only if remaining time exceeds network and processing uncertainty. Stop starting work when safety margin exhausted; SQL revalidates. TTL increases recovery delay; shorter TTL increases false takeovers. No correctness proof from TTL arithmetic alone.
11. Retry amplification: three layers each 3 attempts can cause 27 downstream attempts per original; single retry owner, bounded deadline, jitter and aggregate budget. Unknown payment effects require lookup, not blind retry.
12. Little's Law: 800 operations/s × 0.025 s average occupancy = 20 concurrent resource slots; plan headroom and connection pool across replicas including deployment surge. A 32-permit cap per 8 replicas allows 256 active operations, not necessarily acceptable SQL capacity.
13. Backlog: 500 jobs/s × 120 s outage = 60,000 pending. Capacity restored at 750/s leaves 250/s spare, drains in 240 s. If capacity <= arrival, backlog cannot drain. Partition skew can invalidate global averages.
14. Error budget: 99.9% request SLO, 10 million eligible requests => 10,000 bad requests. 1.44% bad rate burns 14.4×; use multi-window alerts and explicit denominator. No financial-integrity error budget.
15. RPO/RTO: acknowledged log commits protected only by the actual replication/durability contract. RPO=0 under specified synchronized failover assumptions, not every disaster; RTO includes validation and financial reopening. Forced data-loss promotion requires uncertain-history reconciliation and epoch advancement before accepting new writes.

### Security and observability

Mutual TLS among coordination peers; authenticate clients, restrict RBAC prefixes, rotate certificates with overlap, encrypt disks and backups, isolate control-plane network, audit membership/configuration changes, separate operator and application roles. Protect restore and force-new-cluster actions with maker-checker approval. Monitor certificate expiry and secret rotation. Rate limit watches and leases; do not expose coordination ports to public clients. Treat untrusted incoming epoch/fence as data until verified against authority. Avoid secret values in logs, tracing baggage, metrics labels and snapshots. Use OpenTelemetry `ActivitySource` around claim/complete and dependency operations; counters by bounded outcome, histogram seconds, gauge backlog/oldest lease; high-cardinality job IDs only in restricted diagnostics.

| Signal | Investigation |
|---|---|
| Leader changes / term increases | Network asymmetry, fsync, CPU pause, election settings |
| Commit minus applied index | State-machine bottleneck, snapshot pressure |
| Follower match/next index lag | Bandwidth, disk, stalled replica |
| WAL fsync latency | Storage saturation, noisy neighbor |
| Failed proposals / no leader | Quorum availability |
| Lease expirations / stale fence rejects | Pauses, dependency stalls, ownership churn |
| Job oldest due age | Worker outage, poison jobs, admission |
| SQL waits / deadlocks | Lock order and transaction duration |
| etcd DB size / quota alarms | Compaction, defragmentation plan |
| Redis expired keys / replication | Advisory lease churn, failover loss |
| Missing telemetry | Exporter failure, independent probes |
| Reconciliation mismatch | Critical financial incident |

SQL diagnostics (authorized operator; permissions differ by platform/version):

```sql
SELECT session_id,blocking_session_id,wait_type,wait_time,command
FROM sys.dm_exec_requests WHERE database_id=DB_ID();
SELECT State,COUNT_BIG(*) AS Jobs,MIN(DueUtc) AS OldestDue FROM dbo.Job GROUP BY State;
SELECT TenantId,JobId,Fence,Attempt,LeaseUntil FROM dbo.Job
WHERE State='L' AND LeaseUntil<=SYSUTCDATETIME();
```

### Operational runbooks

| Incident | Immediate action | Recovery and evidence |
|---|---|---|
| No leader | Stop authority-sensitive mutations; inspect quorum/network | Restore majority, verify term/commit and receipts |
| Election storm | Freeze membership changes; inspect RTT, disk and pause | Correct bottleneck, validate stable leader before reopening |
| Minority partition | Reject writes; explicitly classify stale reads | Heal path, compare committed history |
| Stale worker | Reject fence, preserve evidence | Verify current owner and receipt; never override fence |
| Lost response | Mark unknown; no new payment ID | Query authoritative receipt, replay original if permitted |
| Snapshot corruption | Isolate replica, do not overwrite healthy history | Validate checksum and restore from approved source |
| Disk full | Stop nonessential writes, protect quorum | Recover space via supported compaction/maintenance, verify health |
| Forced recovery | Fence old authority, freeze writes | Establish recovery epoch, reconcile acknowledged obligations |
| Redis outage | Skip advisory path only under admission policy | Recover cache/lease service; SQL authority unchanged |
| Stalled EOD job | Inspect due age, owner, attempt and dependencies | Fenced reclaim; quarantine exhausted job, audit redrive |
| Financial mismatch | Declare integrity incident, halt affected writes | Independent manifest/ledger/rail comparison; controlled correction |
| Credential compromise | Revoke/rotate, isolate affected clients | Audit mutations, verify quorum/ledger and restore least privilege |

Never force quorum or restore over a live healthy cluster as a routine troubleshooting step. Record UTC timeline, observed terms, commit indexes, deployment changes, causal evidence, mitigation and verification; distinguish observed symptom from inferred cause. Rehearse recovery under approved fault scope and stop conditions.

## 08 — Best practices and anti-patterns

| Anti-pattern | Corrective practice |
|---|---|
| Treating consensus as replication | Define decision/commit rules |
| Treating timeout as proof of crash | Model suspicion and partial failures |
| Ignoring FLP assumptions | State progress conditions |
| Using Raft for Byzantine faults | Choose appropriate fault model |
| Volatile vote/promise | Persist before acknowledgement |
| Reusing ballot or term identity | Unique ordered identifiers |
| Paxos ignores highest accepted value | Adopt highest accepted proposal |
| Majority of old-term log commits directly | Apply current-term rule |
| Granting vote to stale log | Enforce election restriction |
| Truncating committed log | Treat conflict as safety incident |
| Applying out of order | Advance committed prefix only |
| Non-deterministic state machine | Capture nondeterminism in ordered input |
| Leader flag authorizes read | ReadIndex or proven lease semantics |
| Serving before apply barrier | Wait for safe applied index |
| Direct membership swap | Use supported reconfiguration |
| Counting learners as voters | Use configured voting membership |
| Co-locating all voters | Separate failure domains |
| Treating watch as durable queue | Resume revisions or resnapshot |
| Deleting log before snapshot durable | Atomic snapshot/recovery metadata |
| Restoring old fence counters | Advance recovery epoch |
| Redis NX as financial authority | SQL invariant + fence |
| Unlock via unconditional DEL | Compare ownership token |
| Assuming TTL stops a worker | Resource-side rejection |
| Reusing job ID after deletion | Stable immutable identity |
| Checking fence outside transaction | Validate and mutate atomically |
| Caller-supplied fence trusted blindly | Authenticate and validate issuer |
| Lock expiry equals business completion | Durable receipt |
| New fence becomes new payment ID | Preserve business identity |
| Retrying unknown rail outcome blindly | Verify original provider reference |
| Infinite retry / election tuning | Bounded retry and measured timing |
| Global lock on all accounts | Narrow invariant scope |
| Long external call under SQL lock | Durable workflow outside transaction |
| Cache balance authorizes withdrawal | Authoritative conditional debit |
| Reconciliation checks only total | Verify per-instruction movements |
| Mocked consensus test as proof | Real failure tests and formal reasoning |
| Fixed sleeps for deterministic tests | Virtual scheduler and barriers |
| Benchmark toy kernel as real service | Separate micro and system results |
| Unbounded watches/leases | Quotas and admission control |
| Force promotion without old-owner fencing | Controlled recovery procedure |
| Ignoring control-plane ACLs | Least privilege and mTLS |
| Logging full sensitive payloads | Safe structured metadata |
| Using UTC wall time for elapsed duration | Monotonic elapsed clock |

## 09 — Testing and validation

Tests below are proposed acceptance evidence, not executed results. Use isolated test data and repeat each fault with fresh fixture; retain seeds, topology, image versions, event schedules, SQL results, trace IDs and logs. Check safety after every simulated event, liveness only after restoring stable conditions. Formal modeling (TLA+/PlusCal or equivalent) should verify full protocol adaptations, not only happy paths.

| ID | Test | Expected evidence |
|---|---|---|
| T01 | Paxos prepare minority | No choice confirmation |
| T02 | Paxos majority adoption | Prior chosen value retained |
| T03 | Delayed lower ballot | Rejected after promise |
| T04 | Accepted minority then higher ballot | Legal adoption |
| T05 | Crash after durable promise | Promise survives restart |
| T06 | Crash after acceptance | Accepted record survives |
| T07 | Duplicate message | No conflicting decision |
| T08 | Exhaustive majority pairs | Chosen value preserved |
| T09 | Raft double vote | Second candidate rejected |
| T10 | Stale candidate log | Vote denied |
| T11 | Higher term | Old term messages rejected |
| T12 | Prefix mismatch | Append rejected |
| T13 | Divergent uncommitted suffix | Correct repair |
| T14 | Committed conflict | Safety assertion fails |
| T15 | Prior-term majority only | No direct commit advance |
| T16 | Current-term majority | Prefix committed |
| T17 | Joint old-only quorum | Cannot commit |
| T18 | Joint new-only quorum | Cannot commit |
| T19 | Both majorities | Joint quorum satisfied |
| T20 | Minority leader partition | No new commits |
| T21 | Heal majority | Progress after stable election |
| T22 | Snapshot install | Consistent boundary and suffix |
| T23 | Corrupt snapshot | Reject installation |
| T24 | Read apply lag | Wait or fail, never premature read |
| T25 | Old leader read | Linearizable path rejects minority |
| T26 | Claim race two nodes | One active owner |
| T27 | Lease expiry takeover | Higher fence |
| T28 | Old owner completion | 51004, no mutation |
| T29 | Wrong owner with valid fence | Rejected |
| T30 | Null owner | Rejected |
| T31 | Expiry during account wait | No debit |
| T32 | Completion retry | Same receipt |
| T33 | Inject failure after debit | Full rollback |
| T34 | Lost response after commit | Receipt survives |
| T35 | Competing S$800 debits | At most one success |
| T36 | Tenant mismatch | No cross-tenant effect |
| T37 | Direct DML restricted user | Permission denied |
| T38 | Redis stale release | New token survives |
| T39 | Redis outage | SQL command path independent |
| T40 | Exhausted attempts | Durable dead state |
| T41 | Unknown external outcome | No new provider reference |
| T42 | Per-account reconciliation | Exact expected balances |
| T43 | Wrong equal-and-opposite posting | Manifest catches defect |
| T44 | Missing outbox | Reconciliation detects |
| T45 | Watch compaction | Resnapshot and resume |
| T46 | Expired etcd lease | Key deleted; external fence still needed |
| T47 | ZooKeeper session expiry | Ephemeral contender removed |
| T48 | Consul session invalidation | Lock release per policy |
| T49 | Restore older database | Old epoch blocked (extension gate) |
| T50 | Certificate rotation | Authenticated connectivity preserved |
| T51 | Architecture reference rule | No forbidden dependency |
| T52 | Load at target rate | SLO and goodput measured |
| T53 | Disk/network stress | No integrity violation |
| T54 | Repeated recovery | No leaked ownership or duplicate effect |

Concurrency tests should use independent connections and bounded synchronization; test harness timeout fails test rather than silently hanging. Do not use EF InMemory as evidence of SQL locking. Optional Testcontainers fixture provisions actual SQL Server and Redis using supported architecture, initializes scripts, creates isolated database per test and disposes after; no actual fixture code is included here (see Backend Guide 18). Chaos tests require approved environment and no real funds. Measure before, during and after fault; compare unique effects rather than HTTP success alone.

## 10 — Production readiness checklist

- [ ] Define safety, liveness and validity properties.
- [ ] Document crash versus Byzantine fault model.
- [ ] Establish exact consensus implementation/version and support ownership.
- [ ] Validate persistent vote/term/log semantics.
- [ ] Validate write acknowledgement durability contract.
- [ ] Confirm application result persistence and deduplication.
- [ ] Verify linearizable read semantics and apply barrier.
- [ ] Document stale read policies per endpoint.
- [ ] Distribute voters over independent failure domains.
- [ ] Calculate quorum after each zone/region failure.
- [ ] Measure RTT, disk fsync and scheduling tails.
- [ ] Tune elections from evidence, not copied defaults.
- [ ] Restrict membership changes to approved procedures.
- [ ] Test learner catch-up and safe promotion.
- [ ] Protect snapshot creation, checksum and restore.
- [ ] Test compaction and lagging follower catch-up.
- [ ] Retain idempotency state for supported replay horizon.
- [ ] Document restore epoch and non-regressing authority.
- [ ] Fence old writers before recovery opening.
- [ ] Establish authenticated workload identity.
- [ ] Enable mTLS and certificate rotation.
- [ ] Limit access to KV prefixes and administrative APIs.
- [ ] Encrypt backups and protect secrets.
- [ ] Audit membership, configuration and authority changes.
- [ ] Define lease duration and renewal policy.
- [ ] Verify fence at protected resource atomically.
- [ ] Prevent reuse of job/payment identities.
- [ ] Make external submission idempotent or manually recoverable.
- [ ] Separate ambiguous outcomes from known failures.
- [ ] Set retry and deadline budgets.
- [ ] Bound concurrency, watch and queue demand.
- [ ] Enforce tenant isolation and actor authorization.
- [ ] Reconcile exact financial effects independently.
- [ ] Document external settlement and reservation semantics.
- [ ] Exercise majority and minority partitions.
- [ ] Exercise pause, restart and response loss.
- [ ] Test competing debits and stale workers.
- [ ] Test actual provider and deployment topology.
- [ ] Measure p99, goodput and recovery capacity.
- [ ] Configure alerts for leadership churn and apply lag.
- [ ] Set RPO/RTO and rehearse failover/failback.
- [ ] Define incident stop conditions and financial escalation.
- [ ] Review ADR with engineering, security and risk owners.
- [ ] Preserve release evidence and approved rollback plan.

## 11 — Architecture Decision Record

### ADR-DS-004 — Consensus for shared control state; authoritative fenced transactions for money

**Status:** Proposed. **Context:** Multiple API nodes and settlement workers can fail independently. Network partitions, long pauses and ambiguous acknowledgements must not cause overlapping financial authority or duplicate effects. Prior guides choose single authoritative financial write ownership and durable request identities.

**Decision:** Use a supported consensus-backed service where independent processes require strongly ordered control metadata, configuration or leadership; choose etcd, ZooKeeper or Consul based on existing operational ecosystem and documented guarantees. Do not implement production Paxos/Raft from these teaching kernels. Use SQL local ACID and conditional DML for financial effects, with durable per-job lease/fence, stable receipt and outbox. Redis leases only as advisory optimization. Separate consistency-first commands from approved stale reads. Use safe reconfiguration, authenticated control plane, non-regressing recovery epoch, explicit unknown outcome and independent reconciliation. No external rail call in SQL transaction; durable saga with provider identity.

**Alternatives:** Redis-only distributed lock (rejected for irreversible effects); custom consensus (rejected due to proof/operational burden); active-active independent balance mutation (rejected absent proven invariant-preserving rights); global transaction/lock for every operation (rejected due to coupling and bottleneck); local SQL only (preferred when coordination scope is one DB, no independent control plane needed).

**Consequences:** Minority may be unavailable for commands; latency includes quorum and storage; dedicated operational ownership and tested recovery needed. Fencing adds durable state and contention. Simpler local SQL authority avoids unnecessary coordination but still requires supported HA and restore procedures. Revisit when regulatory placement, failure domains, throughput, service ownership or provider guarantees change. Success evidence: no conflicting committed history, no duplicate financial effects, zero unexplained reconciliation differences, measured SLO/RPO/RTO under approved faults.

**Implementation sequence:** (1) define authority and invariants; (2) implement durable SQL command and receipt; (3) introduce leases/fences only where multiple workers require claims; (4) add consensus service for control-plane use case if justified; (5) test partitions and recovery epochs; (6) operational approval and staged rollout. Rollback must preserve committed receipts and current authority, not restore old counters.

**Reusable ADR template:** ID/status/date/owners; business context; invariant and fault assumptions; options with cost and failure modes; decision and scope; security/consistency implications; migration and rollback; validation evidence; monitoring and runbooks; review triggers; approvers.

## 12 — Official technical references

Selected Raft, etcd and Redis documentation was researched for this guide; remaining references are reading pointers, not individually live-verified. Use the exact deployed product version's documentation before implementation.

### Foundational papers and protocols

1. [Lamport — Paxos Made Simple](https://lamport.azurewebsites.net/pubs/paxos-simple.pdf).
2. [Ongaro and Ousterhout — Raft, USENIX ATC 2014](https://www.usenix.org/conference/atc14/technical-sessions/presentation/ongaro).
3. [Raft project and extended paper](https://raft.github.io/).
4. [Fischer, Lynch, Paterson — Impossibility of Distributed Consensus with One Faulty Process](https://doi.org/10.1145/3149.214121).
5. [Dwork, Lynch, Stockmeyer — Consensus in the Presence of Partial Synchrony](https://doi.org/10.1145/42282.42283).
6. [Chandra and Toueg — Unreliable Failure Detectors for Reliable Distributed Systems](https://doi.org/10.1145/226643.226647).
7. [Castro and Liskov — Practical Byzantine Fault Tolerance](https://www.usenix.org/legacy/events/osdi99/full_papers/castro/castro.pdf).
8. [Flexible Paxos](https://arxiv.org/abs/1608.06696).
9. [Zab — High-performance broadcast for primary-backup systems](https://doi.org/10.1109/DSN.2011.5958223).
10. [TLA+](https://lamport.azurewebsites.net/tla/tla.html).

### Coordination service documentation

11. [etcd v3.6 API guarantees](https://etcd.io/docs/v3.6/learning/api_guarantees/).
12. [etcd v3.6 API reference](https://etcd.io/docs/v3.6/dev-guide/api_reference_v3/).
13. [etcd clustering](https://etcd.io/docs/v3.6/op-guide/clustering/).
14. [etcd runtime reconfiguration](https://etcd.io/docs/v3.6/op-guide/runtime-configuration/).
15. [etcd disaster recovery](https://etcd.io/docs/v3.6/op-guide/recovery/).
16. [etcd maintenance](https://etcd.io/docs/v3.6/op-guide/maintenance/).
17. [ZooKeeper documentation](https://zookeeper.apache.org/doc/current/).
18. [ZooKeeper recipes and solutions](https://zookeeper.apache.org/doc/current/recipes.html).
19. [ZooKeeper programmer guide](https://zookeeper.apache.org/doc/current/zookeeperProgrammers.html).
20. [Consul consensus architecture](https://developer.hashicorp.com/consul/docs/architecture/consensus).
21. [Consul sessions](https://developer.hashicorp.com/consul/docs/automate/session).
22. [Consul KV API](https://developer.hashicorp.com/consul/api-docs/kv).
23. [Redis distributed locks and Redlock](https://redis.io/docs/latest/develop/clients/patterns/distributed-locks/).
24. [Redis SET](https://redis.io/docs/latest/commands/set/).
25. [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/).
26. [Redis WAIT](https://redis.io/docs/latest/commands/wait/).
27. [Martin Kleppmann — How to do distributed locking](https://martin.kleppmann.com/2016/02/08/how-to-do-distributed-locking.html) (independent critique; compare Redis documentation's assumptions and linked response).

### Microsoft and implementation references

28. [SQL Server transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide).
29. [sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql).
30. [SET XACT_ABORT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-xact-abort-transact-sql).
31. [SQL Server Always On Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server).
32. [AG failover modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/failover-and-failover-modes-always-on-availability-groups).
33. [SQL Server deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide).
34. [Azure architecture Leader Election pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/leader-election).
35. [Competing Consumers pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/competing-consumers).
36. [Saga pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga).
37. [Retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry).
38. [ASP.NET Core hosted services](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/host/hosted-services?view=aspnetcore-10.0).
39. [ASP.NET Core integration testing](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0).
40. [.NET distributed tracing](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing).
41. [.NET TimeProvider](https://learn.microsoft.com/en-us/dotnet/standard/datetime/timeprovider-overview).
42. [Microsoft.Data.SqlClient](https://learn.microsoft.com/en-us/sql/connect/ado-net/introduction-microsoft-data-sqlclient-namespace).
43. [Testcontainers for .NET](https://dotnet.testcontainers.org/).
44. [BenchmarkDotNet](https://benchmarkdotnet.org/).
45. [Grafana k6 documentation](https://grafana.com/docs/k6/latest/).
46. [OpenTelemetry](https://opentelemetry.io/docs/).

**Validation status:** Markdown structural checks only. No .NET SDK, Docker or sqlcmd available in authoring environment. C# compilation, SQL execution, cluster setup, real consensus fault injection, Redis, Mermaid rendering and benchmarks not performed. Simulations are partial deterministic kernels with explicit trusted harness assumptions; actual full protocol, formal proof, production identity, HA, recovery epochs, renewal/redrive, external settlement and broker delivery remain extensions. No fabricated measured results. This is an engineering learning guide, not a certified banking platform.
