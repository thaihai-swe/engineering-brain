# **Lesson 69 — Redis Performance Engineering**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

In Lesson 56, we studied distributed caching architecture, cache consistency, invalidation, partitioning and failure handling. In Lessons 59–68, we investigated the operating system, CPU, memory, networking, CLR, garbage collection, asynchronous execution, ASP.NET Core, EF Core and database connection pooling.

This lesson brings those disciplines together through Redis performance engineering.

Our objective is to understand Redis from three perspectives:

- **Internal engineering:** how Redis executes commands, manages memory, schedules network I/O and maintains data structures.
- **Performance engineering:** how to measure throughput, latency, memory amplification, cache effectiveness and downstream resource protection.
- **Enterprise banking engineering:** how to use Redis without compromising financial correctness, durability, security or operational resilience.

## **1. Redis fundamentals and system architecture**

### **1.1 What is Redis?**

Redis is an in-memory data structure server supporting network-accessible operations on strings, hashes, lists, sets, sorted sets, streams and other specialized structures.

Unlike a simple key-value cache, Redis provides server-side operations on the internal contents of these structures.

ASP.NET Core applicationStackExchange.RedisConnection multiplexerTCP / TLSRESP protocol parserCommand dispatcherRedis keyspaceInternal data structuresMemory allocatorExpiration and evictionReplicationPersistence

### **1.2 Redis versus a relational database**

| Dimension                | Redis                                         | SQL Server / PostgreSQL            |
| ------------------------ | --------------------------------------------- | ---------------------------------- |
| Primary access model     | Keys and data structures                      | Relational queries                 |
| Primary working storage  | Memory                                        | Persistent pages and buffer pools  |
| Query execution          | Command-specific algorithms                   | Cost-based execution plans         |
| Transaction model        | Atomic command execution and grouped commands | ACID transactions                  |
| Indexing                 | Application-designed structures               | Database-managed indexes           |
| Durability               | Configuration-dependent                       | Transaction logging and recovery   |
| Typical application role | Cache, coordination, counters                 | Authoritative business persistence |

Redis supports persistence, but enabling persistence does not automatically make Redis equivalent to a transactional banking database.

### **1.3 Redis execution architecture**

The diagram represents the general Redis architecture, not a precise thread map for every release.

Redis predominantly serializes ordinary command execution on its main execution thread. Networking, persistence, lazy freeing and other auxiliary activities can use additional threads or processes. Modern Redis releases have evolved their I/O threading implementations.

### **1.4 Why Redis can be fast**

Redis benefits from several architectural properties:

- Memory-resident working data.
- Efficient specialized data structures.
- Nonblocking socket handling.
- Reduced synchronization on the main command execution path.
- Compact binary-safe protocol.
- Connection reuse and pipelining.
- Avoidance of general-purpose relational query planning for ordinary commands.

However, an in-memory operation is not necessarily cheap.

A large collection traversal, expensive Lua script, oversized response or memory-intensive operation can consume enough CPU to delay unrelated clients.

### **1.5 Redis command complexity**

| Command   | Typical complexity                                   |
| --------- | ---------------------------------------------------- |
| `GET`     | O(1)                                                 |
| `SET`     | O(1), excluding additional memory and system effects |
| `MGET`    | O(N)                                                 |
| `HGET`    | O(1)                                                 |
| `HGETALL` | O(N)                                                 |
| `LPUSH`   | O(1) per element                                     |
| `LRANGE`  | O(S + N)                                             |
| `SADD`    | O(1) per element on average                          |
| `ZADD`    | O(log N) per element                                 |
| `ZRANGE`  | O(log N + M) for ordinary range retrieval            |
| `KEYS`    | O(N)                                                 |
| `SCAN`    | Incremental traversal; O(N) for a complete iteration |

Algorithmic complexity alone does not capture response size, encoding transitions, memory allocation, cache misses or network transfer.

## **2. Mathematical foundations of Redis performance**

### **2.1 End-to-end command latency**

A Redis command's observed latency is not simply its execution time.

\\[ T\_{client}= T\_{serialize}+T\_{clientqueue} +T\_{network}+T\_{serverqueue} +T\_{execute}+T\_{response} +T\_{continuation} \\]

| Component           | Potential bottleneck                      |
| ------------------- | ----------------------------------------- |
| Serialization       | JSON encoding, allocations                |
| Client queue        | Excessive outstanding operations          |
| Network             | RTT, bandwidth, retransmissions           |
| Server queue        | Main-thread saturation                    |
| Command execution   | Expensive data structure operations       |
| Response processing | Large payloads, protocol parsing          |
| Continuation        | CLR scheduling and thread-pool starvation |

A command taking 10 microseconds inside Redis may still take several milliseconds from the application's perspective.

### **2.2 Main-thread service demand**

Let:

\\[ S=\text{mean command CPU service time} \\]

The simplified single-thread service capacity is:

\\[ X\_{max}\approx\frac{1}{S} \\]

| Mean service demand | Theoretical capacity |
| ------------------- | -------------------- |
| 1 µs                | 1,000,000 commands/s |
| 5 µs                | 200,000 commands/s   |
| 10 µs               | 100,000 commands/s   |
| 50 µs               | 20,000 commands/s    |
| 1 ms                | 1,000 commands/s     |

These are theoretical CPU service bounds, not measured Redis throughput. Network processing, maintenance work and other costs can lower achievable capacity.

### **2.3 Event-loop utilization**

\\[ \rho=\lambda E[S] \\]

For 80,000 commands/s with mean CPU service demand of 10 µs:

\\[ \rho=80000\times0.00001=0.8 \\]

The main execution resource is approximately 80% utilized under this simplified model.

Using an M/M/1 approximation:

\\[ E[T]=\frac{E[S]}{1-\rho} \\]

0 µs300 µs600 µs900 µs1.2K µs10%30%50%70%80%90%95%99%

The curve is illustrative, assumes exponential service times and excludes network latency.

### **2.4 Why slow commands damage tail latency**

An M/G/1 queue provides a more useful conceptual model for variable command costs:

\\[ E[W_q]= \frac{\lambda E[S^2]}{2(1-\rho)} \\]

The second moment of service time matters.

Consider two command classes:

| Command class        | Proportion | Service demand |
| -------------------- | ---------- | -------------- |
| Fast operations      | 99.9%      | 5 µs           |
| Expensive operations | 0.1%       | 5,000 µs       |

Mean service demand:

\\[ E[S]=0.999(5)+0.001(5000) =9.995\mu s \\]

Second moment:

\\[ E[S^2]=25024.975\mu s^2 \\]

Although expensive operations represent only 0.1% of requests, they account for approximately half of the total service demand.

At 50,000 commands/s, the modeled mean queueing delay is approximately 1.25 ms, compared with approximately 5 µs for a constant 10 µs service demand at the same arrival rate.

This is why a few expensive commands can degrade latency for otherwise inexpensive operations.

### **2.5 Pipelining throughput**

Without pipelining:

\\[ X\approx\frac{1}{RTT+S} \\]

For a batch of \\(B\\) commands:

\\[ X\_{pipeline}\approx\frac{B}{RTT+B S} \\]

Assume RTT = 1 ms and service demand = 10 µs.

| Pipeline depth | Idealized throughput |
| -------------- | -------------------- |
| 1              | 990/s                |
| 4              | 3,846/s              |
| 16             | 13,793/s             |
| 64             | 39,024/s             |
| 128            | 56,140/s             |
| 256            | 71,910/s             |
| 1,024          | 91,103/s             |

025K50K75K100K1416641282561024

Pipelining amortizes round-trip overhead. It does not eliminate command execution cost.

Large pipelines can increase memory consumption, response buffering, head-of-line blocking and latency for individual commands.

### **2.6 Cache hit ratio and backend load**

\\[ h=\frac{Hits}{Hits+Misses} \\]

For a simple cache-aside architecture:

\\[ \lambda\_{database}\approx\lambda\_{reads}(1-h) \\]

Assume 20,000 read requests/s:

| Hit ratio | Database reads/s |
| --------- | ---------------- |
| 0%        | 20,000           |
| 50%       | 10,000           |
| 90%       | 2,000            |
| 95%       | 1,000            |
| 99%       | 200              |
| 99.9%     | 20               |

A reduction from 99% to 95% hit ratio increases backend read demand fivefold.

### **2.7 Redis and database connection-pool protection**

Combining this model with Lesson 68:

\\[ L\_{database}= \lambda\_{reads}(1-h)H\_{database} \\]

For 20,000 reads/s and mean database connection holding time of 25 ms:

| Cache hit ratio | Mean offered DB connection demand |
| --------------- | --------------------------------- |
| 0%              | 500                               |
| 90%             | 50                                |
| 95%             | 25                                |
| 99%             | 5                                 |

This assumes one database lease per cache miss, no write traffic, stable arrivals and no retries or duplicate cache loads.

A cache outage can therefore become a database connection-pool incident.

### **2.8 Memory footprint**

\\[ M\_{dataset}\approx N(K+V+O) \\]

Where:

- \\(N\\): number of entries.
- \\(K\\): mean key size.
- \\(V\\): mean value size.
- \\(O\\): object, dictionary, expiration and allocator overhead.

For one million entries, 32-byte keys, 256-byte values and an illustrative 100-byte overhead:

\\[ M\_{dataset}\approx388,000,000\ bytes \\]

Approximately 370 MiB before additional process overhead, replication buffers and persistence headroom.

Actual overhead must be measured for the deployed Redis version and allocator.

### **2.9 Cache stampede amplification**

If a hot key receives 10,000 requests/s and its database reload takes 100 ms:

\\[ N\_{concurrent\ misses}\approx10000(0.1)=1000 \\]

Without request coalescing, one expired key could generate approximately 1,000 simultaneous backend load attempts.

With effective single-flight loading, this may be reduced to one loader per coordination scope.

## **3. Redis event loop, networking and RESP internals**

### **3.1 I/O multiplexing**

Redis does not require a dedicated operating-system thread for every connected client.

It uses event-driven I/O mechanisms appropriate to the operating system.

| Operating system  | Representative mechanism |
| ----------------- | ------------------------ |
| Linux             | `epoll`                  |
| macOS / BSD       | `kqueue`                 |
| Solaris           | Event ports              |
| Portable fallback | `select`                 |

The event loop monitors sockets for readiness and dispatches registered handlers.

Wait for socket eventsReadable socketsRead client inputParse complete commandsExecute commandsAppend repliesFlush writable socketsPeriodic maintenance

Actual scheduling and I/O thread participation depend on the Redis release and configuration.

### **3.2 Conceptual event-loop implementation**

```c
while (!server.shutdown) {
    int timeout = calculate_next_timer();

    events = poll_network_events(timeout);

    for (event in events) {
        if (event.readable)
            process_client_input(event.client);

        if (event.writable)
            flush_client_output(event.client);
    }

    process_time_events();
}
```

This is educational pseudocode, not extracted Redis source.

### **3.3 Client connection internals**

A client connection can retain:

```plaintext
Client
├── Socket descriptor
├── Input/query buffer
├── Parser state
├── Command arguments
├── Selected database
├── Authentication state
├── Transaction state
├── Subscription state
├── Output/reply buffers
└── Connection metadata
```

A slow client can cause output buffers to accumulate even when server-side commands execute quickly.

Consequently, connection counts alone are insufficient for memory capacity planning.

### **3.4 RESP2 protocol**

RESP stands for Redis Serialization Protocol.

| Prefix | Type          | Example                    |
| ------ | ------------- | -------------------------- |
| `+`    | Simple string | `+OK\r\n`                  |
| `-`    | Error         | `-ERR invalid command\r\n` |
| `:`    | Integer       | `:42\r\n`                  |
| `$`    | Bulk string   | `$5\r\nhello\r\n`          |
| `*`    | Array         | `*2\r\n...`                |

Null bulk string:

```plaintext
$-1\r\n
```

Empty bulk string:

```plaintext
$0\r\n\r\n
```

Null and empty values must not be treated as equivalent.

### **3.5 Encoding a SET command**

Application command:

```redis
SET account:1001 active
```

RESP representation:

```plaintext
*3\r\n
$3\r\n
SET\r\n
$12\r\n
account:1001\r\n
$6\r\n
active\r\n
```

The line breaks shown above illustrate protocol boundaries. The actual wire representation is a continuous byte stream.

Bulk string lengths describe bytes, not Unicode character counts.

### **3.6 RESP3**

RESP3 introduces richer response representations.

| Prefix | Representation  |
| ------ | --------------- |
| `_`    | Null            |
| `#`    | Boolean         |
| `,`    | Double          |
| `%`    | Map             |
| `~`    | Set             |
| `>`    | Push message    |
| `=`    | Verbatim string |
| `!`    | Blob error      |
| `(`    | Big number      |
| `\\|`  | Attribute       |

RESP3 can represent server-side data more directly and support push-style communication.

A RESP2 parser must not silently interpret unsupported RESP3 frames.

### **3.7 TCP fragmentation**

TCP provides an ordered byte stream, not application message boundaries.

A response such as:

```plaintext
$5\r\nhello\r\n
```

May arrive in fragments:

```plaintext
Fragment 1: $5\r
Fragment 2: \nhe
Fragment 3: llo\r\n
```

The parser must retain incomplete data until a complete frame is available.

This directly connects to the framed TCP implementation from Lesson 62.

### **3.8 Sequential versus pipelined execution**

**Sequential requests**

Each command waits for the preceding response.

**Pipelined requests**

Several requests are outstanding before replies arrive.

Pipelining is not the same as executing commands in parallel on the Redis main thread.

### **3.9 Pipelining versus batching versus multiplexing**

| Mechanism       | Meaning                                                         |
| --------------- | --------------------------------------------------------------- |
| Pipelining      | Send multiple commands without waiting individually             |
| Batching        | Group application operations for submission                     |
| Multiplexing    | Share connections across independent logical callers            |
| `MGET`          | Retrieve multiple keys using one command                        |
| `MULTI/EXEC`    | Execute a queued group without interleaving                     |
| Lua / Functions | Execute server-side logic atomically relative to other commands |

Each mechanism has different correctness and performance implications.

## **4. Redis internal data structures**

### **4.1 Keyspace organization**

Conceptually, a Redis database contains a mapping from keys to value objects and associated expiration metadata.

KeyspaceKey AKey BKey CString objectHash objectSorted set objectExpiration metadata

Modern Redis versions can use additional keyspace organization and slot-aware structures. The exact dictionary representation is version-dependent.

### **4.2 Redis object representation**

Historically, a Redis object contains metadata describing its logical type, physical encoding, reference ownership and underlying storage.

```plaintext
Redis object
├── Logical type
├── Physical encoding
├── Reference count
├── LRU/LFU-related metadata
└── Value pointer or embedded representation
```

Do not assume a fixed object size across architectures or Redis releases.

### **4.3 SDS — Simple Dynamic Strings**

Redis uses SDS for many internal string representations.

SDS supports binary-safe strings, stored lengths and allocation capacity tracking.

Advantages over conventional null-terminated C strings include constant-time length retrieval and efficient append operations.

### **4.4 String encodings**

Representative Redis string encodings:

| Encoding | Purpose                              |
| -------- | ------------------------------------ |
| `int`    | Integer-representable values         |
| `embstr` | Compact allocation for short strings |
| `raw`    | Separately allocated dynamic string  |

Compact representations can improve cache locality and reduce allocator overhead.

Encoding thresholds are implementation details rather than stable application contracts.

### **4.5 Dictionaries and hash tables**

Hash tables provide expected constant-time lookup under suitable hashing and load conditions.

\\[ \alpha=\frac{N}{B} \\]

Where \\(N\\) is the number of entries and \\(B\\) is the bucket count.

As the dictionary grows, Redis can resize and incrementally migrate entries.

### **4.6 Incremental rehashing**

Incremental migration distributes resizing work across operations and maintenance cycles.

It reduces the need for one large synchronous migration but does not eliminate temporary memory amplification or latency variability.

### **4.7 Listpack**

Listpacks store multiple entries in compact contiguous memory.

```plaintext
+-------------+-----------+-----------+-----------+-----+
| Header      | Entry A   | Entry B   | Entry C   | EOF |
+-------------+-----------+-----------+-----------+-----+
```

Benefits include fewer allocations, reduced pointer overhead and better cache locality.

Trade-offs include sequential traversal and potential memory movement when entries change.

### **4.8 Quicklist**

Redis lists commonly use quicklists, which combine linked nodes with compact packed representations.

Node 1: listpackNode 2: listpackNode 3: listpack

This balances efficient operations at list ends with compact storage.

### **4.9 Intset**

Small sets containing integer-compatible values may use compact integer-set representations.

```plaintext
Encoding width | Count | Sorted integer values
```

This avoids allocating a separate general-purpose object for every member.

When the collection grows or receives incompatible values, Redis may convert it to another encoding.

### **4.10 Sorted sets and skiplists**

Larger sorted sets commonly combine a dictionary for member lookup with a skiplist for ordered score traversal.

Expected lookup and insertion complexity is logarithmic.

For banking applications, sorted sets may support ranking, scheduling and time-ordered access patterns. They should not be confused with durable transaction ordering.

### **4.11 Streams**

Redis Streams provide an append-oriented data structure with entry identifiers, consumer groups and pending-entry tracking.

Representative internals include radix-tree indexing and compact entry storage.

```plaintext
Stream
├── Ordered entry IDs
├── Packed entry groups
├── Consumer groups
│   ├── Last delivered ID
│   ├── Consumers
│   └── Pending entries
└── Retention / trimming policy
```

Streams support messaging patterns, but their durability and failover guarantees remain configuration-dependent.

### **4.12 Probabilistic structures**

Redis supports HyperLogLog for approximate cardinality estimation. Bloom filters, Cuckoo filters and other probabilistic structures are available in supported Redis distributions or extensions.

For a Bloom filter:

\\[ p\approx(1-e^{-kn/m})^k \\]

Where \\(m\\) is the bit count, \\(n\\) the inserted element count and \\(k\\) the number of hash functions.

Probabilistic structures can reduce expensive backend lookups but should not independently decide whether a financial payment has already been executed.

## **5. Memory allocation, fragmentation and CPU architecture**

### **5.1 Memory accounting layers**

**Operating-system process memory**

RSS, mapped pages, stacks, shared libraries and allocator pages

**Allocator resident / active memory**

Allocated pages, size-class rounding and retained capacity

**Redis allocated memory**

Objects, dictionaries, buffers and internal structures

**Application payload**

Actual keys and business values

Conceptual accounting layers, not exact set relationships for every Redis metric.

### **5.2 Redis memory metrics**

| Metric                    | Meaning                                    |
| ------------------------- | ------------------------------------------ |
| `used_memory`             | Memory allocated as reported by Redis      |
| `used_memory_dataset`     | Estimated dataset portion                  |
| `used_memory_overhead`    | Estimated internal overhead                |
| `used_memory_rss`         | Process resident memory reported by the OS |
| `used_memory_peak`        | Historical allocation peak                 |
| `allocator_allocated`     | Allocator-reported allocated bytes         |
| `allocator_active`        | Allocator active-page memory               |
| `allocator_resident`      | Allocator resident memory                  |
| `mem_fragmentation_ratio` | Broad RSS-to-used-memory ratio             |
| `allocator_frag_ratio`    | Allocator active-to-allocated ratio        |

Availability and exact definitions depend on the allocator and Redis version.

### **5.3 jemalloc**

Redis commonly uses jemalloc on Linux builds.

jemalloc organizes memory into size classes, allocation arenas and page-level structures.

For example, a request for a 37-byte allocation may consume a larger size-class slot.

\\[ M\_{internal\ fragmentation} =M\_{allocated\ capacity}-M\_{requested} \\]

External fragmentation occurs when unused memory exists but is not conveniently reusable for required allocation patterns.

### **5.4 Fragmentation example**

Suppose:

- Redis allocated memory: 8 GiB.
- Allocator active memory: 9 GiB.
- Allocator resident memory: 10 GiB.
- Process RSS: 11 GiB.

Then:

\\[ R\_{allocator\ frag}=\frac{9}{8}=1.125 \\]

\\[ R\_{RSS}=\frac{11}{8}=1.375 \\]

The 3 GiB difference between RSS and allocated memory must not automatically be attributed entirely to fragmentation.

### **5.5 Active defragmentation**

Active defragmentation can relocate eligible allocations to improve memory utilization.

Trade-offs include:

- Additional CPU demand.
- Memory copying.
- Pointer updates.
- Potential latency effects.
- Allocator compatibility requirements.

Enable and tune it based on actual memory evidence, not a fragmentation ratio in isolation.

### **5.6 CPU cache locality**

A packed structure may store many elements within a few cache lines.

A pointer-heavy structure may require repeated dependent memory loads.

**Compact representation**

**Pointer-heavy representation**

This is the same hardware-locality principle investigated in Lesson 61.

### **5.7 Redis versus .NET garbage collection**

| Redis native allocation                    | .NET managed allocation                          |
| ------------------------------------------ | ------------------------------------------------ |
| Explicit native object lifetime management | Tracing garbage collection                       |
| Allocator fragmentation                    | Managed heap fragmentation and allocator effects |
| Reference-count-related object ownership   | GC roots and reachability                        |
| Lazy freeing for eligible objects          | GC collection and finalization                   |
| Active defragmentation                     | Compaction where supported                       |

A .NET Redis client can experience substantial GC pressure even when the Redis server itself is healthy.

For example, reading 20,000 JSON objects/s with 4 KiB of managed allocation per object creates:

\\[ 20000\times4096=81,920,000\ bytes/s \\]

Approximately 78.1 MiB/s of managed allocation traffic.

This is allocation rate, not necessarily live managed memory.

## **6. Expiration, eviction and cache correctness**

### **6.1 Expiration**

```redis
SET reference:currency:SGD '{"scale":2}' EX 3600
TTL reference:currency:SGD
```

Redis expiration controls when a key becomes logically unavailable.

Physical memory reclamation may occur later.

### **6.2 Passive versus active expiration**

Passive expiration checks the key when it is accessed.

Active expiration periodically examines expiration metadata and removes expired keys.

Key with TTLAccessed?Expired?Remove / return missingReturn valueActive expiration cycleSample or inspect expirationmetadataReclaim expired entriesYesYesNoNo

The exact active-expiration algorithm has changed across Redis releases.

### **6.3 Expiration versus eviction**

| Expiration                       | Eviction                            |
| -------------------------------- | ----------------------------------- |
| Based on key lifetime            | Based on memory pressure and policy |
| Key has an expiration deadline   | Key may still be logically valid    |
| Application controls TTL         | Server chooses eligible victim      |
| Used for freshness and retention | Used for memory-capacity management |

### **6.4 Redis eviction policies**

| Policy            | Candidate keys | Selection                                        |
| ----------------- | -------------- | ------------------------------------------------ |
| `noeviction`      | None           | Reject memory-increasing commands when necessary |
| `allkeys-lru`     | All keys       | Approximate least recently used                  |
| `allkeys-lfu`     | All keys       | Approximate least frequently used                |
| `allkeys-random`  | All keys       | Random                                           |
| `volatile-lru`    | Keys with TTL  | Approximate LRU                                  |
| `volatile-lfu`    | Keys with TTL  | Approximate LFU                                  |
| `volatile-random` | Keys with TTL  | Random                                           |
| `volatile-ttl`    | Keys with TTL  | Prefer shorter remaining lifetime                |

Redis LRU and LFU eviction are approximations, not necessarily exact globally ordered algorithms.

### **6.5 Cache admission versus eviction**

Eviction decides what to remove.

Admission decides what deserves to enter the cache.

A workload that caches every one-time lookup can evict highly valuable frequently accessed entries.

Admission strategies include frequency thresholds, selective caching, object-size limits and application-specific value estimates.

### **6.6 Cache failure patterns**

| Pattern           | Description                                     |
| ----------------- | ----------------------------------------------- |
| Cache penetration | Repeated lookups for nonexistent records        |
| Cache breakdown   | One hot key expires                             |
| Cache stampede    | Many callers reload the same missing key        |
| Cache avalanche   | Many keys expire or become unavailable together |
| Hot key           | One key receives disproportionate traffic       |
| Big key           | One key contains an expensive amount of data    |

### **6.7 TTL jitter**

Instead of assigning identical expiration times:

```csharp
TimeSpan ttl = TimeSpan.FromSeconds(
    300 + Random.Shared.Next(0, 61));
```

For 60,000 keys with expiration spread approximately uniformly over 60 seconds:

\\[ E[expirations/s]\approx1000 \\]

Without jitter, a synchronized workload could produce a much larger instantaneous expiration burst.

Jitter reduces synchronization risk but does not guarantee smooth expiration or backend demand.

### **6.8 Single-flight loading**

DatabaseRedisRequest CRequest BRequest ADatabaseRedisRequest CRequest BRequest AAwait shared resultGET account summaryMissGET account summaryMissGET account summaryMissShared loadAuthoritative dataSET versioned summaryShared resultShared result

An in-process single-flight mechanism coordinates callers only within that process. Cross-instance coordination requires a separate design.

### **6.9 Negative caching**

Negative caching stores a representation of an authoritative not-found result.

```plaintext
account:999999 → NOT_FOUND
TTL = 15 seconds
```

Use short lifetimes and distinguish genuine absence from database failures.

Never convert a timeout or permission failure into a durable not-found result.

### **6.10 Stale-fill race**

RedisWriterDatabaseCache loaderRedisWriterDatabaseCache loaderStale value reintroducedRead version 10Commit version 11Invalidate cached version 10Previously read version 10SET version 10

Invalidation alone does not prevent stale fills.

Versioned writes, durable CDC, invalidation watermarks and bounded freshness contracts can reduce this risk.

This is an important connection to the BankDDS caching implementation from Lesson 56.

## **7. Atomic operations, transactions, Lua and Redis Functions**

### **7.1 Atomic command execution**

Redis provides atomic execution of individual ordinary commands relative to other commands.

For example:

```redis
INCR payment:request:count
```

This avoids the lost-update problem of an application-side read-modify-write sequence:

```plaintext
Client A: GET count → 10
Client B: GET count → 10
Client A: SET count 11
Client B: SET count 11
```

Atomic execution does not imply durable persistence or synchronous replication.

### **7.2 MULTI and EXEC**

```redis
MULTI
INCR counter:payments
INCR counter:requests
EXEC
```

Queued commands execute without interleaving from other clients.

Redis transactions do not provide general relational-style rollback for runtime command errors.

A command that fails during `EXEC` does not automatically undo other successful commands in the transaction.

### **7.3 WATCH**

`WATCH` provides optimistic concurrency control over monitored keys.

```redis
WATCH counter
GET counter
MULTI
SET counter 101
EXEC
```

If the watched key changes before execution, the transaction may abort.

The application must handle retries, contention and cancellation.

### **7.4 Atomic rate limiting**

A fixed-window counter can be implemented using Lua:

```lua
local current = redis.call('INCR', KEYS[1])

if current == 1 then
    redis.call('PEXPIRE', KEYS[1], ARGV[1])
end

return current
```

The script atomically combines increment and initial expiration assignment.

Limitations include fixed-window boundary bursts, failover-related counter loss and hot-key contention.

### **7.5 Lua execution risks**

Lua scripts execute atomically relative to ordinary command execution, but a long-running script can monopolize the execution resource.

Avoid:

- Unbounded loops.
- Large keyspace traversals.
- Unbounded collection processing.
- Expensive computation unrelated to Redis data operations.

Script atomicity also does not provide automatic rollback of writes performed before a runtime error.

### **7.6 Redis Functions**

Redis Functions provide a server-managed mechanism for deploying reusable logic.

Compared with application-managed script loading, Functions can simplify lifecycle management and invocation.

They still require bounded execution, version management, access controls and explicit correctness guarantees.

### **7.7 Distributed locks and fencing**

A common lock acquisition pattern is:

```redis
SET lock:settlement:20261229 unique-owner-token NX PX 30000
```

Release must verify ownership before deletion:

```lua
if redis.call('GET', KEYS[1]) == ARGV[1] then
    return redis.call('DEL', KEYS[1])
end

return 0
```

This prevents one client from deleting another client's replacement lock.

However, it does not prevent a paused former lock owner from continuing work after its lease expires.

DatabaseWorker BRedisWorker ADatabaseWorker BRedisWorker ALong pauseLease expiresAcquire leaseAcquire replacement leaseWrite using newer fencing tokenAttempt write using older tokenReject stale owner

A fencing token must be monotonically ordered under the required failure model, and the authoritative resource must reject stale tokens.

A Redis lock or counter that can roll back during failover is not automatically a sufficient fencing authority for critical financial operations.

## **8. Persistence, replication, clustering and high availability**

### **8.1 RDB snapshots**

RDB persistence periodically creates a point-in-time representation of the dataset.

Redis parent processFork snapshot childChild observes snapshotmemoryContinue processingcommandsCopy-on-write page changesWrite temporary RDBComplete snapshotreplacement

Fork-based persistence is typical on supported Unix-like platforms.

### **8.2 Copy-on-write memory amplification**

After a fork, parent and child initially share many physical pages.

When the parent modifies a shared page, copy-on-write may create a private copy.

A simplified upper-level estimate is:

\\[ M\_{COW}\approx N\_{dirty\ shared\ pages}\times P \\]

For 200,000 distinct modified 4 KiB pages:

\\[ M\_{COW}\approx781.25MiB \\]

Actual memory demand depends on allocator layout, page size, write locality, snapshot duration and operating-system behavior.

Do not simply add parent and child RSS values to estimate physical memory because shared pages can be counted in both processes.

### **8.3 AOF persistence**

Append-only file persistence records changes needed to reconstruct the dataset.

| Fsync policy | General trade-off                        |
| ------------ | ---------------------------------------- |
| `always`     | More frequent durability synchronization |
| `everysec`   | Lower synchronization frequency          |
| `no`         | Operating-system-controlled writeback    |

`everysec` commonly targets approximately one second of potential data loss under ordinary crash assumptions, but it is not an unconditional one-second durability guarantee.

Storage stalls, operating-system failures and infrastructure behavior matter.

### **8.4 AOF rewrite**

AOF rewrite produces a more compact representation of the current dataset.

Modern Redis versions can use multipart AOF files, including base and incremental components.

Rewrite can introduce CPU, memory, storage bandwidth and copy-on-write demand.

### **8.5 Persistence capacity model**

A conservative planning model is:

\\[ M\_{required}\approx M\_{steady}+M\_{COW}+M\_{buffers} +M\_{transient}+M\_{headroom} \\]

Care must be taken to avoid double-counting components already included in steady-state memory.

`maxmemory` is not a complete process RSS limit. Certain replication and persistence buffers may be excluded from the memory considered for eviction.

### **8.6 Replication**

Application writesPrimary RedisReplication streamReplica AReplica BReplication backlog

Redis replication is generally asynchronous.

A primary may acknowledge a write before replicas have processed it.

### **8.7 Partial versus full resynchronization**

Partial resynchronization can reuse replication history when a disconnected replica reconnects and the necessary stream remains available.

Full resynchronization may require transmitting a snapshot and subsequent updates.

Approximate backlog requirement:

\\[ B\_{backlog}\gtrsim R\_{replication}\times T\_{disconnect} \\]

For 20 MiB/s of replication traffic and a desired 30-second interruption window:

\\[ B\_{backlog}\gtrsim600MiB \\]

Additional margin is required for workload variability and operational behavior.

### **8.8 WAIT and WAITAOF**

`WAIT` can wait for acknowledgement of preceding writes from a requested number of replicas.

`WAITAOF`, where supported, can wait for specified AOF synchronization conditions.

Neither should be treated as a universal replacement for a consensus-backed, strongly consistent financial transaction protocol.

### **8.9 Sentinel**

Redis Sentinel provides monitoring, failure detection, primary discovery and failover coordination for non-clustered replicated Redis deployments.

Sentinel 1Sentinel 2Sentinel 3PrimaryReplicaApplication

Sentinel quorum and failover authorization involve related but distinct requirements.

Failover can still lose acknowledged writes because replication is asynchronous.

### **8.10 Redis Cluster**

Redis Cluster partitions keys across 16,384 hash slots.

\\[ Slot=CRC16(key)\bmod16384 \\]

The displayed slot allocation is illustrative.

### **8.11 Hash tags**

Keys containing a valid hash tag can be colocated:

```plaintext
account:{1001}:summary
account:{1001}:limits
account:{1001}:profile
```

This enables supported same-slot multi-key operations.

Overusing hash tags can concentrate traffic and create hot shards.

### **8.12 MOVED versus ASK**

| Redirection | Meaning                                                        |
| ----------- | -------------------------------------------------------------- |
| `MOVED`     | Slot ownership is elsewhere; update routing information        |
| `ASK`       | Temporary migration-related redirection                        |
| `ASKING`    | Indicates the redirected command is permitted during migration |

Cluster-aware clients must handle topology changes, redirections and transient failures.

### **8.13 Replica reads**

Replica reads may improve read capacity, but they can return stale data.

Suitable examples include relatively static reference information or explicitly stale-tolerant analytics.

An authoritative available-balance check before debiting an account generally requires stronger correctness guarantees.

## **9. StackExchange.Redis and .NET client performance**

### **9.1 ConnectionMultiplexer architecture**

HTTP request ASharedConnectionMultiplexerHTTP request BBackground workerCommand queues androutingPhysical connectionsRedis server or clusterResponse parsingTask completion

Unlike traditional ADO.NET connection leasing, StackExchange.Redis is designed around shared multiplexed connectivity.

Creating a new `ConnectionMultiplexer` for each request defeats much of that design.

### **9.2 Dependency injection**

```csharp
using StackExchange.Redis;

builder.Services.AddSingleton<IConnectionMultiplexer>(_ =>
{
    var configuration = ConfigurationOptions.Parse(
        builder.Configuration.GetConnectionString("Redis")
        ?? throw new InvalidOperationException());

    configuration.AbortOnConnectFail = false;

    return ConnectionMultiplexer.Connect(configuration);
});
```

This illustrates singleton lifetime management. Production applications should also define startup readiness, asynchronous initialization where appropriate, reconnect policy, TLS and secret management.

### **9.3 IDatabase**

```csharp
public sealed class AccountCache
{
    private readonly IDatabase _database;

    public AccountCache(IConnectionMultiplexer multiplexer)
    {
        _database = multiplexer.GetDatabase();
    }

    public async Task<RedisValue> GetAsync(long accountId)
    {
        return await _database.StringGetAsync(
            $"account:{accountId}:summary");
    }
}
```

`IDatabase` is a lightweight logical API handle. It does not represent exclusive ownership of a physical socket.

### **9.4 Asynchronous pipelining**

Sequential:

```csharp
foreach (var id in accountIds)
{
    var value = await db.StringGetAsync(
        $"account:{id}:summary");

    Process(value);
}
```

Bounded pipelining:

```csharp
foreach (var batch in accountIds.Chunk(32))
{
    var tasks = batch.Select(id =>
        db.StringGetAsync($"account:{id}:summary"));

    RedisValue[] values = await Task.WhenAll(tasks);

    foreach (var value in values)
        Process(value);
}
```

This bounds the number of outstanding operations generated by this particular loop.

It does not bound outstanding operations across all callers in the process.

### **9.5 MGET**

```csharp
RedisKey[] keys = accountIds
    .Select(id => (RedisKey)$"account:{id}:summary")
    .ToArray();

RedisValue[] values = await db.StringGetAsync(keys);
```

For Redis Cluster, multi-key commands generally require keys to occupy the same slot unless a higher-level client implementation explicitly performs separate operations.

### **9.6 Timeout versus cancellation**

Many StackExchange.Redis command APIs do not expose a `CancellationToken` parameter.

An application can stop awaiting a task:

```csharp
Task<RedisValue> pending =
    db.StringGetAsync("account:1001:summary");

RedisValue result = await pending.WaitAsync(
    TimeSpan.FromMilliseconds(100),
    cancellationToken);
```

But abandoning the await does not necessarily cancel the underlying Redis command.

The command may still execute and consume network, server and client resources.

This is particularly important for commands that modify state.

### **9.7 Outstanding-operation ownership**

```plaintext
Request cancelled
        │
        ├── Caller stops awaiting
        │
        └── Redis operation may remain outstanding
                ├── Command sent
                ├── Command executed
                └── Response eventually processed
```

A concurrency limiter that releases its permit immediately after abandoning an await may underestimate actual downstream outstanding work.

### **9.8 Head-of-line blocking**

A large response can delay smaller responses sharing the same ordered connection.

Potential sources include:

- Large `MGET` responses.
- Large collection retrieval.
- Slow socket consumption.
- Client-side parsing.
- Main-thread command execution.
- CLR scheduling delays.

Separate multiplexers for isolated workloads can sometimes reduce interference, but they increase connection and resource costs. Such separation should follow evidence.

### **9.9 Serialization overhead**

```csharp
byte[] payload =
    JsonSerializer.SerializeToUtf8Bytes(accountSummary);

await db.StringSetAsync(
    key,
    payload,
    expiry: TimeSpan.FromMinutes(5));
```

Potential performance costs include serialization, allocation, encoding, network transfer and deserialization.

Evaluate binary formats, JSON source generation, bounded payloads and schema evolution where appropriate.

Never trade away financial precision or data validation merely to reduce serialization cost.

### **9.10 Correlation with previous lessons**

| Lesson                      | Redis performance relationship           |
| --------------------------- | ---------------------------------------- |
| 59 — End-to-End Performance | Latency distributions and goodput        |
| 60 — OS Performance         | Scheduling, sockets and RSS              |
| 61 — CPU & Memory           | Cache locality and pointer traversal     |
| 62 — Networking             | RTT, TCP buffering and pipelining        |
| 63 — CLR                    | JIT, boxing and representation           |
| 64 — GC                     | Serialization and task allocation        |
| 65 — Async                  | Outstanding operations and continuations |
| 66 — ASP.NET Core           | Request deadlines and admission          |
| 67 — EF Core                | Cache-miss database materialization      |
| 68 — ADO.NET                | Database pool protection                 |

## **10. Source-code investigation and cross-platform comparison**

### **10.1 Redis source investigation targets**

Official repository: [redis/redis](https://github.com/redis/redis?utm_source=chatgpt.com).

Representative source files:

| File                | Investigation area               |
| ------------------- | -------------------------------- |
| `src/ae.c`          | Event-loop abstractions          |
| `src/ae_epoll.c`    | Linux event polling              |
| `src/networking.c`  | Client input and output          |
| `src/server.c`      | Command dispatch and maintenance |
| `src/db.c`          | Keyspace operations              |
| `src/dict.c`        | Dictionary implementation        |
| `src/sds.c`         | Dynamic strings                  |
| `src/object.c`      | Object representation            |
| `src/listpack.c`    | Packed collections               |
| `src/quicklist.c`   | List implementation              |
| `src/intset.c`      | Compact integer sets             |
| `src/t_zset.c`      | Sorted sets and skiplists        |
| `src/expire.c`      | Expiration                       |
| `src/evict.c`       | Eviction                         |
| `src/defrag.c`      | Active defragmentation           |
| `src/zmalloc.c`     | Allocator integration            |
| `src/rdb.c`         | Snapshot persistence             |
| `src/aof.c`         | Append-only persistence          |
| `src/replication.c` | Replication                      |

File names and responsibilities can evolve.

### **10.2 Reproducible source investigation**

```bash
git clone https://github.com/redis/redis.git
cd redis

git rev-parse HEAD

rg -n 'aeProcessEvents' src
rg -n 'processInputBuffer' src
rg -n 'processCommand' src
rg -n 'dictRehash' src
rg -n 'activeExpireCycle' src
rg -n 'performEvictions' src
```

Record the actual source commit before drawing version-specific conclusions.

### **10.3 StackExchange.Redis source investigation**

```bash
git clone https://github.com/StackExchange/StackExchange.Redis.git

cd StackExchange.Redis

git rev-parse HEAD

rg -n 'class ConnectionMultiplexer' src
rg -n 'class PhysicalConnection' src
rg -n 'class PhysicalBridge' src
rg -n 'class ResultProcessor' src
```

Trace the conceptual path:

```plaintext
Public command API
    → Message construction
    → Routing and bridge
    → Physical connection
    → RESP encoding
    → Socket write
    → Response parsing
    → Result processor
    → Task completion
```

**Evidence boundary:** these are representative source investigation targets. No upstream Redis or StackExchange.Redis repository was checked out during this lesson.

### **10.4 Redis versus alternative caching systems**

| Dimension                  | Redis                       | Memcached               | In-process .NET cache     | Database buffer pool         |
| -------------------------- | --------------------------- | ----------------------- | ------------------------- | ---------------------------- |
| Network access             | Yes                         | Yes                     | No                        | Internal to database         |
| Data structures            | Rich                        | Primarily opaque values | Arbitrary managed objects | Database pages               |
| Persistence                | Optional                    | Generally none          | Generally none            | Database storage             |
| Memory ownership           | Server process              | Server process          | Application process       | Database engine              |
| Eviction                   | Configurable policies       | Cache-specific policies | Application policy        | Engine-specific replacement  |
| Shared across applications | Yes                         | Yes                     | No                        | Through database access      |
| Main purpose               | Data structures and caching | Distributed caching     | Local caching             | Reduce physical database I/O |

A database buffer pool preserves database-engine consistency and page-management semantics. It is not equivalent to an application cache containing business objects.

### **10.5 Redis versus distributed key-value databases**

Distributed key-value databases may prioritize durable partitioned storage, consensus, multi-version concurrency or configurable consistency.

Redis prioritizes a different combination of in-memory operations, data structures and low-latency command processing.

Choose based on failure semantics and workload requirements, not only benchmark throughput.

## **11. Build from scratch — BankPerf v0.11**

### **11.1 Actual inherited-package validation**

The actual BankPerf v0.10 archive was available in the working environment.

I extracted the archive, inspected the inherited ADO.NET laboratory, runtime capability detection, resource accounting and regression infrastructure, and executed the complete inherited test suite before implementing the Redis laboratory.

## **BankPerf v0.11**

Redis protocol and cache performance laboratory

Download BankPerf v0.11 source code

Inherited regression

# **100/100**

11.895 seconds

Complete regression

# **113/113**

12.798 seconds

Inherited files preserved

# **75/75**

Byte-for-byte verified

Archive files

# **83**

ZIP integrity verified

Actual Python regression evidence. Redis server and managed execution remain unavailable.

### **11.2 Actual capability detection**

| Capability                 | Observed status      |
| -------------------------- | -------------------- |
| Operating system           | Linux 6.18.64        |
| Architecture               | x86-64               |
| Python                     | 3.13.5               |
| Redis server executable    | Not found            |
| redis-cli                  | Not found            |
| redis-benchmark            | Not found            |
| Valkey server              | Not found            |
| Valkey CLI                 | Not found            |
| Python redis package       | Not installed        |
| dotnet executable          | Not found            |
| .NET SDK and runtime       | Unverified           |
| .NET targeting packs       | Unverified           |
| dotnet-counters            | Not found            |
| dotnet-trace               | Not found            |
| dotnet-dump                | Not found            |
| perf                       | Not found            |
| Local socket communication | Available and tested |

No external Redis server was contacted.

The executable search included PATH discovery and a filesystem search under `/usr` and `/opt` for Redis, Valkey and dotnet executables.

Consequently, this lesson follows the requested fallback path: actual protocol experiments, deterministic cache modeling and reproducible but uncompiled C# source.

### **11.3 Implementation architecture**

BankPerf v0.10BankPerf v0.1175 unchanged inherited filesredis_lab.pyRedisLab C# projectBounded RESP2 encoderBounded RESP2 readerLocal socketpair fixtureDeterministic TTL / LRUcacheProtocol validationActual latency andthroughputCache correctness evidenceStructured JSON report

### **11.4 New source and evidence files**

| File                       | Responsibility                                                |
| -------------------------- | ------------------------------------------------------------- |
| `redis_lab.py`             | Protocol implementation, experiments and capability detection |
| `test_redis_lab.py`        | Thirteen new regression tests                                 |
| `RedisLab/RedisLab.csproj` | Managed project configuration                                 |
| `RedisLab/Program.cs`      | StackExchange.Redis laboratory                                |
| `redis-benchmarks.json`    | Actual structured experiment results                          |
| `baseline-v11.txt`         | Complete inherited regression evidence                        |
| `regression-v11.txt`       | Complete final regression evidence                            |
| `README-v11.md`            | Reproduction instructions and limitations                     |

### **11.5 Actual RESP2 encoder**

```python
MAX = 65536

def encode(*args):
    if not 1 <= len(args) <= 128:
        raise ValueError('arguments')

    parts = [
        f'*{len(args)}\r\n'.encode()
    ]

    for a in args:
        if isinstance(a, str):
            a = a.encode()

        if not isinstance(a, bytes) or len(a) > MAX:
            raise ValueError('argument')

        parts.extend([
            f'${len(a)}\r\n'.encode(),
            a,
            b'\r\n'
        ])

    result = b''.join(parts)

    if len(result) > MAX:
        raise ValueError('request size')

    return result
```

This implementation preserves binary payloads, including embedded null bytes.

For example:

```python
encode("GET", b"a\x00")
```

Produces:

```python
b'*2\r\n$3\r\nGET\r\n$2\r\na\x00\r\n'
```

### **11.6 Actual bounded RESP2 reader**

The reader retains unread socket bytes between response frames.

Its limits are:

| Resource                | Bound                                |
| ----------------------- | ------------------------------------ |
| Encoded request         | 65,536 bytes                         |
| Response parsing budget | 65,536 bytes per frame               |
| Array elements          | 128 per array                        |
| Nesting depth           | 8                                    |
| Line length             | 4,096-byte threshold                 |
| Integer representation  | Signed 64-bit                        |
| Response timeout        | Greater than zero, at most 5 seconds |

Representative actual parsing logic:

```python
def parse(depth):
    if depth > 8:
        raise ProtocolError('depth')

    t = take(1)
    l = line()

    if t == b'+':
        return l

    if t == b'-':
        return RespError(
            l.decode('utf-8', 'replace')
        )

    if t == b':':
        return number(l)

    if t not in (b'$', b'*'):
        raise ProtocolError('type')

    n = number(l)

    if n == -1:
        return None

    if n < 0:
        raise ProtocolError('length')

    if t == b'$':
        v = take(n)

        if take(2) != b'\r\n':
            raise ProtocolError('bulk ending')

        return v

    if n > 128:
        raise ProtocolError('array length')

    return [
        parse(depth + 1)
        for _ in range(n)
    ]
```

Redis error responses are returned as `RespError` objects rather than automatically raised. This preserves their position in nested or pipelined responses.

The caller must explicitly recognize and handle them.

### **11.7 Deadline-aware socket reading**

The reader calculates a monotonic deadline for each response.

```python
deadline = time.monotonic() + self.timeout
```

Before waiting for additional socket bytes:

```python
left = deadline - time.monotonic()

if left <= 0:
    raise TimeoutError('deadline')

self.sock.settimeout(left)
```

This avoids restarting the full receive timeout for every fragment.

It is still not a strict whole-operation deadline: buffered parsing, sending, multiple responses and cleanup have separate timing boundaries.

### **11.8 Parser state machine**

TypePrefixReadHeaderSimpleValueErrorValueNullValueReadPayloadParseChildrenValidateCRLFCompleteSimple string or integerErrorNullBulk stringArrayNext response

After malformed or truncated input, the application should discard the affected connection rather than assume that the parser can safely resynchronize.

### **11.9 Actual local socket fixture**

The experiment uses:

```python
a, b = socket.socketpair()
```

One endpoint sends RESP-encoded `GET` requests.

The other endpoint runs a bounded fixture thread that validates request order and returns deterministic bulk-string responses.

Fixture threadLocal socketpairPython clientFixture threadLocal socketpairPython clientRESP GET 0Request bytesValidate expected commandDeterministic bulk responseResponse bytesValidate complete payload

This is real operating-system socket communication and real protocol parsing.

It is not Redis execution, IPv4 TCP, TLS, replication or a Redis event-loop benchmark.

### **11.10 Deterministic workload**

Each response contains repeated copies of a deterministic byte:

```python
values = [
    bytes([i % 251]) * size
    for i in range(n)
]
```

The client validates the complete response independently:

```python
if v != bytes([i % 251]) * size:
    raise ProtocolError('value mismatch')
```

Expected checksum:

\\[ Checksum=size\sum\_{i=0}^{n-1}(i\bmod251) \\]

For 128 responses:

\\[ \sum\_{i=0}^{127}i=8128 \\]

Therefore:

| Payload size | Expected checksum |
| ------------ | ----------------- |
| 64 bytes     | 520,192           |
| 4,096 bytes  | 33,292,288        |

Every completed fixture trial validates both full payload equality and the aggregate checksum.

### **11.11 Actual synthetic TTL/LRU cache**

The cache model uses Python's `OrderedDict`.

```python
class Cache:
    def __init__(self, capacity, clock=time.monotonic):
        if type(capacity) is not int:
            raise ValueError('capacity')

        if not 1 <= capacity <= 1024:
            raise ValueError('capacity')

        self.capacity = capacity
        self.clock = clock
        self.data = OrderedDict()

        self.hits = 0
        self.misses = 0
        self.expired = 0
        self.evicted = 0
```

The constructor above is formatted for readability; the downloadable implementation contains the equivalent compact validation and initialization.

Actual expiration logic:

```python
def purge(self):
    now = self.clock()

    for k, (_, end) in list(self.data.items()):
        if end <= now:
            del self.data[k]
            self.expired += 1
```

Actual lookup logic:

```python
def get(self, k):
    self.purge()

    if k not in self.data:
        self.misses += 1
        return None

    self.hits += 1
    self.data.move_to_end(k)

    return self.data[k][0]
```

The model deliberately implements exact LRU with an entry-count limit and full expiration scans.

It does not implement Redis approximate eviction, byte-based memory limits or Redis active-expiration scheduling.

### **11.12 Cache correctness invariants**

For capacity \\(C\\):

\\[ 0\le |Cache|\le C \\]

For every returned cached value:

\\[ Expiry(key)>CurrentTime \\]

For completed lookups:

\\[ Lookups=Hits+Misses \\]

Eviction and expiration are counted separately.

The implementation injects a deterministic clock, avoiding dependence on real sleep durations for cache correctness tests.

## **12. Actual controlled experiments and regression evidence**

### **12.1 Experimental methodology**

Twelve actual socketpair protocol trials were executed.

Each trial processed 128 validated RESP requests and responses.

| Configuration | Payload     | Pipeline depth | Trials |
| ------------- | ----------- | -------------- | ------ |
| A             | 64 bytes    | 1              | 3      |
| B             | 64 bytes    | 8              | 3      |
| C             | 4,096 bytes | 1              | 3      |
| D             | 4,096 bytes | 8              | 3      |

Actual protocol trials

# **12**

Validated request-response pairs

# **1,536**

Actual Redis server trials

# **0**

Managed Redis trials

# **0**

### **12.2 Actual throughput results**

Successful validated fixture operations per second:

| Configuration      | Trial 1  | Trial 2  | Trial 3  |
| ------------------ | -------- | -------- | -------- |
| A — 64 B, depth 1  | 19,175.2 | 20,885.8 | 19,883.6 |
| B — 64 B, depth 8  | 39,405.3 | 25,935.0 | 1,783.0  |
| C — 4 KiB, depth 1 | 13,770.7 | 17,860.8 | 11,960.9 |
| D — 4 KiB, depth 8 | 19,686.8 | 14,719.9 | 22,517.5 |

### **12.3 Actual median throughput**

07K14K21K28K64 B · depth 164 B · depth 84 KiB · depth 14 KiB · depth 8

Observed median ratios:

\\[ Speedup\_{64B}= \frac{25935}{19883.6}\approx1.30 \\]

\\[ Speedup\_{4KiB}= \frac{19686.8}{13770.7}\approx1.43 \\]

These are observed fixture ratios, not general Redis pipelining speedups.

### **12.4 Actual throughput variability**

64 B · depth 1

64 B · depth 8

4 KiB · depth 1

4 KiB · depth 8

015K30K45KTrial 1Trial 2Trial 3

Configuration B exhibited substantial variability.

Its maximum observed throughput was approximately 22 times its minimum.

The available evidence does not establish the cause. Operating-system scheduling, container contention and interpreter behavior are possible explanations, but none was independently verified.

The low-throughput trial has been retained in the report rather than discarded.

### **12.5 Actual tail latency**

The following values are medians of the three individual trial p99 measurements, not pooled p99 values.

| Configuration      | Median trial p99 |
| ------------------ | ---------------- |
| A — 64 B, depth 1  | 0.211 ms         |
| B — 64 B, depth 8  | 2.235 ms         |
| C — 4 KiB, depth 1 | 0.150 ms         |
| D — 4 KiB, depth 8 | 0.573 ms         |

0 ms0.6 ms1.2 ms1.8 ms2.4 ms64 B · depth 164 B · depth 84 KiB · depth 14 KiB · depth 8

Pipelining improved median throughput in these experiments while increasing the reported tail-latency metric.

This is not contradictory: multiple responses are outstanding, and each response's latency is measured from the common batch start.

### **12.6 Actual protocol byte accounting**

Per 128-operation trial:

| Metric                 | 64-byte values | 4 KiB values |
| ---------------------- | -------------- | ------------ |
| Encoded request bytes  | 2,706          | 2,706        |
| Encoded response bytes | 9,088          | 525,440      |
| Business payload bytes | 8,192          | 524,288      |
| Validated checksum     | 520,192        | 33,292,288   |

For 64-byte responses:

\\[ Protocol\ overhead=9088-8192=896\ bytes \\]

For 4 KiB responses:

\\[ Protocol\ overhead=525440-524288=1152\ bytes \\]

These are application protocol bytes, not physical network wire bytes.

The experiment does not include Ethernet, IP, TCP or TLS overhead.

### **12.7 Measurement boundaries**

| Measurement       | Actual meaning                                            |
| ----------------- | --------------------------------------------------------- |
| Goodput           | Validated fixture responses divided by trial elapsed time |
| Response latency  | Time from batch start to parsed response                  |
| Checksum          | Sum of deterministic response bytes                       |
| Request bytes     | Encoded RESP command bytes                                |
| Response bytes    | Encoded RESP response bytes                               |
| Process resources | Whole Python process interval                             |
| Connection reuse  | One local socketpair per trial                            |

Both endpoints run inside the same Python process. CPU and memory measurements therefore include client and fixture-server work.

The timing also includes protocol encoding, parsing, validation and checksum calculation.

It cannot isolate server command execution time.

### **12.8 Actual cache expiration and eviction experiment**

The synthetic cache has capacity two and an injected clock.

Step 1

**Insert A and B**

A · TTL 2s

B · TTL 10s

Initial cache contents

Step 2

**Read A, then insert C**

A

C

B evicted as least recently used

Step 3

**Advance clock to 2 seconds**

C

A expires

Step 4

**Read C**

C

Valid cached result returned

Actual final counters:

Cache hits

# **2**

Cache misses

# **2**

Expired entries

# **1**

Evicted entries

# **1**

One valid entry remains.

The hit ratio is 50% for this deliberately constructed correctness scenario. It is not a representative banking cache workload.

### **12.9 Complete regression results**

Inherited baseline:

```plaintext
----------------------------------------------------------------------
Ran 100 tests in 11.895s

OK
```

Final regression:

```plaintext
----------------------------------------------------------------------
Ran 113 tests in 12.798s

OK
```

| New test            | Verified behavior                               |
| ------------------- | ----------------------------------------------- |
| `test_encode`       | Binary-safe request framing                     |
| `test_types`        | Simple strings, integers, arrays and nulls      |
| `test_error`        | Error response representation                   |
| `test_fragment`     | Byte-fragmented bulk response                   |
| `test_invalid`      | Malformed frames and invalid lengths            |
| `test_eof`          | Truncated response handling                     |
| `test_timeout`      | Actual socket receive timeout                   |
| `test_order`        | Multiple response ordering                      |
| `test_bounds`       | Invalid workload and request sizes              |
| `test_trial`        | Deterministic checksum and operation accounting |
| `test_cache`        | Hit, miss, expiration and eviction              |
| `test_cache_bounds` | Invalid cache capacity and TTL                  |
| `test_unavailable`  | Mocked unavailable-runtime reporting            |

**Complete regression passed**

**113/113**

100 inherited tests13 new tests

Actual evidence:

Structured measurements · Inherited baseline · Complete regression · Reproduction instructions.

## **13. Observability, managed implementation and practical laboratories**

### **13.1 Redis diagnostic architecture**

ASP.NET Core telemetryCorrelated performanceinvestigationStackExchange.RedisdiagnosticsRedis INFO metricsSLOWLOG and latencymonitoringOS CPU memory andnetwork metricsDatabase connection-poolmetricsIdentify limiting resourceControlled remediation

### **13.2 Essential Redis metrics**

| Metric                      | Diagnostic purpose                     |
| --------------------------- | -------------------------------------- |
| `instantaneous_ops_per_sec` | Recent command rate                    |
| `total_commands_processed`  | Cumulative command count               |
| `keyspace_hits`             | Successful key lookups                 |
| `keyspace_misses`           | Unsuccessful key lookups               |
| `expired_keys`              | Cumulative expiration count            |
| `evicted_keys`              | Cumulative eviction count              |
| `connected_clients`         | Connected clients                      |
| `blocked_clients`           | Clients waiting on blocking operations |
| `rejected_connections`      | Connection admission failures          |
| `used_memory`               | Redis allocation                       |
| `used_memory_rss`           | Resident process memory                |
| `latest_fork_usec`          | Recent fork duration                   |
| `master_repl_offset`        | Primary replication position           |
| `rdb_bgsave_in_progress`    | Snapshot activity                      |
| `aof_rewrite_in_progress`   | AOF rewrite activity                   |

Cumulative counters should generally be analyzed using interval deltas.

### **13.3 INFO commands**

```bash
redis-cli INFO server
redis-cli INFO memory
redis-cli INFO stats
redis-cli INFO clients
redis-cli INFO cpu
redis-cli INFO commandstats
redis-cli INFO replication
redis-cli INFO persistence
```

Command-specific CPU accounting may be available through `INFO commandstats`.

For a command with cumulative calls \\(N\\) and cumulative execution time \\(U\\):

\\[ MeanServiceTime=\frac{\Delta U}{\Delta N} \\]

Use the same observation interval for both counters.

### **13.4 Interval cache hit ratio**

\\[ h\_{interval}= \frac{\Delta Hits} {\Delta Hits+\Delta Misses} \\]

Do not calculate the current cache hit ratio solely from lifetime counters.

Also note that Redis keyspace hit statistics are key-lookup statistics, not necessarily complete business-request cache effectiveness.

### **13.5 SLOWLOG**

```bash
redis-cli SLOWLOG LEN

redis-cli SLOWLOG GET 20
```

SLOWLOG records commands exceeding a configured execution threshold.

It generally excludes network communication time, making it useful for distinguishing slow server execution from slow end-to-end client operations.

Slow-log entries may contain sensitive command arguments. Access and retention must be controlled.

### **13.6 Latency monitoring**

```bash
redis-cli LATENCY LATEST

redis-cli LATENCY HISTORY command

redis-cli LATENCY DOCTOR
```

Redis latency monitoring must be enabled and appropriately configured for useful event data.

`LATENCY DOCTOR` does not replace application latency histograms or distributed traces.

### **13.7 Memory investigation**

```bash
redis-cli MEMORY STATS

redis-cli MEMORY USAGE account:1001:summary

redis-cli OBJECT ENCODING account:1001:summary
```

For a large nested collection, memory estimation may involve sampling.

Avoid expensive full-collection inspection on a busy production instance.

### **13.8 Keyspace inspection**

```bash
redis-cli --scan --pattern 'account:*'
```

Prefer incremental scanning over a large production `KEYS` operation.

`SCAN` is not a transactional snapshot. Concurrent modifications can affect traversal results, and duplicate entries may be returned.

### **13.9 Client diagnostics**

StackExchange.Redis timeout messages may include indicators describing:

- Outstanding commands.
- Commands waiting to be written.
- Commands awaiting responses.
- Socket state.
- Completion scheduling.
- Worker-thread availability.
- Connection state.

Field names and semantics vary across client versions.

A Redis timeout can originate from client-side resource starvation even when the Redis server has low CPU utilization.

### **13.10 Operating-system diagnostics**

Linux examples:

```bash
pidstat -p <REDIS_PID> 1

pidstat -t -p <REDIS_PID> 1

ss -tinp

vmstat 1

cat /proc/<REDIS_PID>/status

cat /proc/<REDIS_PID>/smaps_rollup
```

Investigate CPU scheduling, context switches, resident memory, private dirty pages, socket queues and storage-related stalls.

For container deployments, also inspect cgroup CPU throttling and memory events.

### **13.11 Actual C# laboratory source**

The new `RedisLab` project targets .NET 8.

```xml
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
    <ImplicitUsings>enable</ImplicitUsings>
  </PropertyGroup>

  <ItemGroup>
    <PackageReference
      Include="StackExchange.Redis"
      Version="2.8.16" />
  </ItemGroup>
</Project>
```

The package version was selected as a reproducible educational dependency, not as a claim that it is the latest or recommended production version.

The actual source:

- Requires an explicitly supplied loopback port.
- Reuses one `ConnectionMultiplexer`.
- Tests pipeline depths 1, 8 and 32.
- Uses unique test keys with 60-second expiration.
- Serializes deterministic integer values.
- Validates every returned value.
- Records operation counts, elapsed time and process-wide managed allocation.
- Configures connection and command timeouts.

Representative actual workload:

```csharp
foreach (int depth in new[] { 1, 8, 32 })
{
    long checksum = 0;

    var samples = new List<double>();

    long allocated =
        GC.GetTotalAllocatedBytes(true);

    var sw = Stopwatch.StartNew();

    for (int i = 0; i < n; i += depth)
    {
        var ids = Enumerable.Range(
            i, Math.Min(depth, n - i)
        ).ToArray();

        long start = Stopwatch.GetTimestamp();

        var writes = await Task.WhenAll(
            ids.Select(j =>
                db.StringSetAsync(
                    prefix + j,
                    JsonSerializer.Serialize(j),
                    TimeSpan.FromSeconds(60))));

        if (writes.Any(x => !x))
            return 3;

        var reads = await Task.WhenAll(
            ids.Select(async j =>
            {
                var value = await db.StringGetAsync(
                    prefix + j);

                if (value.IsNull ||
                    JsonSerializer.Deserialize<int>(
                        value.ToString()) != j)
                {
                    throw new InvalidDataException(
                        "checksum");
                }

                return (
                    j,
                    ms: Stopwatch.GetElapsedTime(start)
                        .TotalMilliseconds
                );
            }));

        foreach (var r in reads)
        {
            checksum += r.j;
            samples.Add(r.ms);
        }
    }

    sw.Stop();

    if (checksum != n * (n - 1) / 2)
        return 4;

    Console.WriteLine(
        JsonSerializer.Serialize(new
        {
            depth,
            operations = 2 * n,
            checksum,
            elapsed_s = sw.Elapsed.TotalSeconds,
            allocated_bytes =
                GC.GetTotalAllocatedBytes(true)
                - allocated,
            batch_latency_ms = samples
        }));
}
```

### **13.12 Managed measurement semantics**

The project uses:

```csharp
GC.GetTotalAllocatedBytes(true)
```

This is process-wide managed allocation accounting.

It avoids the mistake of using `GC.GetAllocatedBytesForCurrentThread()` across asynchronous suspension points where continuations may migrate between threads.

The latency samples include the batch's write phase and read phase. They are not isolated `GET` latencies.

Expected source-derived results per pipeline depth:

| Property       | Expected value |
| -------------- | -------------- |
| SET operations | 128            |
| GET operations | 128            |
| Total commands | 256            |
| Read checksum  | 8,128          |

Across three depths, the project intends to execute 768 commands.

These are expected values from source inspection, not observed managed results.

### **13.13 Lab A — reproduce actual BankPerf experiments**

```bash
unzip bankperf_v11.zip -d bankperf_v11

cd bankperf_v11

python3 -m unittest discover -v

python3 redis_lab.py > redis-local.json
```

No external Python dependencies are required.

### **13.14 Lab B — protocol validation**

```python
import socket
from redis_lab import Reader

a, b = socket.socketpair()

with a, b:
    b.sendall(
        b'*3\r\n'
        b'+OK\r\n'
        b':42\r\n'
        b'$5\r\nhello\r\n'
    )

    result = Reader(a).read()

    assert result == [
        b'OK',
        42,
        b'hello'
    ]
```

The equivalent supported response types are covered by the executed regression suite.

### **13.15 Lab C — isolated Redis server**

The following experiments are proposed for a machine with Redis installed.

Use a new disposable instance on a verified unused port. Do not point these commands at an existing shared or production server.

In one terminal:

```bash
LAB_DIR=$(mktemp -d)

redis-server \
  --bind 127.0.0.1 \
  --protected-mode yes \
  --port 16379 \
  --dir "$LAB_DIR" \
  --save "" \
  --appendonly no \
  --maxmemory 64mb \
  --maxmemory-policy allkeys-lru
```

In another terminal:

```bash
redis-cli -p 16379 PING

redis-cli -p 16379 INFO server

redis-cli -p 16379 INFO memory
```

This configuration intentionally disables persistence for a disposable performance laboratory.

It is not a production Redis configuration.

### **13.16 Lab D — actual server throughput**

```bash
redis-benchmark \
  -h 127.0.0.1 \
  -p 16379 \
  -n 10000 \
  -c 8 \
  -P 1 \
  -d 64 \
  -t set,get
```

Repeat with pipeline depth eight:

```bash
redis-benchmark \
  -h 127.0.0.1 \
  -p 16379 \
  -n 10000 \
  -c 8 \
  -P 8 \
  -d 64 \
  -t set,get
```

Repeat with payload sizes 256, 1,024 and 4,096 bytes.

Record:

| Experimental dimension | Measurement                         |
| ---------------------- | ----------------------------------- |
| Pipeline depth         | Throughput and latency              |
| Payload size           | Bandwidth and memory                |
| Client concurrency     | Queueing and saturation             |
| Key distribution       | Cache locality and hot-key behavior |
| Server CPU             | Execution capacity                  |
| Client CPU             | Protocol-generation bottleneck      |
| RSS                    | Memory overhead                     |

`redis-benchmark` provides workload performance measurements, but a separate correctness-validation client is still required for business-value verification.

These Redis server experiments were not executed in the current environment.

### **13.17 Lab E — actual expiration and memory**

Against the isolated instance:

```bash
redis-cli -p 16379 SET lab:ttl value PX 500

redis-cli -p 16379 PTTL lab:ttl

redis-cli -p 16379 MEMORY USAGE lab:ttl

sleep 1

redis-cli -p 16379 EXISTS lab:ttl

redis-cli -p 16379 INFO stats
```

Validate that the key becomes unavailable and inspect the interval change in expiration counters.

Physical reclamation and logical expiration are distinct observations.

### **13.18 Lab F — managed Redis validation**

On a compatible .NET development machine:

```bash
dotnet --info

dotnet --list-sdks

dotnet --list-runtimes
```

Validate inherited projects first:

```bash
for project in RuntimeLab GcLab AsyncLab HttpLab EfLab AdoLab
do
    dotnet build "$project" -c Release || exit 1
done
```

Then restore and execute the new laboratory:

```bash
dotnet restore RedisLab

dotnet build RedisLab -c Release

dotnet run --project RedisLab -c Release -- 16379
```

The Redis instance must be the disposable local instance described above.

No managed compilation or package restoration was performed during this lesson.

### **13.19 Lab G — BenchmarkDotNet**

Illustrative benchmark:

```csharp
using BenchmarkDotNet.Attributes;
using StackExchange.Redis;

[MemoryDiagnoser]
public class RedisReadBenchmarks
{
    private IConnectionMultiplexer _mux = null!;
    private IDatabase _db = null!;

    private readonly string _key =
        $"bankperf:benchmark:{Guid.NewGuid():N}";

    [GlobalSetup]
    public void Setup()
    {
        _mux = ConnectionMultiplexer.Connect(
            "127.0.0.1:16379");

        _db = _mux.GetDatabase();

        _db.StringSet(
            _key,
            new byte[256],
            TimeSpan.FromMinutes(10));
    }

    [Benchmark(Baseline = true)]
    public Task<RedisValue> SingleRead()
    {
        return _db.StringGetAsync(_key);
    }

    [Benchmark(OperationsPerInvoke = 16)]
    public Task<RedisValue[]> Pipeline16()
    {
        return Task.WhenAll(
            Enumerable.Range(0, 16)
                .Select(_ =>
                    _db.StringGetAsync(_key)));
    }

    [GlobalCleanup]
    public void Cleanup()
    {
        _db.KeyDelete(_key);
        _mux.Dispose();
    }
}
```

BenchmarkDotNet is useful for controlled client-side comparisons. A remote service introduces external variability that must be measured separately.

This example was not compiled or executed.

## **14. Enterprise banking Redis architecture**

### **14.1 Redis as a performance layer**

Payment and account APIsAdmission controlApplication cache policyRedisCache hit?Validate freshness contractSingle-flight loadingDatabase concurrency limiterADO.NET connection poolAuthoritative bankingdatabaseVersioned cache fillTransactional outbox / CDCCache invalidationYesNo

Redis improves read efficiency and protects downstream systems. The authoritative database remains responsible for financial state and transaction correctness.

### **14.2 Banking workload classification**

| Workload                         | Redis suitability                      | Required correctness                  |
| -------------------------------- | -------------------------------------- | ------------------------------------- |
| Currency reference data          | High                                   | Version and effective-date validation |
| Branch information               | High                                   | Bounded freshness                     |
| Account display summary          | Conditional                            | Versioned or bounded-stale data       |
| Authoritative available balance  | Restricted                             | Transactional database authority      |
| Payment idempotency acceleration | Conditional                            | Durable database receipt              |
| API rate limiting                | High                                   | Defined failure policy                |
| User sessions                    | Conditional                            | Security and revocation requirements  |
| Fraud features                   | High                                   | Freshness and model semantics         |
| Settlement progress display      | High                                   | Durable authoritative checkpoint      |
| Financial ledger                 | Generally unsuitable as ordinary cache | Durable atomic postings               |

### **14.3 Account-summary caching**

A representative cached value:

```json
{
  "accountId": 1001,
  "currency": "SGD",
  "displayBalanceMinor": 125000,
  "version": 42,
  "asOfUtc": "2026-12-29T00:00:00Z"
}
```

The fields are illustrative.

A cache entry must carry enough metadata for the application to determine whether its freshness is acceptable.

A display balance and an authoritative debit-authorization balance are different contracts.

### **14.4 Cache invalidation through CDC**

RedisCDC consumerOutboxDatabasePayment serviceRedisCDC consumerOutboxDatabasePayment serviceBegin financial transactionPersist debit and creditPersist invalidation eventCommitCommitted resultDeliver account versionInvalidate or update versioned cache

The outbox record must be committed atomically with the financial changes.

The CDC consumer must tolerate duplicates, delayed delivery and restart.

### **14.5 Payment idempotency**

Unsafe design:

```plaintext
Redis SET NX succeeds
    → Execute payment
    → Redis key disappears after failover
    → Duplicate payment becomes possible
```

Safer architecture:

Payment request withoperation IDOptional Redis receipt lookupAuthoritative receiptavailable?Return permitted cachedresponseDatabase transactionUnique durable operation IDAtomic ledger postingsDurable operation receiptCommitBest-effort Redis receiptcacheCached valid receiptMissing or uncertain

The durable uniqueness constraint and transaction establish correctness. Redis accelerates retrieval.

### **14.6 Cache outage and database overload**

Consider a banking API receiving 20,000 read requests/s.

Normal cache hit ratio: 99%.

Database connection holding time: 25 ms.

Normal offered database connection demand:

\\[ 20000(1-0.99)(0.025)=5 \\]

During complete cache failure:

\\[ 20000(1-0)(0.025)=500 \\]

The database connection demand increases 100-fold.

### **Cache outage and database capacity model**

Incoming reads per second

**20,000**

Cache hit ratio

**99.0%**

Database connection holding time

**25 ms**

Database connection budget

**100**

Backend reads/s

# **200**

Mean offered connection demand

# **5.0**

Offered pool utilization

# **5.0%**

Ideal lease capacity/s

# **4,000**

Modeled remaining connection capacity: 95.0.Simulate complete cache outageReset baselineIllustrative Little's Law model. Excludes write traffic, retries, duplicate cache fills, database CPU limits and burstiness.

### **14.7 Hot-account workload**

A single high-traffic account can dominate one Redis shard.

Adding more shards does not necessarily improve throughput for that individual key.

Possible mitigations include local read caches, read replicas where stale reads are acceptable, request coalescing, data partitioning and reducing per-request computation.

Do not split authoritative financial state merely to distribute cache traffic.

### **14.8 Fraud-feature caching**

Fraud systems often need low-latency access to:

- Recent transaction counts.
- Device risk indicators.
- Merchant statistics.
- Geographic activity.
- Customer behavior features.

Redis can support these access patterns, but feature windows, late events, duplicate events and freshness must be defined explicitly.

Approximate features may be acceptable for risk scoring while remaining unsuitable for financial accounting.

### **14.9 Sensitive-data retention**

Redis TTL is not a guaranteed secure-erasure mechanism.

Sensitive information may remain in persistence files, replicas, backups, allocator pages, crash dumps or diagnostic logs.

Banking controls should address TLS, ACLs, network isolation, least privilege, retention policy, data minimization, encryption requirements and backup handling.

Never expose Redis directly to the public internet or use logical database numbers as security boundaries.

## **15. Production runbooks, engineering decisions and technical debt**

### **15.1 Runbook — Redis latency incident**

| Step | Investigation                                      |
| ---- | -------------------------------------------------- |
| 1    | Identify affected commands, clients and shards     |
| 2    | Inspect application p50, p95 and p99 latency       |
| 3    | Inspect client queueing and outstanding operations |
| 4    | Inspect Redis CPU and command statistics           |
| 5    | Inspect SLOWLOG and latency events                 |
| 6    | Investigate hot keys and oversized responses       |
| 7    | Inspect memory, eviction and fragmentation         |
| 8    | Inspect persistence and replication activity       |
| 9    | Inspect network and operating-system scheduling    |
| 10   | Apply bounded mitigation and validate recovery     |

### **15.2 Diagnostic decision tree**

High Redis client latencyServer execution slow?Inspect SLOWLOG andcommandstatsExpensive commands?Reduce command complexityand payloadInspect CPU persistenceexpirationInspect client queues andnetworkingClient resource pressure?Inspect GC and thread poolInspect sockets and topologyControlled remediationYesYesNoNoYesNo

### **15.3 Runbook — cache hit-ratio collapse**

| Evidence                      | Potential cause          | Investigation                    |
| ----------------------------- | ------------------------ | -------------------------------- |
| Expirations spike             | Synchronized TTL         | Inspect TTL distribution         |
| Evictions spike               | Memory pressure          | Inspect maxmemory and dataset    |
| Misses rise after deployment  | Key-format change        | Compare application versions     |
| Misses rise after failover    | Missing replicated state | Inspect replication and recovery |
| Misses concentrate on one key | Hot-key expiration       | Single-flight effectiveness      |
| Database pool saturates       | Backend amplification    | Bound miss concurrency           |

Protect the authoritative database before attempting aggressive cache repopulation.

### **15.4 Runbook — Redis memory incident**

Distinguish these cases:

| Symptom                                   | Likely investigation                                 |
| ----------------------------------------- | ---------------------------------------------------- |
| `used_memory` grows                       | Dataset, buffers or metadata growth                  |
| RSS grows while allocation remains stable | Allocator retention, fragmentation or other mappings |
| RSS spikes during persistence             | Fork and copy-on-write                               |
| Evictions increase                        | Dataset exceeds configured memory policy             |
| Client memory grows                       | Slow readers and output buffering                    |
| Container OOM occurs below `maxmemory`    | Non-eviction-accounted memory and process overhead   |

Avoid blindly increasing `maxmemory` when the process is already close to its container limit.

### **15.5 Runbook — Redis failover**

Redis connection failureBound retriesDiscover current primary ortopologyVerify service readinessRestore bounded trafficGradually refill cachesValidate versions andbackend capacity

For operations that affect business state, independently resolve unknown outcomes using the authoritative system.

### **15.6 Engineering decision matrix**

| Requirement              | Candidate design              | Main trade-off                      |
| ------------------------ | ----------------------------- | ----------------------------------- |
| Frequent small reads     | Shared multiplexer            | Shared connection interference      |
| High RTT                 | Bounded pipelining            | More outstanding work               |
| Multiple same-slot reads | `MGET`                        | Response size and slot restrictions |
| Static reference data    | Long TTL                      | Freshness management                |
| Frequently changing data | Versioned cache with CDC      | Invalidation complexity             |
| Hot-key expiration       | Single-flight loading         | Coordination scope                  |
| Memory-constrained cache | Admission and eviction policy | Hit-ratio trade-off                 |
| Large objects            | Bounded representation        | Additional application design       |
| Payment idempotency      | Durable database receipt      | Additional authoritative lookup     |
| Distributed ownership    | Fencing-aware protocol        | Stronger coordination requirements  |
| Cache failover           | Bounded recovery and retries  | Temporary reduced service           |
| Persistent Redis data    | Explicit RDB/AOF policy       | CPU, memory and storage overhead    |

### **15.7 Architecture decision records**

Continuing from ADR-PERF-157:

| ADR          | Decision                                            |
| ------------ | --------------------------------------------------- |
| ADR-PERF-158 | Extend the actual BankPerf v0.10 archive            |
| ADR-PERF-159 | Preserve all 75 inherited files                     |
| ADR-PERF-160 | Execute inherited regression before implementation  |
| ADR-PERF-161 | Detect Redis, Valkey and managed capabilities       |
| ADR-PERF-162 | Do not contact external Redis servers automatically |
| ADR-PERF-163 | Implement bounded RESP2 encoding                    |
| ADR-PERF-164 | Implement bounded incremental response parsing      |
| ADR-PERF-165 | Preserve error-response ordering                    |
| ADR-PERF-166 | Use per-response monotonic receive deadlines        |
| ADR-PERF-167 | Validate complete deterministic payloads            |
| ADR-PERF-168 | Measure actual local socket communication           |
| ADR-PERF-169 | Separate socket fixtures from Redis server evidence |
| ADR-PERF-170 | Implement deterministic exact-LRU cache model       |
| ADR-PERF-171 | Inject clock for expiration correctness             |
| ADR-PERF-172 | Reuse one managed connection multiplexer            |
| ADR-PERF-173 | Use process-wide managed allocation accounting      |
| ADR-PERF-174 | Retain anomalous benchmark trials                   |
| ADR-PERF-175 | Preserve unresolved managed execution limitations   |

### **15.8 Risk register**

| Risk                              | Severity | Control                                |
| --------------------------------- | -------- | -------------------------------------- |
| Stale authoritative balance       | Critical | Database authority                     |
| Duplicate financial effects       | Critical | Durable idempotency                    |
| Stale lock owner                  | Critical | Fencing enforcement                    |
| Sensitive-data exposure           | Critical | ACLs, TLS and retention controls       |
| Cache outage overloads database   | High     | Admission and bounded miss concurrency |
| Acknowledged Redis writes lost    | High     | Explicit durability contract           |
| Hot-key saturation                | High     | Workload-specific isolation            |
| Persistence memory spike          | High     | Copy-on-write headroom                 |
| Client timeout amplification      | High     | Bounded outstanding work               |
| Protocol parser misuse            | High     | Bounds and connection retirement       |
| Unverified managed implementation | High     | Compilation and integration tests      |
| Misleading fixture benchmarks     | High     | Explicit measurement boundaries        |

### **15.9 Technical debt**

Continuing from PERF-TD301:

| ID         | Outstanding capability                         |
| ---------- | ---------------------------------------------- |
| PERF-TD302 | Resolve inherited managed compilation          |
| PERF-TD303 | Compile and execute RedisLab                   |
| PERF-TD304 | Verify StackExchange.Redis package restoration |
| PERF-TD305 | Independently enumerate targeting packs        |
| PERF-TD306 | Establish disposable Redis server environment  |
| PERF-TD307 | Implement automated isolated server lifecycle  |
| PERF-TD308 | Execute actual GET and SET benchmarks          |
| PERF-TD309 | Execute actual MGET comparisons                |
| PERF-TD310 | Measure real Redis TCP pipelining              |
| PERF-TD311 | Measure physical connection reuse              |
| PERF-TD312 | Add real Redis concurrency sweeps              |
| PERF-TD313 | Add Redis INFO interval collection             |
| PERF-TD314 | Add actual Redis expiration experiments        |
| PERF-TD315 | Add actual byte-based eviction experiments     |
| PERF-TD316 | Measure Redis allocator fragmentation          |
| PERF-TD317 | Add RDB fork and copy-on-write experiments     |
| PERF-TD318 | Add AOF durability experiments                 |
| PERF-TD319 | Add replication and resynchronization          |
| PERF-TD320 | Add Sentinel failover validation               |
| PERF-TD321 | Add Redis Cluster redirection tests            |
| PERF-TD322 | Add RESP3 support                              |
| PERF-TD323 | Add TLS and authentication                     |
| PERF-TD324 | Add protocol fuzzing                           |
| PERF-TD325 | Add whole-operation deadline enforcement       |
| PERF-TD326 | Add structured per-trial failure reporting     |
| PERF-TD327 | Add managed timeout and reconnect experiments  |
| PERF-TD328 | Add managed result-report validation           |
| PERF-TD329 | Add randomized trial order and warm-up         |
| PERF-TD330 | Investigate observed throughput variability    |
| PERF-TD331 | Add statistically supported regression gates   |
| PERF-TD332 | Add upstream source checkout and inspection    |
| PERF-TD333 | Add integrated Redis-to-database workload      |
| PERF-TD334 | Add durable invalidation and stale-fill tests  |
| PERF-TD335 | Add managed GC and thread-pool diagnostics     |

### **15.10 Explicit implementation limitations**

The requested inherited-package extension, complete Python regression testing and protocol fallback experiments were achieved. The full Redis server and managed integration laboratory was not.

| Area                            | Actual limitation                                                            |
| ------------------------------- | ---------------------------------------------------------------------------- |
| Redis server                    | No discoverable executable                                                   |
| Valkey                          | No discoverable executable                                                   |
| Managed environment             | No discoverable dotnet executable                                            |
| Managed projects                | Seven projects remain unverified                                             |
| Redis server measurements       | None obtained                                                                |
| Managed allocation measurements | None obtained                                                                |
| Protocol transport              | Local socketpair, not TCP                                                    |
| RESP support                    | Bounded RESP2 subset                                                         |
| Cache eviction                  | Exact synthetic LRU, not Redis approximation                                 |
| Cache capacity                  | Entry count, not byte-based maxmemory                                        |
| Cache expiration                | Full scan with injected clock                                                |
| Cache concurrency               | Single-threaded model                                                        |
| Managed orchestration           | Capability reporting only; no automated build or execution                   |
| Managed timeout handling        | Configured provider timeouts, no dedicated timeout-injection test            |
| Managed reporting               | Source-generated JSON, not independently parsed by Python                    |
| Failure reporting               | Some fixture failures raise exceptions instead of preserving partial reports |
| Timing                          | Per-response deadlines, not strict whole-trial deadlines                     |
| Resource accounting             | Both socket endpoints share process metrics                                  |
| Statistics                      | Three fixed-order trials per configuration                                   |
| Source investigation            | No upstream source checkout                                                  |
| Persistence and replication     | Theory and proposed labs only                                                |

I selected the 64-byte and 4 KiB payloads, pipeline depths, workload bounds, synthetic cache capacity and managed package version for educational reproducibility. These are not production sizing recommendations.

BankPerf v0.11 should therefore be treated as a tested RESP2 protocol and synthetic cache laboratory, with an unverified StackExchange.Redis source project.

## **16. References, engineering summary and next milestone**

### **16.1 Technical references**

| Topic                  | Reference                                                                                                              |
| ---------------------- | ---------------------------------------------------------------------------------------------------------------------- |
| Redis documentation    | [Redis documentation](https://redis.io/docs/latest/?utm_source=chatgpt.com)                                            |
| Redis source           | [redis/redis](https://github.com/redis/redis?utm_source=chatgpt.com)                                                   |
| RESP protocol          | [Redis protocol specification](https://redis.io/docs/latest/develop/reference/protocol-spec/?utm_source=chatgpt.com)   |
| Commands               | [Redis command reference](https://redis.io/docs/latest/commands/?utm_source=chatgpt.com)                               |
| Pipelining             | [Redis pipelining](https://redis.io/docs/latest/develop/using-commands/pipelining/?utm_source=chatgpt.com)             |
| Persistence            | [Redis persistence](https://redis.io/docs/latest/operate/oss_and_stack/management/persistence/?utm_source=chatgpt.com) |
| Eviction               | [Redis eviction](https://redis.io/docs/latest/develop/reference/eviction/?utm_source=chatgpt.com)                      |
| Replication            | [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/?utm_source=chatgpt.com) |
| .NET client            | [StackExchange.Redis documentation](https://stackexchange.github.io/StackExchange.Redis/?utm_source=chatgpt.com)       |
| Client source          | [StackExchange.Redis repository](https://github.com/StackExchange/StackExchange.Redis?utm_source=chatgpt.com)          |
| Memory allocator       | [jemalloc](https://jemalloc.net/?utm_source=chatgpt.com)                                                               |
| Compatible alternative | [Valkey documentation](https://valkey.io/topics/?utm_source=chatgpt.com)                                               |

These references are supplied for further technical investigation and were not live-verified during this lesson.

### **16.2 Essential engineering principles**

| Principle                                           | Engineering implication                           |
| --------------------------------------------------- | ------------------------------------------------- |
| Redis is not entirely single-threaded               | Distinguish command execution from auxiliary work |
| In-memory does not mean constant latency            | Analyze complexity and resource contention        |
| Pipelining is not parallel command execution        | Understand outstanding operations                 |
| Throughput and tail latency can diverge             | Measure both                                      |
| Cache hit ratio protects backend capacity           | Model failure scenarios                           |
| Expiration is not eviction                          | Track separate causes                             |
| TTL is not secure erasure                           | Enforce broader retention controls                |
| Redis atomicity is not relational rollback          | Design explicit invariants                        |
| Replication is generally asynchronous               | Account for acknowledged-write loss               |
| `maxmemory` is not an RSS limit                     | Reserve process headroom                          |
| Multiplexing is not ADO.NET leasing                 | Reuse appropriate client abstractions             |
| Cancellation does not guarantee nonexecution        | Resolve unknown outcomes                          |
| Cache state is not financial authority              | Preserve durable transaction correctness          |
| Protocol fixture throughput is not Redis throughput | Maintain evidence boundaries                      |

### **16.3 BankPerf implementation evolution**

**BankPerf v0.1**

Lesson 59 — End-to-End Performance Engineering

10 tests

**BankPerf v0.2**

Lesson 60 — Operating System Performance

19 tests

**BankPerf v0.3**

Lesson 61 — CPU & Memory Performance

25 tests

**BankPerf v0.4**

Lesson 62 — Network Performance Engineering

35 tests

**BankPerf v0.5**

Lesson 63 — .NET Runtime & CLR Internals

46 tests

**BankPerf v0.6**

Lesson 64 — .NET Garbage Collection

60 tests

**BankPerf v0.7**

Lesson 65 — C# Async/Await & Thread Pool Internals

73 tests

**BankPerf v0.8**

Lesson 66 — ASP.NET Core Performance

81 tests

**BankPerf v0.9**

Lesson 67 — EF Core Performance Engineering

90 tests

**BankPerf v0.10**

Lesson 68 — ADO.NET & Connection Pooling

100 tests

**BankPerf v0.11**

Lesson 69 — Redis Performance Engineering

113 tests

**BankPerf v0.12 — Next**

Messaging Performance Engineering

Python regression progression. Managed execution remains outstanding for Lessons 63–69.

### **16.4 Remaining Phase 05 roadmap**

| Lesson | Topic                              | BankPerf |
| ------ | ---------------------------------- | -------- |
| 70     | Messaging Performance Engineering  | v0.12    |
| 71     | API & Microservices Performance    | v0.13    |
| 72     | Container & Kubernetes Performance | v0.14    |
| 73     | Distributed Tracing & Profiling    | v0.15    |
| 74     | End-to-End Performance Capstone    | v1.0     |

### **16.5 Master curriculum progress**

Overall curriculum coverage

# **66.35%**

69 of 104 lessons

Phase 05 coverage

# **68.75%**

11 of 16 lessons

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

11/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

35 lessons remaining. Curriculum coverage is not independently assessed mastery.

# **Next lesson — Lesson 70: Messaging Performance Engineering**

Lesson 70 will revisit the distributed messaging architecture from Lesson 57, focusing on broker internals, producer and consumer performance, batching, asynchronous processing, durable acknowledgements, backpressure and financial message-processing correctness.

### **Proposed BankPerf v0.12 architecture**

Payment transactionTransactional outboxMessage producerSerialization and batchingMessage brokerPartitions or queuesConsumer concurrencyBounded processing pipelineIdempotent financial handlerDatabase connection poolDurable business effectsAcknowledgement or offsetcommitBroker telemetryConsumer lag and latency

### **Complete Lesson 70 prompt**

Start Lesson 70 — Messaging Performance Engineering.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include messaging architecture, queues, topics, partitions, consumer groups, brokers, producers, consumers, push versus pull delivery, competing consumers, publish-subscribe, message ordering, partition affinity, routing, message framing, serialization, compression, batching, buffering, pipelining, acknowledgements, publisher confirms and asynchronous message processing.

Include Apache Kafka internals, append-only partition logs, record batches, log segments, sparse indexes, page cache, sequential I/O, zero-copy where supported, producer accumulators, linger, batch size, buffer memory, compression, broker request queues, replication, ISR, high watermarks, leader epochs, producer epochs, idempotent producers, transactions, consumer polling, offset commits, group coordination and rebalancing.

Include RabbitMQ architecture, exchanges, queues, bindings, AMQP, channels, publisher confirms, consumer acknowledgements, prefetch, quorum queues, classic queues, streams, flow control, memory alarms, disk alarms and dead-lettering.

Include Azure Service Bus architecture, queues, topics, subscriptions, AMQP connections, message locks, PeekLock, ReceiveAndDelete, settlement, lock renewal, prefetch, sessions, duplicate detection, scheduled delivery, dead-letter queues, transactions, throughput units or capacity concepts where applicable, and managed-service implementation boundaries.

Compare Kafka, RabbitMQ, Azure Service Bus, Redis Streams, Azure Event Hubs and in-process Channel\<T> pipelines. Clearly distinguish broker-specific semantics, documented contracts and version-dependent internals.

Include mathematical models for producer throughput, consumer throughput, Little's Law, queue growth, backlog recovery, consumer lag, partition capacity, batching efficiency, compression ratio, network bandwidth, replication amplification, storage throughput, acknowledgement latency, retry amplification, outstanding messages, prefetch capacity and tail latency.

Correlate messaging performance with Lessons 57 and 59–69, including durable messaging, transactional outbox, CDC, operating-system scheduling, page cache, CPU caches, networking, CLR allocation, garbage collection, asynchronous execution, ASP.NET Core, EF Core, ADO.NET connection pools and Redis cache protection.

Include at-most-once, at-least-once and scoped exactly-once semantics, durable acknowledgements, duplicate delivery, message identity, idempotent consumers, transactional inbox, outbox publication, poison messages, retry budgets, delayed retries, dead-letter queues, replay, ordering violations, unknown outcomes and financial correctness.

Implement BankPerf v0.11 to v0.12 using the actual previous package. Inspect and preserve all inherited files and regression tests. Execute the complete inherited baseline before implementation.

Carry forward unresolved managed compilation and execution limitations from Lessons 63–69 and the unavailable Redis server validation from Lesson 69.

Detect actual .NET SDK, runtime, targeting packs, Kafka, RabbitMQ, Redis, compatible local messaging brokers, Java runtime, Python messaging clients, container capabilities and diagnostic tools.

Where compatible local brokers are available, execute bounded actual messaging experiments using isolated disposable environments. Do not change configuration or publish test messages to existing shared or production brokers.

Implement a bounded producer-consumer messaging performance laboratory covering message framing, deterministic payloads, bounded queues, batching, consumer concurrency, acknowledgements, backpressure, slow consumers, duplicate delivery, retries, ordering, poison-message handling and backlog recovery.

Where feasible, reuse the actual BankDDS durable messaging implementation from Lesson 57 for a separate durable messaging experiment. Inspect its actual source and clearly distinguish local SQLite durability from distributed broker replication.

Implement reproducible C# messaging laboratory source using Channel\<T> and representative Kafka, RabbitMQ or Azure Service Bus client integrations where appropriate.

Measure validated message counts, unique business effects, checksums, elapsed time, throughput, goodput, queueing delay, processing time, acknowledgement latency, end-to-end latency percentiles, backlog depth, retry counts, duplicate counts, dead-letter counts, payload bytes, process resources and managed allocation where supported.

Use bounded workloads, deterministic fixtures, independent correctness checks, explicit deadlines, cancellation-safe ownership, graceful shutdown and structured failure reporting.

If actual brokers or managed execution are unavailable, execute the supported local laboratories and provide reproducible source. Explicitly distinguish synthetic queue experiments, actual durable local storage experiments, unavailable broker measurements and unavailable managed measurements.

Do not fabricate Kafka, RabbitMQ, Azure Service Bus, Redis Streams, managed allocation or distributed durability measurements.

Implement meaningful regression tests covering message framing, configuration bounds, checksum validation, queue capacity, backpressure, ordering, duplicate delivery, acknowledgement ownership, retries, poison messages, timeout handling, shutdown, unavailable-runtime handling and inherited compatibility.

Execute the complete inherited and new regression suite. Preserve inherited files byte-for-byte unless a necessary compatibility change is explicitly documented.

Include representative Kafka, RabbitMQ and .NET client source-code investigation, producer and consumer diagrams, broker storage diagrams, batching sequences, replication and acknowledgement sequences, Python implementations, C# implementations, BenchmarkDotNet examples, broker metrics, consumer lag diagnostics, EventPipe, dotnet-counters, dotnet-trace and operating-system diagnostics.

Include enterprise banking scenarios for payment events, settlement pipelines, transactional outbox, financial reconciliation, duplicate payment prevention, consumer database pool exhaustion, retry storms, poison messages, delayed events, partition hotspots, ordered account processing, message replay, failover and authoritative financial correctness.

Include controlled laboratories, actual implementation evidence, production runbooks, engineering decision matrices, architecture decision records, risk register, technical debt and explicit implementation limitations.

Provide downloadable BankPerf v0.12 source code, structured measurement reports, complete regression evidence and reproducible execution instructions.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 70 — Messaging Performance Engineering&#x20;

**Lesson 69 completed at the curriculum level.** BankPerf v0.11 preserves all 75 inherited files, passes all 113 Python regression tests and records 12 actual socket-protocol experiments covering 1,536 validated request-response pairs, together with deterministic cache expiration and eviction validation.

Actual Redis server execution, managed StackExchange.Redis validation, persistence, replication and cluster performance measurements remain outstanding.
