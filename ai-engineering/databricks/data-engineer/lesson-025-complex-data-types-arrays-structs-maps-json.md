# **Lesson 25 — Transformation Performance Engineering & Milestone M04**

## **Phase 04 — SQL and PySpark Transformations**

A production data transformation pipeline must satisfy two independent engineering requirements:

1. **Correctness:** Every accepted transaction, monetary value, reference relationship and analytical result must satisfy its business contract.
2. **Performance:** The pipeline must satisfy its throughput, latency, memory, scalability and operational cost requirements.

An optimization that makes a financial pipeline faster but changes its reconciliation results is a regression, not an improvement.

In this lesson, we consolidate Lessons 19–24 into an end-to-end transformation engineering architecture and complete the local engineering portion of Milestone M04.

We continue our established teaching sequence, rather than the original Master Roadmap numbering.

# **1. Learning objectives and transformation engineering foundations**

## **1.1 Learning objectives**

| Engineering domain      | Required competency                                      |
| ----------------------- | -------------------------------------------------------- |
| Schema engineering      | Enforce explicit types and structural contracts          |
| Data quality            | Separate accepted, rejected, duplicate and stale records |
| Scalar transformations  | Preserve decimal, Unicode and temporal semantics         |
| Nested data             | Normalize JSON, arrays, maps and structs safely          |
| Relational integration  | Prevent incorrect join multiplicity                      |
| Temporal integration    | Select point-in-time reference versions                  |
| Aggregation             | Combine partial results correctly                        |
| Analytical windows      | Preserve deterministic ordering and frame semantics      |
| Catalyst                | Investigate logical and physical optimization            |
| Code generation         | Understand JVM execution and operator fusion             |
| Python execution        | Understand UDF and Arrow boundaries                      |
| Distributed performance | Diagnose shuffle, skew, sorting and spill                |
| Benchmarking            | Compare equivalent workloads reproducibly                |
| Financial engineering   | Preserve exact original and reporting-currency controls  |

## **1.2 Consolidating Phase 04**

| Lesson | Engineering foundation                            |
| ------ | ------------------------------------------------- |
| 19     | Typed DataFrame programming                       |
| 20     | Data cleaning and quality enforcement             |
| 21     | Scalar transformations and FX calculations        |
| 22     | Nested structures and JSON processing             |
| 23     | Relational and temporal integration               |
| 24     | Aggregations and analytical windows               |
| 25     | End-to-end transformation performance engineering |

## **1.3 The transformation engineering contract**

Let \\(R\\) represent an immutable source dataset, \\(T\\) a transformation pipeline, and \\(O\\) its output.

\\[ O=T(R) \\]

An optimized transformation \\(T'\\) must satisfy:

\\[ T(R)\equiv T'(R) \\]

The equivalence relation must include all relevant business semantics:

- Output schema and decimal precision.
- Record identities and multiplicities.
- Accepted and rejected record classifications.
- Null and timestamp semantics.
- Reference attribution.
- Financial reconciliation.
- Analytical ordering and window results.

Performance improvement is evaluated only after equivalence has been established.

\\[ Speedup=\frac{Time(T)}{Time(T')} \\]

A speedup greater than one is desirable, but it cannot compensate for incorrect output.

## **1.4 End-to-end transformation architecture**

Immutable source fixturesSchema and typeenforcementData-quality validationQuarantineScalar normalizationNested-data normalizationReference and temporal joinsValidated referencedimensionsFX valuationDistributed aggregationAnalytical windowsFinancial reconciliationPublication controlsGold analytical outputsPublication blockedRejectedAcceptedPassFail

The transformation engine and the publication-control mechanism are deliberately separate.

A pipeline can successfully process its accepted records while still failing its financial publication requirements.

# **2. End-to-end transformation correctness**

## **2.1 The five layers of correctness**

05

**Analytical correctness**

Aggregations, running balances, ranking and rolling frames

04

**Financial correctness**

Decimal arithmetic, currency separation and FX valuation

03

**Relational correctness**

Reference uniqueness, temporal attribution and join cardinality

02

**Semantic correctness**

Business domains, timestamps, nulls and transaction identity

01

**Structural correctness**

Schemas, data types, JSON structure and field validation

Every higher layer depends on the correctness of the preceding layers.

For example, a correctly implemented SUM cannot compensate for a join that duplicates transactions.

## **2.2 Explicit schema enforcement**

Our original banking transaction contract contains ten fields.

```python
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    LongType
)

transaction_schema = StructType([
    StructField("transaction_id", StringType(), True),
    StructField("account_id", StringType(), True),
    StructField("amount", StringType(), True),
    StructField("currency", StringType(), True),
    StructField("direction", StringType(), True),
    StructField("event_at", StringType(), True),
    StructField("posted_at", StringType(), True),
    StructField("operation", StringType(), True),
    StructField("source_version", LongType(), True),
    StructField("status", StringType(), True)
])
```

The ingestion schema deliberately represents monetary and timestamp fields as strings before validation.

This allows the pipeline to distinguish malformed source representations from successfully parsed values.

```python
from pyspark.sql import functions as F

typed = raw.withColumns({
    "amount_decimal":
        F.expr("try_cast(amount AS DECIMAL(20,4))"),

    "posted_timestamp":
        F.expr("try_cast(posted_at AS TIMESTAMP)"),

    "event_timestamp":
        F.expr("try_cast(event_at AS TIMESTAMP)")
})
```

A successful cast alone does not establish business validity.

For example, casting `1.23456` to `DECIMAL(20,4)` may round the original value. If the contract prohibits excess fractional digits, validate the source representation before accepting the cast.

## **2.3 ANSI semantics**

```python
spark.conf.set("spark.sql.ansi.enabled", "true")
spark.conf.set("spark.sql.session.timeZone", "UTC")
```

| Operation                    | Strict behavior        | Tolerant alternative         |
| ---------------------------- | ---------------------- | ---------------------------- |
| Invalid numeric conversion   | May raise an exception | `try_cast`                   |
| Arithmetic overflow          | May raise an exception | Applicable `try_*` functions |
| Division by zero             | May raise an exception | `try_divide`                 |
| Invalid array access         | May raise an exception | `try_element_at`             |
| Invalid timestamp conversion | May raise an exception | `try_to_timestamp`           |

Exact behavior depends on the expression, data type and runtime.

Use tolerant functions when invalid values must be classified and quarantined. Do not use them to silently discard errors.

## **2.4 Decimal precision propagation**

For decimal operands:

\\[ x=DECIMAL(p_1,s_1) \\]

\\[ y=DECIMAL(p_2,s_2) \\]

Common Spark decimal result derivation rules before maximum-precision adjustment are:

| Operation            | Result precision                            | Result scale        |
| -------------------- | ------------------------------------------- | ------------------- |
| Addition/subtraction | \\(\max(p_1-s_1,p_2-s_2)+\max(s_1,s_2)+1\\) | \\(\max(s_1,s_2)\\) |
| Multiplication       | \\(p_1+p_2+1\\)                             | \\(s_1+s_2\\)       |
| SUM                  | \\(p+10\\)                                  | \\(s\\)             |
| AVG                  | \\(p+4\\)                                   | \\(s+4\\)           |

Spark limits decimal precision to 38. Scale adjustment and overflow behavior must be considered when derived precision exceeds that limit.

For our banking contract:

```plaintext
Transaction amount: DECIMAL(20,4)
Exchange rate:      DECIMAL(20,8)
```

Multiplication initially requires:

\\[ p=20+20+1=41 \\]

\\[ s=4+8=12 \\]

This exceeds Spark's maximum decimal precision.

Therefore, the production FX expression must be designed using validated operand ranges, explicit precision decisions and a final rounding policy. Simply casting the final product to a desired scale does not guarantee that intermediate precision was preserved.

## **2.5 Exact FX arithmetic**

Our established local implementation uses:

\\[ AmountUnits=Amount\times10^4 \\]

\\[ RateUnits=Rate\times10^8 \\]

\\[ ProductUnits=AmountUnits\times RateUnits \\]

The product represents a scale-12 value.

To produce a scale-4 reporting amount:

\\[ ReportingUnits= RoundHalfUp\left( \frac{ProductUnits}{10^8} \right) \\]

Standalone Python:

```python
def round_half_up_ratio(numerator, denominator):

    sign = -1 if numerator < 0 else 1

    quotient, remainder = divmod(
        abs(numerator),
        denominator
    )

    if 2 * remainder >= denominator:
        quotient += 1

    return sign * quotient


def convert_fx(amount_units, rate_units):

    return round_half_up_ratio(
        amount_units * rate_units,
        100_000_000
    )
```

This example avoids binary floating-point arithmetic.

## **2.6 Interactive FX calculation**

Signed transaction amount

Exchange rate

Reporting amount · HALF_UP · scale 4

# **169.3665**

Exact integer product at scale 12: 169366545000000

Row-level rounding and aggregate-level rounding are not interchangeable.

\\[ \sum_i Round(x_i)\ne Round\left(\sum_i x_i\right) \\]

The established M01–M04 financial controls use the previously defined row-level rounding policy.

## **2.7 Data-quality classification**

A production validation pipeline should retain rejection reasons.

```python
validated = typed.withColumn(
    "rejection_reasons",

    F.filter(
        F.array(
            F.when(
                F.col("transaction_id").isNull()
                | (F.trim("transaction_id") == ""),
                F.lit("MISSING_ID")
            ),

            F.when(
                F.col("amount_decimal").isNull()
                | ~F.coalesce(
                    F.col("amount").rlike(
                        r"^[0-9]{1,16}(\.[0-9]{1,4})?$"
                    ),
                    F.lit(False)
                ),
                F.lit("INVALID_AMOUNT")
            ),

            F.when(
                ~F.coalesce(
                    F.col("direction").isin(
                        "CREDIT", "DEBIT"
                    ),
                    F.lit(False)
                ),
                F.lit("INVALID_DIRECTION")
            ),

            F.when(
                F.col("posted_timestamp").isNull(),
                F.lit("INVALID_TIMESTAMP")
            )
        ),

        lambda x: x.isNotNull()
    )
)
```

Separate the populations:

```python
accepted = validated.filter(
    F.size("rejection_reasons") == 0
)

quarantine = validated.filter(
    F.size("rejection_reasons") > 0
)
```

This is an illustrative validation fragment. The complete banking contract also requires identity, reference, timestamp-offset, source-version and operation-specific rules.

## **2.8 Record-accounting invariants**

For a snapshot:

\\[ N\_{input}=N\_{accepted}+N\_{rejected} \\]

For our CDC delivery pipeline:

\\[ N\_{deliveries} = N\_{applied} + N\_{duplicate} + N\_{stale} + N\_{quarantine} \\]

A duplicate delivery is not necessarily an invalid transaction.

A stale version is not necessarily a malformed record.

A tombstone represents a deletion, not an ordinary accepted analytical transaction.

These populations must remain distinguishable.

# **3. Scalar and nested transformation engineering**

## **3.1 Unicode normalization**

Visually equivalent strings can have different underlying Unicode representations.

For example:

```python
import unicodedata

a = "\u00e9"
b = "e\u0301"

assert a != b

assert (
    unicodedata.normalize("NFC", a)
    ==
    unicodedata.normalize("NFC", b)
)
```

| Representation | Code points   | UTF-8 bytes |
| -------------- | ------------- | ----------- |
| Precomposed é  | U+00E9        | C3 A9       |
| Decomposed é   | U+0065 U+0301 | 65 CC 81    |

Normalization can affect grouping, hashing, joins and deduplication.

However, normalization must be governed by the business contract. Do not automatically normalize immutable transaction identifiers, passwords, cryptographic material or signed source payloads.

## **3.2 Timestamp normalization**

A timestamp pipeline must distinguish:

| Concept         | Meaning                                              |
| --------------- | ---------------------------------------------------- |
| Event time      | When the business event occurred                     |
| Posted time     | When the transaction was posted                      |
| Arrival time    | When the source record arrived                       |
| Processing time | When the transformation executed                     |
| Business date   | Date under the business timezone and calendar policy |
| Effective time  | When a reference version becomes valid               |

For our Singapore banking business date:

```python
typed = typed.withColumn(
    "business_date",
    F.to_date(
        F.from_utc_timestamp(
            "posted_timestamp",
            "Asia/Singapore"
        )
    )
)
```

This assumes `posted_timestamp` represents the correctly parsed instant and the Spark session timezone is UTC.

For example:

```plaintext
UTC:        2026-12-25 16:30:00
Singapore:  2026-12-26 00:30:00
```

The business date is December 26, not December 25.

## **3.3 Nested representation**

The established Lesson 22 representation groups transactions into account-level envelopes.

```plaintext
Account
├── account_id
└── transactions: ARRAY
    ├── transaction: STRUCT
    │   ├── id
    │   ├── payment: STRUCT
    │   │   ├── day
    │   │   ├── currency
    │   │   └── units
    │   └── metadata: MAP
    └── ...
```

This representation is derived from the original transaction datasets. It does not replace the immutable source records.

## **3.4 Explode cardinality**

For \\(N\\) parent records containing arrays of lengths \\(L_i\\):

\\[ N\_{explode}=\sum\_{i=1}^{N}L_i \\]

For `explode_outer`, null or empty arrays can produce a placeholder row:

\\[ N\_{explodeOuter} = \sum\_{i=1}^{N}\max(1,L_i) \\]

where null arrays are treated as having zero elements for this model.

Exploding two independent arrays sequentially can produce:

\\[ N\_{output} = \sum\_{i=1}^{N}L_iM_i \\]

This is a common source of unintended financial multiplication.

## **3.5 Higher-order functions versus row expansion**

Suppose the objective is to calculate the total payment units inside each account envelope.

A row-expansion implementation:

```python
expanded = nested.select(
    "account_id",
    F.explode("transactions").alias("tx")
)

totals = expanded.groupBy("account_id").agg(
    F.sum("tx.payment.units").alias("net_units")
)
```

An array-local implementation:

```python
totals = nested.select(
    "account_id",

    F.aggregate(
        "transactions",

        F.lit(0).cast("decimal(38,0)"),

        lambda acc, tx: (
            acc + tx.payment.units
        ).cast("decimal(38,0)")

    ).alias("net_units")
)
```

The second implementation can avoid creating a separate relational row for every array element.

It is equivalent only when the intended result is at the parent-envelope grain, with compatible null and empty-array semantics.

## **3.6 Nested field pruning**

Consider a wide nested schema:

```plaintext
transaction
├── identity
├── payment
│   ├── amount
│   ├── currency
│   └── exchange_rate
├── customer
├── device
└── audit
```

If the query only requires:

```python
df.select(
    "transaction.payment.amount",
    "transaction.payment.currency"
)
```

Catalyst and a compatible columnar data source may prune unused nested fields.

Conceptual nested Parquet pruning. Actual read savings depend on the data source, schema and runtime.

For JSON text, the engine may still need to read the entire serialized record even if only a few fields are returned.

Column pruning and physical I/O pruning are related but distinct optimizations.

# **4. Catalyst transformation optimization and execution-plan forensics**

## **4.1 Query compilation pipeline**

SQL or DataFrame APIUnresolved logical planAnalyzerResolved logical planLogical optimizerOptimized logical planPhysical planningDistribution and orderingenforcementCode generation orsupported native executionQuery stagesRuntime statisticsAdaptive Query ExecutionFinal physical execution

The DataFrame API describes what computation should occur.

It does not generally prescribe the exact physical algorithm.

## **4.2 Logical versus physical plans**

Consider:

```python
result = (
    transactions
    .filter(F.col("currency") == "SGD")
    .select(
        "account_id",
        "business_date",
        "signed_amount"
    )
    .groupBy("account_id")
    .agg(
        F.sum("signed_amount").alias("net_amount")
    )
)
```

Conceptual logical plan:

```plaintext
Aggregate [account_id], [sum(signed_amount)]
  Project [account_id, business_date, signed_amount]
    Filter [currency = SGD]
      Relation transactions
```

An optimized plan may remove the unused `business_date` projection.

Conceptual physical plan:

```plaintext
HashAggregate [account_id], [sum(signed_amount)]
  Exchange hashpartitioning(account_id)
    HashAggregate [account_id], [partial_sum(signed_amount)]
      Project [account_id, signed_amount]
        Filter [currency = SGD]
          FileScan
```

These are representative plans, not captured native Spark execution plans.

## **4.3 Predicate pushdown**

Relationally:

\\[ \sigma_p(R) \\]

selects records satisfying predicate \\(p\\).

For a predicate referencing only the left relation of an inner join:

\\[ \sigma_p(R\bowtie S) = \sigma_p(R)\bowtie S \\]

This allows the engine to filter before the join.

Suppose:

```plaintext
Input transactions: 20,000
SGD transactions:    7,221
```

Selectivity:

\\[ s=\frac{7221}{20000}=0.36105 \\]

The predicate eliminates:

\\[ 1-s=63.895\\% \\]

of transaction records from subsequent eligible operations.

This does not necessarily mean that the source scan reads 63.895% fewer bytes.

## **4.4 Outer-join predicate restrictions**

These queries are not generally equivalent:

```sql
SELECT *
FROM transactions t
LEFT JOIN accounts a
    ON t.account_id = a.account_id
WHERE a.status = 'ACTIVE';
```

```sql
SELECT *
FROM transactions t
LEFT JOIN accounts a
    ON t.account_id = a.account_id
   AND a.status = 'ACTIVE';
```

The first removes unmatched rows through its `WHERE` predicate.

The second preserves unmatched transactions.

Predicate pushdown must preserve three-valued logic and outer-join semantics.

## **4.5 Column pruning**

Suppose an original record contains ten fields, but the final analytical calculation requires four.

For 20,000 records:

\\[ Fields\_{original}=20000\times10=200000 \\]

After filtering to 7,221 SGD records and projecting four fields:

\\[ Fields\_{required}=7221\times4=28884 \\]

Combined logical field reduction:

\\[ 1-\frac{28884}{200000} =85.558\\% \\]

These values come from the original Lesson 19 workload characteristics.

They are logical field counts, not measured physical bytes.

## **4.6 Expression simplification**

Catalyst can simplify eligible expressions.

| Original expression           | Potential simplification    |
| ----------------------------- | --------------------------- |
| `x + 0`                       | `x`, where semantics permit |
| `10 * 20`                     | `200`                       |
| `TRUE AND predicate`          | `predicate`                 |
| Nested redundant projections  | Collapsed projection        |
| `COALESCE(non_nullable_x, y)` | `non_nullable_x`            |
| Unused calculated field       | Removed expression          |

Not every algebraically obvious rewrite is valid for all Spark data types.

Overflow, nulls, NaN, decimal precision and nondeterminism can restrict optimization.

## **4.7 Common subexpression elimination**

Consider:

```python
df.select(
    (F.col("amount") * F.col("rate")).alias("gross"),

    (
        F.col("amount") * F.col("rate") * F.lit(0.01)
    ).alias("fee")
)
```

The repeated expression:

\\[ amount\times rate \\]

may be evaluated once and reused within an eligible execution context.

Conceptually:

```plaintext
tmp = amount * rate

gross = tmp
fee   = tmp * 0.01
```

This does not imply that every repeated expression across different operators, stages or actions is automatically evaluated only once.

## **4.8 Projection explosion**

Repeated `withColumn` calls can generate large logical plans.

```python
for name in calculated_columns:
    df = df.withColumn(
        name,
        build_expression(name)
    )
```

Prefer a single projection or `withColumns` when expressions are independent.

```python
df = df.withColumns({
    name: build_expression(name)
    for name in calculated_columns
})
```

The performance benefit can include reduced planning overhead rather than reduced executor work.

Catalyst may collapse the original projections into an equivalent optimized plan.

## **4.9 Plan inspection modes**

```python
result.explain("simple")
result.explain("extended")
result.explain("formatted")
result.explain("cost")
result.explain("codegen")
```

| Mode        | Investigation purpose                      |
| ----------- | ------------------------------------------ |
| `simple`    | Physical operator overview                 |
| `extended`  | Logical and physical plan evolution        |
| `formatted` | Operator-specific details                  |
| `cost`      | Available logical statistics               |
| `codegen`   | Generated JVM code for applicable subtrees |

For adaptive queries, inspect the executed final plan after materializing the relevant output.

An initial plan is not necessarily the final plan.

## **4.10 Execution-plan forensic methodology**

For each expensive operator, determine its input and output cardinality, required distribution, ordering requirements, memory usage, shuffle activity and contribution to the critical path.

Useful ratios include:

\\[ FilterSelectivity=\frac{N\_{out}}{N\_{in}} \\]

\\[ JoinFanout=\frac{N\_{join}}{N\_{fact}} \\]

\\[ AggregateReduction=1-\frac{N\_{aggregate}}{N\_{input}} \\]

\\[ CardinalityError= \max\left( \frac{N\_{actual}}{N\_{estimated}}, \frac{N\_{estimated}}{N\_{actual}} \right) \\]

The cardinality-error formula requires positive estimated and actual counts. Handle zero-cardinality cases separately.

# **5. WholeStageCodegen, Photon, Python UDFs and Arrow**

## **5.1 Traditional iterator execution**

A conventional row-oriented execution engine may use a pull-based iterator interface.

```plaintext
Aggregate.next()
    └── Project.next()
         └── Filter.next()
              └── Scan.next()
```

For each record, multiple operators may perform function calls, branch checks, field extraction and intermediate object handling.

This resembles the Volcano execution model from traditional database systems.

## **5.2 WholeStageCodegen**

Spark can fuse compatible physical operators into generated JVM code.

```plaintext
Scan → Filter → Project → Partial Aggregate
```

Instead of repeatedly crossing separate iterator interfaces, the engine can generate an integrated execution loop.

Conceptual generated code:

```java
while (input.hasNext()) {

    InternalRow row = input.next();

    if (row.isNullAt(currencyIndex)) {
        continue;
    }

    if (!isSGD(row)) {
        continue;
    }

    long amount = readAmount(row);

    updateAggregate(
        readAccount(row),
        amount
    );
}
```

This is illustrative Java-like code, not an actual generated Spark code fragment.

## **5.3 Operator fusion architecture**

Potential benefits include reduced virtual-call overhead, reduced intermediate row construction, better register usage and improved CPU efficiency.

Exchanges, unsupported operators and other execution boundaries can interrupt code-generation pipelines.

## **5.4 Photon**

Photon is Databricks' native vectorized execution engine for supported operations.

| Characteristic           | Conventional Spark SQL               | Photon                                   |
| ------------------------ | ------------------------------------ | ---------------------------------------- |
| Execution implementation | Primarily JVM                        | Native execution for supported operators |
| Processing model         | Row and columnar paths               | Vectorized native processing             |
| Code generation          | JVM WholeStageCodegen where eligible | Native execution architecture            |
| Memory representation    | JVM and Spark-managed structures     | Native execution structures              |
| Operator coverage        | Broad Spark SQL support              | Runtime-dependent supported operations   |

Photon can accelerate joins, aggregations, scans and other supported transformations.

Do not assume that every expression in a Databricks query is executed by Photon. Inspect the query profile and runtime-specific support.

## **5.5 Python UDF execution boundary**

```python
@F.udf("string")
def normalize_currency(value):

    if value is None:
        return None

    return value.strip().upper()
```

```python
df.withColumn(
    "currency",
    normalize_currency("currency")
)
```

A conventional Python UDF introduces a JVM-to-Python execution boundary.

Python workerSerialization layerSpark JVM executorPython workerSerialization layerSpark JVM executorInput recordsSerialized batchEvaluate Python UDFSerialized resultsReconstruct result valuesContinue physical execution

The UDF's internal logic is generally opaque to Catalyst.

The equivalent built-in expression:

```python
F.upper(F.trim("currency"))
```

is visible to Spark's expression and optimization machinery.

## **5.6 Arrow and vectorized Python execution**

Apache Arrow provides a columnar memory representation suitable for efficient interchange.

A simplified nullable fixed-width column contains:

```plaintext
Validity bitmap
Value buffer
Type and length metadata
```

A variable-width string column additionally uses an offsets buffer.

Arrow can reduce serialization and conversion overhead, but it does not guarantee zero-copy transfer across every Spark and Python execution boundary.

## **5.7 Built-in functions versus UDFs**

| Implementation             | Catalyst visibility         | Python boundary             | Typical use                                |
| -------------------------- | --------------------------- | --------------------------- | ------------------------------------------ |
| SQL built-in               | High                        | No                          | Preferred for supported logic              |
| PySpark Column expression  | High                        | No per-row Python execution | Preferred DataFrame transformations        |
| Higher-order function      | Expression-dependent        | No ordinary Python row UDF  | Arrays and maps                            |
| JVM UDF                    | Limited internal visibility | No                          | Specialized JVM logic                      |
| Scalar Python UDF          | Limited                     | Yes                         | Unsupported specialized logic              |
| Arrow-optimized Python UDF | Limited                     | Yes                         | More efficient interchange where supported |
| Pandas UDF                 | Limited                     | Yes, batch-oriented         | Vectorizable Python computations           |
| `mapInPandas`              | Limited                     | Yes                         | Complex batch-level transformations        |

A PySpark lambda used to construct a higher-order Column expression is not the same as executing an arbitrary Python lambda separately for every record.

## **5.8 Python execution cost model**

For \\(N\\) records and batch size \\(B\\):

\\[ K=\left\lceil\frac NB\right\rceil \\]

A simplified Python execution model:

\\[ T\_{python} = T\_{startup} + K T\_{batch} + N T\_{row} \\]

where batch cost includes interchange and conversion overhead.

### **Python execution cost model**

Input rows: 1,000,000Batch size: 10,000Per-row processing: 2 μsPer-batch overhead: 2 ms

Number of batches

# **100**

Modeled processing time

# **2.200 s**

Illustrative serial cost model excluding startup, parallelism, memory pressure and other Spark operators. Not a measured UDF benchmark.

# **6. Relational integration and join performance engineering**

## **6.1 Join cardinality as a correctness constraint**

For an equi-join on key \\(k\\), define:

\\[ f_R(k)=\text{frequency of key }k\text{ in }R \\]

\\[ f_S(k)=\text{frequency of key }k\text{ in }S \\]

For matching non-null keys under ordinary equality:

\\[ |R\bowtie S| = \sum_k f_R(k)f_S(k) \\]

In a transaction-to-account many-to-one join, the account reference must contain exactly one matching record for every accepted transaction.

\\[ f_S(k)=1 \\]

Therefore:

\\[ |R\bowtie S|=|R| \\]

If a reference key appears twice, every matching transaction is duplicated.

## **6.2 Financial amplification**

Suppose one account has 4,005 transactions and the account reference contains an accidental duplicate.

The original normal workload contains 20,000 transactions.

The resulting join cardinality becomes:

\\[ 20000+4005=24005 \\]

The row amplification is:

\\[ \frac{24005}{20000}=1.20025 \\]

This represents a 20.025% increase in rows.

The monetary amplification depends on the amounts associated with that duplicated account.

A row-count check is necessary, but exact financial reconciliation is also required.

## **6.3 Join algorithm comparison**

| Algorithm                  | Expected computational model | Distribution requirements            | Principal risk         |
| -------------------------- | ---------------------------- | ------------------------------------ | ---------------------- |
| Nested loop                | \\(O(NM)\\)                  | Algorithm-dependent                  | Quadratic comparisons  |
| Broadcast hash join        | \\(O(N+M+K)\\)               | Broadcast build side                 | Build-side memory      |
| Shuffled hash join         | \\(O(N+M+K)\\) expected      | Hash redistribution                  | Partition-local memory |
| Sort-merge join            | \\(O(N\log N+M\log M+K)\\)   | Compatible distribution and ordering | Shuffle and sorting    |
| Broadcast nested-loop join | Potentially \\(O(NM)\\)      | Broadcast one side                   | High comparison count  |

\\(K\\) is the number of output matches.

Hash-based complexity assumes reasonably distributed hashes and excludes exceptional collision behavior.

## **6.4 Actual join algorithm work comparison**

The M04 laboratory executed both the original Lesson 23 nested-loop implementation and hash-join implementation using the original 2,000-account reference.

Nested-loop comparisons

Hash build/probe records

015M30M45MGoldenNormalCDC state

| Dataset         | Nested-loop comparisons | Hash build/probe records |
| --------------- | ----------------------- | ------------------------ |
| Golden baseline | 200,000                 | 2,100                    |
| Normal workload | 40,000,000              | 22,000                   |
| CDC live state  | 202,000                 | 2,101                    |

Both implementations produced identical join matches for all three datasets.

For the normal workload:

\\[ \frac{40000000}{22000} \approx1818.18 \\]

This is a ratio of different algorithmic work counters, not an elapsed-time speedup.

The hash counter includes build-side and probe-side records but does not count every internal hash operation, collision or output-construction operation.

## **6.5 Broadcast hash join**

Small account referenceBuild hashed relationBroadcast exchangeExecutor 1 hash tableExecutor 2 hash tableExecutor 3 hash tableTransaction partition 1ProbeTransaction partition 2ProbeTransaction partition 3ProbeJoined records

PySpark:

```python
from pyspark.sql.functions import broadcast

enriched = transactions.join(
    broadcast(accounts),
    on="account_id",
    how="inner"
)
```

A broadcast hint is a planning directive, not a guarantee that every join type and condition can use a broadcast hash join.

## **6.6 Broadcast memory model**

Let:

- \\(M\\) be build-side rows.
- \\(W\\) be average serialized row width.
- \\(\alpha\\) be a modeled hash-table expansion factor.
- \\(E\\) be the number of executors receiving the relation.

Then:

\\[ B\_{serialized}=MW \\]

\\[ M\_{executor}\approx\alpha MW \\]

\\[ M\_{cluster}\approx E\alpha MW \\]

For an illustrative reference with 2,000 rows, 160 bytes per row and expansion factor 2.5:

\\[ M\_{executor} \approx2000\times160\times2.5 =800000\ bytes \\]

Approximately 0.763 MiB per executor under this simplified model.

Actual broadcast size, memory allocation and replication behavior must be measured.

## **6.7 Sort-merge join**

```plaintext
Left input                      Right input
    │                               │
Hash redistribution             Hash redistribution
    │                               │
Sort by join key                Sort by join key
    │                               │
    └──────── Merge matching keys ─┘
                    │
               Joined output
```

Sort-merge joins are attractive for large relations when neither side is suitable for broadcasting and compatible sorted processing is feasible.

The join still requires correct reference multiplicity. A faster physical algorithm does not eliminate duplicate-reference problems.

## **6.8 Temporal reference integration**

For a transaction posted at time \\(t\\), the effective customer version is:

\\[ v^\*(t)= \arg\max\_{v} \\{v.effectiveAt:v.effectiveAt\le t\\} \\]

An interval representation is often preferable:

\\[ effectiveFrom\le t\<effectiveTo \\]

The intervals must not overlap for the same reference identity.

Spark SQL:

```sql
WITH customer_intervals AS (
    SELECT
        customer_id,
        segment,
        effective_at AS effective_from,

        LEAD(effective_at) OVER (
            PARTITION BY customer_id
            ORDER BY effective_at
        ) AS effective_to

    FROM customer_history
)
SELECT
    t.*,
    c.segment
FROM transactions t
JOIN accounts a
    ON t.account_id = a.account_id
JOIN customer_intervals c
    ON a.customer_id = c.customer_id
   AND t.posted_timestamp >= c.effective_from
   AND (
       t.posted_timestamp < c.effective_to
       OR c.effective_to IS NULL
   );
```

Reference timestamps must first be parsed into compatible temporal types.

## **6.9 Temporal join correctness versus latest-version joins**

Suppose a customer changes from RETAIL to PREMIER on December 26.

| Transaction time                     | Correct segment |
| ------------------------------------ | --------------- |
| December 25                          | RETAIL          |
| December 26, after effective instant | PREMIER         |

Joining every historical transaction to the customer's latest version would incorrectly rewrite historical attribution.

This is a semantic error even if total transaction counts and monetary totals remain unchanged.

## **6.10 Actual temporal integration results**

The M04 laboratory reused the original effective-dated customer records and parsed their effective timestamps.

| Dataset         | RETAIL | PREMIER | Total  |
| --------------- | ------ | ------- | ------ |
| Golden baseline | 95     | 5       | 100    |
| Normal workload | 20,000 | 0       | 20,000 |
| CDC live state  | 96     | 5       | 101    |

All transaction-to-account joins preserved the original accepted record count.

All selected accounts referenced existing branches and products.

# **7. Aggregation, analytical windows and incremental recomputation**

## **7.1 Distributed aggregation contract**

The established banking aggregation state is:

\\[ State_k=(Count_k,NetUnits_k) \\]

Merge:

\\[ (n_1,s_1)\oplus(n_2,s_2) = (n_1+n_2,s_1+s_2) \\]

This state is associative and commutative under exact integer arithmetic.

Consequently, changing the merge order must not change the result.

## **7.2 Actual partial aggregation results**

05.5K11K16.5K22KInputPartialFinal

The original normal workload was divided into eight simulated partitions.

| Dataset         | Input rows | Partial states | Final groups |
| --------------- | ---------- | -------------- | ------------ |
| Golden baseline | 100        | 32             | 4            |
| Normal workload | 20,000     | 600            | 75           |
| CDC live state  | 101        | 33             | 5            |

For the normal workload:

\\[ Reduction=1-\frac{600}{20000}=97\\% \\]

Both normal and reversed partial-state merge orders produced the exact original manifest totals.

## **7.3 Aggregate buffer sizing**

For \\(G\\) distinct local groups:

\\[ M\_{aggregate} \approx G(W\_{key}+W\_{buffer}+W\_{overhead}) \\]

The critical variable is not simply the number of input rows.

A billion records belonging to ten groups can require less aggregate-state memory than ten million records belonging to ten million distinct groups.

Variable-sized aggregate states, such as `collect_list`, behave differently because state can grow with group cardinality.

## **7.4 Grouping sets and financial grain**

For \\(d\\) dimensions:

\\[ ROLLUP=d+1 \\]

\\[ CUBE=2^d \\]

A cube over six dimensions creates 64 grouping sets.

For the original 20,000-row workload, conceptual expansion before aggregation could reach:

\\[ 20000\times64=1280000 \\]

Use only the grouping sets required by the business report.

For subtotals combining different currencies, aggregate validated reporting-currency amounts rather than unrelated original-currency amounts.

## **7.5 Deterministic analytical ordering**

Our running movement contract is:

```plaintext
PARTITION BY account_id, currency

ORDER BY posted_timestamp, transaction_id

ROWS BETWEEN UNBOUNDED PRECEDING
         AND CURRENT ROW
```

The transaction ID is the deterministic tie-breaker for equal timestamps.

The final movement must satisfy:

\\[ LastRunningMovement_k = \sum\_{r\in R_k}SignedAmount(r) \\]

## **7.6 Incremental prefix-sum computation**

For ordered values:

\\[ x_1,x_2,\ldots,x_n \\]

The naive algorithm computes:

\\[ P_i=\sum\_{j=1}^{i}x_j \\]

independently for every row.

Total input visits:

\\[ V\_{naive}=\frac{n(n+1)}2 \\]

The incremental algorithm maintains:

\\[ P_i=P\_{i-1}+x_i \\]

Total visits:

\\[ V\_{incremental}=n \\]

## **7.7 Actual analytical execution-work comparison**

| Dataset         | Modeled naive prefix visits | Executed incremental visits |
| --------------- | --------------------------- | --------------------------- |
| Golden baseline | 550                         | 100                         |
| Normal workload | 8,102,537                   | 20,000                      |
| CDC live state  | 562                         | 101                         |

Normal workload prefix calculation

# **405.13×**

Naive-to-incremental input-visit ratio

Naive

**8,102,537**

Incremental

**20,000**

Sorting and output construction are excluded. The naive quadratic algorithm was not executed separately.

## **7.8 Rolling-frame computation**

For a trailing three-record window:

\\[ S_i=x_i+x\_{i-1}+x\_{i-2} \\]

An incremental implementation maintains a bounded queue.

```python
from collections import deque

def rolling_sum(values, width):

    if width <= 0:
        raise ValueError("Invalid window width")

    queue = deque()
    total = 0

    for value in values:

        queue.append(value)
        total += value

        if len(queue) > width:
            total -= queue.popleft()

        yield total
```

Complexity after input ordering:

\\[ Time=O(N) \\]

\\[ StateMemory=O(width) \\]

This is an algorithmic optimization for additive rolling frames. It does not establish that Spark's generic window execution uses the same inverse-update algorithm.

## **7.9 Historical correction propagation**

Consider the following original account movements.

### **Historical correction propagation**

Corrected amount of transaction T002: -10

OriginalCorrected

Final original movement

# **140**

Final corrected movement

# **160**

All cumulative results from T002 onward change by 20 units.

A historical update cannot be handled correctly by updating only the corresponding running-balance output record.

## **7.10 Incremental recomputation boundaries**

| Transformation              | Required correction scope                            |
| --------------------------- | ---------------------------------------------------- |
| Daily SUM                   | Affected date-currency groups                        |
| Account net movement        | Affected account-currency groups                     |
| Running movement            | From earliest affected ordering position onward      |
| Trailing three-row window   | Affected row and relevant subsequent frame positions |
| Time-based rolling window   | Relevant time interval                               |
| Ranking                     | Potentially the entire ranking partition             |
| Sessionization              | Adjacent sessions and affected event sequence        |
| Effective-dated attribution | Transactions in the corrected reference interval     |

An update that changes the account, currency or timestamp can affect both the old and new analytical groups.

# **8. Distributed execution, memory, shuffle, skew and spill**

## **8.1 Transformation cost model**

A simplified total-work model:

\\[ W= W\_{scan} +W\_{parse} +W\_{validate} +W\_{join} +W\_{shuffle} +W\_{aggregate} +W\_{sort} +W\_{window} +W\_{write} \\]

Total work is not equivalent to wall-clock latency.

For a parallel stage with \\(P\\) tasks:

\\[ T\_{stage}\gtrsim \max\_{i=1}^{P}T_i \\]

The slowest task can determine the stage completion time.

For an execution DAG, the critical path across dependent stages is a better latency model than simply adding all task durations.

## **8.2 Shuffle architecture**

Input partitionsMap-side transformationsPartitioning and serializationShuffle filesRemote and local shufflefetchReduce-side processingAggregation or join orwindow

Shuffle can introduce CPU costs, serialization, disk writes, network transfer, fetch waiting, deserialization and memory pressure.

## **8.3 Shuffle volume model**

Let:

\\[ N=\text{number of records} \\]

\\[ s=\text{filter selectivity} \\]

\\[ W=\text{projected record width} \\]

\\[ c=\text{compression ratio} \\]

A simplified shuffle-byte estimate is:

\\[ B\_{shuffle}\approx\frac{NsW}{c} \\]

For:

```plaintext
Input records:        20,000
Filter selectivity:   0.36105
Projected row width:  64 bytes
Compression ratio:    2
```

\\[ B\_{shuffle} \approx \frac{20000\times0.36105\times64}{2} =231072\ bytes \\]

This is a model, not measured Spark shuffle output.

## **8.4 Partition sizing calculator**

### **Shuffle partition sizing model**

Estimated shuffle volume: 100 GiBTarget partition size: 128 MiBConcurrent task slots: 64

Estimated partitions

# **800**

Idealized task waves

# **13**

Uniform-size partition model. Actual AQE coalescing, skew, task scheduling and runtime memory requirements can change the result.

## **8.5 Data skew**

Partition skew ratio:

\\[ SkewRatio= \frac{\max_i N_i} {\frac1P\sum_iN_i} \\]

Our original Lesson 24 window experiment assigned the normal workload to eight simulated CRC32 partitions.

02K4K6K8K01234567

\\[ Mean=2500 \\]

\\[ Maximum=5979 \\]

\\[ SkewRatio=2.3916 \\]

The largest logical account-currency window contains 4,005 records.

This prior experimental evidence is preserved in the M04 package. It is not a new native Spark skew measurement.

## **8.6 Skew mitigation strategies**

| Technique                   | Suitable use                                   | Limitation                                        |
| --------------------------- | ---------------------------------------------- | ------------------------------------------------- |
| Broadcast small reference   | Avoid fact-side join shuffle                   | Build-side memory                                 |
| Salting                     | Eligible skewed joins or mergeable aggregation | Requires correct replication or merge             |
| AQE skew optimization       | Eligible skewed shuffle joins                  | Runtime and operator dependent                    |
| Partial aggregation         | Reduce repeated grouping keys                  | Limited benefit at high cardinality               |
| Separate hot-key processing | Exceptional dominant keys                      | Additional pipeline complexity                    |
| Ordered prefix chunks       | Large associative running totals               | Requires contiguous ordering and offsets          |
| Repartitioning              | Improve physical distribution                  | Cannot split a required logical group arbitrarily |

Salting an ordered analytical window without redesigning its semantics is incorrect.

## **8.7 Adaptive Query Execution**

AQE can use runtime shuffle statistics to modify eligible physical plans.

Remaining executionAQE optimizerShuffle query stageInitial physical plannerRemaining executionAQE optimizerShuffle query stageInitial physical plannerExecute materializable stageRuntime partition statisticsEvaluate alternative strategiesRevised physical planAdditional runtime statisticsFinal execution decisions

Potential AQE optimizations include coalescing small shuffle partitions, changing eligible join strategies, optimizing skewed joins and using local shuffle readers where applicable.

AQE is not a universal solution to memory pressure or semantic window skew.

## **8.8 Exchange and sort reuse**

Two branches of a query may require equivalent shuffle exchanges.

Spark can sometimes reuse an existing exchange rather than independently materializing both.

Relevant concepts include:

```plaintext
ReuseExchangeAndSubquery
ReusedExchangeExec
EnsureRequirements
RemoveRedundantSorts
```

Sort reuse depends on whether existing ordering satisfies the next operator's requirements.

For example:

```plaintext
Existing ordering:
account_id, currency, posted_at, transaction_id
```

This can satisfy an appropriate prefix ordering requirement, but not an arbitrary ordering by customer ID or transaction amount.

## **8.9 Memory pressure**

A simplified executor memory-demand model:

\\[ M\_{demand} \approx M\_{broadcast} + \sum\_{i=1}^{C} ( M\_{hash,i} + M\_{sort,i} + M\_{window,i} + M\_{shuffle,i} ) + M\_{cache} + M\_{runtime} \\]

where \\(C\\) represents concurrently executing tasks.

The terms are not necessarily independent; actual allocation depends on operator lifetimes and memory-management behavior.

Increasing executor cores can increase concurrent task memory pressure even when total executor memory remains unchanged.

## **8.10 Spill execution**

In-memory aggregate or sortstateSufficient executionmemory?Continue processingCreate spill runWrite local storageContinue with availablememoryMerge spilled runsFinal resultYesNo

Important distinctions:

| Metric                | Meaning                                        |
| --------------------- | ---------------------------------------------- |
| Memory bytes spilled  | In-memory representation accounted as spilled  |
| Disk bytes spilled    | Serialized bytes written to spill storage      |
| Shuffle write bytes   | Data produced for downstream shuffle consumers |
| Shuffle read bytes    | Data fetched from shuffle outputs              |
| Peak execution memory | Accounted execution-memory peak                |

These metrics are not interchangeable.

Memory bytes spilled can exceed disk bytes spilled because serialization and compression change the representation.

The M03 archive retains our earlier controlled external-spill implementation. M04 integrates transformation correctness but does not introduce a new physical spill experiment.

# **9. Performance benchmarking, task distributions and source-code investigation**

## **9.1 Benchmarking methodology**

A reliable benchmark must compare semantically equivalent workloads under controlled conditions.

Freeze input andenvironmentDefine baselineDefine optimized variantVerify output equivalenceWarm-up executionRepeated measurementsCollect operator and taskmetricsAnalyze distributionsCheck financial controlsagainDocument findings andlimitations

A production benchmark should record the runtime version, compute configuration, input hashes, partition settings, cache state, query plans and relevant execution metrics.

## **9.2 Benchmark dimensions**

| Dimension            | Baseline and optimized variants                  |
| -------------------- | ------------------------------------------------ |
| Expression execution | Built-in versus Python UDF                       |
| Filtering            | Early versus late eligible filtering             |
| Projection           | Wide versus narrow records                       |
| Nested processing    | Explode versus higher-order functions            |
| Join strategy        | Broadcast versus shuffled join                   |
| Aggregation          | Raw redistribution versus partial states         |
| Window processing    | Repeated prefix evaluation versus incremental    |
| Partition sizing     | Small, medium and large shuffle partitions       |
| Skew handling        | Original versus controlled mitigation            |
| Caching              | Cold versus warm repeated workloads              |
| Execution engine     | Conventional Spark versus Photon where available |

## **9.3 Task-duration distributions**

For task durations:

\\[ t_1,t_2,\ldots,t_N \\]

Mean:

\\[ \bar t=\frac1N\sum\_{i=1}^{N}t_i \\]

Population standard deviation:

\\[ \sigma= \sqrt{ \frac1N\sum\_{i=1}^{N}(t_i-\bar t)^2 } \\]

Coefficient of variation:

\\[ CV=\frac{\sigma}{\bar t} \\]

Tail amplification:

\\[ TailAmplification=\frac{p99}{p50} \\]

Consider this illustrative stage containing 20 tasks.

0 s3 s6 s9 s1234567891011121314151617181920

Using nearest-rank percentiles:

| Metric  | Value       |
| ------- | ----------- |
| p50     | 1.2 seconds |
| p95     | 2.1 seconds |
| p99     | 8.5 seconds |
| Maximum | 8.5 seconds |
| p99/p50 | 7.08×       |

The slowest task is substantially slower than the typical task.

Possible explanations include skew, spill, remote shuffle fetch, garbage collection, resource contention or heterogeneous input files.

The duration distribution alone does not establish which explanation is correct.

## **9.4 Reusable benchmark implementation**

```python
import math
import time
import statistics


def nearest_rank(values, percentile):

    if not values:
        raise ValueError("Empty measurements")

    if not 0 < percentile <= 1:
        raise ValueError("Invalid percentile")

    ordered = sorted(values)

    index = math.ceil(
        percentile * len(ordered)
    ) - 1

    return ordered[index]


def benchmark(fn, warmups=2, repeats=10):

    for _ in range(warmups):
        fn()

    samples = []

    for _ in range(repeats):

        start = time.perf_counter_ns()

        fn()

        elapsed = (
            time.perf_counter_ns() - start
        ) / 1_000_000

        samples.append(elapsed)

    return {
        "samples_ms": samples,
        "mean_ms": statistics.mean(samples),
        "median_ms": statistics.median(samples),
        "p95_ms": nearest_rank(samples, 0.95),
        "p99_ms": nearest_rank(samples, 0.99),
        "max_ms": max(samples)
    }
```

This is a reusable educational benchmark harness. It was not used to produce a repeated native Spark benchmark in the current lesson.

With only ten samples, p95 and p99 provide little additional information beyond the maximum. Reliable tail estimation requires substantially more observations.

## **9.5 Avoid benchmarking pruned expressions**

Consider:

```python
result = transactions.withColumn(
    "expensive_result",
    expensive_expression
)

result.count()
```

Catalyst may remove `expensive_result` because the final action does not require its value.

The benchmark may therefore measure a row count instead of the intended transformation.

For a numeric calculated column:

```python
result.agg(
    F.sum("expensive_result")
).collect()
```

This forces the expression to contribute to the result, although it also introduces aggregation work.

For a complete pipeline benchmark, materializing the same output schema into isolated destinations is often more representative.

## **9.6 Caching considerations**

```python
validated = validated.persist()

validated.count()
```

Caching can be beneficial when an expensive intermediate result is reused by multiple actions.

However:

\\[ T\_{cached} = T\_{materialization} + K T\_{cacheRead} \\]

\\[ T\_{uncached} = K T\_{recomputation} \\]

Caching becomes beneficial when:

\\[ K(T\_{recomputation}-T\_{cacheRead}) > T\_{materialization} \\]

Caching introduces memory consumption and can compete with execution memory.

Always distinguish cold execution, warm execution and cache materialization.

## **9.7 Apache Spark source-code investigation map**

The following components form a source-level investigation path for transformation performance.

| Source component            | Investigation responsibility            |
| --------------------------- | --------------------------------------- |
| `Analyzer`                  | Attribute and expression resolution     |
| `Optimizer`                 | Logical rewrite rules                   |
| `RuleExecutor`              | Rule batches and convergence            |
| `PushDownPredicates`        | Predicate movement                      |
| `ColumnPruning`             | Required attribute elimination          |
| `CollapseProject`           | Projection simplification               |
| `ConstantFolding`           | Compile-time expression evaluation      |
| `EquivalentExpressions`     | Equivalent expression tracking          |
| `CodegenContext`            | Generated-code construction             |
| `WholeStageCodegenExec`     | Compatible operator fusion              |
| `BatchEvalPythonExec`       | Conventional Python UDF execution       |
| `ArrowEvalPythonExec`       | Applicable Arrow-based Python execution |
| `BroadcastExchangeExec`     | Broadcast materialization               |
| `ShuffleExchangeExec`       | Shuffle distribution                    |
| `BroadcastHashJoinExec`     | Broadcast hash join                     |
| `ShuffledHashJoinExec`      | Partition-local hash join               |
| `SortMergeJoinExec`         | Ordered merge join                      |
| `HashAggregateExec`         | Binary hash aggregation                 |
| `WindowExec`                | Analytical window execution             |
| `EnsureRequirements`        | Distribution and ordering enforcement   |
| `AdaptiveSparkPlanExec`     | Adaptive execution coordination         |
| `CoalesceShufflePartitions` | Adaptive partition coalescing           |
| `OptimizeSkewedJoin`        | Eligible skewed join optimization       |
| `TaskMemoryManager`         | Task-level memory accounting            |

Class names, organization and implementation details can vary between releases.

## **9.8 Source investigation procedure**

Use a source tag matching the Spark runtime under investigation.

```bash
git clone https://github.com/apache/spark.git

cd spark

git tag --list 'v*'
```

Select the appropriate release tag, then locate the relevant implementations.

```bash
git grep -n 'object ColumnPruning'

git grep -n 'object PushDownPredicates'

git grep -n 'class WholeStageCodegenExec'

git grep -n 'class BatchEvalPythonExec'

git grep -n 'class ArrowEvalPythonExec'

git grep -n 'class BroadcastHashJoinExec'

git grep -n 'class HashAggregateExec'

git grep -n 'class WindowExec'

git grep -n 'class AdaptiveSparkPlanExec'
```

For each operator, investigate the following contract:

| Investigation question              | Required evidence                      |
| ----------------------------------- | -------------------------------------- |
| What input attributes are required? | Expression and child-plan definitions  |
| What distribution is required?      | `requiredChildDistribution`            |
| What ordering is required?          | `requiredChildOrdering`                |
| How are rows processed?             | Execution and evaluator methods        |
| Is code generation supported?       | Codegen-related interfaces and methods |
| How is memory acquired?             | Memory-manager integration             |
| What metrics are exposed?           | SQL metric declarations and updates    |
| What happens under pressure?        | Fallback, spill and error paths        |

Relevant source trees:

- [Catalyst optimizer](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/optimizer?utm_source=chatgpt.com)
- [Spark SQL physical execution](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution?utm_source=chatgpt.com)
- [Adaptive execution](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution/adaptive?utm_source=chatgpt.com)
- [Python execution operators](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution/python?utm_source=chatgpt.com)

This lesson provides the investigation map and architectural interpretation. A pinned upstream source release was not fetched and inspected directly.

## **9.9 SQL Server transformation engineering comparison**

| Engineering concern          | SQL Server                                               | Spark / Databricks                             |
| ---------------------------- | -------------------------------------------------------- | ---------------------------------------------- |
| Query optimization           | Relational query optimizer                               | Catalyst                                       |
| Predicate pushdown           | Access predicates and pushdown                           | Logical and data-source pushdown               |
| Column pruning               | Required output columns                                  | Catalyst and source pruning                    |
| Physical storage             | Rowstore and columnstore                                 | Parquet, Delta and supported sources           |
| Vectorized processing        | Batch mode                                               | Columnar execution and Photon                  |
| Runtime expression execution | Scalar and batch operators                               | JVM expressions and native operators           |
| Hash join                    | Hash Match                                               | Broadcast or shuffled hash join                |
| Merge join                   | Merge Join                                               | SortMergeJoinExec                              |
| Redistribution               | Repartition Streams                                      | ShuffleExchangeExec                            |
| Aggregation                  | Stream or Hash Aggregate                                 | Hash, object-hash or sort aggregate            |
| Window processing            | Window Aggregate, Sequence Project and related operators | WindowExec                                     |
| Memory pressure              | Memory grants and TempDB spills                          | Execution memory and local spill               |
| Adaptive behavior            | Adaptive joins, feedback and related features            | AQE                                            |
| Diagnostics                  | Actual execution plan, Query Store, DMVs                 | Spark UI, query profiles and execution metrics |

The underlying engineering principles are similar, but distributed data movement introduces costs and failure modes that do not have direct equivalents in a conventional single-instance SQL Server execution plan.

# **10. Actual Milestone M04 implementation and regression evidence**

## **10.1 Complete reproducible engineering package**

The M04 package has been created using the actual previous engineering archives and original banking fixtures.

**Banking M04 — Transformation Engineering**

534 KiB · Original fixtures, M01–M03 foundations, Lessons 13–25, integrated transformation implementation and actual regression evidence.

Download banking-m04-transformation-engineering.zip

Unlike the incremental lesson archives, this package includes the preceding implementation directories required by the M04 local laboratory.

## **10.2 Package structure**

```plaintext
banking-m04-transformation-engineering.zip
│
├── m02/
│   ├── banking-m01/
│   │   ├── fixtures/
│   │   ├── pipeline.py
│   │   └── test_pipeline.py
│   ├── lesson09/
│   ├── setup.sql
│   ├── lesson12_notebook.py
│   ├── integrate.py
│   └── test_integration.py
│
├── lesson13/
├── lesson14/
├── lesson15/
├── lesson16/
├── lesson17/
├── lesson18/
├── lesson19/
├── lesson20/
├── lesson21/
├── lesson22/
├── lesson23/
├── lesson24/
│
└── lesson25/
    ├── integration.py
    ├── test_integration_m04.py
    ├── results.json
    ├── README.md
    ├── m04-tests.txt
    ├── m02-tests.txt
    ├── m02_banking-m01-tests.txt
    ├── m02_lesson09-tests.txt
    ├── lesson19-tests.txt
    ├── lesson20-tests.txt
    ├── lesson21-tests.txt
    ├── lesson22-tests.txt
    ├── lesson23-tests.txt
    └── lesson24-tests.txt
```

## **10.3 Actual integration architecture**

The new implementation imports and reuses previous lesson modules rather than creating unrelated replacement datasets.

M01 original fixturesM02 manifest verificationL20 quality classificationL19 typed normalizationL22 nested envelopeconstructionCanonical JSON serializationJSON parsing and flatteningL23 relational integrationEffective-dated referenceselectionL21 FX valuationL24 partial and finalaggregationL24 analytical windowsM04 exact reconciliationDeterministic output digestM01 CDC replay

The implementation verifies each transformation boundary before continuing.

## **10.4 Actual schema integration finding**

During M04 execution, the initial integrated test exposed a real compatibility issue between the strict Lesson 19 snapshot schema and the evolved M01 CDC payload.

The original CDC record `L06-T101` contains an additional field:

```json
{
  "transaction_id": "L06-T101",
  "account_id": "A001",
  "amount": "12.3456",
  "currency": "SGD",
  "channel": "MOBILE"
}
```

This is an abbreviated representation of the actual record.

The original strict snapshot validator requires exactly ten fields. Consequently, it rejected the additional `channel` field with:

```plaintext
SNAPSHOT_schema
```

This was discovered through actual execution, rather than a hypothetical schema-evolution example.

### **Engineering resolution**

The original source and CDC payload were preserved unchanged.

For the CDC current-state analytical projection only, the known additive `channel` field is excluded before invoking the existing ten-field snapshot validator.

The implemented boundary is equivalent to:

```python
snapshot_input = [
    {
        key: value
        for key, value in record.items()
        if key != "channel"
    }
    for record in raw_cdc_current_state
]
```

Unknown additional fields are not automatically ignored by this projection.

The original CDC pipeline remains responsible for operation and version semantics.

This illustrates the distinction between:

```plaintext
Raw event schema
        ↓
Versioned source compatibility
        ↓
Current-state representation
        ↓
Explicit analytical projection
```

A production implementation should formalize this projection as a versioned schema compatibility contract.

## **10.5 Actual integrated validation implementation**

The following excerpt represents the implemented M04 transformation sequence.

```python
rows, rejected = quality.snapshot(
    snapshot_input,
    accounts,
    rates
)

assert not rejected
assert len(rows) == len(raw)

assert analytics.partial(rows) == expected
```

Nested-data normalization:

```python
groups = nested.nest(raw, rows)

decoded = []

for group in groups:

    encoded = nested.canonical(group)

    value, error = nested.parse(encoded)

    assert error is None

    assert nested.canonical(value) == encoded

    decoded.append(value)

flat = nested.flatten(decoded)

assert sorted(flat) == sorted(rows)
```

This validates the preservation of transaction identity, business date, currency and exact signed monetary units.

## **10.6 Actual join equivalence implementation**

```python
left = [
    (
        record["account_id"],
        record["transaction_id"]
    )
    for record in raw
]

right = [
    (account_id, account_id)
    for account_id in account_index
]

hash_result, hash_work = hash_join(
    left,
    right
)

nested_result, nested_work = nested_loop(
    left,
    right
)

assert sorted(hash_result) == sorted(nested_result)

assert len(hash_result) == len(rows)
```

Both algorithms were actually executed.

The join output is checked before analytical processing continues.

## **10.7 Actual partial aggregation and window validation**

```python
parts = [
    analytics.partial(bucket)
    for bucket in buckets
]

assert (
    analytics.merge(parts)
    ==
    analytics.merge(parts[::-1])
    ==
    expected
)
```

Window validation:

```python
window_results, visits, naive = (
    analytics.windows(records)
)

assert (
    analytics.windows(records[::-1])[0]
    ==
    window_results
)
```

The laboratory independently reconstructs each trailing three-record frame and verifies every running movement.

## **10.8 Actual fixture integrity and cardinality results**

Verified source files

# **11/11**

Analytical rows processed

# **20,201**

Reconciliation groups

# **84**

The analytical row count is the sum of three separate test populations. It is not a single combined banking ledger.

| Metric                          | Golden | Normal | CDC current state |
| ------------------------------- | ------ | ------ | ----------------- |
| Accepted analytical records     | 100    | 20,000 | 101               |
| Rejected at analytical boundary | 0      | 0      | 0                 |
| Nested account envelopes        | 10     | 2,000  | 10                |
| Flattened records               | 100    | 20,000 | 101               |
| Joined records                  | 100    | 20,000 | 101               |
| Final reconciliation groups     | 4      | 75     | 5                 |
| Partial aggregate states        | 32     | 600    | 33                |
| Running movement results        | 100    | 20,000 | 101               |

All three datasets preserved their accepted transaction identities and financial totals through the integrated transformations.

## **10.9 Actual CDC delivery accounting**

Original CDC deliveries

# **114**

Applied

**105**

92.11%

Duplicate

**2**

1.75%

Stale

**1**

0.88%

Quarantined

**6**

5.26%

Accounting invariant:

\\[ 114=105+2+1+6 \\]

Additional verified state:

| Control                | Actual value |
| ---------------------- | ------------ |
| Committed checkpoint   | 4            |
| Unique valid versions  | 106          |
| Live transactions      | 101          |
| Tombstones             | 1            |
| Quarantined deliveries | 6            |

The zero analytical rejections in the current-state population do not mean that the original CDC delivery stream contained no invalid records.

## **10.10 Actual quarantine classification**

| Rejection reason        | Records |
| ----------------------- | ------- |
| INVALID_AMOUNT          | 2       |
| MISSING_ID              | 1       |
| MISSING_OR_AMBIGUOUS_FX | 1       |
| ORPHAN_ACCOUNT          | 1       |
| VERSION_CONFLICT        | 1       |
| **Total**               | **6**   |

Publication blocked

Original financial publication gate remains enforced.

No intentional quarantine exception was silently corrected or discarded.

## **10.11 Actual original-currency reconciliation**

### **Golden baseline**

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

### **CDC final current state**

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 139.3456   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 385.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |
| 2026-12-27    | USD      | 1     | -5.0000    |

The original normal workload also matched all 75 manifest-defined date-and-currency reconciliation groups exactly.

## **10.12 Actual reporting-currency reconciliation**

SGD -60KSGD -45KSGD -30KSGD -15KSGD 0GoldenNormalCDC

| Dataset         | Reporting-currency net |
| --------------- | ---------------------- |
| Golden baseline | -235.5000 SGD          |
| Normal workload | -55,436.8113 SGD       |
| CDC live state  | -197.9044 SGD          |

The previous row-level HALF_UP FX policy was preserved.

The integrated results were also checked against the established reporting-currency control totals.

## **10.13 Actual deterministic replay**

The M04 implementation reprocessed the original four CDC batches using the established transactional M01 pipeline.

After the initial replay, every committed batch was submitted again.

All four returned:

```plaintext
REPLAY
```

The complete final pipeline report remained unchanged.

The new M04 regression test additionally executed the complete integrated pipeline twice and compared the resulting evidence after removing elapsed-time fields.

The comparison passed.

## **10.14 Deterministic analytical output fingerprints**

The implementation serializes the analytical window-result dictionary with sorted keys and calculates a SHA-256 digest.

| Dataset | SHA-256 fingerprint                                                |
| ------- | ------------------------------------------------------------------ |
| Golden  | `b6eed4a3eda4a55a74fbfa97168c47df5e7b364eaeb9380f71650d82fd01f89a` |
| Normal  | `8e572d831d1c5086ccac4748ab4ab377a3a59dbc6202bc4693d7cfc50fd2f1a5` |
| CDC     | `937821659a6c9211240f70c8bd680ad49b87a615e439b59a537f3c29a14a472b` |

These are actual output fingerprints from the new M04 integration run.

The repeated integration test confirmed that the deterministic evidence remained identical.

## **10.15 Actual regression test results**

Executed regression suite

# **67 / 67 passed**

M01 CDC pipeline

1.690 seconds

18/18

Lesson 09 notebook

0.006 seconds

11/11

M02 integration

0.071 seconds

8/8

Lesson 19 typed transformations

0.646 seconds

5/5

Lesson 20 data quality

1.300 seconds

4/4

Lesson 21 scalar and FX

4.840 seconds

5/5

Lesson 22 nested data

1.364 seconds

6/6

Lesson 23 joins

3.139 seconds

4/4

Lesson 24 analytics

0.777 seconds

5/5

Lesson 25 deterministic integration

8.077 seconds

1/1

The original M01, Lesson 09, M02 and all Lessons 19–24 unit-test suites were rerun successfully.

The M03 simulation implementations and their previous evidence are included, but the complete Lessons 13–18 experimental suites were not rerun during this milestone.

## **10.16 Actual local execution measurements**

| Dataset                 | Integrated check elapsed time |
| ----------------------- | ----------------------------- |
| Golden baseline         | 0.0148 seconds                |
| Normal workload         | 3.9799 seconds                |
| CDC current-state check | 0.0255 seconds                |

These are single-run local Python measurements from the recorded integration execution.

They include the relevant validation, nested processing, both join algorithms, reference attribution, aggregation, analytical validation and FX checks inside the dataset-check function.

They exclude some setup work and the initial CDC replay.

They are not Spark execution times, optimized-only pipeline timings or statistically established performance improvements.

## **10.17 Consolidated before-and-after work comparisons**

| Optimization            | Baseline work            | Improved work              | Work ratio |
| ----------------------- | ------------------------ | -------------------------- | ---------- |
| Account join            | 40,000,000 comparisons   | 22,000 build/probe records | 1,818.18×  |
| Partial aggregation     | 20,000 input records     | 600 intermediate states    | 33.33×     |
| Running movement        | 8,102,537 modeled visits | 20,000 executed visits     | 405.13×    |
| Prior filter/projection | 200,000 logical fields   | 28,884 logical fields      | 6.92×      |

These ratios quantify different kinds of algorithmic work.

They must not be multiplied together to claim an overall pipeline speedup.

## **10.18 Reproducing M04 locally**

Download and extract the complete M04 archive.

```bash
mkdir banking-m04

unzip banking-m04-transformation-engineering.zip \
    -d banking-m04

cd banking-m04
```

Execute the integrated laboratory:

```bash
python lesson25/integration.py
```

Execute the new deterministic integration test:

```bash
cd lesson25

python -m unittest -v
```

Rerun the previous transformation regression suites:

```bash
cd ..

for lesson in \
    lesson19 \
    lesson20 \
    lesson21 \
    lesson22 \
    lesson23 \
    lesson24
do
    (
        cd "$lesson"
        python -m unittest -v
    )
done
```

The implementation uses standard-library Python.

Do not run it with `python -O`, because its assertions form part of the laboratory's correctness gates.

# **11. Practical PySpark and Databricks Free Edition laboratories**

The following laboratories define the remaining native execution acceptance work for M04.

They are prepared for execution in your Databricks environment. They were not executed against a live Spark or Databricks runtime during this lesson.

## **11.1 Laboratory architecture**

Continue using the governed hierarchy established in Lesson 11.

```plaintext
workspace
│
├── banking_bronze
│   ├── m01_fixtures                 [Volume]
│   └── transactions_raw
│
├── banking_silver
│   └── transactions
│
├── banking_gold
│   └── daily_reconciliation
│
├── banking_control
│   └── reconciliation_runs
│
└── banking_lab25                   [Isolated laboratory]
    ├── transformation_baseline
    ├── transformation_optimized
    ├── daily_analytics
    └── account_analytics
```

The `banking_lab25` schema is a proposed isolated laboratory namespace.

It should not overwrite existing governed tables or the previous milestone outputs.

## **11.2 Laboratory A — environment initialization**

```python
from pyspark.sql import functions as F
from pyspark.sql import Window
from pyspark.sql.types import *

import time
import json

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

spark.conf.set(
    "spark.sql.ansi.enabled",
    "true"
)

print("Spark version:", spark.version)
```

Where the compute environment permits, inspect:

```python
settings = [
    "spark.sql.ansi.enabled",
    "spark.sql.session.timeZone",
    "spark.sql.adaptive.enabled",
    "spark.sql.shuffle.partitions",
    "spark.sql.autoBroadcastJoinThreshold",
    "spark.sql.codegen.wholeStage"
]

for key in settings:

    try:
        print(key, spark.conf.get(key))

    except Exception as error:
        print(key, type(error).__name__)
```

Databricks Free Edition or serverless compute may restrict access to some Spark configurations and execution interfaces.

Do not assume that every configuration can be modified.

## **11.3 Laboratory B — original fixture loading**

Using the established volume:

```python
root = (
    "/Volumes/workspace/"
    "banking_bronze/m01_fixtures"
)

golden_path = f"{root}/transactions.jsonl"

normal_path = (
    f"{root}/normal/transactions.jsonl"
)
```

Load with an explicit schema:

```python
golden_raw = (
    spark.read
    .schema(transaction_schema)
    .json(golden_path)
)

normal_raw = (
    spark.read
    .schema(transaction_schema)
    .json(normal_path)
)
```

Validate the known populations:

```python
assert golden_raw.count() == 100

assert normal_raw.count() == 20_000
```

The original manifest must also be checked against the uploaded file bytes using the correct path mapping.

Record counts alone cannot establish fixture integrity.

## **11.4 Laboratory C — reusable DataFrame transformations**

Define reusable functions instead of constructing a monolithic notebook.

```python
def parse_types(df):

    return df.withColumns({

        "amount_decimal":
            F.expr(
                "try_cast(amount AS DECIMAL(20,4))"
            ),

        "posted_timestamp":
            F.expr(
                "try_cast(posted_at AS TIMESTAMP)"
            ),

        "event_timestamp":
            F.expr(
                "try_cast(event_at AS TIMESTAMP)"
            )
    })
```

```python
def derive_business_date(df):

    return df.withColumn(
        "business_date",

        F.to_date(
            F.from_utc_timestamp(
                "posted_timestamp",
                "Asia/Singapore"
            )
        )
    )
```

```python
def derive_signed_amount(df):

    return df.withColumn(
        "signed_amount",

        F.when(
            F.col("direction") == "CREDIT",
            F.col("amount_decimal")
        ).when(
            F.col("direction") == "DEBIT",
            -F.col("amount_decimal")
        ).otherwise(
            F.lit(None).cast("decimal(20,4)")
        )
    )
```

Compose:

```python
typed = (
    normal_raw
    .transform(parse_types)
    .transform(derive_business_date)
    .transform(derive_signed_amount)
)
```

Apply the complete Lesson 20 validation contract before using this result as an accepted transaction population.

## **11.5 Laboratory D — built-in expressions versus Python UDF**

Create a controlled normalization experiment.

```python
from pyspark.sql.types import StringType


@F.udf(StringType())
def python_normalize(value):

    if value is None:
        return None

    return value.strip(" ").upper()
```

Built-in variant:

```python
builtin_result = normal_raw.select(
    "transaction_id",

    F.upper(
        F.trim("currency")
    ).alias("normalized_currency")
)
```

Python variant:

```python
python_result = normal_raw.select(
    "transaction_id",

    python_normalize(
        "currency"
    ).alias("normalized_currency")
)
```

Validate output equivalence:

```python
assert builtin_result.exceptAll(
    python_result
).count() == 0

assert python_result.exceptAll(
    builtin_result
).count() == 0
```

This equivalence is intended for the original ASCII currency-code domain. Python and Spark Unicode case conversion or trimming semantics should not be assumed identical for unrestricted text.

Inspect:

```python
builtin_result.explain("formatted")

python_result.explain("formatted")
```

Look for Python evaluation operators in the second plan.

## **11.6 Laboratory E — force expression evaluation**

Use an action that consumes the calculated column.

```python
def consume_normalized(df):

    return df.agg(
        F.sum(
            F.length("normalized_currency")
        ).alias("total_length")
    ).collect()
```

```python
builtin_metrics = benchmark(
    lambda: consume_normalized(builtin_result)
)

python_metrics = benchmark(
    lambda: consume_normalized(python_result)
)

print(builtin_metrics)
print(python_metrics)
```

The actual native speedup remains to be measured.

The 20,000-row fixture may be too small for stable conclusions about distributed execution efficiency. A separately identified scaled synthetic workload can be used for performance testing without replacing the original correctness fixtures.

## **11.7 Laboratory F — join strategy comparison**

Assume `accepted` and `accounts` are the validated DataFrames from previous laboratories.

Broadcast variant:

```python
broadcast_result = accepted.join(
    F.broadcast(accounts),
    on="account_id",
    how="inner"
)
```

Merge-hint variant:

```python
merge_result = (
    accepted.hint("MERGE")
    .join(
        accounts.hint("MERGE"),
        on="account_id",
        how="inner"
    )
)
```

Shuffled-hash-hint variant:

```python
hash_result = (
    accepted.hint("SHUFFLE_HASH")
    .join(
        accounts.hint("SHUFFLE_HASH"),
        on="account_id",
        how="inner"
    )
)
```

Inspect each plan:

```python
broadcast_result.explain("formatted")

merge_result.explain("formatted")

hash_result.explain("formatted")
```

Hints may be unsupported or overridden depending on the join type, available statistics and runtime.

Validate the actual selected operators rather than assuming the hints were honored.

## **11.8 Laboratory G — join cardinality controls**

Check reference uniqueness:

```python
duplicate_accounts = (
    accounts
    .groupBy("account_id")
    .count()
    .filter(F.col("count") > 1)
)

assert duplicate_accounts.count() == 0
```

Check orphans:

```python
orphans = accepted.join(
    accounts.select("account_id"),
    on="account_id",
    how="left_anti"
)

assert orphans.count() == 0
```

Check output cardinality:

```python
assert (
    broadcast_result.count()
    ==
    accepted.count()
)
```

These controls must precede financial aggregation.

## **11.9 Laboratory H — exact aggregation equivalence**

Direct aggregation:

```python
direct = accepted.groupBy(
    "business_date",
    "currency"
).agg(
    F.count("*").alias("transaction_count"),

    F.sum("signed_amount")
        .cast("decimal(38,4)")
        .alias("net_amount")
)
```

Sharded aggregation:

```python
sharded = accepted.withColumn(
    "shard",

    F.pmod(
        F.xxhash64("transaction_id"),
        F.lit(8)
    )
)
```

```python
partial = sharded.groupBy(
    "shard",
    "business_date",
    "currency"
).agg(
    F.count("*").alias("partial_count"),

    F.sum("signed_amount").alias("partial_net")
)
```

```python
final = partial.groupBy(
    "business_date",
    "currency"
).agg(
    F.sum("partial_count")
        .alias("transaction_count"),

    F.sum("partial_net")
        .cast("decimal(38,4)")
        .alias("net_amount")
)
```

Validate:

```python
assert direct.exceptAll(final).count() == 0

assert final.exceptAll(direct).count() == 0
```

The shard count and partial-state distribution can differ from the standalone CRC32 implementation because the partitioning functions differ.

## **11.10 Laboratory I — deterministic account analytics**

```python
order = (
    Window
    .partitionBy(
        "account_id",
        "currency"
    )
    .orderBy(
        "posted_timestamp",
        "transaction_id"
    )
)
```

```python
analytics = accepted.withColumns({

    "running_movement":

        F.sum("signed_amount").over(
            order.rowsBetween(
                Window.unboundedPreceding,
                Window.currentRow
            )
        ),

    "rolling_3_net":

        F.sum("signed_amount").over(
            order.rowsBetween(-2, 0)
        ),

    "rolling_3_count":

        F.count("*").over(
            order.rowsBetween(-2, 0)
        ),

    "transaction_position":

        F.row_number().over(order)
})
```

Validate cardinality and frame bounds:

```python
assert analytics.count() == accepted.count()

assert analytics.filter(
    (F.col("rolling_3_count") < 1)
    | (F.col("rolling_3_count") > 3)
).count() == 0
```

Inspect the physical plan:

```python
analytics.explain("formatted")
```

Look for `Exchange`, `Sort`, `Window` and compatible operator reuse.

## **11.11 Laboratory J — skew profiling**

Logical group distribution:

```python
group_sizes = (
    accepted
    .groupBy("account_id", "currency")
    .count()
)
```

```python
group_sizes.agg(
    F.count("*").alias("groups"),
    F.avg("count").alias("mean_group_size"),
    F.max("count").alias("largest_group"),

    F.percentile_approx(
        "count",
        [0.50, 0.95, 0.99]
    ).alias("group_percentiles")
).show(truncate=False)
```

Physical partition inspection:

```python
physical = (
    accepted
    .repartition(
        8,
        "account_id",
        "currency"
    )
    .withColumn(
        "partition_id",
        F.spark_partition_id()
    )
)

physical.groupBy(
    "partition_id"
).count().orderBy(
    "partition_id"
).show()
```

AQE and runtime behavior may affect the observed physical partition arrangement.

Do not expect Spark partition IDs to match the local CRC32 assignment.

## **11.12 Laboratory K — end-to-end plan comparison**

Create two equivalent pipeline variants.

| Stage            | Baseline                         | Optimized candidate                     |
| ---------------- | -------------------------------- | --------------------------------------- |
| Parsing          | Repeated eligible expressions    | Reusable typed projection               |
| Normalization    | Python UDF                       | Built-in functions                      |
| Projection       | Wide intermediate records        | Required columns                        |
| Reference join   | Shuffled join candidate          | Broadcast eligible reference            |
| Nested analytics | Explode then aggregate           | Higher-order functions where equivalent |
| Aggregation      | Direct aggregate                 | Evaluate partial-state effectiveness    |
| Windows          | Separate compatible calculations | Combined compatible windows             |

The actual optimizer may transform both variants into similar physical plans.

If that occurs, the experiment demonstrates optimizer effectiveness rather than a failure to optimize.

## **11.13 Laboratory L — output equivalence gate**

```python
def assert_equivalent(left, right, columns):

    a = left.select(*columns)
    b = right.select(*columns)

    assert a.schema == b.schema

    assert a.exceptAll(b).count() == 0

    assert b.exceptAll(a).count() == 0
```

Use this for deterministic, compatible output types.

For floating-point statistical aggregates, define a documented numerical tolerance instead of requiring inappropriate bit-for-bit equality.

For financial decimal results, require exact equality.

## **11.14 Laboratory M — Spark UI and query-profile investigation**

Record the following evidence for each executed pipeline.

| Metric                         | Baseline | Optimized |
| ------------------------------ | -------- | --------- |
| Input rows                     | Pending  | Pending   |
| Output rows                    | Pending  | Pending   |
| Source bytes read              | Pending  | Pending   |
| Shuffle write bytes            | Pending  | Pending   |
| Shuffle read bytes             | Pending  | Pending   |
| Peak execution memory          | Pending  | Pending   |
| Memory spill bytes             | Pending  | Pending   |
| Disk spill bytes               | Pending  | Pending   |
| Task p50 duration              | Pending  | Pending   |
| Task p95 duration              | Pending  | Pending   |
| Task p99 duration              | Pending  | Pending   |
| Maximum task duration          | Pending  | Pending   |
| Total execution time           | Pending  | Pending   |
| Final adaptive plan            | Pending  | Pending   |
| Photon operator coverage       | Pending  | Pending   |
| Exact financial reconciliation | Pending  | Pending   |

Some metrics may not be exposed in Free Edition or serverless environments. Record those as unavailable rather than substituting invented measurements.

## **11.15 Production troubleshooting matrix**

| Symptom                      | Likely investigation target   | Engineering response                     |
| ---------------------------- | ----------------------------- | ---------------------------------------- |
| Unexpected rejected records  | Schema evolution              | Explicit compatibility projection        |
| Incorrect financial total    | Join fan-out or rounding      | Validate multiplicity and FX policy      |
| Excessive planning time      | Deep projection chains        | Consolidate expressions                  |
| Large scan volume            | Ineffective pruning           | Inspect read schema and pushed filters   |
| Slow normalization           | Python UDF overhead           | Prefer equivalent built-ins              |
| Excessive shuffle            | Wide rows or redistribution   | Prune columns and inspect distribution   |
| High aggregation memory      | Distinct group cardinality    | Review state width and grouping strategy |
| Broadcast failure            | Oversized build relation      | Inspect statistics and memory            |
| One slow window task         | Hot logical partition         | Redesign ordered computation             |
| High spill volume            | Sort or aggregate pressure    | Investigate memory and partition sizing  |
| Unstable benchmark           | Cache or runtime variation    | Control environment and repeat           |
| Missing benchmark work       | Catalyst expression pruning   | Materialize required output              |
| Nondeterministic result      | Incomplete ordering           | Add valid tie-breaking keys              |
| Incorrect historical segment | Latest-version reference join | Enforce point-in-time semantics          |

# **12. Milestone M04 completion and Phase 04 engineering review**

## **12.1 M04 acceptance criteria**

Milestone M04 has three distinct acceptance boundaries.

**Local transformation engineering**

Integrated implementation and 67 regression tests passed.

Passed

**Native Spark and Databricks acceptance**

Physical plans, distributed metrics and live execution remain unverified.

Pending

**Financial publication authorization**

Six intentional original CDC quarantine exceptions remain.

Blocked

Local engineering completion does not imply cloud acceptance or financial publication authorization.

## **12.2 M04 detailed engineering checklist**

| Engineering requirement                | Status                          |
| -------------------------------------- | ------------------------------- |
| Original M01 fixture preservation      | Passed                          |
| Manifest verification                  | 11/11 passed                    |
| Lesson 09 notebook regression          | 11/11 passed                    |
| M02 integration regression             | 8/8 passed                      |
| M03 package preservation               | Completed                       |
| Typed transformation regression        | 5/5 passed                      |
| Data-quality regression                | 4/4 passed                      |
| Scalar and FX regression               | 5/5 passed                      |
| Nested-data regression                 | 6/6 passed                      |
| Relational integration regression      | 4/4 passed                      |
| Analytical window regression           | 5/5 passed                      |
| M01 CDC regression                     | 18/18 passed                    |
| New deterministic M04 integration test | Passed                          |
| Schema-evolution compatibility         | Explicit projection implemented |
| Snapshot record accounting             | Exact                           |
| CDC delivery accounting                | Exact                           |
| Reference uniqueness                   | Validated                       |
| Temporal attribution                   | Validated                       |
| Nested JSON round-trip                 | Validated                       |
| Join algorithm equivalence             | Validated                       |
| Join cardinality preservation          | Validated                       |
| Partial and final aggregation          | Exact                           |
| Running movement correctness           | Validated                       |
| Rolling-frame correctness              | Validated                       |
| Original-currency reconciliation       | Exact                           |
| Reporting-currency reconciliation      | Exact                           |
| Deterministic committed-batch replay   | Passed                          |
| Native Spark physical plans            | Pending                         |
| Native UDF and Arrow benchmark         | Pending                         |
| Native Photon comparison               | Pending                         |
| Native shuffle and spill measurements  | Pending                         |
| Databricks Free Edition acceptance     | Pending                         |

## **12.3 Most important M04 results**

Regression tests

# **67/67**

All executed tests passed

Fixture integrity

# **11/11**

Manifest-covered files

Normal workload

# **20,000**

Accepted transactions

Financial controls

# **84/84**

Groups across three datasets

Partial aggregation

# **97%**

Intermediate record reduction

Prefix calculation

# **405.13×**

Algorithmic work ratio

Exact normal-workload reporting-currency net

# **−55,436.8113 SGD**

## **12.4 Engineering decisions and limitations**

The following decisions and limitations apply to the completed milestone:

- The original source fixtures were reused without replacement or regeneration.
- The known additive CDC `channel` field was excluded only at the ten-field analytical projection boundary. The original CDC payload remains unchanged.
- The integrated implementation uses local standard-library Python and SQLite-based CDC foundations, not a distributed Spark cluster.
- Both nested-loop and hash joins were executed. Their work counters measure different algorithmic operations.
- The naive prefix-sum work count was calculated from actual group sizes, not measured by executing the quadratic implementation.
- Running account movement begins at zero and is not asserted to be a complete ledger balance with an independently verified opening balance.
- Local elapsed-time measurements are single-run integration measurements, not controlled distributed speedup results.
- The complete M03 experimental suites were preserved but not independently rerun.
- The previous Lesson 21 Unicode, temporal and rounding tests, Lesson 22 nested tests, Lesson 23 join tests and Lesson 24 analytical tests were rerun.
- No new native Spark UDF, Arrow, Photon, shuffle or spill benchmark was performed.
- Apache Spark source-code investigation entry points were provided, but a pinned upstream release was not fetched and inspected.
- The original financial publication gate remains blocked.

These boundaries are also documented in the downloadable engineering package.

## **12.5 Phase 04 engineering principles**

| Principle                                      | Engineering consequence            |
| ---------------------------------------------- | ---------------------------------- |
| Correctness precedes optimization              | Require output equivalence         |
| Schemas are contracts                          | Handle evolution explicitly        |
| Null is not zero                               | Preserve missing-value semantics   |
| Monetary arithmetic must be exact              | Use controlled decimal precision   |
| Timezone conversion changes business dates     | Normalize temporal semantics       |
| Nested expansion changes cardinality           | Validate row multiplication        |
| Reference keys must be unique                  | Prevent financial fan-out          |
| Temporal joins preserve historical truth       | Select effective versions          |
| Mergeable state enables scalability            | Use partial aggregation            |
| Analytical ordering must be deterministic      | Define complete ordering keys      |
| Window skew differs from join skew             | Preserve ordered dependencies      |
| Built-ins expose semantics to Catalyst         | Prefer them when equivalent        |
| AQE is runtime-dependent                       | Inspect final plans                |
| Performance models are not measurements        | Collect actual execution evidence  |
| Replay safety is a business requirement        | Verify deterministic state         |
| Processing success is not publication approval | Maintain independent control gates |

## **12.6 Official technical references**

### **Apache Spark**

| Reference                                                                                                                             | Engineering topic                  |
| ------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------- |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)               | Joins, shuffle, statistics and AQE |
| [Spark built-in functions](https://spark.apache.org/docs/latest/sql-ref-functions-builtin.html?utm_source=chatgpt.com)                | Scalar and aggregate expressions   |
| [Spark SQL ANSI compliance](https://spark.apache.org/docs/latest/sql-ref-ansi-compliance.html?utm_source=chatgpt.com)                 | Conversion and overflow behavior   |
| [Spark SQL data types](https://spark.apache.org/docs/latest/sql-ref-datatypes.html?utm_source=chatgpt.com)                            | Decimal and complex types          |
| [Spark Arrow and Pandas guide](https://spark.apache.org/docs/latest/api/python/tutorial/sql/arrow_pandas.html?utm_source=chatgpt.com) | Python columnar interchange        |
| [Spark configuration](https://spark.apache.org/docs/latest/configuration.html?utm_source=chatgpt.com)                                 | Runtime configuration              |
| [Spark monitoring](https://spark.apache.org/docs/latest/monitoring.html?utm_source=chatgpt.com)                                       | Execution diagnostics              |
| [Apache Spark source repository](https://github.com/apache/spark?utm_source=chatgpt.com)                                              | Internal implementation            |

### **Databricks**

| Reference                                                                                                           | Engineering topic                    |
| ------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [Databricks SQL language reference](https://docs.databricks.com/aws/en/sql/language-manual/?utm_source=chatgpt.com) | SQL semantics                        |
| [Adaptive Query Execution](https://docs.databricks.com/aws/en/optimizations/aqe?utm_source=chatgpt.com)             | Runtime optimization                 |
| [Photon](https://docs.databricks.com/aws/en/compute/photon?utm_source=chatgpt.com)                                  | Native execution                     |
| [Query profile](https://docs.databricks.com/aws/en/sql/user/queries/query-profile?utm_source=chatgpt.com)           | Query diagnostics                    |
| [Unity Catalog](https://docs.databricks.com/aws/en/data-governance/unity-catalog/?utm_source=chatgpt.com)           | Governed transformation architecture |

### **Microsoft SQL Server**

| Reference                                                                                                                                                          | Engineering topic             |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ----------------------------- |
| [Query processing architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)       | Query optimizer and execution |
| [Showplan operator reference](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com) | Physical operators            |
| [Intelligent query processing](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing?utm_source=chatgpt.com)         | Adaptive optimization         |

### **Apache Arrow**

[Apache Arrow columnar format specification](https://arrow.apache.org/docs/format/Columnar.html?utm_source=chatgpt.com)

These are official technical reference entry points; their latest contents were not independently retrieved during this lesson.

# **Phase 04 — SQL and PySpark Transformations completed**

Lesson 19 — Spark SQL & PySpark DataFrame Programming Fundamentals

Covered and regression tested

Lesson 20 — Advanced DataFrame Transformations, Data Cleaning & Data Quality Engineering

Covered and regression tested

Lesson 21 — String, Numeric, Date & Timestamp Functions

Covered and regression tested

Lesson 22 — Complex Data Types, Nested Structures & JSON Processing

Covered and regression tested

Lesson 23 — Joins & Relational Data Integration

Covered and regression tested

Lesson 24 — Aggregations, Window Functions & Analytical Transformations

Covered and regression tested

Lesson 25 — Transformation Performance Engineering & Milestone M04

Local milestone completed

**Phase 04 teaching progression**

**7/7**

All seven lessons covered. Native platform acceptance remains pending.

# **Overall Databricks engineering progression**

Phase 01 — Data Engineering Foundations

M01 local engineering completed

Phase 02 — Databricks Platform Fundamentals

M02 local engineering completed

Phase 03 — Spark Architecture and Execution

M03 local engineering completed

Phase 04 — SQL and PySpark Transformations

M04 local engineering completed

05

Phase 05 — Delta Lake Engineering

Next phase

06

Phase 06 — Medallion Architecture and Data Modeling

M06 · Upcoming

07

Phase 07 — Batch Data Ingestion

M07 · Upcoming

08

Phase 08 — Streaming Data Ingestion

M08 · Upcoming

09

Phase 09 — Pipeline Development and Orchestration

M09 · Upcoming

10

Phase 10 — Governance and Security

M10 · Upcoming

11

Phase 11 — Production Engineering and Deployment

M11 · Upcoming

12

Phase 12 — Certification Preparation

M12 · Upcoming

Phases covered

**4/12 · 33.3%**

The overall progression is based on the twelve established engineering phases. Lesson numbering beyond Phase 04 still requires reconciliation with the original 80-lesson roadmap.

# **Next phase — Delta Lake Engineering**

Having established Spark's computation and transformation foundations, we now move into the transactional storage layer.

Until this point, we have primarily investigated:

```plaintext
How data is represented
How data is validated
How data is transformed
How data is distributed
How data is joined
How data is aggregated
How analytical results are calculated
```

Phase 05 investigates:

```plaintext
How data is stored transactionally
How table versions are maintained
How concurrent writers are coordinated
How atomic commits work
How snapshots are reconstructed
How updates and deletes are represented
How incremental changes are consumed
How table maintenance affects performance
```

## **Proposed Lesson 26 — Delta Lake Fundamentals & Transaction Log Architecture**

This is the proposed next lesson in our established teaching sequence, not a verified canonical title from the original roadmap.

Start Lesson 26 — Delta Lake Fundamentals & Transaction Log Architecture.

Begin Phase 05 — Delta Lake Engineering. Continue our established teaching sequence, distinguishing it from the original roadmap numbering. Follow our established 12-section learning standard.

Teach me in full technical detail, including the limitations of ordinary Parquet data lakes, transactional table formats, Delta Lake architecture, Delta tables, ACID guarantees, atomic commits, snapshot isolation, optimistic concurrency control, transaction log architecture, \_delta_log, JSON commit files, table versions, protocol actions, metadata actions, add actions, remove actions, commitInfo, txn actions, checkpoints, checkpoint Parquet files, snapshot reconstruction, file-level statistics, logical versus physical table state, table protocol versions, reader and writer features, schema enforcement, schema evolution, managed and external Delta tables, time travel, transaction-log retention, data-file retention, failure recovery, idempotent writes and Delta Lake versus Apache Iceberg and Apache Hudi.

Include internal architecture diagrams, sequence diagrams, mathematical derivations, transaction-state models, commit and snapshot reconstruction algorithms, SQL Server transaction-log and MVCC comparisons, Apache Spark and Delta Lake source-code investigation, actual standalone Python transaction-log and snapshot reconstruction implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 and M03 packages, Lessons 13–24 implementations and the complete M04 transformation engineering package.

Reuse the original 100-row golden baseline, 20,000-row normal workload, original reference data, effective-dated customer history and relevant CDC fixtures.

Include actual execution tests, atomic commit simulations, deterministic snapshot reconstruction, table-version validation, add/remove action accounting, simulated concurrent-write conflicts, failure injection, recovery, exact financial reconciliation, deterministic replay and regression testing.

Distinguish the educational standalone transaction-log implementation from the actual Delta Lake protocol and distinguish completed local evidence from pending native Spark and Databricks execution.

No knowledge assessment.
