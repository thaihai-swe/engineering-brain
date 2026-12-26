# **Lesson 45 — Distributed Systems Fundamentals**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 04 — Distributed Data Systems & Architecture

Curriculum coverage after this lesson

# **45 / 104**

43.3% of the master curriculum

Phase 04 coverage

# **1 / 14**

Distributed systems foundations

New capstone project

**BankDDS v0.1**

Previous capstone

BankDBRE v1.0

Implementation language

Python

Engineering level

Senior / Principal Engineer

## **1. Fundamental theory**

### **1.1 What is a distributed system?**

A distributed system is a collection of independent computing processes that communicate through a network and coordinate their behavior to provide a service.

The defining characteristic is not simply the presence of multiple servers. It is the absence of a single, universally reliable view of system state.

Each participant has:

- Its own local memory and persistent storage.
- Its own clock and execution schedule.
- Incomplete knowledge of other participants.
- Independent failure possibilities.
- Communication channels with variable latency and reliability.

No node has instantaneous, authoritative knowledge of the entire system.

Examples include SQL Server Availability Groups, PostgreSQL streaming replication, MySQL InnoDB Cluster, Redis Cluster, Kafka, etcd, Kubernetes and geographically distributed banking platforms.

### **1.2 Centralized versus distributed computing**

| Property      | Centralized system            | Distributed system                   |
| ------------- | ----------------------------- | ------------------------------------ |
| Memory        | Locally accessible            | Independent address spaces           |
| Communication | Function calls, shared memory | Network messages                     |
| Time          | Local clock                   | Multiple imperfect clocks            |
| Failure       | Often process-wide            | Partial and independent              |
| State         | Local transactional authority | Multiple state holders               |
| Coordination  | Locks and atomics             | Protocols, quorum and consensus      |
| Latency       | Relatively predictable        | Variable network and queueing delays |
| Debugging     | Local execution history       | Correlated event histories           |

A local mutex cannot protect a resource accessed independently by multiple machines. A successful network send does not prove that a remote transaction committed. A timeout does not prove that a remote process failed.

These differences fundamentally change software engineering.

### **1.3 The fallacies of distributed computing**

The classic fallacies describe assumptions that frequently produce unreliable distributed architectures.

| Incorrect assumption       | Engineering reality                         |
| -------------------------- | ------------------------------------------- |
| The network is reliable    | Messages can be lost or delayed             |
| Latency is zero            | Every remote operation consumes time        |
| Bandwidth is infinite      | Traffic competes for finite capacity        |
| The network is secure      | Authentication and encryption are necessary |
| Topology never changes     | Nodes, routes and endpoints change          |
| There is one administrator | Multiple ownership boundaries exist         |
| Transport cost is zero     | Serialization, CPU and bandwidth have costs |
| The network is homogeneous | Platforms and protocols differ              |

For enterprise banking, add several application-level fallacies:

- A timeout means the payment failed.
- A retry cannot create a duplicate.
- A replica always contains the latest committed balance.
- A timestamp establishes the true order of financial events.
- A successful failover proves that the old primary stopped accepting writes.
- A distributed lock automatically protects every external resource.

Each of these assumptions can lead to a financial correctness violation.

### **1.4 Why this phase follows BankDBRE**

BankDBRE v1.0 introduced durable local orchestration, approval demonstrations, workflow exclusion and financial reconciliation.

However, its remaining architectural limitations include trusted fencing assertions, local workflow coordination, incomplete external outcome resolution and simulated replication.

Phase 04 investigates the distributed algorithms needed to address those limitations.

| BankDBRE limitation                  | Distributed systems foundation             |
| ------------------------------------ | ------------------------------------------ |
| Local workflow exclusion             | Distributed mutual exclusion and consensus |
| Trusted authority epoch              | Fencing tokens and replicated authority    |
| Unknown operation outcome            | Idempotency and distributed protocols      |
| Simulated replication                | Replicated logs and state machines         |
| Local durable checkpoints            | Distributed durable state                  |
| Independent database histories       | Causal ordering and consistency            |
| Cross-service payment reconciliation | Distributed transactions and messaging     |

The new BankDDS project will complement BankDBRE rather than replace it.

## **2. Mathematical foundations and system models**

### **2.1 Formal process model**

Represent a distributed system as:

\\[ \mathcal{D}=(P,C,E) \\]

Where:

- \\(P=\\{p_1,p_2,\ldots,p_n\\}\\) is the set of processes.
- \\(C\\) is the set of communication channels.
- \\(E\\) is the set of events.

Each process has a local state \\(s_i\\).

A global state can be represented as:

\\[ S=(s_1,s_2,\ldots,s_n,c_1,c_2,\ldots,c_m) \\]

The channel states matter because messages may be in transit.

Reading every node's local state at different moments does not necessarily produce a consistent global snapshot.

### **2.2 Synchronous, asynchronous and partially synchronous systems**

| Model                 | Communication assumptions                    | Process timing assumptions               |
| --------------------- | -------------------------------------------- | ---------------------------------------- |
| Synchronous           | Known upper bound on message delay           | Known execution bounds                   |
| Asynchronous          | No known upper bound                         | No known execution bounds                |
| Partially synchronous | Timing bounds exist under certain conditions | Bounds may be unknown or hold eventually |

A synchronous model permits stronger timing-based conclusions.

In an asynchronous model, a process cannot reliably distinguish a crashed peer from an arbitrarily slow peer using elapsed time alone.

Most practical consensus systems operate with assumptions closer to partial synchrony: safety must survive timing uncertainty, while progress depends on sufficiently stable communication and execution.

Conceptual message delays. Partial synchrony can provide eventual timing bounds without requiring predictable delays at all times.

### **2.3 End-to-end communication latency**

A remote operation includes:

\\[ T=T\_{\text{serialize}}+T\_{\text{queue}}+ T\_{\text{network}}+T\_{\text{remote}}+ T\_{\text{return}}+T\_{\text{deserialize}} \\]

Suppose a payment API performs five sequential remote operations, each taking 20 ms.

The communication contribution alone is approximately:

\\[ 5\times20=100\text{ ms} \\]

Parallelizing independent calls can reduce critical-path latency, but it introduces fan-out, resource contention and partial failure handling.

### **2.4 Tail latency amplification**

For independent parallel calls with latency distribution \\(F(t)\\):

\\[ P(\max(T_1,\ldots,T_n)\le t)=F(t)^n \\]

If each downstream call completes within 100 ms with probability 99%, then:

| Parallel dependencies | Probability all finish within 100 ms |
| --------------------- | ------------------------------------ |
| 1                     | 99.00%                               |
| 5                     | 95.10%                               |
| 10                    | 90.44%                               |
| 20                    | 81.79%                               |
| 50                    | 60.50%                               |
| 100                   | 36.60%                               |

25%50%75%100%125%1265176100

This is an analytical model assuming independent, identically distributed calls. Shared infrastructure can introduce correlations that change the result.

### **2.5 Retry amplification**

For independent per-attempt failure probability \\(p\\) and at most \\(k\\) attempts:

\\[ E[N]=\sum\_{i=0}^{k-1}p^i =\frac{1-p^k}{1-p} \\]

With a 50% failure probability and four attempts:

\\[ E[N]=1+0.5+0.25+0.125=1.875 \\]

A workload of 10,000 original requests per second could therefore generate approximately 18,750 attempts per second under these assumptions.

In a multilayer system, three layers each performing up to three attempts can generate up to:

\\[ 3^3=27 \\]

downstream attempts for one original request.

This is why retries require deadlines, backoff, jitter, bounded budgets and explicit ownership.

## **3. Distributed communication and internal architecture**

### **3.1 Message passing**

Distributed processes communicate by exchanging messages rather than directly accessing each other's memory.

A message can represent a command, event, query, response, acknowledgment, replication record or coordination request.

A typical communication path is:

```plaintext
Application
    │
    ▼
Serialization
    │
    ▼
Application protocol: HTTP / gRPC / database protocol
    │
    ▼
Transport: TCP / QUIC
    │
    ▼
Operating system network buffers
    │
    ▼
Physical or virtual network
    │
    ▼
Remote transport buffers
    │
    ▼
Deserialization
    │
    ▼
Remote application execution
```

Every layer introduces independent failure modes.

### **3.2 Remote procedure calls are not local function calls**

Consider a local function:

```csharp
PaymentResult result = ledger.PostPayment(command);
```

Compare it with a remote operation:

```csharp
PaymentResult result =
    await ledgerClient.PostPaymentAsync(command, cancellationToken);
```

The syntax is similar, but the semantics are fundamentally different.

A remote call may:

- Never reach the server.
- Reach the server but fail before execution.
- Execute successfully while its response is lost.
- Execute after the client deadline expires.
- Be executed multiple times due to retries.
- Return successfully while downstream asynchronous processing remains incomplete.

### **3.3 The unknown outcome problem**

The ledger committed successfully even though the client observed a timeout.

The client must distinguish three business outcomes:

| Outcome           | Meaning                                                 |
| ----------------- | ------------------------------------------------------- |
| Confirmed success | Authoritative evidence establishes completion           |
| Confirmed failure | Authoritative evidence establishes no successful effect |
| Unknown           | Available evidence cannot establish the outcome         |

A timeout belongs to the third category unless the application has stronger evidence.

This directly explains the `UNKNOWN` workflow state introduced in BankDBRE v1.0.

### **3.4 Delivery semantics**

| Delivery model      | Duplicate possible?                  | Loss possible?                                        |
| ------------------- | ------------------------------------ | ----------------------------------------------------- |
| At-most-once        | No, at the defined delivery boundary | Yes                                                   |
| At-least-once       | Yes                                  | Not under the model's successful-delivery assumptions |
| Exactly-once effect | No duplicate business effect         | Requires explicit protocol and durability assumptions |

Exactly-once delivery and exactly-once business effects are different concepts.

A message may be delivered twice while producing one financial posting.

For payment processing, the business effect matters more than the number of network transmissions.

### **3.5 TCP does not solve application idempotency**

TCP provides an ordered byte stream within a connection. It does not guarantee:

- That a database transaction committed.
- That the remote application processed a request exactly once.
- That reconnecting and retrying is safe.
- That a message was durably stored.
- That an external settlement occurred.

Application-level protocols must provide the additional guarantees.

### **3.6 Backpressure**

If messages arrive faster than a consumer processes them:

\\[ Q(t)=\max(0,Q_0+(\lambda-\mu)t) \\]

For an arrival rate of 15,000 messages/s and processing capacity of 12,000 messages/s, the backlog increases by 180,000 messages per minute.

A reliable architecture requires bounded queues, admission control, flow control, producer throttling and overload policies.

Unbounded queues postpone failure while increasing latency and memory consumption.

## **4. Failure models, failure detectors and resilience**

### **4.1 Distributed failure taxonomy**

| Failure model  | Description                            | Example                    |
| -------------- | -------------------------------------- | -------------------------- |
| Crash-stop     | Process stops permanently in the model | Failed worker              |
| Crash-recovery | Process stops and later restarts       | Database restart           |
| Omission       | Messages are not sent or received      | Packet loss                |
| Timing         | Execution exceeds timing assumptions   | Long GC pause              |
| Partition      | Some participants cannot communicate   | Network isolation          |
| Byzantine      | Participant behaves arbitrarily        | Compromised or faulty node |

A system designed for crash failures does not automatically tolerate Byzantine failures.

### **4.2 Partial failure**

Partial failure is one of the most important distributed systems concepts.

All three processes may be alive even though one is isolated from the others.

Node C cannot determine from silence alone whether A and B have crashed or whether its own network is disconnected.

This is why automatic promotion based solely on heartbeat failure is unsafe.

### **4.3 Failure detectors**

A failure detector produces information about suspected failed processes.

Two important properties are:

**Completeness:** Failed processes are eventually suspected.

**Accuracy:** Correct processes are not incorrectly suspected, subject to the detector's model.

A perfect failure detector combines strong completeness and strong accuracy. Such a detector cannot generally be implemented using timeouts alone in a fully asynchronous system.

Practical failure detectors trade detection speed against false suspicions.

### **4.4 Heartbeat detection**

Suppose:

- Heartbeat interval: 1 second.
- Failure threshold: 3 missed heartbeats.

Nominal detection takes approximately 3 seconds, with actual detection depending on scheduling, network behavior and the exact implementation.

If independent heartbeat loss probability is \\(p\\), the probability of three consecutive losses in a particular three-heartbeat window is:

\\[ p^3 \\]

At \\(p=0.01\\):

\\[ 0.01^3=0.000001 \\]

However, packet losses are often correlated. A network outage, CPU stall or overloaded event loop can invalidate the independence assumption.

### **4.5 Phi accrual failure detection**

Instead of returning a fixed healthy/failed result, a phi accrual failure detector produces a suspicion level:

\\[ \phi(t)=-\log\_{10}(1-F(t)) \\]

Here, \\(F(t)\\) represents the estimated distribution of heartbeat interarrival times.

| Estimated tail probability | Phi |
| -------------------------- | --- |
| 0.1                        | 1   |
| 0.01                       | 2   |
| 0.0001                     | 4   |
| 0.000001                   | 6   |
| 0.00000001                 | 8   |

A higher phi indicates that the observed delay is more unusual under the estimated distribution.

Phi is a suspicion metric, not a direct probability that the remote process has crashed.

### **4.6 Safety and liveness**

These are foundational properties of distributed algorithms.

**Safety:** Something bad never happens.

Examples:

- Two incompatible leaders never both hold valid write authority.
- A payment is never posted twice.
- A committed log entry is never replaced by a conflicting entry.

**Liveness:** Something good eventually happens under the specified assumptions.

Examples:

- A healthy majority eventually elects a leader.
- An accepted request eventually completes.
- A recoverable workflow eventually progresses.

| System behavior                               | Safety                           | Liveness                |
| --------------------------------------------- | -------------------------------- | ----------------------- |
| Reject every payment                          | Preserves some safety properties | Fails                   |
| Accept conflicting financial writes           | Fails                            | May make progress       |
| Stop writes during uncertain authority        | Can preserve safety              | Temporarily unavailable |
| Recover authority after network stabilization | Preserved if protocol is correct | Restored                |

For core banking, preserving financial correctness can require temporarily sacrificing write availability.

## **5. Physical clocks and distributed time**

### **5.1 Wall clocks versus monotonic clocks**

A wall clock represents civil or calendar time.

A monotonic clock measures elapsed time without moving backward under ordinary supported clock adjustments.

Python example:

```python
import time

wall_time = time.time()

started = time.monotonic()

# Execute operation

elapsed = time.monotonic() - started
```

C# example:

```csharp
using System.Diagnostics;

long started = Stopwatch.GetTimestamp();

// Execute operation

TimeSpan elapsed = Stopwatch.GetElapsedTime(started);
```

Use wall clocks for audit timestamps, value dates and human-readable event times.

Use monotonic clocks for local timeout calculations, retry intervals and latency measurements.

A monotonic clock is not automatically comparable across different machines.

### **5.2 Clock offset, skew and drift**

A simplified physical clock model is:

\\[ C_i(t)=\alpha_i t+\beta_i \\]

Where:

- \\(\alpha_i\\) represents clock rate.
- \\(\beta_i\\) represents offset.
- \\(t\\) represents reference time.

Clock drift is the rate at which clock error changes. Clock skew is commonly used to describe the difference between clocks, although terminology varies across literature.

Suppose a clock has a rate error of 50 parts per million:

\\[ 50\times10^{-6}\times86400=4.32s \\]

Without correction, that clock could accumulate approximately 4.32 seconds of error per day.

Fast clock +50 ppmSlow clock −50 ppm

-6 s-3 s0 s3 s6 s06121824

### **5.3 Clock synchronization**

Network Time Protocol estimates clock offset using four timestamps:

- \\(t_1\\): Client sends request.
- \\(t_2\\): Server receives request.
- \\(t_3\\): Server sends response.
- \\(t_4\\): Client receives response.

Estimated offset:

\\[ \theta=\frac{(t_2-t_1)+(t_3-t_4)}{2} \\]

Estimated network delay:

\\[ \delta=(t_4-t_1)-(t_3-t_2) \\]

For timestamps 100, 115, 120 and 130 ms:

\\[ \theta=\frac{15-10}{2}=2.5\text{ ms} \\]

\\[ \delta=30-5=25\text{ ms} \\]

Asymmetric network delays introduce uncertainty into this estimate.

### **5.4 Clock uncertainty**

If two event timestamps have uncertainty intervals that overlap, physical timestamps alone cannot establish their actual order.

Overlapping uncertainty intervals prevent a definitive physical-time ordering.

Systems such as Google Spanner explicitly incorporate bounded clock uncertainty into transaction ordering. Ordinary NTP synchronization alone does not provide equivalent guarantees.

### **5.5 Banking implications**

Do not use a client-generated timestamp as the sole authority for:

- Payment deduplication.
- Transaction commit ordering.
- Distributed lock ownership.
- Replica freshness.
- Ledger sequence assignment.
- Migration high-water marks.

Business time, processing time, event time, commit order and settlement time are different concepts.

## **6. Logical clocks and causal ordering**

### **6.1 Happens-before relationship**

Leslie Lamport introduced the happens-before relation, conventionally written:

\\[ a\rightarrow b \\]

The relation is defined by three rules:

1. Events within one process follow local execution order.
2. Sending a message happens before receiving that message.
3. The relationship is transitive.

If neither event happens before the other, they are concurrent:

\\[ a\parallel b \\]

Concurrency here means causal independence, not necessarily execution at exactly the same physical instant.

Event b causally precedes e, f and h. Events c and h have no demonstrated causal relationship.

### **6.2 Lamport timestamps**

Each process maintains a logical counter \\(L_i\\).

For a local or send event:

\\[ L_i\leftarrow L_i+1 \\]

For receiving a message carrying timestamp \\(L_m\\):

\\[ L_i\leftarrow\max(L_i,L_m)+1 \\]

The clock condition is:

\\[ a\rightarrow b\implies L(a)\<L(b) \\]

The reverse implication is not guaranteed.

A smaller Lamport timestamp does not prove causal precedence.

### **6.3 Lamport clock example**

| Event                 | Process | Logical timestamp |
| --------------------- | ------- | ----------------- |
| Local operation       | A       | 1                 |
| Send message to B     | A       | 2                 |
| Independent operation | B       | 1                 |
| Receive A's message   | B       | 3                 |
| Send message to C     | B       | 4                 |
| Receive B's message   | C       | 5                 |

A deterministic total ordering can be constructed using:

\\[ (L(e),ProcessID(e)) \\]

However, sorting events by this tuple is not equivalent to distributed consensus. Nodes still need a protocol to agree on which events exist and when the order becomes final.

### **6.4 Vector clocks**

Each process maintains a vector of logical counters.

For three processes:

\\[ V_i=[v_A,v_B,v_C] \\]

On a local or send event, increment the local component.

On receive:

\\[ V_i[k]\leftarrow\max(V_i[k],V_m[k]) \\]

Then increment the receiver's own component.

Vector clock comparison:

\\[ V(a)\<V(b) \\]

when every component of \\(V(a)\\) is less than or equal to its counterpart in \\(V(b)\\), and at least one component is strictly smaller.

Under the standard vector-clock model with stable process identities and properly instrumented events:

\\[ a\rightarrow b\iff V(a)\<V(b) \\]

### **6.5 Interactive vector clock comparison**

### **Vector clock laboratory**

Change the counters to explore causal precedence and concurrency.

**Event A**

P1

2

P2

1

P3

0

**Event B**

P1

1

P2

3

P3

0

# **A ∥ B**

The vectors are incomparable: the events are concurrent under the model.

Reset example

### **6.6 Hybrid logical clocks**

Hybrid logical clocks combine physical time with a logical counter.

Represent a timestamp as:

\\[ H=(l,c) \\]

Where \\(l\\) is the physical-like time component and \\(c\\) is a logical counter.

For a local event with physical time \\(p\\):

```plaintext
old = l
l = max(l, p)

if l == old:
    c = c + 1
else:
    c = 0
```

For a received timestamp \\((l_m,c_m)\\):

```plaintext
old = l
l = max(old, l_m, physical_time)

if l == old and l == l_m:
    c = max(c, c_m) + 1
else if l == old:
    c = c + 1
else if l == l_m:
    c = c_m + 1
else:
    c = 0
```

Hybrid logical clocks preserve the clock condition while keeping timestamps related to physical time.

They do not independently provide linearizability, consensus or bounded clock uncertainty.

### **6.7 Clock decision matrix**

| Clock type           | Metadata size | Detects causal concurrency   | Physical-time meaning |
| -------------------- | ------------- | ---------------------------- | --------------------- |
| Wall clock           | O(1)          | No                           | Yes                   |
| Monotonic clock      | O(1)          | No                           | Local elapsed time    |
| Lamport clock        | O(1)          | No                           | No                    |
| Vector clock         | O(N)          | Yes, under model assumptions | No                    |
| Hybrid logical clock | O(1)          | No                           | Approximate           |

Vector clocks are powerful but can become expensive in systems with many dynamic participants. Production systems may use version vectors, dotted version vectors or other compressed causal metadata.

## **7. Distributed consistency, CAP, PACELC and FLP**

These concepts will be investigated more deeply in Lessons 46 and 47. Here, the objective is to establish their correct foundations.

### **7.1 Consistency is an observable contract**

Consistency describes the behavior that clients can observe when accessing distributed state.

| Model                  | Principal guarantee                                                 |
| ---------------------- | ------------------------------------------------------------------- |
| Linearizability        | Operations appear atomic and respect real-time precedence           |
| Sequential consistency | A common sequential order preserves each process's operation order  |
| Causal consistency     | Causally related operations are observed in causal order            |
| Eventual consistency   | Replicas converge under appropriate delivery and update assumptions |
| Read-your-writes       | A client can observe its own completed writes                       |
| Monotonic reads        | A client does not move backward through observed versions           |

These are not interchangeable with database ACID consistency.

### **7.2 CAP theorem**

The CAP theorem concerns three properties:

- **Consistency:** Atomic consistency, generally expressed as linearizability.
- **Availability:** Every request received by a non-failing node eventually receives a response satisfying the formal model.
- **Partition tolerance:** The system continues to operate under communication partitions according to its specified guarantees.

During a partition, a distributed read/write service cannot guarantee both linearizability and CAP availability for all operations.

CAP is not simply a permanent instruction to choose any two of three properties.

The trade-off concerns behavior during partitions. Different operations within the same system can adopt different policies.

### **7.3 CAP in banking**

| Operation                  | Preferred partition behavior                  |
| -------------------------- | --------------------------------------------- |
| Debit authorization        | Require authoritative state                   |
| Ledger posting             | Preserve correctness and write authority      |
| Payment idempotency lookup | Require sufficiently strong consistency       |
| Product catalog            | Permit stale reads where acceptable           |
| Historical reporting       | Permit bounded staleness                      |
| Customer preferences       | Potentially allow asynchronous reconciliation |

A bank does not need one consistency policy for every workload.

### **7.4 PACELC**

PACELC extends the discussion beyond partitions:

```plaintext
If Partition:
    Availability versus Consistency
Else:
    Latency versus Consistency
```

Even during normal operation, synchronous coordination can increase latency.

For example, requiring a remote durable acknowledgment may add a network round trip to the commit critical path.

| Design                              | During partition                 | During normal operation   |
| ----------------------------------- | -------------------------------- | ------------------------- |
| Strongly coordinated writes         | Restrict unsafe operations       | Coordination latency      |
| Asynchronous replication            | Continue where authority permits | Lower foreground latency  |
| Locally accepted conflicting writes | Higher local availability        | Reconciliation complexity |

PACELC is a useful design framework rather than a complete formal classification of every database configuration.

### **7.5 FLP impossibility result**

The Fischer–Lynch–Paterson result establishes that deterministic consensus cannot guarantee termination in every admissible execution of a fully asynchronous message-passing system when even one process may crash.

Important distinctions:

- FLP does not say consensus is impossible in practice.
- It does not say safety cannot be maintained.
- It establishes a limitation on guaranteed termination under its assumptions.
- Practical algorithms introduce additional timing assumptions, failure detectors or randomization.

Raft and Paxos can preserve their safety properties despite arbitrary message delays under their respective failure models. Progress requires additional conditions.

## **8. Distributed coordination, leases and replicated state machines**

### **8.1 Quorum intersection**

For \\(N\\) replicas, a majority quorum is:

\\[ Q=\left\lfloor\frac{N}{2}\right\rfloor+1 \\]

| Replicas | Majority | Crash failures tolerated for majority progress |
| -------- | -------- | ---------------------------------------------- |
| 3        | 2        | 1                                              |
| 5        | 3        | 2                                              |
| 7        | 4        | 3                                              |
| 9        | 5        | 4                                              |

Any two majority quorums intersect.

For five nodes:

```plaintext
Quorum A = {A, B, C}
Quorum B = {C, D, E}

Intersection = {C}
```

Intersection is a necessary building block for many consensus protocols, but quorum counting alone does not implement consensus.

Nodes must follow rules concerning terms, voting, log history, persistence and conflicting proposals.

### **8.2 Distributed locks**

A distributed lock is a coordination mechanism that attempts to establish exclusive ownership across multiple processes.

Unlike a local mutex, it must handle:

- Owner crashes.
- Network partitions.
- Delayed requests.
- Clock uncertainty.
- Lock expiration.
- Stale owners resuming execution.

### **8.3 Lease expiration is not fencing**

A paused worker can resume after losing its lease. The protected resource must reject stale authority.

A fencing token is a monotonically increasing authority identifier.

The protected resource must atomically validate the token as part of the protected operation.

Conceptual SQL:

```sql
UPDATE protected_resource
SET
    resource_value = @new_value,
    fencing_token = @token
WHERE resource_id = @resource_id
  AND fencing_token <= @token;
```

The caller must verify that the update succeeded.

This example assumes tokens are issued by a trusted authority and cannot be forged. Additional idempotency and ordering rules may be necessary for multiple operations using the same token.

### **8.4 Replicated state machines**

A replicated state machine applies an agreed sequence of deterministic commands to multiple replicas.

The deterministic state transition is:

\\[ S\_{i+1}=f(S_i,Command_i) \\]

If replicas begin with identical state and apply identical commands in identical order using a deterministic transition function, they reach identical state.

Consensus establishes the agreed command sequence. Replication distributes it. State-machine execution produces the application state.

### **8.5 Determinism requirements**

A replicated state machine should not independently execute nondeterministic operations such as:

```python
import random
import time

def apply(command):
    return {
        "timestamp": time.time(),
        "reference": random.randint(1, 1000000)
    }
```

Different replicas could produce different results.

Instead, nondeterministic inputs should be established before agreement and included in the replicated command, or otherwise resolved through a deterministic protocol.

## **9. Cross-platform distributed systems comparison**

### **9.1 Database and infrastructure systems**

| Technology           | Distributed mechanism                                   | Important boundary                                                |
| -------------------- | ------------------------------------------------------- | ----------------------------------------------------------------- |
| SQL Server AG        | Log transport, hardening, redo and cluster coordination | Durability differs from read visibility                           |
| PostgreSQL           | Physical WAL streaming or logical replication           | Native streaming alone is not a complete consensus system         |
| MySQL InnoDB Cluster | Group Replication, membership and certification         | Transaction and consistency settings affect guarantees            |
| Redis replication    | Primarily asynchronous replication                      | Acknowledgment options do not create universal strong consistency |
| Redis Cluster        | Hash-slot partitioning and failover                     | Failure behavior can permit acknowledged write loss               |
| etcd                 | Raft-based replicated state machine                     | Linearizable operations require appropriate read semantics        |
| Kafka                | Partitioned replicated logs                             | Ordering is primarily per partition                               |
| Kubernetes           | Controllers, reconciliation and etcd-backed state       | Controllers must tolerate repeated execution                      |
| Azure Cosmos DB      | Managed distributed storage and selectable consistency  | Guarantees depend on configured consistency and topology          |

### **9.2 SQL Server, PostgreSQL and MySQL ordering metadata**

| Engine     | Ordering mechanism                 | Limitation                                          |
| ---------- | ---------------------------------- | --------------------------------------------------- |
| SQL Server | Log sequence numbers               | Database/log-history-specific                       |
| PostgreSQL | WAL LSN and timeline               | Position alone does not identify compatible history |
| MySQL      | GTID sets and binary log positions | GTID sets are not a universal scalar event clock    |

These values are useful for replication and recovery. They are not general-purpose globally synchronized timestamps.

### **9.3 PostgreSQL example**

```sql
SELECT
    pg_current_wal_lsn() AS current_position;
```

On a standby:

```sql
SELECT
    pg_last_wal_receive_lsn(),
    pg_last_wal_replay_lsn();
```

The receive position and replay position can differ.

A read requiring a particular committed version must consider replay progress and compatible history, not merely connectivity.

### **9.4 Redis example**

```plaintext
SET payment:PAY-001 processed NX
```

This provides an atomic conditional operation at the relevant Redis server.

It does not automatically establish durable, globally unique payment execution across a database, Redis failover and an external settlement gateway.

Financial idempotency should generally be enforced transactionally at the authoritative financial data store.

### **9.5 Kafka ordering**

```plaintext
Topic: payments

Partition 0: P001 → P004 → P007
Partition 1: P002 → P005 → P008
Partition 2: P003 → P006 → P009
```

Kafka provides an ordered log within each partition.

It does not provide a single total order across all partitions.

Partition-key selection therefore affects correctness, parallelism and scalability. Account-based partitioning may help preserve per-account event order, but transfers involving two accounts introduce additional coordination requirements.

### **9.6 Azure distributed architecture**

A banking platform could combine Azure SQL for authoritative transactions, Azure Service Bus or Event Hubs for asynchronous communication, Azure Managed Redis for caching, Microsoft Entra ID for identity and Azure Monitor for telemetry.

Each service introduces its own consistency, delivery, retry, availability and recovery boundaries.

Managed infrastructure reduces operational burden; it does not remove distributed systems semantics.

## **10. Source-code investigation**

### **10.1 PostgreSQL investigation**

Representative source-code locations:

| Subsystem               | Source location                             |
| ----------------------- | ------------------------------------------- |
| WAL generation          | `src/backend/access/transam/xlog.c`         |
| WAL insertion           | `src/backend/access/transam/xloginsert.c`   |
| Transaction processing  | `src/backend/access/transam/xact.c`         |
| WAL sender              | `src/backend/replication/walsender.c`       |
| WAL receiver            | `src/backend/replication/walreceiver.c`     |
| Synchronous replication | `src/backend/replication/syncrep.c`         |
| Recovery                | `src/backend/access/transam/xlogrecovery.c` |

Investigation objective:

```plaintext
Transaction commit
    → WAL generation
    → Local durability
    → Remote transport
    → Remote acknowledgment
    → Remote replay
```

Identify where a client-visible acknowledgment becomes possible and what guarantees that acknowledgment represents.

### **10.2 MySQL investigation**

| Subsystem           | Source location             |
| ------------------- | --------------------------- |
| Binary log          | `sql/binlog.cc`             |
| Replication         | `sql/rpl_*.cc`              |
| GTID processing     | `sql/rpl_gtid*`             |
| InnoDB transactions | `storage/innobase/trx/`     |
| Group Replication   | `plugin/group_replication/` |

Investigate transaction certification, commit coordination, replica application and group membership changes.

### **10.3 etcd and Raft**

Representative repositories:

- [etcd source](https://github.com/etcd-io/etcd?utm_source=chatgpt.com)
- [Raft implementation](https://github.com/etcd-io/raft?utm_source=chatgpt.com)

The important internal concepts are the Raft state machine, message handling, persistent term and vote state, replicated log, commit index and application of committed entries.

A production Raft library generally separates protocol decisions from network transport and persistent storage. That separation is a useful architectural pattern for BankDDS.

### **10.4 Redis and Kafka**

| Technology | Investigation area                                                                   |
| ---------- | ------------------------------------------------------------------------------------ |
| Redis      | Replication, cluster membership, event loop and persistence                          |
| Kafka      | Network request handling, partition logs, replica management and controller metadata |
| Kubernetes | Watch streams, reconciliation loops and resource versions                            |

Official repositories:

[Redis](https://github.com/redis/redis?utm_source=chatgpt.com) · [Apache Kafka](https://github.com/apache/kafka?utm_source=chatgpt.com) · [Kubernetes](https://github.com/kubernetes/kubernetes?utm_source=chatgpt.com)

These are source investigation maps. I have not checked out or traced the upstream repositories during this lesson, and exact source locations can change between versions.

## **11. Build from scratch — BankDDS v0.1**

### **11.1 Project objective**

BankDDS will progressively implement the distributed algorithms underlying modern data platforms.

The first version establishes a deterministic simulation environment before introducing consistency protocols and consensus.

This is intentional. Testing distributed algorithms directly against real networks makes it difficult to reproduce precise failure sequences.

A deterministic simulator allows us to control:

- Message delivery time.
- Message loss and duplication.
- Message reordering.
- Network partitions.
- Node availability.
- Logical event ordering.
- Repeated execution of identical scenarios.

### **11.2 Proposed implementation roadmap**

| Lesson | Version | Capability                            |
| ------ | ------- | ------------------------------------- |
| 45     | v0.1    | Network simulation and logical clocks |
| 46     | v0.2    | Distributed consistency models        |
| 47     | v0.3    | Consensus algorithms                  |
| 48     | v0.4    | Replicated logs                       |
| 49     | v0.5    | Distributed transactions              |
| 50     | v0.6    | Partitioning and sharding             |
| 51     | v0.7    | Distributed query optimization        |
| 52     | v0.8    | Distributed storage                   |
| 53     | v0.9    | Distributed indexes                   |
| 54     | v0.10   | Event sourcing and CQRS               |
| 55     | v0.11   | Change data capture                   |
| 56     | v0.12   | Distributed caching                   |
| 57     | v0.13   | Distributed messaging                 |
| 58     | v1.0    | Integrated distributed data platform  |

### **11.3 Actual implementation deliverable**

**BankDDS v0.1 — Distributed Systems Simulator**

Python 3.10+ · Standard library · Executable tests

Download complete BankDDS v0.1 package

Tests passed

# **12 / 12**

Actual test execution

# **0.001 s**

Failures and errors

# **0**

ZIP integrity

Verified

Individual files:

| File              | Description                            |
| ----------------- | -------------------------------------- |
| simulator.py      | Network, nodes, clocks and idempotency |
| test_simulator.py | Twelve executable regression tests     |
| regression.txt    | Actual test execution output           |
| README.md         | Instructions and limitations           |

### **11.4 Internal simulator architecture**

### **11.5 Discrete-event simulation**

The implementation uses Python's `heapq` priority queue.

A scheduled message contains:

```python
(
    delivery_time,
    insertion_sequence,
    source,
    destination,
    serialized_payload,
    lamport_timestamp,
    vector_timestamp
)
```

The simulator processes events in increasing delivery-time order.

When delivery times are identical, insertion sequence establishes deterministic tie-breaking.

Complexity:

| Operation                    | Complexity                                   |
| ---------------------------- | -------------------------------------------- |
| Schedule one message         | O(log M)                                     |
| Remove next message          | O(log M)                                     |
| Process M scheduled messages | O(M log M), excluding payload and clock work |
| Merge vector clocks          | O(N) for N represented processes             |
| Store pending messages       | O(M), excluding payload sizes                |

The simulator uses virtual integer time rather than wall-clock sleeps.

### **11.6 Actual logical clock implementation**

The package contains the following implementation:

```python
from dataclasses import dataclass, field


@dataclass
class Clock:
    name: str
    lamport: int = 0
    vector: dict = field(default_factory=dict)

    def tick(self):
        self.lamport += 1
        self.vector[self.name] = (
            self.vector.get(self.name, 0) + 1
        )

    def receive(self, lamport, vector):
        self.lamport = max(self.lamport, lamport)

        for k, v in vector.items():
            self.vector[k] = max(
                self.vector.get(k, 0),
                v
            )

        self.tick()
```

Causal comparison:

```python
def precedes(a, b):
    keys = a.keys() | b.keys()

    return (
        all(
            a.get(k, 0) <= b.get(k, 0)
            for k in keys
        )
        and any(
            a.get(k, 0) < b.get(k, 0)
            for k in keys
        )
    )
```

Missing vector components are interpreted as zero.

### **11.7 Actual fault injection interface**

```python
from simulator import Network

network = Network(["A", "B", "C"])

network.send("A", "B", {"event": 1}, delay=5)

network.send("A", "B", {"event": 2}, delay=1)

network.run()

print(network.nodes["B"].inbox)
```

Expected output:

```python
[{"event": 2}, {"event": 1}]
```

The second message arrives first because the simulator does not assume FIFO delivery.

Real TCP streams provide ordered delivery within a connection. This simulator deliberately models a more general message channel, including behavior across independent connections and application-level message transports.

### **11.8 Network partition**

```python
network = Network(["A", "B", "C"])

network.partition("A", "B")

network.send("A", "B", "payment-command")

network.run()

print(network.nodes["B"].inbox)
```

Expected:

```plaintext
[]
```

After healing:

```python
network.heal("A", "B")

network.send("A", "B", "new-command")

network.run()

print(network.nodes["B"].inbox)
```

Expected:

```plaintext
['new-command']
```

Messages dropped during a partition are not automatically retransmitted.

That behavior must be implemented by a higher-level protocol.

### **11.9 Idempotent business effects**

The simulator includes a simple payload-bound effect registry.

```python
def apply(self, key, payload):
    canonical = json.dumps(
        payload,
        sort_keys=True,
        separators=(",", ":"),
        allow_nan=False
    )

    if key in self.effects:
        if self.effects[key] != canonical:
            raise ValueError("conflicting payload")

        return False

    self.effects[key] = canonical

    return True
```

The registry distinguishes:

| Request                       | Result                   |
| ----------------------------- | ------------------------ |
| First use of payment ID       | New effect               |
| Same ID and same payload      | Duplicate, no new effect |
| Same ID and different payload | Conflict                 |

This is an in-memory demonstration, not a transactional financial ledger.

The eventual distributed implementation must combine idempotency and business effects atomically in durable storage.

### **11.10 Executable unknown-outcome scenario**

```python
from simulator import Network

network = Network(["client", "ledger"])

payment = {
    "payment_id": "PAY-001",
    "amount": 10000,
    "currency": "SGD"
}

network.send("client", "ledger", payment)
network.run()

ledger = network.nodes["ledger"]

first = ledger.apply(
    "PAY-001",
    ledger.inbox[0]
)

# Ledger applies the effect, but the response is lost.
network.send(
    "ledger",
    "client",
    {"status": "committed"},
    drop=True
)

network.run()

print("First effect:", first)
print("Client responses:", network.nodes["client"].inbox)

# Client retries using the same identity.
network.send("client", "ledger", payment)
network.run()

second = ledger.apply(
    "PAY-001",
    ledger.inbox[-1]
)

print("Second effect:", second)
print("Total effects:", len(ledger.effects))
```

Expected output:

```plaintext
First effect: True
Client responses: []
Second effect: False
Total effects: 1
```

The equivalent unknown-outcome behavior was covered by the executed regression suite.

## **12. Performance engineering and distributed system observability**

### **12.1 Distributed latency budget**

Consider an illustrative payment request:

| Stage                         | Latency |
| ----------------------------- | ------- |
| API gateway                   | 5 ms    |
| Authentication                | 10 ms   |
| Payment validation            | 8 ms    |
| Database transaction          | 25 ms   |
| Remote durable acknowledgment | 30 ms   |
| Response processing           | 7 ms    |
| Total                         | 85 ms   |

#### **Illustrative distributed request latency**

Gateway

5 ms

Authentication

10 ms

Validation

8 ms

Database transaction

25 ms

Remote acknowledgment

30 ms

Response

7 ms

Sequential critical path

## **85 ms**

These numbers are illustrative stage durations, not measured percentiles. Adding component P99 values generally does not yield the end-to-end P99.

### **12.2 Network bandwidth-delay product**

\\[ BDP=Bandwidth\times RTT \\]

For a 10 Gbps connection and 40 ms RTT:

\\[ BDP=10^{10}\times0.04=400000000\text{ bits} \\]

Approximately 50 MB must be in flight to fully utilize the link under ideal conditions.

A small transmission window can prevent a high-bandwidth link from achieving its nominal throughput.

### **12.3 Retry and timeout policy laboratory**

### **Retry amplification calculator**

Original requests per second

**10,000**

Per-attempt failure probability

**30%**

Maximum total attempts

12345

Expected downstream attempts/s

# **13,900**

Traffic amplification

# **1.39×**

Additional attempts/s

## **3,900**

Probability all attempts fail

## **2.70%**

Assumes independent failures and a constant failure probability. Real overload can increase failure probability as retries increase.

### **12.4 Production retry policy**

A robust retry policy should include:

```plaintext
End-to-end deadline
    → Per-attempt timeout
    → Retryable error classification
    → Bounded attempt count
    → Exponential backoff
    → Randomized jitter
    → Shared retry budget
    → Idempotency or outcome reconciliation
```

Full-jitter backoff can be modeled as:

\\[ delay_i\sim U(0,\min(cap,base\times2^i)) \\]

Jitter reduces synchronized retry bursts.

Retries must stop when the remaining end-to-end deadline is insufficient for another meaningful attempt.

### **12.5 Distributed telemetry**

\#chatgpt-mermaid-\_r_akm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_akm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_akm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_akm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_akm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_akm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_akm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_akm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_akm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_akm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_akm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_akm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_akm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_akm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_akm\_ p{margin:0;}#chatgpt-mermaid-\_r_akm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_akm\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_akm\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_akm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_akm\_ .label text,#chatgpt-mermaid-\_r_akm\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_akm\_ .node rect,#chatgpt-mermaid-\_r_akm\_ .node circle,#chatgpt-mermaid-\_r_akm\_ .node ellipse,#chatgpt-mermaid-\_r_akm\_ .node polygon,#chatgpt-mermaid-\_r_akm\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_akm\_ .rough-node .label text,#chatgpt-mermaid-\_r_akm\_ .node .label text,#chatgpt-mermaid-\_r_akm\_ .image-shape .label,#chatgpt-mermaid-\_r_akm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_akm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_akm\_ .rough-node .label,#chatgpt-mermaid-\_r_akm\_ .node .label,#chatgpt-mermaid-\_r_akm\_ .image-shape .label,#chatgpt-mermaid-\_r_akm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_akm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_akm\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_akm\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_akm\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_akm\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_akm\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_akm\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_akm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_akm\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_akm\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_akm\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_akm\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_akm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_akm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_akm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_akm\_ .icon-shape,#chatgpt-mermaid-\_r_akm\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_akm\_ .icon-shape p,#chatgpt-mermaid-\_r_akm\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_akm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_akm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_akm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_akm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_akm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_akm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_akm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_akm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_akm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_akm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_akm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_akm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_akm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_akm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_akm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_akm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_akm\_ .node rect,#chatgpt-mermaid-\_r_akm\_ .node circle,#chatgpt-mermaid-\_r_akm\_ .node ellipse,#chatgpt-mermaid-\_r_akm\_ .node polygon,#chatgpt-mermaid-\_r_akm\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_akm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_akm\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_akm\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_akm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_akm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment APILedger serviceFraud serviceDatabase primaryReplicaMessage brokerOpenTelemetry CollectorTrace backendMetrics backendLog backend

A trace connects operations across process boundaries using trace and span identifiers.

It does not automatically provide a complete causal history of every distributed event. Sampling, asynchronous processing and missing instrumentation can create gaps.

### **12.6 Proposed BankDDS metrics**

| Metric                               | Type      | Purpose                         |
| ------------------------------------ | --------- | ------------------------------- |
| `dds_messages_sent_total`            | Counter   | Outgoing message volume         |
| `dds_messages_delivered_total`       | Counter   | Successful deliveries           |
| `dds_messages_dropped_total`         | Counter   | Message loss                    |
| `dds_messages_inflight`              | Gauge     | Pending communication           |
| `dds_message_delay_seconds`          | Histogram | Transport latency               |
| `dds_rpc_unknown_outcomes_total`     | Counter   | Unresolved operations           |
| `dds_duplicate_requests_total`       | Counter   | Retry and delivery duplication  |
| `dds_idempotency_conflicts_total`    | Counter   | Conflicting payloads            |
| `dds_partition_active`               | Gauge     | Detected or injected partitions |
| `dds_clock_offset_seconds`           | Gauge     | Physical clock health           |
| `dds_stale_fencing_rejections_total` | Counter   | Stale authority attempts        |

These are proposed production telemetry contracts. BankDDS v0.1 currently provides a simple simulation trace, not an OpenTelemetry or Prometheus exporter.

## **13. Enterprise banking use cases**

### **13.1 Case A — Payment timeout after commit**

```plaintext
Customer
    → Payment API
    → Ledger database
    → COMMIT
    X Response lost
```

Unsafe behavior:

```plaintext
Timeout
    → Generate new payment ID
    → Retry
    → Duplicate financial posting
```

Correct architectural direction:

```plaintext
Timeout
    → Preserve original payment ID
    → Resolve authoritative payment status
    → Retry only with transactional idempotency
    → Reconcile external settlement if necessary
```

The customer-facing status may temporarily remain `PENDING` or `UNKNOWN` while the authoritative outcome is established.

### **13.2 Case B — Concurrent withdrawals during a partition**

Suppose an account has SGD 100 available.

Two isolated replicas independently authorize SGD 80 withdrawals.

Eventual convergence alone cannot repair the fact that two withdrawals were already authorized.

Possible architectural solutions include single-writer authority, strongly coordinated transactions, or carefully designed escrow-style allocation of spending rights.

### **13.3 Case C — Stale recovery worker**

BankDBRE worker A begins a migration with authority epoch 41.

A prolonged runtime pause causes its lease to expire.

Worker B obtains epoch 42 and initiates recovery.

When A resumes, it must not continue issuing migration commands.

The distributed solution requires:

1. A trusted authority issuing monotonically increasing epochs.
2. Durable workflow ownership.
3. Enforcement of the epoch at the protected resource.
4. Idempotent and reconciled external operations.

A check against a local variable in worker A is insufficient.

### **13.4 Case D — Causally dependent payment events**

```plaintext
PaymentCreated
    → PaymentAuthorized
    → LedgerPosted
    → SettlementRequested
    → SettlementConfirmed
```

If messages arrive out of order, a consumer might observe `SettlementConfirmed` before `LedgerPosted`.

Possible solutions include partition-local ordering, explicit dependency metadata, version checks, durable buffering and authoritative state reconciliation.

Logical clocks can describe causal dependencies. They do not automatically enforce causal delivery.

### **13.5 Banking data consistency classification**

| Data domain            | Typical requirement              | Architecture direction                  |
| ---------------------- | -------------------------------- | --------------------------------------- |
| Ledger journal         | Strong financial correctness     | Authoritative transactional store       |
| Available balance      | Correct concurrent authorization | Strong coordination or allocated rights |
| Payment status         | Monotonic progression            | Versioned state machine                 |
| Idempotency registry   | Atomic uniqueness                | Durable transaction boundary            |
| Settlement evidence    | Independent completeness         | Reconciliation                          |
| Customer notifications | Duplicate-tolerant delivery      | Idempotent consumers                    |
| Analytics              | Bounded or eventual freshness    | Asynchronous replication                |
| Product catalog        | Workload-dependent staleness     | Cache and replica reads                 |

These are proposed design directions. The actual consistency contract must be determined by business invariants and approved risk requirements.

## **14. Controlled laboratories and actual test results**

### **14.1 Running BankDDS**

Download and extract the package:

```bash
unzip bankdds_v01.zip -d bankdds_v01

cd bankdds_v01

python3 -m unittest -v
```

No third-party Python packages are required.

### **14.2 Actual executed regression suite**

# **12 / 12 passed**

Actual local execution: 0.001 seconds

test_causality

Message send precedes receive

PASS

test_concurrent

Independent events have incomparable vectors

PASS

test_transitive

Causal dependency propagates across nodes

PASS

test_reorder

Messages can arrive out of send order

PASS

test_partition

Partition and subsequent healing

PASS

test_inflight_partition

Partition blocks a scheduled delivery

PASS

test_crash

Offline node drops delivery; restart resumes reception

PASS

test_loss

Explicit message loss

PASS

test_duplicate

Duplicate delivery and conflicting payload detection

PASS

test_unknown_outcome

Lost response does not duplicate the effect

PASS

test_determinism

Identical scenarios produce identical traces

PASS

test_deadline

Delivery controlled by virtual time

PASS

Actual terminal output:

```plaintext
----------------------------------------------------------------------
Ran 12 tests in 0.001s

OK
```

The ZIP archive was also tested successfully for integrity.

### **14.3 Laboratory — message reordering**

### **Deterministic network laboratory**

Both messages are sent at virtual time zero. Adjust their independent delivery delays.

Message M1 delay

**5 ticks**

Message M2 delay

**1 ticks**

Send order

**M1 → M2**

Delivery order

**M2 → M1**

The later-scheduled message arrives first.

This interactive laboratory illustrates the same ordering rule used by the Python implementation.

### **14.4 Laboratory — real network faults**

The next level of validation should introduce actual transport behavior using isolated containers.

A reference laboratory topology:

```plaintext
Client container
    │
    ▼
Toxiproxy
    │
    ▼
Payment service container
    │
    ▼
Database container
```

Experiment scenarios:

| Experiment                     | Expected observation                       |
| ------------------------------ | ------------------------------------------ |
| Add network latency            | Increased RPC duration                     |
| Interrupt response path        | Unknown client outcome                     |
| Restart service                | Reconnection and retry behavior            |
| Partition replicas             | Restricted progress according to authority |
| Duplicate application requests | One durable business effect                |
| Pause worker execution         | Stale lease and fencing behavior           |

These native network experiments were not executed in this lesson.

### **14.5 Actual versus proposed implementation coverage**

| Capability                    | Status                     |
| ----------------------------- | -------------------------- |
| Deterministic event queue     | Implemented and tested     |
| Explicit message loss         | Implemented and tested     |
| Message duplication           | Implemented and tested     |
| Network partitions            | Implemented and tested     |
| Virtual-time deadlines        | Implemented and tested     |
| Node offline/restart behavior | Implemented and tested     |
| Lamport clocks                | Implemented and tested     |
| Vector clocks                 | Implemented and tested     |
| In-memory idempotency         | Implemented and tested     |
| Hybrid logical clocks         | Explained; not implemented |
| Failure detector              | Explained; not implemented |
| Consensus                     | Future lesson              |
| Causal delivery protocol      | Future lesson              |
| Durable node recovery         | Future lesson              |
| Real network communication    | Future work                |

## **15. Production readiness and architecture decisions**

### **15.1 Engineering decision matrix**

| Decision                | Selected approach         | Reason                               |
| ----------------------- | ------------------------- | ------------------------------------ |
| Initial implementation  | Deterministic simulation  | Reproducible failures                |
| Simulation time         | Virtual integer clock     | No dependence on real scheduling     |
| Event scheduling        | Priority queue            | Efficient ordered delivery           |
| Equal-time events       | Insertion sequence        | Deterministic execution              |
| Communication           | General message passing   | Supports loss and reordering         |
| Causality               | Lamport and vector clocks | Compare logical ordering semantics   |
| Duplicate effects       | Payload-bound registry    | Demonstrate idempotency              |
| Financial authority     | Not yet distributed       | Avoid pretending consensus exists    |
| Persistence             | In-memory state           | Keep first milestone focused         |
| Real engine integration | Deferred                  | Establish protocol foundations first |

### **15.2 ADR-DDS-001 — Deterministic distributed simulation**

**Status:** Accepted for BankDDS v0.1.

**Context:** Distributed failure sequences are difficult to reproduce when tests depend on real network timing, process scheduling and operating system behavior.

**Decision:** Introduce a single-threaded discrete-event simulator with virtual time, explicit fault injection and deterministic event ordering.

**Consequences:** Protocol behavior becomes reproducible and easy to inspect. However, simulation cannot establish actual transport behavior, thread safety, operating system crash recovery or production performance.

### **15.3 ADR-DDS-002 — Explicit causal metadata**

**Status:** Accepted.

**Context:** Physical clocks cannot reliably establish distributed causal order.

**Decision:** Introduce Lamport and vector clocks as separate logical ordering mechanisms.

**Consequences:** BankDDS can represent causal dependencies and detect incomparable vector timestamps. Vector metadata grows with the represented process population.

### **15.4 ADR-DDS-003 — Unknown outcomes and idempotent effects**

**Status:** Accepted.

**Context:** Network timeouts cannot reliably distinguish unsuccessful execution from successful execution with a lost response.

**Decision:** Preserve operation identity across retries and reject conflicting payload reuse. Treat uncertain outcomes as a separate state requiring resolution.

**Consequences:** Duplicate effects can be prevented at the implemented registry boundary. Durable transactional enforcement remains necessary for production.

### **15.5 ADR-DDS-004 — Separate safety from liveness**

**Status:** Accepted as a design principle.

**Context:** Distributed systems may need to stop processing operations when authority or consistency cannot be established.

**Decision:** Define financial safety invariants separately from availability and progress objectives. Require future consensus and replication implementations to preserve safety under their declared failure models.

**Consequences:** Some operations may become unavailable during partitions. Recovery and eventual progress must be engineered explicitly.

### **15.6 Production engineering checklist**

### **Distributed system architecture review**

0/12

Explicit failure model documented

Consistency requirements defined per operation

Unknown outcomes handled independently from failure

Durable idempotency enforced at business boundary

Timeouts and retries share an end-to-end deadline

Queues and concurrency are bounded

Wall clocks separated from monotonic timing

Write authority and fencing independently enforced

Causal dependencies preserved where required

Network partitions included in failure testing

Distributed traces and missing telemetry monitored

Financial invariants verified after recovery

&#x20;Copy checklist

### **15.7 BankDDS v0.1 technical debt register**

| ID       | Limitation                                    | Planned treatment                |
| -------- | --------------------------------------------- | -------------------------------- |
| DDS-TD01 | No durable node storage                       | Replication and storage lessons  |
| DDS-TD02 | No consensus                                  | Lesson 47                        |
| DDS-TD03 | No consistency protocol                       | Lesson 46                        |
| DDS-TD04 | No durable financial ledger                   | Distributed transactions         |
| DDS-TD05 | No causal delivery                            | Consistency and messaging        |
| DDS-TD06 | No automatic retransmission                   | Messaging protocol               |
| DDS-TD07 | No physical clock simulation                  | Future simulator extension       |
| DDS-TD08 | No Byzantine behavior                         | Advanced failure modeling        |
| DDS-TD09 | No real concurrency                           | Native integration laboratories  |
| DDS-TD10 | No authentication or encryption               | Production integration           |
| DDS-TD11 | No distributed membership protocol            | Consensus and replication        |
| DDS-TD12 | No telemetry exporter                         | Future observability integration |
| DDS-TD13 | No BankDBRE runtime integration               | Phase 04 capstone                |
| DDS-TD14 | Limited input validation and canonicalization | Implementation hardening         |

## **16. References, implementation summary and next lesson**

### **16.1 Foundational research papers**

| Paper                                                                                             | Engineering significance                       |
| ------------------------------------------------------------------------------------------------- | ---------------------------------------------- |
| Time, Clocks, and the Ordering of Events in a Distributed System                                  | Logical clocks and happens-before              |
| Impossibility of Distributed Consensus with One Faulty Process                                    | FLP impossibility result                       |
| Brewer's Conjecture and the Feasibility of Consistent, Available, Partition-Tolerant Web Services | Formal CAP result                              |
| Consistency Tradeoffs in Modern Distributed Database System Design                                | PACELC framework                               |
| Logical Physical Clocks and Consistent Snapshots in Globally Distributed Databases                | Hybrid logical clocks                          |
| In Search of an Understandable Consensus Algorithm                                                | Raft consensus                                 |
| The Part-Time Parliament                                                                          | Paxos                                          |
| Spanner: Google's Globally-Distributed Database                                                   | Clock uncertainty and distributed transactions |

Reference links:

- [Lamport — Time, Clocks, and the Ordering of Events](https://lamport.azurewebsites.net/pubs/time-clocks.pdf?utm_source=chatgpt.com)
- [Raft consensus paper](https://raft.github.io/raft.pdf?utm_source=chatgpt.com)
- [Google Spanner research paper](https://research.google/pubs/spanner-googles-globally-distributed-database/?utm_source=chatgpt.com)
- [Google SRE — Addressing Cascading Failures](https://sre.google/sre-book/addressing-cascading-failures/?utm_source=chatgpt.com)
- [AWS Builders' Library — Timeouts, retries and backoff with jitter](https://aws.amazon.com/builders-library/timeouts-retries-and-backoff-with-jitter/?utm_source=chatgpt.com)

### **16.2 Recommended engineering books**

**Designing Data-Intensive Applications**

Distributed storage, replication, partitioning, transactions, consistency and stream processing.

**Distributed Systems**

Formal system models, communication, coordination, replication and fault tolerance.

[Official book website](https://www.distributed-systems.net/?utm_source=chatgpt.com)

**Understanding Distributed Systems**

Practical distributed communication, resilience, scalability and operational engineering.

### **16.3 Official technology references**

| Technology      | Documentation                                                                                                     |
| --------------- | ----------------------------------------------------------------------------------------------------------------- |
| SQL Server      | [Microsoft Learn](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                                  |
| PostgreSQL      | [Official documentation](https://www.postgresql.org/docs/?utm_source=chatgpt.com)                                 |
| MySQL           | [MySQL 8.4 Reference Manual](https://dev.mysql.com/doc/refman/8.4/en/?utm_source=chatgpt.com)                     |
| Redis           | [Redis documentation](https://redis.io/docs/latest/?utm_source=chatgpt.com)                                       |
| etcd            | [etcd documentation](https://etcd.io/docs/?utm_source=chatgpt.com)                                                |
| Kafka           | [Apache Kafka documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                      |
| Azure Cosmos DB | [Consistency levels](https://learn.microsoft.com/en-us/azure/cosmos-db/consistency-levels?utm_source=chatgpt.com) |
| OpenTelemetry   | [Official documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                   |
| gRPC            | [Official documentation](https://grpc.io/docs/?utm_source=chatgpt.com)                                            |
| Python          | [Time module](https://docs.python.org/3/library/time.html?utm_source=chatgpt.com)                                 |

These references are established documentation entry points. Their current contents and version-specific features were not live-verified during this lesson.

### **16.4 Final implementation disclosure**

The actual BankDDS v0.1 implementation is a working educational simulator, with the following important boundaries:

- It uses a single-threaded event queue, not concurrent distributed processes.
- Its virtual clock is a simulator scheduling mechanism, not a distributed physical clock.
- Faults are explicitly scheduled rather than generated by a probabilistic network model.
- Crash and restart operations change node availability while retaining all in-memory state. They do not simulate volatile memory loss or durable crash recovery.
- Lamport and vector clocks are implemented. Hybrid logical clocks and failure detectors are currently theoretical material.
- The effect registry demonstrates payload-bound idempotency but does not implement atomic financial transactions.
- BankDDS was created as a new independent package. BankDBRE v1.0 was not modified or runtime-integrated.
- All twelve tests were actually executed successfully. No native database clusters, cloud infrastructure or real network experiments were executed.

The numerical latency, clock drift, retry and availability examples are analytical illustrations rather than measured production benchmarks.

### **16.5 Curriculum progress**

# **43.3%**

45 completed · 59 remaining

Phase 01 — Database Performance Engineering

20/20

Phase 02 — Advanced Database Internals Engineering

12/12

Phase 03 — Database Reliability Engineering

12/12

Phase 04 — Distributed Data Systems & Architecture

1/14

Phase 05 — Application & System Performance Engineering

0/16

Phase 06 — Cloud Data Platform Engineering

0/10

Phase 07 — Financial & Banking Data Engineering

0/12

Phase 08 — Advanced Performance Engineering Masterclass

0/8

Curriculum coverage, not independently assessed mastery.

### **16.6 Phase 04 roadmap**

| Lesson | Topic                                | Status   |
| ------ | ------------------------------------ | -------- |
| 45     | Distributed Systems Fundamentals     | Complete |
| 46     | Distributed Consistency Models       | Next     |
| 47     | Consensus Algorithms                 | Pending  |
| 48     | Distributed Replication Architecture | Pending  |
| 49     | Distributed Transactions             | Pending  |
| 50     | Advanced Partitioning & Sharding     | Pending  |
| 51     | Distributed Query Optimizer          | Pending  |
| 52     | Distributed Storage Engine Internals | Pending  |
| 53     | Distributed Indexing Architecture    | Pending  |
| 54     | Event Sourcing & CQRS                | Pending  |
| 55     | Change Data Capture Engineering      | Pending  |
| 56     | Distributed Caching Architecture     | Pending  |
| 57     | Distributed Messaging Architecture   | Pending  |
| 58     | Distributed Data Platform Capstone   | Pending  |

## **Next lesson — Lesson 46: Distributed Consistency Models**

Lesson 45 established how independent processes communicate, fail and represent causal relationships.

Lesson 46 will investigate what guarantees those processes can provide when they collectively maintain shared data.

The key transition is from **ordering individual events** to **defining and validating legal distributed execution histories**.

Start Lesson 46 — Distributed Consistency Models.

Continue Phase 04 — Distributed Data Systems & Architecture with distributed consistency principles, operation histories, invocation and response events, real-time precedence, linearizability, sequential consistency, causal consistency, eventual consistency, strong eventual consistency, FIFO consistency, PRAM consistency, session consistency, read-your-writes, monotonic reads, monotonic writes, writes-follow-reads, bounded staleness, consistent prefix, serializability, strict serializability, external consistency, snapshot isolation, distributed isolation anomalies, consistency versus durability, consistency versus availability, CAP theorem, PACELC, quorum reads and writes, sloppy quorum, hinted handoff, read repair, anti-entropy, version vectors, dotted version vectors, conflict detection, last-write-wins, multi-value registers, CRDT fundamentals, causal delivery, dependency tracking, consistency tokens, replica read routing, consistency verification, history checking, linearizability checking, Jepsen methodology, deterministic simulation, distributed banking invariants and financial transaction correctness.

Compare SQL Server, PostgreSQL, MySQL InnoDB, Redis, Cassandra, Dynamo-style systems, etcd, Kafka, Google Spanner, CockroachDB and Azure Cosmos DB consistency guarantees.

Implement BankDDS v0.1 to v0.2 based on the actual previous package. Add simulated replicated registers, configurable read and write behavior, causal metadata, session guarantees, conflict detection, consistency-history recording and a bounded linearizability checker. Preserve working inherited functionality and execute the complete regression suite.

Follow our established 16-section learning standard. Include mathematical models, internal diagrams, source-code investigation, executable examples, controlled laboratories, enterprise banking scenarios, production runbooks, engineering decision matrices and architecture decision records.

Distinguish actual implementation measurements from illustrative examples. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 46&#x20;

**Lesson 45 deliverable:** Download BankDDS v0.1 — complete implementation and regression evidence.

The distributed simulation foundation is now established. The next milestone will introduce replicated state and formally investigate the consistency guarantees observable by distributed clients.
