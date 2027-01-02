# **Lesson 23 — Joins & Relational Data Integration**

## **Phase 04 — SQL and PySpark Transformations**

A join is one of the most important operations in distributed data engineering. It is also one of the most expensive and potentially dangerous operations when cardinality, data distribution, memory consumption and business relationships are misunderstood.

In Lesson 22, we investigated hierarchical data, nested collections, JSON processing and row multiplication. We now investigate how independently stored datasets are integrated into a consistent relational model.

We continue our established Phase 04 teaching sequence rather than the original Master Roadmap v2.0 numbering.

# **1. Learning objectives and engineering foundations**

## **1.1 Learning objectives**

| Knowledge area           | Engineering competency                            |
| ------------------------ | ------------------------------------------------- |
| Relational algebra       | Understand the mathematical foundation of joins   |
| Join semantics           | Select the correct logical join type              |
| Cardinality estimation   | Predict output size and fan-out                   |
| Referential integrity    | Detect missing and duplicate reference records    |
| Temporal joins           | Integrate effective-dated business information    |
| Nested-loop join         | Understand general predicate evaluation           |
| Hash join                | Understand build and probe execution              |
| Sort-merge join          | Understand ordered distributed integration        |
| Broadcast join           | Avoid unnecessary large-table redistribution      |
| Shuffle join             | Understand distributed data co-location           |
| Catalyst                 | Understand join planning and optimization         |
| AQE                      | Understand runtime join strategy adaptation       |
| Skew engineering         | Diagnose uneven join workloads                    |
| Financial reconciliation | Prevent transaction loss and monetary duplication |

## **1.2 Relationship to previous lessons**

| Lesson | Foundation reused                             |
| ------ | --------------------------------------------- |
| 06     | CDC, transaction identity and source versions |
| 11–12  | Unity Catalog and governed integration        |
| 13–15  | Distributed execution, scheduling and shuffle |
| 16     | Execution memory and disk spill               |
| 17     | Catalyst and physical planning                |
| 18     | M03 execution-plan forensics                  |
| 19     | Typed DataFrame transformations               |
| 20     | Data quality and referential validation       |
| 21     | Exact decimal arithmetic and FX               |
| 22     | Nested normalization and cardinality          |
| 23     | Relational integration and distributed joins  |

## **1.3 Enterprise banking integration problem**

A transaction dataset rarely contains all the information needed for analytical reporting.

A transaction might contain:

```plaintext
transaction_id
account_id
amount
currency
posted_at
```

To produce a complete banking report, we may need to integrate:

- Accounts to identify account ownership.
- Customers to identify customer segments.
- Branches to identify organizational responsibility.
- Products to identify financial product categories.
- Exchange rates to calculate reporting-currency valuations.

Conceptual banking relationship model. Actual join keys must be validated against the source schemas.

The central engineering invariant is:

**Enriching a transaction must not silently change its identity, amount or intended analytical grain.**

# **2. Relational algebra and logical join semantics**

## **2.1 Cartesian product**

Given two relations:

\\[ R=\\{r_1,r_2,\ldots,r_m\\} \\]

\\[ S=\\{s_1,s_2,\ldots,s_n\\} \\]

Their Cartesian product is:

\\[ R\times S=\\{(r,s)\mid r\in R,s\in S\\} \\]

Its cardinality is:

\\[ |R\times S|=|R||S| \\]

Consider:

| Account | Customer ID |
| ------- | ----------- |
| A001    | C001        |
| A002    | C002        |
| A003    | C001        |

And:

| Customer ID | Segment   |
| ----------- | --------- |
| C001        | Retail    |
| C002        | Corporate |

The Cartesian product produces six combinations.

The Cartesian product generates six pairs. The customer equality predicate retains three matching pairs.

## **2.2 Theta join**

A theta join is a Cartesian product followed by a selection predicate.

\\[ R\bowtie\_\theta S=\sigma\_\theta(R\times S) \\]

The predicate may use:

```plaintext
=
<>
<
>
<=
>=
AND
OR
```

Example:

```sql
SELECT *
FROM transactions t
JOIN risk_thresholds r
    ON t.amount > r.minimum_amount;
```

This is a non-equi join because the relationship uses an inequality.

## **2.3 Equi-join**

An equi-join uses equality predicates.

\\[ R\bowtie\_{R.k=S.k}S \\]

```sql
SELECT
    t.transaction_id,
    a.customer_id
FROM transactions t
JOIN accounts a
    ON t.account_id = a.account_id;
```

Equi-joins are particularly important because equality keys enable efficient hash and sort-merge algorithms.

## **2.4 SQL bag semantics**

Classical relational algebra is commonly described using sets.

SQL generally operates using bags, also called multisets.

Duplicate rows can exist, and joins preserve multiplicities.

If a key occurs three times in the left relation and four times in the right relation, an equality join produces:

\\[ 3\times4=12 \\]

matching rows for that key.

This is not an optimizer defect. It is the correct logical result of the join.

## **2.5 Join types**

Consider these relations:

| Left ID | Left value |
| ------- | ---------- |
| 1       | A          |
| 2       | B          |
| 3       | C          |

| Right ID | Right value |
| -------- | ----------- |
| 2        | X           |
| 3        | Y           |
| 4        | Z           |

**Inner join**

Output IDs: 2, 3

**Left outer join**

Output IDs: 1, 2, 3

**Right outer join**

Output IDs: 2, 3, 4

**Full outer join**

Output IDs: 1, 2, 3, 4

**Left semi join**

Output IDs: 2, 3 — left columns only

**Left anti join**

Output IDs: 1 — left columns only

Conceptual key membership diagrams. Actual SQL join multiplicity also depends on duplicate keys.

## **2.6 SQL and PySpark syntax**

| Logical operation | Spark SQL         | PySpark `how` |
| ----------------- | ----------------- | ------------- |
| Inner             | `INNER JOIN`      | `inner`       |
| Left outer        | `LEFT JOIN`       | `left`        |
| Right outer       | `RIGHT JOIN`      | `right`       |
| Full outer        | `FULL OUTER JOIN` | `full`        |
| Cross             | `CROSS JOIN`      | `cross`       |
| Left semi         | `LEFT SEMI JOIN`  | `left_semi`   |
| Left anti         | `LEFT ANTI JOIN`  | `left_anti`   |

```python
joined = transactions.join(
    accounts,
    on="account_id",
    how="inner"
)
```

Equivalent SQL:

```sql
SELECT *
FROM transactions
INNER JOIN accounts
USING (account_id);
```

## **2.7 Left semi join**

A semi join returns left-side rows for which at least one right-side match exists.

\\[ R\ltimes S \\]

```python
valid_transactions = transactions.join(
    accounts,
    on="account_id",
    how="left_semi"
)
```

It does not return right-side attributes.

If a transaction matches five reference records, the semi join still returns that input transaction once.

This makes semi joins useful for existence checks.

## **2.8 Left anti join**

An anti join returns left-side rows without a matching right-side record.

```python
orphan_transactions = transactions.join(
    accounts,
    on="account_id",
    how="left_anti"
)
```

SQL:

```sql
SELECT t.*
FROM transactions t
LEFT ANTI JOIN accounts a
    ON t.account_id = a.account_id;
```

This is an essential data-quality operation for identifying orphan accounts, missing customers and absent FX rates.

## **2.9 Null-safe joins**

Ordinary SQL equality follows three-valued logic.

| Left key | Right key | `=`     | Null-safe equality |
| -------- | --------- | ------- | ------------------ |
| A001     | A001      | TRUE    | TRUE               |
| A001     | A002      | FALSE   | FALSE              |
| NULL     | A001      | UNKNOWN | FALSE              |
| NULL     | NULL      | UNKNOWN | TRUE               |

Spark SQL null-safe equality:

```sql
SELECT *
FROM left_table l
JOIN right_table r
    ON l.key <=> r.key;
```

PySpark:

```python
joined = left.alias("l").join(
    right.alias("r"),

    F.col("l.key").eqNullSafe(
        F.col("r.key")
    ),

    "inner"
)
```

Do not use null-safe equality automatically for financial foreign keys. Two missing account identities do not establish that two records belong to the same account.

## **2.10 Composite join keys**

Exchange rates typically require more than a currency code.

```python
valued = transactions.join(
    exchange_rates,
    on=["business_date", "currency"],
    how="left"
)
```

Mathematically:

\\[ K=(business\\\_date,currency) \\]

Both components must match.

Joining only on currency could match a transaction against every historical exchange rate for that currency.

## **2.11 USING versus ON**

```sql
SELECT *
FROM transactions t
JOIN accounts a
USING (account_id);
```

The common join key appears once in the output.

By contrast:

```sql
SELECT *
FROM transactions t
JOIN accounts a
ON t.account_id = a.account_id;
```

Both input key columns can remain in the output.

For complex joins, explicitly project the required columns:

```python
result = (
    transactions.alias("t")
    .join(
        accounts.alias("a"),
        F.col("t.account_id") == F.col("a.account_id")
    )
    .select(
        "t.*",
        F.col("a.customer_id"),
        F.col("a.product_id")
    )
)
```

This prevents ambiguous column resolution and accidental propagation of unnecessary attributes.

## **2.12 Natural joins**

A natural join automatically uses common column names as join keys.

```sql
SELECT *
FROM transactions
NATURAL JOIN accounts;
```

This is dangerous in production because adding a new identically named column can silently change the join predicate.

Prefer explicit `ON` or `USING` clauses.

## **2.13 Self joins**

A self join integrates a relation with another logical instance of itself.

Example: finding pairs of transactions belonging to the same account.

```sql
SELECT
    a.transaction_id,
    b.transaction_id
FROM transactions a
JOIN transactions b
    ON a.account_id = b.account_id
   AND a.transaction_id < b.transaction_id;
```

The inequality prevents self-matches and duplicate symmetric pairs.

For an account containing \\(n\\) transactions, the number of unordered transaction pairs is:

\\[ \binom n2=\frac{n(n-1)}2 \\]

From Lesson 22, the largest account in our normal workload contained 4,005 transactions.

A pairwise self join on that account alone could produce:

\\[ \frac{4005\times4004}{2} =8,018,010 \\]

pairs.

This demonstrates why join cardinality must be calculated before running pairwise fraud-detection or transaction-comparison workloads.

# **3. Join cardinality, selectivity and referential integrity**

## **3.1 Exact equi-join cardinality**

Let \\(f_R(k)\\) represent the frequency of key \\(k\\) in relation \\(R\\).

Let \\(f_S(k)\\) represent its frequency in relation \\(S\\).

For an ordinary equality inner join:

\\[ |R\bowtie S| = \sum\_{k\ne NULL}f_R(k)f_S(k) \\]

This formula is more informative than simply multiplying average frequencies because it captures key-specific skew.

For example:

| Key   | Left frequency | Right frequency | Output |
| ----- | -------------- | --------------- | ------ |
| A001  | 100            | 1               | 100    |
| A002  | 50             | 2               | 100    |
| A003  | 20             | 0               | 0      |
| Total | 170            | 3               | 200    |

The join loses 20 unmatched transactions and duplicates 50 matched transactions.

A simple total row-count check would not fully explain these defects.

## **3.2 Relationship cardinalities**

| Relationship | Left multiplicity | Right multiplicity | Typical example                      |
| ------------ | ----------------- | ------------------ | ------------------------------------ |
| One-to-one   | 1                 | 1                  | Account and current account settings |
| Many-to-one  | N                 | 1                  | Transactions and accounts            |
| One-to-many  | 1                 | N                  | Account and transactions             |
| Many-to-many | N                 | M                  | Customers and jointly owned accounts |

For banking enrichment, many-to-one joins are common.

If every transaction has exactly one matching account:

\\[ |Transactions\bowtie Accounts| = |Transactions| \\]

This equality is a consequence of validated reference uniqueness and complete foreign-key coverage.

## **3.3 Cardinality estimation using distinct values**

A common simplified equi-join estimation model is:

\\[ \widehat{|R\bowtie S|} = \frac{|R||S|} {\max(V(R,k),V(S,k))} \\]

where \\(V(R,k)\\) is the number of distinct join-key values in relation \\(R\\).

Assume:

```plaintext
Transactions:                  20,000
Accounts:                       2,000
Distinct transaction accounts:  2,000
Distinct reference accounts:    2,000
```

Then:

\\[ \frac{20000\times2000}{2000} =20000 \\]

This estimate assumes suitable key-domain containment and distribution characteristics.

It can become inaccurate when:

- Key distributions are heavily skewed.
- Join columns are correlated.
- Statistics are stale.
- Key domains do not overlap.
- Reference keys are duplicated.
- Filters change the effective distributions.

Spark's actual estimation logic is more nuanced and depends on available statistics, join type and runtime version.

## **3.4 Join selectivity**

Join selectivity can be expressed as:

\\[ s_J= \frac{|R\bowtie S|}{|R||S|} \\]

For 20,000 transactions and 2,000 accounts with exactly one match per transaction:

\\[ s_J= \frac{20000}{40000000} =0.0005 \\]

Therefore, only 0.05% of all possible Cartesian pairs are valid.

A good physical join algorithm avoids evaluating the remaining 99.95% of impossible pairs individually.

## **3.5 Fan-out calculator**

### **Reference duplication and join fan-out**

Transaction rows: 20,000Reference matches for affected transactions: 2Affected transactions: 20%

Joined rows

# **24,000**

Excess rows

# **4,000**

Fan-out factor

# **1.200×**

Row-count inflation

# **20.00%**

Assumes unaffected transactions each have one reference match and no transactions are orphaned. Monetary inflation depends on the affected transaction amounts.

## **3.6 Reference-key uniqueness**

Before joining a fact table to a reference table:

```python
duplicate_accounts = (
    accounts
    .groupBy("account_id")
    .count()
    .filter(F.col("count") > 1)
)
```

Validate null keys independently:

```python
null_accounts = accounts.filter(
    F.col("account_id").isNull()
)
```

Production gate:

```python
if duplicate_accounts.limit(1).count():
    raise ValueError("DUPLICATE_ACCOUNT_KEY")

if null_accounts.limit(1).count():
    raise ValueError("NULL_ACCOUNT_KEY")
```

A `dropDuplicates(["account_id"])` operation is not a sufficient resolution policy.

When conflicting reference records exist, arbitrary record selection can change customer attribution, product classification and financial reporting.

## **3.7 Referential-integrity accounting**

For a validated unique reference relation:

\\[ N\_{input}=N\_{matched}+N\_{orphan} \\]

Use semi and anti joins to calculate these independently.

```python
matched = transactions.join(
    accounts, "account_id", "left_semi"
)

orphans = transactions.join(
    accounts, "account_id", "left_anti"
)

assert (
    matched.count() + orphans.count()
    == transactions.count()
)
```

After validating reference uniqueness:

```python
enriched = transactions.join(
    accounts, "account_id", "left"
)

assert enriched.count() == transactions.count()
```

Row-count equality alone is still insufficient for complete financial validation. Transaction identity, amount, currency, business date and reference attribution must also be checked.

# **4. Temporal joins and point-in-time correctness**

## **4.1 Why ordinary reference joins are insufficient**

A customer can change segment over time.

| Customer | Segment | Valid from | Valid to   |
| -------- | ------- | ---------- | ---------- |
| C001     | RETAIL  | 2026-01-01 | 2026-07-01 |
| C001     | PREMIUM | 2026-07-01 | NULL       |

A transaction posted in March must be attributed to RETAIL, even if the customer's current segment is PREMIUM.

Using only the current reference state introduces historical misclassification.

## **4.2 Effective-dated join**

Use half-open intervals:

\\[ [valid\\\_from,valid\\\_to) \\]

A transaction at time \\(t\\) matches a reference version when:

\\[ valid\\\_from\le t\<valid\\\_to \\]

For an open-ended version, the upper bound is treated as unbounded.

The boundary instant belongs to the new version, preventing double matches at adjacent interval boundaries.

SQL:

```sql
SELECT
    t.transaction_id,
    t.posted_at,
    c.segment
FROM transactions t
LEFT JOIN customer_history c
    ON t.customer_id = c.customer_id
   AND t.posted_at >= c.valid_from
   AND (
       t.posted_at < c.valid_to
       OR c.valid_to IS NULL
   );
```

PySpark:

```python
t = transactions.alias("t")
c = customer_history.alias("c")

condition = (
    (F.col("t.customer_id") == F.col("c.customer_id"))
    & (F.col("t.posted_at") >= F.col("c.valid_from"))
    & (
        (F.col("t.posted_at") < F.col("c.valid_to"))
        | F.col("c.valid_to").isNull()
    )
)

result = t.join(c, condition, "left")
```

## **4.3 Interval integrity**

For each business key, effective intervals must satisfy:

\\[ start_i\<end_i \\]

and, for nonoverlapping consecutive intervals:

\\[ end_i\le start\_{i+1} \\]

Possible defects:

| Defect                        | Consequence                    |
| ----------------------------- | ------------------------------ |
| Overlapping intervals         | Multiple reference matches     |
| Gaps between intervals        | Missing historical attribution |
| Reversed interval             | Invalid reference version      |
| Multiple open-ended intervals | Ambiguous current state        |
| Null effective start          | Undefined validity             |

Use window functions such as `lag()` or `lead()` to identify interval conflicts. For arbitrary overlapping intervals, a running maximum of previous end times is more robust than comparing only the immediately preceding interval.

## **4.4 Point-in-time versus latest-value joins**

A point-in-time join answers:

> What information was valid at the transaction's business time?

A latest-value join answers:

> What is the current reference information?

A bitemporal join adds a second time dimension:

```plaintext
Business valid time:
    When the information was true.

System recorded time:
    When the organization learned or recorded it.
```

For reproducible historical financial reporting, both dimensions may be necessary.

## **4.5 Range joins**

Range joins match a point against an interval or two overlapping intervals.

Example:

```sql
SELECT *
FROM transactions t
JOIN risk_bands r
    ON t.amount >= r.lower_amount
   AND t.amount < r.upper_amount;
```

General range joins may require expensive candidate comparisons.

Databricks provides range-join optimizations in supported environments, including bin-based techniques.

Conceptually, binning divides the domain into intervals of width \\(b\\):

\\[ bin(x)=\left\lfloor\frac{x}{b}\right\rfloor \\]

Candidate matching can first use bin equality, followed by the original exact range predicate.

A small bin size can reduce false candidates but increase interval replication. A large bin size can increase candidate comparisons.

The correct bin size depends on interval-length distribution and data skew.

## **4.6 Actual discovery: historical customer versions in our M01 fixtures**

The first execution of the Lesson 23 reference-key validation exposed an important feature of our original banking dataset.

The customer reference file contains **1,001 records but only 1,000 distinct customer identities**.

The additional record is not an accidental duplicate. It represents an effective-dated customer version.

The actual records for customer `C0001` are:

| Attribute          | Version 1        | Version 2        |
| ------------------ | ---------------- | ---------------- |
| Customer ID        | C0001            | C0001            |
| Segment            | RETAIL           | PREMIER          |
| Status             | ACTIVE           | ACTIVE           |
| Effective UTC time | 2026-01-01 00:00 | 2026-12-26 00:00 |
| Source version     | 1                | 2                |

A uniqueness constraint on `customer_id` alone is therefore incorrect for this historical reference dataset.

The appropriate version identity must incorporate the effective time or source version.

This discovery required changing the laboratory from a simple unique customer lookup to a point-in-time customer lookup.

## **4.7 Actual financial workload fan-out**

The following results were obtained using the original M01 transactions and customer history.

| Dataset         | Original transactions | Naive customer join | Point-in-time join |
| --------------- | --------------------- | ------------------- | ------------------ |
| Golden baseline | 100                   | 110                 | 100                |
| Normal workload | 20,000                | 24,014              | 20,000             |
| CDC live state  | 101                   | 112                 | 101                |

06.5K13K19.5K26KNaive customer joinPoint-in-time join

The naive join would generate 4,014 excess transaction records:

\\[ \frac{4014}{20000}\times100=20.07\\% \\]

This is an actual cardinality defect demonstrated using our original fixtures.

## **4.8 Constructing effective intervals**

The original customer file contains `effective_at` but does not explicitly provide `valid_to`.

We can derive the upper boundary from the next version.

```python
from pyspark.sql import Window
from pyspark.sql import functions as F

w = (
    Window
    .partitionBy("customer_id")
    .orderBy("effective_at")
)

customer_history = (
    customers
    .withColumn(
        "valid_from",
        F.to_timestamp("effective_at")
    )
    .withColumn(
        "valid_to",
        F.lead("valid_from").over(w)
    )
)
```

Before deriving these intervals, validate uniqueness of:

```plaintext
customer_id + effective_at
```

The standalone experiment uses an equivalent latest-effective-version-at-or-before-posting-time lookup for these original UTC records.

# **5. Physical join algorithms and distributed execution**

Logical join semantics describe which rows must be returned.

Physical join algorithms describe how those rows are found.

A logical inner join can potentially be implemented using several different physical algorithms.

## **5.1 Physical algorithm overview**

| Algorithm                  | Equality key required | Typical complexity                      | Primary resource      |
| -------------------------- | --------------------- | --------------------------------------- | --------------------- |
| Nested-loop join           | No                    | \\(O(NM)\\)                             | CPU                   |
| Hash join                  | Yes                   | Expected \\(O(N+M+K)\\)                 | Memory                |
| Sort-merge join            | Yes, sortable         | \\(O(N\log N+M\log M+K)\\)              | Sorting, memory, I/O  |
| Broadcast hash join        | Yes                   | Expected linear local work              | Broadcast memory      |
| Shuffled hash join         | Yes                   | Expected linear local work plus shuffle | Network and memory    |
| Broadcast nested-loop join | No                    | Potentially quadratic                   | CPU and broadcast     |
| Cartesian product          | No                    | \\(O(NM)\\)                             | CPU and output volume |

Here, \\(K\\) represents the number of output pairs.

No join algorithm can avoid the fundamental cost of producing a genuinely large required output.

## **5.2 Nested-loop join**

The simplest join algorithm examines every possible pair.

```python
def nested_loop_join(left, right):

    result = []

    for l in left:

        for r in right:

            if l["account_id"] == r["account_id"]:
                result.append((l, r))

    return result
```

For ordinary SQL semantics, null-key matches must additionally be excluded.

Time complexity:

\\[ T(N,M)=NM \\]

Output space:

\\[ O(K) \\]

If results are streamed rather than materialized, additional output-buffer memory can be much smaller.

For 20,000 transactions and 2,000 accounts:

\\[ 20000\times2000=40,000,000 \\]

candidate comparisons.

## **5.3 Block nested-loop join**

A block nested-loop algorithm processes batches rather than individual outer records.

```plaintext
Read outer block
    ↓
Scan inner relation
    ↓
Compare against outer block
    ↓
Emit matches
    ↓
Read next outer block
```

For \\(B_R\\) outer pages, \\(B_S\\) inner pages and \\(M\\) available buffer pages, a simplified page-I/O model is:

\\[ Cost=B_R+ \left\lceil\frac{B_R}{M-2}\right\rceil B_S \\]

This is a classical database cost model, not a literal description of every Spark nested-loop implementation.

## **5.4 Hash join architecture**

A hash join has two primary phases.

1. Build a hash-based lookup structure from one input.
2. Probe that structure using keys from the other input.

## **5.5 Hash-table multiplicity**

A general hash join cannot assume one record per key.

Its lookup structure must preserve duplicate matches:

```python
{
    "A001": [record_1, record_2],
    "A002": [record_3]
}
```

If three probe rows match `A001`, six output pairs must be generated.

The hash table accelerates candidate discovery. It does not change relational multiplicity.

## **5.6 Hash join cost model**

Expected build cost:

\\[ C\_{build}\approx M c_b \\]

Expected probe cost:

\\[ C\_{probe}\approx N c_p \\]

Output cost:

\\[ C\_{output}\approx K c_o \\]

Total:

\\[ C_H\approx Mc_b+Nc_p+Kc_o \\]

This assumes a suitable hash distribution and manageable collisions.

Worst-case behavior can be much worse, particularly if many distinct keys collide or the output itself is very large.

## **5.7 Hash-table memory model**

A simplified estimate is:

\\[ Memory_H\approx M(W_k+W_v+W_o)+B \\]

where:

- \\(W_k\\): key width.
- \\(W_v\\): stored value width.
- \\(W_o\\): per-entry overhead.
- \\(B\\): bucket and allocator overhead.

For a bucket-array load factor \\(\alpha\\):

\\[ BucketCount\approx\frac{M}{\alpha} \\]

Actual Spark hashed-relation memory depends on representation, key type, allocator behavior and runtime implementation.

## **5.8 Sort-merge join**

A sort-merge join sorts both inputs by their join keys, then scans the sorted sequences.

The merge phase advances the smaller key until both keys match.

When equal keys have multiple records, it must generate the Cartesian product of those equal-key groups.

## **5.9 Sort-merge cost**

Without existing ordering:

\\[ T\_{SMJ} = O(N\log N+M\log M+N+M+K) \\]

With compatible pre-existing ordering:

\\[ T\_{merge}=O(N+M+K) \\]

Sorting can use external spill when data exceeds available memory.

Sort-merge joins can still experience memory pressure when one matching key has an exceptionally large group of records.

## **5.10 Broadcast hash join**

A broadcast hash join distributes a small build relation to executors so each executor can independently join its local portion of the larger relation.

The large fact relation need not be repartitioned specifically for the broadcast join.

A conventional Spark plan might contain:

```plaintext
BroadcastHashJoin [account_id], [account_id], Inner, BuildRight
:- Scan transactions
+- BroadcastExchange HashedRelationBroadcastMode
   +- Scan accounts
```

PySpark:

```python
enriched = transactions.join(
    F.broadcast(accounts),
    on="account_id",
    how="inner"
)
```

## **5.11 Broadcast exchange execution sequence**

ExecutorsBroadcast exchangeBuild-side executionDriverExecutorsBroadcast exchangeBuild-side executionDriverExecute small-side planMaterialized build rowsConstruct broadcast representationDistribute broadcast blocksSchedule streamed-side tasksObtain hashed relationProbe using local fact rowsCompletion and metrics

Broadcast distribution uses Spark's broadcast mechanisms rather than requiring a separate complete driver transmission to every task.

The broadcast representation is normally shared or reused within an executor, although concurrent execution and implementation details affect actual memory consumption.

## **5.12 Broadcast memory and network calculations**

Assume:

```plaintext
Build relation:             80 MiB
Executors:                  12
Hashed representation:      1.6 × serialized size
```

Estimated hashed representation per executor:

\\[ 80\times1.6=128\ MiB \\]

Aggregate executor memory:

\\[ 12\times128=1536\ MiB \\]

Approximately 1.5 GiB across executors.

Logical broadcast payload delivery volume:

\\[ 12\times80=960\ MiB \\]

This is a simplified replication model. Actual network traffic depends on broadcast topology, compression, block reuse and executor placement.

A table that appears small on disk may expand substantially when decoded and converted into a hashed relation.

## **5.13 Shuffled hash join**

A shuffled hash join repartitions both inputs by compatible join keys.

Each corresponding partition pair is then joined locally using a hash table.

```plaintext
Transactions                    Accounts
     │                              │
Hash partition by key       Hash partition by key
     │                              │
     ├──────── Partition 0 ─────────┤
     ├──────── Partition 1 ─────────┤
     ├──────── Partition 2 ─────────┤
     └──────── Partition 3 ─────────┘
                    │
              Local hash joins
```

A possible physical plan:

```plaintext
ShuffledHashJoin [account_id], [account_id], Inner, BuildRight
:- Exchange hashpartitioning(account_id, 200)
:  +- Scan transactions
+- Exchange hashpartitioning(account_id, 200)
   +- Scan accounts
```

Unlike a broadcast join, the complete build relation is not replicated to every executor.

The key risk is whether each build partition fits into the available task execution memory.

## **5.14 Distributed sort-merge join**

A typical sort-merge plan requires both compatible partitioning and ordering.

```plaintext
SortMergeJoin [account_id], [account_id], Inner
:- Sort [account_id ASC NULLS FIRST]
:  +- Exchange hashpartitioning(account_id, 200)
:     +- Scan transactions
+- Sort [account_id ASC NULLS FIRST]
   +- Exchange hashpartitioning(account_id, 200)
      +- Scan accounts
```

The shuffle co-locates matching keys.

The sort establishes the ordering required by the merge algorithm.

## **5.15 EnsureRequirements**

`EnsureRequirements` is a physical-plan preparation rule responsible for satisfying operator distribution and ordering requirements.

Conceptually:

```plaintext
Physical join operator
    ↓
Required child distribution
    ↓
Compare with existing output partitioning
    ↓
Insert Exchange if necessary
    ↓
Compare required and existing ordering
    ↓
Insert Sort if necessary
```

An exchange is not inherently required for every join.

Compatible existing partitioning, supported storage-partitioned joins or broadcast execution can avoid some redistribution.

## **5.16 Broadcast nested-loop join**

When an efficient equality key is unavailable, Spark can use a broadcast nested-loop join where the join type and available build side permit it.

Example:

```sql
SELECT *
FROM transactions t
JOIN thresholds r
    ON t.amount > r.minimum_amount;
```

Broadcasting a small threshold relation reduces redistribution but does not eliminate the predicate-comparison cost.

For 20,000 transactions and 100 thresholds:

\\[ 20,000\times100=2,000,000 \\]

potential comparisons.

## **5.17 CartesianProductExec**

`CartesianProductExec` is a conventional Spark physical operator used for applicable Cartesian or non-equi inner-join execution.

It pairs records across input partition combinations.

For \\(P\\) left partitions and \\(Q\\) right partitions, the Cartesian execution structure can involve:

\\[ P\times Q \\]

partition combinations.

For 200 partitions on each side:

\\[ 200\times200=40,000 \\]

combinations.

The exact number of scheduled tasks and execution behavior depends on the physical plan.

# **6. Catalyst join planning and physical optimization**

## **6.1 Join planning architecture**

Recall the Catalyst architecture from Lesson 17.

SQL / DataFrame joinUnresolved logical JoinAnalyzerResolve keys, attributes andtypesAnalyzed logical JoinLogical optimizerPredicate pushdownColumn pruningJoin reorderingOptimized logical planPhysical JoinSelectionstrategyBroadcast hash joinShuffled hash joinSort-merge joinNested-loop or Cartesian joinEnsureRequirementsAdaptive Query ExecutionExecutor execution

## **6.2 Extracting equi-join keys**

Consider:

```sql
SELECT *
FROM transactions t
JOIN customer_history c
    ON t.customer_id = c.customer_id
   AND t.posted_at >= c.valid_from
   AND t.posted_at < c.valid_to;
```

The condition contains:

```plaintext
Equality key:
    t.customer_id = c.customer_id

Residual predicates:
    t.posted_at >= c.valid_from
    t.posted_at < c.valid_to
```

Catalyst can potentially extract the equality key and select an efficient equi-join algorithm.

The residual predicates are evaluated against candidate matches.

Therefore, a join containing inequality predicates does not necessarily require a pure nested-loop algorithm.

## **6.3 Predicate pushdown**

Original query:

```sql
SELECT
    t.transaction_id,
    a.product_id
FROM transactions t
JOIN accounts a
    ON t.account_id = a.account_id
WHERE t.currency = 'SGD';
```

Conceptual optimized plan:

```plaintext
Join
├── Filter currency = SGD
│   └── Transactions
└── Accounts
```

Rather than joining all 20,000 transactions, the original normal workload contains 7,221 SGD transactions.

Potential reduction in fact-side join input:

\\[ 20000-7221=12779 \\]

\\[ Reduction=63.895\\% \\]

This is based on the original workload's known SGD cardinality.

The actual physical benefit depends on scan pruning, partitioning, selected join algorithm and optimizer behavior.

## **6.4 Outer-join predicate placement**

These two queries are not generally equivalent.

Query A:

```sql
SELECT *
FROM transactions t
LEFT JOIN accounts a
    ON t.account_id = a.account_id
WHERE a.status = 'ACTIVE';
```

Query B:

```sql
SELECT *
FROM transactions t
LEFT JOIN accounts a
    ON t.account_id = a.account_id
   AND a.status = 'ACTIVE';
```

Query A removes rows whose right-side status is null, including unmatched transactions.

Query B preserves every left-side transaction, producing null right-side fields when no active account matches.

Catalyst may simplify Query A into an inner join when the filter rejects null-extended rows.

This is a valid optimization because the logical semantics already permit it.

## **6.5 Column pruning before joins**

Avoid broadcasting unnecessary columns.

```python
account_lookup = accounts.select(
    "account_id",
    "customer_id",
    "branch_id",
    "product_id"
)
```

Compare with:

```python
F.broadcast(accounts)
```

when the original accounts table contains many unused fields.

For two million reference records:

```plaintext
Original row width:   500 bytes
Required row width:    40 bytes
```

Original logical size:

\\[ 2,000,000\times500=1,000,000,000 \\]

Projected logical size:

\\[ 2,000,000\times40=80,000,000 \\]

The modeled reduction is 92%.

Catalyst may already perform this pruning automatically, but explicit projection makes the intended interface clear.

## **6.6 Join reordering**

Consider:

\\[ T\bowtie A\bowtie C\bowtie P \\]

where:

```plaintext
T = Transactions
A = Accounts
C = Customers
P = Products
```

Possible join orders include:

```plaintext
((T ⋈ A) ⋈ C) ⋈ P

T ⋈ ((A ⋈ C) ⋈ P)

(T ⋈ A) ⋈ (C ⋈ P)
```

The final form is only appropriate when valid join predicates and relational semantics permit it.

Join ordering can significantly change intermediate cardinality and execution cost.

For inner joins, associativity and commutativity provide optimization opportunities.

Outer joins, semi joins, anti joins and temporal predicates introduce additional restrictions.

## **6.7 Cost-based optimization**

Spark's cost-based optimizer can use statistics such as:

| Statistic                  | Purpose                             |
| -------------------------- | ----------------------------------- |
| Table size in bytes        | Broadcast eligibility and cost      |
| Row count                  | Intermediate cardinality estimation |
| Distinct-value count       | Equality selectivity                |
| Null count                 | Null-related selectivity            |
| Minimum and maximum        | Range overlap estimation            |
| Average column length      | Row-width estimation                |
| Histograms where available | Distribution estimation             |

For supported catalog tables:

```sql
ANALYZE TABLE workspace.banking_silver.accounts
COMPUTE STATISTICS;
```

Column statistics:

```sql
ANALYZE TABLE workspace.banking_silver.accounts
COMPUTE STATISTICS FOR COLUMNS account_id;
```

These commands require compatible tables and permissions.

Inspect relevant configuration:

```python
spark.conf.get("spark.sql.cbo.enabled")
spark.conf.get("spark.sql.cbo.joinReorder.enabled")
```

Do not assume cost-based join reordering is enabled merely because Spark supports it.

## **6.8 Join strategy selection**

A simplified conceptual decision tree:

Conceptual selection model, not a literal reproduction of Spark's version-specific strategy precedence.

## **6.9 Join hints**

Spark SQL supports strategy hints such as:

```sql
SELECT /*+ BROADCAST(a) */
    t.transaction_id,
    a.customer_id
FROM transactions t
JOIN accounts a
    ON t.account_id = a.account_id;
```

Other common hints:

| Hint                   | Requested strategy                         |
| ---------------------- | ------------------------------------------ |
| `BROADCAST`            | Broadcast join                             |
| `MERGE`                | Sort-merge join                            |
| `SHUFFLE_HASH`         | Shuffled hash join                         |
| `SHUFFLE_REPLICATE_NL` | Shuffle-and-replicate nested-loop strategy |

PySpark:

```python
accounts.hint("broadcast")
```

```python
transactions.hint("merge")
```

Hints are not unconditional guarantees.

The requested strategy must support the join type, key types and other physical requirements.

## **6.10 Broadcast thresholds**

A commonly encountered Apache Spark default is:

```plaintext
spark.sql.autoBroadcastJoinThreshold = 10 MiB
```

Inspect the actual runtime rather than assuming this value:

```python
spark.conf.get(
    "spark.sql.autoBroadcastJoinThreshold"
)
```

A negative threshold can disable automatic broadcast selection in applicable Spark configurations.

A broadcast hint can request broadcasting above the automatic threshold, but it does not remove memory, timeout or implementation limits.

Related settings include:

```plaintext
spark.sql.broadcastTimeout
spark.sql.adaptive.autoBroadcastJoinThreshold
spark.sql.join.preferSortMergeJoin
```

Databricks runtime defaults and serverless configuration permissions can differ from open-source Spark.

# **7. Adaptive Query Execution, runtime filtering and skew engineering**

## **7.1 Static versus adaptive planning**

Before execution, Spark uses estimated statistics.

During execution, AQE can obtain actual query-stage statistics.

```plaintext
Initial physical plan
        ↓
Execute shuffle or broadcast query stage
        ↓
Collect runtime statistics
        ↓
Evaluate adaptive optimization rules
        ↓
Replan eligible remaining operations
        ↓
Final adaptive physical plan
```

AQE can address certain errors caused by stale or incomplete compile-time statistics.

## **7.2 Adaptive join conversion**

An initial plan may contain:

```plaintext
SortMergeJoin
```

After an upstream filter, the actual reference relation may be small enough for broadcasting.

AQE can potentially convert the remaining join to:

```plaintext
BroadcastHashJoin
```

This may avoid subsequent sorting and reduce remote shuffle reads through local shuffle reader optimizations.

However, shuffle stages already materialized before the conversion are not retroactively eliminated.

## **7.3 Skewed join partitions**

Let \\(L_i\\) denote the input workload assigned to partition \\(i\\).

Mean partition workload:

\\[ \bar L=\frac{\sum L_i}{P} \\]

A simple skew ratio:

\\[ S=\frac{\max L_i}{\bar L} \\]

A partition with ten times the mean workload may dominate stage completion even when all other tasks finish quickly.

## **7.4 Actual controlled skew experiment**

The original 20,000-row banking workload was assigned to eight simulated hash partitions using CRC32 account-key routing.

The hottest account was `A001`, containing 4,005 transactions.

The experiment then applied deterministic eight-way salting to that account and replicated only its reference record.

Original partitioning

Salted partitioning

02K4K6K8K01234567

Maximum partition before

# **6,003**

Maximum partition after

# **2,563**

Original max/mean ratio

# **2.4012×**

Salted max/mean ratio

# **1.0252×**

Maximum partition workload reduction:

\\[ 1-\frac{2563}{6003} =57.30\\% \\]

Reference rows increased from 2,000 to 2,007.

All 20,000 joined transaction-account pairs remained exactly equivalent.

These are actual standalone partition-assignment measurements, not native Spark task durations. The salted experiment also changes the hash input representation for non-hot keys, so the measured improvement includes that redistribution.

## **7.5 Salting mathematics**

For a hot key with frequency \\(f(k)\\) and \\(s\\) salt values:

\\[ ExpectedBucketLoad\approx\frac{f(k)}s \\]

For our hot account:

\\[ \frac{4005}{8}=500.625 \\]

transactions per salt value on average.

The corresponding reference record is replicated across all eight salt values.

The replication overhead for one unique reference record is:

\\[ s-1=7 \\]

additional records.

## **7.6 Deterministic salting in PySpark**

```python
from pyspark.sql import functions as F

salt_count = 8

salted_transactions = transactions.withColumn(
    "salt",

    F.when(
        F.col("account_id") == "A001",

        F.pmod(
            F.xxhash64("transaction_id"),
            F.lit(salt_count)
        )
    )
    .otherwise(F.lit(0))
    .cast("int")
)
```

Replicate the reference record:

```python
salted_accounts = (
    accounts
    .withColumn(
        "salt_values",

        F.when(
            F.col("account_id") == "A001",

            F.sequence(
                F.lit(0),
                F.lit(salt_count - 1)
            )
        )
        .otherwise(F.array(F.lit(0)))
    )
    .withColumn(
        "salt",
        F.explode("salt_values")
    )
    .drop("salt_values")
)
```

Join:

```python
salted_result = salted_transactions.join(
    salted_accounts,
    on=["account_id", "salt"],
    how="inner"
).drop("salt")
```

Validate the complete output against the unsalted join.

Do not assume that eight salt values necessarily map to eight different physical partitions. Hash collisions between salt-key combinations remain possible.

## **7.7 AQE skew-join optimization**

Spark can identify certain skewed shuffle partitions using both an absolute size threshold and a relative threshold based on the median partition size.

A conceptual criterion is:

\\[ B_i>Threshold \\]

and:

\\[ B_i>Factor\times Median(B) \\]

Common Apache Spark settings include:

```plaintext
spark.sql.adaptive.skewJoin.enabled
spark.sql.adaptive.skewJoin.skewedPartitionFactor
spark.sql.adaptive.skewJoin.skewedPartitionThresholdInBytes
```

Common defaults in established Spark releases are a factor of 5 and an absolute threshold of 256 MiB. Verify your runtime.

AQE may split eligible skewed shuffle partitions and replicate corresponding data from the other side as necessary.

This is different from manually changing the logical join keys using salting.

## **7.8 Dynamic partition pruning**

Suppose transactions are physically partitioned by `branch_id`.

A query filters a small branch dimension:

```sql
SELECT SUM(t.signed_amount)
FROM transactions t
JOIN branches b
    ON t.branch_id = b.branch_id
WHERE b.region = 'R1';
```

Dynamic partition pruning can potentially derive relevant branch IDs from the filtered dimension and avoid scanning irrelevant fact partitions.

Branch dimensionFilter region R1Relevant branch IDsDynamic partition pruningpredicatePartitioned fact storageEligible partitionsFact scanJoin

This requires a compatible physical storage layout and an eligible optimizer plan.

It is not equivalent to ordinary filtering after reading all fact partitions.

## **7.9 Runtime filtering**

Runtime filtering can use information from one join input to reduce the other input.

Examples include:

- Runtime Bloom filters.
- Dynamic partition pruning.
- Runtime semi-join reduction where supported.

For a Bloom filter with \\(m\\) bits, \\(n\\) inserted keys and \\(k\\) hash functions, approximate false-positive probability is:

\\[ p\approx(1-e^{-kn/m})^k \\]

Optimal hash count:

\\[ k\approx\frac mn\ln2 \\]

For ten bits per inserted key:

\\[ k\approx6.93 \\]

Approximately seven hash functions produce a false-positive probability near 0.82%.

A Bloom filter can reject definite nonmatches, but possible matches must still undergo the exact join predicate.

It must not introduce false negatives for valid inserted keys.

## **7.10 Photon considerations**

Databricks Photon provides native vectorized execution for supported operators, including applicable join workloads.

Potential benefits include:

- Reduced per-row interpretation overhead.
- Native memory representations.
- Vectorized hash-table operations.
- Efficient columnar processing.
- Improved CPU and memory locality.

Photon does not change logical join multiplicity.

A duplicate reference key, incorrect temporal predicate or many-to-many explosion remains a correctness problem regardless of the execution engine.

# **8. Apache Spark source-code architecture and SQL Server comparisons**

## **8.1 Source-code investigation map**

The following classes are central investigation targets in conventional Apache Spark SQL implementations.

| Source component                | Responsibility                                |
| ------------------------------- | --------------------------------------------- |
| `Join`                          | Logical relational join                       |
| `JoinType`                      | Logical join semantics                        |
| `ExtractEquiJoinKeys`           | Extract equality keys and residual predicates |
| `SparkStrategies.JoinSelection` | Select physical join candidates               |
| `JoinSelectionHelper`           | Strategy eligibility and size checks          |
| `BroadcastHashJoinExec`         | Broadcast hash execution                      |
| `ShuffledHashJoinExec`          | Partition-local hash execution                |
| `SortMergeJoinExec`             | Ordered merge execution                       |
| `BroadcastNestedLoopJoinExec`   | Broadcast predicate comparisons               |
| `CartesianProductExec`          | Cartesian execution                           |
| `HashedRelation`                | Hash-based build representation               |
| `BroadcastExchangeExec`         | Materialize broadcast data                    |
| `ShuffleExchangeExec`           | Redistribute data                             |
| `EnsureRequirements`            | Enforce physical requirements                 |
| `CostBasedJoinReorder`          | Statistics-based logical join reordering      |
| `OptimizeSkewedJoin`            | Adaptive skew handling                        |
| `DynamicJoinSelection`          | Adaptive strategy decisions                   |

## **8.2 Hash relation internals**

Conventional Spark SQL implementations include specialized hashed-relation representations, such as:

```plaintext
HashedRelation
├── UnsafeHashedRelation
└── LongHashedRelation
```

The exact classes and selection conditions depend on the Spark release.

A specialized single-long-key representation can avoid some general composite-key processing.

Composite keys commonly require a structured binary key representation.

Conceptual build sequence:

```plaintext
Read build row
    ↓
Evaluate join-key expressions
    ↓
Construct internal key
    ↓
Apply null-key semantics
    ↓
Insert key and row into hashed relation
    ↓
Preserve duplicate-key matches
```

Probe sequence:

```plaintext
Read streamed row
    ↓
Evaluate streamed-side key
    ↓
Lookup matching build rows
    ↓
Evaluate residual condition
    ↓
Apply join-type semantics
    ↓
Emit output rows
```

## **8.3 Sort-merge scanner internals**

A conceptual sort-merge scanner maintains:

```plaintext
Current streamed row
Current buffered-side row
Current matching key
Buffered matching rows
Residual join condition
```

For each matching key, the buffered-side records can be reused for multiple streamed-side rows.

When the buffered match group becomes large, applicable Spark implementations can use spillable buffering structures.

This is why a sort-merge join is not guaranteed to have negligible memory requirements.

## **8.4 Source-navigation entry points**

The relevant upstream directories are:

- [Spark physical join implementations](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution/joins?utm_source=chatgpt.com)
- [Spark exchange implementations](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution/exchange?utm_source=chatgpt.com)
- [Spark adaptive execution](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution/adaptive?utm_source=chatgpt.com)
- [Catalyst optimizer](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/optimizer?utm_source=chatgpt.com)

For reproducible source investigation, identify your Spark version and inspect the corresponding Git tag:

```bash
git clone https://github.com/apache/spark.git
cd spark

git tag --list 'v4.*'

# Select the tag corresponding to your runtime.
git grep -n 'object JoinSelection'
git grep -n 'class BroadcastHashJoinExec'
git grep -n 'class SortMergeJoinExec'
git grep -n 'class EnsureRequirements'
git grep -n 'class OptimizeSkewedJoin'
```

These are source investigation instructions and architecture explanations. I have not retrieved and inspected a pinned upstream source version during this lesson.

## **8.5 SQL Server physical join comparison**

| Engineering concern           | SQL Server                                | Spark SQL                       |
| ----------------------------- | ----------------------------------------- | ------------------------------- |
| Nested loops                  | Nested Loops operator                     | Nested-loop physical strategies |
| Hash join                     | Hash Match                                | Broadcast or shuffled hash join |
| Merge join                    | Merge Join                                | SortMergeJoinExec               |
| Parallel redistribution       | Repartition Streams                       | ShuffleExchangeExec             |
| Broadcast-like redistribution | Broadcast exchange in applicable plans    | BroadcastExchangeExec           |
| Sorting                       | Sort operator                             | SortExec                        |
| Memory pressure               | Query memory grants                       | Executor execution memory       |
| Spill storage                 | TempDB                                    | Executor local spill storage    |
| Adaptive behavior             | Adaptive Join and other adaptive features | Adaptive Query Execution        |
| Cardinality estimation        | SQL Server CE models                      | Catalyst statistics and CBO     |

## **8.6 Indexed nested-loop join**

SQL Server can efficiently execute a nested-loop join when the inner input supports an indexed lookup.

```plaintext
Outer transaction rows
        ↓
Nested Loops
        ↓
Index Seek on Accounts(account_id)
```

Simplified complexity:

\\[ O(N\log M+K) \\]

assuming an appropriate tree index and ignoring cache and page-access effects.

Spark generally does not execute a conventional per-row B-tree index seek against a DataFrame in the same manner.

Broadcast hash joins, file pruning and distributed partitioning address different aspects of the lookup problem.

## **8.7 SQL Server versus Spark execution-plan forensics**

SQL Server:

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    t.transaction_id,
    a.customer_id
FROM dbo.Transactions t
JOIN dbo.Accounts a
    ON t.account_id = a.account_id;
```

Inspect the actual execution plan for:

```plaintext
Estimated rows
Actual rows
Actual executions
Logical reads
Memory grant
Hash or sort spills
Parallel worker distribution
```

Spark:

```python
joined.explain("formatted")
joined.explain("cost")
```

Inspect the Spark UI or Databricks query profile for:

```plaintext
Input rows
Output rows
Broadcast data size
Shuffle read/write
Peak execution memory
Spill bytes
Task-duration distribution
Initial and final adaptive plans
```

The engineering methodology is the same: locate the operator responsible for amplification or resource consumption, quantify the problem and preserve result correctness while optimizing.

# **9. Join cost models and enterprise banking performance engineering**

## **9.1 Unified join cost model**

A distributed join involves more than CPU comparisons.

A simplified total resource cost is:

\\[ C\_{join}= C\_{scan}+C\_{shuffle}+C\_{broadcast} +C\_{sort}+C\_{build}+C\_{probe} +C\_{spill}+C\_{output} \\]

Elapsed time is additionally influenced by concurrency, task scheduling, resource contention and the critical path.

A join with lower total computational work can still have higher elapsed time if its work is concentrated into a small number of tasks.

## **9.2 Broadcast versus shuffle cost**

Assume:

```plaintext
Transaction relation:  100 GiB
Reference relation:    100 MiB
Executors:             20
Shuffle partitions:   200
```

For a conventional two-sided shuffle join, assuming neither input already satisfies distribution requirements:

\\[ B\_{shuffle}\approx100+0.0977 \\]

Approximately 100.098 GiB of logical shuffle input.

For broadcast:

\\[ B\_{broadcast}\approx20\times100 \\]

Approximately 2,000 MiB, or 1.953 GiB of logical replicated payload.

0 GiB30 GiB60 GiB90 GiB120 GiBTwo-sided shuffleBroadcast replication

These are simplified logical data-movement estimates, not measured network traffic. Compression, locality, broadcast topology and existing partitioning can materially change the actual cost.

## **9.3 Interactive broadcast cost calculator**

### **Distributed join resource model**

Fact relation: 100 GiBBuild relation: 100 MiBExecutors: 20Hashed representation expansion: 1.6×

Two-sided shuffle input

# **100.10 GiB**

Broadcast replication

# **1.95 GiB**

Build memory per executor

# **160.0 MiB**

Aggregate build memory

# **3.13 GiB**

Assumes one build representation per executor, full input redistribution for shuffle and no compression or existing partitioning benefits.

## **9.4 Shuffled hash join memory sizing**

Assume:

```plaintext
Build relation:         8 GiB
Shuffle partitions:     200
Hash expansion factor:  1.5
Concurrent tasks:       4 per executor
```

Mean build partition:

\\[ \frac{8192}{200}=40.96\ MiB \\]

Estimated hash memory per task:

\\[ 40.96\times1.5=61.44\ MiB \\]

Estimated concurrent build memory:

\\[ 4\times61.44=245.76\ MiB \\]

However, if one partition is ten times the mean:

\\[ 61.44\times10=614.4\ MiB \\]

That single task can consume more memory than the expected aggregate of four ordinary tasks.

Sizing from average partitions alone is unsafe.

## **9.5 Join strategy decision matrix**

| Workload                                     | Initial strategy to investigate                 |
| -------------------------------------------- | ----------------------------------------------- |
| Large fact, very small dimension             | Broadcast hash join                             |
| Two large sortable relations                 | Sort-merge join                                 |
| Moderately sized partition-local build input | Shuffled hash join                              |
| Small non-equi reference relation            | Broadcast nested-loop join                      |
| Existence validation                         | Semi join                                       |
| Orphan detection                             | Anti join                                       |
| Effective-dated customer history             | Equi-key join with temporal residual predicates |
| Large range-matching workload                | Eligible range-join optimization                |
| Heavily skewed large join                    | AQE, selective salting or data-model redesign   |
| Unnecessary many-to-many output              | Correct the analytical grain first              |

This is an investigation matrix, not a fixed rule for forcing join hints.

# **10. Actual implementation, regression testing and practical laboratories**

## **10.1 Lesson 23 implementation package**

The standalone relational integration laboratory was implemented and executed against the original banking fixtures.

**Lesson 23 — Banking Join Engineering Laboratory**

Python join algorithms, temporal reference integration, skew experiments, financial reconciliation and actual regression evidence.

Download lesson23-joins.zip

Package structure:

```plaintext
lesson23/
├── joins.py
├── test_joins.py
├── results.json
├── tests.txt
└── regression.txt
```

The package depends on the previous engineering artifacts. It does not regenerate or replace the original datasets.

## **10.2 Actual fixture and reference verification**

The original M01 fixture manifest was successfully verified.

| Source                 | Actual records | Distinct reference identities |
| ---------------------- | -------------- | ----------------------------- |
| Golden transactions    | 100            | 100                           |
| Normal transactions    | 20,000         | 20,000                        |
| Accounts               | 2,000          | 2,000                         |
| Customers              | 1,001          | 1,000                         |
| Branches               | 20             | 20                            |
| Products               | 12             | 12                            |
| Exchange rates         | 1,825          | 1,825 composite keys          |
| Manifest-covered files | 11             | 11 verified                   |

The customer history is the intentional exception to simple business-key uniqueness.

The actual M03 package and Lessons 19–22 packages were extracted into a common working directory. The Lesson 23 implementation imports the existing fixture verification, snapshot validation, typed aggregation and FX functionality through those modules.

## **10.3 Actual nested-loop implementation**

The following is the implementation used in the laboratory.

```python
def nested_loop(a, b):

    out = []
    work = 0

    for k, v in a:

        for j, w in b:

            work += 1

            if (
                k is not None
                and j is not None
                and k == j
            ):
                out.append((v, w))

    return out, work
```

Input records have the representation:

```python
(join_key, payload)
```

For transactions:

```python
("A001", "L02-T001")
```

For account references:

```python
("A001", "A001")
```

The simplified payload representation isolates join-key correctness and algorithm work.

## **10.4 Actual hash join implementation**

```python
from collections import defaultdict


def hash_join(a, b):

    index = defaultdict(list)

    for k, v in b:

        if k is not None:
            index[k].append(v)

    out = [
        (v, w)

        for k, v in a

        if k is not None

        for w in index.get(k, ())
    ]

    return out, len(a) + len(b)
```

The implementation preserves duplicate reference matches.

It does not silently overwrite an existing hash entry.

The work counter represents build-side and probe-side input visits. It is not an exact count of internal hash-table comparisons or CPU instructions.

## **10.5 Actual sort-merge join implementation**

```python
def merge_join(a, b):

    a = sorted(
        (x for x in a if x[0] is not None),
        key=lambda x: x[0]
    )

    b = sorted(
        (x for x in b if x[0] is not None),
        key=lambda x: x[0]
    )

    i = j = work = 0
    out = []

    while i < len(a) and j < len(b):

        work += 1

        k = a[i][0]
        q = b[j][0]

        if k < q:
            i += 1

        elif k > q:
            j += 1

        else:

            ii = i + 1
            jj = j + 1

            while ii < len(a) and a[ii][0] == k:
                ii += 1

            while jj < len(b) and b[jj][0] == q:
                jj += 1

            out.extend(
                (v, w)
                for _, v in a[i:ii]
                for _, w in b[j:jj]
            )

            i, j = ii, jj

    return out, work
```

The equal-key groups are expanded into all matching pairs.

The measured work counter records merge-loop head comparisons. It excludes sorting comparisons, equal-key group scanning and output construction.

This distinction is important when interpreting the experimental results.

## **10.6 Actual algorithm work comparisons**

| Dataset         | Nested-loop comparisons | Hash input visits | Merge head comparisons |
| --------------- | ----------------------- | ----------------- | ---------------------- |
| Golden baseline | 200,000                 | 2,100             | 10                     |
| Normal workload | 40,000,000              | 22,000            | 2,000                  |
| CDC live state  | 202,000                 | 2,101             | 10                     |

### **Normal workload — measured algorithm counters**

Nested-loop pair comparisons

40,000,000

Hash build/probe input visits

22,000

Merge-loop head comparisons

2,000

Logarithmic bar lengths. The counters represent different algorithmic operations and are not directly equivalent CPU-cost measurements.

For the normal workload:

\\[ \frac{40000000}{22000}=1818.18 \\]

The nested-loop pair-comparison count is approximately 1,818 times the hash input-visit count.

This is not a measured 1,818× runtime speedup.

All three implementations returned identical transaction-account pair multisets.

## **10.7 Actual duplicate-reference experiment**

A duplicate copy of the hottest account reference was deliberately introduced.

For the normal workload:

```plaintext
Original reference records:  2,000
Modified reference records:   2,001
Hot account:                  A001
Affected transactions:        4,005
```

The resulting inner join produced:

\\[ 20000+4005=24005 \\]

rows.

| Dataset         | Correct join | Duplicate-reference join | Excess rows |
| --------------- | ------------ | ------------------------ | ----------- |
| Golden baseline | 100          | 110                      | 10          |
| Normal workload | 20,000       | 24,005                   | 4,005       |
| CDC live state  | 101          | 112                      | 11          |

The reference uniqueness gate correctly rejected the modified reference input.

The original fixtures were not modified.

## **10.8 Actual reference uniqueness implementation**

```python
def unique(rows, key):

    result = {}

    for row in rows:

        k = key(row)

        if k is None or k in result:
            raise ValueError(
                "INVALID_REFERENCE_KEY"
            )

        result[k] = row

    return result
```

For a static account dimension:

```python
account_index = unique(
    accounts,
    lambda r: r["account_id"]
)
```

For the historical customer dimension:

```python
unique(
    customers,

    lambda r: (
        r["customer_id"],
        r["effective_at"]
    )
)
```

For FX reference data:

```python
rate_index = unique(
    rates,

    lambda r: (
        r["rate_date"],
        r["from_currency"],
        r["to_currency"]
    )
)
```

Production implementations should also explicitly reject null components within composite keys and validate field formats. The standalone uniqueness helper itself rejects a null key object and repeated keys, rather than recursively validating composite-key components.

## **10.9 Actual orphan detection experiment**

One synthetic unmatched account key was appended to each transaction input.

```python
left_with_orphan = left + [
    ("missing", "orphan")
]
```

The ordinary inner hash join returned exactly the original number of valid transaction matches.

The added orphan produced no match.

This experiment validates unmatched-key exclusion. The existing Lesson 20 quality implementation remains responsible for complete quarantine classification and rejected-record accounting.

## **10.10 Actual null and duplicate semantics tests**

Test relations:

```python
left = [
    (None, "n"),
    (1, "a"),
    (1, "b"),
    (2, "c")
]

right = [
    (None, "n"),
    (1, "x"),
    (1, "y")
]
```

Expected ordinary equality inner-join output:

```plaintext
(a, x)
(a, y)
(b, x)
(b, y)
```

All three actual join implementations returned this exact multiset.

The null keys did not match.

Null-safe equality was explained and prepared for native Spark testing, but was not implemented as a separate standalone join mode.

## **10.11 Actual point-in-time customer attribution**

For each transaction, the laboratory:

1. Resolved the account reference.
2. Obtained the associated customer history.
3. Selected customer versions effective at or before the transaction's posting time.
4. Chose the latest eligible version.
5. Preserved the original transaction identity and financial values.

Actual customer-segment attribution:

| Dataset         | RETAIL | PREMIER | Total  |
| --------------- | ------ | ------- | ------ |
| Golden baseline | 95     | 5       | 100    |
| Normal workload | 20,000 | 0       | 20,000 |
| CDC live state  | 96     | 5       | 101    |

RETAIL

PREMIER

0306090120Golden baselineCDC live state

This demonstrates why selecting the latest customer version globally would produce incorrect historical attribution.

The standalone implementation uses the original fixtures' consistently formatted UTC timestamps. A generalized production implementation should parse timestamps into typed instants before comparing them.

## **10.12 Actual multidimensional reference integration**

The laboratory verified the following relationship chain for every accepted transaction:

```plaintext
Transaction
    → Account
        → Effective-dated customer
        → Branch
        → Product

Transaction business date + currency
    → SGD exchange rate
```

Every original accepted transaction resolved the required references.

The experiment verifies reference membership and temporal attribution while preserving the original typed transaction tuple. It does not persist a fully denormalized banking dimension table.

## **10.13 Actual financial reconciliation**

The original M01 manifest controls were validated before the join experiments.

After joining and reference validation, the recovered typed transaction records were compared with the original records.

### **Golden baseline**

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

### **Original normal workload**

All 75 original date-and-currency reconciliation groups matched.

### **SGD-equivalent FX reconciliation**

| Dataset         | Transactions | SGD-equivalent net |
| --------------- | ------------ | ------------------ |
| Golden baseline | 100          | -235.5000          |
| Normal workload | 20,000       | -55,436.8113       |
| CDC live state  | 101          | -197.9044          |

All three datasets preserved exact financial reconciliation using the established Lesson 21 row-level HALF_UP rounding policy.

No new exchange-rate or monetary rounding policy was introduced.

## **10.14 Actual CDC replay and deterministic recovery**

The original M01 CDC engine was executed against the original four batches.

The resulting 101 live transactions were processed through the join laboratory.

All five final-state reconciliation groups matched the original manifest.

The four committed batches were replayed again, and the engine returned `REPLAY` for each batch. The final report remained unchanged.

Additionally, reversing both join inputs produced the same hash-join pair multiset.

This establishes deterministic result equivalence and committed-batch replay behavior. It does not establish native Spark executor-failure recovery.

The original financial publication gate remains blocked because the six intentional M01 quarantine exceptions remain unresolved.

## **10.15 Actual regression testing**

Local tests executed during Lesson 23

# **10 / 10 passed**

**Lesson 23 join engineering**

4/4 tests passed · 4.685 seconds

**Lesson 22 nested-data regression**

6/6 tests passed · 1.596 seconds

| Test                                          | Result |
| --------------------------------------------- | ------ |
| Empty join input                              | Passed |
| Duplicate and null-key semantics              | Passed |
| Reference uniqueness rejection                | Passed |
| Original fixture integration                  | Passed |
| Previous canonicalization regression          | Passed |
| Previous collection transformation regression | Passed |
| Previous duplicate JSON key regression        | Passed |
| Previous empty-array regression               | Passed |
| Previous nested integration regression        | Passed |
| Previous null-array regression                | Passed |

The full Lessons 13–21 performance and regression suites were not independently rerun.

## **10.16 Reproduce the actual laboratory**

Extract the packages into the same working directory:

```bash
mkdir banking-engineering

unzip banking-m03-execution-analysis.zip \
    -d banking-engineering

unzip lesson19-transformations.zip \
    -d banking-engineering

unzip lesson20-quality.zip \
    -d banking-engineering

unzip lesson21-scalars.zip \
    -d banking-engineering

unzip lesson22-nested.zip \
    -d banking-engineering

unzip lesson23-joins.zip \
    -d banking-engineering
```

Execute:

```bash
cd banking-engineering

python lesson23/joins.py
```

Run the regression tests:

```bash
cd lesson23

python -m unittest -v
```

The implementation uses standard-library Python and the previous engineering modules.

Do not disable Python assertions when executing the laboratory.

## **10.17 Practical PySpark laboratory A — join semantics**

The following native Spark laboratories are prepared for execution. They were not executed against a live Spark or Databricks runtime during this lesson.

```python
from pyspark.sql import functions as F

left = spark.createDataFrame(
    [
        (1, "A"),
        (2, "B"),
        (3, "C"),
        (None, "D")
    ],
    "id INT, left_value STRING"
)

right = spark.createDataFrame(
    [
        (2, "X"),
        (3, "Y"),
        (4, "Z"),
        (None, "W")
    ],
    "id INT, right_value STRING"
)
```

Execute:

```python
for how in [
    "inner",
    "left",
    "right",
    "full",
    "left_semi",
    "left_anti"
]:

    result = left.join(
        right,
        on="id",
        how=how
    )

    print(how, result.count())

    result.show()
```

Expected cardinalities:

| Join type | Expected rows |
| --------- | ------------- |
| Inner     | 2             |
| Left      | 4             |
| Right     | 4             |
| Full      | 6             |
| Left semi | 2             |
| Left anti | 2             |
| Cross     | 16            |

Null-safe inner join:

```python
null_safe = left.alias("l").join(
    right.alias("r"),

    F.col("l.id").eqNullSafe(
        F.col("r.id")
    ),

    "inner"
)

assert null_safe.count() == 3
```

## **10.18 Practical laboratory B — duplicate reference fan-out**

```python
facts = spark.createDataFrame(
    [
        ("T001", "A001", 100),
        ("T002", "A001", 200),
        ("T003", "A002", 300)
    ],
    """
    transaction_id STRING,
    account_id STRING,
    amount INT
    """
)

dimension = spark.createDataFrame(
    [
        ("A001", "RETAIL"),
        ("A001", "PREMIER"),
        ("A002", "RETAIL")
    ],
    "account_id STRING, segment STRING"
)
```

Execute:

```python
joined = facts.join(
    dimension,
    "account_id",
    "inner"
)

joined.show()

joined.agg(
    F.count("*"),
    F.sum("amount")
).show()
```

Expected:

```plaintext
Original rows:     3
Joined rows:       5
Original amount:   600
Joined amount:     900
```

The 50% monetary inflation is a correctness failure caused by invalid reference multiplicity for this intended static lookup.

## **10.19 Practical laboratory C — original governed banking hierarchy**

Reuse our Lesson 11 Unity Catalog structure.

```plaintext
workspace
├── banking_bronze
│   └── m01_fixtures
├── banking_silver
├── banking_gold
└── banking_control
```

The following assumes the original reference CSV files were uploaded into the established `reference` subdirectory. Adjust the path if you preserved the original `source` directory instead.

```python
root = (
    "/Volumes/workspace/banking_bronze/"
    "m01_fixtures"
)

reference = root + "/reference"
```

Load accounts using an explicit schema:

```python
accounts = (
    spark.read
    .option("header", True)
    .schema("""
        account_id STRING,
        customer_id STRING,
        branch_id STRING,
        product_id STRING,
        currency STRING,
        opening_balance DECIMAL(20,4),
        opened_at STRING,
        status STRING
    """)
    .csv(reference + "/accounts.csv")
)
```

Load customers:

```python
customers = (
    spark.read
    .option("header", True)
    .schema("""
        customer_id STRING,
        name_token STRING,
        country STRING,
        segment STRING,
        status STRING,
        effective_at STRING,
        source_version BIGINT
    """)
    .csv(reference + "/customers.csv")
)
```

Load branches:

```python
branches = (
    spark.read
    .option("header", True)
    .schema("""
        branch_id STRING,
        region STRING,
        country STRING,
        name STRING
    """)
    .csv(reference + "/branches.csv")
)
```

Load products:

```python
products = (
    spark.read
    .option("header", True)
    .schema("""
        product_id STRING,
        product_type STRING,
        product_name STRING
    """)
    .csv(reference + "/products.csv")
)
```

Load FX reference data:

```python
rates = (
    spark.read
    .schema("""
        rate_date DATE,
        from_currency STRING,
        to_currency STRING,
        rate STRING,
        source STRING,
        source_version BIGINT
    """)
    .json(reference + "/exchange_rates.jsonl")
)
```

Validate raw rate strings using the Lesson 21 decimal and domain rules before casting to `DECIMAL(20,8)`.

## **10.20 Practical laboratory D — reusable uniqueness validation**

```python
def validate_unique_keys(df, keys):

    null_condition = F.lit(False)

    for key in keys:

        null_condition = (
            null_condition
            | F.col(key).isNull()
        )

    if df.filter(null_condition).limit(1).count():

        raise ValueError(
            f"NULL_REFERENCE_KEY: {keys}"
        )

    duplicates = (
        df.groupBy(*keys)
        .count()
        .filter(F.col("count") > 1)
    )

    if duplicates.limit(1).count():

        raise ValueError(
            f"DUPLICATE_REFERENCE_KEY: {keys}"
        )

    return df
```

Execute:

```python
validate_unique_keys(
    accounts,
    ["account_id"]
)

validate_unique_keys(
    customers,
    ["customer_id", "effective_at"]
)

validate_unique_keys(
    branches,
    ["branch_id"]
)

validate_unique_keys(
    products,
    ["product_id"]
)

validate_unique_keys(
    rates,
    [
        "rate_date",
        "from_currency",
        "to_currency"
    ]
)
```

Expected original customer controls:

```python
assert customers.count() == 1001

assert (
    customers
    .select("customer_id")
    .distinct()
    .count()
    == 1000
)
```

## **10.21 Practical laboratory E — account and customer integration**

Start from the validated `accepted` DataFrame produced by Lesson 20, with Lesson 21 business-date and decimal transformations applied.

```python
account_dimension = accounts.select(
    "account_id",
    "customer_id",
    "branch_id",
    "product_id"
)
```

Check orphan transactions:

```python
orphans = accepted.join(
    account_dimension,
    "account_id",
    "left_anti"
)

assert orphans.count() == 0
```

Enrich:

```python
enriched = accepted.join(
    F.broadcast(account_dimension),
    "account_id",
    "inner"
)

assert enriched.count() == accepted.count()
```

Construct effective customer intervals:

```python
from pyspark.sql import Window

history = customers.withColumn(
    "valid_from",
    F.to_timestamp("effective_at")
)

validate_unique_keys(
    history,
    ["customer_id", "valid_from"]
)

w = (
    Window
    .partitionBy("customer_id")
    .orderBy("valid_from")
)

history = history.withColumn(
    "valid_to",
    F.lead("valid_from").over(w)
)
```

Use typed UTC timestamp semantics:

```python
spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)
```

Perform the temporal join:

```python
t = enriched.alias("t")
c = history.alias("c")

condition = (
    (F.col("t.customer_id") == F.col("c.customer_id"))

    & (
        F.col("t.posted_at")
        >= F.col("c.valid_from")
    )

    & (
        F.col("c.valid_to").isNull()

        | (
            F.col("t.posted_at")
            < F.col("c.valid_to")
        )
    )
)

customer_enriched = (
    t.join(c, condition, "left")
    .select(
        "t.*",
        F.col("c.segment").alias("customer_segment"),
        F.col("c.source_version").alias("customer_version")
    )
)
```

Validate:

```python
assert (
    customer_enriched.count()
    == accepted.count()
)

assert (
    customer_enriched
    .filter(F.col("customer_version").isNull())
    .count()
    == 0
)
```

Expected golden attribution:

```plaintext
RETAIL:  95
PREMIER:  5
```

## **10.22 Practical laboratory F — FX composite-key join**

```python
fx_dimension = (
    rates
    .filter(F.col("to_currency") == "SGD")
    .select(
        F.col("rate_date").alias("business_date"),
        F.col("from_currency").alias("currency"),
        F.col("rate")
            .cast("decimal(20,8)")
            .alias("fx_rate")
    )
)
```

Join:

```python
valued = customer_enriched.join(
    F.broadcast(fx_dimension),
    on=["business_date", "currency"],
    how="left"
)
```

Check coverage:

```python
assert (
    valued
    .filter(F.col("fx_rate").isNull())
    .count()
    == 0
)

assert valued.count() == accepted.count()
```

For the original fixture values, the following calculation is suitable after validating operand ranges:

```python
valued = valued.withColumn(
    "sgd_amount",

    F.round(
        F.col("signed_amount")
        * F.col("fx_rate"),
        4
    ).cast("decimal(28,4)")
)
```

Spark decimal multiplication can derive precision beyond its maximum supported precision of 38. For general production inputs, explicitly analyze precision reduction, intermediate scale and overflow behavior rather than assuming this expression always preserves an exact scale-12 product.

Retain the Lesson 21 independent exact-integer or high-precision Decimal reference calculation.

## **10.23 Practical laboratory G — broadcast versus sort-merge**

Create two logically equivalent join strategies.

```python
broadcast_result = accepted.join(
    F.broadcast(account_dimension),
    "account_id",
    "inner"
)
```

```python
merge_result = (
    accepted.hint("merge")
    .join(
        account_dimension.hint("merge"),
        "account_id",
        "inner"
    )
)
```

Inspect:

```python
broadcast_result.explain("formatted")

merge_result.explain("formatted")
```

Validate complete result equivalence:

```python
columns = [
    "transaction_id",
    "account_id",
    "business_date",
    "currency",
    "signed_amount",
    "customer_id",
    "branch_id",
    "product_id"
]

a = broadcast_result.select(*columns)
b = merge_result.select(*columns)

assert a.exceptAll(b).count() == 0
assert b.exceptAll(a).count() == 0
```

Inspect the final executed plans after materializing equivalent outputs.

A hint alone does not establish that the requested physical operator was selected.

## **10.24 Practical laboratory H — controlled skew analysis**

Profile the original fact keys:

```python
(
    accepted
    .groupBy("account_id")
    .count()
    .orderBy(F.desc("count"))
    .show(20)
)
```

Expected normal-workload hot key:

```plaintext
A001: 4,005 transactions
```

Profile native partition distribution:

```python
partitioned = accepted.repartition(
    8,
    "account_id"
)

distribution = (
    partitioned
    .withColumn(
        "partition_id",
        F.spark_partition_id()
    )
    .groupBy("partition_id")
    .count()
    .orderBy("partition_id")
)

distribution.show()
```

Then apply the deterministic salting transformation from Section 7.

Compare the unsalted and salted result multisets.

The native Spark partition counts will not necessarily match the standalone CRC32 experiment because Spark uses different partition-hash expressions.

## **10.25 Practical laboratory I — execution-plan benchmarking**

Collect the following measurements for each equivalent strategy.

| Metric                   | Broadcast | Sort-merge | Shuffled hash | Salted join |
| ------------------------ | --------- | ---------- | ------------- | ----------- |
| Output rows              | Measure   | Measure    | Measure       | Measure     |
| Wall-clock duration      | Measure   | Measure    | Measure       | Measure     |
| Broadcast bytes          | Measure   | Measure    | Measure       | Measure     |
| Shuffle write bytes      | Measure   | Measure    | Measure       | Measure     |
| Shuffle read bytes       | Measure   | Measure    | Measure       | Measure     |
| Peak execution memory    | Measure   | Measure    | Measure       | Measure     |
| Spill bytes              | Measure   | Measure    | Measure       | Measure     |
| Task p50                 | Measure   | Measure    | Measure       | Measure     |
| Task p95                 | Measure   | Measure    | Measure       | Measure     |
| Task p99                 | Measure   | Measure    | Measure       | Measure     |
| Final physical join      | Inspect   | Inspect    | Inspect       | Inspect     |
| Financial reconciliation | Exact     | Exact      | Exact         | Exact       |

Use the M03 methodology:

```plaintext
Verify identical input snapshot
    ↓
Verify identical business semantics
    ↓
Capture initial physical plan
    ↓
Materialize equivalent complete outputs
    ↓
Capture final adaptive plan
    ↓
Collect operator and task metrics
    ↓
Repeat controlled trials
    ↓
Compare latency distributions
    ↓
Reconcile all financial outputs
```

Avoid benchmarking only `count()` when the actual workload requires reference attributes or FX calculations. Catalyst may prune those expressions.

# **11. Troubleshooting, anti-patterns and production architecture**

## **11.1 Join troubleshooting matrix**

| Symptom                       | Likely cause                                   | Engineering resolution                           |
| ----------------------------- | ---------------------------------------------- | ------------------------------------------------ |
| Output rows exceed input rows | Duplicate reference keys                       | Validate intended key uniqueness                 |
| Historical reports change     | Latest-value reference join                    | Implement point-in-time semantics                |
| Transactions disappear        | Inner join with missing references             | Detect orphans using anti join                   |
| Null keys unexpectedly match  | Null-safe equality                             | Review identity contract                         |
| Ambiguous column exception    | Duplicate output names                         | Alias and explicitly project                     |
| Broadcast timeout             | Large or slow build-side execution             | Inspect build size and strategy                  |
| Executor OOM                  | Oversized hash relation                        | Reduce build width or change strategy            |
| Driver OOM                    | Oversized broadcast construction or collection | Avoid excessive driver materialization           |
| Large shuffle volume          | Both sides redistributed                       | Investigate broadcast or compatible partitioning |
| High spill volume             | Sort or hash memory pressure                   | Review partition size and join strategy          |
| Long-running individual tasks | Data skew                                      | Inspect key frequencies and AQE                  |
| Unexpected Cartesian product  | Missing or incorrect predicate                 | Validate join condition                          |
| Slow temporal join            | Excessive candidate history versions           | Optimize equality keys and intervals             |
| Incorrect FX totals           | Missing date component in key                  | Use complete composite key                       |
| Broadcast hint ignored        | Unsupported strategy                           | Inspect physical plan                            |

## **11.2 Anti-pattern — deduplicating after an incorrect join**

```python
joined = transactions.join(
    accounts,
    "account_id"
)

result = joined.dropDuplicates(
    ["transaction_id"]
)
```

This can conceal a reference-integrity defect while arbitrarily selecting one conflicting reference record.

The correct architecture is:

```plaintext
Validate reference keys
        ↓
Classify conflicting versions
        ↓
Resolve using business policy
        ↓
Execute join
        ↓
Validate output identity
```

## **11.3 Anti-pattern — joining FX rates using currency alone**

Incorrect:

```python
transactions.join(
    rates,
    transactions.currency == rates.from_currency
)
```

The same transaction may match hundreds of historical rates.

Correct:

```python
transactions.join(
    rates,

    (
        transactions.currency
        == rates.from_currency
    )
    & (
        transactions.business_date
        == rates.rate_date
    )
    & (
        rates.to_currency == "SGD"
    )
)
```

If multiple rate sources or rate types are permitted, those attributes must also be incorporated into the reference-selection contract.

## **11.4 Anti-pattern — NOT IN with null-containing reference data**

SQL:

```sql
SELECT *
FROM transactions
WHERE account_id NOT IN (
    SELECT account_id
    FROM accounts
);
```

A null in the subquery can introduce UNKNOWN results and cause surprising exclusions.

Prefer explicit anti-join semantics for ordinary orphan detection:

```sql
SELECT t.*
FROM transactions t
LEFT ANTI JOIN accounts a
    ON t.account_id = a.account_id;
```

Spark can use specialized null-aware anti-join behavior for applicable `NOT IN` queries because its logical semantics differ from a conventional equality anti join.

## **11.5 Anti-pattern — broadcasting every dimension**

Broadcasting multiple dimensions simultaneously can consume substantial executor memory.

For example:

```plaintext
Customer hashed relation:  600 MiB
Account hashed relation:   400 MiB
Product hashed relation:    50 MiB
Other broadcast state:     150 MiB
```

Potential concurrent memory:

\\[ 600+400+50+150=1200\ MiB \\]

This excludes execution memory, cached data, JVM overhead and other concurrent workloads.

Evaluate the combined memory footprint rather than considering each broadcast independently.

## **11.6 Anti-pattern — salting before validating multiplicity**

Salting is a distribution optimization.

It cannot correct a logically invalid many-to-many join.

If a hot key occurs 4,005 times on the fact side and 100 times on the reference side:

\\[ 4005\times100=400500 \\]

output pairs remain required by the join semantics.

Salting can distribute the work but does not reduce the required output cardinality.

## **11.7 Enterprise banking integration architecture**

Bronze immutabletransactionsTyped transaction validationAccountsStatic reference validationCustomer historyTemporal version validationBranches and productsFX ratesComposite-key and ratevalidationAccount integrationPoint-in-time customerintegrationBranch and productenrichmentFX valuationIdentity and cardinalityreconciliationOriginal-currencyreconciliationReporting-currencyreconciliationPublication gateQuarantineGold financial reportingInvestigation and replayInvalidInvalidInvalidInvalidApprovedBlocked

## **11.8 Production join observability**

| Metric                      | Engineering purpose              |
| --------------------------- | -------------------------------- |
| Left input rows             | Establish fact cardinality       |
| Right input rows            | Establish reference cardinality  |
| Distinct reference keys     | Detect multiplicity              |
| Null reference keys         | Detect invalid identities        |
| Matched transactions        | Measure reference coverage       |
| Orphan transactions         | Measure missing references       |
| Multiple-match transactions | Detect fan-out                   |
| Temporal match count        | Validate historical attribution  |
| Maximum key frequency       | Detect hot keys                  |
| Output/input ratio          | Detect cardinality amplification |
| Broadcast size              | Monitor replicated memory        |
| Shuffle bytes               | Monitor redistribution           |
| Spill bytes                 | Monitor memory pressure          |
| Task p95/p99                | Identify stragglers              |
| Original-currency net       | Validate financial integrity     |
| Reporting-currency net      | Validate FX integrity            |

For a mandatory many-to-one enrichment, the desired contract is:

\\[ N\_{orphan}=0 \\]

\\[ N\_{multiple-match}=0 \\]

\\[ N\_{output}=N\_{input} \\]

and:

\\[ FinancialOutput=FinancialInput \\]

at the appropriate transaction, date and currency grains.

# **12. Lesson completion, official references and next lesson**

## **12.1 Engineering completion status**

| Engineering objective                | Status              |
| ------------------------------------ | ------------------- |
| Original fixture integrity           | 11/11 verified      |
| Golden baseline integration          | 100 transactions    |
| Normal workload integration          | 20,000 transactions |
| Account reference reuse              | 2,000 records       |
| Customer history reuse               | 1,001 records       |
| Branch reference reuse               | 20 records          |
| Product reference reuse              | 12 records          |
| FX reference reuse                   | 1,825 records       |
| Nested-loop implementation           | Executed            |
| Hash join implementation             | Executed            |
| Sort-merge implementation            | Executed            |
| Algorithm result equivalence         | Passed              |
| Duplicate-reference experiment       | Passed              |
| Orphan experiment                    | Passed              |
| Ordinary null-key semantics          | Passed              |
| Point-in-time customer attribution   | Executed            |
| Controlled partition-skew experiment | Executed            |
| Deterministic salting equivalence    | Passed              |
| Original-currency reconciliation     | Exact match         |
| SGD-equivalent reconciliation        | Exact match         |
| CDC live-state integration           | Passed              |
| Committed-batch replay               | Passed              |
| New and previous regression tests    | 10/10 passed        |
| Native Spark join benchmarks         | Pending             |
| Databricks Free Edition acceptance   | Pending             |

## **12.2 Most important actual engineering findings**

Original 20,000-row banking workload

# **40,000,000**

Nested-loop pair comparisons

# **22,000**

Hash build/probe input visits

# **4,014**

Excess rows from naive customer join

# **57.30%**

Simulated maximum partition reduction

Exact SGD-equivalent net after validated integration

# **−55,436.8113 SGD**

The most significant finding is not simply that hash joins reduce candidate-comparison work.

It is that our original customer reference dataset already contains effective-dated history capable of producing a 20.07% transaction-row inflation when joined incorrectly.

Correct join semantics must precede performance optimization.

## **12.3 Actual evidence and implementation limitations**

The standalone Python join algorithms, original fixture verification, customer-history integration, duplicate-reference experiments, partition assignment, salting, financial reconciliation and regression tests were actually executed.

The following limitations and decisions remain relevant:

- The standalone algorithms implement ordinary equality inner joins, not every Spark logical join type.
- The customer-history lookup selects the latest eligible effective version using the original consistently formatted UTC timestamps.
- The laboratory validates all reference relationships but does not persist a complete denormalized dimension-enriched dataset.
- The algorithm counters measure different categories of work. They are not directly comparable CPU timings.
- The sort-merge counter excludes sorting and duplicate-group scanning.
- The skew experiment uses CRC32 rather than Spark's native partition hashing.
- Salting changes the composite hash representation of non-hot keys as well as distributing the hot key.
- The implementations materialize their output in Python memory; they are not distributed, bounded-memory Spark join engines.
- The complete earlier M03 performance experiments and regression suites were not rerun.
- Live Spark physical plans, Photon execution, AQE decisions, shuffle measurements and Databricks acceptance remain pending.
- The upstream source-code paths were provided for investigation but were not independently inspected at a pinned Spark release.

## **12.4 Core engineering takeaways**

| Principle                                                     | Engineering implication                        |
| ------------------------------------------------------------- | ---------------------------------------------- |
| Joins preserve multiplicity                                   | Validate reference keys before enrichment      |
| Equality keys enable efficient algorithms                     | Extract them from complex predicates           |
| Null is not an ordinary identity                              | Apply explicit null semantics                  |
| Historical dimensions require temporal matching               | Avoid future-information leakage               |
| Broadcast trades network redistribution for replicated memory | Size the build relation carefully              |
| Shuffled hash joins require local build memory                | Analyze maximum partition sizes                |
| Sort-merge joins require compatible ordering                  | Inspect exchanges and sorts                    |
| AQE can adapt physical execution                              | Inspect the final executed plan                |
| Salting distributes work                                      | It does not fix incorrect multiplicity         |
| Financial reconciliation is mandatory                         | Verify identity, cardinality and exact amounts |

## **12.5 Official references**

### **Apache Spark**

| Reference                                                                                                                                                  | Subject                       |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| [Spark SQL JOIN syntax](https://spark.apache.org/docs/latest/sql-ref-syntax-qry-select-join.html?utm_source=chatgpt.com)                                   | Logical join semantics        |
| [Spark SQL null semantics](https://spark.apache.org/docs/latest/sql-ref-null-semantics.html?utm_source=chatgpt.com)                                        | Three-valued logic            |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)                                    | Broadcast, AQE and statistics |
| [Spark SQL hints](https://spark.apache.org/docs/latest/sql-ref-syntax-qry-select-hints.html?utm_source=chatgpt.com)                                        | Join strategy hints           |
| [PySpark DataFrame.join](https://spark.apache.org/docs/latest/api/python/reference/pyspark.sql/api/pyspark.sql.DataFrame.join.html?utm_source=chatgpt.com) | DataFrame joins               |
| [Apache Spark source code](https://github.com/apache/spark?utm_source=chatgpt.com)                                                                         | Internal implementations      |

### **Databricks**

| Reference                                                                                                                              | Subject                     |
| -------------------------------------------------------------------------------------------------------------------------------------- | --------------------------- |
| [Databricks JOIN syntax](https://docs.databricks.com/aws/en/sql/language-manual/sql-ref-syntax-qry-select-join?utm_source=chatgpt.com) | SQL joins                   |
| [Adaptive Query Execution](https://docs.databricks.com/aws/en/optimizations/aqe?utm_source=chatgpt.com)                                | Adaptive optimization       |
| [Range join optimization](https://docs.databricks.com/aws/en/optimizations/range-join?utm_source=chatgpt.com)                          | Interval and point matching |
| [Photon](https://docs.databricks.com/aws/en/compute/photon?utm_source=chatgpt.com)                                                     | Native execution engine     |

### **Microsoft SQL Server**

| Reference                                                                                                                                                          | Subject                    |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | -------------------------- |
| [SQL Server joins](https://learn.microsoft.com/en-us/sql/relational-databases/performance/joins?utm_source=chatgpt.com)                                            | Logical and physical joins |
| [Showplan operator reference](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com) | Execution-plan internals   |
| [Cardinality estimation](https://learn.microsoft.com/en-us/sql/relational-databases/performance/cardinality-estimation-sql-server?utm_source=chatgpt.com)          | Query optimizer estimates  |

These are official reference entry points. Their current contents and availability were not independently checked during this lesson.

# **Phase 04 — Learning progression**

Lesson 19 — Spark SQL & PySpark DataFrame Programming Fundamentals

Covered

Lesson 20 — Advanced DataFrame Transformations, Data Cleaning & Data Quality Engineering

Covered

Lesson 21 — String, Numeric, Date & Timestamp Functions

Covered

Lesson 22 — Complex Data Types, Nested Structures & JSON Processing

Covered

Lesson 23 — Joins & Relational Data Integration

Covered

24

Lesson 24 — Aggregations, Window Functions & Analytical Transformations

Next lesson

25

Lesson 25 — Transformation Performance Engineering & M04 Integration

# **Next lesson**

## **Lesson 24 — Aggregations, Window Functions & Analytical Transformations**

The next lesson investigates distributed aggregation, grouping sets, analytical windows, ranking, running balances, moving averages and financial analytical transformations.

Start Lesson 24 — Aggregations, Window Functions & Analytical Transformations.

Continue our established Phase 04 — SQL and PySpark Transformations teaching sequence, distinguishing it from the original roadmap numbering. Follow our established 12-section learning standard.

Teach me in full technical detail, including relational aggregation, groupBy, agg, count, count_distinct, approx_count_distinct, sum, avg, min, max, first, last, collect_list, collect_set, statistical aggregates, variance, standard deviation, covariance, correlation, percentile, percentile_approx, HyperLogLog++, aggregation algebra, distributive, algebraic and holistic aggregates, partial aggregation, final aggregation, aggregate buffers, HashAggregateExec, ObjectHashAggregateExec, SortAggregateExec, Tungsten aggregation maps, aggregation memory, disk spill, GROUP BY, HAVING, GROUPING SETS, ROLLUP, CUBE, GROUPING_ID, pivot, unpivot, window functions, WindowSpec, PARTITION BY, ORDER BY, ROWS and RANGE frames, unbounded preceding, current row, following, row_number, rank, dense_rank, percent_rank, cume_dist, ntile, lag, lead, first_value, last_value, nth_value, running totals, cumulative balances, moving averages, rolling windows, deterministic ordering, tie-breaking, sessionization, gaps and islands, WindowExec, window sorting, partition distribution, skew, Catalyst optimization, Photon and Adaptive Query Execution.

Include internal architecture diagrams, sequence diagrams, mathematical derivations, aggregation cost models, memory and shuffle calculations, SQL Server execution-plan comparisons, Apache Spark source-code investigation, actual standalone Python aggregation and analytical window implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 and M03 packages, Lessons 13–18, Lesson 19 typed transformations, Lesson 20 data-quality implementation, Lesson 21 scalar and FX implementation, Lesson 22 nested-data implementation and Lesson 23 relational integration and join implementation.

Reuse the original 100-row golden baseline, 20,000-row normal workload, original reference data, effective-dated customer history and relevant CDC fixtures.

Include actual execution tests, partial and final aggregation equivalence, exact financial reconciliation, running account balances, deterministic analytical ordering, window-frame correctness, ranking and tie semantics, controlled skew experiments, execution-work comparisons, deterministic replay and regression testing.

Distinguish actual implementation results from conceptual architecture and pending live Spark and Databricks experiments.

No knowledge assessment.
