# **Lesson 20 — Advanced Database Performance Engineering**

## **End-to-End Execution Plan Forensics & Enterprise Optimization Masterclass**

Advanced enterprise engineering curriculum · Lesson 20 of 20 · Final capstone

## **Database Performance Engineering**

Curriculum progress

**19 / 20 lessons studied**

Reference platforms

SQL Server 2022 / 2025\
PostgreSQL 18\
MySQL 8.4 LTS

Engineering focus

Execution plan forensics

Production troubleshooting

Python automation

Capstone workload

# **225,505,000**

Rows across six logical tables at full scale

This final lesson integrates everything from Lessons 01–19 into a systematic methodology for investigating, diagnosing, optimizing and validating database workloads in enterprise production environments.

The objective is not merely to recognize operators such as Index Seek, Hash Join or Sort. It is to understand **why the database selected a particular execution strategy, where that strategy became inefficient, how the inefficiency propagated through the plan, and whether an optimization is both faster and mathematically correct.**

Throughout this lesson, we will distinguish:

- Optimizer estimates from actual runtime measurements.
- Symptoms from underlying root causes.
- Operator-local costs from cumulative execution costs.
- Performance improvements from changes in business semantics.
- Native database functionality from extensions and distributed database products.
- Illustrative execution plans from genuinely measured execution plans.

All example execution plans and benchmark timings in this lesson are illustrative unless explicitly identified otherwise. The database scripts are intended for controlled laboratory environments; no live SQL Server, PostgreSQL or MySQL instance has been used to collect benchmark results here.

# **1. Master lesson roadmap**

| Phase        | Subject                               | Primary objective                                            |
| ------------ | ------------------------------------- | ------------------------------------------------------------ |
| A            | Execution-plan forensic fundamentals  | Understand and normalize execution evidence                  |
| B            | Cardinality and physical operators    | Find the earliest significant estimation or access error     |
| C            | Runtime resource forensics            | Diagnose CPU, memory, storage, waits and concurrency         |
| D            | Optimizer and historical forensics    | Diagnose parameter sensitivity and plan regressions          |
| E            | Distributed and analytical processing | Investigate network, partitioning and analytical bottlenecks |
| F            | Python automation toolkit             | Programmatically analyze and compare plans                   |
| G            | Enterprise optimization methodology   | Optimize safely and validate correctness                     |
| H            | Banking case studies                  | Apply the methodology to production incidents                |
| Capstone     | Six-table workload                    | Combine all engineering techniques                           |
| Laboratories | Practical investigations              | Reproduce, diagnose and validate problems                    |
| Reference    | Runbooks and formulas                 | Build reusable production troubleshooting knowledge          |

# **Phase A — Execution-plan forensic fundamentals**

## **2. What is execution-plan forensics?**

Execution-plan forensics is the systematic reconstruction of how a database query was optimized and executed using available evidence.

An execution plan alone is not a complete performance diagnosis.

Consider the following production incident:

```
Query duration increased from 200 ms to 18 seconds.

Execution plan contains:
    Index Seek
    Nested Loop
    Key Lookup
    Sort

Database CPU utilization: 35%
Storage utilization: 60%
Application connections: 100/100
```

A junior investigation might conclude that the Sort is expensive because it has the largest estimated cost.

A forensic investigation asks whether the query is repeatedly performing lookups, waiting for storage, suffering from a parameter-sensitive plan, blocked by another transaction, or creating secondary connection-pool exhaustion.

These are fundamentally different problems requiring different solutions.

## **2.1 The execution evidence architecture**

Figure 1 — Database performance evidence must be correlated across all layers.

The execution plan describes the execution-engine layer most directly. However, execution duration is influenced by every layer in this architecture.

## **2.2 The evidence hierarchy**

| Evidence                      | What it tells you           | Limitation                        |
| ----------------------------- | --------------------------- | --------------------------------- |
| Actual execution plan         | Runtime operator behavior   | Usually represents one execution  |
| Estimated execution plan      | Optimizer expectations      | Does not prove actual behavior    |
| Active wait events            | Current execution delays    | Momentary observation             |
| Historical runtime statistics | Trends and regressions      | Often aggregated                  |
| Query parameters              | Input selectivity           | May not be captured               |
| Logical reads                 | Data-access workload        | Not necessarily physical disk I/O |
| Physical reads                | Storage access              | Influenced by cache state         |
| CPU time                      | Processing consumption      | Can exceed elapsed time           |
| Application traces            | End-to-end request behavior | May not expose operator details   |
| Lock and blocking graphs      | Transaction dependencies    | Require timely collection         |
| Host metrics                  | Infrastructure saturation   | May combine unrelated workloads   |

**Engineering principle:** Do not conclude that an operator is the root cause solely because it appears expensive.

## **2.3 The seven-stage forensic methodology**

**1**

**Capture**

SQL, parameters, plans and runtime metrics

**2**

**Normalize**

Rows, loops, timing scopes and units

**3**

**Locate**

First significant unexpected behavior

**4**

**Quantify**

Cardinality, access and resource amplification

**5**

**Correlate**

Waits, CPU, memory, I/O and concurrency

**6**

**Optimize**

Apply the smallest appropriate correction

**7**

**Validate**

Correctness, latency, throughput and stability

We will apply this methodology repeatedly throughout the lesson.

## **3. Cross-engine execution-plan architecture**

### **3.1 Platform and instrumentation differences**

| Capability                     | SQL Server 2022/2025       | PostgreSQL 18                   | MySQL 8.4                                     |
| ------------------------------ | -------------------------- | ------------------------------- | --------------------------------------------- |
| Estimated execution plan       | Yes                        | Yes                             | Yes                                           |
| Actual execution plan          | Yes                        | Yes                             | Yes                                           |
| XML plan                       | Showplan XML               | EXPLAIN XML                     | No native equivalent                          |
| JSON plan                      | No native Showplan JSON    | Yes                             | Yes                                           |
| Text/tree plan                 | Graphical or text          | Yes                             | TREE                                          |
| Actual cardinality             | Yes                        | Yes                             | Yes                                           |
| Execution counts               | Yes                        | Loops                           | Loops                                         |
| Operator-level timing          | Available, scope-dependent | Yes                             | Yes                                           |
| Buffer-access instrumentation  | Available                  | BUFFERS                         | More limited in plan                          |
| Operator spill information     | Available                  | Available for relevant nodes    | More limited                                  |
| Explicit query memory grant    | Yes                        | No equivalent global grant      | No equivalent global grant                    |
| Native intra-query parallelism | Yes                        | Yes                             | Not general-purpose InnoDB SELECT parallelism |
| Historical query statistics    | Query Store, DMVs          | Statistics views and extensions | Performance Schema                            |
| Native adaptive query features | Extensive                  | Different mechanisms            | Different mechanisms                          |

The absence of a particular metric does not imply that the engine has no associated resource consumption. It means the resource must be investigated through a different instrumentation mechanism.

## **4. Collecting estimated and actual execution plans**

### **4.1 SQL Server — estimated execution plan**

```
SET SHOWPLAN_XML ON;
GO

SELECT
    order_id,
    user_id,
    total_amount
FROM dbo.orders
WHERE user_id = 10001;
GO

SET SHOWPLAN_XML OFF;
GO
```

This produces the optimizer's selected plan without executing the SELECT statement.

### **4.2 SQL Server — actual execution plan**

```
SET STATISTICS XML ON;
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    order_id,
    user_id,
    total_amount
FROM dbo.orders
WHERE user_id = 10001;

SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

In SQL Server Management Studio:

| Action                           | Shortcut           |
| -------------------------------- | ------------------ |
| Display estimated execution plan | Ctrl + L           |
| Include actual execution plan    | Ctrl + M           |
| Execute query                    | F5                 |
| Save plan                        | Save as `.sqlplan` |

SQL Server's actual plan includes runtime measurements and warnings where available. Appropriate SHOWPLAN permissions are required.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



### **4.3 PostgreSQL 18**

Estimated plan:

```
EXPLAIN (
    FORMAT JSON,
    VERBOSE,
    COSTS
)
SELECT order_id, user_id, total_amount
FROM orders
WHERE user_id = 10001;
```

Actual plan:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS,
    SUMMARY,
    FORMAT JSON
)
SELECT order_id, user_id, total_amount
FROM orders
WHERE user_id = 10001;
```

Cardinality-focused collection without detailed operator timing:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    TIMING OFF,
    FORMAT JSON
)
SELECT order_id, user_id, total_amount
FROM orders
WHERE user_id = 10001;
```

Disabling node timing can reduce instrumentation overhead when collecting row counts rather than diagnosing precise operator duration. PostgreSQL 18 also supports additional EXPLAIN options for investigating memory used during planning and output serialization.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



### **4.4 MySQL 8.4 LTS**

Estimated tree:

```
EXPLAIN FORMAT=TREE
SELECT order_id, user_id, total_amount
FROM orders
WHERE user_id = 10001;
```

Actual tree:

```
EXPLAIN ANALYZE FORMAT=TREE
SELECT order_id, user_id, total_amount
FROM orders
WHERE user_id = 10001;
```

Traditional JSON format:

```
SET SESSION explain_json_format_version = 1;

EXPLAIN FORMAT=JSON
SELECT order_id, user_id, total_amount
FROM orders
WHERE user_id = 10001;
```

Access-path-based JSON format:

```
SET SESSION explain_json_format_version = 2;

EXPLAIN FORMAT=JSON
SELECT order_id, user_id, total_amount
FROM orders
WHERE user_id = 10001;

EXPLAIN ANALYZE FORMAT=JSON
SELECT order_id, user_id, total_amount
FROM orders
WHERE user_id = 10001;
```

MySQL 8.4 defaults to JSON format version 1. Version 2 uses an access-path representation that is better suited to tree-oriented analysis and supports JSON runtime analysis. A parser must distinguish the two formats rather than assuming that every MySQL JSON document has the same schema.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+2



### **4.5 Production safety**

Actual plan collection executes the statement.

For a SELECT, this can still consume significant CPU, memory, locks and storage bandwidth.

For INSERT, UPDATE, DELETE and other modifying statements, actual plan collection can produce real changes. A rollback in an isolated laboratory may be appropriate, but it does not eliminate every possible side effect, such as sequence advancement or external operations.

Never execute an expensive production query merely to obtain its plan without evaluating operational risk.

## **5. Reading the execution plan tree**

Consider the following illustrative query plan:

Figure 2 — Simplified capstone execution tree. The HAVING filter is omitted from the diagram for readability. Data flows upward.

The most important observation is not that the query returns five rows.

It is that the engine processes 72 million intermediate rows to produce those five rows.

### **5.1 Reading direction**

| Engine                    | Typical visual interpretation             |
| ------------------------- | ----------------------------------------- |
| SQL Server graphical plan | Right to left, following arrows           |
| PostgreSQL text plan      | Read nested child nodes upward            |
| MySQL TREE                | Read indented child nodes upward          |
| Normalized tree           | Leaves produce data; parents consume data |

However, execution control and row flow are not identical.

In an iterator-based execution model, a parent requests rows from its children. Rows are returned from the children to the parent.

Conceptually:

```
Parent.Next()
    Child.Next()
        Grandchild.Next()
        Return row
    Return processed row
Return final row
```

Blocking operators, parallel exchanges and vectorized execution introduce additional behavior beyond this simplified pull model.

## **6. Estimated cost is not elapsed time**

Suppose a PostgreSQL operator reports:

```
Hash Join
(cost=1000.00..85000.00 rows=3600 width=64)
```

Interpretation:

| Property | Meaning                              |
| -------- | ------------------------------------ |
| 1000.00  | Estimated startup cost               |
| 85000.00 | Estimated total cost                 |
| 3600     | Estimated output rows                |
| 64       | Estimated average row width in bytes |

These cost values are optimizer units, not milliseconds.

Similarly, SQL Server's estimated operator cost percentage is not a measured percentage of query duration.

MySQL optimizer cost values must also be interpreted within its own cost model.

Never compare:

```
SQL Server cost = 100
PostgreSQL cost = 100
MySQL cost = 100
```

as if all three represent the same amount of physical work.

Cross-engine comparisons should instead use measured resource consumption, latency, cardinality, access amplification and throughput.

## **7. Operator timing and execution scopes**

### **7.1 PostgreSQL actual timing**

Illustrative plan:

```
Nested Loop
(actual time=0.030..900.000 rows=150000 loops=1)

  -> Index Scan on users
     (actual time=0.010..100.000 rows=150000 loops=1)

  -> Index Scan on orders
     (actual time=0.002..0.004 rows=1 loops=150000)
```

The inner scan executes 150,000 times.

Its approximate cumulative output:

\\[ 1 \times 150,000 = 150,000 \\]

Its approximate accumulated inclusive execution duration:

\\[ 0.004 \times 150,000 = 600\text{ ms} \\]

PostgreSQL reports averaged per-loop runtime measurements for repeated plan-node executions. The loop count must therefore be considered when interpreting output and duration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



### **7.2 MySQL iterator timing**

Illustrative TREE output:

```
-> Nested loop inner join
   (actual time=0.030..900 rows=150000 loops=1)
    -> Index range scan on users
       (actual time=0.010..100 rows=150000 loops=1)
    -> Index lookup on orders
       (actual time=0.002..0.004 rows=1 loops=150000)
```

The inner iterator's output and timing must likewise be interpreted in conjunction with its loop count.

### **7.3 SQL Server runtime counters**

Illustrative Showplan fragment:

```
<RelOp
    NodeId="4"
    PhysicalOp="Index Seek"
    LogicalOp="Index Seek"
    EstimateRows="1">

    <RunTimeInformation>
        <RunTimeCountersPerThread
            Thread="0"
            ActualRows="150000"
            ActualExecutions="150000"
            ActualRowsRead="150000"
            ActualElapsedms="600"
            ActualCPUms="400"/>
    </RunTimeInformation>

</RelOp>
```

Here, `ActualRows` is already an accumulated counter for the reported thread. Multiplying it again by `ActualExecutions` would be incorrect.

The SQL Server runtime model exposes execution and row counters through Showplan instrumentation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **7.4 Normalization rules**

| Metric               | SQL Server                             | PostgreSQL                 | MySQL TREE                                        |
| -------------------- | -------------------------------------- | -------------------------- | ------------------------------------------------- |
| Reported actual rows | Accumulated per thread                 | Average per loop           | Average per loop                                  |
| Cumulative output    | Sum compatible thread row counts       | Rows × loops               | Rows × loops                                      |
| Execution count      | ActualExecutions                       | Actual Loops               | loops                                             |
| Estimated rows       | Interpret operator and execution scope | Per invocation             | Generally per invocation                          |
| Elapsed timing       | Scope-dependent counters               | Average inclusive per loop | Average iterator timing                           |
| Worker durations     | Do not blindly sum as wall time        | Inspect worker scope       | Generally not applicable to ordinary InnoDB plans |

## **7.5 Inclusive versus exclusive timing**

Consider a serial, non-overlapping execution tree:

Child A: 30%Child B: 50%Join: 20%

Under compatible serial timing assumptions:

\\[ T\_{\text{exclusive}} \approx T\_{\text{inclusive}}-\sum T\_{\text{children}} \\]

\\[ 1,000-300-500=200\text{ ms} \\]

This calculation is not universally valid.

It can fail when:

- Children execute concurrently.
- Parent and child timers overlap differently.
- Parallel worker measurements represent different scopes.
- Nodes execute different numbers of loops without normalization.
- Instrumentation measures CPU time instead of wall-clock time.
- Asynchronous I/O or exchanges overlap processing.

A production analysis toolkit should return **unknown** rather than invent an exclusive duration when it cannot establish compatible timing scopes.

## **7.6 Critical-path analysis**

A query's wall-clock duration is governed by the longest dependency path, including waiting and synchronization.

#### **Illustrative parallel execution timeline**

Worker 3 determines the completion time of this parallel stage.

Accumulated worker duration:

\\[ 1.2+1.8+2.7+1.4=7.1\text{ worker-seconds} \\]

Stage wall-clock duration, assuming simultaneous starts:

\\[ \max(1.2,1.8,2.7,1.4)=2.7\text{ seconds} \\]

Summing worker durations gives accumulated worker time, not query wall-clock time.

# **Phase B — Cardinality and physical operator forensics**

## **8. Cardinality error analysis**

Cardinality estimation is one of the most important inputs to cost-based optimization.

An estimation error can affect:

- Join ordering.
- Join algorithms.
- Index selection.
- Memory allocation.
- Parallel execution.
- Aggregation strategy.
- Materialization.
- Temporary storage requirements.

### **8.1 Q-error**

For nonzero estimated and actual cardinalities:

\\[ Q(E,A)=\max\left(\frac{A}{E},\frac{E}{A}\right) \\]

Where:

- \\(E\\) is estimated cardinality.
- \\(A\\) is actual cardinality.

Zero-cardinality handling:

\\[ Q(E,A)= \begin{cases} 1 & E=A=0\\\ \infty & E=0,A>0\\\ \infty & A=0,E>0\\\ \max(A/E,E/A)&\text{otherwise} \end{cases} \\]

An alternative smoothed metric is possible, but it must be explicitly identified as a different convention.

### **Interactive cardinality forensic calculator**

Estimated rows

Actual rows

Q-error

# **500×**

Estimation direction

## **Underestimate**

Estimated

300

Actual

150,000

Severe estimation error. Investigate statistics, correlation, parameter sensitivity and downstream amplification.

Reset to capstone values

Q-error is a diagnostic indicator, not an automatic performance severity classification. A 500× error on a cheap one-time operator might matter less than a 3× error on a heavily repeated lookup.

## **9. Cardinality error propagation in the capstone**

Use the established scenario throughout this lesson.

| Operator stage   | Illustrative estimate | Actual scenario | Q-error |
| ---------------- | --------------------- | --------------- | ------- |
| Eligible users   | 300                   | 150,000         | 500×    |
| Completed orders | 1,200                 | 600,000         | 500×    |
| Qualifying items | 3,600                 | 1,800,000       | 500×    |
| Reviews join     | 144,000               | 72,000,000      | 500×    |
| Category groups  | Unknown               | 3,500           | Unknown |
| HAVING output    | Unknown               | 1,240           | Unknown |
| Top-N            | 5                     | 5               | 1×      |

The intermediate estimates of 1,200, 3,600 and 144,000 are illustrative derivations, assuming the optimizer estimates the downstream fan-out ratios correctly. They are not captured engine estimates.

#### **Cardinality error propagation**

Estimated

Actual

**Eligible users**

300

150,000

**Orders**

1,200

600,000

**Order items**

3,600

1,800,000

**Review join**

144,000

72,000,000

Logarithmic bar lengths. Actual-to-estimated ratio is 500× at each illustrated stage.

### **9.1 The earliest root cause**

The earliest demonstrated cardinality error occurs in the eligible-user selection:

```
WHERE country_code IN ('SG', 'MY')
  AND tier IN ('premium', 'enterprise')
```

Potential explanations include:

- Strong correlation between country and customer tier.
- Outdated statistics.
- Skewed customer distributions.
- Parameter-sensitive selectivity.
- Inadequate multi-column statistics.
- Different data distributions from those used when the plan was compiled.

The review join introduces a separate problem: legitimate relational fan-out that is incompatible with the intended financial aggregation.

Correcting statistics may improve the execution strategy, but it does not correct inflated revenue.

**The capstone therefore contains two independent problems: a performance estimation error and a business-correctness error.**

## **10. Access amplification**

Access amplification measures how much data an operator examines relative to the amount it returns.

\\[ A\_{\text{access}}= \frac{\text{Rows examined}}{\text{Rows returned}} \\]

Example:

```
Physical operator: Index Seek

Actual Rows Read:  5,000,000
Actual Rows:          10,000
```

\\[ A\_{\text{access}}= \frac{5,000,000}{10,000}=500 \\]

The operator is an Index Seek, but it performs highly inefficient data access.

### **10.1 Seek predicate versus residual predicate**

99.8% of examined rows are discarded.

Example query:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed'
  AND created_at >= '2026-10-01';
```

Baseline index:

```
CREATE INDEX ix_orders_user
ON orders(user_id);
```

Potential improved SQL Server index:

```
CREATE INDEX ix_orders_user_status_date
ON dbo.orders(user_id, status, created_at)
INCLUDE (order_id, total_amount);
```

PostgreSQL:

```
CREATE INDEX ix_orders_user_status_date
ON orders(user_id, status, created_at)
INCLUDE (order_id, total_amount);
```

MySQL:

```
CREATE INDEX ix_orders_user_status_date
ON orders(
    user_id,
    status,
    created_at,
    total_amount
);
```

For InnoDB, the primary key is present in secondary index records, so a primary-key `order_id` usually need not be explicitly appended for coverage.

PostgreSQL index-only access additionally depends on heap-page visibility information.

### **10.2 Cross-engine evidence**

| SQL Server       | PostgreSQL                                             | MySQL                                   |
| ---------------- | ------------------------------------------------------ | --------------------------------------- |
| Actual Rows Read | Actual Rows + Rows Removed by Filter, where compatible | Iterator output and filter child output |
| Seek Predicates  | Index Cond                                             | Index access condition                  |
| Predicate        | Filter                                                 | Attached condition / filter             |
| Key Lookup       | Heap fetches or heap access, not an exact equivalent   | Clustered primary-key lookup            |
| Logical reads    | Shared buffer hit/read counts                          | Handler and Performance Schema metrics  |

Always check metric scope. PostgreSQL's rows removed by filter may be averaged per loop, while MySQL statement-wide rows examined is not automatically attributable to an individual operator.

## **11. Nested Loop and repeated lookup forensics**

A Nested Loop is often optimal for a small outer population with inexpensive inner access.

The problem is repeated execution amplification.

\\[ W\_{\text{NL}}\approx W\_{\text{outer}}+ N\_{\text{outer}}\times W\_{\text{inner}} \\]

Consider the capstone:

```
Nested Loop
├── Eligible users
│   Estimated: 300
│   Actual: 150,000
└── Index Seek on orders
    Executions: 150,000
    Average rows: 4
    Total rows: 600,000
```

The optimizer expected approximately 300 inner executions.

Actual executions:

\\[ 150,000 \\]

Execution amplification:

\\[ 150,000/300=500 \\]

### **11.1 Repeated lookup calculator**

Outer rows / lookup executions

### **150,000**

Logical page reads per lookup

**4**

Average lookup service time

**20 μs**

Total logical page reads

# **600,000**

Accumulated lookup service time

# **3.00 s**

Lookup amplification vs. 300 expected

## **500.0×**

Logical 8 KiB page volume

## **4.58 GiB**

Illustrative workload model. Logical page volume is not physical disk traffic; the page-size assumption is 8 KiB. Accumulated service time is not necessarily elapsed time.

At the default values, 150,000 lookup executions produce 600,000 logical page accesses and three seconds of modeled accumulated service time.

### **11.2 Possible optimizations**

A covering index eliminates some repeated base-table accesses.

Corrected statistics may cause the optimizer to choose a Hash Join or another join order.

Preaggregation can reduce the number of outer rows.

Memoization can help when the same lookup key appears repeatedly.

Do not replace every Nested Loop with a Hash Join. The correct choice depends on the actual input cardinality, row width, indexing, memory and selectivity.

## **12. Hash Join forensics**

Figure 3 — Conceptual hash build, probe and spill architecture. Exact partitioning algorithms differ by engine.

An approximate memory-sizing model:

\\[ M\_{\text{hash}}\approx \frac{N\_{\text{build}}\times B\_{\text{entry}}}{L} +M\_{\text{other}} \\]

Where:

- \\(N\_{\text{build}}\\): build rows.
- \\(B\_{\text{entry}}\\): modeled bytes per hash entry.
- \\(L\\): assumed load factor.
- \\(M\_{\text{other}}\\): additional metadata and workspace.

For 150,000 rows, 64 bytes per entry and a modeled load factor of 0.75:

\\[ M\approx \frac{150,000\times64}{0.75} =12,800,000\text{ bytes} \\]

Approximately 12.21 MiB, before additional overhead.

If the estimate is only 300 rows:

\\[ M\_{\text{estimated}}\approx25,600\text{ bytes} \\]

This is a sizing illustration, not the actual allocation formula of any of the three engines.

### **Hash Join evidence**

| Investigation      | SQL Server                   | PostgreSQL                | MySQL                               |
| ------------------ | ---------------------------- | ------------------------- | ----------------------------------- |
| Build population   | Build child actual rows      | Hash child actual rows    | Hash input subtree                  |
| Memory consumption | Grant and runtime properties | Hash memory usage         | Available memory instrumentation    |
| Spill              | Spill warnings               | Batches and temporary I/O | File I/O and other runtime evidence |
| Misestimation      | Estimated/actual rows        | Plan Rows / Actual Rows   | Estimated and actual rows           |
| Skew               | Worker counters              | Worker-level evidence     | Iterator/workload evidence          |

The first question for a spilling Hash Join should be whether the input is unexpectedly large or wide, not simply whether more memory can be allocated.

## **13. Merge Join forensics**

A Merge Join consumes inputs ordered by join keys.

```
Merge Join
├── Ordered input A
└── Ordered input B
```

If both inputs are already ordered, its matching phase can be highly efficient.

If neither input is ordered:

```
Merge Join
├── Sort
│   └── Scan A
└── Sort
    └── Scan B
```

Approximate comparison model:

\\[ W\approx N_A\log_2N_A+ N_B\log_2N_B+ N_A+N_B \\]

Additional work can arise from duplicate join keys and many-to-many matching.

Forensic questions include:

- Were the input sorts necessary?
- Did either sort spill?
- Are existing indexes able to provide useful ordering?
- Are duplicate-key groups causing additional buffering or rescanning?
- Is output fan-out larger than expected?

SQL Server and PostgreSQL support general-purpose Merge Join operators. MySQL 8.4 does not expose an equivalent general-purpose Merge Join operator for ordinary InnoDB SELECT workloads.

## **14. Spool, Materialize and Memoize forensics**

| Mechanism              | Primary purpose                       | Investigation                              |
| ---------------------- | ------------------------------------- | ------------------------------------------ |
| SQL Server Table Spool | Reuse or preserve intermediate rows   | Rebinds, rewinds, tempdb activity          |
| SQL Server Index Spool | Build indexed intermediate access     | Build cost, repeated reuse                 |
| PostgreSQL Materialize | Rescan previously produced tuples     | Loops, temporary I/O                       |
| PostgreSQL Memoize     | Cache parameterized inner results     | Hits, misses, evictions, overflows         |
| MySQL materialization  | Store derived or intermediate results | Materialization iterator, temporary tables |

### **14.1 Memoization example**

```
Nested Loop
├── Outer scan: 1,000,000 rows
└── Memoize
    Cache Hits:   990,000
    Cache Misses:  10,000
    └── Index Scan
        Loops: 10,000
```

Cache hit ratio:

\\[ 990,000/1,000,000=99\\% \\]

Underlying lookup reduction:

\\[ 1,000,000/10,000=100\times \\]

The optimization is effective because only 10,000 distinct parameter keys require underlying index access.

### **14.2 Rebinds and rewinds**

A rebind generally indicates that a parameterized operator must be initialized for a changed input context.

A rewind generally indicates a rescan under an unchanged context.

For SQL Server operators exposing these properties, a high rewind count may demonstrate useful spool reuse, while repeated rebinds can indicate expensive rebuilding.

The precise interpretation is operator-specific.

## **15. Sort and aggregation forensics**

Consider a Sort consuming 72 million rows, each modeled at 64 bytes.

\\[ 72,000,000\times64 =4,608,000,000\text{ bytes} \\]

Approximately 4.29 GiB of raw payload, excluding tuple overhead, pointers, buffers and sorting metadata.

Comparison-based sorting complexity:

\\[ O(N\log N) \\]

The important question is whether the Sort actually needs to receive all 72 million rows.

For the capstone, aggregation factorization can remove the large review fan-out before the aggregation stage.

The same principle applies to:

- `DISTINCT`
- `COUNT(DISTINCT ...)`
- Window functions
- Stream aggregation
- Hash aggregation
- Ordered grouping

A query that ultimately returns five rows may nevertheless need to process its full qualifying input unless a valid early-termination strategy is available.

# **Phase C — Runtime resource forensics**

## **16. Memory architecture and query memory analysis**

A query may be slow because it cannot acquire sufficient execution memory, because it spills intermediate results to disk, or because other queries consume resources that it needs.

These are different failure modes.

### **16.1 Cross-engine memory architecture**

#### **SQL Server**

#### **PostgreSQL**

#### **MySQL / InnoDB**

Conceptual memory models. These diagrams omit many engine-specific allocations and internal resource managers.

### **16.2 SQL Server memory grants**

An illustrative actual plan contains:

```
<MemoryGrantInfo
    SerialRequiredMemory="1024"
    SerialDesiredMemory="32768"
    RequestedMemory="65536"
    GrantedMemory="65536"
    MaxUsedMemory="8192"
    GrantWaitTime="0"/>
```

Memory sizes in this fragment are expressed in KiB.

| Property        | Value  | Interpretation                      |
| --------------- | ------ | ----------------------------------- |
| RequestedMemory | 64 MiB | Requested workspace                 |
| GrantedMemory   | 64 MiB | Reserved workspace                  |
| MaxUsedMemory   | 8 MiB  | Maximum observed utilization        |
| GrantWaitTime   | 0 ms   | No observed grant acquisition delay |

Memory utilization:

\\[ U=\frac{8}{64}\times100=12.5\\% \\]

Unused grant capacity:

\\[ 64-8=56\text{ MiB} \\]

If 100 similar queries execute concurrently, their aggregate grants would be approximately 6.25 GiB, while modeled peak usage would be 0.78 GiB if their individual peak usage occurred together.

The difference represents potentially significant concurrency pressure.

### **16.3 Investigating SQL Server memory grants**

```
SELECT
    mg.session_id,
    mg.request_id,
    mg.dop,
    mg.request_time,
    mg.grant_time,
    mg.requested_memory_kb,
    mg.required_memory_kb,
    mg.granted_memory_kb,
    mg.used_memory_kb,
    mg.max_used_memory_kb,
    mg.wait_time_ms,
    st.text AS sql_text
FROM sys.dm_exec_query_memory_grants AS mg
OUTER APPLY sys.dm_exec_sql_text(mg.sql_handle) AS st
ORDER BY mg.requested_memory_kb DESC;
```

Inspect queries currently waiting for memory:

```
SELECT *
FROM sys.dm_exec_query_memory_grants
WHERE grant_time IS NULL;
```

Inspect semaphore capacity:

```
SELECT *
FROM sys.dm_exec_query_resource_semaphores;
```

A query waiting on `RESOURCE_SEMAPHORE` has not yet obtained sufficient execution workspace. This differs from an executing query that has already received a grant but spills intermediate data to tempdb.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **17. PostgreSQL work_mem and hash memory**

PostgreSQL does not allocate one SQL Server-style global memory grant for the entire query.

Its execution memory is influenced by settings such as:

```
SHOW work_mem;
SHOW hash_mem_multiplier;
SHOW maintenance_work_mem;
SHOW shared_buffers;
SHOW max_parallel_workers_per_gather;
```

`work_mem` generally applies to individual eligible execution operations. Hash operations can use a limit derived from `work_mem × hash_mem_multiplier`.

### **Interactive concurrency memory calculator**

work_mem

**32 MiB**

Hash memory multiplier2.0

Concurrent queries

### **40**

Independent Sort operators

**2**

Independent Hash operators

**2**

Participating processes per query

**3**

Modeled workspace per query

# **576 MiB**

Concurrent modeled workspace

# **22.50 GiB**

Conservative multiplicative model assuming independent allocations active simultaneously. Shared parallel hash tables, operator lifetimes and actual memory consumption can differ significantly.

At the default calculator settings:

\\[ M\_{\text{process}}=2(32)+2(32)(2)=192\text{ MiB} \\]

\\[ M\_{\text{query}}=192\times3=576\text{ MiB} \\]

\\[ M\_{\text{workload}}=576\times40=22.5\text{ GiB} \\]

This demonstrates why globally increasing `work_mem` can destabilize a concurrent production workload. PostgreSQL documents these settings as operation-level memory controls rather than a total per-query memory budget.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



### **17.1 Diagnosing PostgreSQL spills**

```
Sort
  Sort Key: revenue DESC
  Sort Method: external merge
  Disk: 524288kB
  Buffers: temp read=65536 written=65536
```

Interpretation:

- The Sort could not remain entirely in memory.
- External merge sorting was used.
- Temporary storage was consumed.
- The plan records temporary block accesses.

For a Hash operator:

```
Hash
  Buckets: 262144
  Batches: 32
  Memory Usage: 16384kB
```

Multiple batches indicate partitioned hash processing. Correlate with temporary I/O and the parent join's runtime evidence.

Controlled session-level experiment:

```
BEGIN;

SET LOCAL work_mem = '4MB';

EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM order_items
ORDER BY unit_price, quantity;

SET LOCAL work_mem = '64MB';

EXPLAIN (ANALYZE, BUFFERS)
SELECT *
FROM order_items
ORDER BY unit_price, quantity;

ROLLBACK;
```

On a sufficiently large dataset, compare sort method, disk usage and execution time. A spill is not guaranteed at either setting because the selected plan and input size determine the outcome.

## **18. MySQL temporary tables and filesort**

Investigate session configuration:

```
SHOW SESSION VARIABLES
WHERE Variable_name IN (
    'sort_buffer_size',
    'join_buffer_size',
    'tmp_table_size',
    'internal_tmp_mem_storage_engine'
);

SHOW GLOBAL VARIABLES
WHERE Variable_name IN (
    'temptable_max_ram',
    'temptable_max_mmap',
    'innodb_buffer_pool_size'
);
```

Collect session status before and after the target query:

```
SHOW SESSION STATUS
WHERE Variable_name IN (
    'Created_tmp_tables',
    'Created_tmp_disk_tables',
    'Sort_merge_passes',
    'Sort_rows',
    'Sort_scan'
);
```

Important interpretation:

| Observation                     | Meaning                                    |
| ------------------------------- | ------------------------------------------ |
| `Using filesort`                | An additional sorting strategy is used     |
| `Using temporary`               | Intermediate temporary-table processing    |
| Increased disk temporary tables | Evidence of disk-based temporary tables    |
| Increased sort merge passes     | Evidence relevant to multi-pass sorting    |
| High temporary file I/O         | Possible spill or materialization pressure |

`Using filesort` does not prove that sorting occurred on disk. MySQL can execute filesort entirely in memory. Temporary-table counters also do not capture every possible overflow mechanism.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **19. Parallelism and worker skew**

Parallel execution is effective when work can be distributed evenly and coordination overhead remains acceptable.

Consider a repartition exchange distributing rows by a customer or category key.

Parallel skew: one worker receives 70% of the data.

### **19.1 Skew calculations**

Average worker population:

\\[ N\_{\text{avg}}=\frac{1,000,000}{4}=250,000 \\]

Maximum-to-average skew:

\\[ S=\frac{700,000}{250,000}=2.8 \\]

Under a simplified equal-processing-rate model, parallel efficiency is bounded by:

\\[ \eta=\frac{\sum N_i}{P\times\max N_i} \\]

\\[ \eta=\frac{1,000,000}{4\times700,000}=35.7\\% \\]

### **19.2 Amdahl's Law**

If 90% of a workload can be parallelized:

\\[ Speedup(P)=\frac{1}{0.10+\frac{0.90}{P}} \\]

Parallelizable work

**90%**

Workers

**8**

Ideal speedup

# **4.71×**

Ideal parallel efficiency

# **58.8%**

Ideal Amdahl model. Actual speedup is affected by skew, synchronization, memory bandwidth and scheduling.

### **19.3 Parallel diagnostics**

SQL Server:

```
SELECT
    session_id,
    request_id,
    dop,
    parallel_worker_count,
    cpu_time,
    total_elapsed_time,
    wait_type,
    wait_time
FROM sys.dm_exec_requests
WHERE session_id > 50;
```

PostgreSQL:

```
EXPLAIN (
    ANALYZE,
    VERBOSE,
    BUFFERS,
    FORMAT JSON
)
SELECT product_id, SUM(quantity)
FROM order_items
GROUP BY product_id;
```

Inspect:

```
Workers Planned
Workers Launched
Workers
Gather
Gather Merge
Partial Aggregate
Finalize Aggregate
```

SQL Server `MAXDOP` does not mean the maximum number of workers used by the entire query in all circumstances. Multiple parallel branches can require additional workers.

Similarly, PostgreSQL workers planned and workers launched can differ because worker availability is limited.

## **20. CPU versus elapsed time**

Suppose an execution reports:

| Metric               | Query A         | Query B |
| -------------------- | --------------- | ------- |
| Elapsed              | 10 s            | 10 s    |
| CPU                  | 9.8 s           | 0.3 s   |
| Dominant observation | CPU consumption | Waiting |

Query A requires investigation of computational work: joins, scans, expressions, aggregation or sorting.

Query B requires investigation of delays: locks, storage, memory grants, network communication or other waits.

For a parallel query:

```
Elapsed time: 4 seconds
Total CPU time: 20 seconds
```

Average effective CPU concurrency:

\\[ 20/4=5 \\]

This means approximately five CPU cores' worth of average CPU consumption over the interval. It does not prove that exactly five workers participated.

### **20.1 SQL Server scheduler diagnostics**

```
SELECT
    scheduler_id,
    current_tasks_count,
    runnable_tasks_count,
    current_workers_count,
    active_workers_count,
    work_queue_count
FROM sys.dm_os_schedulers
WHERE status = 'VISIBLE ONLINE';
```

Persistent runnable queues, combined with high host CPU and query CPU consumption, can indicate CPU scheduling pressure.

## **21. Storage and transaction-log forensics**

### **21.1 Essential storage relationships**

\\[ Throughput=IOPS\times AverageIOSize \\]

For 20,000 IOPS with 8 KiB operations:

\\[ 20,000\times8,192 =163,840,000\text{ bytes/s} \\]

Approximately 156.25 MiB/s.

Using Little's Law for a stable I/O subsystem:

\\[ QueueDepth\approx IOPS\times Latency \\]

At 20,000 IOPS and 5 ms average latency:

\\[ 20,000\times0.005=100 \\]

The modeled average number of outstanding operations is 100.

### **21.2 SQL Server file I/O**

```
SELECT
    DB_NAME(v.database_id) AS database_name,
    f.name AS logical_file_name,
    f.type_desc,
    v.num_of_reads,
    v.num_of_writes,
    v.num_of_bytes_read,
    v.num_of_bytes_written,
    v.io_stall_read_ms,
    v.io_stall_write_ms,
    1.0 * v.io_stall_read_ms /
        NULLIF(v.num_of_reads, 0) AS avg_read_ms,
    1.0 * v.io_stall_write_ms /
        NULLIF(v.num_of_writes, 0) AS avg_write_ms
FROM sys.dm_io_virtual_file_stats(NULL, NULL) AS v
JOIN sys.master_files AS f
    ON f.database_id = v.database_id
   AND f.file_id = v.file_id;
```

These are cumulative counters. For incident analysis, collect two samples and calculate deltas.

For example:

\\[ Latency\_{\text{interval}}= \frac{\Delta IOStall}{\Delta IOCount} \\]

Do not subtract two cumulative average-latency values to obtain interval latency.

### **21.3 PostgreSQL storage and WAL**

```
SELECT * FROM pg_stat_io;

SELECT * FROM pg_stat_wal;

SELECT * FROM pg_stat_checkpointer;

SELECT * FROM pg_stat_database;
```

Investigate:

```
SHOW track_io_timing;
SHOW track_wal_io_timing;
```

Some timing measurements require instrumentation settings to be enabled.

### **21.4 MySQL storage and redo**

```
SELECT
    EVENT_NAME,
    COUNT_READ,
    COUNT_WRITE,
    SUM_TIMER_READ,
    SUM_TIMER_WRITE,
    SUM_NUMBER_OF_BYTES_READ,
    SUM_NUMBER_OF_BYTES_WRITE
FROM performance_schema.file_summary_by_event_name
ORDER BY SUM_TIMER_WAIT DESC;
```

```
SHOW ENGINE INNODB STATUS;
```

Inspect redo-log activity, checkpoint behavior, pending I/O and transaction history.

### **21.5 Cross-engine transaction durability**

Conceptual write-ahead durability flow for synchronous durable commits. Group commit and configurable durability policies introduce variations.

Transaction latency can be dominated by log flushing even when data-page reads are inexpensive.

Increasing buffer-cache capacity will not necessarily solve a synchronous log-write bottleneck.

## **22. Wait-event correlation**

| Symptom                  | SQL Server evidence                    | PostgreSQL evidence           | MySQL evidence                    |
| ------------------------ | -------------------------------------- | ----------------------------- | --------------------------------- |
| CPU pressure             | Runnable queues, `SOS_SCHEDULER_YIELD` | Active backends, host CPU     | CPU metrics and active statements |
| Storage reads            | `PAGEIOLATCH_*`                        | `IO` wait events              | InnoDB data-file waits            |
| Log durability           | `WRITELOG`                             | WAL write/sync waits          | Redo/binlog file waits            |
| Memory acquisition       | `RESOURCE_SEMAPHORE`                   | No direct equivalent          | No direct equivalent              |
| Lock blocking            | `LCK_M_*`                              | Lock wait events              | Data lock waits                   |
| Worker starvation        | `THREADPOOL`                           | Worker/connection constraints | Thread/connection constraints     |
| Parallel synchronization | Exchange-related waits                 | Parallel/IPC waits            | No general equivalent             |
| Buffer synchronization   | `PAGELATCH_*`                          | Buffer-related LWLocks        | InnoDB synchronization waits      |

Wait types are evidence, not diagnoses by themselves.

For example, SQL Server `CXPACKET` and `CXCONSUMER` observations must be interpreted with the actual parallel plan, worker distribution and workload.

### **SQL Server active requests**

```
SELECT
    r.session_id,
    r.status,
    r.blocking_session_id,
    r.wait_type,
    r.wait_time,
    r.cpu_time,
    r.total_elapsed_time,
    r.logical_reads,
    r.reads,
    r.writes,
    t.text
FROM sys.dm_exec_requests AS r
OUTER APPLY sys.dm_exec_sql_text(r.sql_handle) AS t
WHERE r.session_id <> @@SPID;
```

### **PostgreSQL active requests**

```
SELECT
    pid,
    state,
    wait_event_type,
    wait_event,
    query_start,
    xact_start,
    pg_blocking_pids(pid) AS blockers,
    query
FROM pg_stat_activity
WHERE state <> 'idle';
```

### **MySQL active requests**

```
SELECT
    THREAD_ID,
    EVENT_NAME,
    SQL_TEXT,
    TIMER_WAIT,
    LOCK_TIME,
    ROWS_EXAMINED,
    ROWS_SENT
FROM performance_schema.events_statements_current
WHERE SQL_TEXT IS NOT NULL;
```

Relevant Performance Schema instruments and consumers must be enabled.

## **23. Blocking, deadlocks and connection-pool exhaustion**

A database incident can occur without a significant execution-plan regression.

### **Interactive connection-pool capacity model**

Incoming database operations per second

**200**

Average connection holding time

**800 ms**

Connection-pool capacity

**100**

Modeled concurrency demand

# **160.0**

Demand / capacity

# **160.0%**

Idealized capacity at the specified holding time: 125.0 operations/s.

The offered workload exceeds modeled pool capacity. Queuing or rejected requests should be expected unless holding time or arrival rate decreases.

Little's Law:

\\[ L=\lambda W \\]

At 200 operations per second and 800 ms connection holding time:

\\[ L=200\times0.8=160 \\]

A pool of 100 connections cannot sustain this offered workload at that holding time without queuing, shedding load or otherwise changing the operating conditions.

Increasing the pool can worsen database overload. First investigate why connections are being held for so long.

# **Phase D — Optimizer and historical plan forensics**

## **24. Parameter sensitivity and parameter sniffing**

Consider a customer transaction query:

```
SELECT order_id, total_amount, created_at
FROM orders
WHERE user_id = @user_id;
```

Two customers have very different histories.

| Customer   | Orders    | Suitable potential strategy                   |
| ---------- | --------- | --------------------------------------------- |
| Customer A | 5         | Index Seek with lookups                       |
| Customer B | 2,000,000 | Broader scan or alternative covering strategy |

A reusable plan optimized for Customer A may be inefficient for Customer B.

Different parameter populations can require different physical plans.

### **24.1 SQL Server version-dependent features**

| Feature                                     | SQL Server 2022 | SQL Server 2025 | Compatibility requirement           |
| ------------------------------------------- | --------------- | --------------- | ----------------------------------- |
| Parameter Sensitive Plan optimization       | Yes             | Yes, enhanced   | 160+; newer enhancements at 170     |
| Optional Parameter Plan Optimization        | No              | Yes             | 170                                 |
| Batch-mode adaptive joins                   | Yes             | Yes             | 140+                                |
| Batch-mode memory grant feedback            | Yes             | Yes             | 140+                                |
| Row-mode memory grant feedback              | Yes             | Yes             | 150+                                |
| Persistent/percentile memory grant feedback | Yes             | Yes             | Additional Query Store requirements |
| CE feedback                                 | Yes             | Yes, enhanced   | Feature-specific                    |
| DOP feedback                                | Yes             | Yes             | 160+, Query Store requirements      |

PSP can create multiple plan variants for eligible parameter-sensitive statements. OPPO addresses eligible optional-parameter patterns, including cases where NULL and non-NULL parameters need different execution strategies. They do not guarantee multiple variants for every parameterized query.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+2



Inspect database configuration:

```
SELECT name, compatibility_level
FROM sys.databases
WHERE database_id = DB_ID();

SELECT name, value
FROM sys.database_scoped_configurations
ORDER BY name;
```

### **24.2 SQL Server diagnostic recompilation**

```
DECLARE @user_id BIGINT = 1;

SELECT
    order_id,
    total_amount,
    created_at
FROM dbo.orders
WHERE user_id = @user_id
OPTION (RECOMPILE);
```

Compare against the reusable plan.

Recompilation can be useful for:

- Rare analytical queries.
- Highly variable parameters.
- Diagnostic comparisons.

Its disadvantages include compilation overhead and reduced reuse. It should not be applied indiscriminately to high-frequency OLTP statements.

### **24.3 PostgreSQL custom versus generic plans**

```
PREPARE customer_orders(bigint) AS
SELECT order_id, total_amount, created_at
FROM orders
WHERE user_id = $1;
```

Test custom plans:

```
SET plan_cache_mode = force_custom_plan;

EXPLAIN (ANALYZE, BUFFERS)
EXECUTE customer_orders(1);
```

Test generic plans:

```
SET plan_cache_mode = force_generic_plan;

EXPLAIN (ANALYZE, BUFFERS)
EXECUTE customer_orders(1);
```

Cleanup:

```
RESET plan_cache_mode;
DEALLOCATE customer_orders;
```

In automatic mode, PostgreSQL normally begins with custom plans and evaluates generic-plan cost against the observed custom-plan cost history after the initial executions. This is not the same mechanism as SQL Server PSP.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **25. Statistics and correlation forensics**

Suppose there are five million users:

```
country_code selectivity = 10%
tier selectivity = 0.06%
```

An independence assumption produces:

\\[ 5,000,000\times0.10\times0.0006=300 \\]

But actual matching users are 150,000.

Actual combined selectivity:

\\[ 150,000/5,000,000=3\\% \\]

Estimated combined selectivity:

\\[ 300/5,000,000=0.006\\% \\]

The example marginal selectivities above illustrate an optimizer multiplication model, but they cannot describe a valid actual distribution producing 150,000 matching users: the intersection cannot exceed either marginal population.

A consistent alternative example is:

\\[ P(A)=0.10,\quad P(B)=0.30 \\]

If the two predicates are correlated, their joint probability can differ substantially from the independence estimate of 3%.

In the given capstone, the 500× discrepancy may therefore require not only correlation but also stale or incorrect marginal estimates, parameter effects, or another optimizer assumption. Do not automatically attribute the full error to correlation alone.

### **SQL Server statistics investigation**

```
DBCC SHOW_STATISTICS
(
    'dbo.users',
    'ix_users_country_tier'
)
WITH STAT_HEADER, DENSITY_VECTOR, HISTOGRAM;
```

```
SELECT
    s.name,
    sp.last_updated,
    sp.rows,
    sp.rows_sampled,
    sp.modification_counter
FROM sys.stats AS s
CROSS APPLY sys.dm_db_stats_properties(
    s.object_id,
    s.stats_id
) AS sp
WHERE s.object_id = OBJECT_ID('dbo.users');
```

Potential correction:

```
CREATE STATISTICS st_users_country_tier
ON dbo.users(country_code, tier);
```

SQL Server multi-column statistics do not provide a complete multidimensional histogram. Understand the density information and leading-column histogram limitations.

### **PostgreSQL extended statistics**

```
CREATE STATISTICS st_users_country_tier
    (dependencies, mcv, ndistinct)
ON country_code, tier
FROM users;

ANALYZE users;
```

```
SELECT *
FROM pg_stats_ext
WHERE tablename = 'users';
```

PostgreSQL multivariate statistics can help the planner represent relationships among columns within a table. They are not a universal solution to all join-selectivity errors.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



### **MySQL histogram investigation**

```
ANALYZE TABLE users;

ANALYZE TABLE users
UPDATE HISTOGRAM ON country_code, tier
WITH 100 BUCKETS;
```

```
SELECT
    SCHEMA_NAME,
    TABLE_NAME,
    COLUMN_NAME,
    HISTOGRAM
FROM information_schema.COLUMN_STATISTICS
WHERE TABLE_NAME = 'users';
```

These are individual column histograms, not PostgreSQL-style multivariate extended statistics.

## **26. Historical plan regressions**

A regression requires comparable historical and current evidence.

0 ms1.5K ms3K ms4.5K ms6K ms08:0009:0010:0011:0012:0013:0014:0015:0016:00

*Illustrative regression timeline: plan change at 12:00, mitigation at 15:00.*

### **26.1 SQL Server Query Store**

```
SELECT
    q.query_id,
    p.plan_id,
    i.start_time,
    i.end_time,
    SUM(rs.count_executions) AS executions,
    SUM(rs.avg_duration * rs.count_executions)
        / NULLIF(SUM(rs.count_executions), 0)
        / 1000.0 AS weighted_avg_duration_ms,
    SUM(rs.avg_cpu_time * rs.count_executions)
        / NULLIF(SUM(rs.count_executions), 0)
        / 1000.0 AS weighted_avg_cpu_ms
FROM sys.query_store_query AS q
JOIN sys.query_store_plan AS p
    ON p.query_id = q.query_id
JOIN sys.query_store_runtime_stats AS rs
    ON rs.plan_id = p.plan_id
JOIN sys.query_store_runtime_stats_interval AS i
    ON i.runtime_stats_interval_id =
       rs.runtime_stats_interval_id
WHERE i.start_time >= DATEADD(
    HOUR, -24, SYSUTCDATETIME()
)
AND rs.execution_type = 0
GROUP BY
    q.query_id,
    p.plan_id,
    i.start_time,
    i.end_time
ORDER BY
    q.query_id,
    i.start_time;
```

Use execution-count-weighted averages.

For example:

```
Interval A: 100 executions × 10 ms
Interval B:  10 executions × 100 ms
```

Correct combined average:

\\[ \frac{100(10)+10(100)}{110}=18.18\text{ ms} \\]

Incorrect average of averages:

\\[ (10+100)/2=55\text{ ms} \\]

### **Temporary plan stabilization**

```
EXEC sys.sp_query_store_force_plan
    @query_id = 123,
    @plan_id = 456;
```

Undo:

```
EXEC sys.sp_query_store_unforce_plan
    @query_id = 123,
    @plan_id = 456;
```

Replace the identifiers with verified Query Store values.

Plan forcing can be an appropriate incident mitigation, but it requires monitoring of forcing failures, representative parameter behavior and subsequent workload changes.

### **26.2 PostgreSQL historical statistics**

Prerequisite: enable `pg_stat_statements` according to server configuration requirements.

```
CREATE EXTENSION IF NOT EXISTS pg_stat_statements;
```

```
SELECT
    queryid,
    calls,
    total_exec_time,
    mean_exec_time,
    rows,
    shared_blks_hit,
    shared_blks_read,
    temp_blks_read,
    temp_blks_written,
    query
FROM pg_stat_statements
ORDER BY total_exec_time DESC
LIMIT 20;
```

This extension records aggregated statement activity. It does not constitute a complete historical repository of actual execution-plan trees. Collect plan history separately through suitable logging or monitoring mechanisms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



### **26.3 MySQL statement history**

```
SELECT
    DIGEST,
    DIGEST_TEXT,
    COUNT_STAR,
    SUM_TIMER_WAIT / 1000000000000
        AS total_seconds,
    AVG_TIMER_WAIT / 1000000000
        AS avg_ms,
    SUM_ROWS_EXAMINED,
    SUM_ROWS_SENT,
    SUM_CREATED_TMP_DISK_TABLES
FROM performance_schema.events_statements_summary_by_digest
ORDER BY SUM_TIMER_WAIT DESC
LIMIT 20;
```

Performance Schema provides instrumentation and summary views for runtime investigation. It should not be treated as a direct equivalent of SQL Server Query Store's plan history and forcing capabilities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



### **26.4 Optimizer trace in MySQL**

```
SET SESSION optimizer_trace = 'enabled=on';

SELECT *
FROM orders
WHERE user_id = 1
  AND status = 'completed';

SELECT TRACE
FROM information_schema.OPTIMIZER_TRACE;

SET SESSION optimizer_trace = 'enabled=off';
```

Use optimizer trace to examine considered access paths, estimated costs and optimizer decisions, rather than relying only on the final selected plan.

# **Phase E — Distributed and analytical execution forensics**

## **27. Distributed query processing**

The following architecture describes a general distributed relational query system. It is not a claim that standalone SQL Server, PostgreSQL or MySQL implements this exact coordinator-worker architecture natively.

### **27.1 Distributed join strategies**

| Strategy         | Data movement              | Appropriate scenario                 |
| ---------------- | -------------------------- | ------------------------------------ |
| Colocated join   | Little or none             | Both inputs partitioned compatibly   |
| Broadcast join   | Replicate smaller input    | Small dimension and large fact table |
| Repartition join | Shuffle one or both inputs | Incompatible partitioning            |
| Scatter-gather   | Send query to many shards  | No single-shard routing predicate    |

### **27.2 Network shuffle calculation**

Suppose a repartition join requires moving 50 million rows with an average serialized width of 100 bytes.

\\[ 50,000,000\times100=5,000,000,000\text{ bytes} \\]

At 10 Gbit/s theoretical bandwidth:

\\[ T\_{\text{minimum}}= \frac{5,000,000,000\times8}{10,000,000,000} =4\text{ seconds} \\]

This excludes serialization, protocol overhead, network contention, skew and downstream processing.

If an equivalent local partial aggregation reduces the transmitted population to 500,000 rows:

\\[ 500,000\times100=50\text{ MB} \\]

The modeled network-volume reduction is 100×.

### **27.3 Tail-latency amplification**

Suppose each shard independently has a 1% probability of exceeding a latency threshold.

A query touching all \\(N\\) shards has probability:

\\[ P(\text{at least one slow shard})=1-(0.99)^N \\]

0%30%60%90%120%1151301451500

Real-world shard delays are often correlated, so the independence assumption must be validated.

### **27.4 Native versus separate products**

| Platform     | Native capabilities                                                  | Additional distributed capabilities                                                      |
| ------------ | -------------------------------------------------------------------- | ---------------------------------------------------------------------------------------- |
| SQL Server   | Parallel execution, partitioning, columnstore, linked-server queries | Separate scale-out/cloud analytical products                                             |
| PostgreSQL   | Parallel execution, declarative partitioning, foreign data wrappers  | Distributed extensions and separate PostgreSQL-compatible products                       |
| MySQL/InnoDB | Partitioning, replication, local query optimization                  | NDB is a separate storage engine; HeatWave is a distinct analytical service architecture |

Do not transfer execution-plan fields or join algorithms from a distributed product to its standalone relational counterpart without checking the implementation.

## **28. Analytical execution-plan forensics**

### **28.1 SQL Server columnstore**

SQL Server columnstore uses segment metadata and compressed column-oriented storage to reduce analytical data access. Appropriate predicates can permit rowgroup elimination, while batch processing reduces per-row execution overhead.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



Inspect rowgroups:

```
SELECT
    object_id,
    index_id,
    partition_number,
    row_group_id,
    state_desc,
    total_rows,
    deleted_rows,
    size_in_bytes
FROM sys.dm_db_column_store_row_group_physical_stats
WHERE object_id = OBJECT_ID('dbo.order_items');
```

Investigate:

- Rowgroups read versus eliminated.
- Segment value overlap.
- Compressed versus delta-store populations.
- Deleted-row ratios.
- Batch mode versus row mode.
- Actual rows entering joins and aggregates.

### **28.2 PostgreSQL BRIN**

```
CREATE INDEX ix_orders_created_brin
ON orders
USING brin(created_at)
WITH (pages_per_range = 128);
```

A BRIN index summarizes ranges of heap pages. It can be effective when date values correlate with physical row placement.

A BRIN index is not columnstore storage.

Investigate:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT COUNT(*)
FROM orders
WHERE created_at >= '2026-09-01'
  AND created_at < '2026-10-01';
```

Inspect Bitmap Heap Scan, lossy ranges, rechecks and buffer accesses.

### **28.3 HTAP workload interference**

Analytical queries can compete with transactional queries for:

- CPU scheduling.
- Buffer-cache capacity.
- Memory bandwidth.
- I/O throughput.
- Temporary storage.
- Worker or connection availability.

Possible architecture:

\#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 p{margin:0;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .label text,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node rect,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node circle,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node ellipse,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node polygon,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .rough-node .label text,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node .label text,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .image-shape .label,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .rough-node .label,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node .label,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .image-shape .label,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .icon-shape,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .icon-shape p,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .icon-shape .label rect,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].node rect,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node rect,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node circle,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node ellipse,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node polygon,#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_eln\_-915e0585-c4c3-408c-a13d-2fa159d8c4b8 :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transactional applicationOLTP primary databaseCDC or replicationAnalytical databaseReports and dashboardsOperational monitoring

Analytical offloading introduces freshness and consistency considerations.

For example, if a report reads from a CDC-fed database with 30 seconds of lag, it cannot automatically be treated as a transactionally current account balance.

# **Phase F — Automated execution-plan analysis toolkit**

## **29. Toolkit architecture**

A cross-engine toolkit must normalize the meaning of measurements, not just rename fields.

\#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 p{margin:0;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .label text,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node rect,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node circle,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node ellipse,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node polygon,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .rough-node .label text,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node .label text,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .image-shape .label,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .rough-node .label,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node .label,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .image-shape .label,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .icon-shape,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .icon-shape p,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .icon-shape .label rect,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].node rect,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node rect,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node circle,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node ellipse,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node polygon,#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_elo\_-f053ffa0-fda3-4a0f-80cc-d816f74644f1 :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server XMLEngine adaptersPostgreSQL JSONMySQL TREEMySQL JSON v1 / v2Normalized operator modelCardinality analysisAccess and resource analysisStructural comparisonDiagnostic reportJSON / CSV / Markdown

### **29.1 Project structure**

```
plan-forensics/
├── plan_forensics.py
├── test_plan_forensics.py
├── fixtures/
│   ├── sqlserver.sqlplan
│   ├── postgres.json
│   ├── mysql.tree
│   ├── mysql-v1.json
│   └── mysql-v2.json
└── reports/
```

The following is a runnable, standard-library reference implementation. It supports the core measurement and structural-analysis requirements. It is deliberately conservative about missing metrics and timing scopes, rather than treating every possible plan-schema variation as interchangeable.

It is a teaching implementation, not a fully hardened parser for every vendor-specific plan variant.

## **30. Normalized operator model**

Create `plan_forensics.py`.

```
from __future__ import annotationsimport argparseimport csvimport hashlibimport jsonimport mathimport reimport xml.etree.ElementTree as ETfrom dataclasses import dataclass, field, asdictfrom pathlib import Pathfrom typing import Any, Iteratordef number(value):    if value is None or isinstance(value, bool):        return None    try:        result = float(value)    except (ValueError, TypeError):        return None    return result if math.isfinite(result) else Nonedef known_sum(values):    values = list(values)    if not values or any(v is None for v in values):        return None    return sum(values)
```

### **Why preserve both row scopes?**

Consider:

```
PostgreSQL:
Actual Rows = 4
Actual Loops = 150000
```

Normalized:

```
actual_rows_per_call = 4
actual_rows_total = 600000
executions = 150000
```

For a SQL Server operator:

```
ActualRows = 600000
ActualExecutions = 150000
```

The cumulative row count is already 600,000. The toolkit must not multiply it again.

## **31. SQL Server Showplan XML adapter**

Append:

```
def parse_sqlserver(text):    root = ET.fromstring(text)    ns = {        "s": (            "http://schemas.microsoft.com/"            "sqlserver/2004/07/showplan"        )    }    def tag(element):        return element.tag.rsplit("}", 1)[-1]    def direct_relops(element):        for child in element:            if tag(child) == "RelOp":                yield child            else:                yield from direct_relops(child)    def local_elements(element):        for child in element:            if tag(child) != "RelOp":                yield child                yield from local_elements(child)    def parse_relop(element):        counters = element.findall(            "./s:RunTimeInformation/"            "s:RunTimeCountersPerThread",            ns        )        workers = []        for counter in counters:
```

Important limitation: the parser does not calculate a combined SQL Server parallel elapsed duration. It preserves worker-level measurements for later investigation.

## **32. PostgreSQL JSON adapter**

```
def parse_postgres(text):    data = json.loads(text)    documents = data if isinstance(        data, list    ) else [data]    def parse_node(obj):        loops = number(obj.get("Actual Loops"))        rows = number(obj.get("Actual Rows"))        workers = []        for w in obj.get("Workers", []):            workers.append({                "worker": w.get("Worker Number"),                "rows_total": multiply(                    number(w.get("Actual Rows")),                    number(w.get("Actual Loops"))                ),                "elapsed_ms": multiply(                    number(                        w.get("Actual Total Time")                    ),                    number(w.get("Actual Loops"))                )            })        warnings = []        if obj.get("Sort Space Type") == "Disk":            warnings.append("sort_spill")        if (            number(obj.get("Hash Batches")) or 0        ) > 1:
```

PostgreSQL buffer and temporary I/O metrics can include child activity. Therefore, the warning is labeled `temporary_io_in_subtree`, not necessarily a spill attributable exclusively to that node.

## **33. MySQL TREE adapter**

```
NUM = (    r"[+-]?(?:\d+(?:\.\d*)?|\.\d+)"    r"(?:[eE][+-]?\d+)?")ESTIMATE = re.compile(    rf"\(cost=.*?\brows=({NUM})")ACTUAL = re.compile(    rf"actual time=({NUM})\.\.({NUM})"    rf"\s+rows=({NUM})\s+loops=({NUM})")def parse_mysql_tree(text):    stack = []    roots = []    for line in text.expandtabs(4).splitlines():        match = re.match(            r"^(\s*)->\s*(.*)$", line        )        if not match:            continue        indent = len(match.group(1))        description = match.group(2)        name = re.split(            r"\s+\((?:cost=|actual time=|"            r"never executed)",            description,            maxsplit=1
```

The parser supports ordinary cost and runtime lines, including scientific notation. Complex wrapped descriptions and future output variants require additional tests and adapter logic.

## **34. MySQL JSON v1 and v2 adapter**

Version 1 describes query blocks and table-access structures.

Version 2 represents access paths and is better suited to reconstructing iterator trees.

```
def parse_mysql_json(text):    data = json.loads(text)    def find_objects(obj, predicate):        if isinstance(obj, dict):            if predicate(obj):                yield obj                return            for value in obj.values():                yield from find_objects(                    value, predicate                )        elif isinstance(obj, list):            for item in obj:                yield from find_objects(                    item, predicate                )    is_v1 = "query_block" in data    if is_v1:        tables = list(find_objects(            data,            lambda x: "table_name" in x        ))        nodes = []        for table in tables:            nodes.append(Operator(                engine="mysql",                name=table.get(                    "access_type", "Table access"                ),
```

For JSON v1, the adapter intentionally does not label estimated table rows as actual cardinalities, nor does it claim to reconstruct the complete physical iterator tree.

A production version should use captured fixtures from the exact MySQL patch versions in service and explicitly support subqueries, materialization and alternative access-path structures.

## **35. Diagnostic rules**

```
def analyze(plan):    findings = []    for root_index, root in enumerate(plan.roots):        for path, node in walk(            root, str(root_index)        ):            base = {                "path": path,                "operator": node.name,                "relation": node.relation            }            q = node.cardinality_error            if q is not None and q >= 10:                findings.append({                    **base,                    "type": "cardinality_error",                    "value": q                })            amplification = (                node.access_amplification            )            if (                amplification is not None                and amplification >= 10            ):                findings.append({                    **base,                    "type": "access_amplification",                    "value": amplification                })
```

These thresholds are investigation heuristics, not universal severity definitions.

A production implementation should correlate findings with execution frequency, workload tier, resource pressure and baseline behavior.

## **36. Structural plan fingerprinting**

A structural fingerprint identifies changes in the operator tree independently of actual runtime measurements.

```
def structural_signature(node):    return {        "operator": node.name,        "relation": node.relation,        "index": node.index,        "children": [            structural_signature(child)            for child in node.children        ]    }def fingerprint(plan):    representation = {        "engine": plan.engine,        "format": plan.metadata.get(            "json_version"        ),        "roots": [            structural_signature(root)            for root in plan.roots        ]    }    canonical = json.dumps(        representation,        sort_keys=True,        separators=(",", ":")    )    return hashlib.sha256(        canonical.encode("utf-8")    ).hexdigest()
```

The fingerprint is intentionally sensitive to child ordering.

A normalized cross-engine conceptual fingerprint would require a separate mapping of equivalent operators and semantics. Do not assume that similarly named operators are identical.

## **37. Before-and-after comparison**

```
def index_nodes(plan):    return {        path: node        for i, root in enumerate(plan.roots)        for path, node in walk(root, str(i))    }def compare(before, after):    left = index_nodes(before)    right = index_nodes(after)    changes = []    for path in sorted(        set(left) | set(right)    ):        a = left.get(path)        b = right.get(path)        if a is None:            changes.append({                "path": path,                "change": "added",                "operator": b.name            })            continue        if b is None:            changes.append({                "path": path,                "change": "removed",                "operator": a.name            })            continue
```

Path-based operator matching is a baseline implementation. After a large structural rewrite, tree positions may no longer identify equivalent logical work. Production tooling should additionally match relations, predicates, join keys and logical subtree signatures.

The workload-impact calculation measures added accumulated elapsed seconds per hour, not added CPU seconds unless the inputs are CPU measurements.

## **38. Exporting diagnostic reports**

```
def json_safe(obj):    if isinstance(obj, float):        if math.isinf(obj):            return (                "Infinity"                if obj > 0 else "-Infinity"            )        if math.isnan(obj):            return None    if isinstance(obj, dict):        return {            k: json_safe(v)            for k, v in obj.items()        }    if isinstance(obj, list):        return [            json_safe(v)            for v in obj        ]    return objdef write_reports(plan, directory):    out = Path(directory)    out.mkdir(parents=True, exist_ok=True)    findings = analyze(plan)    report = {        "fingerprint": fingerprint(plan),        "plan": asdict(plan),        "findings": findings
```

Usage:

```
python plan_forensics.py \
  postgres fixtures/postgres.json \
  --out reports/postgres
```

```
python plan_forensics.py \
  sqlserver fixtures/sqlserver.sqlplan \
  --out reports/sqlserver
```

```
python plan_forensics.py \
  mysql-tree fixtures/mysql.tree \
  --out reports/mysql
```

For production ingestion of untrusted plan XML, add input-size limits, hardened XML parsing, timeouts and protection against sensitive query text or parameter values being written into reports.

## **39. Sample fixture and automated tests**

Example `fixtures/postgres.json`:

```
[
  {
    "Plan": {
      "Node Type": "Seq Scan",
      "Relation Name": "users",
      "Plan Rows": 300,
      "Actual Rows": 150000,
      "Actual Loops": 1,
      "Actual Startup Time": 0.100,
      "Actual Total Time": 1200.000,
      "Rows Removed by Filter": 4850000
    },
    "Execution Time": 1250.000
  }
]
```

Expected diagnostic finding:

```
{
  "path": "0",
  "operator": "Seq Scan",
  "relation": "users",
  "type": "cardinality_error",
  "value": 500.0
}
```

Create `test_plan_forensics.py`:

```
import jsonimport mathimport unittestfrom plan_forensics import (    q_error,    parse_postgres,    parse_mysql_tree,    parse_mysql_json,    parse_sqlserver,    fingerprint)class ForensicTests(unittest.TestCase):    def test_q_error(self):        self.assertEqual(            q_error(300, 150000), 500        )    def test_zero_cardinality(self):        self.assertEqual(q_error(0, 0), 1)        self.assertTrue(            math.isinf(q_error(0, 1))        )    def test_unknown_cardinality(self):        self.assertIsNone(q_error(None, 10))    def test_postgres_loops(self):        plan = parse_postgres(json.dumps([{            "Plan": {                "Node Type": "Index Scan",                "Plan Rows": 2,                "Actual Rows": 4,
```

Execute:

```
python -m unittest -v
```

Expected result if all tests pass:

```
Ran 9 tests

OK
```

These tests are supplied for execution in your laboratory; their successful execution has not been independently verified in this response.

# **Phase G — Enterprise optimization methodology**

## **40. Controlled optimization workflow**

The optimization process should behave like an engineering experiment.

1

**Establish baseline**Representative parameters, data, concurrency and cache state

2

**Form hypothesis**Identify a measurable root cause

3

**Apply one controlled change**Index, statistics, query rewrite or configuration

4

**Measure again**Latency, CPU, reads, memory, waits and throughput

5

**Validate correctness**Compare results, precision, duplicates and NULL behavior

6

**Test workload impact**Other queries, writes, concurrency and resource usage

7

**Deploy safely**Canary, monitoring, rollback and incident readiness

### **40.1 Baseline measurement template**

| Measurement             | Baseline  | Candidate | Change    |
| ----------------------- | --------- | --------- | --------- |
| Median latency          | Collect   | Collect   | Calculate |
| p95 latency             | Collect   | Collect   | Calculate |
| p99 latency             | Collect   | Collect   | Calculate |
| Average CPU             | Collect   | Collect   | Calculate |
| Logical reads           | Collect   | Collect   | Calculate |
| Physical reads          | Collect   | Collect   | Calculate |
| Memory grant / usage    | Collect   | Collect   | Calculate |
| Temporary I/O           | Collect   | Collect   | Calculate |
| Rows examined           | Collect   | Collect   | Calculate |
| Transactions per second | Collect   | Collect   | Calculate |
| Result equivalence      | Reference | Validate  | Pass/fail |
| Error rate              | Collect   | Collect   | Calculate |

### **40.2 Workload prioritization**

A query taking 30 seconds is not necessarily the highest optimization priority.

| Query | Executions/hour | CPU/execution | CPU seconds/hour |
| ----- | --------------- | ------------- | ---------------- |
| A     | 10              | 20 s          | 200              |
| B     | 100,000         | 8 ms          | 800              |
| C     | 5,000           | 100 ms        | 500              |

#### **Accumulated hourly CPU consumption**

Query B

800s

Query C

500s

Query A

200s

Query B is a stronger candidate for reducing aggregate CPU demand, although business criticality may still make Query A the higher priority.

## **41. Result-equivalence validation**

Two queries are not equivalent merely because they return the same number of rows.

Validate:

| Dimension        | Risk                                      |
| ---------------- | ----------------------------------------- |
| Values           | Incorrect calculations                    |
| Row multiplicity | Duplicate loss or introduction            |
| NULL semantics   | Different aggregate or predicate behavior |
| Precision        | Decimal truncation or integer division    |
| Ordering         | Nondeterministic top-N                    |
| Population       | Different eligible customers or products  |
| Currency         | Invalid addition of different currencies  |
| Snapshot         | Data changed between comparisons          |

For SQL Server and PostgreSQL, bidirectional `EXCEPT` is useful for set-based comparisons:

```
SELECT *
FROM baseline_results

EXCEPT

SELECT *
FROM candidate_results;
```

```
SELECT *
FROM candidate_results

EXCEPT

SELECT *
FROM baseline_results;
```

This is insufficient when duplicate multiplicities matter. Group identical rows and compare counts, or compare result multisets programmatically.

### **Python multiset validation**

```
from collections import Counterfrom decimal import Decimaldef normalize_row(row):    normalized = []    for value in row:        if isinstance(value, Decimal):            normalized.append(                value.normalize()            )        else:            normalized.append(value)    return tuple(normalized)def compare_results(before, after):    baseline = Counter(        normalize_row(row)        for row in before    )    candidate = Counter(        normalize_row(row)        for row in after    )    return {        "equivalent": baseline == candidate,        "missing": list(            (baseline - candidate).items()        ),        "unexpected": list(            (candidate - baseline).items()
```

Use exact decimal comparisons for financial amounts unless the business explicitly specifies a rounding or tolerance policy.

# **Phase H — Enterprise banking case studies**

## **42. Case study overview**

All ten scenarios below use hypothetical measurements to illustrate how evidence and diagnosis should be connected. They are not published banking incident data or actual benchmark results.

| Case | Primary failure                | Forensic signature                       |
| ---- | ------------------------------ | ---------------------------------------- |
| 1    | Payment-history regression     | Different historical plan                |
| 2    | Parameter sensitivity          | Highly variable customer populations     |
| 3    | Ledger reconciliation          | Large aggregation and I/O                |
| 4    | Lookup amplification           | Millions of inner executions             |
| 5    | Memory spills                  | Temporary I/O and insufficient workspace |
| 6    | Parallel skew                  | Uneven worker populations                |
| 7    | Blocking and pool exhaustion   | Long transactions and queued connections |
| 8    | Distributed payment bottleneck | Scatter-gather and network shuffle       |
| 9    | HTAP interference              | OLTP tail-latency degradation            |
| 10   | Incorrect revenue              | Many-to-many multiplication              |

## **43. Payment-history query regression**

**Business context:** Customers retrieve their latest payment history through mobile banking.

Baseline illustrative plan:

```
Top 50
└── Ordered covering Index Seek
```

Regressed illustrative plan:

```
Top 50
└── Sort
    └── Scan
        └── Residual account filter
```

| Metric        | Before | Regression | Candidate |
| ------------- | ------ | ---------- | --------- |
| Logical reads | 120    | 500,000    | 125       |
| p95 latency   | 40 ms  | 4,000 ms   | 42 ms     |
| Rows returned | 50     | 50         | 50        |

Investigation: Compare historical plans, account predicates, required ordering, statistics and recently changed indexes.

Potential index:

```
CREATE INDEX ix_payment_account_date
ON payments(account_id, payment_date DESC);
```

Mitigate with a verified historical plan where supported. Validate ordering with a unique payment identifier as the tie-breaker.

## **44. Parameter-sensitive customer transactions**

A retail customer has 12 transactions; a corporate settlement account has two million.

Illustrative regression:

```
Nested Loop
└── Key Lookup
    Actual executions: 2,000,000
```

If each lookup produces three logical reads:

\\[ 2,000,000\times3=6,000,000 \\]

Potential solutions:

- SQL Server PSP for eligible predicates.
- Covering indexes.
- Parameter-specific query strategies.
- Controlled recompilation.
- PostgreSQL custom-plan selection.

Validate against multiple parameter buckets, not just a single representative customer.

## **45. High-volume ledger reconciliation**

Business requirement: reconcile debits and credits across a reporting period.

Baseline:

```
Aggregate
└── Large transaction join
    ├── Ledger entries
    └── Reconciliation details
```

Candidate:

```
Join aggregated balances
├── Aggregate ledger by account and currency
└── Aggregate reconciliation by account and currency
```

A reduction from 100 million intermediate rows to two million represents:

\\[ 100,000,000/2,000,000=50\times \\]

Correctness requirements include account identity, currency, booking date, value date, reversals, decimal precision and debit/credit sign conventions.

Never aggregate amounts across currencies without a defined conversion policy.

## **46. Nested Loop and Key Lookup amplification**

Illustrative evidence:

```
Index Seek:
  Actual rows = 800,000

Key Lookup:
  Actual executions = 800,000
```

With four logical reads per lookup:

\\[ 800,000\times4=3,200,000 \\]

Candidate optimization: include required projection columns in a suitable existing index or change the access strategy.

Do not blindly add every selected column. Measure index width, storage, write amplification and maintenance impact.

## **47. Hash and aggregation spills**

Illustrative SQL Server plan:

```
Hash Match Aggregate
  Memory grant: 32 MiB
  Spill warning: present
  Input rows: 20,000,000
```

Modeled payload at 80 bytes per row:

\\[ 20,000,000\times80 \approx1.49\text{ GiB} \\]

This is not a direct estimate of hash-table memory: aggregate state size depends on distinct grouping cardinality and implementation.

Investigate grouping cardinality, row width and temporary I/O.

Possible remedies: preaggregation, narrower projection, improved statistics, appropriately sized workspace or partitioned processing.

## **48. Parallel worker skew**

| Worker | Rows processed |
| ------ | -------------- |
| 1      | 8,000,000      |
| 2      | 1,000,000      |
| 3      | 500,000        |
| 4      | 500,000        |

\\[ Skew=\frac{8,000,000}{2,500,000}=3.2 \\]

Increasing DOP alone may not address the hot partition key.

Investigate distribution keys, skewed values, partial aggregation and alternative join strategies.

## **49. Transaction blocking and connection-pool exhaustion**

A payment-update transaction remains open while the application makes an external service call.

Illustrative baseline:

```
Transaction duration: 5 seconds
Connection demand: 200 operations/second
```

\\[ 200\times5=1,000 \\]

Candidate architecture:

```
Begin transaction
Write payment state
Write outbox event
Commit transaction
Publish event asynchronously
```

If holding time falls to 50 ms:

\\[ 200\times0.05=10 \\]

The modeled connection demand falls from 1,000 to ten.

Validate transactional atomicity, outbox delivery, consumer idempotency and payment-state transitions.

## **50. Distributed payment-platform bottleneck**

A reporting request searches 64 shards because it lacks the shard-routing key.

Illustrative evidence:

```
Coordinator
└── Scatter-gather
    ├── Shard 1: 20 ms
    ├── Shard 2: 25 ms
    ├── ...
    └── Shard 64: 900 ms
```

The slowest required shard dominates the remote stage.

Candidate solutions include routing-key redesign, colocated data, local aggregation and analytical offloading.

Validate global consistency and completeness; reducing the number of queried shards must not silently omit required transactions.

## **51. Analytical interference with OLTP**

0 ms250 ms500 ms750 ms1K ms01:0002:0003:0004:0005:0006:00

Illustrative analytical job runs between 03:00 and 05:00.

Investigate correlated CPU, storage, memory and buffer-cache activity.

Candidate solutions:

- Resource isolation.
- Columnstore or alternative analytical access.
- Query scheduling.
- CDC-fed reporting databases.
- Controlled concurrency.

Validate both reporting freshness and transactional SLOs.

## **52. Incorrect revenue from many-to-many joins**

This is the central capstone correctness problem.

Consider one product:

```
Sales:
  Item 1 = $100
  Item 2 = $200

Reviews:
  Review 1 = 5
  Review 2 = 4
  Review 3 = 5
```

The join produces:

| Sales amount | Review rating |
| ------------ | ------------- |
| 100          | 5             |
| 100          | 4             |
| 100          | 5             |
| 200          | 5             |
| 200          | 4             |
| 200          | 5             |

Original query revenue:

\\[ 100+100+100+200+200+200=900 \\]

Correct sales revenue:

\\[ 100+200=300 \\]

Revenue inflation:

\\[ 900/300=3\times \\]

This is not merely an inefficient physical execution plan. It is an incorrect business aggregation.

# **Part II — Complete six-table capstone project**

## **53. Logical data model**

Six-table logical schema. Categories also have a self-referencing parent relationship.

| Table       | Full-scale rows | Small laboratory |
| ----------- | --------------- | ---------------- |
| users       | 5,000,000       | 5,000            |
| products    | 500,000         | 500              |
| orders      | 50,000,000      | 50,000           |
| order_items | 150,000,000     | 150,000          |
| reviews     | 20,000,000      | 20,000           |
| categories  | 5,000           | 50               |
| **Total**   | **225,505,000** | **225,550**      |

The small dataset is intended for ordinary development computers. The full-scale dataset requires substantially greater storage, loading time and database resources.

## **54. Cross-engine DDL generation**

Rather than maintain three nearly identical lengthy DDL scripts, use the following Python generator to produce complete platform-specific SQL.

Create `generate_schema.py`:

```
import sysengine = sys.argv[1]if engine not in {    "sqlserver", "postgres", "mysql"}:    raise SystemExit("Unsupported engine")timestamp = {    "sqlserver": "DATETIME2(0)",    "postgres": "TIMESTAMP",    "mysql": "DATETIME"}[engine]boolean = (    "BIT" if engine == "sqlserver"    else "BOOLEAN")true = "1" if engine == "sqlserver" else "TRUE"suffix = (    " ENGINE=InnoDB"    if engine == "mysql" else "")schema = f"""CREATE TABLE categories (    category_id BIGINT PRIMARY KEY,    name VARCHAR(200) NOT NULL,    parent_id BIGINT NULL,    FOREIGN KEY (parent_id)        REFERENCES categories(category_id)){suffix};
```

Generate the SQL files:

```
python generate_schema.py sqlserver > sqlserver.sql
python generate_schema.py postgres > postgres.sql
python generate_schema.py mysql > mysql.sql
```

Assumptions:

- IDs are generated externally to make data identical across engines.
- Timestamps represent UTC by application convention.
- Rating is nullable so aggregate NULL behavior can be tested.
- All amounts are in one assumed reporting currency.
- The baseline indexes intentionally leave opportunities for optimization.
- For SQL Server, execute in an isolated database using the intended default schema.

## **55. Scalable synthetic data generation**

The generator below creates CSV files with controlled skew, correlated user attributes, repeated product popularity and deterministic timestamps.

It streams rows rather than storing the entire dataset in Python memory.

Create `generate_data.py`:

```
import argparseimport csvimport randomfrom datetime import datetime, timedeltafrom decimal import Decimalfrom pathlib import Pathparser = argparse.ArgumentParser()parser.add_argument(    "--scale",    type=float,    default=0.001)parser.add_argument(    "--out",    default="data")parser.add_argument(    "--seed",    type=int,    default=2026)args = parser.parse_args()if args.scale <= 0:    raise SystemExit("Scale must be positive")rng = random.Random(args.seed)out = Path(args.out)
```

Run small laboratory:

```
python generate_data.py \
  --scale 0.001 \
  --out data-small
```

Run full scale:

```
python generate_data.py \
  --scale 1 \
  --out data-full
```

The generator requires Python 3.10 or later for the parenthesized multi-context-manager syntax used here.

**Important distinction:** the synthetic data has controlled skew, approximately 3% eligible users in expectation, repeated customer/product activity and some products without reviews. It does not guarantee the exact 600,000-order, 1.8-million-item or 72-million-row scenario specified for the illustrative forensic calculations. Collect actual cardinalities from the generated workload.

### **55.1 Data loading**

PostgreSQL example using `psql`:

```
\copy categories FROM 'data-small/categories.csv' CSV HEADER
\copy users FROM 'data-small/users.csv' CSV HEADER
\copy products FROM 'data-small/products.csv' CSV HEADER
\copy orders FROM 'data-small/orders.csv' CSV HEADER
\copy order_items FROM 'data-small/order_items.csv' CSV HEADER
\copy reviews FROM 'data-small/reviews.csv' CSV HEADER

ANALYZE;
```

SQL Server bulk-loading template:

```
BULK INSERT dbo.categories
FROM '/server-accessible/data/categories.csv'
WITH (
    FORMAT = 'CSV',
    FIRSTROW = 2,
    KEEPNULLS,
    CHECK_CONSTRAINTS
);
```

Repeat in foreign-key dependency order for the remaining tables. Adjust file paths, permissions, line terminators and nullable-field handling for the deployment environment.

MySQL template:

```
LOAD DATA LOCAL INFILE
    'data-small/categories.csv'
INTO TABLE categories
FIELDS TERMINATED BY ','
OPTIONALLY ENCLOSED BY '"'
LINES TERMINATED BY '\r\n'
IGNORE 1 LINES
(category_id, name, @parent_id)
SET parent_id = NULLIF(@parent_id, '');
```

Use user variables and `NULLIF` similarly for nullable `shipped_at` and `rating` fields. `LOCAL INFILE` requires appropriate client and server configuration.

For enterprise-sized loading, build a dedicated loader with batch boundaries, validated constraints, resumability and post-load row-count verification.

## **56. Original capstone query**

Use a fixed reporting window:

```
Reporting start: 2026-09-02 00:00:00
Reporting end:   2026-12-01 00:00:00
```

This represents 90 days. Use a half-open interval to avoid ambiguity at the endpoint.

### **PostgreSQL version**

```
SELECT
    c.category_id,
    c.name AS category_name,
    COUNT(DISTINCT u.user_id) AS unique_buyers,
    SUM(oi.quantity * oi.unit_price) AS revenue,
    AVG(r.rating) AS average_rating,
    COUNT(DISTINCT p.product_id) AS unique_products
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id
JOIN products p
    ON p.product_id = oi.product_id
JOIN categories c
    ON c.category_id = p.category_id
JOIN reviews r
    ON r.product_id = p.product_id
WHERE o.status = 'completed'
  AND o.created_at >= '2026-09-02'
  AND o.created_at < '2026-12-01'
  AND u.country_code IN ('SG', 'MY')
  AND u.tier IN ('premium', 'enterprise')
  AND p.is_published = TRUE
GROUP BY c.category_id, c.name
HAVING AVG(r.rating) > 4
ORDER BY revenue DESC, c.category_id
LIMIT 5;
```

### **SQL Server version**

The complete logical query is identical except:

```
SELECT TOP (5)
    c.category_id,
    c.name AS category_name,
    COUNT(DISTINCT u.user_id) AS unique_buyers,
    SUM(oi.quantity * oi.unit_price) AS revenue,
    AVG(r.rating) AS average_rating,
    COUNT(DISTINCT p.product_id) AS unique_products
FROM users u
JOIN orders o ON o.user_id = u.user_id
JOIN order_items oi ON oi.order_id = o.order_id
JOIN products p ON p.product_id = oi.product_id
JOIN categories c ON c.category_id = p.category_id
JOIN reviews r ON r.product_id = p.product_id
WHERE o.status = 'completed'
  AND o.created_at >= '2026-09-02'
  AND o.created_at < '2026-12-01'
  AND u.country_code IN ('SG', 'MY')
  AND u.tier IN ('premium', 'enterprise')
  AND p.is_published = 1
GROUP BY c.category_id, c.name
HAVING AVG(r.rating) > 4
ORDER BY revenue DESC, c.category_id;
```

### **MySQL version**

Use the PostgreSQL query unchanged with the generated MySQL schema. MySQL accepts the date literals, `TRUE`, `COUNT(DISTINCT ...)` and `LIMIT` syntax used here.

The fixed cutoff and deterministic category tie-breaker refine the original workload for reproducibility. Comparisons below preserve that benchmark definition.

## **57. Baseline capstone execution-plan forensics**

### **57.1 Cardinality waterfall**

**Users**

Filter country and tier

### **5,000,000**

**Eligible users**

500× estimation error

### **150,000**

**Completed orders**

4 orders per eligible user

### **600,000**

**Order items**

3 items per order

### **1,800,000**

**Review join**

40× intermediate fan-out

### **72,000,000**

**Category groups**

Aggregation

### **3,500**

**HAVING result**

Average rating > 4

### **1,240**

**Top-N result**

Final output

### **5**

Overall intermediate-output-to-final-output ratio:

\\[ 72,000,000/5=14,400,000 \\]

Review join fan-out:

\\[ 72,000,000/1,800,000=40 \\]

This does not prove that total revenue is exactly 40× inflated. Revenue inflation is weighted by the individual item amounts and matching review counts.

### **57.2 Illustrative SQL Server plan**

```
Top (5)
└── Sort
    └── Filter: average_rating > 4
        └── Aggregate pipeline
            └── Hash Match / Join
                Actual rows: 72,000,000
                ├── Reviews
                └── Nested Loop / Join pipeline
                    Actual rows: 1,800,000
                    ├── Eligible users / orders
                    └── Order items / products
```

SQL Server may require multiple aggregation phases or additional operators for distinct aggregates. The tree above is a conceptual representation, not captured Showplan output.

### **57.3 Illustrative PostgreSQL plan**

```
Limit
└── Sort
    Sort Method: top-N heapsort
    └── GroupAggregate
        Filter: avg(r.rating) > 4
        └── Sort or ordered input
            └── Hash Join
                Actual rows: 72,000,000
                ├── Qualifying sales
                └── Hash
                    └── Reviews scan
```

### **57.4 Illustrative MySQL plan**

```
-> Limit: 5 rows
    -> Sort: revenue DESC, category_id
        -> Filter: avg(rating) > 4
            -> Aggregate using temporary table
                -> Join
                    rows=72000000
                    -> Qualifying sales
                    -> Reviews access
```

Actual join order, aggregate algorithms and physical access paths depend on statistics, indexes, data volume and engine configuration.

## **58. Mathematical diagnosis of the original query**

For product \\(p\\), define:

- \\(S_p\\): sum of qualifying item revenue.
- \\(N_p\\): number of qualifying purchased-item rows.
- \\(R_p\\): number of matching review rows, including NULL ratings.
- \\(V_p\\): number of matching non-NULL ratings.
- \\(T_p\\): sum of non-NULL rating values.

Original category revenue:

\\[ Revenue_c^{original}= \sum\_{p\in c} S_p R_p \\]

Original category average rating:

\\[ Rating_c^{original}= \frac{\sum\_{p\in c}N_pT_p} {\sum\_{p\in c}N_pV_p} \\]

Actual qualifying sales revenue:

\\[ Revenue_c^{correct}= \sum\_{p\in c}S_p \\]

A review-weighted rating across distinct purchased products:

\\[ Rating_c^{correct}= \frac{\sum\_{p\in c}T_p} {\sum\_{p\in c}V_p} \\]

The original query additionally excludes products for which \\(R_p=0\\), because it uses an inner join to `reviews`.

These equations establish exactly which semantics an equivalent optimization must preserve.

### **Interactive financial fan-out demonstration**

**Product A**

Revenue per item: $100 · Average rating: 5

Items

10

Reviews

40

**Product B**

Revenue per item: $200 · Average rating: 3

Items

2

Reviews

10

Original joined revenue

# **$44,000**

Correct sales revenue

# **$1,400**

Original item-weighted rating

## **4.9048**

Independent review-weighted rating

## **4.6000**

Revenue inflation: 31.43×. Both revenue and average-rating semantics are affected by the join.

## **59. Solution A — Equivalent-result optimization**

This solution reduces intermediate processing while preserving the original query's flawed financial semantics.

It is useful for demonstrating aggregate factorization and proving performance equivalence independently of business correctness.

### **59.1 Factorization strategy**

### **59.2 Equivalent SQL**

```
WITH review_stats AS (
    SELECT
        product_id,
        COUNT(*) AS review_count,
        COUNT(rating) AS valid_rating_count,
        SUM(
            CAST(rating AS DECIMAL(28,8))
        ) AS rating_sum
    FROM reviews
    GROUP BY product_id
),
sales AS (
    SELECT
        u.user_id,
        p.product_id,
        p.category_id,
        CAST(
            oi.quantity * oi.unit_price
            AS DECIMAL(28,4)
        ) AS item_revenue
    FROM users u
    JOIN orders o
        ON o.user_id = u.user_id
    JOIN order_items oi
        ON oi.order_id = o.order_id
    JOIN products p
        ON p.product_id = oi.product_id
    WHERE o.status = 'completed'
      AND o.created_at >= '2026-09-02'
      AND o.created_at < '2026-12-01'
      AND u.country_code IN ('SG', 'MY')
      AND u.tier IN ('premium', 'enterprise')
      AND p.is_published = TRUE
),
category_metrics AS (
    SELECT
        s.category_id,

        COUNT(DISTINCT s.user_id)
            AS unique_buyers,

        SUM(
            s.item_revenue * r.review_count
        ) AS revenue,

        SUM(r.rating_sum)
            AS weighted_rating_sum,

        SUM(
            CAST(r.valid_rating_count AS BIGINT)
        ) AS weighted_rating_count,

        COUNT(DISTINCT s.product_id)
            AS unique_products

    FROM sales s
    JOIN review_stats r
        ON r.product_id = s.product_id
    GROUP BY s.category_id
)
SELECT
    c.category_id,
    c.name AS category_name,
    m.unique_buyers,
    m.revenue,

    CAST(
        m.weighted_rating_sum
        AS DECIMAL(28,8)
    ) /
    NULLIF(m.weighted_rating_count, 0)
        AS average_rating,

    m.unique_products

FROM category_metrics m
JOIN categories c
    ON c.category_id = m.category_id

WHERE m.weighted_rating_sum >
      4 * CAST(
          m.weighted_rating_count
          AS DECIMAL(28,0)
      )

ORDER BY m.revenue DESC, c.category_id
LIMIT 5;
```

SQL Server adaptations:

- Replace `p.is_published = TRUE` with `p.is_published = 1`.
- Replace final `SELECT` with `SELECT TOP (5)`.
- Remove `LIMIT 5`.
- Prefer `COUNT_BIG(*)` and `COUNT_BIG(rating)` where the population can exceed SQL Server's `COUNT` range.
- Ensure the preceding SQL statement is terminated before `WITH`.

MySQL adaptation:

\- Replace `CAST(... AS BIGINT)` with `CAST(... AS SIGNED)` where required by MySQL's supported cast syntax.

### **59.3 Precision caveat**

The factorization is mathematically equivalent to the original relational aggregation, including NULL handling and duplicate multiplicity.

Exact SQL-engine equivalence additionally requires matching the original aggregate return types, overflow behavior and rounding. In particular, a finite-scale original `AVG` can round at the HAVING boundary, while the factorized comparison above evaluates the underlying ratio without that same rounding step.

For strict engine-level equivalence, cast the factorized average to the original engine's `AVG` result type and apply HAVING-equivalent filtering to that value. Include boundary cases around rating 4.000000 in regression tests.

### **59.4 Modeled intermediate reduction**

\\[ 72,000,000/1,800,000=40\times \\]

At 64 modeled bytes per joined row:

| Metric                    | Original   | Equivalent candidate |
| ------------------------- | ---------- | -------------------- |
| Joined rows               | 72,000,000 | At most 1,800,000    |
| Raw intermediate payload  | 4.29 GiB   | At most 109.86 MiB   |
| Join fan-out from reviews | 40×        | At most 1×           |

The review-summary operation still needs to process the relevant reviews. The 40× figure applies to the joined intermediate population, not total query CPU, reads or duration.

## **60. Solution B — Business-corrected optimization**

Define the corrected business requirements explicitly:

1. Revenue includes every qualifying purchased item, whether its product has reviews or not.
2. Unique buyers count distinct qualifying buyers per category.
3. Unique products count distinct qualifying purchased and published products per category.
4. The rating measure includes each non-NULL review once for each distinct qualifying product.
5. Products without reviews contribute revenue but do not contribute rating observations.
6. Categories with no valid ratings have NULL average rating and fail the rating threshold.
7. Amounts share one reporting currency.
8. The ranking is by corrected revenue, with category ID as deterministic tie-breaker.

The specified rating measure includes all stored reviews for those products. For a historical as-of report, add a review-date cutoff to prevent future reviews from influencing historical results.

### **60.1 Corrected architecture**

### **60.2 Corrected SQL**

```
WITH sales AS (
    SELECT
        u.user_id,
        p.product_id,
        p.category_id,

        CAST(
            oi.quantity * oi.unit_price
            AS DECIMAL(28,4)
        ) AS item_revenue

    FROM users u
    JOIN orders o
        ON o.user_id = u.user_id
    JOIN order_items oi
        ON oi.order_id = o.order_id
    JOIN products p
        ON p.product_id = oi.product_id

    WHERE o.status = 'completed'
      AND o.created_at >= '2026-09-02'
      AND o.created_at < '2026-12-01'
      AND u.country_code IN ('SG', 'MY')
      AND u.tier IN ('premium', 'enterprise')
      AND p.is_published = TRUE
),
sales_by_category AS (
    SELECT
        category_id,

        COUNT(DISTINCT user_id)
            AS unique_buyers,

        SUM(item_revenue)
            AS revenue,

        COUNT(DISTINCT product_id)
            AS unique_products

    FROM sales
    GROUP BY category_id
),
eligible_products AS (
    SELECT DISTINCT
        category_id,
        product_id
    FROM sales
),
rating_by_category AS (
    SELECT
        ep.category_id,

        AVG(
            CAST(r.rating AS DECIMAL(28,8))
        ) AS average_rating

    FROM eligible_products ep
    JOIN reviews r
        ON r.product_id = ep.product_id

    GROUP BY ep.category_id
)
SELECT
    c.category_id,
    c.name AS category_name,
    s.unique_buyers,
    s.revenue,
    r.average_rating,
    s.unique_products

FROM sales_by_category s
JOIN categories c
    ON c.category_id = s.category_id

LEFT JOIN rating_by_category r
    ON r.category_id = s.category_id

WHERE r.average_rating > 4

ORDER BY
    s.revenue DESC,
    c.category_id

LIMIT 5;
```

For SQL Server, use the same `TOP (5)` and `BIT` adaptations described earlier.

The `LEFT JOIN` explicitly represents categories whose rating might be missing. The final rating predicate excludes those categories, as required by the selected business definition.

### **60.3 Additional optimization**

The `sales` CTE is referenced twice. Whether its results are reused, materialized or recomputed depends on the engine and optimizer decisions.

Potential materialization mechanisms:

| SQL Server          | PostgreSQL                                     | MySQL                                         |
| ------------------- | ---------------------------------------------- | --------------------------------------------- |
| `#temp` table       | Temporary table or eligible `MATERIALIZED` CTE | Temporary table or materialized derived query |
| Temp-table indexes  | Temp-table indexes                             | Temp-table indexes                            |
| Separate statistics | `ANALYZE` temporary table                      | Engine-dependent temporary-table statistics   |

For an expensive sales-producing subtree, controlled materialization may avoid repeated execution. It also introduces intermediate-storage costs, so benchmark the alternative.

## **61. Physical design improvements for the capstone**

### **SQL Server**

```
CREATE INDEX ix_orders_capstone
ON dbo.orders(user_id, created_at)
INCLUDE (order_id)
WHERE status = 'completed';
```

```
CREATE INDEX ix_items_capstone
ON dbo.order_items(order_id)
INCLUDE (product_id, quantity, unit_price);
```

```
CREATE INDEX ix_reviews_capstone
ON dbo.reviews(product_id)
INCLUDE (rating);
```

### **PostgreSQL**

```
CREATE INDEX ix_orders_capstone
ON orders(user_id, created_at)
INCLUDE (order_id)
WHERE status = 'completed';
```

```
CREATE INDEX ix_items_capstone
ON order_items(order_id)
INCLUDE (product_id, quantity, unit_price);
```

```
CREATE INDEX ix_reviews_capstone
ON reviews(product_id)
INCLUDE (rating);
```

```
CREATE STATISTICS st_country_tier
    (dependencies, mcv)
ON country_code, tier
FROM users;

ANALYZE users;
```

### **MySQL**

```
CREATE INDEX ix_orders_capstone
ON orders(user_id, status, created_at);
```

```
CREATE INDEX ix_items_capstone
ON order_items(
    order_id,
    product_id,
    quantity,
    unit_price
);
```

```
CREATE INDEX ix_reviews_capstone
ON reviews(product_id, rating);
```

These are optimization candidates. Test against an alternative date-leading orders index when the reporting window is more selective than the user population.

Avoid retaining redundant baseline indexes without measuring whether they remain useful to other workloads.

## **62. Capstone before-and-after evaluation**

| Property                            | Original                          | Solution A                        | Solution B                    |
| ----------------------------------- | --------------------------------- | --------------------------------- | ----------------------------- |
| Financial revenue                   | Inflated                          | Inflated, preserved               | Corrected                     |
| Rating weighting                    | By purchased-item frequency       | Preserved                         | Each eligible review once     |
| Unreviewed product sales            | Excluded                          | Excluded                          | Included                      |
| Distinct buyer semantics            | Reviewed-product sales population | Preserved                         | All qualifying sales          |
| Join fan-out                        | 40× modeled                       | Removed from joined sales         | Independent aggregation       |
| Business-equivalent to original     | Reference                         | Yes, subject to numeric semantics | No, intentional correction    |
| Appropriate for financial reporting | No                                | No                                | Potentially, after validation |

#### **Modeled sales-join intermediate cardinality**

Original

**72M**

Solution A

**≤1.8M**

Solution B

**1.8M**

Solution B's sales branch processes the qualifying item population without joining it to reviews. Its separate review branch has additional work not represented by these bars.

The completed optimization should report measured duration, CPU, storage access, temporary I/O and concurrency effects after running the laboratory.

A 40× reduction in one intermediate population is not a guaranteed 40× end-to-end speedup.

# **Part III — Practical laboratories**

## **63. Shared laboratory environment**

Use an isolated database for each engine.

Complete the following common setup:

```
1. Generate engine-specific schema.
2. Create the six tables and baseline indexes.
3. Generate the small dataset.
4. Load all tables in dependency order.
5. Refresh optimizer statistics.
6. Configure permitted runtime instrumentation.
7. Capture database version and configuration.
8. Use the same fixed reporting window.
9. Save baseline and candidate plans separately.
10. Record all configuration changes for restoration.
```

Use the SQL and Python implementations above as the shared executable laboratory toolkit.

For each experiment, collect baseline and candidate evidence under comparable conditions.

The laboratories below are compact investigation recipes referencing that common setup. Plan shapes are expected or illustrative, not guaranteed measured output.

## **64. Laboratories 01–05 — Execution-plan collection and parsing**

| Lab | Objective                 | Setup and execution                                       | Expected investigation                                             |
| --- | ------------------------- | --------------------------------------------------------- | ------------------------------------------------------------------ |
| 01  | Estimated vs actual plans | Run the query from Section 4 with both collection methods | Compare estimated rows, runtime rows and missing properties        |
| 02  | SQL Server XML            | Save STATISTICS XML output; run XML adapter               | Inspect `RelOp`, thread counters, grants and warnings              |
| 03  | PostgreSQL JSON           | Save EXPLAIN ANALYZE JSON; run PostgreSQL adapter         | Validate loops and cumulative rows                                 |
| 04  | MySQL TREE                | Save EXPLAIN ANALYZE TREE output                          | Validate iterator depth and repeated executions                    |
| 05  | MySQL JSON                | Collect versions 1 and 2                                  | Confirm estimated versus actual metrics and structural limitations |

For each lab, compare the output of the Python adapter against the original plan manually. Restore any changed session settings.

## **65. Laboratory 06 — Cardinality error propagation**

**Objective:** Identify the earliest significant estimation error.

Baseline query:

```
SELECT COUNT(*)
FROM users
WHERE country_code IN ('SG', 'MY')
  AND tier IN ('premium', 'enterprise');
```

Then expand the query:

```
SELECT COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.country_code IN ('SG', 'MY')
  AND u.tier IN ('premium', 'enterprise')
  AND o.status = 'completed';
```

Then add `order_items`.

Collect an actual plan at each stage.

Baseline expected pattern:

```
Underestimated user filter
└── Underestimated downstream join
```

Apply the statistics corrections in Section 25.

Candidate expected pattern:

```
Improved user estimate
└── Revised downstream estimate / strategy
```

Calculate Q-error independently for each stage. Verify that query results are unchanged. Remove experimental statistics when cleanup is required.

## **66. Laboratory 07 — Repeated lookup amplification**

Query:

```
SELECT
    order_id,
    total_amount,
    created_at
FROM orders
WHERE user_id = 1;
```

Use a customer with a large order population, identified through:

```
SELECT user_id, COUNT(*) AS orders_count
FROM orders
GROUP BY user_id
ORDER BY orders_count DESC;
```

Baseline expectation:

```
Index access → repeated base-table access
```

Candidate: create the covering index described in Section 10.

Measure actual executions, logical reads, CPU and returned rows.

Cleanup: remove the experimental index after the comparison.

## **67. Laboratory 08 — Join algorithm investigation**

Query:

```
SELECT
    u.user_id,
    SUM(o.total_amount) AS total_amount
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
GROUP BY u.user_id;
```

For PostgreSQL, controlled diagnostic alternatives:

```
BEGIN;

SET LOCAL enable_hashjoin = off;
SET LOCAL enable_mergejoin = off;

EXPLAIN (ANALYZE, BUFFERS)
SELECT u.user_id, SUM(o.total_amount)
FROM users u
JOIN orders o ON o.user_id = u.user_id
GROUP BY u.user_id;

ROLLBACK;
```

Compare with default planner settings.

SQL Server can use diagnostic join hints, such as `OPTION (HASH JOIN)` or `OPTION (LOOP JOIN)`, when valid for the query.

MySQL investigation should focus on supported Nested Loop and Hash Join strategies and the optimizer's selected access paths.

Do not permanently disable join algorithms based on one experiment.

## **68. Laboratory 09 — Residual predicate optimization**

Baseline:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1
  AND status = 'completed'
  AND created_at >= '2026-09-02';
```

Use the user-only index first, then the composite index from Section 10.

Compare:

```
Baseline:
  Index on user_id
  Filter on status and date

Candidate:
  Composite index
  More predicates applied during access
```

Record rows examined, rows returned and access amplification. Validate identical results and remove the candidate index if it is not retained for the capstone.

## **69. Laboratories 10–11 — Spills and memory grants**

Run the large aggregation and sort workload:

```
SELECT
    product_id,
    SUM(quantity * unit_price) AS revenue
FROM order_items
GROUP BY product_id
ORDER BY revenue DESC;
```

SQL Server: collect actual plans and memory-grant DMV output concurrently.

PostgreSQL: compare low and moderate session-local `work_mem`.

MySQL: collect filesort and temporary-table evidence using the Section 18 procedure.

Expected baseline: possible hash batching, disk sort or temporary I/O.

Candidate: reduce input width, improve cardinality, use relevant indexes or adjust memory in a controlled session.

Validate results and concurrency implications. Restore all settings.

## **70. Laboratory 12 — Parallel worker skew**

Create a highly skewed grouping population by analyzing hot products:

```
SELECT
    product_id,
    COUNT(*) AS item_count
FROM order_items
GROUP BY product_id
ORDER BY item_count DESC;
```

Then execute a large join and aggregation under eligible parallel configurations.

Compare SQL Server thread counters and PostgreSQL worker information.

The test requires a large enough dataset for parallelism to be selected. Small datasets may remain serial.

Calculate maximum-to-average worker skew only for compatible workers and row scopes.

## **71. Laboratories 13–15 — Parameter sensitivity and historical regressions**

| Lab                        | Procedure                                                                             | Candidate                                            | Validation                                   |
| -------------------------- | ------------------------------------------------------------------------------------- | ---------------------------------------------------- | -------------------------------------------- |
| 13 — Parameter sensitivity | Execute hot and cold customer parameters                                              | PSP, recompilation, custom plans or access changes   | Compare parameter-specific plans             |
| 14 — Statistics correction | Capture estimates before and after relevant statistics updates                        | Histograms, composite or extended statistics         | Compare Q-error and unchanged results        |
| 15 — Plan regression       | Save a baseline, introduce a controlled index/statistics change, collect another plan | Restore prior design or validated plan stabilization | Compare fingerprints, CPU, reads and latency |

Use Sections 24–26 for executable diagnostics.

Do not clear the entire production plan cache to reproduce a laboratory plan-cache problem.

## **72. Laboratory 16 — Wait-event correlation**

Run a sufficiently expensive query from one session.

Use a second session to sample active requests and waits using Section 22.

Record:

```
Timestamp
Session ID
Query identifier
Current wait
CPU consumed
Elapsed duration
Blocking session
```

Correlate observations with the execution plan.

A single wait sample can be misleading. Collect multiple samples or use appropriate historical instrumentation.

## **73. Laboratory 17 — Blocking and deadlocks**

### **PostgreSQL or MySQL**

Session A:

```
START TRANSACTION;

UPDATE users
SET is_active = FALSE
WHERE user_id = 1;
```

Do not commit yet.

Session B:

```
START TRANSACTION;

UPDATE users
SET is_active = TRUE
WHERE user_id = 1;
```

Session B should wait, subject to timeout and configuration.

Inspect the blocking relationship using the engine-specific diagnostic queries.

Cleanup: roll back both sessions.

For SQL Server, use `BEGIN TRANSACTION` and `BIT` values `0` and `1`.

### **Deadlock extension**

In an isolated environment:

```
Session A locks user 1.
Session B locks user 2.
Session A requests user 2.
Session B requests user 1.
```

The engine should eventually detect or otherwise resolve the conflicting dependency cycle according to its configuration.

Candidate correction: acquire resources in a consistent order, keep transactions short, and implement appropriate retry and idempotency behavior.

## **74. Laboratory 18 — CPU versus storage bottlenecks**

Baseline:

```
SELECT
    SUM(quantity * unit_price)
FROM order_items;
```

Measure repeated executions under documented cache conditions.

Collect CPU time, elapsed time, logical reads, physical reads and file-I/O deltas where available.

Candidate optimization: a narrower access path, a suitable analytical storage structure or precomputed aggregate where valid.

Never flush shared production caches for benchmarking.

## **75. Laboratory 19 — Distributed execution-plan analysis**

This lab requires a separate distributed relational deployment or extension for a genuine distributed execution plan. A standalone local database does not satisfy that requirement.

Without such a platform, model network movement using Python:

```
def shuffle_seconds(    rows,    bytes_per_row,    network_gbps):    bits = rows * bytes_per_row * 8    return bits / (        network_gbps * 1_000_000_000    )print(    shuffle_seconds(        50_000_000, 100, 10    ))
```

Expected modeled lower bound:

```
4.0
```

Compare against partial aggregation of 500,000 rows.

This fallback validates the transfer-volume calculation, not distributed engine performance.

## **76. Laboratory 20 — Columnstore and analytical optimization**

SQL Server, isolated database:

```
CREATE NONCLUSTERED COLUMNSTORE INDEX
    ix_items_analytics
ON dbo.order_items (
    product_id,
    quantity,
    unit_price
);
```

Run:

```
SELECT
    product_id,
    SUM(quantity * unit_price) AS revenue
FROM dbo.order_items
GROUP BY product_id;
```

Compare rowstore and candidate plans.

Investigate batch execution, columnstore scans, rowgroups and CPU.

Cleanup:

```
DROP INDEX ix_items_analytics
ON dbo.order_items;
```

For PostgreSQL, investigate BRIN and partition pruning separately. MySQL HeatWave experiments require access to the relevant service; ordinary InnoDB does not provide an equivalent HeatWave execution engine.

## **77. Laboratories 21–23 — Automated comparison and financial correctness**

### **Lab 21: Plan comparison**

Capture baseline and candidate plans and parse both:

```
from pathlib import Pathfrom plan_forensics import (    parse_postgres,    compare)before = parse_postgres(    Path("baseline.json").read_text())after = parse_postgres(    Path("candidate.json").read_text())print(compare(before, after))
```

Expected findings may include a different operator tree, lower intermediate row populations or improved cardinality accuracy.

### **Lab 22: Financial correctness**

Build the two-sales, three-reviews example from Section 52 using temporary tables or CTEs.

Validate:

```
Original revenue: 900
Equivalent factorization: 900
Business-corrected revenue: 300
```

Add additional cases for:

- Unreviewed products.
- NULL review ratings.
- Multiple products purchased by the same buyer.
- Identical revenue amounts.
- Ratings at the HAVING threshold.
- Categories with no valid ratings.

### **Lab 23: Performance and correctness regression testing**

Execute representative query variants repeatedly, under stable test conditions.

Record individual latency samples rather than only averages.

Use this nearest-rank percentile function:

```
from math import ceildef percentile(samples, p):    if not samples:        return None    if not 0 < p <= 100:        raise ValueError("Invalid percentile")    ordered = sorted(samples)    index = ceil(        len(ordered) * p / 100    ) - 1    return ordered[index]
```

Validate p50, p95, p99, result multisets and resource-consumption limits.

## **78. Laboratory 24 — Complete capstone**

Execute the capstone in the following sequence.

### **Interactive capstone execution checklist**

Completion

**0 / 14**

Create isolated databases and load the six tables

Capture database versions and configuration

Capture baseline actual and estimated plans

Identify the first significant cardinality error

Quantify the 40× illustrative review fan-out using actual lab counts

Collect CPU, memory, reads, waits and temporary I/O

Execute equivalent-result Solution A

Validate Solution A against original semantics and numeric types

Execute business-corrected Solution B

Validate independent sales revenue and rating measures

Test candidate indexes and statistics independently

Compare normalized plans using the Python toolkit

Benchmark representative parameters and concurrency

Document results, rollback and production-readiness conclusions

&#x20;Copy checklist

# **Part IV — Enterprise production troubleshooting reference**

## **79. Master diagnostic decision tree**

Multiple branches may be true simultaneously. Treat this as a diagnostic sequence, not mutually exclusive categories.

## **80. Production incident runbook**

| Stage               | Actions                                                                            |
| ------------------- | ---------------------------------------------------------------------------------- |
| 0–5 minutes         | Establish business impact, error rate, latency and affected services               |
| 5–15 minutes        | Capture active requests, blocking, resource metrics and relevant query identifiers |
| Investigation       | Compare plans, parameters, cardinality and wait evidence                           |
| Mitigation          | Apply the safest reversible intervention                                           |
| Validation          | Confirm recovery across application and database metrics                           |
| Stabilization       | Monitor regressions, resource pressure and error rates                             |
| Root-cause analysis | Reproduce, quantify and document the underlying problem                            |
| Prevention          | Add regression checks, alerts and design improvements                              |

The time ranges are illustrative operational targets, not guarantees. Incident severity and organizational procedures determine the appropriate escalation timeline.

### **Evidence package**

```
incident/
├── timeline.md
├── business-impact.md
├── query-text.sql
├── parameter-samples.json
├── baseline-plan.*
├── regression-plan.*
├── candidate-plan.*
├── runtime-metrics.csv
├── wait-samples.csv
├── blocking-evidence.txt
├── configuration.json
├── result-validation.json
└── mitigation-and-rollback.md
```

Protect confidential parameters, account identifiers, payment data and customer information when exporting execution plans.

## **81. Cross-engine diagnostic cheat sheet**

| Investigation         | SQL Server                     | PostgreSQL                                      | MySQL                                     |
| --------------------- | ------------------------------ | ----------------------------------------------- | ----------------------------------------- |
| Estimated plan        | `SHOWPLAN_XML`                 | `EXPLAIN`                                       | `EXPLAIN FORMAT=JSON`                     |
| Actual plan           | `STATISTICS XML`               | `EXPLAIN ANALYZE`                               | `EXPLAIN ANALYZE`                         |
| Read evidence         | `STATISTICS IO`                | `BUFFERS`                                       | Performance Schema                        |
| CPU/elapsed           | `STATISTICS TIME`, DMVs        | Execution time and external CPU instrumentation | Performance Schema                        |
| Active SQL            | `dm_exec_requests`             | `pg_stat_activity`                              | `events_statements_current`               |
| Blocking              | Blocking session IDs and locks | `pg_blocking_pids()`                            | `data_lock_waits`                         |
| Historical statements | Query Store                    | `pg_stat_statements`                            | Statement digest summaries                |
| Memory workspace      | `dm_exec_query_memory_grants`  | `work_mem`, plan evidence                       | Memory instruments                        |
| Temporary I/O         | tempdb, spills                 | Temp blocks, sort/hash details                  | Temporary-table and file-I/O counters     |
| Statistics            | `DBCC SHOW_STATISTICS`         | `pg_stats`, `pg_stats_ext`                      | Histograms and index statistics           |
| Storage I/O           | `dm_io_virtual_file_stats`     | `pg_stat_io`                                    | File summary instruments                  |
| Transaction log       | Log DMVs and waits             | WAL statistics                                  | InnoDB redo/binlog metrics                |
| Parameter behavior    | PSP, OPPO, plan cache          | Custom/generic plans                            | Prepared statement and optimizer behavior |
| Parallel analysis     | Showplan thread counters       | Worker instrumentation                          | Limited for ordinary InnoDB SELECTs       |

## **82. Essential database performance formulas**

| Formula                                            | Application                        |
| -------------------------------------------------- | ---------------------------------- |
| \\(Q=\max(A/E,E/A)\\)                              | Cardinality error                  |
| \\(A/E\\)                                          | Under/overestimation direction     |
| \\(Rows\_{total}=Rows\_{loop}\times Loops\\)       | Per-loop cardinality normalization |
| \\(Rows\_{read}/Rows\_{returned}\\)                | Access amplification               |
| \\(Executions\_{actual}/Executions\_{estimated}\\) | Execution amplification            |
| \\(N\_{outer}\times Cost\_{inner}\\)               | Nested Loop work model             |
| \\(N\log_2N\\)                                     | Comparison-sort growth             |
| \\(MaxWorkerRows/MeanWorkerRows\\)                 | Parallel skew                      |
| \\(CPU/Elapsed\\)                                  | Average effective CPU concurrency  |
| \\(UsedMemory/GrantedMemory\\)                     | Grant utilization                  |
| \\(IOPS\times IOSize\\)                            | Storage throughput                 |
| \\(IOPS\times Latency\\)                           | Modeled outstanding I/O            |
| \\(L=\lambda W\\)                                  | Little's Law                       |
| \\(1/((1-f)+f/P)\\)                                | Amdahl speedup                     |
| \\(Bytes\times8/Bandwidth\\)                       | Network transfer lower bound       |
| \\(1-(1-p)^N\\)                                    | Independent shard tail-risk model  |
| \\(Executions\times MeanCPU\\)                     | Accumulated workload CPU           |
| \\((T_b-T_a)/T_b\times100\\)                       | Percentage latency reduction       |
| \\(T_b/T_a\\)                                      | Speedup factor                     |

Always verify denominator handling, measurement units, timing scope and model assumptions.

## **83. Optimization decision matrix**

| Evidence                | First investigation              | Potential optimization             | Avoid                               |
| ----------------------- | -------------------------------- | ---------------------------------- | ----------------------------------- |
| Severe Q-error          | Statistics and parameter context | Statistics correction              | Arbitrary join forcing              |
| Repeated lookups        | Inner execution counts           | Covering access                    | Indexing every column               |
| High residual filtering | Predicate placement              | Composite index or rewrite         | Assuming Seek means efficient       |
| Hash spill              | Build population and memory      | Reduce input, correct estimates    | Global memory increase first        |
| Sort spill              | Ordering and row width           | Ordered access, narrower input     | Treating all sorts as bad           |
| Overgrant               | Estimated versus used workspace  | Feedback, statistics               | Unnecessary grant reservation       |
| Parallel skew           | Per-worker population            | Distribution correction            | Increasing DOP blindly              |
| CPU pressure            | Expensive operator work          | Reduce scans and computation       | Blaming storage without evidence    |
| Storage latency         | I/O deltas and access volume     | Reduce I/O or improve storage      | Relying on cache-hit ratio alone    |
| Blocking                | Transaction dependencies         | Shorter transactions               | Increasing pool indefinitely        |
| Plan regression         | Historical comparison            | Validated stabilization            | Clearing global plan cache          |
| Fan-out                 | Join grain and multiplicity      | Preaggregation or business rewrite | Adding DISTINCT as a universal fix  |
| Distributed shuffle     | Routing and partition keys       | Colocation, local aggregation      | Broadcasting large inputs           |
| OLTP interference       | Shared resource contention       | Isolation or analytical offloading | Uncontrolled analytical concurrency |

## **84. Production readiness checklist**

#### **Production deployment readiness**

**0/18**

Business semantics and financial calculations validated

NULL and duplicate semantics validated

Decimal precision and rounding policies validated

Deterministic top-N ordering established

Representative parameter distributions tested

Actual and estimated plans captured

Cardinality errors investigated

CPU and logical/physical reads measured

Memory grants and spills investigated

Parallel worker behavior evaluated

Transaction isolation and locking tested

Concurrent workload benchmark completed

p50, p95 and p99 compared

Index write overhead evaluated

Plan regression monitoring configured

Deployment and rollback procedures documented

Sensitive diagnostic information protected

Application and database SLOs verified

&#x20;Copy readiness checklist

# **Part V — Curriculum integration**

## **85. How Lessons 01–20 connect**

| Lesson | Engineering knowledge       | Application in the capstone                          |
| ------ | --------------------------- | ---------------------------------------------------- |
| 01     | Execution plan fundamentals | Establish optimizer versus execution behavior        |
| 02     | Execution plan trees        | Traverse the complete operator pipeline              |
| 03     | Physical access operators   | Quantify scans, seeks and lookups                    |
| 04     | Join algorithms             | Diagnose nested loops and hash joins                 |
| 05     | Sort and aggregation        | Investigate DISTINCT, grouping and sorting           |
| 06     | Intermediate results        | Evaluate materialization and repeated work           |
| 07     | Parallel execution          | Diagnose exchanges and worker skew                   |
| 08     | Cardinality estimation      | Find the 500× estimation error                       |
| 09     | Cost-based optimization     | Understand the selected join order                   |
| 10     | Plan caching                | Diagnose parameter-sensitive strategies              |
| 11     | Memory architecture         | Investigate grants and spills                        |
| 12     | CPU and wait statistics     | Separate processing from waiting                     |
| 13     | Storage and logging         | Diagnose physical I/O and durability                 |
| 14     | Index engineering           | Design appropriate access paths                      |
| 15     | Query rewriting             | Remove unnecessary join fan-out                      |
| 16     | Transaction processing      | Preserve transactional correctness                   |
| 17     | Observability               | Correlate plans and production metrics               |
| 18     | Distributed processing      | Analyze shuffle and shard behavior                   |
| 19     | Analytical processing       | Evaluate columnstore and OLAP workloads              |
| 20     | End-to-end forensics        | Combine all techniques into a repeatable methodology |

## **86. Official technical documentation**

### **Microsoft SQL Server**

- [Actual execution plans](https://learn.microsoft.com/en-us/sql/relational-databases/performance/display-an-actual-execution-plan/?utm_source=chatgpt.com)
- [Logical and physical Showplan operators](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com)
- [Intelligent query processing](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing?utm_source=chatgpt.com)
- [Parameter Sensitive Plan optimization](https://learn.microsoft.com/en-us/sql/relational-databases/performance/parameter-sensitive-plan-optimization?utm_source=chatgpt.com)
- [Optional Parameter Plan Optimization](https://learn.microsoft.com/en-us/sql/relational-databases/performance/optional-parameter-optimization?utm_source=chatgpt.com)
- [Memory grant troubleshooting](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-memory-grant-issues?utm_source=chatgpt.com)

### **PostgreSQL 18**

- [EXPLAIN command](https://www.postgresql.org/docs/18/sql-explain.html?utm_source=chatgpt.com)
- [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)
- [Planner statistics](https://www.postgresql.org/docs/18/planner-stats.html?utm_source=chatgpt.com)
- [Resource consumption](https://www.postgresql.org/docs/18/runtime-config-resource.html?utm_source=chatgpt.com)
- [Prepared statements](https://www.postgresql.org/docs/18/sql-prepare.html?utm_source=chatgpt.com)
- [pg_stat_statements](https://www.postgresql.org/docs/18/pgstatstatements.html?utm_source=chatgpt.com)

### **MySQL 8.4 LTS**

- [EXPLAIN statement](https://dev.mysql.com/doc/refman/8.4/en/explain.html?utm_source=chatgpt.com)
- [EXPLAIN output format](https://dev.mysql.com/doc/refman/8.4/en/explain-output.html?utm_source=chatgpt.com)
- [Internal temporary tables](https://dev.mysql.com/doc/refman/8.4/en/internal-temporary-tables.html?utm_source=chatgpt.com)
- [ORDER BY optimization](https://dev.mysql.com/doc/refman/8.4/en/order-by-optimization.html?utm_source=chatgpt.com)
- [Performance Schema](https://dev.mysql.com/doc/refman/8.4/en/performance-schema.html?utm_source=chatgpt.com)
- [Server system variables](https://dev.mysql.com/doc/refman/8.4/en/server-system-variables.html?utm_source=chatgpt.com)

## **87. Final capstone conclusions**

First demonstrated estimation error

# **500×**

300 estimated eligible users versus 150,000 actual.

Review-join amplification

# **40×**

1.8 million item rows expand to 72 million joined rows.

Equivalent optimization

# **Factorization**

Remove intermediate fan-out while preserving original mathematical semantics.

Business correction

# **Independent aggregation**

Calculate sales and review metrics separately at their correct grain.

### **Deliverable boundaries**

This lesson provides the cross-engine forensic methodology, executable reference code, schema and data generators, optimization candidates, illustrative plans, 24 laboratory recipes, diagnostic calculators and production runbooks.

The Python toolkit is a baseline implementation requiring additional real-world fixtures and testing before production deployment. The laboratories have not been executed against live database instances, and their exact operator shapes and measured performance outcomes remain to be collected. The distributed and HeatWave exercises require their respective environments for actual execution-plan validation.

## **88. The master engineering principle**

The most important outcome of the entire 20-lesson curriculum is the ability to distinguish six different questions:

| Question                                   | Engineering discipline            |
| ------------------------------------------ | --------------------------------- |
| What did the optimizer expect?             | Cardinality and costing           |
| What did the execution engine actually do? | Execution-plan forensics          |
| Why did the query take so long?            | Runtime resource diagnosis        |
| Where did unnecessary work originate?      | Root-cause analysis               |
| Can that work be eliminated?               | Physical and logical optimization |
| Is the optimized result still correct?     | Semantic and financial validation |

An experienced database performance engineer does not optimize execution plans simply to make their graphical operators look better.

The objective is to produce **correct results, predictable latency, efficient resource utilization, sustainable concurrency and stable production behavior**.

The capstone demonstrates why this distinction matters: correcting the 500× cardinality estimation error may improve plan selection, eliminating the 40× review fan-out may improve execution efficiency, but neither operation automatically guarantees correct financial revenue.

Only a complete investigation connecting optimizer behavior, execution evidence, business semantics and controlled validation constitutes enterprise-grade database performance engineering.

**End of Lesson 20 — Advanced Database Performance Engineering: End-to-End Execution Plan Forensics & Enterprise Optimization Masterclass.**

No knowledge assessment is included.
