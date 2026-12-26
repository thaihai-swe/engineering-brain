# **Lesson 53 — Distributed Indexing Architecture**

**Phase 04 — Distributed Data Systems & Architecture**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Dimension                | Scope                                                                                           |
| ------------------------ | ----------------------------------------------------------------------------------------------- |
| Lesson                   | 53 of 104                                                                                       |
| Phase                    | 04 — Lesson 9 of 14                                                                             |
| Previous lesson          | Distributed Storage Engine Internals                                                            |
| Implementation           | BankDDS v0.8 → v0.9                                                                             |
| Core topics              | Local and global indexes, distributed index maintenance, consistency, uniqueness                |
| Reference technologies   | SQL Server, PostgreSQL, MySQL, Citus, Vitess, CockroachDB, TiDB, Cassandra, DynamoDB, Cosmos DB |
| Implementation languages | Python, C#                                                                                      |
| Learning standard        | 16 sections                                                                                     |
| Knowledge assessment     | None                                                                                            |

In Lesson 52, we established persistent partition storage using WAL, MemTables, SSTables, sparse indexes, compaction and crash recovery.

In Lesson 53, we move from **how records are physically stored** to **how records can be efficiently located across a distributed database**, especially when a query does not contain the partition key.

Distributed indexing introduces a particularly difficult engineering problem: an index may reside on a different machine from the record it describes. Maintaining that relationship correctly requires more than an efficient search data structure.

## **1. Distributed indexing fundamentals**

### **1.1 The fundamental problem**

Consider a banking customer database partitioned by customer ID.

```sql
CREATE TABLE Customers
(
    CustomerId BIGINT NOT NULL PRIMARY KEY,
    Email VARCHAR(320) NOT NULL,
    CountryCode CHAR(2) NOT NULL,
    RiskScore INT NOT NULL
);
```

A query containing the partition key can be routed directly:

```sql
SELECT *
FROM Customers
WHERE CustomerId = 100023;
```

But a query using a different attribute presents a challenge:

```sql
SELECT *
FROM Customers
WHERE Email = 'customer@example.com';
```

The email does not reveal the customer ID or the partition containing that customer.

Without an appropriate distributed index, the coordinator may need to query every partition.

**Scatter-gather lookup**

**Global secondary-index lookup**

The global index reduces partition fan-out but adds another persistent data structure that must remain synchronized with the primary records.

### **1.2 Primary and secondary indexes**

| Index                  | Purpose                                                |
| ---------------------- | ------------------------------------------------------ |
| Primary index          | Locate records using their primary identity            |
| Secondary index        | Locate records using alternative attributes            |
| Clustered index        | Organize primary records according to an index key     |
| Nonclustered index     | Maintain a separate access structure                   |
| Local secondary index  | Index records belonging to a particular data partition |
| Global secondary index | Index records across multiple data partitions          |
| Covering index         | Supply all attributes required by a particular query   |
| Unique index           | Enforce uniqueness within its defined scope            |

These classifications describe different dimensions. An index can simultaneously be global, secondary, unique and covering.

### **1.3 Partition key versus index key**

The partition key determines data placement. The index key determines how an access structure is searched.

For example:

```plaintext
Primary key:      CustomerId
Partition key:    CustomerId
Secondary key:    Email
Index locator:    CustomerId
```

A global index may itself be partitioned by email, independently of the primary table's customer-ID partitioning.

That creates two distinct routing operations:

```plaintext
Hash(email) → Index partition
Hash(customerId) → Primary partition
```

### **1.4 The distributed indexing contract**

A correct index must distinguish three guarantees:

| Guarantee    | Meaning                                                    |
| ------------ | ---------------------------------------------------------- |
| Soundness    | Returned index matches correspond to valid primary records |
| Completeness | All qualifying primary records can be found                |
| Uniqueness   | No prohibited duplicate key can be committed               |

Primary-record verification can improve soundness by filtering stale index entries. It cannot, by itself, establish completeness: an index entry that was never created cannot be discovered through that index.

This distinction will be central to BankDDS v0.9.

## **2. Local and global index architecture**

### **2.1 Local secondary indexes**

A local secondary index contains entries for records stored within its associated primary partition.

Advantages include simpler transactional maintenance, good data locality and easier partition lifecycle management.

The disadvantage is that a query without the distribution key may still require every partition's local index.

A local index reduces the work performed within each partition but does not necessarily reduce the number of partitions contacted.

### **2.2 Global secondary indexes**

A global secondary index covers records across the entire logical table.

Its placement can be independent of the primary data.

The index can reduce read fan-out substantially. However, a single logical update may now affect several independently managed partitions.

### **2.3 Partition-aligned versus independently partitioned indexes**

| Dimension                | Partition-aligned                | Independently partitioned           |
| ------------------------ | -------------------------------- | ----------------------------------- |
| Placement                | Follows primary data             | Follows index key                   |
| Write locality           | Usually strong                   | Potentially remote                  |
| Equality routing         | Depends on primary partition key | Can route by secondary key          |
| Range routing            | Depends on partition strategy    | Depends on index partition strategy |
| Unique constraints       | Often partition-scoped           | Potentially global                  |
| Migration                | Moves with primary partition     | Separate placement lifecycle        |
| Transaction coordination | Simpler                          | More complex                        |
| Failure dependencies     | Mostly primary partition         | Primary and index partitions        |

### **2.4 Centralized global indexes**

A small distributed system might maintain one centralized index:

```plaintext
Global index server
    Email → Customer ID
    Customer ID → Primary partition
```

This simplifies routing but introduces capacity limits, contention and availability dependencies.

A distributed global index partitions the index itself, allowing independent scaling.

### **2.5 Hash versus range partitioned indexes**

| Property             | Hash partitioning                   | Range partitioning            |
| -------------------- | ----------------------------------- | ----------------------------- |
| Equality lookup      | Efficient routing                   | Efficient routing             |
| Ordered range lookup | Often scatter-gather                | Targeted contiguous ranges    |
| Distribution         | Generally balanced for diverse keys | Sensitive to key distribution |
| Sequential inserts   | Usually distributed                 | May create a hot range        |
| Global ordering      | Requires merge/sort                 | More natural                  |
| Common example       | Customer email                      | Transaction timestamp         |

Hashing a low-cardinality index attribute can still create hotspots.

For example, hashing `PaymentStatus` does not distribute millions of `PENDING` payments across many index partitions if identical values must route to the same partition.

### **2.6 Bucketed secondary indexes**

A hot secondary key can be distributed using additional buckets:

```plaintext
Index key:
    PaymentStatus
    BucketId
    PaymentId
```

For 16 buckets:

```plaintext
PENDING:00
PENDING:01
...
PENDING:15
```

This distributes write pressure but requires up to 16 bucket lookups for a complete status query.

It is a deliberate trade-off between write scalability and read fan-out.

## **3. Physical index structures and key encoding**

### **3.1 B-tree secondary indexes**

A B+tree secondary index typically contains ordered keys and primary-record locators.

The locator can be a physical row identifier, a clustered key or a logical primary key.

### **3.2 Physical versus logical locators**

| Locator                   | Example               | Trade-off                                 |
| ------------------------- | --------------------- | ----------------------------------------- |
| Physical row locator      | Page and slot         | Direct access, sensitive to relocation    |
| Logical primary key       | Customer ID           | Stable identity, additional lookup        |
| Clustered index key       | InnoDB primary key    | Integrates with clustered storage         |
| Partition and primary key | Shard ID + account ID | Fast routing, potentially stale placement |
| Versioned locator         | Primary key + epoch   | Detects obsolete routing                  |

In distributed systems, storing a permanent physical shard address inside every secondary index entry can make partition migration expensive.

A logical primary key combined with authoritative routing metadata is often more flexible.

### **3.3 LSM-based secondary indexes**

An LSM engine can represent secondary indexes as additional ordered key spaces.

```plaintext
Primary key space:

P|Customer-001 → Customer record
P|Customer-002 → Customer record

Secondary key space:

I|Email|alice@example.com|Customer-001 → Marker
I|Email|bob@example.com|Customer-002   → Marker
```

A nonunique index includes the primary key as a tie-breaker.

This allows multiple records to share the same indexed value without overwriting one another.

### **3.4 Composite indexes**

Consider:

```sql
CREATE INDEX IX_Payments_Account_Status_Date
ON Payments
(
    AccountId,
    PaymentStatus,
    CreatedAt
);
```

The logical ordering is lexicographic:

```plaintext
AccountId
    → PaymentStatus
        → CreatedAt
```

Queries that constrain leading components can often use the index efficiently.

| Predicate                                         | Expected access suitability      |
| ------------------------------------------------- | -------------------------------- |
| AccountId = A                                     | Strong                           |
| AccountId = A AND Status = PENDING                | Strong                           |
| AccountId = A AND Status = PENDING AND date range | Strong                           |
| Status = PENDING                                  | Often weak without another index |
| CreatedAt range only                              | Often weak                       |

Some engines implement skip scans or other optimizations, so the leftmost-prefix principle is not an absolute restriction.

### **3.5 Why delimiter concatenation is unsafe**

A naive composite encoding:

```python
def encode_key(parts):
    return "|".join(parts)
```

These distinct tuples collide:

```python
("A|B", "C")
("A", "B|C")
```

Both produce:

```plaintext
A|B|C
```

A robust encoding needs unambiguous component boundaries and type information.

### **3.6 Order-preserving integer encoding**

Signed integers require special handling if binary lexicographic ordering must match numeric ordering.

For signed 64-bit integers, one approach is to shift the signed range into the unsigned range and encode it in big-endian order.

```python
def ordered_int64(value: int) -> bytes:
    if not -(1 << 63) <= value < (1 << 63):
        raise OverflowError()

    shifted = value + (1 << 63)

    return shifted.to_bytes(8, "big")
```

The resulting byte order follows numeric order.

| Integer | Encoded hexadecimal |
| ------- | ------------------- |
| -2      | `7ffffffffffffffe`  |
| -1      | `7fffffffffffffff`  |
| 0       | `8000000000000000`  |
| 1       | `8000000000000001`  |
| 2       | `8000000000000002`  |

This example is suitable for fixed-width signed integers. Strings, decimals, floating-point values, nulls and descending sort order require additional encoding rules.

### **3.7 Collation and normalization**

Distributed index encoding must preserve the database's intended comparison semantics.

Consider:

```plaintext
Alice@example.com
alice@example.com
```

Whether these are equivalent depends on the application's identity rules and the database's collation.

Additional issues include Unicode normalization, accent sensitivity, locale-specific ordering, trailing spaces and case folding.

A global unique index cannot enforce the intended business constraint if different partitions normalize keys differently.

### **3.8 Prefix compression**

Sorted index keys often share common prefixes:

```plaintext
ACCOUNT-000001
ACCOUNT-000002
ACCOUNT-000003
```

Prefix compression stores the shared portion once and encodes differences.

Production block formats typically use restart points to allow efficient random access without reconstructing every preceding key.

### **3.9 Fence pointers and sparse indexes**

An immutable file can store selected keys and offsets:

```plaintext
A000 → Block 0
A128 → Block 1
A256 → Block 2
```

This narrows the lookup to a candidate block.

BankDDS v0.8 already implements a sparse index containing one key-offset entry per 16 SSTable records.

BankDDS v0.9 reuses that persistent storage engine rather than replacing it.

### **3.10 BankDDS composite encoding decision**

The new implementation uses canonical JSON followed by hexadecimal encoding.

This provides deterministic, unambiguous component boundaries for supported string and integer values.

It does **not** preserve numeric ordering.

For example, textual encodings of 10 and 2 do not necessarily sort in numeric order.

Consequently, BankDDS v0.9 supports exact integer equality through an encoded prefix range, but does not claim general numeric range-index semantics.

## **4. Specialized distributed index structures**

### **4.1 Covering indexes**

A covering index contains enough information to satisfy a query without fetching the primary record.

SQL Server example:

```sql
CREATE INDEX IX_Payments_Account_Status
ON Payments(AccountId, PaymentStatus)
INCLUDE (AmountMinor, CurrencyCode);
```

A query retrieving only those attributes may avoid a primary lookup.

In a distributed system, avoiding that lookup can also eliminate a network round trip.

The trade-off is greater index storage and maintenance cost.

An asynchronously maintained covering index may expose stale values unless the query's consistency contract permits them.

### **4.2 Functional indexes**

A functional index stores the result of an expression.

PostgreSQL example:

```sql
CREATE INDEX ix_customers_normalized_email
ON customers (lower(email));
```

Distributed functional indexes require deterministic expression evaluation across nodes.

Version differences, collations, time zones and nondeterministic functions can produce inconsistent index entries.

### **4.3 Partial indexes**

A partial index contains only records satisfying a predicate.

```sql
CREATE INDEX ix_pending_payments
ON payments (account_id, created_at)
WHERE status = 'PENDING';
```

This can significantly reduce index size when pending payments represent a small fraction of the total dataset.

Index maintenance must handle transitions into and out of the predicate.

```plaintext
CREATED → PENDING     Insert index entry
PENDING → COMPLETED   Remove index entry
```

### **4.4 Inverted indexes**

An inverted index maps terms to matching document identifiers.

Distributed full-text engines additionally manage tokenization, term frequencies, posting-list compression, segment merging, relevance scoring and distributed top-K retrieval.

### **4.5 Bitmap indexes**

A bitmap index represents matching row positions as bit vectors.

The intersection identifies rows 2 and 6.

Compressed bitmap structures such as Roaring bitmaps are useful for analytical filtering and index intersection.

### **4.6 Zone maps and min/max indexes**

A zone map records summary information for a block or segment.

| Segment | Minimum amount | Maximum amount |
| ------- | -------------- | -------------- |
| A       | 0              | 999            |
| B       | 1,000          | 4,999          |
| C       | 5,000          | 9,999          |
| D       | 10,000         | 50,000         |

A query for amounts greater than 10,000 can eliminate segments A, B and C.

Zone maps are coarse-grained data-skipping structures rather than exact row locators.

Their effectiveness depends heavily on physical data ordering.

### **4.7 Bloom filters**

Bloom filters can eliminate candidate files or partitions that definitely do not contain a requested key.

For a correctly constructed filter:

\\[ p\approx(1-e^{-kn/m})^k \\]

At optimal hash-function count:

\\[ \frac mn=-\frac{\ln p}{(\ln2)^2} \\]

| Target false-positive rate | Approximate bits per key |
| -------------------------- | ------------------------ |
| 10%                        | 4.79                     |
| 1%                         | 9.59                     |
| 0.1%                       | 14.38                    |
| 0.01%                      | 19.17                    |

A filter must correspond to the correct immutable data version. A stale filter that omits newly inserted keys cannot safely be used to eliminate those keys.

### **4.8 Distributed vector indexes**

Vector indexes support similarity search over high-dimensional embeddings.

Common structures include:

| Structure  | Principle                                  |
| ---------- | ------------------------------------------ |
| HNSW       | Hierarchical proximity graph               |
| IVF        | Partition vectors into candidate clusters  |
| PQ         | Compress vectors using quantized subspaces |
| Flat index | Exact exhaustive comparison                |

A distributed vector query may search multiple shards and merge local nearest-neighbor candidates.

For exact local searches over a complete disjoint partitioning, merging each shard's top-K results is sufficient to compute global top-K, subject to consistent scoring and tie handling.

Approximate local searches introduce additional recall uncertainty.

Vector indexes are useful for semantic search and fraud investigation, but similarity results are not substitutes for exact financial identity constraints.

### **4.9 Learned indexes**

A learned index models the relationship between a key and its approximate position:

\\[ Position\approx f(Key) \\]

A prediction can narrow the search interval, followed by an exact verification step.

The challenges include distribution drift, updates, bounded prediction error and integration with distributed partition metadata.

A learned routing prediction must never override authoritative ownership information.

## **5. Distributed index query execution**

### **5.1 Index lookup execution pipeline**

\#chatgpt-mermaid-\_r_7aq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7aq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7aq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7aq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7aq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7aq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7aq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7aq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7aq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7aq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7aq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7aq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7aq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7aq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7aq\_ p{margin:0;}#chatgpt-mermaid-\_r_7aq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7aq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7aq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7aq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7aq\_ .label text,#chatgpt-mermaid-\_r_7aq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7aq\_ .node rect,#chatgpt-mermaid-\_r_7aq\_ .node circle,#chatgpt-mermaid-\_r_7aq\_ .node ellipse,#chatgpt-mermaid-\_r_7aq\_ .node polygon,#chatgpt-mermaid-\_r_7aq\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7aq\_ .rough-node .label text,#chatgpt-mermaid-\_r_7aq\_ .node .label text,#chatgpt-mermaid-\_r_7aq\_ .image-shape .label,#chatgpt-mermaid-\_r_7aq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7aq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7aq\_ .rough-node .label,#chatgpt-mermaid-\_r_7aq\_ .node .label,#chatgpt-mermaid-\_r_7aq\_ .image-shape .label,#chatgpt-mermaid-\_r_7aq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7aq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7aq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7aq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7aq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7aq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7aq\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7aq\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7aq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7aq\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7aq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7aq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7aq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7aq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7aq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7aq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7aq\_ .icon-shape,#chatgpt-mermaid-\_r_7aq\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7aq\_ .icon-shape p,#chatgpt-mermaid-\_r_7aq\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7aq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7aq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7aq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7aq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7aq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7aq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7aq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7aq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7aq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7aq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7aq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7aq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7aq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7aq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7aq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7aq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7aq\_ .node rect,#chatgpt-mermaid-\_r_7aq\_ .node circle,#chatgpt-mermaid-\_r_7aq\_ .node ellipse,#chatgpt-mermaid-\_r_7aq\_ .node polygon,#chatgpt-mermaid-\_r_7aq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7aq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7aq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7aq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7aq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7aq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL predicateOptimizer selects indexDetermine index partitionsExecute index lookupCollect primary keysResolve primary partitionownershipBatch primary lookupsVerify residual predicatesMerge and return results

A distributed optimizer must estimate not only local index cost but also remote request count, network transfer, skew and primary lookup amplification.

### **5.2 Index back lookups**

Consider an index entry:

```plaintext
Email = customer@example.com
CustomerId = 100023
```

The index may not contain the customer's complete record.

A second request retrieves the primary row.

This is conceptually related to SQL Server key lookups, InnoDB clustered-index lookups and PostgreSQL heap fetches, but distribution introduces additional network and availability costs.

### **5.3 Batched remote lookups**

Instead of issuing one request per primary key:

```plaintext
GET A
GET B
GET C
GET D
```

Group keys by their current owner:

```plaintext
Shard 1 → MultiGet(A, C)
Shard 2 → MultiGet(B, D)
```

Benefits include fewer network round trips, lower RPC overhead, better scheduling and potential storage locality improvements.

Batch size must remain bounded to avoid excessive memory usage, request latency and oversized messages.

### **5.4 Index intersection**

Given:

```plaintext
Index Currency=SGD:
    P1, P2, P4, P8

Index Status=PENDING:
    P2, P3, P4, P9
```

Intersection:

```plaintext
P2, P4
```

For sorted posting lists, merge intersection can run in:

\\[ O(N_1+N_2) \\]

Distributed intersection can be performed at a coordinator or after repartitioning by primary key.

### **5.5 Index union**

For predicates such as:

```sql
WHERE Status = 'FAILED'
   OR Status = 'REJECTED'
```

The engine can combine two index result sets and remove duplicate row identities when required by query semantics.

The optimizer must preserve SQL null semantics and bag semantics rather than blindly treating every relational operation as a mathematical set operation.

### **5.6 Distributed range scans**

A range-partitioned index can identify only the partitions overlapping a requested interval.

```plaintext
Index partition A: [0, 1000)
Index partition B: [1000, 2000)
Index partition C: [2000, 3000)

Requested range: [1500, 2500)
```

Only B and C need to be contacted.

If the index is hash-partitioned by the indexed value, the same numeric range generally cannot be mapped to a small contiguous partition set.

### **5.7 Distributed merge iterators**

Suppose three workers return sorted streams:

```plaintext
A: 1, 5, 9
B: 2, 4, 8
C: 3, 6, 7
```

A coordinator can use a min-heap to merge them.

```python
from heapq import merge

result = list(merge(
    [1, 5, 9],
    [2, 4, 8],
    [3, 6, 7]
))
```

Result:

```plaintext
1, 2, 3, 4, 5, 6, 7, 8, 9
```

For \\(P\\) streams and \\(N\\) output records:

\\[ T=O(N\log P) \\]

Production distributed iterators additionally require flow control, cancellation, continuation tokens, retry handling and snapshot consistency.

### **5.8 Optimizer integration**

An illustrative cost model:

\\[ C\_{index}= C\_{route} +C\_{indexSeek} +C\_{network} +C\_{primaryFetch} +C\_{verification} \\]

Compare it with:

\\[ C\_{scan}= C\_{partitionFanout} +C\_{dataScan} +C\_{filter} +C\_{resultTransfer} \\]

A global index is not automatically the cheapest plan.

If a predicate matches 60% of a table, a distributed scan may be cheaper than millions of scattered primary lookups.

## **6. Mathematical foundations of distributed indexing**

### **6.1 B-tree fan-out and depth**

Let:

- \\(B\\) = usable page bytes.
- \\(K\\) = average separator-key bytes.
- \\(P\\) = child-pointer bytes.

An approximate internal-node fan-out is:

\\[ F\approx\left\lfloor\frac{B}{K+P}\right\rfloor \\]

For 7,200 usable bytes, 24-byte keys and 8-byte pointers:

\\[ F=\left\lfloor\frac{7200}{32}\right\rfloor=225 \\]

If leaves contain approximately 200 entries, a billion-record index requires roughly five million leaf pages.

An idealized tree would require approximately three internal levels above the leaves:

\\[ \left\lceil\log\_{225}(5000000)\right\rceil=3 \\]

Actual depth depends on fill factor, compression, page format and key distribution.

### **6.2 Index selectivity**

\\[ Selectivity=\frac{MatchingRows}{TotalRows} \\]

For a table containing 100 million payments:

| Predicate       | Matching rows | Selectivity |
| --------------- | ------------- | ----------- |
| PaymentId = X   | 1             | 0.000001%   |
| AccountId = A   | 1,000         | 0.001%      |
| Status = FAILED | 500,000       | 0.5%        |
| Currency = SGD  | 60,000,000    | 60%         |

High-selectivity predicates in the conventional database sense—those returning few rows—are usually attractive index candidates.

Low-cardinality attributes may still benefit from partial, bitmap or covering indexes.

### **6.3 Partition fan-out**

For \\(P\\) primary partitions:

- Scatter-gather lookup: \\(P\\) partition probes.
- Hash-routed global equality index: typically one logical index partition probe.
- Primary lookup: one or more primary partitions, depending on the matches.

For 128 partitions and a unique secondary-key match:

03570105140Scatter-gatherGlobal index + primaryCovering global index

Illustrative request counts. Replica communication, retries and metadata requests are excluded.

### **6.4 Expected primary partitions touched**

Suppose \\(M\\) matching primary records are independently and uniformly distributed across \\(P\\) partitions.

The expected number of distinct partitions touched is:

\\[ E[D]=P\left(1-\left(1-\frac1P\right)^M\right) \\]

For 64 partitions:

| Matching records | Expected partitions touched |
| ---------------- | --------------------------- |
| 1                | 1.00                        |
| 10               | 9.33                        |
| 100              | 50.75                       |
| 1,000            | Approximately 64            |

As the number of matches increases, even a precisely routed global index may eventually require primary access across nearly the entire cluster.

### **6.5 Tail latency amplification**

For independent, identically distributed worker latency with cumulative distribution \\(F(t)\\):

\\[ P(T\_{max}\le t)=F(t)^P \\]

If each worker has a 99% probability of completing within 10 ms:

0%30%60%90%120%18163264128

Real worker latencies can be correlated, so independence is a modeling assumption rather than a production guarantee.

### **6.6 Index storage overhead**

For \\(N\\) rows and average encoded index-entry size \\(E\\):

\\[ S\_{index}=NE \\]

For 100 million records and 64 bytes per entry:

\\[ S\_{index}=6.4GB \\]

With three replicas and local space amplification of 1.5:

\\[ S\_{physical}=6.4\times3\times1.5=28.8GB \\]

This excludes additional metadata, temporary compaction files and caches.

### **6.7 Index write amplification**

Suppose a primary record has four secondary indexes.

An insertion may generate:

```plaintext
1 primary write
4 secondary-index writes
```

An update changing every indexed attribute may generate:

```plaintext
1 primary update
4 old index-entry deletions
4 new index-entry insertions
```

Nine logical storage mutations may result from one application update.

For LSM-based storage:

\\[ WA\_{total}= \frac{B_pA_p+\sum_i B_iA_i}{B\_{application}} \\]

Where \\(B_i\\) is the logical byte volume for an index and \\(A_i\\) is its storage-engine amplification.

Replication introduces further network and persistent-storage costs.

### **6.8 Index backfill duration**

For dataset size \\(D\\) and effective backfill throughput \\(R\\):

\\[ T\_{backfill}=\frac DR \\]

For 2 TB at 100 MB/s:

\\[ T\_{backfill}=20000s\approx5.56h \\]

If concurrent changes arrive at 20 MB/s, the system may accumulate approximately 400 GB of change data during that initial scan.

With a catch-up processor capable of 70 MB/s:

\\[ T\_{catchup}=\frac{400000}{70-20}=8000s \\]

Approximately 2.22 additional hours.

The processor must exceed the ongoing change rate to converge.

### **6.9 Distributed uniqueness contention**

A unique indexed key acts as a serialization point for competing attempts to claim that key.

For an illustrative service time of 5 ms:

\\[ \mu=\frac1{0.005}=200 \\]

A single strictly serialized key could process at most approximately 200 such operations per second before other overhead.

Adding unrelated partitions does not eliminate contention on the same unique key.

### **6.10 Index availability dependencies**

A lookup requiring both an index service and a primary service depends on both being available.

Under a simplified independence assumption:

\\[ A\_{lookup}=A\_{index}A\_{primary} \\]

If each provides 99.99% availability:

\\[ A\_{lookup}=99.980001\\% \\]

A safe primary-scan fallback can improve availability, but only if sufficient capacity exists and the fallback preserves the required consistency semantics.

## **7. Index maintenance, consistency and global uniqueness**

### **7.1 Synchronous transactional index maintenance**

A transactional global index should make the primary record and its corresponding index changes visible according to a common transaction contract.

Index partitionPrimary partitionTransaction coordinatorClientIndex partitionPrimary partitionTransaction coordinatorClient#chatgpt-mermaid-\_r_7d5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7d5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7d5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7d5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7d5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7d5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7d5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7d5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7d5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7d5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7d5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7d5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7d5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7d5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7d5\_ p{margin:0;}#chatgpt-mermaid-\_r_7d5\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_7d5\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d5\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d5\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d5\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7d5\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7d5\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d5\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d5\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d5\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7d5\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d5\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d5\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d5\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_7d5\_ .labelText,#chatgpt-mermaid-\_r_7d5\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d5\_ .loopText,#chatgpt-mermaid-\_r_7d5\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d5\_ .sectionTitle,#chatgpt-mermaid-\_r_7d5\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d5\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_7d5\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7d5\_ .noteText,#chatgpt-mermaid-\_r_7d5\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7d5\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7d5\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7d5\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7d5\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7d5\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7d5\_ .actor-man circle,#chatgpt-mermaid-\_r_7d5\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_7d5\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7d5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7d5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7d5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7d5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7d5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7d5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Durable commit decisionInsert customerPrepare primary recordPrepare index entryPreparedPreparedCommitCommitTransaction committed

This is a conceptual two-phase-commit sequence. Correct distributed visibility also requires appropriate isolation, transaction-status resolution and recovery rules.

### **7.2 Asynchronous index maintenance**

An asynchronous index is a projection of authoritative primary data.

Index projectionChange logPrimary databaseClientIndex projectionChange logPrimary databaseClient#chatgpt-mermaid-\_r_7d6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7d6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7d6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7d6\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7d6\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7d6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7d6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7d6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7d6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7d6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7d6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7d6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7d6\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7d6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7d6\_ p{margin:0;}#chatgpt-mermaid-\_r_7d6\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_7d6\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d6\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d6\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d6\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7d6\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7d6\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d6\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d6\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d6\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7d6\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d6\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_7d6\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d6\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_7d6\_ .labelText,#chatgpt-mermaid-\_r_7d6\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d6\_ .loopText,#chatgpt-mermaid-\_r_7d6\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d6\_ .sectionTitle,#chatgpt-mermaid-\_r_7d6\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_7d6\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_7d6\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7d6\_ .noteText,#chatgpt-mermaid-\_r_7d6\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7d6\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7d6\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7d6\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_7d6\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7d6\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7d6\_ .actor-man circle,#chatgpt-mermaid-\_r_7d6\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_7d6\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7d6\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7d6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7d6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7d6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7d6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7d6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7d6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Update recordCommit changeSuccessDeliver committed changeApply index mutation

The primary transaction can complete without waiting for the index projection.

The index may therefore lag behind the authoritative state.

### **7.3 Stale and missing entries**

**Stale entry**

Index

A → Value 100

Primary

A → Value 200

False-positive candidate

Primary verification can reject it.

**Missing entry**

Index

No entry for B

Primary

B → Value 100

False-negative result

Primary verification cannot discover it.

Define the authoritative matching set:

\\[ M(v)=\\{k\mid Primary(k)=v\\} \\]

And the index candidate set:

\\[ I(v)=\\{k\mid Index(v,k)\ exists\\} \\]

After primary verification:

\\[ R(v)=I(v)\cap M(v) \\]

Under a stable primary state:

\\[ R(v)\subseteq M(v) \\]

This establishes soundness, but completeness requires:

\\[ M(v)\subseteq I(v) \\]

Both conditions are necessary for an exact result.

### **7.4 Precision and recall**

For an index projection:

\\[ Precision=\frac{TP}{TP+FP} \\]

\\[ Recall=\frac{TP}{TP+FN} \\]

Primary verification can raise precision to 100% under the stable-state assumptions.

Recall may remain below 100% if entries are missing.

For authoritative financial queries, incomplete recall is often unacceptable.

### **7.5 Distributed uniqueness race**

Suppose two customers concurrently attempt to register the same unique external identity.

```plaintext
Transaction A:
    Search global index → absent

Transaction B:
    Search global index → absent

Transaction A:
    Insert customer A

Transaction B:
    Insert customer B
```

Both operations may succeed if uniqueness is implemented as an ordinary check followed by an independent insert.

The correct design needs an atomic claim of the unique key.

### **7.6 Conditional writes and compare-and-swap**

A unique-key registry can represent:

```plaintext
NormalizedIdentity → OwnerPrimaryKey
```

A conditional insertion succeeds only if the key is absent.

Conceptually:

```python
registry.compare_and_swap(
    key=normalized_identity,
    expected=None,
    replacement=customer_id
)
```

However, atomic reservation of the index key is not enough to guarantee that the corresponding primary record exists.

The reservation and primary mutation must be coordinated through a transaction or a carefully designed recoverable reservation protocol.

### **7.7 Unique index state machine**

\#chatgpt-mermaid-\_r_7e9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7e9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7e9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7e9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7e9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7e9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7e9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7e9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7e9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7e9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7e9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7e9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7e9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7e9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7e9\_ p{margin:0;}#chatgpt-mermaid-\_r_7e9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7e9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7e9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7e9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7e9\_ .label text,#chatgpt-mermaid-\_r_7e9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7e9\_ .node rect,#chatgpt-mermaid-\_r_7e9\_ .node circle,#chatgpt-mermaid-\_r_7e9\_ .node ellipse,#chatgpt-mermaid-\_r_7e9\_ .node polygon,#chatgpt-mermaid-\_r_7e9\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7e9\_ .rough-node .label text,#chatgpt-mermaid-\_r_7e9\_ .node .label text,#chatgpt-mermaid-\_r_7e9\_ .image-shape .label,#chatgpt-mermaid-\_r_7e9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7e9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7e9\_ .rough-node .label,#chatgpt-mermaid-\_r_7e9\_ .node .label,#chatgpt-mermaid-\_r_7e9\_ .image-shape .label,#chatgpt-mermaid-\_r_7e9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7e9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7e9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7e9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7e9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7e9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7e9\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7e9\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7e9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7e9\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7e9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7e9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7e9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7e9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7e9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7e9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7e9\_ .icon-shape,#chatgpt-mermaid-\_r_7e9\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7e9\_ .icon-shape p,#chatgpt-mermaid-\_r_7e9\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7e9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7e9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7e9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7e9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7e9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7e9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7e9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7e9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7e9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7e9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7e9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7e9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7e9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7e9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7e9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7e9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7e9\_ .node rect,#chatgpt-mermaid-\_r_7e9\_ .node circle,#chatgpt-mermaid-\_r_7e9\_ .node ellipse,#chatgpt-mermaid-\_r_7e9\_ .node polygon,#chatgpt-mermaid-\_r_7e9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7e9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7e9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7e9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7e9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7e9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ABSENTRESERVEDCOMMITTEDRELEASINGConditional reservationAuthoritative transactioncommitsVerified transaction abortAuthorized transactionaldeletionDeletion committed

A reservation should not be released merely because a timeout elapsed. The associated transaction may already have committed.

This is another instance of the unknown-outcome problem discussed in Lessons 45 and 49.

### **7.8 Local versus global uniqueness**

Consider a table partitioned by `CustomerId`.

A local unique index on email can ensure that email is unique within each partition.

It cannot necessarily ensure uniqueness across all partitions.

A partition-aligned unique key containing the partition key may be enforceable locally:

```plaintext
(CustomerId, ExternalReference)
```

But a globally unique external reference generally requires a different coordination strategy.

### **7.9 Index consistency contract matrix**

| Contract                   | Primary verification                | Complete results                                        | Atomic uniqueness                 |
| -------------------------- | ----------------------------------- | ------------------------------------------------------- | --------------------------------- |
| Transactional global index | Optional depending on engine        | Under transaction snapshot                              | Possible                          |
| Asynchronous projection    | Recommended for current-state reads | Not guaranteed                                          | No                                |
| Rebuildable projection     | Recommended                         | Only after validated synchronization under stable state | No                                |
| External search index      | Often necessary                     | Depends on ingestion and refresh                        | No                                |
| Local transactional index  | Engine-managed                      | Within query snapshot                                   | Within supported constraint scope |

BankDDS v0.9 deliberately implements a rebuildable projection rather than claiming transactional global indexing.

## **8. Online index creation, repair and lifecycle management**

### **8.1 Index lifecycle**

\#chatgpt-mermaid-\_r_7ee\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7ee\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7ee\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7ee\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7ee\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ee\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7ee\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7ee\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7ee\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7ee\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7ee\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7ee\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ee\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ee\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7ee\_ p{margin:0;}#chatgpt-mermaid-\_r_7ee\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ee\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ee\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ee\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7ee\_ .label text,#chatgpt-mermaid-\_r_7ee\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ee\_ .node rect,#chatgpt-mermaid-\_r_7ee\_ .node circle,#chatgpt-mermaid-\_r_7ee\_ .node ellipse,#chatgpt-mermaid-\_r_7ee\_ .node polygon,#chatgpt-mermaid-\_r_7ee\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7ee\_ .rough-node .label text,#chatgpt-mermaid-\_r_7ee\_ .node .label text,#chatgpt-mermaid-\_r_7ee\_ .image-shape .label,#chatgpt-mermaid-\_r_7ee\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7ee\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7ee\_ .rough-node .label,#chatgpt-mermaid-\_r_7ee\_ .node .label,#chatgpt-mermaid-\_r_7ee\_ .image-shape .label,#chatgpt-mermaid-\_r_7ee\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7ee\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7ee\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ee\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ee\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7ee\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7ee\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7ee\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7ee\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7ee\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7ee\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7ee\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ee\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ee\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7ee\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7ee\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7ee\_ .icon-shape,#chatgpt-mermaid-\_r_7ee\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7ee\_ .icon-shape p,#chatgpt-mermaid-\_r_7ee\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7ee\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7ee\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7ee\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7ee\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7ee\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7ee\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7ee\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7ee\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7ee\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ee\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7ee\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7ee\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7ee\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7ee\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7ee\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7ee\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7ee\_ .node rect,#chatgpt-mermaid-\_r_7ee\_ .node circle,#chatgpt-mermaid-\_r_7ee\_ .node ellipse,#chatgpt-mermaid-\_r_7ee\_ .node polygon,#chatgpt-mermaid-\_r_7ee\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7ee\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7ee\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7ee\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7ee\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7ee\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ABSENTBUILDINGCATCHING UPVALIDATINGPUBLICRETIRINGREMOVEDValidation failed

Production query optimizers should only select indexes whose metadata and lifecycle state permit their use.

An incomplete index must not be silently treated as authoritative.

### **8.2 Snapshot-plus-CDC construction**

A production online index build commonly needs:

1. A consistent source snapshot and corresponding change-log boundary.
2. Backfill of all qualifying records from that snapshot.
3. Replay of subsequent committed changes.
4. Validation at a common synchronization boundary.
5. Atomic publication of the index metadata.

A correct implementation must avoid gaps between the snapshot and the change stream.

### **8.3 Backfill race condition**

```plaintext
Backfill reads A = 100
Concurrent transaction changes A = 200
CDC applies index entry for A = 200
Backfill later inserts old entry A = 100
```

Without version-aware processing, the older backfill operation can reintroduce stale index entries.

Possible solutions include sequence-aware writes, ordered change application, conditional mutations and final reconciliation.

### **8.4 Independent index validation**

A validator should derive expected entries from authoritative primary data rather than using the index itself as its source of truth.

Define:

\\[ Expected=\\{Encode(v,k)\mid Primary(k)=v\\} \\]

\\[ Missing=Expected-Actual \\]

\\[ Extra=Actual-Expected \\]

An index is logically consistent at the validation boundary when:

\\[ Missing=\varnothing \quad\land\quad Extra=\varnothing \\]

For large datasets, validation may use partition-level counts, range hashes, Merkle trees and targeted comparisons.

Hash-based checks should be accompanied by an explicit collision and integrity model.

### **8.5 Index rebuilding**

There are two broad approaches.

| Approach        | Behavior                                                    |
| --------------- | ----------------------------------------------------------- |
| In-place repair | Delete extra entries and insert missing entries             |
| Shadow rebuild  | Build a separate index generation and atomically publish it |

In-place repair is simpler but can expose intermediate incomplete states.

Shadow rebuild requires additional capacity and a metadata publication mechanism, but can support safer online transitions.

BankDDS v0.9 uses in-place repair under a sequential-driver assumption.

### **8.6 Partition migration**

A local index typically moves with its primary partition.

A global index may remain in its independently selected partition.

If global index entries contain logical primary keys, the query can resolve the new primary owner through updated routing metadata.

If they contain physical shard locations, migration may require widespread index updates.

### **8.7 Index tombstones**

Deleting an index entry in an LSM engine creates a tombstone.

The same safety principles from Lesson 52 apply:

- Do not remove a tombstone while an older entry can reappear.
- Preserve versions required by active snapshots.
- Coordinate distributed deletion with replica repair.
- Do not confuse index garbage collection with authoritative record deletion.

### **8.8 Index schema evolution**

Changing an index's encoding, collation, expression or key components should normally create a new index generation.

```plaintext
Index generation 1:
    lower(email)

Index generation 2:
    application_normalized_email
```

The new generation must be built and validated before replacing the old generation.

Mixed encodings under one index identity can cause incorrect equality, ordering and uniqueness behavior.

## **9. Cross-platform distributed indexing comparison**

### **9.1 SQL Server**

SQL Server supports clustered, nonclustered, filtered, unique and columnstore indexes, among other specialized structures.

Partitioned tables can have aligned and nonaligned indexes.

```sql
CREATE UNIQUE INDEX UX_Payment_ExternalReference
ON dbo.Payments(ExternalReference);
```

Whether this index can be aligned with a particular partition scheme depends on the partitioning columns and uniqueness requirements.

A nonaligned index spanning partitions within one SQL Server database should not be confused with a distributed global index maintained across independent database servers.

Diagnostic example:

```sql
SELECT
    OBJECT_NAME(i.object_id) AS TableName,
    i.name AS IndexName,
    s.user_seeks,
    s.user_scans,
    s.user_lookups,
    s.user_updates
FROM sys.indexes AS i
LEFT JOIN sys.dm_db_index_usage_stats AS s
    ON s.object_id = i.object_id
   AND s.index_id = i.index_id
   AND s.database_id = DB_ID()
WHERE i.index_id > 0;
```

Usage counters must be interpreted with their reset behavior and observation period.

### **9.2 PostgreSQL**

PostgreSQL provides B-tree, hash, GiST, SP-GiST, GIN and BRIN index access methods.

Partitioned-table indexes are represented through associated indexes on child partitions.

Unique constraints on partitioned tables generally need to include all partition-key columns, subject to the engine's supported partitioning and constraint rules.

```sql
CREATE INDEX ix_payments_pending
ON payments (account_id, created_at)
WHERE status = 'PENDING';
```

Useful diagnostics:

```sql
SELECT
    relname,
    indexrelname,
    idx_scan,
    idx_tup_read,
    idx_tup_fetch
FROM pg_stat_user_indexes
ORDER BY idx_scan DESC;
```

Index-only scans depend on index coverage and visibility information, not simply the existence of a secondary index.

### **9.3 MySQL InnoDB**

InnoDB organizes primary records through a clustered index.

Secondary index entries contain the primary-key columns needed to locate clustered records.

A wide primary key therefore increases the size of secondary indexes.

```sql
EXPLAIN FORMAT=TREE
SELECT customer_id, status
FROM payments
WHERE external_reference = 'PAY-001';
```

MySQL partitioned-table uniqueness rules generally require partitioning columns to be included in unique keys.

### **9.4 Citus**

Citus extends PostgreSQL with distributed tables and shard-based execution.

Colocated data and indexes can support efficient distributed joins and partition-local constraint enforcement.

Unique constraints on distributed tables generally need to include the distribution column.

Global uniqueness outside that scope requires another architecture or application-level coordination.

### **9.5 Vitess**

Vitess introduces Vindexes to map logical column values to keyspace IDs and routing destinations.

A lookup Vindex can maintain mappings that allow queries using nonprimary distribution attributes to target appropriate shards.

Vindexes are routing structures with semantics that differ from ordinary local MySQL indexes.

Their maintenance and transaction guarantees depend on Vindex type and deployment configuration.

### **9.6 CockroachDB**

CockroachDB represents SQL tables and indexes in its distributed transactional key-value layer.

Secondary indexes can occupy key ranges different from the primary index.

A distributed SQL transaction can coordinate primary and secondary index mutations.

This architecture supports transactional secondary indexing, but index design still affects distributed write amplification, range contention and transaction latency.

### **9.7 TiDB and TiKV**

TiDB maps relational tables and indexes onto TiKV key spaces.

Secondary-index lookups may retrieve row handles followed by primary-record access.

Partitioned-table local and global index capabilities depend on TiDB release and supported index type.

Investigate the deployed version before assuming that every unique or nonunique index can be globally maintained.

### **9.8 Cassandra**

Cassandra supports secondary indexing mechanisms, including Storage-Attached Indexing in supported versions.

These structures integrate with Cassandra's distributed storage architecture.

Their suitability depends on partition distribution, predicate selectivity, query fan-out and workload characteristics.

They should not be treated as equivalent to a transactional relational global unique index.

### **9.9 DynamoDB**

DynamoDB explicitly distinguishes local secondary indexes and global secondary indexes.

| Property         | LSI                                     | GSI                         |
| ---------------- | --------------------------------------- | --------------------------- |
| Partition key    | Same as base table                      | Can differ                  |
| Sort key         | Alternative sort key                    | Independently defined       |
| Read consistency | Strong reads supported where applicable | Eventually consistent reads |
| Lifecycle        | Defined at table creation               | Can be added later          |
| Projection       | Configurable                            | Configurable                |

A DynamoDB GSI is not a general global uniqueness constraint.

Applications requiring uniqueness commonly use conditional writes and transactional coordination around dedicated identity items.

### **9.10 Azure Cosmos DB**

Cosmos DB for NoSQL maintains indexes according to configurable indexing policies.

It supports composite indexes and partition-aware query execution.

A query without an appropriate partition-key predicate may still require cross-partition execution.

Index availability does not imply that the query can be routed to a single logical partition.

Unique-key constraints have logical-partition scope.

### **9.11 MongoDB**

MongoDB sharded collections maintain indexes on shards.

Queries can target specific shards when their predicates provide sufficient shard-key information.

Unique indexes on sharded collections have restrictions related to the shard key and index definition.

A local index on each shard does not automatically provide arbitrary cluster-wide uniqueness.

### **9.12 Elasticsearch and OpenSearch**

These systems use distributed search indexes built around immutable Lucene segments.

They support inverted indexes, full-text search, aggregations and various vector-search capabilities.

A distributed search query commonly follows a query-then-fetch pattern:

```plaintext
Coordinator
    → Query candidate shards
    → Merge top results
    → Fetch selected documents
```

When used alongside a transactional database, the search index is often an asynchronous projection.

It should not be the sole authority for account balances, settlement status or financial uniqueness.

### **9.13 Distributed analytical indexing**

Analytical systems frequently rely on:

- Partition pruning.
- File-level statistics.
- Min/max indexes.
- Zone maps.
- Bloom filters.
- Sorted data layouts.
- Columnar metadata.
- Bitmap and inverted indexes.

The objective is often to avoid reading irrelevant files or row groups rather than locate a single mutable row.

### **9.14 Consolidated architecture matrix**

| Technology         | Representative indexing architecture | Main distributed consideration              |
| ------------------ | ------------------------------------ | ------------------------------------------- |
| SQL Server         | B-tree, partitioned indexes          | Alignment and constraint scope              |
| PostgreSQL         | Multiple access methods              | Child indexes and partition constraints     |
| MySQL              | Clustered and secondary B-trees      | Primary-key width and partition constraints |
| Citus              | PostgreSQL shard-local indexes       | Distribution-column constraints             |
| Vitess             | Vindexes plus MySQL indexes          | Routing and lookup mappings                 |
| CockroachDB        | Transactional distributed KV indexes | Cross-range maintenance                     |
| TiDB               | Distributed relational indexes       | Local/global index capabilities             |
| TiKV               | Ordered transactional KV storage     | Key encoding and region placement           |
| Cassandra          | Storage-integrated indexing          | Distributed filtering and fan-out           |
| DynamoDB           | LSI and GSI                          | Projection consistency                      |
| Cosmos DB          | Policy-driven indexes                | Partition routing and uniqueness scope      |
| MongoDB            | Shard-local indexes                  | Shard-key targeting                         |
| Elasticsearch      | Distributed Lucene indexes           | Refresh and projection lag                  |
| OpenSearch         | Distributed search indexes           | Shard fan-out and search consistency        |
| Analytical engines | Data-skipping structures             | File pruning and scan reduction             |

These are architectural comparisons. Current release-specific capabilities were not live-verified in this lesson.

## **10. Source-code investigation**

### **10.1 Representative investigation entry points**

| Repository  | Source area                             |
| ----------- | --------------------------------------- |
| PostgreSQL  | `src/backend/access/nbtree/`            |
| PostgreSQL  | `src/backend/access/gin/`               |
| PostgreSQL  | `src/backend/access/brin/`              |
| PostgreSQL  | `src/backend/catalog/index.c`           |
| PostgreSQL  | `src/backend/optimizer/path/indxpath.c` |
| MySQL       | `storage/innobase/btr/`                 |
| MySQL       | `storage/innobase/row/`                 |
| MySQL       | `storage/innobase/dict/`                |
| CockroachDB | `pkg/sql/rowenc/`                       |
| CockroachDB | `pkg/sql/row/`                          |
| CockroachDB | `pkg/sql/opt/`                          |
| TiDB        | `pkg/tablecodec/`                       |
| TiDB        | `pkg/table/tables/`                     |
| TiDB        | `pkg/planner/`                          |
| Vitess      | `go/vt/vtgate/vindexes/`                |
| Cassandra   | `src/java/org/apache/cassandra/index/`  |
| Lucene      | `lucene/core/`                          |
| RocksDB     | `table/block_based/`                    |
| Pebble      | `sstable/`                              |

These are representative investigation targets; paths can change between releases.

### **10.2 Investigating secondary-index insertion**

Trace the following responsibilities:

```plaintext
SQL INSERT
    → Row encoding
    → Primary-key encoding
    → Secondary-key encoding
    → Unique-constraint validation
    → Transactional mutation construction
    → Partition routing
    → Replication and commit
```

Important questions include whether index entries are written as separate mutations, whether they share a transaction timestamp and how uniqueness conflicts are resolved.

### **10.3 Investigating index scans**

```plaintext
SQL predicate
    → Index selection
    → Key-range construction
    → Partition pruning
    → Physical index iterator
    → Primary-key extraction
    → Primary-row fetch
    → Residual filtering
```

The optimizer's cost estimate should be compared with actual index entries examined, primary lookups and remote bytes transferred.

### **10.4 Investigating online index creation**

Look for the implementation of:

```plaintext
Schema-change job
    → Index descriptor state
    → Snapshot backfill
    → Concurrent mutation handling
    → Validation
    → Publication
```

The most important correctness boundary is when the optimizer is allowed to begin trusting the index.

### **10.5 Investigation actually performed**

For this lesson, I reopened the actual BankDDS v0.8 archive and inspected the relevant implementations of:

| Module                 | Verified interface                                          |
| ---------------------- | ----------------------------------------------------------- |
| `storage.py`           | LSM writes, reads, scans, persistence and partition adapter |
| `sharding.py`          | PartitionMap, route validation and ownership epochs         |
| `distributed_query.py` | Table materialization, scans and aggregation                |

The original regression suite was also rerun before making changes.

No external database-engine repository was checked out, compiled or audited. The upstream source maps are study guides, not claims of completed source-code verification.

## **11. Build from scratch — BankDDS v0.9**

### **11.1 Actual implementation deliverable**

**BankDDS v0.9 — Persistent Distributed Index Projection**

Download complete BankDDS v0.9 package

Derived from the actual BankDDS v0.8 archive

Complete regression suite

# **123 / 123**

Actual regression duration

# **0.717 s**

Inherited tests passed

# **108**

New index tests passed

# **15**

All 32 inherited files preserved byte-for-byte

Actual LSM, partition-map and query-engine integration

36-file ZIP archive integrity verified

### **11.2 Implementation scope**

| Capability                           | Status          |
| ------------------------------------ | --------------- |
| Persistent secondary-index entries   | Implemented     |
| Local index placement                | Implemented     |
| Global index placement               | Implemented     |
| Deterministic composite encoding     | Implemented     |
| Exact integer equality lookup        | Implemented     |
| Encoded equality-prefix scan         | Implemented     |
| Duplicate indexed values             | Implemented     |
| Insert, update and delete            | Implemented     |
| Primary-record verification          | Implemented     |
| Missing-entry detection              | Implemented     |
| Extra-entry detection                | Implemented     |
| In-place index repair                | Implemented     |
| Restart persistence                  | Implemented     |
| Placement-epoch validation           | Implemented     |
| Logical lookup accounting            | Implemented     |
| Inherited query integration          | Implemented     |
| Arbitrary numeric range indexes      | Not implemented |
| Transactional index maintenance      | Not implemented |
| Global uniqueness enforcement        | Not implemented |
| Online shadow-index publication      | Not implemented |
| Snapshot-consistent index visibility | Not implemented |

### **11.3 Package structure**

```plaintext
bankdds_v09/
├── All 32 inherited v0.8 files
├── indexing.py
├── test_indexing.py
├── README-v09.md
└── regression-v09.txt
```

The inherited modules and regression tests remain unchanged.

### **11.4 Implementation architecture**

### **11.5 Actual composite-key implementation**

```python
def composite(parts):
    if any(
        type(x) not in (str, int)
        for x in parts
    ):
        raise ValueError('component')

    return encode(list(parts)).hex()
```

The implementation reuses the inherited canonical JSON encoder.

Examples:

```python
composite([100, "ACCOUNT-A"])
composite([100, "ACCOUNT-B"])
```

These are distinct keys despite sharing the same indexed value.

The encoding also distinguishes:

```python
composite([1])
composite(["1"])
```

The current index accepts integer primary values because that is the actual storage contract of BankDDS v0.8.

### **11.6 Actual index placement**

```python
def owner(self, key, value):
    return self.mapping.route(
        key
        if self.mode == 'local'
        else composite([value])
    ).shard
```

Local placement:

\\[ Owner\_{index}=Route(PrimaryKey) \\]

Global placement:

\\[ Owner\_{index}=Route(Encode(IndexedValue)) \\]

The global index is independently routed by its secondary value, although it reuses the same inherited shard membership and partition-map algorithm.

It does not implement an independently administered index topology.

### **11.7 Actual index entry representation**

```python
def entry(self, key, value):
    return composite([value, key])
```

The persistent index entry is:

```plaintext
Encoded [value, primary key] → 1
```

The integer `1` is a marker compatible with the inherited LSM value format.

Deletion uses the inherited tombstone mechanism.

```python
def add(self, key, value):
    self.stores[
        self.owner(key, value)
    ].put(
        self.entry(key, value),
        1
    )

def remove(self, key, value):
    self.stores[
        self.owner(key, value)
    ].delete(
        self.entry(key, value)
    )
```

### **11.8 Actual update implementation**

```python
def put(self, key, value):
    self.check()

    route = self.mapping.route(key)

    old = self.primary.get(route)

    self.primary.put(route, value)

    if old is not None and old != value:
        self.remove(key, old)

    if value is not None:
        self.add(key, value)
```

The primary mutation is performed first.

Then the old index entry is removed, if necessary, and the new index entry is inserted.

A failure between these steps can leave inconsistent index entries.

This is intentional in the educational design: it demonstrates a recoverable projection without pretending that separate durable LSM operations form one atomic distributed transaction.

### **11.9 Failure windows**

| Failure point             | Primary state | Index state       |
| ------------------------- | ------------- | ----------------- |
| Before primary write      | Old           | Old               |
| After primary write       | New           | Old               |
| After old index removal   | New           | New entry missing |
| After new index insertion | New           | Expected state    |

An exception does not necessarily mean that no durable mutation occurred.

Reopening the storage and validating the projection is necessary after an uncertain operation.

### **11.10 Actual equality-prefix lookup**

```python
prefix = composite([value])[:-2] + '2c'
```

The canonical JSON representation of a single integer component ends with `]`.

Removing that final encoded byte and adding the hexadecimal representation of a comma creates a prefix corresponding to:

```plaintext
[value,
```

All encoded composite entries for that exact integer value begin with this prefix.

The scan uses:

```python
store.scan(prefix, prefix + 'g')
```

Since hexadecimal keys contain characters from `0–9` and `a–f`, the upper boundary includes keys beginning with the specified prefix.

This is an encoded-prefix interval, not a numeric range index.

### **11.11 Actual local and global lookup routing**

```python
targets = (
    self.mapping.shards
    if self.mode == 'local'
    else (
        self.mapping.route(
            composite([value])
        ).shard,
    )
)
```

For three shards:

| Mode   | Logical index partitions probed |
| ------ | ------------------------------- |
| Local  | 3                               |
| Global | 1                               |

The actual regression tests verify these counts.

However, each inherited LSM scan materializes its active data before applying the range filter. A reduction in logical partition probes does not establish an equivalent reduction in physical I/O.

### **11.12 Actual primary-record verification**

```python
for entry, _ in self.stores[s].scan(
    prefix,
    prefix + 'g'
):
    v, k = json.loads(
        bytes.fromhex(entry)
    )

    self.metrics['candidates'] += 1
    self.metrics['primary_reads'] += 1

    if (
        v == value
        and self.primary.get(
            self.mapping.route(k)
        ) == value
        and self.owner(k, v) == s
    ):
        out.append((k, v))
    else:
        self.metrics['stale'] += 1
```

The candidate must satisfy three conditions:

1. Its decoded value matches the requested value.
2. The current primary record still contains that value.
3. The index entry belongs to the expected index partition.

The result is deduplicated and sorted.

This protects against ordinary stale entries under the sequential-driver assumptions. It does not establish a consistent snapshot under concurrent writes.

### **11.13 Actual independent validation**

Expected index entries are derived from the primary storage:

```python
def expected(self):
    self.check()

    return {
        (
            self.owner(
                r['key'],
                r['value']
            ),
            self.entry(
                r['key'],
                r['value']
            ),
            1
        )
        for rows in
            self.primary.table().parts.values()
        for r in rows
    }
```

Actual entries are read independently from the index stores.

```python
def actual(self):
    self.check()

    return {
        (s, k, v)
        for s, store in self.stores.items()
        for k, v in store.scan()
    }
```

The validator compares both sets:

```python
def validate(self):
    e, a = self.expected(), self.actual()

    return {
        'missing': e - a,
        'extra': a - e
    }
```

The comparison includes the index partition, encoded key and marker value.

It can therefore detect missing entries, obsolete entries, misplaced entries and unexpected marker values.

### **11.14 Actual rebuild implementation**

```python
def rebuild(self):
    d = self.validate()

    for s, k, v in sorted(d['extra']):
        self.stores[s].delete(k)

    for s, k, v in sorted(d['missing']):
        self.stores[s].put(k, v)

    return self.validate()
```

The rebuild is repeatable under stable primary state.

It is not an atomic index-generation replacement.

If interrupted, the caller must reopen affected stores as needed and repeat validation and repair.

### **11.15 Actual placement identity**

The index persists a placement identity containing:

```python
[
    self.mode,
    mapping.epoch,
    mapping.shards,
    mapping.buckets,
    mapping.owners
]
```

An incompatible persisted identity causes initialization to fail.

Runtime checks also reject changed placement metadata.

The index directory must be dedicated to the intended primary dataset. The current identity does not include a persistent unique identifier for that dataset, so caller discipline is required to prevent accidental reuse against a different primary database.

### **11.16 Actual distributed query integration**

```python
def table(self, value):
    return Table(
        self.mapping,
        ('key', 'value'),
        'key',
        [
            {
                'key': k,
                'value': v
            }
            for k, v in self.lookup(value)
        ]
    )
```

This creates an actual inherited v0.7 query table from verified index matches.

The existing query engine can then execute scans and aggregations.

This is an explicit index-access adapter, not automatic optimizer index selection.

### **11.17 Complexity analysis**

| Operation              | Current implementation                              |
| ---------------------- | --------------------------------------------------- |
| Index routing          | Inherited hash-bucket lookup                        |
| Composite encoding     | Linear in encoded key length                        |
| Insert                 | Primary write plus index write                      |
| Indexed-value update   | Primary write, tombstone, new index write           |
| Global equality lookup | One index-store scan plus candidate verification    |
| Local equality lookup  | All index-store scans plus candidate verification   |
| Validation             | Full primary and index scans with materialized sets |
| Rebuild                | Validation plus mutations for differences           |
| Query integration      | Materialized result table                           |

The underlying LSM implementation limits scalability because scans merge complete active datasets in memory.

### **11.18 Actual implementation measurements**

Local index lookup

# **3**

Logical index partition probes

Global index lookup

# **1**

Logical index partition probe

01234LocalGlobal

These counts were asserted by the executed regression tests.

They represent a 66.7% reduction in logical index partition probes for this three-shard test case.

They are not measurements of network latency, disk throughput or production query speed.

### **11.19 Downloadable implementation files**

| File               | Purpose                                   |
| ------------------ | ----------------------------------------- |
| bankdds_v09.zip    | Complete package                          |
| indexing.py        | Persistent secondary-index implementation |
| test_indexing.py   | 15 new executable regression tests        |
| README-v09.md      | Implementation contracts and limitations  |
| regression-v09.txt | Complete regression execution evidence    |

Execution instructions:

```bash
unzip bankdds_v09.zip -d bankdds_v09
cd bankdds_v09

python3 -m unittest -v
```

Python 3.10 or later on a compatible POSIX system is required. No third-party Python dependencies are needed.

## **12. Index performance engineering and observability**

### **12.1 Essential index metrics**

| Metric                   | Diagnostic purpose              |
| ------------------------ | ------------------------------- |
| Index lookup rate        | Index workload                  |
| Index partition probes   | Query fan-out                   |
| Index entries examined   | Search amplification            |
| Primary lookup count     | Back-lookup overhead            |
| Primary lookup bytes     | Data-transfer cost              |
| Index cache hit rate     | Cache effectiveness             |
| Index update latency     | Maintenance cost                |
| Index write bytes        | Storage amplification           |
| Projection lag           | Freshness                       |
| Missing index entries    | Completeness failures           |
| Extra index entries      | Stale or incorrect entries      |
| Unique-key conflicts     | Contention                      |
| Backfill remaining bytes | Build progress                  |
| Index compaction debt    | Background maintenance pressure |
| Index repair duration    | Recoverability                  |

### **12.2 Illustrative operational dashboard**

### **Distributed index health**

Synthetic telemetry

Index lookup p99

# **18.4 ms**

Projection lag

# **4.2 s**

Stale candidate rate

# **0.8%**

Missing entries detected

# **126**

**Projection lag**

0 s2 s4 s6 s09:0009:1009:2009:3009:4009:50

Increasing lag and detected missing entries indicate that the projection cannot be assumed complete.

### **12.3 Prometheus metric design**

Proposed production metrics:

```plaintext
dds_index_lookups_total
dds_index_partition_probes_total
dds_index_candidates_total
dds_index_primary_reads_total
dds_index_stale_candidates_total
dds_index_missing_entries
dds_index_extra_entries
dds_index_projection_lag_seconds
dds_index_backfill_remaining_bytes
dds_index_unique_conflicts_total
dds_index_lookup_duration_seconds
```

BankDDS v0.9 implements only local counters for partition probes, candidates, primary reads and rejected stale candidates.

### **12.4 Average lookup fan-out**

```promql
sum(rate(dds_index_partition_probes_total[5m]))
/
sum(rate(dds_index_lookups_total[5m]))
```

A rising fan-out can indicate lost partition pruning, skew, changed query patterns or fallback execution.

### **12.5 Stale candidate ratio**

```promql
sum(rate(dds_index_stale_candidates_total[5m]))
/
sum(rate(dds_index_candidates_total[5m]))
```

A zero stale-candidate ratio does not prove index completeness.

Missing entries generate no candidates and may remain invisible to this metric.

### **12.6 Backfill completion estimate**

```promql
dds_index_backfill_remaining_bytes
/
rate(dds_index_backfill_processed_bytes_total[15m])
```

This is meaningful only when processing throughput is positive and the remaining-work definition accounts for concurrent changes.

### **12.7 C# batched primary lookup example**

```csharp
public sealed record IndexHit(
    string PrimaryKey,
    long IndexedValue);

public sealed record PrimaryRow(
    string PrimaryKey,
    long Value);

public interface IPartitionRouter
{
    string Resolve(string primaryKey);
}

public interface IPrimaryReader
{
    Task<IReadOnlyList<PrimaryRow>> MultiGetAsync(
        string shard,
        IReadOnlyList<string> keys,
        CancellationToken cancellationToken);
}
```

A bounded batch lookup:

```csharp
public static async Task<IReadOnlyList<PrimaryRow>>
    VerifyCandidatesAsync(
        IEnumerable<IndexHit> hits,
        long expectedValue,
        IPartitionRouter router,
        IPrimaryReader reader,
        CancellationToken cancellationToken)
{
    var results = new List<PrimaryRow>();

    foreach (var group in hits
        .Select(x => x.PrimaryKey)
        .Distinct()
        .GroupBy(router.Resolve))
    {
        foreach (var batch in group.Chunk(128))
        {
            var requested = batch.ToHashSet();

            var rows = await reader.MultiGetAsync(
                group.Key,
                batch,
                cancellationToken);

            results.AddRange(
                rows.Where(row =>
                    requested.Contains(row.PrimaryKey)
                    && row.Value == expectedValue));
        }
    }

    return results;
}
```

This example demonstrates partition grouping, bounded batch size and primary verification.

It does not implement snapshot consistency, stale-route retry, bounded total memory, distributed uniqueness or missing-entry detection.

The C# example was not compiled or executed.

### **12.8 Performance optimization priorities**

| Symptom                        | Engineering response                  |
| ------------------------------ | ------------------------------------- |
| Excessive index fan-out        | Improve routing or index partitioning |
| Excessive primary lookups      | Evaluate covering indexes             |
| Many small RPCs                | Batch by current owner                |
| High index write amplification | Remove redundant indexes              |
| Hot secondary value            | Evaluate bucketed indexing            |
| Poor range locality            | Consider range partitioning           |
| Stale index candidates         | Investigate projection maintenance    |
| Missing entries                | Validate and rebuild                  |
| Slow index backfill            | Budget I/O and catch-up capacity      |
| Large index keys               | Review encoding and compression       |

## **13. Practical implementation laboratories**

### **13.1 Laboratory A — Initialize persistent global index**

```python
from pathlib import Path
from sharding import PartitionMap
from storage import PartitionStorage
from indexing import Index

root = Path("./index-lab")

mapping = PartitionMap(
    ["A", "B", "C"],
    buckets=64
)

primary = PartitionStorage(
    root / "primary",
    mapping
)

index = Index(
    root / "global-index",
    primary,
    mode="global"
)
```

Use a fresh laboratory directory and only one active sequential writer.

### **13.2 Laboratory B — Insert and equality lookup**

```python
index.put("ACCOUNT-A", 10000)
index.put("ACCOUNT-B", 20000)
index.put("ACCOUNT-C", 10000)

assert index.lookup(10000) == [
    ("ACCOUNT-A", 10000),
    ("ACCOUNT-C", 10000)
]
```

The index supports multiple primary records sharing one indexed value.

### **13.3 Laboratory C — Update indexed value**

```python
index.put("ACCOUNT-A", 30000)

assert index.lookup(10000) == [
    ("ACCOUNT-C", 10000)
]

assert index.lookup(30000) == [
    ("ACCOUNT-A", 30000)
]
```

The old index entry is removed and a new one is created.

### **13.4 Laboratory D — Delete**

```python
index.delete("ACCOUNT-C")

assert index.lookup(10000) == []
```

Both primary storage and the corresponding index projection receive deletion mutations.

### **13.5 Laboratory E — Detect stale entries**

Bypass index maintenance deliberately:

```python
index.put("ACCOUNT-X", 5000)

primary.put(
    mapping.route("ACCOUNT-X"),
    6000
)

assert index.lookup(5000) == []
```

Primary verification rejects the obsolete candidate.

But:

```python
assert index.lookup(6000) == []
```

The new value is not discoverable because its index entry is missing.

This laboratory demonstrates the difference between soundness and completeness.

### **13.6 Laboratory F — Independent reconciliation**

```python
differences = index.validate()

print("Missing:", differences["missing"])
print("Extra:", differences["extra"])
```

For the preceding experiment, the validator should detect the missing 6000 entry and the extra 5000 entry.

### **13.7 Laboratory G — Rebuild**

```python
result = index.rebuild()

assert result == {
    "missing": set(),
    "extra": set()
}

assert index.lookup(6000) == [
    ("ACCOUNT-X", 6000)
]
```

The projection is repaired using authoritative primary data.

### **13.8 Laboratory H — Local versus global placement**

```python
local = Index(
    root / "local-index",
    primary,
    mode="local"
)

local.rebuild()

index.metrics.clear()
local.metrics.clear()

assert index.lookup(6000) == local.lookup(6000)

print(index.metrics)
print(local.metrics)
```

Expected logical partition counts:

```plaintext
Global index: 1
Local index:  3
```

The two projections must be maintained or rebuilt independently. Updating one index adapter does not automatically update the other.

### **13.9 Laboratory I — Composite-key boundaries**

```python
from indexing import composite

assert composite(
    ["A,B", "C"]
) != composite(
    ["A", "B,C"]
)

assert composite([1]) != composite(["1"])
```

This verifies unambiguous component encoding.

### **13.10 Laboratory J — Exact equality-prefix isolation**

```python
index.put("KEY-1", 1)
index.put("KEY-10", 10)
index.put("KEY-100", 100)

assert index.lookup(1) == [
    ("KEY-1", 1)
]
```

The encoded component boundary prevents value 1 from matching value 10 or 100.

### **13.11 Laboratory K — Restart persistence**

After the original instances are no longer used:

```python
primary = PartitionStorage(
    root / "primary",
    mapping
)

index = Index(
    root / "global-index",
    primary
)

assert index.lookup(6000) == [
    ("ACCOUNT-X", 6000)
]
```

This demonstrates persistence across reopening, not actual sudden-power-loss recovery.

### **13.12 Laboratory L — Query integration**

```python
from distributed_query import Engine, Scan

table = index.table(6000)

engine = Engine(mapping)

result = engine.aggregate(
    Scan(
        table,
        ("key", "value")
    ),
    group="key",
    amount="value"
)

assert result == {
    "ACCOUNT-X": 6000
}
```

The actual inherited distributed query engine processes the materialized index results.

### **13.13 Actual regression results**

# **123 tests passed**

108 inherited + 15 new

test_insert

Persistent secondary-index insertion

PASS

test_update

Removal of obsolete indexed value

PASS

test_delete

Primary and index deletion

PASS

test_duplicate

Multiple records with identical indexed values

PASS

test_encoding

Composite boundaries, types and special characters

PASS

test_local

Local index routing and three partition probes

PASS

test_global

Global routing and one partition probe

PASS

test_restart

Index persistence across reopening

PASS

test_stale

Primary verification rejects stale entry

PASS

test_missing

Independent detection of missing entry

PASS

test_rebuild

Repair of missing and extra entries

PASS

test_epoch

Obsolete placement epoch rejection

PASS

test_query

Inherited query aggregation integration

PASS

test_backfill

Index construction from existing primary data

PASS

test_prefix

Exact equality-prefix isolation

PASS

Original baseline execution:

```plaintext
----------------------------------------------------------------------
Ran 108 tests in 0.619s

OK
```

Extended regression execution:

```plaintext
----------------------------------------------------------------------
Ran 123 tests in 0.717s

OK
```

### **13.14 Extended laboratory roadmap**

| Lab   | Experiment                                          | Status   |
| ----- | --------------------------------------------------- | -------- |
| 01–15 | New index regression cases                          | Executed |
| 16    | Concurrent unique-key reservation                   | Proposed |
| 17    | Failure injection between primary and index writes  | Proposed |
| 18    | Actual process termination during index maintenance | Proposed |
| 19    | Interrupted rebuild recovery                        | Proposed |
| 20    | Numeric order-preserving encoding                   | Proposed |
| 21    | Independently partitioned index topology            | Proposed |
| 22    | Batched remote primary lookups                      | Proposed |
| 23    | Shadow index generation and publication             | Proposed |
| 24    | Snapshot-plus-CDC index backfill                    | Proposed |
| 25    | Transactional global uniqueness                     | Proposed |
| 26    | Partition migration with index reconciliation       | Proposed |
| 27    | SQL Server covering-index benchmark                 | Proposed |
| 28    | PostgreSQL index-only scan investigation            | Proposed |
| 29    | MySQL secondary-index lookup benchmark              | Proposed |
| 30    | CockroachDB distributed index transaction           | Proposed |
| 31    | DynamoDB GSI consistency experiment                 | Proposed |
| 32    | Elasticsearch projection reconciliation             | Proposed |

## **14. Enterprise banking distributed indexing architecture**

### **14.1 Banking index requirements**

| Domain                    | Index key                   | Required contract                |
| ------------------------- | --------------------------- | -------------------------------- |
| Customer identity         | External customer reference | Authoritative uniqueness         |
| Account lookup            | Account number              | Exact and complete               |
| Payment deduplication     | Idempotency key             | Transactional uniqueness         |
| Payment investigation     | External payment reference  | Complete authoritative lookup    |
| Pending payment dashboard | Status and date             | Explicit freshness SLA           |
| Fraud investigation       | Device or customer features | Bounded or eventual freshness    |
| Regulatory reporting      | Journal date and currency   | Consistent reporting snapshot    |
| Audit search              | Event attributes and text   | Governed projection completeness |

Not every banking index needs synchronous transactional maintenance. But every index needs a contract appropriate to its business purpose.

### **14.2 Reference banking architecture**

The authoritative transactional indexes and asynchronous search projections have deliberately different guarantees.

### **14.3 Payment idempotency case study**

A payment service receives:

```plaintext
IdempotencyKey: PAYMENT-2026-001
SourceAccount: A
DestinationAccount: B
AmountMinor: 10000
Currency: SGD
```

The client times out and retries.

If the service checks an asynchronous secondary index and sees no matching payment, it may incorrectly create a duplicate transaction.

The correct idempotency decision must use an authoritative transactional identity record or equivalent atomic uniqueness mechanism.

An index projection can help locate payments for investigation, but absence from that projection is not proof that a payment never occurred.

### **14.4 Settlement completeness case study**

Suppose authoritative payment records contain:

```plaintext
P1: SGD 100
P2: SGD 200
P3: SGD 300
```

An incomplete status index returns only P1 and P3.

Authoritative settlement amount

# **SGD 600**

Incomplete index result

# **SGD 400**

The SGD 200 discrepancy cannot be detected merely by verifying that P1 and P3 are valid primary records.

Independent completeness verification is necessary.

### **14.5 Banking index capacity planning**

Consider an illustrative payment platform:

| Parameter                  | Value     |
| -------------------------- | --------- |
| Payment rate               | 10,000/s  |
| Primary record size        | 600 bytes |
| Secondary indexes          | 5         |
| Average index-entry size   | 80 bytes  |
| Replication factor         | 3         |
| Engine write amplification | 6×        |

Primary logical ingestion:

\\[ 10000\times600=6MB/s \\]

Secondary-index ingestion:

\\[ 10000\times5\times80=4MB/s \\]

Combined logical ingestion:

\\[ 6+4=10MB/s \\]

With the modeled replication and amplification:

\\[ 10\times3\times6=180MB/s \\]

0 MB/s50 MB/s100 MB/s150 MB/s200 MB/sPrimary onlySecondary indexesCombined

Under these assumptions, secondary indexes account for 40% of total modeled storage write traffic.

Actual results depend on update patterns, compression, index layout and replication implementation.

### **14.6 Sensitive index attributes**

Secondary indexes may contain sensitive data even when the primary record is encrypted or access-controlled.

Examples include email addresses, account identifiers, identity-document references and customer classification.

Index governance must include encryption, access controls, retention, audit logging and backup protection.

Hashing sensitive attributes for equality lookup can reduce direct exposure, but ordinary deterministic hashes can remain vulnerable to dictionary attacks. Keyed tokenization or HMAC-based lookup designs require their own key-management and rotation strategy.

## **15. Production readiness and engineering decisions**

### **15.1 Index selection decision matrix**

| Requirement                               | Candidate architecture                               |
| ----------------------------------------- | ---------------------------------------------------- |
| Primary-key lookup                        | Primary index and partition routing                  |
| Partition-local alternate lookup          | Local secondary index                                |
| Highly selective cross-partition equality | Global secondary index                               |
| Global uniqueness                         | Transactional unique index or authoritative registry |
| Ordered cross-partition ranges            | Range-partitioned index                              |
| High-volume low-cardinality filtering     | Bitmap, partial or bucketed index                    |
| Avoid remote primary fetch                | Covering index                                       |
| Full-text investigation                   | Inverted search index                                |
| Semantic similarity                       | Vector index                                         |
| Analytical scan reduction                 | Zone maps and file statistics                        |
| Rebuildable operational view              | Asynchronous index projection                        |
| Authoritative financial totals            | Consistent transactional query                       |

### **15.2 Runbook — missing index entries**

\#chatgpt-mermaid-\_r_7qm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7qm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7qm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7qm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7qm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7qm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7qm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7qm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7qm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7qm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7qm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7qm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7qm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7qm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7qm\_ p{margin:0;}#chatgpt-mermaid-\_r_7qm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7qm\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7qm\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7qm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7qm\_ .label text,#chatgpt-mermaid-\_r_7qm\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7qm\_ .node rect,#chatgpt-mermaid-\_r_7qm\_ .node circle,#chatgpt-mermaid-\_r_7qm\_ .node ellipse,#chatgpt-mermaid-\_r_7qm\_ .node polygon,#chatgpt-mermaid-\_r_7qm\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7qm\_ .rough-node .label text,#chatgpt-mermaid-\_r_7qm\_ .node .label text,#chatgpt-mermaid-\_r_7qm\_ .image-shape .label,#chatgpt-mermaid-\_r_7qm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7qm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7qm\_ .rough-node .label,#chatgpt-mermaid-\_r_7qm\_ .node .label,#chatgpt-mermaid-\_r_7qm\_ .image-shape .label,#chatgpt-mermaid-\_r_7qm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7qm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7qm\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7qm\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7qm\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7qm\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7qm\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7qm\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7qm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7qm\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_7qm\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7qm\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7qm\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7qm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7qm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7qm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7qm\_ .icon-shape,#chatgpt-mermaid-\_r_7qm\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_7qm\_ .icon-shape p,#chatgpt-mermaid-\_r_7qm\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_7qm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7qm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_7qm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7qm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7qm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7qm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7qm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7qm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7qm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7qm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7qm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7qm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7qm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7qm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7qm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7qm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7qm\_ .node rect,#chatgpt-mermaid-\_r_7qm\_ .node circle,#chatgpt-mermaid-\_r_7qm\_ .node ellipse,#chatgpt-mermaid-\_r_7qm\_ .node polygon,#chatgpt-mermaid-\_r_7qm\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7qm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7qm\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7qm\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7qm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7qm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Missing entries detectedIdentify affected index andboundaryPrevent authoritative relianceon incomplete indexInspect primary andchange-log evidenceDetermine maintenance oringestion failureRepair or rebuild projectionValidate against primary dataComplete and consistentRestore eligible query routingNoYes

A successful rebuild should not be inferred from a declining error count alone.

### **15.3 Runbook — stale index candidates**

| Step | Action                                     |
| ---- | ------------------------------------------ |
| 1    | Identify affected index partitions         |
| 2    | Inspect primary verification failures      |
| 3    | Check change-log lag and consumer failures |
| 4    | Inspect interrupted index updates          |
| 5    | Validate missing and extra entries         |
| 6    | Repair affected projection                 |
| 7    | Verify freshness and completeness          |
| 8    | Reconcile impacted financial workflows     |

### **15.4 Runbook — global uniqueness violation**

Treat an authoritative uniqueness violation as a data-integrity incident.

Prevent further conflicting writes, preserve transaction and identity evidence, determine which records committed and reconcile dependent business operations.

Do not automatically delete one conflicting customer or payment merely because it was created later. Resolution must follow the authoritative business and accounting rules.

### **15.5 Runbook — index backfill saturation**

Investigate foreground latency, replication lag, WAL growth, compaction debt, available capacity and backfill progress.

Throttle or suspend the backfill when it threatens production SLOs.

Resume from a validated checkpoint rather than restarting unnecessarily.

### **15.6 Architecture decision records**

The following proposed ADRs continue the Lesson 52 decision register.

| ADR         | Decision                                                    |
| ----------- | ----------------------------------------------------------- |
| ADR-DDS-061 | Distinguish index soundness from completeness               |
| ADR-DDS-062 | Support local and global projection placement               |
| ADR-DDS-063 | Use deterministic composite-key encoding                    |
| ADR-DDS-064 | Retain logical primary-key locators                         |
| ADR-DDS-065 | Treat primary storage as authoritative                      |
| ADR-DDS-066 | Verify secondary-index candidates against primary data      |
| ADR-DDS-067 | Independently reconcile expected and actual index entries   |
| ADR-DDS-068 | Bind index storage to placement identity                    |
| ADR-DDS-069 | Separate rebuildable projections from transactional indexes |
| ADR-DDS-070 | Require authoritative uniqueness for financial identity     |

#### **ADR-DDS-069 — Rebuildable secondary-index projection**

**Context:** BankDDS v0.8 provides individually durable LSM mutations but does not provide atomic transactions spanning primary and index stores.

**Decision:** Implement a persistent secondary-index projection that can be independently validated and repaired.

**Alternatives:** Extend the storage engine with atomic multi-key transactions; integrate the inherited transaction coordinator; implement a durable change-log-driven projection.

**Consequences:** The educational implementation demonstrates distributed index placement, lookup routing and reconciliation using actual persistent storage.

**Limitation:** Interrupted maintenance may leave missing or extra entries. The projection must not be treated as an authoritative transactional index.

#### **ADR-DDS-070 — Authoritative financial uniqueness**

**Context:** Duplicate payment identities or external account references can create serious financial and operational inconsistencies.

**Decision:** Require a transactional unique constraint or an equivalent authoritative identity-claim protocol.

**Consequences:** Asynchronous search projections cannot determine whether an identity is safe to reuse.

**Implementation status:** Architecture decision only. BankDDS v0.9 does not implement global uniqueness enforcement.

### **15.7 Risk register**

| Risk ID     | Risk                                        | Severity | Required control                         |
| ----------- | ------------------------------------------- | -------- | ---------------------------------------- |
| DDS-R053-01 | Missing index entry                         | Critical | Independent completeness validation      |
| DDS-R053-02 | Stale index result                          | High     | Primary verification                     |
| DDS-R053-03 | Duplicate financial identity                | Critical | Atomic uniqueness                        |
| DDS-R053-04 | Partial primary/index update                | Critical | Transactional or recoverable maintenance |
| DDS-R053-05 | Obsolete index placement                    | Critical | Epoch validation and fencing             |
| DDS-R053-06 | Composite-key collision                     | Critical | Canonical typed encoding                 |
| DDS-R053-07 | Incorrect range ordering                    | High     | Order-preserving encoding                |
| DDS-R053-08 | Index hotspot                               | High     | Placement and bucket design              |
| DDS-R053-09 | Excessive remote lookups                    | High     | Covering indexes and batching            |
| DDS-R053-10 | Backfill misses concurrent update           | Critical | Snapshot and CDC coordination            |
| DDS-R053-11 | Premature index publication                 | Critical | Validated lifecycle state                |
| DDS-R053-12 | Sensitive data exposed through index        | Critical | Index-specific security controls         |
| DDS-R053-13 | Projection used for settlement totals       | Critical | Authoritative consistent queries         |
| DDS-R053-14 | Index rebuild exhausts resources            | High     | Capacity admission                       |
| DDS-R053-15 | Wrong primary dataset associated with index | Critical | Persistent dataset identity              |

### **15.8 Technical debt register**

Continuing the Lesson 52 technical debt numbering:

| ID        | Outstanding capability                          | Priority |
| --------- | ----------------------------------------------- | -------- |
| DDS-TD154 | Persistent primary-dataset identity binding     | Critical |
| DDS-TD155 | Atomic primary and index mutation               | Critical |
| DDS-TD156 | Durable index maintenance journal               | Critical |
| DDS-TD157 | Automatic recovery of interrupted index updates | Critical |
| DDS-TD158 | Transactional global uniqueness                 | Critical |
| DDS-TD159 | Historical index snapshot visibility            | Critical |
| DDS-TD160 | Order-preserving numeric encoding               | High     |
| DDS-TD161 | General composite-index schema                  | High     |
| DDS-TD162 | Collation and normalization contracts           | Critical |
| DDS-TD163 | Efficient storage-native prefix iterators       | High     |
| DDS-TD164 | Numeric range lookup                            | High     |
| DDS-TD165 | Independently managed index partition map       | High     |
| DDS-TD166 | Batched remote primary lookup                   | High     |
| DDS-TD167 | Covering index projections                      | Medium   |
| DDS-TD168 | Automatic optimizer index selection             | High     |
| DDS-TD169 | Index statistics and cardinality estimates      | High     |
| DDS-TD170 | Index intersection and union operators          | Medium   |
| DDS-TD171 | Online shadow-index rebuild                     | Critical |
| DDS-TD172 | Snapshot-plus-CDC backfill                      | Critical |
| DDS-TD173 | Atomic index metadata publication               | Critical |
| DDS-TD174 | Index generation and schema evolution           | High     |
| DDS-TD175 | Crash-safe index migration                      | Critical |
| DDS-TD176 | Snapshot-aware index garbage collection         | High     |
| DDS-TD177 | Concurrent maintenance and repair isolation     | Critical |
| DDS-TD178 | Malformed index-entry handling                  | High     |
| DDS-TD179 | Index lifecycle and health state                | Critical |
| DDS-TD180 | Fault injection across maintenance boundaries   | Critical |
| DDS-TD181 | Index-specific security and access control      | Critical |
| DDS-TD182 | Production index telemetry                      | High     |
| DDS-TD183 | Native distributed index benchmarks             | High     |

These additions do not resolve inherited technical debt from BankDDS v0.1–v0.8.

### **15.9 Production readiness checklist**

### **Distributed index production readiness**

0/20

Define index soundness and completeness contracts

Enforce authoritative global uniqueness

Bind index to persistent primary dataset identity

Validate composite encoding and collation

Enforce atomic or recoverable index maintenance

Test interrupted primary/index mutations

Implement snapshot-consistent index reads

Validate missing and extra index entries

Implement safe online index backfill

Validate index before publication

Protect index placement with fencing

Test partition migration

Implement bounded-memory index scans

Batch remote primary lookups

Monitor index fan-out and amplification

Monitor projection lag and completeness

Budget index backfill and compaction capacity

Protect sensitive indexed attributes

Validate index backup and recovery

Reconcile authoritative financial results

Copy checklist

## **16. References, summary and next milestone**

### **16.1 Foundational research**

| Research                                                            | Contribution                              |
| ------------------------------------------------------------------- | ----------------------------------------- |
| Organization and Maintenance of Large Ordered Indexes, 1972         | Foundational B-tree architecture          |
| Space/Time Trade-offs in Hash Coding with Allowable Errors, 1970    | Bloom filters                             |
| The Log-Structured Merge-Tree, 1996                                 | LSM storage architecture                  |
| Bigtable, 2006                                                      | Distributed sorted storage                |
| Dynamo, 2007                                                        | Distributed partitioning and availability |
| Spanner, 2012                                                       | Globally distributed transactions         |
| The Case for Learned Index Structures, 2018                         | Model-assisted indexing                   |
| Efficient and Robust Approximate Nearest Neighbor Search Using HNSW | Graph-based vector indexing               |
| Roaring Bitmaps: Implementation of an Optimized Software Library    | Compressed bitmap indexing                |

### **16.2 Official documentation and repositories**

| Technology    | Reference                                                                                                                                              |
| ------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------ |
| SQL Server    | [Index architecture and design guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide?utm_source=chatgpt.com) |
| PostgreSQL    | [Indexes](https://www.postgresql.org/docs/current/indexes.html?utm_source=chatgpt.com)                                                                 |
| PostgreSQL    | [Source repository](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                                                       |
| MySQL         | [InnoDB index types](https://dev.mysql.com/doc/refman/8.4/en/innodb-index-types.html?utm_source=chatgpt.com)                                           |
| Citus         | [Documentation](https://docs.citusdata.com/?utm_source=chatgpt.com)                                                                                    |
| Vitess        | [Documentation](https://vitess.io/docs/?utm_source=chatgpt.com)                                                                                        |
| CockroachDB   | [Indexes](https://www.cockroachlabs.com/docs/stable/indexes?utm_source=chatgpt.com)                                                                    |
| TiDB          | [Documentation](https://docs.pingcap.com/?utm_source=chatgpt.com)                                                                                      |
| TiKV          | [Source repository](https://github.com/tikv/tikv?utm_source=chatgpt.com)                                                                               |
| Cassandra     | [Documentation](https://cassandra.apache.org/doc/latest/?utm_source=chatgpt.com)                                                                       |
| DynamoDB      | [Secondary indexes](https://docs.aws.amazon.com/amazondynamodb/latest/developerguide/SecondaryIndexes.html?utm_source=chatgpt.com)                     |
| Cosmos DB     | [Indexing policies](https://learn.microsoft.com/en-us/azure/cosmos-db/index-policy?utm_source=chatgpt.com)                                             |
| MongoDB       | [Indexes](https://www.mongodb.com/docs/manual/indexes/?utm_source=chatgpt.com)                                                                         |
| Elasticsearch | [Documentation](https://www.elastic.co/docs/?utm_source=chatgpt.com)                                                                                   |
| OpenSearch    | [Documentation](https://docs.opensearch.org/?utm_source=chatgpt.com)                                                                                   |
| Lucene        | [Source repository](https://github.com/apache/lucene?utm_source=chatgpt.com)                                                                           |
| RocksDB       | [Source repository](https://github.com/facebook/rocksdb?utm_source=chatgpt.com)                                                                        |

These are reference entry points. Their current contents and version-specific behavior were not live-verified during this lesson.

### **16.3 Actual implementation verification**

| Verification                            | Result        |
| --------------------------------------- | ------------- |
| Actual BankDDS v0.8 archive accessed    | Successful    |
| Relevant inherited interfaces inspected | Yes           |
| Original regression suite               | 108 passed    |
| Original regression duration            | 0.619 seconds |
| Inherited files preserved               | 32 of 32      |
| New implementation                      | `indexing.py` |
| New tests                               | 15 passed     |
| Complete regression suite               | 123 passed    |
| Complete regression duration            | 0.717 seconds |
| Local/global lookup accounting          | Passed        |
| Persistent restart test                 | Passed        |
| Missing/stale index detection           | Passed        |
| Index rebuild                           | Passed        |
| Inherited query integration             | Passed        |
| Final archive                           | 36 files      |
| ZIP integrity                           | Verified      |

### **16.4 Implementation limitations and decisions**

The principal implementation decision was to build a persistent, nonunique secondary-index projection over the actual BankDDS v0.8 integer-valued storage engine without modifying inherited modules.

The following limitations are important:

- **Atomicity:** Primary and secondary-index writes are separate durable operations. Partial updates remain possible.
- **Completeness:** Primary verification rejects stale candidates but cannot discover missing matches.
- **Recovery:** Validation and in-place repair are available. Automatic recovery and atomic index publication are not implemented.
- **Uniqueness:** Global unique constraints are not implemented.
- **Concurrency:** The engine assumes a single sequential driver. Concurrent writers and snapshot-consistent queries are unsupported.
- **Encoding:** Composite JSON-hex encoding supports exact equality-prefix matching, not numeric ordering or arbitrary relational index schemas.
- **Placement:** Global indexes reuse the inherited partition map rather than maintaining a separate distributed topology.
- **Identity:** The caller must bind each index directory to the correct primary dataset. Persistent dataset identity is not enforced.
- **Performance:** Inherited LSM scans materialize complete active datasets. Logical partition-probe reductions do not establish physical I/O improvements.
- **Query integration:** The adapter materializes index matches into inherited query tables. Automatic cost-based index selection is not implemented.
- **Testing:** No actual process-kill tests, concurrent maintenance tests, native database benchmarks, networked cluster tests or cloud deployments were executed. The C# example was not compiled.

All 123 tests passed. This establishes the tested educational behavior, not production readiness or distributed transactional correctness.

### **16.5 Essential engineering principles**

| Principle                                       | Engineering implication                         |
| ----------------------------------------------- | ----------------------------------------------- |
| Partitioning and indexing are separate          | Design routing for actual access patterns       |
| Local indexes preserve locality                 | They may still require cluster-wide fan-out     |
| Global indexes reduce targeted lookup cost      | They introduce distributed maintenance          |
| Logical primary keys survive movement           | Resolve ownership through authoritative routing |
| Covering indexes avoid back lookups             | Balance storage and maintenance overhead        |
| Composite encoding determines ordering          | Preserve type and comparison semantics          |
| Primary verification improves soundness         | It does not guarantee completeness              |
| Global uniqueness requires coordination         | Never rely on check-then-insert                 |
| Online index builds need a consistent boundary  | Coordinate snapshot, CDC and publication        |
| Reconciliation must be independent              | Derive expected entries from primary data       |
| Index projections are not authoritative ledgers | Preserve financial transaction semantics        |

### **16.6 BankDDS implementation evolution**

03570105140v0.1v0.2v0.3v0.4v0.5v0.6v0.7v0.8v0.9

| Version | Implemented capability                      |
| ------- | ------------------------------------------- |
| v0.1    | Deterministic distributed communication     |
| v0.2    | Consistency models and history checking     |
| v0.3    | Educational Raft consensus                  |
| v0.4    | Committed-state replication                 |
| v0.5    | Persistent transaction coordination         |
| v0.6    | Partition placement and controlled movement |
| v0.7    | Distributed query planning and execution    |
| v0.8    | Persistent LSM storage                      |
| v0.9    | Persistent secondary-index projections      |
| v0.10   | Event sourcing and CQRS — next              |

### **16.7 Master curriculum progress**

# **50.96%**

53 covered · 51 remaining

Phase 01 — Database Performance Engineering

20/20

Phase 02 — Advanced Database Internals Engineering

12/12

Phase 03 — Database Reliability Engineering

12/12

Phase 04 — Distributed Data Systems & Architecture

9/14

Phase 05 — Application & System Performance Engineering

0/16

Phase 06 — Cloud Data Platform Engineering

0/10

Phase 07 — Financial & Banking Data Engineering

0/12

Phase 08 — Advanced Performance Engineering Masterclass

0/8

Curriculum coverage, not independently assessed mastery.

### **16.8 Phase 04 roadmap**

| Lesson | Topic                                | BankDDS | Status   |
| ------ | ------------------------------------ | ------- | -------- |
| 45     | Distributed Systems Fundamentals     | v0.1    | Complete |
| 46     | Distributed Consistency Models       | v0.2    | Complete |
| 47     | Consensus Algorithms                 | v0.3    | Complete |
| 48     | Distributed Replication Architecture | v0.4    | Complete |
| 49     | Distributed Transactions             | v0.5    | Complete |
| 50     | Advanced Partitioning & Sharding     | v0.6    | Complete |
| 51     | Distributed Query Optimizer          | v0.7    | Complete |
| 52     | Distributed Storage Engine Internals | v0.8    | Complete |
| 53     | Distributed Indexing Architecture    | v0.9    | Complete |
| 54     | Event Sourcing & CQRS                | v0.10   | Next     |
| 55     | Change Data Capture Engineering      | v0.11   | Pending  |
| 56     | Distributed Caching Architecture     | v0.12   | Pending  |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

# **Next lesson — Lesson 54: Event Sourcing & CQRS**

Lesson 53 established rebuildable secondary-index projections.

Lesson 54 extends that concept into application and domain architecture: instead of treating current state as the only authoritative representation, we investigate systems that persist domain events and derive specialized read models from those events.

## **Complete Lesson 54 prompt**

Start Lesson 54 — Event Sourcing & CQRS.

Continue Phase 04 — Distributed Data Systems & Architecture of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Include event sourcing fundamentals, state-oriented versus event-oriented persistence, domain events, integration events, event streams, event envelopes, event identity, aggregate identity, aggregate version, stream revision, global position, causation ID, correlation ID, event metadata, immutable history, append-only persistence, deterministic aggregate reconstruction, event replay, snapshots, snapshot validation, event schema evolution, event versioning, upcasting, compensating events, temporal queries, bitemporal fundamentals, auditability and financial history.

Include CQRS fundamentals, command models, query models, aggregate boundaries, command handlers, optimistic concurrency, expected-version checks, idempotent commands, duplicate-event detection, transactional event append, multi-event atomic append, event-store durability, event ordering, stream partitioning, distributed event stores, replication, subscription checkpoints, catch-up subscriptions, persistent subscriptions, projection workers, materialized views, projection consistency, projection lag, read-your-writes strategies, projection watermarks, poison events, replay failures, projection rebuilding, shadow projections, projection versioning, index projection integration, independent reconciliation and safe publication.

Include event sourcing versus CDC, transactional outbox, message brokers, database transaction logs, audit tables, temporal tables, distributed transactions and ordinary CRUD. Distinguish event sourcing from event-driven architecture and CQRS from mandatory physical database separation.

Include mathematical models for event-store capacity, event ingestion throughput, snapshot interval selection, aggregate reconstruction cost, replay duration, projection catch-up, subscription backlog, optimistic concurrency conflicts, partition skew, storage amplification, retention and recovery time.

Compare KurrentDB/EventStoreDB, Marten, PostgreSQL, SQL Server, MySQL, Kafka, Azure Event Hubs, Azure Service Bus, Cosmos DB, DynamoDB and representative distributed transactional event-store architectures. Explain where messaging infrastructure is not equivalent to an authoritative transactional event store.

Include source-code investigation of representative open-source event-store, aggregate reconstruction, subscription and projection implementations. Distinguish actual inspected source, documented behavior and conceptual architecture.

Implement BankDDS v0.9 to v0.10 using the actual previous package. Inspect and preserve all inherited modules and regression tests.

Build an educational persistent event store using a suitable durable local transactional mechanism. Implement immutable event envelopes, aggregate streams, expected-version concurrency checks, atomic multi-event append, stable event and command identifiers, idempotent append behavior, deterministic replay, global event positions, aggregate reconstruction, validated snapshots, persistent projection checkpoints, idempotent projection processing, projection rebuild and independent reconciliation.

Where feasible, integrate event-derived read models with the actual v0.8 persistent storage engine, v0.9 secondary-index projection and v0.7 distributed query engine. Explicitly distinguish transactional event-store guarantees from nontransactional external projection guarantees. Do not claim exactly-once distributed effects, global transactional ordering, replicated durability or atomic cross-store projection updates unless actually implemented and validated.

Include meaningful executable tests for append, replay, optimistic concurrency conflicts, duplicate commands, conflicting duplicate payloads, atomic multi-event batches, restart recovery, snapshots, projection checkpoints, duplicate delivery, interrupted projection processing, rebuilding, stale or missing projection entries, financial invariant preservation and inherited query integration. Execute the complete inherited and new regression suite.

Include enterprise banking examples for payment lifecycle, account aggregates, double-entry financial events, compensating transactions, reconciliation, settlement and audit. Do not treat an event stream as a correct accounting ledger without explicit financial invariants.

Include mathematical foundations, internal architecture diagrams, message-sequence diagrams, Python and C# examples, actual implementation measurements, controlled laboratories, observability, production runbooks, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 45–53 without unnecessary repetition. Follow our established 16-section learning standard. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 54&#x20;

## **Lesson 53 deliverables**

**BankDDS v0.9 — Complete package**

36 files, including all inherited modules and persistent secondary-index projections

**Secondary-index implementation**

Local/global placement, composite encoding, lookup, verification and rebuild

**Index regression tests**

15 new executable tests

**Implementation documentation**

Consistency contracts, execution instructions and limitations

**Complete regression evidence**

123 tests passed in 0.717 seconds — actual execution

**Lesson 53 completed.** BankDDS v0.9 is ready as the educational implementation baseline for Lesson 54 — Event Sourcing & CQRS. Five lessons remain in Phase 04.
