# **Lesson 24 — Aggregations, Window Functions & Analytical Transformations**

## **Phase 04 — SQL and PySpark Transformations**

In Lesson 23, we investigated how relational joins integrate transactions, accounts, effective-dated customers, branches, products and exchange rates without introducing incorrect financial multiplicity.

We now investigate how those integrated datasets become analytical information: financial summaries, account balances, customer rankings, rolling transaction volumes, risk indicators and regulatory reports.

This lesson continues our established Phase 04 teaching sequence rather than the original Master Roadmap v2.0 numbering.

# **1. Learning objectives and engineering foundations**

## **1.1 Learning objectives**

| Knowledge area               | Engineering competency                               |
| ---------------------------- | ---------------------------------------------------- |
| Relational aggregation       | Transform detailed records into analytical summaries |
| Aggregation algebra          | Understand mergeable distributed computation         |
| Statistical functions        | Calculate variance, covariance and correlation       |
| Approximate aggregation      | Understand cardinality and percentile estimation     |
| Physical aggregation         | Understand hash-based and sort-based execution       |
| Multidimensional aggregation | Implement grouping sets, rollups and cubes           |
| Window functions             | Perform analytics without collapsing row identity    |
| Ranking                      | Understand ties, ordering and ranking semantics      |
| Financial analytics          | Calculate deterministic running account balances     |
| Temporal analytics           | Implement rolling windows and sessionization         |
| Distributed execution        | Analyze shuffle, sorting, memory and spill           |
| Performance engineering      | Diagnose aggregation and window bottlenecks          |

## **1.2 Aggregation versus window functions**

Consider five transactions belonging to two accounts.

| Transaction | Account | Signed amount |
| ----------- | ------- | ------------- |
| T001        | A001    | 100           |
| T002        | A001    | -30           |
| T003        | A001    | 50            |
| T004        | A002    | 200           |
| T005        | A002    | -40           |

An aggregation collapses multiple records into one record per group.

```sql
SELECT
    account_id,
    SUM(signed_amount) AS net_amount
FROM transactions
GROUP BY account_id;
```

Result:

| Account | Net amount |
| ------- | ---------- |
| A001    | 120        |
| A002    | 160        |

A window function retains the original records while calculating analytical values across related records.

```sql
SELECT
    transaction_id,
    account_id,
    signed_amount,
    SUM(signed_amount) OVER (
        PARTITION BY account_id
        ORDER BY transaction_id
        ROWS BETWEEN UNBOUNDED PRECEDING
                 AND CURRENT ROW
    ) AS cumulative_amount
FROM transactions;
```

Result:

| Transaction | Account | Amount | Cumulative amount |
| ----------- | ------- | ------ | ----------------- |
| T001        | A001    | 100    | 100               |
| T002        | A001    | -30    | 70                |
| T003        | A001    | 50     | 120               |
| T004        | A002    | 200    | 200               |
| T005        | A002    | -40    | 160               |

Aggregation changes the analytical grain. A window function preserves the input grain.

## **1.3 Relationship to our engineering roadmap**

| Previous lesson | Foundation reused                          |
| --------------- | ------------------------------------------ |
| 13              | Distributed processing and partial results |
| 14              | Jobs, stages and task execution            |
| 15              | Partitioning and shuffle                   |
| 16              | Memory management and external spill       |
| 17              | Catalyst and physical optimization         |
| 18              | M03 performance instrumentation            |
| 19              | Typed DataFrame transformations            |
| 20              | Data quality and accepted records          |
| 21              | Decimal arithmetic and temporal semantics  |
| 22              | Nested structures and row cardinality      |
| 23              | Reference integration and temporal joins   |
| 24              | Distributed financial analytics            |

# **2. Relational aggregation and scalar aggregate functions**

## **2.1 Mathematical definition**

Let \\(R\\) be a relation containing \\(N\\) records.

Let \\(g(r)\\) be a grouping-key function.

Each group is defined as:

\\[ R_k=\\{r\in R:g(r)=k\\} \\]

An aggregate function \\(A\\) transforms the group into an analytical result.

\\[ Result=\\{(k,A(R_k)):k\in g(R)\\} \\]

Extended relational algebra represents grouping and aggregation using gamma notation:

\\[ \gamma\_{account\\\_id;\ SUM(amount)}(R) \\]

For a nonempty relation:

\\[ 1\le G\le N \\]

where \\(G\\) is the number of distinct grouping keys.

A global aggregation without grouping keys produces one output row, including when its input is empty.

## **2.2 PySpark groupBy and agg**

```python
from pyspark.sql import functions as F

summary = (
    transactions
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_amount"),
        F.avg("amount").alias("average_amount"),
        F.min("amount").alias("minimum_amount"),
        F.max("amount").alias("maximum_amount")
    )
)
```

Equivalent SQL:

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(signed_amount) AS net_amount,
    AVG(amount) AS average_amount,
    MIN(amount) AS minimum_amount,
    MAX(amount) AS maximum_amount
FROM transactions
GROUP BY business_date, currency;
```

## **2.3 Aggregate function catalog**

| Function                     | Meaning                          | Null behavior                 |
| ---------------------------- | -------------------------------- | ----------------------------- |
| `count("*")`                 | Number of rows                   | Includes null-containing rows |
| `count("x")`                 | Number of non-null values        | Ignores nulls                 |
| `count_distinct("x")`        | Exact distinct non-null values   | Ignores nulls                 |
| `approx_count_distinct("x")` | Approximate distinct cardinality | Ignores nulls                 |
| `sum("x")`                   | Arithmetic sum                   | Ignores nulls                 |
| `avg("x")`                   | Arithmetic mean                  | Ignores nulls                 |
| `min("x")`                   | Minimum                          | Ignores nulls                 |
| `max("x")`                   | Maximum                          | Ignores nulls                 |
| `first("x")`                 | First encountered value          | Configurable                  |
| `last("x")`                  | Last encountered value           | Configurable                  |
| `collect_list("x")`          | Collection preserving duplicates | Ignores null inputs           |
| `collect_set("x")`           | Collection of distinct values    | Ignores null inputs           |

`first`, `last`, `collect_list` and `collect_set` should not be assumed to provide deterministic ordering after distributed shuffle.

## **2.4 Null semantics**

Consider:

```plaintext
100, NULL, 200, NULL, 300
```

| Expression    | Result |
| ------------- | ------ |
| COUNT(\*)     | 5      |
| COUNT(amount) | 3      |
| SUM(amount)   | 600    |
| AVG(amount)   | 200    |
| MIN(amount)   | 100    |
| MAX(amount)   | 300    |

The average denominator is the number of non-null values:

\\[ AVG(x)=\frac{\sum\_{x_i\ne NULL}x_i}{|\\{x_i:x_i\ne NULL\\}|} \\]

For an empty input or a group containing only null values, `SUM`, `AVG`, `MIN` and `MAX` return null, while count returns zero.

This is different from replacing missing financial amounts with zero.

## **2.5 GROUP BY and HAVING**

```sql
SELECT
    account_id,
    COUNT(*) AS transaction_count,
    SUM(signed_amount) AS net_amount
FROM transactions
WHERE status = 'POSTED'
GROUP BY account_id
HAVING COUNT(*) >= 100;
```

Logical execution order:

FROMWHEREGROUP BYAggregate evaluationHAVINGSELECTORDER BY

`WHERE` filters individual records before aggregation.

`HAVING` filters aggregated groups.

## **2.6 Financial conditional aggregation**

```python
summary = transactions.groupBy("account_id").agg(

    F.count("*").alias("transaction_count"),

    F.sum(
        F.when(
            F.col("direction") == "CREDIT",
            F.col("amount")
        ).otherwise(F.lit(0))
    ).alias("total_credits"),

    F.sum(
        F.when(
            F.col("direction") == "DEBIT",
            F.col("amount")
        ).otherwise(F.lit(0))
    ).alias("total_debits"),

    F.sum("signed_amount").alias("net_movement")
)
```

Financial invariant:

\\[ NetMovement=TotalCredits-TotalDebits \\]

For multicurrency datasets, group by currency or convert using an explicitly defined FX policy before combining monetary amounts.

# **3. Aggregation algebra and mathematical foundations**

## **3.1 Why aggregation algebra matters in distributed systems**

A distributed engine cannot generally assume that all records belonging to a group reside on the same machine.

Suppose an account has transactions distributed across four executors.

```plaintext
Executor 1: 100, -20
Executor 2: 200, -50
Executor 3: 300, -100
Executor 4: 150, -30
```

Each executor can calculate a partial sum:

\\[ S_1=80,\quad S_2=150,\quad S_3=200,\quad S_4=120 \\]

The final aggregation combines these intermediate results:

\\[ S=80+150+200+120=550 \\]

Only four intermediate values need to be combined instead of eight original values.

At enterprise scale, this can reduce billions of input records into millions of intermediate aggregate states.

## **3.2 Aggregation function contract**

A mergeable aggregate can be modeled using four operations:

```plaintext
initialize()
update(state, input)
merge(left_state, right_state)
evaluate(state)
```

For SUM:

```python
def initialize():
    return 0

def update(state, value):
    return state + value

def merge(left, right):
    return left + right

def evaluate(state):
    return state
```

This simplified implementation assumes non-null inputs and does not reproduce SQL's empty-input SUM semantics.

A production SQL implementation must track whether any non-null value was observed.

## **3.3 Associativity, commutativity and identity**

A merge operation is associative when:

\\[ (a\oplus b)\oplus c=a\oplus(b\oplus c) \\]

It is commutative when:

\\[ a\oplus b=b\oplus a \\]

An identity element \\(e\\) satisfies:

\\[ a\oplus e=e\oplus a=a \\]

Integer addition satisfies these properties.

This enables distributed aggregation trees.

Associative aggregation permits hierarchical merging without changing exact integer results.

Floating-point addition is not strictly associative under finite-precision arithmetic.

Consequently, changing partition counts or merge ordering can change the least significant digits of floating-point sums.

This is one reason our banking implementation continues using exact scaled integers and validated decimal arithmetic.

## **3.4 Distributive, algebraic and holistic aggregates**

| Classification        | Examples                                                     | Intermediate state                    |
| --------------------- | ------------------------------------------------------------ | ------------------------------------- |
| Distributive          | SUM, COUNT, MIN, MAX                                         | Fixed-size result                     |
| Algebraic             | AVG, variance, covariance                                    | Fixed number of sufficient statistics |
| Holistic              | Exact median, exact distinct count over unrestricted domains | Potentially grows with input          |
| Approximate mergeable | Approximate distinct count, approximate percentiles          | Bounded or controlled summary         |

A distributive aggregate can combine partial results using an equivalent aggregate operation, such as summing partial sums.

An algebraic aggregate can be derived from a fixed number of mergeable statistics.

A holistic aggregate does not generally have a fixed-size exact summary for arbitrary inputs.

## **3.5 Distributed average**

The correct aggregate state for average is:

\\[ State=(sum,count) \\]

Merge:

\\[ (s_1,n_1)\oplus(s_2,n_2) =(s_1+s_2,n_1+n_2) \\]

Evaluation:

\\[ AVG=\frac{s}{n} \\]

Consider:

| Partition | Values   | Local average |
| --------- | -------- | ------------- |
| P1        | 100, 200 | 150           |
| P2        | 900      | 900           |

Incorrect average of averages:

\\[ \frac{150+900}{2}=525 \\]

Correct weighted average:

\\[ \frac{300+900}{2+1}=400 \\]

The optimizer must preserve the sufficient statistics, not merely the local average.

## **3.6 Variance and standard deviation**

Population variance:

\\[ \sigma^2=\frac1N\sum\_{i=1}^{N}(x_i-\mu)^2 \\]

Sample variance:

\\[ s^2=\frac1{N-1}\sum\_{i=1}^{N}(x_i-\bar{x})^2 \\]

Standard deviation:

\\[ \sigma=\sqrt{\sigma^2} \\]

PySpark:

```python
statistics = transactions.groupBy("account_id").agg(
    F.var_pop("amount").alias("population_variance"),
    F.var_samp("amount").alias("sample_variance"),
    F.stddev_pop("amount").alias("population_stddev"),
    F.stddev_samp("amount").alias("sample_stddev")
)
```

For values \\(100,200,300\\):

\\[ \mu=200 \\]

\\[ \sigma^2=\frac{10000+0+10000}{3} =6666.6667 \\]

\\[ \sigma\approx81.6497 \\]

Sample variance is 10,000 and sample standard deviation is 100.

## **3.7 Numerically stable online variance**

The naive formula:

\\[ Variance=E[X^2]-E[X]^2 \\]

can suffer catastrophic cancellation when the mean is large but variance is small.

Welford's algorithm maintains:

```plaintext
n    = observation count
mean = running mean
M2   = accumulated squared deviation
```

For each new value \\(x\\):

\\[ n'=n+1 \\]

\\[ \delta=x-\mu \\]

\\[ \mu'=\mu+\frac{\delta}{n'} \\]

\\[ M_2'=M_2+\delta(x-\mu') \\]

Two independently calculated states can be merged using:

\\[ \delta=\mu_B-\mu_A \\]

\\[ n=n_A+n_B \\]

\\[ \mu=\mu_A+\delta\frac{n_B}{n} \\]

\\[ M_2=M\_{2A}+M\_{2B} +\delta^2\frac{n_An_B}{n} \\]

Standalone educational implementation:

```python
from dataclasses import dataclass


@dataclass
class VarianceState:

    n: int = 0
    mean: float = 0.0
    m2: float = 0.0

    def update(self, x):

        self.n += 1

        delta = x - self.mean

        self.mean += delta / self.n

        self.m2 += delta * (x - self.mean)

    def merge(self, other):

        if other.n == 0:
            return

        if self.n == 0:
            self.n = other.n
            self.mean = other.mean
            self.m2 = other.m2
            return

        total = self.n + other.n
        delta = other.mean - self.mean

        self.m2 += (
            other.m2
            + delta ** 2
            * self.n
            * other.n
            / total
        )

        self.mean += delta * other.n / total
        self.n = total

    def population_variance(self):

        return (
            self.m2 / self.n
            if self.n else None
        )
```

This illustrative implementation is not part of the executed Lesson 24 regression suite.

## **3.8 Covariance and correlation**

Population covariance:

\\[ Cov(X,Y)= \frac1N\sum\_{i=1}^{N} (x_i-\mu_x)(y_i-\mu_y) \\]

Pearson correlation:

\\[ \rho\_{X,Y}= \frac{Cov(X,Y)}{\sigma_X\sigma_Y} \\]

PySpark:

```python
df.agg(
    F.covar_pop("x", "y"),
    F.covar_samp("x", "y"),
    F.corr("x", "y")
)
```

Potential banking applications include relationships between account activity and transaction value, or between transaction volume and operational latency.

Correlation is undefined when one variable has zero variance. It does not establish causation.

## **3.9 Exact distinct aggregation**

```python
transactions.agg(
    F.count_distinct("account_id")
        .alias("active_accounts")
)
```

An exact distinct aggregate may need to track all unique keys or redistribute keys to eliminate duplicates.

For \\(D\\) distinct values:

\\[ Memory=O(D) \\]

High-cardinality distinct aggregation can become more expensive than ordinary SUM or COUNT.

Multiple distinct aggregates in the same query can also introduce additional aggregation stages and row expansion in applicable Catalyst plans.

# **4. Approximate aggregation, HyperLogLog++ and percentiles**

## **4.1 Approximate distinct count**

```python
transactions.agg(
    F.approx_count_distinct(
        "account_id",
        rsd=0.05
    ).alias("estimated_active_accounts")
)
```

`rsd` specifies a target relative standard deviation for the estimator.

It is not a guarantee that every estimate falls within that percentage of the exact cardinality.

Approximate distinct counts are appropriate for large-scale exploratory analytics, operational dashboards and capacity estimation.

They are generally inappropriate as substitutes for exact financial control counts.

## **4.2 HyperLogLog fundamentals**

HyperLogLog estimates distinct cardinality using hashed values.

Assume a uniformly distributed binary hash.

The probability of observing at least \\(k\\) leading zero bits is:

\\[ P(Z\ge k)=2^{-k} \\]

Rare hash patterns provide information about the number of distinct observations.

HyperLogLog divides the hash space into \\(m=2^p\\) registers.

For each value:

```plaintext
Hash value
    ↓
Use p bits to select register
    ↓
Measure leading-zero pattern in remaining bits
    ↓
Update register with maximum observed rank
```

Illustrative register selection and rank storage. Actual Spark hashing and register encoding differ.

## **4.3 Cardinality estimation formula**

A classical HyperLogLog raw estimator is:

\\[ \hat N= \alpha_m m^2 \left(\sum\_{j=1}^{m}2^{-M_j}\right)^{-1} \\]

where \\(M_j\\) is the register value.

Approximate relative standard error:

\\[ RSE\approx\frac{1.04}{\sqrt m} \\]

For \\(m=4096\\):

\\[ RSE\approx1.625\\% \\]

HyperLogLog++ introduces improvements including bias correction and small-cardinality handling. Spark's actual implementation and precision selection should be investigated at the runtime's corresponding source version.

## **4.4 Interactive precision and memory model**

Precision bits: 12

Registers

# **4,096**

Approximate relative error

# **1.625%**

Modeled register storage

## **3.00 KiB**

Classical HLL model assuming six bits per register. Excludes metadata, padding and implementation-specific memory overhead.

## **4.5 Distributed HLL merge**

Two HLL summaries with compatible hash functions and precision can be merged register by register:

\\[ M_j^{merged}=\max(M_j^A,M_j^B) \\]

This operation is associative, commutative and idempotent.

It estimates the cardinality of the union without transferring all original distinct keys.

## **4.6 Percentiles**

A percentile identifies a position in an ordered distribution.

For ordered observations:

\\[ x\_{(1)}\le x\_{(2)}\le\cdots\le x\_{(N)} \\]

A common continuous percentile interpolation convention uses:

\\[ h=(N-1)p \\]

For the values:

```plaintext
10, 20, 30, 40, 100
```

The median is 30.

For the 95th percentile:

\\[ h=(5-1)\times0.95=3.8 \\]

Interpolating between 40 and 100:

\\[ P\_{95}=40+0.8(100-40)=88 \\]

Different percentile functions can use different discrete or continuous definitions.

## **4.7 Spark percentile functions**

```sql
SELECT
    percentile(amount, 0.50) AS p50,
    percentile(amount, 0.95) AS p95,
    percentile(amount, 0.99) AS p99
FROM transactions;
```

Approximate version:

```python
transactions.agg(
    F.percentile_approx(
        "amount",
        [0.50, 0.95, 0.99],
        10000
    ).alias("percentiles")
)
```

The accuracy parameter controls the approximate summary's accuracy and memory trade-off. Spark documents an approximate relative rank error related to `1 / accuracy`.

Rank error is not equivalent to numerical value error.

A small rank error can still produce a large numerical difference in a heavy-tailed distribution.

## **4.8 Percentile applications in banking**

SGD 0SGD 5KSGD 10KSGD 15KSGD 20Kp10p25p50p75p90p95p99

This illustrative distribution demonstrates why averages alone are insufficient for financial activity analysis.

Percentiles can reveal unusual transaction sizes, heavy-tailed workloads and operational outliers.

# **5. Spark distributed aggregation architecture**

## **5.1 Partial and final aggregation**

A typical Spark SQL aggregation plan:

```plaintext
HashAggregate
  Keys: business_date, currency
  Functions: sum, count
        │
        ▼
Exchange
  hashpartitioning(business_date, currency)
        │
        ▼
HashAggregate
  Functions: partial_sum, partial_count
        │
        ▼
Scan transactions
```

Execution proceeds from the scan upward.

## **5.2 Aggregate execution modes**

Conventional Catalyst aggregate expressions support execution modes such as:

| Mode           | Responsibility                                  |
| -------------- | ----------------------------------------------- |
| `Partial`      | Update buffers from original input rows         |
| `PartialMerge` | Merge intermediate aggregate buffers            |
| `Final`        | Merge buffers and evaluate final results        |
| `Complete`     | Aggregate original inputs and evaluate directly |

Not every query requires every mode.

Distinct aggregates, grouping sets and other complex aggregation plans can introduce additional stages.

## **5.3 Aggregate buffer**

For:

```sql
SELECT
    account_id,
    SUM(amount),
    COUNT(amount),
    AVG(amount)
FROM transactions
GROUP BY account_id;
```

A conceptual buffer might contain:

```plaintext
Grouping key: A001

sum_buffer:       150000
count_buffer:         20
avg_sum_buffer:   150000
avg_count_buffer:     20
```

Spark may optimize or reuse equivalent expressions, so the actual physical buffer layout must be inspected rather than inferred from the SQL expression count.

## **5.4 HashAggregateExec**

`HashAggregateExec` implements applicable hash-based aggregation using internal grouping-key and aggregate-buffer representations.

Conceptual execution:

Read input rowEvaluate grouping keyHash grouping keyExisting aggregate buffer?Locate bufferAllocate and initialize bufferUpdate aggregate stateMore input?Emit aggregate buffers orresultsYesNoYesNo

Expected processing cost:

\\[ T\_{hash}\approx O(N+G) \\]

Memory:

\\[ M\_{hash}\approx O(GW_b) \\]

where \\(W_b\\) represents the average key, buffer and associated overhead.

## **5.5 Tungsten aggregation maps**

Applicable Spark SQL aggregation implementations use binary row representations and specialized hash maps.

Relevant internal components include:

| Component                        | Responsibility                               |
| -------------------------------- | -------------------------------------------- |
| `UnsafeRow`                      | Compact internal row representation          |
| `UnsafeFixedWidthAggregationMap` | Fixed-width aggregate-buffer storage         |
| `BytesToBytesMap`                | Binary key/value hash storage                |
| `UnsafeKVExternalSorter`         | External sorting of binary key/value records |
| `TaskMemoryManager`              | Task-level execution memory management       |
| `MemoryConsumer`                 | Memory acquisition and spill participation   |

Conceptually:

Conceptual binary key and mutable aggregate-buffer layout, not a literal JVM memory dump.

## **5.6 ObjectHashAggregateExec**

Some aggregate functions require object-based intermediate states.

Examples can include collection-oriented or imperative aggregate functions whose state is not suitable for a fixed-width unsafe aggregation buffer.

`ObjectHashAggregateExec` provides an object-based aggregation execution path for eligible plans.

Compared with compact binary aggregation, object-based states may introduce:

- Additional JVM object overhead.
- Variable-sized aggregate buffers.
- Garbage-collection pressure.
- More complex memory accounting.
- Sort-based fallback behavior.

The actual selected operator depends on the aggregate functions and runtime configuration.

## **5.7 SortAggregateExec**

Sort-based aggregation processes records grouped by ordered keys.

```plaintext
Sorted input

A001, 100
A001, -30
A001, 50
A002, 200
A002, -40
```

The operator maintains the current group state.

When the grouping key changes, it emits the previous group's result and initializes a new state.

With existing compatible ordering:

\\[ T\_{aggregate}=O(N) \\]

With required sorting:

\\[ T\_{total}=O(N\log N) \\]

Sort-based aggregation can reduce the need to maintain a large hash table of simultaneously active groups.

However, variable-sized states such as collection aggregates can still consume substantial memory within a single group.

## **5.8 Hash aggregation spill and fallback**

When a hash aggregation cannot acquire sufficient execution memory, applicable Spark implementations can transition intermediate state into an external sorting path.

Local diskExternal sorterAggregation mapTask memory managerAggregate operatorLocal diskExternal sorterAggregation mapTask memory managerAggregate operatorFind or allocate group bufferRequest memoryInsufficient allocationTransfer intermediate stateWrite sorted spill runContinue processingRead spill runsMerge states by grouping keyFinal aggregate results

Exact fallback conditions and spill behavior differ between physical aggregation operators.

This extends the memory and spill engineering foundations from Lesson 16.

# **6. Multidimensional aggregation**

## **6.1 GROUPING SETS**

Suppose banking management requires:

```plaintext
Branch and currency totals
Branch totals
Currency totals
Grand total
```

Without grouping sets, this could require four independent aggregation queries.

Spark SQL:

```sql
SELECT
    branch_id,
    currency,
    SUM(signed_amount) AS net_amount
FROM transactions
GROUP BY GROUPING SETS (
    (branch_id, currency),
    (branch_id),
    (currency),
    ()
);
```

For monetary reporting, the branch-only and grand-total groups must use a common reporting currency. Summing unrelated currencies directly is not financially meaningful.

## **6.2 ROLLUP**

ROLLUP produces hierarchical subtotals.

```sql
SELECT
    region,
    branch_id,
    product_id,
    SUM(sgd_amount)
FROM enriched_transactions
GROUP BY ROLLUP (
    region,
    branch_id,
    product_id
);
```

Equivalent grouping sets:

```plaintext
(region, branch_id, product_id)
(region, branch_id)
(region)
()
```

For \\(d\\) dimensions:

\\[ NumberOfGroupingSets=d+1 \\]

## **6.3 CUBE**

CUBE produces every subset of the selected dimensions.

```sql
SELECT
    region,
    product_id,
    currency,
    SUM(sgd_amount)
FROM enriched_transactions
GROUP BY CUBE (
    region,
    product_id,
    currency
);
```

For \\(d\\) dimensions:

\\[ NumberOfGroupingSets=2^d \\]

ROLLUP

CUBE

07014021028012345678

A cube over eight dimensions generates 256 grouping sets.

That can create substantial intermediate expansion even before final aggregation.

## **6.4 Catalyst Expand operator**

Grouping sets can be implemented using an `Expand` logical and physical execution path.

Conceptually, each input row is expanded into multiple grouping-set representations.

For:

```sql
GROUP BY CUBE(branch_id, currency)
```

An input record:

```plaintext
B01, SGD, 100
```

can produce:

| Branch | Currency | Amount | Grouping ID |
| ------ | -------- | ------ | ----------- |
| B01    | SGD      | 100    | 0           |
| B01    | NULL     | 100    | 1           |
| NULL   | SGD      | 100    | 2           |
| NULL   | NULL     | 100    | 3           |

The grouping ID distinguishes subtotal-generated nulls from ordinary data nulls.

## **6.5 GROUPING and GROUPING_ID**

```sql
SELECT
    branch_id,
    currency,
    GROUPING(branch_id) AS branch_grouped,
    GROUPING(currency) AS currency_grouped,
    GROUPING_ID(branch_id, currency) AS gid,
    SUM(sgd_amount)
FROM transactions
GROUP BY CUBE(branch_id, currency);
```

For two dimensions:

\\[ GroupingID= 2\times GROUPING(branch) +GROUPING(currency) \\]

## **6.6 Interactive grouping-set expansion model**

Input records: 20,000Grouping dimensions: 4

ROLLUP grouping sets

# **5**

CUBE grouping sets

# **16**

ROLLUP expanded rows

## **100,000**

CUBE expanded rows

## **320,000**

Conceptual expansion before aggregation. Final output cardinality depends on the distinct groups in each grouping set.

## **6.7 Pivot**

Pivot transforms distinct category values into columns.

Original:

| Branch | Currency | Net |
| ------ | -------- | --- |
| B01    | SGD      | 100 |
| B01    | USD      | 200 |
| B02    | SGD      | 300 |

PySpark:

```python
pivoted = (
    transactions
    .groupBy("branch_id")
    .pivot(
        "currency",
        ["SGD", "USD", "EUR", "GBP", "JPY"]
    )
    .agg(F.sum("signed_amount"))
)
```

Result:

| Branch | SGD | USD  | EUR  | GBP  | JPY  |
| ------ | --- | ---- | ---- | ---- | ---- |
| B01    | 100 | 200  | NULL | NULL | NULL |
| B02    | 300 | NULL | NULL | NULL | NULL |

Providing explicit pivot values avoids the need for Spark to discover all distinct pivot values before establishing the output schema.

Avoid pivoting uncontrolled high-cardinality identifiers.

## **6.8 Unpivot**

Unpivot transforms columns back into rows.

```python
normalized = pivoted.unpivot(
    ids=["branch_id"],
    values=["SGD", "USD", "EUR", "GBP", "JPY"],
    variableColumnName="currency",
    valueColumnName="net_amount"
)
```

The value columns must have compatible data types.

SQL also supports `UNPIVOT` in applicable Spark versions.

Pivot followed by unpivot does not necessarily recover the original records because pivot aggregation may have discarded detail.

# **7. Window functions and analytical semantics**

## **7.1 Mathematical model**

For each input row \\(r_i\\), a window function evaluates a related collection of rows \\(W_i\\).

\\[ y_i=f(W_i) \\]

Unlike GROUP BY:

\\[ |Window(R)|=|R| \\]

A window specification consists of:

```plaintext
Partition specification
Ordering specification
Frame specification
```

## **7.2 WindowSpec**

```python
from pyspark.sql import Window
from pyspark.sql import functions as F

w = (
    Window
    .partitionBy("account_id", "currency")
    .orderBy("posted_at", "transaction_id")
    .rowsBetween(
        Window.unboundedPreceding,
        Window.currentRow
    )
)
```

Calculate cumulative movement:

```python
result = transactions.withColumn(
    "cumulative_movement",
    F.sum("signed_amount").over(w)
)
```

The window partition is a logical analytical group, not necessarily an existing Spark physical partition.

Spark may need an exchange to co-locate all rows belonging to that logical group.

## **7.3 ROWS versus RANGE**

Consider:

| Row | Timestamp order value | Amount |
| --- | --------------------- | ------ |
| A   | 10                    | 100    |
| B   | 20                    | 200    |
| C   | 20                    | 300    |
| D   | 30                    | 400    |

Using:

```sql
ROWS BETWEEN UNBOUNDED PRECEDING
         AND CURRENT ROW
```

with deterministic ordering by timestamp and row ID:

| Row | Cumulative sum |
| --- | -------------- |
| A   | 100            |
| B   | 300            |
| C   | 600            |
| D   | 1000           |

Using:

```sql
RANGE BETWEEN UNBOUNDED PRECEDING
          AND CURRENT ROW
```

ordered by the timestamp value alone:

| Row | Cumulative sum |
| --- | -------------- |
| A   | 100            |
| B   | 600            |
| C   | 600            |
| D   | 1000           |

RANGE includes ordering peers within the specified value boundary.

ROWS uses positional boundaries.

### **Window frame visualizer**

ROWSRANGE

Current row: B

Frame sum

# **300**

## **7.4 Frame boundaries**

| Boundary              | Meaning                                 |
| --------------------- | --------------------------------------- |
| `UNBOUNDED PRECEDING` | Beginning of partition                  |
| `n PRECEDING`         | Previous positional or value boundary   |
| `CURRENT ROW`         | Current row or ordering peer boundary   |
| `n FOLLOWING`         | Subsequent positional or value boundary |
| `UNBOUNDED FOLLOWING` | End of partition                        |

Examples:

```python
# Running total
w.rowsBetween(
    Window.unboundedPreceding,
    Window.currentRow
)
```

```python
# Current row and two previous rows
w.rowsBetween(-2, 0)
```

```python
# Entire logical partition
w.rowsBetween(
    Window.unboundedPreceding,
    Window.unboundedFollowing
)
```

Specify frames explicitly for financial analytics. Default frame behavior can otherwise produce unexpected peer handling.

## **7.5 Ranking functions**

Consider descending customer scores:

```plaintext
100, 90, 90, 80
```

| Score | ROW_NUMBER | RANK | DENSE_RANK | PERCENT_RANK | CUME_DIST |
| ----- | ---------- | ---- | ---------- | ------------ | --------- |
| 100   | 1          | 1    | 1          | 0            | 0.25      |
| 90    | 2          | 2    | 2          | 0.3333       | 0.75      |
| 90    | 3          | 2    | 2          | 0.3333       | 0.75      |
| 80    | 4          | 4    | 3          | 1            | 1         |

`ROW_NUMBER` assigns a unique position.

`RANK` preserves ties and leaves gaps.

`DENSE_RANK` preserves ties without gaps.

Percent rank:

\\[ PercentRank=\frac{Rank-1}{N-1} \\]

For a single-row partition, Spark returns zero.

Cumulative distribution:

\\[ CumeDist= \frac{\text{number of rows preceding or tied with current row}}N \\]

## **7.6 Deterministic ranking and tie-breaking**

Two different window specifications may be required.

```python
business_rank = (
    Window
    .partitionBy("branch_id")
    .orderBy(F.desc("total_amount"))
)
```

```python
deterministic_position = (
    Window
    .partitionBy("branch_id")
    .orderBy(
        F.desc("total_amount"),
        F.asc("customer_id")
    )
)
```

```python
ranked = customer_totals.withColumns({
    "rank": F.rank().over(business_rank),
    "dense_rank": F.dense_rank().over(business_rank),
    "row_number": F.row_number().over(
        deterministic_position
    )
})
```

Adding customer ID to the business-ranking specification would eliminate ties between otherwise equal scores.

Use the additional key for deterministic position, not necessarily for business rank.

## **7.7 NTILE**

```python
F.ntile(10).over(deterministic_position)
```

NTILE divides ordered records into approximately equal-sized buckets.

For \\(N\\) records and \\(B\\) buckets:

\\[ q=\left\lfloor\frac NB\right\rfloor \\]

\\[ r=N\bmod B \\]

The first \\(r\\) buckets contain \\(q+1\\) records. Remaining nonempty buckets contain \\(q\\) records.

NTILE does not guarantee that equal business values remain in the same bucket.

## **7.8 LAG and LEAD**

```python
w = (
    Window
    .partitionBy("account_id", "currency")
    .orderBy("posted_at", "transaction_id")
)

result = transactions.withColumns({
    "previous_amount": F.lag("signed_amount", 1).over(w),
    "next_amount": F.lead("signed_amount", 1).over(w),
    "previous_timestamp": F.lag("posted_at", 1).over(w)
})
```

These functions access records at relative positions.

For an account's first transaction, `lag` returns null unless a default is supplied.

## **7.9 FIRST_VALUE, LAST_VALUE and NTH_VALUE**

```sql
SELECT
    account_id,
    transaction_id,
    FIRST_VALUE(amount) OVER w AS first_amount,
    LAST_VALUE(amount) OVER w AS last_amount,
    NTH_VALUE(amount, 3) OVER w AS third_amount
FROM transactions
WINDOW w AS (
    PARTITION BY account_id
    ORDER BY posted_at, transaction_id
    ROWS BETWEEN UNBOUNDED PRECEDING
             AND UNBOUNDED FOLLOWING
);
```

The frame is especially important for `LAST_VALUE`.

With a frame ending at the current row, the last value may simply be the current row's value.

An entire-partition frame is required when the intended result is the final transaction value.

# **8. Advanced analytical transformations and physical window execution**

## **8.1 Running financial balances**

For an account with opening balance \\(B_0\\):

\\[ B_i=B_0+\sum\_{j=1}^{i}a_j \\]

where \\(a_j\\) is the signed transaction amount.

Consider an opening balance of SGD 1,000.

SGD 750SGD 900SGD 1KSGD 1.2KSGD 1.4KOpeningT001T002T003T004T005

A valid running balance requires:

- A validated opening balance.
- Complete transaction history after the opening-balance instant.
- A consistent account and currency grain.
- Deterministic transaction ordering.
- Correct handling of corrections, reversals and deletions.

The Lesson 24 actual laboratory calculates cumulative transaction movement from zero. It does not claim that the original fixture's opening balances and available transaction snapshots constitute complete ledger history.

## **8.2 Moving average**

For a trailing window of \\(k\\) records:

\\[ MA_i= \frac{\sum\_{j=\max(1,i-k+1)}^{i}x_j} {\min(i,k)} \\]

PySpark:

```python
w3 = (
    Window
    .partitionBy("account_id", "currency")
    .orderBy("posted_at", "transaction_id")
    .rowsBetween(-2, 0)
)

result = transactions.withColumn(
    "moving_average_3",
    F.avg("amount").over(w3)
)
```

A three-record moving average is not a three-day moving average.

## **8.3 Time-based rolling windows**

For an elapsed seven-day interval:

\\[ W_i=\\{r_j:t_i-7days\le t_j\le t_i\\} \\]

Spark SQL:

```sql
SELECT
    transaction_id,
    account_id,
    posted_at,
    SUM(signed_amount) OVER (
        PARTITION BY account_id, currency
        ORDER BY posted_at
        RANGE BETWEEN INTERVAL 7 DAYS PRECEDING
                  AND CURRENT ROW
    ) AS rolling_7_day_net
FROM transactions;
```

For UTC microsecond-based elapsed-time semantics, a numeric range can also be used where supported:

```python
micros_per_day = 86400 * 1000000

w7 = (
    Window
    .partitionBy("account_id", "currency")
    .orderBy(F.unix_micros("posted_at"))
    .rangeBetween(
        -7 * micros_per_day,
        0
    )
)
```

Bounded numeric RANGE frames generally require a single compatible numeric ordering expression.

A seven-day elapsed interval is not always equivalent to seven local calendar days across daylight-saving transitions.

## **8.4 Sessionization**

Suppose transaction events belong to the same activity session when consecutive events are no more than 30 minutes apart.

Define:

\\[ b_i= \begin{cases} 1,&i=1\\\ 1,&t_i-t\_{i-1}>1800s\\\ 0,&otherwise \end{cases} \\]

Session identity:

\\[ Session_i=\sum\_{j=1}^{i}b_j \\]

PySpark:

```python
order = (
    Window
    .partitionBy("account_id")
    .orderBy("posted_at", "transaction_id")
)

sessions = (
    transactions
    .withColumn(
        "previous_at",
        F.lag("posted_at").over(order)
    )
    .withColumn(
        "new_session",
        F.when(
            F.col("previous_at").isNull()
            | (
                F.unix_micros("posted_at")
                - F.unix_micros("previous_at")
                > 1800 * 1000000
            ),
            1
        ).otherwise(0)
    )
    .withColumn(
        "session_id",
        F.sum("new_session").over(
            order.rowsBetween(
                Window.unboundedPreceding,
                Window.currentRow
            )
        )
    )
)
```

Spark also provides `session_window` for applicable time-based aggregation workloads. That is distinct from assigning a session ID to each original row using analytical windows.

## **8.5 Gaps and islands**

A gaps-and-islands problem identifies consecutive sequences.

Example transaction activity dates:

```plaintext
December 1
December 2
December 3
December 7
December 8
December 12
```

There are three islands.

For distinct consecutive dates, subtracting row number from the date produces a constant island key.

```sql
WITH distinct_days AS (
    SELECT DISTINCT
        account_id,
        business_date
    FROM transactions
),
numbered AS (
    SELECT *,
        ROW_NUMBER() OVER (
            PARTITION BY account_id
            ORDER BY business_date
        ) AS rn
    FROM distinct_days
)
SELECT
    account_id,
    DATE_SUB(business_date, CAST(rn AS INT)) AS island_key,
    MIN(business_date) AS start_date,
    MAX(business_date) AS end_date,
    COUNT(*) AS consecutive_days
FROM numbered
GROUP BY
    account_id,
    DATE_SUB(business_date, CAST(rn AS INT));
```

This technique is useful for consecutive activity days, inactivity detection and operational monitoring.

## **8.6 WindowExec physical architecture**

A typical physical plan:

```plaintext
Window
  partitionBy: account_id, currency
  orderBy: posted_at, transaction_id
       │
       ▼
Sort
  account_id, currency,
  posted_at, transaction_id
       │
       ▼
Exchange
  hashpartitioning(account_id, currency)
       │
       ▼
Scan transactions
```

The window operator requires:

1. All records belonging to the same logical partition to be co-located.
2. Records to satisfy the required ordering.
3. Frame-specific state to be evaluated correctly.

`EnsureRequirements` can insert exchanges and sorts to satisfy these conditions.

## **8.7 Window frame implementation families**

| Frame family     | Example                            | State behavior                       |
| ---------------- | ---------------------------------- | ------------------------------------ |
| Entire partition | UNBOUNDED to UNBOUNDED             | Evaluate over complete group         |
| Growing          | UNBOUNDED PRECEDING to CURRENT ROW | Add new records                      |
| Shrinking        | CURRENT ROW to UNBOUNDED FOLLOWING | Remove or reevaluate preceding state |
| Sliding          | 10 PRECEDING to CURRENT ROW        | Move both frame boundaries           |
| Offset           | LAG, LEAD                          | Access relative records              |

An ideal additive sliding-window implementation can update its result using:

\\[ S_i=S\_{i-1}+x_i-x\_{i-k} \\]

This yields linear processing work after ordering.

However, Spark's generic window frame implementations do not necessarily use an inverse update for every aggregate. Some sliding frames can require repeated aggregate-buffer evaluation.

## **8.8 Window memory and spill**

Conventional Spark window execution can buffer records belonging to the current logical partition using spillable structures.

Relevant implementation components include:

```plaintext
WindowExec
WindowEvaluatorFactory
WindowFunctionFrame
AggregateProcessor
ExternalAppendOnlyUnsafeRowArray
```

Class organization varies by release.

Memory pressure is influenced by:

\\[ Memory\approx GroupRows\times AverageRowWidth +FrameState+SortState \\]

A single exceptionally large account group can dominate the window stage.

Spill reduces memory pressure but introduces local disk I/O and additional processing.

## **8.9 Why window skew is harder than aggregation skew**

An ordinary SUM can be salted:

```plaintext
(account_id, salt)
    ↓
Partial sum
    ↓
account_id
    ↓
Final sum
```

An ordered running balance cannot be arbitrarily salted without changing its meaning.

Each transaction depends on all earlier transactions in its account ordering.

A correct distributed prefix-sum redesign can use contiguous ordered chunks:

```plaintext
Ordered account records
        ↓
Split into contiguous chunks
        ↓
Compute local prefix sums
        ↓
Compute each chunk's total
        ↓
Compute preceding chunk offsets
        ↓
Add offsets to local prefix sums
```

For chunk \\(c\\):

\\[ GlobalPrefix\_{c,i} = LocalPrefix\_{c,i} +\sum\_{j\<c}ChunkTotal_j \\]

This works for associative prefix operations such as exact sums.

It does not automatically generalize to arbitrary ranking functions, time-based sliding windows or sessionization.

# **9. Aggregation performance engineering, source code and SQL Server comparisons**

## **9.1 Partial aggregation reduction**

Let:

- \\(N\\): input rows.
- \\(P\\): input partitions.
- \\(G_i\\): distinct grouping keys in partition \\(i\\).
- \\(G\\): global distinct grouping keys.

The number of intermediate aggregate states is approximately:

\\[ Q=\sum\_{i=1}^{P}G_i \\]

For nonempty inputs:

\\[ G\le Q\le\min(N,PG) \\]

Record reduction:

\\[ Reduction=1-\frac QN \\]

This model applies when partial aggregation produces one state per local group.

## **9.2 Actual banking aggregation work**

The Lesson 24 laboratory partitioned original transaction identities into eight simulated partitions and aggregated by business date and currency.

Actual results:

| Dataset         | Input records | Partial states | Final groups |
| --------------- | ------------- | -------------- | ------------ |
| Golden baseline | 100           | 32             | 4            |
| Normal workload | 20,000        | 600            | 75           |
| CDC live state  | 101           | 33             | 5            |

05.5K11K16.5K22KInputPartialFinal

For the normal workload:

\\[ Reduction=1-\frac{600}{20000}=97\\% \\]

The eight partitions each encountered all 75 grouping keys.

This is an actual intermediate-state count from the standalone implementation, not a measured Spark shuffle-byte reduction.

## **9.3 Shuffle-byte model**

Assume:

```plaintext
Original row width:       200 bytes
Aggregate-state width:     48 bytes
Original records:         20,000
Partial states:              600
```

Without partial aggregation:

\\[ B\_{raw}=20000\times200=4,000,000 \\]

With partial aggregation:

\\[ B\_{partial}=600\times48=28,800 \\]

Modeled reduction:

\\[ 1-\frac{28800}{4000000}=99.28\\% \\]

The row widths are illustrative assumptions. Actual Spark shuffle bytes must be collected from execution metrics.

## **9.4 Aggregation memory sizing**

A simplified hash aggregation memory model:

\\[ M\approx G(W_k+W_b+W_o) \\]

where:

- \\(W_k\\): grouping-key width.
- \\(W_b\\): aggregate-buffer width.
- \\(W_o\\): hash and allocation overhead.

### **Hash aggregation memory model**

Distinct groups per task: 1,000,000Key width: 24 bytesAggregate buffer: 48 bytesModeled overhead: 32 bytes per groupConcurrent tasks: 4

Memory per task

# **99.18 MiB**

Concurrent task memory

# **396.73 MiB**

Logical sizing model, not a measurement of Spark's actual allocator or JVM process memory.

## **9.5 Actual window skew experiment**

The original normal workload contains 20,000 transactions distributed across 2,000 account-currency window groups.

The largest group contains 4,005 records.

Using eight simulated CRC32 physical partitions produced:

02K4K6K8K01234567

Mean partition size

# **2,500**

Maximum partition size

# **5,979**

Maximum/mean ratio

# **2.3916×**

Largest logical window

# **4,005 rows**

The hottest account represents:

\\[ \frac{4005}{20000}\times100=20.025\\% \\]

of the entire workload.

This experiment measures partition assignment rather than task duration. Native Spark uses different partition-hash expressions.

## **9.6 Catalyst aggregation and window optimizations**

Important optimization opportunities include:

| Optimization                        | Potential benefit                         |
| ----------------------------------- | ----------------------------------------- |
| Predicate pushdown                  | Reduce records before aggregation         |
| Column pruning                      | Reduce shuffle and buffer width           |
| Partial aggregation                 | Reduce intermediate records               |
| Aggregate expression simplification | Reduce redundant calculations             |
| Distinct aggregate rewriting        | Organize distinct aggregation stages      |
| Window collapsing                   | Combine compatible window operators       |
| Sort reuse                          | Avoid unnecessary repeated sorting        |
| Window group limits                 | Reduce eligible top-N ranking work        |
| AQE partition coalescing            | Reduce excessive small shuffle partitions |

AQE can optimize eligible shuffle stages but cannot arbitrarily split an ordered logical window group without preserving its analytical semantics.

## **9.7 Photon**

Photon can accelerate supported aggregation and analytical operations through native vectorized execution.

Potential improvements include:

```plaintext
Columnar processing
Native hash tables
Vectorized aggregate updates
Efficient memory representations
Reduced JVM object overhead
```

Operator coverage depends on the Databricks runtime and query.

Inspect the query profile to determine which operations actually use Photon.

## **9.8 Apache Spark source-code investigation**

The following are important source-level investigation targets.

| Component                        | Investigation focus                                 |
| -------------------------------- | --------------------------------------------------- |
| `AggregateExpression`            | Aggregate function and execution mode               |
| `DeclarativeAggregate`           | Buffer initialization, update and merge expressions |
| `ImperativeAggregate`            | Programmatic aggregate-state management             |
| `TypedImperativeAggregate`       | Typed object-based aggregate buffers                |
| `HashAggregateExec`              | Physical hash aggregation                           |
| `ObjectHashAggregateExec`        | Object-based aggregate execution                    |
| `SortAggregateExec`              | Ordered aggregate execution                         |
| `TungstenAggregationIterator`    | Hash aggregation and fallback                       |
| `UnsafeFixedWidthAggregationMap` | Binary aggregate state                              |
| `HyperLogLogPlusPlus`            | Approximate distinct aggregation                    |
| `ApproximatePercentile`          | Approximate percentile aggregation                  |
| `QuantileSummaries`              | Quantile summary maintenance                        |
| `WindowExec`                     | Physical analytical window                          |
| `WindowFunctionFrame`            | Frame evaluation                                    |
| `AggregateProcessor`             | Aggregate evaluation inside windows                 |
| `EnsureRequirements`             | Distribution and ordering enforcement               |

Relevant source directories:

- [Spark physical aggregate operators](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution/aggregate?utm_source=chatgpt.com)
- [Spark physical window operators](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution/window?utm_source=chatgpt.com)
- [Catalyst aggregate expressions](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/expressions/aggregate?utm_source=chatgpt.com)

For a reproducible investigation, select the Git tag corresponding to your runtime.

```bash
git clone https://github.com/apache/spark.git

cd spark

git grep -n 'class HashAggregateExec'
git grep -n 'class TungstenAggregationIterator'
git grep -n 'class ObjectHashAggregateExec'
git grep -n 'class HyperLogLogPlusPlus'
git grep -n 'class ApproximatePercentile'
git grep -n 'class WindowExec'
git grep -n 'class SlidingWindowFunctionFrame'
git grep -n 'class UnboundedPrecedingWindowFunctionFrame'
```

These are architecture explanations and source-navigation instructions. A pinned upstream source release was not retrieved and inspected during this lesson.

## **9.9 SQL Server physical operator comparison**

| Engineering concern        | SQL Server                                 | Spark SQL                        |
| -------------------------- | ------------------------------------------ | -------------------------------- |
| Hash aggregation           | Hash Match (Aggregate)                     | HashAggregateExec                |
| Ordered aggregation        | Stream Aggregate                           | SortAggregateExec                |
| Parallel local aggregation | Local aggregate                            | Partial aggregate                |
| Parallel final aggregation | Global aggregate                           | Final aggregate                  |
| Redistribution             | Repartition Streams                        | ShuffleExchangeExec              |
| Ranking                    | Sequence Project and related operators     | WindowExec                       |
| Partition boundaries       | Segment                                    | Window partition processing      |
| Window buffering           | Window Spool in applicable plans           | Spillable window buffers         |
| Window aggregation         | Window Aggregate                           | WindowExec with aggregate frames |
| Memory allocation          | Query memory grant                         | Executor execution memory        |
| Spill storage              | TempDB                                     | Executor local spill storage     |
| Adaptive execution         | Memory grant feedback and related features | AQE and runtime statistics       |

SQL Server example:

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    AccountId,
    Currency,
    PostedAt,
    TransactionId,
    SignedAmount,

    SUM(SignedAmount) OVER (
        PARTITION BY AccountId, Currency
        ORDER BY PostedAt, TransactionId
        ROWS UNBOUNDED PRECEDING
    ) AS RunningMovement

FROM dbo.Transactions;
```

A suitable SQL Server index can sometimes supply the required ordering:

```sql
CREATE INDEX IX_Transactions_AnalyticalOrder
ON dbo.Transactions (
    AccountId,
    Currency,
    PostedAt,
    TransactionId
)
INCLUDE (SignedAmount);
```

Spark's file-based storage organization and distributed partitioning do not provide an identical conventional B-tree access path.

Even if files contain locally sorted records, Spark may still require a shuffle and sort unless the scan exposes compatible distribution and ordering guarantees.

# **10. Actual implementation, regression testing and practical laboratories**

## **10.1 Lesson 24 engineering package**

The standalone implementation has been created and executed against our original M01 fixtures and previous engineering packages.

**Lesson 24 — Banking Analytical Engineering Laboratory**

Python implementations, partial aggregation, running totals, rolling frames, ranking, skew analysis, CDC replay and regression evidence.

Download lesson24-analytics.zip

Package structure:

```plaintext
lesson24/
├── analytics.py
├── test_analytics.py
├── results.json
├── tests.txt
└── regression.txt
```

The package reuses previous lesson modules. It does not replace or regenerate the original banking datasets.

## **10.2 Actual integration architecture**

Original M01 fixturesManifest verificationLesson 20 snapshotvalidationLesson 19 typed transactiontuplesOriginal reference dataLesson 23 referenceintegrationPartial aggregationFinal aggregationOrdered account-currencygroupsRunning movementThree-row rolling frameLesson 21 FX reconciliationExact manifest comparisonIndependent frame validationFinancial controlsExecution evidence

## **10.3 Actual partial aggregation implementation**

The following function is included in the executed package.

```python
from collections import defaultdict


def partial(rows):

    d = defaultdict(lambda: [0, 0])

    for _, day, cur, u in rows:

        v = d[day + "|" + cur]

        v[0] += 1
        v[1] += u

    return dict(d)
```

The transaction tuple representation is:

```plaintext
transaction_id
business_date
currency
signed_amount_scaled_integer
```

Amounts retain four decimal places using integer units.

For example:

```plaintext
115.0000 SGD → 1,150,000 units
```

## **10.4 Actual final aggregation implementation**

```python
def merge(parts):

    d = defaultdict(lambda: [0, 0])

    for part in parts:

        for k, (n, s) in part.items():

            d[k][0] += n
            d[k][1] += s

    return dict(d)
```

The state contains:

```plaintext
[count, signed_amount_sum]
```

Both fields support exact associative merging.

The implementation validates:

```python
assert merge(parts) == expected

assert merge(parts[::-1]) == expected
```

Here, `expected` is obtained from the original M01 manifest, rather than generated solely by the same aggregation implementation.

## **10.5 Actual analytical window implementation**

The following implementation calculates running movement and a trailing three-row sum.

```python
from collections import defaultdict, deque


def windows(records):

    groups = defaultdict(list)

    for r in records:

        groups[r[:2]].append(r)

    out = {}
    visits = 0
    naive = 0

    for key, rs in groups.items():

        rs.sort(
            key=lambda r: (r[2], r[3])
        )

        total = 0
        rolling = 0

        q = deque()

        for i, r in enumerate(rs):

            total += r[4]

            q.append(r[4])
            rolling += r[4]

            if len(q) > 3:

                rolling -= q.popleft()

            out[r[3]] = (
                total,
                rolling,
                len(q)
            )

            visits += 1
            naive += i + 1

        assert total == sum(
            r[4] for r in rs
        )

    return out, visits, naive
```

The analytical record representation is:

```plaintext
(account_id, currency, posted_at, transaction_id, signed_units)
```

The algorithm orders by:

```plaintext
posted_at ASC
transaction_id ASC
```

The transaction ID resolves timestamp ties deterministically.

The rolling state retains at most three monetary values, but the implementation still materializes and sorts the input groups in memory.

## **10.6 Independent window validation**

For every original accepted transaction, the laboratory independently reconstructs the expected trailing frame:

```python
frame = rs[max(0, i - 2):i + 1]
```

Expected rolling sum:

```python
sum(x[4] for x in frame)
```

Expected running movement is independently accumulated and compared with the produced output.

The complete result is also recomputed using reversed input ordering.

```python
assert windows(records[::-1])[0] == original
```

All three original datasets passed these checks.

## **10.7 Actual ranking implementation**

```python
def ranks(values):

    out = []
    prev = None
    dense = 0
    rank = 0

    for i, v in enumerate(
        sorted(values, reverse=True),
        1
    ):

        if i == 1 or v != prev:

            rank = i
            dense += 1

        out.append(
            (v, i, rank, dense)
        )

        prev = v

    return out
```

Actual executed ranking test:

```python
ranks([90, 100, 90, 80])
```

Expected and verified output:

| Value | Row number | Rank | Dense rank |
| ----- | ---------- | ---- | ---------- |
| 100   | 1          | 1    | 1          |
| 90    | 2          | 2    | 2          |
| 90    | 3          | 2    | 2          |
| 80    | 4          | 4    | 3          |

This test validates tie semantics for numeric values. It is not a general implementation of all Spark ranking functions or null-ordering policies.

## **10.8 Actual prefix-sum execution-work comparison**

A naive running-total algorithm recalculates every preceding value for every output row.

For a group containing \\(n\\) records:

\\[ Work\_{naive}= \sum\_{i=1}^{n}i =\frac{n(n+1)}2 \\]

Incremental running total:

\\[ Work\_{incremental}=n \\]

Actual input-group-derived work counters:

| Dataset         | Naive prefix visits | Incremental visits |
| --------------- | ------------------- | ------------------ |
| Golden baseline | 550                 | 100                |
| Normal workload | 8,102,537           | 20,000             |
| CDC live state  | 562                 | 101                |

Normal workload — prefix calculation work

# **405.13×**

Ratio of modeled naive input visits to actual incremental visits

Naive prefix calculation

**8,102,537**

Incremental calculation

**20,000**

The naive count is calculated from actual group sizes; the quadratic algorithm was not separately timed or executed. Sorting and output construction are excluded from both counters.

The incremental algorithm reduces prefix-calculation work by approximately 99.75%.

This is not a measured runtime speedup.

## **10.9 Actual window group characteristics**

| Metric                   | Golden | Normal | CDC |
| ------------------------ | ------ | ------ | --- |
| Transaction rows         | 100    | 20,000 | 101 |
| Account-currency groups  | 10     | 2,000  | 10  |
| Largest logical group    | 10     | 4,005  | 11  |
| Running movement results | 100    | 20,000 | 101 |
| Rolling-frame results    | 100    | 20,000 | 101 |

The hot group demonstrates how one analytical partition can dominate a workload even when the global average group size is small.

For the normal workload:

\\[ MeanGroupSize=\frac{20000}{2000}=10 \\]

Yet the largest group is 4,005 rows.

The largest group is therefore 400.5 times the mean logical group size.

## **10.10 Actual financial reconciliation**

All 11 manifest-covered original fixture files were verified.

### **Golden baseline**

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

### **Normal workload**

All 75 original date-and-currency groups matched the original manifest.

### **Reporting-currency reconciliation**

| Dataset         | Transactions | SGD-equivalent net |
| --------------- | ------------ | ------------------ |
| Golden baseline | 100          | -235.5000          |
| Normal workload | 20,000       | -55,436.8113       |
| CDC live state  | 101          | -197.9044          |

The established Lesson 21 row-level HALF_UP FX rounding policy was reused.

No new monetary rounding policy was introduced.

## **10.11 Actual effective-dated customer integration**

The original accounts, customers, branches, products and FX references were reused.

Customer versions were selected using parsed effective timestamps.

| Dataset         | RETAIL | PREMIER |
| --------------- | ------ | ------- |
| Golden baseline | 95     | 5       |
| Normal workload | 20,000 | 0       |
| CDC live state  | 96     | 5       |

These results agree with the Lesson 23 temporal integration controls.

## **10.12 Actual CDC replay**

The original four CDC batches were processed using the established M01 pipeline.

The resulting 101 live records were used for analytical processing.

The implementation verified:

- All five final-state reconciliation groups.
- Exact partial and final aggregation equivalence.
- All 101 running movement results.
- All 101 rolling-frame results.
- Effective-dated customer attribution.
- Exact reporting-currency reconciliation.
- Unchanged final state after replaying all four committed batches.

Each replayed batch returned `REPLAY`.

The original six intentional quarantine exceptions remain unresolved. Successful analytical processing does not override the existing financial publication gate.

## **10.13 Actual regression testing**

Executed regression tests

# **9 / 9 passed**

**Lesson 24 analytics tests**

5 tests · 1.015 seconds

5/5

**Lesson 23 join regression**

4 tests · 3.510 seconds

4/4

| Executed test                               | Result |
| ------------------------------------------- | ------ |
| Empty aggregation and window inputs         | Passed |
| Partial and final aggregate merge           | Passed |
| Deterministic ordering and trailing frame   | Passed |
| Ranking and tie semantics                   | Passed |
| Original banking dataset integration        | Passed |
| Previous empty join regression              | Passed |
| Previous join integration regression        | Passed |
| Previous duplicate and null join regression | Passed |
| Previous reference uniqueness regression    | Passed |

The full earlier Lessons 13–22 regression suites were not independently rerun.

## **10.14 Reproducing the actual laboratory**

Extract the existing packages into a common working directory.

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

unzip lesson24-analytics.zip \
    -d banking-engineering
```

Execute:

```bash
cd banking-engineering

python lesson24/analytics.py
```

Run tests:

```bash
cd lesson24

python -m unittest -v
```

The laboratory uses standard-library Python and the previous engineering modules.

## **10.15 Practical PySpark laboratory A — financial aggregation**

The following native Spark laboratories are prepared for execution in Databricks Free Edition. They have not been executed in a live Spark environment during this lesson.

Reuse the validated transaction DataFrame from Lessons 19–23.

```python
from pyspark.sql import functions as F
from pyspark.sql import Window

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)
```

Aggregate:

```python
daily = (
    accepted
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_amount"),
        F.sum("amount").alias("gross_amount"),
        F.count_distinct("account_id")
            .alias("active_accounts")
    )
)
```

Inspect:

```python
daily.show()

daily.explain("extended")

daily.explain("formatted")
```

Look for partial aggregate functions, exchanges and final aggregation.

## **10.16 Laboratory B — partial and final aggregation equivalence**

Create a deterministic simulated shard:

```python
sharded = accepted.withColumn(
    "shard",
    F.pmod(
        F.xxhash64("transaction_id"),
        F.lit(8)
    )
)
```

Partial aggregation:

```python
partial = (
    sharded
    .groupBy(
        "shard",
        "business_date",
        "currency"
    )
    .agg(
        F.count("*").alias("partial_count"),
        F.sum("signed_amount").alias("partial_net")
    )
)
```

Final aggregation:

```python
final = (
    partial
    .groupBy("business_date", "currency")
    .agg(
        F.sum("partial_count")
            .alias("transaction_count"),

        F.sum("partial_net")
            .alias("net_amount")
    )
)
```

Compare with direct aggregation:

```python
direct = (
    accepted
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_amount")
    )
)
```

Normalize both output schemas to the same validated decimal precision before comparison if their derived SUM precisions differ.

```python
assert direct.exceptAll(final).count() == 0
assert final.exceptAll(direct).count() == 0
```

The native Spark shard distribution need not match the standalone CRC32 experiment.

## **10.17 Laboratory C — statistical and approximate aggregates**

```python
profile = accepted.agg(
    F.count("*").alias("rows"),

    F.count_distinct("account_id")
        .alias("exact_accounts"),

    F.approx_count_distinct(
        "account_id",
        0.05
    ).alias("approx_accounts"),

    F.avg("amount").alias("average"),

    F.stddev_pop("amount").alias("stddev"),

    F.percentile_approx(
        "amount",
        [0.50, 0.95, 0.99],
        10000
    ).alias("percentiles")
)

profile.show(truncate=False)
```

Compare exact and approximate cardinalities:

\\[ RelativeError= \frac{|\hat D-D|}{D} \\]

For the original normal workload, the exact number of account identities is 2,000.

The approximate estimate remains a pending native Spark result.

## **10.18 Laboratory D — deterministic running movement**

```python
order = (
    Window
    .partitionBy("account_id", "currency")
    .orderBy("posted_at", "transaction_id")
)

running = accepted.withColumn(
    "running_movement",

    F.sum("signed_amount").over(
        order.rowsBetween(
            Window.unboundedPreceding,
            Window.currentRow
        )
    )
)
```

Inspect:

```python
(
    running
    .filter(F.col("account_id") == "A001")
    .orderBy("posted_at", "transaction_id")
    .show(30, truncate=False)
)
```

Expected cardinality:

```python
assert running.count() == accepted.count()
```

## **10.19 Laboratory E — final movement reconciliation**

Select the last ordered record in each account-currency group.

```python
reverse_order = (
    Window
    .partitionBy("account_id", "currency")
    .orderBy(
        F.desc("posted_at"),
        F.desc("transaction_id")
    )
)

last_movements = (
    running
    .withColumn(
        "rn",
        F.row_number().over(reverse_order)
    )
    .filter(F.col("rn") == 1)
    .select(
        "account_id",
        "currency",
        F.col("running_movement").alias("net_amount")
    )
)
```

Independent grouped result:

```python
account_totals = (
    accepted
    .groupBy("account_id", "currency")
    .agg(
        F.sum("signed_amount").alias("net_amount")
    )
)
```

Validate:

```python
assert last_movements.exceptAll(
    account_totals
).count() == 0

assert account_totals.exceptAll(
    last_movements
).count() == 0
```

This establishes the invariant:

\\[ FinalRunningMovement=GroupedNetMovement \\]

## **10.20 Laboratory F — rolling analytical frames**

```python
rolling = running.withColumns({

    "rolling_3_sum":
        F.sum("signed_amount").over(
            order.rowsBetween(-2, 0)
        ),

    "rolling_3_average":
        F.avg("amount").over(
            order.rowsBetween(-2, 0)
        ),

    "rolling_3_count":
        F.count("*").over(
            order.rowsBetween(-2, 0)
        )
})
```

Frame cardinality must satisfy:

```python
assert rolling.filter(
    (F.col("rolling_3_count") < 1)
    | (F.col("rolling_3_count") > 3)
).count() == 0
```

The first two transactions in a logical group have smaller frames.

## **10.21 Laboratory G — ranking customer activity**

Use the effective-dated customer-enriched and FX-valued dataset from Lesson 23.

```python
customer_totals = (
    valued
    .groupBy("customer_id")
    .agg(
        F.count("*").alias("transaction_count"),

        F.sum(
            F.abs("sgd_amount")
        ).alias("gross_sgd_volume")
    )
)
```

Create business ranks and deterministic positions:

```python
score_order = Window.orderBy(
    F.desc("gross_sgd_volume")
)

position_order = Window.orderBy(
    F.desc("gross_sgd_volume"),
    F.asc("customer_id")
)

ranked = customer_totals.withColumns({

    "rank":
        F.rank().over(score_order),

    "dense_rank":
        F.dense_rank().over(score_order),

    "percent_rank":
        F.percent_rank().over(score_order),

    "cume_dist":
        F.cume_dist().over(score_order),

    "row_number":
        F.row_number().over(position_order),

    "decile":
        F.ntile(10).over(position_order)
})
```

A global window without `partitionBy` may require a single physical partition.

For large customer populations, investigate branch-level ranking, eligible top-N optimization or a redesigned distributed ranking algorithm.

## **10.22 Laboratory H — grouping sets and multidimensional reporting**

```python
valued.createOrReplaceTempView(
    "banking_analytics"
)
```

```sql
SELECT
    branch_id,
    customer_segment,
    GROUPING_ID(
        branch_id,
        customer_segment
    ) AS grouping_level,

    COUNT(*) AS transaction_count,

    SUM(sgd_amount) AS net_sgd

FROM banking_analytics

GROUP BY GROUPING SETS (
    (branch_id, customer_segment),
    (branch_id),
    (customer_segment),
    ()
);
```

Validate that the grand-total row matches the established FX reconciliation control.

Do not sum all output subtotal rows together; the grouping sets deliberately represent overlapping analytical populations.

## **10.23 Laboratory I — execution-plan forensics**

Use the M03 methodology to inspect both aggregation and window execution.

```python
daily.explain("formatted")
running.explain("formatted")
rolling.explain("formatted")
ranked.explain("formatted")
```

Collect the following metrics where the environment exposes them:

| Metric                  | Aggregation | Window                   |
| ----------------------- | ----------- | ------------------------ |
| Input rows              | Measure     | Measure                  |
| Output rows             | Measure     | Measure                  |
| Partial aggregate rows  | Measure     | Not generally applicable |
| Shuffle read/write      | Measure     | Measure                  |
| Sort duration           | If present  | Measure                  |
| Peak execution memory   | Measure     | Measure                  |
| Spill bytes             | Measure     | Measure                  |
| Task p50/p95/p99        | Measure     | Measure                  |
| Maximum partition size  | Measure     | Measure                  |
| Initial and final plans | Inspect     | Inspect                  |
| Photon execution        | Inspect     | Inspect                  |

Materialize the actual calculated analytical columns during benchmarking.

A simple `count()` can allow Catalyst to prune unused window expressions and therefore fail to benchmark the intended workload.

# **11. Enterprise banking architecture, troubleshooting and best practices**

## **11.1 Analytical processing architecture**

Bronze immutable eventsTyped validationCDC current stateValidated referencedimensionsTemporal enrichmentFX valuationSilver analytical transactionsDaily currency reconciliationAccount running movementCustomer activity rankingsRolling risk indicatorsBranch and productsummariesFinancial control gateAnalytical quality gateGold financial reportingGold analytical reporting

## **11.2 CDC corrections and cumulative balances**

A correction to a historical transaction affects all subsequent cumulative balances within the same analytical account-currency group.

Suppose:

```plaintext
T001: +100
T002:  -30
T003:  +50
T004:  -20
```

Original cumulative movement:

```plaintext
100, 70, 120, 100
```

Correct T002 from -30 to -10.

New cumulative movement:

```plaintext
100, 90, 140, 120
```

The correction delta is:

\\[ \Delta=-10-(-30)=20 \\]

Every cumulative value at or after the corrected transaction changes by 20.

A production incremental analytical pipeline must therefore identify the earliest affected ordering position, not merely update the corrected transaction's output row.

## **11.3 Incremental aggregation versus incremental windows**

| Transformation       | Incremental behavior                                   |
| -------------------- | ------------------------------------------------------ |
| SUM                  | Add new contribution or subtract previous contribution |
| COUNT                | Adjust record count                                    |
| AVG                  | Maintain sum and count                                 |
| MIN/MAX              | Deleting the extremum may require recomputation        |
| Exact distinct count | Requires membership or frequency state                 |
| HLL                  | Mergeable, but generally not directly subtractable     |
| Running total        | Historical changes affect subsequent rows              |
| Trailing row window  | Inserts/deletes can shift frame membership             |
| Time-range window    | Changes affect a time-dependent neighborhood           |
| Ranking              | Changes can affect many ranked records                 |
| Sessionization       | Late records can merge or split sessions               |

Mergeability does not automatically imply invertibility.

This distinction is fundamental when moving from batch analytics to incremental Delta Lake pipelines.

## **11.4 Troubleshooting matrix**

| Symptom                        | Likely cause                       | Engineering response                       |
| ------------------------------ | ---------------------------------- | ------------------------------------------ |
| Incorrect average              | Average of local averages          | Merge sum and count                        |
| Unexpected null total          | All values null or empty input     | Review missing-value semantics             |
| Large aggregate shuffle        | High group cardinality             | Inspect partial aggregation effectiveness  |
| Hash aggregation spill         | Excessive group-state memory       | Review key width and partition sizing      |
| Executor OOM                   | Unbounded collection state         | Avoid collecting huge groups               |
| Slow cube                      | Exponential grouping-set expansion | Select required grouping sets              |
| Excessively wide pivot         | High-cardinality pivot column      | Restrict explicit pivot values             |
| Nondeterministic first/last    | Unordered distributed input        | Use explicit analytical ordering           |
| Running total jumps            | RANGE peer behavior                | Specify intended ROWS frame                |
| Incorrect final balance        | Incomplete ledger history          | Validate opening and history boundaries    |
| Rank ties disappear            | Added unique tie-breaker to rank   | Separate business rank and row position    |
| One very slow window task      | Hot logical partition              | Profile group sizes and redesign if needed |
| Global ranking bottleneck      | Single logical window partition    | Reduce scope or redesign algorithm         |
| Approximate count mismatch     | Expected estimator error           | Use exact count for control totals         |
| Incorrect monetary grand total | Mixed currencies                   | Group by currency or use validated FX      |

## **11.5 Anti-pattern — unordered collect_list**

```python
transactions.groupBy("account_id").agg(
    F.collect_list("transaction_id")
)
```

The resulting array ordering is not guaranteed after shuffle.

For bounded collections requiring deterministic order:

```python
ordered = (
    transactions
    .groupBy("account_id")
    .agg(
        F.sort_array(
            F.collect_list(
                F.struct(
                    "posted_at",
                    "transaction_id",
                    "signed_amount"
                )
            )
        ).alias("ordered_transactions")
    )
)
```

This can still consume substantial memory for large account groups.

Do not use it as an unbounded transaction-history storage strategy.

## **11.6 Anti-pattern — global window when grouping is sufficient**

Incorrect approach for a global summary:

```python
w = Window.partitionBy()

transactions.withColumn(
    "global_total",
    F.sum("signed_amount").over(w)
)
```

This attaches the global total to every row and may concentrate execution into a single partition.

If only one total is required:

```python
transactions.agg(
    F.sum("signed_amount")
)
```

For a large dataset that needs the global total attached to every record, a separately calculated scalar aggregate followed by an eligible broadcast join may be preferable.

## **11.7 Anti-pattern — using floating point for financial reconciliation**

```python
df.withColumn(
    "amount",
    F.col("amount").cast("double")
)
```

Binary floating point cannot exactly represent many decimal monetary values.

Prefer validated decimal types or exact scaled-integer representations.

For Spark decimal SUM, derived result precision commonly grows by ten digits, subject to the maximum precision of 38.

For example:

```plaintext
Input: DECIMAL(20,4)
SUM:   DECIMAL(30,4)
```

Decimal arithmetic can still overflow when its representable range is exceeded.

ANSI behavior and explicit casts must be included in the financial calculation contract.

## **11.8 Production analytical invariants**

For ordinary windows:

\\[ N\_{output}=N\_{input} \\]

For exact aggregation:

\\[ \sum GroupCounts=N\_{input} \\]

For account running movement:

\\[ LastPrefixSum=AccountNetMovement \\]

For partial aggregation:

\\[ Aggregate(R)=Merge(Partial(R_1),...,Partial(R_P)) \\]

For deterministic analytical processing:

\\[ Result(R)=Result(Permute(R)) \\]

provided the analytical ordering is explicitly defined and the functions have deterministic semantics.

These invariants should be implemented as production control checks, not merely documented assumptions.

# **12. Lesson completion, engineering evidence and official references**

## **12.1 Actual engineering completion**

| Objective                            | Status                   |
| ------------------------------------ | ------------------------ |
| Original fixture verification        | 11/11 files              |
| Golden baseline                      | 100 records processed    |
| Normal workload                      | 20,000 records processed |
| CDC live state                       | 101 records processed    |
| Original reference reuse             | Completed                |
| Effective-dated customer attribution | Validated                |
| Partial aggregation                  | Executed                 |
| Final aggregation                    | Executed                 |
| Reversed merge-order equivalence     | Passed                   |
| Running account movement             | Executed                 |
| Three-row rolling frames             | Executed                 |
| Independent frame validation         | Passed                   |
| Deterministic input reordering       | Passed                   |
| Ranking and tie semantics            | Passed                   |
| Partition-skew analysis              | Executed                 |
| Prefix-work comparison               | Completed                |
| Original-currency reconciliation     | Exact                    |
| FX reconciliation                    | Exact                    |
| CDC committed-batch replay           | Passed                   |
| Lesson 24 regression tests           | 5/5 passed               |
| Lesson 23 regression tests           | 4/4 passed               |
| Native Spark execution               | Pending                  |
| Databricks Free Edition acceptance   | Pending                  |

## **12.2 Most important measured results**

Original 20,000-row banking workload

# **97%**

Partial aggregation record reduction

# **405.13×**

Naive-to-incremental prefix work ratio

# **4,005**

Largest logical window group

# **75/75**

Exact reconciliation groups

Preserved reporting-currency net

# **−55,436.8113 SGD**

## **12.3 Implementation decisions and limitations**

The actual engineering package verifies exact aggregation, ordered cumulative movement, rolling three-row frames, ranking ties, reference integration and deterministic CDC replay.

The following boundaries remain important:

- The running movement starts at zero rather than asserting a complete account ledger balance.
- The standalone implementation uses in-memory Python groups and sorting, not distributed or bounded-memory Spark execution.
- Partial aggregation uses eight simulated CRC32 partitions.
- The naive prefix-work counter is derived mathematically from actual group sizes; the naive algorithm was not separately executed or timed.
- The ranking implementation was tested using a controlled tie dataset, rather than ranking all original customers.
- HyperLogLog++, approximate percentiles, statistical aggregates, grouping sets, sessionization and time-based RANGE frames were explained but not executed in the standalone regression suite.
- No new external spill implementation or physical spill experiment was performed; Lesson 16 remains the established standalone spill foundation.
- The complete M03 and Lessons 13–22 regression suites were not independently rerun.
- Native Spark physical plans, task metrics, Photon execution and Databricks acceptance remain pending.
- The Apache Spark source-code entry points were identified, but a pinned upstream release was not independently inspected.

These distinctions prevent conceptual cost models from being confused with measured distributed execution results.

## **12.4 Core engineering takeaways**

| Principle                                           | Engineering implication                       |
| --------------------------------------------------- | --------------------------------------------- |
| Aggregation changes grain                           | Define the intended analytical output         |
| Windows preserve grain                              | Retain transaction identity                   |
| Mergeable state enables distributed aggregation     | Use sufficient statistics                     |
| Exact distinct state can grow                       | Consider cardinality and memory               |
| Approximate aggregates trade accuracy for resources | Keep exact financial controls                 |
| Partial aggregation reduces shuffle records         | Measure local grouping effectiveness          |
| ROWS and RANGE differ                               | Specify frame semantics explicitly            |
| Ranking requires deliberate tie handling            | Separate rank from deterministic position     |
| Ordered windows require co-location and sorting     | Inspect exchanges and sorts                   |
| Window skew differs from aggregate skew             | Do not apply arbitrary salting                |
| Historical corrections propagate                    | Design incremental recomputation boundaries   |
| Financial arithmetic requires exactness             | Preserve decimal precision and currency grain |

## **12.5 Official references**

### **Apache Spark**

| Reference                                                                                                                       | Subject                            |
| ------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------- |
| [Spark SQL GROUP BY](https://spark.apache.org/docs/latest/sql-ref-syntax-qry-select-groupby.html?utm_source=chatgpt.com)        | Grouping sets, rollup and cube     |
| [Spark SQL window functions](https://spark.apache.org/docs/latest/sql-ref-syntax-qry-select-window.html?utm_source=chatgpt.com) | Analytical window semantics        |
| [Spark built-in functions](https://spark.apache.org/docs/latest/sql-ref-functions-builtin.html?utm_source=chatgpt.com)          | Aggregate and analytical functions |
| [PySpark Window API](https://spark.apache.org/docs/latest/api/python/reference/pyspark.sql/window.html?utm_source=chatgpt.com)  | WindowSpec and frame boundaries    |
| [Spark performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)             | Shuffle and AQE                    |
| [Apache Spark source code](https://github.com/apache/spark?utm_source=chatgpt.com)                                              | Internal implementations           |

### **Databricks**

| Reference                                                                                                           | Subject                  |
| ------------------------------------------------------------------------------------------------------------------- | ------------------------ |
| [Databricks SQL language reference](https://docs.databricks.com/aws/en/sql/language-manual/?utm_source=chatgpt.com) | SQL functions and syntax |
| [Adaptive Query Execution](https://docs.databricks.com/aws/en/optimizations/aqe?utm_source=chatgpt.com)             | Runtime optimization     |
| [Photon](https://docs.databricks.com/aws/en/compute/photon?utm_source=chatgpt.com)                                  | Native execution engine  |

### **Microsoft SQL Server**

| Reference                                                                                                                                                          | Subject                      |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ---------------------------- |
| [SELECT OVER clause](https://learn.microsoft.com/en-us/sql/t-sql/queries/select-over-clause-transact-sql?utm_source=chatgpt.com)                                   | Analytical windows           |
| [GROUP BY](https://learn.microsoft.com/en-us/sql/t-sql/queries/select-group-by-transact-sql?utm_source=chatgpt.com)                                                | Multidimensional aggregation |
| [Showplan operator reference](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com) | Physical operator internals  |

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

Lesson 24 — Aggregations, Window Functions & Analytical Transformations

Covered

25

Lesson 25 — Transformation Performance Engineering & M04 Integration

Next lesson · Phase 04 milestone

6 of 7 lessons covered in our established Phase 04 teaching sequence.

# **Next lesson**

## **Lesson 25 — Transformation Performance Engineering & Milestone M04**

The next lesson consolidates Lessons 19–24 into an integrated transformation engineering laboratory covering typed schemas, quality gates, scalar functions, nested data, temporal joins, distributed aggregation and analytical windows.

Start Lesson 25 — Transformation Performance Engineering & Milestone M04.

Continue our established Phase 04 — SQL and PySpark Transformations teaching sequence, distinguishing it from the original roadmap numbering. Complete Phase 04 and follow our established 12-section learning standard.

Teach me in full technical detail, consolidating Lessons 19–24, including typed DataFrame transformations, schema enforcement, ANSI semantics, decimal precision, null handling, data-quality rules, quarantine architecture, scalar functions, Unicode normalization, timestamp semantics, FX conversion, nested schemas, JSON processing, higher-order functions, explode cardinality, relational joins, temporal reference integration, join fan-out prevention, broadcast hash joins, shuffled hash joins, sort-merge joins, distributed aggregation, aggregate buffers, grouping sets, analytical windows, running balances, rolling frames, ranking, deterministic ordering and incremental analytical recomputation.

Include transformation execution-plan forensics, Catalyst optimization, predicate pushdown, column pruning, expression simplification, common subexpression elimination, nested field pruning, exchange and sort reuse, WholeStageCodegen, Photon, Adaptive Query Execution, Python UDF overhead, Arrow, built-in functions versus UDFs, memory consumption, shuffle optimization, data skew, spill analysis, task-duration distributions, performance benchmarking and end-to-end financial correctness.

Include internal architecture diagrams, sequence diagrams, mathematical derivations, execution cost models, SQL Server comparisons, Apache Spark source-code investigation, actual standalone Python transformation pipeline integration, instrumentation, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 and M03 packages, Lessons 13–18, Lesson 19 typed transformations, Lesson 20 data-quality implementation, Lesson 21 scalar and FX implementation, Lesson 22 nested-data implementation, Lesson 23 relational integration and join implementation and Lesson 24 aggregation and analytical window implementation.

Reuse the original 100-row golden baseline, 20,000-row normal workload, original reference data, effective-dated customer history and relevant CDC fixtures.

Implement a reproducible end-to-end transformation engineering laboratory with actual regression testing, accepted and rejected record accounting, schema validation, deterministic replay, exact original-currency and reporting-currency reconciliation, temporal attribution, nested-data normalization, join cardinality controls, partial aggregation equivalence, analytical window correctness and controlled before-and-after execution-work comparisons.

Complete Milestone M04 — SQL and PySpark Transformation Engineering, distinguishing completed local engineering evidence from pending native Spark and Databricks acceptance criteria.

No knowledge assessment.
