# **Lesson 70 — Messaging Performance Engineering**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

This lesson extends our distributed messaging architecture from Lesson 57 and connects it with the application and system performance engineering principles from Lessons 59–69.

We will investigate messaging from the producer, broker, storage engine, network, consumer and authoritative database perspectives, with particular emphasis on throughput, backpressure, durable acknowledgements and financial correctness.

## **1. Messaging fundamentals and execution architecture**

### **1.1 Why messaging systems exist**

Synchronous communication creates temporal coupling between services.

Asynchronous messaging can decouple the execution lifetimes of these services.

Messaging does not eliminate work. It redistributes work across time, execution resources and failure boundaries.

### **1.2 Messaging terminology**

| Component         | Responsibility                                                   |
| ----------------- | ---------------------------------------------------------------- |
| Producer          | Creates and publishes messages                                   |
| Broker            | Accepts, stores and routes messages                              |
| Queue             | Holds messages for consumption                                   |
| Topic             | Logical publication destination                                  |
| Partition         | Ordered subdivision of a message log                             |
| Consumer          | Receives and processes messages                                  |
| Consumer group    | Coordinates consumption among members                            |
| Offset            | Position within an ordered log                                   |
| Acknowledgement   | Indicates a defined processing or delivery milestone             |
| Dead-letter queue | Isolates messages that cannot be processed normally              |
| Backpressure      | Restricts upstream work when downstream capacity is insufficient |

### **1.3 Queue versus append-only log**

**Queue-based messaging**

Messages are typically removed or settled after successful consumption.

**Log-based messaging**

Records remain available according to retention and compaction policies.

### **1.4 Messaging performance boundaries**

A successful publication is not necessarily a successfully completed business operation.

Every boundary has its own latency, failure semantics and resource consumption.

### **1.5 Delivery semantics**

| Semantics     | Meaning                                                                            |
| ------------- | ---------------------------------------------------------------------------------- |
| At-most-once  | A message may be lost but is not redelivered within the defined delivery mechanism |
| At-least-once | Redelivery is possible; consumers must tolerate duplicates                         |
| Exactly-once  | Effects occur once within a specifically defined transactional scope               |

Exactly-once messaging does not automatically imply exactly-once financial effects in an external SQL database.

## **2. Mathematical foundations of messaging performance**

### **2.1 End-to-end message latency**

A complete message lifecycle can be modeled as:

\\[ T\_{e2e}= T\_{serialize}+T\_{batch} +T\_{publishqueue}+T\_{network} +T\_{broker}+T\_{durability} +T\_{consumerqueue}+T\_{process} +T\_{commit}+T\_{ack} \\]

| Component       | Typical performance constraint         |
| --------------- | -------------------------------------- |
| Serialization   | CPU and managed allocations            |
| Batch formation | Linger time and arrival rate           |
| Producer queue  | Buffer capacity                        |
| Network         | RTT, bandwidth and retransmission      |
| Broker          | CPU, request queues and routing        |
| Durability      | Storage and replication                |
| Consumer queue  | Backlog and scheduling                 |
| Processing      | Business logic and downstream services |
| Database commit | Locks, logging and connection pools    |
| Acknowledgement | Network and broker settlement          |

Optimizing publication latency alone may have little effect on total business completion time.

### **2.2 Producer and consumer capacity**

Let:

- \\(\lambda\\) = incoming message rate.
- \\(\mu\\) = sustainable consumer processing rate.
- \\(Q\\) = outstanding backlog.

For a simplified fluid model:

\\[ \frac{dQ}{dt}=\lambda-\mu \\]

When incoming traffic exceeds consumer capacity, backlog grows.

Example:

\\[ \lambda=12000,\qquad \mu=10000 \\]

Backlog growth:

\\[ 2000\ messages/s \\]

After five minutes:

\\[ Q=2000\times300=600000 \\]

0200K400K600K800K012345

### **2.3 Backlog recovery**

If normal incoming traffic continues during recovery:

\\[ T\_{recovery}=\frac{Q}{\mu-\lambda} \\]

For a backlog of 600,000 messages, normal traffic of 8,000/s and recovery capacity of 12,000/s:

\\[ T\_{recovery}=\frac{600000}{4000}=150s \\]

A system with no spare consumer capacity cannot drain an existing backlog while sustaining normal traffic.

### **2.4 Little's Law**

\\[ L=\lambda W \\]

For 10,000 messages/s and mean end-to-end residence time of 200 ms:

\\[ L=10000(0.2)=2000 \\]

Approximately 2,000 messages are outstanding on average in a stable system.

This includes messages waiting in queues, being processed or awaiting the defined completion boundary.

### **2.5 Consumer concurrency**

Assuming independent processing and no shared-resource bottleneck:

\\[ \mu\approx\frac{C}{E[S]} \\]

Where \\(C\\) is processing concurrency and \\(S\\) is mean service time.

| Concurrency | Mean service time | Ideal capacity |
| ----------- | ----------------- | -------------- |
| 1           | 20 ms             | 50/s           |
| 8           | 20 ms             | 400/s          |
| 32          | 20 ms             | 1,600/s        |
| 128         | 20 ms             | 6,400/s        |

This is an idealized capacity bound. Database contention, CPU saturation, partition ownership and connection-pool limits can substantially reduce it.

### **2.6 Database connection-pool constraint**

Suppose a consumer holds a database connection for 25 ms per message.

With 100 connections available exclusively to that workload:

\\[ \mu\_{database}\lesssim\frac{100}{0.025} =4000\ messages/s \\]

Increasing consumer concurrency from 100 to 500 does not create more database capacity.

It may instead create more queueing, memory retention and timeout amplification.

### **2.7 Batching efficiency**

Let \\(F\\) be fixed batch overhead and \\(S\\) be incremental cost per message.

\\[ T\_{batch}=F+BS \\]

\\[ X=\frac{B}{F+BS} \\]

Assume fixed overhead of 1 ms and incremental cost of 10 µs.

020K40K60K80K183264128256

Batching amortizes fixed costs but can increase waiting time for early arrivals.

### **2.8 Batch formation latency**

For regularly spaced arrivals at rate \\(\lambda\\), with batches containing \\(B\\) messages:

\\[ E[W\_{batch}]\approx\frac{B-1}{2\lambda} \\]

At 1,000 messages/s and batch size 100:

\\[ E[W\_{batch}]\approx49.5ms \\]

A linger deadline limits waiting when the batch does not fill quickly.

### **2.9 Compression and bandwidth**

For 50,000 messages/s with 1 KiB payloads:

\\[ R=50000\times1024 =51.2MB/s \\]

At a compression ratio of 0.4:

\\[ R\_{compressed}=20.48MB/s \\]

Compression saves bandwidth and storage but consumes CPU and may increase allocation pressure.

### **2.10 Replication amplification**

For replication factor three and compressed append rate of 20 MiB/s:

- Leader append rate: approximately 20 MiB/s.
- Two follower append rates: approximately 40 MiB/s combined.
- Aggregate replicated append rate: approximately 60 MiB/s.

This excludes indexes, protocol overhead, consumer reads and storage amplification.

### **2.11 Retry amplification**

For independent failures with probability \\(p\\), unlimited geometric retries would produce:

\\[ E[attempts]=\frac{1}{1-p} \\]

| Failure probability | Expected attempts |
| ------------------- | ----------------- |
| 1%                  | 1.010             |
| 10%                 | 1.111             |
| 50%                 | 2.000             |
| 90%                 | 10.000            |

Real systems must bound retries. Failures during overload are often correlated, making the independent-failure model optimistic.

### **2.12 Prefetch memory**

For \\(C\\) consumers, prefetch limit \\(P\\) per consumer and mean retained message footprint \\(M\\):

\\[ Memory\approx CPM \\]

For 32 consumers, 1,000 prefetched messages each and 8 KiB retained footprint:

\\[ Memory\approx250MiB \\]

This excludes additional broker buffers, application state and managed heap overhead.

## **3. Apache Kafka broker and storage-engine internals**

### **3.1 Kafka architecture**

Kafka is a distributed event-streaming platform organized around partitioned logs.

Kafka provides ordering within a partition, not universal ordering across an entire multi-partition topic.

### **3.2 Partition log internals**

Representative partition files include:

```plaintext
payments-0/
├── 00000000000000000000.log
├── 00000000000000000000.index
├── 00000000000000000000.timeindex
├── 00000000000000100000.log
├── 00000000000000100000.index
└── 00000000000000100000.timeindex
```

Additional checkpoint, snapshot and transaction-index files may exist depending on the version and configuration.

### **3.3 Sparse indexes**

Kafka does not require a separate index entry for every record.

A sparse offset index maps selected relative offsets to physical positions within a log segment.

```plaintext
Relative offset     File position
0                   0
100                 16384
200                 32768
300                 49152
```

To locate offset 245:

1. Identify the appropriate segment.
2. Search its offset index.
3. Find the nearest preceding indexed position.
4. Scan record batches until the requested offset is reached.

This balances index size, lookup cost and sequential access efficiency.

### **3.4 Record batches**

A modern Kafka record batch contains metadata and multiple records.

Representative fields:

```plaintext
Record batch
├── Base offset
├── Batch length
├── Partition leader epoch
├── Format version
├── CRC
├── Attributes
├── Last offset delta
├── Timestamp information
├── Producer ID
├── Producer epoch
├── Base sequence
├── Record count
└── Records
```

Batching enables compression across multiple records and amortizes protocol, indexing and storage costs.

### **3.5 Page-cache architecture**

Kafka relies extensively on operating-system page caching.

Recently appended records may be served from memory without requiring a physical disk read.

This connects directly to Lesson 60's operating-system memory and I/O analysis.

### **3.6 Zero-copy data transfer**

Traditional file-to-network transfer may involve:

```plaintext
Storage
  → Kernel page cache
  → User-space buffer
  → Kernel socket buffer
  → Network interface
```

Where supported, file-transfer mechanisms such as `sendfile` can reduce intermediate user-space copying.

```plaintext
Storage
  → Kernel page cache
  → Kernel networking path
  → Network interface
```

Zero-copy availability depends on transport, encryption, operating system and broker implementation. TLS and transformations may introduce additional copying or processing.

### **3.7 Kafka broker request processing**

Kafka has multiple execution resources, unlike Redis's predominantly serialized ordinary command execution.

Potential saturation points include network processors, request handlers, disk bandwidth, replication and partition-level contention.

### **3.8 Producer accumulator**

The producer commonly accumulates records by destination partition.

Important configuration dimensions include:

| Setting                                 | Performance effect                     |
| --------------------------------------- | -------------------------------------- |
| `batch.size`                            | Target batch allocation size           |
| `linger.ms`                             | Additional batch formation opportunity |
| `buffer.memory`                         | Producer buffering budget              |
| `compression.type`                      | CPU versus network/storage trade-off   |
| `max.in.flight.requests.per.connection` | Outstanding request concurrency        |
| `delivery.timeout.ms`                   | Overall producer delivery budget       |
| `acks`                                  | Required acknowledgement condition     |

Defaults and configuration interactions vary across client versions.

### **3.9 Compression choices**

| Algorithm | General characteristics                      |
| --------- | -------------------------------------------- |
| None      | Minimal compression CPU cost                 |
| Gzip      | Potentially strong compression, higher CPU   |
| Snappy    | Speed-oriented compression                   |
| LZ4       | Low-latency compression                      |
| Zstandard | Adjustable compression-performance trade-off |

Benchmark with actual message schemas. Highly repetitive synthetic payloads can substantially overstate compression benefits.

### **3.10 Replication and ISR**

The in-sync replica set, or ISR, represents replicas considered sufficiently synchronized under Kafka's rules.

`acks=all` waits for the required ISR replication condition. `min.insync.replicas` establishes a minimum ISR requirement for successful writes using that acknowledgement mode.

It does not mean every configured replica has synchronously flushed every record to physical storage.

### **3.11 Log offsets and visibility**

| Position                  | Meaning                                     |
| ------------------------- | ------------------------------------------- |
| Log start offset          | Earliest retained position                  |
| Log end offset            | Next append position                        |
| High watermark            | Replicated visibility boundary              |
| Last stable offset        | Transactional visibility boundary           |
| Consumer committed offset | Recorded group progress                     |
| Consumer current position | Next position the client intends to consume |

Consumer lag must be interpreted against the correct visibility boundary.

### **3.12 Leader epochs and producer epochs**

Leader epochs help distinguish successive partition leadership histories.

Producer epochs help fence obsolete producer instances in supported idempotent and transactional protocols.

These mechanisms reduce ambiguity during failover and restart but do not eliminate the need for application-level idempotency across external systems.

### **3.13 Kafka idempotent producers**

Kafka's idempotent producer mechanism uses producer identity and sequence information to prevent certain duplicate appends caused by producer retries.

Its scope is not equivalent to a permanent business-operation uniqueness constraint.

If two application requests independently represent the same payment, Kafka cannot infer that they should produce one financial effect.

### **3.14 Kafka transactions**

Kafka transactions can atomically coordinate supported Kafka writes and consumed-offset updates.

A typical consume-transform-produce workflow:

Consumers configured for committed transactional visibility can avoid reading aborted transactional records.

An external SQL transaction remains outside this atomic boundary unless a separate integration protocol establishes the required guarantees.

### **3.15 KRaft metadata management**

Modern Kafka uses KRaft-based metadata management, with a controller quorum coordinating cluster metadata.

Distinguish:

- Metadata consensus.
- Topic-partition data replication.
- Consumer group coordination.
- Application transaction correctness.

They are different mechanisms with different failure boundaries.

## **4. RabbitMQ and AMQP performance architecture**

### **4.1 Exchange-based routing**

RabbitMQ commonly routes publications through exchanges and bindings.

| Exchange type | Routing behavior                 |
| ------------- | -------------------------------- |
| Direct        | Exact routing-key match          |
| Topic         | Pattern-based routing            |
| Fanout        | Routes to all bound destinations |
| Headers       | Header-based matching            |

Routing complexity and fan-out affect broker resource consumption.

### **4.2 AMQP connections and channels**

A physical connection can contain multiple logical AMQP channels.

```plaintext
TCP connection
├── Channel 1 — publisher
├── Channel 2 — consumer
└── Channel 3 — administrative operations
```

Channels reduce the need to create a new TCP connection for every logical operation.

Client libraries impose channel concurrency and ownership requirements. Sharing a channel across arbitrary concurrent publishing operations can be unsafe.

### **4.3 Publisher confirms**

Publisher confirms indicate broker-side acceptance according to queue and durability semantics.

They do not indicate that a consumer has completed the associated business transaction.

### **4.4 Consumer acknowledgements**

Acknowledging before the database commits can cause message loss from the application's perspective.

Acknowledging after commit permits duplicate delivery if the acknowledgement is lost. Durable idempotency addresses that failure mode.

### **4.5 Prefetch**

Prefetch limits outstanding unacknowledged deliveries within the applicable consumer or channel scope.

Too little prefetch can underutilize consumers.

Too much prefetch can increase memory, unfairness, redelivery bursts and recovery time.

### **4.6 RabbitMQ queue types**

| Type          | Architecture and use                           |
| ------------- | ---------------------------------------------- |
| Classic queue | Traditional queue semantics                    |
| Quorum queue  | Replicated queue using a Raft-based design     |
| Stream        | Retained append-oriented messaging with replay |

The appropriate type depends on durability, ordering, replay, throughput and operational requirements.

### **4.7 Quorum queue internals**

A quorum queue maintains replicated state across its members.

Replication improves resilience but adds network, storage and coordination costs.

### **4.8 Memory and disk alarms**

RabbitMQ can apply resource-based flow control when memory or disk conditions become unsafe.

A producer experiencing blocked publishing may be observing a deliberate broker protection mechanism rather than a networking defect.

Monitor resource alarms before increasing client timeouts or retry rates.

### **4.9 Dead-lettering**

Dead-letter routing can isolate rejected, expired or otherwise unprocessable messages according to broker configuration.

Dead-lettering itself has durability and routing considerations. Do not assume every dead-letter transfer is lossless under every queue configuration.

## **5. Azure Service Bus, Event Hubs and managed messaging**

### **5.1 Service Bus architecture**

Azure Service Bus provides managed enterprise messaging with queues, topics, subscriptions and settlement operations.

Its documented service contracts should be distinguished from proprietary internal storage and scheduling implementations.

### **5.2 Receive modes**

| Mode             | Behavior                                                            |
| ---------------- | ------------------------------------------------------------------- |
| PeekLock         | Receive under a temporary lock and settle explicitly                |
| ReceiveAndDelete | Remove as part of delivery; processing failure can lose the message |

For critical financial processing, PeekLock combined with durable idempotency is generally the appropriate starting point.

### **5.3 Message settlement**

| Operation        | Purpose                          |
| ---------------- | -------------------------------- |
| Complete         | Successfully settle a message    |
| Abandon          | Release for potential redelivery |
| DeadLetter       | Move to dead-letter handling     |
| Defer            | Postpone normal retrieval        |
| RenewMessageLock | Extend an eligible message lock  |

Settlement can fail even after the consumer has committed its business transaction.

### **5.4 Lock duration and prefetch interaction**

A prefetched message may already be consuming its lock lifetime while waiting in the local client buffer.

A simplified constraint is:

\\[ T\_{prefetchwait}+T\_{processing}+T\_{settlement} < T\_{remaininglock} \\]

For a 30-second lock, a message waiting 25 seconds in the prefetch buffer has little remaining time for business processing.

Lock renewal helps eligible active processing but does not justify unbounded buffering.

### **5.5 Sessions**

Service Bus sessions support related message streams and exclusive session ownership during processing.

A session ID can represent an account, settlement batch or another business ordering scope.

```plaintext
Session account-1001
    Payment A
    Payment B
    Payment C
```

Session processing improves ordered handling within that scope but can create hotspots if one session dominates traffic.

### **5.6 Duplicate detection**

Service Bus duplicate detection uses message identity within a configured history window.

It can reduce duplicate publication but is not a permanent financial idempotency mechanism.

### **5.7 Service capacity**

Service Bus capacity depends on tier, workload characteristics, entity configuration, message size, fan-out and feature usage.

Premium messaging units are capacity concepts, not a guarantee of a fixed messages-per-second rate for arbitrary workloads.

Measure the deployed service instead of assuming a universal throughput number.

### **5.8 Azure Event Hubs**

Event Hubs provides partitioned event ingestion and streaming semantics.

Its typical workload differs from Service Bus enterprise work queues.

| Service Bus                     | Event Hubs                            |
| ------------------------------- | ------------------------------------- |
| Work distribution               | Event streaming                       |
| Explicit message settlement     | Checkpoint-based progress             |
| Queues and subscriptions        | Partitions and consumer groups        |
| Message locks                   | Partition ownership and checkpointing |
| Business commands and workflows | Telemetry, CDC and event streams      |

Event Hubs capacity concepts include throughput units, processing units or capacity units depending on tier.

### **5.9 Managed-service evidence boundaries**

For managed messaging, use documented guarantees and exposed telemetry.

Do not claim knowledge of internal disk layouts, replication algorithms or scheduler implementation unless those details are publicly documented for the relevant service.

## **6. Cross-platform messaging engineering**

| Dimension        | Kafka                    | RabbitMQ                   | Service Bus                 | Redis Streams             | Event Hubs                | .NET Channel          |
| ---------------- | ------------------------ | -------------------------- | --------------------------- | ------------------------- | ------------------------- | --------------------- |
| Primary model    | Partitioned log          | Routed messaging           | Managed queues/topics       | In-memory stream          | Managed event log         | In-process queue      |
| Replay           | Retention-based          | Queue-type dependent       | Limited by entity semantics | Retained entries          | Retention-based           | No durable replay     |
| Ordering         | Per partition            | Conditional queue ordering | Sessions where required     | Stream ID ordering        | Per partition             | FIFO dequeue          |
| Progress         | Offsets                  | ACK/settlement             | Settlement                  | Pending entries/ACK       | Checkpoints               | Application-managed   |
| Durability       | Configurable replication | Queue-dependent            | Managed contract            | Persistence-dependent     | Managed contract          | None                  |
| Backpressure     | Buffers and quotas       | Prefetch and flow control  | Prefetch and quotas         | Consumer design           | Capacity and consumer lag | Bounded channel       |
| Typical strength | Event streaming          | Flexible routing           | Enterprise workflows        | Low-latency stream access | Large-scale ingestion     | Local async pipelines |

### **6.1 Choosing the correct messaging model**

A payment command requesting one business action is not necessarily the same as a payment-completed event intended for multiple independent subscribers.

The first requires clear ownership and idempotent execution.

The second may require retention, replay and independent consumer progress.

### **6.2 Correlation with earlier lessons**

| Lesson                      | Messaging performance relationship            |
| --------------------------- | --------------------------------------------- |
| 57 — Distributed Messaging  | Durable delivery, ownership and checkpoints   |
| 59 — End-to-End Performance | Goodput and latency decomposition             |
| 60 — Operating Systems      | Page cache, scheduling and storage            |
| 61 — CPU & Memory           | Serialization, compression and locality       |
| 62 — Networking             | RTT, batching and socket buffers              |
| 63 — CLR                    | JIT and client execution overhead             |
| 64 — GC                     | Retained payloads and allocation rates        |
| 65 — Async/Await            | Outstanding work and cancellation             |
| 66 — ASP.NET Core           | Request admission and outbox publication      |
| 67 — EF Core                | Consumer transaction and materialization cost |
| 68 — ADO.NET                | Database connection-pool limits               |
| 69 — Redis                  | Cache protection and stream processing        |

## **7. Delivery correctness, ordering and failure semantics**

### **7.1 The acknowledgement problem**

Consider the following execution:

The broker cannot necessarily distinguish a failed consumer from a consumer that successfully committed its transaction but failed to acknowledge.

The correct response is to make the business effect idempotent.

### **7.2 Durable idempotency invariant**

For a business operation identity \\(i\\):

\\[ Count(CommittedEffects(i))\le1 \\]

For a successfully processed financial transfer:

\\[ \sum DebitMinorUnits+\sum CreditMinorUnits=0 \\]

These are business invariants, not broker delivery statistics.

### **7.3 Transactional inbox**

A transactional inbox records processed message identities in the same database transaction as the associated business effects.

SQL Server example:

```sql
CREATE TABLE dbo.ProcessedMessage
(
    ConsumerName varchar(100) NOT NULL,
    MessageId uniqueidentifier NOT NULL,
    PayloadHash binary(32) NOT NULL,
    ProcessedAt datetime2 NOT NULL
        DEFAULT SYSUTCDATETIME(),

    CONSTRAINT PK_ProcessedMessage
        PRIMARY KEY (ConsumerName, MessageId)
);
```

Conceptual transaction:

```sql
SET XACT_ABORT ON;

BEGIN TRANSACTION;

INSERT INTO dbo.ProcessedMessage
(
    ConsumerName,
    MessageId,
    PayloadHash
)
VALUES
(
    @ConsumerName,
    @MessageId,
    @PayloadHash
);

-- Validate financial invariants.
-- Apply authoritative business effects.
-- Persist any resulting outbox records.

COMMIT TRANSACTION;
```

If the uniqueness constraint rejects a duplicate, the consumer must resolve the existing receipt and verify that the identity represents the same business payload.

Do not treat every database constraint violation as successful duplicate processing.

### **7.4 PostgreSQL inbox pattern**

```sql
INSERT INTO processed_message
(
    consumer_name,
    message_id,
    payload_hash
)
VALUES ($1, $2, $3)
ON CONFLICT (consumer_name, message_id)
DO NOTHING
RETURNING message_id;
```

A returned row indicates that this transaction inserted the receipt.

If no row is returned, inspect the existing receipt and validate payload identity before treating the operation as already processed.

The receipt and financial effects must share the transaction.

### **7.5 Transactional outbox**

The outbox prevents the classic dual-write failure:

```plaintext
Database committed
    → Application crashes
    → Event never published
```

However, an outbox publisher can still publish duplicates if it receives confirmation and fails before recording publication progress.

Consumers must remain idempotent.

### **7.6 Ordering and parallel completion**

A FIFO queue does not guarantee FIFO completion.

This distinction is especially important for Kafka offset commits.

If offsets 101 and 102 finish before offset 100, committing progress beyond 102 may incorrectly mark 100 as processed.

A concurrent consumer requires a contiguous-completion watermark or another safe progress protocol.

### **7.7 Partition affinity**

For account-level ordering:

\\[ Partition=Hash(AccountId)\bmod P \\]

Events belonging to the same account can be routed to the same partition.

However, a transfer involving two accounts creates cross-partition relationships. Partition ordering alone cannot enforce atomic double-entry ledger updates.

### **7.8 Poison messages**

A poison message repeatedly fails due to a persistent condition.

Examples include malformed schemas, unsupported versions, missing required data or invalid business invariants.

A bounded processing policy:

Permanent failures should not consume unlimited retries.

### **7.9 Retry budget**

An illustrative exponential-backoff policy:

\\[ Delay_k=\min(D\_{max},D_0 2^k) \\]

Add jitter to reduce synchronization between clients.

A retry policy must account for:

- Maximum attempts.
- Absolute business deadline.
- Downstream capacity.
- Error classification.
- Message age.
- Idempotency.
- Dead-letter ownership.

### **7.10 Unknown outcomes**

The following failures do not establish that an operation failed:

- Producer confirmation timeout.
- Database commit response lost.
- Consumer settlement timeout.
- Connection reset after sending a request.
- Process cancellation while remote work remains outstanding.

Resolve the operation using its durable identity before repeating a potentially non-idempotent financial effect.

## **8. Backpressure, batching and asynchronous consumer internals**

### **8.1 Unbounded task accumulation**

An unsafe consumer architecture:

```csharp
await foreach (var message in source)
{
    _ = ProcessAsync(message);
}
```

The consumer may receive messages much faster than they can be processed.

Outstanding tasks retain message payloads, closures, execution contexts and database-related state.

### **8.2 Bounded channels**

```csharp
using System.Threading.Channels;

var channel = Channel.CreateBounded<Message>(
    new BoundedChannelOptions(256)
    {
        FullMode = BoundedChannelFullMode.Wait,
        SingleWriter = true,
        SingleReader = false
    });
```

When the channel reaches capacity, a writer using `WriteAsync` waits for available space.

This establishes a local backpressure boundary.

It does not automatically constrain a broker client's internal prefetch buffer.

### **8.3 Channel full modes**

| Mode       | Behavior                        |
| ---------- | ------------------------------- |
| Wait       | Wait for available capacity     |
| DropWrite  | Discard the incoming item       |
| DropOldest | Remove the oldest buffered item |
| DropNewest | Remove the newest buffered item |

Dropping may be acceptable for selected telemetry workloads. It is generally inappropriate for financial commands unless a durable recovery mechanism explicitly accounts for the dropped work.

### **8.4 Bounded consumer pipeline**

Each buffer must have a known capacity and ownership contract.

### **8.5 End-to-end capacity**

A useful first-order model:

\\[ C\_{effective}\le \min(C\_{consumer},C\_{database},C\_{downstream}) \\]

Increasing the number of consumers beyond the narrowest resource can worsen latency without improving goodput.

### **8.6 Batching database transactions**

Batching can amortize transaction-log synchronization and database round trips.

However, larger transactions may increase:

- Lock duration.
- Transaction-log usage.
- Rollback cost.
- Deadlock probability.
- Connection holding time.
- Duplicate recovery scope.

The optimal batch size is determined by measured end-to-end behavior and business atomicity requirements.

### **8.7 Cancellation and graceful shutdown**

A production consumer should distinguish stopping new intake from cancelling active processing.

Messages whose effects are uncertain must remain recoverable through redelivery and durable receipts.

### **8.8 Consumer memory model**

\\[ M\_{consumer}\approx M\_{prefetch}+M\_{channel}+M\_{active} +M\_{serialization}+M\_{runtime} \\]

For 10,000 outstanding messages with 4 KiB of retained data each:

\\[ M\_{payload}\approx39.1MiB \\]

Managed object overhead, duplicated buffers and GC retention can substantially increase this figure.

### **8.9 Managed allocation**

For asynchronous consumers, process-wide allocation accounting is more appropriate than subtracting current-thread allocation counters across `await` boundaries.

```csharp
long before = GC.GetTotalAllocatedBytes(true);

await RunConsumerPipelineAsync();

long allocated =
    GC.GetTotalAllocatedBytes(true) - before;
```

This includes other managed allocations occurring in the process during the interval. It is not an isolated per-message allocation measurement.

## **9. Source-code investigation**

### **9.1 Apache Kafka**

Official source: [apache/kafka](https://github.com/apache/kafka?utm_source=chatgpt.com).

Representative investigation targets:

| Component           | Source symbol or area                      |
| ------------------- | ------------------------------------------ |
| Producer API        | `KafkaProducer`                            |
| Batch accumulation  | `RecordAccumulator`                        |
| Producer batch      | `ProducerBatch`                            |
| Network publication | `Sender`                                   |
| Consumer API        | `KafkaConsumer`                            |
| Consumer fetch      | Fetcher and fetch-request management       |
| Log storage         | `UnifiedLog`, `LocalLog`, `LogSegment`     |
| Indexing            | `OffsetIndex`, `TimeIndex`                 |
| Network handling    | `SocketServer`, request channel            |
| Replication         | `ReplicaManager`, partition implementation |
| Metadata consensus  | KRaft controller and Raft implementation   |

Source locations change across releases.

Reproducible investigation:

```bash
git clone https://github.com/apache/kafka.git
cd kafka

git rev-parse HEAD

rg -n 'class RecordAccumulator'
rg -n 'class ProducerBatch'
rg -n 'class LogSegment'
rg -n 'class ReplicaManager'
```

Trace a producer request from serialization through batch accumulation, network transmission, broker append and acknowledgement.

### **9.2 RabbitMQ**

Official source: [rabbitmq/rabbitmq-server](https://github.com/rabbitmq/rabbitmq-server?utm_source=chatgpt.com).

Representative investigation targets include:

| Area                  | Representative module      |
| --------------------- | -------------------------- |
| AMQP channel handling | `rabbit_channel`           |
| Exchange routing      | `rabbit_exchange`          |
| Queue abstraction     | `rabbit_amqqueue`          |
| Quorum queues         | `rabbit_quorum_queue`      |
| Resource alarms       | `rabbit_alarm`             |
| Replicated state      | RabbitMQ Ra implementation |

The server is predominantly implemented in Erlang, making Erlang process scheduling and mailbox behavior relevant to performance analysis.

### **9.3 .NET channels**

Official source: [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com).

Representative implementation path:

```plaintext
src/libraries/System.Threading.Channels/
```

Investigate bounded channel state, blocked writers, blocked readers, completion and continuation scheduling.

This is a conceptual representation rather than an exact transcription of the current runtime implementation.

### **9.4 Client library source**

Relevant repositories:

- [Confluent Kafka .NET client](https://github.com/confluentinc/confluent-kafka-dotnet?utm_source=chatgpt.com)
- [RabbitMQ .NET client](https://github.com/rabbitmq/rabbitmq-dotnet-client?utm_source=chatgpt.com)
- [Azure SDK for .NET](https://github.com/Azure/azure-sdk-for-net?utm_source=chatgpt.com)
- [StackExchange.Redis](https://github.com/StackExchange/StackExchange.Redis?utm_source=chatgpt.com)

Confluent's .NET Kafka client uses native librdkafka integration. Its performance investigation must therefore consider both managed and native execution.

**Evidence boundary:** no upstream repository was checked out in this lesson. The source investigation targets are representative engineering guidance. The actual BankDDS and BankPerf source files, in contrast, were inspected and executed locally.

## **10. BankPerf v0.12 implementation and inherited compatibility**

### **10.1 Actual package extension**

The actual BankPerf v0.11 archive was available. I extracted it, inspected its runtime and Redis laboratory infrastructure, and ran the inherited regression suite before adding the messaging implementation.

## **BankPerf v0.12**

Messaging performance and durable local processing laboratory

Download complete BankPerf v0.12 source

Inherited regression

# **113/113**

17.243 seconds

Complete regression

# **125/125**

18.192 seconds

Inherited files preserved

# **83/83**

Byte-for-byte verified

Archive files

# **117**

ZIP integrity verified

### **10.2 Actual capability detection**

| Capability                     | Observed result        |
| ------------------------------ | ---------------------- |
| Operating system               | Linux 6.18.64          |
| Architecture                   | x86-64                 |
| Python                         | 3.13.5                 |
| Java                           | OpenJDK 21.0.12.1      |
| Kafka server launcher          | Not found              |
| RabbitMQ server                | Not found              |
| Redis / Valkey server          | Not found              |
| NATS server                    | Not found              |
| Docker / Podman                | Not found              |
| Python Kafka clients           | Not found              |
| Python RabbitMQ client         | Not found              |
| Python Redis client            | Not found              |
| Azure Python namespace         | Not found              |
| .NET executable                | Not found              |
| .NET targeting packs           | Unverified             |
| dotnet-counters / trace / dump | Not found              |
| perf                           | Not found              |
| SQLite                         | Available and executed |
| Python asyncio                 | Available and executed |

Java availability alone does not establish Kafka broker availability.

No external broker was contacted, and no existing messaging service was modified.

### **10.3 Actual implementation architecture**

### **10.4 New implementation files**

| File                               | Responsibility                              |
| ---------------------------------- | ------------------------------------------- |
| `messaging_lab.py`                 | Python experiments and capability detection |
| `test_messaging_lab.py`            | Twelve new regression tests                 |
| `MessagingLab/Program.cs`          | Managed bounded-channel source              |
| `MessagingLab/MessagingLab.csproj` | .NET 8 project                              |
| `dds_fixture/`                     | Original BankDDS Python sources             |
| `messaging-benchmarks.json`        | Actual measurement report                   |
| `baseline-v12.txt`                 | Inherited test evidence                     |
| `regression-v12.txt`               | Final regression evidence                   |
| `README-v12.md`                    | Reproduction instructions                   |

The original BankDDS Python source files were copied from the actual v0.13 archive, rather than reconstructed from lesson descriptions.

### **10.5 Actual deterministic message framing**

```python
import struct

def frame(i):
    if type(i) is not int or not 0 <= i < 10000:
        raise ValueError("id")

    body = (
        struct.pack("!Q", i)
        + bytes([i % 251]) * 64
    )

    return struct.pack("!I", len(body)) + body
```

Message layout:

Actual decoder:

```python
def decode(b):
    if len(b) != 76:
        raise ValueError("frame")

    if struct.unpack("!I", b[:4])[0] != 72:
        raise ValueError("frame")

    i = struct.unpack("!Q", b[4:12])[0]

    if frame(i) != b:
        raise ValueError("payload")

    return i
```

This validates the entire deterministic payload.

It is a fixed-format educational message codec, not an implementation of Kafka, AMQP or Redis Streams wire protocols.

### **10.6 Workload bounds**

| Parameter                  | Maximum    |
| -------------------------- | ---------- |
| Messages per queue trial   | 1,000      |
| Consumer workers           | 16         |
| Queue capacity             | 128        |
| Producer batch size        | 32         |
| Simulated processing delay | 50 ms      |
| Trial timeout              | 30 seconds |

The default experiments use 120 messages and a queue capacity of 16.

### **10.7 Actual producer implementation**

```python
async def producer():
    nonlocal peak, blocked

    for base in range(0, n, batch):
        await asyncio.sleep(.0005)

        for i in range(base, min(base + batch, n)):
            t = time.perf_counter()

            if q.full():
                blocked += 1

            await q.put((frame(i), t))

            peak = max(peak, q.qsize())

            admission.append(
                time.perf_counter() - t
            )

    for _ in range(workers):
        await q.put(None)
```

The half-millisecond sleep represents simulated fixed publication overhead per batch.

It is not measured network, broker or storage overhead.

### **10.8 Actual consumer fault model**

The implementation injects two deterministic fault classes:

| Condition                                             | Simulated behavior                                           |
| ----------------------------------------------------- | ------------------------------------------------------------ |
| Message ID divisible by 17                            | Poison message, dead-letter after three attempts             |
| Message ID divisible by 11, excluding poison messages | First effect succeeds, acknowledgement is lost, retry occurs |

The relevant processing logic:

```python
for attempt in range(3):
    deliveries += 1

    await asyncio.sleep(delay)

    if faults and i % 17 == 0:
        if attempt == 2:
            dead.add(i)
            break

        retries += 1
        continue

    if i in effects:
        duplicates += 1
    else:
        effects.add(i)

    if faults and i % 11 == 0 and attempt == 0:
        retries += 1
        continue

    break
```

The effect set is in-memory and single-event-loop owned.

Retries occur inside the same consumer invocation rather than through a real broker redelivery protocol.

### **10.9 Structured concurrency and timeout**

```python
try:
    async with asyncio.timeout(timeout):
        async with asyncio.TaskGroup() as g:
            g.create_task(producer())

            for _ in range(workers):
                g.create_task(consumer())

except TimeoutError:
    return {
        "status": "timeout",
        "completed": len(completed),
        "effects": len(effects),
        "dead": len(dead)
    }
```

The task group provides cooperative cancellation and ownership of producer and consumer tasks.

Unexpected non-timeout exceptions currently propagate rather than being converted into comprehensive structured failure reports.

### **10.10 Independent correctness accounting**

For 120 messages without injected faults:

\\[ Checksum=\sum\_{i=0}^{119}i =\frac{119(120)}{2} =7140 \\]

With poison messages:

\\[ Dead=\\{0,17,34,51,68,85,102,119\\} \\]

\\[ \sum Dead=476 \\]

Expected effect checksum:

\\[ 7140-476=6664 \\]

Expected accounting:

| Counter                      | Expected |
| ---------------------------- | -------- |
| Original messages            | 120      |
| Unique effects               | 112      |
| Dead-lettered messages       | 8        |
| Duplicate effects suppressed | 10       |
| Retry attempts               | 26       |
| Total delivery attempts      | 146      |
| Effect checksum              | 6,664    |

The actual fault experiments produced these expected values.

## **11. Actual messaging performance experiments**

### **11.1 Experimental configuration**

Fifteen actual Python asynchronous queue trials were executed.

Each configuration was repeated three times.

| Case | Workers | Batch | Simulated service | Faults |
| ---- | ------- | ----- | ----------------- | ------ |
| A    | 1       | 1     | 1 ms              | No     |
| B    | 4       | 1     | 1 ms              | No     |
| C    | 4       | 16    | 1 ms              | No     |
| D    | 2       | 16    | 5 ms              | No     |
| E    | 2       | 16    | 1 ms              | Yes    |

All configurations used 120 original messages and a bounded queue capacity of 16.

Executed queue trials

# **15**

Original messages processed

# **1,800**

Unique simulated effects

# **1,776**

Actual distributed broker trials

# **0**

### **11.2 Actual goodput**

Goodput measures unique successful simulated effects per elapsed second.

| Case | Trial 1 | Trial 2 | Trial 3 | Median  |
| ---- | ------- | ------- | ------- | ------- |
| A    | 803.3   | 785.3   | 805.1   | 803.3   |
| B    | 778.6   | 816.8   | 805.7   | 805.7   |
| C    | 3,069.8 | 2,993.8 | 3,159.7 | 3,069.8 |
| D    | 378.5   | 376.9   | 374.7   | 376.9   |
| E    | 1,192.6 | 1,215.2 | 1,164.1 | 1,192.6 |

08501.7K2.6K3.4KA · 1 workerB · 4 workersC · batch 16D · slow consumerE · retries

These are measured Python pipeline results with simulated processing delays, not Kafka, RabbitMQ or Azure Service Bus throughput.

### **11.3 Why additional consumers did not improve case B**

Comparing A and B:

\\[ Speedup=\frac{805.7}{803.3}\approx1.003 \\]

Four workers produced almost no median improvement over one worker.

The producer introduces a simulated fixed delay before each individual message when batch size is one. This limits the offered workload.

Both cases recorded a maximum queue depth of one in their first trial.

The result demonstrates an important principle: increasing consumer concurrency cannot improve throughput when publication is the limiting stage.

### **11.4 Batching improvement**

Comparing B and C:

\\[ Speedup=\frac{3069.8}{805.7}\approx3.81 \\]

Both cases use four consumers. The main configured difference is producer batch size.

Case C amortizes simulated publication overhead across groups of 16 messages.

This allows the consumers to receive enough work to utilize their available concurrency.

The result is specific to the synthetic publication-cost model.

### **11.5 Actual tail latency**

Median of the three individual trial p99 measurements:

| Case | Median trial p99 |
| ---- | ---------------- |
| A    | 2.179 ms         |
| B    | 1.954 ms         |
| C    | 7.643 ms         |
| D    | 53.561 ms        |
| E    | 17.216 ms        |

0 ms15 ms30 ms45 ms60 msABCDE

Case C achieves higher goodput than B but also increases queue residence time.

This is a classic throughput-versus-latency trade-off.

### **11.6 Actual backpressure evidence**

First trial from each configuration:

| Case | Peak queued messages | Full-queue admission events |
| ---- | -------------------- | --------------------------- |
| A    | 1                    | 0                           |
| B    | 1                    | 0                           |
| C    | 16                   | 25                          |
| D    | 16                   | 51                          |
| E    | 16                   | 62                          |

020406080ABCDE

The full-queue counter records occasions when the producer observes a full queue immediately before calling `put`.

It does not measure the number of broker flow-control events or the total blocked duration.

The report separately records producer admission latency.

### **11.7 Slow-consumer analysis**

Case D uses two consumers with a simulated 5 ms processing delay.

Idealized processing capacity:

\\[ \mu=\frac{2}{0.005}=400/s \\]

Actual median goodput:

\\[ 376.9/s \\]

Observed ratio to this simplified bound:

\\[ \frac{376.9}{400}\approx94.2\\% \\]

The difference includes interpreter execution, event-loop scheduling, queue handling and other measurement overhead.

It is not a measurement of operating-system scheduling efficiency in isolation.

### **11.8 Actual fault experiment**

Original messages per trial

# **120**

Total delivery attempts

# **146**

● 112 unique effects● 8 dead-lettered

Duplicate effects suppressed

# **10**

Retry attempts

# **26**

Expected checksum

# **6,664**

Actual checksum

# **6,664**

All three fault trials produced the same correctness accounting.

### **11.9 Retry amplification**

\\[ Amplification=\frac{146}{120}=1.2167 \\]

The fault workload requires approximately 21.7% more processing attempts than its original message count.

A production retry storm can be substantially worse when failures affect large correlated portions of the workload.

### **11.10 Measurement boundaries**

| Metric             | Actual interpretation                                   |
| ------------------ | ------------------------------------------------------- |
| Goodput            | Unique successful in-memory effects per second          |
| Throughput         | Terminally handled original messages per second         |
| Admission          | Time spent submitting an item to the queue              |
| Queue latency      | Time from submission start to consumer processing start |
| Service            | Consumer handling, including simulated retries          |
| End-to-end latency | Submission start to local terminal handling             |
| ACK bookkeeping    | Local timing overhead after processing                  |
| Peak queue depth   | Observed maximum buffered data items                    |
| Payload bytes      | Original 72-byte message bodies                         |
| Process resources  | Whole Python process interval                           |

The latency measurements exclude the simulated batch formation sleep before submission.

The local ACK bookkeeping metric is not a broker acknowledgement latency.

The experiments use short, fixed-order trials without a controlled open-loop arrival process or statistical confidence intervals.

## **12. Actual durable messaging experiment using BankDDS**

### **12.1 Reusing Lesson 57's implementation**

The actual BankDDS v0.13 source archive was available.

Its `messaging.py` implements a persistent single-SQLite broker with:

- Logical partitions.
- Unique publication identities.
- Ordered offsets.
- Consumer-group checkpoints.
- Ownership epochs.
- Poll and acknowledgement operations.
- Bounded rejection and dead-letter behavior.
- CDC publication progress.

The new BankPerf experiment uses this original implementation without modifying its source.

### **12.2 Broker storage schema**

Representative actual inherited schema:

```sql
CREATE TABLE messages
(
    p INTEGER,
    o INTEGER,
    id TEXT UNIQUE,
    k TEXT,
    body TEXT,
    PRIMARY KEY (p, o)
);

CREATE TABLE groups
(
    g TEXT,
    p INTEGER,
    next INTEGER,
    epoch INTEGER,
    attempts INTEGER,
    PRIMARY KEY (g, p)
);
```

The inherited transaction helper uses SQLite transactions with `PRAGMA synchronous=FULL` and `BEGIN IMMEDIATE`.

This provides actual local transactional storage behavior under SQLite and filesystem guarantees.

It does not provide distributed replication or consensus.

### **12.3 Actual durable experiment architecture**

The effect receipts are stored in a separate SQLite database.

### **12.4 Durable receipt implementation**

```python
with sqlite3.connect(effects) as c:
    c.execute(
        "CREATE TABLE effects("
        "id INTEGER PRIMARY KEY)"
    )
```

For each original delivery:

```python
with sqlite3.connect(effects) as c:
    c.execute(
        "INSERT INTO effects VALUES(?)",
        (i,)
    )
```

For an injected lost acknowledgement:

```python
b = Broker(path, 1)
epoch = b.claim("g", 0)

assert b.poll("g", 0, epoch) == m

with sqlite3.connect(effects) as c:
    duplicates += int(
        c.execute(
            "INSERT OR IGNORE INTO effects VALUES(?)",
            (i,)
        ).rowcount == 0
    )
```

The unique primary key prevents duplicate receipt insertion.

This is a minimal durable effect model, not a complete double-entry ledger transaction.

### **12.5 Actual acknowledgement ownership**

The inherited broker validates the consumer epoch and current delivery before advancing its checkpoint.

Conceptually:

```python
def ack(self, group, message, epoch):
    with tx(self.path) as connection:
        self._current(
            connection,
            group,
            message,
            epoch
        )

        self._advance(
            connection,
            group,
            message.partition
        )
```

A new ownership claim increments the epoch.

An acknowledgement from a previous epoch is rejected. The new regression suite explicitly tested this behavior.

### **12.6 Actual durable results**

Published messages

# **60**

Durable unique receipts

# **60**

Duplicate receipts prevented

# **6**

Final durable checkpoint

# **60**

Actual checksum

# **1,770**

Total elapsed time

# **1.269 s**

Expected checksum:

\\[ \sum\_{i=0}^{59}i=\frac{59(60)}{2}=1770 \\]

The durable receipt count and checksum matched the expected values.

### **12.7 Actual durable latency**

| Operation                       | Mean      | p50       | p95       | p99       |
| ------------------------------- | --------- | --------- | --------- | --------- |
| Publish                         | 4.605 ms  | 4.073 ms  | 7.915 ms  | 9.498 ms  |
| Poll through processing and ACK | 16.480 ms | 15.433 ms | 28.084 ms | 30.962 ms |
| ACK transaction                 | 5.872 ms  | 5.796 ms  | 10.734 ms | 15.574 ms |

Mean

p99

0 ms9 ms18 ms27 ms36 msPublishProcess + ACKACK

The processing interval includes acknowledgement time, so these columns must not be added together as independent latency components.

### **12.8 Durable workflow goodput**

\\[ X=\frac{60}{1.268937}\approx47.28 \\]

Approximately 47.3 unique durable receipts per second across the complete publication-and-consumption experiment.

This includes sequential SQLite transactions and simulated lost-acknowledgement recovery.

It is not a benchmark of Kafka, RabbitMQ, Azure Service Bus or production database throughput.

### **12.9 What was actually demonstrated**

| Property                              | Evidence                                 |
| ------------------------------------- | ---------------------------------------- |
| Persistent publication                | Actual SQLite transactions               |
| Ordered single-partition consumption  | Actual validated offsets                 |
| Durable unique receipts               | Actual SQLite uniqueness constraint      |
| Lost-ACK recovery                     | Injected scenario with actual redelivery |
| Stale-owner rejection                 | Executed regression                      |
| Final checkpoint                      | Actual broker state                      |
| Distributed replication               | Not tested                               |
| Process crash recovery                | Not tested                               |
| Physical power-loss durability        | Not tested                               |
| Multi-partition concurrent throughput | Not tested                               |

Reopening a broker object and its database connections is not equivalent to killing a process or interrupting storage power.

### **12.10 Complete regression evidence**

Inherited baseline:

```plaintext
----------------------------------------------------------------------
Ran 113 tests in 17.243s

OK
```

Complete final regression:

```plaintext
----------------------------------------------------------------------
Ran 125 tests in 18.192s

OK
```

| New test            | Verified behavior                            |
| ------------------- | -------------------------------------------- |
| `test_frame`        | Deterministic framing                        |
| `test_corrupt`      | Corrupted payload rejection                  |
| `test_bounds`       | Invalid configuration rejection              |
| `test_checksum`     | Independent effect checksum                  |
| `test_capacity`     | Bounded queue occupancy                      |
| `test_backpressure` | Full-queue producer admission                |
| `test_order`        | Single-worker completion order               |
| `test_faults`       | Retry, duplicate and poison accounting       |
| `test_timeout`      | Cooperative timeout handling                 |
| `test_durable`      | Persistent receipt and checkpoint validation |
| `test_ownership`    | Stale acknowledgement rejection              |
| `test_capability`   | Mocked unavailable managed runtime           |

**Complete regression passed**

**125/125**

113 inherited tests12 new tests

Actual supporting files: Structured measurements · Inherited baseline · Complete regression · Reproduction instructions.

## **13. Managed implementation, observability and practical laboratories**

### **13.1 Actual C# Channel laboratory**

The downloadable `MessagingLab` project targets .NET 8 and has no external NuGet package dependencies.

Its bounded-channel architecture:

Actual project implementation, formatted for readability:

```csharp
using System.Threading.Channels;
using System.Diagnostics;
using System.Text.Json;
using System.Collections.Concurrent;

const int n = 120;

using var deadline =
    new CancellationTokenSource(
        TimeSpan.FromSeconds(10));

var ct = deadline.Token;

var q = Channel.CreateBounded<(int Id, long Start)>(
    new BoundedChannelOptions(16)
    {
        FullMode = BoundedChannelFullMode.Wait,
        SingleWriter = true
    });

var effects =
    new ConcurrentDictionary<int, byte>();

var samples =
    new ConcurrentBag<double>();

long allocated =
    GC.GetTotalAllocatedBytes(true);

var sw = Stopwatch.StartNew();

async Task Produce()
{
    try
    {
        for (int i = 0; i < n; i++)
        {
            await q.Writer.WriteAsync(
                (i, Stopwatch.GetTimestamp()),
                ct);
        }
    }
    finally
    {
        q.Writer.TryComplete();
    }
}

async Task Consume()
{
    await foreach (
        var item in q.Reader.ReadAllAsync(ct))
    {
        await Task.Delay(1, ct);

        if (!effects.TryAdd(item.Id, 0))
        {
            throw new InvalidDataException();
        }

        samples.Add(
            Stopwatch.GetElapsedTime(item.Start)
                .TotalMilliseconds);
    }
}

try
{
    await Task.WhenAll(
        Enumerable.Range(0, 4)
            .Select(_ => Consume())
            .Append(Produce()));

    sw.Stop();

    if (effects.Count != n ||
        effects.Keys.Sum() != 7140)
    {
        throw new InvalidDataException();
    }

    Console.WriteLine(
        JsonSerializer.Serialize(new
        {
            status = "ok",
            effects = effects.Count,
            checksum = effects.Keys.Sum(),
            elapsed_s = sw.Elapsed.TotalSeconds,
            allocated_bytes =
                GC.GetTotalAllocatedBytes(true)
                - allocated,
            latency_ms = samples
        }));
}
catch (Exception e)
{
    Console.WriteLine(
        JsonSerializer.Serialize(new
        {
            status = "failure",
            error = e.GetType().Name
        }));

    Environment.ExitCode = 1;
}
```

Expected source-derived results:

| Property           | Expected                |
| ------------------ | ----------------------- |
| Original messages  | 120                     |
| Unique effects     | 120                     |
| Checksum           | 7,140                   |
| Channel capacity   | 16                      |
| Consumers          | 4                       |
| Managed allocation | Unknown until execution |
| Throughput         | Unknown until execution |

The C# project was not compiled or executed because no dotnet executable was available.

### **13.2 Representative Kafka producer**

The following is an integration example, separate from the executed Python laboratory.

```csharp
using Confluent.Kafka;

var config = new ProducerConfig
{
    BootstrapServers = "127.0.0.1:9092",
    Acks = Acks.All,
    EnableIdempotence = true,
    LingerMs = 5,
    BatchSize = 65536,
    CompressionType = CompressionType.Lz4,
    MessageTimeoutMs = 10000
};

using var producer =
    new ProducerBuilder<string, string>(config)
        .Build();

using var deadline =
    new CancellationTokenSource(
        TimeSpan.FromSeconds(30));

foreach (var batch in Enumerable.Range(0, 120)
             .Chunk(16))
{
    var tasks = batch.Select(i =>
        producer.ProduceAsync(
            "bankperf-payments",
            new Message<string, string>
            {
                Key = $"account-{i % 8}",
                Value = $"payment-{i}"
            },
            deadline.Token));

    var results = await Task.WhenAll(tasks);

    foreach (var result in results)
    {
        Console.WriteLine(
            result.TopicPartitionOffset);
    }
}
```

The application limits outstanding publication tasks to 16 per batch.

The producer's own internal batching and buffering remain separate.

Cancelling the application's wait does not necessarily prove that a record was not published.

### **13.3 Representative Kafka consumer**

```csharp
var config = new ConsumerConfig
{
    BootstrapServers = "127.0.0.1:9092",
    GroupId = "bankperf-consumers",
    EnableAutoCommit = false,
    AutoOffsetReset = AutoOffsetReset.Earliest
};

using var consumer =
    new ConsumerBuilder<string, string>(config)
        .Build();

consumer.Subscribe("bankperf-payments");

try
{
    while (!stoppingToken.IsCancellationRequested)
    {
        var record =
            consumer.Consume(stoppingToken);

        await ApplyIdempotentlyAsync(
            record.Message.Value,
            stoppingToken);

        consumer.Commit(record);
    }
}
catch (OperationCanceledException)
    when (stoppingToken.IsCancellationRequested)
{
}
finally
{
    consumer.Close();
}
```

This illustrative sequential implementation simplifies offset ownership.

Committing every message can be expensive. A production batched commit strategy must preserve contiguous completion and handle partition revocation correctly.

`ApplyIdempotentlyAsync` represents the application's durable transactional handler and is not supplied by Kafka.

### **13.4 Representative RabbitMQ consumer**

Illustrative RabbitMQ .NET client 7.x-style API:

```csharp
using RabbitMQ.Client;
using RabbitMQ.Client.Events;

var factory = new ConnectionFactory
{
    HostName = "localhost"
};

await using var connection =
    await factory.CreateConnectionAsync();

await using var channel =
    await connection.CreateChannelAsync();

await channel.BasicQosAsync(
    prefetchSize: 0,
    prefetchCount: 16,
    global: false);

var consumer =
    new AsyncEventingBasicConsumer(channel);

consumer.ReceivedAsync += async (_, args) =>
{
    byte[] payload = args.Body.ToArray();

    try
    {
        await ApplyIdempotentlyAsync(
            payload,
            stoppingToken);

        await channel.BasicAckAsync(
            args.DeliveryTag,
            multiple: false);
    }
    catch (PermanentMessageException)
    {
        await channel.BasicNackAsync(
            args.DeliveryTag,
            multiple: false,
            requeue: false);
    }
};

await channel.BasicConsumeAsync(
    queue: "bankperf-payments",
    autoAck: false,
    consumer: consumer);
```

This fragment assumes a provisioned disposable queue, configured dead-letter routing and application-owned lifetime management.

A complete production implementation must additionally handle transient failures, connection recovery, shutdown, settlement errors and channel concurrency.

The message body is copied before asynchronous processing to establish explicit payload ownership.

### **13.5 Representative Azure Service Bus processor**

```csharp
using Azure.Messaging.ServiceBus;

await using var client =
    new ServiceBusClient(connectionString);

await using var processor =
    client.CreateProcessor(
        "payments",
        new ServiceBusProcessorOptions
        {
            AutoCompleteMessages = false,
            MaxConcurrentCalls = 8,
            PrefetchCount = 16,
            MaxAutoLockRenewalDuration =
                TimeSpan.FromMinutes(2)
        });

processor.ProcessMessageAsync += async args =>
{
    await ApplyIdempotentlyAsync(
        args.Message.MessageId,
        args.Message.Body,
        args.CancellationToken);

    await args.CompleteMessageAsync(
        args.Message,
        args.CancellationToken);
};

processor.ProcessErrorAsync += args =>
{
    Console.Error.WriteLine(
        args.Exception.GetType().Name);

    return Task.CompletedTask;
};

await processor.StartProcessingAsync(
    stoppingToken);
```

The application must stop and dispose the processor using an appropriate shutdown budget.

The Kafka, RabbitMQ and Service Bus fragments above are uncompiled integration examples. They are not claimed as working broker integrations within the tested BankPerf package.

### **13.6 Messaging observability architecture**

### **13.7 Essential producer metrics**

| Metric              | Diagnostic purpose                |
| ------------------- | --------------------------------- |
| Publication rate    | Offered broker workload           |
| Publication latency | Acceptance and confirmation delay |
| Batch size          | Batching efficiency               |
| Buffer occupancy    | Producer-side saturation          |
| Buffer wait time    | Producer backpressure             |
| Retry rate          | Delivery instability              |
| Error rate          | Publication failures              |
| Compression ratio   | Bandwidth and CPU trade-off       |

### **13.8 Kafka broker metrics**

Representative metric families:

| Metric family                | Investigation                    |
| ---------------------------- | -------------------------------- |
| BytesInPerSec                | Producer traffic                 |
| BytesOutPerSec               | Consumer and replication traffic |
| MessagesInPerSec             | Message arrival rate             |
| UnderReplicatedPartitions    | Replication health               |
| OfflinePartitionsCount       | Partition availability           |
| RequestQueueSize             | Broker queueing                  |
| RequestHandlerAvgIdlePercent | Request-handler capacity         |
| Produce request latency      | Publication performance          |
| Fetch request latency        | Consumption performance          |
| Consumer lag                 | Group progress                   |

Exact JMX names and available metrics vary by Kafka version and exporter.

### **13.9 RabbitMQ metrics**

| Metric                  | Investigation                 |
| ----------------------- | ----------------------------- |
| Messages ready          | Buffered work                 |
| Messages unacknowledged | Outstanding deliveries        |
| Publish rate            | Incoming workload             |
| Deliver rate            | Consumer delivery capacity    |
| Acknowledge rate        | Completion rate               |
| Redelivery rate         | Retry or consumer instability |
| Consumer capacity       | Delivery utilization          |
| Memory alarm            | Broker memory protection      |
| Disk alarm              | Storage protection            |

### **13.10 Azure Service Bus metrics**

Monitor active messages, dead-lettered messages, incoming and outgoing messages, successful requests, throttled requests, server errors and applicable namespace resource utilization.

Application-side message age, lock-loss frequency, settlement latency and unique business goodput remain essential even when service metrics appear healthy.

### **13.11 Consumer lag versus message age**

For a Kafka partition:

\\[ Lag=EndOffset-CommittedOffset \\]

But offset lag is not directly a time measurement.

A partition containing 10,000 small records may drain faster than another containing 1,000 expensive records.

Track oldest outstanding message age and estimated recovery time alongside offset lag.

### **13.12 Distributed tracing**

Representative trace:

```plaintext
payment.request
 ├── database.commit
 ├── outbox.publish
 │    └── broker.send
 └── consumer.process
      ├── inbox.check
      ├── database.transaction
      ├── cache.invalidate
      └── broker.settle
```

Asynchronous traces may require span links rather than a simple parent-child relationship, particularly when batching, fan-out or delayed consumption occurs.

Do not place sensitive account data or full payment payloads in trace attributes.

### **13.13 Runtime diagnostics**

```bash
dotnet-counters monitor \
  --process-id <PID> \
  --counters System.Runtime
```

```bash
dotnet-trace collect \
  --process-id <PID> \
  --duration 00:00:30
```

Investigate:

- Managed allocation rate.
- GC collections and pause behavior.
- Thread-pool queue length.
- Thread count.
- CPU utilization.
- Exception rate.
- Outstanding asynchronous work.

These diagnostic tools were unavailable in the current environment.

### **13.14 Operating-system diagnostics**

```bash
pidstat -p <PID> 1

iostat -xz 1

vmstat 1

ss -tinp
```

For Kafka, distinguish page-cache behavior from actual physical storage demand.

For RabbitMQ, investigate broker memory, disk pressure and Erlang scheduler behavior.

For consumers, correlate CPU, context switching, network queues and database connection-pool waits.

### **13.15 Lab A — reproduce BankPerf v0.12**

```bash
unzip bankperf_v12.zip -d bankperf_v12

cd bankperf_v12

python -m unittest discover -v

python messaging_lab.py > messaging-local.json
```

Python 3.11 or later is required for the structured concurrency APIs used by the new implementation.

### **13.16 Lab B — queue-capacity experiment**

```python
import asyncio
from messaging_lab import pipeline

for capacity in [1, 4, 16, 64]:
    result = asyncio.run(
        pipeline(
            n=120,
            workers=2,
            capacity=capacity,
            batch=16,
            delay=.005
        )
    )

    print(
        capacity,
        result["goodput"],
        result["peak"],
        result["blocked"],
        result["latency"]
    )
```

Expected qualitative behavior:

- Small queues apply earlier producer backpressure.
- Larger queues can increase residence time.
- Consumer processing capacity remains the primary throughput bound when consumers are saturated.

This extended capacity sweep is proposed, not executed as part of the recorded benchmark matrix.

### **13.17 Lab C — durable recovery**

```python
from messaging_lab import durable

result = durable(60)

assert result["effects"] == 60
assert result["duplicates"] == 6
assert result["checkpoint"] == 60
assert result["checksum"] == 1770

print(result)
```

This reproduces the actual local durable experiment.

### **13.18 Lab D — managed validation**

On a compatible development machine:

```bash
dotnet --info

dotnet --list-sdks

dotnet --list-runtimes
```

Validate inherited projects before claiming compatibility:

```bash
for project in \
    RuntimeLab GcLab AsyncLab HttpLab \
    EfLab AdoLab RedisLab MessagingLab
do
    dotnet build "$project" -c Release || exit 1
done
```

Execute the new managed laboratory:

```bash
dotnet run \
  --project MessagingLab \
  -c Release
```

All eight managed projects remain unverified in the current environment.

### **13.19 Lab E — actual Kafka performance**

On a separately provisioned disposable Kafka environment:

```bash
bin/kafka-topics.sh \
  --bootstrap-server 127.0.0.1:9092 \
  --create \
  --topic bankperf-payments \
  --partitions 4 \
  --replication-factor 1
```

```bash
bin/kafka-producer-perf-test.sh \
  --topic bankperf-payments \
  --num-records 10000 \
  --record-size 256 \
  --throughput 2000 \
  --producer-props \
    bootstrap.servers=127.0.0.1:9092 \
    acks=all \
    linger.ms=5
```

A replication factor of one is suitable only for an isolated single-broker educational experiment. It does not validate replicated durability.

Compare batch size, compression, partition count, producer concurrency and acknowledgement configuration.

Use a separate deterministic validation client for correctness accounting.

### **13.20 Lab F — BenchmarkDotNet channel comparison**

```csharp
using BenchmarkDotNet.Attributes;
using System.Threading.Channels;

[MemoryDiagnoser]
public class ChannelBenchmarks
{
    [Params(16, 128, 1024)]
    public int Capacity { get; set; }

    [Benchmark]
    public async Task<int> TransferMessages()
    {
        var channel =
            Channel.CreateBounded<int>(Capacity);

        async Task Produce()
        {
            for (int i = 0; i < 1000; i++)
            {
                await channel.Writer.WriteAsync(i);
            }

            channel.Writer.Complete();
        }

        async Task<int> Consume()
        {
            int checksum = 0;

            await foreach (
                int i in channel.Reader.ReadAllAsync())
            {
                checksum += i;
            }

            return checksum;
        }

        var producer = Produce();
        var consumer = Consume();

        await Task.WhenAll(producer, consumer);

        int result = await consumer;

        if (result != 499500)
        {
            throw new InvalidDataException();
        }

        return result;
    }
}
```

This measures an entire in-process pipeline invocation, including channel creation.

It does not measure distributed broker performance.

The BenchmarkDotNet example was not compiled or executed.

## **14. Enterprise banking messaging performance engineering**

### **14.1 Payment processing architecture**

The authoritative payment transaction establishes the financial result.

Messaging distributes the consequences of that result to downstream systems.

### **14.2 Payment event contract**

```json
{
  "eventId": "payment-event-10001",
  "eventType": "PaymentCompleted",
  "schemaVersion": 1,
  "operationId": "payment-10001",
  "accountId": "account-1001",
  "accountVersion": 42,
  "amountMinor": 12500,
  "currency": "SGD",
  "occurredAtUtc": "2026-12-29T02:00:00Z"
}
```

The contract should define identity, schema evolution, monetary precision, ordering scope and event-time semantics.

The message itself does not replace the authoritative ledger record.

### **14.3 Consumer database exhaustion**

Suppose a settlement service receives 5,000 messages/s.

Mean database connection holding time is 40 ms.

\\[ L=5000(0.04)=200 \\]

If only 100 database connections are available to settlement consumers, the simplified lease-capacity bound is:

\\[ \mu=\frac{100}{0.04}=2500/s \\]

The backlog grows at approximately 2,500 messages/s if all incoming work requires one lease and no other resource is more restrictive.

### **14.4 Interactive banking backlog capacity model**

### **Consumer capacity and backlog recovery**

Incoming messages/s

**5,000**

Consumer concurrency

**100**

Database connection budget

**100**

Mean service and lease time

**40 ms**

Existing backlog

**600,000**

Modeled processing capacity

# **2,500/s**

Backlog growth

# **2,500/s**

Recovery time

# **Cannot drain**

Offered utilization

# **200.0%**

Model recovery with spare capacityReset baselineIllustrative capacity model assuming one connection held for the entire service interval. Excludes retries, database CPU saturation, lock contention, broker limits and workload variability.

### **14.5 Settlement pipeline isolation**

Separate workload budgets for:

| Workload              | Performance objective          |
| --------------------- | ------------------------------ |
| Real-time payments    | Low tail latency               |
| Settlement processing | Predictable durable throughput |
| Reconciliation        | High-volume batch processing   |
| Fraud detection       | Low event age                  |
| Notifications         | Independent failure isolation  |
| Historical replay     | Bounded resource consumption   |

A historical replay must not exhaust the connection pool needed for real-time payments.

### **14.6 Hot partition analysis**

Suppose a four-partition topic receives 10,000 messages/s.

| Partition | Arrival rate | Capacity | Utilization |
| --------- | ------------ | -------- | ----------- |
| 0         | 6,000/s      | 3,000/s  | 200%        |
| 1         | 1,500/s      | 3,000/s  | 50%         |
| 2         | 1,500/s      | 3,000/s  | 50%         |
| 3         | 1,000/s      | 3,000/s  | 33%         |

Incoming messages/s

Processing capacity/s

02K4K6K8KP0P1P2P3

Aggregate capacity exceeds aggregate arrival rate, but partition zero still accumulates backlog.

Partition-level telemetry is therefore essential.

Adding partitions may not resolve a single hot key without changing its routing or processing model.

### **14.7 Financial replay**

Replay is a normal event-streaming capability but must not automatically repeat financial effects.

A replay-safe architecture distinguishes:

- Rebuilding read projections.
- Recomputing analytics.
- Reconstructing fraud features.
- Reissuing external notifications.
- Executing authoritative financial commands.

The last two may create external side effects and require explicit replay policies.

### **14.8 Financial reconciliation**

For a completed batch, compare:

\\[ PublishedEvents \\]

\\[ ConsumedUniqueEvents \\]

\\[ CommittedBusinessEffects \\]

\\[ PendingEvents+QuarantinedEvents \\]

These counts must be interpreted within the same identity scope and observation watermark.

Counting broker acknowledgements alone cannot prove financial reconciliation.

### **14.9 Security and governance**

Banking messaging systems should implement least-privilege publication and consumption, encrypted transport, managed secrets, schema validation, data minimization, retention policies and tamper-evident business audit records.

Dead-letter queues require equivalent data protection because they may contain sensitive payloads and failure metadata.

## **15. Production runbooks, architecture decisions and technical debt**

### **15.1 Runbook — consumer lag incident**

| Step | Investigation                                            |
| ---- | -------------------------------------------------------- |
| 1    | Determine affected topics, queues, groups and partitions |
| 2    | Measure incoming rate and unique-effect goodput          |
| 3    | Calculate backlog growth and oldest message age          |
| 4    | Inspect consumer CPU, GC and thread-pool activity        |
| 5    | Inspect database connection-pool waits                   |
| 6    | Inspect downstream service latency                       |
| 7    | Identify hot partitions and poison messages              |
| 8    | Inspect retries and redeliveries                         |
| 9    | Apply bounded scaling or workload isolation              |
| 10   | Verify backlog recovery and financial reconciliation     |

### **15.2 Diagnostic decision tree**

### **15.3 Runbook — producer latency**

| Evidence                  | Potential cause                          |
| ------------------------- | ---------------------------------------- |
| Producer buffer full      | Publication capacity exhausted           |
| Batch formation time high | Linger or sparse traffic                 |
| Broker request queue high | Broker CPU or request-handler saturation |
| Replication delay high    | Follower or network bottleneck           |
| Disk alarm                | Broker storage protection                |
| Confirmation timeouts     | Broker, network or durability delay      |
| Client GC pressure        | Payload allocation or buffering          |

Increasing the timeout may hide the symptom while allowing outstanding work to accumulate.

### **15.4 Runbook — retry storm**

1. Identify transient versus permanent failures.
2. Protect the authoritative database and downstream services.
3. Restrict concurrent retries.
4. Introduce bounded delayed retry where supported.
5. Quarantine poison messages.
6. Resolve uncertain financial outcomes by durable operation identity.
7. Restore traffic gradually and verify unique-effect goodput.

### **15.5 Runbook — broker failover**

Do not assume that failover preserves every acknowledged operation unless the actual service contract and failure conditions establish that guarantee.

### **15.6 Engineering decision matrix**

| Requirement                    | Candidate approach                 | Main trade-off                         |
| ------------------------------ | ---------------------------------- | -------------------------------------- |
| Large-scale event streaming    | Kafka or Event Hubs                | Partition and retention management     |
| Complex message routing        | RabbitMQ                           | Routing and queue resource costs       |
| Managed enterprise workflows   | Azure Service Bus                  | Service limits and lock semantics      |
| Local asynchronous processing  | Bounded Channel                    | No independent durability              |
| Low-latency retained streams   | Redis Streams                      | Memory and persistence constraints     |
| Financial duplicate prevention | Transactional inbox                | Database transaction overhead          |
| Reliable event publication     | Transactional outbox               | Additional storage and publication lag |
| High publication throughput    | Batching                           | Formation latency                      |
| Reduced network usage          | Compression                        | CPU cost                               |
| Ordered account events         | Partition/session affinity         | Hot-key risk                           |
| Safe consumer recovery         | Durable checkpoint and idempotency | Coordination complexity                |
| Backlog recovery               | Spare downstream capacity          | Additional resource cost               |

### **15.7 Architecture decision records**

Continuing from ADR-PERF-175:

| ADR          | Decision                                                    |
| ------------ | ----------------------------------------------------------- |
| ADR-PERF-176 | Extend actual BankPerf v0.11                                |
| ADR-PERF-177 | Preserve all 83 inherited files                             |
| ADR-PERF-178 | Execute inherited baseline before implementation            |
| ADR-PERF-179 | Detect local broker and managed capabilities                |
| ADR-PERF-180 | Avoid contacting external brokers automatically             |
| ADR-PERF-181 | Use deterministic fixed-format messages                     |
| ADR-PERF-182 | Bound queue capacity and worker concurrency                 |
| ADR-PERF-183 | Model publication overhead explicitly                       |
| ADR-PERF-184 | Use structured asyncio task ownership                       |
| ADR-PERF-185 | Enforce cooperative trial deadlines                         |
| ADR-PERF-186 | Inject deterministic poison-message failures                |
| ADR-PERF-187 | Inject simulated lost acknowledgements                      |
| ADR-PERF-188 | Validate unique effects independently                       |
| ADR-PERF-189 | Separate throughput from goodput                            |
| ADR-PERF-190 | Reuse actual BankDDS messaging source                       |
| ADR-PERF-191 | Validate durable receipts using SQLite                      |
| ADR-PERF-192 | Test stale acknowledgement ownership                        |
| ADR-PERF-193 | Provide bounded managed Channel source                      |
| ADR-PERF-194 | Preserve unavailable broker and managed evidence boundaries |

### **15.8 Risk register**

| Risk                                  | Severity | Control                             |
| ------------------------------------- | -------- | ----------------------------------- |
| Duplicate payment                     | Critical | Durable operation identity          |
| Acknowledgement before commit         | Critical | Commit-before-settle                |
| Incorrect offset advancement          | Critical | Contiguous completion tracking      |
| Stale consumer ownership              | Critical | Epoch or fencing enforcement        |
| Uncontrolled replay                   | Critical | Explicit replay policy              |
| Sensitive message exposure            | Critical | Encryption and access controls      |
| Database pool exhaustion              | High     | Bounded consumer concurrency        |
| Retry storm                           | High     | Retry budgets and delayed retries   |
| Poison-message blockage               | High     | Quarantine and dead-letter handling |
| Hot partition                         | High     | Partition-level capacity analysis   |
| Excessive prefetch                    | High     | Memory and lock-duration budgets    |
| Unverified managed code               | High     | Compilation and integration testing |
| Misinterpreted synthetic measurements | High     | Explicit measurement boundaries     |

### **15.9 Technical debt**

Continuing from PERF-TD335:

| ID         | Outstanding capability                          |
| ---------- | ----------------------------------------------- |
| PERF-TD336 | Resolve inherited managed compilation           |
| PERF-TD337 | Compile and execute MessagingLab                |
| PERF-TD338 | Independently enumerate targeting packs         |
| PERF-TD339 | Validate actual Redis server integration        |
| PERF-TD340 | Provision isolated Kafka broker                 |
| PERF-TD341 | Provision isolated RabbitMQ broker              |
| PERF-TD342 | Establish Azure Service Bus test namespace      |
| PERF-TD343 | Automate broker lifecycle and cleanup           |
| PERF-TD344 | Implement actual Kafka client laboratory        |
| PERF-TD345 | Implement actual RabbitMQ client laboratory     |
| PERF-TD346 | Implement actual Service Bus client laboratory  |
| PERF-TD347 | Measure real publisher confirmation latency     |
| PERF-TD348 | Measure real consumer settlement latency        |
| PERF-TD349 | Add actual network framing experiments          |
| PERF-TD350 | Add compression workload comparison             |
| PERF-TD351 | Add replicated broker durability tests          |
| PERF-TD352 | Add process-crash injection                     |
| PERF-TD353 | Add multi-partition durable throughput          |
| PERF-TD354 | Add concurrent durable consumer ownership       |
| PERF-TD355 | Add durable poison-message experiment           |
| PERF-TD356 | Add delayed broker redelivery                   |
| PERF-TD357 | Add open-loop workload generation               |
| PERF-TD358 | Add independent backlog recovery phase          |
| PERF-TD359 | Separate admission from pure queue residence    |
| PERF-TD360 | Include batch formation in end-to-end latency   |
| PERF-TD361 | Add comprehensive structured failure reports    |
| PERF-TD362 | Add independent managed report validation       |
| PERF-TD363 | Add managed cancellation and failure regression |
| PERF-TD364 | Add randomized trial order and warm-up          |
| PERF-TD365 | Add statistically supported regression gates    |
| PERF-TD366 | Add upstream source checkout                    |
| PERF-TD367 | Add integrated financial ledger effects         |
| PERF-TD368 | Add broker telemetry correlation                |
| PERF-TD369 | Add managed GC and thread-pool measurements     |

### **15.10 Explicit implementation limitations and decisions**

The inherited-package extension, Python regression testing, bounded queue experiments and actual local durable messaging experiment were achieved.

The following limitations remain:

| Area                            | Actual limitation                                                 |
| ------------------------------- | ----------------------------------------------------------------- |
| Distributed brokers             | No discoverable local broker executables                          |
| Managed runtime                 | No discoverable dotnet executable                                 |
| Managed projects                | Eight projects remain uncompiled                                  |
| Managed allocation              | No actual measurements                                            |
| Kafka, RabbitMQ and Service Bus | No actual performance measurements                                |
| Queue transport                 | In-process asyncio queue                                          |
| Publication overhead            | Simulated timer delay                                             |
| Consumer processing             | Simulated timer delay                                             |
| Retry handling                  | Inline retry simulation                                           |
| Dead-letter handling            | In-memory set                                                     |
| Durable broker                  | Single local SQLite database                                      |
| Durable effects                 | Unique receipt rows, not ledger postings                          |
| Recovery                        | Broker-object reopen, not process crash                           |
| Replication                     | Not implemented or measured                                       |
| Backlog recovery                | Finite workload draining, not controlled ongoing-arrival recovery |
| Timing                          | Queue interval includes admission                                 |
| Acknowledgement timing          | Local bookkeeping or SQLite transaction, not network broker ACK   |
| Failure reporting               | Timeout structured; other exceptions can propagate                |
| Source investigation            | No upstream repository checkout                                   |
| Statistics                      | Three short fixed-order trials per configuration                  |

During implementation, the initial measurement-report attempt failed because the selected BankDDS files depended on additional inherited modules. I corrected this by including the original BankDDS Python sources in `dds_fixture/`, then successfully reran the experiments and complete regression suite.

I selected the message count, payload format, worker counts, batch sizes, simulated delays, fault-injection rules and .NET 8 target for educational reproducibility. These are not production configuration recommendations.

BankPerf v0.12 is therefore a tested local messaging performance and durable receipt laboratory, not a validated distributed messaging platform.

## **16. References, engineering summary and next milestone**

### **16.1 Technical references**

| Topic               | Reference                                                                                                                          |
| ------------------- | ---------------------------------------------------------------------------------------------------------------------------------- |
| Kafka documentation | [Apache Kafka](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                                                     |
| Kafka internals     | [Kafka source repository](https://github.com/apache/kafka?utm_source=chatgpt.com)                                                  |
| Kafka .NET client   | [Confluent .NET client documentation](https://docs.confluent.io/kafka-clients/dotnet/current/overview.html?utm_source=chatgpt.com) |
| RabbitMQ            | [RabbitMQ documentation](https://www.rabbitmq.com/docs?utm_source=chatgpt.com)                                                     |
| Publisher confirms  | [RabbitMQ confirms](https://www.rabbitmq.com/docs/confirms?utm_source=chatgpt.com)                                                 |
| Quorum queues       | [RabbitMQ quorum queues](https://www.rabbitmq.com/docs/quorum-queues?utm_source=chatgpt.com)                                       |
| Azure Service Bus   | [Microsoft Service Bus documentation](https://learn.microsoft.com/en-us/azure/service-bus-messaging/?utm_source=chatgpt.com)       |
| Azure Event Hubs    | [Microsoft Event Hubs documentation](https://learn.microsoft.com/en-us/azure/event-hubs/?utm_source=chatgpt.com)                   |
| Redis Streams       | [Redis Streams documentation](https://redis.io/docs/latest/develop/data-types/streams/?utm_source=chatgpt.com)                     |
| .NET Channels       | [System.Threading.Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels?utm_source=chatgpt.com)              |
| SQLite transactions | [SQLite transaction documentation](https://www.sqlite.org/lang_transaction.html?utm_source=chatgpt.com)                            |
| Distributed tracing | [OpenTelemetry](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                                             |

These references are provided for further investigation and were not live-verified during this lesson.

### **16.2 Essential engineering principles**

| Principle                                               | Engineering implication                       |
| ------------------------------------------------------- | --------------------------------------------- |
| Messaging redistributes work                            | It does not eliminate processing cost         |
| Publication is not business completion                  | Measure the complete lifecycle                |
| Batching amortizes overhead                             | Account for formation and queueing delay      |
| Consumer concurrency is bounded by downstream resources | Protect database connection pools             |
| FIFO delivery is not FIFO completion                    | Track ordering and progress explicitly        |
| Publisher confirms are not consumer acknowledgements    | Define both boundaries                        |
| Exactly-once semantics have a scope                     | Preserve external financial idempotency       |
| A lost ACK can cause redelivery                         | Commit durable receipts with business effects |
| Backpressure protects system stability                  | Bound every significant buffer                |
| Retries amplify resource demand                         | Use budgets and error classification          |
| Aggregate capacity can hide partition hotspots          | Measure individual partitions                 |
| Local durability is not distributed replication         | Maintain explicit evidence boundaries         |

### **16.3 BankPerf implementation evolution**

**BankPerf v0.1**

Lesson 59 — End-to-End Performance

10 tests

**BankPerf v0.2**

Lesson 60 — Operating System Performance

19 tests

**BankPerf v0.3**

Lesson 61 — CPU & Memory Performance

25 tests

**BankPerf v0.4**

Lesson 62 — Network Performance

35 tests

**BankPerf v0.5**

Lesson 63 — .NET Runtime & CLR Internals

46 tests

**BankPerf v0.6**

Lesson 64 — .NET Garbage Collection

60 tests

**BankPerf v0.7**

Lesson 65 — Async/Await & Thread Pool

73 tests

**BankPerf v0.8**

Lesson 66 — ASP.NET Core Performance

81 tests

**BankPerf v0.9**

Lesson 67 — EF Core Performance

90 tests

**BankPerf v0.10**

Lesson 68 — ADO.NET & Connection Pooling

100 tests

**BankPerf v0.11**

Lesson 69 — Redis Performance

113 tests

**BankPerf v0.12**

Lesson 70 — Messaging Performance

125 tests

**BankPerf v0.13 — Next**

API & Microservices Performance

### **16.4 Remaining Phase 05 roadmap**

| Lesson | Topic                              | BankPerf |
| ------ | ---------------------------------- | -------- |
| 71     | API & Microservices Performance    | v0.13    |
| 72     | Container & Kubernetes Performance | v0.14    |
| 73     | Distributed Tracing & Profiling    | v0.15    |
| 74     | End-to-End Performance Capstone    | v1.0     |

### **16.5 Master curriculum progress**

Overall curriculum coverage

# **67.31%**

70 of 104 lessons

Phase 05 coverage

# **75%**

12 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

12/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

34 lessons remaining. Curriculum coverage does not establish independently assessed mastery.

# **Next lesson — Lesson 71: API & Microservices Performance**

Lesson 71 integrates our application, database, Redis and messaging performance knowledge into a complete microservices request architecture.

### **Proposed BankPerf v0.13 architecture**

### **Complete Lesson 71 prompt**

Start Lesson 71 — API & Microservices Performance.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include API performance architecture, REST, gRPC, HTTP/1.1, HTTP/2, HTTP/3, QUIC, connection reuse, connection pooling, HTTP multiplexing, request framing, HPACK, QPACK, TLS, serialization, compression, streaming, pagination, request batching, API gateways, reverse proxies, load balancers and service meshes.

Include microservices execution architecture, synchronous service chains, asynchronous workflows, fan-out, fan-in, aggregation, orchestration, choreography, service discovery, client-side load balancing, server-side load balancing, dependency graphs, critical paths, partial failures and distributed resource ownership.

Include .NET HttpClient, IHttpClientFactory, SocketsHttpHandler, connection lifetime, DNS refresh, MaxConnectionsPerServer, HTTP/2 concurrent streams, response streaming, HttpCompletionOption, cancellation, timeout handling, absolute deadlines, deadline propagation, gRPC channels and asynchronous resource disposal.

Include resilience engineering, retries, exponential backoff, jitter, retry budgets, circuit breakers, bulkheads, concurrency limiters, rate limiters, token buckets, leaky buckets, load shedding, adaptive concurrency, backpressure, hedged requests, fallback, degraded responses, graceful shutdown and retry amplification.

Include mathematical models for sequential and parallel dependency latency, critical-path latency, fan-out tail amplification, Little's Law, queueing, connection demand, throughput, service utilization, retry amplification, availability composition, deadline budgets, load distribution, network bandwidth, serialization cost and resource saturation.

Correlate microservices performance with Lessons 59–70, including end-to-end measurement, operating-system scheduling, CPU caches, networking, CLR, GC, asynchronous execution, ASP.NET Core, EF Core, ADO.NET connection pooling, Redis caching and messaging performance.

Include enterprise banking API scenarios for payment initiation, account inquiry, fraud validation, transaction authorization, settlement orchestration, financial idempotency, unknown transaction outcomes, distributed transactions, outbox publication, reconciliation, cache failure, dependency overload and retry storms.

Implement BankPerf v0.12 to v0.13 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Carry forward unresolved managed compilation and execution limitations from Lessons 63–70, unavailable Redis server validation and unavailable distributed messaging broker validation.

Detect actual .NET SDK, runtime, targeting packs, HTTP tooling, container capabilities and diagnostic tools.

Implement a bounded microservices performance laboratory using actual local HTTP communication where supported. Include multiple local service endpoints, sequential dependency calls, parallel fan-out, bounded concurrency, deterministic responses, injected downstream latency, controlled transient failures, bounded retries, deadline propagation, circuit-breaker behavior, load shedding and graceful shutdown.

Distinguish actual local HTTP experiments from simulated dependency processing, external service behavior and unavailable managed execution.

Implement reproducible C# source using ASP.NET Core, HttpClient, SocketsHttpHandler and representative resilience mechanisms. Include appropriate gRPC examples where feasible.

Measure validated request counts, unique business effects, checksums, elapsed time, throughput, goodput, dependency latency, end-to-end latency percentiles, queueing, connection reuse, outstanding operations, retry counts, timeout counts, rejected requests, circuit-breaker transitions, process resources and managed allocation where supported.

Use bounded workloads, deterministic inputs, independent correctness validation, explicit deadlines, cancellation-safe ownership, structured failure reporting and controlled fault injection.

If managed execution is unavailable, execute the supported Python and local HTTP laboratories and provide reproducible managed source. Do not fabricate .NET, HTTP/2, HTTP/3, gRPC, TLS, distributed service or managed allocation measurements.

Implement meaningful regression tests covering configuration bounds, deterministic responses, checksum validation, sequential and parallel dependency execution, concurrency limits, timeout propagation, retry budgets, circuit-breaker transitions, load shedding, failure reporting, cancellation, shutdown, unavailable-runtime handling and inherited compatibility.

Execute the complete inherited and new regression suite. Preserve inherited files byte-for-byte unless a necessary compatibility change is explicitly documented.

Include representative ASP.NET Core, SocketsHttpHandler, HttpClient and gRPC source-code investigation, protocol diagrams, dependency graphs, critical-path diagrams, retry amplification diagrams, resilience state machines, Python implementations, C# implementations, BenchmarkDotNet examples, OpenTelemetry, dotnet-counters, dotnet-trace and operating-system diagnostics.

Include practical laboratories, actual implementation evidence, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit implementation limitations.

Provide downloadable BankPerf v0.13 source code, structured measurement reports, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 71 — API & Microservices Performance&#x20;

**Lesson 70 completed at the curriculum level.** BankPerf v0.12 preserves all 83 inherited files, passes all 125 Python regression tests, records 15 controlled queue experiments covering 1,800 original messages, and validates 60 durable local receipts with six duplicate deliveries suppressed.

Actual distributed broker performance, managed execution and distributed durability validation remain outstanding.
