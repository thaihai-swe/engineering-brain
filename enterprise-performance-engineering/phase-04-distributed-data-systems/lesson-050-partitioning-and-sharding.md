# **Lesson 50 — Advanced Partitioning & Sharding**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 04 — Distributed Data Systems & Architecture

Master curriculum coverage

# **50 / 104**

48.08% of curriculum

Phase 04 coverage

# **6 / 14**

42.86% of distributed systems phase

**Capstone:** BankDDS v0.5 → v0.6\
**Previous lesson:** Distributed Transactions\
**Next lesson:** Distributed Query Optimizer

In Lessons 45–49, we established distributed communication, consistency, consensus, replication and transaction coordination.

Lesson 50 introduces the architectural foundation that determines how effectively all those mechanisms scale: **data placement, ownership and locality**.

A poor partitioning strategy can make an otherwise well-designed distributed database slow, expensive and operationally fragile.

## **1. Fundamental theory of partitioning and sharding**

### **1.1 Partitioning versus replication**

Partitioning divides data into subsets. Replication creates additional copies of those subsets.

Partitioning primarily addresses capacity, locality and parallelism. Replication primarily addresses availability, durability and read scalability.

A production distributed database commonly combines both.

### **1.2 Horizontal and vertical partitioning**

| Dimension       | Horizontal                         | Vertical                                        |
| --------------- | ---------------------------------- | ----------------------------------------------- |
| Division        | Rows                               | Columns or functional attributes                |
| Example         | Accounts 1–1M versus 1M–2M         | Customer profile versus sensitive identity data |
| Schema          | Usually identical                  | Different subsets of attributes                 |
| Primary benefit | Capacity and workload distribution | Access locality and functional separation       |
| Reconstruction  | UNION                              | JOIN                                            |
| Common risk     | Cross-partition queries            | Additional joins and consistency boundaries     |

### **1.3 Database partitioning versus distributed sharding**

| Characteristic      | Table partitioning                 | Distributed sharding                         |
| ------------------- | ---------------------------------- | -------------------------------------------- |
| Physical placement  | Usually within one database system | Multiple independently managed storage nodes |
| Transaction manager | Usually shared                     | Potentially distributed                      |
| Query optimizer     | Centralized                        | Distributed or routing-aware                 |
| Failure domain      | Often shared                       | Can be independent                           |
| Capacity scaling    | Limited by underlying system       | Horizontal node scaling                      |
| Metadata            | Database catalog                   | Distributed partition catalog                |
| Data movement       | Partition maintenance              | Networked migration and ownership transfer   |

SQL Server table partitioning does not automatically transform a SQL Server instance into a shared-nothing distributed database.

### **1.4 Shared-nothing architecture**

Each shard owns its compute, memory and storage resources.

\#chatgpt-mermaid-\_r_3os\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3os\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3os\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3os\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3os\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3os\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3os\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3os\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3os\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3os\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3os\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3os\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3os\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3os\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3os\_ p{margin:0;}#chatgpt-mermaid-\_r_3os\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3os\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3os\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3os\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3os\_ .label text,#chatgpt-mermaid-\_r_3os\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3os\_ .node rect,#chatgpt-mermaid-\_r_3os\_ .node circle,#chatgpt-mermaid-\_r_3os\_ .node ellipse,#chatgpt-mermaid-\_r_3os\_ .node polygon,#chatgpt-mermaid-\_r_3os\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3os\_ .rough-node .label text,#chatgpt-mermaid-\_r_3os\_ .node .label text,#chatgpt-mermaid-\_r_3os\_ .image-shape .label,#chatgpt-mermaid-\_r_3os\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3os\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3os\_ .rough-node .label,#chatgpt-mermaid-\_r_3os\_ .node .label,#chatgpt-mermaid-\_r_3os\_ .image-shape .label,#chatgpt-mermaid-\_r_3os\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3os\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3os\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3os\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3os\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3os\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3os\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3os\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3os\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3os\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3os\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3os\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3os\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3os\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3os\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3os\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3os\_ .icon-shape,#chatgpt-mermaid-\_r_3os\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3os\_ .icon-shape p,#chatgpt-mermaid-\_r_3os\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3os\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3os\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3os\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3os\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3os\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3os\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3os\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3os\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3os\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3os\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3os\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3os\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3os\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3os\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3os\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3os\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3os\_ .node rect,#chatgpt-mermaid-\_r_3os\_ .node circle,#chatgpt-mermaid-\_r_3os\_ .node ellipse,#chatgpt-mermaid-\_r_3os\_ .node polygon,#chatgpt-mermaid-\_r_3os\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3os\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3os\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3os\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3os\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3os\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application clientsQuery routerPartition catalogShard AShard BShard CIndependent storage AIndependent storage BIndependent storage C

The architecture can scale horizontally, but operations involving multiple shards introduce network communication, coordination and distributed failure handling.

### **1.5 Partition keys and shard keys**

A partition key determines which logical partition contains a record. A shard key determines or influences the physical shard responsible for that record.

Some systems use the terms interchangeably. Others distinguish logical partitions, virtual buckets, physical shards and replication groups.

A useful abstraction is:

\\[ key\rightarrow logical\ partition\rightarrow physical\ shard\rightarrow replica\ group \\]

Separating these layers allows data placement to change without changing application-level record identities.

### **1.6 The central engineering trade-off**

A good partitioning strategy must balance:

- Uniform resource utilization.
- Transaction locality.
- Query locality.
- Independent failure domains.
- Predictable data movement.
- Regulatory and tenant isolation requirements.
- Operational simplicity.

Uniform row distribution alone is not enough. A shard containing 10% of the records might receive 80% of the workload.

## **2. Partitioning algorithms and mathematical foundations**

### **2.1 Range partitioning**

Range partitioning assigns records to ordered, nonoverlapping intervals.

The partition function is:

\\[ P(k)=i\quad\text{if }b_i\le k\<b\_{i+1} \\]

Advantages include efficient range scans, partition pruning, chronological data management and ordered traversal.

The principal risk is skew. Monotonically increasing keys can concentrate inserts in the newest partition.

Typical applications include transaction history, audit logs, time-series data and geographically ordered records.

### **2.2 Modulo hash partitioning**

The simplest hash partition function is:

\\[ P(k)=H(k)\bmod N \\]

Where \\(N\\) is the number of shards.

For example:

| Hash value | Modulo 4 | Assigned shard |
| ---------- | -------- | -------------- |
| 105        | 1        | B              |
| 218        | 2        | C              |
| 340        | 0        | A              |
| 471        | 3        | D              |

Hash partitioning provides good equality-lookup routing when the hash distribution and key cardinality are suitable.

It generally sacrifices ordered range locality.

### **2.3 The modulo resizing problem**

Suppose a cluster grows from four shards to five.

```python
old_shard = hash_value % 4
new_shard = hash_value % 5
```

For uniformly distributed hashes and consecutive shard counts \\(N\\) and \\(N+1\\):

\\[ P(\text{unchanged})=\frac{1}{N+1} \\]

\\[ P(\text{moved})=\frac{N}{N+1} \\]

Growing from four to five shards moves approximately 80% of keys.

Growing from ten to eleven moves approximately 90.91%.

This is undesirable when the database contains terabytes of state.

### **2.4 Consistent hashing**

Consistent hashing maps both keys and storage nodes into a circular hash space.

When a node joins, only the hash intervals newly owned by that node need to move.

Under ideal uniform placement, adding one equally weighted node to \\(N\\) existing nodes moves an expected fraction:

\\[ P(\text{moved})=\frac{1}{N+1} \\]

Actual movement depends on token placement, virtual nodes, replication and workload distribution.

### **2.5 Virtual nodes**

One physical node can own multiple positions in the hash ring.

```plaintext
Physical node A → Tokens 12, 37, 82
Physical node B → Tokens 18, 49, 95
Physical node C → Tokens 26, 63, 74
```

Virtual nodes improve distribution granularity and allow rebalancing smaller units of data.

However, too many virtual partitions increase metadata, scheduling, compaction and operational overhead.

### **2.6 Rendezvous hashing**

Rendezvous hashing, also called highest random weight hashing, computes a score for every eligible shard.

\\[ P(k)=\arg\max\_{s\in S}H(k,s) \\]

Example:

| Shard | Hash score for account 1001 |
| ----- | --------------------------- |
| A     | 0.71                        |
| B     | 0.93                        |
| C     | 0.48                        |

Shard B wins.

If a new shard D receives a score of 0.80, the account remains on B. If D receives 0.97, ownership moves to D.

The important property is that adding a shard does not reorder the scores of existing shards.

```python
import hashlib
import json

def score(key, shard):
    payload = json.dumps(
        [key, shard],
        separators=(",", ":")
    ).encode()

    return int.from_bytes(
        hashlib.sha256(payload).digest(),
        "big"
    )

def rendezvous(key, shards):
    return max(
        shards,
        key=lambda shard: (score(key, shard), shard)
    )
```

This is closely related to the algorithm implemented in BankDDS v0.6.

Direct rendezvous lookup costs \\(O(N)\\) hash evaluations. Precomputing virtual bucket ownership reduces request-time routing to an inexpensive hash and map lookup.

### **2.7 Modulo versus rendezvous movement**

Modulo hashingIdeal rendezvous hashing

0%30%60%90%120%234581632

The chart models adding one equally weighted shard. The x-axis represents the original shard count.

### **2.8 Weighted rendezvous hashing**

Heterogeneous nodes may have different storage and processing capacities.

One weighted formulation uses:

\\[ Score(k,s)=\frac{-\ln U(k,s)}{w_s} \\]

Select the shard with the smallest score, where \\(U(k,s)\\) is a deterministic hash mapped into \\((0,1)\\), and \\(w_s>0\\) is the shard weight.

Under ideal independent uniform scores:

\\[ P(s)=\frac{w_s}{\sum_j w_j} \\]

For capacities in the ratio 1:2:4, expected ownership is approximately 14.29%, 28.57% and 57.14%.

Weights should represent sustainable workload capacity rather than simply disk size.

### **2.9 Directory-based partitioning**

A directory explicitly maps a logical entity or partition to its current physical owner.

```plaintext
Tenant 1001 → Shard A
Tenant 1002 → Shard C
Tenant 1003 → Shard B
Tenant 1004 → Dedicated Shard D
```

Advantages:

- Arbitrary placement.
- Dedicated tenant isolation.
- Explicit migration control.
- Geographic and regulatory constraints.
- Capacity-aware placement.

The directory becomes critical infrastructure requiring consistency, caching, versioning and recovery.

### **2.10 Hybrid partitioning**

Enterprise systems often combine several strategies.

```plaintext
Geographic jurisdiction
    → Tenant or banking entity
        → Hash bucket
            → Time-based storage partition
```

For example, a Singapore banking entity may own a separate regional shard group, distribute accounts by hash, and partition historical journal entries monthly.

Each layer solves a different engineering problem.

## **3. Distribution, skew and capacity mathematics**

### **3.1 Expected shard occupancy**

Assume \\(M\\) independent uniformly distributed keys and \\(N\\) equally likely shards.

The number of keys assigned to shard \\(i\\) is:

\\[ X_i\sim Binomial(M,1/N) \\]

Expected occupancy:

\\[ E[X_i]=\frac{M}{N} \\]

Variance:

\\[ Var(X_i)=M\frac1N\left(1-\frac1N\right) \\]

For one million keys across ten shards:

\\[ \mu=100000 \\]

\\[ \sigma=\sqrt{90000}=300 \\]

This ideal model predicts relatively small random variation. Real workloads often have much greater skew because record sizes, access frequencies and bucket ownership are not uniform.

### **3.2 Coefficient of variation**

For shard loads \\(x_1,\ldots,x_N\\):

\\[ CV=\frac{\sigma}{\mu} \\]

The coefficient of variation provides a normalized measure of imbalance.

Another useful metric is:

\\[ Skew\_{max}=\frac{\max_i x_i}{\mu} \\]

| Shard loads        | CV    | Maximum / mean |
| ------------------ | ----- | -------------- |
| 100, 100, 100, 100 | 0.000 | 1.00           |
| 80, 90, 110, 120   | 0.158 | 1.20           |
| 20, 30, 50, 300    | 1.163 | 3.00           |
| 0, 0, 0, 400       | 1.732 | 4.00           |

### **3.3 Expected maximum shard load**

For large occupancy and approximately normal marginal distributions, a rough upper-tail heuristic is:

\\[ X\_{max}\approx\mu+\sigma\sqrt{2\ln N} \\]

This is an asymptotic approximation, not an exact expectation. It can be inaccurate for small shard counts, sparse distributions and correlated workloads.

For capacity engineering, measured percentiles and workload simulation are preferable.

### **3.4 Shard utilization**

A shard's utilization is determined by its workload relative to sustainable capacity:

\\[ \rho_i=\frac{\lambda_i}{C_i} \\]

A system becomes constrained by its most utilized shard:

\\[ \rho\_{cluster}=\max_i\rho_i \\]

### **Illustrative shard utilization**

Shard A

42%

Shard B

51%

Shard C

96%

Shard D

39%

Shard E

44%

Shard F

48%

Average utilization

53.3%

Maximum utilization

96%

The cluster appears underutilized on average, but Shard C is close to saturation.

### **3.5 Cluster capacity under skew**

Let \\(f_i\\) represent the fraction of total traffic directed to shard \\(i\\).

The maximum sustainable cluster throughput is:

\\[ \lambda\_{max}=\min_i\frac{C_i}{f_i} \\]

Suppose four shards each support 5,000 TPS, but one receives 50% of all traffic.

\\[ \lambda\_{max}=\frac{5000}{0.5}=10000 \\]

The theoretical aggregate capacity is 20,000 TPS, but skew reduces effective capacity to 10,000 TPS.

### **3.6 Transaction locality**

For transactions involving two accounts:

\\[ Locality=\frac{T\_{local}}{T\_{total}} \\]

\\[ CrossShardRatio=1-Locality \\]

If accounts are independently and uniformly assigned to \\(N\\) shards:

\\[ P(\text{same shard})=\frac1N \\]

For unequal placement fractions:

\\[ P(\text{same shard})=\sum_i f_i^2 \\]

This assumes independent endpoint selection. Real payment networks contain strong correlations between accounts, merchants, branches and customer groups.

Workload-aware partitioning attempts to exploit those correlations.

### **3.7 Graph-based partitioning**

Model accounts as vertices and transfers as weighted edges.

\\[ G=(V,E) \\]

An edge weight \\(w\_{uv}\\) represents transfer frequency or coordination cost.

The objective is to minimize weighted cross-partition edges:

\\[ \min\sum\_{(u,v)\in E}w\_{uv} \mathbf{1}[P(u)\ne P(v)] \\]

Subject to capacity, geographic, tenant and resilience constraints.

This is a constrained graph-partitioning problem.

Perfect transaction locality is rarely achievable because a highly connected account may transact with accounts in every partition.

### **3.8 Scatter-gather amplification**

A query touching \\(K\\) shards produces approximately \\(K\\) remote execution requests.

For query arrival rate \\(\lambda\\):

\\[ RemoteRequests=\lambda K \\]

At 2,000 queries per second across 32 shards:

\\[ RemoteRequests=64000/s \\]

A seemingly modest API workload can therefore produce significant internal traffic.

### **3.9 Scatter-gather tail latency**

Assuming independent shard latency distributions:

\\[ F\_{max}(t)=F(t)^K \\]

If each shard completes within a target latency with 99% probability:

0%30%60%90%120%1248163264128

Reducing query fan-out is often more effective than making every individual shard slightly faster.

## **4. Internal architecture — partition catalogs and routing**

### **4.1 Logical versus physical placement**

A fixed virtual bucket layer separates the key hash function from physical membership.

This permits controlled movement of individual buckets rather than recalculating the entire key space whenever membership changes.

### **4.2 Partition catalog schema**

A production partition catalog might contain:

```sql
CREATE TABLE PartitionCatalog (
    PartitionId       BIGINT PRIMARY KEY,
    KeyStart           VARBINARY(256),
    KeyEnd             VARBINARY(256),
    OwnerShardId       VARCHAR(100) NOT NULL,
    RoutingEpoch       BIGINT NOT NULL,
    State              VARCHAR(30) NOT NULL,
    MigrationId        VARCHAR(100),
    SourceShardId      VARCHAR(100),
    TargetShardId      VARCHAR(100),
    SnapshotPosition   VARCHAR(200),
    CutoverPosition    VARCHAR(200)
);
```

A range catalog must additionally guarantee that authoritative ranges do not overlap or leave unintended gaps.

A hash-bucket catalog must guarantee exactly one authoritative owner per bucket.

### **4.3 Routing metadata**

A router resolves a request into a routing token:

```json
{
  "key": "account-1001",
  "partition_id": 17,
  "owner": "shard-B",
  "routing_epoch": 42
}
```

The request carries the token to the destination.

The destination validates ownership before executing the operation.

### **4.4 Stale routing problem**

```plaintext
Router cache: Partition 17 → Shard A, epoch 41

Authoritative catalog:
Partition 17 → Shard B, epoch 42
```

If Shard A accepts a write using epoch 41 after cutover, the database may develop divergent histories.

The safe behavior is to reject the obsolete request and require metadata refresh.

New shardCatalogOld shardRouterClientNew shardCatalogOld shardRouterClient#chatgpt-mermaid-\_r_3t7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3t7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3t7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3t7\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3t7\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3t7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3t7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3t7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3t7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3t7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3t7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3t7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3t7\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3t7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3t7\_ p{margin:0;}#chatgpt-mermaid-\_r_3t7\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_3t7\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3t7\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3t7\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3t7\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3t7\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_3t7\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3t7\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3t7\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3t7\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3t7\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3t7\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3t7\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3t7\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_3t7\_ .labelText,#chatgpt-mermaid-\_r_3t7\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3t7\_ .loopText,#chatgpt-mermaid-\_r_3t7\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3t7\_ .sectionTitle,#chatgpt-mermaid-\_r_3t7\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3t7\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_3t7\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3t7\_ .noteText,#chatgpt-mermaid-\_r_3t7\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_3t7\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3t7\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3t7\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3t7\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_3t7\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_3t7\_ .actor-man circle,#chatgpt-mermaid-\_r_3t7\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_3t7\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3t7\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3t7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3t7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3t7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3t7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3t7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3t7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3t7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Write account 1001Write with epoch 41Stale routeRefresh metadataShard B, epoch 42Retry same operation IDCommittedSuccess

### **4.5 Routing epochs versus fencing tokens**

A routing epoch is a metadata version.

A fencing token is effective only when the resource that performs the protected operation enforces it.

A stale router can ignore a metadata refresh instruction. A correctly fenced storage resource must still reject its obsolete write.

Therefore:

\\[ MetadataVersion\ne ResourceLevelFencing \\]

BankDDS v0.6 validates epochs inside its educational storage API. It does not implement durable distributed fencing across independent processes.

### **4.6 Metadata consensus**

The partition catalog should generally use strongly consistent authority for ownership changes.

Examples include consensus-backed metadata services, transactional control-plane databases and distributed database system catalogs.

A metadata update alone does not make migration safe.

The old writer must be fenced, the target state validated and the cutover ordering enforced.

### **4.7 Global versus per-partition epochs**

| Approach            | Advantages                                    | Disadvantages                              |
| ------------------- | --------------------------------------------- | ------------------------------------------ |
| Global epoch        | Simple consistency model                      | Unrelated migrations invalidate all routes |
| Per-partition epoch | Localized cache invalidation                  | More complex metadata management           |
| Hierarchical epoch  | Supports region, tenant and partition changes | More complex comparison rules              |

BankDDS v0.6 uses a global epoch for simplicity.

A production system with millions of partitions would normally benefit from more localized ownership versions.

## **5. Data locality, indexing and query execution**

### **5.1 Co-partitioning**

Two related tables are co-partitioned when their distribution keys place corresponding records on the same shard.

```plaintext
Customers distributed by CustomerId
Accounts distributed by CustomerId
PaymentHistory distributed by CustomerId
```

This can make joins and transactions involving one customer partition-local.

Co-location also requires compatible placement policies, not merely identical column names.

### **5.2 Aggregate ownership**

From Domain-Driven Design, an aggregate represents a consistency boundary.

Examples include an account, payment instruction, loan contract or customer profile.

When possible, all state required to enforce an aggregate's immediate invariants should share a transaction boundary and partition.

Cross-aggregate operations may require distributed transactions or asynchronous workflows, depending on their correctness requirements.

### **5.3 Local secondary indexes**

A local index covers records within one shard.

```plaintext
Shard A:
    AccountId primary index
    CustomerId secondary index
    Status secondary index
```

If a query contains the shard key, routing can locate the shard before using its local secondary index.

Without the shard key, the query may need to search every shard.

### **5.4 Global secondary indexes**

A global index provides a distributed lookup from a secondary key to the record's location or primary key.

```plaintext
EmailHash
    → Global index partition
        → CustomerId
            → Customer shard
```

Global indexes introduce additional distributed state.

Maintaining them synchronously may require cross-partition transactions. Maintaining them asynchronously introduces temporary inconsistency.

### **5.5 Distributed uniqueness**

Suppose email addresses must be globally unique, but customer records are distributed by `CustomerId`.

A unique index on each shard does not prevent the same email from appearing on different shards.

Possible designs include:

| Design                           | Guarantee and trade-off                                  |
| -------------------------------- | -------------------------------------------------------- |
| Partition by normalized email    | Local uniqueness, less flexibility for customer locality |
| Global unique index              | Strong global uniqueness with coordination cost          |
| Central identity registry        | Clear authority but potential bottleneck                 |
| Reservation service              | Explicit uniqueness reservation and recovery protocol    |
| Asynchronous duplicate detection | Eventual detection, not immediate uniqueness             |

### **5.6 Distributed identifier allocation**

Common identifier strategies include UUIDs, time-ordered UUIDs, allocated sequence ranges and Snowflake-style identifiers.

A representative 64-bit Snowflake-style layout is:

A 12-bit sequence permits 4,096 identifiers per timestamp unit per worker.

Correctness requires worker identity uniqueness, clock rollback handling and sequence overflow handling.

Globally unique identifiers do not automatically make a good partition key. Time-ordered identifiers can concentrate writes in the newest range.

### **5.7 Distributed joins**

| Join strategy      | Data movement                                         |
| ------------------ | ----------------------------------------------------- |
| Co-located join    | No inter-shard movement for matching local partitions |
| Broadcast join     | Copy small input to participating shards              |
| Repartition join   | Shuffle rows by join key                              |
| Remote lookup join | Send lookup requests to remote owners                 |
| Coordinator join   | Gather inputs and join centrally                      |

The distributed optimizer must consider network costs, intermediate cardinality, memory, skew and partition placement.

Lesson 51 will develop these mechanisms in detail.

### **5.8 Reference tables**

Small, relatively stable reference tables can be replicated to every shard.

Examples include currency definitions, country codes and payment type definitions.

This avoids unnecessary distributed joins.

However, reference data still needs version management and compatible update semantics. Replication does not guarantee simultaneous visibility everywhere.

## **6. Online resharding and migration architecture**

### **6.1 Why resharding is difficult**

Resharding changes authoritative data ownership while the system may continue processing reads and writes.

The migration must preserve:

- Every required committed record.
- Transaction and idempotency history.
- Correct operation ordering.
- Single-writer authority.
- Financial invariants.
- Recoverable migration progress.

Copying rows is only one part of the operation.

### **6.2 Online migration state machine**

\#chatgpt-mermaid-\_r_3tq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3tq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3tq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3tq\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3tq\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3tq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3tq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3tq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3tq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3tq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3tq\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tq\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3tq\_ p{margin:0;}#chatgpt-mermaid-\_r_3tq\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tq\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_3tq\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_3tq\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tq\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3tq\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_3tq\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_3tq\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_3tq\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_3tq\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3tq\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_3tq\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_3tq\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_3tq\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3tq\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3tq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3tq\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tq\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tq\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_3tq\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tq\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tq\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_3tq\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_3tq\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3tq\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3tq\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tq\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3tq\_ .cluster-label,#chatgpt-mermaid-\_r_3tq\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tq\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_3tq\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3tq\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_3tq\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_3tq\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3tq\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_3tq\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_3tq\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3tq\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_3tq\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_3tq\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_3tq\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tq\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tq\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_3tq\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_3tq\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_3tq\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_3tq\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tq\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3tq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3tq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3tq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3tq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3tq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PLANNEDCOPYINGCATCHING_UPVALIDATINGFENCINGCUTOVERVERIFYINGCOMPLETEABORTED

After authoritative cutover, rollback is no longer equivalent to discarding the target.

The target may contain new committed writes that must be preserved.

### **6.3 Snapshot and change capture**

The exact cutover ordering must be defined by the ownership protocol. Target activation and routing publication cannot allow an interval of conflicting writer authority.

### **6.4 Migration checkpoints**

A durable migration record should contain:

```json
{
  "migration_id": "move-bucket-17",
  "partition_id": 17,
  "source": "shard-A",
  "target": "shard-D",
  "source_epoch": 41,
  "snapshot_position": "engine-specific-position",
  "applied_position": "engine-specific-position",
  "state": "CATCHING_UP",
  "validation_status": "PENDING"
}
```

Source positions may be SQL Server LSNs, PostgreSQL WAL locations, MySQL binlog coordinates or distributed log indexes.

Positions from unrelated histories are not necessarily comparable.

### **6.5 Migration catch-up mathematics**

Let:

- \\(B\\): outstanding migration backlog.
- \\(g\\): source change generation rate.
- \\(r\\): target change application rate.

Then:

\\[ \frac{dB}{dt}=g-r \\]

If \\(r>g\\):

\\[ T\_{catchup}=\frac{B}{r-g} \\]

If \\(r\le g\\), the target cannot catch up under sustained conditions.

### **Migration catch-up calculator**

Outstanding backlog

**120 GB**

Source change generation

**80 MB/s**

Target application capacity

**180 MB/s**

Net drain rate

# **100 MB/s**

Estimated catch-up time

# **20.0 min**

Decimal GB/MB units. Assumes constant generation and application rates.

### **6.6 Migration bandwidth cost**

Suppose a 2 TB partition must move over an effective 250 MB/s data path.

\\[ T\_{copy}=\frac{2000000}{250}=8000s \\]

Approximately 2 hours and 13 minutes, excluding snapshot creation, retries, validation, change capture and competing workloads.

If the target requires three independently persisted copies, total storage writes may be substantially larger than the logical partition size.

### **6.7 Dual writes**

A naive migration implementation might do:

```python
source.write(operation)
target.write(operation)
```

If the first write succeeds and the second fails, histories diverge.

Safer approaches include source-authoritative CDC, a transactional outbox, replicated log transfer or a properly implemented distributed transaction protocol.

Dual writes are not inherently atomic.

### **6.8 Migration validation**

Row counts alone are insufficient.

A robust validation strategy compares:

| Validation                     | Detects                        |
| ------------------------------ | ------------------------------ |
| Row count                      | Missing or extra rows          |
| Key-set comparison             | Incorrect record identity      |
| Canonical payload digest       | Changed record contents        |
| Log-position continuity        | Missing changes                |
| Transaction envelope           | Partially applied transactions |
| Idempotency history            | Duplicate-operation risk       |
| Financial journal comparison   | Incorrect posting              |
| Independent acknowledgment set | Lost acknowledged payments     |
| Ownership epoch                | Stale writer authority         |

### **6.9 Partition splitting and merging**

A range split transforms:

```plaintext
[0, 1000) → Shard A
```

Into:

```plaintext
[0, 500)    → Partition 1
[500, 1000) → Partition 2
```

Splitting a logical partition does not necessarily move either resulting partition to a different machine.

A subsequent placement operation can redistribute one of them.

Merging combines compatible adjacent ranges and reduces metadata overhead.

Hash buckets, range splits and replica membership changes are separate mechanisms and should not be treated as interchangeable.

## **7. Hot partitions, workload-aware placement and adaptive sharding**

### **7.1 Data skew versus workload skew**

| Skew type         | Example                                              | Primary symptom          |
| ----------------- | ---------------------------------------------------- | ------------------------ |
| Record-count skew | One shard stores 40% of rows                         | Storage imbalance        |
| Record-size skew  | One tenant stores large documents                    | Disk and memory pressure |
| Read skew         | Popular merchant receives most lookups               | CPU and cache pressure   |
| Write skew        | Clearing account receives most postings              | Lock and log contention  |
| Temporal skew     | Current month's partition receives all inserts       | Hot active partition     |
| Geographic skew   | One region generates most traffic                    | Regional saturation      |
| Transaction skew  | One shard participates in most cross-shard transfers | Coordination pressure    |
| Replica skew      | One host contains several busy replica leaders       | Host-level contention    |

These conditions require different remediation strategies.

### **7.2 Zipfian workloads**

Many production workloads exhibit a small number of disproportionately popular keys.

The Zipf distribution is:

\\[ P(k)=\frac{k^{-\alpha}}{\sum\_{j=1}^{M}j^{-\alpha}} \\]

Where:

- \\(k\\) is the popularity rank.
- \\(M\\) is the number of distinct keys.
- \\(\alpha\\) controls concentration.

030609012012345678910

Illustrative relative popularity for \\(\alpha=1\\).

Hashing distributes keys. It does not divide the workload associated with one individual key.

### **7.3 Hot key versus hot partition**

A hot partition may contain many independently active keys. Moving or splitting those keys can improve distribution.

A hot key represents a single logical entity receiving excessive traffic.

Moving that key merely moves its bottleneck.

```plaintext
Hot partition:
    A1 + A2 + A3 + A4
    → Can potentially split workload

Hot key:
    Account A1 receives 50,000 updates/s
    → Requires redesign of concurrency or semantics
```

For a financial account requiring serialized balance modifications, arbitrary salting can violate the account's consistency boundary.

### **7.4 Salting**

Salting adds a suffix or prefix to a partition key to distribute writes.

```plaintext
Original key:
merchant-1001

Salted keys:
merchant-1001#0
merchant-1001#1
merchant-1001#2
merchant-1001#3
```

This can work well for append-only events, independently aggregatable counters and analytical data.

It is more difficult for strongly consistent account balances.

Reading the complete merchant history may require querying all four salted partitions.

### **7.5 Time bucketing**

```plaintext
AccountId + YYYYMM
```

Time bucketing limits the size of individual history partitions and supports retention management.

However, current-period traffic can still create hot partitions.

Combining time buckets with a hash suffix can distribute append-heavy workloads further.

### **7.6 Capacity-aware placement**

Represent each shard's resources as a vector:

\\[ C_i=(CPU_i,Memory_i,IOPS_i,Storage_i,Network_i) \\]

Represent partition demand similarly:

\\[ D_p=(CPU_p,Memory_p,IOPS_p,Storage_p,Network_p) \\]

Placement must satisfy resource-specific constraints:

\\[ \sum\_{p\in S_i}D\_{p,r}\le u_rC\_{i,r} \\]

Where \\(u_r\\) is the permitted utilization target for resource \\(r\\).

A partition placement optimizer should consider all significant resources, not just bytes stored.

### **7.7 Rebalancing objectives**

A representative objective function is:

\\[ J= \alpha L\_{max} +\beta CV +\gamma M +\delta X +\epsilon R \\]

Where:

- \\(L\_{max}\\): maximum normalized shard load.
- \\(CV\\): workload imbalance.
- \\(M\\): migration cost.
- \\(X\\): cross-shard transaction cost.
- \\(R\\): placement risk.

The weights express engineering priorities.

For example, a banking platform may prioritize financial transaction locality and resilience over perfectly uniform storage utilization.

### **7.8 Adaptive partitioning control loop**

\#chatgpt-mermaid-\_r_3vk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3vk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3vk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3vk\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3vk\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3vk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3vk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3vk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3vk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3vk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3vk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vk\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3vk\_ p{margin:0;}#chatgpt-mermaid-\_r_3vk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vk\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vk\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3vk\_ .label text,#chatgpt-mermaid-\_r_3vk\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vk\_ .node rect,#chatgpt-mermaid-\_r_3vk\_ .node circle,#chatgpt-mermaid-\_r_3vk\_ .node ellipse,#chatgpt-mermaid-\_r_3vk\_ .node polygon,#chatgpt-mermaid-\_r_3vk\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3vk\_ .rough-node .label text,#chatgpt-mermaid-\_r_3vk\_ .node .label text,#chatgpt-mermaid-\_r_3vk\_ .image-shape .label,#chatgpt-mermaid-\_r_3vk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3vk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3vk\_ .rough-node .label,#chatgpt-mermaid-\_r_3vk\_ .node .label,#chatgpt-mermaid-\_r_3vk\_ .image-shape .label,#chatgpt-mermaid-\_r_3vk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3vk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3vk\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vk\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vk\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3vk\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3vk\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3vk\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3vk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3vk\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3vk\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3vk\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vk\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3vk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3vk\_ .icon-shape,#chatgpt-mermaid-\_r_3vk\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3vk\_ .icon-shape p,#chatgpt-mermaid-\_r_3vk\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3vk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3vk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3vk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3vk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3vk\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3vk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3vk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3vk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3vk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3vk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3vk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3vk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3vk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3vk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3vk\_ .node rect,#chatgpt-mermaid-\_r_3vk\_ .node circle,#chatgpt-mermaid-\_r_3vk\_ .node ellipse,#chatgpt-mermaid-\_r_3vk\_ .node polygon,#chatgpt-mermaid-\_r_3vk\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3vk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3vk\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3vk\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3vk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Collect shard telemetryIdentify sustained imbalanceEstimate candidateplacementEvaluate capacity andlocalitySafe improvement?Approve migrationExecute bounded movementValidate correctnessObserve new workloadNoYes

Adaptive systems need hysteresis, cooldown periods, movement budgets and minimum improvement thresholds.

Without them, the control loop may repeatedly move partitions in response to transient workload fluctuations.

### **7.9 Noisy-neighbor isolation**

Tenant-based partitioning does not automatically provide performance isolation.

Multiple tenants on the same shard still compete for CPU, memory, I/O, log throughput and connections.

Controls include:

- Per-tenant admission limits and resource quotas.
- Dedicated shards for exceptionally large tenants.
- Workload-aware placement.
- Rate limiting and backpressure.
- Separate transactional and analytical workloads.
- Independent monitoring of tenant consumption.

### **7.10 Replica placement and failure domains**

Placement should distribute both replicas and leadership.

If all leaders reside in one availability zone, the system may experience substantial capacity loss when that zone fails, even though every partition retains a quorum.

## **8. SQL Server, PostgreSQL and MySQL partitioning**

### **8.1 SQL Server partition architecture**

SQL Server uses partition functions and partition schemes.

```plaintext
Table or index
    → Partition scheme
        → Partition function
            → Partition number
                → Filegroup
```

Partition functions define key boundaries. Partition schemes map resulting partitions to filegroups.

### **8.2 SQL Server partitioned financial journal**

```sql
CREATE PARTITION FUNCTION pf_JournalDate (DATE)
AS RANGE RIGHT FOR VALUES (
    '2026-01-01',
    '2026-02-01',
    '2026-03-01',
    '2026-04-01'
);
GO

CREATE PARTITION SCHEME ps_JournalDate
AS PARTITION pf_JournalDate
ALL TO ([PRIMARY]);
GO

CREATE TABLE dbo.JournalEntries (
    PostingDate DATE NOT NULL,
    EntryId BIGINT NOT NULL,
    AccountId BIGINT NOT NULL,
    PaymentId UNIQUEIDENTIFIER NOT NULL,
    AmountMinorUnits BIGINT NOT NULL,
    Currency CHAR(3) NOT NULL,

    CONSTRAINT PK_JournalEntries
        PRIMARY KEY CLUSTERED (
            PostingDate,
            EntryId
        )
)
ON ps_JournalDate(PostingDate);
```

This example uses the primary filegroup for simplicity. It demonstrates logical partitioning rather than physical storage separation.

### **8.3 RANGE LEFT versus RANGE RIGHT**

For a boundary of January 1, 2026:

| Function    | Boundary ownership                  |
| ----------- | ----------------------------------- |
| RANGE LEFT  | Boundary belongs to lower partition |
| RANGE RIGHT | Boundary belongs to upper partition |

`RANGE RIGHT` is often convenient for monthly date partitions because the first day of a month naturally belongs to that month's partition.

### **8.4 Partition elimination**

```sql
SELECT
    AccountId,
    SUM(AmountMinorUnits) AS NetMovement
FROM dbo.JournalEntries
WHERE PostingDate >= '2026-02-01'
  AND PostingDate < '2026-03-01'
GROUP BY AccountId;
```

A suitable predicate enables the optimizer to eliminate irrelevant partitions.

Avoid unnecessarily transforming the partition column:

```sql
WHERE YEAR(PostingDate) = 2026
  AND MONTH(PostingDate) = 2;
```

Such expressions can interfere with efficient access and partition elimination, depending on optimizer transformations.

Always verify the actual execution plan.

### **8.5 SQL Server partition inspection**

```sql
SELECT
    p.partition_number,
    p.rows,
    i.name AS index_name,
    fg.name AS filegroup_name
FROM sys.partitions AS p
JOIN sys.indexes AS i
    ON p.object_id = i.object_id
   AND p.index_id = i.index_id
JOIN sys.allocation_units AS au
    ON au.container_id = p.hobt_id
   AND au.type IN (1, 3)
JOIN sys.filegroups AS fg
    ON au.data_space_id = fg.data_space_id
WHERE p.object_id =
    OBJECT_ID('dbo.JournalEntries')
ORDER BY
    i.index_id,
    p.partition_number;
```

This inspection targets common rowstore allocation structures. It is not a universal allocation query for every SQL Server storage type.

A simpler row-count inspection is:

```sql
SELECT
    partition_number,
    row_count,
    reserved_page_count,
    used_page_count
FROM sys.dm_db_partition_stats
WHERE object_id =
    OBJECT_ID('dbo.JournalEntries')
  AND index_id IN (0, 1);
```

### **8.6 Sliding-window partition management**

Typical lifecycle:

```plaintext
Create future empty partition
    → Load or receive new records
    → Retain active partitions
    → Switch old partition to archive table
    → Merge obsolete empty boundary
```

SQL Server supports metadata-oriented partition switching under specific schema, index, constraint and storage requirements.

Representative commands:

```sql
ALTER PARTITION SCHEME ps_JournalDate
NEXT USED [PRIMARY];

ALTER PARTITION FUNCTION pf_JournalDate()
SPLIT RANGE ('2026-05-01');
```

Splitting populated partitions can cause substantial data movement and logging. Production sliding-window designs generally maintain appropriate empty boundary partitions.

### **8.7 SQL Server sharding approaches**

SQL Server table partitioning operates inside a database's storage architecture.

Distributed sharding requires additional mechanisms such as application-level routing, independent database instances, Azure SQL shard management approaches or a custom distributed data layer.

Availability Groups replicate databases. They do not automatically shard tables across independently writable primaries.

### **8.8 PostgreSQL declarative partitioning**

```sql
CREATE TABLE journal_entries (
    posting_date DATE NOT NULL,
    entry_id BIGINT NOT NULL,
    account_id BIGINT NOT NULL,
    amount_minor_units BIGINT NOT NULL,
    currency CHAR(3) NOT NULL,

    PRIMARY KEY (
        posting_date,
        entry_id
    )
)
PARTITION BY RANGE (posting_date);
```

Create individual partitions:

```sql
CREATE TABLE journal_2026_01
PARTITION OF journal_entries
FOR VALUES FROM ('2026-01-01')
TO ('2026-02-01');

CREATE TABLE journal_2026_02
PARTITION OF journal_entries
FOR VALUES FROM ('2026-02-01')
TO ('2026-03-01');
```

### **8.9 PostgreSQL hash partitioning**

```sql
CREATE TABLE accounts (
    account_id BIGINT PRIMARY KEY,
    customer_id BIGINT NOT NULL,
    balance_minor_units BIGINT NOT NULL
)
PARTITION BY HASH (account_id);

CREATE TABLE accounts_p0
PARTITION OF accounts
FOR VALUES WITH (
    MODULUS 4,
    REMAINDER 0
);

CREATE TABLE accounts_p1
PARTITION OF accounts
FOR VALUES WITH (
    MODULUS 4,
    REMAINDER 1
);

CREATE TABLE accounts_p2
PARTITION OF accounts
FOR VALUES WITH (
    MODULUS 4,
    REMAINDER 2
);

CREATE TABLE accounts_p3
PARTITION OF accounts
FOR VALUES WITH (
    MODULUS 4,
    REMAINDER 3
);
```

PostgreSQL declarative partitions remain within PostgreSQL's local transaction-management architecture unless additional distributed technology is introduced.

### **8.10 PostgreSQL partition pruning**

```sql
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE
)
SELECT
    account_id,
    SUM(amount_minor_units)
FROM journal_entries
WHERE posting_date >= DATE '2026-02-01'
  AND posting_date < DATE '2026-03-01'
GROUP BY account_id;
```

Illustrative plan shape:

```plaintext
HashAggregate
  Group Key: account_id
  -> Seq Scan on journal_2026_02
       Filter: posting_date ...
```

This is an illustrative plan, not actual PostgreSQL execution output.

PostgreSQL supports planning-time and execution-time partition pruning under suitable conditions.

### **8.11 PostgreSQL partition inspection**

```sql
SELECT
    relid::regclass AS partition,
    parentrelid::regclass AS parent,
    isleaf,
    level
FROM pg_partition_tree('journal_entries');
```

Storage size:

```sql
SELECT
    relid::regclass AS partition,
    pg_size_pretty(
        pg_total_relation_size(relid)
    ) AS total_size
FROM pg_partition_tree('journal_entries')
WHERE isleaf;
```

### **8.12 PostgreSQL partition maintenance**

```sql
ALTER TABLE journal_entries
DETACH PARTITION journal_2026_01;
```

An existing table can also be attached as a partition when it satisfies the required schema and partition constraints.

Prevalidated constraints can help avoid expensive validation scans in suitable attach operations.

### **8.13 PostgreSQL uniqueness limitations**

A partitioned table's primary key or unique constraint generally needs to include all partition-key columns.

This allows PostgreSQL to enforce uniqueness through partition-local indexes.

It does not establish arbitrary global uniqueness for a nonpartitioned secondary key.

### **8.14 MySQL partitioning**

```sql
CREATE TABLE journal_entries (
    posting_date DATE NOT NULL,
    entry_id BIGINT NOT NULL,
    account_id BIGINT NOT NULL,
    amount_minor_units BIGINT NOT NULL,
    currency CHAR(3) NOT NULL,

    PRIMARY KEY (
        posting_date,
        entry_id
    )
)
ENGINE = InnoDB
PARTITION BY RANGE COLUMNS(posting_date) (
    PARTITION p202601
        VALUES LESS THAN ('2026-02-01'),

    PARTITION p202602
        VALUES LESS THAN ('2026-03-01'),

    PARTITION p202603
        VALUES LESS THAN ('2026-04-01'),

    PARTITION pmax
        VALUES LESS THAN (MAXVALUE)
);
```

### **8.15 MySQL partition pruning**

```sql
EXPLAIN FORMAT=JSON
SELECT
    account_id,
    SUM(amount_minor_units)
FROM journal_entries
WHERE posting_date >= '2026-02-01'
  AND posting_date < '2026-03-01'
GROUP BY account_id;
```

Inspect the selected partitions in the execution plan.

### **8.16 MySQL partition metadata**

```sql
SELECT
    TABLE_NAME,
    PARTITION_NAME,
    PARTITION_METHOD,
    PARTITION_DESCRIPTION,
    TABLE_ROWS,
    DATA_LENGTH,
    INDEX_LENGTH
FROM information_schema.PARTITIONS
WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'journal_entries';
```

`TABLE_ROWS` for InnoDB may be an estimate rather than an exact count.

### **8.17 MySQL partition reorganization**

```sql
ALTER TABLE journal_entries
REORGANIZE PARTITION pmax INTO (
    PARTITION p202604
        VALUES LESS THAN ('2026-05-01'),

    PARTITION pmax
        VALUES LESS THAN (MAXVALUE)
);
```

Partition reorganization can involve data movement, locking and substantial resource consumption.

The exact operational behavior depends on the engine, version and operation.

### **8.18 Relational engine comparison**

| Capability                      | SQL Server                        | PostgreSQL                                    | MySQL                                           |
| ------------------------------- | --------------------------------- | --------------------------------------------- | ----------------------------------------------- |
| Native range partitioning       | Yes                               | Yes                                           | Yes                                             |
| Native hash partitioning        | No direct hash partition function | Yes                                           | Yes                                             |
| Native list partitioning        | No direct list partition function | Yes                                           | Yes                                             |
| Partition pruning               | Yes                               | Yes                                           | Yes                                             |
| Independent partition relations | Engine-managed partitions         | Yes                                           | Engine-managed partitions                       |
| Partition lifecycle             | SPLIT, MERGE, SWITCH              | ATTACH, DETACH                                | ADD, DROP, REORGANIZE                           |
| Native shared-nothing sharding  | Not through table partitioning    | Not through declarative partitioning          | Not through table partitioning                  |
| Arbitrary global uniqueness     | Depends on index design           | Restricted for partitioned unique constraints | Unique keys generally include partition columns |

All SQL examples are instructional. Native database servers were not provisioned or used to execute these examples in this lesson.

## **9. Distributed database and cloud platform architectures**

### **9.1 Citus**

Citus extends PostgreSQL with distributed tables and shard-aware execution.

\#chatgpt-mermaid-\_r_42s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_42s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_42s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_42s\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_42s\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_42s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_42s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_42s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_42s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_42s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_42s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_42s\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_42s\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_42s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_42s\_ p{margin:0;}#chatgpt-mermaid-\_r_42s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_42s\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_42s\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_42s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_42s\_ .label text,#chatgpt-mermaid-\_r_42s\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_42s\_ .node rect,#chatgpt-mermaid-\_r_42s\_ .node circle,#chatgpt-mermaid-\_r_42s\_ .node ellipse,#chatgpt-mermaid-\_r_42s\_ .node polygon,#chatgpt-mermaid-\_r_42s\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_42s\_ .rough-node .label text,#chatgpt-mermaid-\_r_42s\_ .node .label text,#chatgpt-mermaid-\_r_42s\_ .image-shape .label,#chatgpt-mermaid-\_r_42s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_42s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_42s\_ .rough-node .label,#chatgpt-mermaid-\_r_42s\_ .node .label,#chatgpt-mermaid-\_r_42s\_ .image-shape .label,#chatgpt-mermaid-\_r_42s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_42s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_42s\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_42s\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_42s\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_42s\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_42s\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_42s\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_42s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_42s\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_42s\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_42s\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_42s\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_42s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_42s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_42s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_42s\_ .icon-shape,#chatgpt-mermaid-\_r_42s\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_42s\_ .icon-shape p,#chatgpt-mermaid-\_r_42s\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_42s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_42s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_42s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_42s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_42s\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_42s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_42s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_42s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_42s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_42s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_42s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_42s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_42s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_42s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_42s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_42s\_ .node rect,#chatgpt-mermaid-\_r_42s\_ .node circle,#chatgpt-mermaid-\_r_42s\_ .node ellipse,#chatgpt-mermaid-\_r_42s\_ .node polygon,#chatgpt-mermaid-\_r_42s\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_42s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_42s\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_42s\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_42s\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_42s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PostgreSQL clientCoordinatorDistribution metadataWorker AWorker BWorker CTable shardsTable shardsTable shards

A representative tenant-oriented schema:

```sql
CREATE TABLE accounts (
    tenant_id BIGINT NOT NULL,
    account_id BIGINT NOT NULL,
    balance_minor_units BIGINT NOT NULL,

    PRIMARY KEY (
        tenant_id,
        account_id
    )
);

SELECT create_distributed_table(
    'accounts',
    'tenant_id'
);
```

Related tables can use compatible distribution and co-location settings.

```sql
SELECT create_distributed_table(
    'payments',
    'tenant_id',
    colocate_with => 'accounts'
);
```

This assumes the `payments` table has already been created with a compatible distribution column.

Citus is particularly useful for workloads that naturally contain a tenant or distribution key in most queries.

### **9.2 Vitess**

Vitess provides a sharding and routing layer for MySQL.

```plaintext
Application
    → VTGate
        → VSchema and Vindex routing
            → Shard tablet
                → MySQL
```

A Vindex maps application values to keyspace IDs or otherwise supports routing.

Vitess includes operational workflows for moving tables and resharding, including replication-based data movement.

Its transaction modes and distributed transaction guarantees must be selected explicitly.

### **9.3 CockroachDB**

CockroachDB divides its ordered key space into ranges.

```plaintext
SQL table
    → Encoded KV keys
        → Ranges
            → Replicated Raft groups
```

Ranges can split and relocate.

A distributed SQL execution layer determines which ranges and nodes participate in a query.

Important concepts include range descriptors, leaseholders, replica placement and distributed transaction intents.

### **9.4 TiKV**

TiKV partitions its ordered key space into regions.

Each region is generally replicated through a Raft group.

The Placement Driver manages cluster metadata and participates in scheduling decisions.

```plaintext
TiDB / KV client
    → Region cache
        → Region leader
            → Raft-replicated storage
```

Stale region metadata may require route refresh after a split, merge or leadership change.

### **9.5 Cassandra**

Cassandra uses partition keys and token ranges to distribute data.

Virtual nodes allow physical nodes to own multiple token ranges.

Its data modeling approach is strongly query-driven. Queries should generally identify suitable partition keys rather than rely on arbitrary distributed joins.

Large or excessively active partitions remain a risk even when token distribution is balanced.

### **9.6 MongoDB**

MongoDB sharding commonly involves:

- `mongos` query routers.
- Config servers.
- Shards implemented as replica sets.
- Shard-key-based chunk or range placement.
- Balancing and migration mechanisms.

A query containing a suitable shard key can be targeted. A query lacking routing information may require broadcast execution.

Shard-key selection affects both query efficiency and write distribution.

### **9.7 Redis Cluster**

Redis Cluster divides its key space into 16,384 hash slots.

\\[ Slot(k)=CRC16(k)\bmod16384 \\]

Hash tags allow related keys to share a slot:

```plaintext
account:{1001}:balance
account:{1001}:reservations
account:{1001}:metadata
```

The substring `1001` determines the common hash-tag placement.

Redis Cluster uses redirections such as `MOVED` and `ASK` to help clients route operations correctly during ownership changes.

Many multi-key operations require the involved keys to occupy the same slot.

### **9.8 Kafka partitions**

Kafka partitions are ordered logs within topics.

```plaintext
Topic: payment-events
    ├── Partition 0
    ├── Partition 1
    ├── Partition 2
    └── Partition 3
```

A producer may choose a partition using a message key.

Kafka provides ordering within a partition, not a universal total order across the topic.

Increasing partition count can change future key-to-partition assignments under common partitioning strategies. Historical messages are not automatically redistributed into a new globally ordered history.

### **9.9 Azure Cosmos DB**

Cosmos DB distinguishes logical partitions from underlying physical partitions.

A partition key determines logical data placement and strongly influences request routing.

A well-chosen key should support:

- High cardinality.
- Even throughput consumption.
- Appropriate data locality.
- Predictable partition growth.
- Suitable transaction scope.

Transactional batch operations are scoped to a logical partition under the supported API model.

A single hot logical partition cannot necessarily be fixed by adding physical capacity elsewhere.

### **9.10 Azure SQL sharding**

A sharded Azure SQL architecture may use:

```plaintext
Application
    → Shard map
        → Tenant database A
        → Tenant database B
        → Shared database C
```

Elastic pools can help manage resource consumption across multiple databases, but do not automatically establish application-level shard ownership or cross-database transaction correctness.

### **9.11 Technology comparison matrix**

| Platform      | Distribution unit       | Placement model           | Primary design concern               |
| ------------- | ----------------------- | ------------------------- | ------------------------------------ |
| SQL Server    | Table partition         | Range and filegroup       | Maintenance and pruning              |
| PostgreSQL    | Child partition         | Range, list, hash         | Local query and lifecycle management |
| MySQL         | Table partition         | Range, list, hash, key    | Pruning and maintenance              |
| Citus         | Distributed table shard | Distribution key          | Co-location                          |
| Vitess        | Keyspace shard          | Vindex                    | MySQL routing and resharding         |
| CockroachDB   | Range                   | Ordered KV ranges         | Distributed SQL locality             |
| TiKV          | Region                  | Ordered KV ranges         | Region placement and transactions    |
| Cassandra     | Token range             | Hash tokens               | Query-oriented data modeling         |
| MongoDB       | Sharded key ranges      | Range or hashed shard key | Targeted queries                     |
| Redis Cluster | Hash slot               | Fixed slot space          | Key co-location                      |
| Kafka         | Log partition           | Producer partitioning     | Ordering and parallelism             |
| Cosmos DB     | Logical partition       | Partition key             | Throughput and transaction scope     |

## **10. Source-code investigation**

### **10.1 Representative source map**

| Project     | Source area                               | Investigation target                     |
| ----------- | ----------------------------------------- | ---------------------------------------- |
| PostgreSQL  | `src/backend/partitioning/`               | Partition bounds and pruning             |
| PostgreSQL  | `src/backend/optimizer/util/`             | Partition-aware relation planning        |
| PostgreSQL  | `src/backend/executor/execPartition.c`    | Tuple routing                            |
| MySQL       | `sql/partition_info.cc`                   | Partition metadata                       |
| MySQL       | `storage/innobase/handler/ha_innopart.cc` | Partitioned InnoDB access                |
| Citus       | `src/backend/distributed/`                | Distributed planning and metadata        |
| Vitess      | `go/vt/vtgate/`                           | Query routing                            |
| Vitess      | `go/vt/vtgate/vindexes/`                  | Vindex mapping                           |
| CockroachDB | `pkg/kv/kvclient/kvcoord/`                | Range-aware request routing              |
| CockroachDB | `pkg/kv/kvserver/`                        | Range execution and replica management   |
| TiKV        | `components/raftstore/`                   | Region and replica lifecycle             |
| Redis       | `src/cluster.c` and cluster-related files | Slot ownership and redirection           |
| Kafka       | `clients/` and `core/`                    | Producer partitioning and log management |

These are representative investigation entry points. Exact source paths may vary by release.

### **10.2 PostgreSQL source investigation**

A useful investigation sequence:

```plaintext
SQL INSERT
    → Partitioned relation metadata
    → Partition key evaluation
    → Partition-bound lookup
    → Target partition selection
    → Local index and heap insertion
```

For query execution:

```plaintext
SQL predicate
    → Partition pruning steps
    → Eligible child relations
    → Append or MergeAppend planning
    → Execution-time pruning where applicable
```

Investigate the distinction between partition pruning and index selection.

Pruning decides which partitions need access. Index selection decides how to access records inside those partitions.

### **10.3 Distributed router investigation**

For a range-oriented distributed database, trace:

```plaintext
Logical key
    → Cached range descriptor
    → Current leaseholder or leader
    → RPC request
    → Ownership or leadership validation
    → Success or stale descriptor error
    → Metadata refresh and retry
```

The retry must preserve the original operation identity where required.

### **10.4 Redis Cluster investigation**

Investigate:

- Hash-tag extraction.
- CRC16 slot calculation.
- Slot-to-node mapping.
- `MOVED` versus `ASK` handling.
- Importing and migrating slot state.
- Cluster membership and configuration epochs.

Redis slot migration illustrates why routing metadata and physical data movement must be coordinated.

### **10.5 SQL Server investigation**

SQL Server source code is proprietary.

Use supported diagnostic interfaces:

```sql
SELECT *
FROM sys.partition_functions;

SELECT *
FROM sys.partition_schemes;

SELECT *
FROM sys.partition_range_values;
```

Combine catalog inspection with actual execution plans, partition statistics, transaction log measurements and controlled maintenance experiments.

No upstream source repositories were checked out or executed during this lesson. The source map is an investigation guide rather than a report of live source-code verification.

## **11. Build from scratch — BankDDS v0.6**

### **11.1 Actual implementation deliverable**

**BankDDS v0.6 — Advanced Partitioning & Sharding**

Built from the actual BankDDS v0.5 package

Download complete BankDDS v0.6 package

Complete regression suite

# **79 / 79**

Actual regression duration

# **0.996 s**

Inherited tests passed

# **64**

New tests passed

# **15**

All 20 inherited files preserved byte-for-byte

Actual inherited transaction coordinator integration

24-file ZIP integrity verified

### **11.2 Inherited package investigation**

I accessed and extracted the actual `bankdds_v05.zip`, inspected all five inherited implementation modules and ran the original regression suite before extending it.

| Module            | Existing functionality                             | Relevant limitation                                   |
| ----------------- | -------------------------------------------------- | ----------------------------------------------------- |
| `simulator.py`    | Deterministic network, logical clocks, partitions  | No real RPC                                           |
| `consistency.py`  | Multi-value registers and bounded history checking | No general distributed database isolation             |
| `raft.py`         | Fixed-membership consensus                         | Integer commands and simulated persistence            |
| `replication.py`  | Committed-prefix projections and snapshots         | No voting-replica snapshot installation               |
| `transactions.py` | SQLite-backed 2PC coordinator and participants     | One account per participant, no distributed isolation |

The inherited baseline passed all 64 tests in 0.446 seconds.

### **11.3 Implementation architecture**

The architectural decision is to introduce a genuine routing and ownership model without pretending that the inherited one-account SQLite participants have become multi-account distributed shards.

### **11.4 Package structure**

```plaintext
bankdds_v06/
├── simulator.py
├── consistency.py
├── raft.py
├── replication.py
├── transactions.py
├── sharding.py                 NEW
├── test_simulator.py
├── test_consistency.py
├── test_raft.py
├── test_replication.py
├── test_transactions.py
├── test_sharding.py            NEW
├── README.md
├── README-v01.md
├── README-v03.md
├── README-v04.md
├── README-v05.md
├── README-v06.md               NEW
├── regression-v01.txt
├── regression.txt
├── regression-v03.txt
├── regression-v04.txt
├── regression-v05.txt
└── regression-v06.txt          NEW
```

All 20 inherited files remain unchanged.

### **11.5 Actual deterministic hashing implementation**

```python
from hashlib import sha256
import json

def score(*parts):
    return int.from_bytes(
        sha256(
            json.dumps(
                parts,
                separators=(',', ':')
            ).encode()
        ).digest(),
        'big'
    )

def rendezvous(key, shards):
    if not shards:
        raise ValueError('empty membership')

    return max(
        shards,
        key=lambda s: (score(key, s), s)
    )
```

Python's built-in string hash is deliberately randomized between processes under ordinary configurations.

Using SHA-256 provides deterministic routing for the same serialized input.

Production cross-language routing additionally requires a formally specified canonical encoding and compatibility test vectors.

### **11.6 Actual partition map**

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Route:
    key: str
    shard: str
    epoch: int

class StaleRoute(RuntimeError):
    pass
```

The partition map initializes a fixed virtual bucket space.

```python
class PartitionMap:
    def __init__(self, shards, buckets=64):
        shards = tuple(shards)

        if (
            not shards
            or len(set(shards)) != len(shards)
            or any(
                not isinstance(s, str) or not s
                for s in shards
            )
        ):
            raise ValueError('membership')

        if type(buckets) is not int or buckets < 1:
            raise ValueError('buckets')

        self.shards = shards
        self.buckets = buckets
        self.epoch = 1

        self.owners = {
            b: rendezvous(b, shards)
            for b in range(buckets)
        }
```

Routing is implemented as:

```python
def bucket(self, key):
    if not isinstance(key, str) or not key:
        raise ValueError('key')

    return score(key) % self.buckets

def route(self, key):
    return Route(
        key,
        self.owners[self.bucket(key)],
        self.epoch
    )

def validate(self, route):
    if route != self.route(route.key):
        raise StaleRoute(route)
```

The implementation validates both the destination owner and routing epoch.

A forged route containing the current epoch but an incorrect shard is rejected.

### **11.7 Routing complexity**

| Operation                  | Complexity                                |
| -------------------------- | ----------------------------------------- |
| Initial bucket placement   | \\(O(BN)\\)                               |
| Key-to-bucket hashing      | \\(O(\text{key length})\\)                |
| Bucket owner lookup        | Expected \\(O(1)\\)                       |
| Route validation           | Expected constant map lookup plus hashing |
| Partition metadata storage | \\(O(B+N)\\)                              |

Here \\(B\\) is the number of virtual buckets and \\(N\\) is the number of shards.

### **11.8 Actual storage implementation**

The new `Store` class maintains independent dictionaries for logical shards.

```python
class Store:
    def __init__(self, mapping):
        self.mapping = mapping

        self.data = {
            s: {}
            for s in mapping.shards
        }

        self.move = None
```

Write operations validate ownership:

```python
def put(self, route, value):
    self.mapping.validate(route)

    if (
        self.move
        and self.mapping.bucket(route.key)
            == self.move['bucket']
    ):
        raise RuntimeError('bucket frozen')

    if type(value) is not int:
        raise ValueError('integer value')

    self.data[route.shard][route.key] = value
```

Reads also validate routing:

```python
def get(self, route):
    self.mapping.validate(route)

    return self.data[route.shard][route.key]
```

The storage layer is an in-memory educational key-value model.

It is not the inherited SQLite financial account store.

### **11.9 Actual controlled migration**

The migration implementation uses a conservative frozen-bucket protocol.

\#chatgpt-mermaid-\_r_46f\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_46f\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_46f\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_46f\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_46f\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_46f\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_46f\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_46f\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_46f\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_46f\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_46f\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_46f\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_46f\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_46f\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_46f\_ p{margin:0;}#chatgpt-mermaid-\_r_46f\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_46f\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_46f\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_46f\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_46f\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_46f\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_46f\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_46f\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_46f\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_46f\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_46f\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_46f\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_46f\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_46f\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_46f\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_46f\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_46f\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_46f\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_46f\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_46f\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_46f\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_46f\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_46f\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_46f\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_46f\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_46f\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_46f\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_46f\_ .cluster-label,#chatgpt-mermaid-\_r_46f\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_46f\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_46f\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_46f\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_46f\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_46f\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_46f\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_46f\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_46f\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_46f\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_46f\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_46f\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_46f\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_46f\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_46f\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_46f\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_46f\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_46f\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_46f\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46f\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_46f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_46f\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_46f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_46f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46f\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_46f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46f\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ACTIVEFROZENSTAGEDVALIDATINGCUTOVERBegin movementCopy recordsExact copy verifiedValidation rejectedAbortPublish new epoch

Writes to the moving bucket are blocked until cutover or abort.

Other buckets remain writable through the normal storage API.

The actual `begin_move()` operation:

```python
def begin_move(self, bucket, target):
    if (
        self.move
        or bucket not in self.mapping.owners
        or target not in self.data
    ):
        raise ValueError('move')

    source = self.mapping.owners[bucket]

    if source == target:
        raise ValueError('same owner')

    snapshot = {
        k: v
        for k, v in self.data[source].items()
        if self.mapping.bucket(k) == bucket
    }

    if any(
        self.mapping.bucket(k) == bucket
        for k in self.data[target]
    ):
        raise ValueError('target not empty')

    self.move = dict(
        bucket=bucket,
        source=source,
        target=target,
        epoch=self.mapping.epoch,
        snapshot=snapshot,
        staged=dict(snapshot)
    )
```

This captures a logical snapshot and a separate staged copy.

### **11.10 Actual cutover validation**

```python
def cutover(self):
    m = self.move

    if not m:
        raise ValueError('no move')

    b = m['bucket']
    s = m['source']
    t = m['target']

    actual = {
        k: v
        for k, v in self.data[s].items()
        if self.mapping.bucket(k) == b
    }

    if (
        self.mapping.epoch != m['epoch']
        or self.mapping.owners[b] != s
        or actual != m['snapshot']
        or m['staged'] != actual
        or any(
            self.mapping.bucket(k) == b
            for k in self.data[t]
        )
    ):
        raise ValueError('migration validation')

    self.data[t].update(actual)

    for k in actual:
        del self.data[s][k]

    self.mapping.owners[b] = t
    self.mapping.epoch += 1
    self.move = None
```

The migration verifies:

- The expected catalog epoch is unchanged.
- The original source still owns the bucket.
- Source records match the captured snapshot.
- The staged copy matches the source.
- The destination does not already contain conflicting records from that bucket.

It then updates ownership and increments the routing epoch.

**Important:** This is one sequential in-memory execution step, not a crash-atomic distributed cutover.

### **11.11 Ownership invariant**

The `check()` method detects duplicate or misplaced records.

```python
def check(self):
    seen = set()

    for shard, rows in self.data.items():
        for key in rows:
            if (
                key in seen
                or self.mapping.route(key).shard
                    != shard
            ):
                raise ValueError('ownership')

            seen.add(key)

    return len(seen)
```

The invariant is:

\\[ \forall k:\quad |\\{s:k\in Data_s\\}|=1 \\]

For each stored key, its physical location in the model must match the partition catalog.

This does not prove completeness against an independent original record set.

### **11.12 Actual workload metrics**

```python
from collections import Counter
import math

def workload(mapping, keys):
    counts = Counter({
        s: 0
        for s in mapping.shards
    })

    for key in keys:
        counts[mapping.route(key).shard] += 1

    mean = sum(counts.values()) / len(counts)

    cv = (
        math.sqrt(
            sum(
                (v - mean)**2
                for v in counts.values()
            ) / len(counts)
        ) / mean
        if mean else 0.0
    )

    return dict(
        counts=dict(counts),
        cv=cv,
        max_to_mean=(
            max(counts.values()) / mean
            if mean else 0.0
        )
    )
```

Unlike a record-count-only model, this function can receive repeated keys representing actual access frequency.

### **11.13 Actual transaction-locality measurement**

```python
def locality(mapping, transfers):
    pairs = list(transfers)

    local = sum(
        mapping.route(a).shard
            == mapping.route(b).shard
        for a, b in pairs
    )

    return dict(
        total=len(pairs),
        local=local,
        cross=len(pairs)-local
    )
```

This can evaluate candidate partition maps against a representative payment workload.

### **11.14 Integration with the inherited transaction coordinator**

```python
class TransferRouter:
    def __init__(self, mapping, coordinator):
        self.mapping = mapping
        self.coordinator = coordinator

    def start(
        self,
        tx,
        source,
        target,
        amount
    ):
        self.mapping.validate(source)
        self.mapping.validate(target)

        self.coordinator.start(
            tx,
            source.key,
            target.key,
            amount
        )

        return (
            'local'
            if source.shard == target.shard
            else 'cross'
        )
```

The integration validates current placement and invokes the actual SQLite-backed coordinator from Lesson 49.

Stable account identities are retained across placement changes.

However, both local-classified and cross-shard-classified transfers still use two inherited participant journals and the existing 2PC protocol.

No single-shard ACID fast path has been implemented.

### **11.15 Actual measured distribution**

I routed 10,000 distinct string keys through the implemented 64-bucket, three-shard partition map.

### **Actual BankDDS key distribution**

10,000 distinct keys · 64 virtual buckets · 3 shards

01K2K3K4KABC

Coefficient of variation

# **13.13%**

Maximum / mean load

# **1.1046×**

The distribution is deterministic for this implementation and input set.

The imbalance is greater than an ideal independent key-to-shard model because only 64 virtual buckets are assigned to the three physical shards.

This demonstrates a real trade-off between bucket granularity and placement balance.

### **11.16 Actual rendezvous movement experiment**

A separate experiment applied direct rendezvous hashing to 10,000 integer keys, first using three shards and then adding a fourth.

### **Actual key movement after adding a shard**

# **24.81%**

2,481 of 10,000 keys

7,519 unchanged2,481 moved

Ideal expected movement

25%

Observed deviation

−0.19 percentage points

This measures placement changes, not actual bytes transferred.

The experiment uses direct rendezvous hashing. The fixed-membership `PartitionMap` does not yet implement a dynamic node-addition workflow.

### **11.17 Download and run**

```bash
unzip bankdds_v06.zip -d bankdds_v06

cd bankdds_v06

python3 -m unittest -v
```

Python 3.10 or later is required. No third-party Python packages are needed.

| Deliverable        | Purpose                                       |
| ------------------ | --------------------------------------------- |
| bankdds_v06.zip    | Complete implementation package               |
| sharding.py        | Partition map, routing, migration and metrics |
| test_sharding.py   | Fifteen new regression tests                  |
| README-v06.md      | Implementation documentation                  |
| regression-v06.txt | Actual regression execution evidence          |

## **12. Practical implementation laboratories**

### **12.1 Laboratory A — Deterministic routing**

```python
from sharding import PartitionMap

mapping = PartitionMap(
    ['A', 'B', 'C'],
    buckets=64
)

for account in [
    'account-1001',
    'account-1002',
    'account-1003'
]:
    print(
        account,
        mapping.bucket(account),
        mapping.route(account)
    )
```

Recreating the map with the same membership and bucket count produces the same placement.

Changing the order of shard names does not change rendezvous placement because score comparison includes a deterministic tie-breaker.

### **12.2 Laboratory B — Workload distribution**

```python
from sharding import PartitionMap, workload

for buckets in [16, 64, 256, 1024, 4096]:
    mapping = PartitionMap(
        ['A', 'B', 'C'],
        buckets=buckets
    )

    result = workload(
        mapping,
        (str(i) for i in range(100000))
    )

    print(buckets, result)
```

This proposed experiment compares placement granularity.

Increasing bucket count generally reduces random bucket ownership imbalance, but the improvement is not necessarily monotonic for every deterministic configuration.

### **12.3 Laboratory C — Hot-key workload**

```python
from sharding import PartitionMap, workload

mapping = PartitionMap(['A', 'B', 'C'])

keys = (
    ['clearing-account'] * 80000
    + [f'account-{i}' for i in range(20000)]
)

print(workload(mapping, keys))
```

The clearing account remains on one shard.

Increasing the number of shards does not divide that account's workload.

The regression suite includes an equivalent extreme-skew test using one repeated key.

### **12.4 Laboratory D — Controlled bucket migration**

```python
from sharding import PartitionMap, Store

mapping = PartitionMap(['A', 'B', 'C'])
store = Store(mapping)

key = 'account-1001'

old_route = mapping.route(key)

store.put(old_route, 100000)

target = next(
    s for s in mapping.shards
    if s != old_route.shard
)

store.begin_move(
    mapping.bucket(key),
    target
)

store.cutover()

new_route = mapping.route(key)

print(old_route)
print(new_route)
print(store.get(new_route))
print(store.check())
```

The record value remains unchanged. The owner changes, and the global routing epoch increases.

Equivalent migration behavior was executed in the actual tests.

### **12.5 Laboratory E — Stale route rejection**

After the previous migration:

```python
from sharding import StaleRoute

try:
    store.put(old_route, 99999)
except StaleRoute:
    print('Rejected obsolete route')
```

The old route cannot write through the storage API.

### **12.6 Laboratory F — Corrupted migration copy**

```python
mapping = PartitionMap(['A', 'B', 'C'])
store = Store(mapping)

route = mapping.route('account')
store.put(route, 100)

target = next(
    s for s in mapping.shards
    if s != route.shard
)

store.begin_move(
    mapping.bucket('account'),
    target
)

# Controlled fault injection.
store.move['staged']['account'] = 99

try:
    store.cutover()
except ValueError:
    print('Migration validation failed')

assert store.get(route) == 100

store.abort()
```

This experiment deliberately mutates internal state to simulate a corrupted copy.

The cutover must reject the staged state and preserve the source record.

### **12.7 Laboratory G — Migration lifecycle visualization**

### **Controlled bucket movement**

Illustrative representation of BankDDS v0.6's frozen-bucket protocol

Initial ownership

Freeze and stage copy

Corrupted staged copy

Successful cutover

Abort before cutover

**Shard A**

Original owner

# **100,000**

Writable

**Shard B**

Migration destination

# **No record**

Not owner

Authoritative owner

**Shard A**

Routing epoch

**1**

### **12.8 Laboratory H — Actual SQLite transaction integration**

```python
from pathlib import Path
from tempfile import TemporaryDirectory

from simulator import Network
from transactions import Participant, Coordinator
from sharding import PartitionMap, TransferRouter

with TemporaryDirectory() as directory:
    root = Path(directory)

    participants = {
        'a': Participant(root / 'a.sqlite', 100),
        'b': Participant(root / 'b.sqlite', 20)
    }

    network = Network([
        'coordinator',
        'a',
        'b'
    ])

    coordinator = Coordinator(
        root / 'coordinator.sqlite',
        participants,
        network
    )

    mapping = PartitionMap(['A', 'B', 'C'])
    router = TransferRouter(mapping, coordinator)

    try:
        classification = router.start(
            'payment-50',
            mapping.route('a'),
            mapping.route('b'),
            30
        )

        print('Placement:', classification)

        coordinator.decide('payment-50')

        print(
            coordinator.resolve('payment-50')
        )

        print(participants['a'].balance())
        print(participants['b'].balance())

        assert coordinator.audit(120)['balanced']

    finally:
        coordinator.db.close()

        for participant in participants.values():
            participant.db.close()
```

The actual regression test executed equivalent behavior and verified:

```plaintext
Transaction status: COMMITTED
Source balance: 70
Target balance: 50
Total balance: 120
Conservation check: True
```

### **12.9 Actual complete regression results**

# **79 tests passed**

Actual inherited and new regression suite

64 inherited tests15 new tests

test_deterministic

Membership-order-independent routing

PASS

test_rendezvous_add

Adding a shard preserves existing winner or selects new shard

PASS

test_invalid

Invalid membership and key rejection

PASS

test_move

Successful migration and ownership validation

PASS

test_stale

Obsolete route rejection after cutover

PASS

test_frozen

Block writes to migrating bucket

PASS

test_abort

Restore normal source writes after abort

PASS

test_corrupt_copy

Reject corrupted staged data

PASS

test_target_collision

Reject conflicting destination records

PASS

test_ownership

Detect duplicate or misplaced records

PASS

test_skew

Measure extreme workload concentration

PASS

test_empty

Handle empty workload

PASS

test_locality

Classify local and cross-shard operations

PASS

test_transfer

Actual inherited SQLite transfer integration

PASS

test_forged_route

Reject incorrect owner with current epoch

PASS

Actual terminal output:

```plaintext
----------------------------------------------------------------------
Ran 79 tests in 0.996s

OK
```

The elapsed time is a local regression measurement. It is not a sharded database throughput or latency benchmark.

## **13. Performance engineering and observability**

### **13.1 Partition count is not throughput**

Increasing partition count creates additional potential units of parallelism.

It also increases:

| Cost           | Cause                                    |
| -------------- | ---------------------------------------- |
| Metadata       | More partition descriptors               |
| Routing        | Larger caches and invalidation traffic   |
| Query planning | More candidate partitions                |
| Connections    | More independently accessed nodes        |
| Consensus      | More replication groups                  |
| Storage        | More indexes, logs and compaction units  |
| Recovery       | More independently recovering partitions |
| Operations     | More placement and migration decisions   |

A system can be overpartitioned even when it is underutilized.

### **13.2 Partition granularity**

Suppose a database contains 12 TB of logical data.

| Partition size | Approximate partition count |
| -------------- | --------------------------- |
| 1 TB           | 12                          |
| 100 GB         | 120                         |
| 10 GB          | 1,200                       |
| 1 GB           | 12,000                      |
| 100 MB         | 120,000                     |

Smaller partitions permit finer-grained movement and placement.

Larger partitions reduce metadata overhead but make migration and load redistribution less flexible.

### **13.3 Transaction-aware performance model**

Let:

- \\(L_l\\): average local transaction latency.
- \\(L_d\\): average distributed transaction latency.
- \\(p\\): fraction of distributed transactions.

Then:

\\[ E[L]=(1-p)L_l+pL_d \\]

For local latency of 5 ms and distributed latency of 40 ms:

0 ms15 ms30 ms45 ms0102030405075100

The x-axis is the percentage of cross-shard transactions.

This synthetic mixture model does not capture queueing, contention or tail latency.

### **13.4 Network amplification**

A query returning 1 MB to the client may transfer much more internally.

Define:

\\[ Amplification= \frac{InternalNetworkBytes}{ClientResultBytes} \\]

If a distributed join transfers 400 MB between shards to produce a 2 MB result:

\\[ Amplification=200 \\]

This motivates predicate pushdown, projection pushdown, partial aggregation, co-location and distributed join optimization.

### **13.5 Proposed production metrics**

| Metric                               | Meaning                            |
| ------------------------------------ | ---------------------------------- |
| `dds_shard_requests_total`           | Requests per shard                 |
| `dds_shard_request_duration_seconds` | Shard request latency              |
| `dds_shard_storage_bytes`            | Stored bytes                       |
| `dds_shard_cpu_utilization_ratio`    | CPU utilization                    |
| `dds_shard_log_bytes_total`          | Transaction log generation         |
| `dds_partition_count`                | Partition ownership count          |
| `dds_partition_skew_ratio`           | Maximum-to-mean load               |
| `dds_partition_load_cv`              | Load coefficient of variation      |
| `dds_route_stale_total`              | Obsolete routing requests          |
| `dds_route_refresh_total`            | Metadata refresh operations        |
| `dds_query_fanout`                   | Number of participating shards     |
| `dds_cross_shard_transactions_total` | Cross-shard transactions           |
| `dds_local_transactions_total`       | Local transactions                 |
| `dds_migration_backlog_bytes`        | Remaining migration backlog        |
| `dds_migration_bytes_total`          | Data transferred                   |
| `dds_migration_failures_total`       | Failed migration operations        |
| `dds_ownership_violations_total`     | Detected ownership inconsistencies |

These are proposed metric definitions. BankDDS v0.6 does not include a live telemetry exporter.

### **13.6 PromQL — maximum-to-mean shard traffic**

```promql
max(
  sum by (shard) (
    rate(dds_shard_requests_total[5m])
  )
)
/
avg(
  sum by (shard) (
    rate(dds_shard_requests_total[5m])
  )
)
```

Production dashboards must account for missing shards, inactive shards and zero traffic.

### **13.7 PromQL — cross-shard transaction ratio**

```promql
sum(
  rate(dds_cross_shard_transactions_total[5m])
)
/
(
  sum(
    rate(dds_cross_shard_transactions_total[5m])
  )
  +
  sum(
    rate(dds_local_transactions_total[5m])
  )
)
```

### **13.8 PromQL — routing instability**

```promql
sum by (shard) (
  rate(dds_route_stale_total[5m])
)
```

A short increase during planned migration may be expected.

Sustained stale-route errors can indicate broken metadata invalidation, unstable ownership or excessively frequent migrations.

### **13.9 Illustrative operations dashboard**

### **Distributed shard health**

Synthetic data

Cluster throughput

# **18,420/s**

Cross-shard transactions

# **12.4%**

Maximum / mean load

# **2.18×**

Migration backlog

# **42 GB**

**Requests per shard**

02K4K6K8KABCDEF

**Migration backlog**

30 GB60 GB90 GB120 GB150 GB10:0010:0510:1010:1510:2010:25

Shard C requires investigation. Migration backlog is declining in this illustrative scenario.

### **13.10 OpenTelemetry tracing**

A distributed query trace should expose routing and fan-out:

```plaintext
payment.transfer
├── partition.resolve_source
├── partition.resolve_target
├── routing.validate_epoch
├── transaction.register
├── shard.A.prepare
├── shard.B.prepare
├── coordinator.persist_decision
├── shard.A.finalize
└── shard.B.finalize
```

Useful attributes include shard identity, partition class, routing epoch, fan-out count, locality classification and outcome.

Account identifiers should not become unbounded metric labels.

### **13.11 C# partition-aware routing contract**

```csharp
public sealed record ShardRoute(
    string Key,
    string ShardId,
    long Epoch
);

public interface IPartitionDirectory
{
    ValueTask<ShardRoute> ResolveAsync(
        string key,
        CancellationToken cancellationToken
    );

    ValueTask RefreshAsync(
        CancellationToken cancellationToken
    );
}

public interface IShardClient
{
    Task WriteAsync(
        ShardRoute route,
        string operationId,
        ReadOnlyMemory<byte> payload,
        CancellationToken cancellationToken
    );
}

public sealed class StaleRouteException : Exception
{
}
```

A bounded routing retry:

```csharp
public sealed class PartitionAwareWriter(
    IPartitionDirectory directory,
    IShardClient client)
{
    public async Task WriteAsync(
        string key,
        string operationId,
        ReadOnlyMemory<byte> payload,
        CancellationToken cancellationToken)
    {
        const int maxAttempts = 3;

        for (
            int attempt = 0;
            attempt < maxAttempts;
            attempt++
        )
        {
            var route = await directory.ResolveAsync(
                key,
                cancellationToken
            );

            try
            {
                await client.WriteAsync(
                    route,
                    operationId,
                    payload,
                    cancellationToken
                );

                return;
            }
            catch (StaleRouteException)
                when (attempt < maxAttempts - 1)
            {
                await directory.RefreshAsync(
                    cancellationToken
                );
            }
        }
    }
}
```

This example retries explicit stale-route rejection.

It does not blindly retry uncertain transaction outcomes. Those require the authoritative operation-resolution mechanisms from Lesson 49.

The destination must enforce the routing token and operation identity.

The C# example was not compiled or executed.

## **14. Enterprise banking case study**

### **14.1 Banking data distribution**

Consider a banking platform containing:

| Data domain    | Illustrative volume | Candidate partition key           |
| -------------- | ------------------- | --------------------------------- |
| Customers      | 30 million          | Customer or tenant ID             |
| Accounts       | 80 million          | Account ID                        |
| Payments       | 2 billion           | Payment ID or account-related key |
| Ledger entries | 5 billion           | Ledger account and time           |
| Reservations   | 100 million         | Account ID                        |
| Audit events   | 10 billion          | Time and organizational scope     |
| Reference data | 100,000             | Replicated reference tables       |

These are illustrative architecture-sizing assumptions.

There is no universally correct partition key for every banking data domain.

### **14.2 Customer-based versus account-based partitioning**

| Dimension                      | Customer-based              | Account-based                       |
| ------------------------------ | --------------------------- | ----------------------------------- |
| Customer portfolio queries     | Strong locality             | Potential fan-out                   |
| Transfers between own accounts | Often local                 | Potentially distributed             |
| Individual account workload    | May concentrate by customer | More independent distribution       |
| Large corporate customer       | Potential hot tenant        | Can spread accounts                 |
| Cross-customer payments        | Distributed                 | Distributed                         |
| Customer ownership changes     | Potential data movement     | Account placement may remain stable |

A bank with large corporate customers may need a hybrid strategy rather than putting every account belonging to one customer on one physical shard.

### **14.3 Proposed banking reference architecture**

This is a proposed production architecture, not the actual deployment of BankDDS v0.6.

### **14.4 Transaction-locality optimization**

Suppose the platform processes 20,000 transfers per second.

| Placement strategy                  | Cross-shard ratio | Cross-shard TPS |
| ----------------------------------- | ----------------- | --------------- |
| Uniform account hashing             | 80%               | 16,000          |
| Customer-aware placement            | 45%               | 9,000           |
| Workload-aware co-location          | 20%               | 4,000           |
| Optimized domain-specific placement | 10%               | 2,000           |

These are illustrative scenarios rather than measured placement results.

Reducing the cross-shard ratio from 80% to 10% reduces distributed coordination volume by 87.5%.

### **14.5 Ledger partitioning**

A financial ledger often requires multiple access paths:

```plaintext
Account statement:
    AccountId + PostingDate

Payment investigation:
    PaymentId

Daily financial reconciliation:
    Currency + PostingDate

Regulatory reporting:
    LegalEntity + AccountingPeriod
```

One partition key cannot optimize all these workloads simultaneously.

A suitable architecture may combine account-local operational storage, global payment lookup, asynchronous analytical projections and independently validated reconciliation datasets.

### **14.6 Financial shard migration requirements**

A production account migration must preserve more than the current balance.

Required state includes:

- Account metadata and authorization constraints.
- Complete relevant journal history.
- Pending reservations and prepared transactions.
- Durable operation identities.
- Transaction outcome records.
- Outbox and inbox processing state.
- Sequence and version metadata.
- Independent acknowledgment and settlement evidence.

Moving only the current balance can make old retries unsafe or make historical reconciliation impossible.

### **14.7 Pending distributed transactions during migration**

Suppose account A is moving while a transfer from A to B is prepared.

A migration must either drain the transaction, transfer all necessary transaction state under a supported protocol, or block the ownership change until resolution.

An unsafe sequence would be:

```plaintext
Source prepares debit
    → Account moves without prepared intent
    → Coordinator records COMMIT
    → New owner cannot resolve original debit
```

This is one reason why transaction-aware migration is considerably harder than moving ordinary key-value records.

BankDDS v0.6 deliberately does not migrate its SQLite account journals.

### **14.8 Acknowledged-payment preservation**

The financial recovery model from earlier lessons remains applicable.

Let \\(A\\) represent acknowledged payments, \\(R\\) recovered payments and \\(S\\) externally settled payments.

\\[ A\setminus R=\text{missing acknowledged payments} \\]

\\[ S\setminus R=\text{settlement reconciliation gap} \\]

Migration validation must also compare immutable payloads and expected ledger postings.

Balance conservation alone does not prove that every acknowledged payment survived.

### **14.9 Illustrative capacity planning**

Assume eight shards each support 6,000 TPS under the required latency objective.

Aggregate capacity:

\\[ C=8\times6000=48000 \\]

If the design must tolerate losing two equivalent capacity units:

\\[ C\_{failure}=6\times6000=36000 \\]

For a 30,000 TPS peak, the simplified surviving capacity margin is 6,000 TPS.

However, this capacity is usable only if affected partitions remain available and traffic can be served by surviving replica groups. Independent nonreplicated shards cannot simply substitute for lost owners.

### **14.10 Migration admission control**

A shard should not accept a migration solely because free storage is available.

An admission decision should evaluate:

```plaintext
Source CPU and I/O
Target CPU and I/O
Replication health
Network bandwidth
Transaction latency
Prepared transaction age
Migration backlog
Error-budget consumption
Failure-domain placement
Financial validation readiness
```

This directly extends the capacity and maintenance control principles from Lessons 38, 39 and 43.

## **15. Production readiness, runbooks and engineering decisions**

### **15.1 Partitioning strategy decision matrix**

| Workload               | Recommended starting strategy       | Main caution                     |
| ---------------------- | ----------------------------------- | -------------------------------- |
| Account lookup         | Hash by account ID                  | Cross-account transactions       |
| Customer portfolio     | Customer-based co-location          | Large-customer hotspots          |
| Multi-tenant SaaS      | Tenant or hybrid tenant/hash        | Noisy neighbors                  |
| Financial history      | Account plus time partitioning      | Cross-account reporting          |
| Append-only audit      | Time plus hash buckets              | Current-period write skew        |
| Ordered range queries  | Range partitioning                  | Monotonic insert hotspots        |
| Geographic residency   | Geographic hierarchy                | Cross-region transaction latency |
| Distributed cache      | Hash slots or rendezvous            | Hot keys and multi-key scope     |
| Event processing       | Business aggregate key              | Partition ordering constraints   |
| Large analytical facts | Distribution plus time partitioning | Shuffle and skew                 |

### **15.2 Migration strategy decision matrix**

| Strategy                  | Availability            | Complexity                | Appropriate use                 |
| ------------------------- | ----------------------- | ------------------------- | ------------------------------- |
| Offline copy              | Low during movement     | Low                       | Small maintenance windows       |
| Frozen partition copy     | Affected writes blocked | Moderate                  | Small controlled partitions     |
| Snapshot plus CDC         | High during bulk copy   | High                      | Large active partitions         |
| Transactional dual-write  | Potentially high        | Very high                 | Specialized supported protocols |
| Consensus-native movement | Engine-dependent        | Engine-managed complexity | Native distributed databases    |

BankDDS v0.6 implements the frozen-partition model.

### **15.3 Runbook — hot shard**

\#chatgpt-mermaid-\_r_4e1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4e1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4e1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4e1\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4e1\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4e1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4e1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4e1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4e1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4e1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4e1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e1\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4e1\_ p{margin:0;}#chatgpt-mermaid-\_r_4e1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e1\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e1\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4e1\_ .label text,#chatgpt-mermaid-\_r_4e1\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e1\_ .node rect,#chatgpt-mermaid-\_r_4e1\_ .node circle,#chatgpt-mermaid-\_r_4e1\_ .node ellipse,#chatgpt-mermaid-\_r_4e1\_ .node polygon,#chatgpt-mermaid-\_r_4e1\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4e1\_ .rough-node .label text,#chatgpt-mermaid-\_r_4e1\_ .node .label text,#chatgpt-mermaid-\_r_4e1\_ .image-shape .label,#chatgpt-mermaid-\_r_4e1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4e1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4e1\_ .rough-node .label,#chatgpt-mermaid-\_r_4e1\_ .node .label,#chatgpt-mermaid-\_r_4e1\_ .image-shape .label,#chatgpt-mermaid-\_r_4e1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4e1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4e1\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e1\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e1\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4e1\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4e1\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4e1\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4e1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4e1\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4e1\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4e1\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e1\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4e1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4e1\_ .icon-shape,#chatgpt-mermaid-\_r_4e1\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4e1\_ .icon-shape p,#chatgpt-mermaid-\_r_4e1\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4e1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4e1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4e1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4e1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4e1\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4e1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4e1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4e1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4e1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4e1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4e1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4e1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4e1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4e1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4e1\_ .node rect,#chatgpt-mermaid-\_r_4e1\_ .node circle,#chatgpt-mermaid-\_r_4e1\_ .node ellipse,#chatgpt-mermaid-\_r_4e1\_ .node polygon,#chatgpt-mermaid-\_r_4e1\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4e1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4e1\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4e1\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4e1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Detect sustained shardsaturationIdentify limiting resourceHot key or hot partition?Evaluate concurrency anddomain redesignIdentify movable key rangesor bucketsEvaluate target capacity andlocalityApprove bounded migrationValidate ownership andfinancial stateObserve post-migrationperformanceHot keyHot partition

Do not move a hot key merely to make the original shard's dashboard appear healthy.

### **15.4 Runbook — stale routing**

| Step | Action                                         |
| ---- | ---------------------------------------------- |
| 1    | Identify affected partition and observed epoch |
| 2    | Read authoritative ownership metadata          |
| 3    | Verify source and destination authority        |
| 4    | Confirm old writer fencing                     |
| 5    | Refresh affected router metadata               |
| 6    | Retry only under safe operation identity rules |
| 7    | Reconcile any uncertain writes                 |
| 8    | Investigate persistent metadata divergence     |

### **15.5 Runbook — migration validation failure**

Before cutover, preserve source authority and reject target activation.

Investigate missing records, divergent payloads, CDC gaps, incomplete transactions and target collisions.

If the target has already become authoritative and accepted new writes, recovery requires a controlled roll-forward or reverse migration protocol.

Simply restoring the old catalog entry may lose new committed data.

### **15.6 Controlled laboratory roadmap**

| Lab | Experiment                                     | Status   |
| --- | ---------------------------------------------- | -------- |
| 01  | Deterministic bucket routing                   | Executed |
| 02  | Rendezvous node-addition property              | Executed |
| 03  | Invalid routing input                          | Executed |
| 04  | Successful bucket migration                    | Executed |
| 05  | Stale epoch rejection                          | Executed |
| 06  | Frozen-bucket write rejection                  | Executed |
| 07  | Migration abort                                | Executed |
| 08  | Corrupted copy rejection                       | Executed |
| 09  | Target collision rejection                     | Executed |
| 10  | Ownership violation detection                  | Executed |
| 11  | Extreme hot-key skew                           | Executed |
| 12  | Empty workload handling                        | Executed |
| 13  | Transaction locality classification            | Executed |
| 14  | SQLite transfer integration                    | Executed |
| 15  | Forged destination rejection                   | Executed |
| 16  | 10,000-key distribution measurement            | Executed |
| 17  | 10,000-key rendezvous movement measurement     | Executed |
| 18  | SQL Server partition switching                 | Proposed |
| 19  | PostgreSQL runtime partition pruning           | Proposed |
| 20  | MySQL partition reorganization                 | Proposed |
| 21  | Citus co-located join                          | Proposed |
| 22  | Vitess online resharding                       | Proposed |
| 23  | Redis Cluster slot migration                   | Proposed |
| 24  | Kafka partition expansion                      | Proposed |
| 25  | Durable metadata consensus                     | Proposed |
| 26  | Concurrent migration and payment recovery      | Proposed |
| 27  | Process termination during cutover             | Proposed |
| 28  | Snapshot-plus-CDC migration                    | Proposed |
| 29  | Geographic placement failure                   | Proposed |
| 30  | Independent financial migration reconciliation | Proposed |

### **15.7 Proposed infrastructure laboratory**

A future distributed sharding laboratory could contain:

```plaintext
docker-compose.yml
├── partition-router
├── metadata-service-1
├── metadata-service-2
├── metadata-service-3
├── postgres-shard-a
├── postgres-shard-b
├── postgres-shard-c
├── migration-worker
├── toxiproxy
├── prometheus
├── grafana
└── otel-collector
```

This would allow real network failures, process restarts, durable metadata recovery and native database migration experiments.

The infrastructure was not provisioned or executed in this lesson.

### **15.8 Architecture decision records**

| ADR         | Decision                                                          |
| ----------- | ----------------------------------------------------------------- |
| ADR-DDS-033 | Separate logical partition identity from physical shard ownership |
| ADR-DDS-034 | Use deterministic hashing and fixed virtual buckets               |
| ADR-DDS-035 | Validate owner and routing epoch before storage access            |
| ADR-DDS-036 | Preserve stable financial operation and account identities        |
| ADR-DDS-037 | Optimize transaction locality alongside load distribution         |
| ADR-DDS-038 | Require validated single-writer cutover                           |
| ADR-DDS-039 | Separate migration correctness from financial reconciliation      |
| ADR-DDS-040 | Measure workload skew rather than only record distribution        |
| ADR-DDS-041 | Use frozen-bucket migration for the educational implementation    |

**ADR-DDS-041 — Conservative educational partition migration**

**Context:** The inherited transaction implementation uses separate SQLite journals for individual accounts. The inherited Raft implementation does not provide a durable general-purpose metadata state machine.

**Decision:** Introduce an in-memory virtual-bucket catalog and a frozen-bucket copy-and-cutover protocol. Integrate routing validation with the existing transaction coordinator while retaining stable account identities.

**Alternatives considered:** Rewriting participants into multi-account shards, extending Raft into a persistent metadata authority, and implementing snapshot-plus-CDC migration.

**Consequences:** The implementation demonstrates deterministic placement, stale-route rejection, ownership validation and controlled movement without modifying inherited functionality.

**Trade-off:** It does not provide durable distributed ownership, actual online financial shard migration or a partition-local transaction fast path.

### **15.9 Risk register additions**

| Risk ID     | Risk                                      | Severity | Required control                   |
| ----------- | ----------------------------------------- | -------- | ---------------------------------- |
| DDS-R050-01 | Multiple authoritative shard owners       | Critical | Fenced ownership protocol          |
| DDS-R050-02 | Stale route accepted                      | Critical | Resource-level epoch validation    |
| DDS-R050-03 | Missing migrated financial records        | Critical | Independent reconciliation         |
| DDS-R050-04 | Prepared transaction lost during movement | Critical | Transaction-aware migration        |
| DDS-R050-05 | Hot partition saturation                  | High     | Workload-aware placement           |
| DDS-R050-06 | Global uniqueness violation               | High     | Authoritative uniqueness mechanism |
| DDS-R050-07 | Migration exhausts storage                | High     | Capacity admission control         |
| DDS-R050-08 | Excessive query fan-out                   | High     | Pruning and locality               |
| DDS-R050-09 | Correlated replica failure                | Critical | Failure-domain placement           |
| DDS-R050-10 | Rebalancing oscillation                   | High     | Hysteresis and movement budgets    |
| DDS-R050-11 | Unsafe post-cutover rollback              | Critical | Recovery-aware migration protocol  |
| DDS-R050-12 | Tenant resource interference              | High     | Quotas and workload isolation      |

### **15.10 Technical debt register**

Continuing the previous Lesson 49 register:

| ID       | Outstanding capability                     | Priority |
| -------- | ------------------------------------------ | -------- |
| DDS-TD80 | Persistent partition catalog               | Critical |
| DDS-TD81 | Consensus-backed metadata authority        | Critical |
| DDS-TD82 | Durable resource-level fencing             | Critical |
| DDS-TD83 | Multi-account transactional shards         | Critical |
| DDS-TD84 | Actual partition-local ACID fast path      | High     |
| DDS-TD85 | Financial journal and intent migration     | Critical |
| DDS-TD86 | Snapshot-plus-CDC resharding               | High     |
| DDS-TD87 | Crash-recoverable migration checkpoints    | Critical |
| DDS-TD88 | Concurrent migration correctness           | Critical |
| DDS-TD89 | Dynamic physical shard membership          | High     |
| DDS-TD90 | Partition splitting and merging            | High     |
| DDS-TD91 | Capacity-weighted placement                | High     |
| DDS-TD92 | Geographic and failure-domain constraints  | High     |
| DDS-TD93 | Global secondary indexes                   | High     |
| DDS-TD94 | Distributed uniqueness                     | High     |
| DDS-TD95 | Workload-aware automatic rebalancing       | Medium   |
| DDS-TD96 | Per-partition routing epochs               | Medium   |
| DDS-TD97 | Production telemetry and admission control | High     |
| DDS-TD98 | Independent financial migration evidence   | Critical |

These additions do not resolve the inherited consensus, transaction isolation and reconciliation debt from previous lessons.

### **15.11 Production readiness checklist**

### **Sharding production readiness**

0/20

Define partition keys from real access patterns

Measure storage and workload skew separately

Measure cross-shard transaction frequency

Validate partition-key cardinality and growth

Specify global uniqueness guarantees

Co-locate transactional aggregates

Establish durable partition metadata authority

Enforce resource-level routing epochs

Prevent multiple authoritative writers

Implement crash-recoverable migration checkpoints

Preserve transaction intents and idempotency history

Validate snapshot and CDC continuity

Reconcile acknowledged financial operations

Test migration interruption and restart

Establish replica failure-domain constraints

Reserve capacity for failover and migration

Bound rebalancing frequency and bandwidth

Monitor query fan-out and stale routes

Validate tenant and geographic isolation

Complete native engine and production load testing

Copy production checklist

## **16. References, summary and next milestone**

### **16.1 Foundational research**

| Research                                   | Contribution                                                   |
| ------------------------------------------ | -------------------------------------------------------------- |
| Consistent Hashing and Random Trees        | Stable placement under membership changes                      |
| Rendezvous hashing / Highest Random Weight | Deterministic distributed object placement                     |
| Dynamo                                     | Consistent hashing, virtual nodes and distributed availability |
| Bigtable                                   | Ordered distributed tablet storage                             |
| Spanner                                    | Distributed ranges, replication and transactions               |
| Schism                                     | Workload-driven database partitioning                          |
| Slicer                                     | Load-aware sharding and placement                              |
| CRUSH                                      | Controlled distributed data placement                          |

Selected references:

- [Dynamo: Amazon's Highly Available Key-value Store](https://www.allthingsdistributed.com/files/amazon-dynamo-sosp2007.pdf?utm_source=chatgpt.com)
- [Bigtable: A Distributed Storage System for Structured Data](https://research.google/pubs/bigtable-a-distributed-storage-system-for-structured-data/?utm_source=chatgpt.com)
- [Spanner: Google's Globally Distributed Database](https://research.google/pubs/spanner-googles-globally-distributed-database/?utm_source=chatgpt.com)
- [Slicer: Auto-Sharding for Datacenter Applications](https://research.google/pubs/slicer-auto-sharding-for-datacenter-applications/?utm_source=chatgpt.com)

### **16.2 Official documentation**

| Technology  | Reference                                                                                                                                                     |
| ----------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| SQL Server  | [Partitioned tables and indexes](https://learn.microsoft.com/en-us/sql/relational-databases/partitions/partitioned-tables-and-indexes?utm_source=chatgpt.com) |
| PostgreSQL  | [Table partitioning](https://www.postgresql.org/docs/current/ddl-partitioning.html?utm_source=chatgpt.com)                                                    |
| MySQL       | [Partitioning](https://dev.mysql.com/doc/refman/8.4/en/partitioning.html?utm_source=chatgpt.com)                                                              |
| Citus       | [Official documentation](https://docs.citusdata.com/?utm_source=chatgpt.com)                                                                                  |
| Vitess      | [Official documentation](https://vitess.io/docs/?utm_source=chatgpt.com)                                                                                      |
| CockroachDB | [Distribution layer](https://www.cockroachlabs.com/docs/stable/architecture/distribution-layer?utm_source=chatgpt.com)                                        |
| TiKV        | [Official documentation](https://tikv.org/docs/?utm_source=chatgpt.com)                                                                                       |
| Cassandra   | [Official documentation](https://cassandra.apache.org/doc/latest/?utm_source=chatgpt.com)                                                                     |
| MongoDB     | [Sharding](https://www.mongodb.com/docs/manual/sharding/?utm_source=chatgpt.com)                                                                              |
| Redis       | [Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/?utm_source=chatgpt.com)                                    |
| Kafka       | [Official documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                                                                      |
| Cosmos DB   | [Partitioning overview](https://learn.microsoft.com/en-us/azure/cosmos-db/partitioning-overview?utm_source=chatgpt.com)                                       |
| Azure       | [Sharding architecture pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/sharding?utm_source=chatgpt.com)                                |

These are established documentation entry points. Current documentation contents, exact release-specific restrictions and source layouts were not live-verified.

### **16.3 Actual implementation verification**

| Verification                       | Result        |
| ---------------------------------- | ------------- |
| Actual v0.5 package accessed       | Successful    |
| Inherited modules inspected        | All five      |
| Original regression suite          | 64 passed     |
| Original regression duration       | 0.446 seconds |
| Inherited files preserved          | 20 of 20      |
| New implementation module          | `sharding.py` |
| New tests                          | 15 passed     |
| Complete regression suite          | 79 passed     |
| Complete regression duration       | 0.996 seconds |
| Actual placement experiment        | 10,000 keys   |
| Actual rendezvous movement         | 24.81%        |
| Actual SQLite transfer integration | Passed        |
| ZIP contents                       | 24 files      |
| ZIP integrity                      | Verified      |

### **16.4 Implementation limitations and decisions**

The main implementation decision made without explicit guidance was to keep the inherited SQLite account journals separate from the new in-memory partitioned key-value store.

This avoids introducing unsafe assumptions about moving financial transaction state.

The following limitations remain material:

- Partition metadata and shard records are in-memory.
- Ownership validation assumes a single trusted sequential driver.
- Direct mutation of internal dictionaries bypasses normal ownership checks.
- The migration protocol freezes writes rather than implementing online CDC.
- Cutover is not crash atomic.
- The global epoch invalidates unrelated routes after any migration.
- Dynamic physical membership, partition splitting and merging are not implemented.
- Financial account journals, prepared transactions and idempotency history are not physically migrated.
- Transfer routing classifies locality but does not optimize local transactions into one database transaction.
- No consensus-backed metadata authority, authenticated RPC or durable distributed fencing is implemented.
- No native database, Docker, Kubernetes or cloud experiments were executed.
- The C# examples were not compiled.

BankDDS v0.6 is therefore an executable educational placement and routing model, not a production sharded financial database.

### **16.5 Essential engineering principles**

**Partitioning is not replication.** Partitioning divides ownership; replication maintains copies.

**Hashing is not load balancing.** Uniform key distribution does not guarantee uniform access frequency.

**Data locality is transactional locality.** Placement determines how frequently distributed commitment is required.

**Routing metadata is not fencing.** The storage resource must enforce current authority.

**Migration is an ownership transition.** Copying records does not establish a safe cutover.

**Global uniqueness requires global reasoning.** Independent shard-local unique indexes cannot enforce arbitrary cross-shard constraints.

**A hot key cannot always be split.** Some financial invariants require one authoritative consistency boundary.

**Financial migration requires historical correctness.** Current balances, operation identities, pending transactions and independent acknowledgment evidence must all survive.

**Partitioning and query optimization are inseparable.** Placement determines the cost of distributed joins, aggregation and network exchange.

### **16.6 BankDDS implementation evolution**

0255075100v0.2v0.3v0.4v0.5v0.6

| Version | Core capability                                      |
| ------- | ---------------------------------------------------- |
| v0.1    | Distributed communication and logical clocks         |
| v0.2    | Consistency models and history checking              |
| v0.3    | Educational Raft consensus                           |
| v0.4    | Committed-state replication                          |
| v0.5    | Persistent transaction coordination                  |
| v0.6    | Partition placement, routing and controlled movement |
| v0.7    | Distributed query optimizer — planned                |

### **16.7 Master curriculum progress**

# **48.08%**

50 covered · 54 remaining

Phase 01 — Database Performance Engineering

20/20

Phase 02 — Advanced Database Internals Engineering

12/12

Phase 03 — Database Reliability Engineering

12/12

Phase 04 — Distributed Data Systems & Architecture

6/14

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
| 51     | Distributed Query Optimizer          | v0.7    | Next     |
| 52     | Distributed Storage Engine Internals | v0.8    | Pending  |
| 53     | Distributed Indexing Architecture    | v0.9    | Pending  |
| 54     | Event Sourcing & CQRS                | v0.10   | Pending  |
| 55     | Change Data Capture Engineering      | v0.11   | Pending  |
| 56     | Distributed Caching Architecture     | v0.12   | Pending  |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

# **Next lesson — Lesson 51: Distributed Query Optimizer**

In Lesson 26, we built a local cost-based query optimizer in MiniDB.

Lesson 51 extends that foundation into distributed query planning, where network transfer, data placement, parallel execution and intermediate-result movement become first-class optimization costs.

The optimizer must decide not only which operators to execute, but also where to execute them and how much data to move between nodes.

## **Complete Lesson 51 prompt**

Start Lesson 51 — Distributed Query Optimizer.

Continue Phase 04 — Distributed Data Systems & Architecture of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Include distributed relational algebra, distributed SQL architecture, query parsing, binding, logical plans, physical plans, distributed plan fragments, coordinator and worker architecture, distributed cost-based optimization, Volcano and Cascades optimizer frameworks, memo structures, physical properties, distribution properties, ordering properties, required and delivered properties, interesting orders, interesting distributions, partition-aware planning, partition pruning, shard pruning, predicate pushdown, projection pushdown, limit pushdown, partial aggregation, final aggregation, distributed DISTINCT, distributed sorting, distributed Top-N, distributed window functions, distributed subqueries, distributed semi-joins and anti-joins.

Include co-located joins, broadcast joins, repartition joins, shuffle joins, distributed hash joins, distributed merge joins, remote lookup joins, nested-loop joins, semi-join reduction, Bloom filters, runtime filters, dynamic partition pruning, exchange operators, gather exchanges, broadcast exchanges, repartition exchanges, merge exchanges, pipelined execution, blocking execution, materialization, backpressure, bounded buffers, network serialization, compression, intermediate result movement, distributed memory grants, spill handling, worker skew, stragglers, adaptive query execution, speculative execution and fault-tolerant query execution.

Include distributed cardinality estimation, local and global statistics, histograms, NDV, HyperLogLog, correlated predicates, partition-level statistics, join selectivity, cardinality error propagation, cost-model calibration, CPU costs, storage costs, network costs, startup costs, coordination costs, critical-path latency, parallelism, Amdahl's Law, scatter-gather amplification, fan-out tail latency, network bandwidth, data skew, skew-aware joins, salting, heavy-hitter detection, workload-aware optimization and resource-aware scheduling.

Compare SQL Server parallel query execution and distributed data platform concepts, PostgreSQL partition-wise joins and parallel execution, MySQL execution and partition pruning, Citus distributed query planning, Vitess routing, CockroachDB distributed SQL, TiDB distributed execution, Trino, Spark SQL, Databricks, Azure Synapse distributed execution concepts, BigQuery and Snowflake architectural approaches.

Include source-code investigation of representative open-source optimizers and distributed execution engines. Clearly distinguish verified implementation behavior, documented behavior and conceptual architecture.

Implement BankDDS v0.6 to v0.7 using the actual previous package. Inspect inherited simulator, consistency, Raft, replication, transaction and sharding modules. Preserve all working functionality. Build an educational distributed query planner and executor with partition-aware routing, table and shard statistics, cardinality estimates, cost models, partition pruning, predicate and projection pushdown, scatter-gather scans, partial and final aggregation, co-located joins, broadcast joins and repartition joins. Implement deterministic network-byte accounting, plan explanations, alternative plan comparison and execution correctness checks against a centralized reference result.

Integrate the actual BankDDS v0.6 partition map where appropriate. Do not claim production distributed snapshot isolation, consensus-backed metadata or actual network execution unless implemented and tested. Distinguish modeled costs from measured execution results. Add meaningful tests for query correctness, skew, routing, join strategies, aggregation and failure handling. Execute the complete inherited and new regression suite.

Include internal architecture diagrams, mathematical models, SQL examples, Python and C# examples, execution-plan forensics, enterprise banking case studies, practical laboratories, production observability, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 02–20, 25–27 and 45–50 without unnecessary repetition. Follow our established 16-section learning standard. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 51&#x20;

## **Lesson 50 deliverables**

**BankDDS v0.6 — Complete package**

24 files, including all inherited modules, sharding implementation, documentation and tests

**Partitioning and sharding implementation**

Deterministic routing, rendezvous placement, ownership epochs, migration and workload metrics

**Sharding regression tests**

15 new executable tests

**Complete regression evidence**

79 tests passed in 0.996 seconds — actual execution

**Lesson 50 completed. BankDDS v0.6 is ready as the educational implementation baseline for Lesson 51 — Distributed Query Optimizer.**
