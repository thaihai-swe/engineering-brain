# **Lesson 74 — End-to-End Performance Capstone**

Phase 05 — Application & System Performance Engineering

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

## **1. End-to-end performance engineering fundamentals**

### **1.1 From component optimization to system optimization**

In Lessons 59–73, we investigated individual layers of application and system performance. In this capstone, we combine those layers into a unified engineering methodology.

The objective is not simply to build a faster API, database query, Redis cache or message consumer.

The objective is to build a system that completes **correct business operations within defined latency, throughput, resource, reliability and cost constraints**.

For an enterprise banking platform, performance optimization must preserve:

- Financial transaction correctness and double-entry accounting invariants.
- Durable transaction identity and idempotency.
- Transaction isolation, consistency and recovery guarantees.
- Predictable latency under normal and peak workloads.
- Bounded resource consumption and controlled overload behavior.
- Operational observability and reproducible performance evidence.

A payment service that processes 20,000 requests per second but occasionally duplicates a financial transaction is not a successful performance engineering outcome.

### **1.2 Complete performance engineering stack**

**Business workload**

Payments, transfers, inquiries, settlement

**Application architecture**

API gateway, microservices, admission control

**Managed runtime**

CLR, JIT, GC, async/await, thread pool

**Data access**

EF Core, ADO.NET, connection pools

**Distributed infrastructure**

Redis, messaging, replication, CDC

**Database engine**

Optimizer, execution, locks, WAL, buffer pool

**Operating system and containers**

Scheduling, cgroups, Kubernetes, networking

**Physical resources**

CPU, caches, NUMA, RAM, storage, NIC

Cross-cutting concerns

Correctness · Observability · Reliability · Security · Cost

Every layer can introduce execution demand, waiting, resource contention or amplification.

### **1.3 Performance engineering versus performance tuning**

| Dimension             | Performance tuning             | Performance engineering                   |
| --------------------- | ------------------------------ | ----------------------------------------- |
| Scope                 | Individual component           | Complete system                           |
| Timing                | Often reactive                 | Entire development lifecycle              |
| Objective             | Improve a measurement          | Meet business and engineering constraints |
| Method                | Configuration and code changes | Modeling, experiments and validation      |
| Correctness           | Sometimes assumed              | Explicitly verified                       |
| Capacity              | Current bottleneck             | Current and future workload               |
| Evidence              | Before-and-after metrics       | Reproducible, controlled experiments      |
| Regression prevention | Manual investigation           | Continuous validation                     |

### **1.4 Integration of Lessons 59–73**

| Lesson | Engineering capability                          |
| ------ | ----------------------------------------------- |
| 59     | Workload modeling and end-to-end measurement    |
| 60     | Operating-system performance                    |
| 61     | CPU and memory architecture                     |
| 62     | Network performance                             |
| 63     | .NET runtime and CLR                            |
| 64     | Garbage collection                              |
| 65     | Async/await and thread-pool internals           |
| 66     | ASP.NET Core performance                        |
| 67     | EF Core performance                             |
| 68     | ADO.NET and connection pooling                  |
| 69     | Redis performance                               |
| 70     | Messaging performance                           |
| 71     | API and microservices performance               |
| 72     | Container and Kubernetes performance            |
| 73     | Distributed tracing and profiling               |
| 74     | Unified performance and correctness engineering |

### **1.5 The optimization contract**

An optimization is acceptable only when:

\\[ Correctness\_{new}=Correctness\_{required} \\]

and the new implementation satisfies the required performance, reliability and resource constraints.

A useful engineering formulation is:

\\[ \min Cost(x) \\]

Subject to:

\\[ \begin{aligned} p99(x)&\le L\_{SLO}\\\ Goodput(x)&\ge G\_{required}\\\ ErrorRate(x)&\le E\_{budget}\\\ Memory(x)&\le M\_{limit}\\\ Correctness(x)&=true \end{aligned} \\]

Here, \\(x\\) represents architectural decisions, configurations and implementation choices.

This is a constrained optimization problem, not simply a search for the highest throughput.

## **2. Mathematical foundations of end-to-end performance**

### **2.1 Latency decomposition**

For a sequential request:

\\[ T\_{response}= T\_{admission}+T\_{queue}+T\_{execution} +T\_{dependency}+T\_{serialization} \\]

For concurrent dependency execution, use the critical path rather than summing all overlapping operations.

Consider the following illustrative payment latency budget.

End-to-end latency budget

# **200 ms**

Unallocated reserve

# **30 ms**

Gateway and admission

10 ms

Authentication

15 ms

Account lookup

25 ms

Fraud evaluation

60 ms

Ledger transaction

40 ms

Serialization and network

20 ms

Reserve

30 ms

Illustrative sequential latency budget, not a measured banking SLO.

Individual component p99 values generally cannot be added to obtain the actual end-to-end p99. The joint distribution and execution dependencies matter.

### **2.2 Throughput versus validated goodput**

\\[ Throughput=\frac{CompletedAttempts}{ElapsedTime} \\]

\\[ Goodput=\frac{CorrectLogicalOperations}{ElapsedTime} \\]

Suppose a banking platform observes the following during ten seconds:

| Outcome                       | Count |
| ----------------------------- | ----- |
| Successful unique payments    | 8,000 |
| Successful duplicate attempts | 1,000 |
| Failed attempts               | 500   |
| Rejected attempts             | 500   |

Completed attempt throughput:

\\[ X=\frac{9500}{10}=950/s \\]

Validated financial goodput:

\\[ G=\frac{8000}{10}=800/s \\]

The successful duplicate attempts are not additional payments.

This distinction is implemented in our capstone's banking workload: each transfer is submitted twice with the same durable operation identity, but counted as one logical transfer.

### **2.3 Little's Law**

\\[ L=\lambda W \\]

For a stable system processing 5,000 requests/s with a mean response time of 80 ms:

\\[ L=5000(0.08)=400 \\]

Approximately 400 requests are in flight on average.

Little's Law requires consistent population boundaries and appropriate steady-state assumptions. Substituting p99 latency for mean latency does not produce the mean in-flight population.

### **2.4 Service demand and resource utilization**

For resource \\(k\\):

\\[ D_k=\frac{B_k}{C} \\]

Where:

- \\(B_k\\): resource busy time.
- \\(C\\): completed operations.
- \\(D_k\\): resource demand per operation.

If a service consumes 12 CPU-seconds while completing 6,000 operations:

\\[ D\_{CPU}=\frac{12}{6000}=2ms \\]

With eight effective CPU cores:

\\[ X\_{CPU,max}=\frac{8}{0.002}=4000/s \\]

This is an idealized CPU capacity bound, not a guaranteed sustainable throughput.

At a target utilization of 70%:

\\[ X\_{target}=\frac{8(0.7)}{0.002}=2800/s \\]

### **2.5 Bottleneck law**

For a system with multiple resources:

\\[ X\_{max}\le\min_k\left(\frac{m_k}{D_k}\right) \\]

Illustrative example:

| Resource             | Capacity    | Demand per operation | Idealized limit |
| -------------------- | ----------- | -------------------- | --------------- |
| Application CPU      | 8 cores     | 2 ms                 | 4,000/s         |
| Database connections | 40          | 20 ms                | 2,000/s         |
| Storage              | 12,000 IOPS | 4 I/O operations     | 3,000/s         |
| Network              | 125 MB/s    | 20 KB                | 6,250/s         |

The connection occupancy boundary limits the modeled system to approximately 2,000 operations/s.

Increasing application CPU capacity alone would not remove that bottleneck.

### **2.6 Queueing and saturation**

For an illustrative M/M/1 queue:

\\[ \rho=\frac{\lambda}{\mu} \\]

\\[ W=\frac{1}{\mu-\lambda} \\]

Assume a service capacity of 1,000 operations/s.

0 ms30 ms60 ms90 ms120 ms10%30%50%70%80%90%95%99%

The service time remains 1 ms, but queueing increases sharply near saturation.

Real banking workloads do not necessarily satisfy Poisson arrival or exponential service assumptions. Use this model to understand behavior, then validate against actual distributions.

### **2.7 Universal Scalability Law**

The Universal Scalability Law models relative capacity:

\\[ C(N)= \frac{N} {1+\alpha(N-1)+\beta N(N-1)} \\]

Where:

- \\(N\\): concurrency or processing population.
- \\(\alpha\\): contention coefficient.
- \\(\beta\\): coherency coefficient.

For illustrative parameters \\(\alpha=0.03\\) and \\(\beta=0.002\\):

Ideal linear scalingModeled USL capacity

0204060801481624324864

The theoretical continuous optimum for these coefficients is:

\\[ N^\*=\sqrt{\frac{1-\alpha}{\beta}} \approx22.02 \\]

Beyond this region, additional concurrency can reduce capacity.

These coefficients are illustrative; they were not fitted to BankPerf measurements.

### **2.8 Amdahl's Law**

If 40% of a request's sequential execution cost is optimized by a factor of ten:

\\[ Speedup=\frac{1}{0.6+\frac{0.4}{10}} =1.5625 \\]

Even eliminating that component entirely would limit the overall speedup to:

\\[ Speedup\_{max}=\frac{1}{0.6}=1.667 \\]

Optimize the dominant system constraint rather than the component with the most impressive isolated benchmark.

### **2.9 Batching mathematics**

Batching amortizes fixed overhead.

Let:

- \\(F\\): fixed synchronization overhead.
- \\(V\\): variable processing cost per operation.
- \\(B\\): batch size.

Then:

\\[ D(B)=V+\frac{F}{B} \\]

For a fixed overhead of 12 ms and variable cost of 2 ms:

| Batch size | Amortized cost per operation |
| ---------- | ---------------------------- |
| 1          | 14 ms                        |
| 2          | 8 ms                         |
| 4          | 5 ms                         |
| 6          | 4 ms                         |
| 12         | 3 ms                         |
| 24         | 2.5 ms                       |

However, the first operation in a batch may wait for subsequent operations.

For deterministic arrivals at rate \\(\lambda\\), a size-triggered batch without a time limit has approximate mean formation delay:

\\[ W\_{batch}=\frac{B-1}{2\lambda} \\]

This introduces a fundamental throughput-versus-freshness trade-off.

**Our actual capstone experiment investigates this trade-off using the inherited banking implementation.**

## **3. Unified end-to-end banking architecture**

### **3.1 Target enterprise architecture**

Workload generatorAPI gatewayAdmission controlPayment serviceAccount serviceFraud serviceDistributed cacheAccount databaseAuthoritative ledgerTransaction journal andoutboxCDC pipelineMessage brokerSettlement consumerReconciliation consumerRead-model projectionCache invalidationUnified analysisOS and container metricsCorrectness validatorTelemetryDatabase metricsQueue metrics

This is the target architecture, not a claim that all these production components have been deployed.

### **3.2 Actual BankPerf v1.0 architecture**

BankPerf capstoneorchestratorIsolated banking subprocessActual BankDDS v1.0SQLite financial authorityPostings and durablecommandsTransaction journalSQLite-backed brokerCDC targetIn-process cachePersistent derived indexIndependent auditLatency and resourcemeasurementsSeparate inheritedcomponent experimentsHTTP tracingConnection-pool modelCache modelDurable local messagingPython profilingOverload workloadStructured capstone report

The actual banking path integrates durable financial commands, ledger postings, journal propagation, a local durable broker, cache invalidation, derived indexing and reconciliation.

The HTTP, profiling, pool and overload experiments remain separate component experiments coordinated by the capstone.

### **3.3 Transaction execution sequence**

Derived indexCacheCDC targetLocal brokerDurable journalSQLite authorityBanking workloadDerived indexCacheCDC targetLocal brokerDurable journalSQLite authorityBanking workloadTransfer with operation identityValidate balance and identityWrite debit and creditRecord journal in same transactionCommit positionReplay same operation identityReturn original positionValidate authoritative balancesSynchronize committed journalApply committed changesInvalidate affected entriesExport derived indexValidate account balanceRecord convergence latency

The replay models recovery after an uncertain response. No actual network response loss is injected in the banking path.

### **3.4 Consistency boundaries**

| Component                  | Authority                           |
| -------------------------- | ----------------------------------- |
| Financial postings         | SQLite financial authority          |
| Durable operation identity | Commands table                      |
| Transaction journal        | Authoritative committed history     |
| Broker                     | Derived delivery state              |
| CDC target                 | Derived account projection          |
| Cache                      | Non-authoritative read optimization |
| Persistent index           | Derived query structure             |
| Performance report         | Diagnostic evidence                 |

A financial operation can be durably committed before its derived cache or read model converges.

These are distinct completion boundaries and must have distinct performance measurements.

## **4. Workload modeling and benchmark methodology**

### **4.1 Workload specification**

A meaningful workload model defines more than request rate.

| Dimension            | Example                                           |
| -------------------- | ------------------------------------------------- |
| Operation mix        | Transfers, balance inquiries, transaction history |
| Arrival process      | Constant, bursty, scheduled or closed-loop        |
| Data distribution    | Uniform or hot-account skew                       |
| Concurrency          | Active workers and in-flight requests             |
| Payload              | Transaction size and result cardinality           |
| Durability           | Commit and replication requirements               |
| Correctness          | Idempotency and financial invariants              |
| Failure model        | Timeouts, duplicate delivery and overload         |
| Measurement boundary | Commit, response or derived convergence           |

### **4.2 Open-loop versus closed-loop workloads**

**Closed-loop workload**

**Open-loop workload**

| Property              | Closed loop                  | Open loop                          |
| --------------------- | ---------------------------- | ---------------------------------- |
| Arrival rate          | Depends on completion        | Independently scheduled            |
| Outstanding requests  | Naturally bounded by workers | Requires explicit admission bounds |
| Saturation visibility | Can self-throttle            | Exposes queueing and rejection     |
| Typical use           | Interactive workload         | External traffic and event streams |

The actual financial workload in this capstone is sequential and closed-loop-like, with deferred derived synchronization in the batched case.

The inherited overload experiment uses scheduled open-loop arrivals.

### **4.3 Coordinated omission**

Suppose a load generator waits for each response before sending the next request.

During a one-second server stall, it may record only one slow request instead of representing all requests that would have arrived during that interval.

A scheduled workload should retain:

\\[ T\_{scheduled}=T\_{completion}-T\_{intendedArrival} \\]

The inherited BankPerf workload engine distinguishes:

\\[ T\_{response}=T\_{completion}-T\_{actualArrival} \\]

\\[ T\_{dispatchLag}=T\_{actualArrival}-T\_{intendedArrival} \\]

\\[ T\_{scheduled}=T\_{response}+T\_{dispatchLag} \\]

Rejected operations must be counted separately. Otherwise, successful-request latency can appear healthy while the service rejects most of its workload.

### **4.4 Experimental controls**

For the actual banking comparison, the following parameters were selected:

| Parameter                  | Baseline       | Batched             |
| -------------------------- | -------------- | ------------------- |
| Transfers per trial        | 24             | 24                  |
| Financial writers          | 1              | 1                   |
| Initial customer balance   | 100,000 units  | 100,000 units       |
| Transfer amounts           | Deterministic  | Identical           |
| Replay attempts            | 24             | 24                  |
| Financial commit frequency | Every transfer | Every transfer      |
| Derived synchronization    | Every transfer | Every six transfers |
| Measured repetitions       | 3              | 3                   |
| Final independent audit    | Required       | Required            |

A separate four-operation preliminary run was also executed.

Each measured trial uses a fresh subprocess and temporary database directory. Therefore, the preliminary run is a smoke test rather than a genuine steady-state warm-up of each measured process.

Trial ordering alternates between baseline-first and batched-first to reduce simple ordering bias.

### **4.5 Measurement contract**

For every transfer, record two durations:

\\[ T\_{authority}=T\_{authorityValidation}-T\_{start} \\]

\\[ T\_{convergence}=T\_{batchConvergence}-T\_{start} \\]

The first includes the original command, duplicate replay and authoritative balance checks.

The second additionally includes the wait for the batch synchronization boundary and cache validation.

Neither should be mislabeled as pure SQL execution latency.

### **4.6 Regression classification**

A production performance gate should distinguish:

| Outcome                                   | Classification                            |
| ----------------------------------------- | ----------------------------------------- |
| Financial invariant violated              | Correctness failure                       |
| Required measurement unavailable          | Insufficient evidence                     |
| Throughput improves but latency SLO fails | Trade-off requiring rejection or redesign |
| CPU demand decreases and all SLOs pass    | Candidate improvement                     |
| Workload contract changes                 | Incomparable experiment                   |
| Small noisy difference                    | Inconclusive                              |

The capstone implements descriptive percentage comparisons and correctness compatibility checks. It does not implement a statistically calibrated automatic production release gate.

## **5. Financial correctness and transaction internals**

### **5.1 Double-entry accounting invariants**

For each transfer \\(t\\):

\\[ \sum\_{e\in Entries(t)}Amount(e)=0 \\]

For a transfer of 100 units from account A to account B:

Account A

# **1,000 → 900**

Posting: −100

Account B

# **200 → 300**

Posting: +100

**Total customer balance**

**1,200 → 1,200**

**Net posting**

0

The inherited BankDDS implementation also maintains a reserved cash account for deposit and withdrawal balancing.

For internal transfers, customer balances are conserved independently of that cash account.

### **5.2 Durable operation identity**

An operation identifier is bound to its canonical request.

```plaintext
Operation: transfer-17
Type: transfer
Source: A
Destination: B
Amount: 4
```

If the same identity is submitted again with the same request, return the previously committed position.

If the same identity is submitted with different parameters, reject the conflict.

This is more robust than keeping processed identifiers exclusively in an in-memory cache.

### **5.3 Actual inherited transaction implementation**

The BankDDS source uses SQLite transactions with explicit durability configuration:

```python
def tx(path):
    c = sqlite3.connect(
        path,
        isolation_level=None,
        timeout=10
    )

    try:
        c.execute("PRAGMA synchronous=FULL")
        c.execute("BEGIN IMMEDIATE")

        yield c

        c.commit()

    except BaseException:
        c.rollback()
        raise

    finally:
        c.close()
```

The financial authority performs the following operations inside the same transaction:

1. Resolve the durable command identity.
2. Validate the requested operation and available balance.
3. Calculate account deltas.
4. Update authoritative balances.
5. Insert financial postings.
6. Insert the committed journal record.
7. Record the durable command and its journal position.

This is an actual local transactional implementation.

It does not establish distributed transaction atomicity or storage durability under every possible hardware failure.

### **5.4 Actual inherited idempotency check**

```python
old = c.execute(
    """
    SELECT request, pos
    FROM commands
    WHERE op = ?
    """,
    (op,)
).fetchone()

if old:
    if old[0] != req:
        raise ValueError("command conflict")

    return old[1]
```

The primary key on `commands.op` establishes durable identity uniqueness within the local authority.

The inherited implementation assumes controlled single-writer use.

### **5.5 Unknown transaction outcomes**

Financial authorityClientFinancial authorityClientTransfer operation XCommit XResponse unavailableRetry operation XResolve existing durable commandOriginal committed position

A timeout does not prove rollback.

For payment systems, recovery should resolve the durable operation identity before creating another financial operation.

The capstone directly replays each committed operation to exercise this inherited idempotency behavior. It does not inject actual network faults.

### **5.6 Rollback validation**

Before every banking trial, the capstone executes an inherited failure-injection path:

```python
try:
    bank.command(
        "rollback",
        "transfer",
        "A",
        1,
        "B",
        fail=True
    )

except RuntimeError as error:
    require(
        str(error) == "rollback",
        "unexpected error"
    )

else:
    raise ValueError(
        "rollback not injected"
    )
```

The inherited command raises the exception after constructing transactional changes but before successful commit.

The capstone then verifies:

```python
require(
    bank.balance("A") == 100000
    and bank.balance("B") == 0,
    "rollback"
)
```

The final independent audit also verifies that the failed operation did not introduce an extra committed command or journal record.

### **5.7 Reconciliation**

The inherited audit independently reconstructs balances from the durable command history.

It checks:

- Expected financial postings.
- Posting cardinality and amounts.
- Journal identity and request digest.
- Balance reconstruction.
- Nonnegative customer balances.
- CDC target convergence.
- Broker checkpoint.
- Derived index consistency.

This is stronger than merely checking the final aggregate balance.

Two incorrect transfers could cancel each other numerically while still violating transaction-level correctness.

### **5.8 Durability versus derived-state freshness**

A transfer's authoritative commit and its cache visibility are separate events.

Conceptual execution pattern. Block widths are illustrative, not actual durations.

Both modes commit every financial transfer separately.

The batched mode changes only when the derived broker, target, cache and index are synchronized, together with the associated cache-validation frequency.

Consequently, it preserves the final financial correctness contract but does not preserve the same intermediate freshness guarantee.

## **6. Cross-layer performance engineering and source-code investigation**

### **6.1 Application-to-hardware execution path**

HTTP requestASP.NET Core middlewareAsync state machineThread-pool schedulingEF Core or ADO.NETConnection acquisitionSocket and TCPDatabase executionQuery optimizerPhysical operatorsBuffer poolStorage engineTransaction logKernel and device I/O

In a production system, every boundary may introduce queueing or additional resource demand.

### **6.2 Amplification models**

| Amplification            | Definition                                          |
| ------------------------ | --------------------------------------------------- |
| Query amplification      | SQL commands per logical request                    |
| Retry amplification      | Attempts per logical operation                      |
| Read amplification       | Physical or logical data accessed per useful result |
| Write amplification      | Physical bytes written per logical byte             |
| Allocation amplification | Allocated bytes per useful payload byte             |
| Network amplification    | Transferred bytes per useful application byte       |
| Message amplification    | Deliveries per unique processed event               |
| Telemetry amplification  | Emitted telemetry per logical operation             |

Suppose a request executes 20 SQL commands, each causing an average of three logical page accesses.

At 2,000 requests/s:

\\[ PageAccessRate=2000(20)(3)=120000/s \\]

Reducing the command count to two could reduce this modeled demand to 12,000 accesses/s if the per-command page-access assumption remained valid.

Actual execution plans must establish whether it does.

### **6.3 Database execution plan correlation**

A slow API database span should be correlated with engine-native evidence.

| Engine     | Representative diagnostics                                            |
| ---------- | --------------------------------------------------------------------- |
| SQL Server | Actual execution plans, Query Store, Extended Events, wait statistics |
| PostgreSQL | EXPLAIN ANALYZE, pg_stat_statements, pg_stat_activity                 |
| MySQL      | EXPLAIN ANALYZE, Performance Schema, InnoDB metrics                   |
| SQLite     | EXPLAIN QUERY PLAN, statement tracing, transaction timing             |

Representative SQL Server investigation:

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    AccountId,
    TransactionId,
    Amount
FROM dbo.Transactions
WHERE AccountId = @AccountId
ORDER BY TransactionId DESC;
```

PostgreSQL:

```sql
EXPLAIN (ANALYZE, BUFFERS, FORMAT JSON)
SELECT account_id, transaction_id, amount
FROM transactions
WHERE account_id = 42
ORDER BY transaction_id DESC
LIMIT 100;
```

MySQL:

```sql
EXPLAIN ANALYZE
SELECT account_id, transaction_id, amount
FROM transactions
WHERE account_id = 42
ORDER BY transaction_id DESC
LIMIT 100;
```

These examples are representative investigations. The external database engines were not available for execution in this capstone.

### **6.4 Database connection occupancy**

Connection occupancy includes more than database execution.

\\[ D\_{connection}= T\_{command}+T\_{consumption} +T\_{transaction}+T\_{holdingOverhead} \\]

For a pool of 40 connections with mean holding time of 25 ms:

\\[ X\_{pool,max}\approx\frac{40}{0.025}=1600/s \\]

A slow consumer that retains a data reader or transaction can increase connection holding time even when SQL execution is fast.

### **6.5 Cache protection of database capacity**

If incoming traffic is 10,000 inquiries/s and the cache hit ratio is 95%:

\\[ \lambda\_{database}=10000(1-0.95)=500/s \\]

If the cache becomes unavailable:

\\[ \lambda\_{database}=10000/s \\]

The database demand increases twentyfold.

A production design must include admission control, bounded fallback concurrency and an explicit stale-data policy.

### **6.6 Messaging capacity**

For a consumer group:

\\[ BacklogGrowth=\lambda\_{producer}-\mu\_{consumer} \\]

If producers publish 8,000 messages/s and consumers process 6,000/s, backlog increases by 2,000 messages/s.

After five minutes:

\\[ Backlog=2000(300)=600000 \\]

Increasing consumer concurrency may help, but partition ordering, database capacity, idempotency and downstream limits constrain scaling.

### **6.7 Runtime and resource correlation**

| Observed symptom         | Potential investigation                    |
| ------------------------ | ------------------------------------------ |
| High CPU per request     | Serialization, JIT, inefficient algorithms |
| High allocation rate     | DTO materialization, buffers, boxing       |
| Low CPU and high latency | Locks, network, pools, scheduling          |
| Increasing RSS           | Retained objects, native memory, caches    |
| High CPU throttling      | Container CPU quota                        |
| Rising database waits    | Locking, I/O, memory grants                |
| High retry rate          | Deadline policy or dependency instability  |
| Increasing queue age     | Consumer capacity deficit                  |

Do not infer a cause from a single metric.

### **6.8 Source-code investigation map**

| Repository                                                                                                  | Investigation target                      |
| ----------------------------------------------------------------------------------------------------------- | ----------------------------------------- |
| [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                  | CLR, GC, thread pool, networking          |
| [dotnet/aspnetcore](https://github.com/dotnet/aspnetcore?utm_source=chatgpt.com)                            | Kestrel and request processing            |
| [dotnet/efcore](https://github.com/dotnet/efcore?utm_source=chatgpt.com)                                    | Query compilation and materialization     |
| [StackExchange.Redis](https://github.com/StackExchange/StackExchange.Redis?utm_source=chatgpt.com)          | Multiplexing and timeout behavior         |
| [Redis](https://github.com/redis/redis?utm_source=chatgpt.com)                                              | Command execution, memory and persistence |
| [Apache Kafka](https://github.com/apache/kafka?utm_source=chatgpt.com)                                      | Partition logs and consumer coordination  |
| [PostgreSQL](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                   | Optimizer, executor and WAL               |
| [MySQL Server](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                | InnoDB and SQL execution                  |
| [Linux](https://github.com/torvalds/linux?utm_source=chatgpt.com)                                           | Scheduler, memory, networking and I/O     |
| [Kubernetes](https://github.com/kubernetes/kubernetes?utm_source=chatgpt.com)                               | Resource control and orchestration        |
| [OpenTelemetry Collector](https://github.com/open-telemetry/opentelemetry-collector?utm_source=chatgpt.com) | Telemetry processing and export           |

The upstream repositories were not checked out at pinned revisions during this capstone.

Actual source inspection focused on the inherited BankPerf and BankDDS packages, including their transaction, workload, cache, messaging, profiling and resource-measurement implementations.

## **7. BankPerf v1.0 — Actual implementation**

### **7.1 Inherited package verification**

Both required previous packages were available:

- Actual BankPerf v0.15 from Lesson 73.
- Actual BankDDS v1.0 from Lesson 58.

The BankPerf archive was extracted, and its complete inherited regression suite was executed before adding the capstone implementation.

All inherited files were subsequently compared byte-for-byte against their original archives.

## **BankPerf v1.0**

End-to-end performance engineering capstone

Download complete BankPerf v1.0 source code

Inherited BankPerf files

# **144/144**

Byte-for-byte preserved

BankDDS integration files

# **57/57**

Byte-for-byte preserved

BankPerf regression

# **176/176**

BankDDS regression

# **207/207**

210 archived files. ZIP integrity verified.

### **7.2 Actual package structure**

```plaintext
bankperf_v1/
├── bankperf.py
├── osmetrics.py
├── hardware.py
├── network.py
├── runtime_lab.py
├── gc_lab.py
├── async_lab.py
├── http_lab.py
├── ef_lab.py
├── ado_lab.py
├── redis_lab.py
├── messaging_lab.py
├── micro_lab.py
├── container_lab.py
├── trace_lab.py
│
├── capstone.py
├── bank_worker.py
├── test_capstone.py
├── capstone-report.json
├── baseline-v1.txt
├── regression-v1.txt
├── dds-regression-v1.txt
├── README-v1.md
├── TECHNICAL-DEBT.md
│
├── dds_fixture/
├── bankdds_authority/
│   ├── platform_bank.py
│   ├── cdc.py
│   ├── caching.py
│   ├── messaging.py
│   ├── indexing.py
│   ├── storage.py
│   └── inherited tests and other files
│
├── RuntimeLab/
├── GcLab/
├── AsyncLab/
├── HttpLab/
├── EfLab/
├── AdoLab/
├── RedisLab/
├── MessagingLab/
├── MicroLab/
├── TraceLab/
└── deploy/
```

The earlier `dds_fixture` is preserved separately from the newly integrated complete BankDDS archive.

### **7.3 Why subprocess isolation is necessary**

Both inherited fixtures contain modules with names such as:

```plaintext
cdc.py
caching.py
messaging.py
storage.py
```

Importing both implementations into the same Python interpreter can produce module identity collisions through `sys.modules`.

The capstone therefore runs the actual financial workload in a separate Python interpreter.

```python
def bank_trial(n=24, batch=1):
    bounds(n, batch)

    p = subprocess.run(
        [
            sys.executable,
            str(ROOT / "bank_worker.py"),
            str(n),
            str(batch)
        ],
        capture_output=True,
        text=True,
        timeout=90,
        check=True
    )

    return json.loads(p.stdout)
```

Benefits:

- Isolated module resolution.
- Separate financial database lifecycle.
- Bounded subprocess execution time.
- Independent process resource measurements.
- No modifications to inherited BankDDS files.

A subprocess timeout is not a complete distributed cancellation or transaction recovery protocol. The current implementation also does not preserve a structured partial banking report if that subprocess fails.

### **7.4 Workload bounds**

```python
def bounds(n, batch):
    require(
        type(n) is int
        and 1 <= n <= 64
        and type(batch) is int
        and 1 <= batch <= n,
        "bounds"
    )
```

The bounds prevent accidental large financial test workloads.

Exact integer checking rejects Boolean values, which Python otherwise treats as integer subclasses.

### **7.5 Independent correctness checks**

The capstone uses explicit exceptions:

```python
def require(ok, message):
    if not ok:
        raise ValueError(message)
```

Unlike ordinary Python `assert` statements, these checks remain active when Python is invoked with optimization enabled.

Some inherited laboratories still use assertions. Their validation behavior should not be assumed to remain identical under optimized interpreter execution.

### **7.6 Actual financial fixture**

```python
with tempfile.TemporaryDirectory() as d:
    bank = Bank(d)

    bank.command("a", "open", "A")
    bank.command("b", "open", "B")

    bank.command(
        "deposit",
        "deposit",
        "A",
        100000
    )

    bank.sync()
```

Each trial creates a disposable local financial authority.

No production database, shared Redis instance, remote broker or Kubernetes cluster is contacted.

### **7.7 Actual transfer workload**

The essential financial execution loop is:

```python
for i in range(n):
    start = time.perf_counter()

    amount = i % 7 + 1
    operation = "transfer-" + str(i)

    position = bank.command(
        operation,
        "transfer",
        "A",
        amount,
        "B"
    )

    total += amount

    require(
        bank.command(
            operation,
            "transfer",
            "A",
            amount,
            "B"
        ) == position,
        "duplicate"
    )

    require(
        bank.balance("B") == total
        and bank.balance("A") == 100000 - total,
        "authority balance"
    )
```

Each logical transfer includes:

- One original command.
- One replay of the same command.
- Independent authoritative balance validation.
- Deferred or immediate derived synchronization.

### **7.8 Actual batching implementation**

```python
pending.append(
    (
        i,
        start,
        time.perf_counter(),
        amount,
        position
    )
)

if len(pending) == batch or i == n - 1:
    bank.sync()

    syncs += 1

    require(
        bank.cache.get("B") == total
        and bank.cache.get("B") == total,
        "cache convergence"
    )

    end = time.perf_counter()

    for j, begin, commit, value, pos in pending:
        rows.append({
            "id": j,
            "amount": value,
            "pos": pos,
            "authority_s": commit - begin,
            "convergence_s": end - begin
        })

    pending = []
```

The variable named `commit` in this loop is actually the timestamp after authoritative validation, not the exact database commit timestamp.

That distinction is preserved in the report's `authority_s` measurement.

### **7.9 Final audit**

```python
audit = bank.audit()

require(
    not audit["authority_errors"]
    and audit["converged"]
    and audit["head"] == n + 3,
    "audit"
)
```

For 24 transfers:

\\[ ExpectedJournalHead=24+3=27 \\]

The three initial commands are two account openings and one deposit.

The duplicate replay attempts and injected rollback must not increase the committed journal head.

The final audit runs outside the timed workload interval. Its success gates acceptance of the result, but its execution cost is not included in reported goodput.

### **7.10 Actual resource measurement**

```python
before = snapshot()

# Execute banking workload.

after = snapshot()

resources = interval(
    before,
    after
)
```

The inherited resource accounting captures process CPU, page faults, RSS and supported operating-system counters.

The capstone also captures cgroup CPU counter deltas:

```python
cgroup_cpu_delta = delta(
    counters(before_cgroup["cgroup"]["cpu.stat"]),
    counters(after_cgroup["cgroup"]["cpu.stat"])
)
```

Cgroup measurements may include activity from other processes in the same accounting group.

### **7.11 CPU demand per validated transfer**

```python
cpu = resources["delta"]["cpu_s"]

cpu_per_op_ms = (
    cpu * 1000 / n
    if cpu is not None
    else None
)
```

Missing resource measurements remain missing rather than being replaced with fabricated zero values.

### **7.12 Actual comparison engine**

```python
def compare(a, b):
    require(
        a["n"] == b["n"]
        and a["checksum"] == b["checksum"]
        and a["audit"]["converged"]
        and b["audit"]["converged"]
        and not a["audit"]["authority_errors"]
        and not b["audit"]["authority_errors"],
        "incompatible results"
    )

    out = {}

    for key in (
        "goodput",
        "p99_ms",
        "cpu_per_op_ms"
    ):
        x = a.get(key)
        y = b.get(key)

        out[key] = (
            None
            if x is None or y is None or x <= 0
            else (y / x - 1) * 100
        )

    return out
```

This comparison engine checks selected compatibility properties and calculates descriptive percentage changes.

A stronger production comparator would also validate full workload configuration, deployment identity, durability settings, freshness requirements and statistical uncertainty.

### **7.13 Structured failure reporting**

Separate component experiments are wrapped with:

```python
def bounded(name, fn):
    try:
        return {
            "name": name,
            "status": "ok",
            "result": fn()
        }

    except Exception as error:
        return {
            "name": name,
            "status": "error",
            "error": type(error).__name__,
            "message": str(error)
        }
```

This wrapper captures ordinary component exceptions.

Despite its name, it does not independently enforce a timeout. Component execution relies on inherited workload bounds and timeout mechanisms.

## **8. Actual end-to-end banking performance experiments**

### **8.1 Experiment results**

Six measured banking trials completed successfully.

Validated unique transfers

# **144**

6 trials × 24 transfers

Duplicate replay attempts

# **144**

No additional committed transfers

Injected rollbacks

# **6/6**

Preserved balances

Final reconciliation

# **6/6**

Converged, no authority errors

These counts exclude the preliminary four-transfer run.

### **8.2 Actual financial checksum**

The transfer amount is:

\\[ Amount_i=(i\bmod7)+1 \\]

For 24 transfers:

\\[ Total=3(1+2+3+4+5+6+7)+(1+2+3) \\]

\\[ Total=3(28)+6=90 \\]

Expected final balances:

\\[ Balance_A=100000-90=99910 \\]

\\[ Balance_B=90 \\]

Account A

# **99,910**

−90 units

Account B

# **90**

+90 units

**Customer balance conservation**

100,000 units

Actual final balances in each measured trial.

Across the six independent fixtures, the total transferred amount was 540 units.

### **8.3 Actual goodput measurements**

| Trial  | Sync every transfer | Sync every six transfers |
| ------ | ------------------- | ------------------------ |
| 1      | 23.71/s             | 25.42/s                  |
| 2      | 15.71/s             | 26.92/s                  |
| 3      | 33.90/s             | 55.97/s                  |
| Median | **23.71/s**         | **26.92/s**              |

Sync every transfer

Sync every six transfers

0/s15/s30/s45/s60/sTrial 1Trial 2Trial 3Median

The ratio of median goodput values is:

\\[ Speedup=\frac{26.917}{23.711}\approx1.135 \\]

The batched policy achieved approximately **13.5% higher median validated goodput** in these experiments.

This is a descriptive result from three repetitions, not a statistically established production improvement.

### **8.4 Actual CPU demand**

| Trial  | Baseline CPU/transfer | Batched CPU/transfer |
| ------ | --------------------- | -------------------- |
| 1      | 15.117 ms             | 7.872 ms             |
| 2      | 22.817 ms             | 9.381 ms             |
| 3      | 11.342 ms             | 5.100 ms             |
| Median | **15.117 ms**         | **7.872 ms**         |

Sync every transfer

Sync every six transfers

0 ms6 ms12 ms18 ms24 msTrial 1Trial 2Trial 3Median

Median CPU demand reduction:

\\[ 1-\frac{7.872}{15.117} \approx47.9\\% \\]

The batched policy reduces synchronization invocations and associated cache validation work.

The experiment does not isolate how much of the CPU reduction comes from each internal component.

### **8.5 Actual derived-convergence latency**

| Trial                      | Baseline p99 | Batched p99   |
| -------------------------- | ------------ | ------------- |
| 1                          | 87.33 ms     | 509.09 ms     |
| 2                          | 241.19 ms    | 338.65 ms     |
| 3                          | 71.27 ms     | 214.15 ms     |
| Median of trial p99 values | **87.33 ms** | **338.65 ms** |

Sync every transfer

Sync every six transfers

0 ms150 ms300 ms450 ms600 msTrial 1Trial 2Trial 3Median

The batched policy increased the median of the measured trial p99 values by approximately:

\\[ \frac{338.650}{87.332}\approx3.88 \\]

Each trial contains only 24 observations. Its nearest-rank p99 is therefore its maximum observed convergence latency.

This is not a stable estimate of the production 99th percentile.

### **8.6 The central capstone result**

## **Batching trade-off**

Validated goodput

# **+13.5%**

CPU demand/transfer

# **−47.9%**

Derived-convergence p99

# **3.88×**

Higher median trial maximum

Synchronization calls

# **24 → 4**

Actual local BankDDS experiments. Changes compare medians of three trials per policy. Final financial correctness passed in both modes.

The batched policy is not unconditionally better.

It consumes less CPU per transfer and achieves higher measured goodput, but substantially delays derived-state convergence.

Whether it is acceptable depends on the freshness requirements of the business operation.

### **8.7 Actual cache behavior**

| Metric per trial                              | Baseline | Batched |
| --------------------------------------------- | -------- | ------- |
| Derived synchronization invocations           | 24       | 4       |
| Applied CDC batches, including initialization | 27       | 27      |
| Cache misses                                  | 24       | 4       |
| Cache loads                                   | 24       | 4       |
| Cache hits                                    | 24       | 4       |

Both policies apply the same committed history.

However, the baseline performs 48 cache reads per trial while the batched policy performs eight.

The comparison therefore evaluates two synchronization and validation policies, not an isolated change in synchronization frequency with an identical number of cache reads.

### **8.8 Actual reconciliation evidence**

Every measured trial reported:

```json
{
  "authority_errors": [],
  "head": 27,
  "target": 27,
  "broker": 27,
  "converged": true
}
```

The financial authority, broker checkpoint, CDC target and derived index converged to the expected final state.

### **8.9 Performance decision by business requirement**

| Business requirement                       | Candidate policy                                            |
| ------------------------------------------ | ----------------------------------------------------------- |
| Immediate authoritative payment decision   | Read authoritative committed state                          |
| Strict read-after-write derived visibility | Immediate synchronization or explicit consistency mechanism |
| Eventual transaction-history projection    | Bounded batching                                            |
| Background reporting                       | Larger batches where freshness allows                       |
| Settlement processing                      | Durable idempotent processing with defined deadlines        |
| Fraud features                             | Explicit feature freshness and fallback policy              |

A production batching policy should normally include both a maximum batch size and a maximum waiting time.

The current laboratory synchronizes on batch size or end of workload. It does not implement a time-triggered flush.

Download the complete actual capstone measurement report.

## **9. Unified component experiments and observability**

The capstone also re-executes selected inherited laboratories to establish current evidence for the surrounding application stack.

These experiments are not all embedded inside the financial transfer execution path.

### **9.1 Actual connection-pool contention experiment**

The inherited connection-pool model was executed with:

| Parameter            | Value |
| -------------------- | ----- |
| Pool capacity        | 2     |
| Worker threads       | 8     |
| Submitted operations | 32    |
| Nominal holding time | 5 ms  |
| Acquisition timeout  | 10 ms |

Actual results:

Completed

# **15**

Timed out

# **17**

46.9% completed53.1% timed out

Peak simultaneous leases

**2**

Validated goodput

**352.74/s**

Successful acquisition wait p99

**10.32 ms**

The observed successful wait p99 slightly exceeds the nominal acquisition timeout.

This exposes an inherited limitation: availability can be checked before the deadline is rechecked, and scheduling delays can affect the observed wait.

The model is not a strict hard-deadline implementation or a real ADO.NET physical connection pool.

### **9.2 Actual cache model experiment**

The inherited bounded cache model produced:

| Measurement       | Result |
| ----------------- | ------ |
| Hits              | 2      |
| Misses            | 2      |
| Expired entries   | 1      |
| Evicted entries   | 1      |
| Remaining entries | 1      |

This verifies educational TTL and eviction behavior.

It is not a Redis server benchmark.

### **9.3 Actual durable messaging experiment**

The inherited SQLite-backed broker laboratory executed 12 messages.

| Measurement                     | Actual result |
| ------------------------------- | ------------- |
| Published messages              | 12            |
| Unique durable effects          | 12            |
| Duplicate deliveries suppressed | 2             |
| Final checkpoint                | 12            |
| Effect checksum                 | 66            |
| Elapsed time                    | 133.10 ms     |
| Publish p50                     | 1.53 ms       |
| Processing p50                  | 9.14 ms       |
| Acknowledgement p50             | 2.12 ms       |

The expected checksum is:

\\[ \sum\_{i=0}^{11}i=\frac{11(12)}{2}=66 \\]

The actual result matched.

The experiment uses local SQLite durability and consumer identity management. It does not establish Kafka, RabbitMQ or Azure Service Bus delivery semantics.

### **9.4 Actual overload experiment**

The inherited open-loop workload generator executed:

```python
Config(
    requests=40,
    workers=1,
    capacity=2,
    rate=2000,
    service=0.005
)
```

The nominal single-worker service capacity is:

\\[ \mu=\frac{1}{0.005}=200/s \\]

The scheduled arrival rate is ten times that nominal capacity.

Scheduled requests

# **40**

Validated goodput

# **180.77/s**

**6 completed**

**34 rejected**

85% rejection rate under the deliberately overloaded bounded workload.

Actual latency measurements:

| Measurement            | Result    |
| ---------------------- | --------- |
| Mean response          | 13.224 ms |
| Mean queue waiting     | 7.773 ms  |
| Mean service           | 5.451 ms  |
| Mean dispatch lag      | 0.230 ms  |
| Response p99           | 17.389 ms |
| Scheduled response p99 | 18.343 ms |

The latency decomposition is consistent:

\\[ 7.773+5.451\approx13.224ms \\]

The bounded queue protects the worker from unbounded backlog.

However, a dashboard showing only the 17.389 ms response p99 would conceal the fact that 85% of the workload was rejected.

### **9.5 Actual distributed tracing**

The capstone re-executed the inherited sequential and parallel HTTP tracing experiments.

| Property                     | Sequential | Parallel |
| ---------------------------- | ---------- | -------- |
| Logical operations           | 6          | 6        |
| Actual HTTP dependency calls | 18         | 18       |
| Recorded spans               | 42         | 42       |
| Expected checksum            | 153        | 153      |

Combined, these experiments execute 36 actual loopback HTTP dependency calls and produce 84 recorded spans.

The inherited validator checks trace identity, parent relationships, interval containment and dependency results.

These traces belong to synthetic dependency requests, not the actual financial transfers.

### **9.6 Actual Python profiling**

The inherited Python profiling workload executed 20,000 elements.

| Measurement               | Actual result |
| ------------------------- | ------------- |
| Checksum                  | 2,513,160     |
| Baseline elapsed time     | 1.001 ms      |
| cProfile elapsed time     | 0.941 ms      |
| Traced allocation peak    | 173,064 bytes |
| Current traced allocation | 28 bytes      |

The single instrumented execution was slightly faster than the baseline.

As in Lesson 73, this is not evidence that profiling improves performance. Very short workloads and scheduling variability make single-trial overhead comparisons unreliable.

### **9.7 Unified evidence classification**

| Capability                          | Evidence                                |
| ----------------------------------- | --------------------------------------- |
| Financial transfer                  | Actual local transaction                |
| Duplicate prevention                | Actual durable command replay           |
| Rollback                            | Actual injected transactional exception |
| CDC and projection                  | Actual inherited local implementation   |
| Durable messaging                   | Actual SQLite-backed broker             |
| Cache invalidation                  | Actual inherited in-process cache       |
| Redis TTL and eviction              | Separate educational model              |
| Connection-pool contention          | Separate synchronization model          |
| HTTP dependency communication       | Actual loopback TCP/HTTP                |
| Trace reconstruction                | Actual educational analyzer             |
| Python profiling                    | Actual instrumentation                  |
| Open-loop overload                  | Actual bounded local workload           |
| Managed execution                   | Unavailable                             |
| External distributed infrastructure | Unavailable or unverified               |

## **10. .NET implementation and managed-runtime integration**

### **10.1 Actual capability detection**

| Capability                     | Observed status |
| ------------------------------ | --------------- |
| Python runtime                 | Available       |
| SQLite                         | Available       |
| Java executable                | Available       |
| .NET SDK/runtime executable    | Not found       |
| dotnet-counters                | Not found       |
| dotnet-trace                   | Not found       |
| dotnet-dump                    | Not found       |
| SQL Server client              | Not found       |
| PostgreSQL client/server       | Not found       |
| MySQL client/server            | Not found       |
| Redis server/client            | Not found       |
| Valkey server                  | Not found       |
| RabbitMQ server                | Not found       |
| Kafka server launcher          | Not found       |
| NATS server                    | Not found       |
| Docker/Podman                  | Not found       |
| kubectl                        | Not found       |
| OpenTelemetry Collector        | Not found       |
| perf/bpftrace/bpftool          | Not found       |
| Python OpenTelemetry namespace | Discoverable    |

The presence of Java does not establish that a Kafka broker is installed or runnable.

The discoverable Python OpenTelemetry namespace does not establish a complete working SDK or exporter.

### **10.2 Preserved managed projects**

All ten inherited managed projects are retained in BankPerf v1.0.

| Project      | Engineering focus                 |
| ------------ | --------------------------------- |
| RuntimeLab   | CLR and JIT                       |
| GcLab        | Allocation and garbage collection |
| AsyncLab     | Async execution and thread pool   |
| HttpLab      | ASP.NET Core                      |
| EfLab        | EF Core                           |
| AdoLab       | ADO.NET                           |
| RedisLab     | Redis client                      |
| MessagingLab | Messaging                         |
| MicroLab     | Microservices                     |
| TraceLab     | OpenTelemetry                     |

No managed project was compiled or executed during this capstone because the `dotnet` executable was unavailable.

NuGet restoration, targeting packs, runtime compatibility and managed allocation measurements remain unverified.

### **10.3 Representative C# production orchestration**

The following is a reference design for a future managed integration. It is not a new compiled component in the current archive.

```csharp
public sealed record TransferCommand(
    string OperationId,
    string SourceAccount,
    string DestinationAccount,
    long AmountMinorUnits);

public sealed record TransferResult(
    string OperationId,
    long CommitPosition,
    bool PreviouslyCommitted);

public interface IFinancialAuthority
{
    Task<TransferResult> ExecuteAsync(
        TransferCommand command,
        CancellationToken cancellationToken);

    Task<TransferResult?> ResolveAsync(
        string operationId,
        CancellationToken cancellationToken);
}
```

The durable authority owns the idempotency and financial correctness contract.

The API layer should not independently infer whether a payment committed from its own timeout state.

### **10.4 Bounded admission control**

```csharp
public sealed class PaymentAdmission
{
    private readonly SemaphoreSlim _gate;

    public PaymentAdmission(int capacity)
    {
        if (capacity <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(capacity));

        _gate = new SemaphoreSlim(
            capacity,
            capacity);
    }

    public async Task<T> ExecuteAsync<T>(
        Func<CancellationToken, Task<T>> work,
        TimeSpan waitBudget,
        CancellationToken cancellationToken)
    {
        bool entered = await _gate.WaitAsync(
            waitBudget,
            cancellationToken);

        if (!entered)
            throw new TimeoutException(
                "Admission budget exhausted");

        try
        {
            return await work(cancellationToken);
        }
        finally
        {
            _gate.Release();
        }
    }
}
```

This example bounds active execution, but it does not independently bound the number of callers waiting on the semaphore.

A production service should combine it with a bounded admission queue or appropriate rate-limiting middleware.

### **10.5 Correctness-aware instrumentation**

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;

public static class PaymentTelemetry
{
    public static readonly ActivitySource Source =
        new("Bank.Payments");

    public static readonly Meter Meter =
        new("Bank.Payments");

    public static readonly Counter<long> Completed =
        Meter.CreateCounter<long>(
            "bank.payment.completed");

    public static readonly Counter<long> Replayed =
        Meter.CreateCounter<long>(
            "bank.payment.replayed");

    public static readonly Histogram<double> Latency =
        Meter.CreateHistogram<double>(
            "bank.payment.authority.duration",
            unit: "ms");
}
```

Representative operation:

```csharp
public async Task<TransferResult> TransferAsync(
    TransferCommand command,
    CancellationToken cancellationToken)
{
    using var activity =
        PaymentTelemetry.Source.StartActivity(
            "payment.transfer");

    long start = Stopwatch.GetTimestamp();

    try
    {
        var result = await authority.ExecuteAsync(
            command,
            cancellationToken);

        if (result.PreviouslyCommitted)
            PaymentTelemetry.Replayed.Add(1);
        else
            PaymentTelemetry.Completed.Add(1);

        activity?.SetStatus(ActivityStatusCode.Ok);

        return result;
    }
    catch
    {
        activity?.SetStatus(
            ActivityStatusCode.Error);

        throw;
    }
    finally
    {
        PaymentTelemetry.Latency.Record(
            Stopwatch.GetElapsedTime(start)
                .TotalMilliseconds);
    }
}
```

The durable authority determines whether the operation is new or previously committed.

Even this metric can undercount unique committed operations if a response is lost after commit. Authoritative financial counts should be derived from durable state.

### **10.6 Managed connection ownership**

```csharp
await using var connection =
    new SqlConnection(connectionString);

await connection.OpenAsync(cancellationToken);

await using var transaction =
    await connection.BeginTransactionAsync(
        cancellationToken);

try
{
    // Resolve durable operation identity.
    // Validate account state.
    // Write debit and credit postings.
    // Write journal or transactional outbox.
    // Record durable operation identity.

    await transaction.CommitAsync(
        cancellationToken);
}
catch
{
    // Do not assume that a commit exception
    // establishes that the transaction rolled back.
    throw;
}
```

This is an illustrative transaction ownership skeleton, not a complete executable banking repository.

A real implementation must establish transaction isolation, concurrency control, idempotency constraints, provider-specific error handling and uncertain-commit recovery.

### **10.7 Production runtime measurement plan**

When a compatible .NET environment is available, measure:

| Layer         | Required evidence                                    |
| ------------- | ---------------------------------------------------- |
| CLR           | Runtime version, JIT configuration, CPU profiles     |
| GC            | Allocation rate, collections, pauses, retained heap  |
| Async         | Worker count, queue length, cancellation behavior    |
| ASP.NET Core  | Request latency, errors, active requests             |
| EF Core       | SQL command count, materialization cost              |
| ADO.NET       | Acquisition wait, holding time, pool saturation      |
| Redis         | Command latency, hit ratio, timeout diagnostics      |
| Messaging     | Publish latency, lag, processing and acknowledgement |
| OpenTelemetry | Export completeness and instrumentation overhead     |

Do not substitute the local Python measurements for any of these managed measurements.

## **11. Capacity planning and performance budgets**

### **11.1 Capacity modeling from measured service demand**

The actual median CPU demand per transfer was:

| Policy                    | Measured CPU demand |
| ------------------------- | ------------------- |
| Immediate synchronization | 15.117 ms           |
| Batched synchronization   | 7.872 ms            |

For one fully available CPU core, an idealized CPU-only upper bound would be:

\\[ X\_{baseline}\le\frac{1}{0.015117}\approx66.2/s \\]

\\[ X\_{batch}\le\frac{1}{0.007872}\approx127.0/s \\]

The actual median goodput was only 23.71/s and 26.92/s respectively.

This demonstrates that CPU demand alone does not explain the measured wall-clock capacity.

The remaining difference can include storage synchronization, database connection creation, scheduling and other waiting. The current experiment does not isolate each contribution.

### **11.2 Capacity planning calculator**

The following interactive model uses configurable workload assumptions. It is independent of the actual BankPerf benchmark.

iframe

The connection estimate assumes one acquisition per database-using request and a consistent mean holding time.

The calculated connection count must still be constrained by actual database capacity.

### **11.3 Kubernetes replica planning**

For 5,000 requests/s, CPU demand of 2 ms and target utilization of 70%:

\\[ CPU\_{required}=\frac{5000(0.002)}{0.7}=14.286 \\]

With two effective CPU cores per replica:

\\[ Replicas=\left\lceil\frac{14.286}{2}\right\rceil=8 \\]

If the system must tolerate one replica failure while maintaining that capacity, a simple initial estimate is nine replicas.

Actual resilience planning must consider zone failure, startup delay, scheduling constraints and shared dependency limits.

### **11.4 Database connection amplification through autoscaling**

Suppose each application replica has a maximum connection pool size of 100.

| Replicas | Potential connections |
| -------- | --------------------- |
| 4        | 400                   |
| 8        | 800                   |
| 16       | 1,600                 |
| 32       | 3,200                 |

Autoscaling application replicas can unintentionally overwhelm the database.

The configured per-process pool maximum is not an appropriate substitute for a system-wide database concurrency budget.

### **11.5 Memory budgeting**

For an illustrative application container:

\\[ M\_{total}= M\_{runtime}+M\_{heap}+M\_{native} +M\_{buffers}+M\_{cache}+M\_{reserve} \\]

| Component          | Example budget |
| ------------------ | -------------- |
| Runtime and code   | 100 MiB        |
| Managed heap       | 400 MiB        |
| Native allocations | 100 MiB        |
| Network buffers    | 80 MiB         |
| Local cache        | 150 MiB        |
| Safety reserve     | 194 MiB        |
| Total              | 1,024 MiB      |

The actual container limit should be selected using measured memory behavior, allocation bursts, GC behavior and native overhead.

### **11.6 Workload growth forecasting**

For annual growth \\(g\\):

\\[ \lambda(t)=\lambda_0(1+g)^t \\]

Starting at 5,000 requests/s with illustrative annual growth of 30%:

05K10K15K20KYear 0Year 1Year 2Year 3Year 4Year 5

Capacity planning must consider changes in workload composition as well as request volume.

A payment request and a transaction-history query can have very different CPU, storage and connection demands.

## **12. Enterprise banking performance scenarios**

### **12.1 Mixed workload architecture**

Banking trafficPayment transfersBalance inquiriesTransaction historyReference dataBackground settlementFinancial authorityConsistency-aware cacheRead projectionReference cacheDurable message processingJournal and CDC

The actual capstone integrates transfers, authoritative balance checks, local cache access, durable journal propagation and reconciliation.

Transaction-history endpoint load, real settlement execution and a concurrent mixed financial workload remain proposed extensions.

### **12.2 Scenario A — Payment processing**

The payment path should prioritize:

| Requirement            | Engineering strategy                       |
| ---------------------- | ------------------------------------------ |
| Duplicate prevention   | Durable operation identity                 |
| Balance correctness    | Atomic financial transaction               |
| Predictable latency    | Bounded admission and dependency deadlines |
| Unknown commit outcome | Resolve durable command                    |
| Derived visibility     | Explicit freshness contract                |
| Auditability           | Durable postings and journal               |

A cache must not become the sole authority for deciding whether sufficient funds exist.

### **12.3 Scenario B — Account inquiry hot keys**

Suppose 10% of accounts generate 80% of account inquiries.

A uniform benchmark would underestimate contention and cache concentration.

Useful workload distributions include Zipf-like popularity, explicit hot-account sets and time-varying bursts.

Mitigations may include read coalescing, local caching, TTL jitter, bounded fallback and partition-aware capacity planning.

Financial authorization must still use the required consistency boundary.

### **12.4 Scenario C — Transaction-history optimization**

An appropriate query may use keyset pagination:

```sql
SELECT
    transaction_id,
    account_id,
    amount
FROM transactions
WHERE account_id = :account_id
  AND transaction_id < :last_seen_id
ORDER BY transaction_id DESC
LIMIT 100;
```

Candidate index:

```sql
CREATE INDEX ix_transactions_account_id
ON transactions (
    account_id,
    transaction_id DESC
);
```

This can avoid scanning and discarding increasingly large offset ranges.

Validate stable ordering, index maintenance overhead, execution plans and consistency under concurrent inserts.

### **12.5 Scenario D — Settlement and reconciliation**

ReconciliationSettlement consumerBrokerLedgerReconciliationSettlement consumerBrokerLedgerPublish committed eventDeliver eventResolve durable event identityApply settlement effectAcknowledgeRead authoritative historyCompare settlement stateIdentify unresolved differences

The actual local broker laboratory validates durable effects and duplicate suppression.

It does not execute external payment settlement, banking clearing networks or cross-institution reconciliation.

### **12.6 Scenario E — Cache outage and database protection**

Cache unavailableDatabase fallback demandrisesConnection-pool saturationRequest queue growsTimeoutsRetriesBounded fallback admissionRetry budgetLoad sheddingLimitsLimitsLimits

The inherited cache and pool models exercise individual mechanisms, but this complete failure cascade was not injected into the actual banking workload.

### **12.7 Scenario F — Deployment regression**

Suppose a new release changes:

| Metric               | Baseline | Candidate |
| -------------------- | -------- | --------- |
| Goodput              | 5,000/s  | 5,200/s   |
| CPU demand           | 2 ms     | 1.8 ms    |
| Payment p99          | 100 ms   | 110 ms    |
| Error rate           | 0.01%    | 0.02%     |
| Financial invariants | Pass     | Pass      |

The candidate is not automatically acceptable because goodput increased.

It must satisfy the organization's latency and error budgets.

If the p99 requirement is 105 ms, the candidate fails that requirement.

### **12.8 Scenario G — Read-model freshness**

The actual BankPerf experiment illustrates why freshness should be a first-class SLO.

Possible separate SLOs:

| Boundary                       | Illustrative target         |
| ------------------------------ | --------------------------- |
| Financial authorization        | p99 within 150 ms           |
| Durable payment response       | p99 within 200 ms           |
| Account-summary projection     | p99 freshness within 500 ms |
| Transaction-history projection | Within 2 seconds            |
| Background analytics           | Within 5 minutes            |

These targets are illustrative design choices, not actual banking requirements or regulatory thresholds.

A batch policy that is unacceptable for payment authorization may be appropriate for background analytics.

## **13. Practical laboratories and complete regression evidence**

### **13.1 Lab A — Reproduce the complete capstone**

Download and extract BankPerf v1.0.

```bash
unzip bankperf_v1.zip -d bankperf_v1

cd bankperf_v1

python -m unittest discover -v

python capstone.py > local-capstone-report.json
```

Linux is recommended because inherited resource measurements use Linux-specific procfs and cgroup interfaces.

### **13.2 Lab B — Run the actual banking authority**

```bash
python bank_worker.py 24 1
```

Then:

```bash
python bank_worker.py 24 6
```

Arguments represent the transfer count and derived synchronization batch size.

Expected correctness results in both cases:

```json
{
  "n": 24,
  "checksum": 90,
  "balances": [99910, 90]
}
```

Expected synchronization counts:

| Batch size | Synchronizations |
| ---------- | ---------------- |
| 1          | 24               |
| 6          | 4                |

Performance timings will vary.

### **13.3 Lab C — Investigate additional batch sizes**

```python
from capstone import bank_trial

for batch in (1, 2, 4, 6, 12, 24):
    result = bank_trial(
        n=24,
        batch=batch
    )

    print(
        "Batch:", batch,
        "Goodput:", result["goodput"],
        "Convergence p99:", result["p99_ms"],
        "CPU/op:", result["cpu_per_op_ms"],
        "Audit:", result["audit"]
    )
```

This is a proposed follow-up laboratory. Only batch sizes one and six were used for the six measured capstone trials.

### **13.4 Lab D — Reproduce the BankDDS regression**

```bash
cd bankdds_authority

python -m unittest discover -v
```

The actual BankDDS suite was executed separately to prevent module collisions with the inherited BankPerf fixture.

### **13.5 Lab E — Inspect individual transfer latency**

```python
import json

with open("capstone-report.json") as f:
    report = json.load(f)

baseline, batched = report["pairs"][0]

for result in (baseline, batched):
    print("Batch:", result["batch"])

    for row in result["rows"]:
        print(
            row["id"],
            row["amount"],
            row["authority_s"] * 1000,
            row["convergence_s"] * 1000
        )
```

The difference between authority and convergence latency helps identify the cost of deferred synchronization.

### **13.6 Lab F — Reproduce overload behavior**

```bash
python bankperf.py \
  --requests 40 \
  --workers 1 \
  --capacity 2 \
  --rate 2000 \
  --service 0.005
```

Compare with a lower offered rate:

```bash
python bankperf.py \
  --requests 40 \
  --workers 1 \
  --capacity 2 \
  --rate 100 \
  --service 0.005
```

The high-rate case was executed by the capstone. The lower-rate comparison is a suggested experiment.

### **13.7 Lab G — Reproduce managed diagnostics when available**

On a compatible development host:

```bash
dotnet --info

dotnet --list-sdks

dotnet --list-runtimes

dotnet build RuntimeLab
dotnet build GcLab
dotnet build AsyncLab
dotnet build HttpLab
dotnet build EfLab
dotnet build AdoLab
dotnet build RedisLab
dotnet build MessagingLab
dotnet build MicroLab
dotnet build TraceLab
```

Verify the inherited project dependencies, package security status and service requirements before running them.

Compilation and execution of these projects remain outstanding.

### **13.8 Actual inherited regression**

Before capstone implementation:

```plaintext
----------------------------------------------------------------------
Ran 164 tests in 20.518s

OK
```

### **13.9 Actual final BankPerf regression**

After implementation:

```plaintext
----------------------------------------------------------------------
Ran 176 tests in 24.042s

OK
```

### **13.10 Actual BankDDS regression**

The independently integrated BankDDS suite completed:

```plaintext
----------------------------------------------------------------------
Ran 207 tests in 3.509s

OK
```

**BankPerf final regression**

**176/176**

164 inherited12 new

**BankDDS independent regression**

**207/207**

# **383 successful test executions**

Combined final suites. This is not a claim of 383 distinct non-overlapping behaviors.

### **13.11 New regression coverage**

| Test                      | Validated behavior                         |
| ------------------------- | ------------------------------------------ |
| `test_bounds`             | Invalid workload configurations            |
| `test_balance`            | Exact final account balances               |
| `test_audit`              | Financial audit and convergence            |
| `test_duplicate_rollback` | Expected committed journal cardinality     |
| `test_batch`              | Synchronization count and checksum         |
| `test_latency`            | Authority/convergence latency ordering     |
| `test_identity`           | Deterministic operation identities         |
| `test_compare`            | Compatible report comparison               |
| `test_mismatch`           | Checksum mismatch rejection                |
| `test_missing`            | Missing CPU measurement preservation       |
| `test_reset`              | Counter reset and missing-counter handling |
| `test_failure`            | Structured component exception reporting   |

The tests reuse actual banking subprocess executions for financial validation.

The new suite does not independently cover every requested cancellation, timeout, crash-recovery or statistical regression-classification scenario.

### **13.12 Regression evidence files**

| Evidence                             | Download              |
| ------------------------------------ | --------------------- |
| Complete inherited BankPerf baseline | baseline-v1.txt       |
| Complete final BankPerf regression   | regression-v1.txt     |
| Independent BankDDS regression       | dds-regression-v1.txt |
| Structured experiment report         | capstone-report.json  |
| Reproduction instructions            | README-v1.md          |
| Consolidated technical debt          | TECHNICAL-DEBT.md     |

## **14. Production readiness and incident response engineering**

### **14.1 End-to-end performance incident runbook**

Detect SLO violationCheck financial correctnessCorrectness compromised?Contain financial risk andreconcileIdentify affected workloadInspect traffic and validatedgoodputInspect latency and rejectionIdentify critical dependencyCorrelate resourcemeasurementsForm causal hypothesisControlled mitigationValidate correctness andrecoveryPermanent remediationRegression preventionYesNo

Financial correctness incidents take precedence over ordinary performance optimization.

### **14.2 Runbook — High latency with stable traffic**

| Investigation            | Evidence                               |
| ------------------------ | -------------------------------------- |
| Deployment changes       | Version and configuration comparison   |
| Application CPU          | CPU demand per validated request       |
| GC pressure              | Allocation rate and pause distribution |
| Thread-pool starvation   | Pending work and worker availability   |
| Connection-pool pressure | Acquisition and holding duration       |
| Database regression      | Execution plans and waits              |
| Cache degradation        | Misses, fallback and eviction          |
| Messaging delay          | Queue age and consumer lag             |
| Container pressure       | CPU throttling and memory events       |
| Network degradation      | RTT, retransmissions and timeouts      |

### **14.3 Runbook — Throughput increases but latency worsens**

This directly corresponds to the actual capstone batching result.

| Step | Action                                                    |
| ---- | --------------------------------------------------------- |
| 1    | Confirm the workload and correctness boundaries           |
| 2    | Separate authoritative completion from derived visibility |
| 3    | Measure batch formation delay                             |
| 4    | Measure synchronization overhead                          |
| 5    | Check the applicable freshness SLO                        |
| 6    | Introduce a maximum batch waiting time                    |
| 7    | Compare smaller batch sizes                               |
| 8    | Validate under representative arrival patterns            |
| 9    | Confirm reconciliation and duplicate prevention           |

A larger batch should not be deployed merely because its average CPU demand is lower.

### **14.4 Runbook — Unknown financial transaction outcome**

Payment timeoutRetain original operationidentityQuery durable authorityKnown outcome?Return original resultApply controlled retry policyPending resolutionReconciliation workflowCommittedDefinitely abortedUncertain

Do not generate a new payment identity simply because the previous request timed out.

### **14.5 Continuous performance regression pipeline**

Source changeBuildUnit regressionFinancial invariant testsIntegration testsControlled benchmarkCompare baselineRelease criteria met?Canary deploymentInvestigateProduction telemetryPromote or rollbackYesNo

A production regression pipeline should store:

- Exact source and dependency revisions.
- Runtime and infrastructure configuration.
- Workload definition and deterministic fixture identity.
- Raw measurements and distribution summaries.
- Correctness evidence.
- Statistical comparison and release decision.

The current BankPerf archive provides the local foundation for this pipeline, but does not implement a complete CI/CD performance gate.

### **14.6 Production performance gate**

A candidate release should be evaluated in the following order:

| Gate          | Example condition                           |
| ------------- | ------------------------------------------- |
| Correctness   | No financial invariant violations           |
| Compatibility | Equivalent workload and durability contract |
| Reliability   | Error and rejection budgets satisfied       |
| Latency       | Required p95/p99 thresholds satisfied       |
| Capacity      | Required validated goodput sustained        |
| Resources     | CPU and memory within budget                |
| Freshness     | Derived-state convergence within SLO        |
| Recovery      | Required fault scenarios validated          |
| Evidence      | Measurements complete and reproducible      |

The illustrative comparison below demonstrates why multiple gates are required.

## **Evaluate the actual batching results**

Maximum convergence latency

**200 ms**

Minimum goodput

**20/s**

Maximum CPU demand/transfer

**20 ms**

**Immediate synchronization**

Goodput

23.71/s

Convergence latency

87.33 ms

CPU demand

15.12 ms

Meets selected illustrative thresholds

**Batched synchronization**

Goodput

26.92/s

Convergence latency

338.65 ms

CPU demand

7.87 ms

Fails one or more selected thresholds

Uses actual medians of three trials. This is an educational threshold comparison, not a statistically validated production release gate.

## **15. Engineering decisions, risk register and Phase 05 capability evaluation**

### **15.1 Engineering decision matrix**

| Problem                         | Preferred engineering technique         | Limitation                         |
| ------------------------------- | --------------------------------------- | ---------------------------------- |
| Excessive SQL round trips       | Set-based queries and projections       | Validate result cardinality        |
| Connection exhaustion           | Short ownership and bounded concurrency | Database capacity remains finite   |
| CPU-intensive processing        | Profiling and algorithm optimization    | CPU may not be the bottleneck      |
| Blocking asynchronous workloads | Appropriate async I/O                   | Does not accelerate CPU-bound work |
| Allocation pressure             | Reduce unnecessary allocation           | Pooling adds ownership complexity  |
| High network overhead           | Connection reuse and pipelining         | Head-of-line blocking              |
| Cache miss amplification        | Coalescing and bounded fallback         | Freshness constraints              |
| Message backlog                 | Consumer capacity and batching          | Ordering and idempotency           |
| Slow fan-out                    | Bounded parallel execution              | Downstream saturation              |
| Container throttling            | Resource budgeting                      | Shared node constraints            |
| Missing causal evidence         | Distributed tracing                     | Sampling and completeness          |
| CPU attribution                 | Appropriate profiler                    | Measurement overhead               |
| Expensive synchronization       | Batching                                | Derived visibility delay           |
| Duplicate payment risk          | Durable idempotency                     | Durable state management           |
| Uncertain transaction outcome   | Authority resolution                    | Requires recovery workflow         |

### **15.2 Architecture decision records**

Continuing from ADR-PERF-256:

| ADR          | Decision                                               |
| ------------ | ------------------------------------------------------ |
| ADR-PERF-257 | Extend the actual BankPerf v0.15 archive               |
| ADR-PERF-258 | Preserve all 144 inherited BankPerf files              |
| ADR-PERF-259 | Integrate all 57 actual BankDDS files                  |
| ADR-PERF-260 | Isolate banking execution in a subprocess              |
| ADR-PERF-261 | Preserve the inherited single-writer contract          |
| ADR-PERF-262 | Use disposable local financial databases               |
| ADR-PERF-263 | Count unique validated financial operations            |
| ADR-PERF-264 | Replay every transfer using its original identity      |
| ADR-PERF-265 | Inject rollback before each measured workload          |
| ADR-PERF-266 | Validate exact authoritative balances                  |
| ADR-PERF-267 | Require independent final reconciliation               |
| ADR-PERF-268 | Separate authority and convergence latency             |
| ADR-PERF-269 | Compare immediate and batched synchronization          |
| ADR-PERF-270 | Preserve per-transfer financial commits                |
| ADR-PERF-271 | Alternate measured trial ordering                      |
| ADR-PERF-272 | Measure process CPU demand per transfer                |
| ADR-PERF-273 | Preserve missing and reset counter semantics           |
| ADR-PERF-274 | Re-execute selected inherited component experiments    |
| ADR-PERF-275 | Separate component telemetry from financial telemetry  |
| ADR-PERF-276 | Capture structured component failures                  |
| ADR-PERF-277 | Preserve all managed source projects                   |
| ADR-PERF-278 | Report unavailable infrastructure explicitly           |
| ADR-PERF-279 | Execute independent BankPerf and BankDDS regressions   |
| ADR-PERF-280 | Reject unconditional batching optimization conclusions |
| ADR-PERF-281 | Consolidate outstanding technical debt                 |

These decisions document the educational implementation choices. They are not approved production architecture decisions.

### **15.3 Risk register**

| Risk                                | Severity | Required mitigation                   |
| ----------------------------------- | -------- | ------------------------------------- |
| Duplicate financial operation       | Critical | Durable identity and reconciliation   |
| Incorrect account balance           | Critical | Atomic postings and independent audit |
| Uncertain commit treated as failure | Critical | Resolve authoritative state           |
| Cache used as financial authority   | Critical | Explicit consistency boundary         |
| Single-writer assumption violated   | Critical | Concurrency-safe transaction design   |
| Derived projection becomes stale    | High     | Freshness SLO and bounded batching    |
| Database fallback overload          | High     | Admission and connection budgets      |
| Retry amplification                 | High     | Deadline and retry controls           |
| Telemetry exposes financial data    | High     | Source-side redaction                 |
| Benchmark ignores rejected work     | High     | Complete outcome accounting           |
| Managed implementation unverified   | High     | Build and integration environment     |
| Real broker behavior unverified     | High     | Distributed integration testing       |
| Small-sample percentile instability | High     | Larger representative workloads       |
| Counter attribution errors          | Medium   | Explicit measurement boundaries       |
| Subprocess timeout loses evidence   | Medium   | Partial reporting and cleanup         |
| Excessive profiling overhead        | Medium   | Controlled diagnostic budgets         |

### **15.4 Phase 05 capability evaluation**

## **Actual implementation maturity**

**Workload modeling**

Local execution verified

**OS resource accounting**

Local execution verified

**CPU and memory experiments**

Local execution verified

**Network performance**

Loopback verified

**.NET runtime and GC**

Managed source only

**Async and ASP.NET Core**

Managed execution unverified

**EF Core and ADO.NET**

SQLite experiments and pool model

**Redis performance**

Protocol and cache models

**Messaging performance**

Local durable broker verified

**Microservices performance**

Local HTTP verified

**Container and Kubernetes**

Resource observations; deployment unverified

**Distributed tracing**

Local HTTP propagation verified

**Profiling**

Python profiling verified

**Financial correctness**

Single-writer authority verified

**End-to-end orchestration**

Local integration verified

**Production distributed deployment**

Outstanding

### **15.5 Consolidated technical debt**

The following register continues the unresolved work from previous lessons, including the Lesson 73 technical debt through PERF-TD498.

| Area                  | Outstanding engineering work                               |
| --------------------- | ---------------------------------------------------------- |
| Managed runtime       | Compile all managed projects and validate runtime behavior |
| Managed diagnostics   | Execute EventPipe, GC, allocation and CPU profiling        |
| Database providers    | Validate actual SQL Server, PostgreSQL and MySQL workloads |
| Connection pooling    | Verify real provider pool statistics and deadline behavior |
| Redis                 | Execute isolated real Redis or Valkey benchmarks           |
| Messaging             | Validate actual distributed broker semantics               |
| Networking            | Resolve inherited HTTP connection-reuse anomaly            |
| Deadlines             | Resolve inherited timeout overshoot                        |
| Containers            | Validate actual Docker and Kubernetes deployment           |
| Resource accounting   | Complete cgroup I/O and PSI interval analysis              |
| OpenTelemetry         | Validate actual OTLP ingestion and export                  |
| Native profiling      | Execute authorized perf/eBPF investigations                |
| Financial concurrency | Implement and validate concurrent financial writers        |
| Recovery              | Execute process-crash and durability recovery experiments  |
| Settlement            | Integrate actual settlement workflow contracts             |
| Workload modeling     | Add representative concurrent mixed workloads              |
| Benchmarking          | Add warm-up, larger samples and confidence intervals       |
| Batching              | Add maximum waiting-time trigger                           |
| Reporting             | Preserve partial financial results on failures             |
| Regression gates      | Implement statistical and SLO-aware classification         |
| Cancellation          | Implement complete bounded cancellation and cleanup        |
| Observability         | Trace actual financial operations across components        |
| Security              | Validate sensitive telemetry redaction                     |
| Source investigation  | Pin and inspect upstream source revisions                  |

The downloadable consolidated register groups outstanding work by capability. It does not claim that every historical technical debt identifier has been individually resolved or revalidated.

### **15.6 Explicit implementation limitations**

The following distinctions are essential when evaluating BankPerf v1.0:

| Area                        | Actual limitation                                         |
| --------------------------- | --------------------------------------------------------- |
| Financial authority         | Local SQLite, controlled single writer                    |
| Distributed atomicity       | Not established                                           |
| Unknown transaction outcome | Direct replay model, not injected network loss            |
| Rollback                    | Transactional exception, not hardware failure             |
| Settlement                  | No external settlement integration                        |
| Cache                       | In-process cache, not actual Redis                        |
| Broker                      | SQLite-backed local implementation                        |
| Banking traces              | Not integrated into the actual transfer path              |
| HTTP tracing                | Separate synthetic dependency experiment                  |
| Managed runtime             | No compilation or execution                               |
| Kubernetes                  | No actual deployment                                      |
| Profiling                   | Python instrumentation, no native CPU sampling            |
| Measurement                 | Three trials per banking policy                           |
| Percentiles                 | Trial p99 equals maximum for 24 observations              |
| Warm-up                     | Separate preliminary process                              |
| Comparison                  | Different intermediate freshness and cache-read frequency |
| Audit cost                  | Excluded from measured workload duration                  |
| Cancellation                | No complete end-to-end cancellation protocol              |
| Regression classification   | Descriptive comparison, not statistical gate              |

I selected the workload sizes, transfer amounts, batch sizes, trial ordering, subprocess timeout, component experiments and illustrative capacity budgets for reproducibility.

The actual implementation preserves the previous packages and verifies local financial correctness. It does not fulfill every originally requested distributed infrastructure, managed execution, failure-injection or production-readiness requirement.

**BankPerf v1.0 is the completed educational local capstone, not a production-certified banking performance platform.**

## **16. References, Phase 05 conclusion and next milestone**

### **16.1 Technical references**

| Subject                 | Reference                                                                                                                                            |
| ----------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------- |
| Performance methodology | [Brendan Gregg — Systems Performance](https://www.brendangregg.com/systems-performance-2nd-edition-book.html?utm_source=chatgpt.com)                 |
| Linux kernel            | [Linux kernel documentation](https://docs.kernel.org/?utm_source=chatgpt.com)                                                                        |
| Cgroup v2               | [Control Group v2](https://docs.kernel.org/admin-guide/cgroup-v2.html?utm_source=chatgpt.com)                                                        |
| .NET diagnostics        | [Microsoft .NET diagnostics](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/?utm_source=chatgpt.com)                                      |
| ASP.NET Core            | [ASP.NET Core performance best practices](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/best-practices?utm_source=chatgpt.com)          |
| EF Core                 | [EF Core performance](https://learn.microsoft.com/en-us/ef/core/performance/?utm_source=chatgpt.com)                                                 |
| ADO.NET                 | [SQL Server connection pooling](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/sql-server-connection-pooling?utm_source=chatgpt.com) |
| Redis                   | [Redis documentation](https://redis.io/docs/?utm_source=chatgpt.com)                                                                                 |
| Kafka                   | [Apache Kafka documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                                                         |
| Kubernetes              | [Kubernetes documentation](https://kubernetes.io/docs/?utm_source=chatgpt.com)                                                                       |
| OpenTelemetry           | [OpenTelemetry documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                                                 |
| Trace propagation       | [W3C Trace Context](https://www.w3.org/TR/trace-context/?utm_source=chatgpt.com)                                                                     |
| SQLite                  | [SQLite atomic commit](https://www.sqlite.org/atomiccommit.html?utm_source=chatgpt.com)                                                              |
| PostgreSQL              | [PostgreSQL documentation](https://www.postgresql.org/docs/?utm_source=chatgpt.com)                                                                  |
| SQL Server              | [SQL Server documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                                                            |
| MySQL                   | [MySQL documentation](https://dev.mysql.com/doc/?utm_source=chatgpt.com)                                                                             |
| Python profiling        | [Python profiling documentation](https://docs.python.org/3/library/profile.html?utm_source=chatgpt.com)                                              |
| Benchmarking            | [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                               |

These references are supplied for further investigation and were not live-verified during this capstone.

### **16.2 BankPerf complete implementation evolution**

0501001502000.10.20.30.40.50.60.70.80.90.100.110.120.130.140.151.0

| Version | Lesson | Capability                          | Regression tests |
| ------- | ------ | ----------------------------------- | ---------------- |
| 0.1     | 59     | End-to-end performance              | 10               |
| 0.2     | 60     | Operating system                    | 19               |
| 0.3     | 61     | CPU and memory                      | 25               |
| 0.4     | 62     | Networking                          | 35               |
| 0.5     | 63     | CLR                                 | 46               |
| 0.6     | 64     | Garbage collection                  | 60               |
| 0.7     | 65     | Async and thread pool               | 73               |
| 0.8     | 66     | ASP.NET Core                        | 81               |
| 0.9     | 67     | EF Core                             | 90               |
| 0.10    | 68     | ADO.NET                             | 100              |
| 0.11    | 69     | Redis                               | 113              |
| 0.12    | 70     | Messaging                           | 125              |
| 0.13    | 71     | Microservices                       | 135              |
| 0.14    | 72     | Containers and Kubernetes           | 148              |
| 0.15    | 73     | Tracing and profiling               | 164              |
| **1.0** | **74** | **Integrated performance capstone** | **176**          |

The regression suite has grown 17.6 times relative to Lesson 59.

Test growth represents expanded tested behavior, not a direct measurement of production reliability.

### **16.3 Integration of our engineering projects**

**MiniDB v1.0**

Lesson 32

Database engine internals, execution, optimization and transactions

**BankDBRE v1.0**

Lesson 44

Database reliability, recovery and operational workflows

**BankDDS v1.0**

Lesson 58

Distributed data architecture and local financial authority

**BankPerf v1.0**

Lesson 74

Application, system and end-to-end performance engineering

These four projects provide complementary educational implementations.

BankPerf directly integrates the actual BankDDS financial authority. MiniDB and BankDBRE remain separate projects rather than runtime dependencies of the capstone.

### **16.4 Essential Phase 05 engineering principles**

| Principle                                      | Engineering implication                         |
| ---------------------------------------------- | ----------------------------------------------- |
| Correctness before speed                       | Reject invalid financial outcomes               |
| Goodput before raw throughput                  | Count useful unique operations                  |
| Distributions before averages                  | Investigate tail behavior                       |
| Explicit workload boundaries                   | Avoid coordinated omission                      |
| Bounded concurrency                            | Protect downstream capacity                     |
| Resource demand before utilization alone       | Normalize by useful work                        |
| Critical-path optimization                     | Avoid optimizing irrelevant branches            |
| Durable idempotency                            | Handle retries without duplicate effects        |
| Cache is not authority                         | Preserve financial consistency                  |
| Batching has a cost                            | Measure freshness and waiting                   |
| Traces are not audit records                   | Preserve independent durable evidence           |
| Profiling has overhead                         | Measure instrumentation effects                 |
| Missing evidence is not zero                   | Report unavailable measurements                 |
| Local models are not production infrastructure | Preserve evidence boundaries                    |
| Regression testing is continuous               | Prevent correctness and performance degradation |

### **16.5 Phase 05 completion**

Phase 05 curriculum coverage

# **100%**

16 of 16 lessons

Overall curriculum coverage

# **71.15%**

74 of 104 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

16/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

Five of eight phases covered. Thirty lessons remaining. Curriculum coverage does not imply complete production capability or mastery.

# **Phase 06 — Cloud Data Platform Engineering**

The next phase moves from application and database performance internals into cloud-managed infrastructure, particularly Azure data services.

The central question becomes:

**How do we preserve performance, correctness, reliability, observability and cost efficiency when infrastructure ownership is shared with a cloud provider?**

## **Phase 06 roadmap**

| Lesson | Topic                                        |
| ------ | -------------------------------------------- |
| 75     | Cloud Database Architecture & Service Models |
| 76     | Azure SQL Performance Engineering            |
| 77     | Azure SQL Managed Instance & SQL Server VM   |
| 78     | Azure PostgreSQL Engineering                 |
| 79     | Azure Cosmos DB Performance                  |
| 80     | Azure Managed Redis Engineering              |
| 81     | Cloud Messaging & Event Engineering          |
| 82     | Cloud Analytical Data Platforms              |
| 83     | Cloud FinOps & Capacity Engineering          |
| 84     | Enterprise Azure Data Platform Capstone      |

## **Proposed cloud engineering architecture**

Banking channelsAzure API and applicationplatformAzure SQLAzure PostgreSQLAzure Cosmos DBAzure Managed RedisAzure Service BusEvent processingCDC and data integrationCloud analytical platformAzure Monitor andOpenTelemetryIdentity and privatenetworkingFinOps and capacitymanagementObservabilityObservabilityObservabilitySecurityGovernance

This is a proposed architecture for Phase 06. Individual service choices must be justified by workload requirements rather than adopting every available cloud service.

## **Next lesson — Lesson 75: Cloud Database Architecture & Service Models**

### **Complete Lesson 75 prompt**

Start Lesson 75 — Cloud Database Architecture & Service Models.

Begin Phase 06 — Cloud Data Platform Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include cloud computing fundamentals, shared responsibility, cloud database architecture, infrastructure as a service, platform as a service, database as a service, managed databases, serverless databases, provisioned capacity, elastic capacity, hyperscale architecture, separation of compute and storage, control planes, data planes, management planes, multi-tenancy, resource isolation, noisy neighbors, virtualization, distributed storage, storage replication, availability zones, regions, fault domains and update domains.

Include Azure architecture fundamentals, subscriptions, resource groups, Azure Resource Manager, resource providers, Microsoft Entra ID, managed identities, Azure RBAC, Azure Policy, virtual networks, subnets, private endpoints, Private Link, private DNS, network security groups, firewalls, TLS, connection routing, public versus private access and cloud database security boundaries.

Compare Azure SQL Database, Azure SQL Managed Instance, SQL Server on Azure Virtual Machines, Azure Database for PostgreSQL Flexible Server, Azure Cosmos DB, Azure Managed Redis, Azure Service Bus, Azure Event Hubs, Azure Storage, Azure Data Lake Storage and cloud analytical platforms.

Compare relevant AWS and Google Cloud database service models, including Amazon RDS, Aurora, DynamoDB, ElastiCache, Google Cloud SQL, AlloyDB, Spanner and Bigtable. Distinguish service abstractions from underlying database engine behavior.

Include service tiers, vCore models, DTU concepts, provisioned and serverless compute, autoscaling, storage capacity, IOPS, throughput limits, connection limits, transaction-log throughput, backup retention, point-in-time recovery, geo-replication, failover, maintenance, patching, service quotas, SLA, SLO, RPO, RTO, availability mathematics and regional disaster recovery.

Include cloud database performance mathematics, resource demand, capacity planning, queueing, latency budgets, storage I/O limits, network round trips, cross-region latency, replication bandwidth, availability composition, elasticity, scaling delay, failover capacity, cost per validated operation and cloud cost modeling.

Correlate cloud database architecture with Lessons 01–74, including query execution, optimizer behavior, database storage engines, transaction logs, locking, MVCC, database reliability engineering, consensus, replication, distributed transactions, caching, messaging, CLR, ASP.NET Core, EF Core, ADO.NET, Redis, Kubernetes, distributed tracing and end-to-end performance engineering.

Inspect the actual BankPerf v1.0, BankDDS v1.0 and BankDBRE v1.0 packages where available. Preserve their verified implementation boundaries and outstanding technical debt.

Begin a new Phase 06 educational project named BankCloud v0.1. Use the actual inherited projects where integration is supported rather than reconstructing missing implementations. Document the project architecture and compatibility boundaries.

Implement a bounded standalone Python cloud database service-model simulator covering provisioned capacity, elastic capacity, compute limits, storage limits, connection limits, admission control, scaling delays, resource saturation, availability assumptions, latency budgets and cost estimation.

Implement representative C#/.NET cloud database connectivity and resilience examples using appropriate provider abstractions, managed identity concepts, secure connection configuration, bounded retries, durable operation identity and unknown transaction outcome handling.

Include reproducible infrastructure-as-code examples using Bicep or Terraform, Azure CLI examples, architecture diagrams, deployment topology diagrams, network diagrams, failover sequences, mathematical calculations and engineering decision matrices.

Detect actual Azure CLI, Terraform, Bicep, .NET SDK, database clients, local services, Docker and diagnostic tooling.

Do not create billable cloud resources, modify an Azure subscription, expose credentials or contact production services without explicit authorization. Where no authorized cloud environment exists, provide deployment-ready examples where feasible and distinguish simulations, static validation and actual deployed measurements.

Use official current cloud documentation for service capabilities, service limits, lifecycle changes, supported deployment models and pricing where relevant. Do not invent current Azure prices, SLAs, quotas or service availability.

Implement meaningful regression tests for capacity bounds, scaling behavior, admission control, cost calculations, missing measurements, availability assumptions, configuration validation and inherited compatibility. Execute the complete new regression suite and relevant inherited tests where supported.

Include enterprise banking scenarios for core banking database selection, payment processing, financial authority, reference data, distributed caching, settlement messaging, fraud detection, regulatory data residency, private connectivity, disaster recovery, operational resilience and cloud migration.

Include controlled practical laboratories, production runbooks, architecture decision records, risk register, technical debt, explicit implementation limitations and downloadable BankCloud v0.1 source code with structured measurement and regression evidence.

Conclude with the complete Lesson 76 prompt — Azure SQL Performance Engineering.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 75 — Cloud Database Architecture & Service Models&#x20;

**Phase 05 — Application & System Performance Engineering is complete at the curriculum level.**

BankPerf v1.0 preserves all 144 inherited BankPerf files and all 57 BankDDS integration files, passes 176 BankPerf tests and 207 independent BankDDS tests, and validates 144 measured financial transfers with duplicate replay, rollback checks and final reconciliation.

The most important capstone finding is that higher throughput and lower CPU demand do not necessarily imply a better system: our actual batching experiment improved both while increasing derived-state convergence latency.

That is the distinction between component tuning and end-to-end performance engineering.
