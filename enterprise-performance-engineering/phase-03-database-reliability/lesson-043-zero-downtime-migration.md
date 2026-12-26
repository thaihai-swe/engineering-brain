# **Lesson 43 — Zero-Downtime Database Migration**

**Phase 03 — Database Reliability Engineering (DBRE)**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

Master curriculum progress

# **43 / 104**

41.3% curriculum coverage

Phase 03 progress

# **11 / 12**

91.7% phase coverage

Previous lesson

**42 — Database Chaos Engineering**

Implementation milestone

**BankDBRE v0.10 → v0.11**

Senior / Principal Engineer level · No knowledge assessment

In Lesson 42, we deliberately introduced controlled failures to validate database resilience.

In Lesson 43, we investigate another major source of production incidents: **intentional database changes**.

Database migrations are particularly challenging because they must coordinate persistent data, concurrent transactions, application versions, replication, infrastructure capacity and business correctness.

A successful migration is not simply one that executes its DDL successfully. It must preserve the database's operational and financial guarantees throughout the entire transition.

Our target technology stack is SQL Server 2022/2025, PostgreSQL 17/18, MySQL 8.4 LTS with InnoDB, C#/.NET, Python and Azure.

## **Lesson structure**

| Section | Engineering domain                          |
| ------- | ------------------------------------------- |
| 01      | Database migration fundamentals             |
| 02      | Mathematical foundations                    |
| 03      | Migration architecture and expand-contract  |
| 04      | Database engine migration internals         |
| 05      | Cross-platform online migration engineering |
| 06      | Source-code investigation                   |
| 07      | BankDBRE v0.11 implementation               |
| 08      | Performance and capacity engineering        |
| 09      | Migration observability                     |
| 10      | Failure scenarios and recovery runbooks     |
| 11      | Advanced migration optimization             |
| 12      | Enterprise banking migration scenarios      |
| 13      | Controlled practical laboratories           |
| 14      | Production readiness and governance         |
| 15      | Engineering decision matrices and ADR       |
| 16      | References, conclusions and next lesson     |

# **01 — Database migration fundamentals**

## **1.1 What is a database migration?**

A database migration is a controlled transition from one database state, schema, configuration, engine version, physical location or architecture to another.

The migration must preserve all required properties of the original system while introducing the intended changes.

These properties include:

- Data completeness and integrity.
- Transactional correctness and durability.
- Application compatibility.
- Availability and latency objectives.
- Security and access controls.
- Auditability and regulatory evidence.
- Recoverability.

Unlike stateless application deployment, database migration involves persistent state that may be modified continuously while the migration is running.

## **1.2 Migration taxonomy**

| Migration category       | Example                                               |
| ------------------------ | ----------------------------------------------------- |
| Schema evolution         | Add a nullable column                                 |
| Index evolution          | Replace an existing index                             |
| Constraint evolution     | Introduce a foreign key                               |
| Data transformation      | Convert an integer amount to a decimal representation |
| Table restructuring      | Split a large customer table                          |
| Physical migration       | Move data to new storage                              |
| Partition migration      | Reorganize transaction history                        |
| Version upgrade          | PostgreSQL major-version upgrade                      |
| Infrastructure migration | SQL Server VM to Azure SQL MI                         |
| Cross-engine migration   | SQL Server to PostgreSQL                              |
| Architectural migration  | Monolithic database to domain-owned databases         |
| Regional migration       | Move authoritative processing to another region       |

Different migration categories require different consistency, locking and recovery strategies.

## **1.3 Zero downtime versus near-zero downtime**

**Zero-downtime migration** means the defined consumer-facing service continues meeting its availability contract throughout the migration.

**Near-zero-downtime migration** permits a short, explicitly bounded interruption, typically during final cutover.

Neither term necessarily means that every individual database operation is instantaneous.

| Property                                 | Offline    | Near-zero downtime | Zero downtime     |
| ---------------------------------------- | ---------- | ------------------ | ----------------- |
| Application available during copy        | No         | Yes                | Yes               |
| Concurrent writes during synchronization | Usually no | Yes                | Yes               |
| Final write interruption                 | Long       | Short              | Hidden or avoided |
| Operational complexity                   | Low        | High               | Very high         |
| Compatibility requirements               | Moderate   | High               | Very high         |
| Rollback complexity                      | Moderate   | High               | Very high         |

A migration may temporarily queue writes during cutover without violating the application SLO, provided the queue is durable where necessary and the latency contract is still satisfied.

However, returning a successful payment acknowledgement before the payment meets its durability contract is not an acceptable way to hide downtime.

## **1.4 The fundamental migration problem**

While the source is being copied, it continues to change.

Therefore, the migration must establish:

1. A consistent initial data boundary.
2. A complete stream of subsequent changes.
3. Correct transformation and application of those changes.
4. A final authoritative cutover boundary.
5. Exclusive ownership of new writes.

## **1.5 Safety versus liveness**

Migration correctness can be divided into two classes of properties.

| Property | Meaning                            |
| -------- | ---------------------------------- |
| Safety   | Nothing incorrect happens          |
| Liveness | The migration eventually completes |

Safety examples include no missing acknowledged payments, no duplicate ledger postings and no conflicting authoritative writers.

Liveness examples include backfill progress, eventual CDC catch-up and eventual cutover.

A migration that cannot catch up has a liveness problem. A migration that promotes an incomplete target has a safety problem.

For financial systems, sacrificing liveness temporarily is generally preferable to violating financial safety.

## **1.6 Schema compatibility**

Consider an application deployed across 20 instances using rolling deployment.

At some point, old and new application versions will coexist.

| Application              | Old schema           | Expanded schema        | Contracted schema        |
| ------------------------ | -------------------- | ---------------------- | ------------------------ |
| Old application          | Compatible           | Must remain compatible | Potentially incompatible |
| Transitional application | Depends on design    | Compatible             | Depends on design        |
| New application          | Usually incompatible | Compatible             | Compatible               |

A migration must explicitly support the application versions that can coexist during deployment and rollback.

## **1.7 Migration invariants**

Let \\(W(t)\\) be the set of authoritative writable databases at time \\(t\\).

For a single-writer architecture:

\\[ |W(t)|\leq1 \\]

Let \\(A\\) represent acknowledged operations before the final cutover boundary, and \\(R\\) represent the operations present on the target.

For zero acknowledged transaction loss:

\\[ A\setminus R=\varnothing \\]

For a deterministic transformation \\(F\\), source state \\(S\\) and target state \\(T\\) at a common logical boundary:

\\[ T=F(S) \\]

These properties must be supported by independent evidence rather than inferred solely from successful migration commands.

# **02 — Mathematical foundations**

## **2.1 Initial data copy duration**

For source data size \\(D\\) and effective copy throughput \\(C\\):

\\[ T\_{\text{copy}}=\frac{D}{C} \\]

For an 8 TB database copied at 250 MB/s, using decimal units:

\\[ T\_{\text{copy}}= \frac{8,000,000}{250} =32,000s \\]

Approximately **8 hours 53 minutes**.

Effective throughput is constrained by the slowest stage:

\\[ C=\min(C\_{\text{read}},C\_{\text{network}}, C\_{\text{transform}},C\_{\text{write}}) \\]

Compression, indexing, logging and protocol overhead must be accounted for when estimating these capacities.

## **2.2 Change accumulation during initial copy**

Suppose the source generates changes at 40 MB/s throughout the copy.

If no incremental changes are applied until the initial copy completes:

\\[ B=gT\_{\text{copy}} \\]

\\[ B=40\times32,000 =1,280,000\text{ MB} \\]

Approximately **1.28 TB of accumulated changes**.

This is why migration capacity planning must include retained transaction logs, WAL, binary logs or CDC staging storage.

## **2.3 CDC catch-up**

Let:

- \\(g\\): ongoing source change generation rate.
- \\(a\\): target change application rate.
- \\(B\\): outstanding change backlog.

Then:

\\[ T\_{\text{catchup}}=\frac{B}{a-g} \\]

For the previous 1.28 TB backlog and an apply rate of 100 MB/s:

\\[ T\_{\text{catchup}} =\frac{1,280,000}{100-40} \approx21,333s \\]

Approximately 5 hours 56 minutes.

Total initial copy and sequential catch-up time is approximately 14 hours 49 minutes.

This assumes constant rates and no overlap between the copy and apply phases.

### **Migration capacity simulator**

Source data size

8 TB

Effective copy throughput

250 MB/s

Source change generation

40 MB/s

Target apply capacity

100 MB/s

Initial copy

# **8.89 h**

Accumulated changes

# **1.28 TB**

Catch-up duration

# **5.93 h**

Total migration time

# **14.81 h**

Reset modelIllustrative constant-rate model with sequential copy and CDC application, not an actual database benchmark.

## **2.4 Migration convergence**

A migration is convergent only when its effective apply capacity can exceed the source change generation rate over a sufficient period.

Apply 100 MB/sApply 40 MB/sApply 20 MB/s

0 GB500 GB1K GB1.5K GB2K GB0123456

If the migration cannot converge, extending the migration window alone will not solve the problem.

The engineering choices are to increase target apply capacity, reduce source write demand, improve the transformation pipeline or redesign the migration.

## **2.5 Final cutover duration**

A simplified sequential model:

\\[ T\_{\text{cutover}}= T\_{\text{fence}}+ T\_{\text{drain}}+ T\_{\text{sync}}+ T\_{\text{validate}}+ T\_{\text{route}}+ T\_{\text{probe}} \\]

| Stage                          | Illustrative duration |
| ------------------------------ | --------------------- |
| Establish write fence          | 2 s                   |
| Resolve in-flight transactions | 5 s                   |
| Apply final changes            | 4 s                   |
| Validate final boundary        | 3 s                   |
| Switch routing                 | 2 s                   |
| Validate new writer            | 4 s                   |
| **Total**                      | **20 s**              |

Full-table validation should normally occur before the final cutover, with incremental validation covering changes since the last verified boundary.

Scanning several terabytes of data while writes are fenced is rarely compatible with a near-zero-downtime objective.

## **2.6 Log retention budget**

For maximum change generation rate \\(g\_{\max}\\), migration retention period \\(T\\) and safety factor \\(s\\):

\\[ L\_{\text{required}}=g\_{\max}Ts \\]

At 80 MB/s for 12 hours with 30% additional headroom:

\\[ L\_{\text{required}} =80\times43,200\times1.3 =4,492,800\text{ MB} \\]

Approximately **4.49 TB**.

This is a simplified retention estimate, not a guarantee of actual SQL Server log, PostgreSQL WAL or MySQL binlog storage requirements.

## **2.7 Backfill throughput and chunk sizing**

For \\(N\\) rows, chunk size \\(K\\), per-chunk overhead \\(h\\) and processing rate \\(r\\):

\\[ T\approx\frac{N}{r}+ \left\lceil\frac{N}{K}\right\rceil h \\]

For 100 million rows, processing capacity of 20,000 rows/s and 50 ms per-chunk overhead:

| Chunk size | Number of chunks | Estimated duration |
| ---------- | ---------------- | ------------------ |
| 100        | 1,000,000        | 15.28 h            |
| 1,000      | 100,000          | 2.78 h             |
| 10,000     | 10,000           | 1.53 h             |
| 100,000    | 1,000            | 1.40 h             |

Larger chunks reduce coordination overhead but increase transaction duration, lock exposure, rollback cost and replication bursts.

The optimal chunk size is workload-dependent.

# **03 — Migration architecture and expand-contract**

## **3.1 Enterprise migration architecture**

A reliable migration platform separates the control plane, data movement plane, validation plane and application traffic plane.

### **Component responsibilities**

| Component             | Responsibility                         |
| --------------------- | -------------------------------------- |
| Migration catalog     | Versioned migration specifications     |
| Policy engine         | Risk assessment and approval           |
| Orchestrator          | State transitions and action execution |
| Snapshot reader       | Consistent initial data extraction     |
| Backfill workers      | Bounded, restartable data movement     |
| CDC reader            | Capture committed source changes       |
| Transformation engine | Deterministic schema/data conversion   |
| Apply workers         | Ordered and idempotent target updates  |
| Checkpoint store      | Durable progress tracking              |
| Validation engine     | Source-target equivalence              |
| Traffic controller    | Read and write routing                 |
| Fencing mechanism     | Exclusive write authority              |
| Incident integration  | Abort, containment and recovery        |
| Evidence repository   | Audit and migration evidence           |

## **3.2 Expand-contract pattern**

The expand-contract pattern, also known as parallel change, decomposes a breaking schema change into multiple compatible deployments.

The central principle is to separate introducing a new representation from removing the old one.

### **Example: Renaming a banking reference column**

Original schema:

```sql
CREATE TABLE payments (
    payment_id BIGINT PRIMARY KEY,
    reference_number VARCHAR(64) NOT NULL
);
```

Desired schema:

```sql
CREATE TABLE payments (
    payment_id BIGINT PRIMARY KEY,
    external_reference VARCHAR(64) NOT NULL
);
```

Directly renaming the column may break old application instances, stored procedures, reports, ORM mappings and integration consumers.

Instead, introduce the new column:

```sql
ALTER TABLE payments
ADD external_reference VARCHAR(64) NULL;
```

Deploy a compatibility version of the application that writes both representations in the same database transaction.

Backfill historical rows, validate equivalence, switch readers to the new representation, and remove the old column only after all old consumers have been retired.

## **3.3 Compatibility deployment matrix**

| Release | Reads                        | Writes    | Schema requirement |
| ------- | ---------------------------- | --------- | ------------------ |
| V1      | Old                          | Old       | Old column         |
| V2      | Old                          | Old + new | Both columns       |
| V3      | New with controlled fallback | Old + new | Both columns       |
| V4      | New                          | New       | New column         |
| V5      | New                          | New       | Contracted schema  |

Important: during a rolling deployment from V1 to V2, V1 instances can still modify only the old column.

Therefore, do not treat the new column as authoritative until those writers are eliminated or their changes are captured through another synchronization mechanism.

Possible mechanisms include transactional triggers, CDC-based repair or a final reconciliation pass after all old writers have been retired.

## **3.4 Dual writes within one database**

When both representations reside in the same database, they can be updated atomically.

```sql
UPDATE payments
SET
    reference_number = @reference,
    external_reference = @reference
WHERE payment_id = @payment_id;
```

This is much safer than independently updating two databases.

However, every write path must participate:

| Write path             | Compatibility requirement   |
| ---------------------- | --------------------------- |
| Application API        | Update both representations |
| Batch processing       | Update both representations |
| Stored procedures      | Updated or mediated         |
| Administrative scripts | Restricted and validated    |
| Integration consumers  | Compatible                  |
| Data correction jobs   | Compatible                  |

A single forgotten legacy writer can invalidate the migration.

## **3.5 Dual writes across databases**

Consider:

```plaintext
Application
    ├── Write source database
    └── Write target database
```

Possible outcomes:

| Source write | Target write | Result                          |
| ------------ | ------------ | ------------------------------- |
| Success      | Success      | Consistent                      |
| Success      | Failure      | Target missing data             |
| Failure      | Success      | Target contains unintended data |
| Unknown      | Success      | Requires reconciliation         |
| Success      | Unknown      | Requires reconciliation         |

Independent dual writes do not provide atomicity.

A better default architecture is:

\#chatgpt-mermaid-\_r_8in\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8in\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8in\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8in\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8in\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8in\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8in\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8in\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8in\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8in\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8in\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8in\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8in\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8in\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8in\_ p{margin:0;}#chatgpt-mermaid-\_r_8in\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8in\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8in\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8in\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8in\_ .label text,#chatgpt-mermaid-\_r_8in\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8in\_ .node rect,#chatgpt-mermaid-\_r_8in\_ .node circle,#chatgpt-mermaid-\_r_8in\_ .node ellipse,#chatgpt-mermaid-\_r_8in\_ .node polygon,#chatgpt-mermaid-\_r_8in\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8in\_ .rough-node .label text,#chatgpt-mermaid-\_r_8in\_ .node .label text,#chatgpt-mermaid-\_r_8in\_ .image-shape .label,#chatgpt-mermaid-\_r_8in\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8in\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8in\_ .rough-node .label,#chatgpt-mermaid-\_r_8in\_ .node .label,#chatgpt-mermaid-\_r_8in\_ .image-shape .label,#chatgpt-mermaid-\_r_8in\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8in\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8in\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8in\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8in\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8in\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8in\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8in\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8in\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8in\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8in\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8in\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8in\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8in\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8in\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8in\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8in\_ .icon-shape,#chatgpt-mermaid-\_r_8in\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8in\_ .icon-shape p,#chatgpt-mermaid-\_r_8in\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8in\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8in\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8in\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8in\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8in\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8in\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8in\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8in\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8in\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8in\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8in\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8in\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8in\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8in\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8in\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8in\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8in\_ .node rect,#chatgpt-mermaid-\_r_8in\_ .node circle,#chatgpt-mermaid-\_r_8in\_ .node ellipse,#chatgpt-mermaid-\_r_8in\_ .node polygon,#chatgpt-mermaid-\_r_8in\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8in\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8in\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8in\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8in\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8in\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationSource transactionBusiness recordsTransactional outboxCDC or message relayIdempotent target consumerTarget database

The business record and outbox event are committed together. The target consumer applies changes asynchronously with appropriate deduplication and ordering.

This still requires lag management, failure recovery and reconciliation. It does not provide immediate cross-database consistency.

## **3.6 Shadow table migration**

A shadow table is a new physical table constructed alongside the existing table.

Shadow tables are useful for changes requiring a physical table rewrite.

Their risks include duplicated storage, additional transaction logging, synchronization complexity, foreign-key dependencies, trigger behavior and cutover locking.

## **3.7 Consistent snapshot and change stream**

The correct relationship is:

\\[ S_H=F(S\_{H_0})+ \operatorname{Apply}(C\_{(H_0,H]}) \\]

Where:

- \\(S\_{H_0}\\) is a consistent source snapshot at boundary \\(H_0\\).
- \\(F\\) is the intended transformation.
- \\(C\_{(H_0,H]}\\) is the complete committed change stream after that boundary.

The snapshot and change-stream starting position must be coordinated using the engine's supported consistency mechanisms.

Taking an arbitrary snapshot and independently recording a log position can create a gap or an overlap that is not safely resolvable.

## **3.8 High-water marks**

| Engine             | Relevant progress representation                |
| ------------------ | ----------------------------------------------- |
| SQL Server         | LSN and CDC ordering metadata                   |
| PostgreSQL         | WAL LSN and logical replication origin progress |
| MySQL              | Binary log file/position or GTID set            |
| Application outbox | Committed event sequence or partition offsets   |
| BankDBRE simulator | Contiguous integer positions                    |

Do not treat these representations as interchangeable.

MySQL GTIDs represent transaction identities and sets. SQL Server LSNs are structured log positions. PostgreSQL LSN arithmetic measures WAL byte-position differences within an appropriate history.

## **3.9 Migration state machine**

\#chatgpt-mermaid-\_r_8j0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8j0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8j0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8j0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8j0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8j0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8j0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8j0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8j0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8j0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8j0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8j0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8j0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8j0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8j0\_ p{margin:0;}#chatgpt-mermaid-\_r_8j0\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8j0\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_8j0\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_8j0\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8j0\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8j0\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_8j0\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_8j0\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_8j0\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_8j0\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8j0\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_8j0\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_8j0\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_8j0\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8j0\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8j0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8j0\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8j0\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8j0\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_8j0\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8j0\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8j0\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_8j0\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_8j0\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8j0\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8j0\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8j0\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8j0\_ .cluster-label,#chatgpt-mermaid-\_r_8j0\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8j0\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_8j0\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8j0\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_8j0\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_8j0\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8j0\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_8j0\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_8j0\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8j0\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_8j0\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_8j0\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_8j0\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8j0\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8j0\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_8j0\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_8j0\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_8j0\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_8j0\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8j0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8j0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8j0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8j0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8j0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8j0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8j0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8j0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}DraftApprovedPreflightSnapshotBackfillSynchronizingValidatingReadyFencingFinalSyncFinalValidationCutoverObservingCompletedAbortedIncidentRollForwardSource can safely resumeOutcome uncertainNew writes exist

The most important boundary is the transfer of write authority.

Before that boundary, the target can often be discarded and rebuilt.

After that boundary, rollback requires preserving all newly committed target transactions.

# **04 — Database engine migration internals**

## **4.1 DDL is not one uniform operation**

A schema change can involve multiple internal operations:

```plaintext
Parse DDL
    → Resolve object dependencies
    → Acquire schema/metadata locks
    → Validate existing records
    → Allocate physical structures
    → Scan or rewrite data
    → Build indexes
    → Synchronize concurrent modifications
    → Publish metadata
    → Release locks
```

Different database engines optimize different parts of this process.

A metadata-only change can still block while waiting to acquire a metadata lock.

An online operation can still require brief exclusive locks.

## **4.2 Physical cost categories**

| Category            | Typical cost                              |
| ------------------- | ----------------------------------------- |
| Metadata-only       | Catalog modification                      |
| Validation-only     | Scan existing data                        |
| Index build         | Scan, sort and index construction         |
| Table rewrite       | Read and rewrite most or all rows         |
| Shadow copy         | Duplicate table plus change capture       |
| Cross-database copy | Network, serialization and target logging |

Before approving a migration, classify the operation's expected physical cost.

## **4.3 SQL Server schema locking**

SQL Server uses schema stability and schema modification locks.

| Lock    | Purpose                                                   |
| ------- | --------------------------------------------------------- |
| `Sch-S` | Protect schema stability during compilation and execution |
| `Sch-M` | Protect schema modification                               |

A `Sch-M` lock conflicts with concurrent schema stability access.

Even queries using `NOLOCK` can acquire schema stability locks and therefore interact with schema modification operations.

### **Blocking chain during DDL**

The DDL may require only milliseconds to execute once its lock is granted, yet cause a significant availability incident while waiting.

### **SQL Server lock diagnostics**

```sql
SELECT
    r.session_id,
    r.status,
    r.command,
    r.blocking_session_id,
    r.wait_type,
    r.wait_time,
    r.wait_resource,
    r.total_elapsed_time,
    t.text
FROM sys.dm_exec_requests AS r
OUTER APPLY sys.dm_exec_sql_text(r.sql_handle) AS t
WHERE r.session_id <> @@SPID
ORDER BY r.total_elapsed_time DESC;
```

Inspect lock ownership:

```sql
SELECT
    request_session_id,
    resource_type,
    resource_description,
    request_mode,
    request_status
FROM sys.dm_tran_locks
WHERE request_mode IN ('Sch-S', 'Sch-M');
```

## **4.4 SQL Server transactional DDL**

Many SQL Server DDL operations participate in explicit transactions.

```sql
BEGIN TRANSACTION;

ALTER TABLE dbo.Payments
ADD ExternalReference VARCHAR(64) NULL;

-- Additional controlled schema changes

COMMIT TRANSACTION;
```

Transactional DDL provides atomicity for supported operations, but holding the transaction open can prolong schema locks and log retention.

Do not wrap an entire multi-hour migration in one transaction simply to make rollback possible.

## **4.5 SQL Server online index operations**

Conceptually, an online index build has three phases.

Example:

```sql
CREATE INDEX IX_Payments_Account_Created
ON dbo.Payments(AccountId, CreatedAt)
INCLUDE (Amount, CurrencyCode)
WITH (
    ONLINE = ON,
    MAXDOP = 2
);
```

Online operations can still generate substantial CPU, I/O, transaction log and temporary-storage demand.

Feature availability depends on SQL Server edition, version, index type and operation.

## **4.6 SQL Server resumable index operations**

For supported online index operations:

```sql
ALTER INDEX IX_Payments_Account_Created
ON dbo.Payments
REBUILD WITH (
    ONLINE = ON,
    RESUMABLE = ON,
    MAX_DURATION = 30 MINUTES,
    MAXDOP = 2
);
```

Inspect progress:

```sql
SELECT
    name,
    state_desc,
    percent_complete,
    start_time,
    last_pause_time,
    total_execution_time,
    page_count
FROM sys.index_resumable_operations;
```

Pause:

```sql
ALTER INDEX IX_Payments_Account_Created
ON dbo.Payments PAUSE;
```

Resume:

```sql
ALTER INDEX IX_Payments_Account_Created
ON dbo.Payments
RESUME WITH (
    MAX_DURATION = 30 MINUTES,
    MAXDOP = 2
);
```

Abort:

```sql
ALTER INDEX IX_Payments_Account_Created
ON dbo.Payments ABORT;
```

A paused operation can retain allocated structures and impose continuing resource costs. Pausing is not equivalent to fully removing the operation.

## **4.7 SQL Server low-priority locking**

For a supported online index rebuild:

```sql
ALTER INDEX IX_Payments_Account_Created
ON dbo.Payments
REBUILD WITH (
    ONLINE = ON (
        WAIT_AT_LOW_PRIORITY (
            MAX_DURATION = 5 MINUTES,
            ABORT_AFTER_WAIT = SELF
        )
    ),
    MAXDOP = 2
);
```

| Option     | Behavior after configured low-priority wait                   |
| ---------- | ------------------------------------------------------------- |
| `NONE`     | Continue with normal-priority waiting                         |
| `SELF`     | Abort the waiting operation                                   |
| `BLOCKERS` | Terminate blocking user transactions, subject to requirements |

For automated maintenance and migration, `SELF` is generally the safer starting policy.

Terminating blockers can trigger expensive rollbacks and business transaction failures.

## **4.8 PostgreSQL DDL locking**

PostgreSQL provides several table-level lock modes.

| Lock mode                | Relevant behavior                              |
| ------------------------ | ---------------------------------------------- |
| `ACCESS SHARE`           | Ordinary reads                                 |
| `ROW EXCLUSIVE`          | Ordinary data modifications                    |
| `SHARE UPDATE EXCLUSIVE` | Selected maintenance and concurrent operations |
| `SHARE`                  | Blocks ordinary concurrent writes              |
| `ACCESS EXCLUSIVE`       | Conflicts with all table-level lock modes      |

Many `ALTER TABLE` operations require `ACCESS EXCLUSIVE`, even if the actual metadata change is fast.

Use bounded lock acquisition for planned migrations:

```sql
BEGIN;

SET LOCAL lock_timeout = '2s';
SET LOCAL statement_timeout = '30s';

ALTER TABLE payments
ADD COLUMN external_reference VARCHAR(64);

COMMIT;
```

If lock acquisition fails, investigate the blocker and retry through a controlled migration policy.

Do not create a tight DDL retry loop.

## **4.9 PostgreSQL metadata-only changes**

Modern PostgreSQL versions can avoid a physical table rewrite for certain column additions with nonvolatile defaults.

```sql
ALTER TABLE payments
ADD COLUMN migration_version INTEGER DEFAULT 1;
```

The engine can represent the default for pre-existing tuples through catalog metadata rather than rewriting every row immediately.

However:

- Lock acquisition is still required.
- Volatile default expressions can require a rewrite.
- Other type conversions may require a rewrite.
- Application compatibility remains a separate concern.

## **4.10 PostgreSQL concurrent index construction**

```sql
CREATE INDEX CONCURRENTLY
    ix_payments_account_created
ON payments(account_id, created_at);
```

A concurrent index build uses multiple phases and scans to account for transactions modifying the table while the index is being constructed.

Conceptually:

```plaintext
Register index metadata
    → Wait for relevant transactions
    → Initial table scan
    → Additional validation scan
    → Wait for relevant old snapshots
    → Mark index valid
```

Important restrictions include:

| Property          | Behavior                                            |
| ----------------- | --------------------------------------------------- |
| Ordinary DML      | Generally permitted                                 |
| Transaction block | Cannot execute inside an explicit transaction block |
| Table scans       | Multiple phases/scans                               |
| Old transactions  | Can delay completion                                |
| Failure           | May leave an invalid index                          |
| Resource cost     | Can exceed a conventional build                     |

Inspect progress:

```sql
SELECT
    pid,
    relid::regclass AS table_name,
    index_relid::regclass AS index_name,
    phase,
    lockers_total,
    lockers_done,
    blocks_total,
    blocks_done,
    tuples_total,
    tuples_done
FROM pg_stat_progress_create_index;
```

Inspect index validity:

```sql
SELECT
    c.relname AS index_name,
    i.indisvalid,
    i.indisready,
    i.indislive
FROM pg_index AS i
JOIN pg_class AS c
    ON c.oid = i.indexrelid
WHERE i.indrelid = 'payments'::regclass;
```

An invalid index must be investigated and cleaned up or rebuilt using an appropriate supported procedure.

## **4.11 PostgreSQL NOT VALID constraints**

Adding a constraint to a large table can be separated from validating historical rows.

```sql
ALTER TABLE payments
ADD CONSTRAINT ck_payments_positive_amount
CHECK (amount_units > 0)
NOT VALID;
```

New or modified rows are subject to the constraint, while existing rows have not yet been fully validated.

Validate separately:

```sql
ALTER TABLE payments
VALIDATE CONSTRAINT ck_payments_positive_amount;
```

This pattern also applies to supported foreign-key constraints.

Validation generally uses a less disruptive locking strategy than performing the entire operation under the strongest lock, although it still requires a scan and can interact with other maintenance operations.

## **4.12 PostgreSQL staged NOT NULL migration**

A useful pattern on supported versions:

```sql
ALTER TABLE payments
ADD CONSTRAINT ck_external_reference_present
CHECK (external_reference IS NOT NULL)
NOT VALID;
```

After the backfill:

```sql
ALTER TABLE payments
VALIDATE CONSTRAINT ck_external_reference_present;
```

Then:

```sql
ALTER TABLE payments
ALTER COLUMN external_reference SET NOT NULL;
```

A validated check constraint that proves non-nullability can allow PostgreSQL to avoid a redundant full-table scan during `SET NOT NULL`.

The final operation still requires its applicable table lock.

## **4.13 MySQL InnoDB online DDL algorithms**

MySQL distinguishes three principal DDL algorithms.

| Algorithm | Description                        | Potential cost               |
| --------- | ---------------------------------- | ---------------------------- |
| `INSTANT` | Primarily metadata change          | Low physical data movement   |
| `INPLACE` | Engine-managed operation           | May rebuild table or indexes |
| `COPY`    | Copy table into new representation | High I/O and storage cost    |

`INPLACE` does not necessarily mean that no table rebuild occurs.

`INSTANT` does not mean that no metadata lock is required.

### **Explicit algorithm selection**

```sql
ALTER TABLE payments
ADD COLUMN external_reference VARCHAR(64),
ALGORITHM=INSTANT;
```

If the requested operation cannot use the specified algorithm, it should fail rather than silently choosing an expensive alternative.

For supported online index creation:

```sql
ALTER TABLE payments
ADD INDEX ix_payments_account_created (
    account_id,
    created_at
),
ALGORITHM=INPLACE,
LOCK=NONE;
```

The exact supported algorithm and lock combination depends on the operation, table structure and MySQL version.

## **4.14 MySQL metadata locking**

MySQL metadata locks protect database object definitions.

A long-running transaction that has accessed a table can retain metadata locks until the transaction ends.

An incoming DDL operation may wait for an exclusive metadata lock, and subsequent requests may queue behind it.

Inspect metadata locks:

```sql
SELECT
    OBJECT_TYPE,
    OBJECT_SCHEMA,
    OBJECT_NAME,
    LOCK_TYPE,
    LOCK_DURATION,
    LOCK_STATUS,
    OWNER_THREAD_ID
FROM performance_schema.metadata_locks
WHERE OBJECT_SCHEMA = 'banking'
  AND OBJECT_NAME = 'payments';
```

Use the `sys` schema where available:

```sql
SELECT *
FROM sys.schema_table_lock_waits;
```

Bound metadata-lock waiting in the migration session:

```sql
SET SESSION lock_wait_timeout = 5;
```

`lock_wait_timeout` and `innodb_lock_wait_timeout` control different categories of waiting.

## **4.15 MySQL atomic DDL versus transactional DDL**

MySQL 8.x provides atomic DDL for supported operations through integration of the transactional data dictionary, storage engine and binary logging.

This improves crash consistency of individual DDL operations.

However, many MySQL DDL statements cause implicit commits.

Therefore:

```sql
START TRANSACTION;

ALTER TABLE payments
ADD COLUMN migration_flag INT;

ROLLBACK;
```

Do not assume the `ROLLBACK` reverses the schema change.

Atomic DDL is not equivalent to arbitrary user-controlled transactional DDL.

# **05 — Cross-platform online migration engineering**

## **5.1 Online DDL comparison**

| Capability                     | SQL Server                  | PostgreSQL                   | MySQL InnoDB                 |
| ------------------------------ | --------------------------- | ---------------------------- | ---------------------------- |
| Metadata-only column addition  | Supported cases             | Supported cases              | INSTANT supported cases      |
| Online index creation          | ONLINE                      | CONCURRENTLY                 | INPLACE/online               |
| Resumable index operation      | Supported operations        | No general native equivalent | No general native equivalent |
| Deferred constraint validation | Operation-specific patterns | NOT VALID                    | Limited alternatives         |
| Transactional DDL              | Many operations             | Most ordinary DDL            | Many implicit commits        |
| Metadata/schema locks          | Sch-S / Sch-M               | Table lock modes             | MDL                          |
| Native logical change capture  | CDC/replication             | Logical decoding             | Binary log                   |
| Shadow table tooling           | Custom/replication-based    | Custom/logical-based         | gh-ost/pt-osc                |

Version, edition and operation-specific restrictions must be reviewed before execution.

## **5.2 SQL Server CDC architecture**

SQL Server Change Data Capture extracts changes from the transaction log and exposes them through change tables.

\#chatgpt-mermaid-\_r_8nj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8nj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8nj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8nj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8nj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8nj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8nj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8nj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8nj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8nj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8nj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8nj\_ p{margin:0;}#chatgpt-mermaid-\_r_8nj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8nj\_ .label text,#chatgpt-mermaid-\_r_8nj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nj\_ .node rect,#chatgpt-mermaid-\_r_8nj\_ .node circle,#chatgpt-mermaid-\_r_8nj\_ .node ellipse,#chatgpt-mermaid-\_r_8nj\_ .node polygon,#chatgpt-mermaid-\_r_8nj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8nj\_ .rough-node .label text,#chatgpt-mermaid-\_r_8nj\_ .node .label text,#chatgpt-mermaid-\_r_8nj\_ .image-shape .label,#chatgpt-mermaid-\_r_8nj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8nj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8nj\_ .rough-node .label,#chatgpt-mermaid-\_r_8nj\_ .node .label,#chatgpt-mermaid-\_r_8nj\_ .image-shape .label,#chatgpt-mermaid-\_r_8nj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8nj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8nj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8nj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8nj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8nj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8nj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8nj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8nj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8nj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8nj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8nj\_ .icon-shape,#chatgpt-mermaid-\_r_8nj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8nj\_ .icon-shape p,#chatgpt-mermaid-\_r_8nj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8nj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8nj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8nj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8nj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8nj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8nj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8nj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8nj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8nj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8nj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8nj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8nj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8nj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8nj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8nj\_ .node rect,#chatgpt-mermaid-\_r_8nj\_ .node circle,#chatgpt-mermaid-\_r_8nj\_ .node ellipse,#chatgpt-mermaid-\_r_8nj\_ .node polygon,#chatgpt-mermaid-\_r_8nj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8nj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8nj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8nj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8nj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Committed sourcetransactionsTransaction logCDC capture processCDC change tablesMigration readerTarget apply transactionDurable checkpoint

Enable CDC in an isolated laboratory:

```sql
EXEC sys.sp_cdc_enable_db;
```

Enable a table:

```sql
EXEC sys.sp_cdc_enable_table
    @source_schema = N'dbo',
    @source_name = N'Payments',
    @role_name = NULL,
    @supports_net_changes = 0;
```

Example consumption boundary:

```sql
DECLARE @from_lsn BINARY(10) =
    sys.fn_cdc_get_min_lsn('dbo_Payments');

DECLARE @to_lsn BINARY(10) =
    sys.fn_cdc_get_max_lsn();

SELECT *
FROM cdc.fn_cdc_get_all_changes_dbo_Payments(
    @from_lsn,
    @to_lsn,
    'all update old'
);
```

The migration reader must correctly interpret operation types, ordering metadata and inclusive query boundaries.

A subsequent batch can use `sys.fn_cdc_increment_lsn` to advance past a fully processed LSN when appropriate.

Do not checkpoint an entire transaction boundary before all required changes at that boundary are durably applied.

### **CDC retention risk**

If the consumer checkpoint falls behind the minimum retained LSN, required changes may no longer be available.

The migration must detect the gap and stop. Silently skipping to the current minimum LSN can produce an incomplete target.

## **5.3 PostgreSQL logical replication**

Logical replication provides table-level replication using logical decoding of WAL.

Publisher:

```sql
CREATE PUBLICATION banking_migration_pub
FOR TABLE payments, ledger_entries;
```

Subscriber:

```sql
CREATE SUBSCRIPTION banking_migration_sub
CONNECTION
    'host=source-lab dbname=banking user=migration_user'
PUBLICATION banking_migration_pub
WITH (
    copy_data = true,
    enabled = true
);
```

This example assumes credentials, TLS, network access, logical WAL configuration, privileges and target schema have already been configured securely.

### **Logical replication internals**

Important limitations:

- Ordinary logical replication does not automatically replicate arbitrary DDL.
- Sequence state requires separate coordination.
- Updates and deletes require appropriate replica identity.
- Target constraints can reject replicated changes.
- Target-side triggers have replication-specific behavior.
- Replication slots can retain significant WAL.
- Large transactions can delay visible progress.

Monitor subscriptions:

```sql
SELECT
    subname,
    pid,
    received_lsn,
    latest_end_lsn,
    latest_end_time
FROM pg_stat_subscription;
```

Monitor source retention:

```sql
SELECT
    slot_name,
    active,
    restart_lsn,
    confirmed_flush_lsn,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_bytes
FROM pg_replication_slots
WHERE slot_type = 'logical';
```

Received positions alone do not prove that every required target transaction has been applied and validated.

## **5.4 MySQL binary log migration**

For a MySQL migration using row-based binary logging:

```ini
binlog_format = ROW
gtid_mode = ON
enforce_gtid_consistency = ON
```

For an appropriately configured environment, GTID-based replication helps identify executed transaction history.

```sql
SELECT @@GLOBAL.gtid_executed;
```

Determine transactions in a source GTID set not present in a target set:

```sql
SELECT GTID_SUBTRACT(
    @source_gtid_set,
    @target_gtid_set
);
```

An empty difference is useful replication evidence, but it does not independently prove transformed data equivalence or financial correctness.

Errant transactions, filtering, divergent schema and inconsistent initial snapshots still require validation.

## **5.5 gh-ost**

gh-ost is a MySQL online schema migration tool that uses binary log events rather than relying on source-table synchronization triggers.

**Original table**

Application writes

**Binary log**

Change stream

**Ghost table**

Copy + replay

Conceptual lifecycle:

1. Inspect the source table and topology.
2. Create a ghost table.
3. Apply the desired schema change.
4. Copy historical rows in chunks.
5. Consume and apply relevant binary log changes.
6. Throttle based on load and replication conditions.
7. Coordinate final table cutover.

Its advantages include controllable throttling and avoiding source synchronization triggers.

Its restrictions include supported topology, binary log configuration, suitable unique keys, foreign-key limitations and cutover requirements.

Do not assume gh-ost supports every MySQL-compatible service or every table design.

## **5.6 pt-online-schema-change**

pt-online-schema-change uses a shadow table and synchronization triggers.

\#chatgpt-mermaid-\_r_8pi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8pi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8pi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8pi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8pi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8pi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8pi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8pi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8pi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8pi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8pi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8pi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8pi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8pi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8pi\_ p{margin:0;}#chatgpt-mermaid-\_r_8pi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8pi\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8pi\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8pi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8pi\_ .label text,#chatgpt-mermaid-\_r_8pi\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8pi\_ .node rect,#chatgpt-mermaid-\_r_8pi\_ .node circle,#chatgpt-mermaid-\_r_8pi\_ .node ellipse,#chatgpt-mermaid-\_r_8pi\_ .node polygon,#chatgpt-mermaid-\_r_8pi\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8pi\_ .rough-node .label text,#chatgpt-mermaid-\_r_8pi\_ .node .label text,#chatgpt-mermaid-\_r_8pi\_ .image-shape .label,#chatgpt-mermaid-\_r_8pi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8pi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8pi\_ .rough-node .label,#chatgpt-mermaid-\_r_8pi\_ .node .label,#chatgpt-mermaid-\_r_8pi\_ .image-shape .label,#chatgpt-mermaid-\_r_8pi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8pi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8pi\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8pi\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8pi\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8pi\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8pi\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8pi\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8pi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8pi\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8pi\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8pi\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8pi\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8pi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8pi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8pi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8pi\_ .icon-shape,#chatgpt-mermaid-\_r_8pi\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8pi\_ .icon-shape p,#chatgpt-mermaid-\_r_8pi\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8pi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8pi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8pi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8pi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8pi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8pi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8pi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8pi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8pi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8pi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8pi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8pi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8pi\_ .node rect,#chatgpt-mermaid-\_r_8pi\_ .node circle,#chatgpt-mermaid-\_r_8pi\_ .node ellipse,#chatgpt-mermaid-\_r_8pi\_ .node polygon,#chatgpt-mermaid-\_r_8pi\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8pi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8pi\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8pi\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8pi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8pi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationOriginal tableINSERT UPDATE DELETEtriggersNew tableChunked historical copyValidated cutover

It can be useful when native DDL would require a disruptive table copy.

However, trigger overhead, foreign-key handling, existing triggers, replication impact and cutover locking must be assessed.

## **5.7 gh-ost versus pt-online-schema-change**

| Dimension               | gh-ost                   | pt-online-schema-change           |
| ----------------------- | ------------------------ | --------------------------------- |
| Change capture          | Binary log               | Triggers                          |
| Source trigger overhead | Avoided                  | Present                           |
| Backfill                | Chunked                  | Chunked                           |
| Throttling              | Supported                | Supported                         |
| Cutover                 | Coordinated rename       | Coordinated rename                |
| Foreign keys            | Significant restrictions | Special handling and restrictions |
| Existing triggers       | Different constraints    | Requires compatibility review     |
| Failure recovery        | Tool-specific            | Tool-specific                     |

Prefer native `INSTANT` or appropriate native online DDL when it satisfies the operational requirements.

External shadow-table tools introduce additional moving parts and should be justified by the migration's actual physical and availability constraints.

## **5.8 Cross-engine migration**

Cross-engine migration requires more than copying tables.

| Dimension         | Migration concern                    |
| ----------------- | ------------------------------------ |
| Numeric types     | Precision, scale and overflow        |
| Floating point    | Rounding and representation          |
| Text              | Encoding and collation               |
| Timestamps        | Precision and timezone semantics     |
| NULL              | Comparison and uniqueness behavior   |
| Identity columns  | Sequence and generated-key semantics |
| Transactions      | Isolation and locking differences    |
| Stored procedures | Language and behavior                |
| Triggers          | Execution order and side effects     |
| Indexes           | Supported access methods             |
| Constraints       | Enforcement semantics                |
| SQL dialect       | Query and function compatibility     |
| Security          | Users, roles and privileges          |
| Replication       | Log format and history boundaries    |

### **Representative type mapping**

| SQL Server         | PostgreSQL                         | MySQL                                   |
| ------------------ | ---------------------------------- | --------------------------------------- |
| `BIGINT`           | `bigint`                           | `BIGINT`                                |
| `DECIMAL(p,s)`     | `numeric(p,s)`                     | `DECIMAL(p,s)`                          |
| `BIT`              | `boolean`                          | `BOOLEAN` alias, typically `TINYINT(1)` |
| `UNIQUEIDENTIFIER` | `uuid`                             | `BINARY(16)` or `CHAR(36)`              |
| `DATETIME2`        | `timestamp`                        | `DATETIME`                              |
| `DATETIMEOFFSET`   | `timestamptz` with semantic review | Explicit UTC and offset strategy        |
| `NVARCHAR`         | Unicode-capable text types         | `VARCHAR` with appropriate charset      |
| `VARBINARY(MAX)`   | `bytea`                            | Appropriate BLOB type                   |
| `ROWVERSION`       | No direct equivalent               | No direct equivalent                    |

SQL Server `DATETIMEOFFSET` can preserve an original offset. PostgreSQL `timestamptz` represents an instant and does not preserve the original input offset as a separate property.

A mechanically correct type mapping can therefore still change business semantics.

## **5.9 Database engine upgrades**

| Strategy                    | Advantages                       | Limitations                            |
| --------------------------- | -------------------------------- | -------------------------------------- |
| In-place upgrade            | Lower infrastructure duplication | Greater coupling and rollback risk     |
| Backup/restore upgrade      | Familiar recovery workflow       | Potentially long outage                |
| Side-by-side upgrade        | Isolated validation              | Additional infrastructure              |
| Logical replication upgrade | Short final cutover              | Schema and feature restrictions        |
| Rolling HA upgrade          | Reduced interruption             | Supported version paths required       |
| Blue-green upgrade          | Strong pre-cutover isolation     | Synchronization and routing complexity |

Examples include PostgreSQL `pg_upgrade`, SQL Server supported rolling upgrade paths and MySQL supported replication-based upgrade paths.

Physical replication compatibility across major engine versions must not be assumed.

## **5.10 Azure migration architecture**

| Target                           | Candidate migration approaches                                         |
| -------------------------------- | ---------------------------------------------------------------------- |
| Azure SQL Database               | Supported migration services, logical data movement                    |
| Azure SQL Managed Instance       | Supported backup-based migration, log replay, MI link where applicable |
| SQL Server on Azure VM           | Backup/restore, log shipping, AG-based approaches                      |
| Azure PostgreSQL Flexible Server | Supported PostgreSQL migration service, logical replication            |
| Azure MySQL Flexible Server      | Supported migration services and replication-based approaches          |

Azure Database Migration Service and related native migration capabilities differ by source-target pair, service tier, region and current product support.

The exact current service matrix has not been live-verified in this lesson.

# **06 — Database source-code investigation**

## **6.1 Investigation objectives**

For online migration internals, investigate:

- How DDL acquires and releases locks.
- How physical table rewrites are performed.
- How concurrent index construction tracks modifications.
- How catalog changes become visible.
- How schema changes interact with transaction recovery.
- How logical replication preserves transaction boundaries.
- How failed operations leave recoverable or invalid structures.

## **6.2 PostgreSQL source map**

| Source area                                   | Investigation                              |
| --------------------------------------------- | ------------------------------------------ |
| `src/backend/commands/tablecmds.c`            | ALTER TABLE and table rewrites             |
| `src/backend/commands/indexcmds.c`            | Index creation and concurrent index phases |
| `src/backend/catalog/index.c`                 | Index metadata and build coordination      |
| `src/backend/catalog/heap.c`                  | Relation creation and catalog management   |
| `src/backend/storage/lmgr/lock.c`             | Lock manager                               |
| `src/backend/storage/lmgr/lmgr.c`             | Relation locking interfaces                |
| `src/backend/access/heap/`                    | Heap storage and tuple operations          |
| `src/backend/access/nbtree/`                  | B-tree index implementation                |
| `src/backend/replication/logical/`            | Logical decoding and apply                 |
| `src/backend/replication/logical/tablesync.c` | Initial table synchronization              |

### **Investigate ALTER TABLE**

A useful conceptual call path:

```plaintext
SQL utility statement
    → ALTER TABLE dispatch
    → Lock-level determination
    → Prepare alteration
    → Catalog modifications
    → Constraint validation or table rewrite
    → Transaction completion
```

Search a selected source release:

```bash
rg 'AlterTableGetLockLevel' src/backend
rg 'ATRewriteTables' src/backend
rg 'ATRewriteTable' src/backend
```

These symbols are investigation starting points. Their exact signatures and call paths depend on the selected release.

### **Investigate concurrent index construction**

```bash
rg 'DefineIndex' src/backend/commands
rg 'validate_index' src/backend
rg 'WaitForOlderSnapshots' src/backend
```

Focus on how the index transitions from registered metadata to a valid structure while concurrent transactions continue modifying the relation.

## **6.3 MySQL source map**

| Source area                                 | Investigation                       |
| ------------------------------------------- | ----------------------------------- |
| `sql/sql_table.cc`                          | Table DDL orchestration             |
| `sql/mdl.cc`                                | Metadata locking                    |
| `sql/dd/`                                   | Transactional data dictionary       |
| `sql/binlog.cc`                             | Binary log integration              |
| `storage/innobase/handler/handler0alter.cc` | InnoDB ALTER TABLE handling         |
| `storage/innobase/ddl/`                     | Index/table DDL machinery           |
| `storage/innobase/row/row0log.cc`           | Online DDL modification logging     |
| `storage/innobase/trx/`                     | Transaction and recovery mechanisms |

Conceptual online DDL lifecycle:

```plaintext
SQL ALTER TABLE
    → Determine supported algorithm
    → Acquire metadata locks
    → Prepare engine alteration
    → Build or modify physical structures
    → Capture concurrent modifications
    → Apply outstanding modifications
    → Commit metadata transition
```

Useful source searches:

```bash
rg 'check_if_supported_inplace_alter' .
rg 'prepare_inplace_alter_table' .
rg 'commit_inplace_alter_table' .
```

Investigate how the storage engine reports whether an operation can use an online or instant algorithm.

## **6.4 SQL Server internal investigation**

SQL Server is proprietary, so use supported diagnostics and documented architecture rather than assuming internal source-code details.

| Internal mechanism       | Evidence                           |
| ------------------------ | ---------------------------------- |
| Schema lock acquisition  | Lock DMVs and wait types           |
| Online index progress    | Resumable operation DMV            |
| Physical I/O             | File I/O statistics                |
| Transaction log pressure | Log-space DMVs                     |
| Replica impact           | HADR replica DMVs                  |
| Execution regression     | Query Store                        |
| DDL blocking             | Extended Events and request DMVs   |
| Version-store pressure   | Relevant version-store diagnostics |

No SQL Server, PostgreSQL or MySQL source checkout was inspected or compiled in this lesson. The source maps are guided investigation paths.

# **07 — Build from scratch: BankDBRE v0.11**

## **7.1 Actual implementation milestone**

## **BankDBRE v0.11**

Guarded database migration simulator

109 tests passed

Inherited tests

# **96**

New tests

# **13**

Execution time

# **0.065s**

Actual test execution. All 18 inherited Python files were verified byte-for-byte unchanged.

Download BankDBRE v0.11 — complete source code and test results

The actual `bankdbre_v10.zip` from Lesson 42 was available. I extracted it, preserved all existing Python modules and tests, added the migration implementation, executed the full regression suite and verified the resulting ZIP archive.

## **7.2 Capstone evolution**

| Version   | Lesson | Capability               |
| --------- | ------ | ------------------------ |
| v0.1      | 33     | DBRE fundamentals        |
| v0.2      | 34     | High availability        |
| v0.3      | 35     | Backup and restore       |
| v0.4      | 36     | Disaster recovery        |
| v0.5      | 37     | Replication              |
| v0.6      | 38     | Maintenance              |
| v0.7      | 39     | Capacity planning        |
| v0.8      | 40     | Observability            |
| v0.9      | 41     | Incident response        |
| v0.10     | 42     | Chaos engineering        |
| **v0.11** | **43** | **Guarded migration**    |
| v1.0      | 44     | Integrated DBRE capstone |

## **7.3 Actual package structure**

```plaintext
bankdbre_v11/
├── ha_model.py
├── backup.py
├── dr.py
├── replication.py
├── maintenance.py
├── capacity.py
├── observability.py
├── incident.py
├── chaos.py
├── migration.py                NEW
│
├── test_ha_model.py
├── test_backup.py
├── test_dr.py
├── test_replication.py
├── test_maintenance.py
├── test_capacity.py
├── test_observability.py
├── test_incident.py
├── test_chaos.py
├── test_migration.py           NEW
└── test-results.txt            UPDATED
```

## **7.4 Implementation scope**

The new implementation models a migration using an initial snapshot, ordered absolute row changes, a final cutover boundary and a financial reconciliation gate.

| Capability                            | Implementation status |
| ------------------------------------- | --------------------- |
| Independent operator/approver names   | Implemented           |
| Initial snapshot copy                 | Implemented           |
| Chunked backfill                      | Implemented           |
| Ordered change replay                 | Implemented           |
| Duplicate change detection            | Implemented           |
| Conflicting replay rejection          | Implemented           |
| Missing position detection            | Implemented           |
| Delete propagation                    | Implemented           |
| Modeled source write fence            | Implemented           |
| Final position enforcement            | Implemented           |
| Source-target state comparison        | Implemented           |
| Incident reconciliation reuse         | Implemented           |
| Pre-cutover abort                     | Implemented           |
| Blind post-cutover rollback rejection | Implemented           |
| Persistent checkpoints                | Not implemented       |
| Real database CDC                     | Not implemented       |
| Actual resource-level fencing         | Not implemented       |

## **7.5 Change representation**

The actual module defines:

```python
from dataclasses import dataclass
from incident import reconcile


@dataclass(frozen=True)
class Change:
    position: int
    key: str
    value: int | None
```

A `None` value represents a delete.

The simulator uses contiguous integer positions and absolute row values. These are intentionally simplified representations, not native database LSNs, WAL records or GTIDs.

## **7.6 Migration initialization**

```python
class Migration:
    def __init__(
        self,
        snapshot,
        boundary,
        operator,
        approver
    ):
        if (
            type(boundary) is not int
            or boundary < 0
            or not operator
            or not approver
            or operator == approver
        ):
            raise ValueError("preflight")

        self.snapshot = dict(snapshot)
        self.target = {}
        self.pending = set(snapshot)

        self.position = boundary
        self.history = {}

        self.state = "COPYING"
        self.writer = "source"
        self.final = None
```

The source snapshot is supplied by the caller.

The simulator does not independently establish snapshot consistency or acquire a real database replication boundary.

## **7.7 Chunked backfill**

The actual backfill implementation:

```python
def backfill(self, limit):
    if (
        self.state != "COPYING"
        or type(limit) is not int
        or limit < 1
    ):
        raise ValueError("backfill")

    for key in sorted(self.pending)[:limit]:
        self.target[key] = self.snapshot[key]
        self.pending.remove(key)

    if not self.pending:
        self.state = "SYNCING"
```

This model completes the initial copy before applying CDC.

That choice simplifies the ordering problem by preventing a historical snapshot row from overwriting a newer change that has already been applied.

The trade-off is potentially larger retained CDC backlog.

Sorting the remaining keys on every invocation is also inefficient for large datasets. A production backfill would use an indexed cursor, range manifest or durable work queue.

## **7.8 Ordered and idempotent change replay**

```python
def apply(self, change):
    if self.state not in ("SYNCING", "FENCED"):
        raise ValueError("state")

    if change.position in self.history:
        if self.history[change.position] != change:
            raise ValueError("divergence")
        return

    if (
        change.position != self.position + 1
        or (
            self.final is not None
            and change.position > self.final
        )
    ):
        raise ValueError("boundary")

    if change.value is None:
        self.target.pop(change.key, None)
    else:
        self.target[change.key] = change.value

    self.history[change.position] = change
    self.position = change.position
```

The algorithm distinguishes three important cases.

| Incoming change                            | Behavior          |
| ------------------------------------------ | ----------------- |
| Exact duplicate at known position          | Ignore            |
| Different payload at known position        | Reject divergence |
| Position beyond the next expected position | Reject gap        |

This prevents silent omission of required changes within the model.

It does not provide atomic multi-row transaction replay or durable exactly-once processing.

## **7.9 Write fencing**

```python
def fence(self, final, confirmed):
    if (
        self.state != "SYNCING"
        or confirmed is not True
        or type(final) is not int
        or final < self.position
    ):
        raise ValueError("fence")

    self.writer = None
    self.final = final
    self.state = "FENCED"
```

The `confirmed` parameter is a caller-supplied assertion. It does not prove that a real database has stopped accepting writes.

## **7.10 Financial reconciliation and cutover**

```python
def cutover(
    self,
    expected,
    acknowledged,
    recovered,
    settled,
    dependencies_ok
):
    if (
        self.state != "FENCED"
        or self.position != self.final
        or self.target != expected
        or dependencies_ok is not True
    ):
        raise ValueError("validation")

    if (
        not acknowledged
        or any(
            reconcile(
                acknowledged,
                recovered,
                settled
            ).values()
        )
    ):
        raise ValueError("reconciliation")

    self.writer = "target"
    self.state = "CUTOVER"
```

This reuses the actual reconciliation implementation from Lesson 41.

It rejects:

- Missing acknowledged operations.
- Unresolved recovered operations.
- Payload mismatches.
- Externally settled operations absent from recovery.
- Empty acknowledged evidence.
- Target state mismatch.
- Incomplete final replay.
- Unhealthy supplied dependency status.

Rejecting empty evidence prevents one simple form of vacuous validation. It does not prove that the supplied evidence is complete.

## **7.11 Abort versus roll-forward**

```python
def abort(self):
    if self.state not in (
        "COPYING",
        "SYNCING",
        "FENCED"
    ):
        raise ValueError("roll forward required")

    self.writer = "source"
    self.state = "ABORTED"
```

The simulator allows abort before target promotion.

It rejects blind rollback after cutover because newly committed target transactions may not exist on the source.

In production, even pre-cutover source reactivation requires verification that target write authority has not been granted and that source dependencies remain healthy.

## **7.12 Example migration execution**

```python
from migration import Migration, Change

migration = Migration(
    snapshot={
        "account-A": 10000,
        "account-B": 20000
    },
    boundary=100,
    operator="migration-operator",
    approver="independent-reviewer"
)

migration.backfill(1)
migration.backfill(1)

migration.apply(
    Change(101, "account-A", 9000)
)

migration.apply(
    Change(102, "account-B", 21000)
)

migration.fence(
    final=102,
    confirmed=True
)

migration.cutover(
    expected={
        "account-A": 9000,
        "account-B": 21000
    },
    acknowledged={
        "PAY-001": "payload-hash"
    },
    recovered={
        "PAY-001": "payload-hash"
    },
    settled=["PAY-001"],
    dependencies_ok=True
)

print(migration.state)
print(migration.writer)
print(migration.target)
```

Expected result:

```plaintext
CUTOVER
target
{'account-A': 9000, 'account-B': 21000}
```

This is an illustrative invocation of the implemented module.

The two account changes are modeled independently; the simulator does not enforce that they constitute one atomic financial transaction.

## **7.13 Actual regression test execution**

The complete package was tested using:

```bash
python -m unittest -v
```

Actual output:

```plaintext
----------------------------------------------------------------------
Ran 109 tests in 0.065s

OK
```

New tests:

| Test                     | Actual result |
| ------------------------ | ------------- |
| `test_chunks`            | PASS          |
| `test_approval`          | PASS          |
| `test_copy_gate`         | PASS          |
| `test_replay`            | PASS          |
| `test_gap`               | PASS          |
| `test_divergence`        | PASS          |
| `test_fence`             | PASS          |
| `test_final_boundary`    | PASS          |
| `test_beyond_fence`      | PASS          |
| `test_mismatch`          | PASS          |
| `test_reconciliation`    | PASS          |
| `test_abort`             | PASS          |
| `test_no_blind_rollback` | PASS          |

All 96 inherited tests also passed.

Additional verification:

```plaintext
Unchanged inherited Python files: 18
ZIP archive integrity: PASS
```

## **7.14 Implementation limitations**

| Limitation                          | Required production capability            |
| ----------------------------------- | ----------------------------------------- |
| In-memory snapshot                  | Consistent engine-backed snapshot         |
| In-memory checkpoint                | Durable transactional checkpoint          |
| Single-row changes                  | Atomic multi-row transaction envelopes    |
| Integer positions                   | Native history-aware LSN/GTID adapters    |
| Caller-supplied expected state      | Independent source-target validation      |
| Caller-supplied reconciliation maps | Independent financial evidence collection |
| Boolean fencing assertion           | Resource-enforced fencing                 |
| String actor identities             | Authenticated approval workflow           |
| No concurrency                      | Thread/process/distributed coordination   |
| No durable action journal           | Crash-recoverable orchestration           |
| No target write simulation          | Post-cutover transaction handling         |
| No reverse replication              | Controlled rollback after new writes      |
| No real migration telemetry         | Instrumented adapters and dashboards      |
| No bounded-memory copy              | Streaming and partitioned processing      |

The implementation is an educational migration state machine. It is not a production database migration tool.

# **08 — Performance and capacity engineering**

## **8.1 Migration resource amplification**

Migration introduces additional work into the existing production workload.

Business workload

Migration workload

Illustrative resource budget, not measured utilization.

Migration must be constrained by the most saturated relevant resource, not merely CPU utilization.

## **8.2 Resource budget model**

For resource \\(i\\):

\\[ M_i\leq C_iU_i-P_i-R_i \\]

Where:

- \\(M_i\\): migration resource budget.
- \\(C_i\\): total capacity.
- \\(U_i\\): maximum approved utilization fraction.
- \\(P_i\\): production workload demand.
- \\(R_i\\): reserved recovery capacity.

Example:

| Resource       | Capacity    | Approved ceiling | Production | Reserve | Migration budget |
| -------------- | ----------- | ---------------- | ---------- | ------- | ---------------- |
| CPU            | 32 cores    | 80%              | 18         | 3       | 4.6 cores        |
| Storage        | 40,000 IOPS | 75%              | 20,000     | 4,000   | 6,000 IOPS       |
| Log throughput | 200 MB/s    | 80%              | 110        | 20      | 30 MB/s          |
| Network        | 1,000 MB/s  | 70%              | 250        | 100     | 350 MB/s         |

The migration may be constrained by transaction log bandwidth even when CPU and network headroom remain available.

## **8.3 Adaptive throttling**

A simple additive-increase/multiplicative-decrease policy:

```python
def next_rate(
    current,
    p99_ms,
    replica_lag_seconds,
    log_used_ratio,
    telemetry_fresh
):
    if not telemetry_fresh:
        return 0

    if (
        p99_ms > 150
        or replica_lag_seconds > 30
        or log_used_ratio > 0.80
    ):
        return current // 2

    return min(current + 100, 5000)
```

This is illustrative policy code, not part of the executed package.

A production controller also needs hysteresis, cooldown periods, minimum observation counts, explicit pause/resume states and independent safety thresholds.

## **8.4 Storage amplification**

A shadow-table migration may require:

\\[ D\_{\text{peak}}= D\_{\text{source}}+ D\_{\text{target}}+ D\_{\text{indexes}}+ D\_{\text{retained logs}}+ D\_{\text{temporary}} \\]

Illustrative storage estimate:

| Component                    | Capacity   |
| ---------------------------- | ---------- |
| Existing table and indexes   | 2.0 TB     |
| New table                    | 1.6 TB     |
| New indexes                  | 0.5 TB     |
| Retained migration logs      | 0.8 TB     |
| Temporary workspace          | 0.3 TB     |
| **Peak total**               | **5.2 TB** |
| With 25% additional headroom | **6.5 TB** |

A 2 TB table can require substantially more than 2 TB of free capacity to migrate safely.

## **8.5 Transaction log amplification**

Updating a historical column can generate:

- Base-table changes.
- Secondary-index maintenance.
- Row-version or undo records.
- Replication change records.
- Transaction log/WAL/redo.
- Additional checkpoint and page-flush work.

The total generated log volume cannot reliably be inferred from the size of the newly added column alone.

Measure representative batches before estimating the full migration.

## **8.6 Migration scheduling**

| Workload period       | Policy                           |
| --------------------- | -------------------------------- |
| Normal daytime OLTP   | Low migration budget             |
| Peak customer traffic | Pause or reduce                  |
| End-of-day settlement | Usually pause high-risk work     |
| Backup window         | Coordinate shared I/O            |
| Index maintenance     | Avoid overlapping expensive work |
| Incident response     | Suspend migration                |
| Low-demand period     | Increase within validated limits |
| DR degradation        | Block high-risk migration        |

This connects Lesson 38 maintenance policies, Lesson 39 capacity planning and Lesson 41 incident response.

## **8.7 Queueing impact**

Suppose a storage subsystem behaves approximately like an M/M/1 queue.

\\[ W=\frac{1}{\mu-\lambda} \\]

At service capacity \\(\mu=10,000\\) operations/s:

| Total arrival rate | Utilization | Model response time |
| ------------------ | ----------- | ------------------- |
| 5,000/s            | 50%         | 0.2 ms              |
| 8,000/s            | 80%         | 0.5 ms              |
| 9,000/s            | 90%         | 1 ms                |
| 9,500/s            | 95%         | 2 ms                |
| 9,900/s            | 99%         | 10 ms               |

A relatively small increase in migration load near saturation can produce a disproportionate latency increase.

Real storage devices are more complex than an M/M/1 model, but the nonlinear saturation principle remains useful.

# **09 — Migration observability**

## **9.1 Migration telemetry architecture**

Migration observability should combine application SLIs, source health, target health, migration progress and correctness evidence.

| Proposed metric                            | Type      |
| ------------------------------------------ | --------- |
| `dbre_migration_rows_copied_total`         | Counter   |
| `dbre_migration_rows_remaining`            | Gauge     |
| `dbre_migration_bytes_copied_total`        | Counter   |
| `dbre_migration_cdc_backlog_bytes`         | Gauge     |
| `dbre_migration_cdc_lag_seconds`           | Gauge     |
| `dbre_migration_apply_bytes_total`         | Counter   |
| `dbre_migration_chunk_duration_seconds`    | Histogram |
| `dbre_migration_throttle_ratio`            | Gauge     |
| `dbre_migration_validation_failures_total` | Counter   |
| `dbre_migration_lock_wait_seconds`         | Histogram |
| `dbre_migration_retention_headroom_bytes`  | Gauge     |
| `dbre_migration_cutover_duration_seconds`  | Histogram |
| `dbre_migration_writer_authority_count`    | Gauge     |
| `dbre_migration_checkpoint_age_seconds`    | Gauge     |

Use bounded metric labels. Individual payment IDs, arbitrary migration UUIDs and full SQL statements should generally remain in logs or evidence records rather than metric labels.

## **9.2 SQL Server diagnostics**

Log-space monitoring:

```sql
SELECT
    total_log_size_in_bytes,
    used_log_space_in_bytes,
    used_log_space_in_percent
FROM sys.dm_db_log_space_usage;
```

Log retention dependencies:

```sql
SELECT
    name,
    log_reuse_wait_desc
FROM sys.databases
WHERE name = DB_NAME();
```

Replica impact:

```sql
SELECT
    DB_NAME(database_id) AS database_name,
    is_local,
    synchronization_state_desc,
    log_send_queue_size,
    log_send_rate,
    redo_queue_size,
    redo_rate
FROM sys.dm_hadr_database_replica_states;
```

Use Query Store to detect regressions after schema and index changes.

## **9.3 PostgreSQL diagnostics**

Long-running transactions:

```sql
SELECT
    pid,
    application_name,
    state,
    now() - xact_start AS transaction_age,
    wait_event_type,
    wait_event,
    query
FROM pg_stat_activity
WHERE xact_start IS NOT NULL
ORDER BY xact_start;
```

Blocking relationships:

```sql
SELECT
    pid,
    pg_blocking_pids(pid) AS blockers,
    wait_event_type,
    wait_event
FROM pg_stat_activity
WHERE cardinality(pg_blocking_pids(pid)) > 0;
```

WAL generation:

```sql
SELECT
    wal_records,
    wal_fpi,
    wal_bytes,
    stats_reset
FROM pg_stat_wal;
```

Calculate rates from successive observations rather than treating cumulative counters as instantaneous rates.

## **9.4 MySQL diagnostics**

Inspect online DDL-related progress where instrumented:

```sql
SELECT
    THREAD_ID,
    EVENT_NAME,
    WORK_COMPLETED,
    WORK_ESTIMATED
FROM performance_schema.events_stages_current
WHERE EVENT_NAME LIKE 'stage/innodb/alter table%';
```

Inspect long transactions:

```sql
SELECT
    trx_id,
    trx_started,
    trx_state,
    trx_rows_locked,
    trx_rows_modified,
    trx_mysql_thread_id
FROM information_schema.innodb_trx
ORDER BY trx_started;
```

Inspect undo history and purge pressure using appropriate InnoDB metrics and status output.

## **9.5 PromQL migration progress**

Backfill rate:

```promql
sum by (service) (
  rate(dbre_migration_rows_copied_total[5m])
)
```

Estimated remaining backfill duration:

```promql
sum by (service) (
  dbre_migration_rows_remaining
)
/
sum by (service) (
  rate(dbre_migration_rows_copied_total[5m])
)
```

This estimate becomes unreliable when progress is paused, throughput is near zero or the remaining-row estimate changes substantially.

## **9.6 CDC convergence alert**

```yaml
- alert: MigrationBacklogGrowing
  expr: |
    deriv(
      dbre_migration_cdc_backlog_bytes[15m]
    ) > 0
  for: 15m
  labels:
    severity: warning
  annotations:
    summary: Migration CDC backlog is growing
```

Growing backlog may be expected during initial snapshot copy. The alert should be scoped to migration phases in which convergence is required.

## **9.7 Writer authority alert**

```yaml
- alert: MigrationMultipleWriters
  expr: |
    dbre_migration_writer_authority_count > 1
  for: 0m
  labels:
    severity: critical
  annotations:
    summary: Conflicting migration write authority
```

This alert is only meaningful if writer authority is independently measured and accurately represented.

The database must enforce fencing; a monitoring alert is not a substitute.

## **9.8 Migration dashboard**

### **BankDBRE migration dashboard**

Synchronizing

Illustrative dashboard — not live migration telemetry

Initial backfill

**100%**

Rows copied

# **100M**

CDC backlog

# **18 GB**

Net catch-up rate

# **60 MB/s**

Estimated catch-up

# **5 min**

**CDC backlog**

15 GB30 GB45 GB60 GB0246810

**Cutover readiness**

Initial snapshot complete

Historical data validated

Financial reconciliation baseline

Final source write fence

Final CDC boundary applied

# **10 — Failure scenarios and recovery runbooks**

## **10.1 Migration failure taxonomy**

| Failure                     | Typical impact                      |
| --------------------------- | ----------------------------------- |
| DDL lock timeout            | Schema change not completed         |
| Long-running blocker        | Application queueing                |
| Backfill process crash      | Partial data copy                   |
| Checkpoint loss             | Duplicate or missing work           |
| CDC retention gap           | Target cannot be proven complete    |
| Transformation failure      | Incorrect target representation     |
| Target constraint violation | Apply stalls                        |
| Replica lag growth          | HA/DR degradation                   |
| Disk exhaustion             | Migration and production disruption |
| Network partition           | Synchronization interruption        |
| Cutover routing failure     | Partial client connectivity         |
| Fencing failure             | Conflicting authoritative writes    |
| Unknown cutover outcome     | Unsafe automatic retry              |
| Post-cutover regression     | Recovery or roll-forward required   |

## **10.2 Runbook MIG-001 — DDL blocked by long transaction**

| Stage    | Action                                                    |
| -------- | --------------------------------------------------------- |
| Detect   | DDL wait and growing blocked requests                     |
| Contain  | Stop or cancel migration operation if appropriate         |
| Diagnose | Identify root blocker and transaction age                 |
| Evaluate | Determine business importance and rollback cost           |
| Recover  | Allow transaction completion or use authorized mitigation |
| Retry    | Bounded lock timeout in a suitable window                 |
| Validate | Schema state and application recovery                     |

Avoid automatically terminating the oldest session without understanding its business role.

## **10.3 Runbook MIG-002 — Backfill worker crash**

Required recovery properties:

```plaintext
Read durable checkpoint
    → Verify migration identity
    → Verify source history
    → Reclaim unfinished work
    → Reapply idempotently
    → Commit data and checkpoint together
```

If the target write succeeds but checkpoint persistence fails, retry must not create duplicate effects.

## **10.4 Runbook MIG-003 — CDC retention gap**

A retention gap is a correctness incident, not merely a performance problem.

Procedure:

1. Pause cutover eligibility.
2. Preserve source and target evidence.
3. Determine the earliest available change position.
4. Compare it with the last durably applied checkpoint.
5. Recover missing history if available.
6. Otherwise establish a new consistent snapshot.
7. Repeat validation.

Do not silently advance the checkpoint over missing changes.

## **10.5 Runbook MIG-004 — Replication backlog cannot converge**

Investigate:

- Source change generation rate.
- Target apply capacity.
- Network transport.
- Transformation overhead.
- Target indexes and constraints.
- Lock contention.
- Large transaction boundaries.
- Competing maintenance workloads.

If apply capacity remains below source generation, pause or redesign the migration rather than scheduling an unsafe cutover.

## **10.6 Runbook MIG-005 — Target constraint failure**

Suppose a replicated payment violates a new constraint.

Do not automatically skip the transaction.

Determine whether the issue is:

| Cause                      | Resolution                  |
| -------------------------- | --------------------------- |
| Invalid source data        | Approved data correction    |
| Incorrect transformation   | Fix and replay              |
| Incompatible target schema | Adjust migration design     |
| Missing dependency row     | Repair transaction ordering |
| Duplicate event            | Verify idempotency evidence |
| Precision loss             | Correct type mapping        |

For financial records, skipping a transaction can invalidate account balances and reconciliation.

## **10.7 Runbook MIG-006 — Storage headroom exhausted**

Contain migration resource consumption first.

Preserve required transaction history, backup chains and recovery artifacts.

Do not delete retained WAL, transaction logs or binary logs manually to make the migration appear healthy.

If additional capacity cannot be provisioned safely, abort or reinitialize the migration under an approved recovery plan.

## **10.8 Runbook MIG-007 — Cutover outcome unknown**

An orchestrator may fail after requesting a routing or promotion change but before recording the result.

The correct state is **UNKNOWN**, not automatically failed.

\#chatgpt-mermaid-\_r_8vt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8vt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8vt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8vt\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8vt\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8vt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8vt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8vt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8vt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8vt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8vt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8vt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8vt\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8vt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8vt\_ p{margin:0;}#chatgpt-mermaid-\_r_8vt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8vt\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8vt\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8vt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8vt\_ .label text,#chatgpt-mermaid-\_r_8vt\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8vt\_ .node rect,#chatgpt-mermaid-\_r_8vt\_ .node circle,#chatgpt-mermaid-\_r_8vt\_ .node ellipse,#chatgpt-mermaid-\_r_8vt\_ .node polygon,#chatgpt-mermaid-\_r_8vt\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8vt\_ .rough-node .label text,#chatgpt-mermaid-\_r_8vt\_ .node .label text,#chatgpt-mermaid-\_r_8vt\_ .image-shape .label,#chatgpt-mermaid-\_r_8vt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8vt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8vt\_ .rough-node .label,#chatgpt-mermaid-\_r_8vt\_ .node .label,#chatgpt-mermaid-\_r_8vt\_ .image-shape .label,#chatgpt-mermaid-\_r_8vt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8vt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8vt\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8vt\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8vt\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8vt\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8vt\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8vt\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8vt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8vt\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8vt\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8vt\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8vt\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8vt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8vt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8vt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8vt\_ .icon-shape,#chatgpt-mermaid-\_r_8vt\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8vt\_ .icon-shape p,#chatgpt-mermaid-\_r_8vt\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8vt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8vt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8vt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8vt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8vt\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8vt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8vt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8vt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8vt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8vt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8vt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8vt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8vt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8vt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8vt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8vt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8vt\_ .node rect,#chatgpt-mermaid-\_r_8vt\_ .node circle,#chatgpt-mermaid-\_r_8vt\_ .node ellipse,#chatgpt-mermaid-\_r_8vt\_ .node polygon,#chatgpt-mermaid-\_r_8vt\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8vt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8vt\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8vt\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8vt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8vt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Cutover response lostFreeze further promotionactionsRead actual source andtarget authorityAuthority established?Validate source recoveryValidate target and newwritesControlled service recoveryContain writes and declareincidentRecord verified outcomeSource onlyTarget onlyNeitherBoth or unknown

Blindly retrying a cutover command can create a second, conflicting transition.

## **10.9 Runbook MIG-008 — Post-cutover performance regression**

Potential causes:

- Missing target indexes.
- Stale statistics.
- Cold buffer cache.
- Different query optimizer behavior.
- Changed collation.
- Connection pool mismatch.
- Insufficient target capacity.
- Parameter-sensitive plans.
- New network latency.

Mitigation should preserve the target's authoritative transaction history.

Use workload isolation, capacity scaling, query optimization and controlled plan correction before considering a database rollback.

## **10.10 Rollback versus roll-forward**

The critical distinction is not merely whether the schema change has completed. It is whether the target has accepted new authoritative writes.

| Change                         | Reversibility                                      |
| ------------------------------ | -------------------------------------------------- |
| Add nullable column            | Usually straightforward before dependency adoption |
| Add index                      | Usually straightforward                            |
| Add compatible table           | Usually straightforward                            |
| Drop populated column          | Potentially irreversible                           |
| Narrow numeric precision       | Potential data loss                                |
| Merge records                  | May lose original identity                         |
| Change currency rounding       | May alter financial meaning                        |
| Promote target with new writes | Requires reverse synchronization or roll-forward   |

# **11 — Advanced migration optimization engineering**

## **11.1 Keyset-based backfill**

Avoid large-offset pagination:

```sql
SELECT *
FROM payments
ORDER BY payment_id
OFFSET 10000000 ROWS
FETCH NEXT 10000 ROWS ONLY;
```

The engine may need to process a large number of preceding rows.

Prefer keyset progression:

```sql
SELECT TOP (10000)
    payment_id,
    reference_number
FROM dbo.Payments
WHERE payment_id > @last_payment_id
ORDER BY payment_id;
```

PostgreSQL and MySQL equivalent:

```sql
SELECT
    payment_id,
    reference_number
FROM payments
WHERE payment_id > :last_payment_id
ORDER BY payment_id
LIMIT 10000;
```

Parameter notation depends on the database driver.

A keyset cursor alone does not establish snapshot consistency. Concurrent inserts below the cursor, updates and deletes must be handled through an appropriate snapshot/change-stream design.

## **11.2 Durable migration checkpoints**

A checkpoint should contain more than the last processed primary key.

```sql
CREATE TABLE migration_checkpoint (
    migration_id VARCHAR(64) NOT NULL,
    partition_id VARCHAR(64) NOT NULL,
    last_key BIGINT,
    source_boundary VARCHAR(256),
    processed_rows BIGINT NOT NULL,
    status VARCHAR(32) NOT NULL,
    PRIMARY KEY (
        migration_id,
        partition_id
    )
);
```

A production design should additionally preserve:

| Field                               | Purpose                      |
| ----------------------------------- | ---------------------------- |
| Migration version                   | Prevent incompatible restart |
| Source history identity             | Detect topology divergence   |
| Transformation version              | Ensure deterministic replay  |
| Checkpoint generation               | Reject stale workers         |
| Last committed transaction boundary | Preserve atomicity           |
| Lease ownership                     | Coordinate parallel workers  |
| Evidence digest                     | Audit and verification       |

The checkpoint must not move beyond work that has been durably committed.

## **11.3 Idempotent application**

A common target-side transaction pattern:

```plaintext
BEGIN TARGET TRANSACTION

    Check whether source transaction ID was applied

    If already applied:
        Verify matching payload fingerprint
        Return existing result

    Apply all changes belonging to the source transaction

    Record source transaction identity

    Advance durable checkpoint

COMMIT TARGET TRANSACTION
```

If the target transaction commits but its acknowledgement is lost, replay can resolve the existing transaction identity rather than apply the effects again.

This is a practical route toward effectively-once effects under at-least-once delivery.

## **11.4 Backfill and CDC race condition**

Consider a row initially containing value 100.

Solutions include:

- Complete the snapshot before replaying changes.
- Associate rows with comparable source versions.
- Buffer changes until the corresponding snapshot range is copied.
- Use a proven incremental snapshot protocol.
- Use an engine-native initial synchronization mechanism.

A timestamp comparison alone is insufficient if clocks differ or multiple changes share a timestamp.

## **11.5 Delete resurrection**

Another common race:

```plaintext
Snapshot reads row R
Source deletes row R
CDC applies DELETE R
Snapshot later inserts old R
```

The deleted row reappears on the target.

Concurrent backfill and CDC designs must preserve delete ordering, often through tombstones or version-aware application.

## **11.6 Data type migration**

Suppose a payment system changes:

```plaintext
amount_cents BIGINT
        ↓
amount_decimal DECIMAL(19,4)
```

A safe migration requires:

1. Explicit currency scale semantics.
2. Overflow analysis.
3. Deterministic conversion.
4. Rounding policy.
5. Compatibility writes.
6. Historical backfill.
7. Independent reconciliation.
8. Reader switch.
9. Delayed removal of the original representation.

For SQL Server, an illustrative conversion is:

```sql
CAST(
    CAST(amount_cents AS DECIMAL(28,4))
    / CAST(100 AS DECIMAL(3,0))
    AS DECIMAL(19,4)
)
```

This conversion assumes the original integer represents hundredths of the currency unit and the resulting amount fits the target type.

Not all currencies have two minor-unit decimal places. The transformation must use the actual currency contract.

## **11.7 Table decomposition**

Original:

```plaintext
customers
├── customer_id
├── legal_name
├── email
├── phone
├── risk_rating
└── kyc_status
```

Target:

```plaintext
customer_identity
├── customer_id
└── legal_name

customer_contact
├── customer_id
├── email
└── phone

customer_compliance
├── customer_id
├── risk_rating
└── kyc_status
```

A single original row may become several target rows.

Validation must establish:

- Required target rows exist.
- Referential relationships are preserved.
- Changes are propagated atomically where required.
- Deleted source records are handled consistently.
- Authorization and data-access boundaries remain correct.

If the new tables reside in different databases, transaction semantics change and may require outbox, saga or other distributed consistency patterns.

## **11.8 Partition migration**

| Engine     | Candidate mechanism                            |
| ---------- | ---------------------------------------------- |
| SQL Server | Partition switching                            |
| PostgreSQL | Attach/detach partition operations             |
| MySQL      | Partition exchange and supported partition DDL |

These mechanisms can reduce physical data movement when source and target structures meet strict compatibility requirements.

For SQL Server, a conceptual example:

```sql
ALTER TABLE dbo.Payments
SWITCH PARTITION 1
TO dbo.PaymentsArchive PARTITION 1;
```

The operation requires compatible schemas, indexes, partition boundaries and other engine-specific prerequisites.

Metadata-oriented partition operations still require appropriate locking.

## **11.9 Blue-green database deployment**

Blue-green deployment enables target-side performance testing and compatibility validation before promotion.

It does not automatically provide safe bidirectional replication.

## **11.10 Canary database migration**

Canary migration is more complicated than canary application deployment.

Routing 5% of arbitrary writes to a new database while 95% remain on the original database can create conflicting histories.

Safer canary strategies include:

| Strategy         | Requirement                              |
| ---------------- | ---------------------------------------- |
| Shadow reads     | Compare at compatible logical boundaries |
| Read-only canary | Respect replica freshness                |
| Synthetic writes | Isolated test dataset                    |
| Tenant migration | Exclusive tenant write ownership         |
| Shard migration  | Exclusive shard ownership                |
| Domain migration | Explicit transaction boundaries          |

A tenant-level canary can be safe when tenants are independently writable and cross-tenant transactions are correctly handled.

# **12 — Enterprise banking migration scenarios**

## **12.1 Financial migration invariants**

| Invariant                         | Required property                      |
| --------------------------------- | -------------------------------------- |
| Acknowledged payment preservation | No missing required payment            |
| Payment identity                  | Stable operation identifier            |
| Payload identity                  | Equivalent business payload            |
| Double-entry accounting           | Balanced journal per currency          |
| Atomicity                         | No partial financial posting           |
| Account balance                   | Reconciles to authoritative ledger     |
| Settlement                        | External settlement effects preserved  |
| Idempotency                       | No duplicate financial effects         |
| Audit lineage                     | Source-to-target traceability          |
| Write authority                   | No conflicting authoritative histories |

A balanced ledger is necessary but not sufficient.

For example, a payment can be missing entirely while every remaining journal still balances.

## **12.2 Case study — Core banking database migration**

Illustrative scenario:

| Property                     | Value                      |
| ---------------------------- | -------------------------- |
| Source database              | SQL Server                 |
| Target database              | Azure SQL Managed Instance |
| Database size                | 8 TB                       |
| Historical payments          | 1.2 billion                |
| Peak payment throughput      | 4,000 TPS                  |
| Average log generation       | 60 MB/s                    |
| Peak log generation          | 150 MB/s                   |
| Final cutover objective      | 30 seconds                 |
| Acknowledged payment loss    | Zero                       |
| Duplicate financial postings | Zero                       |

Migration architecture:

\#chatgpt-mermaid-\_r_91r\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_91r\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_91r\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_91r\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_91r\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_91r\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_91r\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_91r\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_91r\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_91r\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_91r\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_91r\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_91r\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_91r\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_91r\_ p{margin:0;}#chatgpt-mermaid-\_r_91r\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_91r\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_91r\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_91r\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_91r\_ .label text,#chatgpt-mermaid-\_r_91r\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_91r\_ .node rect,#chatgpt-mermaid-\_r_91r\_ .node circle,#chatgpt-mermaid-\_r_91r\_ .node ellipse,#chatgpt-mermaid-\_r_91r\_ .node polygon,#chatgpt-mermaid-\_r_91r\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_91r\_ .rough-node .label text,#chatgpt-mermaid-\_r_91r\_ .node .label text,#chatgpt-mermaid-\_r_91r\_ .image-shape .label,#chatgpt-mermaid-\_r_91r\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_91r\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_91r\_ .rough-node .label,#chatgpt-mermaid-\_r_91r\_ .node .label,#chatgpt-mermaid-\_r_91r\_ .image-shape .label,#chatgpt-mermaid-\_r_91r\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_91r\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_91r\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_91r\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_91r\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_91r\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_91r\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_91r\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_91r\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_91r\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_91r\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_91r\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_91r\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_91r\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_91r\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_91r\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_91r\_ .icon-shape,#chatgpt-mermaid-\_r_91r\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_91r\_ .icon-shape p,#chatgpt-mermaid-\_r_91r\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_91r\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_91r\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_91r\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_91r\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_91r\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_91r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_91r\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_91r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_91r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_91r\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_91r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_91r\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_91r\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_91r\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_91r\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_91r\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_91r\_ .node rect,#chatgpt-mermaid-\_r_91r\_ .node circle,#chatgpt-mermaid-\_r_91r\_ .node ellipse,#chatgpt-mermaid-\_r_91r\_ .node polygon,#chatgpt-mermaid-\_r_91r\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_91r\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_91r\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_91r\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_91r\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_91r\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking APIsSource SQL ServerSupported initial migrationIncremental logsynchronizationAzure SQL Managed InstanceTarget performancevalidationIndependent financialreconciliationApproved cutover controllerFence source writesFinal synchronizationPromote targetBusiness recovery validation

The supported Azure migration mechanism must be selected according to the actual source version, target capabilities and required downtime.

## **12.3 Financial reconciliation sets**

Let:

- \\(A\\): independently acknowledged source payments.
- \\(R\\): payments present in the validated target.
- \\(S\\): externally settled payments.

Required checks:

\\[ A\setminus R=\varnothing \\]

\\[ S\setminus R=\varnothing \\]

For matching payment IDs:

\\[ F\_{\text{payload}}(a)=F\_{\text{payload}}(r) \\]

Uncertain target operations in \\(R\setminus A\\) must be resolved rather than automatically deleted.

They may represent committed payments whose acknowledgement was lost.

## **12.4 Data completeness verification**

A robust validation hierarchy:

**Level 1 — Schema equivalence**

Columns, types, constraints, dependencies

**Level 2 — Structural completeness**

Table counts, partition counts, key ranges

**Level 3 — Row equivalence**

Canonical payload hashes and key-level comparison

**Level 4 — Transaction equivalence**

Operation identities, ordering and atomic effects

**Level 5 — Financial equivalence**

Ledger, balances, currency, settlement and audit

Each level catches a different class of migration defect.

## **12.5 Canonical checksums**

A checksum is only useful when the serialization is deterministic.

Canonicalization must define:

| Data property          | Required convention                       |
| ---------------------- | ----------------------------------------- |
| Column order           | Explicit                                  |
| Row order              | Stable primary-key ordering               |
| Decimal representation | Fixed scale or canonical numeric form     |
| Timestamp              | Agreed precision and timezone             |
| NULL                   | Distinct from empty string                |
| Unicode                | Defined encoding and normalization policy |
| Binary data            | Stable representation                     |
| Field boundaries       | Unambiguous encoding                      |

Illustrative Python:

```python
import hashlib
import json


def canonical_digest(rows):
    digest = hashlib.sha256()

    for row in rows:
        encoded = json.dumps(
            row,
            ensure_ascii=False,
            sort_keys=True,
            separators=(",", ":"),
            allow_nan=False
        ).encode("utf-8")

        digest.update(
            len(encoded).to_bytes(8, "big")
        )
        digest.update(encoded)

    return digest.hexdigest()
```

This function assumes rows have already been normalized and supplied in a deterministic order.

It does not directly serialize arbitrary `Decimal`, timestamp or binary objects without an explicit conversion policy.

## **12.6 Partitioned checksum validation**

For a billion-row table, divide validation into deterministic key ranges.

Merkle-tree-style validation can further narrow the investigation to mismatched subranges.

All comparisons must represent compatible source and target logical boundaries.

## **12.7 End-of-day migration scheduling**

Suppose the bank has:

| Workload                     | Throughput           |
| ---------------------------- | -------------------- |
| Customer payment processing  | 2,000 TPS            |
| Settlement processing        | 1,500 TPS            |
| Reconciliation               | 500 TPS equivalent   |
| Maximum sustainable workload | 5,000 TPS equivalent |

Only 1,000 TPS equivalent remains before saturation, and part of that capacity must be reserved for recovery.

A migration consuming 800 TPS equivalent of resources could leave insufficient capacity for unexpected settlement bursts.

The appropriate policy is to reduce or pause the migration during critical settlement processing.

## **12.8 Unknown commit during cutover**

Consider a payment committed on the source immediately before the final fence, but its response is lost.

The target must contain that committed payment after final synchronization.

When the client retries against the target:

```plaintext
Original operation ID
    → Lookup migrated transaction
    → Verify original payload
    → Return authoritative outcome
    → Do not create another posting
```

The migration must preserve the idempotency records and not just the payment table.

# **13 — Controlled practical laboratories**

All database commands in this section are intended for disposable laboratory databases. They have not been executed against live SQL Server, PostgreSQL or MySQL instances in this lesson.

## **13.1 Common laboratory fixture**

```sql
CREATE TABLE migration_payments (
    payment_id BIGINT PRIMARY KEY,
    operation_id VARCHAR(64) NOT NULL UNIQUE,
    reference_number VARCHAR(64) NOT NULL,
    currency_code CHAR(3) NOT NULL,
    amount_units BIGINT NOT NULL,
    CHECK (amount_units > 0)
);
```

Insert representative test records:

```sql
INSERT INTO migration_payments VALUES
    (1, 'PAY-001', 'REF-001', 'SGD', 10000),
    (2, 'PAY-002', 'REF-002', 'SGD', 20000),
    (3, 'PAY-003', 'REF-003', 'USD', 15000);
```

Expand:

```sql
ALTER TABLE migration_payments
ADD external_reference VARCHAR(64);
```

## **13.2 Lab 01 — SQL Server chunked backfill**

```sql
DECLARE @rows INT = 1;

WHILE @rows > 0
BEGIN
    ;WITH batch AS (
        SELECT TOP (1000)
            payment_id,
            reference_number,
            external_reference
        FROM dbo.migration_payments
        WHERE external_reference IS NULL
        ORDER BY payment_id
    )
    UPDATE batch
    SET external_reference = reference_number;

    SET @rows = @@ROWCOUNT;

    IF @rows > 0
        WAITFOR DELAY '00:00:00.100';
END;
```

Run outside an enclosing long-running transaction.

The example assumes compatible writers prevent the old and new representations from diverging.

For large tables, repeated searching for null rows may become expensive. Consider a suitable indexed progression or durable key-range checkpoint.

## **13.3 Lab 02 — PostgreSQL chunked backfill**

Execute each batch as a separate transaction:

```sql
WITH batch AS (
    SELECT payment_id
    FROM migration_payments
    WHERE external_reference IS NULL
    ORDER BY payment_id
    LIMIT 1000
    FOR UPDATE SKIP LOCKED
)
UPDATE migration_payments AS p
SET external_reference = p.reference_number
FROM batch AS b
WHERE p.payment_id = b.payment_id;
```

`SKIP LOCKED` can improve worker concurrency, but a zero-row batch does not necessarily prove that no unfinished rows remain.

Perform a final completeness check after active workers and blockers have been resolved.

## **13.4 Lab 03 — MySQL chunked backfill**

```sql
UPDATE migration_payments
SET external_reference = reference_number
WHERE external_reference IS NULL
ORDER BY payment_id
LIMIT 1000;
```

Commit each batch independently and monitor:

- Rows affected.
- Transaction duration.
- Binary log generation.
- Replica lag.
- Undo history.
- Metadata and row locks.

## **13.5 Lab 04 — Backfill validation**

```sql
SELECT COUNT(*) AS mismatched_rows
FROM migration_payments
WHERE external_reference IS NULL
   OR external_reference <> reference_number;
```

Expected result for the completed fixture:

```plaintext
mismatched_rows = 0
```

This is a limited representation-equivalence check, not proof that all source records exist on another database.

## **13.6 Lab 05 — SQL Server online index operation**

```sql
CREATE INDEX IX_MigrationPayments_Reference
ON dbo.migration_payments(external_reference)
WITH (
    ONLINE = ON,
    MAXDOP = 2
);
```

Observe concurrent application behavior and lock waits.

Repeat with an appropriate conventional index build in an isolated environment to compare blocking and resource costs.

## **13.7 Lab 06 — PostgreSQL concurrent index build**

```sql
CREATE INDEX CONCURRENTLY
    ix_migration_payments_reference
ON migration_payments(external_reference);
```

Observe:

```sql
SELECT *
FROM pg_stat_progress_create_index;
```

Compare the concurrent build against an ordinary index build under equivalent workload conditions.

## **13.8 Lab 07 — MySQL explicit online DDL**

```sql
ALTER TABLE migration_payments
ADD INDEX ix_migration_payments_reference (
    external_reference
),
ALGORITHM=INPLACE,
LOCK=NONE;
```

The expected behavior depends on the actual engine and table configuration.

If the requested algorithm is unsupported, investigate rather than automatically falling back to a blocking table copy.

## **13.9 Lab 08 — Metadata lock timeout**

Use two laboratory sessions.

Session A holds an open transaction that has accessed the test table.

Session B attempts an appropriate schema change with a short lock timeout.

Observe:

| Engine     | Diagnostic                          |
| ---------- | ----------------------------------- |
| SQL Server | `sys.dm_tran_locks`                 |
| PostgreSQL | `pg_locks`, `pg_blocking_pids()`    |
| MySQL      | `performance_schema.metadata_locks` |

The goal is to reproduce a waiting DDL operation and verify that the migration exits within its configured safety window.

## **13.10 Lab 09 — BankDBRE migration simulator**

Download the actual implementation:

BankDBRE v0.11 ZIP

Extract and run:

```bash
unzip bankdbre_v11.zip -d bankdbre_v11

cd bankdbre_v11

python -m unittest -v
```

Run only the new migration tests:

```bash
python -m unittest -v test_migration
```

Inspect the included execution report:

```bash
cat test-results.txt
```

## **13.11 Lab 10 — Duplicate CDC delivery**

```python
from migration import Migration, Change

m = Migration(
    {"payment-1": 100},
    10,
    "operator",
    "reviewer"
)

m.backfill(100)

event = Change(11, "payment-1", 150)

m.apply(event)
m.apply(event)

assert m.target["payment-1"] == 150
assert m.position == 11
```

Expected behavior: duplicate delivery has no additional effect.

The implemented regression suite includes a test covering duplicate replay.

## **13.12 Lab 11 — Missing CDC position**

```python
m = Migration(
    {"payment-1": 100},
    10,
    "operator",
    "reviewer"
)

m.backfill(100)

try:
    m.apply(Change(12, "payment-1", 200))
except ValueError as exc:
    print(exc)
```

Expected:

```plaintext
boundary
```

The missing position prevents silent advancement.

## **13.13 Lab 12 — Incomplete cutover**

```python
m = Migration(
    {"payment-1": 100},
    10,
    "operator",
    "reviewer"
)

m.backfill(100)
m.fence(12, True)

try:
    m.cutover(
        expected={"payment-1": 100},
        acknowledged={"PAY-001": "hash"},
        recovered={"PAY-001": "hash"},
        settled=["PAY-001"],
        dependencies_ok=True
    )
except ValueError as exc:
    print(exc)
```

Expected:

```plaintext
validation
```

The target cannot become authoritative until its applied position reaches the final fence boundary.

## **13.14 Complete laboratory roadmap**

| Lab | Experiment                     | Primary evidence                   |
| --- | ------------------------------ | ---------------------------------- |
| 01  | SQL Server backfill            | Batch duration and completeness    |
| 02  | PostgreSQL backfill            | MVCC and locking behavior          |
| 03  | MySQL backfill                 | Undo and binlog impact             |
| 04  | Representation validation      | Mismatch count                     |
| 05  | SQL Server online index        | Lock and resource telemetry        |
| 06  | PostgreSQL concurrent index    | Build progress and validity        |
| 07  | MySQL online DDL               | Algorithm enforcement              |
| 08  | Metadata lock timeout          | Bounded lock acquisition           |
| 09  | Simulator regression suite     | Actual test report                 |
| 10  | Duplicate CDC                  | Idempotency                        |
| 11  | CDC gap                        | Rejection of incomplete history    |
| 12  | Incomplete cutover             | Final boundary enforcement         |
| 13  | Snapshot/CDC race              | Version ordering                   |
| 14  | Delete resurrection            | Tombstone handling                 |
| 15  | PostgreSQL logical migration   | Snapshot and apply progress        |
| 16  | MySQL shadow migration         | Copy, binlog and cutover           |
| 17  | SQL Server CDC migration       | LSN retention and apply            |
| 18  | Cross-engine numeric migration | Precision reconciliation           |
| 19  | Migration controller crash     | Durable recovery requirements      |
| 20  | Full banking cutover           | Financial and operational evidence |

## **13.15 Actual execution status**

| Activity                          | Status                      |
| --------------------------------- | --------------------------- |
| Extracted actual v0.10 package    | Completed                   |
| Preserved inherited Python source | 18 files verified unchanged |
| Added migration module            | Completed                   |
| Added migration tests             | 13                          |
| Executed inherited tests          | 96 passed                   |
| Executed new tests                | 13 passed                   |
| ZIP archive integrity             | Verified                    |
| Live SQL Server migration         | Not executed                |
| Live PostgreSQL migration         | Not executed                |
| Live MySQL migration              | Not executed                |
| gh-ost / pt-osc execution         | Not executed                |
| Azure migration                   | Not executed                |
| Actual production cutover timing  | Not measured                |

# **14 — Production readiness and governance**

## **14.1 Migration risk classification**

| Risk level   | Example                       | Governance                                     |
| ------------ | ----------------------------- | ---------------------------------------------- |
| Low          | Compatible nullable column    | Standard automated review                      |
| Medium       | Online index build            | Resource and locking assessment                |
| High         | Large historical backfill     | Approved operational plan                      |
| Critical     | Core banking database cutover | Independent business and technical approval    |
| Irreversible | Destructive transformation    | Explicit risk acceptance and recovery evidence |

Risk classification should consider physical work, lock duration, data correctness, reversibility and affected business capabilities.

## **14.2 Migration orchestration contract**

Illustrative specification:

```yaml
apiVersion: bankdbre/v1
kind: DatabaseMigration

metadata:
  name: payments-reference-evolution
  version: 1

spec:
  environment: isolated-staging

  source:
    engine: sqlserver
    service: payments-source

  target:
    engine: sqlserver
    service: payments-target

  strategy:
    type: snapshot-and-cdc
    backfillChunkSize: 1000
    idempotentApply: true

  budgets:
    maximumP99Milliseconds: 150
    maximumReplicaLagSeconds: 30
    maximumLogUsedRatio: 0.80
    maximumCutoverSeconds: 30

  validation:
    requireCompleteHistory: true
    requireCanonicalChecksums: true
    requirePaymentReconciliation: true
    maximumMissingAcknowledgedPayments: 0
    maximumDuplicatePayments: 0

  cutover:
    independentApproval: true
    requireSourceFence: true
    requireFinalBoundary: true
    prohibitBlindRollback: true
```

This is a proposed BankDBRE contract, not an implemented YAML interface in v0.11.

## **14.3 Production migration checklist**

### **Migration readiness**

0/25

**Assessment and governance**

Inventory all application and integration consumers

Classify physical DDL cost and locking requirements

Approve migration scope and risk

Define compatibility and rollback windows

Assign independent approver

**Capacity and recoverability**

Validate backup and restore readiness

Measure representative backfill throughput

Reserve transaction log and storage headroom

Verify CDC retention and catch-up capacity

Coordinate maintenance and settlement schedules

**Data and compatibility**

Verify consistent snapshot boundary

Test old and new application coexistence

Validate deterministic transformations

Implement durable checkpoints and idempotent replay

Reconcile historical data and financial invariants

**Cutover**

Verify source write-fencing mechanism

Resolve in-flight transactions

Apply final committed change boundary

Validate target dependencies and financial evidence

Verify exclusive target write authority

**Post-cutover**

Monitor business SLIs and query regressions

Reconcile new target transactions

Retain recovery evidence

Verify rollback or roll-forward policy

Approve contract phase before destructive cleanup

&#x20;Copy checklistChecklist completion does not replace formal migration authorization.

## **14.4 Cutover responsibility matrix**

| Role                 | Responsibility                      |
| -------------------- | ----------------------------------- |
| Migration owner      | Technical migration design          |
| DBRE lead            | Source and target health            |
| Application lead     | Compatibility and traffic switching |
| Security lead        | Identity, encryption and access     |
| Business owner       | Business acceptance criteria        |
| Financial controller | Reconciliation approval             |
| Independent approver | Cutover authorization               |
| Incident commander   | Unexpected impact                   |
| Evidence owner       | Audit and operational records       |

## **14.5 Cutover timeline**

Illustrative near-zero-downtime plan:

| Time         | Activity                                 |
| ------------ | ---------------------------------------- |
| T−24 hours   | Verify recovery readiness and capacity   |
| T−4 hours    | Complete historical validation           |
| T−60 minutes | Confirm CDC convergence                  |
| T−15 minutes | Freeze unrelated schema changes          |
| T−5 minutes  | Confirm all approvers and telemetry      |
| T0           | Establish source write fence             |
| T+5 seconds  | Resolve in-flight transactions           |
| T+10 seconds | Apply final source boundary              |
| T+15 seconds | Validate incremental evidence            |
| T+20 seconds | Promote target and switch routing        |
| T+30 seconds | Validate business transaction processing |
| T+30 minutes | Complete initial observation window      |
| T+24 hours   | Review reconciliation and performance    |
| T+7 days     | Evaluate contract/cleanup eligibility    |

These times are design targets, not measured results.

## **14.6 Chaos engineering integration**

Extend Lesson 42 by injecting migration-specific failures in controlled laboratories.

| Experiment                      | Expected safety property              |
| ------------------------------- | ------------------------------------- |
| Kill backfill worker            | Resume without missing work           |
| Lose checkpoint acknowledgement | Idempotent replay                     |
| Interrupt CDC transport         | Preserve required history             |
| Duplicate CDC transaction       | No duplicate effects                  |
| Remove required CDC segment     | Cutover blocked                       |
| Fail target transformation      | Transaction not partially applied     |
| Delay metadata lock             | Bounded operation timeout             |
| Kill orchestrator during fence  | Resolve actual writer authority       |
| Lose cutover response           | No blind promotion retry              |
| Fail target after promotion     | Preserve newly committed transactions |

The actual v0.11 package reruns inherited chaos tests and adds migration policy tests. It does not yet provide an integrated real-world migration fault-injection orchestrator.

## **14.7 Evidence repository**

```plaintext
evidence/
└── MIGRATION-0043/
    ├── migration-spec.yaml
    ├── source-inventory.json
    ├── target-inventory.json
    ├── compatibility-matrix.md
    ├── capacity-assessment.json
    ├── backup-validation.json
    ├── approvals.json
    ├── snapshot-boundary.json
    ├── backfill-checkpoints.jsonl
    ├── cdc-progress.jsonl
    ├── checksum-results.json
    ├── financial-reconciliation.json
    ├── fencing-evidence.json
    ├── cutover-timeline.jsonl
    ├── post-cutover-validation.json
    └── migration-report.md
```

Evidence must be retained outside the failure domain of the migrating database.

# **15 — Engineering decision matrices and ADR**

## **15.1 Migration strategy selection**

| Requirement                        | Preferred starting strategy             |
| ---------------------------------- | --------------------------------------- |
| Compatible metadata change         | Native DDL                              |
| Add large secondary index          | Native online/concurrent index          |
| Rename application column          | Expand-contract                         |
| Validate new PostgreSQL constraint | NOT VALID then VALIDATE                 |
| Rewrite large MySQL table          | Native online DDL or proven shadow tool |
| Migrate historical data            | Chunked backfill                        |
| Move database with ongoing writes  | Consistent snapshot + CDC               |
| Upgrade engine major version       | Supported side-by-side or upgrade path  |
| Change database engine             | Logical migration and transformation    |
| Migrate isolated tenants           | Tenant-level canary                     |
| Move physical partitions           | Supported metadata partition operation  |
| Change authoritative database      | Guarded fenced cutover                  |

## **15.2 Migration technique trade-offs**

| Technique               | Availability     | Complexity | Additional storage | Correctness risk  |
| ----------------------- | ---------------- | ---------- | ------------------ | ----------------- |
| Offline copy            | Low              | Low        | Medium             | Relatively low    |
| Metadata-only DDL       | High             | Low        | Low                | Low if compatible |
| Online DDL              | High             | Medium     | Variable           | Medium            |
| Expand-contract         | High             | Medium     | Low–medium         | Medium            |
| Shadow table            | High             | High       | High               | High              |
| Snapshot + CDC          | High             | High       | High               | High              |
| Independent dual writes | Potentially high | High       | High               | Very high         |
| Blue-green migration    | High             | High       | High               | High              |
| Active-active migration | Potentially high | Very high  | High               | Very high         |

These are qualitative engineering comparisons. Actual risk depends on the operation and architecture.

## **15.3 Cutover decision matrix**

| Source fenced | Final sync | Financial validation | Decision                        |
| ------------- | ---------- | -------------------- | ------------------------------- |
| No            | Complete   | Passed               | Do not promote                  |
| Yes           | Incomplete | Passed               | Continue synchronization        |
| Yes           | Complete   | Failed               | Block cutover                   |
| Yes           | Complete   | Unknown              | Block cutover                   |
| Unknown       | Complete   | Passed               | Resolve fencing                 |
| Yes           | Complete   | Passed               | Eligible for approved promotion |

Target dependency health, routing readiness and approval remain additional requirements.

## **15.4 ADR-DBRE-011 — Guarded zero-downtime database migration**

| Attribute      | Value                            |
| -------------- | -------------------------------- |
| ADR ID         | ADR-DBRE-011                     |
| Phase          | Database Reliability Engineering |
| Lesson         | 43                               |
| Status         | Proposed                         |
| Implementation | BankDBRE v0.11                   |

### **Context**

The banking platform requires continuous schema evolution, database engine upgrades, infrastructure migrations and architectural changes.

Traditional blocking migrations can violate availability objectives. Uncoordinated online migrations can introduce incomplete data, conflicting writers, duplicate transactions and irreversible financial inconsistencies.

### **Decision**

Adopt a compatibility-first, evidence-driven migration architecture using native online operations where appropriate, expand-contract schema evolution, consistent snapshots, ordered incremental synchronization, bounded resource consumption and guarded cutover.

### **Architectural decisions**

| ID  | Decision                                               |
| --- | ------------------------------------------------------ |
| D01 | Classify migrations by physical cost and risk          |
| D02 | Prefer backward-compatible schema expansion            |
| D03 | Separate expansion, migration and contraction          |
| D04 | Bound schema and metadata lock acquisition             |
| D05 | Use native online DDL when sufficient                  |
| D06 | Establish a consistent snapshot/change boundary        |
| D07 | Preserve complete committed change history             |
| D08 | Apply transactions idempotently                        |
| D09 | Commit checkpoints with corresponding target effects   |
| D10 | Throttle migration using business and resource SLIs    |
| D11 | Maintain independent financial validation              |
| D12 | Require explicit source write fencing                  |
| D13 | Validate the final committed boundary before promotion |
| D14 | Prevent conflicting authoritative writers              |
| D15 | Reject blind rollback after target writes              |
| D16 | Integrate migration failure with incident response     |
| D17 | Validate resilience through controlled fault injection |
| D18 | Retain complete migration evidence                     |

### **Alternatives considered**

| Alternative             | Advantages                     | Disadvantages                               |
| ----------------------- | ------------------------------ | ------------------------------------------- |
| Offline migration       | Simpler consistency model      | Potentially unacceptable downtime           |
| Direct breaking DDL     | Minimal deployment steps       | Compatibility and locking risk              |
| Independent dual writes | Simple conceptual architecture | Partial failures and divergence             |
| Native online DDL only  | Lower operational complexity   | Does not cover all migration types          |
| Guarded snapshot + CDC  | Strong availability potential  | Significant orchestration complexity        |
| Expand-contract         | Strong compatibility           | Multiple releases and temporary duplication |

### **Consequences**

The selected architecture reduces planned downtime and makes database evolution safer.

It requires additional infrastructure, compatibility code, migration telemetry, retention capacity, durable orchestration, independent validation and operational governance.

### **Acceptance criteria**

Before production adoption, the migration platform must demonstrate:

- Real engine-specific snapshot and CDC adapters.
- Durable transaction-level checkpoints.
- Authenticated approval workflows.
- Independently enforced write fencing.
- Crash-recoverable orchestration.
- Correct handling of unknown action outcomes.
- Verified source-target completeness.
- Financial transaction and settlement reconciliation.
- Controlled rollback or roll-forward.
- Measured availability and cutover behavior.

BankDBRE v0.11 demonstrates a subset of these policy properties in an in-memory simulator.

# **16 — References, conclusions and next lesson**

## **16.1 Official references**

The following are official documentation and project reference destinations. Current contents and version-specific feature matrices were not live-verified in this lesson.

### **SQL Server**

| Reference                                                                                                                                                    | Subject                               |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------- |
| [SQL Server documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                                                                    | Database engineering                  |
| [Perform index operations online](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/perform-index-operations-online?utm_source=chatgpt.com) | Online index operations               |
| [ALTER INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-index-transact-sql?utm_source=chatgpt.com)                                        | Resumable and low-priority operations |
| [ALTER TABLE](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-table-transact-sql?utm_source=chatgpt.com)                                        | Schema changes                        |
| [Change Data Capture](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server?utm_source=chatgpt.com)  | Log-based change capture              |

### **PostgreSQL**

| Reference                                                                                                                                | Subject                   |
| ---------------------------------------------------------------------------------------------------------------------------------------- | ------------------------- |
| [ALTER TABLE](https://www.postgresql.org/docs/current/sql-altertable.html?utm_source=chatgpt.com)                                        | Schema evolution          |
| [CREATE INDEX](https://www.postgresql.org/docs/current/sql-createindex.html?utm_source=chatgpt.com)                                      | Concurrent index builds   |
| [Explicit locking](https://www.postgresql.org/docs/current/explicit-locking.html?utm_source=chatgpt.com)                                 | Table lock modes          |
| [Logical replication](https://www.postgresql.org/docs/current/logical-replication.html?utm_source=chatgpt.com)                           | Logical migration         |
| [Logical replication restrictions](https://www.postgresql.org/docs/current/logical-replication-restrictions.html?utm_source=chatgpt.com) | Compatibility limitations |
| [pg_upgrade](https://www.postgresql.org/docs/current/pgupgrade.html?utm_source=chatgpt.com)                                              | Major-version upgrades    |
| [PostgreSQL source](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                                         | Engine internals          |

### **MySQL**

| Reference                                                                                                  | Subject               |
| ---------------------------------------------------------------------------------------------------------- | --------------------- |
| [MySQL 8.4 documentation](https://dev.mysql.com/doc/refman/8.4/en/?utm_source=chatgpt.com)                 | Engine behavior       |
| [InnoDB online DDL](https://dev.mysql.com/doc/refman/8.4/en/innodb-online-ddl.html?utm_source=chatgpt.com) | Online schema changes |
| [Metadata locking](https://dev.mysql.com/doc/refman/8.4/en/metadata-locking.html?utm_source=chatgpt.com)   | DDL locking           |
| [Atomic DDL](https://dev.mysql.com/doc/refman/8.4/en/atomic-ddl.html?utm_source=chatgpt.com)               | DDL crash consistency |
| [GTID replication](https://dev.mysql.com/doc/refman/8.4/en/replication-gtids.html?utm_source=chatgpt.com)  | Transaction history   |
| [MySQL source](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                               | Engine internals      |

### **Migration tooling and cloud**

| Reference                                                                                                         | Subject                       |
| ----------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| [gh-ost](https://github.com/github/gh-ost?utm_source=chatgpt.com)                                                 | MySQL online schema migration |
| [Percona Toolkit](https://docs.percona.com/percona-toolkit/?utm_source=chatgpt.com)                               | Online schema migration       |
| [Debezium](https://debezium.io/documentation/?utm_source=chatgpt.com)                                             | CDC architecture              |
| [Azure Database Migration Service](https://learn.microsoft.com/en-us/azure/dms/?utm_source=chatgpt.com)           | Azure migration               |
| [Azure SQL migration](https://learn.microsoft.com/en-us/azure/azure-sql/migration-guides/?utm_source=chatgpt.com) | SQL Server migration          |
| [Azure PostgreSQL documentation](https://learn.microsoft.com/en-us/azure/postgresql/?utm_source=chatgpt.com)      | PostgreSQL migration          |
| [Azure MySQL documentation](https://learn.microsoft.com/en-us/azure/mysql/?utm_source=chatgpt.com)                | MySQL migration               |
| [Parallel Change](https://martinfowler.com/bliki/ParallelChange.html?utm_source=chatgpt.com)                      | Expand-contract architecture  |

## **16.2 Essential engineering principles**

The central conclusions from Lesson 43 are:

1. Zero downtime is a consumer-facing availability property, not merely an online DDL option.
2. Metadata-only operations can still cause blocking.
3. Online DDL can consume substantial production resources.
4. Expand-contract separates compatible expansion from destructive cleanup.
5. Old and new application versions must coexist safely.
6. Independent cross-database dual writes do not provide atomicity.
7. Initial snapshots and change-stream boundaries must be coordinated.
8. Migration cannot converge when apply capacity remains below source change generation.
9. Durable checkpoints must represent committed target effects.
10. Duplicate changes, missing changes and divergent changes require different handling.
11. Concurrent snapshot copy and CDC can create stale overwrites and delete resurrection.
12. Matching row counts do not establish financial correctness.
13. Final cutover requires independently verified write fencing.
14. Unknown cutover outcomes must be resolved before retrying.
15. Once the target accepts new writes, rollback becomes another migration.
16. Financial reconciliation is a mandatory migration acceptance gate.

## **16.3 Phase 03 progress**

Database Reliability Engineering

# **91.7%**

11 of 12 lessons

33 — DBRE Fundamentals

34 — Database High Availability Architecture

35 — Backup & Restore Engineering

36 — Disaster Recovery Engineering

37 — Database Replication Internals

38 — Advanced Production Maintenance

39 — Database Capacity Planning

40 — Database Observability Engineering

41 — Database Incident Response

42 — Database Chaos Engineering

43 — Zero-Downtime Database Migration

44 — Enterprise DBRE Capstone

Next

## **16.4 Master curriculum progress**

Covered

# **43**

Remaining

# **61**

Progress

# **41.3%**

01

Database Performance Engineering

20/20

02

Advanced Database Internals

12/12

03

Database Reliability Engineering

11/12

04

Distributed Data Systems & Architecture

0/14

05

Application & System Performance

0/16

06

Cloud Data Platform Engineering

0/10

07

Financial & Banking Data Engineering

0/12

08

Advanced Performance Masterclass

0/8

Progress represents curriculum coverage, not independently assessed mastery.

## **16.5 BankDBRE implementation progress**

0306090120v0.2v0.3v0.4v0.5v0.10v0.11

Selected milestones with established test counts. Intermediate versions v0.6–v0.9 are omitted from this chart.

## **16.6 Lesson deliverables**

| Deliverable                      | Result       |
| -------------------------------- | ------------ |
| Established learning standard    | 16 sections  |
| Mathematical migration models    | Included     |
| Interactive capacity simulator   | Included     |
| SQL Server migration engineering | Included     |
| PostgreSQL migration engineering | Included     |
| MySQL migration engineering      | Included     |
| Azure migration architecture     | Included     |
| Enterprise banking scenarios     | Included     |
| Controlled laboratory designs    | 20           |
| Production readiness checklist   | 25 controls  |
| Architecture decision record     | ADR-DBRE-011 |
| BankDBRE v0.11                   | Created      |
| Actual regression tests          | 109 passed   |
| Inherited Python files preserved | 18           |
| Archive integrity                | Verified     |

**Implementation artifact:** Download BankDBRE v0.11 — source code and test results.

I chose to extend the existing standard-library Python implementation with a sequential snapshot-and-CDC migration model. This keeps the capstone consistent with previous lessons and makes its safety policies reproducible. The actual v0.10 package was used, all inherited Python files were preserved, and all 109 tests passed.

The new module remains an in-memory simulator with caller-supplied validation and fencing assertions. Live database migrations, engine source investigation and Azure service deployment were not performed. Performance figures, migration timelines and dashboard values are illustrative; the test count and execution duration are actual results.

# **Next lesson — Lesson 44: Enterprise DBRE Capstone**

Lesson 44 is the final lesson of Phase 03.

Rather than introducing another isolated database reliability capability, we will consolidate all twelve lessons into an integrated **Enterprise Banking Database Reliability Platform**.

## **Proposed BankDBRE v1.0 architecture**

The capstone should focus on integration, inherited implementation gaps, cross-module contracts, unified reliability policies and end-to-end correctness rather than simply packaging the existing modules together.

## **Reusable prompt for Lesson 44**

Start Lesson 44 — Enterprise Database Reliability Engineering Capstone. Complete Phase 03 Database Reliability Engineering by consolidating Lessons 33–43 and building BankDBRE v1.0 from the actual BankDBRE v0.11 package.

Include enterprise banking database reliability architecture, service inventory, dependency graphs, criticality tiers, SLI and SLO contracts, error budgets, RPO and RTO policies, high availability, quorum and fencing, replication, backup and restore, disaster recovery, production maintenance, capacity planning, observability, incident response, chaos engineering and zero-downtime migration.

Include unified control-plane architecture, database engine adapters, durable orchestration, workflow state machines, authenticated approval models, idempotent actions, unknown outcome resolution, transactional checkpoints, guarded automation, policy evaluation, telemetry integration, evidence management, financial transaction correctness, double-entry ledger invariants, acknowledged payment preservation, payment idempotency, external settlement reconciliation, recovery validation and production readiness.

Review all inherited BankDBRE modules, identify architectural inconsistencies, implementation limitations, missing capabilities, unsafe assumptions and integration gaps. Preserve working inherited functionality, implement meaningful cross-module integration, add end-to-end tests, execute the complete regression suite and distinguish actual implementation results from proposed production architecture.

Include SQL Server, PostgreSQL, MySQL InnoDB, Azure SQL Database, Azure SQL Managed Instance, Azure PostgreSQL and MySQL, Python, C#/.NET, OpenTelemetry, Prometheus, Grafana, Azure Monitor, Docker and Kubernetes reference architectures.

Include enterprise banking case studies, controlled failure laboratories, integrated recovery exercises, migration and failover scenarios, production runbooks, unified risk register, architecture decision record consolidation, operational maturity assessment, technical debt register, Phase 03 completion criteria and transition to Phase 04 — Distributed Data Systems & Architecture.

Follow our established 16-section learning standard. Provide comprehensive technical explanations, mathematical models, internal diagrams, executable implementation examples and engineering decision matrices. Distinguish actual measurements from illustrative examples. Execute available implementation tests. No knowledge assessment. Maximum 5,000 lines.
