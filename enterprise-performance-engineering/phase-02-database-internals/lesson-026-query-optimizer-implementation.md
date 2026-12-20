# **Lesson 26 — Query Optimizer Implementation**

Phase 02 · Advanced Database Internals Engineering

Lesson 26 / 104

# **From relational expressions to optimal physical execution plans**

In Lesson 25, we built the execution engine that knows **how to execute** scans, joins, sorts and aggregations.

In Lesson 26, we will build the optimizer that decides **which operators to execute, in which order, and at what estimated cost**.

Database engines

**SQL Server 2022/2025, PostgreSQL 18, MySQL 8.4**

Engineering project

**MiniDB v0.5 → v0.6**

Core algorithms

Dynamic programming, Volcano, Cascades

Practical objective

Generate, cost and select physical plans automatically

## **Lesson contents**

| Section | Topic                                                     |
| ------- | --------------------------------------------------------- |
| 1       | Query optimizer fundamentals                              |
| 2       | Relational algebra and logical transformations            |
| 3       | Cardinality, selectivity and cost mathematics             |
| 4       | Physical properties and access path selection             |
| 5       | Rule-based and cost-based optimization                    |
| 6       | Join enumeration and dynamic programming                  |
| 7       | Volcano optimizer framework                               |
| 8       | Cascades framework and memo structures                    |
| 9       | SQL Server, PostgreSQL and MySQL optimizer internals      |
| 10      | Execution plan correlation and optimizer failure analysis |
| 11      | MiniDB v0.6 — Python implementation                       |
| 12      | Enterprise banking scenarios and practical laboratories   |

No knowledge assessment is included.

# **1. Query optimizer fundamentals**

## **1.1 What does a query optimizer actually do?**

Consider a simple banking query:

```
SELECT
    c.customer_id,
    SUM(t.amount) AS total_amount
FROM customers AS c
JOIN accounts AS a
    ON a.customer_id = c.customer_id
JOIN transactions AS t
    ON t.account_id = a.account_id
WHERE c.country_code = 'SG'
GROUP BY c.customer_id;
```

The SQL describes the required result. It does not directly specify:

- Which table should be accessed first.
- Whether an index or table scan should be used.
- Which join algorithm should be selected.
- Whether filtering should happen before or after a join.
- Whether intermediate rows should be sorted.
- Whether aggregation should use hashing or ordered input.
- Whether execution should be serial or parallel.

The optimizer must make these decisions while preserving the query's semantics.

### **Internal query processing architecture**

The optimizer's output is an executable description of the selected physical operations. The execution engine implements those operations.

### **MiniDB evolution**

| Version  | Focus                                            |
| -------- | ------------------------------------------------ |
| v0.1     | SQL parsing, binding and basic execution         |
| v0.2     | Persistent heap storage and slotted pages        |
| v0.3     | Persistent B+ tree indexing                      |
| v0.4     | Buffer pool and page replacement                 |
| v0.5     | Physical execution operators                     |
| **v0.6** | **Automatic cost-based physical plan selection** |

Our v0.6 implementation will reuse the execution operators from Lesson 25 rather than implementing another execution engine.

## **1.2 Logical versus physical plans**

A logical plan describes what operations are necessary.

```
Aggregate by customer_id
└── Join on account_id
    ├── Join on customer_id
    │   ├── Filter country_code = 'SG'
    │   │   └── Customers
    │   └── Accounts
    └── Transactions
```

A physical plan describes how those operations will be performed.

For example:

```
Stream Aggregate
└── Merge Join
    ├── Nested Loop Join
    │   ├── Index Seek: Customers
    │   └── Index Seek: Accounts
    └── Ordered Index Scan: Transactions
```

Another physical plan may use Hash Join and Hash Aggregate.

```
Hash Aggregate
└── Hash Join
    ├── Hash Join
    │   ├── Filtered Table Scan: Customers
    │   └── Table Scan: Accounts
    └── Table Scan: Transactions
```

Both may be semantically valid. Their resource requirements and runtime behavior can differ dramatically.

## **1.3 Optimization objectives**

In simplified form:

\\[ P^\*=\underset{P\in\mathcal P(Q)}{\arg\min}\\;\widehat C(P) \\]

Where:

- \\(Q\\) is the input query.
- \\(\mathcal P(Q)\\) is the set of legal physical plans considered for the query.
- \\(\widehat C(P)\\) is the estimated cost of plan \\(P\\).
- \\(P^\*\\) is the lowest estimated-cost plan among the alternatives searched.

The critical distinction:

\\[ \widehat C(P)\ne C\_{\text{actual}}(P) \\]

The optimizer predicts execution. It cannot know the complete future runtime state.

Actual performance can be affected by:

- Cardinality estimation errors.
- Data skew.
- Concurrent workload changes.
- Cache warmth.
- Available workspace memory.
- Parameter values.
- Storage latency.
- Parallel worker availability.
- Blocking and synchronization.
- The optimizer's limited search budget.

Consequently, the selected plan is not necessarily the globally fastest possible plan.

## **1.4 Query optimization itself has a cost**

A production optimizer must balance compilation effort and execution improvement.

Suppose an application executes a query once.

| Strategy                    | Optimization time | Execution time | Total  |
| --------------------------- | ----------------- | -------------- | ------ |
| Simple heuristic            | 2 ms              | 80 ms          | 82 ms  |
| Extensive cost-based search | 100 ms            | 20 ms          | 120 ms |

For a single execution, the simple strategy wins.

But if the query is cached and executed 1,000 times:

\\[ T\_{\text{simple}}=2+1000(80)=80,002\text{ ms} \\]

\\[ T\_{\text{extensive}}=100+1000(20)=20,100\text{ ms} \\]

Expensive optimization can be justified when its result is reused.

### **Compilation versus execution trade-off**

Simple optimization cost

**2 ms**

Extensive optimization cost

**100 ms**

Executions using the plan

**10**

Simple search

# **802 ms**

Extensive search

# **300 ms**

Extensive search is cheaper

Teaching model assuming 80 ms and 20 ms per execution respectively, with one compilation per strategy.

Real engines use plan caching, fast optimization paths, search termination heuristics, pruning and other mechanisms to manage compilation expense.

# **2. Relational algebra and logical transformations**

## **2.1 Relational algebra as the optimizer's language**

SQL is a declarative query language. Relational algebra provides a mathematical representation from which equivalent expressions can be derived.

| Algebra           | Symbol        | SQL equivalent |
| ----------------- | ------------- | -------------- |
| Selection         | \\(\sigma\\)  | WHERE          |
| Projection        | \\(\pi\\)     | SELECT columns |
| Join              | \\(\bowtie\\) | JOIN           |
| Cartesian product | \\(\times\\)  | CROSS JOIN     |
| Union             | \\(\cup\\)    | UNION          |
| Difference        | \\(-\\)       | EXCEPT         |
| Aggregation       | \\(\gamma\\)  | GROUP BY       |
| Sorting           | \\(\tau\\)    | ORDER BY       |

Traditional relational algebra is based on sets. SQL normally uses bags (multisets), has NULL values and three-valued logic, and permits volatile expressions. SQL optimizer transformations must account for these differences.

## **2.2 Selection pushdown**

Consider:

```
SELECT
    a.account_id,
    t.amount
FROM accounts AS a
JOIN transactions AS t
    ON a.account_id = t.account_id
WHERE a.status = 'ACTIVE';
```

An initial logical representation:

\\[ \sigma\_{a.status='ACTIVE'} (A\bowtie T) \\]

If the predicate refers only to \\(A\\), and the operation is an ordinary inner join, a valid transformation is:

\\[ \sigma_p(A\bowtie T) \equiv \sigma_p(A)\bowtie T \\]

Before pushdown

Filter

Join

Accounts

1M

Transactions

10M

After pushdown

Join

Filter

50K

Accounts

1M

Transactions

10M

Assuming 5% of accounts qualify, pushing the predicate into the account input reduces that join input from 1 million to 50,000 rows.

Reduction:

\\[ 1-\frac{50,000}{1,000,000}=95\\% \\]

This can reduce hash-table memory, comparisons, intermediate results and parallel exchange traffic.

## **2.3 Selection decomposition and combination**

Conjunctive predicates may be decomposed:

\\[ \sigma\_{p\land q}(R) \equiv \sigma_p(\sigma_q(R)) \\]

And combined:

\\[ \sigma_p(\sigma_q(R)) \equiv \sigma\_{p\land q}(R) \\]

For pure, deterministic predicates, selection order can often be changed without changing the result.

For example:

```
WHERE status = 'ACTIVE'
  AND COALESCE(balance, 0) > 1000
```

Suppose predicate A costs 5 ns per row and accepts 1% of rows, while predicate B costs 100 ns and accepts 50%.

Under a simplified short-circuit model, applying A first costs:

\\[ C\_{A\rightarrow B}=5+0.01(100)=6\text{ ns} \\]

Applying B first costs:

\\[ C\_{B\rightarrow A}=100+0.5(5)=102.5\text{ ns} \\]

The logical result is identical, but expression evaluation cost differs.

SQL does not generally promise the textual predicate evaluation order. Applications should not rely on that order to suppress unsafe expressions or side effects.

## **2.4 Projection pushdown**

```
SELECT
    a.account_id,
    t.amount
FROM accounts AS a
JOIN transactions AS t
    ON a.account_id = t.account_id;
```

The optimizer may avoid retaining account names, addresses and other irrelevant columns during the join.

A correct projection transformation retains every attribute required by:

- Join predicates.
- Filters.
- Grouping.
- Ordering.
- Final output expressions.

Let full account records require 256 retained bytes and the necessary account columns require 24 bytes.

For 2 million build rows:

\\[ M\_{\text{full}}=2,000,000(256)=512,000,000\text{ bytes} \\]

\\[ M\_{\text{projected}}=2,000,000(24)=48,000,000\text{ bytes} \\]

### **Hash-build payload reduction**

Full records

512 MB

Projected records

**48 MB**

# **90.625% less payload**

Excludes hash metadata, allocation overhead and other executor memory.

## **2.5 Join commutativity**

For ordinary inner joins, under an appropriately adjusted predicate and output column mapping:

\\[ R\bowtie S\equiv S\bowtie R \\]

However, physically:

\\[ C(R\bowtie S)\ne C(S\bowtie R) \\]

Imagine a join between:

- A 10,000-row customer dimension.
- A 100-million-row transaction fact table.

Building a hash table on 10,000 customers is substantially different from building on 100 million transactions.

The logical operator is commutative. Its physical implementation may be asymmetric.

## **2.6 Join associativity**

For valid inner join predicates:

\\[ (R\bowtie S)\bowtie T \equiv R\bowtie(S\bowtie T) \\]

This is the foundation of join reordering.

Consider:

- Customers \\(C\\): 1 million.
- Accounts \\(A\\): 5 million.
- Transactions \\(T\\): 500 million.

A selective customer predicate returns only 100 customers.

Suppose each customer has five accounts and each account has 100 transactions.

Plan A:

```
(C filtered ⋈ A) ⋈ T
```

Intermediate cardinality:

\\[ 100\times5=500 \\]

Final cardinality:

\\[ 500\times100=50,000 \\]

Plan B:

```
C filtered ⋈ (A ⋈ T)
```

The first intermediate can contain 500 million rows before applying the customer restriction.

### **Join order changes intermediate work**

Plan A

First join output

# **500**

Plan B

First join output

# **500M**

Both plans produce 50,000 final rows under the stated relationship assumptions. Input access paths may further affect actual work.

Intermediate cardinality ratio:

\\[ \frac{500,000,000}{500}=1,000,000 \\]

That is a million-fold difference in the first join's output, not necessarily a million-fold difference in total runtime.

## **2.7 Outer joins restrict transformations**

Consider:

```
SELECT
    a.account_id,
    t.amount
FROM accounts AS a
LEFT JOIN transactions AS t
    ON t.account_id = a.account_id
WHERE t.amount > 100;
```

The `WHERE` predicate rejects NULL-extended transaction rows.

For this example, a valid rewrite is:

```
SELECT
    a.account_id,
    t.amount
FROM accounts AS a
INNER JOIN transactions AS t
    ON t.account_id = a.account_id
WHERE t.amount > 100;
```

But changing the original query to the following is not generally equivalent:

```
SELECT
    a.account_id,
    t.amount
FROM accounts AS a
LEFT JOIN transactions AS t
    ON t.account_id = a.account_id
   AND t.amount > 100;
```

The latter query preserves accounts without qualifying transactions.

This explains why optimizer rules require semantic preconditions.

## **2.8 Semi-join and anti-join transformation**

```
SELECT a.account_id
FROM accounts AS a
WHERE EXISTS (
    SELECT 1
    FROM transactions AS t
    WHERE t.account_id = a.account_id
);
```

The logical operation is a semi-join:

\\[ A\ltimes T \\]

Only the existence of a match matters. Multiple matching transactions must not multiply the account row.

Similarly:

```
SELECT a.account_id
FROM accounts AS a
WHERE NOT EXISTS (
    SELECT 1
    FROM transactions AS t
    WHERE t.account_id = a.account_id
);
```

represents anti-join semantics.

An optimizer may decorrelate a suitable subquery and implement it using a physical semi-join or anti-join strategy.

Do not generally rewrite `NOT IN` as `NOT EXISTS` without handling NULL semantics.

## **2.9 Transformation rule catalog**

| Rule                   | Purpose                             | Preconditions to consider                            |
| ---------------------- | ----------------------------------- | ---------------------------------------------------- |
| Selection pushdown     | Reduce input cardinality            | Predicate references, join type, volatility          |
| Projection pruning     | Reduce row width                    | Required downstream columns                          |
| Join commutativity     | Swap join inputs                    | Inner join semantics                                 |
| Join associativity     | Explore new join orders             | Join predicates and semantic barriers                |
| Constant folding       | Evaluate constant expressions       | Type, error and volatility semantics                 |
| Predicate inference    | Derive additional restrictions      | Equality semantics and NULL                          |
| Outer-to-inner join    | Expand search possibilities         | Null-rejecting predicate                             |
| Join elimination       | Avoid redundant join work           | Trusted uniqueness, referential and NULL constraints |
| Subquery decorrelation | Avoid repeated correlated execution | Correct correlation semantics                        |
| Aggregate pushdown     | Reduce rows before joining          | Grouping, multiplicity and aggregate decomposability |
| Sort elimination       | Reuse existing order                | Compatible guaranteed physical ordering              |
| Limit pushdown         | Reduce child work                   | Ordering and result semantics                        |

A transformation must be legal before it can be considered profitable.

# **3. Cardinality, selectivity and cost mathematics**

Cardinality estimation provides the numbers consumed by the optimizer cost model. We will cover the essentials here, then derive much more advanced statistical models in Lesson 27.

## **3.1 Base-table statistics**

For each relation, define:

- \\(N_R\\): number of rows.
- \\(B_R\\): number of storage pages.
- \\(W_R\\): average retained row width.
- \\(V(R,a)\\): number of distinct non-NULL values of attribute \\(a\\).
- \\(f\_{\text{null}}\\): fraction of NULL values.
- \\(s_p\\): selectivity of predicate \\(p\\).

Example:

| Relation     | Rows       | Pages   | Average row width |
| ------------ | ---------- | ------- | ----------------- |
| Customers    | 1,000,000  | 20,000  | 128 bytes         |
| Accounts     | 5,000,000  | 75,000  | 96 bytes          |
| Transactions | 50,000,000 | 500,000 | 64 bytes          |

Page counts are illustrative catalog estimates; actual storage overhead and page occupancy matter.

## **3.2 Equality selectivity**

For a non-NULL equality predicate and uniformly distributed values:

\\[ s(a=v)\approx\frac{1-f\_{\text{null}}}{V(R,a)} \\]

For 5 million accounts with 100 distinct branch IDs and no NULL values:

\\[ s=\frac{1}{100}=0.01 \\]

\\[ \widehat N=5,000,000(0.01)=50,000 \\]

Real distributions are rarely perfectly uniform.

## **3.3 Range selectivity**

For a uniformly distributed numeric variable over the continuous interval \\([L,U]\\):

\\[ s(a\le x)\approx \frac{x-L}{U-L} \\]

For values outside the interval, the estimate is bounded by zero and one. Discrete values and endpoint inclusion require appropriate adjustments.

Production engines may use histograms, sampling, frequency values and other statistics instead of a single uniform interval.

## **3.4 Combined predicates**

Under independence:

\\[ s(A\land B)=s(A)s(B) \\]

\\[ s(A\lor B)=s(A)+s(B)-s(A)s(B) \\]

Example:

```
WHERE country_code = 'SG'
  AND currency_code = 'SGD'
```

Assumed:

\\[ s(\text{SG})=0.20 \\]

\\[ s(\text{SGD})=0.25 \\]

Independence estimate:

\\[ 0.20(0.25)=0.05 \\]

However, if the conditional fraction of SGD accounts in Singapore is 90%:

\\[ s(\text{SG}\land\text{SGD}) = s(\text{SG})s(\text{SGD}\mid\text{SG}) \\]

\\[ =0.20(0.90)=0.18 \\]

The estimated cardinality is 3.6 times smaller than the actual cardinality in this hypothetical example.

## **3.5 Equality join cardinality**

A conventional simplified estimation formula is:

\\[ |R\bowtie S| \approx \frac{|R||S|} {\max(V(R,k),V(S,k))} \\]

The formula assumes suitably uniform distributions, compatible non-NULL join keys and a containment-style relationship between distinct key sets.

With:

\\[ |R|=1,000,000 \\]

\\[ |S|=10,000,000 \\]

\\[ V(R,k)=V(S,k)=1,000,000 \\]

Then:

\\[ |R\bowtie S| \approx \frac{1,000,000(10,000,000)} {1,000,000} =10,000,000 \\]

When a trusted non-NULL foreign key references the entire unfiltered unique parent key set, the matching inner join has exactly one matching parent per child. Filtering the parent or losing referential coverage changes that conclusion.

## **3.6 Exact join cardinality under duplicate keys**

For ordinary equality joins:

\\[ |R\bowtie S|= \sum\_{k\ne NULL}f_R(k)f_S(k) \\]

Example:

| Join key  | Frequency in R | Frequency in S | Output |
| --------- | -------------- | -------------- | ------ |
| 101       | 2              | 3              | 6      |
| 102       | 1              | 4              | 4      |
| 103       | 5              | 2              | 10     |
| NULL      | 2              | 3              | 0      |
| **Total** | **10**         | **12**         | **20** |

This exact formula helps explain why uniform estimators can fail with correlated hot-key distributions.

## **3.7 Cardinality Q-error**

A common estimation-error measure for positive cardinalities is:

\\[ Q=\max\left( \frac{N\_{\text{actual}}}{N\_{\text{estimated}}}, \frac{N\_{\text{estimated}}}{N\_{\text{actual}}} \right) \\]

An exact estimate has Q-error 1.

For estimates or actual counts of zero, use an explicitly documented convention, such as clamping both values to at least one.

| Estimated | Actual  | Q-error |
| --------- | ------- | ------- |
| 100       | 100     | 1       |
| 100       | 1,000   | 10      |
| 1,000     | 100     | 10      |
| 100       | 100,000 | 1,000   |

Large Q-errors do not automatically imply a bad plan. Their importance depends on where the error occurs and whether it changes the plan decision.

## **3.8 Cost model fundamentals**

A simplified additive cost model:

\\[ \widehat C(P) = w\_{seq}B\_{seq} +w\_{rand}B\_{rand} +w\_{cpu}N\_{cpu} +w\_{temp}B\_{spill} +w\_{network}D\_{exchange} \\]

Possible components:

- Sequential page access.
- Random page access.
- Record decoding.
- Predicate evaluation.
- Hash computation.
- Key comparison.
- Sort comparison.
- Temporary page transfers.
- Worker coordination.
- Distributed data transfer.

The coefficients must use mutually compatible cost units.

An optimizer cost value is not necessarily milliseconds.

### **Sequential scan model**

\\[ C\_{\text{scan}}= B_Rc\_{seq}+N_Rc\_{tuple} \\]

### **Non-covering index access model**

\\[ C\_{\text{seek}}= hc\_{rand} +B\_{\text{leaf}}c\_{\text{leaf}} +L c\_{lookup} +N\_{\text{out}}c\_{tuple} \\]

Here \\(L\\) represents estimated base-row lookups, accounting conceptually for locality and caching.

### **Nested Loop Join model**

\\[ C\_{\text{NLJ}}= C_R+N_R C\_{S,\text{per execution}} +c\_{cmp}N_RN_S \\]

### **Hash Join model**

\\[ C\_{\text{HJ}}= C_R+C_S +c_h(N_R+N_S) +c_oK +C\_{\text{spill}} \\]

### **Merge Join model**

\\[ C\_{\text{MJ}}= C_R+C_S +C\_{\text{sort},R} +C\_{\text{sort},S} +c_m(N_R+N_S+K) \\]

These are transparent teaching models, not the exact formulas used by SQL Server, PostgreSQL or MySQL.

## **3.9 Startup cost versus total cost**

Consider:

| Plan        | Startup cost | Total cost | Output rows |
| ----------- | ------------ | ---------- | ----------- |
| Index scan  | 5            | 10,000     | 100,000     |
| Scan + Sort | 8,000        | 9,000      | 100,000     |

The second plan has lower total cost. The first can produce early rows much more cheaply.

A simplified first-\\(k\\)-rows objective:

\\[ C_k\approx C\_{\text{startup}} +\frac{k}{N}(C\_{\text{total}}-C\_{\text{startup}}) \\]

For ten rows:

\\[ C\_{\text{index},10} \approx5+\frac{10}{100000}(9995) \approx6 \\]

\\[ C\_{\text{sort},10} \approx8000+\frac{10}{100000}(1000) =8000.1 \\]

This model illustrates why row goals and ordered access paths matter for interactive OLTP and pagination queries.

# **4. Physical properties and access path selection**

## **4.1 Logical equivalence is not physical equivalence**

Consider two physical plans that return the same records.

| Plan       | Cost  | Output ordering       |
| ---------- | ----- | --------------------- |
| Hash Join  | 1,000 | Unspecified           |
| Merge Join | 1,150 | Ordered by account ID |

If the parent requires ordering by `account_id`, the second plan may become cheaper overall.

Suppose sorting the unordered output costs 500 units.

\\[ C\_{\text{hash with sort}}=1000+500=1500 \\]

\\[ C\_{\text{merge}}=1150 \\]

An optimizer retaining only the cheapest unordered subplan would miss the best complete plan.

This is the **interesting orders** problem.

## **4.2 Required and delivered physical properties**

Each physical plan can be described by a property vector:

\\[ \Phi(P)= (\text{ordering}, \text{distribution}, \text{rewindability}, \text{execution mode},\ldots) \\]

For an operator \\(O\\):

- Required properties describe what its inputs must provide.
- Delivered properties describe what the operator guarantees about its output.

| Operator             | Input requirement                  | Possible delivered property |
| -------------------- | ---------------------------------- | --------------------------- |
| Merge Join           | Compatible ordered join keys       | Join-key ordering           |
| Stream Aggregate     | Input grouped by grouping key      | Group-key ordering          |
| Hash Join            | Compatible hash/equality semantics | No guaranteed order         |
| Sort                 | None                               | Specified ordering          |
| Repartition Exchange | Distribution key definition        | Partitioned distribution    |
| Materialize          | None                               | Rewindable result           |
| Batch adapter        | Compatible input                   | Batch representation        |
| Ordered Index Scan   | Compatible index                   | Index-key ordering          |

The optimizer must use guaranteed properties, not incidental behavior observed in one execution.

## **4.3 Ordering property satisfaction**

An ordering:

```
(account_id ASC, transaction_id DESC)
```

satisfies a requirement for:

```
(account_id ASC)
```

But it does not generally satisfy:

```
(transaction_id DESC)
```

because transaction IDs are ordered only within each account's group.

The property-satisfaction relationship can be expressed as:

\\[ \Phi\_{\text{delivered}}\succeq\Phi\_{\text{required}} \\]

For compatible lexicographic ordering, matching the required prefix is sufficient.

Production systems also account for:

- Ascending versus descending direction.
- NULL ordering.
- Collation.
- Operator families and data types.
- Constant equality restrictions.
- Distribution guarantees in parallel plans.

## **4.4 Physical property enforcers**

If a candidate plan does not provide a required property, an optimizer can introduce an enforcer.

### **Physical property enforcement**

| Missing property       | Potential enforcer                      |
| ---------------------- | --------------------------------------- |
| Ordering               | Sort                                    |
| Partition distribution | Repartition exchange                    |
| Single combined stream | Gather                                  |
| Ordered single stream  | Merge-style gather                      |
| Rewindability          | Materialization                         |
| Representation         | Row-to-batch or batch-to-row conversion |

Property enforcers expand the physical plan space.

## **4.5 Access paths**

An access path is a strategy for obtaining data from a relation.

Typical alternatives:

- Heap scan.
- Sequential scan.
- Clustered index scan.
- Nonclustered or secondary index scan.
- Index seek or range scan.
- Index-only or covering access.
- Bitmap access.
- Partition-pruned access.
- Columnstore scan.
- Parameterized index access.

A parameterized access path depends on values provided by an outer operator.

```
Nested Loop
├── Filtered Customers
└── Index Seek: Accounts
    Parameter = outer.customer_id
```

This access path may be excellent inside a Nested Loop, even though it cannot independently produce all accounts.

## **4.6 Scan versus index seek crossover mathematics**

Suppose:

- Table contains 1 million rows.
- Table contains 20,000 pages.
- Sequential page cost: 1.
- Random page or lookup cost: 4.
- CPU tuple cost: 0.01.
- Index descent fixed cost: three random page accesses.
- Each qualifying row requires a separately charged base-row lookup.

Sequential scan:

\\[ C\_{\text{scan}}=20000(1)+1000000(0.01)=30000 \\]

Index access:

\\[ C\_{\text{index}}=3(4)+k(4+0.01) \\]

The crossover occurs when:

\\[ 30000=12+4.01k \\]

\\[ k\approx7478.3 \\]

A selectivity near 0.748% is the crossover under these assumptions.

### **Access path cost simulator**

One million rows; 20,000 table pages; simplified cost units.

Predicate selectivity

**0.50%**

Random access cost

**4.0**

Covering index

Non-coveringCovering

Table scan

# **30,000**

Index access

# **20,062**

Qualifying rows

## **5,000**

Crossover selectivity

## **0.748%**

Index access preferred

Covering mode uses an illustrative 0.04 units per qualifying index entry. Real cost models consider leaf pages, caching, clustering, row width and visibility checks.

**There is no universal percentage at which a database should stop using an index.** The crossover depends on the index, physical layout, available memory, output requirements and cost assumptions.

## **4.7 Dominance and Pareto alternatives**

Suppose these paths deliver equivalent logical results:

| Path | Startup cost | Total cost | Ordering               |
| ---- | ------------ | ---------- | ---------------------- |
| A    | 10           | 500        | Unordered              |
| B    | 20           | 600        | Unordered              |
| C    | 30           | 550        | Ordered by account     |
| D    | 2            | 800        | Ordered by transaction |

Path A dominates B when the other relevant properties are equivalent.

But:

- C provides an interesting order.
- D has lower startup cost and a different ordering.

The optimizer should not blindly discard them.

A simple domination condition:

\\[ C_A\le C_B \\]

together with compatible or stronger physical properties and no worse values in all other relevant cost dimensions.

A production optimizer may retain a set of non-dominated candidates rather than one plan per logical result.

# **5. Rule-based and cost-based optimization**

## **5.1 Rule-based optimization**

A rule-based optimizer transforms a query using predefined rules or priorities.

Example:

```
IF an applicable equality predicate matches an index:
    choose index access
ELSE:
    choose a table scan
```

Advantages:

- Simplicity.
- Fast compilation.
- Predictable behavior.
- Reduced search space.

Disadvantage:

It can choose a bad plan when a normally beneficial action is inappropriate for the actual distribution.

A heavily duplicated index key may return millions of rows.

## **5.2 Cost-based optimization**

A cost-based optimizer generates alternatives, estimates their cardinality and resource requirements, then chooses the least expensive candidate.

\#chatgpt-mermaid-\_r_3vo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3vo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3vo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3vo\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3vo\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3vo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3vo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3vo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3vo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3vo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3vo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3vo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3vo\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3vo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3vo\_ p{margin:0;}#chatgpt-mermaid-\_r_3vo\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3vo\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3vo\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3vo\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3vo\_ .label text,#chatgpt-mermaid-\_r_3vo\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3vo\_ .node rect,#chatgpt-mermaid-\_r_3vo\_ .node circle,#chatgpt-mermaid-\_r_3vo\_ .node ellipse,#chatgpt-mermaid-\_r_3vo\_ .node polygon,#chatgpt-mermaid-\_r_3vo\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3vo\_ .rough-node .label text,#chatgpt-mermaid-\_r_3vo\_ .node .label text,#chatgpt-mermaid-\_r_3vo\_ .image-shape .label,#chatgpt-mermaid-\_r_3vo\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3vo\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3vo\_ .rough-node .label,#chatgpt-mermaid-\_r_3vo\_ .node .label,#chatgpt-mermaid-\_r_3vo\_ .image-shape .label,#chatgpt-mermaid-\_r_3vo\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3vo\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3vo\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3vo\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3vo\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3vo\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3vo\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3vo\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3vo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3vo\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3vo\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3vo\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3vo\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3vo\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3vo\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3vo\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3vo\_ .icon-shape,#chatgpt-mermaid-\_r_3vo\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3vo\_ .icon-shape p,#chatgpt-mermaid-\_r_3vo\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3vo\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3vo\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3vo\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3vo\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3vo\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3vo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3vo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3vo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3vo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3vo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vo\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3vo\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3vo\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3vo\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3vo\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3vo\_ .node rect,#chatgpt-mermaid-\_r_3vo\_ .node circle,#chatgpt-mermaid-\_r_3vo\_ .node ellipse,#chatgpt-mermaid-\_r_3vo\_ .node polygon,#chatgpt-mermaid-\_r_3vo\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3vo\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3vo\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3vo\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3vo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3vo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Logical expressionGenerate legal alternativesEstimate cardinalitiesEstimate physical costsCheck physical propertiesPrune dominated alternativesSearch budget remaining?Select best candidate foundYesNo

A cost-based optimizer still needs rules.

Modern optimizers combine:

- Semantic transformation rules.
- Physical implementation rules.
- Cost models.
- Heuristics.
- Search algorithms.
- Metadata.
- Statistical estimation.

## **5.3 Transformation rules versus implementation rules**

A transformation rule produces another logical expression with the same meaning.

```
Join(A, B)
    ↓ commutativity
Join(B, A)
```

An implementation rule maps a logical operation into a physical operator.

```
LogicalInnerEquiJoin(A, B)
    ↓ implementation rules
NestedLoopJoin(A, B)
HashJoin(A, B)
MergeJoin(A, B)
```

| Rule category  | Input                     | Output                        |
| -------------- | ------------------------- | ----------------------------- |
| Transformation | Logical expression        | Equivalent logical expression |
| Implementation | Logical expression        | Physical expression           |
| Enforcer       | Missing physical property | Physical enforcement operator |

## **5.4 Pattern matching**

Rules commonly identify expressions using structural patterns.

For example:

```
Filter(
    Join(A, B),
    Predicate(A)
)
```

Matches:

```
Filter(
    InnerJoin(Accounts, Transactions),
    Accounts.status = 'ACTIVE'
)
```

Produces:

```
InnerJoin(
    Filter(Accounts, Accounts.status = 'ACTIVE'),
    Transactions
)
```

Does not automatically match:

```
Filter(
    LeftOuterJoin(A, B),
    Predicate(B)
)
```

because moving the predicate may change NULL-extended row semantics.

## **5.5 Repeated rule application and termination**

Commutativity can create an infinite transformation cycle:

```
Join(A, B)
→ Join(B, A)
→ Join(A, B)
→ Join(B, A)
→ ...
```

A real optimizer prevents this through mechanisms such as:

- Expression canonicalization.
- Structural hashing.
- Duplicate detection.
- Rule-application history.
- Group exploration state.
- Search limits.

Memo structures, discussed in Section 8, are critical to controlling repeated exploration.

# **6. Join enumeration and dynamic programming**

## **6.1 Why join optimization is computationally difficult**

A query joining \\(n\\) relations may have an enormous number of logical and physical plans.

For ordered left-deep trees:

\\[ N\_{\text{left-deep}}=n! \\]

For ordered, fully parenthesized binary trees:

\\[ N\_{\text{bushy}}= n!C\_{n-1} \\]

where \\(C_m\\) is the Catalan number:

\\[ C_m= \frac{1}{m+1}\binom{2m}{m} \\]

These counts assume distinct relation instances and ignore predicate legality, equivalence pruning and physical implementation alternatives.

| Relations | Ordered left-deep trees | Ordered bushy trees |
| --------- | ----------------------- | ------------------- |
| 3         | 6                       | 12                  |
| 4         | 24                      | 120                 |
| 5         | 120                     | 1,680               |
| 6         | 720                     | 30,240              |
| 8         | 40,320                  | 17,297,280          |
| 10        | 3,628,800               | 17,643,225,600      |
| 12        | 479,001,600             | 28,158,588,057,600  |

The true physical search space is even larger when each join can use multiple algorithms, input orders and access paths.

### **Join search-space calculator**

Number of relations

# **6**

Ordered left-deep plans

## **720**

Ordered bushy plans

## **30,240**

Nonempty relation subsets

## **63**

Ordered binary subset splits

## **602**

These are combinatorial counts before join-graph restrictions and physical property alternatives.

## **6.2 Left-deep, right-deep and bushy trees**

### **Left-deep trees**

Useful for constructing a join sequence incrementally and supporting parameterized accesses to a base relation.

### **Right-deep trees**

Can suit certain pipelining and hash-build architectures, depending on physical input orientation.

### **Bushy trees**

Allow intermediate relations to be independently joined before combining them.

Bushy trees can produce better plans in complex analytical queries, but they significantly expand the search space.

## **6.3 Join graph**

Consider a banking query joining six relations.

\#chatgpt-mermaid-\_r_40l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_40l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_40l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_40l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_40l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_40l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_40l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_40l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_40l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_40l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_40l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_40l\_ p{margin:0;}#chatgpt-mermaid-\_r_40l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_40l\_ .label text,#chatgpt-mermaid-\_r_40l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40l\_ .node rect,#chatgpt-mermaid-\_r_40l\_ .node circle,#chatgpt-mermaid-\_r_40l\_ .node ellipse,#chatgpt-mermaid-\_r_40l\_ .node polygon,#chatgpt-mermaid-\_r_40l\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_40l\_ .rough-node .label text,#chatgpt-mermaid-\_r_40l\_ .node .label text,#chatgpt-mermaid-\_r_40l\_ .image-shape .label,#chatgpt-mermaid-\_r_40l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_40l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_40l\_ .rough-node .label,#chatgpt-mermaid-\_r_40l\_ .node .label,#chatgpt-mermaid-\_r_40l\_ .image-shape .label,#chatgpt-mermaid-\_r_40l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_40l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_40l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_40l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_40l\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_40l\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_40l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_40l\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_40l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_40l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_40l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_40l\_ .icon-shape,#chatgpt-mermaid-\_r_40l\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_40l\_ .icon-shape p,#chatgpt-mermaid-\_r_40l\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_40l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_40l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_40l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_40l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_40l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_40l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_40l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_40l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_40l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_40l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_40l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_40l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_40l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_40l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_40l\_ .node rect,#chatgpt-mermaid-\_r_40l\_ .node circle,#chatgpt-mermaid-\_r_40l\_ .node ellipse,#chatgpt-mermaid-\_r_40l\_ .node polygon,#chatgpt-mermaid-\_r_40l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_40l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_40l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_40l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_40l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CustomersAccountsTransactionsBranchesLedger EntriesRisk Profilescustomer_idaccount_idbranch_idtransaction_idcustomer_id

This is a join graph.

Vertices represent relation instances, while edges represent join relationships.

A connected join between customers and accounts is typically more useful than directly combining branches and risk profiles without a corresponding predicate.

Graph-aware search can reduce unnecessary Cartesian-product alternatives.

More complicated predicates referencing several relations may require a hypergraph rather than an ordinary binary-edge graph.

## **6.4 Dynamic programming principle**

Dynamic programming solves subproblems once and reuses their results.

Let:

\\[ Best(S,\phi) \\]

represent the cheapest physical plan found for relation subset \\(S\\), satisfying physical property requirement \\(\phi\\).

The base case:

\\[ Best(\\{R\\},\phi) = \min\_{a\in AccessPaths(R)} C(a,\phi) \\]

For a binary join:

\\[ Best(S,\phi) = \min\_{\substack{L\cup R=S\\\L\cap R=\varnothing}} \left[ C\_{\text{join}} ( Best(L,\phi_L), Best(R,\phi_R) ) +C\_{\text{enforce}} \right] \\]

The optimizer considers join implementations and the child properties each implementation requires.

Expensive repeated calculations are replaced by memoized optimization results.

## **6.5 Selinger-style bottom-up enumeration**

A classical dynamic-programming strategy constructs increasingly large relation subsets.

\#chatgpt-mermaid-\_r_40m\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_40m\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_40m\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_40m\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_40m\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40m\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_40m\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_40m\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_40m\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_40m\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_40m\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_40m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40m\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40m\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_40m\_ p{margin:0;}#chatgpt-mermaid-\_r_40m\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40m\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40m\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40m\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_40m\_ .label text,#chatgpt-mermaid-\_r_40m\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40m\_ .node rect,#chatgpt-mermaid-\_r_40m\_ .node circle,#chatgpt-mermaid-\_r_40m\_ .node ellipse,#chatgpt-mermaid-\_r_40m\_ .node polygon,#chatgpt-mermaid-\_r_40m\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_40m\_ .rough-node .label text,#chatgpt-mermaid-\_r_40m\_ .node .label text,#chatgpt-mermaid-\_r_40m\_ .image-shape .label,#chatgpt-mermaid-\_r_40m\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_40m\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_40m\_ .rough-node .label,#chatgpt-mermaid-\_r_40m\_ .node .label,#chatgpt-mermaid-\_r_40m\_ .image-shape .label,#chatgpt-mermaid-\_r_40m\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_40m\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_40m\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40m\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40m\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_40m\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_40m\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_40m\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_40m\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_40m\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_40m\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_40m\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40m\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40m\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_40m\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_40m\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_40m\_ .icon-shape,#chatgpt-mermaid-\_r_40m\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_40m\_ .icon-shape p,#chatgpt-mermaid-\_r_40m\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_40m\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_40m\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_40m\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_40m\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_40m\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_40m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_40m\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_40m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_40m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40m\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_40m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_40m\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_40m\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_40m\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_40m\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_40m\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_40m\_ .node rect,#chatgpt-mermaid-\_r_40m\_ .node circle,#chatgpt-mermaid-\_r_40m\_ .node ellipse,#chatgpt-mermaid-\_r_40m\_ .node polygon,#chatgpt-mermaid-\_r_40m\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_40m\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_40m\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_40m\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_40m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_40m\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}AABBACCBCABC

Algorithm:

```
for relation in relations:    save_best_access_paths(relation)for size in range(2, n + 1):    for subset in subsets_of_size(size):        for left, right in legal_splits(subset):            for left_plan in memo[left]:                for right_plan in memo[right]:                    for algorithm in algorithms:                        candidate = implement_join(                            left_plan,                            right_plan,                            algorithm                        )                        keep_if_not_dominated(candidate)return cheapest_valid_final_plan()
```

A strictly left-deep variant only needs splits whose newly added input is a single base relation.

## **6.6 Worked example — three-table join enumeration**

Use:

| Relation       | Rows after local filters | Storage rows |
| -------------- | ------------------------ | ------------ |
| Customers C    | 100                      | 1M           |
| Accounts A     | 5M                       | 5M           |
| Transactions T | 50M                      | 50M          |

Foreign-key relationship assumptions:

- Each qualifying customer has five accounts.
- Each account has ten transactions.

Thus:

\\[ |C\bowtie A|=500 \\]

\\[ |A\bowtie T|=50,000,000 \\]

\\[ |C\bowtie A\bowtie T|=5,000 \\]

Use these hypothetical physical costs:

- Selective customer index access: 25.
- Account lookup per customer: 6.
- Transaction lookup per account: 4.
- Full account scan: 75,000.
- Full transaction scan: 500,000.

Plan A:

```
Index Nested Loop
├── Index Nested Loop
│   ├── Customer Index Seek
│   └── Account Index Lookup
└── Transaction Index Lookup
```

\\[ C_A=25+100(6)+500(4)=2625 \\]

Plan B:

```
Hash Join
├── Selected Customers
└── Hash Join
    ├── Accounts Scan
    └── Transactions Scan
```

Even ignoring additional hashing and result-processing costs:

\\[ C_B\ge25+75000+500000=575025 \\]

0200K400K600K800KSelective indexed join orderBroad scans, then join

The optimizer should strongly prefer Plan A under these assumptions.

However, if the customer filter returns hundreds of thousands of customers, repeated index lookups could become more expensive than scans and hashing.

The decision is data- and parameter-dependent.

## **6.7 Greedy enumeration**

A greedy optimizer repeatedly chooses the apparently cheapest next operation.

Example:

```
Choose cheapest starting relation.
Choose cheapest compatible next join.
Repeat until complete.
```

Greedy strategies can reduce optimization time, but a locally cheapest choice may lead to an expensive overall plan.

Consider:

| First join | Immediate cost | Remaining cost | Total |
| ---------- | -------------- | -------------- | ----- |
| A ⋈ B      | 10             | 1,000          | 1,010 |
| B ⋈ C      | 20             | 30             | 50    |

Greedy selection may choose A ⋈ B.

Dynamic programming can retain alternatives that make later stages much cheaper.

## **6.8 Branch-and-bound pruning**

Suppose a complete valid plan has cost 500.

While exploring another plan, its already necessary work has a valid lower bound of 600.

Under a nonnegative additive objective, this alternative cannot outperform the current winner.

\\[ C\_{\text{lower bound}}\ge C\_{\text{incumbent}} \implies\text{prune} \\]

For a cost model involving overlapping work or other non-additive resource dimensions, the lower bound must be derived accordingly.

### **Search complexity**

The number of nonempty relation subsets is:

\\[ 2^n-1 \\]

For unrestricted ordered bipartitions of every subset:

\\[ N\_{\text{splits}}=3^n-2^{n+1}+1 \\]

This follows from assigning every relation to:

1. The left subset.
2. The right subset.
3. Neither subset.

Then excluding empty left and right inputs.

Typical simplified complexity:

| Search strategy                          | Time scale before physical alternatives    |
| ---------------------------------------- | ------------------------------------------ |
| Enumerate ordered left-deep permutations | \\(O(n!)\\)                                |
| Left-deep subset DP                      | \\(O(n2^n)\\)                              |
| Bushy subset DP                          | \\(O(3^n)\\)                               |
| Greedy search                            | Much smaller, strategy-dependent           |
| Genetic or randomized search             | Depends on population and iteration budget |

The space required by simple subset memoization is on the order of \\(2^n\\). Multiple physical properties and retained alternatives multiply the actual cost.

# **7. Volcano optimizer framework**

## **7.1 Volcano execution is not Volcano optimization**

In Lesson 25, we used the Volcano iterator execution model:

```
Open → Next → Close
```

Volcano also refers to an influential query optimizer generator.

The distinction matters:

| Volcano executor concept | Volcano optimizer concept             |
| ------------------------ | ------------------------------------- |
| Produces rows            | Produces physical plans               |
| Parent pulls input       | Search explores candidate expressions |
| Runtime state            | Optimization state                    |
| Iterator dispatch        | Rule application and cost evaluation  |
| Execution workspace      | Memoization and search state          |

## **7.2 Volcano optimizer architecture**

The Volcano optimizer generator helped establish an extensible design based on logical and physical operators, transformation rules, implementation rules and cost-based memoized search.

### **Conceptual Volcano optimizer**

Historically, the Volcano search strategy separated logical exploration from physical optimization. The subsequent Cascades framework refined this approach by interleaving relevant exploration with optimization tasks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://15721.courses.cs.cmu.edu\&sz=32)

15721.courses.cs.cmu.edu+1



## **7.3 Optimization goal**

A conceptual optimization goal contains:

```
OptimizationGoal(    group=3,    required_order=("account_id",),    required_distribution="single",    upper_cost_bound=10000)
```

The optimizer answers:

> Find an implementation of this logical result that satisfies the required physical properties within the given cost constraint.

An implementation that is cheapest for one goal might be inappropriate for another.

## **7.4 Top-down optimization**

A simplified top-down optimizer:

```
def optimize_group(group, required, budget):    cached = lookup_memo(group, required)    if cached_is_valid(cached, budget):        return cached    best = None    for expression in group.expressions:        for implementation in implement(expression):            child_requirements = (                implementation.required_properties(                    required                )            )            children = []            for child_group, properties in child_requirements:                child = optimize_group(                    child_group,                    properties,                    updated_budget                )                children.append(child)            candidate = cost(                implementation,                children            )
```

This is conceptual pseudocode. A complete implementation must address feasibility, cost bounds, rule scheduling, duplicate states, exploration completeness and cyclic dependencies.

## **7.5 Why top-down property-driven search is powerful**

Suppose the query root requires ordered output.

A top-down optimizer can ask child groups for:

- Ordered plans suitable for Merge Join.
- Unordered plans suitable for Hash Join.
- Index-access plans delivering the requested keys.
- Plans with additional Sort enforcers.

It does not have to optimize every child without understanding how its results will be used.

This is the connection between required properties and physical plan search.

# **8. Cascades framework and memo structures**

## **8.1 Memo as the optimizer's central data structure**

A memo represents many equivalent expressions without storing a complete duplicated tree for each alternative.

It contains:

- Equivalence groups.
- Logical group expressions.
- Physical group expressions.
- Child references to other groups.
- Logical properties.
- Optimization contexts.
- Best physical implementations for relevant requirements.
- Exploration and rule-application state.

Goetz Graefe's Cascades work extends the earlier optimizer-generator approach with a task-based system, memoization, extensible rules and property enforcers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.sigmod.org\&sz=32)

sigmod.org



## **8.2 Equivalence groups**

Consider:

```
G1 = Customers
G2 = Accounts
G3 = Transactions
```

An equivalence group for joining customers and accounts may contain:

```
G4:
    InnerJoin(G1, G2)
    InnerJoin(G2, G1)
```

Both expressions produce the same logical result, with appropriate output mapping.

The physical alternatives might include:

```
G4:
    NestedLoop(G1, G2)
    IndexNestedLoop(G1, G2)
    HashJoin(G1, G2)
    HashJoin(G2, G1)
    MergeJoin(G1, G2)
```

The group represents what must be produced, while its expressions describe possible ways to produce it.

## **8.3 Internal memo diagram**

### **Memo sharing across equivalent query trees**

Different logical and physical expressions reference shared child groups instead of duplicating every subtree. Some physical expressions and edges are omitted for clarity.

## **8.4 Group expressions versus groups**

A group expression might be represented as:

```
GroupExpression(    operator="Join",    children=(1, 2),    predicate="C.customer_id = A.customer_id")
```

The equivalence group holds one or more expressions:

```
Group(    id=4,    expressions=[        Join(1, 2),        Join(2, 1),        HashJoin(1, 2),        MergeJoin(1, 2)    ])
```

Importantly, production optimizers cannot identify every logical group merely by its relation set.

Two expressions over the same relations may differ in:

- Filters.
- Aggregation.
- Projection.
- Outer join semantics.
- Correlation.
- Duplicate elimination.
- Windowing.
- Limit and ordering semantics.

For a restricted inner-join enumeration problem, where all predicates and output columns are fixed, relation subsets can serve as useful equivalence group identifiers.

We will use that restricted representation in MiniDB v0.6.

## **8.5 Logical properties**

Logical properties describe the semantics of a group independently of a chosen physical implementation.

Examples:

```
Output schema
Candidate keys
Functional dependencies
Nullable attributes
Cardinality estimates
Column distinct-value estimates
Known restrictions
```

If the group logically guarantees unique `account_id`, an implementation can sometimes exploit that guarantee.

Physical properties are separate:

```
Output order
Distribution
Rewindability
Execution mode
```

A relation may be logically unique without being physically sorted.

## **8.6 Property-specific winners**

Suppose group G4 contains three alternatives.

| Expression        | Cost  | Delivered ordering |
| ----------------- | ----- | ------------------ |
| Hash Join         | 900   | None               |
| Merge Join        | 1,000 | Customer ID        |
| Index Nested Loop | 1,100 | Account ID         |

The memo may store:

```
Best(G4, no order)       → Hash Join
Best(G4, customer order) → Merge Join
Best(G4, account order)  → Index Nested Loop
```

These entries illustrate optimization contexts, not three different logical results.

### **Explore a memo group's optimization contexts**

Required output order

No ordering requirement

Ordered by customer ID

Ordered by account ID

**Hash Join**\


Winner



Base cost 900 · Sort enforcement 0

900

**Merge Join**\


Base cost 1,000 · Sort enforcement 0

1,000

**Index Nested Loop**\


Base cost 1,100 · Sort enforcement 0

1,100

Changing the required property changes the lowest-cost physical expression.

## **8.7 Cascades optimization tasks**

A conceptual task-based Cascades architecture includes operations such as:

```
OptimizeGroup
    ├── OptimizeExpression
    │   ├── ApplyRule
    │   └── OptimizeInputs
    └── ExploreGroup
        └── ExploreExpression
            └── ApplyRule
```

The tasks coordinate:

1. Exploring new logical expressions.
2. Applying physical implementation rules.
3. Optimizing children for required properties.
4. Evaluating cost.
5. Updating winners.
6. Pruning infeasible or expensive candidates.

Unlike the original Volcano strategy's distinct exploration and optimization phases, Cascades can explore relevant parts of the logical space during optimization.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://15721.courses.cs.cmu.edu\&sz=32)

15721.courses.cs.cmu.edu



## **8.8 Rule scheduling**

A complex optimizer can prioritize rules based on factors such as:

- Expected usefulness.
- Promise of cost improvement.
- Required physical properties.
- Previously explored expressions.
- Current incumbent plan.
- Remaining search budget.

For example:

```
1. Push selective predicates.
2. Explore relevant join transformations.
3. Generate obvious index access paths.
4. Establish an initial feasible plan.
5. Investigate cheaper join alternatives.
6. Enforce required output properties.
7. Stop when search budget is exhausted.
```

The exact ordering is architecture-specific. Cascades is a general framework, not one fixed rule sequence shared by every optimizer.

## **8.9 Volcano versus Cascades versus bottom-up subset DP**

| Dimension                       | Volcano optimizer         | Cascades                      | Subset DP                                        |
| ------------------------------- | ------------------------- | ----------------------------- | ------------------------------------------------ |
| Search style                    | Property-driven, memoized | Task-based, property-driven   | Bottom-up                                        |
| Logical exploration             | Historically separated    | Interleaved with optimization | Enumerates subsets                               |
| Rule extensibility              | Strong                    | Strong                        | Depends on implementation                        |
| Equivalence classes             | Yes                       | Memo groups                   | Relation-subset groups in simple implementations |
| Physical properties             | Supported                 | Supported                     | Must be represented explicitly                   |
| Search pruning                  | Supported                 | Supported                     | Dominance and optional bounds                    |
| Ease of teaching implementation | Moderate                  | Complex                       | Excellent starting point                         |

**MiniDB v0.6 will combine bottom-up join enumeration with a Cascades-inspired property-aware memo.**

It will not claim to implement the full Cascades exploration engine.

# **9. Production query optimizer internals**

## **9.1 SQL Server optimizer architecture**

SQL Server uses a cost-based query optimizer that consumes query expressions, schema metadata and statistics, and produces a physical execution plan. It limits exploration for complex statements rather than exhaustively evaluating every possible combination.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



\#chatgpt-mermaid-\_r_435\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_435\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_435\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_435\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_435\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_435\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_435\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_435\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_435\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_435\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_435\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_435\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_435\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_435\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_435\_ p{margin:0;}#chatgpt-mermaid-\_r_435\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_435\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_435\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_435\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_435\_ .label text,#chatgpt-mermaid-\_r_435\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_435\_ .node rect,#chatgpt-mermaid-\_r_435\_ .node circle,#chatgpt-mermaid-\_r_435\_ .node ellipse,#chatgpt-mermaid-\_r_435\_ .node polygon,#chatgpt-mermaid-\_r_435\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_435\_ .rough-node .label text,#chatgpt-mermaid-\_r_435\_ .node .label text,#chatgpt-mermaid-\_r_435\_ .image-shape .label,#chatgpt-mermaid-\_r_435\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_435\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_435\_ .rough-node .label,#chatgpt-mermaid-\_r_435\_ .node .label,#chatgpt-mermaid-\_r_435\_ .image-shape .label,#chatgpt-mermaid-\_r_435\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_435\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_435\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_435\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_435\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_435\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_435\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_435\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_435\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_435\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_435\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_435\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_435\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_435\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_435\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_435\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_435\_ .icon-shape,#chatgpt-mermaid-\_r_435\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_435\_ .icon-shape p,#chatgpt-mermaid-\_r_435\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_435\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_435\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_435\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_435\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_435\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_435\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_435\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_435\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_435\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_435\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_435\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_435\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_435\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_435\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_435\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_435\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_435\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_435\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_435\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_435\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_435\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_435\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_435\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_435\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_435\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_435\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_435\_ .node rect,#chatgpt-mermaid-\_r_435\_ .node circle,#chatgpt-mermaid-\_r_435\_ .node ellipse,#chatgpt-mermaid-\_r_435\_ .node polygon,#chatgpt-mermaid-\_r_435\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_435\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_435\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_435\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_435\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_435\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}T-SQLParserAlgebrizer and bindingLogical query representationSimplification and earlytransformationsTrivial plan possible?Plan validationCost-based optimizationStatistics and cardinalityestimationSchema indexes constraintsCost modelSearch and physicalalternativesBest acceptable plan foundCache and executionExecution engineYesNo

This diagram is a conceptual representation of the documented architecture, not an exact description of every proprietary internal stage.

SQL Server's optimizer is historically associated with the Volcano and Cascades family. Current implementation details are proprietary and cannot be assumed to match the original academic designs exactly.

## **9.2 Simplification and trivial plans**

Consider:

```
SELECT account_id
FROM accounts
WHERE account_id = 10001;
```

If an appropriate unique index exists and no other complex operations are required, an obvious access strategy may be identified without extensive search.

Inspect the statement optimization level in Showplan XML:

```
<StmtSimple StatementOptmLevel="TRIVIAL">
    ...
</StmtSimple>
```

A more complex statement may expose:

```
<StmtSimple StatementOptmLevel="FULL">
    ...
</StmtSimple>
```

`FULL` does not mean every possible plan was enumerated.

## **9.3 SQL Server search phases and early termination**

SQL Server exposes optimizer-related counters, including names associated with trivial plans, search stages and optimization termination. Microsoft identifies several such counters as internal-only; their precise interpretation should not be treated as a stable public contract.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Diagnostic query:

```
SELECT
    counter,
    occurrence,
    value
FROM sys.dm_exec_query_optimizer_info
WHERE counter IN (
    'optimizations',
    'elapsed time',
    'final cost',
    'trivial plan',
    'search 0',
    'search 1',
    'search 2',
    'timeout',
    'memory limit exceeded'
);
```

These are cumulative server-level statistics, not per-query traces.

For reliable interpretation:

1. Capture a baseline.
2. Run a controlled workload.
3. Capture the subsequent state.
4. Determine the changes in supported counters.
5. Correlate with query-specific compile times and execution plans.

Appropriate server permissions are required.

### **Optimizer timeout**

An actual plan may contain:

```
StatementOptmEarlyAbortReason="TimeOut"
```

This is not the same as a client command timeout.

SQL Server's optimizer timeout refers to exhausting an internal optimization task budget before completing intended exploration. The engine can still select and execute the best plan found so far.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Other early termination indicators may include:

```
GoodEnoughPlanFound
MemoryLimitExceeded
```

Their presence alone does not establish a query performance problem.

## **9.4 SQL Server cardinality estimator integration**

Important optimizer inputs:

- Column and index statistics.
- Histograms.
- Density information.
- Constraints.
- Distinctness and uniqueness information.
- Compiled parameter values, where applicable.
- Database compatibility settings.
- Cardinality estimator version.

Inspect catalog statistics:

```
SELECT
    s.name,
    s.auto_created,
    s.user_created,
    sp.last_updated,
    sp.rows,
    sp.rows_sampled,
    sp.modification_counter
FROM sys.stats AS s
CROSS APPLY sys.dm_db_stats_properties(
    s.object_id,
    s.stats_id
) AS sp
WHERE s.object_id = OBJECT_ID('dbo.accounts');
```

Inspect a specific statistic:

```
DBCC SHOW_STATISTICS (
    'dbo.accounts',
    'ix_accounts_customer'
);
```

The statistics object must exist under that name.

An incorrect estimate can affect not just the immediate access operator but also every subsequent cost decision.

## **9.5 Estimated versus actual Showplan XML**

A representative conceptual fragment:

```
<StmtSimple
    StatementOptmLevel="FULL"
    StatementSubTreeCost="18.42">

    <QueryPlan
        CachedPlanSize="80"
        CompileTime="12"
        CompileCPU="10"
        CompileMemory="1024">

        <RelOp
            NodeId="3"
            PhysicalOp="Nested Loops"
            LogicalOp="Inner Join"
            EstimateRows="100">

            <!-- Runtime counters and child operators -->

        </RelOp>

    </QueryPlan>
</StmtSimple>
```

The numeric values are illustrative.

### **Fields to investigate**

| Property                            | Optimizer relevance                            |
| ----------------------------------- | ---------------------------------------------- |
| `StatementOptmLevel`                | Optimization path                              |
| `StatementOptmEarlyAbortReason`     | Search termination                             |
| `StatementSubTreeCost`              | Estimated plan cost                            |
| `EstimateRows`                      | Cardinality prediction                         |
| `EstimatedTotalSubtreeCost`         | Estimated subtree cost                         |
| `CompileTime`                       | Compilation duration                           |
| `CompileCPU`                        | CPU consumed during compilation                |
| `CompileMemory`                     | Compilation memory                             |
| `CardinalityEstimationModelVersion` | Estimator version                              |
| Parameter list                      | Compiled and runtime parameters, when recorded |
| Statistics usage                    | Statistics involved, when surfaced             |

Do not interpret `EstimateRows` as the actual number of rows processed.

## **9.6 SQL Server optimizer feedback and plan reuse**

Modern SQL Server versions contain features that can mitigate certain issues associated with mistaken estimates and plan reuse.

Examples include:

- Parameter Sensitive Plan optimization.
- Optional Parameter Plan Optimization in supported SQL Server 2025 configurations.
- Cardinality Estimation feedback.
- Memory Grant Feedback.
- Adaptive Join.
- Query Store plan forcing and hints.

These mechanisms have version, compatibility-level and configuration requirements.

They do not replace the original optimizer search. They enhance particular planning or execution decisions under supported conditions.

A cached plan can be optimal for the parameter distribution that produced it and poor for a substantially different distribution.

We will examine deeper statistical reasons in Lesson 27.

## **9.7 PostgreSQL planner architecture**

PostgreSQL is especially useful for learning optimizer implementation because its source code is available.

The PostgreSQL 18 planner generates lightweight candidate paths, compares them and expands the selected path into a full execution plan. It uses near-exhaustive join search for suitable queries and a genetic optimizer for larger join problems.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



\#chatgpt-mermaid-\_r_44i\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_44i\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_44i\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_44i\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_44i\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_44i\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_44i\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_44i\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_44i\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_44i\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_44i\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_44i\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_44i\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_44i\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_44i\_ p{margin:0;}#chatgpt-mermaid-\_r_44i\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_44i\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_44i\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_44i\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_44i\_ .label text,#chatgpt-mermaid-\_r_44i\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_44i\_ .node rect,#chatgpt-mermaid-\_r_44i\_ .node circle,#chatgpt-mermaid-\_r_44i\_ .node ellipse,#chatgpt-mermaid-\_r_44i\_ .node polygon,#chatgpt-mermaid-\_r_44i\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_44i\_ .rough-node .label text,#chatgpt-mermaid-\_r_44i\_ .node .label text,#chatgpt-mermaid-\_r_44i\_ .image-shape .label,#chatgpt-mermaid-\_r_44i\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_44i\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_44i\_ .rough-node .label,#chatgpt-mermaid-\_r_44i\_ .node .label,#chatgpt-mermaid-\_r_44i\_ .image-shape .label,#chatgpt-mermaid-\_r_44i\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_44i\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_44i\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_44i\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_44i\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_44i\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_44i\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_44i\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_44i\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_44i\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_44i\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_44i\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_44i\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_44i\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_44i\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_44i\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_44i\_ .icon-shape,#chatgpt-mermaid-\_r_44i\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_44i\_ .icon-shape p,#chatgpt-mermaid-\_r_44i\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_44i\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_44i\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_44i\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_44i\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_44i\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_44i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_44i\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_44i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_44i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_44i\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_44i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_44i\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_44i\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_44i\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_44i\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_44i\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_44i\_ .node rect,#chatgpt-mermaid-\_r_44i\_ .node circle,#chatgpt-mermaid-\_r_44i\_ .node ellipse,#chatgpt-mermaid-\_r_44i\_ .node polygon,#chatgpt-mermaid-\_r_44i\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_44i\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_44i\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_44i\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_44i\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_44i\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Parsed queryQuery rewritePlannerBase-relation pathsJoin searchJoin relation pathsUpper relation planningSelect cheapest suitablepathCreate executable plan treeExecutorCatalog statisticsPath cost functionsPathkeys andparameterization

### **Important internal structures**

| Structure          | Purpose                                                  |
| ------------------ | -------------------------------------------------------- |
| `PlannerInfo`      | Planning context for a query level                       |
| `RelOptInfo`       | Base or joined relation optimization state               |
| `Path`             | Candidate implementation                                 |
| `IndexPath`        | Index-based access path                                  |
| `NestPath`         | Nested Loop candidate                                    |
| `HashPath`         | Hash Join candidate                                      |
| `MergePath`        | Merge Join candidate                                     |
| `ParamPathInfo`    | Parameterized-path metadata                              |
| `PathKey`          | Ordering requirement or guarantee                        |
| `EquivalenceClass` | Equivalent expressions for applicable equality reasoning |
| `Plan`             | Final executable plan representation                     |

PostgreSQL's `EquivalenceClass` structure for expression equality and ordering is not identical to a Cascades memo equivalence group for entire equivalent relational expressions.

## **9.8 PostgreSQL source-code investigation**

Explore the PostgreSQL 18 source tree.

| Source file                               | Engineering topic                 |
| ----------------------------------------- | --------------------------------- |
| `src/backend/optimizer/plan/planner.c`    | Planning entry points             |
| `src/backend/optimizer/path/allpaths.c`   | Path construction                 |
| `src/backend/optimizer/path/joinrels.c`   | Join relation construction        |
| `src/backend/optimizer/path/joinpath.c`   | Join algorithm paths              |
| `src/backend/optimizer/path/indxpath.c`   | Index path construction           |
| `src/backend/optimizer/path/costsize.c`   | Cardinality and costing functions |
| `src/backend/optimizer/path/equivclass.c` | Expression equivalence            |
| `src/backend/optimizer/path/pathkeys.c`   | Ordering properties               |
| `src/backend/optimizer/util/pathnode.c`   | Path construction and management  |
| `src/backend/optimizer/plan/createplan.c` | Convert selected paths into plans |
| `src/backend/optimizer/geqo/`             | Genetic Query Optimizer           |

Start with the [PostgreSQL optimizer source directory and README](https://github.com/postgres/postgres/tree/REL_18_STABLE/src/backend/optimizer?utm_source=chatgpt.com).

### **Important path information**

Conceptually:

```
Path {
    rows;
    startup_cost;
    total_cost;
    pathkeys;
    parallel_properties;
    parameterization;
}
```

This is intentionally simplified rather than a verbatim C structure declaration.

PostgreSQL retains alternative paths as needed for costing, ordering, parameterization and other planning requirements.

## **9.9 PostgreSQL cost model**

Inspect:

```
SHOW seq_page_cost;
SHOW random_page_cost;
SHOW cpu_tuple_cost;
SHOW cpu_index_tuple_cost;
SHOW cpu_operator_cost;
SHOW effective_cache_size;
SHOW parallel_setup_cost;
SHOW parallel_tuple_cost;
```

Typical default values for selected PostgreSQL cost parameters are:

| Setting                | Default cost units |
| ---------------------- | ------------------ |
| `seq_page_cost`        | 1.0                |
| `random_page_cost`     | 4.0                |
| `cpu_tuple_cost`       | 0.01               |
| `cpu_index_tuple_cost` | 0.005              |
| `cpu_operator_cost`    | 0.0025             |

The actual values may be changed by configuration.

For a simplified sequential scan of 1 million tuples on 20,000 pages, ignoring qualification and target-list costs:

\\[ C=20000(1.0)+1000000(0.01)=30000 \\]

`effective_cache_size` influences planner assumptions about caching. It does not allocate that amount of memory.

## **9.10 PostgreSQL Genetic Query Optimizer — GEQO**

PostgreSQL 18 uses GEQO when enabled and the query reaches the relevant configured relation threshold. The default `geqo_threshold` is 12.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



```
SHOW geqo;
SHOW geqo_threshold;
SHOW geqo_effort;
SHOW geqo_seed;
```

A candidate join order may be encoded as a chromosome:

```
[4, 1, 3, 2, 6, 5]
```

Conceptual genetic search:

\#chatgpt-mermaid-\_r_456\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_456\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_456\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_456\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_456\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_456\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_456\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_456\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_456\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_456\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_456\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_456\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_456\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_456\_ p{margin:0;}#chatgpt-mermaid-\_r_456\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_456\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_456\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_456\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_456\_ .label text,#chatgpt-mermaid-\_r_456\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_456\_ .node rect,#chatgpt-mermaid-\_r_456\_ .node circle,#chatgpt-mermaid-\_r_456\_ .node ellipse,#chatgpt-mermaid-\_r_456\_ .node polygon,#chatgpt-mermaid-\_r_456\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .rough-node .label text,#chatgpt-mermaid-\_r_456\_ .node .label text,#chatgpt-mermaid-\_r_456\_ .image-shape .label,#chatgpt-mermaid-\_r_456\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_456\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .rough-node .label,#chatgpt-mermaid-\_r_456\_ .node .label,#chatgpt-mermaid-\_r_456\_ .image-shape .label,#chatgpt-mermaid-\_r_456\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_456\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_456\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_456\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_456\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_456\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_456\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_456\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_456\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_456\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_456\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_456\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_456\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_456\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_456\_ .icon-shape,#chatgpt-mermaid-\_r_456\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_456\_ .icon-shape p,#chatgpt-mermaid-\_r_456\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_456\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_456\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_456\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_456\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_456\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_456\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_456\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_456\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_456\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_456\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_456\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_456\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_456\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_456\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_456\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .node rect,#chatgpt-mermaid-\_r_456\_ .node circle,#chatgpt-mermaid-\_r_456\_ .node ellipse,#chatgpt-mermaid-\_r_456\_ .node polygon,#chatgpt-mermaid-\_r_456\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_456\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_456\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_456\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_456\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Initial population of joinsequencesEvaluate candidate costsSelect parent sequencesGenerate new sequencesEvaluate replacementsSearch budget reached?Best discovered sequenceGenerate suitable physicalplanNoYes

GEQO avoids exhaustive enumeration by exploring a selected population of join orders. It then works with the standard planning machinery to cost appropriate physical paths.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



Trade-offs:

- Reduced planning duration for large joins.
- Potentially less optimal join orders.
- Dependence on population search and cost estimation.
- Possible sensitivity to search settings and seed.

## **9.11 MySQL 8.4 optimizer architecture**

In MySQL, the server layer performs query planning, while InnoDB supplies storage access methods and associated statistics and cost information.

\#chatgpt-mermaid-\_r_457\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_457\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_457\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_457\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_457\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_457\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_457\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_457\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_457\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_457\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_457\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_457\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_457\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_457\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_457\_ p{margin:0;}#chatgpt-mermaid-\_r_457\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_457\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_457\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_457\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_457\_ .label text,#chatgpt-mermaid-\_r_457\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_457\_ .node rect,#chatgpt-mermaid-\_r_457\_ .node circle,#chatgpt-mermaid-\_r_457\_ .node ellipse,#chatgpt-mermaid-\_r_457\_ .node polygon,#chatgpt-mermaid-\_r_457\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_457\_ .rough-node .label text,#chatgpt-mermaid-\_r_457\_ .node .label text,#chatgpt-mermaid-\_r_457\_ .image-shape .label,#chatgpt-mermaid-\_r_457\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_457\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_457\_ .rough-node .label,#chatgpt-mermaid-\_r_457\_ .node .label,#chatgpt-mermaid-\_r_457\_ .image-shape .label,#chatgpt-mermaid-\_r_457\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_457\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_457\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_457\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_457\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_457\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_457\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_457\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_457\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_457\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_457\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_457\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_457\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_457\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_457\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_457\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_457\_ .icon-shape,#chatgpt-mermaid-\_r_457\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_457\_ .icon-shape p,#chatgpt-mermaid-\_r_457\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_457\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_457\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_457\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_457\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_457\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_457\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_457\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_457\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_457\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_457\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_457\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_457\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_457\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_457\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_457\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_457\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_457\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_457\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_457\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_457\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_457\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_457\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_457\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_457\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_457\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_457\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_457\_ .node rect,#chatgpt-mermaid-\_r_457\_ .node circle,#chatgpt-mermaid-\_r_457\_ .node ellipse,#chatgpt-mermaid-\_r_457\_ .node polygon,#chatgpt-mermaid-\_r_457\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_457\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_457\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_457\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_457\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_457\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL queryParse and resolveQuery simplificationPredicate and range analysisJoin order searchAccess path selectionOrdering grouping andmaterializationFinalize execution planIterator executorStorage engine handlerInnoDB

For the conventional MySQL 8.4 optimizer, join-order exploration uses a prefix-oriented search strategy with configurable search depth and pruning heuristics.

```
SHOW VARIABLES LIKE 'optimizer_search_depth';
SHOW VARIABLES LIKE 'optimizer_prune_level';
SHOW VARIABLES LIKE 'optimizer_switch';
```

Reducing search depth or enabling pruning can reduce compilation time, but may exclude better alternatives.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **9.12 MySQL optimizer cost model**

MySQL exposes cost-model configuration through:

```
SELECT *
FROM mysql.server_cost;
```

```
SELECT *
FROM mysql.engine_cost;
```

These system tables contain configurable estimates supplementing built-in cost constants. They distinguish applicable server-side operation costs and storage-engine costs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



Examples of concepts represented in the cost model include:

- Row evaluation.
- Key comparison.
- Temporary table processing.
- Memory block reads.
- Storage block reads.

The numeric costs are not directly comparable with SQL Server estimated costs or PostgreSQL planner costs.

Do not change these system tables as a routine query-tuning technique without workload-wide validation.

## **9.13 MySQL hypergraph optimizer source investigation**

The MySQL 8.4 source documentation includes a hypergraph-based join optimizer.

Relevant source areas:

```
sql/join_optimizer/join_optimizer.cc
sql/join_optimizer/join_optimizer.h
sql/join_optimizer/access_path.h
sql/join_optimizer/cost_model.cc
sql/join_optimizer/make_join_hypergraph.cc
sql/join_optimizer/subgraph_enumeration.h
```

Conceptual process:

```
Query block
→ Join hypergraph
→ Enumerate legal connected subplans
→ Generate and cost access paths
→ Retain competitive alternatives
→ Finalize physical plan
```

The source documentation identifies `FindBestQueryPlan()` as the primary entry point for this hypergraph framework. It distinguishes the implementation from the older prefix-based join optimizer.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



**Version qualification:** the presence of hypergraph optimizer code in the MySQL 8.4 source tree does not mean that every standard MySQL 8.4 installation uses it or exposes it for general production use. Our MySQL laboratory examples use the documented conventional optimizer interfaces.

## **9.14 MySQL optimizer trace**

MySQL provides a particularly valuable diagnostic capability: tracing selected decisions made during optimization.

```
SET SESSION optimizer_trace = 'enabled=on';

EXPLAIN
SELECT
    a.account_id,
    t.amount
FROM accounts AS a
JOIN transactions AS t
    ON t.account_id = a.account_id
WHERE a.customer_id = 101;
```

Then:

```
SELECT
    QUERY,
    TRACE,
    MISSING_BYTES_BEYOND_MAX_MEM_SIZE,
    INSUFFICIENT_PRIVILEGES
FROM INFORMATION_SCHEMA.OPTIMIZER_TRACE;
```

Disable tracing afterward:

```
SET SESSION optimizer_trace = 'enabled=off';
```

Areas commonly worth investigating include:

- Condition processing.
- Range analysis.
- Candidate row estimates.
- Ref and range access alternatives.
- Considered join sequences.
- Chosen and rejected execution alternatives.
- Cost estimates.

The precise JSON trace structure is subject to version changes. Check the truncation field before interpreting a trace as complete.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com



## **9.15 Cross-engine optimizer comparison**

| Dimension            | SQL Server                                 | PostgreSQL 18                     | MySQL 8.4                                    |
| -------------------- | ------------------------------------------ | --------------------------------- | -------------------------------------------- |
| Core strategy        | Cost-based search with rules               | Path-based cost optimization      | Cost-based access and join search            |
| Join search          | Proprietary, historically Cascades-related | Near-exhaustive search and GEQO   | Conventional prefix-based search and pruning |
| Interesting orders   | Yes                                        | Pathkeys                          | Ordering-aware optimization                  |
| Parameterized paths  | Yes                                        | Explicit parameterized paths      | Dependent access and index lookups           |
| Extensibility        | Proprietary internals                      | Open-source planner               | Open-source server optimizer                 |
| Cost configuration   | Primarily internal                         | Configurable planner costs        | Cost-model tables and settings               |
| Search observability | Showplan and optimizer DMV                 | Planning time and plan properties | Optimizer trace                              |
| Join order influence | `FORCE ORDER`                              | Join collapse settings            | `STRAIGHT_JOIN` and hints                    |
| Plan costing         | Internal units                             | Planner cost units                | Optimizer cost units                         |

All three optimize equivalent relational results, but their internal state representations and exposed controls are different.

# **10. Execution plan correlation and optimizer failure analysis**

## **10.1 Trace the optimizer's reasoning backward**

When an execution plan performs poorly, do not immediately conclude that the physical operator is defective.

Investigate the entire decision chain.

### **From unexpected runtime to optimizer root cause**

1. Identify the expensive operator using actual runtime evidence.
2. Compare actual and estimated input and output cardinalities.
3. Determine why the optimizer selected its algorithm and access path.
4. Check whether required properties and available indexes restricted the alternatives.
5. Determine whether the search was limited, the costing was inaccurate or the plan was reused for different parameters.
6. Validate a targeted improvement with equivalent results and representative workload conditions.

## **10.2 Case A — Cardinality error changes join selection**

Suppose:

```
Nested Loop
├── Accounts
│   Estimated rows: 100
│   Actual rows:    100,000
└── Transaction Index Lookup
    Actual executions: 100,000
```

Estimated repeated inner cost, assuming three units per lookup:

\\[ 100(3)=300 \\]

At actual cardinality:

\\[ 100000(3)=300000 \\]

Suppose a scan-based Hash Join costs 50,000 units.

Estimated cost

Cost model using actual rows

080K160K240K320KIndexed Nested LoopHash Join

The optimizer's choice was reasonable for the information it had.

The likely root cause is upstream cardinality estimation, not an inherently bad Nested Loop algorithm.

These figures are illustrative cost-model calculations, not measured execution timings.

## **10.3 Case B — Correct cardinality but wrong cost assumptions**

Suppose the optimizer correctly estimates 10,000 qualifying records.

However:

| Assumed random lookup cost | Modeled index cost |
| -------------------------- | ------------------ |
| 0.5                        | 5,000              |
| 4                          | 40,000             |
| 20                         | 200,000            |

If the storage working set is cached, random lookups may be inexpensive. If pages are repeatedly evicted and storage latency is high, the cost can be much larger.

Possible root causes:

- Storage cost model mismatch.
- Changed hardware or I/O tier.
- Different cache conditions.
- Lookup locality.
- Unmodeled CPU overhead.

Accurate cardinality alone does not guarantee accurate physical cost prediction.

## **10.4 Case C — Missing physical alternative**

Suppose a query requests the ten newest transactions:

```
SELECT transaction_id, amount
FROM transactions
WHERE account_id = 10001
ORDER BY transaction_id DESC;
```

Without an appropriate index, the optimizer may choose:

```
Filter
└── Table Scan

then Sort
```

With:

```
CREATE INDEX ix_tx_account_transaction
ON transactions (
    account_id,
    transaction_id DESC
);
```

The optimizer can consider:

```
Ordered Index Seek
```

and potentially support early termination when a limit is added.

This is not primarily a cardinality problem. The physical design previously failed to provide the desired alternative access path.

## **10.5 Case D — Optimization search limits**

For a query joining 14 tables, the optimizer might:

- Terminate exploration after reaching an internal budget.
- Restrict join reordering.
- Use heuristic or genetic search.
- Retain a satisfactory rather than globally optimal plan.

A forced plan may show that a faster implementation exists. But it does not prove the optimizer's entire search methodology is defective.

Investigate whether the problem is caused by unnecessary joins, complex nested views, broad logical transformations, inaccurate estimates or constrained exploration.

## **10.6 Case E — Cascading estimation errors**

Suppose a plan has consecutive estimates:

| Node                    | Estimated rows | Actual rows | Q-error |
| ----------------------- | -------------- | ----------- | ------- |
| Filtered accounts       | 100            | 1,000       | 10      |
| Accounts ⋈ transactions | 1,000          | 100,000     | 100     |
| Joined ledger entries   | 2,000          | 1,000,000   | 500     |

0×150×300×450×600×Account filterTransaction joinLedger join

The first inaccurate estimate can influence:

- Join order.
- Join algorithm.
- Build-side choice.
- Memory grant.
- Parallelism.
- Sort allocation.
- Intermediate materialization.

The largest visible runtime problem may occur at the last node even when the original cause lies near a leaf.

## **10.7 Automated plan comparison**

Define a basic cross-engine plan fingerprint:

```
{    "operator": "HashJoin",    "logical_operation": "InnerJoin",    "inputs": [        {            "operator": "Scan",            "relation": "accounts"        },        {            "operator": "Scan",            "relation": "transactions"        }    ]}
```

A production plan comparison tool can normalize:

- Engine-specific operator names.
- Object identities.
- Join orientation.
- Predicates.
- Index access paths.
- Execution mode.
- Physical ordering.
- Estimated and actual rows.
- Parallel worker distribution.
- Memory and spill information.

Store separate logical and physical fingerprints. Semantically equivalent join orders may produce different physical fingerprints while remaining equivalent in a normalized logical representation.

Useful performance measures:

\\[ S\_{\text{latency}}= \frac{T\_{\text{baseline}}} {T\_{\text{candidate}}} \\]

\\[ \Delta\_{\text{reads}}= \frac{Reads\_{\text{candidate}}-Reads\_{\text{baseline}}} {Reads\_{\text{baseline}}} \\]

\\[ \Delta\_{\text{CPU}}= \frac{CPU\_{\text{candidate}}-CPU\_{\text{baseline}}} {CPU\_{\text{baseline}}} \\]

These ratios require nonzero denominators and comparable measurement conditions.

## **10.8 Optimizer decision troubleshooting matrix**

| Symptom                                  | Investigate first                                  |
| ---------------------------------------- | -------------------------------------------------- |
| Millions of unexpected lookups           | Outer cardinality and covering index               |
| Hash Join spills                         | Build estimate, width and workspace                |
| Expensive Sort                           | Required ordering and available indexes            |
| Large join result                        | Multiplicity and join predicates                   |
| High compilation time                    | Join graph complexity and optimizer search         |
| Bad plan only for certain parameters     | Parameter sensitivity and data skew                |
| Accurate rows but slow execution         | Physical costing, caching, waits and hardware      |
| Different plans after statistics refresh | Changed distribution and access costs              |
| Different plans after version upgrade    | Compatibility level and optimizer changes          |
| Forced plan faster in one test           | Workload-wide parameter and concurrency validation |

The strongest performance improvements typically come from understanding why a decision was made, rather than permanently forcing a different operator.

# **11. Engineering project — MiniDB v0.6 Query Optimizer**

## **11.1 Implementation deliverable**

## **MiniDB v0.6 optimizer**

optimizer_v06.py

719 lines · Python 3.10+ · Includes planner, execution adapter and correctness laboratories

Python compilation and standalone planner validation passed.

Cost-based join enumeration, property-specific memo and reference result validation passed.

Full integration with the previous persistent runtime awaits your Lesson 25 modules.

I have created the optimizer as a downloadable, executable Python module rather than only providing pseudocode.

The implementation contains an independent reference interpreter for validating the selected plan's relational semantics. The reference interpreter is intentionally not another optimized physical executor.

For physical execution, the module adapts its selected plans to the existing Lesson 25 operators.

## **11.2 MiniDB target architecture**

\#chatgpt-mermaid-\_r_47j\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_47j\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_47j\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_47j\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_47j\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47j\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_47j\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_47j\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_47j\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_47j\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_47j\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_47j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47j\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47j\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_47j\_ p{margin:0;}#chatgpt-mermaid-\_r_47j\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47j\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47j\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47j\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_47j\_ .label text,#chatgpt-mermaid-\_r_47j\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47j\_ .node rect,#chatgpt-mermaid-\_r_47j\_ .node circle,#chatgpt-mermaid-\_r_47j\_ .node ellipse,#chatgpt-mermaid-\_r_47j\_ .node polygon,#chatgpt-mermaid-\_r_47j\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_47j\_ .rough-node .label text,#chatgpt-mermaid-\_r_47j\_ .node .label text,#chatgpt-mermaid-\_r_47j\_ .image-shape .label,#chatgpt-mermaid-\_r_47j\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_47j\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_47j\_ .rough-node .label,#chatgpt-mermaid-\_r_47j\_ .node .label,#chatgpt-mermaid-\_r_47j\_ .image-shape .label,#chatgpt-mermaid-\_r_47j\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_47j\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_47j\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47j\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47j\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_47j\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_47j\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_47j\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_47j\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_47j\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_47j\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_47j\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47j\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47j\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_47j\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_47j\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_47j\_ .icon-shape,#chatgpt-mermaid-\_r_47j\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_47j\_ .icon-shape p,#chatgpt-mermaid-\_r_47j\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_47j\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_47j\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_47j\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_47j\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_47j\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_47j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_47j\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_47j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_47j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47j\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_47j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_47j\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_47j\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_47j\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_47j\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_47j\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_47j\_ .node rect,#chatgpt-mermaid-\_r_47j\_ .node circle,#chatgpt-mermaid-\_r_47j\_ .node ellipse,#chatgpt-mermaid-\_r_47j\_ .node polygon,#chatgpt-mermaid-\_r_47j\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_47j\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_47j\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_47j\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_47j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_47j\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL queryExisting parserExisting binderBound logical queryLocal predicate normalizationMiniDB v0.6 OptimizerRelation and index metadataRows pages width NDVselectivityAccess path generatorJoin enumerationProperty-aware memoCost modelSelected physical planCompile to v0.5 operatorsExisting execution engineHeap and B+ treeBuffer poolPersistent pages

The main architectural improvement:

```
MiniDB v0.5:

Developer chooses a physical plan
    → execution engine runs it

MiniDB v0.6:

Developer describes a logical query
    → optimizer generates alternatives
    → optimizer selects a physical plan
    → execution engine runs it
```

The new planner accepts a bound representation of relations, predicates and joins. Extending the earlier SQL grammar to bind every supported multi-table statement is a separate integration step.

## **11.3 Project organization**

```
minidb/
├── parser.py
├── binder.py
├── logical_plan.py
│
├── row_codec.py
├── heap.py
├── page.py
├── bplus_tree.py
├── index_store.py
├── buffer_pool.py
├── buffered_index_store.py
│
├── execution.py
├── execution_spill.py
├── execution_batch.py
├── execution_parallel.py
│
└── optimizer_v06.py           # New Lesson 26 module
```

The downloaded module keeps its optimizer classes together so that you can run and study them without first installing a package framework.

For a larger implementation, we could later separate it into catalog, algebra, rules, memo, costing, enumeration and plan-compilation modules.

## **11.4 Catalog metadata and relation statistics**

The optimizer cannot select an access path without information about a relation and its indexes.

The implementation uses metadata resembling:

```
@dataclassclass Relation:    alias: str    rows: float    pages: float    width: int    ndv: dict[str, float]    scan: Factory    filters: tuple[Predicate, ...] = ()    indexes: tuple[IndexSpec, ...] = ()    @property    def filtered_rows(self) -> float:        return (            self.rows            * prod(                p.selectivity                for p in self.filters            )        )
```

Example account metadata:

```
Relation(    alias="a",    rows=5_000_000,    pages=75_000,    width=96,    ndv={        "a.account_id": 5_000_000,        "a.customer_id": 1_000_000    },    scan=account_scan)
```

Here:

- `rows` and `pages` describe estimated storage cardinality.
- `width` is an approximate retained row width.
- `ndv` describes the number of distinct values.
- `scan` connects logical metadata to the storage access implementation.
- `filters` describe restrictions already assigned to the relation.

The separation between statistics and data access is essential.

An optimizer should not ordinarily scan millions of rows just to learn how to optimize each query.

## **11.5 Bound predicates and transformation**

A predicate is represented by:

```
@dataclass(frozen=True)class Predicate:    column: str    op: str    value: Any    selectivity: float
```

Example:

```
Predicate(    column="c.country",    op="=",    value="SG",    selectivity=0.0001)
```

This predicate's selectivity is estimated as 0.01%.

The implementation also provides:

```
pushdown_local_predicates(    relations,    predicates)
```

Its normalization rule assigns deterministic single-relation predicates to their corresponding base relations.

```
relations = pushdown_local_predicates(    relations,    [        Predicate(            "c.country",            "=",            "SG",            0.0001        )    ])
```

This models selection pushdown for our restricted inner-join query block.

The module deliberately does not push predicates across arbitrary outer joins, aggregations or other semantic barriers.

## **11.6 Physical plan representation**

One physical plan candidate has a representation similar to:

```
@dataclass(frozen=True)class Plan:    kind: str    group: frozenset[str]    rows: float    width: int    cost: float    order: tuple[str, ...] = ()    children: tuple["Plan", ...] = ()    alias: str | None = None    index: str | None = None    access: Predicate | None = None    edges: tuple[Edge, ...] = ()    keys: tuple[str, str] | None = None
```

The full source also carries properties needed by aggregation, projection, limiting and partitioned hash execution.

Example:

```
Plan(    kind="HashJoin",    group=frozenset({"a", "t"}),    rows=50_000_000,    width=160,    cost=625_000,    order=(),    children=(account_scan, transaction_scan))
```

Think of this as comparable to a PostgreSQL candidate `Path`, rather than an instantiated executor containing live buffers and runtime state.

## **11.7 Index metadata and access factories**

The implementation describes each supported index through:

```
@dataclass(frozen=True)class IndexSpec:    name: str    key: str    lookup: Lookup    height: int = 3    covering: bool = False    ordered_scan: Factory | None = None    range_lookup: RangeLookup | None = None
```

This allows the optimizer to choose among:

| Operation          | Required index capability      |
| ------------------ | ------------------------------ |
| Index Seek         | Equality lookup                |
| Index Range        | Inclusive bounded range lookup |
| Ordered Index Scan | Ordered scan factory           |
| Index Nested Loop  | Parameterized equality lookup  |

The access path itself is not an already-open storage iterator. Its factory allows the runtime to construct fresh iterators as required.

## **11.8 Cost model implementation**

The teaching cost model uses transparent coefficients:

```
@dataclass(frozen=True)class CostModel:    seq_page: float = 1.0    random_page: float = 4.0    tuple_cpu: float = 0.01    compare_cpu: float = 0.0025    hash_cpu: float = 0.015    output_cpu: float = 0.005    covering_entry: float = 0.04    page_bytes: int = 8192    workspace: int = 64 * 1024 * 1024
```

Index access:

```
def index_cost(self, idx, rows_examined):    per_row = (        self.covering_entry        if idx.covering        else self.random_page    )    return (        idx.height * self.random_page        + rows_examined          * (per_row + self.tuple_cpu)    )
```

The implementation also models sorting costs:

\\[ C\_{\text{sort CPU}}= N\log_2(\max(2,N))c\_{\text{compare}} \\]

and adds approximate temporary I/O when the estimated retained working set exceeds the configured workspace.

### **Why model spill cost?**

Without a spill penalty, an optimizer can repeatedly choose a plan whose in-memory algorithm is inexpensive but whose actual working set generates extensive temporary I/O.

Our v0.6 model considers a disk-partitioned Hash Join when estimated hash-build state exceeds its modeled memory budget.

The estimator is approximate; it is not a guarantee that the runtime allocation will fit.

## **11.9 Memo implementation**

The implementation uses a subset-based memo:

```
@dataclassclass MemoGroup:    relations: frozenset[str]    expressions: set[        tuple[frozenset[str], frozenset[str]]    ] = field(default_factory=set)    winners: dict[        tuple[str, ...],        Plan    ] = field(default_factory=dict)
```

A memo key is a relation subset, such as:

```
frozenset({"a", "t"})
```

Within that group, the optimizer retains a winner for each exact delivered ordering.

For example:

```
Memo: {accounts, transactions}

order = ()
    HashJoin
    cost = ...

order = (a.account_id,)
    MergeJoin
    cost = ...

order = (t.account_id,)
    MergeJoin
    cost = ...
```

### **Candidate submission**

```
def add(self, plan):    self.candidates += 1    winners = self.get(        plan.group    ).winners    previous = winners.get(        plan.order    )    if (        previous is None        or plan.cost < previous.cost    ):        winners[plan.order] = plan        self.replacements += 1
```

This is simpler than full Pareto dominance and does not separately track startup cost, distribution, rewindability or parallel properties.

It nevertheless solves the important problem of retaining differently ordered alternatives that may become optimal in a larger plan.

## **11.10 Plan cardinality estimation**

We use a subset-consistent cardinality formula:

\\[ \widehat N(S)= \left( \prod\_{R\in S}\widehat N_R \right) \left( \prod\_{e\in E(S)}s_e \right) \\]

where \\(E(S)\\) is the set of join predicates fully contained in subset \\(S\\).

The implementation:

```
def estimate(self, group):    return (        prod(            self.relations[a].filtered_rows            for a in group        )        *        prod(            self.edge_selectivity(e)            for e in self.edges            if owner(e.a) in group            and owner(e.b) in group        )    )
```

The benefit is that equivalent join orders over the same subset receive the same cardinality estimate in this model.

The limitation is its independence assumption.

For example, cyclic joins and correlated join predicates may lead to redundant or inaccurate selectivity multiplication.

A production estimator requires alignment with distinct values, functional dependencies, constraints, NULL frequencies and multivariate distributions.

## **11.11 Physical property enforcement**

The optimizer checks whether a candidate delivers the requested ordering.

```
def satisfies(delivered, required):    return (        delivered[:len(required)]        == required    )
```

If not, it can introduce a Sort candidate.

```
def enforce_order(self, plan, required):    if satisfies(plan.order, required):        return plan    return Plan(        kind="Sort",        group=plan.group,        rows=plan.rows,        width=plan.width,        cost=(            plan.cost            + self.model.sort_cost(                plan.rows,                plan.width            )        ),        order=required,        children=(plan,)    )
```

Our ordering contract is limited to ascending order with NULL values last. General SQL ordering semantics need additional metadata.

## **11.12 Access path generation**

For every base relation, the optimizer proposes a table scan.

Where indexes provide the appropriate access methods, it also proposes:

```
TableScan
IndexScan
IndexSeek
IndexRange
```

Conceptual implementation:

```
for relation in relations:    memo.add(        table_scan(relation)    )    for index in relation.indexes:        if index.supports_ordered_scan:            memo.add(                index_scan(relation, index)            )        for predicate in relation.filters:            if predicate.matches_index(index):                memo.add(                    index_access(                        relation,                        index,                        predicate                    )                )
```

The actual downloaded implementation uses `IndexSpec` capabilities and checks the supported predicate types directly.

All local predicates are rechecked on accessed records. Index access is therefore treated as selecting candidates, rather than assuming it has enforced every query restriction.

## **11.13 Join enumeration implementation**

This is the central optimizer loop:

```
def enumerate(self):    self.memo = Memo()    names = tuple(        sorted(self.relations)    )    for alias in names:        for plan in self.base_paths(            self.relations[alias]        ):            self.memo.add(plan)    for size in range(2, len(names) + 1):        for aliases in combinations(names, size):            group = frozenset(aliases)            for left_size in range(1, size):                for left_names in combinations(                    aliases,                    left_size                ):                    left = frozenset(left_names)                    right = group - left                    edges = self.crossing(                        left,                        right
```

The complete source additionally records logical splits, validates the graph and reports unsupported disconnected joins.

### **Operator generation for each split**

| Candidate             | Conditions                                                           |
| --------------------- | -------------------------------------------------------------------- |
| Nested Loop           | A valid crossing join predicate exists                               |
| Hash Join             | Equality keys and estimated build memory fit                         |
| Partitioned Hash Join | Build is estimated to need spilling and partition count is supported |
| Merge Join            | Inputs already deliver order or can be sorted                        |
| Index Nested Loop     | Right input is a suitable indexed base relation                      |

Both orientations of a join are explored.

This matters because the operation's logical meaning can be symmetric while its physical costs are not.

## **11.14 Multiple join predicates**

Consider:

```
SELECT *
FROM transactions AS t
JOIN ledger_entries AS l
    ON l.transaction_id = t.transaction_id
   AND l.currency_code = t.currency_code;
```

A physical join using only `transaction_id` as its key cannot necessarily guarantee equality on `currency_code`.

The optimizer must retain the second predicate as a residual condition.

The implementation preserves all crossing edges:

```
def match_edges(row, edges):    return all(        edge.matches(row)        for edge in edges    )
```

For single-key Hash Join, Merge Join and Index Nested Loop implementations, the execution compiler attaches a residual Filter.

This prevents a common implementation error: losing join predicates while transforming the physical plan.

## **11.15 Connecting the physical plan to MiniDB v0.5**

The module includes:

```
compile_v05(plan, relations)
```

This constructs actual instances of the execution operators from Lesson 25.

Implementation mapping:

| Optimizer candidate                | Runtime class                        |
| ---------------------------------- | ------------------------------------ |
| TableScan / IndexSeek / IndexRange | `Source` with an appropriate factory |
| NestedLoop                         | `NestedLoopJoin`                     |
| IndexNestedLoop                    | `IndexNestedLoopJoin`                |
| HashJoin                           | `HashJoin`                           |
| PartitionedHashJoin                | `PartitionedHashJoin`                |
| MergeJoin                          | `MergeJoin`                          |
| Sort                               | `ExternalSort`                       |
| HashAggregate                      | `HashAggregate`                      |
| StreamAggregate                    | `StreamAggregate`                    |
| Project                            | `Project`                            |
| Limit                              | `Limit`                              |

For example:

```
if plan.kind == "HashJoin":    operator = HashJoin(        compile_v05(plan.children[0], relations),        compile_v05(plan.children[1], relations),        *plan.keys    )    return Filter(        operator,        lambda row: match_edges(            row,            plan.edges        )    )
```

The actual compiler handles all supported physical nodes using this general method.

The optimizer builds an immutable plan description; the executor owns the live execution state.

## **11.16 Connect to the persistent B+ tree from Lesson 23**

Recall our persistent `IndexedAccountTable` interface:

```
indexed_accounts.find(account_id)indexed_accounts.range_scan(lower, upper)
```

We can wrap it in optimizer metadata:

```
from dataclasses import asdictfrom optimizer_v06 import (    Relation,    IndexSpec)def qualified_account(account):    return {        f"a.{column}": value        for column, value in        asdict(account).items()    }def account_scan():    for record_id, account in heap.scan():        yield qualified_account(            account        )def account_lookup(account_id):    account = indexed_accounts.find(        account_id    )    if account is not None:        yield qualified_account(
```

Register metadata:

```
account_relation = Relation(    alias="a",    rows=100_000,    pages=2_000,    width=96,    ndv={        "a.account_id": 100_000,        "a.customer_id": 10_000    },    scan=account_scan,    indexes=(        IndexSpec(            name="pk_accounts",            key="a.account_id",            lookup=account_lookup,            height=3,            covering=False,            range_lookup=account_range        ),    ))
```

Use actual catalog statistics from your database instead of the example row and page counts when available.

The index is marked non-covering because the earlier MiniDB B+ tree stores record references that must be resolved against the heap.

This preserves the v0.4 design in which buffered index access does not automatically imply that heap pages are also buffered.

## **11.17 Generate a physical plan from a bound query**

```
from optimizer_v06 import (    Optimizer,    Edge,    Predicate,    CostModel,    explain,    pushdown_local_predicates)relations = pushdown_local_predicates(    [        customer_relation,        account_relation,        transaction_relation    ],    [        Predicate(            "c.country",            "=",            "SG",            0.0001        )    ])edges = [    Edge(        "c.customer_id",        "a.customer_id"    ),    Edge(        "a.account_id",        "t.account_id"    )]
```

This replaces manual selection of `HashJoin`, `MergeJoin` or `NestedLoopJoin` with automatic candidate exploration.

The final aggregate's `group_key` and `sum_units` column names follow the v0.5 aggregate output contract.

## **11.18 Execute the selected plan**

Once the Lesson 25 runtime modules are present:

```
from contextlib import closingfrom execution import (    ExecutionContext,    execute,    print_profile)from optimizer_v06 import compile_v05root = compile_v05(    plan,    optimizer.relations)ctx = ExecutionContext(    memory_limit_bytes=(        optimizer.model.workspace    ))with closing(execute(root, ctx)) as rows:    for row in rows:        print(row)print_profile(ctx)
```

Conceptual result:

```
{    "group_key": 1,    "count_rows": 3,    "count_values": 3,    "sum_units": 120000}
```

At the previously established fixed-point scale:

\\[ 120000/10000=12.0000 \\]

The query must return identical logical results regardless of whether the optimizer chooses a Nested Loop, Hash Join or Merge Join strategy.

## **11.19 Actual planner validation performed**

Unlike the illustrative cost calculations earlier in this lesson, the following optimizer output was generated by running the new Python module during this session.

### **Selective estimate**

```
StreamAggregate [a,c,t]
  rows=5000.00 cost=7748.35
  order=('group_key',)

  Sort [a,c,t]
    rows=5000.00 cost=7673.35

    IndexNestedLoop [a,c,t]
      rows=5000.00 cost=7519.75

      IndexNestedLoop [a,c]
        rows=500.00 cost=1244.75

        IndexSeek [c]
          rows=100.00 cost=17.25
```

Memo statistics:

```
Memo groups: 6
Candidate submissions: 192
```

### **Broad estimate**

```
StreamAggregate
└── MergeJoin
    ├── Sort
    │   └── TableScan: Customers
    └── Sort
        └── MergeJoin
            ├── IndexScan: Accounts
            └── IndexScan: Transactions
```

Estimated total cost:

```
10,762,460.12
```

### **Observed optimizer decisions**

Selective estimate

Stream Aggregate

Sort

Indexed Loop × 2

Customer Seek

Broad estimate

Stream Aggregate

Merge Join

Sort inputs

Merge Join / Scans

The same relational query and tiny correctness fixture were used, but with different hypothetical catalog selectivities: 0.01% versus 90%. These are observed optimizer decisions, not measured execution benchmarks for million-row databases.

### **Validation results**

Python compilation

Passed

Property-specific memo retention

Passed

Physical plan enumeration

Passed

Equivalent result multiset across retained plans

Passed

Ordered result validation

Passed

Index range and limit behavior

Passed

Multiple join-predicate correctness

Passed

NULL-aware aggregate behavior

Passed

Disconnected graph rejection

Passed

Persistent execution integration is not claimed as tested because the previous v0.5 source files are absent from the current workspace.

To reproduce the standalone checks:

```
python optimizer_v06.py
```

To run the optional physical runtime integration laboratory after putting your Lesson 25 modules alongside it:

```
python optimizer_v06.py --v05
```

The second command compiles the chosen and retained plans into the previous physical execution engine, checks their results against the reference interpreter and prints the runtime profiles.

## **11.20 MiniDB v0.6 engineering scope and limitations**

| Capability                                  | Status                                    |
| ------------------------------------------- | ----------------------------------------- |
| Catalog-style statistics                    | Implemented                               |
| Local predicate pushdown                    | Implemented for restricted query blocks   |
| Base scan and index path generation         | Implemented                               |
| Join commutativity and associativity search | Implemented through ordered subset splits |
| Bushy join enumeration                      | Implemented for connected join graphs     |
| Cost-based Nested Loop selection            | Implemented                               |
| Cost-based Index Nested Loop selection      | Implemented                               |
| Cost-based Hash Join selection              | Implemented                               |
| Cost-based Merge Join selection             | Implemented                               |
| Partitioned Hash Join costing               | Approximate                               |
| Sort cost and property enforcement          | Implemented                               |
| Hash versus Stream Aggregate selection      | Implemented                               |
| Property-specific memo                      | Implemented                               |
| Plan explain output                         | Implemented                               |
| v0.5 operator compilation                   | Implemented adapter                       |
| Full Cascades task scheduler                | Not implemented                           |
| General SQL parser integration              | Not implemented                           |
| Outer-join reordering                       | Not implemented                           |
| Multivariate statistics                     | Next lesson                               |
| Parameter-sensitive plan cache              | Future enhancement                        |
| Strict memory and spill guarantees          | Not implemented                           |
| Parallel optimizer properties               | Future enhancement                        |

The implementation currently defaults to a maximum of eight relations to keep unrestricted bushy enumeration bounded for educational use.

It retains the cheapest candidate for each exact ordering, rather than a multidimensional Pareto frontier. Its cost formulas assume independent predicates and do not include comprehensive materialization, concurrency, correlation or row-goal costing.

This makes it a useful foundation for understanding real optimizers without presenting it as a production-grade or globally optimal planner.

# **12. Enterprise banking scenarios and practical laboratories**

## **12.1 Laboratory 01 — Observe selectivity-driven plan changes**

Use the fixture included in the new Python module.

```
from optimizer_v06 import (    fixture,    Optimizer,    explain)for selectivity in [    0.00001,    0.0001,    0.001,    0.01,    0.10,    0.50,    0.90]:    relations, edges = fixture(        selectivity    )    optimizer = Optimizer(        relations,        edges    )    plan = optimizer.optimize(        group_key="c.customer_id",        value_key="t.amount_units"    )    print(        f"Selectivity: {selectivity:.5%}"    )    print(explain(plan))
```

Record:

- Estimated filtered rows.
- Selected join order.
- Selected access paths.
- Join algorithms.
- Hash versus Stream Aggregate.
- Estimated cost.
- Number of memo candidates.

The purpose is to observe when the optimizer transitions from selective index-based access to scan-based alternatives.

## **12.2 Laboratory 02 — Workspace-aware optimization**

```
from optimizer_v06 import (    fixture,    Optimizer,    CostModel,    explain)for memory_mb in [    16,    32,    64,    128,    512,    1024]:    relations, edges = fixture(0.25)    optimizer = Optimizer(        relations,        edges,        model=CostModel(            workspace=(                memory_mb * 1024 * 1024            )        )    )    plan = optimizer.optimize(        group_key="c.customer_id",        value_key="t.amount_units"    )    print(        f"Workspace: {memory_mb} MiB"
```

Observe changes in:

- In-memory Hash Join eligibility.
- Partitioned Hash Join alternatives.
- Sort costs.
- Hash Aggregate eligibility.
- Overall estimated plan cost.

A planner should consider memory availability during physical selection rather than assuming every algorithm can always execute entirely in memory.

The runtime may nevertheless encounter additional memory pressure or skew not represented by the optimizer's simple estimates.

## **12.3 Laboratory 03 — Interested order and sort elimination**

Compare two executions:

```
relations, edges = fixture(0.001)optimizer = Optimizer(    relations,    edges)unordered = optimizer.optimize()ordered = optimizer.optimize(    order_by=("a.account_id",))print("UNORDERED:")print(explain(unordered))print("ORDERED:")print(explain(ordered))
```

Inspect all retained choices:

```
for group_id, group in (    optimizer.memo.groups.items()):    print(        "GROUP:",        sorted(group_id)    )    for order, plan in group.winners.items():        print(            "ORDER:", order,            "OPERATOR:", plan.kind,            "COST:", plan.cost        )
```

Verify whether the optimizer:

- Reuses a naturally ordered join or access path.
- Introduces a Sort.
- Chooses a slightly more expensive child because it avoids sorting later.

This directly demonstrates why a memo cannot safely retain only one cheapest plan per logical relation set.

## **12.4 Laboratory 04 — Search complexity benchmark**

Change the number of relations in a synthetic chain join.

```
from time import perf_counterfrom optimizer_v06 import (    Relation,    Edge,    Optimizer)for count in range(2, 9):    relations = [        Relation(            alias=f"r{i}",            rows=10000,            pages=200,            width=32,            ndv={                f"r{i}.id": 10000            },            scan=lambda: iter(())        )        for i in range(count)    ]    edges = [        Edge(            f"r{i}.id",            f"r{i+1}.id"        )        for i in range(count - 1)    ]    start = perf_counter()    optimizer = Optimizer(
```

This laboratory measures optimization rather than query runtime. The scan factories intentionally return empty iterators because no actual records are needed for the planning experiment.

For a chain graph of \\(n\\) relations, the number of nonempty connected intervals is:

\\[ \frac{n(n+1)}{2} \\]

For a fully connected graph, every nonempty subset is connected:

\\[ 2^n-1 \\]

Compare the chain graph with a more densely connected graph.

The code's subset enumeration still examines possible splits before rejecting disconnected combinations, so connected-group counts do not fully describe its computational cost.

## **12.5 Laboratory 05 — Reuse the Lesson 25 banking dataset**

Use the synthetic tables created in Lesson 25:

| Table              | Rows      |
| ------------------ | --------- |
| `l25_customers`    | 10,000    |
| `l25_accounts`     | 100,000   |
| `l25_transactions` | 1,000,000 |

Relationships:

```
Customer
    └── 10 Accounts
          └── 10 Transactions per account
```

Baseline query:

```
SELECT
    c.customer_id,
    SUM(t.amount) AS total_amount
FROM l25_customers AS c
JOIN l25_accounts AS a
    ON a.customer_id = c.customer_id
JOIN l25_transactions AS t
    ON t.account_id = a.account_id
WHERE c.customer_id BETWEEN 1 AND 10
GROUP BY c.customer_id;
```

Under the exact dataset generation rules from Lesson 25:

- 10 customers qualify.
- 100 accounts qualify.
- 1,000 transactions qualify.
- 10 aggregate groups are returned.

Each account has five transactions of 25.50 and five transactions of -10.25.

\\[ 5(25.50)+5(-10.25)=76.25 \\]

Each customer has ten accounts:

\\[ 10(76.25)=762.50 \\]

Therefore, each of the ten customer aggregate results should equal 762.5000.

This predictable dataset enables correctness validation independently of the chosen physical plan.

## **12.6 Laboratory 06 — SQL Server optimizer experiment**

### **Capture baseline plan and runtime**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;
```

Execute the baseline customer aggregate query.

Now broaden the customer predicate:

```
WHERE c.customer_id BETWEEN 1 AND 10000
```

Compare the two plans. The broad query should logically return 10,000 groups, with a combined total of 7,625,000.0000 under the unchanged synthetic data.

### **Restrict join-order optimization**

Run the query in the following written join order:

```
SELECT
    c.customer_id,
    SUM(t.amount) AS total_amount
FROM l25_transactions AS t
JOIN l25_accounts AS a
    ON a.account_id = t.account_id
JOIN l25_customers AS c
    ON c.customer_id = a.customer_id
WHERE c.customer_id BETWEEN 1 AND 10
GROUP BY c.customer_id
OPTION (FORCE ORDER, RECOMPILE);
```

Compare with the same statement using only:

```
OPTION (RECOMPILE);
```

Keep `RECOMPILE` in both variants for this experiment so that plan caching does not introduce a difference between the two runs.

### **Inspect**

| Metric                             | What to record         |
| ---------------------------------- | ---------------------- |
| First optimized join               | Relations and operator |
| Estimated intermediate cardinality | Predicted work         |
| Actual intermediate cardinality    | Observed work          |
| Compile time                       | Optimization effort    |
| Actual logical reads               | Storage-access work    |
| Actual elapsed time                | User-visible runtime   |
| Actual CPU time                    | CPU work               |
| Memory grant                       | Workspace requirement  |
| Result totals                      | Must remain equivalent |

Restore the session:

```
SET STATISTICS XML OFF;
SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
```

`FORCE ORDER` is an experimental diagnostic control here, not a general production recommendation.

## **12.7 Laboratory 07 — PostgreSQL planner and join-order experiment**

Baseline:

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT
    c.customer_id,
    SUM(t.amount)
FROM l25_customers AS c
JOIN l25_accounts AS a
    ON a.customer_id = c.customer_id
JOIN l25_transactions AS t
    ON t.account_id = a.account_id
WHERE c.customer_id BETWEEN 1 AND 10
GROUP BY c.customer_id;
```

Then constrain explicit join reordering:

```
BEGIN;

SET LOCAL join_collapse_limit = 1;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    c.customer_id,
    SUM(t.amount)
FROM (
    l25_transactions AS t
    JOIN l25_accounts AS a
        ON a.account_id = t.account_id
)
JOIN l25_customers AS c
    ON c.customer_id = a.customer_id
WHERE c.customer_id BETWEEN 1 AND 10
GROUP BY c.customer_id;

ROLLBACK;
```

Setting `join_collapse_limit` to one allows explicit join nesting to constrain planner join-order search.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



Compare:

- Planning time.
- Execution time.
- Join sequence.
- Estimated and actual rows.
- Index scans.
- Hash batches.
- Sort methods.
- Buffer counts.

Also compare the unrestricted query after changing the selectivity to the full customer range.

## **12.8 Laboratory 08 — MySQL optimizer trace investigation**

Enable trace output temporarily:

```
SET @previous_trace =
    @@SESSION.optimizer_trace;

SET SESSION optimizer_trace =
    'enabled=on';
```

Run:

```
EXPLAIN FORMAT=JSON
SELECT
    c.customer_id,
    SUM(t.amount)
FROM l25_customers AS c
JOIN l25_accounts AS a
    ON a.customer_id = c.customer_id
JOIN l25_transactions AS t
    ON t.account_id = a.account_id
WHERE c.customer_id BETWEEN 1 AND 10
GROUP BY c.customer_id;
```

Inspect the trace:

```
SELECT
    QUERY,
    TRACE,
    MISSING_BYTES_BEYOND_MAX_MEM_SIZE
FROM INFORMATION_SCHEMA.OPTIMIZER_TRACE;
```

Next, compare with execution restricted by written join order:

```
EXPLAIN ANALYZE
SELECT STRAIGHT_JOIN
    c.customer_id,
    SUM(t.amount)
FROM l25_transactions AS t
JOIN l25_accounts AS a
    ON a.account_id = t.account_id
JOIN l25_customers AS c
    ON c.customer_id = a.customer_id
WHERE c.customer_id BETWEEN 1 AND 10
GROUP BY c.customer_id;
```

Restore the setting:

```
SET SESSION optimizer_trace =
    @previous_trace;
```

Inspect whether join order, access type, rows and iterator loops changed.

MySQL's `STRAIGHT_JOIN` can also affect the availability of certain transformations, so use it as a diagnostic constraint rather than assuming it isolates only one optimizer rule in every query.

## **12.9 Laboratory 09 — Correlated banking data**

This experiment prepares us for Lesson 27.

Create a synthetic dataset using the 100,000-row `l25_numbers` table.

```
CREATE TABLE l26_distribution (
    id BIGINT PRIMARY KEY,
    country_code CHAR(2) NOT NULL,
    currency_code CHAR(3) NOT NULL
);
```

```
INSERT INTO l26_distribution (
    id,
    country_code,
    currency_code
)
SELECT
    n,

    CASE
        WHEN n <= 20000 THEN 'SG'
        ELSE 'US'
    END,

    CASE
        WHEN n <= 18000
          OR n BETWEEN 20001 AND 27000
            THEN 'SGD'
        ELSE 'USD'
    END

FROM l25_numbers;
```

Verify the data:

```
SELECT
    country_code,
    currency_code,
    COUNT(*) AS row_count
FROM l26_distribution
GROUP BY
    country_code,
    currency_code;
```

Expected distribution:

| Country | Currency | Rows   | Proportion |
| ------- | -------- | ------ | ---------- |
| SG      | SGD      | 18,000 | 18%        |
| SG      | USD      | 2,000  | 2%         |
| US      | SGD      | 7,000  | 7%         |
| US      | USD      | 73,000 | 73%        |

### **Country and currency correlation**

**Singapore**

18,000

2,000

**United States**

7,000

73,000

SGD

USD

The independence estimator predicts:

\\[ 100000(0.20)(0.25)=5000 \\]

Actual:

\\[ 18000 \\]

Q-error:

\\[ \frac{18000}{5000}=3.6 \\]

Compare your engine's actual estimate with this simplified mathematical prediction. It may use a different model.

### **PostgreSQL multivariate statistics**

```
CREATE STATISTICS
    st_l26_country_currency
    (mcv, dependencies)
ON country_code, currency_code
FROM l26_distribution;

ANALYZE l26_distribution;
```

Before and after, examine:

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT id
FROM l26_distribution
WHERE country_code = 'SG'
  AND currency_code = 'SGD';
```

Extended statistics can help suitable same-table correlated predicates. PostgreSQL 18 documents that these statistics are not yet used for join selectivity estimation itself.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

postgresql.org



### **SQL Server multi-column statistics**

```
CREATE STATISTICS
    st_l26_country_currency
ON l26_distribution (
    country_code,
    currency_code
)
WITH FULLSCAN;
```

```
DBCC SHOW_STATISTICS (
    'l26_distribution',
    'st_l26_country_currency'
);
```

SQL Server's multi-column statistics include a histogram for the leading column and density information involving multiple columns. They are not a complete joint-distribution histogram.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **MySQL histograms**

```
ANALYZE TABLE l26_distribution
UPDATE HISTOGRAM ON
    country_code,
    currency_code
WITH 16 BUCKETS;
```

```
SELECT
    COLUMN_NAME,
    HISTOGRAM
FROM INFORMATION_SCHEMA.COLUMN_STATISTICS
WHERE TABLE_NAME = 'l26_distribution'
  AND SCHEMA_NAME = DATABASE();
```

MySQL's histogram facility provides statistics for individual columns. Generating both histograms does not itself create a multivariate joint distribution.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

dev.mysql.com+1



Compare estimated and actual cardinalities in each engine before concluding which statistics improved the estimate.

## **12.10 Enterprise banking case study A — Customer 360 query**

Consider a customer service platform retrieving:

- Customer profile.
- Accounts.
- Transactions.
- Credit facilities.
- Risk flags.
- Customer contact information.

The query has several one-to-many relationships.

Preferred engineering approach:

\#chatgpt-mermaid-\_r_4hq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4hq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4hq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4hq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4hq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4hq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4hq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4hq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4hq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4hq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4hq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4hq\_ p{margin:0;}#chatgpt-mermaid-\_r_4hq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4hq\_ .label text,#chatgpt-mermaid-\_r_4hq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hq\_ .node rect,#chatgpt-mermaid-\_r_4hq\_ .node circle,#chatgpt-mermaid-\_r_4hq\_ .node ellipse,#chatgpt-mermaid-\_r_4hq\_ .node polygon,#chatgpt-mermaid-\_r_4hq\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4hq\_ .rough-node .label text,#chatgpt-mermaid-\_r_4hq\_ .node .label text,#chatgpt-mermaid-\_r_4hq\_ .image-shape .label,#chatgpt-mermaid-\_r_4hq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4hq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4hq\_ .rough-node .label,#chatgpt-mermaid-\_r_4hq\_ .node .label,#chatgpt-mermaid-\_r_4hq\_ .image-shape .label,#chatgpt-mermaid-\_r_4hq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4hq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4hq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4hq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4hq\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_4hq\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_4hq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_4hq\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_4hq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4hq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4hq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4hq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4hq\_ .icon-shape,#chatgpt-mermaid-\_r_4hq\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_4hq\_ .icon-shape p,#chatgpt-mermaid-\_r_4hq\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_4hq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4hq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_4hq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4hq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4hq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4hq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4hq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4hq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4hq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4hq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4hq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4hq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4hq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4hq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4hq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4hq\_ .node rect,#chatgpt-mermaid-\_r_4hq\_ .node circle,#chatgpt-mermaid-\_r_4hq\_ .node ellipse,#chatgpt-mermaid-\_r_4hq\_ .node polygon,#chatgpt-mermaid-\_r_4hq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4hq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4hq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4hq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4hq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4hq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Selective customer lookupAccount lookupRequired transaction sliceCredit facilitiesRisk flag existenceContact projectionIndependent resultaggregationCustomer 360 result

This is often better than creating one giant joined intermediate result.

Suppose a customer has:

- Three accounts.
- 100 transactions per account.
- Five risk alerts.
- Four contact records.

A naive join combining independent one-to-many branches can produce:

\\[ 3\times100\times5\times4=6000 \\]

rows before aggregation or deduplication.

This may cause:

- Cardinality estimation errors.
- Excess memory consumption.
- Unnecessary operator work.
- Financial sum multiplication.

The remedy may require a logical query redesign, not merely a different join order.

## **12.11 Enterprise banking case study B — End-of-day settlement optimization**

Assume:

- 100 million payment transaction records.
- 300 million ledger entries.
- A settlement account dimension.
- Daily settlement date restrictions.
- Multiple currencies.
- A reconciliation exception report.

Important optimizer decisions:

1. Apply settlement-period predicates early.
2. Perform partition elimination where possible.
3. Prune unused attributes.
4. Select the correct hash-build relation.
5. Aggregate independent financial inputs before joining, where semantically valid.
6. Use appropriate distribution or parallel processing.
7. Preserve ordering only when needed.
8. Control spill cost.

Logical architecture:

```
Payments
    → Restrict date/currency
    → Aggregate actual payment totals

Ledger entries
    → Restrict date/currency
    → Aggregate posted ledger totals

Aggregate results
    → Reconciliation join
    → Identify missing records
    → Calculate financial differences
```

Pre-aggregation may reduce millions of detailed records to thousands of settlement groups.

But correctness still depends on:

- Unique settlement grain.
- Currency and precision compatibility.
- Debit/credit interpretation.
- Transactional snapshot consistency.
- Duplicate and missing-record detection.

## **12.12 Enterprise banking case study C — Plan regression**

A customer inquiry query originally uses:

```
Nested Loop
├── Customer Index Seek
└── Account Index Lookup
```

A later cached or recompiled plan uses:

```
Hash Join
├── Customers Scan
└── Accounts Scan
```

Do not automatically force the old plan.

Investigate the decision:

| Hypothesis                                   | Evidence required                      |
| -------------------------------------------- | -------------------------------------- |
| Parameter distribution changed               | Representative parameter history       |
| Statistics became stale                      | Statistics age and modification count  |
| New index changed costing                    | Index metadata and plan history        |
| Compatibility version changed                | Database setting and estimator version |
| Compilation terminated early                 | Optimization termination metadata      |
| New plan uses less CPU but more elapsed time | Actual CPU, duration and waits         |
| Old plan performs better only selectively    | Test across parameter range            |

The target is overall workload performance and correct results, not preserving an operator simply because it previously appeared.

## **12.13 Recommended optimizer development evidence**

For each experiment, collect:

| Evidence                     | Purpose                          |
| ---------------------------- | -------------------------------- |
| Logical query representation | Establish semantics              |
| Base table statistics        | Reproduce estimates              |
| Access path candidates       | Identify available alternatives  |
| Join graph                   | Explain legal join sequences     |
| Estimated cardinalities      | Understand decision inputs       |
| Memo group counts            | Measure search scope             |
| Candidate count              | Understand optimization effort   |
| Required physical properties | Explain enforcer decisions       |
| Estimated costs              | Compare candidate plans          |
| Selected plan                | Document final decision          |
| Actual execution profile     | Compare predictions with reality |
| Result multiset or checksum  | Validate equivalence             |
| Financial invariants         | Preserve business correctness    |

# **Engineering decision guide**

| Situation                        | Optimizer strategy to investigate       |
| -------------------------------- | --------------------------------------- |
| Highly selective predicates      | Index access and parameterized joins    |
| Broad equality join              | Hash or Merge Join                      |
| Ordered output required          | Interesting orders and sort enforcement |
| Large join search space          | DP pruning or bounded heuristic search  |
| Correlated predicates            | Improved statistical estimation         |
| Poor cached-plan performance     | Parameter-sensitive planning            |
| Large retained payloads          | Projection pruning                      |
| Repeated subexpressions          | Memoization and materialization         |
| Insufficient execution workspace | Spill-aware costing                     |
| Multiple matching records        | Multiplicity-aware cardinality models   |
| Complex outer joins              | Semantic transformation restrictions    |
| High compile overhead            | Search budgets and query simplification |

# **Optimizer engineering anti-patterns**

| Anti-pattern                                                      | Consequence                            |
| ----------------------------------------------------------------- | -------------------------------------- |
| Always preferring indexes                                         | Expensive repeated random access       |
| Always preferring Hash Join                                       | Excess memory and poor startup latency |
| Keeping only one plan per relation subset                         | Loses interesting physical properties  |
| Optimizing predicates independently without correlation awareness | Cardinality errors                     |
| Applying transformations without semantic checks                  | Incorrect query results                |
| Enumerating every complete tree from scratch                      | Excessive compilation work             |
| Ignoring residual join predicates                                 | Incorrect output                       |
| Treating estimated cost as milliseconds                           | Invalid performance conclusions        |
| Treating optimizer timeout as query execution timeout             | Incorrect incident diagnosis           |
| Forcing one plan for all parameter values                         | Parameter-sensitive regressions        |
| Assuming better estimates guarantee lower runtime                 | Ignores physical cost errors           |
| Testing only one parameter or cache condition                     | Misleading benchmark results           |

# **Lesson 26 summary**

## **The optimizer's complete decision chain**

1. Bind SQL to a valid logical expression.
2. Apply semantic-preserving transformations.
3. Estimate base and intermediate cardinalities.
4. Generate feasible access paths.
5. Enumerate legal join orders.
6. Consider physical join and aggregation algorithms.
7. Track required and delivered physical properties.
8. Cost alternatives and property enforcers.
9. Memoize and prune competing expressions.
10. Select and compile the best candidate discovered.
11. Execute and compare estimated behavior with runtime evidence.

The largest conceptual improvement from Lesson 25 is that we no longer manually choose the entire physical execution tree.

MiniDB v0.6 can generate and compare alternatives.

Its greatest remaining weakness is also one of the greatest challenges in production query optimizers: **accurately estimating how many rows each operation will produce**.

That becomes the focus of Lesson 27.

# **Official references and academic research**

## **SQL Server**

- [Query Processing Architecture Guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)
- [Query Optimizer Timeout and Slow Queries](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-optimizer-timeout-performance?utm_source=chatgpt.com)
- [Query Optimizer Information DMV](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-query-optimizer-info-transact-sql?utm_source=chatgpt.com)
- [CREATE STATISTICS](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-statistics-transact-sql?utm_source=chatgpt.com)

## **PostgreSQL 18**

- [Planner and Optimizer Internals](https://www.postgresql.org/docs/18/planner-optimizer.html?utm_source=chatgpt.com)
- [Query Planning Configuration](https://www.postgresql.org/docs/18/runtime-config-query.html?utm_source=chatgpt.com)
- [Controlling the Planner with Explicit JOIN Clauses](https://www.postgresql.org/docs/18/explicit-joins.html?utm_source=chatgpt.com)
- [Genetic Query Optimizer](https://www.postgresql.org/docs/18/geqo.html?utm_source=chatgpt.com)
- [CREATE STATISTICS](https://www.postgresql.org/docs/18/sql-createstatistics.html?utm_source=chatgpt.com)
- [Optimizer Source Code](https://github.com/postgres/postgres/tree/REL_18_STABLE/src/backend/optimizer?utm_source=chatgpt.com)

## **MySQL 8.4**

- [Optimizer Cost Model](https://dev.mysql.com/doc/refman/8.4/en/cost-model.html?utm_source=chatgpt.com)
- [Controlling Query Plan Evaluation](https://dev.mysql.com/doc/refman/8.4/en/controlling-query-plan-evaluation.html?utm_source=chatgpt.com)
- [Switchable Optimizations](https://dev.mysql.com/doc/refman/8.4/en/switchable-optimizations.html?utm_source=chatgpt.com)
- [Tracing the Optimizer](https://dev.mysql.com/doc/refman/8.4/en/optimizer-tracing.html?utm_source=chatgpt.com)
- [Optimizer Statistics](https://dev.mysql.com/doc/refman/8.4/en/optimizer-statistics.html?utm_source=chatgpt.com)

## **Foundational research papers**

| Paper                                                                                                                                                                        | Importance                                            |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------- |
| Selinger et al., *Access Path Selection in a Relational Database Management System*, 1979                                                                                    | System R cost-based access paths and join enumeration |
| Graefe and McKenna, *The Volcano Optimizer Generator: Extensibility and Efficient Search*, 1993                                                                              | Extensible optimization and physical-property search  |
| Graefe, [*The Cascades Framework for Query Optimization*](https://15721.courses.cs.cmu.edu/spring2019/papers/22-optimizer1/graefe-ieee1995.pdf?utm_source=chatgpt.com), 1995 | Memo groups, extensible rules and task-based search   |
| Moerkotte and Neumann, *Dynamic Programming Strikes Back*, 2008                                                                                                              | Efficient bushy join enumeration                      |
| Leis et al., *How Good Are Query Optimizers, Really?*, 2015                                                                                                                  | Cardinality estimation and optimizer evaluation       |
| Kipf et al., *Learned Cardinalities: Estimating Correlated Joins with Deep Learning*, 2019                                                                                   | Learned cardinality estimation                        |

# **Phase 02 learning progress**

### **Advanced Database Internals Engineering**

6 / 12 lessons covered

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

26

Query Optimizer Implementation

Current

27

Advanced Cardinality Estimation

Next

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

Progress reflects lesson coverage, not assessed mastery.

# **Next lesson**

Phase 02 · Lesson 27 / 104

# **Advanced Cardinality Estimation**

We will replace MiniDB v0.6's simplified cardinality predictor with a more sophisticated statistics and estimation subsystem.

Histograms and sampling

Probability and selectivity

Correlated predicates and joins

Multi-dimensional distributions

Column statistics internals

Join estimation and containment

Learned cardinality estimation

MiniDB v0.7 statistics engine

**Reusable lesson prompt**

Start Lesson 27 — Advanced Cardinality Estimation. Continue Phase 02 Advanced Database Internals Engineering with SQL Server, PostgreSQL and MySQL cardinality estimator internals, probability, sampling, histograms, density, distinct-value estimation, most common values, correlated predicates, multi-column statistics, independence and containment assumptions, join cardinality estimation, Q-error, error propagation, parameter sensitivity, adaptive and learned cardinality estimation, detailed mathematics, internal diagrams, execution plan correlation, Python implementation extending MiniDB v0.6 into v0.7, enterprise banking scenarios and practical laboratories. No knowledge assessment.

Start Lesson 27&#x20;
