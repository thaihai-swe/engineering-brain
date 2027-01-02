# **Lesson 79 — Azure Cosmos DB Engineering**

## **Phase 06 — Cloud Data Platform Engineering**

Azure Cosmos DB introduces a fundamentally different database engineering model from the relational systems studied in Lessons 75–78.

Instead of primarily managing database instances, buffer pools, transaction logs, query memory and relational execution plans, engineers must reason about distributed partitions, Request Units, replica sets, consistency guarantees, data locality and globally distributed workloads.

For enterprise banking systems, the central engineering challenge is:

**How can we achieve predictable performance and global scalability without compromising financial correctness, consistency or operational reliability?**

This lesson focuses primarily on **Azure Cosmos DB for NoSQL**. Other Cosmos DB APIs and Azure database products have different execution, compatibility and resource-governance characteristics.

# **1. Fundamental concepts and engineering principles**

## **1.1 What is Azure Cosmos DB?**

Azure Cosmos DB is a managed distributed database service designed to support horizontally scalable workloads, flexible data models and geographically distributed applications.

Its core engineering abstractions include:

| Abstraction        | Responsibility                                            |
| ------------------ | --------------------------------------------------------- |
| Database account   | Service configuration and geographic distribution         |
| Database           | Logical grouping of containers                            |
| Container          | Data, partitioning, indexing and throughput configuration |
| Item               | Individual JSON document                                  |
| Logical partition  | Items sharing a partition-key value                       |
| Physical partition | Managed storage and throughput allocation                 |
| Replica set        | Replicated partition infrastructure                       |
| Request Unit (RU)  | Normalized operation resource consumption                 |
| Consistency level  | Distributed read guarantees                               |
| Change Feed        | Incremental change consumption                            |

## **1.2 Relational versus distributed document engineering**

| Engineering concern | PostgreSQL                            | SQL Server                            | Cosmos DB for NoSQL                             |
| ------------------- | ------------------------------------- | ------------------------------------- | ----------------------------------------------- |
| Data model          | Relational                            | Relational                            | JSON documents                                  |
| Schema              | Explicit                              | Explicit                              | Flexible                                        |
| Scaling             | Compute, replicas, sharding           | Compute, replicas, sharding           | Managed partitioning                            |
| Resource accounting | CPU, memory, I/O                      | CPU, memory, I/O, service limits      | Request Units                                   |
| Transaction scope   | Database                              | Database                              | Primarily logical partition                     |
| Relationships       | Joins and foreign keys                | Joins and foreign keys                | Embedding and application-managed relationships |
| Global distribution | Replication architecture              | Replication architecture              | Integrated service capability                   |
| Consistency         | Transaction isolation and replication | Transaction isolation and replication | Configurable distributed consistency            |
| Change capture      | Logical decoding                      | CDC and related mechanisms            | Change Feed                                     |
| Indexing            | Explicit indexes                      | Explicit indexes                      | Configurable automatic indexing                 |

Cosmos DB does not eliminate traditional database engineering concerns. It exposes them through different abstractions.

## **1.3 Appropriate banking workloads**

Cosmos DB can be particularly useful for:

- Customer profile projections.
- Payment status tracking.
- Digital banking sessions.
- Fraud detection features.
- Device and transaction telemetry.
- Notification state.
- Transaction-history read models.
- Product catalogs.
- Distributed workflow state.
- Idempotency records within appropriate partition boundaries.

An authoritative double-entry ledger requires special consideration because a transfer between two accounts may cross logical partitions.

A distributed document database should not automatically replace a relational ledger merely because it provides horizontal scalability.

# **2. Distributed architecture and resource hierarchy**

## **2.1 Conceptual architecture**

**Banking application services**

Payment APIs · Customer profiles · Fraud services

Cosmos DB SDK

Routing · Connections · Session tokens · Retries

**Cosmos DB account**

Regional endpoints and partition routing

**Region A**

Physical partition 0

Physical partition 1

Physical partition 2

**Region B**

Replicated partition 0

Replicated partition 1

Replicated partition 2

Conceptual topology, not an exact representation of proprietary Cosmos DB internals or a guaranteed replica configuration.

## **2.2 Resource hierarchy**

```plaintext
Cosmos DB account
|
+-- Banking database
    |
    +-- CustomerProfiles container
    |   +-- Partition key: /customerId
    |
    +-- PaymentStatus container
    |   +-- Partition key: /paymentId
    |
    +-- FraudEvents container
    |   +-- Partition key: /customerId
    |
    +-- AccountReadModels container
        +-- Partition key: /accountId
```

Each container represents an independent engineering boundary for data modeling, partitioning and indexing. Throughput may be configured at the container level or shared at the database level in supported provisioning models.

## **2.3 Gateway versus direct connectivity**

| Characteristic        | Gateway mode                    | Direct mode                                            |
| --------------------- | ------------------------------- | ------------------------------------------------------ |
| Request path          | HTTPS gateway                   | Direct data-node connectivity for supported operations |
| Connection topology   | Simpler                         | More distributed connections                           |
| Network requirements  | Generally simpler               | Additional connectivity requirements                   |
| Performance potential | Additional routing hop          | Reduced data-path routing overhead                     |
| Suitable use          | Restricted network environments | Performance-sensitive services                         |

Direct mode still requires service metadata and routing mechanisms. It does not bypass authentication, partition governance or consistency guarantees.

For .NET banking applications, reuse a long-lived `CosmosClient`. Creating a new client for each request can cause unnecessary connection establishment, metadata retrieval and resource consumption.

# **3. Logical and physical partitioning**

## **3.1 Logical partition**

A logical partition consists of items sharing the same partition-key value.

Consider:

```json
{
  "id": "payment-10001",
  "customerId": "customer-501",
  "accountId": "account-1001",
  "amountMinor": 50000,
  "currency": "SGD",
  "status": "COMPLETED"
}
```

If the partition-key path is `/customerId`, every item with `customerId = customer-501` belongs to the same logical partition.

The combination of item ID and logical partition key identifies an item within a container.

## **3.2 Physical partition**

A physical partition is a service-managed resource that hosts one or more logical partitions.

Example mapping of six logical partitions onto three physical partitions

**Physical P1**

&#x20;Customer A

&#x20;Customer D

Allocated storage and RU capacity

**Physical P2**

&#x20;Customer B

&#x20;Customer E

Allocated storage and RU capacity

**Physical P3**

&#x20;Customer C

&#x20;Customer F

Allocated storage and RU capacity

Cosmos DB manages physical partition placement and splitting. Application engineers choose the logical partition key.

Commonly documented planning limits for standard Cosmos DB for NoSQL configurations include 20 GB per ordinary logical partition and up to 50 GB and 10,000 RU/s per physical partition. Hierarchical partition keys and other service capabilities introduce additional considerations.

These are reference planning values, not a live verification of every currently available Azure configuration.

## **3.3 Partition routing**

A simplified hash-partitioning model is:

\\[ p=H(k)\bmod P \\]

Where:

- \\(k\\) is the partition-key value.
- \\(H(k)\\) is a deterministic hash.
- \\(P\\) is the number of modeled physical partitions.

Cosmos DB uses its own effective partition-key ranges and routing metadata. The modulo model is useful for a laboratory but does not reproduce its proprietary placement algorithm.

## **3.4 Partition splitting**

```plaintext
Before split

Physical partition P0
+---------------------------+
| Effective key range A–Z   |
| Multiple logical keys     |
+---------------------------+

After split

Physical P1             Physical P2
+------------------+    +------------------+
| Key range A–M    |    | Key range N–Z    |
+------------------+    +------------------+
```

A physical split can redistribute logical partitions across additional infrastructure.

It does not automatically divide one ordinary logical partition into independently writable logical partitions.

This distinction is fundamental when diagnosing a hot partition.

## **3.5 Partition-key selection**

A good partition key should balance several properties:

| Property             | Engineering objective                           |
| -------------------- | ----------------------------------------------- |
| Cardinality          | Many distinct key values                        |
| Distribution         | Avoid concentrated storage and traffic          |
| Stability            | Key values should not frequently change         |
| Query locality       | Frequent queries can target known keys          |
| Transaction locality | Related atomic operations share a key           |
| Growth               | Individual logical partitions remain manageable |

### **Banking partition-key candidates**

| Candidate                        | Advantage                          | Risk                                             |
| -------------------------------- | ---------------------------------- | ------------------------------------------------ |
| `/customerId`                    | Customer-centric access            | Large corporate customers may become hot         |
| `/accountId`                     | Account-level transaction locality | Clearing accounts may dominate traffic           |
| `/paymentId`                     | High cardinality                   | Account history requires additional access paths |
| `/tenantId`                      | Tenant-local queries               | Large tenants can dominate partitions            |
| `/currency`                      | Simple grouping                    | Very low cardinality                             |
| `/status`                        | Convenient filtering               | Severe concentration on common statuses          |
| Synthetic account and bucket key | Distributes large workloads        | Cross-bucket queries and transactions            |

High cardinality alone is insufficient. The traffic distribution matters more than the number of distinct values.

## **3.6 Hierarchical partition keys**

Hierarchical partition keys support partitioning across multiple ordered key components.

Conceptually:

```plaintext
/tenantId
    /customerId
        /accountId
```

They can improve distribution and prefix-based routing for multitenant workloads.

However, an atomic transactional batch must still operate within the applicable complete logical partition boundary. Sharing only a partition-key prefix does not establish a common transaction boundary.

## **3.7 Hot partition mathematics**

Suppose a container has:

- 40,000 provisioned RU/s.
- Four physical partitions.
- Equal modeled throughput allocation.

\\[ C_p=\frac{40000}{4}=10000\ RU/s \\]

Workload demand:

Demand

Allocated capacity

0 RU/s5K RU/s10K RU/s15K RU/s20K RU/sP0P1P2P3

Total demand:

\\[ D=27000\ RU/s \\]

Overall utilization:

\\[ U=\frac{27000}{40000}=67.5\\% \\]

Hottest partition utilization:

\\[ U\_{\max}=\frac{18000}{10000}=180\\% \\]

The system experiences throttling despite substantial unused aggregate throughput.

The theoretical admitted demand under this fixed equal-allocation model is:

\\[ A=\sum\_{i=1}^{P}\min(D_i,C_i) \\]

\\[ A=10000+4000+3000+2000=19000\ RU/s \\]

Approximately 8,000 RU/s of offered demand cannot be served immediately.

**Aggregate resource utilization can conceal severe local saturation.**

# **4. Request Units and resource governance**

## **4.1 Request Unit fundamentals**

A Request Unit represents normalized consumption of database resources.

Conceptually:

\\[ RU=f(CPU,\ memory,\ I/O,\ indexing,\ query\ work,\ consistency) \\]

The actual pricing and accounting function is proprietary.

A commonly documented reference operation is a point read of a 1-KB item using its ID and partition key under session or eventual consistency, costing approximately 1 RU.

Other operations may consume substantially more.

## **4.2 Point reads versus queries**

Point read:

```csharp
ItemResponse<Payment> response =
    await container.ReadItemAsync<Payment>(
        id: paymentId,
        partitionKey: new PartitionKey(customerId),
        cancellationToken: cancellationToken);
```

Query:

```sql
SELECT *
FROM c
WHERE c.id = @id
```

Although both operations may return the same document, the query can require additional query-processing work.

A point read explicitly identifies the item and its partition.

For latency-sensitive payment status retrieval, prefer a point read when both values are known.

## **4.3 Illustrative operation charges**

| Operation                      | Hypothetical charge |
| ------------------------------ | ------------------- |
| Small point read               | 1 RU                |
| Indexed single-partition query | 4 RU                |
| Small item creation            | 6 RU                |
| Item replacement               | 8 RU                |
| Cross-partition query          | 40 RU               |
| Large aggregation              | 200 RU              |

Except for the small-item point-read reference, these values are deliberately synthetic. Actual charges must be obtained from operation responses and diagnostics.

## **4.4 Workload throughput equation**

For operation classes \\(i\\):

\\[ RU\_{\text{required}} =\sum_i\lambda_i r_i \\]

Suppose:

| Operation            | Operations/s | Assumed RU/op | RU/s   |
| -------------------- | ------------ | ------------- | ------ |
| Payment status reads | 5,000        | 1             | 5,000  |
| Payment writes       | 1,000        | 8             | 8,000  |
| Customer queries     | 500          | 5             | 2,500  |
| Reporting queries    | 50           | 100           | 5,000  |
| Total                | 6,550        | —             | 20,500 |

At a target utilization of 70%:

\\[ C\_{\text{target}}=\frac{20500}{0.7} \approx29286\ RU/s \\]

This is only an aggregate estimate. Partition-level demand must also fit.

## **4.5 Provisioned throughput models**

| Model                         | Resource behavior                       | Typical use                            |
| ----------------------------- | --------------------------------------- | -------------------------------------- |
| Manual provisioned throughput | Configured RU/s                         | Predictable sustained workloads        |
| Autoscale                     | Service scales within configured limits | Variable workloads                     |
| Serverless                    | Consumption-oriented charging           | Intermittent or lower-volume workloads |

Autoscale does not make partition-key selection irrelevant. Dynamic scaling behavior and per-partition allocation depend on the service configuration.

## **4.6 Interactive RU capacity model**

### **Request Unit and partition saturation calculator**

Fixed equal allocation, one hot partition, remaining traffic distributed uniformly. Not an Azure billing or autoscale emulator.

Provisioned throughput

**40,000 RU/s**

Physical partitions

**4**

Offered operations/s

**5,000**

RU per operation

**5**

Traffic concentration on hottest partition

**60.0%**

Aggregate demand

# **25,000 RU/s**

62.5% utilization

Hottest partition

# **150.0%**

Local utilization

Modeled admitted operations/s

# **4,000**

Demand exceeding local budgets

# **5,000 RU/s**

## **4.7 HTTP 429 and backpressure**

When a workload exceeds an applicable resource budget, Cosmos DB can return HTTP 429 — Too Many Requests.

```plaintext
Application operation
        |
        v
Partition resource admission
        |
        +-- Capacity available --> Execute
        |
        +-- Capacity exhausted --> HTTP 429
                                      |
                                      v
                               Retry-After guidance
```

SDKs can automatically retry throttled requests within configured limits.

Consequently, a low application-visible error rate does not establish that the database is free from throttling. Successful requests may already have experienced several retries.

Retry amplification is:

\\[ A\_{\text{retry}}= \frac{\text{Total attempts}} {\text{Original operations}} \\]

For 10,000 original operations and 3,000 retry attempts:

\\[ A\_{\text{retry}}=1.3 \\]

The application generates 30% more attempts than original operations.

Bounded retry budgets, end-to-end deadlines, concurrency limits and partition-aware workload control are essential.

# **5. Data modeling and indexing architecture**

## **5.1 Aggregate-oriented document modeling**

Relational database design generally emphasizes normalization, relationships and declarative integrity constraints.

Cosmos DB design emphasizes access patterns, aggregate boundaries and partition locality.

A customer profile document might contain:

```json
{
  "id": "customer-1001",
  "customerId": "customer-1001",
  "type": "customerProfile",
  "segment": "RETAIL",
  "preferences": {
    "language": "en",
    "notificationChannel": "EMAIL"
  },
  "accounts": [
    {
      "accountId": "account-501",
      "currency": "SGD",
      "type": "SAVINGS"
    }
  ],
  "schemaVersion": 1
}
```

Embedding the account summaries can eliminate additional database requests when retrieving the customer profile.

However, embedding an unbounded transaction history would introduce:

- Increasing item size.
- Higher read and write charges.
- Concurrent update contention.
- Greater serialization overhead.
- Eventual item-size limitations.

## **5.2 Embedding versus referencing**

| Relationship                          | Recommended consideration         |
| ------------------------------------- | --------------------------------- |
| Customer preferences                  | Embed                             |
| Small bounded account summaries       | Consider embedding                |
| Millions of payment transactions      | Separate items                    |
| Frequently updated shared information | Consider referencing              |
| Data with independent lifecycle       | Separate items                    |
| Data requiring atomic modification    | Prefer a common logical partition |

Denormalization reduces read amplification but can increase write amplification and consistency-management complexity.

## **5.3 Read and write amplification**

Suppose a customer dashboard requires five separate point reads.

If each read costs an assumed 1 RU:

\\[ RU\_{\text{normalized}}=5 \\]

An embedded document might require one larger read costing an assumed 2 RU:

\\[ RU\_{\text{embedded}}=2 \\]

Modeled reduction:

\\[ 1-\frac{2}{5}=60\\% \\]

But suppose updating shared information requires modifying 100 duplicated documents, each costing 8 RU:

\\[ RU\_{\text{update}}=100\times8=800 \\]

The appropriate design depends on the ratio of reads to writes, data freshness requirements and duplication boundaries.

## **5.4 Indexing architecture**

Cosmos DB for NoSQL supports automatic indexing of document properties according to the container's indexing policy.

Conceptually:

```plaintext
JSON item
    |
    +-- /customerId
    +-- /status
    +-- /amountMinor
    +-- /bookedAt
    +-- /metadata/device
              |
              v
        Index maintenance
              |
              v
        Query access paths
```

Index maintenance consumes resources during writes.

More indexed paths can improve query capabilities while increasing write costs and index storage.

## **5.5 Index categories**

| Index capability    | Purpose                                                               |
| ------------------- | --------------------------------------------------------------------- |
| Range index         | Equality, range filtering and supported ordering                      |
| Composite index     | Selected multi-property filtering and ordering patterns               |
| Spatial index       | Supported geospatial operations                                       |
| Specialized indexes | Additional workload-specific capabilities, subject to service support |

Cosmos DB indexing should not be assumed to use exactly the same structures or algorithms as PostgreSQL B-tree indexes or SQL Server clustered indexes.

The underlying implementation is managed and proprietary.

## **5.6 Indexing policy example**

For a payment-status container:

```json
{
  "indexingMode": "consistent",
  "automatic": true,
  "includedPaths": [
    {
      "path": "/customerId/?"
    },
    {
      "path": "/status/?"
    },
    {
      "path": "/bookedAt/?"
    }
  ],
  "excludedPaths": [
    {
      "path": "/*"
    }
  ],
  "compositeIndexes": [
    [
      {
        "path": "/status",
        "order": "ascending"
      },
      {
        "path": "/bookedAt",
        "order": "descending"
      }
    ]
  ]
}
```

This is a representative policy for investigation, not a validated configuration for a deployed container.

Before excluding paths, identify all production query patterns and verify index compatibility, including system-managed properties and partition-key-related requirements.

## **5.7 Composite index example**

```sql
SELECT
    c.id,
    c.status,
    c.bookedAt
FROM c
WHERE c.customerId = @customerId
ORDER BY
    c.status ASC,
    c.bookedAt DESC
```

The ordering and property sequence matter when designing composite indexes.

A composite index that supports one ordering pattern does not necessarily support every permutation of its properties.

## **5.8 Indexing cost model**

An educational model for write cost is:

\\[ RU\_{\text{write}} \approx R_0+\alpha S+\beta I \\]

Where:

- \\(R_0\\) = base operation cost.
- \\(S\\) = document size.
- \\(I\\) = index-maintenance work.
- \\(\alpha,\beta\\) = hypothetical coefficients.

This is not the Cosmos DB RU calculation algorithm.

Suppose measured charges in a future controlled experiment were:

| Configuration                     | Assumed write charge |
| --------------------------------- | -------------------- |
| Broad indexing policy             | 12 RU                |
| Workload-specific indexing policy | 7 RU                 |

At 2,000 writes/s:

\\[ 24000-14000=10000\ RU/s \\]

The modeled saving is 10,000 RU/s, provided the narrower policy still supports the required queries.

# **6. Query execution and distributed query engineering**

## **6.1 Single-partition execution**

```sql
SELECT
    c.id,
    c.amountMinor,
    c.status
FROM c
WHERE c.accountId = @accountId
  AND c.status = "COMPLETED"
```

If `/accountId` is the partition key and the request supplies that key, the query can be routed to the applicable logical partition.

```plaintext
Application
    |
    v
Partition routing
    |
    v
One relevant physical partition
    |
    v
Query execution
```

## **6.2 Cross-partition execution**

```sql
SELECT
    c.id,
    c.amountMinor
FROM c
WHERE c.status = "FAILED"
```

Without a suitable partition-key restriction, multiple physical partitions may need to participate.

Distributed query request

P0

Local execution

P1

Local execution

P2

Local execution

P3

Local execution

Merge · Aggregate · Order · Paginate

Final result

## **6.3 Distributed query cost**

\\[ RU\_{\text{query}} \approx\sum\_{i=1}^{P}RU_i+RU\_{\text{coordination}} \\]

Suppose each of 16 participating partitions consumes 3 RU, and coordination consumes an assumed 2 RU:

\\[ RU\_{\text{query}}\approx16(3)+2=50 \\]

At 1,000 such queries per second:

\\[ RU\_{\text{required}}=50000\ RU/s \\]

A single-partition query costing 5 RU would consume only 5,000 RU/s at the same request rate.

These are illustrative values.

## **6.4 Distributed tail latency**

For parallel fan-out:

\\[ T\_{\text{query}}\approx \max(T_1,T_2,\ldots,T_P)+T\_{\text{merge}} \\]

Assuming independent, identically distributed partition latencies:

\\[ F\_{\max}(t)=F(t)^P \\]

If each partition completes within a threshold with probability 0.99, then a query involving 32 partitions completes all partition operations within that threshold with probability:

\\[ 0.99^{32}\approx0.725 \\]

Only approximately 72.5%.

The probability of at least one partition exceeding the threshold is approximately 27.5%.

0%20%40%60%80%1248163264100

This directly correlates with Lesson 71 on microservice fan-out and Lesson 73 on distributed tracing.

Real partition latencies may be correlated, so the independence assumption must be validated.

## **6.5 Query pagination**

Cosmos DB queries can return results across multiple pages.

Applications should use continuation tokens where supported rather than repeatedly scanning and discarding earlier results.

```csharp
using FeedIterator<Payment> iterator =
    container.GetItemQueryIterator<Payment>(
        queryDefinition,
        requestOptions: new QueryRequestOptions
        {
            PartitionKey = new PartitionKey(accountId),
            MaxItemCount = 100
        });

double totalRu = 0;

while (iterator.HasMoreResults)
{
    FeedResponse<Payment> page =
        await iterator.ReadNextAsync(cancellationToken);

    totalRu += page.RequestCharge;

    foreach (Payment payment in page)
    {
        // Process each result.
    }
}
```

The example is reference code, not compiled or executed here.

Total query charge must include all consumed pages:

\\[ RU\_{\text{total}}=\sum\_{j=1}^{N}RU\_{\text{page},j} \\]

Measuring only the first page can significantly underestimate the complete query cost.

## **6.6 Query optimization priorities**

| Problem                        | Engineering action                   |
| ------------------------------ | ------------------------------------ |
| Lookup by ID and partition key | Use point read                       |
| Excessive fan-out              | Improve partition locality           |
| Large result documents         | Project required fields              |
| Expensive sorting              | Evaluate composite indexes           |
| Repeated global aggregation    | Maintain materialized projections    |
| Deep pagination                | Use continuation tokens              |
| Excessive parallel queries     | Bound application concurrency        |
| High write charges             | Review item size and indexing policy |

# **7. Consistency models and distributed correctness**

## **7.1 The five consistency levels**

Cosmos DB for NoSQL provides five principal consistency levels.

From stronger to weaker read guarantees

**Strong**

Linearizable read guarantees within supported configurations.

**Bounded staleness**

Limits staleness using configured version or time bounds.

**Session**

Session-oriented guarantees, including read-your-writes.

**Consistent prefix**

Reads preserve the order of the observed write sequence.

**Eventual**

Replicas converge when updates cease.

Bar lengths indicate qualitative ordering only, not numerical consistency or measured performance.

## **7.2 Strong consistency**

Strong consistency provides a linearizable view of data within its supported configuration.

If a write completes successfully before a subsequent read begins, that read must not return a state preceding that completed write.

```plaintext
Write W1 completes
         |
         v
Read R1 begins
         |
         v
R1 observes W1 or a later valid state
```

Strong consistency does not imply arbitrary cross-partition ACID transactions.

Read consistency and transaction scope are separate properties.

## **7.3 Bounded staleness**

Bounded staleness constrains how far a read may lag behind the applicable write history.

Conceptually:

\\[ Version\_{\text{latest}}-Version\_{\text{read}}\leq K \\]

Or according to a configured time-related bound:

\\[ T\_{\text{staleness}}\leq T\_{\max} \\]

The actual service contract combines configured bounds and supported topology constraints. A generic replica-backlog simulator is not sufficient to reproduce that contract.

## **7.4 Session consistency**

Session consistency is especially useful for interactive banking applications.

Consider:

```plaintext
Customer changes notification preferences.
             |
             v
Write succeeds.
             |
             v
Customer refreshes the profile.
             |
             v
Customer observes the updated preferences.
```

The SDK manages session tokens to help enforce session-level guarantees.

Important properties include:

- Read-your-writes.
- Monotonic reads.
- Monotonic writes.
- Writes-follow-reads.
- Consistent-prefix behavior.

These guarantees apply within the relevant session and partition context. They do not automatically establish global consistency across independently configured application clients.

## **7.5 Session-token propagation**

A distributed application may have multiple independent API instances.

```plaintext
Mobile client
     |
     +--> API instance A --> Write
     |
     +--> API instance B --> Read
```

If API instance B does not possess the necessary session context, the application's desired read-your-writes behavior requires explicit architectural consideration.

Session tokens should be treated as opaque service values. Do not parse them into application-defined version numbers or use them as a global transaction clock.

## **7.6 Consistent prefix**

Suppose the ordered writes are:

```plaintext
W1: Payment created
W2: Payment authorized
W3: Payment completed
```

A consistent-prefix read may observe an earlier valid prefix, but should not observe the sequence as though W3 occurred before W1 and W2 within the applicable consistency scope.

This does not create a global order across all independent logical partitions.

## **7.7 Eventual consistency**

Eventual consistency allows reads to return stale values while replicas converge.

It can be appropriate for:

- Product recommendations.
- Historical analytics.
- Non-authoritative counters.
- Marketing preferences where delayed visibility is acceptable.
- Selected monitoring projections.

It is generally unsuitable as the sole correctness mechanism for approving a debit against an authoritative available balance.

## **7.8 Consistency and RU consumption**

Stronger read consistency can require additional replica participation.

Strong and bounded-staleness reads generally consume more read RUs than equivalent reads under session, consistent-prefix or eventual consistency.

The appropriate consistency level should be determined by business requirements, not solely by resource cost.

| Banking workload                | Candidate consistency strategy                           |
| ------------------------------- | -------------------------------------------------------- |
| Customer preferences            | Session                                                  |
| Payment status after submission | Session with appropriate context                         |
| Historical analytics            | Eventual or consistent prefix                            |
| Fraud feature projection        | Business-specific freshness bound                        |
| Authoritative balance           | Strong consistency plus correct transaction architecture |
| Cross-account ledger            | Explicit transactional correctness architecture          |

# **8. Global distribution, replication and conflict resolution**

## **8.1 Regional architecture**

**Global digital banking platform**

**Asia Pacific**

Regional applicationsRegional replicas

**Europe**

Regional applicationsRegional replicas

**North America**

Regional applicationsRegional replicas

Interregional replication and consistency coordination

Illustrative geography; actual Azure regions, supported topology and data-residency requirements must be verified before deployment.

## **8.2 Single-write-region versus multi-write-region**

| Characteristic         | Single write region           | Multiple write regions                   |
| ---------------------- | ----------------------------- | ---------------------------------------- |
| Write routing          | Designated region             | Supported regional write endpoints       |
| Write latency          | May include interregional RTT | Potentially lower local latency          |
| Concurrent conflicts   | Reduced topology complexity   | Conflict handling required               |
| Operational complexity | Lower                         | Higher                                   |
| Banking suitability    | Centralized authority         | Carefully selected distributed workloads |

Not every consistency level is compatible with every write-region configuration. In particular, strong consistency has restrictions with multiple write regions.

## **8.3 Replication backlog mathematics**

\\[ B\_{t+1}=\max(0,B_t+W_t-A_t) \\]

Where:

- \\(B_t\\) = outstanding replication work.
- \\(W_t\\) = newly generated writes.
- \\(A_t\\) = applied replication work.

If a primary generates 30 operations per second and a replica applies 20:

\\[ B\_{10}=10(30-20)=100 \\]

If writes then stop:

\\[ T\_{\text{catchup}}=\frac{100}{20}=5\ seconds \\]

This is a generic asynchronous replication model, not the Cosmos DB replication protocol.

## **8.4 Geographic latency**

The speed of light in optical fiber is approximately:

\\[ v\approx200000\ km/s \\]

For an idealized 10,000-km fiber path:

\\[ T\_{\text{one-way}}=\frac{10000}{200000}=0.05s \\]

\\[ RTT\_{\min}\approx100ms \\]

Actual latency is higher due to routing, equipment, queueing and non-direct physical paths.

Global synchronous coordination cannot eliminate physical propagation delays.

## **8.5 Conflict resolution**

Consider two regions concurrently replacing the same customer document:

```plaintext
Initial document version V1
           |
     +-----+-----+
     |           |
 Region A     Region B
 V2-A         V2-B
     |           |
     +-----+-----+
           |
    Conflict resolution
```

Depending on the configured API and supported policy, conflict resolution can involve last-writer-wins or custom handling.

Last-writer-wins is not a financial reconciliation algorithm.

Suppose the original balance is SGD 1,000:

| Region | Concurrent operation | Locally calculated balance |
| ------ | -------------------- | -------------------------- |
| A      | Debit SGD 100        | SGD 900                    |
| B      | Debit SGD 200        | SGD 800                    |

Selecting one replacement document produces either SGD 900 or SGD 800.

If both debits are valid and accepted, the correct combined balance is SGD 700.

This illustrates why resolving document conflicts is not equivalent to preserving financial invariants.

## **8.6 Multi-region banking architecture**

Suitable multi-region write candidates may include independent customer preferences, regional workflow records or immutable events with appropriate identity and reconciliation rules.

For financial authority, consider:

- Explicit account ownership.
- Single-writer boundaries.
- Partition-local transactional invariants.
- Durable command identity.
- Immutable financial postings.
- Independent reconciliation.
- Controlled ownership transfer during failover.

# **9. Transactions, optimistic concurrency and financial correctness**

## **9.1 Transactional batches**

Cosmos DB for NoSQL supports transactional batches for operations sharing a logical partition key.

```plaintext
Logical partition: account-1001

+---------------------------+
| Account projection        |
| Payment request record    |
| Account-local event       |
| Outbox record             |
+---------------------------+

Atomic batch boundary
```

The operations either succeed together or fail together under the transactional batch contract.

Common documented transactional-batch limits include 100 operations, a 2-MB request payload and a five-second execution limit. Verify these against the deployed service and SDK before implementation.

## **9.2 C# transactional batch example**

```csharp
PartitionKey key = new PartitionKey(accountId);

using TransactionalBatchResponse response =
    await container
        .CreateTransactionalBatch(key)
        .CreateItem(paymentRecord)
        .CreateItem(outboxRecord)
        .ExecuteAsync(cancellationToken);

if (!response.IsSuccessStatusCode)
{
    // Classify failure and reconcile request identity.
}
```

Both items must contain the appropriate partition-key value.

The example does not by itself implement a complete payment transaction.

## **9.3 Cross-partition transaction boundary**

**Partition-local batch**

Account A state

Account A event

Account A outbox

Supported atomic boundary

**Cross-partition transfer**

Partition A: debit

Partition B: credit

Not one transactional batch

A transfer between different account partitions cannot be assumed atomic merely because both writes occur inside one application method.

This connects directly to Lesson 49 — Distributed Transactions.

## **9.4 Optimistic concurrency and ETags**

Cosmos DB items expose an `_etag` value that changes when the item is updated.

```plaintext
Client A reads ETag V1
Client B reads ETag V1

Client A replaces item using If-Match V1
    Success; item becomes V2

Client B replaces item using If-Match V1
    HTTP 412 Precondition Failed
```

The second client must reread the current state and reevaluate its operation.

```csharp
ItemResponse<AccountState> current =
    await container.ReadItemAsync<AccountState>(
        accountId,
        new PartitionKey(accountId),
        cancellationToken: cancellationToken);

AccountState updated = CalculateNewState(current.Resource);

ItemResponse<AccountState> result =
    await container.ReplaceItemAsync(
        updated,
        accountId,
        new PartitionKey(accountId),
        new ItemRequestOptions
        {
            IfMatchEtag = current.ETag
        },
        cancellationToken);
```

This protects against selected lost-update scenarios.

It does not provide a cross-partition serializable transaction.

## **9.5 Optimistic concurrency retry amplification**

Suppose each update attempt independently conflicts with probability \\(p\\).

The expected attempts with unlimited retries are:

\\[ E[A]=\frac{1}{1-p} \\]

| Conflict probability | Expected attempts |
| -------------------- | ----------------- |
| 1%                   | 1.01              |
| 10%                  | 1.11              |
| 25%                  | 1.33              |
| 50%                  | 2.00              |
| 80%                  | 5.00              |

Real conflicts are often correlated, and retries can increase contention. Unlimited retries are not an acceptable production policy.

## **9.6 Idempotency**

A payment request should have a stable identity:

```json
{
  "id": "request-5fcd1234",
  "accountId": "account-1001",
  "type": "paymentCommand",
  "amountMinor": 50000,
  "currency": "SGD",
  "payloadHash": "canonical-payload-hash",
  "status": "ACCEPTED"
}
```

The intended invariant is:

\\[ Effects(requestId)\leq1 \\]

If the original operation succeeded but its response was lost, a duplicate create can return a conflict.

The application must retrieve the existing record and verify the payload before interpreting the conflict as a successful replay.

An upsert is not automatically an idempotent financial operation. It can overwrite state that should remain immutable.

# **10. Change Feed, event processing and distributed projections**

## **10.1 Change Feed architecture**

**Authoritative container**

Partition-local item changes

Cosmos DB Change Feed

Processor A

Processor B

Lease container · Ownership · Checkpoint state

Fraud projection

Reporting model

Notifications

## **10.2 Change Feed modes**

The default latest-version mode exposes supported item creations and updates but is not an immutable record of every intermediate version or deletion.

All-versions-and-deletes capabilities have different retention, backup and service requirements.

Do not assume the Change Feed is a permanent regulatory audit log.

For financial audit requirements, design explicit immutable business events and an approved retention architecture.

## **10.3 Ordering guarantees**

Ordering is partition-oriented.

```plaintext
Partition A: A1 → A2 → A3
Partition B: B1 → B2 → B3
```

There is no implied global business order:

```plaintext
A1 → B1 → A2 → B2 → A3 → B3
```

If the business requires global sequencing, it must introduce an appropriate coordination mechanism.

## **10.4 At-least-once processing**

A processor may apply an event successfully and fail before persisting its checkpoint.

```plaintext
Read event E100
     |
Apply downstream effect
     |
Processor crashes
     |
Checkpoint not advanced
     |
E100 delivered again
```

The consumer must tolerate duplicate delivery.

For a durable consumer:

\\[ AppliedEffects(eventId)\leq1 \\]

Possible mechanisms include:

- Unique event identities.
- Transactional inbox records.
- Atomic downstream state and receipt updates.
- Version-aware projection updates.
- Reconciliation against authoritative state.

## **10.5 Transactional outbox**

Within a common logical partition:

```plaintext
Transactional batch
|
+-- Update aggregate
+-- Create immutable event
+-- Create outbox item
```

The Change Feed can subsequently drive asynchronous downstream publication.

This avoids the failure window where a database update succeeds but the application fails before independently publishing its corresponding event.

## **10.6 Consumer backlog**

\\[ B\_{t+\Delta t}= \max(0,B_t+(\lambda-\mu)\Delta t) \\]

If the workload generates 10,000 events/s while consumers process 8,000 events/s:

\\[ B\_{60}=2000\times60=120000 \\]

After one minute, 120,000 events are outstanding.

The system requires additional consumer capacity, reduced production rate or improved per-event processing efficiency.

Adding consumers cannot overcome a single hot partition's serial processing constraints indefinitely.

# **11. Performance observability, diagnostics and capacity planning**

## **11.1 Observability architecture**

Banking APIApplication metrics andtracesCosmos DB SDKSDK diagnosticsCosmos DB accountAzure Monitor metricsResource diagnostic logsPerformance investigationPartition and workloadattributionOptimization and validation

A production investigation should correlate four different layers:

| Layer            | Important signals                                           |
| ---------------- | ----------------------------------------------------------- |
| Business         | Successful payments, reconciliation, duplicates             |
| Application      | p50/p95/p99 latency, errors, queueing                       |
| SDK              | Request charges, retries, contacted regions, diagnostics    |
| Database service | Normalized RU consumption, throttling, storage, replication |

## **11.2 Important Azure Monitor metrics**

Common Cosmos DB metric names and monitoring concepts include:

| Metric                    | Engineering interpretation            |
| ------------------------- | ------------------------------------- |
| Total Requests            | Database operation volume             |
| Total Request Units       | Resource consumption                  |
| Normalized RU Consumption | Resource saturation                   |
| Provisioned Throughput    | Configured capacity                   |
| Data Usage                | Stored data volume                    |
| Index Usage               | Index storage                         |
| Server Side Latency       | Service-side operation duration       |
| Replication Latency       | Interregional replication performance |
| Availability              | Service availability indicators       |

Exact metric names, dimensions and availability should be checked for the deployed API and configuration.

The most important distinction is between total RU consumption and maximum normalized consumption across partitions.

A container may consume only 50% of its aggregate throughput while a particular partition is continuously saturated.

## **11.3 SDK diagnostics**

```csharp
ItemResponse<Payment> response =
    await container.ReadItemAsync<Payment>(
        paymentId,
        new PartitionKey(customerId),
        cancellationToken: cancellationToken);

Console.WriteLine(
    $"RU charge: {response.RequestCharge}");

Console.WriteLine(
    $"Elapsed: {response.Diagnostics.GetClientElapsedTime()}");

Console.WriteLine(
    $"Activity ID: {response.ActivityId}");
```

Detailed SDK diagnostics can provide evidence about request execution, retries and network behavior.

Do not indiscriminately log complete documents, account identifiers, credentials or financial transaction payloads.

## **11.4 End-to-end latency decomposition**

\\[ T\_{\text{response}}= T\_{\text{application queue}} +T\_{\text{serialization}} +T\_{\text{routing}} +T\_{\text{network}} +T\_{\text{database}} +T\_{\text{retry}} +T\_{\text{deserialization}} \\]

Consider the following hypothetical payment-status request:

### **Illustrative request latency waterfall**

Total elapsed time: 88 ms

The service itself may spend only a small fraction of the total request time executing the database operation.

Optimizing JSON serialization would have little impact if the dominant delay is resource throttling.

## **11.5 Diagnostic KQL**

For environments using the applicable resource-specific Cosmos DB diagnostic table, a representative query is:

```kusto
CDBDataPlaneRequests
| where TimeGenerated > ago(30m)
| summarize
    Requests = count(),
    TotalRU = sum(RequestCharge),
    P95Duration = percentile(DurationMs, 95),
    Throttled = countif(StatusCode == 429)
    by bin(TimeGenerated, 1m), CollectionName
| extend ThrottlePct =
    100.0 * Throttled / Requests
| order by TimeGenerated desc
```

Verify table names, column types and diagnostic configuration before using this query. It was not executed against a connected Azure workspace.

## **11.6 Resource attribution**

A useful metric is RU per successful business operation:

\\[ RU\_{\text{business}}= \frac{\text{Total consumed RU}} {\text{Successful business operations}} \\]

Suppose:

| Measurement    | Before optimization | After optimization |
| -------------- | ------------------- | ------------------ |
| Consumed RU    | 2,000,000           | 1,500,000          |
| Valid payments | 100,000             | 100,000            |
| RU per payment | 20                  | 15                 |

The improvement is:

\\[ 1-\frac{15}{20}=25\\% \\]

This is more meaningful than simply comparing request counts.

## **11.7 Multitenant fairness**

Suppose four tenants share 20,000 RU/s.

| Tenant   | Demand      |
| -------- | ----------- |
| Tenant A | 18,000 RU/s |
| Tenant B | 2,000 RU/s  |
| Tenant C | 2,000 RU/s  |
| Tenant D | 2,000 RU/s  |

Without workload isolation, the dominant tenant may adversely affect other tenants.

Possible engineering controls include:

- Tenant-aware admission control.
- Dedicated containers for large tenants.
- Separate throughput allocation.
- Application-level quotas.
- Partition-aware routing.
- Bounded queues.
- Workload-specific concurrency limits.

Cosmos DB partitioning alone is not a complete tenant-fairness policy.

## **11.8 Cost engineering**

For an illustrative manual-throughput configuration:

\\[ Cost\_{\text{throughput}} \approx \frac{RU/s\_{\text{provisioned}}}{100} \times H \times Price\_{100RU/s} \\]

Where \\(H\\) is the applicable billed duration.

A more complete cost model must consider:

- Number of regions.
- Throughput mode.
- Storage.
- Backup configuration.
- Network transfer.
- Applicable regional pricing.
- Additional service features.

No current Azure pricing has been assumed or retrieved for this lesson.

## **11.9 Source-code investigation**

Unlike PostgreSQL, Cosmos DB's server implementation is proprietary.

Nevertheless, its client SDKs provide useful opportunities for source-code engineering.

Investigate the open-source [.NET Cosmos DB SDK repository](https://github.com/Azure/azure-cosmos-dotnet-v3?utm_source=chatgpt.com), focusing on:

| Component                | Investigation objective                   |
| ------------------------ | ----------------------------------------- |
| `CosmosClient`           | Client lifecycle and configuration        |
| Container implementation | Point reads, writes and queries           |
| Request handlers         | Request pipeline                          |
| Retry policies           | Throttling and transient failure handling |
| Routing components       | Partition routing and metadata            |
| Query iterators          | Pagination and distributed execution      |
| Batch implementation     | Transactional batch serialization         |
| Diagnostics              | Client-side performance attribution       |
| Change Feed processor    | Leases, ownership and checkpointing       |

These are source-navigation targets. I have not performed a live checkout or line-by-line audit of the current SDK source in this lesson.

# **12. BankCloud v0.4 → v0.5 implementation**

## **12.1 Actual inherited package inspection**

I located and extracted the actual BankCloud v0.4 archive produced in Lesson 78.

The implementation was not reconstructed from the previous lesson's description.

| Validation                              | Actual result |
| --------------------------------------- | ------------- |
| Inherited archive files                 | 68            |
| Inherited files preserved byte-for-byte | 68            |
| Inherited files modified                | 0             |
| Baseline BankCloud tests                | 67 passed     |
| New Cosmos DB model tests               | 12 passed     |
| Final BankCloud tests                   | 79 passed     |
| Final archive files                     | 78            |
| Final ZIP integrity                     | Verified      |

## **12.2 Inherited regression testing**

### **Actual regression evidence**

BankCloud v0.5

# **79/79**

New regression tests

# **12**

BankCloud v0.4 baseline

**67/67**

BankDBRE v1.0

**122/122**

BankDDS v1.0

**207/207**

BankPerf v1.0

Timed out

408 tests passed across the completed final BankCloud, BankDBRE and BankDDS suites. The embedded BankPerf rerun did not complete.

Actual completed suite timings:

| Suite                        | Elapsed time |
| ---------------------------- | ------------ |
| BankCloud inherited baseline | 0.193 s      |
| BankDBRE v1.0                | 0.295 s      |
| BankDDS v1.0                 | 7.580 s      |
| BankCloud final regression   | 0.196 s      |

### **Inherited BankPerf regression blocker**

The BankPerf rerun exceeded the 200-second execution limit. Its partial transcript also contains warnings concerning unclosed SQLite connections.

This is significant because the historical SQLite resource warnings from previous lessons have now been observed again.

Their root cause remains unresolved.

I preserved the partial regression transcript rather than treating the previously successful Lesson 78 regression as evidence of a successful Lesson 79 rerun.

**Complete BankCloud regression testing succeeded. Complete fresh regression validation of all embedded projects remains incomplete.**

## **12.3 Implementation architecture**

```plaintext
BankCloud v0.5
|
+-- Inherited cloud service models
+-- Inherited Azure SQL governance
+-- Inherited SQL MI and VM models
+-- Inherited PostgreSQL models
|
+-- cosmos_lab.py
|   +-- Deterministic partition routing
|   +-- Fixed RU budgets
|   +-- Bounded admission queues
|   +-- HTTP 429-like throttling model
|   +-- Bounded retries
|   +-- Operation accounting
|   +-- Completion checksums
|   +-- Partition-local atomic batch model
|   +-- ETag conflict model
|   +-- Asynchronous replica backlog
|
+-- test_cosmos_lab.py
+-- cosmos-report.json
+-- CosmosReference.cs
+-- README-v05.md
+-- Regression transcripts
```

## **12.4 Partition-routing implementation**

The implemented deterministic routing function uses SHA-256.

```python
import hashlib

def route(key, partitions):
    if (
        type(partitions) is not int
        or not 1 <= partitions <= 100
    ):
        raise ValueError("partitions")

    digest = hashlib.sha256(
        key.encode()
    ).digest()

    return (
        int.from_bytes(digest[:8], "big")
        % partitions
    )
```

Properties:

- Stable routing for the same input and partition count.
- Bounded partition count.
- No dependence on Python's randomized process-local string hash.

Limitations:

- Not Cosmos DB's effective partition-key algorithm.
- No physical partition splitting.
- Changing the partition count can remap many keys.
- No topology-aware routing metadata.

## **12.5 RU-governance simulation**

Each physical partition receives an independent integer RU budget per simulation tick.

The essential admission mechanism is:

```python
left = budget

for _ in range(len(queue)):
    operation_id, retry = queue.popleft()

    attempts += 1

    if left >= charge:
        left -= charge

        used += charge
        completed += 1
        checksum += operation_id

    else:
        throttled += 1

        if retry >= retries:
            expired += 1
        else:
            queue.append(
                (operation_id, retry + 1)
            )
```

The actual module additionally implements:

- Bounded input validation.
- Finite arrival and drain intervals.
- Per-partition queue capacity.
- Admission rejection.
- Retry exhaustion.
- Per-tick history.
- Final operation conservation.

## **12.6 Operation conservation**

The model verifies:

\\[ N\_{\text{offered}}= N\_{\text{completed}}+ N\_{\text{rejected}}+ N\_{\text{expired}}+ N\_{\text{pending}} \\]

Resource accounting is:

\\[ RU\_{\text{used}}= N\_{\text{completed}}\times RU\_{\text{operation}} \\]

The second equation holds because this implementation uses a constant synthetic charge and does not assign a charge to throttled attempts.

Real service resource consumption is more complex.

## **12.7 Atomic batch model**

The implementation uses an in-memory staging dictionary.

```python
class Store:
    def __init__(self):
        self.items = {}
        self.version = 0
```

The batch algorithm is:

```plaintext
Copy current item mapping
        |
        v
Apply operations to staged mapping
        |
        +-- Duplicate create --> Return 409
        |
        +-- Missing replacement --> Return 404
        |
        +-- ETag mismatch --> Return 412
        |
        +-- All operations valid
                    |
                    v
             Publish staged mapping
```

The actual commit step is:

```python
self.items = copy
self.version = version

return 200
```

If an operation fails before that step, the original mapping remains unchanged.

This is a single-process, single-threaded educational model. It does not implement durable transactions, distributed locking or deep copying of mutable document values.

## **12.8 Replica backlog model**

```python
def replay(writes, capacity):
    generated = 0
    applied = 0
    rows = []

    for writes_this_tick in writes:
        generated += writes_this_tick

        applied += min(
            capacity,
            generated - applied
        )

        rows.append({
            "primary": generated,
            "replica": applied,
            "lag": generated - applied
        })

    return rows
```

The implementation represents a single ordered replication prefix.

It does not implement Cosmos DB quorum protocols, multi-region conflict resolution or the five actual consistency-level contracts.

## **12.9 Capability detection**

| Capability                         | Actual result             |
| ---------------------------------- | ------------------------- |
| Python                             | Available                 |
| Python standard-library simulation | Executed                  |
| Azure Python package namespace     | Not detected              |
| .NET SDK                           | Not detected              |
| Docker                             | Not detected              |
| Podman                             | Not detected              |
| Azure CLI                          | Not detected              |
| Live Cosmos DB endpoint            | Not supplied or validated |
| Cosmos DB emulator                 | Not executed              |

Consequently, no actual Cosmos DB RU charges, server-side latency, index performance, consistency guarantees or Azure failover behavior were measured.

## **12.10 New regression coverage**

The 12 new tests cover:

| Test                 | Validated property                       |
| -------------------- | ---------------------------------------- |
| Routing              | Deterministic mapping                    |
| Balanced workload    | Expected complete admission              |
| Skewed workload      | Reduced completion                       |
| Operation accounting | Conservation of offered work             |
| RU accounting        | Correct modeled consumption              |
| Bounds               | Rejection of invalid demand              |
| Oversized operation  | No admission above tick budget           |
| Atomic batch         | Rollback on duplicate creation           |
| ETag                 | Stale replacement rejected               |
| Partition identity   | Same item ID permitted in different keys |
| Replication catch-up | Backlog eventually drained               |
| Replication lag      | Expected backlog accumulation            |

All 12 passed.

## **12.11 Source package**

**BankCloud v0.5**

78 files · Python source · C# reference · Structured reports · Inherited packages · Regression evidence

Download bankcloud_v05.zip

Additional individual files:

| File                         | Download           |
| ---------------------------- | ------------------ |
| Python Cosmos DB simulator   | cosmos_lab.py      |
| Regression tests             | test_cosmos_lab.py |
| Structured experiment report | cosmos-report.json |
| Final regression transcript  | regression-v05.txt |
| Partial BankPerf transcript  | BankPerf rerun     |
| C# reference                 | CosmosReference.cs |
| Reproduction instructions    | README-v05.md      |

Archive SHA-256:

```plaintext
89b44190a6a40e20cf78abca9956ebdd59506c213277319c7d189c45aad704de
```

Reproduce the standard-library experiments:

```bash
unzip bankcloud_v05.zip -d bankcloud_v05

cd bankcloud_v05

python -m unittest discover -v

python cosmos_lab.py > local-cosmos-report.json
```

# **13. Controlled experiments and practical laboratories**

## **13.1 Experiment configuration**

The executed simulation uses:

| Parameter                           | Value    |
| ----------------------------------- | -------- |
| Physical partitions                 | 4        |
| RU budget per partition per tick    | 100      |
| Aggregate RU budget per tick        | 400      |
| Arrival interval                    | 20 ticks |
| Drain interval                      | 10 ticks |
| Offered operations per arrival tick | 60       |
| Total offered operations            | 1,200    |
| Maximum queue per partition         | 200      |
| Maximum retries per operation       | 3        |

A tick represents an abstract resource-accounting interval. It is not a measured second of Cosmos DB execution.

Four deterministic scenarios were executed.

## **Laboratory 1 — Balanced partition distribution**

Demand per partition:

```plaintext
P0: 15 operations/tick
P1: 15 operations/tick
P2: 15 operations/tick
P3: 15 operations/tick
```

Each operation costs five modeled RUs.

\\[ D_p=15\times5=75 \\]

Each partition consumes 75% of its available capacity.

Actual simulation results:

Completed operations

# **1,200**

100% completion

Throttled attempts

# **0**

Consumed modeled RU

# **6,000**

Completion checksum

# **720,600**

The expected checksum for operation identities 1 through 1,200 is:

\\[ \frac{1200(1201)}{2}=720600 \\]

The result matches.

## **Laboratory 2 — Hot partition and retry amplification**

The offered workload remains exactly 60 operations per tick, but its distribution changes.

| Partition | Balanced demand | Skewed demand |
| --------- | --------------- | ------------- |
| P0        | 15              | 45            |
| P1        | 15              | 5             |
| P2        | 15              | 5             |
| P3        | 15              | 5             |

Balanced demand

Skewed demand

Capacity

0 RU/tick60 RU/tick120 RU/tick180 RU/tick240 RU/tickP0P1P2P3

The hottest partition requires 225% of its budget, although aggregate demand remains 300 out of 400 RU per tick.

Actual results:

| Metric              | Balanced | Skewed |
| ------------------- | -------- | ------ |
| Offered operations  | 1,200    | 1,200  |
| Completed           | 1,200    | 760    |
| Retry-exhausted     | 0        | 440    |
| Pending after drain | 0        | 0      |
| Total attempts      | 1,200    | 3,735  |
| Throttled attempts  | 0        | 2,975  |
| Consumed modeled RU | 6,000    | 3,800  |

Completion rate:

\\[ \frac{760}{1200}=63.33\\% \\]

Retry amplification:

\\[ \frac{3735}{1200}=3.1125 \\]

The workload generates more than three attempts per original operation on average.

The lower total RU consumption in the skewed case is not evidence of better efficiency. It reflects substantially fewer completed operations.

## **Laboratory 3 — Operation cost sensitivity**

The partition distribution returns to the balanced case, but the operation charge increases from five to ten modeled RUs.

\\[ D_p=15\times10=150 \\]

Each partition now requires 150% of its budget.

Actual results:

| Metric              | 5 RU/operation | 10 RU/operation |
| ------------------- | -------------- | --------------- |
| Offered             | 1,200          | 1,200           |
| Completed           | 1,200          | 920             |
| Retry-exhausted     | 0              | 280             |
| Attempts            | 1,200          | 4,260           |
| Throttled attempts  | 0              | 3,340           |
| Consumed modeled RU | 6,000          | 9,200           |

Completion rate:

\\[ \frac{920}{1200}=76.67\\% \\]

Retry amplification:

\\[ \frac{4260}{1200}=3.55 \\]

This experiment isolates sensitivity to operation charge.

It can help reason about the consequences of larger documents, more expensive queries or additional indexing work, but it does not measure those mechanisms directly.

## **Laboratory 4 — Operation larger than a tick budget**

The operation charge is set to 101 RU while each partition receives 100 RU per tick.

Actual results:

| Metric              | Result |
| ------------------- | ------ |
| Offered             | 1,200  |
| Completed           | 0      |
| Retry-exhausted     | 1,200  |
| Attempts            | 4,800  |
| Throttled attempts  | 4,800  |
| Consumed modeled RU | 0      |

Every operation exceeds the model's indivisible per-tick budget.

This is a limitation of the simulator, not a Cosmos DB service limit. Real database operations and resource-governance behavior are not equivalent to this fixed integer admission algorithm.

## **13.2 Combined experiment results**

Completed

Retry-exhausted

03507001K1.4KBalancedHot partitionHigher RU costOver tick budget

Total attempts

Throttled attempts

01.5K3K4.5K6KBalancedHot partitionHigher RU costOver tick budget

Across the four executed cases:

| Aggregate measurement      | Result |
| -------------------------- | ------ |
| Offered operations         | 4,800  |
| Completed operations       | 2,880  |
| Retry-exhausted operations | 1,920  |
| Total attempts             | 14, -  |

The total attempts are:

\\[ 1200+3735+4260+4800=13995 \\]

Total throttled attempts:

\\[ 2975+3340+4800=11115 \\]

The scenarios are deliberately different stress conditions, so aggregating them into a single throughput benchmark would not be meaningful.

## **Laboratory 5 — Partition-local atomicity**

The regression suite executes a batch containing two creates with the same item identity.

```python
from cosmos_lab import Store

store = Store()

status = store.batch(
    "account-1001",
    [
        ("create", "payment-1", 500, None),
        ("create", "payment-1", 700, None)
    ]
)

assert status == 409
assert store.items == {}
```

Expected and validated result:

```plaintext
Batch status: 409
Committed items: 0
```

The first staged operation is not published when the second operation fails.

## **Laboratory 6 — Optimistic concurrency**

```python
store = Store()

store.batch(
    "account-1001",
    [
        ("create", "balance", 100000, None)
    ]
)

status = store.batch(
    "account-1001",
    [
        ("replace", "balance", 80000, 0)
    ]
)

assert status == 412

assert store.items[
    ("account-1001", "balance")
] == (100000, 1)
```

Actual regression result:

```plaintext
Stale ETag rejected.
Original balance preserved.
Original version preserved.
```

The integer ETag is a simulator abstraction. Actual Cosmos DB ETags are opaque service-generated values.

## **Laboratory 7 — Replica backlog and catch-up**

The executed model generates 30 writes per tick for ten ticks, followed by ten ticks without new writes.

Replica capacity is 20 writes per tick.

Primary cumulative writesReplica cumulative applied writesOutstanding backlog

085170255340024681012141520

Validated properties:

- Primary generates 300 writes.
- Peak outstanding backlog is 100 writes.
- Replica catches up after five drain ticks.
- Final outstanding backlog is zero.

The model demonstrates the relationship between production and consumption rates. It does not validate actual Cosmos DB replication or session-token behavior.

## **Laboratory 8 — Actual Cosmos DB point-read benchmark**

The following is a reproducible experiment design for an authorized Azure development account or compatible emulator.

It has not been executed in this environment.

Install the applicable packages:

```bash
dotnet new console -n CosmosBenchmark

cd CosmosBenchmark

dotnet add package Microsoft.Azure.Cosmos

dotnet add package Azure.Identity
```

Create a long-lived client using an approved identity:

```csharp
using Azure.Identity;
using Microsoft.Azure.Cosmos;

string endpoint =
    Environment.GetEnvironmentVariable("COSMOS_ENDPOINT")
    ?? throw new InvalidOperationException(
        "COSMOS_ENDPOINT is required");

using CosmosClient client = new(
    endpoint,
    new DefaultAzureCredential(),
    new CosmosClientOptions
    {
        ConnectionMode = ConnectionMode.Direct,
        MaxRetryAttemptsOnRateLimitedRequests = 3
    });
```

Use an existing authorized test container and deterministic synthetic items.

### **Controlled experiment matrix**

| Case | Operation               | Concurrency | Item size |
| ---- | ----------------------- | ----------- | --------- |
| A    | Point read              | 1           | 1 KiB     |
| B    | Point read              | 16          | 1 KiB     |
| C    | Point read              | 64          | 1 KiB     |
| D    | Point read              | 16          | 8 KiB     |
| E    | Single-partition query  | 16          | 1 KiB     |
| F    | Cross-partition query   | 16          | 1 KiB     |
| G    | Create item             | 16          | 1 KiB     |
| H    | Conditional replacement | 16          | 1 KiB     |

Collect for every case:

- Offered and completed operations.
- Financially valid result count.
- Total Request Units.
- RU per successful operation.
- p50, p95 and p99 latency.
- Retry attempts.
- HTTP 429, 409 and 412 outcomes.
- SDK diagnostics.
- Client CPU and allocation.
- Partition-level resource consumption.

Use bounded operation counts, explicit cancellation, warm-up runs and repeated independent trials.

## **Laboratory 9 — Indexing policy experiment**

Create two disposable containers with equivalent partition keys and throughput configurations.

```plaintext
Container A: Broad indexing policy
Container B: Workload-specific indexing policy
```

Insert identical synthetic documents into each container.

Then compare:

| Measurement        | Container A | Container B |
| ------------------ | ----------- | ----------- |
| Write RU/item      | Measure     | Measure     |
| Point-read RU/item | Measure     | Measure     |
| Query RU           | Measure     | Measure     |
| Index storage      | Measure     | Measure     |
| Query p99          | Measure     | Measure     |
| Result correctness | Validate    | Validate    |

Allow applicable indexing transformations to complete before comparing query behavior.

Do not modify the indexing policy of a production banking container solely to run this experiment.

# **14. Enterprise banking architecture and production scenarios**

## **14.1 Hybrid relational and Cosmos DB architecture**

Cosmos DB does not need to become the authoritative database for every banking workload.

A hybrid architecture can exploit the strengths of both relational and distributed document systems.

**Digital banking channels**

Mobile banking · Corporate payments · Internet banking

API gateway and application services

**Financial authority**

Azure SQL or PostgreSQL

Double-entry ledger · Atomic transfers · Settlement

**Distributed read models**

Azure Cosmos DB

Payment status · Customer profiles · Transaction history

Transactional outbox → CDC / Messaging → Idempotent projection consumers

Fraud analytics

Notifications

Reporting

Observability · Reconciliation · Disaster recovery

This design maintains relational transaction authority while using Cosmos DB for scalable, geographically distributed access patterns.

## **14.2 Scenario A — Clearing account becomes a hot partition**

A payment platform processes 10,000 operations/s.

A single clearing account receives 60% of traffic.

If each operation costs an assumed 5 RU:

\\[ D\_{\text{clearing}}= 10000\times0.6\times5 =30000\ RU/s \\]

That one logical partition can exceed the capacity available to it even when the container has substantial aggregate throughput.

Potential engineering responses:

- Separate the authoritative clearing balance from event history.
- Use bucketed keys for append-only historical events.
- Maintain derived aggregates asynchronously.
- Isolate the clearing workload.
- Reconsider whether the authoritative operation belongs in Cosmos DB.

Do not shard a financial balance into independent buckets without an explicit invariant-preserving transaction design.

## **14.3 Scenario B — Global payment-status queries**

A customer submits a payment in one region and retrieves its status through another.

The financial authority has committed the payment, but the distributed read model has not yet applied the corresponding event.

The correct response is not necessarily to report that the payment does not exist.

A better business contract distinguishes:

```plaintext
RECEIVED
PROCESSING
COMMITTED
PROJECTED
FAILED
UNKNOWN
```

The application can reconcile uncertain status against the authoritative transaction system.

## **14.4 Scenario C — Fraud detection feature store**

Cosmos DB can maintain customer-centric fraud features:

```json
{
  "id": "fraud-features",
  "customerId": "customer-1001",
  "transactionsLastHour": 12,
  "failedPaymentsLastHour": 3,
  "distinctDevicesLastDay": 2,
  "featureVersion": 184,
  "sourceEventPosition": "opaque-position"
}
```

Important engineering concerns:

- Feature freshness.
- Duplicate event handling.
- Out-of-order updates.
- Hot customers.
- Concurrent modifications.
- Data retention.
- Privacy and regulatory requirements.

A fraud decision must understand the freshness and completeness of the features it consumes.

## **14.5 Scenario D — Retry storm during peak traffic**

Increased payment trafficPartition saturationHTTP 429Application retriesIncreased attempt rateLonger response latencyMore in-flight requests

Mitigation requires breaking the positive feedback loop.

Possible measures include:

- Reduce offered concurrency.
- Respect service retry guidance.
- Bound retry attempts and total retry time.
- Prevent multiple application layers from independently retrying.
- Isolate noncritical workloads.
- Increase throughput where aggregate capacity is the actual constraint.
- Redesign the partition key where local concentration is the constraint.

## **14.6 Scenario E — Unknown financial operation outcome**

A transactional batch times out before the client receives its response.

Possible outcomes include:

- The operation never reached the service.
- The operation was rejected.
- The operation committed, but the response was lost.
- The client canceled while the server was completing the operation.

The application should reconcile the original stable operation identity.

A timeout is not proof of rollback.

# **15. Production runbooks, architectural decisions and risk management**

## **15.1 Runbook — HTTP 429 investigation**

| Step | Investigation                                              |
| ---- | ---------------------------------------------------------- |
| 1    | Confirm business-level latency and completion impact       |
| 2    | Measure request rate and total consumed RU                 |
| 3    | Inspect maximum normalized RU consumption                  |
| 4    | Identify saturated physical and logical partition patterns |
| 5    | Attribute charges to operation types and query shapes      |
| 6    | Inspect SDK retry diagnostics                              |
| 7    | Reduce unnecessary retries and offered concurrency         |
| 8    | Apply workload-specific capacity or partition mitigation   |
| 9    | Verify successful business goodput and p99                 |
| 10   | Document the root cause                                    |

## **15.2 Runbook — High query charges**

High RU per queryPoint read possible?Use ID and partition keyPartition key restricted?Review partition localityInspect query and indexmetricsReview projection andindexingConsider materializedprojectionMeasure correctness and RUYesNoNoYes

A query returning a small number of items is not necessarily inexpensive. The database may examine substantial data to produce those results.

## **15.3 Runbook — Change Feed lag**

Investigate:

- Incoming event rate.
- Consumer processing rate.
- Lease ownership.
- Consumer errors.
- Checkpoint advancement.
- Downstream database saturation.
- Partition skew.
- Duplicate handling.
- Projection correctness.

Do not reset checkpoints without understanding replay and reconciliation implications.

## **15.4 Runbook — Regional outage**

Before an outage:

- Verify supported account topology.
- Document regional failover procedures.
- Configure approved preferred-region routing.
- Validate application reconnection.
- Establish RPO and RTO objectives.
- Test identity and network dependencies.

During an outage:

- Monitor endpoint availability.
- Confirm authoritative write ownership.
- Bound retries.
- Track unknown outcomes.
- Prevent conflicting business processing.

After recovery:

- Reconcile financial transactions.
- Validate regional data freshness.
- Check replication and conflict state.
- Restore normal routing through approved procedures.
- Measure actual recovery time.

## **15.5 Service-model decision matrix**

| Requirement                          | Cosmos DB                           | Azure PostgreSQL         | Azure SQL                   |
| ------------------------------------ | ----------------------------------- | ------------------------ | --------------------------- |
| Flexible JSON documents              | Strong                              | Supported                | Supported                   |
| Managed horizontal partitioning      | Strong                              | More design-dependent    | More design-dependent       |
| Global distributed document access   | Strong                              | Replication architecture | Replication architecture    |
| Arbitrary relational joins           | Limited                             | Strong                   | Strong                      |
| Cross-account ACID transactions      | Requires careful partition design   | Strong                   | Strong                      |
| Configurable distributed consistency | Strong                              | Different abstraction    | Different abstraction       |
| Financial ledger constraints         | Application and partition dependent | Strong                   | Strong                      |
| RU-based resource accounting         | Yes                                 | No                       | Different governance models |
| Document-oriented read projections   | Strong                              | Suitable                 | Suitable                    |

## **15.6 Architecture decision records**

Continuing the BankCloud decision numbering:

| ADR       | Engineering decision                                                                                      |
| --------- | --------------------------------------------------------------------------------------------------------- |
| CLOUD-071 | Select Cosmos DB according to access patterns rather than replacing relational databases indiscriminately |
| CLOUD-072 | Treat partition keys as transaction and capacity boundaries                                               |
| CLOUD-073 | Monitor maximum partition saturation in addition to aggregate RU consumption                              |
| CLOUD-074 | Prefer point reads for known item identities                                                              |
| CLOUD-075 | Evaluate indexing policies against both read and write costs                                              |
| CLOUD-076 | Enforce bounded retries and admission control                                                             |
| CLOUD-077 | Preserve financial authority across distributed read projections                                          |
| CLOUD-078 | Use ETags for applicable optimistic concurrency                                                           |
| CLOUD-079 | Make Change Feed consumers idempotent                                                                     |
| CLOUD-080 | Distinguish simulation evidence from actual managed-service measurements                                  |

## **15.7 Risk register**

| Risk                                | Severity | Mitigation                                    |
| ----------------------------------- | -------- | --------------------------------------------- |
| Non-atomic cross-partition transfer | Critical | Explicit transaction architecture             |
| Duplicate financial effect          | Critical | Durable idempotency and reconciliation        |
| Stale authoritative balance         | Critical | Correct read-consistency and authority design |
| Multi-region write conflict         | High     | Ownership and conflict strategy               |
| Hot partition                       | High     | Workload-aware partition design               |
| Retry storm                         | High     | Bounded retry and concurrency budgets         |
| Unexpected RU cost                  | High     | Operation-level resource measurement          |
| Change Feed duplicate processing    | High     | Idempotent consumers                          |
| Sensitive data in diagnostics       | High     | Restricted and redacted telemetry             |
| Unverified recovery behavior        | Critical | Controlled regional recovery exercises        |

## **15.8 Technical debt**

| ID           | Unresolved item                                                     |
| ------------ | ------------------------------------------------------------------- |
| CLOUD-TD-081 | Execute actual Cosmos DB point-read and query benchmarks            |
| CLOUD-TD-082 | Measure actual RU charges under different indexing policies         |
| CLOUD-TD-083 | Compile and execute the C# reference                                |
| CLOUD-TD-084 | Validate SDK retry and cancellation behavior                        |
| CLOUD-TD-085 | Implement a more complete multi-partition query simulator           |
| CLOUD-TD-086 | Implement explicit consistency-contract models                      |
| CLOUD-TD-087 | Model partition splitting and dynamic throughput                    |
| CLOUD-TD-088 | Implement durable Change Feed consumer and lease simulation         |
| CLOUD-TD-089 | Add concurrent and durable transactional batch tests                |
| CLOUD-TD-090 | Resolve the inherited BankPerf timeout and SQLite resource warnings |

## **15.9 Implementation limitations and engineering decisions**

The BankCloud v0.5 implementation intentionally uses:

- Fixed per-partition RU budgets.
- Integer operation charges.
- Deterministic aggregate arrivals.
- One retry opportunity per subsequent tick.
- Bounded FIFO queues.
- An in-memory, single-threaded transaction model.
- A simplified ordered replication backlog.

These choices make the experiments reproducible and isolate the effects of resource saturation.

However, the package does not yet implement actual index structures, a distributed query engine, hierarchical partition routing, dynamic autoscale, real consistency protocols, durable transactional batches or a Change Feed processor.

The indexing experiment is currently a cost-sensitivity experiment and an unexecuted managed-service laboratory design. The consistency coverage consists of technical instruction, ETag and atomicity tests, and a simplified replication model.

The actual inherited BankPerf regression timeout also remains an unresolved blocker. BankCloud v0.5 should therefore be considered a tested educational extension, not a fully validated enterprise cloud platform.

# **16. Engineering synthesis and curriculum continuity**

## **16.1 Correlation with previous lessons**

| Previous lesson                    | Cosmos DB relationship                     |
| ---------------------------------- | ------------------------------------------ |
| 08 — Cardinality Estimation        | Query selectivity and resource consumption |
| 14 — Index Engineering             | Index-maintenance amplification            |
| 28 — Transaction Manager           | Atomicity and concurrency                  |
| 37 — Replication Internals         | Regional replication                       |
| 39 — Capacity Planning             | RU and partition saturation                |
| 45 — Distributed Systems           | Distributed service architecture           |
| 46 — Consistency Models            | Five Cosmos DB consistency levels          |
| 47 — Consensus Algorithms          | Conceptual replica coordination            |
| 49 — Distributed Transactions      | Cross-partition correctness                |
| 50 — Partitioning and Sharding     | Partition-key design                       |
| 51 — Distributed Query Optimizer   | Fan-out and result merging                 |
| 53 — Distributed Indexing          | Distributed query access paths             |
| 54 — Event Sourcing and CQRS       | Materialized read models                   |
| 55 — Change Data Capture           | Change Feed                                |
| 57 — Distributed Messaging         | Idempotent event processing                |
| 59 — End-to-End Performance        | Successful business goodput                |
| 62 — Network Performance           | Regional propagation latency               |
| 65 — Async and Thread Pool         | Bounded SDK concurrency                    |
| 71 — Microservices Performance     | Retry amplification and fan-out            |
| 73 — Distributed Tracing           | SDK and database attribution               |
| 75–78 — Cloud Database Engineering | Managed-service selection                  |

## **16.2 Principal engineering conclusions**

The central lesson is that **partition locality is simultaneously a performance boundary, resource-governance boundary and transaction boundary**.

Request Units make resource consumption easier to account for, but they do not eliminate the need to understand workload distribution, query execution, document size and indexing.

A well-designed Cosmos DB system must balance:

\\[ \text{Performance} + \text{Consistency} + \text{Availability} + \text{Correctness} + \text{Cost} \\]

These objectives interact and sometimes conflict.

The best partition key is not necessarily the one with the highest cardinality. The best consistency level is not necessarily the strongest available. The best indexing policy is not necessarily the broadest.

The correct design follows from the business invariants, access patterns, geographic requirements and measured workload characteristics.

## **16.3 Official technical references**

The following references provide the starting point for further investigation. Current service-specific limits, pricing, regional availability and SDK behavior should be verified against the applicable documentation.

| Topic                | Official reference                                                                                                                    |
| -------------------- | ------------------------------------------------------------------------------------------------------------------------------------- |
| Service architecture | [Azure Cosmos DB documentation](https://learn.microsoft.com/azure/cosmos-db/?utm_source=chatgpt.com)                                  |
| Partitioning         | [Partitioning overview](https://learn.microsoft.com/azure/cosmos-db/partitioning-overview?utm_source=chatgpt.com)                     |
| Hierarchical keys    | [Hierarchical partition keys](https://learn.microsoft.com/azure/cosmos-db/hierarchical-partition-keys?utm_source=chatgpt.com)         |
| Request Units        | [Request Units](https://learn.microsoft.com/azure/cosmos-db/request-units?utm_source=chatgpt.com)                                     |
| Consistency          | [Consistency levels](https://learn.microsoft.com/azure/cosmos-db/consistency-levels?utm_source=chatgpt.com)                           |
| Service limits       | [Azure Cosmos DB limits](https://learn.microsoft.com/azure/cosmos-db/concepts-limits?utm_source=chatgpt.com)                          |
| Indexing             | [Indexing policies](https://learn.microsoft.com/azure/cosmos-db/index-policy?utm_source=chatgpt.com)                                  |
| Transactions         | [Transactional batch](https://learn.microsoft.com/azure/cosmos-db/nosql/transactional-batch?utm_source=chatgpt.com)                   |
| Change Feed          | [Change Feed overview](https://learn.microsoft.com/azure/cosmos-db/change-feed?utm_source=chatgpt.com)                                |
| Throttling           | [Troubleshoot HTTP 429](https://learn.microsoft.com/azure/cosmos-db/nosql/troubleshoot-request-rate-too-large?utm_source=chatgpt.com) |
| Monitoring           | [Monitor Azure Cosmos DB](https://learn.microsoft.com/azure/cosmos-db/monitor?utm_source=chatgpt.com)                                 |
| SDK internals        | [.NET SDK source repository](https://github.com/Azure/azure-cosmos-dotnet-v3?utm_source=chatgpt.com)                                  |

## **Curriculum progress**

## **Phase 06 — Cloud Data Platform Engineering**

Overall curriculum coverage

# **75.96%**

79 of 104 lessons

Phase 06 coverage

# **50%**

5 of 10 lessons

75 — Cloud Database Architecture & Service Models

76 — Azure SQL Performance Engineering

77 — Azure SQL Managed Instance & SQL Server VM

78 — Azure PostgreSQL Engineering

79 — Azure Cosmos DB Engineering

**80 — Azure Managed Redis Engineering**

81 — Cloud Messaging & Event Engineering

82 — Cloud Analytical Data Platforms

83 — Cloud FinOps & Capacity Engineering

84 — Enterprise Azure Data Platform Capstone

Curriculum coverage represents lessons delivered, not independently verified mastery or completion of every practical cloud experiment.

# **Next lesson — Lesson 80: Azure Managed Redis Engineering**

The next lesson extends the Redis performance foundations from Lesson 69 into managed cloud caching, distributed memory architecture and enterprise banking reliability.

### **Complete Lesson 80 prompt**

Start Lesson 80 — Azure Managed Redis Engineering.

Continue Phase 06 — Cloud Data Platform Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Follow our established 16-section learning standard. Teach me in full technical detail.

Include Azure Managed Redis architecture, service models, Redis Enterprise architecture, cluster topology, shards, replicas, availability zones, regional distribution, private networking, Microsoft Entra authentication, TLS, managed maintenance, migration considerations and supported persistence capabilities.

Include Redis internal data structures, strings, hashes, lists, sets, sorted sets, streams, probabilistic structures, RESP protocol, event-loop architecture, command execution, memory allocation, fragmentation, expiration, eviction and active memory defragmentation.

Include Redis Cluster hash slots, hash tags, key distribution, MOVED and ASK redirections, topology refresh, resharding, hot keys, large keys, uneven shard utilization, connection multiplexing, pipelining, batching and distributed resource governance.

Include cache-aside, read-through, write-through, write-behind, cache invalidation, negative caching, TTL jitter, cache stampede, request coalescing, distributed locks, fencing tokens, cache consistency, version-aware invalidation and financial correctness.

Include replication, failover, persistence, recovery, durability limitations, asynchronous replication, replication lag, split-brain considerations, regional recovery, backup and disaster recovery.

Include mathematical models for cache hit ratio, backend request amplification, memory capacity, key distribution, shard saturation, network bandwidth, replication backlog, eviction pressure, cache stampede, latency, cost and workload isolation.

Include StackExchange.Redis internals, ConnectionMultiplexer, asynchronous command execution, timeout diagnostics, backlog behavior, connection recovery, client-side CPU and memory pressure, ASP.NET Core integration and OpenTelemetry correlation.

Correlate with Lessons 39, 46, 48, 50, 56, 59–73 and 75–79.

Implement BankCloud v0.4-derived v0.5 to v0.6 using the actual BankCloud v0.5 package. Inspect and preserve all inherited files byte-for-byte unless a necessary change is explicitly documented.

Execute the complete inherited BankCloud baseline and attempt fresh regression testing of embedded BankDBRE, BankDDS and BankPerf projects. Investigate the incomplete BankPerf rerun and reproduced SQLite ResourceWarning from Lesson 79. Use bounded execution and preserve partial evidence if a suite cannot complete.

Detect actual Redis, Valkey, Azure SDK, .NET SDK, Docker, Podman, Azure CLI and managed-service connectivity capabilities.

Implement bounded cache resource-governance models covering shard capacity, deterministic key distribution, memory accounting, TTL expiration, eviction, hot-key saturation, cache stampede, request coalescing, replication backlog, failover and version-aware invalidation.

Where compatible Redis or Valkey execution is available, perform actual controlled experiments involving command latency, pipelining, concurrency, item size, memory consumption and cache correctness. Otherwise execute explicitly labeled local models and provide reproducible real-service laboratories.

Provide meaningful regression tests, structured reports, actual execution evidence, C# reference implementations, source-code investigation, internal architecture diagrams, mathematical derivations, enterprise banking scenarios, production runbooks, architecture decision records, risk register and technical debt.

Provide downloadable BankCloud v0.6 source code and complete available regression evidence.

No knowledge assessment. Maximum 5,000 lines. Do not include a separate Lesson deliverables section.

Start Lesson 80 — Azure Managed Redis Engineering&#x20;
