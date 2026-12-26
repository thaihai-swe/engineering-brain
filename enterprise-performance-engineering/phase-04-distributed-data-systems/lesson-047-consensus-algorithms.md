# **Lesson 47 — Consensus Algorithms**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 04 — Distributed Data Systems & Architecture

Curriculum coverage including Lesson 47

# **47 / 104**

45.19% of master curriculum

Phase 04 coverage

# **3 / 14**

21.43% of distributed systems phase

**Capstone milestone:** BankDDS v0.2 → v0.3

**Previous lesson:** Distributed Consistency Models

**Next lesson:** Distributed Replication Architecture

Lesson 45 established distributed communication, logical clocks and partial failures. Lesson 46 established consistency models, causal dependencies, version vectors and history verification.

Lesson 47 addresses the mechanism underlying many strongly consistent distributed systems:

**How can independent processes agree on an authoritative decision when messages can be delayed, nodes can crash, and no participant has a complete view of the system?**

We will investigate Paxos, Raft, replicated state machines, leader election, quorum commitment, fencing, membership changes, Byzantine fault tolerance and their application to enterprise banking infrastructure.

## **1. Fundamental theory of distributed consensus**

### **1.1 The consensus problem**

Assume five servers must agree on which payment operation occupies the next position in an authoritative transaction log.

Each server may receive a different proposal.

```plaintext
Node A proposes Payment-101
Node B proposes Payment-102
Node C proposes Payment-101
Node D proposes Payment-103
Node E is temporarily unreachable
```

The system must establish one decision without allowing different healthy participants to commit conflicting decisions.

Consensus is a protocol for achieving agreement under a specified communication and failure model.

Illustrative consensus outcome. The selected value is determined by the protocol, not necessarily by a simple count of initial proposals.

### **1.2 Formal consensus properties**

| Property    | Requirement                                                                  |
| ----------- | ---------------------------------------------------------------------------- |
| Agreement   | Correct participants do not decide different values                          |
| Validity    | The decision satisfies the protocol's validity condition                     |
| Integrity   | A participant does not decide more than once for one consensus instance      |
| Termination | Correct participants eventually decide under the stated progress assumptions |

Validity has different formal definitions depending on the consensus problem. A common crash-fault formulation requires that the decided value was proposed by a participant.

### **1.3 Safety versus liveness**

**Safety:** Nothing forbidden happens.

**Liveness:** Something required eventually happens.

For a replicated financial log:

- Safety means two different payments cannot both become committed at the same log position.
- Liveness means eligible payment proposals eventually make progress when sufficient healthy participants can communicate.

A system that refuses every write may preserve agreement safety while providing no useful liveness.

A system that accepts writes on every isolated node may provide local progress while violating agreement safety.

Consensus protocols must preserve safety even during periods in which progress is impossible.

### **1.4 Consensus versus related mechanisms**

| Mechanism        | Primary purpose                                      |
| ---------------- | ---------------------------------------------------- |
| Replication      | Maintain copies of data                              |
| Consensus        | Establish an agreed decision                         |
| Leader election  | Select a coordinating participant                    |
| Distributed lock | Coordinate exclusive resource access                 |
| Atomic register  | Provide consistent read/write object semantics       |
| Two-phase commit | Coordinate a transaction commit or abort             |
| Gossip           | Disseminate information                              |
| CRDT             | Merge concurrent updates with convergence properties |
| Failure detector | Estimate whether participants have failed            |

Consensus can support leader election, distributed locking and replicated transaction logs, but these are not interchangeable concepts.

### **1.5 Single-decree versus multi-decree consensus**

Single-decree consensus establishes one decision.

Multi-decree consensus establishes an ordered sequence of decisions:

```plaintext
Log index 1 → CreateAccount
Log index 2 → Deposit
Log index 3 → AuthorizePayment
Log index 4 → PostPayment
Log index 5 → RequestSettlement
```

Paxos can be extended into Multi-Paxos. Raft is designed around replicated logs and repeated agreement.

This ordered history is the foundation of a replicated state machine.

## **2. Mathematical foundations, failure models and impossibility**

### **2.1 System timing models**

| Model                 | Timing assumptions                                                 |
| --------------------- | ------------------------------------------------------------------ |
| Synchronous           | Known bounds on communication and processing                       |
| Asynchronous          | No known finite upper bound on delays                              |
| Partially synchronous | Timing bounds exist or eventually hold under specified assumptions |

Real production systems are usually engineered around partial synchrony rather than assuming permanently predictable network timing.

A timeout is evidence that a response has not arrived within an expected interval. It is not proof that a remote process has crashed.

### **2.2 Failure models**

| Failure model     | Behavior                                 |
| ----------------- | ---------------------------------------- |
| Crash-stop        | Process stops permanently                |
| Crash-recovery    | Process may restart                      |
| Omission          | Messages may be lost                     |
| Timing failure    | Responses violate expected timing bounds |
| Network partition | Groups cannot communicate                |
| Byzantine         | Participants may behave arbitrarily      |

Standard Raft and ordinary Paxos are crash-fault consensus protocols, not Byzantine fault-tolerant protocols.

### **2.3 FLP impossibility**

The Fischer–Lynch–Paterson impossibility result establishes that deterministic consensus cannot guarantee termination in every admissible execution of a fully asynchronous message-passing system with even one possible crash failure.

FLP does not mean practical consensus is impossible.

It means practical protocols require additional progress assumptions or mechanisms, such as:

- Eventual synchrony.
- Randomized behavior.
- Suitable failure detectors.
- Eventually stable leadership.

Raft uses randomized election timeouts to reduce repeated split votes. Its liveness still depends on appropriate communication and timing conditions.

### **2.4 Majority quorum mathematics**

For \\(N\\) voting participants:

\\[ Q=\left\lfloor\frac{N}{2}\right\rfloor+1 \\]

Maximum tolerated crash failures while retaining a majority:

\\[ f=N-Q \\]

To tolerate \\(f\\) crash failures:

\\[ N\ge 2f+1 \\]

| Voting members | Majority | Tolerated failures |
| -------------- | -------- | ------------------ |
| 1              | 1        | 0                  |
| 2              | 2        | 0                  |
| 3              | 2        | 1                  |
| 4              | 3        | 1                  |
| 5              | 3        | 2                  |
| 6              | 4        | 2                  |
| 7              | 4        | 3                  |
| 9              | 5        | 4                  |

Adding a fourth voter to a three-voter cluster does not increase its crash-failure tolerance.

### **2.5 Interactive quorum laboratory**

### **Consensus quorum simulator**

Voting participants

**5**

Unavailable participants

**2**

1

2

3

4

5

Majority

# **3**

Available

# **3**

Failure tolerance

# **2**

**Majority is available**

Assumes fixed membership and mutual communication among available nodes. Having a majority is necessary for ordinary majority-based progress, but does not guarantee immediate progress.

### **2.6 Quorum intersection proof**

For two majority quorums \\(Q_1,Q_2\\):

\\[ |Q_1\cap Q_2|\ge |Q_1|+|Q_2|-N \\]

Since both are majorities:

\\[ |Q_1|+|Q_2|>N \\]

Therefore:

\\[ |Q_1\cap Q_2|\ge1 \\]

At least one participant belongs to both quorums.

That shared participant can carry information about earlier decisions into later protocol rounds.

However, intersection is only a building block. The protocol must specify what information participants retain and how they use it.

### **2.7 Majority voting is not consensus**

Suppose nodes are permitted to vote repeatedly without terms or persistent voting records.

A node might vote for leader A, then vote for leader B during the same election.

Both candidates could claim majority support.

A correct protocol requires additional rules governing:

- Election epochs.
- Vote persistence.
- Proposal ordering.
- Log eligibility.
- Previously accepted values.
- Commitment.
- Recovery.

## **3. Basic Paxos and Multi-Paxos**

### **3.1 Paxos fundamentals**

Paxos, developed by Leslie Lamport, establishes agreement despite crash failures, delayed messages and competing proposals.

Paxos separates participants into three logical roles.

| Role     | Responsibility                                             |
| -------- | ---------------------------------------------------------- |
| Proposer | Proposes a value using an ordered proposal number          |
| Acceptor | Promises and accepts proposals according to protocol rules |
| Learner  | Learns which value has been chosen                         |

A physical server may perform all three roles.

### **3.2 Acceptor state**

Each acceptor maintains persistent state:

```python
promised_ballot = None
accepted_ballot = None
accepted_value = None
```

The ballot number must be uniquely identifiable and totally ordered.

A common representation is:

\\[ Ballot=(counter,proposerID) \\]

For example:

```plaintext
(1, A) < (1, B) < (2, A)
```

The persistent promise prevents the acceptor from subsequently accepting a proposal with an older ballot.

### **3.3 Phase 1 — Prepare and Promise**

A proposer selects ballot \\(b\\) and sends:

```plaintext
PREPARE(b)
```

An acceptor receiving a ballot higher than its existing promise:

1. Persists the new promised ballot.
2. Promises not to accept proposals with smaller ballots.
3. Returns its previously accepted ballot and value, if any.

The proposer waits for promises from a quorum.

### **3.4 Phase 2 — Accept and Accepted**

After obtaining a quorum of promises, the proposer must select its value carefully.

If no acceptor reports a previously accepted value, the proposer may select its own proposed value.

Otherwise, it must select the value associated with the highest accepted ballot reported by the quorum.

It then sends:

```plaintext
ACCEPT(ballot, value)
```

An acceptor accepts the proposal if it does not violate its existing promise.

A value is chosen once a quorum has accepted the same proposal.

Two of three acceptors establish a quorum. Acceptor C is not required for this successful execution.

### **3.5 Why Paxos preserves earlier decisions**

Consider three acceptors.

| Acceptor | Accepted ballot | Accepted value |
| -------- | --------------- | -------------- |
| A        | 5               | Payment-X      |
| B        | 5               | Payment-X      |
| C        | None            | None           |

Payment-X has already been chosen by A and B.

A new proposer uses ballot 6 and contacts B and C.

B reports its accepted value from ballot 5.

The new proposer must carry forward Payment-X rather than introduce an incompatible Payment-Y.

Quorum intersection ensures that the new quorum intersects the earlier choosing quorum. The highest-accepted-ballot rule preserves the earlier decision through subsequent proposal rounds.

### **3.6 Competing proposers and livelock**

Paxos can preserve safety while failing to make progress.

```plaintext
Proposer A prepares ballot 10
Proposer B prepares ballot 11
A's accept requests are rejected
A prepares ballot 12
B's accept requests are rejected
B prepares ballot 13
...
```

This motivates stable leadership.

A distinguished proposer reduces contention and repeatedly coordinates decisions.

### **3.7 Multi-Paxos**

Multi-Paxos applies Paxos to a sequence of log positions.

```plaintext
Slot 1 → Payment-A
Slot 2 → Payment-B
Slot 3 → Payment-C
Slot 4 → Payment-D
```

With stable leadership, the prepare phase can be amortized across multiple consensus instances under the applicable protocol.

The normal path becomes approximately:

```plaintext
Client request
    → Leader proposes log entry
    → Acceptors persist acceptance
    → Majority acknowledges
    → Decision learned
    → State machine applies entry
```

Multi-Paxos implementations must additionally handle missing log positions, leader recovery, snapshots, client retries and membership changes.

### **3.8 Paxos acceptor implementation example**

The following is an illustrative in-memory acceptor, not part of the BankDDS v0.3 package.

```python
class Acceptor:
    def __init__(self):
        self.promised = (-1, "")
        self.accepted = None

    def prepare(self, ballot):
        if ballot < self.promised:
            return False, None

        self.promised = ballot

        return True, self.accepted

    def accept(self, ballot, value):
        if ballot < self.promised:
            return False

        if self.accepted is not None:
            old_ballot, old_value = self.accepted

            if old_ballot == ballot and old_value != value:
                raise ValueError("Conflicting proposal")

        self.promised = ballot
        self.accepted = (ballot, value)

        return True
```

A complete implementation requires durable state, proposer logic, unique ballots, quorum tracking, transport, recovery and learner behavior.

## **4. Raft consensus — Internal architecture**

Raft was designed to make replicated-log consensus easier to understand and implement by decomposing the problem into:

1. Leader election.
2. Log replication.
3. Safety.
4. Membership changes.
5. Log compaction.

### **4.1 Raft server roles**

A follower responds to leader requests.

A candidate requests votes during an election.

A leader coordinates log replication and commitment.

### **4.2 Raft terms**

Raft divides execution into monotonically increasing logical terms.

```plaintext
Term 1        Term 2        Term 3
Election      Election      Election
Leader A      No leader     Leader B
──────────    ────────      ───────────
```

A term is not a physical time interval of fixed duration.

A term may contain:

- One successfully elected leader.
- No leader because an election failed.

Raft's election safety property permits at most one elected leader per term.

Different nodes may temporarily believe they are leaders in different terms.

### **4.3 Persistent and volatile state**

| State          | Scope        | Persistence requirement              |
| -------------- | ------------ | ------------------------------------ |
| `currentTerm`  | Every server | Persistent                           |
| `votedFor`     | Every server | Persistent                           |
| `log[]`        | Every server | Persistent                           |
| `commitIndex`  | Every server | Volatile in the basic specification  |
| `lastApplied`  | Every server | Depends on state-machine persistence |
| `nextIndex[]`  | Leader       | Volatile                             |
| `matchIndex[]` | Leader       | Volatile                             |

Persistent state must be safely stored before sending responses that depend on it.

For example, a server must not grant a vote, crash, forget the vote and grant another incompatible vote in the same term.

### **4.4 Raft log structure**

Each log entry contains:

```plaintext
Index
Term
Command
```

Illustrative log:

| Index | Term | Command           |
| ----- | ---- | ----------------- |
| 1     | 1    | CreateAccount     |
| 2     | 1    | Deposit           |
| 3     | 2    | AuthorizePayment  |
| 4     | 2    | PostPayment       |
| 5     | 3    | RequestSettlement |

The index identifies a position in the replicated history.

The term identifies the leadership epoch in which the entry originated.

Neither is a substitute for a globally unique financial operation identity.

## **5. Raft leader election and failure detection**

### **5.1 Election procedure**

When a follower's election timeout expires:

1. Increment `currentTerm`.
2. Become a candidate.
3. Vote for itself.
4. Persist term and vote.
5. Send `RequestVote` RPCs.
6. Wait for a majority of votes.

A candidate receiving a majority becomes the leader.

A candidate discovering a higher term returns to follower state.

### **5.2 RequestVote RPC**

```protobuf
message RequestVoteRequest {
    uint64 term = 1;
    string candidate_id = 2;
    uint64 last_log_index = 3;
    uint64 last_log_term = 4;
}

message RequestVoteResponse {
    uint64 term = 1;
    bool vote_granted = 2;
}
```

This is an illustrative interface, not the exact wire format of a particular production Raft implementation.

### **5.3 Voting eligibility**

A follower grants a vote when:

- The candidate's term is not stale.
- The follower has not voted for another candidate in that term.
- The candidate's log is at least as up-to-date as the follower's log.

Raft compares logs lexicographically:

\\[ (lastLogTerm,lastLogIndex) \\]

The last log term takes precedence over log length.

| Candidate log    | Voter log        | Candidate eligible? |
| ---------------- | ---------------- | ------------------- |
| Term 4, index 10 | Term 3, index 20 | Yes                 |
| Term 3, index 20 | Term 4, index 10 | No                  |
| Term 4, index 15 | Term 4, index 10 | Yes                 |
| Term 4, index 10 | Term 4, index 15 | No                  |

A longer log is not necessarily a more up-to-date log.

### **5.4 Election sequence**

### **5.5 Randomized election timeouts**

If all followers start elections simultaneously, votes may split.

Randomization reduces this probability.

Illustrative configuration:

```plaintext
Heartbeat interval: 50 ms
Election timeout: random(300 ms, 600 ms)
```

These values are examples, not universal production defaults.

The original Raft paper expresses the desired timing relationship as:

\\[ broadcastTime \ll electionTimeout \ll MTBF \\]

Where MTBF is mean time between failures.

### **5.6 Timeout trade-offs**

| Timeout configuration       | Consequence                                         |
| --------------------------- | --------------------------------------------------- |
| Too short                   | False elections during normal delays                |
| Too long                    | Slow recovery from actual leader failure            |
| Identical across nodes      | Increased split-vote risk                           |
| Randomized                  | Reduced simultaneous election probability           |
| Insensitive to disk latency | Possible election instability during storage stalls |

Database infrastructure must account for more than network RTT.

CPU throttling, garbage collection, storage stalls and overloaded event loops can all delay consensus heartbeats.

### **5.7 Pre-vote and check-quorum**

Many production Raft implementations extend the basic algorithm with additional mechanisms.

**Pre-vote** checks whether an election is likely to succeed before incrementing the term.

This can reduce disruption when an isolated node reconnects with an unnecessarily high term.

**Check-quorum** allows a leader to detect that it has not maintained sufficient communication with its quorum and step down.

These are useful extensions but are not implemented in the current BankDDS milestone.

## **6. Raft log replication and commitment**

### **6.1 AppendEntries RPC**

```protobuf
message AppendEntriesRequest {
    uint64 term = 1;
    string leader_id = 2;

    uint64 prev_log_index = 3;
    uint64 prev_log_term = 4;

    repeated LogEntry entries = 5;

    uint64 leader_commit = 6;
}
```

The preceding log index and term allow followers to verify that the leader is extending a compatible log prefix.

An empty entries collection can serve as a heartbeat.

### **6.2 Normal write path**

A successful response does not require every follower to have applied the command. The required quorum and state-machine semantics determine acknowledgment eligibility.

### **6.3 Appended versus committed versus applied**

These are three different states.

| State     | Meaning                                                                      |
| --------- | ---------------------------------------------------------------------------- |
| Appended  | Entry exists in a local log                                                  |
| Committed | Protocol guarantees the entry belongs to the authoritative committed history |
| Applied   | Entry has been executed by the local state machine                           |

For example:

```plaintext
Last log index = 105
Commit index   = 103
Last applied   = 101
```

The server has:

- Two uncommitted entries.
- Two committed but unapplied entries.

An entry existing on disk does not automatically mean the associated financial operation succeeded.

### **6.4 Leader replication progress**

The leader maintains two important positions for each follower.

```plaintext
nextIndex[follower]
matchIndex[follower]
```

`nextIndex` identifies the next log entry the leader intends to send.

`matchIndex` identifies the highest position known to match the leader's log on that follower.

Example:

| Server     | Last log index | Known match index |
| ---------- | -------------- | ----------------- |
| Leader     | 105            | 105               |
| Follower A | 105            | 105               |
| Follower B | 103            | 103               |
| Follower C | 102            | 102               |
| Follower D | 99             | 99                |

For five voting servers, a majority is three.

Index 103 has majority replication evidence. Whether the leader can advance commitment directly to that index also depends on the current-term commitment rule.

### **6.5 Current-term commitment rule**

Raft leaders advance their commit index directly using majority replication for entries from their current term.

Conceptually:

\\[ N>commitIndex \\]

\\[ |\\{i:matchIndex_i\ge N\\}|\ge Q \\]

\\[ log[N].term=currentTerm \\]

Once such an entry becomes committed, preceding entries in its log prefix become committed as well.

### **6.6 Why previous-term entries require special treatment**

A previous-term entry may exist on a majority without the current leader being able to conclude, merely from counting replicas, that it is committed.

Raft's election and log rules are designed around committing a current-term entry to establish the necessary safety relationship.

Consider this simplified state:

```plaintext
Current leader term = 5

Index:       1    2    3    4
Entry term:  1    2    3    4
```

Even if index 4 becomes replicated to a majority during term 5, the leader does not directly advance commitment to index 4 solely on that basis.

It can append a term-5 entry:

```plaintext
Index:       1    2    3    4    5
Entry term:  1    2    3    4    5
```

When index 5 satisfies the current-term majority rule, the preceding prefix is committed.

This is one reason leaders commonly append a no-op entry after election.

## **7. Log reconciliation and Raft safety properties**

### **7.1 Conflicting log histories**

Suppose an old leader becomes isolated and accepts uncommitted commands.

A new leader is elected elsewhere.

#### **Conflicting log before recovery**

Each cell shows entry term and command. Indices 1–3 form the common committed prefix.

#### **After successful reconciliation**

Only conflicting uncommitted suffixes may be replaced. A committed entry must not be overwritten.

### **7.2 Conflict-repair procedure**

When a follower rejects an AppendEntries request because the preceding log position does not match:

1. The leader moves the follower's next index backward.
2. It retries with an earlier preceding position.
3. The follower identifies a matching prefix.
4. Conflicting suffix entries are removed.
5. The leader's entries are appended.

A basic implementation can decrement the next index one position at a time.

Production implementations commonly use conflict-term and conflict-index hints to skip incompatible ranges more efficiently.

### **7.3 Raft's principal safety properties**

| Property             | Guarantee                                                                     |
| -------------------- | ----------------------------------------------------------------------------- |
| Election safety      | At most one leader is elected per term                                        |
| Leader append-only   | A leader does not overwrite or delete its own entries while leader            |
| Log matching         | Matching index and term imply matching preceding log entries                  |
| Leader completeness  | Committed entries appear in subsequent leaders' logs                          |
| State-machine safety | Different commands are not applied at the same log index by different servers |

These properties are interdependent.

Election safety alone does not prove state-machine safety.

### **7.4 State-machine replication**

For deterministic state transition function \\(\delta\\):

\\[ S_i=\delta(S\_{i-1},Command_i) \\]

If replicas begin with equivalent initial state and apply the same ordered commands deterministically, they reach equivalent state.

\#chatgpt-mermaid-\_r_c6l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c6l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c6l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c6l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c6l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c6l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c6l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c6l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c6l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c6l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c6l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c6l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c6l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c6l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c6l\_ p{margin:0;}#chatgpt-mermaid-\_r_c6l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c6l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c6l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c6l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c6l\_ .label text,#chatgpt-mermaid-\_r_c6l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c6l\_ .node rect,#chatgpt-mermaid-\_r_c6l\_ .node circle,#chatgpt-mermaid-\_r_c6l\_ .node ellipse,#chatgpt-mermaid-\_r_c6l\_ .node polygon,#chatgpt-mermaid-\_r_c6l\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c6l\_ .rough-node .label text,#chatgpt-mermaid-\_r_c6l\_ .node .label text,#chatgpt-mermaid-\_r_c6l\_ .image-shape .label,#chatgpt-mermaid-\_r_c6l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c6l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c6l\_ .rough-node .label,#chatgpt-mermaid-\_r_c6l\_ .node .label,#chatgpt-mermaid-\_r_c6l\_ .image-shape .label,#chatgpt-mermaid-\_r_c6l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c6l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c6l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c6l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c6l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c6l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c6l\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c6l\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c6l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c6l\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c6l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c6l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c6l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c6l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c6l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c6l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c6l\_ .icon-shape,#chatgpt-mermaid-\_r_c6l\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c6l\_ .icon-shape p,#chatgpt-mermaid-\_r_c6l\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c6l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c6l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c6l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c6l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c6l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c6l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c6l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c6l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c6l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c6l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c6l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c6l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c6l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c6l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c6l\_ .node rect,#chatgpt-mermaid-\_r_c6l\_ .node circle,#chatgpt-mermaid-\_r_c6l\_ .node ellipse,#chatgpt-mermaid-\_r_c6l\_ .node polygon,#chatgpt-mermaid-\_r_c6l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c6l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c6l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c6l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c6l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c6l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Committed replicated logCommand 1Command 2Command 3Replica A state machineReplica B state machineReplica C state machineEquivalent state

### **7.5 Sources of nondeterminism**

A replicated state machine must not independently generate nondeterministic business effects.

Problematic operations include:

- Reading the local wall clock.
- Generating random identifiers independently.
- Calling external payment services during replay.
- Depending on unordered iteration where ordering affects results.
- Using inconsistent floating-point behavior.
- Reading local configuration that differs across replicas.

Instead, the necessary deterministic inputs should be part of the agreed command.

```json
{
  "operation_id": "PAY-10001",
  "amount_minor_units": 15000,
  "currency": "SGD",
  "effective_timestamp": "2026-12-25T10:00:00Z"
}
```

Consensus establishes the agreed input sequence. Application code must still implement correct state transitions.

## **8. Linearizable reads, stale leaders and fencing**

### **8.1 Why reading from the leader is insufficient**

Consider:

```plaintext
Term 10:
    A is leader.

Network partition:
    A becomes isolated.
    B and C elect B in term 11.

Client:
    Sends a read to A.
```

A may still believe it is the leader because it has not received a higher-term message.

A local read from A may therefore return stale state.

This is the stale-leader read problem.

### **8.2 ReadIndex**

A ReadIndex-style protocol establishes a suitable committed read position without appending a new log entry for every read.

Conceptually:

1. Establish the leader's authority in its current term, including the required current-term commitment condition.
2. Record an appropriate commit index.
3. Confirm leadership through quorum communication associated with the read.
4. Wait until the serving state machine has applied through the required index.
5. Execute the read.

State machineQuorumLeaderClientState machineQuorumLeaderClient#chatgpt-mermaid-\_r_c6v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c6v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c6v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c6v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c6v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c6v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c6v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c6v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c6v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c6v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c6v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c6v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c6v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c6v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c6v\_ p{margin:0;}#chatgpt-mermaid-\_r_c6v\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_c6v\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6v\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6v\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c6v\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c6v\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_c6v\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c6v\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c6v\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c6v\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c6v\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c6v\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c6v\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c6v\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_c6v\_ .labelText,#chatgpt-mermaid-\_r_c6v\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c6v\_ .loopText,#chatgpt-mermaid-\_r_c6v\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c6v\_ .sectionTitle,#chatgpt-mermaid-\_r_c6v\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c6v\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_c6v\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c6v\_ .noteText,#chatgpt-mermaid-\_r_c6v\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_c6v\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_c6v\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_c6v\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_c6v\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_c6v\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_c6v\_ .actor-man circle,#chatgpt-mermaid-\_r_c6v\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_c6v\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c6v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c6v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c6v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c6v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c6v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c6v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c6v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Linearizable readConfirm current leadershipCurrent-term acknowledgmentsWait until applied >= read indexState readyRead result

ReadIndex avoids writing every read to the consensus log, but still requires correct authority and application-progress handling.

### **8.3 Leader leases**

Leader leases can reduce coordination costs by allowing certain reads during a bounded period of established authority.

Correctness depends on assumptions such as:

- Clock drift bounds.
- Lease duration.
- Election timing.
- Renewal semantics.
- Process pauses.
- Membership stability.

An ordinary application timeout is not a safe distributed lease.

A process can pause for longer than its lease duration and resume without realizing that another process now holds authority.

### **8.4 Fencing tokens**

Fencing protects external resources from stale authority holders.

Suppose:

```plaintext
Worker A obtains fencing token 41.
Worker A pauses.

Worker B obtains fencing token 42.
Worker B updates the protected resource.

Worker A resumes and attempts a write with token 41.
```

The resource must reject token 41.

### **8.5 SQL Server fencing example**

```sql
CREATE TABLE dbo.ResourceAuthority
(
    ResourceId bigint NOT NULL PRIMARY KEY,
    AuthorityEpoch bigint NOT NULL,
    ResourceValue bigint NOT NULL
);
```

An atomic conditional update:

```sql
UPDATE dbo.ResourceAuthority
SET ResourceValue = @NewValue,
    AuthorityEpoch = @Epoch
WHERE ResourceId = @ResourceId
  AND AuthorityEpoch <= @Epoch;

IF @@ROWCOUNT = 0
BEGIN
    THROW 50001, 'Stale authority or missing resource', 1;
END;
```

The token must originate from a trusted authority protocol.

All relevant write paths must enforce the fencing rule. Multiple operations using the same epoch still require appropriate concurrency and idempotency controls.

Fencing protects against stale holders once the protected resource has observed a newer epoch. It does not magically prevent every stale operation before that transition is established.

### **8.6 C# authority-aware repository example**

```csharp
using Microsoft.Data.SqlClient;
using System.Data;

public sealed class StaleAuthorityException : Exception
{
    public StaleAuthorityException()
        : base("The supplied authority epoch is stale.")
    {
    }
}

public sealed class AuthorityRepository
{
    private readonly string _connectionString;

    public AuthorityRepository(string connectionString)
    {
        _connectionString = connectionString;
    }

    public async Task UpdateAsync(
        long resourceId,
        long epoch,
        long value,
        CancellationToken cancellationToken)
    {
        await using var connection =
            new SqlConnection(_connectionString);

        await connection.OpenAsync(cancellationToken);

        await using var command = connection.CreateCommand();

        command.CommandText = """
            UPDATE dbo.ResourceAuthority
            SET ResourceValue = @Value,
                AuthorityEpoch = @Epoch
            WHERE ResourceId = @ResourceId
              AND AuthorityEpoch <= @Epoch;
            """;

        command.Parameters.Add(
            "@ResourceId", SqlDbType.BigInt).Value = resourceId;

        command.Parameters.Add(
            "@Epoch", SqlDbType.BigInt).Value = epoch;

        command.Parameters.Add(
            "@Value", SqlDbType.BigInt).Value = value;

        int affected = await command.ExecuteNonQueryAsync(
            cancellationToken);

        if (affected != 1)
            throw new StaleAuthorityException();
    }
}
```

This example is illustrative and has not been compiled or executed against SQL Server.

It does not implement token issuance, authenticated authority, multi-resource transactions or unknown-outcome resolution.

## **9. Membership changes, snapshots and recovery**

### **9.1 The danger of changing membership directly**

Suppose the original configuration is:

```plaintext
C_old = {A, B, C}
```

The proposed configuration is:

```plaintext
C_new = {C, D, E}
```

The old configuration can form majority `{A,B}`.

The new configuration can form majority `{D,E}`.

These majorities do not intersect.

If both configurations independently become active, they could commit conflicting decisions.

### **9.2 Joint consensus**

Raft joint consensus introduces an intermediate configuration requiring separate majority approval from both the old and new memberships.

The joint configuration is itself represented through the consensus protocol.

The exact rules for activating and committing configurations are essential to safety.

### **9.3 Learners and nonvoting replicas**

A learner receives replicated data without participating as a voter.

This is useful when adding a new node:

```plaintext
Provision new node
    → Join as learner
    → Transfer snapshot
    → Catch up remaining log
    → Validate health
    → Promote through membership protocol
```

Immediately introducing a lagging or unhealthy voting member can unnecessarily reduce availability.

### **9.4 Log compaction**

A replicated log grows continuously.

At 5,000 commands per second with an average encoded entry size of 512 bytes:

\\[ 5000\times512=2.56\text{ MB/s} \\]

Daily raw log growth:

\\[ 2.56\times86400=221.184\text{ GB/day} \\]

This excludes metadata, indexes, filesystem overhead and replication copies.

Log compaction replaces an applied prefix with a state-machine snapshot.

```plaintext
Before:

[1][2][3][4][5][6][7][8][9][10]

After:

[Snapshot through index 7][8][9][10]
```

### **9.5 Snapshot metadata**

A snapshot commonly contains:

```plaintext
lastIncludedIndex
lastIncludedTerm
stateMachineState
membershipConfiguration
formatVersion
integrityMetadata
```

If the state machine includes client deduplication records, those records must be included or otherwise recovered consistently.

Otherwise, retrying an operation after snapshot recovery may repeat an already executed business effect.

### **9.6 InstallSnapshot**

A leader uses snapshot transfer when a follower is too far behind to recover using retained log entries.

Conceptual RPC:

```protobuf
message InstallSnapshotRequest {
    uint64 term = 1;
    string leader_id = 2;
    uint64 last_included_index = 3;
    uint64 last_included_term = 4;
    uint64 offset = 5;
    bytes data = 6;
    bool done = 7;
}
```

Production snapshot transfer must consider integrity verification, chunking, cancellation, resource throttling, atomic installation and compatibility.

### **9.7 Recovery ordering**

A safe crash-recovery architecture must establish consistency between:

- Persisted consensus log.
- Current term and vote.
- Installed snapshot.
- Applied state-machine position.
- Client deduplication state.
- Membership metadata.

A durable state machine must not report an applied index beyond its actual durable effects.

Conversely, replaying a committed operation must not repeat an irreversible external payment.

## **10. Other consensus algorithms and Byzantine fault tolerance**

### **10.1 Viewstamped Replication**

Viewstamped Replication uses views and a designated primary to coordinate replicated operations.

Conceptually:

```plaintext
View number
Primary identity
Operation number
Commit number
Replicated operation log
```

A view-change protocol establishes a new primary while preserving the necessary committed history.

It shares many architectural ideas with Paxos and Raft.

### **10.2 Zab**

ZooKeeper Atomic Broadcast, or Zab, supports ordered broadcast and primary-backup coordination in ZooKeeper.

Important concepts include:

- Leadership epochs.
- Leader discovery.
- Synchronization.
- Atomic broadcast.
- Ordered transaction identifiers.

ZooKeeper's read semantics must still be considered independently from its ordered write protocol. Ordinary local reads can be stale.

### **10.3 Algorithm comparison**

| Algorithm               | Failure model    | Primary design focus                              |
| ----------------------- | ---------------- | ------------------------------------------------- |
| Basic Paxos             | Crash faults     | Single-decision agreement                         |
| Multi-Paxos             | Crash faults     | Repeated ordered decisions                        |
| Raft                    | Crash faults     | Understandable replicated log                     |
| Viewstamped Replication | Crash faults     | Primary-backup state-machine replication          |
| Zab                     | Crash faults     | Ordered primary-based broadcast                   |
| PBFT                    | Byzantine faults | Replicated state machine despite arbitrary faults |
| HotStuff                | Byzantine faults | Leader-based BFT with chained quorum certificates |

### **10.4 Byzantine failures**

A Byzantine participant may send different information to different recipients.

For example:

```plaintext
Node A tells B: Accept Payment-X
Node A tells C: Accept Payment-Y
```

A crash-fault protocol assumes participants follow the protocol while operational.

A Byzantine-fault protocol must account for participants that violate protocol rules.

### **10.5 Byzantine quorum mathematics**

In the conventional authenticated partially synchronous PBFT-style setting:

\\[ N\ge3f+1 \\]

A typical quorum size is:

\\[ Q=2f+1 \\]

For \\(N=3f+1\\), two such quorums intersect in at least:

\\[ 2(2f+1)-(3f+1)=f+1 \\]

Since at most \\(f\\) participants are Byzantine, the intersection contains at least one correct participant.

| Tolerated Byzantine faults | Typical minimum replicas | Quorum |
| -------------------------- | ------------------------ | ------ |
| 1                          | 4                        | 3      |
| 2                          | 7                        | 5      |
| 3                          | 10                       | 7      |
| 4                          | 13                       | 9      |
| 5                          | 16                       | 11     |

These bounds apply to the specified protocol family and assumptions, not every possible Byzantine agreement model.

### **10.6 PBFT protocol overview**

Practical Byzantine Fault Tolerance commonly uses the following normal-case phases.

Classic PBFT includes substantial replica-to-replica communication, commonly resulting in quadratic message complexity in its normal agreement phases.

Modern BFT protocols use techniques such as quorum certificates, signature aggregation and pipelining to improve scalability.

### **10.7 Does enterprise banking require BFT?**

Not necessarily.

A conventional bank operating trusted infrastructure may reasonably use crash-fault consensus together with:

- Strong workload identity.
- Access control.
- Tamper-evident audit.
- Network isolation.
- Durable backups.
- Operational segregation of duties.
- Financial reconciliation.

BFT becomes more relevant when mutually distrustful organizations jointly operate a replicated system or when arbitrary participant compromise is explicitly part of the required fault model.

BFT does not automatically establish the correctness of business inputs or financial rules.

## **11. Consensus in real database and infrastructure platforms**

### **11.1 Technology comparison**

| Platform                | Consensus or coordination mechanism                           | Scope                                      |
| ----------------------- | ------------------------------------------------------------- | ------------------------------------------ |
| etcd                    | Raft                                                          | Replicated key-value state                 |
| Consul                  | Raft                                                          | Server-side catalog and coordination state |
| ZooKeeper               | Zab                                                           | Coordination metadata and ordered updates  |
| CockroachDB             | Raft                                                          | Replicated data ranges                     |
| TiKV                    | Raft                                                          | Replicated storage regions                 |
| Kafka KRaft             | Raft-derived metadata quorum                                  | Cluster metadata                           |
| MySQL Group Replication | Group communication and certification                         | Replicated transaction coordination        |
| SQL Server AG           | Cluster coordination and log replication                      | Database availability                      |
| PostgreSQL with Patroni | External distributed configuration store plus WAL replication | Leader management and database HA          |

### **11.2 etcd**

etcd is a distributed key-value system widely used for infrastructure coordination.

Its architecture combines:

```plaintext
Client API
    → Raft proposal
    → Replicated WAL
    → Committed entry
    → MVCC key-value application
    → Client response
```

etcd is particularly suitable for relatively small coordination and configuration datasets.

It should not be treated as a general-purpose high-volume financial ledger database.

Example health investigation:

```bash
etcdctl endpoint status --cluster -w table
etcdctl endpoint health --cluster
etcdctl member list -w table
```

Relevant investigation areas include leader identity, Raft term, committed index, applied index, database size and proposal latency.

### **11.3 Kubernetes and etcd**

\#chatgpt-mermaid-\_r_c9b\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c9b\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c9b\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c9b\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c9b\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9b\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c9b\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c9b\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c9b\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c9b\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c9b\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c9b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9b\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9b\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c9b\_ p{margin:0;}#chatgpt-mermaid-\_r_c9b\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9b\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9b\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9b\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c9b\_ .label text,#chatgpt-mermaid-\_r_c9b\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9b\_ .node rect,#chatgpt-mermaid-\_r_c9b\_ .node circle,#chatgpt-mermaid-\_r_c9b\_ .node ellipse,#chatgpt-mermaid-\_r_c9b\_ .node polygon,#chatgpt-mermaid-\_r_c9b\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c9b\_ .rough-node .label text,#chatgpt-mermaid-\_r_c9b\_ .node .label text,#chatgpt-mermaid-\_r_c9b\_ .image-shape .label,#chatgpt-mermaid-\_r_c9b\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c9b\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c9b\_ .rough-node .label,#chatgpt-mermaid-\_r_c9b\_ .node .label,#chatgpt-mermaid-\_r_c9b\_ .image-shape .label,#chatgpt-mermaid-\_r_c9b\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c9b\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c9b\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9b\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9b\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c9b\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c9b\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c9b\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c9b\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c9b\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c9b\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c9b\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9b\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9b\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c9b\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9b\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c9b\_ .icon-shape,#chatgpt-mermaid-\_r_c9b\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c9b\_ .icon-shape p,#chatgpt-mermaid-\_r_c9b\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c9b\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c9b\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c9b\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c9b\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c9b\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c9b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c9b\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c9b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c9b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9b\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c9b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9b\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c9b\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c9b\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c9b\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c9b\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c9b\_ .node rect,#chatgpt-mermaid-\_r_c9b\_ .node circle,#chatgpt-mermaid-\_r_c9b\_ .node ellipse,#chatgpt-mermaid-\_r_c9b\_ .node polygon,#chatgpt-mermaid-\_r_c9b\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c9b\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c9b\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c9b\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c9b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9b\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}kubectl / Controllers /OperatorsKubernetes API Serveretcd clientetcd leaderetcd followeretcd followerCommitted Kubernetes state

etcd establishes consensus over persisted Kubernetes API state.

It does not mean every controller or workload is executing synchronously with that state.

Controllers observe desired state and reconcile actual state asynchronously.

This distinction is essential for understanding Kubernetes eventual reconciliation.

### **11.4 CockroachDB and TiKV**

These systems partition their data into replicated ranges or regions.

Each replication group has its own consensus state.

Multiple consensus groups distribute leadership and storage responsibility across physical nodes.

This architecture avoids placing every database operation through one global Raft leader.

However, a transaction touching multiple ranges requires additional distributed transaction coordination.

Consensus within each range does not automatically provide atomicity across ranges.

### **11.5 Kafka KRaft**

Kafka's KRaft architecture uses a metadata quorum to manage cluster metadata.

Examples include:

```plaintext
Broker registration
Topic definitions
Partition assignments
Leader and replica metadata
Configuration changes
```

Kafka partition data replication has its own protocol and semantics.

It is incorrect to assume every Kafka data partition is simply an independent implementation of ordinary Raft.

### **11.6 SQL Server Availability Groups**

SQL Server Availability Groups combine database log replication with availability-group and cluster-management mechanisms.

```plaintext
Cluster authority and failover coordination
                    +
SQL Server transaction log replication
                    +
Primary/secondary database role management
```

The cluster quorum and database replication acknowledgment conditions are different concepts.

A healthy cluster quorum does not prove every secondary has replayed every transaction.

Likewise, synchronous log hardening is not a complete general-purpose Raft implementation.

Useful diagnostic query:

```sql
SELECT
    replica_id,
    role_desc,
    operational_state_desc,
    connected_state_desc,
    recovery_health_desc,
    synchronization_health_desc
FROM sys.dm_hadr_availability_replica_states;
```

Database-level replication progress:

```sql
SELECT
    database_id,
    synchronization_state_desc,
    last_hardened_lsn,
    last_redone_lsn,
    log_send_queue_size,
    redo_queue_size
FROM sys.dm_hadr_database_replica_states;
```

SQL Server engine source is proprietary. These supported diagnostic interfaces provide observable evidence, not direct proof of internal algorithm implementation.

### **11.7 PostgreSQL with Patroni**

PostgreSQL physical streaming replication is not itself a general-purpose Raft consensus protocol.

Patroni can use an external distributed configuration store, such as etcd or Consul, for leader coordination.

\#chatgpt-mermaid-\_r_ca5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ca5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ca5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ca5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ca5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ca5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ca5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ca5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ca5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ca5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ca5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ca5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ca5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ca5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ca5\_ p{margin:0;}#chatgpt-mermaid-\_r_ca5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ca5\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ca5\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ca5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ca5\_ .label text,#chatgpt-mermaid-\_r_ca5\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ca5\_ .node rect,#chatgpt-mermaid-\_r_ca5\_ .node circle,#chatgpt-mermaid-\_r_ca5\_ .node ellipse,#chatgpt-mermaid-\_r_ca5\_ .node polygon,#chatgpt-mermaid-\_r_ca5\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ca5\_ .rough-node .label text,#chatgpt-mermaid-\_r_ca5\_ .node .label text,#chatgpt-mermaid-\_r_ca5\_ .image-shape .label,#chatgpt-mermaid-\_r_ca5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ca5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ca5\_ .rough-node .label,#chatgpt-mermaid-\_r_ca5\_ .node .label,#chatgpt-mermaid-\_r_ca5\_ .image-shape .label,#chatgpt-mermaid-\_r_ca5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ca5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ca5\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ca5\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ca5\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ca5\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ca5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ca5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ca5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ca5\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ca5\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ca5\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ca5\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ca5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ca5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ca5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ca5\_ .icon-shape,#chatgpt-mermaid-\_r_ca5\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ca5\_ .icon-shape p,#chatgpt-mermaid-\_r_ca5\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ca5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ca5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ca5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ca5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ca5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ca5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ca5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ca5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ca5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ca5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ca5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ca5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ca5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ca5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ca5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ca5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ca5\_ .node rect,#chatgpt-mermaid-\_r_ca5\_ .node circle,#chatgpt-mermaid-\_r_ca5\_ .node ellipse,#chatgpt-mermaid-\_r_ca5\_ .node polygon,#chatgpt-mermaid-\_r_ca5\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ca5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ca5\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ca5\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ca5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ca5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Distributed configurationstorePatroni APatroni BPatroni CPostgreSQL primaryPostgreSQL standbyPostgreSQL standbyWAL replicationWAL replication

The external store coordinates authority. PostgreSQL manages database durability and WAL replay.

Both layers must be correctly configured to prevent unsafe promotion and divergent histories.

Useful commands for a configured environment:

```bash
patronictl list
patronictl topology
```

SQL inspection:

```sql
SELECT
    pg_is_in_recovery(),
    pg_current_wal_lsn();
```

Run `pg_current_wal_lsn()` on an appropriate primary connection. On standbys, use receive and replay progress functions instead.

### **11.8 MySQL Group Replication**

MySQL Group Replication combines group communication, transaction certification and replicated execution.

Important mechanisms include:

- Group membership.
- Transaction write sets.
- Certification.
- Ordered group communication.
- Single-primary or multi-primary operation.
- Distributed recovery.
- Configurable consistency behavior.

Inspect group members:

```sql
SELECT
    MEMBER_ID,
    MEMBER_HOST,
    MEMBER_PORT,
    MEMBER_STATE,
    MEMBER_ROLE
FROM performance_schema.replication_group_members;
```

Group Replication should not be described as merely Raft applied to InnoDB.

Its transaction certification and replication semantics differ.

## **12. Build from scratch — BankDDS v0.3**

### **12.1 Actual implementation deliverable**

**BankDDS v0.3 — Educational Raft Consensus**

Extended from the actual BankDDS v0.2 archive.

Download BankDDS v0.3

Complete regression suite

# **37 / 37**

Actual execution time

# **0.016 s**

Inherited tests

# **27 passed**

New Raft tests

# **10 passed**

All eight original archive files preserved byte-for-byte

Actual ZIP integrity verified

I opened the actual `bankdds_v02.zip`, inspected its inherited network simulator, extracted its files and implemented the new Raft module using that simulator.

No reconstruction of the previous package was necessary.

### **12.2 Package structure**

```plaintext
bankdds_v03/
├── simulator.py
├── consistency.py
├── raft.py                   NEW
├── test_simulator.py
├── test_consistency.py
├── test_raft.py              NEW
├── README.md
├── README-v01.md
├── README-v03.md             NEW
├── regression-v01.txt
├── regression.txt
└── regression-v03.txt        NEW
```

| New file           | Purpose                                |
| ------------------ | -------------------------------------- |
| raft.py            | Raft protocol simulator                |
| test_raft.py       | Ten new regression tests               |
| README-v03.md      | Execution instructions and limitations |
| regression-v03.txt | Actual complete regression output      |

### **12.3 Internal architecture**

The new module uses the existing JSON-based deterministic network rather than creating an unrelated transport implementation.

The inherited consistency register and history checker remain available independently.

### **12.4 Actual peer state implementation**

```python
from dataclasses import dataclass, field

@dataclass
class Peer:
    term: int = 0
    vote: str | None = None

    log: list = field(
        default_factory=lambda: [(0, None)]
    )

    role: str = 'follower'
    commit: int = 0

    applied: list = field(default_factory=list)
    votes: set = field(default_factory=set)

    next: dict = field(default_factory=dict)
    match: dict = field(default_factory=dict)
```

The initial log entry is a sentinel at index zero.

Actual commands are restricted to integers. The state machine deterministically appends committed integer commands to an applied list.

### **12.5 Actual election implementation**

```python
def elect(self, n):
    if not self.net.nodes[n].online:
        raise RuntimeError('offline')

    p = self.peers[n]

    p.term += 1
    p.role = 'candidate'
    p.vote = n
    p.votes = {n}

    for b in self.peers:
        if b != n:
            self.send(
                n, b, 'vote',
                last=len(p.log)-1,
                lastterm=p.log[-1][0]
            )

    self.win(n)
```

The candidate increments its term, records its own vote and sends vote requests using the inherited network.

The election is triggered explicitly by the experiment driver. There are no autonomous election timers.

### **12.6 Majority election**

```python
def win(self, n):
    p = self.peers[n]

    if (
        p.role == 'candidate'
        and len(p.votes) >= self.q
    ):
        assert self.elected.setdefault(
            p.term, n
        ) == n

        p.role = 'leader'

        p.next = {
            b: len(p.log)
            for b in self.peers
            if b != n
        }

        p.match = {
            b: 0
            for b in p.next
        }
```

Votes are tracked in a set, preventing duplicate responses from the same voter from being counted multiple times.

The `elected` dictionary is a simulator-level safety monitor, not a distributed coordination service.

### **12.7 Actual proposal implementation**

```python
def propose(self, n, value):
    p = self.peers[n]

    if (
        not self.net.nodes[n].online
        or p.role != 'leader'
    ):
        raise RuntimeError('not leader')

    if type(value) is not int:
        raise ValueError('integer command')

    p.log.append((p.term, value))

    self.advance(n)

    return len(p.log) - 1
```

An important implementation boundary:

`propose()`**&#x20;returns a local log index, not a successful distributed commit acknowledgment.**

An isolated old leader may append a local uncommitted entry.

It cannot commit that entry without sufficient valid majority evidence.

### **12.8 Actual replication implementation**

```python
def replicate(self, n):
    p = self.peers[n]

    if (
        not self.net.nodes[n].online
        or p.role != 'leader'
    ):
        raise RuntimeError('not leader')

    for b, i in p.next.items():
        self.send(
            n, b, 'append',
            prev=i-1,
            prevterm=p.log[i-1][0],
            entries=p.log[i:],
            commit=p.commit
        )
```

The leader sends each follower the required preceding position and missing log suffix.

Empty suffixes can propagate the current commit index.

### **12.9 Actual commitment implementation**

```python
def advance(self, n):
    p = self.peers[n]

    for i in range(
        len(p.log)-1,
        p.commit,
        -1
    ):
        replicated = (
            1 + sum(
                v >= i
                for v in p.match.values()
            )
        )

        if (
            p.log[i][0] == p.term
            and replicated >= self.q
        ):
            p.commit = i
            self.apply(p)
            break
```

This implements the current-term majority commitment rule.

The leader counts itself plus followers whose known matching positions cover the candidate entry.

### **12.10 Actual state-machine application**

```python
def apply(self, p):
    while len(p.applied) < p.commit:
        i = len(p.applied) + 1

        entry = p.log[i]

        assert self.committed.setdefault(
            i, entry
        ) == entry

        p.applied.append(entry[1])
```

The global `committed` dictionary is an assertion oracle for the educational simulator.

It detects conflicting committed entries across peers. It is not used to coordinate normal distributed decisions.

### **12.11 Actual safety invariant checks**

The package checks:

| Invariant                    | Implemented check                                       |
| ---------------------------- | ------------------------------------------------------- |
| Election uniqueness          | One recorded leader per term                            |
| Commit bounds                | Commit index remains inside the local log               |
| Application bounds           | Applied length equals commit index                      |
| Application order            | Applied commands equal the committed log prefix         |
| Committed agreement          | Committed entries agree with the simulator's evidence   |
| Log matching                 | Equal index and term imply equal preceding prefixes     |
| Committed-entry preservation | Conflict repair cannot delete a locally committed entry |

These checks provide useful runtime evidence. They are not a formal proof of the complete protocol.

### **12.12 Running the implementation**

```bash
unzip bankdds_v03.zip -d bankdds_v03

cd bankdds_v03

python3 -m unittest -v
```

Python 3.10 or later is required for the type syntax used by the new module.

No third-party packages are required.

### **12.13 Laboratory A — Leader election**

```python
from raft import Raft

r = Raft(["A", "B", "C"])

r.elect("A")
r.drain()

for name, peer in r.peers.items():
    print(name, peer.term, peer.role)
```

Expected result:

```plaintext
A 1 leader
B 1 follower
C 1 follower
```

The equivalent election scenario passed in the actual regression suite.

### **12.14 Laboratory B — Replicated commitment**

```python
r.propose("A", 100)

for _ in range(4):
    r.replicate("A")
    r.drain()

for name, peer in r.peers.items():
    print(
        name,
        peer.commit,
        peer.applied
    )
```

Expected:

```plaintext
A 1 [100]
B 1 [100]
C 1 [100]
```

Multiple explicit replication rounds allow both log replication and subsequent commit-index dissemination.

### **12.15 Laboratory C — Minority partition**

```python
r = Raft("ABC")

r.elect("A")
r.drain()

r.net.partition("A", "B")
r.net.partition("A", "C")

r.propose("A", 100)

for _ in range(4):
    r.replicate("A")
    r.drain()

print(r.peers["A"].log)
print(r.peers["A"].commit)
```

Expected:

```plaintext
[(0, None), (1, 100)]
0
```

The entry exists locally but is not committed.

### **12.16 Laboratory D — New leader and conflicting suffix repair**

```python
r.elect("B")
r.drain()

r.propose("B", 200)

for _ in range(4):
    r.replicate("B")
    r.drain()

r.net.heal("A", "B")
r.net.heal("A", "C")

for _ in range(4):
    r.replicate("B")
    r.drain()

for name, peer in r.peers.items():
    print(name, peer.applied)
```

Expected:

```plaintext
A [200]
B [200]
C [200]
```

The uncommitted command `100` from the isolated leader is replaced by the new leader's committed command `200`.

The actual regression suite includes this scenario and verifies that A rejects subsequent proposals after learning the newer leadership term.

### **12.17 Laboratory E — Split votes**

```python
r = Raft("ABC")

r.elect("A")
r.elect("B")
r.elect("C")

r.drain()

print(r.elected)

r.elect("B")
r.drain()

print(r.elected)
```

Expected:

```plaintext
{}
{2: 'B'}
```

All three candidates initially vote for themselves.

A later election establishes a new term and allows B to win.

### **12.18 Laboratory F — Crash recovery**

```python
r = Raft("ABC")

r.elect("A")
r.drain()

r.crash("B")
r.restart("B")

print(r.peers["B"].term)
print(r.peers["B"].vote)
```

Expected:

```plaintext
1
A
```

The simulated crash preserves the vote and term in memory.

This models the required persistence behavior but does not implement actual disk durability.

### **12.19 Actual regression results**

# **37 tests passed**

Actual complete regression execution

27 inherited tests10 new Raft tests

test_election

Majority leader election

PASS

test_commit

Replication and deterministic application

PASS

test_minority

Minority cannot commit

PASS

test_repair

New leader repairs conflicting suffix

PASS

test_vote_persistence

Vote survives simulated crash

PASS

test_stale_candidate

Reject candidate with stale log

PASS

test_current_term

Current-term commitment restriction

PASS

test_single

Single-voter consensus

PASS

test_split_vote

Split election followed by successful election

PASS

test_duplicate_vote

Duplicate vote cannot inflate quorum

PASS

Actual final terminal output:

```plaintext
----------------------------------------------------------------------
Ran 37 tests in 0.016s

OK
```

During development, the current-term commitment test initially failed because its setup had already propagated the previous leader's commit index to the future leader.

I corrected the test schedule to crash the original leader after replication but before commit-index dissemination. The final test therefore exercises the intended previous-term commitment restriction.

All 37 tests subsequently passed.

### **12.20 Implemented versus proposed capabilities**

| Capability                           | BankDDS v0.3    |
| ------------------------------------ | --------------- |
| Actual inherited network integration | Implemented     |
| Terms and voting                     | Implemented     |
| Explicit election rounds             | Implemented     |
| Majority election                    | Implemented     |
| Candidate log eligibility            | Implemented     |
| Replicated logs                      | Implemented     |
| Conflict repair                      | Implemented     |
| Current-term commitment              | Implemented     |
| Deterministic application            | Implemented     |
| Safety assertions                    | Implemented     |
| Simulated persistent term and vote   | Implemented     |
| Automatic election timers            | Not implemented |
| Actual durable WAL                   | Not implemented |
| ReadIndex                            | Not implemented |
| Leader leases                        | Not implemented |
| External fencing enforcement         | Not implemented |
| Joint consensus                      | Not implemented |
| Snapshot installation                | Not implemented |
| Client request deduplication         | Not implemented |
| Byzantine fault tolerance            | Not implemented |

## **13. Consensus performance engineering and observability**

### **13.1 Consensus write latency**

A simplified stable-leader write-latency model is:

\\[ T\_{write}\approx T\_{client}+T\_{leader}+T\_{quorum}+T\_{apply} \\]

Where quorum latency includes network communication and required follower persistence.

Actual implementations may overlap some stages.

Illustrative follower acknowledgment times:

| Follower | Acknowledgment time |
| -------- | ------------------- |
| B        | 2 ms                |
| C        | 4 ms                |
| D        | 15 ms               |
| E        | 45 ms               |

In a five-voter cluster, the leader needs two additional votes or replication acknowledgments for a majority.

If all other conditions are satisfied, the quorum contribution can be approximately 4 ms rather than 45 ms.

### **13.2 Interactive consensus latency calculator**

### **Illustrative consensus performance model**

Quorum network RTT

**4 ms**

Follower persistence

**1 ms**

Leader processing and persistence

**1 ms**

Commands per batch

**16**

Modeled round latency

# **6.0 ms**

Sequential batch throughput

# **2,667**

commands/s

Illustrative serialized-round model. Excludes batching delay, queueing, pipelining, client RTT, contention and other resource limits. Not a benchmark or universal throughput ceiling.

### **13.3 Batching**

Suppose a consensus round takes 5 ms.

Without batching:

\\[ X=\frac{1}{0.005}=200 \\]

Approximately 200 sequential rounds per second.

With 32 commands per batch:

\\[ X=\frac{32}{0.005}=6400 \\]

Approximately 6,400 commands per second under this simplified model.

Batching amortizes network, protocol and persistence overhead.

However, waiting to form a batch can increase low-load request latency.

### **13.4 Pipelining**

Without pipelining:

```plaintext
Send batch 1 → Wait → ACK
Send batch 2 → Wait → ACK
Send batch 3 → Wait → ACK
```

With pipelining:

```plaintext
Send batch 1 ───────── ACK
    Send batch 2 ───────── ACK
        Send batch 3 ───────── ACK
```

Multiple in-flight batches improve resource utilization.

The implementation must still preserve log ordering, track outstanding requests, handle rejection and maintain valid commitment evidence.

### **13.5 Slow follower behavior**

A slow follower does not necessarily increase foreground write latency if a healthy majority remains fast.

However, persistent lag can cause:

- Log retention growth.
- Increased recovery time.
- Snapshot transfer.
- Reduced failure tolerance.
- Greater risk during subsequent failures.

The slowest follower may not determine current latency, but it can materially affect future resilience.

### **13.6 Multi-region placement**

| Placement                             | Main trade-off                                                   |
| ------------------------------------- | ---------------------------------------------------------------- |
| Three voters in one availability zone | Low latency, weak zone-failure resilience                        |
| Three voters across three zones       | Regional resilience, additional network latency                  |
| Five voters across multiple zones     | Two-voter failure tolerance under suitable placement             |
| Three voters across three regions     | Regional failure resilience, WAN coordination latency            |
| Majority local with remote learners   | Lower foreground latency, different regional recovery guarantees |

A remote learner does not count toward the voting majority.

A deployment must explicitly document whether regional failure survival requires synchronous cross-region durability.

### **13.7 Proposed consensus metrics**

| Metric                                     | Purpose                               |
| ------------------------------------------ | ------------------------------------- |
| `dds_consensus_term`                       | Current leadership term               |
| `dds_consensus_has_leader`                 | Leader availability                   |
| `dds_consensus_leader_changes_total`       | Election instability                  |
| `dds_consensus_proposals_pending`          | Uncommitted proposal backlog          |
| `dds_consensus_commit_index`               | Committed log progress                |
| `dds_consensus_applied_index`              | State-machine application progress    |
| `dds_consensus_match_index`                | Per-follower replication progress     |
| `dds_consensus_append_rejections_total`    | Log inconsistency and repair activity |
| `dds_consensus_proposal_duration_seconds`  | Proposal latency                      |
| `dds_consensus_wal_fsync_duration_seconds` | Durable log latency                   |
| `dds_consensus_snapshot_bytes_total`       | Snapshot transfer volume              |
| `dds_consensus_invariant_violations_total` | Detected safety failures              |

These are proposed normalized metrics for future BankDDS instrumentation.

### **13.8 Prometheus examples**

State-machine application backlog:

```promql
dds_consensus_commit_index
-
dds_consensus_applied_index
```

Frequent leader changes:

```promql
increase(
  dds_consensus_leader_changes_total[10m]
) > 3
```

P99 proposal latency:

```promql
histogram_quantile(
  0.99,
  sum by (le, cluster) (
    rate(
      dds_consensus_proposal_duration_seconds_bucket[5m]
    )
  )
)
```

Thresholds should be calibrated to workload characteristics and operational objectives.

### **13.9 Illustrative consensus dashboard**

### **Consensus cluster overview**

Synthetic data

Current leader

# **Node B**

Current term

# **42**

Healthy voters

# **5 / 5**

Proposal latency P99

# **8.4 ms**

**Follower replication lag — entries**

Follower AFollower CFollower D

030609012010:0010:0510:1010:1510:2010:25

Commit index: 105,420

Leader B

105,420

0 behind

Follower A

105,420

0 behind

Follower C

105,418

2 behind

Follower D

105,412

8 behind

Follower E

105,419

1 behind

All dashboard values and performance calculations are illustrative, not measurements from a deployed consensus cluster.

## **14. Enterprise banking architecture and production incident handling**

### **14.1 Case study — Authoritative payment processing**

A bank operates a distributed payment platform across several availability zones.

The system must prevent two independent processors from simultaneously acting as the authoritative owner of the same payment partition.

A suitable conceptual architecture:

\#chatgpt-mermaid-\_r_chc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_chc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_chc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_chc\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_chc\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_chc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_chc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_chc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_chc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_chc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_chc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_chc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_chc\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_chc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_chc\_ p{margin:0;}#chatgpt-mermaid-\_r_chc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_chc\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_chc\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_chc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_chc\_ .label text,#chatgpt-mermaid-\_r_chc\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_chc\_ .node rect,#chatgpt-mermaid-\_r_chc\_ .node circle,#chatgpt-mermaid-\_r_chc\_ .node ellipse,#chatgpt-mermaid-\_r_chc\_ .node polygon,#chatgpt-mermaid-\_r_chc\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_chc\_ .rough-node .label text,#chatgpt-mermaid-\_r_chc\_ .node .label text,#chatgpt-mermaid-\_r_chc\_ .image-shape .label,#chatgpt-mermaid-\_r_chc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_chc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_chc\_ .rough-node .label,#chatgpt-mermaid-\_r_chc\_ .node .label,#chatgpt-mermaid-\_r_chc\_ .image-shape .label,#chatgpt-mermaid-\_r_chc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_chc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_chc\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_chc\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_chc\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_chc\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_chc\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_chc\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_chc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_chc\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_chc\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_chc\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_chc\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_chc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_chc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_chc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_chc\_ .icon-shape,#chatgpt-mermaid-\_r_chc\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_chc\_ .icon-shape p,#chatgpt-mermaid-\_r_chc\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_chc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_chc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_chc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_chc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_chc\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_chc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_chc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_chc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_chc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_chc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_chc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_chc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_chc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_chc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_chc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_chc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_chc\_ .node rect,#chatgpt-mermaid-\_r_chc\_ .node circle,#chatgpt-mermaid-\_r_chc\_ .node ellipse,#chatgpt-mermaid-\_r_chc\_ .node polygon,#chatgpt-mermaid-\_r_chc\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_chc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_chc\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_chc\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_chc\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_chc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment APIPartition routerAuthoritative paymentprocessorConsensus coordinationgroupTransactional paymentdatabaseLedger journalIdempotency registryTransactional outboxSettlement integrationExternal settlement networkReconciliationAuthority epoch

Consensus coordinates write authority.

The database enforces transactional invariants.

The outbox coordinates durable publication.

Reconciliation resolves external financial outcomes.

None of these responsibilities should be silently substituted for another.

### **14.2 Consensus does not guarantee financial correctness**

Suppose every replica agrees on:

```plaintext
Debit account by SGD 500
Debit account by SGD 500
```

Consensus has successfully established agreement.

But if the two commands represent retries of the same payment, the system may have duplicated the financial effect.

A replicated financial state machine must implement additional business rules:

\\[ Unique(OperationID) \\]

\\[ DebitAmount=CreditAmount \\]

\\[ AvailableBalance\ge RequiredDebit \\]

\\[ Currency\_{debit}=Currency\_{credit} \\]

Consensus guarantees agreement about commands. It does not determine whether those commands are financially valid.

### **14.3 Unknown commit outcomes**

Consider:

```plaintext
Client sends Payment-123
Leader commits Payment-123
Leader crashes before responding
Client receives timeout
```

The client does not know whether the payment succeeded.

A retry must preserve the same operation identity and payload.

A replicated deduplication registry can return the previously recorded result if the operation already committed.

If the same identity is reused with a different payload, the system should reject the conflict.

### **14.4 Consensus versus distributed transaction commit**

| Dimension                   | Consensus                         | Two-phase commit                            |
| --------------------------- | --------------------------------- | ------------------------------------------- |
| Main question               | Which value or history is agreed? | Should all transaction participants commit? |
| Participants                | Replicas or agreement nodes       | Transaction resource managers               |
| Typical success requirement | Protocol quorum                   | Required participants prepare successfully  |
| Failure concern             | Conflicting decisions             | Partial transaction outcome or blocking     |
| Scope                       | Replicated decision               | Atomic transaction across resources         |

A consensus-backed transaction coordinator can improve coordinator fault tolerance.

It does not eliminate the need to prepare and resolve transaction participants.

Lesson 49 will investigate this relationship in detail.

### **14.5 Case study — Three-zone banking deployment**

Assume:

```plaintext
Availability Zone 1: Voter A
Availability Zone 2: Voter B
Availability Zone 3: Voter C
```

| Failure                           | Expected consensus behavior                      |
| --------------------------------- | ------------------------------------------------ |
| One voter crashes                 | Remaining majority can elect and commit          |
| One zone fails                    | Remaining two zones may continue                 |
| Two voters fail                   | No majority; writes stop                         |
| Leader isolated alone             | Majority side may elect new leader               |
| Isolated leader receives requests | Cannot safely acknowledge new majority commits   |
| Old leader rejoins                | Learns newer term and repairs uncommitted suffix |

This behavior assumes the remaining participants can communicate and satisfy the protocol's progress requirements.

### **14.6 Runbook — Leader election storm**

| Step | Investigation                                     |
| ---- | ------------------------------------------------- |
| 1    | Identify term growth and leader-change frequency  |
| 2    | Check voting membership and connectivity          |
| 3    | Inspect network RTT, loss and jitter              |
| 4    | Inspect durable-log fsync latency                 |
| 5    | Inspect CPU throttling and process pauses         |
| 6    | Check recent deployment and configuration changes |
| 7    | Reduce avoidable workload pressure                |
| 8    | Validate stable leadership and committed progress |

Avoid blindly increasing election timeouts without identifying the underlying cause.

### **14.7 Runbook — Loss of quorum**

```plaintext
Detect unavailable majority
    → Declare incident
    → Preserve surviving logs and metadata
    → Identify failed communication paths
    → Restore legitimate voters where possible
    → Validate membership and committed history
    → Restore authoritative operation
    → Reconcile uncertain client requests
```

Forcefully creating a new cluster from a minority can discard committed history.

Such recovery requires explicit authorization, preservation of evidence, fencing of the previous cluster and assessment of potential data loss.

### **14.8 Runbook — Suspected split brain**

First distinguish between multiple processes believing they are leaders and actual conflicting authoritative commits.

Preserve:

- Terms and ballots.
- Membership configurations.
- Commit indices.
- Log contents.
- Client acknowledgments.
- Authority tokens.
- Database transaction evidence.
- External settlement evidence.

If conflicting committed financial effects are suspected, restrict unsafe writes and initiate the BankDBRE incident and reconciliation procedures.

Do not automatically merge divergent financial histories.

### **14.9 Runbook — Follower cannot catch up**

Estimate backlog growth:

\\[ B(t)=B_0+(g-r)t \\]

Where:

- \\(g\\) is leader log-generation rate.
- \\(r\\) is follower catch-up rate.

If \\(r\le g\\), the follower cannot catch up under the current workload.

Illustrative example:

```plaintext
Backlog:         120 GB
Generation rate: 40 MB/s
Catch-up rate:   100 MB/s
```

Net catch-up capacity:

\\[ 100-40=60\text{ MB/s} \\]

Estimated catch-up time:

\\[ \frac{120000}{60}=2000\text{ seconds} \\]

Approximately 33 minutes and 20 seconds, using decimal units and constant rates.

If required entries have already been compacted, snapshot installation may be necessary instead.

## **15. Controlled laboratories, source-code investigation and architecture decisions**

### **15.1 Source-code investigation map**

| Project        | Representative source area  | Investigation target                  |
| -------------- | --------------------------- | ------------------------------------- |
| etcd Raft      | `raft.go`                   | Protocol state transitions            |
| etcd Raft      | `log.go`                    | Log consistency and commitment        |
| etcd Raft      | `rawnode.go`                | Application integration               |
| etcd Raft      | `tracker/`                  | Replication progress and voting       |
| etcd Raft      | `confchange/`               | Membership changes                    |
| etcd           | `server/`                   | Consensus integration and persistence |
| HashiCorp Raft | `raft.go`                   | Leader and follower behavior          |
| HashiCorp Raft | `replication.go`            | Follower replication                  |
| TiKV           | `components/raftstore/`     | Region-level replication              |
| CockroachDB    | `pkg/kv/kvserver/`          | Replicated range integration          |
| Kafka          | `raft/`                     | Metadata quorum protocol              |
| ZooKeeper      | `server/quorum/`            | Zab and quorum coordination           |
| MySQL          | `plugin/group_replication/` | Group replication integration         |

These are representative source locations. Repository structures may change.

No upstream source repository was checked out or executed during this lesson.

### **15.2 Understanding the Raft library integration boundary**

Production Raft libraries frequently separate the protocol state machine from:

- Network transport.
- Disk persistence.
- Application execution.
- Clock and timer management.
- Snapshot storage.

A conceptual integration loop:

```plaintext
Receive message or timer event
    → Advance Raft state machine
    → Obtain pending persistent state
    → Persist required state
    → Send eligible outbound messages
    → Apply committed entries
    → Report completion to Raft library
```

The ordering of persistence and message transmission is critical.

A correct consensus algorithm can become unsafe if its integration layer acknowledges durable state before that state is actually persisted.

### **15.3 Practical laboratory catalog**

| Lab | Experiment                                         | Status   |
| --- | -------------------------------------------------- | -------- |
| 01  | Three-node leader election                         | Executed |
| 02  | Majority log commitment                            | Executed |
| 03  | Minority partition                                 | Executed |
| 04  | Conflicting log repair                             | Executed |
| 05  | Vote persistence across simulated crash            | Executed |
| 06  | Stale candidate rejection                          | Executed |
| 07  | Previous-term commitment restriction               | Executed |
| 08  | Single-voter cluster                               | Executed |
| 09  | Split election recovery                            | Executed |
| 10  | Duplicate vote response                            | Executed |
| 11  | Five-node randomized fault schedules               | Proposed |
| 12  | Durable log crash testing                          | Proposed |
| 13  | Linearizability checking of consensus-backed reads | Proposed |
| 14  | ReadIndex implementation                           | Proposed |
| 15  | Joint consensus membership transition              | Proposed |
| 16  | Snapshot creation and installation                 | Proposed |
| 17  | etcd leader failure experiment                     | Proposed |
| 18  | Kubernetes control-plane quorum failure            | Proposed |
| 19  | PostgreSQL and Patroni failover                    | Proposed |
| 20  | SQL Server AG failover and fencing                 | Proposed |
| 21  | MySQL Group Replication membership failure         | Proposed |
| 22  | Replicated banking deduplication                   | Proposed |

The first ten experiments are represented by actual passing BankDDS tests.

The native database and infrastructure laboratories require isolated environments and were not executed here.

### **15.4 Proposed etcd laboratory**

In a disposable three-member etcd cluster, record the initial status:

```bash
etcdctl endpoint status --cluster -w table
```

Write a test value:

```bash
etcdctl put /lab/consensus/payment-1 accepted
```

Read it:

```bash
etcdctl get /lab/consensus/payment-1
```

Compare with a serializable local read:

```bash
etcdctl get /lab/consensus/payment-1 \
  --consistency=s
```

Then, using the lab environment's process or container controls, stop the current leader.

Observe:

- Leader election duration.
- Term changes.
- Client request failures.
- Committed and applied progress.
- Recovery after the stopped member returns.

Do not perform this experiment on an operational Kubernetes or production etcd cluster without an approved fault-testing procedure.

### **15.5 Production engineering decision matrix**

| Requirement                                | Preferred mechanism                                        |
| ------------------------------------------ | ---------------------------------------------------------- |
| Replicated authoritative metadata          | Established consensus-backed store                         |
| High-volume partitioned transactional data | Per-partition consensus plus transaction layer             |
| Database primary coordination              | Supported HA orchestration and fencing                     |
| Cross-resource atomic transactions         | Transaction coordination protocol                          |
| Stale-owner protection                     | Resource-enforced fencing tokens                           |
| Strong reads                               | Validated ReadIndex or equivalent protocol                 |
| Low-latency bounded-authority reads        | Correct lease protocol                                     |
| Safe node replacement                      | Protocol-supported membership change                       |
| Long-term replica recovery                 | Durable snapshots and log retention                        |
| Mutually distrustful operators             | Evaluate Byzantine fault-tolerant architecture             |
| Irreversible financial operations          | Consensus plus transactional invariants and reconciliation |

### **15.6 Production readiness checklist**

### **Consensus production readiness**

0/15

Document failure and timing assumptions

Place voters across independent failure domains

Persist term and vote before dependent responses

Persist required log state before acknowledgments

Enforce current-term commitment rules

Validate candidate log eligibility

Provide linearizable read semantics where required

Enforce fencing at protected resources

Implement durable client operation deduplication

Validate safe membership changes

Validate snapshot recovery and log compaction

Monitor elections, quorum and replication progress

Test process crashes and network partitions

Verify financial invariants after recovery

Maintain independent backups and recovery procedures

Copy checklist

### **15.7 Architecture decision records**

**ADR-DDS-011 — Consensus-backed authoritative history**

Use established crash-fault consensus protocols where replicated write authority and ordered decisions are required. Do not substitute ordinary majority voting or asynchronous replication.

**ADR-DDS-012 — Raft as the educational consensus implementation**

Extend BankDDS with Raft because its election, replication and safety responsibilities are comparatively explicit. Preserve the inherited deterministic network and consistency modules.

**ADR-DDS-013 — Separate proposal, commitment and application**

Expose these as distinct states. A local append must never be represented as a successful financial commit.

**ADR-DDS-014 — Durable authority and external fencing**

Production consensus implementations must persist protocol state appropriately. External resources must independently enforce authority tokens.

**ADR-DDS-015 — Safe membership and snapshot lifecycle**

Membership transitions and snapshot installation must participate in the supported consensus protocol. Avoid uncoordinated changes to voting configurations.

**ADR-DDS-016 — Financial correctness beyond consensus**

Consensus establishes agreement. Transactional invariants, operation identity, deduplication and reconciliation establish financial correctness.

### **15.8 Technical debt register**

| ID       | Technical debt                          | Priority |
| -------- | --------------------------------------- | -------- |
| DDS-TD30 | No autonomous election timers           | High     |
| DDS-TD31 | No automatic heartbeat scheduler        | High     |
| DDS-TD32 | No actual persistent term, vote or log  | Critical |
| DDS-TD33 | No linearizable read protocol           | Critical |
| DDS-TD34 | No client commit-response abstraction   | High     |
| DDS-TD35 | No durable client deduplication         | Critical |
| DDS-TD36 | No membership reconfiguration           | High     |
| DDS-TD37 | No snapshots or log compaction          | High     |
| DDS-TD38 | No optimized conflict-term hints        | Medium   |
| DDS-TD39 | No randomized fault exploration         | High     |
| DDS-TD40 | No exhaustive model checking            | High     |
| DDS-TD41 | No authenticated transport              | High     |
| DDS-TD42 | No external fencing integration         | Critical |
| DDS-TD43 | No multi-group consensus                | High     |
| DDS-TD44 | No actual distributed process execution | High     |
| DDS-TD45 | Integer-only state machine              | Medium   |

Priority reflects the requirements of a potential production system, not defects that prevent the current educational simulator from serving its limited purpose.

## **16. References, lesson summary and next milestone**

### **16.1 Foundational research papers**

| Research paper                                                                               | Contribution                    |
| -------------------------------------------------------------------------------------------- | ------------------------------- |
| The Part-Time Parliament — Leslie Lamport                                                    | Paxos foundations               |
| Paxos Made Simple — Leslie Lamport                                                           | Accessible Paxos formulation    |
| In Search of an Understandable Consensus Algorithm — Ongaro and Ousterhout                   | Raft                            |
| Impossibility of Distributed Consensus with One Faulty Process — Fischer, Lynch and Paterson | FLP impossibility               |
| Consensus in the Presence of Partial Synchrony — Dwork, Lynch and Stockmeyer                 | Partial synchrony               |
| Viewstamped Replication Revisited — Liskov and Cowling                                       | Viewstamped Replication         |
| Zab: High-performance Broadcast for Primary-backup Systems                                   | ZooKeeper atomic broadcast      |
| Practical Byzantine Fault Tolerance — Castro and Liskov                                      | PBFT                            |
| HotStuff: BFT Consensus with Linearity and Responsiveness                                    | Modern BFT protocol             |
| The Byzantine Generals Problem — Lamport, Shostak and Pease                                  | Byzantine agreement foundations |

Selected research links:

- [Paxos Made Simple](https://lamport.azurewebsites.net/pubs/paxos-simple.pdf?utm_source=chatgpt.com)
- [Raft research paper](https://raft.github.io/raft.pdf?utm_source=chatgpt.com)
- [Raft protocol resources](https://raft.github.io/?utm_source=chatgpt.com)
- [Viewstamped Replication Revisited](https://pmg.csail.mit.edu/papers/vr-revisited.pdf?utm_source=chatgpt.com)
- [Practical Byzantine Fault Tolerance](https://pmg.csail.mit.edu/papers/osdi99.pdf?utm_source=chatgpt.com)

### **16.2 Official documentation and source repositories**

| Technology     | Reference                                                                                                                                                                          |
| -------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| etcd           | [Official documentation](https://etcd.io/docs/?utm_source=chatgpt.com)                                                                                                             |
| etcd Raft      | [Raft source repository](https://github.com/etcd-io/raft?utm_source=chatgpt.com)                                                                                                   |
| HashiCorp Raft | [Source repository](https://github.com/hashicorp/raft?utm_source=chatgpt.com)                                                                                                      |
| Consul         | [Consensus architecture](https://developer.hashicorp.com/consul/docs/architecture/consensus?utm_source=chatgpt.com)                                                                |
| ZooKeeper      | [Official documentation](https://zookeeper.apache.org/doc/current/?utm_source=chatgpt.com)                                                                                         |
| CockroachDB    | [Replication layer](https://www.cockroachlabs.com/docs/stable/architecture/replication-layer?utm_source=chatgpt.com)                                                               |
| TiKV           | [Source repository](https://github.com/tikv/tikv?utm_source=chatgpt.com)                                                                                                           |
| Kafka          | [Official documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                                                                                           |
| PostgreSQL     | [High availability and replication](https://www.postgresql.org/docs/current/high-availability.html?utm_source=chatgpt.com)                                                         |
| Patroni        | [Official documentation](https://patroni.readthedocs.io/?utm_source=chatgpt.com)                                                                                                   |
| SQL Server     | [Always On Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/always-on-availability-groups-sql-server?utm_source=chatgpt.com) |
| MySQL          | [Group Replication documentation](https://dev.mysql.com/doc/refman/8.4/en/group-replication.html?utm_source=chatgpt.com)                                                           |
| Jepsen         | [Distributed systems testing](https://jepsen.io/?utm_source=chatgpt.com)                                                                                                           |

These are established reference entry points. Their current contents and version-specific behavior were not live-verified during this lesson.

### **16.3 Recommended reading**

[Designing Data-Intensive Applications (English, Martin Kleppmann, 2017) - Galaxus](https://images.openai.com/static-rsc-4/N-VE5_Bhk3Ihc9Lz2W2sCSoBbQqZL3ZgG401VBbqIUqNFDYiKdRwUin92C73Gry6v7bQz6tMhkviyb_pKSn1_LRLYLOrf3Y03bNdfkHKUutFvWY4vBdulPSC0S-1yFE4zDhLcGULjg5QE-KJKF87D3uChuVzIr7XjSHwX6auf98?purpose=inline)

**Designing Data-Intensive Applications**

Focus on distributed-system failures, consistency, consensus, replication and distributed transactions.

[Database Internals](https://images.openai.com/static-rsc-4/oPXKta6DzypYZt9lrg6VqWhVqingmcWH3_T77XAGxVyfsi2RxSUt-8wkyHAc_9hbQJ4t3BUqxLI73soL_w_ZPcYSrjq5W7fO3WqN1mAi000ayf_F1L4kAaLtywAQ5VYtR287l3eodh3UtFFn_euYYbq_7Lcsdzd0iaDDasDhNDE?purpose=inline)

**Database Internals**

Focus on distributed replication, failure detection, leader election and consensus algorithms.

[Distributed Systems 4th Edition by Maarten van Steen – BooksNbooks](https://images.openai.com/static-rsc-4/isC4cJgcfvGD3dkILO5INcP4VY64W4dUVZFaYmOcDMTdg4vWhujbsINMPYoU1Uy8tBU-cPiQAMQ1NAFgRSHqzlHErn7KfCQhrKJxc92d0kBgJMXiebXdTC3w6QExoPVSZVa3RHCaFIctni_MelDZ53n4lbdVPwPwWliFe91sgIg?purpose=inline)

**Distributed Systems**

Focus on coordination, fault tolerance, consistency and replication.

### **16.4 Implementation disclosure**

The actual BankDDS v0.2 archive was used as the implementation baseline. All eight inherited files were preserved byte-for-byte.

The new implementation decisions were:

- Fixed voting membership.
- Explicit election and replication rounds.
- Reuse of the inherited deterministic network.
- Integer commands and an append-only applied state machine.
- In-memory retention of protocol state across simulated crashes.
- Simulator-level safety assertions.
- Basic backward conflict repair.

BankDDS v0.3 is not a complete production Raft implementation. It does not provide real durable persistence, automatic timers, linearizable reads, authenticated communication, dynamic membership, snapshot recovery or external resource fencing.

An isolated leader can still append uncommitted local proposals. The simulator does not expose a client-facing successful commit response protocol.

All **37 regression tests were actually executed and passed**. The ZIP archive and inherited-source preservation were verified.

Native database laboratories, upstream source-code execution, C# compilation, exhaustive model checking and distributed performance benchmarks were not performed.

### **16.5 Key engineering principles**

The most important principles from Lesson 47 are:

**Consensus is agreement under explicitly defined failure and timing assumptions.**

Quorum intersection provides the mathematical foundation for preserving decisions across protocol rounds.

Paxos preserves accepted decisions through ballot promises and proposal-selection rules.

Raft establishes replicated history through terms, voting restrictions, log matching and current-term commitment.

Leader election alone does not establish safe external write authority.

Linearizable reads require appropriate authority and application-progress validation.

Membership changes must preserve quorum safety across configurations.

Consensus is not a substitute for transaction atomicity, durability, financial invariants or payment reconciliation.

### **16.6 Master curriculum progress**

# **45.19%**

47 covered · 57 remaining

Phase 01 — Database Performance Engineering

20/20

Phase 02 — Advanced Database Internals Engineering

12/12

Phase 03 — Database Reliability Engineering

12/12

Phase 04 — Distributed Data Systems & Architecture

3/14

Phase 05 — Application & System Performance Engineering

0/16

Phase 06 — Cloud Data Platform Engineering

0/10

Phase 07 — Financial & Banking Data Engineering

0/12

Phase 08 — Advanced Performance Engineering Masterclass

0/8

Progress represents curriculum coverage, not independently assessed mastery.

### **16.7 Phase 04 roadmap**

| Lesson | Topic                                | BankDDS | Status   |
| ------ | ------------------------------------ | ------- | -------- |
| 45     | Distributed Systems Fundamentals     | v0.1    | Complete |
| 46     | Distributed Consistency Models       | v0.2    | Complete |
| 47     | Consensus Algorithms                 | v0.3    | Complete |
| 48     | Distributed Replication Architecture | v0.4    | Next     |
| 49     | Distributed Transactions             | v0.5    | Pending  |
| 50     | Advanced Partitioning & Sharding     | v0.6    | Pending  |
| 51     | Distributed Query Optimizer          | v0.7    | Pending  |
| 52     | Distributed Storage Engine Internals | v0.8    | Pending  |
| 53     | Distributed Indexing Architecture    | v0.9    | Pending  |
| 54     | Event Sourcing & CQRS                | v0.10   | Pending  |
| 55     | Change Data Capture Engineering      | v0.11   | Pending  |
| 56     | Distributed Caching Architecture     | v0.12   | Pending  |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

## **Next lesson — Lesson 48: Distributed Replication Architecture**

Lesson 46 established consistency contracts.

Lesson 47 established consensus and authoritative replicated history.

Lesson 48 will investigate how production distributed data systems organize replication, durability, recovery, data placement and consistency across multiple failure domains.

The emphasis will be on **distributed storage architecture**, building on rather than repeating the database replication internals covered in Lesson 37.

Start Lesson 48 — Distributed Replication Architecture.

Continue Phase 04 — Distributed Data Systems & Architecture with distributed replication fundamentals, state-machine replication, primary-backup replication, single-leader replication, multi-leader replication, leaderless replication, synchronous and asynchronous replication, semi-synchronous replication, chain replication, quorum replication, consensus-backed replication, physical and logical replication, statement-based and row-based replication, operation-based and state-based replication, replication topology design, failure-domain-aware replica placement, geographic replication, cross-region durability, replication groups, voting replicas, nonvoting replicas, learners, witnesses, read replicas, replica promotion, authority epochs, fencing, replication pipelines, log shipping, write-ahead logging, durable acknowledgment, receive-flush-apply watermarks, commit indices, applied indices, replication slots, log retention, backpressure, flow control, batching, pipelining, parallel replication, slow followers, replica lag, read routing, session consistency, bounded staleness, ReadIndex, read repair, hinted handoff, anti-entropy, Merkle trees, version vectors, divergent histories, conflict resolution, tombstones, replica bootstrap, incremental synchronization, snapshot creation, snapshot transfer, snapshot installation, log compaction, replica recovery, membership changes, replica rebalancing, durability guarantees, correlated failures, replication latency, throughput, write amplification, storage amplification, network amplification, capacity planning, RPO, RTO and financial correctness.

Compare SQL Server Availability Groups, PostgreSQL streaming and logical replication, MySQL InnoDB and Group Replication, Cassandra, Dynamo-style systems, Redis, etcd, CockroachDB, TiKV, Kafka and Azure distributed data platforms. Distinguish replication from consensus and distributed transaction coordination. Build upon Lesson 37 without unnecessary repetition.

Implement BankDDS v0.3 to v0.4 based on the actual previous package. Preserve inherited functionality and regression tests. Extend the deterministic Raft and network simulator with a clearly specified replication architecture, durable-log modeling or actual local persistence where feasible, replica progress tracking, replication backlog, controlled follower recovery, snapshot metadata, log compaction, snapshot installation, recovery validation, consistency-aware read eligibility, replication metrics and failure scenarios. Explicitly document protocol assumptions and limitations. Add executable tests and run the complete regression suite.

Include mathematical foundations, internal architecture diagrams, message-sequence diagrams, source-code investigation, Python and C# examples, enterprise banking scenarios, financial reconciliation, production runbooks, controlled laboratories, engineering decision matrices, technical debt and architecture decision records.

Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 48&#x20;

**Lesson 47 deliverable:** Download BankDDS v0.3 — Raft implementation, inherited modules and complete regression evidence.
