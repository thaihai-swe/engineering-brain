# **5. Physical operators and pipeline architecture**

A production database execution engine is effectively a runtime for relational algebra.

Each physical operator has four important characteristics:

- **Input contract:** What data and physical properties it requires.
- **Output contract:** What data and physical properties it produces.
- **Execution behavior:** Whether it streams, buffers or blocks.
- **Resource consumption:** CPU, memory, storage I/O and synchronization.

## **5.1 Streaming versus blocking operators**

## **Execution pipeline**

| Physical operator   | Execution behavior            | Typical memory requirement  |
| ------------------- | ----------------------------- | --------------------------- |
| Table Scan          | Streaming                     | Low                         |
| Index Seek          | Streaming                     | Low                         |
| Filter              | Streaming                     | Low                         |
| Projection          | Streaming                     | Low                         |
| Limit / Top         | Streaming                     | Low                         |
| Nested Loop Join    | Usually streaming             | Low, excluding children     |
| Hash Join           | Blocks on build input         | Medium to high              |
| Merge Join          | Streaming with sorted inputs  | Low to high with duplicates |
| Full Sort           | Blocking                      | High                        |
| Top-N Sort          | Blocking, bounded state       | Depends on N                |
| Stream Aggregate    | Blocks per group              | Low                         |
| Hash Aggregate      | Typically blocking            | Depends on group count      |
| Materialize / Spool | Eager or lazy                 | Variable                    |
| Window operator     | Depends on frame and function | Variable                    |

The important distinction is not simply whether an operator uses memory.

A Filter may use memory but does not need all input rows before returning the first qualifying row. A full Sort normally must inspect every input row before it can guarantee the first sorted result.

## **5.2 Time to first row versus total execution time**

Consider two plans processing one million accounts.

**Plan A: Streaming**

```
Limit 10
└── Filter
    └── Index Scan
```

**Plan B: Blocking**

```
Limit 10
└── Sort
    └── Filter
        └── Table Scan
```

Suppose each plan eventually produces the same ten results.

Illustrative time to first result

Plan A

12 ms

Plan B

840 ms

Hypothetical values, not measured benchmark results.

Plan B may still be a good plan if no appropriate ordering index exists.

The engineering objective depends on the workload:

- Mobile banking transaction history: low first-row and end-to-end latency.
- End-of-day ledger reconciliation: total throughput and correctness.
- Regulatory export: predictable resource consumption and completion time.

# **6. Access operators: scans, seeks, filters and projections**

## **6.1 Table Scan**

A table scan traverses the relevant storage pages and returns qualifying visible tuples.

The scan bridges Lessons 22–24 with today's execution engine:

1. Find the next heap or clustered-index page.
2. Request the page through the storage access layer.
3. Acquire the necessary page protection.
4. Inspect slot entries and records.
5. Evaluate record visibility.
6. Decode required values.
7. Return a row or batch.
8. Release page protection appropriately.

Production engines avoid returning references to mutable page memory after releasing the protection needed to access that memory safely.

### **Engine comparison**

| SQL Server                                             | PostgreSQL                         | MySQL InnoDB                      |
| ------------------------------------------------------ | ---------------------------------- | --------------------------------- |
| Table Scan for heaps                                   | Seq Scan                           | Table scan                        |
| Clustered Index Scan for clustered tables              | Parallel Seq Scan where applicable | FULL scan through clustered index |
| IAM/allocation or index-order traversal as appropriate | Heap blocks                        | Clustered B-tree records          |
| Buffer manager                                         | Shared buffers and OS cache        | InnoDB buffer pool                |

### **Scan cost mathematics**

Suppose:

- 10 million rows.
- Average storage consumption per row: 100 bytes.
- Page size: 8,192 bytes.
- Effective page occupancy: 80%.

Then:

\\[ R\_{\text{page}}= \left\lfloor\frac{8192\times0.8}{100}\right\rfloor=65 \\]

\\[ P=\left\lceil\frac{10,000,000}{65}\right\rceil=153,847 \\]

The approximate page data touched is:

\\[ 153,847\times8192 \approx 1.174\text{ GiB} \\]

Assuming a hypothetical 500 MiB/s effective sequential read rate:

\\[ T\_{\text{IO}}\approx\frac{1201.93}{500}=2.40\text{ s} \\]

If 95% of referenced pages are already cached, physical storage reads may be substantially smaller. Nevertheless, the executor must still perform logical page access, record processing and any relevant filtering.

**A query can be CPU-bound despite reading entirely from memory.**

## **6.2 Index Seek and Index Scan**

### **Index access paths**

A range seek descends to its starting key, then traverses the relevant linked leaves. A scan visits a larger index region.

For a B+ tree with height \\(h\\), \\(k\\) qualifying records and approximately \\(f\\) entries per leaf:

\\[ C\_{\text{index}}\approx h+\left\lceil\frac{k}{f}\right\rceil \\]

This excludes table lookups, visibility checks and caching effects.

For a non-covering index:

\\[ C\_{\text{total}}= C\_{\text{index}}+C\_{\text{lookups}} \\]

A few index lookups can be excellent. Hundreds of thousands of randomly distributed lookups can be more expensive than scanning the table once.

### **Storage engine differences**

| Access pattern    | SQL Server                               | PostgreSQL                                | InnoDB                                                |
| ----------------- | ---------------------------------------- | ----------------------------------------- | ----------------------------------------------------- |
| Point lookup      | Index Seek                               | Index Scan                                | `const`, `ref`, `eq_ref` access, depending on context |
| Range lookup      | Index Seek                               | Index Scan                                | `range`                                               |
| Covering index    | Nonclustered index with required columns | Index Only Scan, subject to visibility    | Covering index access                                 |
| Fetch base record | Key Lookup / RID Lookup                  | Heap fetch                                | Clustered index lookup from secondary index           |
| Index traversal   | Index Scan                               | Index Scan without restrictive conditions | `index`                                               |

A MySQL `EXPLAIN` access type is not always equivalent to a complete physical operator. It describes an important part of the row access strategy.

## **6.3 Filter operator and SQL three-valued logic**

Logical selection:

\\[ \sigma_p(R) \\]

A filter accepts records only when predicate \\(p\\) evaluates to SQL TRUE.

SQL predicates may return:

- TRUE
- FALSE
- UNKNOWN

For example:

```
SELECT *
FROM accounts
WHERE balance > 1000;
```

Assuming balance is nullable:

| Account | Balance | Predicate | Returned? |
| ------- | ------- | --------- | --------- |
| 101     | 1,500   | TRUE      | Yes       |
| 102     | 700     | FALSE     | No        |
| 103     | NULL    | UNKNOWN   | No        |
| 104     | 3,000   | TRUE      | Yes       |

A correct executor must not confuse SQL UNKNOWN with FALSE throughout expression evaluation, even though both are discarded by a `WHERE` filter.

### **Selectivity**

\\[ s=\frac{N\_{\text{out}}}{N\_{\text{in}}} \\]

For 10 million input rows and 150,000 qualifying rows:

\\[ s=0.015=1.5\\% \\]

### **Predicate pushdown**

```
Less efficient:

Filter: account_status = 'ACTIVE'
└── Join
    ├── Customers
    └── Accounts

Potentially more efficient:

Join
├── Customers
└── Filter: account_status = 'ACTIVE'
    └── Accounts
```

Pushing an applicable predicate below a join can reduce:

- Join search work.
- Hash table size.
- Intermediate rows.
- Network or parallel exchange traffic.
- Memory pressure.

However, outer joins, volatile functions and NULL semantics restrict which transformations are valid.

## **6.4 Projection operator**

\\[ \pi\_{\text{account\\\_id},\text{balance}}(R) \\]

Projection removes unwanted attributes and evaluates required expressions.

```
SELECT account_id, balance
FROM accounts;
```

Suppose 5 million rows flow into a Hash Join.

| Representation        | Row width | Approximate payload |
| --------------------- | --------- | ------------------- |
| Full account record   | 256 bytes | 1,280 MB            |
| Required join columns | 24 bytes  | 120 MB              |

Payload reduction:

\\[ 1-\frac{24}{256}=90.625\\% \\]

These figures exclude metadata and allocator overhead.

**Projection pruning is a resource optimization, not merely a presentation operation.**

It reduces hash payloads, sort records, exchange messages and temporary intermediate results.

# **7. Join execution engine internals**

Joins are among the most important physical operators because they combine data access, cardinality, memory management and CPU processing.

We will use this banking query:

```
SELECT
    a.account_id,
    c.customer_name,
    t.transaction_id,
    t.amount
FROM accounts AS a
JOIN customers AS c
    ON c.customer_id = a.customer_id
JOIN transactions AS t
    ON t.account_id = a.account_id
WHERE a.account_id = 10001;
```

The logical join does not specify an algorithm. The optimizer chooses how the execution engine will produce the result.

## **7.1 Nested Loop Join**

The basic implementation is:

```
for outer_row in outer:    for inner_row in inner:        if join_predicate(outer_row, inner_row):            yield combine(outer_row, inner_row)
```

### **Interactive Nested Loop Join**

Outer: accounts

Account 101

Account 102

Account 103

Inner: transactions

Transaction 1 → 102

Transaction 2 → 101

Transaction 3 → 102

Transaction 4 → 104

Comparison 1 of 12

No match

101 = 102Matches produced: 0

PreviousNext comparison

### **Complexity**

For \\(R\\) outer rows and \\(S\\) inner rows:

\\[ C\_{\text{CPU}}=O(RS+K) \\]

Here \\(K\\) is the number of matching rows emitted.

For a simple page-oriented tuple nested loop, ignoring caching:

\\[ C\_{\text{IO}}=B_R+N_RB_S \\]

Where:

- \\(B_R\\): outer relation page count.
- \\(B_S\\): inner relation page count.
- \\(N_R\\): outer relation row count.

For a block nested loop with \\(M\\) available page buffers:

\\[ C\_{\text{IO}} = B_R+ \left\lceil\frac{B_R}{M-2}\right\rceil B_S \\]

This assumes two buffers are reserved for the inner scan and output.

### **Example**

Suppose:

- Outer relation: 1,000 pages, 100,000 rows.
- Inner relation: 5,000 pages.
- Available join buffers: 102 pages.

Simple tuple nested loop:

\\[ 1000+100000(5000)=500001000 \\]

Block nested loop:

\\[ 1000+\left\lceil\frac{1000}{100}\right\rceil 5000 =51000 \\]

This is a classic external-memory algorithm comparison, not a prediction of physical reads on a cached modern database.

## **7.2 Index Nested Loop Join**

Instead of scanning the entire inner relation, the executor passes each outer key to an index lookup.

```
Nested Loop
├── Index Seek: customers
└── Parameterized Index Seek: accounts
    Seek key = customers.customer_id
```

Pseudocode:

```
for customer in customers:    for account in account_index.lookup(customer.customer_id):        yield customer, account
```

Approximate cost:

\\[ C\_{\text{INLJ}} = C\_{\text{outer}}+ N_R(C\_{\text{seek}}+C\_{\text{matching rows}}) \\]

For 100 customers, a four-page index traversal and three matching accounts per customer:

\\[ 100(4+3)=700 \\]

For 1 million customers:

\\[ 1000000(4+3)=7000000 \\]

The same join strategy may be exceptionally efficient for a small outer input and expensive for a large one.

### **Execution plan forensics**

If you see:

```
Nested Loop
├── Outer input: actual rows = 500,000
└── Index Scan: actual loops = 500,000
```

Investigate:

- Whether the outer cardinality was underestimated.
- Whether the inner index covers required columns.
- Whether repeated probes access the same keys.
- Whether alternative join algorithms would reduce total work.
- Whether runtime is dominated by logical reads, storage reads or repeated CPU work.

MySQL's Batched Key Access strategy demonstrates another optimization: grouping index requests to improve locality rather than issuing every lookup independently.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **7.3 Hash Join**

Hash Join is especially effective for equality joins between large, unordered inputs.

It has two phases:

1. Build.
2. Probe.

### **Hash Join — build and probe**

### **Build phase**

```
hash_table = {}for row in build_input:    key = row["account_id"]    hash_table.setdefault(key, []).append(row)
```

### **Probe phase**

```
for row in probe_input:    for match in hash_table.get(row["account_id"], []):        yield combine(match, row)
```

In a real hash table, collisions require equality verification. Equal hash values do not prove that join keys are equal.

### **Complexity**

Expected time complexity under suitable hashing:

\\[ T=O(N_R+N_S+K) \\]

Memory complexity:

\\[ M=O(N_R) \\]

where \\(R\\) is the build relation.

Suppose:

- 1 million accounts in the build input.
- 20 million transactions in the probe input.
- 20 million matching output rows.

Expected hash processing work is proportional to:

\\[ 1M+20M+20M=41M \\]

A naive nested loop would consider:

\\[ 1M\times20M=20\text{ trillion pairs} \\]

The constants and I/O costs matter, but the algorithmic difference is enormous.

### **Hash table memory calculation**

A teaching model:

\\[ M\_{\text{hash}}\approx N_b(W_k+W_p+H_r) + \left\lceil\frac{N_b}{\alpha}\right\rceil W_b \\]

Where:

- \\(N_b\\): build rows.
- \\(W_k\\): key width.
- \\(W_p\\): retained payload width.
- \\(H_r\\): per-row overhead.
- \\(\alpha\\): target load factor.
- \\(W_b\\): bucket-reference width.

### **Hash Join memory calculator**

Assumptions: 8-byte key, 24-byte overhead, 8-byte bucket reference, 75% load factor.Build rows

Retained payload per row

56 bytes

Available operator memory

64 MiB

Estimated requirement

# **94.10 MiB**

Minimum uniform partitions\*

# **2**

Potential spill

\*Idealized lower bound. Actual partition sizing depends on skew, metadata, buffers and the engine's allocation strategy.

This is not a vendor-specific memory-grant formula. Real implementations differ.

## **7.4 Grace Hash Join and disk spilling**

If the build relation cannot fit in memory, the executor can partition both inputs using the same hash function.

For a two-pass Grace Hash Join, assuming uniform partitioning and excluding output materialization:

\\[ C\_{\text{IO}}=3(B_R+B_S) \\]

The three operations are:

1. Read and partition input relations.
2. Write temporary partitions.
3. Read temporary partitions for joining.

If:

\\[ B_R=100,000,\quad B_S=500,000 \\]

then:

\\[ C\_{\text{IO}}=1,800,000\text{ page transfers} \\]

Compared with a fully in-memory hash join:

\\[ C\_{\text{IO}}=600,000 \\]

Spilling increases I/O by approximately three times in this idealized model.

Real engines may retain partitions in memory, repartition oversized groups or employ hybrid strategies.

### **Hash partition skew**

Suppose 40% of all transactions belong to one settlement account.

Hash partitioning by `account_id` cannot distribute that single key across multiple ordinary partitions without additional coordination.

Consequences:

- One oversized partition.
- Repeated spill passes.
- Poor worker utilization.
- Large duplicate groups.
- Potential join-output explosion.

Hash Join is not guaranteed to be efficient merely because its expected asymptotic complexity is linear in the inputs.

## **7.5 Merge Join**

Merge Join exploits sorted input streams.

Given:

```
Accounts:      101  102  103  105
Transactions:  101  101  103  104  105
```

The executor compares the current keys and advances an appropriate input.

### **Interactive Merge Join**

AccountsSorted input

101

102

103

105

TransactionsSorted input

101

101

103

104

105

Step 1 of 8

**101 = 101: produce match**

PreviousNext

This demonstration uses unique account keys, so advancing the transaction stream after a match is sufficient. General many-to-many Merge Join requires additional duplicate-group handling.

### **Complexity**

With already sorted inputs:

\\[ T\_{\text{merge}}=O(N_R+N_S+K) \\]

With unsorted inputs:

\\[ T\_{\text{merge}} = O(N_R\log N_R+N_S\log N_S+N_R+N_S+K) \\]

### **Duplicate groups**

Suppose both relations contain multiple records for the same key.

```
R:
account_id = 101, row R1
account_id = 101, row R2

S:
account_id = 101, row S1
account_id = 101, row S2
account_id = 101, row S3
```

Correct output:

```
R1 × S1
R1 × S2
R1 × S3
R2 × S1
R2 × S2
R2 × S3
```

\\[ K\_{101}=2\times3=6 \\]

The executor must preserve, rewind or materialize enough of the duplicate group to produce every legitimate pair.

SQL Server exposes a many-to-many Merge Join property, which is useful when investigating this behavior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **7.6 Join semantics and financial correctness**

SQL supports several logical join types.

| Join type       | Semantics                                     |
| --------------- | --------------------------------------------- |
| Inner Join      | All matching pairs                            |
| Left Outer Join | Matching pairs plus unmatched left rows       |
| Full Outer Join | Matches plus unmatched rows from both sides   |
| Semi Join       | One left row if any matching right row exists |
| Anti Join       | One left row if no matching right row exists  |
| Cross Join      | Cartesian product                             |

For an equality join, NULL does not match NULL unless the query explicitly requests NULL-safe equality.

### **Banking anti-pattern**

Suppose an account has:

- Five ledger entries.
- Three compliance alerts.

This query:

```
SELECT
    a.account_id,
    SUM(l.amount) AS total_amount
FROM accounts AS a
JOIN ledger_entries AS l
    ON l.account_id = a.account_id
JOIN compliance_alerts AS ca
    ON ca.account_id = a.account_id
GROUP BY a.account_id;
```

produces:

\\[ 5\times3=15 \\]

joined rows.

The ledger sum can be incorrectly multiplied by three.

If alerts are only used to test existence:

```
SELECT
    a.account_id,
    SUM(l.amount) AS total_amount
FROM accounts AS a
JOIN ledger_entries AS l
    ON l.account_id = a.account_id
WHERE EXISTS (
    SELECT 1
    FROM compliance_alerts AS ca
    WHERE ca.account_id = a.account_id
)
GROUP BY a.account_id;
```

This permits semi-join semantics and avoids multiplying ledger entries by the number of alerts.

The correct execution algorithm faithfully implements the requested relational semantics. It cannot repair an incorrectly written financial query.

## **7.7 Join algorithm decision matrix**

| Characteristic                   | Nested Loop                  | Hash Join             | Merge Join                           |
| -------------------------------- | ---------------------------- | --------------------- | ------------------------------------ |
| Small outer input                | Excellent                    | Possible              | Possible                             |
| Selective inner index            | Excellent                    | Usually unnecessary   | Possible                             |
| Large unsorted equality inputs   | Often expensive              | Excellent candidate   | May require sorting                  |
| Existing sorted inputs           | Possible                     | Does not need order   | Excellent candidate                  |
| Arbitrary non-equality predicate | Supported                    | Engine-dependent      | Predicate-dependent                  |
| Low startup latency              | Often excellent              | Build-side blocking   | Good with preordered inputs          |
| Additional memory                | Usually low                  | Potentially high      | Depends on sort and duplicate groups |
| Spill risk                       | Usually lower at join itself | High for large builds | Sort or duplicate handling           |
| Duplicate hot keys               | Repeated work                | Skew and large output | Large equal-key groups               |

### **Engine availability**

| Algorithm               | SQL Server                | PostgreSQL 18        | MySQL 8.4                                                            |
| ----------------------- | ------------------------- | -------------------- | -------------------------------------------------------------------- |
| Nested Loop             | Yes                       | Yes                  | Yes                                                                  |
| Index Nested Loop       | Yes                       | Yes                  | Yes                                                                  |
| Hash Join               | Yes                       | Yes                  | Yes                                                                  |
| General Sort-Merge Join | Yes                       | Yes                  | Not a general-purpose join choice in the conventional MySQL executor |
| Batched index probing   | Optimized loop strategies | Different mechanisms | BKA available                                                        |
| Parallel hash join      | Supported                 | Supported            | Do not assume general intra-query parallel join execution            |

MySQL 8.4's join optimizer includes Nested Loop variations and Hash Join rather than the full set of physical join choices available in SQL Server and PostgreSQL.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com+2



# **8. Sorting, aggregation and intermediate results**

## **8.1 In-memory Sort**

A sort converts an input relation into a required order.

```
SELECT account_id, balance
FROM accounts
ORDER BY balance DESC, account_id;
```

The secondary key makes the ordering deterministic when balances are identical.

Comparison sorting normally requires:

\\[ T\_{\text{sort}}=O(N\log N) \\]

For one million rows:

\\[ N\log_2N \approx 19.93\text{ million} \\]

This is an algorithmic scale estimate, not an exact comparison count.

Memory requirement is approximately:

\\[ M\_{\text{sort}}\approx N(W\_{\text{key}}+W\_{\text{payload}}+H) \\]

### **Sort elimination**

An index can provide the required physical ordering.

```
CREATE INDEX ix_accounts_balance
ON accounts (balance DESC, account_id);
```

Possible plan before indexing:

```
Limit
└── Sort
    └── Table Scan
```

Possible plan after indexing:

```
Limit
└── Ordered Index Scan
```

This may eliminate the full sort and allow early termination.

## **8.2 External Merge Sort**

When the working set exceeds memory, the executor can sort batches and write sorted runs to temporary storage.

### **External Merge Sort**

The classic external-memory model uses:

- \\(N\\) input pages.
- \\(M\\) memory pages.
- Initial sorted run count:

\\[ R=\left\lceil\frac{N}{M}\right\rceil \\]

- Merge fan-in of \\(M-1\\).
- Total passes:

\\[ P=1+\left\lceil\log\_{M-1}R\right\rceil \\]

\- Total page transfers if every pass writes its output:

\\[ C\_{\text{IO}}=2NP \\]

### **Worked example**

For:

\\[ N=1,000,000,\quad M=1000 \\]

Initial runs:

\\[ R=1000 \\]

Merge fan-in:

\\[ F=999 \\]

Two merge passes are required because one pass cannot merge all 1,000 initial runs.

\\[ P=1+2=3 \\]

\\[ C\_{\text{IO}}=6,000,000 \\]

If the final merge feeds a parent operator directly, the final disk write can potentially be avoided.

### **Interactive external sort model**

Input pages

Available memory pages

**1,000**

Initial runs

# **1,000**

Passes

# **3**

Merge fan-in

# **999**

Materialized page transfers

# **6,000,000**

Classic external sorting model. An in-memory sort or pipelined final merge avoids some of these transfers.

## **8.3 Top-N Sort**

When only the largest 100 rows are required:

```
SELECT account_id, balance
FROM accounts
ORDER BY balance DESC
FETCH FIRST 100 ROWS ONLY;
```

The syntax above applies to engines supporting this form; SQL Server commonly uses `TOP (100)` and MySQL uses `LIMIT 100`.

A Top-N algorithm can maintain a bounded heap.

\\[ T\_{\text{TopN}}=O(N\log K) \\]

\\[ M\_{\text{TopN}}=O(K) \\]

For 10 million rows and \\(K=100\\), the executor does not need to retain all 10 million rows.

However, without a suitable ordered access path, it still generally must inspect all input rows to know which 100 are largest.

**Top-N Sort reduces retained memory, not necessarily the input scan.**

## **8.4 Hash Aggregate**

Consider:

```
SELECT
    customer_id,
    SUM(balance) AS total_balance,
    COUNT(*) AS account_count
FROM accounts
GROUP BY customer_id;
```

A hash aggregate stores one state per distinct grouping key.

### **Aggregate state evolution**

| Input           | Group state            |
| --------------- | ---------------------- |
| Customer 1: 500 | 1 → sum 500, count 1   |
| Customer 2: 900 | 2 → sum 900, count 1   |
| Customer 1: 300 | 1 → sum 800, count 2   |
| Customer 2: 100 | 2 → sum 1,000, count 2 |

Final output

Customer 1: sum = 800, count = 2

Customer 2: sum = 1,000, count = 2

For \\(N\\) input rows and \\(G\\) distinct groups:

\\[ T\_{\text{hashagg}}=O(N+G) \\]

\\[ M\_{\text{hashagg}}=O(G) \\]

The major memory variable is often the number of groups, not the input row count alone.

A billion ledger entries grouped by five currencies may need only five ordinary aggregate states. Ten million entries grouped by distinct transaction IDs may require ten million states.

## **8.5 Stream Aggregate**

If rows arrive sorted by grouping key, the executor can aggregate one group at a time.

```
(customer=1, balance=500)
(customer=1, balance=300)
(customer=2, balance=900)
(customer=2, balance=100)
```

Pseudocode:

```
current_group = Nonestate = Nonefor row in sorted_input:    if row.group != current_group:        emit_previous_group()        initialize_new_group()    update_state(row)emit_final_group()
```

For fixed-size aggregate state:

\\[ T=O(N) \\]

\\[ M=O(1) \\]

This excludes memory required by the child operator, variable-width group keys and aggregates that inherently retain many values.

### **SQL aggregate correctness**

| Expression       | NULL behavior                                   |
| ---------------- | ----------------------------------------------- |
| `COUNT(*)`       | Counts every input row                          |
| `COUNT(balance)` | Counts non-NULL balances                        |
| `SUM(balance)`   | Ignores NULL; returns NULL if no non-NULL input |
| `AVG(balance)`   | Sum divided by non-NULL count                   |
| `MIN(balance)`   | Minimum non-NULL value                          |
| `MAX(balance)`   | Maximum non-NULL value                          |

For financial computations, use fixed-point integer or exact decimal representations with explicitly defined rounding, precision and overflow policies.

MiniDB will continue using the 10,000-unit scale introduced in earlier lessons.

## **8.6 Partial aggregation**

Averages cannot generally be merged by averaging worker averages.

Suppose:

| Worker   | Sum   | Count | Average |
| -------- | ----- | ----- | ------- |
| Worker 1 | 1,000 | 100   | 10      |
| Worker 2 | 900   | 10    | 90      |

Incorrect final average:

\\[ \frac{10+90}{2}=50 \\]

Correct result:

\\[ \frac{1000+900}{100+10} =\frac{1900}{110} \approx17.2727 \\]

A parallel aggregate must combine the intermediate state:

\\[ \text{state}=(\text{sum},\text{count}) \\]

rather than combining the finalized average.

## **8.7 Materialization, Spools and Memoization**

Materialization stores rows so subsequent operators can reuse them.

```
Nested Loop
├── Outer input
└── Materialize
    └── Expensive inner query
```

Suppose the outer side has 10,000 rows and evaluating the inner side costs 30 ms.

Without materialization, assuming all executions incur that cost:

\\[ 10000\times30\text{ ms}=300\text{ s} \\]

With materialization:

\\[ 30\text{ ms}+10000C\_{\text{rewind}} \\]

Materialization helps when the retained result is reusable and the cost of reuse is smaller than recomputation.

Three important implementations:

| Mechanism             | Meaning                                        |
| --------------------- | ---------------------------------------------- |
| Eager materialization | Consume the entire child before returning rows |
| Lazy materialization  | Cache rows while they are requested            |
| Memoization           | Cache parameterized results by lookup key      |

A spool or materialization operator is not inherently a problem. It may represent the optimizer preventing far more expensive repeated work.

# **9. Vectorized execution and batch processing**

## **9.1 Why the traditional iterator model can become CPU-intensive**

In row-at-a-time execution, a query may perform millions of calls across operator boundaries.

```
Scan.next()
Filter.next()
Project.next()
Aggregate.next()
```

For \\(N\\) rows and \\(D\\) effective operator stages:

\\[ C\_{\text{dispatch}}\approx NDc \\]

where \\(c\\) is the average dispatch overhead.

If a batch carries \\(B\\) rows:

\\[ C\_{\text{batch dispatch}} \approx D\left\lceil\frac{N}{B}\right\rceil c_b \\]

where \\(c_b\\) is the cost of a batch-level call.

The per-row comparison, arithmetic and data movement costs remain. Batching reduces repeated control overhead and can improve locality.

## **9.2 Row layout versus column vectors**

### **Memory layout during execution**

Row-oriented representation

101

500

1

102

900

2

103

300

1

104

700

2

Column-oriented execution batch

account_id

101

102

103

104

balance

500

900

300

700

customer_id

1

2

1

2

Batch processing can access one column's values without repeatedly stepping through unrelated row fields.

Column-oriented storage and column-oriented execution are different concepts. Data can originate from a rowstore and be transformed into column vectors for execution.

SQL Server supports batch-mode execution over suitable rowstore plans as well as columnstore plans.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **9.3 Selection vectors**

A selection vector contains the positions of qualifying rows rather than copying every qualifying record immediately.

Consider:

```
SELECT account_id, balance
FROM accounts
WHERE balance > 600;
```

### **Selection vector demonstration**

Balance threshold

600

Index 0

**101**

500

Index 1

**102**

1,200

Index 2

**103**

300

Index 3

**104**

900

Index 4

**105**

1,500

Index 5

**106**

100

Index 6

**107**

800

Index 7

**108**

400

Selection vector

[1,3,4,6]

Qualified account IDs

102, 104, 105, 107

Selectivity

**50%**

Without a selection vector:

```
Input batch
→ Copy qualifying records
→ Produce new batch
```

With a selection vector:

```
Input batch
→ Evaluate predicate
→ Return qualifying row positions
→ Defer materialization until needed
```

Selection vectors can reduce copying, particularly in a chain of filters. They are not universally optimal: dense scans, sparse access and different CPU architectures may favor masks, compaction or other representations.

## **9.4 CPU dispatch model**

Assume:

- 10 million records.
- Four operator stages.
- Effective row dispatch overhead: 25 ns.
- Batch-level dispatch overhead: 100 ns.

Row dispatch estimate:

\\[ 10,000,000\times4\times25\text{ ns}=1\text{ s} \\]

With batches of 1,024 rows:

\\[ \left\lceil\frac{10,000,000}{1024}\right\rceil \times4\times100\text{ ns} \approx3.91\text{ ms} \\]

0 ms300 ms600 ms900 ms1.2K msRow calls64-row batch256-row batch1,024-row batch

This calculation isolates dispatch overhead. It does not predict overall query speedup. Storage access, expression evaluation, memory bandwidth, conversion to vectors and result materialization remain necessary.

## **9.5 SIMD and vectorized execution**

SIMD allows compatible operations to process multiple data elements with a single CPU instruction.

For a 256-bit vector containing 32-bit integers:

\\[ \frac{256}{32}=8 \\]

Up to eight values can participate in a suitable vector operation.

For 512-bit vector registers and 64-bit integers:

\\[ \frac{512}{64}=8 \\]

Not every operation can use these lanes effectively. NULL checks, variable-length strings, branching, decimal arithmetic and overflow handling may require additional instructions.

Vectorization and SIMD are related but not identical:

| Technique          | Primary purpose                                      |
| ------------------ | ---------------------------------------------------- |
| Batch processing   | Reduce per-row control overhead                      |
| Column vectors     | Improve locality of column operations                |
| Selection vector   | Track qualifying positions                           |
| SIMD               | Process multiple compatible elements per instruction |
| JIT compilation    | Specialize executable expression code                |
| Parallel execution | Distribute work among CPU workers                    |

A Python implementation with lists can teach batch architecture, but it does not automatically become a native SIMD execution engine.

# **10. Execution memory, parallelism and database engine internals**

## **10.1 Buffer pool memory is not operator working memory**

Lesson 24 focused on caching persistent pages. Lesson 25 introduces memory for processing the rows on those pages.

### **Database memory architecture**

### **Database server memory**

**Storage memory**

Buffer pool / shared buffers

Data pages

Index pages

Dirty pages

**Execution memory**

Operator workspaces

Hash tables

Sort runs

Aggregate states

Plan cache · metadata · session state · locks · connection memory · internal allocations

Operator overflow can spill to temporary storage

**Temporary storage**

SQL Server tempdb

PostgreSQL temporary files

MySQL temporary files / tables

A database can have:

- A 99.9% buffer cache hit ratio.
- Very little persistent-data physical I/O.
- Severe query spills.
- High temporary storage latency.
- Poor throughput.

These symptoms are not contradictory.

## **10.2 Query memory grants and reservations**

A conceptual memory manager estimates how much workspace a query needs, admits the query when appropriate, and tracks resource use while execution is active.

A simplified estimate:

\\[ M\_{\text{query}} \approx \max_t\left(\sum\_{i\in A(t)}M_i(t)\right) \\]

Here \\(A(t)\\) is the set of active memory-consuming operators at time \\(t\\).

This is why blindly summing every operator's maximum memory demand can be inaccurate: some workspaces overlap in time, while other operators execute in separate phases.

### **Underestimation**

Suppose the optimizer estimates:

\\[ 100,000\text{ build rows} \\]

and the actual query processes:

\\[ 5,000,000\text{ build rows} \\]

Cardinality error factor:

\\[ \frac{5,000,000}{100,000}=50 \\]

At 128 bytes per retained build row:

\\[ M\_{\text{estimated}}=12.8\text{ MB} \\]

\\[ M\_{\text{actual}}=640\text{ MB} \\]

Without a corresponding increase in memory availability, hashing may spill.

### **Overestimation**

Suppose 32 GiB of workspace is available and each query reserves 4 GiB.

Ignoring other constraints:

\\[ Q\_{\max}=\left\lfloor\frac{32}{4}\right\rfloor=8 \\]

If each query actually only requires 512 MiB, that same pool could theoretically support:

\\[ \left\lfloor\frac{32}{0.5}\right\rfloor=64 \\]

simultaneous queries from a memory-capacity perspective.

Excessive grants can harm concurrency even when individual query executions are fast.

## **10.3 SQL Server workspace management**

SQL Server uses query execution memory grants for applicable memory-consuming operators, including sorts and hashes.

Useful concepts:

| Property              | Meaning                                         |
| --------------------- | ----------------------------------------------- |
| Required memory       | Minimum estimated execution requirement         |
| Requested memory      | Workspace requested by the query                |
| Granted memory        | Workspace actually granted                      |
| Used memory           | Current workspace use                           |
| Maximum used memory   | Peak workspace use                              |
| `RESOURCE_SEMAPHORE`  | Possible wait while requesting execution memory |
| Memory Grant Feedback | Adjustments informed by previous executions     |

SQL Server 2022 introduced additional memory-grant feedback capabilities involving Query Store persistence and percentile-based grant behavior, subject to applicable feature settings.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Diagnostic query:

```
SELECT
    session_id,
    request_id,
    dop,
    requested_memory_kb,
    granted_memory_kb,
    required_memory_kb,
    used_memory_kb,
    max_used_memory_kb,
    wait_time_ms
FROM sys.dm_exec_query_memory_grants
ORDER BY requested_memory_kb DESC;
```

This DMV reports active memory-grant information, subject to the necessary permissions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



When investigating an incident, correlate grants with actual execution plans, spill warnings, waits and concurrent workloads.

## **10.4 PostgreSQL operator memory**

PostgreSQL uses a different memory-management model.

Important settings include:

```
SHOW work_mem;
SHOW hash_mem_multiplier;
SHOW shared_buffers;
SHOW temp_file_limit;
SHOW max_parallel_workers_per_gather;
```

For PostgreSQL 18, the normal base memory target for applicable operations is `work_mem`. Hash-based operations can use a limit derived from:

\\[ M\_{\text{hash}}= \text{work\\\_mem}\times\text{hash\\\_mem\\\_multiplier} \\]

These limits can apply across multiple operations, sessions and participating processes, so `work_mem` is not a global limit on a query or on the whole server.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



For example, a hypothetical workload with:

- 40 concurrent sessions.
- Three simultaneously active sort operations per session.
- 64 MiB per sort.

could demand:

\\[ 40\times3\times64=7680\text{ MiB}=7.5\text{ GiB} \\]

This is before other memory allocations and any additional parallel-worker or hash-memory effects.

Use session-local settings during controlled experiments:

```
BEGIN;

SET LOCAL work_mem = '4MB';

EXPLAIN (ANALYZE, BUFFERS, VERBOSE)
SELECT
    customer_id,
    SUM(balance)
FROM accounts
GROUP BY customer_id;

ROLLBACK;
```

## **10.5 MySQL InnoDB operator memory**

InnoDB's buffer pool handles storage page caching, while the MySQL server executor allocates additional memory for processing queries.

Relevant settings:

```
SHOW VARIABLES
WHERE Variable_name IN (
    'innodb_buffer_pool_size',
    'join_buffer_size',
    'sort_buffer_size',
    'tmp_table_size',
    'temptable_max_ram'
);
```

| Setting                   | Relevant function                             |
| ------------------------- | --------------------------------------------- |
| `innodb_buffer_pool_size` | Data and index caching                        |
| `join_buffer_size`        | Applicable join buffers, including hash joins |
| `sort_buffer_size`        | Filesort workspace                            |
| `tmp_table_size`          | Applicable internal temporary table limits    |
| `temptable_max_ram`       | TempTable engine aggregate RAM threshold      |

MySQL can spill hash joins to files when their available workspace is insufficient. Filesort can also operate entirely in memory or require temporary disk files, depending on the data and workspace.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com+1



Increasing a connection-level or operation-level buffer globally can multiply memory demand under concurrency. Measure the workload before changing server-wide values.

## **10.6 Parallel query execution**

Parallel execution divides a query into work that multiple workers can perform.

### **Parallel aggregation pipeline**

### **Exchange strategies**

| Exchange               | Purpose                                                   |
| ---------------------- | --------------------------------------------------------- |
| Distribute             | Assign incoming rows to workers                           |
| Gather                 | Combine worker outputs                                    |
| Repartition            | Redistribute rows according to keys or another rule       |
| Ordered gather / merge | Combine ordered worker streams                            |
| Broadcast              | Replicate an input to multiple consumers, where supported |

For a repartitioned equality join:

\\[ p(k)=h(k)\bmod W \\]

where \\(W\\) is the number of destination workers.

Equivalent keys must reach compatible partitions so the join does not lose matches.

### **Parallelism mathematics: Amdahl's law**

If a fraction \\(f\\) of execution is parallelizable:

\\[ S(W)=\frac{1}{(1-f)+f/W} \\]

### **Parallel speedup calculator**

Parallelizable work**90%**

Workers**8**

Theoretical speedup

# **4.71×**

Worker efficiency

# **58.8%**

Amdahl speedup

Ideal linear speedup

Excludes worker startup, exchanges, synchronization, memory contention and I/O limits.

For 90% parallelizable work with eight workers:

\\[ S(8)=\frac{1}{0.1+0.9/8}=4.71 \\]

Not eight times faster.

An extended practical model is:

\\[ T(W)= T\_{\text{serial}}+ \frac{T\_{\text{parallel}}}{W}+ T\_{\text{exchange}}+ T\_{\text{sync}}+ T\_{\text{skew}} \\]

CPU cores are only one part of query performance.

## **10.7 Worker skew**

Suppose an eight-worker query processes 10 million records:

01.5M3M4.5M6MW1W2W3W4W5W6W7W8

Average load:

\\[ \bar N=1,250,000 \\]

Maximum load:

\\[ N\_{\max}=5,000,000 \\]

Skew factor:

\\[ F\_{\text{skew}}=\frac{N\_{\max}}{\bar N}=4 \\]

If all workers process rows at approximately the same rate, the parallel phase is limited by Worker 5.

The effective speedup of that phase, ignoring overhead, is approximately:

\\[ S\_{\text{effective}} = \frac{10,000,000}{5,000,000} =2 \\]

Eight workers deliver only about twice the row-processing capacity for this distribution.

PostgreSQL exposes worker-specific information through verbose analyzed plans, which supports investigation of worker imbalance.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



## **10.8 Internal execution architecture: SQL Server**

```
T-SQL statement
       │
       ▼
Parser / Algebrizer
       │
       ▼
Query Optimizer
       │
       ▼
Physical execution plan
       │
       ▼
Query execution runtime
 ├── Row-mode operators
 ├── Batch-mode operators
 ├── Hash / Sort workspaces
 ├── Parallel worker tasks
 └── Runtime instrumentation
       │
       ▼
Access methods and storage engine
       │
       ▼
Buffer manager
       │
       ▼
Database data files / tempdb
```

The SQL Server graphical plan convention places the root toward the left and leaf access operators toward the right. Data is returned toward the root, while demand is initiated by parent operators. Microsoft documents this pull-based behavior for the execution tree.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Important actual plan properties:

- Actual rows and estimated rows.
- Actual rows read, where available.
- Actual executions.
- Rebinds and rewinds.
- Execution mode.
- Memory grant information.
- Spill warnings.
- Thread-level runtime counters.
- Seek predicates and residual predicates.
- Ordered properties.
- Hash build and probe keys.

## **10.9 Internal execution architecture: PostgreSQL**

```
SQL
 │
 ▼
Parser → Analyzer → Rewriter
 │
 ▼
Planner / Optimizer
 │
 ▼
PlannedStmt
 │
 ▼
Executor
 ├── EState
 ├── PlanState tree
 ├── ExprState
 ├── TupleTableSlot
 ├── Scan / Join / Aggregate nodes
 ├── Memory contexts
 └── Runtime instrumentation
 │
 ▼
Table and index access methods
 │
 ▼
Shared buffers / OS cache
 │
 ▼
Persistent files
```

PostgreSQL's conventional executor uses a demand-driven plan tree. Nodes request tuples from child nodes and return the next available result to their parents.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



Useful source-code areas for deeper investigation in the PostgreSQL 18 source tree:

| Source file                            | Area to study                    |
| -------------------------------------- | -------------------------------- |
| `src/backend/executor/execMain.c`      | Executor entry points            |
| `src/backend/executor/execProcnode.c`  | Node initialization and dispatch |
| `src/backend/executor/nodeSeqscan.c`   | Sequential scanning              |
| `src/backend/executor/nodeIndexscan.c` | Index scanning                   |
| `src/backend/executor/nodeNestloop.c`  | Nested-loop execution            |
| `src/backend/executor/nodeHashjoin.c`  | Hash Join                        |
| `src/backend/executor/nodeHash.c`      | Hash table construction          |
| `src/backend/executor/nodeMergejoin.c` | Merge Join                       |
| `src/backend/executor/nodeAgg.c`       | Aggregation                      |
| `src/backend/executor/nodeSort.c`      | Sort                             |
| `src/backend/utils/sort/tuplesort.c`   | Sorting subsystem                |

The standard PostgreSQL executor should not be confused with a general native column-vector execution engine. Extensions, specialized paths and JIT expression compilation are separate considerations.

## **10.10 Internal execution architecture: MySQL 8.4 InnoDB**

```
SQL client
    │
    ▼
MySQL Server
 ├── SQL parser
 ├── Resolver
 ├── Optimizer
 ├── Physical access paths
 └── Iterator executor
       ├── Table Scan iterator
       ├── Index access iterator
       ├── Filter iterator
       ├── Nested Loop iterator
       ├── Hash Join iterator
       ├── Sort / Aggregate iterator
       └── Materialization
    │
    ▼
Storage engine handler interface
    │
    ▼
InnoDB
 ├── Clustered and secondary indexes
 ├── Buffer pool
 ├── MVCC and undo
 └── Tablespace management
```

The architectural distinction is essential:

**InnoDB is the storage engine, while significant SQL planning and physical query execution logic reside in the MySQL server layer.**

The conventional MySQL executor does not offer the same general-purpose parallel query and batch-mode framework as SQL Server. Specialized offerings or particular storage-engine operations should not be confused with generic intra-query parallel execution.

MySQL 8.4 provides iterator-based execution profiling through `EXPLAIN ANALYZE`, including first-row timing, execution timing, returned rows and loop information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **10.11 Cross-engine physical operator mapping**

| Operation            | SQL Server                        | PostgreSQL                         | MySQL 8.4                                  |
| -------------------- | --------------------------------- | ---------------------------------- | ------------------------------------------ |
| Table access         | Table Scan / Clustered Index Scan | Seq Scan                           | Table scan                                 |
| Index lookup         | Index Seek                        | Index Scan                         | Index lookup / range scan                  |
| Predicate evaluation | Filter / residual predicate       | Filter                             | Filter                                     |
| Expressions          | Compute Scalar                    | Projection within applicable nodes | Expression evaluation                      |
| Nested Loop          | Nested Loops                      | Nested Loop                        | Nested loop join                           |
| Hash Join            | Hash Match                        | Hash Join                          | Hash join                                  |
| Merge Join           | Merge Join                        | Merge Join                         | No general equivalent                      |
| Sorting              | Sort / Top N Sort                 | Sort / Incremental Sort            | Sort / filesort                            |
| Hash aggregation     | Hash Match (Aggregate)            | HashAggregate                      | Temporary table or other grouping strategy |
| Ordered aggregation  | Stream Aggregate                  | GroupAggregate                     | Group aggregate where applicable           |
| Intermediate caching | Table Spool / Index Spool         | Materialize / Memoize              | Materialize                                |
| Limit                | Top                               | Limit                              | Limit                                      |
| Parallel collection  | Gather Streams                    | Gather / Gather Merge              | No general equivalent                      |
| Execution profiling  | Actual Showplan                   | EXPLAIN ANALYZE                    | EXPLAIN ANALYZE                            |

The mapping is conceptual. Operator names, physical properties and runtime metrics are not interchangeable across engines.

# **11. Engineering project — MiniDB v0.5**

We will extend the persistent database developed in Lessons 21–24 into a physical query execution engine.

## **11.1 Version evolution**

v0.1

**SQL processing**

Previous lesson

Parser, binder, logical plan, basic physical execution

v0.2

**Persistent storage**

Previous lesson

Heap files, slotted pages, record IDs

v0.3

**Indexing**

Previous lesson

Persistent B+ tree and range access

v0.4

**Buffer manager**

Previous lesson

Page caching, pinning, replacement, flushing

v0.5

**Query execution engine**

Current lesson

Joins, aggregation, sorting, spilling, profiling and batches

### **Target architecture**

We will preserve the previous `HeapTable`, `RecordId`, `BPlusTree`, `IndexedAccountTable` and `BufferPool` interfaces. As in v0.4, buffered index access does not automatically make heap access buffered.

### **Project organization**

```
minidb/
├── parser.py                     # Lesson 21
├── binder.py
├── logical_plan.py
├── row_codec.py                  # Lesson 22
├── heap.py
├── page.py
├── bplus_tree.py                 # Lesson 23
├── index_store.py
├── buffer_pool.py                # Lesson 24
├── buffered_index_store.py
│
├── execution.py                  # NEW
├── execution_spill.py            # NEW
├── execution_batch.py            # NEW
├── execution_parallel.py         # NEW
└── lab25.py                      # NEW
```

The new physical operators can be composed manually. Integrating all join and grouping syntax into the earlier SQL parser and optimizer is a separate enhancement.

## **11.2 Core execution context and instrumentation**

Create `execution.py`.

```
from __future__ import annotationsfrom collections import defaultdictfrom contextlib import closingfrom dataclasses import dataclassfrom itertools import groupby, islicefrom time import perf_counter_nsfrom typing import Anyimport jsonRow = dict[str, Any]@dataclassclass OperatorStats:    executions: int = 0    next_calls: int = 0    rows_out: int = 0    inclusive_ns: int = 0class ExecutionContext:    def __init__(        self,        memory_limit_bytes: int = 64 * 1024 * 1024    ):        if memory_limit_bytes <= 0:            raise ValueError("Invalid memory limit")        self.memory_limit = memory_limit_bytes        self.memory_used = 0        self.peak_memory = 0        self.spill_bytes_written = 0
```

### **Why this design?**

The `run()` method implements instrumentation independently of the physical operator algorithm.

Each operator supplies its `_rows()` implementation.

```
Operator.run()
    │
    ├── Count execution
    ├── Count next() invocation
    ├── Measure inclusive runtime
    ├── Call physical implementation
    ├── Count emitted row
    └── Yield output to parent
```

The execution context owns:

- Workspace limits.
- Approximate workspace reservations.
- Peak tracked usage.
- Runtime statistics.
- Query-local materialization state.
- Spill write counters.

Timing is inclusive and overlapping between parents and children. The values must not simply be added together to calculate query elapsed time.

## **11.3 Source, Filter, Projection and Limit**

Append to `execution.py`:

```
class Source(Operator):    def __init__(self, factory, name="TableScan"):        super().__init__(name)        self.factory = factory    def _rows(self, ctx):        yield from self.factory()class Filter(Operator):    def __init__(self, child, predicate):        super().__init__("Filter")        self.child = child        self.predicate = predicate    def _rows(self, ctx):        with closing(self.child.run(ctx)) as rows:            for row in rows:                if self.predicate(row) is True:                    yield rowclass Project(Operator):    def __init__(self, child, columns):        super().__init__("Project")        self.child = child        self.columns = tuple(columns)    def _rows(self, ctx):        with closing(self.child.run(ctx)) as rows:            for row in rows:                yield {                    column: row[column]
```

Notice the use of `islice()`.

A poorly implemented Limit might pull one extra row before deciding to stop. This implementation requests only the required number of child rows.

### **SQL equality and NULL handling**

```
def sql_eq(left, right):    if left is None or right is None:        return None    return left == rightdef sql_and(left, right):    if left is False or right is False:        return False    if left is None or right is None:        return None    return Truedef sql_or(left, right):    if left is True or right is True:        return True    if left is None or right is None:        return None    return Falsedef sql_not(value):    if value is None:        return None    return not value
```

These functions assume SQL boolean values are represented as `True`, `False` or `None`. They are not a full SQL expression evaluator.

## **11.4 Connect the executor to MiniDB v0.4**

Use the account record representation established in Lesson 22.

```
from dataclasses import asdictdef account_row(account):    return {        f"a.{key}": value        for key, value in asdict(account).items()    }def heap_account_scan(heap):    for record_id, account in heap.scan():        yield account_row(account)def account_index_range(    indexed_table,    lower,    upper):    for account in indexed_table.range_scan(        lower,        upper    ):        yield account_row(account)def account_index_seek(    indexed_table,    account_id):    account = indexed_table.find(account_id)    if account is not None:        yield account_row(account)
```

Full table scan:

```
plan = Source(    lambda: heap_account_scan(heap),    name="AccountHeapScan")
```

B+ tree point lookup:

```
plan = Source(    lambda: account_index_seek(        indexed_accounts,        101    ),    name="AccountIndexSeek")
```

B+ tree range lookup:

```
plan = Source(    lambda: account_index_range(        indexed_accounts,        100,        200    ),    name="AccountIndexRangeScan")
```

Compose a plan:

```
plan = Limit(    Project(        Filter(            Source(                lambda: heap_account_scan(heap)            ),            lambda r: r["a.balance_units"] > 0        ),        ["a.account_id", "a.balance_units"]    ),    20)ctx = ExecutionContext()with closing(execute(plan, ctx)) as rows:    for row in rows:        print(row)
```

The execution engine now consumes the persistent heap and indexed access paths established in previous lessons.

## **11.5 Nested Loop Join implementation**

Append:

```
def combine(left: Row, right: Row) -> Row:    if left.keys() & right.keys():        raise ValueError(            "Join inputs require qualified column names"        )    return {**left, **right}class NestedLoopJoin(Operator):    def __init__(        self,        left,        right,        predicate    ):        super().__init__("NestedLoopJoin")        self.left = left        self.right = right        self.predicate = predicate    def _rows(self, ctx):        with closing(self.left.run(ctx)) as outer:            for left_row in outer:                with closing(                    self.right.run(ctx)                ) as inner:                    for right_row in inner:                        if self.predicate(
```

### **Parameterized Index Nested Loop Join**

```
class IndexNestedLoopJoin(Operator):    def __init__(        self,        outer,        lookup,        outer_key    ):        super().__init__("IndexNestedLoopJoin")        self.outer = outer        self.lookup = lookup        self.outer_key = outer_key    def _rows(self, ctx):        with closing(self.outer.run(ctx)) as rows:            for outer_row in rows:                key = outer_row[self.outer_key]                if key is None:                    continue                # lookup() must return a generator                # containing rows with equal keys.                with closing(self.lookup(key)) as matches:                    for inner_row in matches:                        yield combine(                            outer_row,                            inner_row                        )
```

Point lookups through MiniDB's unique account B+ tree can now serve as the inner access path.

## **11.6 Hash Join implementation**

The right input is chosen as the build side in this implementation.

```
def hash_join_rows(    left_rows,    right_rows,    left_key,    right_key,    ctx):    table = defaultdict(list)    reserved = 0    try:        for row in right_rows:            key = row[right_key]            if key is None:                continue            size = row_size(row) + 32            ctx.require(size)            reserved += size            table[key].append(row)        for row in left_rows:            key = row[left_key]            if key is None:                continue            for match in table.get(key, ()):                yield combine(row, match)    finally:
```

Important behavior:

- Duplicate keys retain all matching rows.
- NULL equality keys do not match.
- The build state is charged to tracked workspace.
- Reserved workspace is released on completion or cancellation.
- Memory exhaustion explicitly raises an error rather than dropping rows.

We will add a disk-partitioned alternative shortly.

## **11.7 Merge Join implementation**

Our Merge Join requires inputs ordered ascending by compatible, non-NULL join keys. NULL keys are ignored for this inner equality join.

It retains one matching group from the right side and streams the matching left-side group.

```
class MergeJoin(Operator):    def __init__(        self,        left,        right,        left_key,        right_key    ):        super().__init__("MergeJoin")        self.left = left        self.right = right        self.left_key = left_key        self.right_key = right_key    def _rows(self, ctx):        with (            closing(self.left.run(ctx)) as left,            closing(self.right.run(ctx)) as right        ):            left_groups = groupby(                (                    row for row in left                    if row[self.left_key] is not None                ),                key=lambda row: row[self.left_key]            )            right_groups = groupby(                (                    row for row in right                    if row[self.right_key] is not None                ),                key=lambda row: row[self.right_key]            )
```

This implementation supports many-to-many inner joins, but assumes the optimizer or plan constructor correctly establishes input ordering. It does not validate ordering at runtime.

## **11.8 Hash Aggregate and Stream Aggregate**

We will represent aggregate state as:

```
[row count, non-NULL value count, exact integer sum]
```

Append:

```
def new_state():    return [0, 0, 0]def update_state(state, value):    state[0] += 1    if value is not None:        if type(value) is not int:            raise TypeError(                "Expected fixed-point integer"            )        state[1] += 1        state[2] += valuedef aggregate_result(key, state):    rows, non_null, total = state    return {        "group_key": key,        "count_rows": rows,        "count_values": non_null,        "sum_units": total if non_null else None    }class HashAggregate(Operator):    def __init__(        self,        child,
```

The grouping logic correctly groups NULL keys together. SQL's behavior for NULL grouping differs from ordinary NULL equality in joins.

Python integers are arbitrary precision. A production financial database must additionally enforce its declared numeric precision and overflow behavior.

## **11.9 Query-local materialization**

Append:

```
class Materialize(Operator):    def __init__(self, child):        super().__init__("Materialize")        self.child = child    def _rows(self, ctx):        identity = id(self)        if identity not in ctx.cache:            retained = []            reserved = 0            try:                with closing(                    self.child.run(ctx)                ) as rows:                    for row in rows:                        size = row_size(row)                        ctx.require(size)                        reserved += size                        retained.append(row.copy())            except BaseException:                ctx.release(reserved)                raise            ctx.cache[identity] = retained            ctx.cache_bytes += reserved
```

Unlike a basic eager `list(child)`, this materialization is reused when the same operator instance executes repeatedly within one execution context.

It is intentionally query-local and is unsuitable for a correlated inner input whose results change with the outer parameter.

## **11.10 External sort and disk-spilling subsystem**

Create `execution_spill.py`.

### **Temporary run exchange format**

For this teaching engine, temporary rows are serialized as JSON Lines.

Supported values should be limited to the MiniDB scalar types used in our examples, including integers, strings, booleans and NULL.

```
from contextlib import closing, ExitStackfrom pathlib import Pathfrom tempfile import TemporaryDirectoryfrom itertools import countimport heapqimport jsonfrom execution import (    Operator,    row_size,    hash_join_rows)def encode_row(row):    return json.dumps(        row,        ensure_ascii=False,        separators=(",", ":"),        allow_nan=False    ) + "\n"def read_rows(path):    with open(path, encoding="utf-8") as file:        for line in file:            yield json.loads(line)def write_rows(path, rows, ctx):    with open(        path,        "w",
```

### **External Merge Sort operator**

```
class ExternalSort(Operator):    def __init__(        self,        child,        key,        fan_in=16    ):        super().__init__("ExternalSort")        if fan_in < 2:            raise ValueError("fan_in must be at least 2")        self.child = child        self.key = key        self.fan_in = fan_in    def _rows(self, ctx):        with TemporaryDirectory(            prefix="minidb-sort-"        ) as directory:            root = Path(directory)            sequence = count()            runs = []            chunk = []            reserved = 0            def next_path():                return root / f"run-{next(sequence)}.jsonl"            def flush_chunk():                nonlocal reserved
```

This implementation has two important paths:

```
Enough workspace:
    Child rows → in-memory sort → output

Insufficient workspace:
    Child rows
      → sorted runs
      → intermediate merges
      → final streaming merge
      → output
```

The temporary directory is cleaned up when execution finishes or the generator is closed.

The accounting covers retained row estimates. Python's sort workspace, serializer allocations, operating-system file buffers and merge heap memory are not included in the tracked limit, so it is not a strict process-memory cap.

## **11.11 Disk-partitioned Hash Join**

Append to `execution_spill.py`:

```
class PartitionedHashJoin(Operator):    def __init__(        self,        left,        right,        left_key,        right_key,        partitions=16    ):        super().__init__("PartitionedHashJoin")        if not 2 <= partitions <= 64:            raise ValueError(                "Use between 2 and 64 partitions"            )        self.left = left        self.right = right        self.left_key = left_key        self.right_key = right_key        self.partitions = partitions    def _partition(        self,        operator,        key_column,        paths,        ctx    ):        with ExitStack() as stack:            files = [                stack.enter_context(                    open(
```

This is a simplified two-pass Grace Hash Join. It deliberately partitions both relations on startup rather than dynamically converting an in-memory join into a spilling join.

If one partition still exceeds the workspace budget, it fails explicitly. Recursive repartitioning and specialized skew handling will be future improvements.

A caller consuming streaming results must treat the entire query as successful only after the operator completes without error.

## **11.12 Batch execution and selection vectors**

Create `execution_batch.py`.

```
from dataclasses import dataclassfrom itertools import islicefrom contextlib import closingfrom execution import execute@dataclassclass Batch:    columns: dict[str, list]    selection: list[int]    @property    def size(self):        return len(self.selection)    def to_rows(self):        for i in self.selection:            yield {                name: values[i]                for name, values                in self.columns.items()            }def batches(    rows,    columns,    batch_size=1024):    if batch_size <= 0:        raise ValueError("Invalid batch size")
```

### **Usage example**

```
from execution import Source, ExecutionContextfrom execution_batch import (    batches,    batch_filter,    batch_sum_state)source = Source(    lambda: iter([        {"account_id": 101, "balance_units": 50000},        {"account_id": 102, "balance_units": 90000},        {"account_id": 103, "balance_units": None}    ]))ctx = ExecutionContext()total = 0non_null = 0with closing(execute(source, ctx)) as rows:    for batch in batches(        rows,        ["account_id", "balance_units"],        batch_size=2    ):        selected = batch_filter(            batch,            "balance_units",            lambda v: (                None                if v is None                else v > 60000            )
```

Expected result:

```
90000
```

At the established scale of 10,000 units per currency unit, this represents 9.0000 currency units.

The batch implementation demonstrates vector layout and selection-vector processing. Its Python lists remain boxed object containers; it is not native SIMD and does not guarantee improved speed.

## **11.13 Parallel partial aggregation**

Create `execution_parallel.py`.

For a practical introduction to independent CPU workers, use processes over disjoint input partitions.

```
from collections import defaultdictfrom concurrent.futures import ProcessPoolExecutordef partial_sum(rows):    groups = defaultdict(        lambda: [0, 0]    )    for customer_id, amount_units in rows:        state = groups[customer_id]        if amount_units is not None:            state[0] += amount_units            state[1] += 1    return dict(groups)def parallel_group_sum(    partitions,    workers=4):    final = defaultdict(        lambda: [0, 0]    )    with ProcessPoolExecutor(        max_workers=workers    ) as executor:        for partial in executor.map(            partial_sum,
```

Example:

```
if __name__ == "__main__":    partitions = [        [(1, 50000), (2, 40000)],        [(1, 20000), (2, 10000)],        [(3, 80000), (1, None)]    ]    print(        parallel_group_sum(            partitions,            workers=3        )    )
```

Expected result:

```
{    1: 70000,    2: 50000,    3: 80000}
```

This is a separate parallel aggregation demonstration over disjoint input partitions. It does not share MiniDB's live buffer pool across processes and is not yet a general parallel physical-plan scheduler.

## **11.14 Execution profiling**

Add the following helper to `execution.py`:

```
def print_profile(ctx):    for name, stats in ctx.stats.items():        print(            f"{name:36} "            f"executions={stats.executions:6} "            f"rows={stats.rows_out:8} "            f"calls={stats.next_calls:8} "            f"ms={stats.inclusive_ns / 1e6:10.3f}"        )    print(        "Peak tracked workspace:",        ctx.peak_memory,        "bytes"    )    print(        "Spill bytes written:",        ctx.spill_bytes_written    )    print(        "Remaining reservations:",        ctx.memory_used    )
```

Now a physical plan can be inspected after execution.

```
ctx = ExecutionContext()result = list(    execute(plan, ctx))print_profile(ctx)
```

Conceptual output:

```
Limit                 executions=1 rows=10
Project               executions=1 rows=10
Filter                executions=1 rows=10
AccountHeapScan       executions=1 rows=37

Peak tracked workspace: 0 bytes
Spill bytes written: 0
Remaining reservations: 0
```

The scan might return 37 records while the filter returns only 10. Because the Limit terminates the pipeline, the executor does not need to scan the remaining table.

The exact number of scanned rows depends on data distribution.

## **11.15 MiniDB v0.5 implementation scope**

| Capability                         | Implementation                    |
| ---------------------------------- | --------------------------------- |
| Persistent heap access             | Reuses v0.2                       |
| B+ tree point and range access     | Reuses v0.3                       |
| Buffered index access              | Reuses v0.4                       |
| Volcano-style execution            | Implemented                       |
| Streaming scan, filter, projection | Implemented                       |
| Limit and cancellation propagation | Implemented                       |
| Nested Loop Join                   | Implemented                       |
| Index Nested Loop Join             | Implemented                       |
| Hash Join                          | Implemented                       |
| Merge Join with duplicates         | Implemented                       |
| Hash Aggregate                     | Implemented                       |
| Stream Aggregate                   | Implemented                       |
| Query-local materialization        | Implemented                       |
| External Merge Sort                | Implemented                       |
| Disk-partitioned Hash Join         | Implemented with fixed partitions |
| Selection vectors                  | Implemented                       |
| Batch processing                   | Demonstration implementation      |
| Runtime instrumentation            | Implemented                       |
| Parallel partial aggregation       | Separate demonstration            |
| Full SQL join planning             | Future enhancement                |
| General parallel scheduler         | Future enhancement                |
| Transactional visibility and MVCC  | Future lesson                     |
| WAL and crash recovery             | Future lesson                     |

The new engine is deliberately educational. A real database needs deeper integration between execution, transactions, memory accounting, schema typing, page lifetimes and query cancellation.

The Python modules above are provided as an integrated reference implementation. They have not been executed or benchmarked in this session, so their behavior should be verified using the laboratories below before treating them as a functioning local release.

# **12. Enterprise banking laboratories and execution plan correlation**

## **12.1 Laboratory 01 — Verify all three join algorithms**

Create `lab25.py`.

```
from collections import Counterfrom contextlib import closingfrom execution import (    Source,    NestedLoopJoin,    HashJoin,    MergeJoin,    HashAggregate,    ExecutionContext,    execute,    print_profile,    sql_eq)from execution_spill import (    ExternalSort,    PartitionedHashJoin)accounts = [    {"a.account_id": 101, "a.customer_id": 1},    {"a.account_id": 102, "a.customer_id": 1},    {"a.account_id": 103, "a.customer_id": 2},    {"a.account_id": 104, "a.customer_id": 3}]transactions = [    {"t.account_id": 101, "t.amount_units": 50000},    {"t.account_id": 101, "t.amount_units": -20000},    {"t.account_id": 102, "t.amount_units": 90000},    {"t.account_id": 999, "t.amount_units": 40000},    {"t.account_id": None, "t.amount_units": 5000}]
```

The non-NULL keys in the supplied Merge Join inputs are already ordered.

### **Expected output**

| Account ID | Customer ID | Transaction amount units |
| ---------- | ----------- | ------------------------ |
| 101        | 1           | 50,000                   |
| 101        | 1           | -20,000                  |
| 102        | 1           | 90,000                   |

All four physical plans must return the same multiset of records. Output ordering can differ.

### **Expected resource behavior**

| Algorithm             | Expected join rows | Inner/build processing                |
| --------------------- | ------------------ | ------------------------------------- |
| Nested Loop           | 3                  | Right input executes four times       |
| Hash Join             | 3                  | Right input builds once               |
| Merge Join            | 3                  | Ordered input streams                 |
| Partitioned Hash Join | 3                  | Writes and reads temporary partitions |

This is implementation correctness validation, not a knowledge assessment.

## **12.2 Laboratory 02 — Customer balance aggregation**

```
plan = HashAggregate(    HashJoin(        left(),        right(),        "a.account_id",        "t.account_id"    ),    "a.customer_id",    "t.amount_units")ctx = ExecutionContext()rows = list(    execute(plan, ctx))print(rows)print_profile(ctx)
```

Expected result:

```
[    {        "group_key": 1,        "count_rows": 3,        "count_values": 3,        "sum_units": 120000    }]
```

Financial interpretation:

\\[ 5.0000-2.0000+9.0000=12.0000 \\]

The unmatched transaction with account ID 999 does not contribute to the inner join result.

In a production reconciliation process, that unmatched record would usually require separate exception detection rather than being silently ignored by the overall financial workflow.

## **12.3 Laboratory 03 — Force external sorting**

```
source = Source(    lambda: (        {"account_id": i}        for i in range(2000, 0, -1)    ))plan = ExternalSort(    source,    key=lambda row: row["account_id"],    fan_in=8)ctx = ExecutionContext(    memory_limit_bytes=4096)rows = list(    execute(plan, ctx))assert [    r["account_id"]    for r in rows] == list(range(1, 2001))assert ctx.spill_bytes_written > 0assert ctx.memory_used == 0print_profile(ctx)
```

Run the same plan with:

```
memory_limits = [    4 * 1024,    16 * 1024,    64 * 1024,    1024 * 1024]
```

Expected general relationship:

0%30%60%90%120%4 KiB16 KiB64 KiB1 MiB

The chart illustrates the expected direction, not measured MiniDB runtime results.

Record:

- Wall-clock execution time.
- Peak tracked memory.
- Number of output rows.
- Spill bytes written.
- Correctness of sorted output.
- Cleanup of temporary files.
- Remaining workspace reservations.

The input rows and their result order must remain identical across memory configurations.

## **12.4 Laboratory 04 — Pipeline breaker and early termination**

Construct two different plans:

```
from execution import Limitplan_a = Limit(    Source(        lambda: (            {"id": i}            for i in range(100000)        )    ),    10)plan_b = Limit(    ExternalSort(        Source(            lambda: (                {"id": i}                for i in range(99999, -1, -1)            )        ),        key=lambda row: row["id"]    ),    10)
```

Run each with a separate execution context:

```
for plan in [plan_a, plan_b]:    ctx = ExecutionContext(        memory_limit_bytes=1024 * 1024    )    rows = list(        execute(plan, ctx)    )    assert rows == [        {"id": i}        for i in range(10)    ]    print_profile(ctx)
```

Expected execution behavior:

| Metric                    | Plan A | Plan B  |
| ------------------------- | ------ | ------- |
| Rows consumed from source | 10     | 100,000 |
| Final output rows         | 10     | 10      |
| Full sort                 | No     | Yes     |
| Early scan termination    | Yes    | No      |

Despite producing the same result, the two physical plans perform radically different amounts of work.

## **12.5 Laboratory 05 — Cross-database banking dataset**

Create this synthetic dataset in an isolated laboratory database, not a production database.

The following table definitions use types supported by the three target engines.

```
CREATE TABLE l25_customers (
    customer_id BIGINT PRIMARY KEY,
    customer_name VARCHAR(100) NOT NULL
);

CREATE TABLE l25_accounts (
    account_id BIGINT PRIMARY KEY,
    customer_id BIGINT NOT NULL,
    balance DECIMAL(19,4) NOT NULL,
    status CHAR(1) NOT NULL
);

CREATE TABLE l25_transactions (
    transaction_id BIGINT PRIMARY KEY,
    account_id BIGINT NOT NULL,
    amount DECIMAL(19,4) NOT NULL
);

CREATE INDEX ix_l25_accounts_customer
ON l25_accounts(customer_id);

CREATE INDEX ix_l25_transactions_account
ON l25_transactions(account_id);
```

### **Generate a common numbers table**

```
CREATE TABLE l25_digits (
    d INTEGER PRIMARY KEY
);

INSERT INTO l25_digits (d)
VALUES
    (0), (1), (2), (3), (4),
    (5), (6), (7), (8), (9);

CREATE TABLE l25_numbers (
    n BIGINT PRIMARY KEY
);

INSERT INTO l25_numbers (n)
SELECT
    1
    + a.d
    + b.d * 10
    + c.d * 100
    + e.d * 1000
    + f.d * 10000
FROM l25_digits AS a
CROSS JOIN l25_digits AS b
CROSS JOIN l25_digits AS c
CROSS JOIN l25_digits AS e
CROSS JOIN l25_digits AS f;
```

### **Populate customers and accounts**

```
INSERT INTO l25_customers (
    customer_id,
    customer_name
)
SELECT
    n,
    CONCAT('Customer ', n)
FROM l25_numbers
WHERE n <= 10000;
```

```
INSERT INTO l25_accounts (
    account_id,
    customer_id,
    balance,
    status
)
SELECT
    n,
    1 + (n - 1) % 10000,
    CAST(
        (n % 100000) / 10.0
        AS DECIMAL(19,4)
    ),
    CASE
        WHEN n % 10 = 0 THEN 'I'
        ELSE 'A'
    END
FROM l25_numbers;
```

### **Populate transactions**

```
INSERT INTO l25_transactions (
    transaction_id,
    account_id,
    amount
)
SELECT
    (n.n - 1) * 10 + d.d + 1,
    n.n,
    CAST(
        CASE
            WHEN d.d % 2 = 0
                THEN 25.50
            ELSE -10.25
        END
        AS DECIMAL(19,4)
    )
FROM l25_numbers AS n
CROSS JOIN l25_digits AS d;
```

Customers

# **10K**

Accounts

# **100K**

Transactions

# **1M**

The data deliberately has a predictable shape: ten accounts per customer and ten transactions per account. This makes correctness checks and cardinality comparisons easier.

Refresh relevant optimizer statistics after populating the tables.

**SQL Server**

```
UPDATE STATISTICS l25_accounts;
UPDATE STATISTICS l25_transactions;
```

**PostgreSQL**

```
ANALYZE l25_accounts;
ANALYZE l25_transactions;
```

**MySQL**

```
ANALYZE TABLE l25_accounts, l25_transactions;
```

## **12.6 Laboratory 06 — SQL Server execution plan correlation**

Enable actual execution profiling:

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;
```

Execute a selective query:

```
SELECT
    a.account_id,
    SUM(t.amount) AS total_amount
FROM l25_accounts AS a
JOIN l25_transactions AS t
    ON t.account_id = a.account_id
WHERE a.account_id BETWEEN 100 AND 110
GROUP BY a.account_id;
```

A possible physical plan:

```
Stream Aggregate
└── Nested Loops
    ├── Index Seek: l25_accounts
    └── Index Seek: l25_transactions
```

Now expand the range:

```
SELECT
    a.account_id,
    SUM(t.amount) AS total_amount
FROM l25_accounts AS a
JOIN l25_transactions AS t
    ON t.account_id = a.account_id
WHERE a.account_id BETWEEN 1 AND 100000
GROUP BY a.account_id;
```

A possible alternative:

```
Hash Match (Aggregate)
└── Hash Match (Inner Join)
    ├── Clustered Index Scan: accounts
    └── Clustered Index Scan: transactions
```

These are illustrative plan shapes. The optimizer may choose different operators in your environment.

### **Compare physical join algorithms deliberately**

For controlled testing, run the broad-range query with one join hint at a time:

```
OPTION (LOOP JOIN, MAXDOP 1);
```

```
OPTION (HASH JOIN, MAXDOP 1);
```

```
OPTION (MERGE JOIN, MAXDOP 1);
```

Attach each `OPTION` clause before the query's terminating semicolon.

Use these hints to isolate algorithm behavior in the laboratory, not as universal production tuning recommendations.

Investigate:

| Property              | Engineering interpretation                       |
| --------------------- | ------------------------------------------------ |
| Actual Rows           | Tuples emitted                                   |
| Actual Rows Read      | Access or predicate amplification                |
| Number of Executions  | Repeated inner work                              |
| Memory Grant          | Workspace reservation                            |
| Spill warnings        | Underestimated working set or constrained memory |
| Ordered               | Ability to avoid sorting                         |
| Actual Execution Mode | Row versus batch behavior                        |
| Logical Reads         | Buffer and storage access work                   |

When finished:

```
SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

## **12.7 Laboratory 07 — PostgreSQL execution plan correlation**

Run:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS,
    FORMAT TEXT
)
SELECT
    a.account_id,
    SUM(t.amount) AS total_amount
FROM l25_accounts AS a
JOIN l25_transactions AS t
    ON t.account_id = a.account_id
GROUP BY a.account_id;
```

A representative analyzed plan shape:

```
HashAggregate
  Group Key: a.account_id
  -> Hash Join
       Hash Cond: t.account_id = a.account_id
       -> Seq Scan on l25_transactions t
       -> Hash
            -> Seq Scan on l25_accounts a
```

For a spilling hash join, inspect possible fields such as:

```
Buckets: ...
Batches: ...
Memory Usage: ...
Buffers: temp read=... written=...
```

For a spilling sort:

```
Sort Method: external merge
Disk: ...kB
```

PostgreSQL's analyzed plans expose useful node-level information about sort methods, hashing, rows and buffer activity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



### **Compare memory configurations**

```
BEGIN;

SET LOCAL work_mem = '1MB';

EXPLAIN (ANALYZE, BUFFERS)
SELECT account_id, amount
FROM l25_transactions
ORDER BY amount, transaction_id;

ROLLBACK;
```

Repeat with:

```
SET LOCAL work_mem = '64MB';
```

Compare the actual sort method, disk usage and runtime.

### **Compare join algorithms**

Within separate laboratory transactions, discourage other join methods:

```
BEGIN;

SET LOCAL enable_hashjoin = off;
SET LOCAL enable_mergejoin = off;
SET LOCAL enable_nestloop = on;

EXPLAIN (ANALYZE, BUFFERS)
SELECT
    a.account_id,
    t.amount
FROM l25_accounts AS a
JOIN l25_transactions AS t
    ON t.account_id = a.account_id
WHERE a.account_id BETWEEN 100 AND 110;

ROLLBACK;
```

Repeat with Hash Join or Merge Join enabled preferentially.

These planner settings influence plan selection; they are not unconditional guarantees that a particular physical plan can be used.

## **12.8 Laboratory 08 — MySQL execution plan correlation**

Estimated execution plan:

```
EXPLAIN FORMAT=TREE
SELECT
    a.account_id,
    SUM(t.amount)
FROM l25_accounts AS a
JOIN l25_transactions AS t
    ON t.account_id = a.account_id
GROUP BY a.account_id;
```

Actual iterator profiling:

```
EXPLAIN ANALYZE
SELECT
    a.account_id,
    SUM(t.amount)
FROM l25_accounts AS a
JOIN l25_transactions AS t
    ON t.account_id = a.account_id
GROUP BY a.account_id;
```

A possible tree shape:

```
-> Group aggregate
    -> Nested loop inner join
        -> Index scan on a
        -> Index lookup on t
```

Another possible shape, depending on access paths and optimizer choices:

```
-> Aggregate using temporary table
    -> Inner hash join
        -> Table scan on t
        -> Hash
            -> Table scan on a
```

Investigate the:

- Estimated rows.
- Actual rows.
- Loop count.
- Time until first row.
- Iterator execution time.
- Index access methods.
- Temporary grouping and sorting operations.

### **Compare Filesort workspace**

Save the current session value:

```
SET @old_sort_buffer_size =
    @@SESSION.sort_buffer_size;

SHOW SESSION STATUS LIKE 'Sort_merge_passes';

SET SESSION sort_buffer_size = 262144;
```

Run:

```
EXPLAIN ANALYZE
SELECT
    account_id,
    amount
FROM l25_transactions
ORDER BY amount, transaction_id;
```

Inspect:

```
SHOW SESSION STATUS LIKE 'Sort_merge_passes';
```

Repeat with a larger session sort buffer, and restore the original setting:

```
SET SESSION sort_buffer_size =
    @old_sort_buffer_size;
```

`Using filesort` by itself does not establish that the operation spilled to disk. Filesort is MySQL's extra sorting phase and can execute completely in memory.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **12.9 Laboratory 09 — Inclusive versus exclusive operator timings**

Suppose PostgreSQL or MySQL returns the following illustrative runtime profile:

```
Nested Loop
  actual time = ... 1000 ms
  rows = 10000
  loops = 1

  Outer Scan
    actual time = ... 100 ms
    rows = 1000
    loops = 1

  Inner Index Lookup
    actual time = ... 0.7 ms
    rows = 10
    loops = 1000
```

Estimated cumulative inner time:

\\[ 0.7\times1000=700\text{ ms} \\]

In this simplified serial tree, an approximate parent self-time would be:

\\[ 1000-100-700=200\text{ ms} \\]

However, this subtraction is not universally valid.

Actual limitations include:

- Timing averaged across loops.
- Rounded instrumentation.
- Parallel worker overlap.
- Prefetching and asynchronous operations.
- Different engine-specific instrumentation semantics.

For MySQL, iterator time includes descendant work and is averaged per loop when there are multiple executions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



The practical lesson is to avoid interpreting every reported operator time as independent exclusive CPU consumption.

## **12.10 Enterprise banking scenario A — OLTP account inquiry**

### **Requirement**

Retrieve the customer's account and recent transaction information with predictable latency.

```
SELECT
    t.transaction_id,
    t.amount
FROM l25_transactions AS t
WHERE t.account_id = 10001
ORDER BY t.transaction_id DESC;
```

Potential index:

```
CREATE INDEX ix_l25_tx_account_recent
ON l25_transactions (
    account_id,
    transaction_id DESC
);
```

Preferred physical shape:

```
Limit / Top
└── Ordered Index Access
    └── Required base-record lookup, if needed
```

### **Architecture rationale**

- Selective index access.
- Minimal intermediate data.
- Low operator workspace.
- Avoid unnecessary full sorting.
- Early termination when a result limit is present.
- Stable performance under concurrent requests.

For equivalent result limits, use `TOP` or `OFFSET/FETCH` in SQL Server and `LIMIT` in PostgreSQL and MySQL.

## **12.11 Enterprise banking scenario B — Daily settlement reconciliation**

Consider multiple millions of posted settlement transactions.

The objective is to compare account-level debit and credit totals efficiently and correctly.

Unlike an online lookup, this workload may benefit from:

- Parallel scanning.
- Batch execution.
- Pre-aggregation.
- Hash-based joins.
- Sorted inputs for merge operations.
- Controlled temporary-storage use.

### **Mathematical reconciliation invariant**

For each account \\(a\\), currency \\(c\\) and settlement period \\(p\\):

\\[ \Delta\_{a,c,p} = \sum \text{actual}\_{a,c,p} - \sum \text{expected}\_{a,c,p} \\]

A balanced comparison satisfies:

\\[ \Delta\_{a,c,p}=0 \\]

A financial system must separately verify:

- Missing actual or expected records.
- Duplicate processing.
- Currency consistency.
- Decimal precision and rounding.
- Snapshot consistency.
- Completeness of the settlement interval.

A zero total difference alone does not prove every individual transaction was reconciled correctly.

## **12.12 Enterprise banking scenario C — Fraud detection and skew**

Suppose a high-volume settlement account participates in a large proportion of all transactions.

A query joins transactions with an account risk classification table.

Potential problems:

| Problem                                | Observed consequence           |
| -------------------------------------- | ------------------------------ |
| Hot join keys                          | Worker imbalance               |
| Underestimated rare or frequent values | Incorrect build-side selection |
| Wide hash payload                      | Large workspace                |
| Excess duplicate matches               | Output amplification           |
| Concurrent analytics                   | Memory pressure or spills      |
| Repeated investigation queries         | Rescanning large datasets      |

Possible responses:

1. Project only the required columns.
2. Verify the join semantics.
3. Aggregate before joining where mathematically valid.
4. Improve statistics.
5. Investigate key-specific data skew.
6. Separate analytical workloads from latency-sensitive OLTP.
7. Apply memory and concurrency controls based on measured demand.
8. Validate the resulting fraud detection logic has not changed.

Performance optimization must preserve the detection and financial semantics.

## **12.13 Laboratory 10 — Engineering benchmark report**

For every MiniDB plan and database query, record this evidence.

| Metric                       | Purpose                      |
| ---------------------------- | ---------------------------- |
| Input cardinality            | Work requested               |
| Output cardinality           | Work produced                |
| Actual versus estimated rows | Optimizer accuracy           |
| Operator executions          | Repeated work                |
| Time to first row            | Interactive latency          |
| Total elapsed time           | User-facing completion       |
| CPU time                     | Processing cost              |
| Logical reads                | Storage access amplification |
| Physical reads               | Persistent storage demand    |
| Workspace reservation        | Concurrency impact           |
| Peak workspace use           | Actual retained memory       |
| Spill volume                 | Temporary-storage demand     |
| Worker distribution          | Parallel skew                |
| Result multiset              | Correctness                  |
| Financial totals             | Business invariants          |

Recommended experiments:

| Experiment                                    | Vary                      |
| --------------------------------------------- | ------------------------- |
| Nested Loop versus Hash Join                  | Outer cardinality         |
| Index Nested Loop versus scan-based Hash Join | Index selectivity         |
| Hash versus Merge Join                        | Existing sort order       |
| Hash aggregation versus stream aggregation    | Number of distinct groups |
| In-memory versus external sort                | Workspace budget          |
| Serial versus batch processing                | Batch size                |
| Serial versus parallel aggregation            | Number of workers         |
| Uniform versus skewed data                    | Hot-key frequency         |

Use repeated runs, document warm and cold-cache conditions, and compare results under equivalent data, predicates and execution semantics.

# **Lesson 25 — Engineering decision guide**

| Requirement                      | Preferred candidate         | Validate before selecting          |
| -------------------------------- | --------------------------- | ---------------------------------- |
| Single account lookup            | Index Seek                  | Index and predicate compatibility  |
| Small filtered join              | Index Nested Loop           | Number of outer rows               |
| Large unsorted equality join     | Hash Join                   | Build memory and skew              |
| Large preordered join            | Merge Join                  | Ordering and duplicate groups      |
| Low-cardinality grouping         | Hash Aggregate              | Retained state size                |
| Already ordered grouping         | Stream Aggregate            | Guaranteed grouping order          |
| Small ordered output             | Ordered index + Limit       | Deterministic ordering             |
| Large unsorted output            | External Sort               | Temporary I/O capacity             |
| Repeated identical inner results | Materialization             | Reusability and workspace          |
| Analytical scanning              | Batch execution             | Conversion overhead and support    |
| Large parallel aggregation       | Partial + final aggregation | Skew, worker costs and correctness |

# **Engineering anti-patterns**

| Anti-pattern                                          | Consequence                                      |
| ----------------------------------------------------- | ------------------------------------------------ |
| Choosing an algorithm solely by asymptotic complexity | Ignores data distribution and hardware           |
| Assuming an Index Seek is always inexpensive          | Millions of repeated probes                      |
| Assuming Hash Join is always superior                 | Startup latency, memory pressure and skew        |
| Ignoring SQL NULL semantics                           | Incorrect filtering and joining                  |
| Ignoring duplicate keys                               | Missing rows or financial overcounting           |
| Unbounded materialization                             | Memory exhaustion                                |
| Increasing every memory buffer globally               | Reduced server-wide concurrency                  |
| Treating every spill as a reason to increase memory   | May conceal cardinality or query-design problems |
| Assuming parallelism guarantees linear speedup        | Synchronization and skew overhead                |
| Averaging partial averages                            | Incorrect analytical results                     |
| Equating batch processing with SIMD                   | Incorrect performance expectations               |
| Summing inclusive operator times                      | Double-counted runtime                           |
| Using floating-point money without explicit policy    | Financial precision errors                       |

# **MiniDB development roadmap**

The execution engine moves MiniDB from a storage-oriented prototype toward a relational database runtime.

### **Phase 02 — Advanced Database Internals Engineering**

5 / 12 lessons covered

21

Database Engine Source Code & Architecture

22

Physical Row & Page Internals

23

Advanced B-Tree Implementation

24

Buffer Pool Implementation

25

Query Execution Engine Implementation

Current

26

Query Optimizer Implementation

Next

27

Advanced Cardinality Estimation

28

Transaction Manager Internals

29

Lock Manager & Latch Internals

30

WAL, Redo, Undo & Recovery Implementation

31

Database CPU & Hardware Optimization

32

Build a Mini Relational Database Engine

Lesson sequence verified against your enterprise-performance-engineering-master-roadmap.md. Progress indicates lessons covered, not assessed mastery or verified code completion.

# **Official references and further reading**

### **SQL Server**

- [Query Processing Architecture Guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)
- [Logical and Physical Showplan Operator Reference](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com)
- [Troubleshoot Memory Grant Issues](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-memory-grant-issues?utm_source=chatgpt.com)
- [Memory Grant Feedback](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing-feedback?utm_source=chatgpt.com)

### **PostgreSQL 18**

- [Executor Internals](https://www.postgresql.org/docs/18/executor.html?utm_source=chatgpt.com)
- [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)
- [Parallel Plans](https://www.postgresql.org/docs/18/parallel-plans.html?utm_source=chatgpt.com)
- [Resource Consumption](https://www.postgresql.org/docs/18/runtime-config-resource.html?utm_source=chatgpt.com)
- [PostgreSQL Source Code](https://github.com/postgres/postgres/tree/REL_18_STABLE/src/backend/executor?utm_source=chatgpt.com)

### **MySQL 8.4**

- [EXPLAIN Statement](https://dev.mysql.com/doc/refman/8.4/en/explain.html?utm_source=chatgpt.com)
- [Hash Join Optimization](https://dev.mysql.com/doc/refman/8.4/en/hash-joins.html?utm_source=chatgpt.com)
- [Nested-Loop Join Algorithms](https://dev.mysql.com/doc/refman/8.4/en/nested-loop-joins.html?utm_source=chatgpt.com)
- [ORDER BY Optimization](https://dev.mysql.com/doc/refman/8.4/en/order-by-optimization.html?utm_source=chatgpt.com)
- [Batched Key Access Joins](https://dev.mysql.com/doc/refman/8.4/en/bnl-bka-optimization.html?utm_source=chatgpt.com)

### **Foundational research**

- Goetz Graefe — *Volcano: An Extensible and Parallel Query Evaluation System*.
- Goetz Graefe — *Query Evaluation Techniques for Large Databases*.
- Peter Boncz et al. — *MonetDB/X100: Hyper-Pipelining Query Execution*.
- Blanas et al. — *Design and Evaluation of Main Memory Hash Join Algorithms for Multi-core CPUs*.

# **Next lesson — Lesson 26**

Phase 02 · Lesson 26 of 32 in the overall sequence

# **Query Optimizer Implementation**

In Lesson 25, we learned how physical operators execute. In Lesson 26, we will build the component that decides which operators to use, how to arrange them and which alternative execution plan is cheapest.

Logical transformations

Volcano and Cascades optimization

Memo structures and equivalence groups

Cardinality and cost models

Dynamic programming and join enumeration

Required physical properties

Access path selection

MiniDB v0.6 optimizer

**Reusable lesson prompt**

Start Lesson 26 — Query Optimizer Implementation. Continue Phase 02 Advanced Database Internals Engineering with SQL Server, PostgreSQL and MySQL optimizer internals, relational algebra, rule-based and cost-based optimization, Volcano and Cascades frameworks, memo structures, equivalence groups, transformation and implementation rules, join enumeration, dynamic programming, physical properties, access path selection, cost models, detailed mathematics, internal diagrams, execution plan correlation, Python implementation extending MiniDB v0.5 into v0.6, enterprise banking scenarios and practical laboratories. No knowledge assessment.

Start Lesson 26&#x20;
