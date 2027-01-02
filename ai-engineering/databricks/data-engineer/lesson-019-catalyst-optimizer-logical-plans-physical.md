# **Lesson 19 — Spark SQL & PySpark DataFrame Programming Fundamentals**

## **Phase 04 — SQL and PySpark Transformations**

In Phase 03, we studied how Spark executes distributed computations internally. We now move from execution-engine architecture to structured data programming: how data engineers express transformations that Spark can analyze, optimize, distribute and execute correctly.

The central objective of this lesson is to understand **PySpark DataFrames as declarative, typed, distributed query plans**, rather than simply learning a collection of Python APIs.

We will continue using the original banking workloads, exact financial reconciliation controls and engineering implementations established in M01, M02 and M03.

# **1. Learning objectives, prerequisites and certification relevance**

## **1.1 Learning objectives**

By the end of this lesson, you should understand the relationship between Python programming, SQL semantics, Spark's relational abstraction and distributed execution.

| Knowledge area            | Engineering competency                                    |
| ------------------------- | --------------------------------------------------------- |
| DataFrame fundamentals    | Understand distributed relational datasets                |
| Schema engineering        | Define explicit and reliable data contracts               |
| Spark SQL data types      | Select appropriate physical and logical representations   |
| Column expressions        | Construct declarative expression trees                    |
| DataFrame transformations | Implement projection, filtering and derived columns       |
| Spark SQL                 | Express equivalent transformations using SQL              |
| Expression resolution     | Understand how Catalyst resolves attributes and functions |
| Type coercion             | Identify implicit conversions and precision risks         |
| ANSI semantics            | Understand invalid casts, overflow and arithmetic errors  |
| Null semantics            | Implement SQL three-valued logic correctly                |
| Temporal semantics        | Handle UTC timestamps and banking business dates          |
| Determinism               | Build reproducible transformations                        |
| Execution-plan analysis   | Connect application code to Spark execution               |
| Financial correctness     | Preserve exact monetary values throughout processing      |

## **1.2 Relationship to previous lessons**

| Previous lesson | Knowledge reused                               |
| --------------- | ---------------------------------------------- |
| Lesson 13       | Distributed datasets and parallel computation  |
| Lesson 14       | Jobs, stages, tasks and scheduling             |
| Lesson 15       | Partitioning and shuffle                       |
| Lesson 16       | Memory, caching, persistence and serialization |
| Lesson 17       | Catalyst and relational query optimization     |
| Lesson 18       | Execution metrics and performance forensics    |

The transition is:

Phase 03 focused primarily on the lower execution layers. Phase 04 focuses on expressing correct and optimizable computation at the relational programming layer.

## **1.3 Certification relevance**

This lesson supports Databricks Data Engineer Associate preparation through foundational competencies in Spark SQL, PySpark transformations, schema enforcement, data cleaning and reliable data processing.

We will continue prioritizing engineering fundamentals rather than memorizing examination questions.

## **1.4 Canonical roadmap verification — important correction**

I recovered the actual **Databricks Data Engineering Master Roadmap v2.0, dated December 19, 2026**.

The original roadmap and our subsequent teaching sequence have diverged. The canonical roadmap specifies:

| Lesson | Original canonical title                                      |
| ------ | ------------------------------------------------------------- |
| 19     | Catalyst Optimizer, Logical Plans & Physical Execution Plans  |
| 20     | Spark UI, Execution Metrics & Distributed Query Diagnostics   |
| 21     | Python Fundamentals for Data Engineering                      |
| 22     | DataFrame API, Schemas, Data Types & Type Coercion            |
| 23     | DataFrame Transformations, Filtering, Casting & Null Handling |
| 24     | String, Numeric, Date & Timestamp Functions                   |

The original Phase 04 begins at Lesson 21, not Lesson 19.&#x20;

databricks-data-engineering-master-roadmap.md

databricks-data-engineering-master-roadmap.md



However, our actual Lessons 17 and 18 have already covered Catalyst, execution plans and distributed query diagnostics.

To avoid unnecessarily repeating those lessons, I will follow your explicitly requested Phase 04 progression today, covering the requested DataFrame programming fundamentals under our established Lesson 19 sequence.

The original roadmap remains unchanged. Its numbering needs to be reconciled with our actual teaching sequence before we can call the revised lesson titles canonical.

# **2. DataFrame fundamentals and relational programming**

## **2.1 What is a DataFrame?**

A Spark DataFrame is a distributed dataset organized into named, typed columns, together with a logical representation of the computation that produces it.

A useful conceptual model is:

\\[ DataFrame=(Schema,LogicalPlan) \\]

It is not simply a Python list containing records, nor is it necessarily a fully materialized table in memory.

Consider:

```python
from pyspark.sql import functions as F

result = (
    transactions
    .filter(F.col("currency") == "SGD")
    .select("transaction_id", "amount")
)
```

This constructs a new DataFrame representing a computation.

Conceptually:

```plaintext
Project [transaction_id, amount]
    │
Filter [currency = SGD]
    │
Scan [transactions]
```

Spark can analyze and optimize this representation before executing it.

## **2.2 Relational algebra foundations**

DataFrame transformations correspond closely to relational algebra.

| Operation             | Mathematical notation  | DataFrame API                |
| --------------------- | ---------------------- | ---------------------------- |
| Selection             | \\(\sigma_p(R)\\)      | `filter`, `where`            |
| Projection            | \\(\pi_A(R)\\)         | `select`                     |
| Rename                | \\(\rho(R)\\)          | `alias`, `withColumnRenamed` |
| Extended projection   | \\(\pi\_{A,f(B)}(R)\\) | `withColumn`                 |
| Join                  | \\(R\bowtie S\\)       | `join`                       |
| Grouping              | \\(\gamma(R)\\)        | `groupBy().agg()`            |
| Union                 | \\(R\cup S\\)          | `union`, `unionByName`       |
| Sorting               | \\(\tau_A(R)\\)        | `orderBy`                    |
| Duplicate elimination | \\(\delta(R)\\)        | `distinct`, `dropDuplicates` |

Spark SQL generally uses bag or multiset semantics rather than pure mathematical set semantics.

Duplicate records are retained unless explicitly removed.

## **2.3 DataFrame versus other programming abstractions**

| Characteristic    | Python list         | Pandas DataFrame                        | Spark DataFrame                   |
| ----------------- | ------------------- | --------------------------------------- | --------------------------------- |
| Typical execution | Local process       | Local process                           | Distributed                       |
| Schema            | Implicit            | Column dtypes                           | Explicit or inferred Spark schema |
| Evaluation        | Generally eager     | Generally eager                         | Primarily lazy                    |
| Query optimizer   | No                  | Limited operation-specific optimization | Catalyst                          |
| Data partitioning | Manual              | Usually local                           | Distributed                       |
| Fault recovery    | Application-defined | Application-defined                     | Lineage and task recovery         |
| Suitable workload | Small local objects | Local analytics                         | Distributed structured processing |

Spark's advantage is not that every individual operation is faster. Its advantage is that computation can be optimized and distributed across larger workloads.

## **2.4 DataFrame immutability**

```python
original = spark.createDataFrame(
    [(1, 100), (2, 200)],
    ["id", "amount"]
)

modified = original.withColumn(
    "amount",
    F.col("amount") * 2
)
```

The original DataFrame is not modified.

**original**

| id | amount |
| -- | ------ |
| 1  | 100    |
| 2  | 200    |

**modified**

| id | amount |
| -- | ------ |
| 1  | 200    |
| 2  | 400    |

Immutability enables lineage construction and makes it easier to reason about transformation dependencies.

It does not guarantee that repeated execution against a changing external data source will always produce identical results.

## **2.5 Transformations versus actions**

| Transformations   | Actions or materializing operations |
| ----------------- | ----------------------------------- |
| `select()`        | `collect()`                         |
| `filter()`        | `count()`                           |
| `withColumn()`    | `show()`                            |
| `drop()`          | `take()`                            |
| `join()`          | `first()`                           |
| `groupBy().agg()` | `write.save()`                      |
| `repartition()`   | `write.saveAsTable()`               |
| `orderBy()`       | `toPandas()`                        |

Transformations primarily construct plans. Actions request results or materialize output.

Schema inference, metadata discovery and certain analysis operations can perform work before an explicit action, so lazy evaluation should not be interpreted as a guarantee that every transformation call performs zero work.

## **2.6 SparkSession**

`SparkSession` is the principal entry point for structured Spark programming.

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .appName("Banking-Lesson19")
    .getOrCreate()
)
```

In Databricks notebooks, an appropriate `spark` session is normally provided automatically.

Responsibilities include DataFrame construction, SQL execution, table access, reader and writer interfaces, configuration and session-level catalog state.

# **3. Engineering problem — converting raw banking data into typed records**

Our original transaction fixtures contain ten source fields.

| Field            | Raw representation | Meaning                 |
| ---------------- | ------------------ | ----------------------- |
| `transaction_id` | String             | Transaction identity    |
| `account_id`     | String             | Account identity        |
| `amount`         | String             | Unsigned decimal amount |
| `currency`       | String             | Currency code           |
| `direction`      | String             | CREDIT or DEBIT         |
| `event_at`       | String             | Source event timestamp  |
| `posted_at`      | String             | Posting timestamp       |
| `operation`      | String             | Source operation        |
| `source_version` | Integer            | Source record version   |
| `status`         | String             | Transaction status      |

The transformation objective is to produce a typed transaction representation suitable for downstream financial reconciliation.

Illustrative transaction transformation, not an additional source fixture.

The core financial invariant is:

\\[ SignedAmount= \begin{cases} Amount & Direction=CREDIT\\\ -Amount & Direction=DEBIT \end{cases} \\]

An invalid direction must be rejected rather than automatically interpreted as a debit.

The reconciliation grain remains:

\\[ (BusinessDate,Currency) \\]

This preserves the monetary and temporal contracts established in M01.

# **4. Spark SQL and DataFrame internal architecture**

## **4.1 From Python code to distributed execution**

PySpark is a Python interface to Spark's distributed execution capabilities. Ordinary DataFrame expressions do not require Python to process every individual record.

Classic PySpark communicates with JVM-backed Spark objects through its Python-to-JVM interface.

Spark Connect separates the client from the server and communicates structured plans through a remote protocol.

The public DataFrame API is broadly similar, but low-level JVM access, RDD operations and runtime configuration capabilities can differ.

## **4.2 SQL and DataFrame execution convergence**

Consider these two implementations.

**SQL:**

```sql
SELECT transaction_id, amount
FROM transactions
WHERE currency = 'SGD';
```

**PySpark:**

```python
transactions.filter(
    F.col("currency") == "SGD"
).select(
    "transaction_id",
    "amount"
)
```

Both can produce equivalent relational plans.

SQL is parsed into a logical plan. DataFrame operations construct logical plans programmatically.

Equivalent expressions may converge to equivalent optimized plans, although expression IDs, aliases, configuration and construction details can produce differences.

There is no general rule that SQL is faster than PySpark DataFrame code or vice versa.

## **4.3 Column objects are expressions**

Consider:

```python
amount = F.col("amount")
```

The variable `amount` is not a Python number and does not contain the amount values from every row.

It represents a Spark column expression.

```python
expression = F.col("amount") * F.lit(2)
```

Conceptually:

Catalyst can inspect the expression tree, determine its input and output types, simplify eligible expressions and generate an appropriate execution strategy.

## **4.4 Why built-in expressions matter**

Compare:

```python
df.withColumn(
    "double_amount",
    F.col("amount") * 2
)
```

with:

```python
from pyspark.sql.functions import udf
from pyspark.sql.types import LongType

@udf(LongType())
def double_amount(value):
    return value * 2 if value is not None else None

df.withColumn(
    "double_amount",
    double_amount("amount")
)
```

The first operation exposes its arithmetic semantics directly to Catalyst.

The second introduces a Python UDF execution boundary. Spark generally cannot inspect arbitrary Python function bodies to perform the same expression-level optimization.

Python UDFs may also introduce serialization and interprocess communication costs.

For standard financial arithmetic, date conversion, string manipulation and conditional logic, prefer built-in expressions.

## **4.5 Expression resolution**

Consider:

```python
df.select(
    F.col("amount").alias("transaction_amount")
)
```

Before resolution, `amount` can be represented as an unresolved attribute.

The Analyzer determines which input attribute it references, its data type, nullability and expression identity.

```plaintext
UnresolvedAttribute("amount")
             │
             ▼
Analyzer resolves against child output
             │
             ▼
AttributeReference(
    name = amount,
    type = DecimalType(20,4),
    nullable = true,
    expressionId = ...
)
```

Expression IDs distinguish attributes that have the same display name.

This becomes especially important after joins.

```python
t = transactions.alias("t")
a = accounts.alias("a")

joined = t.join(
    a,
    F.col("t.account_id") == F.col("a.account_id")
)

result = joined.select(
    F.col("t.account_id"),
    F.col("t.amount")
)
```

Qualified column references eliminate ambiguity between similarly named attributes.

## **4.6 Execution sequence**

Execution engineOptimizerAnalyzerSpark SQL interfacePython applicationExecution engineOptimizerAnalyzerSpark SQL interfacePython applicationConstruct DataFrame expressionsBuild logical planRequest collect or writeResolve attributes and typesAnalyzed planOptimize logical planOptimized planPrepare and execute physical planReturn result or completion

This is a conceptual lifecycle. Some analysis and validation may occur before an action depending on the API and execution mode.

# **5. Schema engineering and Spark SQL data types**

## **5.1 What is a schema?**

A schema describes the structure and logical types of a dataset.

A Spark schema is normally represented using `StructType`, containing a sequence of `StructField` objects.

\\[ Schema=[Field_1,Field_2,\ldots,Field_n] \\]

Each field includes:

\\[ Field=(Name,DataType,Nullable,Metadata) \\]

Example:

```python
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    DecimalType,
    LongType,
    TimestampType,
    DateType
)

schema = StructType([
    StructField(
        "transaction_id",
        StringType(),
        False
    ),
    StructField(
        "amount",
        DecimalType(20, 4),
        False
    ),
    StructField(
        "currency",
        StringType(),
        False
    )
])
```

The third argument describes whether the field is nullable.

Nullability metadata should not be treated as a universal substitute for data-quality enforcement. Readers, constructors, execution modes and table constraints have different enforcement behavior.

## **5.2 Primitive data types**

| Spark type         | Typical value         | Engineering use                        |
| ------------------ | --------------------- | -------------------------------------- |
| `BooleanType`      | `True`                | Flags                                  |
| `ByteType`         | `127`                 | Small signed integers                  |
| `ShortType`        | `32767`               | Compact integers                       |
| `IntegerType`      | `2147483647`          | Standard 32-bit integers               |
| `LongType`         | `9223372036854775807` | Large counters and identifiers         |
| `FloatType`        | `1.25`                | Approximate numeric values             |
| `DoubleType`       | `1.25`                | Scientific or approximate calculations |
| `DecimalType(p,s)` | `125.4500`            | Exact decimal arithmetic               |
| `StringType`       | `"SGD"`               | Text and business identifiers          |
| `BinaryType`       | Byte sequence         | Binary payloads                        |
| `DateType`         | `2026-12-25`          | Calendar date                          |
| `TimestampType`    | Timestamp instant     | Event and posting time                 |
| `TimestampNTZType` | Local date-time       | Wall-clock values without timezone     |
| `NullType`         | `NULL`                | Untyped null expression                |

## **5.3 Integer ranges**

For a signed integer with \\(n\\) bits:

\\[ Minimum=-2^{n-1} \\]

\\[ Maximum=2^{n-1}-1 \\]

| Type    | Bits | Minimum                    | Maximum                   |
| ------- | ---- | -------------------------- | ------------------------- |
| Byte    | 8    | -128                       | 127                       |
| Short   | 16   | -32,768                    | 32,767                    |
| Integer | 32   | -2,147,483,648             | 2,147,483,647             |
| Long    | 64   | -9,223,372,036,854,775,808 | 9,223,372,036,854,775,807 |

For transaction counts, source sequence numbers and large-scale event counters, `LongType` is usually preferable to `IntegerType`.

Business identifiers such as account numbers should often remain strings, even when they contain only digits. Numeric conversion can destroy leading zeros.

## **5.4 Complex data types**

Spark supports nested relational structures.

Example:

```python
from pyspark.sql.types import ArrayType, MapType

nested_schema = StructType([
    StructField("transaction_id", StringType()),
    StructField(
        "line_items",
        ArrayType(
            StructType([
                StructField("product_id", StringType()),
                StructField("amount", DecimalType(20, 4))
            ])
        )
    ),
    StructField(
        "attributes",
        MapType(StringType(), StringType())
    )
])
```

Complex data types will receive deeper treatment later in the transformation phase.

## **5.5 Decimal precision and scale**

For:

```python
DecimalType(20, 4)
```

- Precision \\(p=20\\): maximum total decimal digits.
- Scale \\(s=4\\): digits after the decimal point.
- Integer capacity \\(p-s=16\\): digits before the decimal point.

DECIMAL(20,4)

Maximum positive representable value:

\\[ 10^{p-s}-10^{-s} \\]

For `DECIMAL(20,4)`:

```plaintext
9,999,999,999,999,999.9999
```

Spark SQL supports decimal precision up to 38 digits.

### **Decimal precision and scale calculator**

Precision20

Scale4

Data type

## **DECIMAL(20,4)**

Integer digits

## **16**

Maximum positive value

9,999,999,999,999,999.9999

Smallest positive increment

0.0001

## **5.6 Floating-point versus decimal arithmetic**

Binary floating-point cannot represent every finite decimal fraction exactly.

```python
print(0.1 + 0.2)
```

Typical Python output:

```plaintext
0.30000000000000004
```

Using decimal arithmetic:

```python
from decimal import Decimal

print(
    Decimal("0.1") + Decimal("0.2")
)
```

Output:

```plaintext
0.3
```

For banking amounts, use decimal values constructed from strings or other exact representations.

Avoid:

```python
Decimal(0.1)
```

This converts the already approximated binary floating-point value.

Prefer:

```python
Decimal("0.1")
```

## **5.7 Decimal arithmetic result types**

Before maximum-precision adjustments, conventional Spark decimal arithmetic uses formulas such as the following.

Given:

\\[ D_1=Decimal(p_1,s_1) \\]

\\[ D_2=Decimal(p_2,s_2) \\]

| Operation            | Result precision                            | Result scale                |
| -------------------- | ------------------------------------------- | --------------------------- |
| Addition/subtraction | \\(\max(p_1-s_1,p_2-s_2)+\max(s_1,s_2)+1\\) | \\(\max(s_1,s_2)\\)         |
| Multiplication       | \\(p_1+p_2+1\\)                             | \\(s_1+s_2\\)               |
| Division             | \\(p_1-s_1+s_2+s_r\\)                       | \\(s_r=\max(6,s_1+p_2+1)\\) |

Example:

```plaintext
DECIMAL(20,4) × DECIMAL(12,8)
```

Before precision adjustment:

\\[ p=20+12+1=33 \\]

\\[ s=4+8=12 \\]

Result:

```plaintext
DECIMAL(33,12)
```

This is particularly relevant for foreign-exchange calculations.

If the calculated precision exceeds 38, Spark applies precision and scale adjustment rules that depend on the operation and configuration.

Do not assume all intermediate decimal calculations preserve the original scale.

## **5.8 Decimal aggregation**

For a conventional Spark SQL `SUM` over `DECIMAL(p,s)`, the result generally uses:

\\[ Decimal(\min(38,p+10),s) \\]

Therefore:

```plaintext
SUM(DECIMAL(20,4))
    → DECIMAL(30,4)
```

This provides additional integer capacity for aggregation.

However, sufficiently large totals can still overflow.

The output type should be explicitly checked before publishing a Gold reconciliation table.

## **5.9 Schema inference versus explicit schemas**

Schema inference:

```python
df = spark.read.json(path)
```

Explicit schema:

```python
df = (
    spark.read
    .schema(raw_schema)
    .json(path)
)
```

| Characteristic            | Inferred schema | Explicit schema |
| ------------------------- | --------------- | --------------- |
| Development convenience   | High            | Moderate        |
| Predictability            | Data-dependent  | High            |
| Additional inference work | Often required  | Usually avoided |
| Type drift risk           | Higher          | Lower           |
| Financial data contracts  | Weak            | Stronger        |
| Production ingestion      | Use cautiously  | Preferred       |

For our banking workload, `amount` must initially remain a string so that invalid values and excessive decimal scale can be detected before casting.

Casting directly into a decimal can round excess fractional digits. That may conceal a source-contract violation.

## **5.10 Schema evolution versus schema enforcement**

Schema enforcement determines whether incoming data conforms to an expected structure.

Schema evolution determines whether the expected structure is permitted to change.

These are different concerns.

For example, a new optional `channel` field may be an approved schema evolution. A change from decimal monetary amounts to arbitrary floating-point values should not be accepted automatically.

Delta Lake table enforcement and evolution will be studied in Phase 05.

# **6. PySpark DataFrame programming APIs**

## **6.1 DataFrame construction**

### **From Python tuples**

```python
data = [
    ("T001", "SGD", 100),
    ("T002", "USD", 200)
]

df = spark.createDataFrame(
    data,
    ["transaction_id", "currency", "amount"]
)
```

Spark infers the types from the supplied values.

### **From explicit decimal values**

```python
from decimal import Decimal

schema = StructType([
    StructField("transaction_id", StringType(), False),
    StructField("currency", StringType(), False),
    StructField("amount", DecimalType(20, 4), False)
])

data = [
    ("T001", "SGD", Decimal("100.2500")),
    ("T002", "USD", Decimal("200.7500"))
]

df = spark.createDataFrame(data, schema)
```

### **From a distributed range**

```python
numbers = spark.range(
    start=0,
    end=1_000_000,
    step=1,
    numPartitions=8
)
```

Unlike constructing a million-element Python list, `spark.range()` allows Spark to generate the numeric dataset through its execution engine.

### **From a governed table**

```python
df = spark.table(
    "workspace.banking_silver.transactions"
)
```

### **From a file**

```python
df = (
    spark.read
    .schema(raw_schema)
    .json(source_path)
)
```

Use `createDataFrame()` with local collections for small fixtures, reference data and testing—not for loading large production datasets through the driver.

## **6.2 Inspecting a DataFrame**

```python
df.printSchema()

print(df.columns)
print(df.dtypes)
print(df.schema.json())

df.show(10, truncate=False)
df.explain("formatted")
```

| API             | Purpose                          |
| --------------- | -------------------------------- |
| `printSchema()` | Display nested schema            |
| `columns`       | Column names                     |
| `dtypes`        | Name/type pairs                  |
| `schema`        | Structured schema object         |
| `show()`        | Execute and display limited rows |
| `explain()`     | Inspect execution plans          |

Avoid exposing real customer data through unrestricted notebook displays or diagnostic logs.

## **6.3&#x20;**`col()`**&#x20;and&#x20;**`lit()`

`col()` constructs a column reference.

`lit()` constructs a literal expression.

```python
df.select(
    F.col("transaction_id"),
    F.col("amount"),
    F.lit("BANKING").alias("source_system")
)
```

The difference matters when functions interpret string arguments as column names.

```python
F.col("currency") == F.lit("SGD")
```

Here, `currency` is an attribute and `SGD` is a constant.

In ordinary Column comparisons, PySpark also supports Python literal values:

```python
F.col("currency") == "SGD"
```

## **6.4&#x20;**`select()`

`select()` constructs a projection.

```python
selected = df.select(
    "transaction_id",
    "currency",
    "amount"
)
```

SQL equivalent:

```sql
SELECT transaction_id, currency, amount
FROM transactions;
```

Expressions are also supported:

```python
selected = df.select(
    "transaction_id",
    F.col("amount").cast("decimal(20,4)").alias("amount"),
    F.upper("currency").alias("currency")
)
```

A projection can select existing attributes, compute derived attributes, reorder columns and rename outputs.

## **6.5&#x20;**`selectExpr()`

`selectExpr()` accepts SQL expression strings.

```python
result = df.selectExpr(
    "transaction_id",
    "CAST(amount AS DECIMAL(20,4)) AS amount",
    "UPPER(currency) AS currency",
    "'BANKING' AS source_system"
)
```

It is equivalent in intent to constructing the corresponding Column expressions.

Use it when SQL syntax makes a complex expression more readable.

Do not concatenate untrusted user input into expression strings.

## **6.6&#x20;**`alias()`

Column alias:

```python
df.select(
    F.col("amount").alias("transaction_amount")
)
```

DataFrame alias:

```python
transactions.alias("t")
```

These serve different purposes.

| Alias type          | Effect                               |
| ------------------- | ------------------------------------ |
| Column alias        | Names an output expression           |
| DataFrame alias     | Qualifies a relation                 |
| SQL table alias     | Qualifies a relation                 |
| `withColumnRenamed` | Renames an existing DataFrame column |

## **6.7&#x20;**`withColumn()`

Add a column:

```python
df = df.withColumn(
    "source_system",
    F.lit("BANKING")
)
```

Replace an existing column:

```python
df = df.withColumn(
    "amount",
    F.col("amount").cast("decimal(20,4)")
)
```

Compute a conditional value:

```python
df = df.withColumn(
    "signed_amount",
    F.when(
        F.col("direction") == "CREDIT",
        F.col("amount")
    ).when(
        F.col("direction") == "DEBIT",
        -F.col("amount")
    )
)
```

Without an `otherwise()` branch, unmatched cases return null. For this financial transformation, that is safer than treating every unexpected direction as a debit, although explicit validation is still required.

## **6.8&#x20;**`withColumns()`

For multiple independent derived columns:

```python
df = df.withColumns({
    "normalized_currency": F.upper(
        F.trim("currency")
    ),
    "amount_decimal": F.col("amount").cast(
        "decimal(20,4)"
    ),
    "source_system": F.lit("BANKING")
})
```

Do not assume a new expression can reference another newly created sibling expression in the same call. Use separate projections for dependent calculations.

## **6.9 Repeated&#x20;**`withColumn()`**&#x20;and plan growth**

An anti-pattern:

```python
for i in range(100):
    df = df.withColumn(
        f"feature_{i}",
        F.col("amount") + i
    )
```

Each call can introduce another logical projection.

```plaintext
Project feature_99
  Project feature_98
    Project feature_97
      ...
        Project feature_0
          Scan
```

Although Catalyst can collapse eligible projections, constructing and analyzing unnecessarily deep plans has a cost.

Prefer:

```python
df = df.select(
    "*",
    *[
        (F.col("amount") + i).alias(f"feature_{i}")
        for i in range(100)
    ]
)
```

The Python loop here constructs expressions. It does not iterate through the distributed transaction records.

## **6.10&#x20;**`drop()`

```python
df = df.drop(
    "operation",
    "source_version"
)
```

`drop()` returns a DataFrame without the specified columns.

In financial systems, do not discard lineage fields before determining whether they are required for audit, CDC processing or recovery.

A business projection can omit fields while the governed source retains them.

## **6.11&#x20;**`filter()`**&#x20;and&#x20;**`where()`

These APIs are aliases for the same general filtering operation.

```python
df.filter(
    F.col("currency") == "SGD"
)
```

```python
df.where(
    F.col("currency") == "SGD"
)
```

SQL expression form:

```python
df.filter(
    "currency = 'SGD' AND status = 'POSTED'"
)
```

Column expression form:

```python
df.filter(
    (F.col("currency") == "SGD")
    & (F.col("status") == "POSTED")
)
```

Use parentheses around comparisons.

Python's `and`, `or` and `not` are not the correct operators for combining Spark Column expressions.

Use:

| Logical operation | PySpark operator |
| ----------------- | ---------------- |
| AND               | `&`              |
| OR                | `\\|`            |
| NOT               | `~`              |

## **6.12&#x20;**`expr()`

`expr()` parses a SQL expression into a Column.

```python
signed = F.expr("""
    CASE
        WHEN direction = 'CREDIT' THEN amount_decimal
        WHEN direction = 'DEBIT' THEN -amount_decimal
        ELSE NULL
    END
""")
```

Use it with other DataFrame APIs:

```python
df.withColumn("signed_amount", signed)
```

This provides a convenient bridge between SQL expression syntax and programmatic DataFrame construction.

## **6.13 Conditional expressions**

```python
classification = (
    F.when(
        F.col("amount_decimal") >= 100000,
        F.lit("HIGH")
    )
    .when(
        F.col("amount_decimal") >= 10000,
        F.lit("MEDIUM")
    )
    .otherwise(F.lit("STANDARD"))
)
```

Equivalent SQL:

```sql
CASE
    WHEN amount_decimal >= 100000 THEN 'HIGH'
    WHEN amount_decimal >= 10000 THEN 'MEDIUM'
    ELSE 'STANDARD'
END
```

Order matters. The first matching condition determines the result.

## **6.14 SQL temporary views**

```python
df.createOrReplaceTempView(
    "lesson19_transactions"
)
```

Query the view:

```python
result = spark.sql("""
    SELECT
        transaction_id,
        currency,
        amount
    FROM lesson19_transactions
    WHERE currency = 'SGD'
""")
```

A temporary view registers a relational definition in session scope. It does not necessarily materialize or persist the underlying data.

| Object                | Typical scope                      | Persistent storage |
| --------------------- | ---------------------------------- | ------------------ |
| Local temporary view  | Spark session                      | No                 |
| Global temporary view | Spark application, where supported | No                 |
| Permanent SQL view    | Catalog                            | Definition         |
| Managed Delta table   | Catalog                            | Data and metadata  |

Temporary views are particularly useful for comparing SQL and DataFrame implementations during development.

# **7. Type coercion, ANSI semantics, nulls and temporal correctness**

These topics are among the most important aspects of production data engineering. A transformation can execute successfully, produce plausible results and still be financially incorrect because of implicit conversion, rounding or timezone behavior.

## **7.1 Explicit casting**

Explicit casting converts an expression to a requested data type.

```python
df.select(
    F.col("source_version").cast("long"),
    F.col("amount").cast("decimal(20,4)"),
    F.col("posted_at").cast("timestamp")
)
```

SQL equivalent:

```sql
SELECT
    CAST(source_version AS BIGINT),
    CAST(amount AS DECIMAL(20,4)),
    CAST(posted_at AS TIMESTAMP)
FROM transactions;
```

A cast is not necessarily a lossless operation.

| Conversion         | Possible consequence            |
| ------------------ | ------------------------------- |
| Long → Integer     | Overflow                        |
| Decimal → Integer  | Fractional part lost            |
| Decimal → Double   | Approximation                   |
| String → Decimal   | Parsing failure or rounding     |
| Timestamp → Date   | Time information lost           |
| String → Timestamp | Parsing and timezone dependency |
| Integer → String   | Formatting changes              |

## **7.2 Implicit type coercion**

Catalyst can insert conversions to make expression operands compatible.

Consider:

```sql
SELECT 100 + CAST(2.5 AS DOUBLE);
```

Conceptually:

```plaintext
Add
├── Cast(100 AS DOUBLE)
└── DoubleLiteral(2.5)
```

The resulting expression uses a compatible numeric type.

A simplified numeric widening model is:

The exact common type depends on operand types, expression context, ANSI mode and Spark version.

Decimal arithmetic has specialized precision and scale rules rather than simply following a primitive numeric hierarchy.

## **7.3 ANSI SQL mode**

Spark SQL supports ANSI-oriented behavior through configuration such as:

```python
spark.conf.set(
    "spark.sql.ansi.enabled",
    "true"
)
```

Inspect the actual setting:

```python
print(
    spark.conf.get("spark.sql.ansi.enabled")
)
```

Defaults differ across Spark versions and environments. Managed Databricks compute may restrict configuration changes.

Typical behavior:

| Operation                      | ANSI-oriented behavior | Legacy behavior may include |
| ------------------------------ | ---------------------- | --------------------------- |
| Invalid string-to-integer cast | Error                  | Null                        |
| Integer arithmetic overflow    | Error                  | Wraparound                  |
| Decimal overflow               | Error                  | Null                        |
| Division by zero               | Error                  | Null                        |
| Invalid implicit conversion    | Error                  | More permissive coercion    |

The exact behavior is operation-dependent.

For financial pipelines, explicit validation and ANSI-oriented execution are generally preferable to silent numeric corruption.

## **7.4&#x20;**`CAST`**&#x20;versus&#x20;**`TRY_CAST`

```sql
SELECT CAST('invalid' AS INT);
```

Under ANSI mode, this normally fails.

```sql
SELECT TRY_CAST('invalid' AS INT);
```

This returns null for an invalid value in a supported cast combination.

Use tolerant conversion to identify invalid records:

```python
validated = df.withColumn(
    "amount_decimal",
    F.expr(
        "try_cast(amount AS DECIMAL(20,4))"
    )
)
```

Then:

```python
invalid = validated.filter(
    F.col("amount_decimal").isNull()
)

valid = validated.filter(
    F.col("amount_decimal").isNotNull()
)
```

`TRY_CAST` is not a complete validation system. It can still accept values that violate business rules, including values that are rounded during conversion.

For example, our banking contract permits at most four fractional digits.

```python
valid_format = F.col("amount").rlike(
    r"^[0-9]{1,16}(\.[0-9]{1,4})?$"
)
```

Validate the source representation before casting.

## **7.5 Division by zero**

```sql
SELECT 100 / 0;
```

This can fail under ANSI execution.

A tolerant expression:

```sql
SELECT TRY_DIVIDE(100, 0);
```

A null result may be appropriate for an undefined ratio. It should not automatically be replaced with zero.

For example, an account with no historical balance does not necessarily have a zero-percent return. The return may be undefined.

## **7.6 SQL three-valued logic**

SQL predicates can evaluate to:

- TRUE
- FALSE
- UNKNOWN, represented by null

### **AND truth table**

| AND     | TRUE    | FALSE | UNKNOWN |
| ------- | ------- | ----- | ------- |
| TRUE    | TRUE    | FALSE | UNKNOWN |
| FALSE   | FALSE   | FALSE | FALSE   |
| UNKNOWN | UNKNOWN | FALSE | UNKNOWN |

### **OR truth table**

| OR      | TRUE | FALSE   | UNKNOWN |
| ------- | ---- | ------- | ------- |
| TRUE    | TRUE | TRUE    | TRUE    |
| FALSE   | TRUE | FALSE   | UNKNOWN |
| UNKNOWN | TRUE | UNKNOWN | UNKNOWN |

### **NOT truth table**

| Input   | NOT     |
| ------- | ------- |
| TRUE    | FALSE   |
| FALSE   | TRUE    |
| UNKNOWN | UNKNOWN |

## **7.7 Interactive three-valued logic demonstration**

### **SQL predicate evaluator**

Predicate A

TRUE

FALSE

UNKNOWN

Predicate B

TRUE

FALSE

UNKNOWN

| A AND B       | FALSE        |
| ------------- | ------------ |
| A OR B        | UNKNOWN      |
| NOT A         | UNKNOWN      |
| WHERE A AND B | Row excluded |

A SQL filter retains only rows whose predicate evaluates to TRUE.

## **7.8 Null filtering**

Incorrect:

```python
df.filter(
    F.col("account_id") == None
)
```

Correct:

```python
df.filter(
    F.col("account_id").isNull()
)
```

Non-null filtering:

```python
df.filter(
    F.col("account_id").isNotNull()
)
```

SQL:

```sql
WHERE account_id IS NULL
```

Ordinary equality involving null generally returns UNKNOWN.

## **7.9 Null-safe equality**

Spark SQL supports the null-safe equality operator:

```sql
a <=> b
```

PySpark equivalent:

```python
F.col("a").eqNullSafe(F.col("b"))
```

| A    | B    | Ordinary equality | Null-safe equality |
| ---- | ---- | ----------------- | ------------------ |
| 10   | 10   | TRUE              | TRUE               |
| 10   | 20   | FALSE             | FALSE              |
| 10   | NULL | UNKNOWN           | FALSE              |
| NULL | 10   | UNKNOWN           | FALSE              |
| NULL | NULL | UNKNOWN           | TRUE               |

This is particularly useful when comparing old and new nullable values during CDC processing.

However, null-safe equality should not automatically be used for every business join. Matching all null account IDs to one another could create unintended many-to-many relationships.

## **7.10 Null propagation**

Many ordinary expressions propagate null:

```sql
SELECT NULL + 100;
```

Result:

```plaintext
NULL
```

```sql
SELECT CONCAT('BANK-', NULL);
```

Result:

```plaintext
NULL
```

But not all functions behave identically. Some explicitly ignore nulls or provide replacement behavior.

## **7.11&#x20;**`COALESCE`

```python
df.withColumn(
    "description",
    F.coalesce(
        "description",
        F.lit("UNSPECIFIED")
    )
)
```

Returns the first non-null expression.

SQL equivalent:

```sql
COALESCE(description, 'UNSPECIFIED')
```

Do not confuse this with:

```python
df.coalesce(4)
```

The first is a scalar expression for null handling. The second changes DataFrame partitioning.

## **7.12&#x20;**`fillna()`**&#x20;and&#x20;**`dropna()`

```python
df.fillna({
    "description": "UNSPECIFIED"
})
```

```python
df.dropna(
    subset=["transaction_id", "account_id"]
)
```

These are convenient APIs, but they can hide data-quality problems if used without auditing.

For banking records, prefer explicitly identifying invalid records and routing them to quarantine instead of silently dropping them.

## **7.13 Aggregate null semantics**

Consider:

| id | amount |
| -- | ------ |
| 1  | 100    |
| 2  | NULL   |
| 3  | 200    |
| 4  | NULL   |

| Expression      | Result |
| --------------- | ------ |
| `COUNT(*)`      | 4      |
| `COUNT(amount)` | 2      |
| `SUM(amount)`   | 300    |
| `AVG(amount)`   | 150    |
| `MIN(amount)`   | 100    |
| `MAX(amount)`   | 200    |

The average is:

\\[ AVG=\frac{100+200}{2}=150 \\]

It is not:

\\[ \frac{100+0+200+0}{4}=75 \\]

Replacing missing values with zero changes the business meaning.

A financial reconciliation pipeline should validate monetary completeness before aggregation.

## **7.14 NULL versus NaN**

`NULL` represents a missing or unknown value.

`NaN` is a special floating-point value representing an undefined numeric result.

They are distinct.

```python
F.col("value").isNull()
```

```python
F.isnan("value")
```

Spark SQL has specific NaN comparison and grouping semantics that differ from ordinary Python floating-point expectations.

For monetary columns, using validated decimal representations avoids many of these issues.

## **7.15 Date and timestamp types**

| Type               | Represents                                                      |
| ------------------ | --------------------------------------------------------------- |
| `DateType`         | Calendar date without time                                      |
| `TimestampType`    | Timestamp instant, interpreted/displayed using session timezone |
| `TimestampNTZType` | Local date-time without timezone interpretation                 |
| String             | Unparsed temporal representation                                |

A timestamp instant and a business date are not interchangeable.

## **7.16 Session timezone**

Set the session timezone explicitly for reproducible processing:

```python
spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)
```

A timestamp string containing an explicit offset can identify an instant independently of the session timezone.

A timestamp string without an offset may be interpreted using the session timezone, depending on its type and parsing operation.

Our banking fixture contract requires timezone-aware source timestamps.

## **7.17 Singapore banking business date**

Singapore uses UTC+08:00.

For a UTC timestamp:

\\[ T\_{SG}=T\_{UTC}+8\ hours \\]

The business date is the calendar date after converting the instant into the business timezone.

| UTC timestamp   | Singapore timestamp | Business date |
| --------------- | ------------------- | ------------- |
| Dec 25 15:59:59 | Dec 25 23:59:59     | Dec 25        |
| Dec 25 16:00:00 | Dec 26 00:00:00     | Dec 26        |
| Dec 25 23:00:00 | Dec 26 07:00:00     | Dec 26        |
| Dec 26 00:00:00 | Dec 26 08:00:00     | Dec 26        |

PySpark implementation, assuming UTC session timezone and an already parsed instant:

```python
df = df.withColumn(
    "business_date",
    F.to_date(
        F.from_utc_timestamp(
            F.col("posted_timestamp"),
            "Asia/Singapore"
        )
    )
)
```

Avoid applying timezone conversion twice to the same value.

## **7.18 Interactive business-date conversion**

### **Banking business-date calculator**

Source date: December 25, 2026 · UTC

UTC hour16

UTC minute00

Singapore local time

# **00:00**

Business date

# **Dec 26, 2026**

This calculation uses Singapore's UTC+08:00 offset. Other business timezones may require daylight-saving transition rules.

## **7.19 Deterministic transformations**

A deterministic transformation produces the same result for the same inputs and relevant execution context.

| Expression                      | Determinism considerations                  |
| ------------------------------- | ------------------------------------------- |
| `amount * 2`                    | Deterministic                               |
| `upper(currency)`               | Deterministic for a fixed runtime semantics |
| `sha2(transaction_id, 256)`     | Deterministic                               |
| `current_timestamp()`           | Query-time dependent                        |
| `rand()`                        | Randomness dependent                        |
| `uuid()`                        | Generates non-reproducible identifiers      |
| `monotonically_increasing_id()` | Partition-dependent                         |
| `first()` after shuffle         | Can be order-dependent                      |
| `collect_list()`                | Result order may vary after shuffle         |

For production pipelines, supply an explicit processing timestamp when reproducibility is required.

```python
processing_timestamp = "2026-12-30T00:00:00Z"

df = df.withColumn(
    "processing_timestamp",
    F.to_timestamp(
        F.lit(processing_timestamp)
    )
)
```

For transaction identity, use stable source identifiers rather than generated partition-dependent IDs.

# **8. Execution-plan forensics and Apache Spark source-code investigation**

## **8.1 Logical plans generated by DataFrame operations**

Consider:

```python
query = (
    transactions
    .filter(F.col("currency") == "SGD")
    .select(
        "transaction_id",
        "currency",
        "signed_amount"
    )
)
```

Illustrative logical plan:

```plaintext
Project
  [transaction_id, currency, signed_amount]
    |
Filter
  [currency = SGD]
    |
Relation
  [transaction_id, account_id, amount, ...]
```

An optimized plan may combine filtering, projection and supported scan pushdown.

## **8.2 Explain modes**

```python
query.explain("simple")
query.explain("extended")
query.explain("formatted")
query.explain("cost")
query.explain("codegen")
```

| Mode        | Main information                               |
| ----------- | ---------------------------------------------- |
| `simple`    | Physical execution plan                        |
| `extended`  | Parsed, analyzed, optimized and physical plans |
| `formatted` | Physical plan outline and operator details     |
| `cost`      | Logical plan and available statistics          |
| `codegen`   | Generated code information where applicable    |

Code generation output depends on the runtime and execution engine. Photon execution should not be assumed to expose the same generated JVM code as conventional Spark.

## **8.3 Predicate pushdown**

Original query:

```python
df.filter(
    F.col("currency") == "SGD"
).select(
    "transaction_id",
    "amount"
)
```

Potential optimization:

**Initial plan**

**Potential optimized plan**

A pushed predicate does not necessarily mean the source can avoid reading all underlying bytes.

For JSON, the source may still need to read and parse each record. Parquet and Delta Lake can provide additional columnar pruning and file-level skipping opportunities.

## **8.4 Projection pruning**

Suppose the original dataset contains ten fields, but the query requires only four.

For 20,000 rows:

\\[ Fields\_{original}=20000\times10=200000 \\]

\\[ Fields\_{required}=20000\times4=80000 \\]

The logical field-count reduction is:

\\[ 1-\frac{80000}{200000}=60\\% \\]

This is a logical work estimate, not automatically a 60% reduction in memory, source bytes or runtime.

## **8.5 Does a transformation require shuffle?**

| Transformation                        | Usually requires shuffle?            |
| ------------------------------------- | ------------------------------------ |
| `select()`                            | No                                   |
| `filter()`                            | No                                   |
| `withColumn()` with scalar expression | No                                   |
| `drop()`                              | No                                   |
| `cast()`                              | No                                   |
| `alias()`                             | No                                   |
| `groupBy().agg()`                     | Often                                |
| `distinct()`                          | Often                                |
| `orderBy()`                           | Often                                |
| `repartition()`                       | Generally yes                        |
| `join()`                              | Depends on strategy and distribution |

A scalar expression can be expensive without requiring a shuffle.

Conversely, a simple-looking aggregation may introduce substantial network and disk activity.

## **8.6 Apache Spark source-code map**

The following is an upstream source-navigation investigation guide. The architectural roles are explained here, but I have not fetched and inspected a specific Spark release's source files during this lesson.

| Source component            | Investigation target               |
| --------------------------- | ---------------------------------- |
| Python `dataframe.py`       | Public DataFrame API               |
| Python `column.py`          | Column expression interface        |
| Python `functions`          | Built-in expression construction   |
| Python `types.py`           | Schema and type representation     |
| `Dataset.scala`             | Structured dataset operations      |
| `Analyzer.scala`            | Attribute and relation resolution  |
| `TypeCoercion.scala`        | Legacy/common type coercion        |
| `AnsiTypeCoercion.scala`    | ANSI-oriented coercion             |
| `DecimalPrecision.scala`    | Decimal expression type adjustment |
| `Cast.scala`                | Type conversion semantics          |
| `nullExpressions.scala`     | Null-related expressions           |
| `datetimeExpressions.scala` | Date and timestamp expressions     |
| `QueryExecution.scala`      | Query planning lifecycle           |

## **8.7 DataFrame implementation investigation**

Official repository:

[Apache Spark PySpark SQL source](https://github.com/apache/spark/tree/master/python/pyspark/sql?utm_source=chatgpt.com)

Investigate the conceptual implementation path of:

```python
df.select(
    F.col("amount") * 2
)
```

```plaintext
Python DataFrame.select
        │
Python Column expression
        │
Classic JVM interface or Connect plan
        │
Spark logical Project
        │
Catalyst expression analysis
        │
Physical Project execution
```

Modern Spark versions may separate public API definitions from classic and Connect implementations.

Use the repository tag corresponding to your installed Spark version.

## **8.8 Catalyst type coercion investigation**

Official source navigation:

- [TypeCoercion.scala](https://github.com/apache/spark/blob/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/analysis/TypeCoercion.scala?utm_source=chatgpt.com)
- [AnsiTypeCoercion.scala](https://github.com/apache/spark/blob/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/analysis/AnsiTypeCoercion.scala?utm_source=chatgpt.com)
- [Cast.scala](https://github.com/apache/spark/blob/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/expressions/Cast.scala?utm_source=chatgpt.com)

Trace the following expressions in a matching Spark checkout:

```sql
SELECT 1 + 2.5;

SELECT CAST('125.4500' AS DECIMAL(20,4));

SELECT COALESCE(
    CAST(NULL AS INT),
    CAST(100 AS BIGINT)
);
```

The investigation should identify the original operand types, inserted casts, resulting expression type, nullability and physical execution representation.

## **8.9 Expression evaluation versus Python evaluation**

Incorrect mental model:

```plaintext
For every transaction:
    Spark sends the row to Python.
    Python executes col("amount") * 2.
    Python sends the result back.
```

Correct model for ordinary built-in expressions:

```plaintext
Python constructs Multiply(Attribute, Literal).
Spark analyzes and optimizes the expression.
Spark executes the expression using its engine.
```

Python UDFs are a separate execution path and can involve Python worker processes.

This distinction is fundamental to writing efficient PySpark.

# **9. SQL Server comparisons and enterprise banking scenarios**

## **9.1 Spark SQL versus SQL Server**

| Concept                         | SQL Server                    | Spark SQL                      |
| ------------------------------- | ----------------------------- | ------------------------------ |
| Relational query                | T-SQL                         | Spark SQL                      |
| Programmatic query construction | LINQ/ORM or SQL builder       | DataFrame API                  |
| Query compilation               | SQL Server optimizer          | Catalyst                       |
| Intermediate schema             | Relational metadata           | StructType and attributes      |
| Exact monetary arithmetic       | DECIMAL/NUMERIC               | DecimalType                    |
| String conversion               | CAST/CONVERT                  | CAST                           |
| Tolerant conversion             | TRY_CAST/TRY_CONVERT          | TRY_CAST                       |
| Null replacement                | COALESCE/ISNULL               | COALESCE and related functions |
| Date-time types                 | datetime2/datetimeoffset      | Timestamp and TimestampNTZ     |
| Temporary relational object     | Temporary table/view patterns | Temporary view                 |
| Parallel execution              | Database workers              | Distributed Spark tasks        |
| Query-plan inspection           | Showplan                      | EXPLAIN                        |

## **9.2 Important semantic differences**

| Area                | Engineering consideration                                                                                         |
| ------------------- | ----------------------------------------------------------------------------------------------------------------- |
| Identifier case     | SQL Server collation versus Spark identifier resolution settings                                                  |
| String comparisons  | Collation and runtime semantics may differ                                                                        |
| Decimal arithmetic  | Both support precision up to 38, but adjustment rules differ                                                      |
| Timestamp precision | SQL Server datetime2 supports up to seven fractional digits; Spark timestamps generally use microsecond precision |
| Null-safe equality  | Spark provides its dedicated null-safe operator                                                                   |
| Temporary tables    | SQL Server temporary tables can materialize data; Spark temporary views normally represent query definitions      |
| Row ordering        | Neither guarantees result ordering without an explicit ordering contract                                          |
| Type conversion     | ANSI and implicit coercion behavior must be tested                                                                |

When migrating SQL Server transformations into Spark, preserve business semantics rather than merely translating syntax.

## **9.3 Banking scenario A — silent decimal rounding**

Suppose the source contract requires four decimal places, but an upstream system sends:

```plaintext
125.123456
```

A direct cast into `DECIMAL(20,4)` may round the value.

If the intended contract is to reject excessive scale, the cast alone is insufficient.

Correct processing:

```plaintext
Raw string
    ↓
Validate numeric syntax
    ↓
Validate precision and scale
    ↓
Cast to DECIMAL(20,4)
    ↓
Financial transformation
```

## **9.4 Banking scenario B — missing direction**

Input:

| Transaction | Amount | Direction |
| ----------- | ------ | --------- |
| T001        | 100    | CREDIT    |
| T002        | 200    | DEBIT     |
| T003        | 300    | NULL      |

Unsafe transformation:

```python
F.when(
    F.col("direction") == "CREDIT",
    F.col("amount")
).otherwise(-F.col("amount"))
```

This interprets the third transaction as a debit.

The resulting net amount becomes:

\\[ 100-200-300=-400 \\]

The third transaction should instead be rejected or quarantined.

The accepted records have a net amount of:

\\[ 100-200=-100 \\]

The publication policy must also determine whether the rejected record blocks the entire financial batch.

## **9.5 Banking scenario C — leading-zero account identifiers**

```plaintext
Source account ID: "0000123456"
```

Casting to an integer produces:

```plaintext
123456
```

The numeric value is equivalent mathematically, but the business identifier is no longer identical.

Keep account IDs, customer IDs, payment references and similar identifiers as strings unless the domain contract explicitly defines them as numbers.

## **9.6 Banking scenario D — multicurrency aggregation**

Consider:

| Currency | Net amount |
| -------- | ---------- |
| SGD      | 480        |
| USD      | -530       |

The following is invalid as a monetary total:

\\[ 480-530=-50 \\]

The units differ.

A converted total requires a defined reporting currency, exchange rate, valuation date and rounding policy.

Preserve the currency grouping until those conversion rules are explicitly applied.

## **9.7 Banking scenario E — timezone-induced reconciliation differences**

A transaction posted at:

```plaintext
2026-12-25T17:00:00Z
```

belongs to December 26 under the Singapore business-date convention.

A pipeline that uses the UTC date directly will assign it to December 25.

The overall transaction count may remain correct while daily settlement totals become incorrect.

This is why reconciliation must validate the full business-date and currency grain, not only global row counts.

# **10. Actual implementation, regression evidence and practical laboratories**

## **10.1 Download the Lesson 19 implementation**

I recovered and extracted the actual M03 engineering archive and implemented a new transformation laboratory against its original fixtures and reusable code.

**Lesson 19 — Typed Banking Transformations**

Python source, validation tests, SQL comparison, execution evidence and regression logs

Download lesson19-transformations.zip

This is an incremental package designed to be extracted alongside the existing M03 implementation. It does not duplicate all previous lesson files.

## **10.2 Implementation structure**

```plaintext
banking-engineering/
│
├── m02/
│   ├── banking-m01/
│   ├── lesson09/
│   └── integrate.py
│
├── lesson13/
├── lesson14/
├── lesson15/
├── lesson16/
├── lesson17/
├── lesson18/
│
└── lesson19/
    ├── transform.py
    ├── test_transform.py
    ├── results.json
    ├── tests.txt
    ├── m01-regression.txt
    ├── notebook-regression.txt
    ├── m02-regression.txt
    └── README.md
```

The new implementation uses the existing M02 manifest verifier and Lesson 13 aggregation implementation.

The other M03 components remain available unchanged for subsequent performance experiments.

## **10.3 Actual implementation architecture**

Three local aggregation paths are compared with the original manifest controls.

SQLite provides an independent relational aggregation path after normalization. It does not implement Spark's Catalyst engine or Spark SQL type system.

## **10.4 Actual standalone Python normalization**

The implemented source validation uses a strict ten-field contract.

```python
FIELDS = (
    "transaction_id",
    "account_id",
    "amount",
    "currency",
    "direction",
    "event_at",
    "posted_at",
    "operation",
    "source_version",
    "status"
)
```

The normalization implementation includes:

```python
import re
from decimal import Decimal
from datetime import datetime
from zoneinfo import ZoneInfo


def normalize(r):

    if set(r) != set(FIELDS):
        raise ValueError("schema")

    if any(
        not isinstance(r[k], str)
        or not r[k].strip()
        for k in FIELDS
        if k != "source_version"
    ):
        raise ValueError("string")

    if (
        type(r["source_version"]) is not int
        or not 1 <= r["source_version"] < 2**63
    ):
        raise ValueError("version")

    if not re.fullmatch(
        r"[0-9]{1,16}(\.[0-9]{1,4})?",
        r["amount"]
    ):
        raise ValueError("amount")

    if (
        r["direction"] not in ("CREDIT", "DEBIT")
        or r["status"] != "POSTED"
        or not re.fullmatch(
            "[A-Z]{3}", r["currency"]
        )
    ):
        raise ValueError("domain")

    timestamps = [
        datetime.fromisoformat(r[k])
        for k in ("event_at", "posted_at")
    ]

    if any(t.tzinfo is None for t in timestamps):
        raise ValueError("timezone")

    units = (
        int(Decimal(r["amount"]) * 10000)
        * (
            1 if r["direction"] == "CREDIT"
            else -1
        )
    )

    business_date = (
        timestamps[1]
        .astimezone(ZoneInfo("Asia/Singapore"))
        .date()
        .isoformat()
    )

    return (
        r["transaction_id"],
        business_date,
        r["currency"],
        units
    )
```

This implementation produces a four-field reconciliation projection.

It intentionally does not implement the complete Silver table, CDC replay or all reference-data validations.

## **10.5 Exact scaled-integer arithmetic**

For four-decimal amounts:

\\[ Units=Amount\times10^4 \\]

Examples:

| Amount   | Direction | Signed units |
| -------- | --------- | ------------ |
| 125.4500 | CREDIT    | 1,254,500    |
| 125.4500 | DEBIT     | -1,254,500   |
| 0.0001   | CREDIT    | 1            |
| 0.0001   | DEBIT     | -1           |

The aggregation uses Python integers.

Python integers can represent values beyond the signed 64-bit range. SQLite's integer representation cannot.

The actual banking fixtures fit SQLite's supported integer range, but the full `DECIMAL(20,4)` domain does not. Therefore, the SQLite comparison is valid for these fixtures, not a general replacement for Spark decimal arithmetic.

## **10.6 Actual Python aggregation**

```python
from collections import Counter


def aggregate(rows):

    counts = Counter()
    sums = Counter()

    for _, day, currency, units in rows:

        key = day + "|" + currency

        counts[key] += 1
        sums[key] += units

    return {
        key: (counts[key], sums[key])
        for key in counts
    }
```

This implements grouping by business date and currency.

It is a local reference implementation, not distributed Spark execution.

## **10.7 Actual SQL aggregation comparison**

The implementation creates an in-memory SQLite relation.

```sql
CREATE TABLE tx (
    id TEXT PRIMARY KEY,
    day TEXT,
    currency TEXT,
    units INTEGER
);
```

Then executes:

```sql
SELECT
    day,
    currency,
    COUNT(*),
    SUM(units)
FROM tx
GROUP BY
    day,
    currency;
```

Filtered version:

```sql
SELECT
    day,
    currency,
    COUNT(*),
    SUM(units)
FROM tx
WHERE currency = ?
GROUP BY
    day,
    currency;
```

The parameter is supplied separately rather than concatenated into the SQL string.

Both the full and SGD-only results were compared with Python aggregation and the original expected financial controls.

## **10.8 Actual fixture verification**

Golden baseline

# **100 rows**

**4 groups**

24,342 source bytes

Normal workload

# **20,000 rows**

**75 groups**

4,895,810 source bytes

All 11 original manifest-covered files passed integrity verification.

The golden baseline SHA-256 was verified as:

```plaintext
9be95ceaa1eba598a3c572ad1416f2c831
16a08e115311f2afafcea4012b1f5c
```

The normal workload SHA-256 was verified as:

```plaintext
e9cbd53ee10d384df72b294e0f6016016
59910c1c1ae1c9805194a017de034ec
```

Both hashes are displayed across lines for readability.

## **10.9 Actual financial reconciliation**

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

The new Python implementation, previous Lesson 13 aggregation and original manifest controls produced identical results.

The SQLite aggregation also matched the controls for both complete datasets and their SGD-only subsets.

| Validation                      | Golden baseline | Normal workload |
| ------------------------------- | --------------- | --------------- |
| Strict source-schema validation | Passed          | Passed          |
| Unique transaction IDs          | Passed          | Passed          |
| Exact Python reconciliation     | Passed          | Passed          |
| Lesson 13 result comparison     | Passed          | Passed          |
| SQLite SQL comparison           | Passed          | Passed          |
| SGD-only comparison             | Passed          | Passed          |
| Expected reconciliation groups  | 4/4             | 75/75           |

## **10.10 Actual transformation-work comparison**

The new laboratory measured source record counts and projected field counts.

| Metric                           | Golden baseline | Normal workload |
| -------------------------------- | --------------- | --------------- |
| Original records                 | 100             | 20,000          |
| Original fields per record       | 10              | 10              |
| Original field count             | 1,000           | 200,000         |
| SGD records                      | 50              | 7,221           |
| Reconciliation projection fields | 4               | 4               |
| Filtered projected field count   | 200             | 28,884          |

050K100K150K200KOriginalFour-field projectionSGD projection

For the normal workload:

**Selection reduction:**

\\[ 1-\frac{7221}{20000}=63.895\\% \\]

**Combined selection and projection reduction:**

\\[ 1-\frac{28884}{200000}=85.558\\% \\]

Rows excluded by SGD selection

# **63.90%**

Logical field-count reduction

# **85.56%**

These are actual fixture-derived cardinality and field-count measurements.

The new Python implementation still reads and validates all source records. It does not demonstrate that source I/O or wall-clock time decreased by those percentages.

## **10.11 Actual execution-plan inspection**

SQLite returned the following plan for the filtered aggregation on both datasets:

```plaintext
SCAN tx
USE TEMP B-TREE FOR GROUP BY
```

Interpretation:

| Operator                       | Meaning                                           |
| ------------------------------ | ------------------------------------------------- |
| `SCAN tx`                      | Scan the local relation                           |
| `USE TEMP B-TREE FOR GROUP BY` | Use an intermediate B-tree structure for grouping |

A conceptual Spark equivalent might contain:

```plaintext
HashAggregate
  Exchange
    HashAggregate (partial)
      Filter
        Scan
```

The SQLite plan was actually observed. The Spark plan is illustrative and remains to be captured in a live runtime.

## **10.12 Actual negative-case testing**

The implementation tested the following malformed source conditions:

| Invalid condition           | Example               | Result   |
| --------------------------- | --------------------- | -------- |
| Excess fractional precision | `1.00001`             | Rejected |
| Non-finite amount           | `NaN`                 | Rejected |
| Negative unsigned amount    | `-1`                  | Rejected |
| Decimal integer overflow    | `10000000000000000`   | Rejected |
| Invalid direction           | `X`                   | Rejected |
| Missing currency value      | `None`                | Rejected |
| Boolean source version      | `True`                | Rejected |
| Timezone-naive timestamp    | `2026-12-25T12:00:00` | Rejected |
| Non-posted status           | `PENDING`             | Rejected |
| Empty account identifier    | Empty string          | Rejected |
| Missing required field      | Missing amount        | Rejected |

Additional positive tests verified exact signed decimal conversion and the Singapore midnight boundary.

These are software correctness tests, not knowledge assessments.

## **10.13 Actual regression results**

Combined unit-test results

# **42 / 42 passed**

M01 pipeline

18/18

Lesson 09 reconciliation

11/11

M02 integration

8/8

Lesson 19 transformations

5/5

| Suite     | Tests | Observed runtime |
| --------- | ----- | ---------------- |
| M01       | 18    | 1.872 s          |
| Lesson 09 | 11    | 0.005 s          |
| M02       | 8     | 0.135 s          |
| Lesson 19 | 5     | 0.520 s          |

The five Lesson 19 tests include multiple invalid-input subcases and a complete two-dataset integration test.

The full Lessons 14–18 performance and failure-recovery sweeps were not rerun in this lesson. Their previous evidence is preserved, not counted as new execution evidence.

## **10.14 Reproduce the implementation**

Extract the original M03 archive, then extract the Lesson 19 archive into the same directory.

```bash
unzip banking-m03-execution-analysis.zip \
    -d banking-engineering

unzip lesson19-transformations.zip \
    -d banking-engineering

cd banking-engineering
```

Execute the transformation laboratory:

```bash
python lesson19/transform.py
```

Execute the new tests:

```bash
cd lesson19

python -m unittest -v
```

The implementation uses the Python standard library and requires timezone data available to `zoneinfo`.

Do not disable Python assertions using `python -O`, because the integration implementation uses assertions as correctness gates.

## **10.15 Practical PySpark laboratory A — construct typed DataFrames**

The following Spark laboratories are prepared for execution. PySpark was not installed in the local execution environment, so I have not claimed live Spark results.

```python
from decimal import Decimal

from pyspark.sql import functions as F
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    DecimalType
)

schema = StructType([
    StructField(
        "transaction_id",
        StringType(),
        False
    ),
    StructField(
        "currency",
        StringType(),
        False
    ),
    StructField(
        "amount",
        DecimalType(20, 4),
        False
    ),
    StructField(
        "direction",
        StringType(),
        False
    )
])

sample = spark.createDataFrame(
    [
        ("T001", "SGD", Decimal("100.2500"), "CREDIT"),
        ("T002", "SGD", Decimal("25.5000"), "DEBIT"),
        ("T003", "USD", Decimal("50.0000"), "CREDIT")
    ],
    schema
)

sample.printSchema()
sample.show()
```

Transform:

```python
signed = sample.withColumn(
    "signed_amount",
    F.when(
        F.col("direction") == "CREDIT",
        F.col("amount")
    ).when(
        F.col("direction") == "DEBIT",
        -F.col("amount")
    )
)

signed.show()
```

Expected output:

| Transaction | Currency | Amount   | Direction | Signed amount |
| ----------- | -------- | -------- | --------- | ------------- |
| T001        | SGD      | 100.2500 | CREDIT    | 100.2500      |
| T002        | SGD      | 25.5000  | DEBIT     | -25.5000      |
| T003        | USD      | 50.0000  | CREDIT    | 50.0000       |

## **10.16 Practical laboratory B — Databricks Free Edition parameters**

Reuse the governed hierarchy established in Lesson 11.

```plaintext
workspace
├── banking_bronze
│   └── m01_fixtures
├── banking_silver
├── banking_gold
└── banking_control
```

Create a separate Lesson 19 notebook.

```python
dbutils.widgets.dropdown(
    "dataset",
    "baseline",
    ["baseline", "normal"]
)

dataset = dbutils.widgets.get("dataset")

root = (
    "/Volumes/workspace/"
    "banking_bronze/m01_fixtures"
)

source_path = (
    f"{root}/transactions.jsonl"
    if dataset == "baseline"
    else f"{root}/normal/transactions.jsonl"
)
```

Preserve the original Lesson 09 notebook and M03 laboratory.

## **10.17 Practical laboratory C — verify fixture integrity**

```python
import json
import hashlib

with open(f"{root}/manifest.json") as stream:
    manifest = json.load(stream)

manifest_path = (
    "source/transactions.jsonl"
    if dataset == "baseline"
    else "normal/transactions.jsonl"
)

with open(source_path, "rb") as stream:
    payload = stream.read()

actual_hash = hashlib.sha256(payload).hexdigest()

expected_hash = manifest["files"][manifest_path]

assert actual_hash == expected_hash

print("Source integrity: PASSED")
print("Source bytes:", len(payload))
```

The volume layout differs from the original fixture directory, so the explicit manifest-path mapping is necessary.

## **10.18 Practical laboratory D — explicit source schema**

```python
from pyspark.sql import types as T
from pyspark.sql import functions as F

raw_schema = T.StructType([
    T.StructField("transaction_id", T.StringType()),
    T.StructField("account_id", T.StringType()),
    T.StructField("amount", T.StringType()),
    T.StructField("currency", T.StringType()),
    T.StructField("direction", T.StringType()),
    T.StructField("event_at", T.StringType()),
    T.StructField("posted_at", T.StringType()),
    T.StructField("operation", T.StringType()),
    T.StructField("source_version", T.LongType()),
    T.StructField("status", T.StringType())
])

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

raw = (
    spark.read
    .schema(raw_schema)
    .option("mode", "FAILFAST")
    .json(source_path)
)

raw.printSchema()
```

Compare with inferred schema:

```python
inferred = spark.read.json(source_path)

inferred.printSchema()
```

Expected investigation:

- Inferred versus explicit types.
- Field ordering.
- Nullability metadata.
- Source amount representation.
- Source version integer type.

An explicit JSON reader schema does not necessarily reject every unexpected source field. The standalone Python validator uses a stricter exact-key contract.

## **10.19 Practical laboratory E — validate and normalize**

```python
parsed = raw.withColumns({
    "amount_decimal": F.expr(
        "try_cast(amount AS DECIMAL(20,4))"
    ),
    "event_timestamp": F.expr(
        "try_cast(event_at AS TIMESTAMP)"
    ),
    "posted_timestamp": F.expr(
        "try_cast(posted_at AS TIMESTAMP)"
    )
})
```

Define the validation contract:

```python
amount_valid = (
    F.col("amount").rlike(
        r"^[0-9]{1,16}(\.[0-9]{1,4})?$"
    )
    & F.col("amount_decimal").isNotNull()
)

currency_valid = F.col("currency").rlike(
    r"^[A-Z]{3}$"
)

direction_valid = F.col("direction").isin(
    "CREDIT", "DEBIT"
)

identity_valid = (
    F.col("transaction_id").isNotNull()
    & (F.length(F.trim("transaction_id")) > 0)
    & F.col("account_id").isNotNull()
    & (F.length(F.trim("account_id")) > 0)
)

timezone_pattern = r"(Z|[+-][0-9]{2}:[0-9]{2})$"

timestamp_valid = (
    F.col("posted_timestamp").isNotNull()
    & F.col("event_timestamp").isNotNull()
    & F.col("posted_at").rlike(timezone_pattern)
    & F.col("event_at").rlike(timezone_pattern)
)

version_valid = F.col("source_version") >= 1

status_valid = F.col("status") == "POSTED"
```

Combine validation predicates:

```python
valid_condition = (
    amount_valid
    & currency_valid
    & direction_valid
    & identity_valid
    & timestamp_valid
    & version_valid
    & status_valid
)
```

Handle UNKNOWN explicitly:

```python
classified = parsed.withColumn(
    "is_valid",
    F.coalesce(
        valid_condition,
        F.lit(False)
    )
)

accepted = classified.filter("is_valid")

rejected = classified.filter(
    ~F.col("is_valid")
)
```

Verify the original clean snapshots:

```python
assert rejected.limit(1).count() == 0
```

The validation is designed for the verified snapshot fixtures. It is not the full M01 CDC and reference-integrity contract.

## **10.20 Practical laboratory F — derive typed banking columns**

```python
typed = accepted.withColumns({
    "business_date": F.to_date(
        F.from_utc_timestamp(
            "posted_timestamp",
            "Asia/Singapore"
        )
    ),

    "signed_amount": F.when(
        F.col("direction") == "CREDIT",
        F.col("amount_decimal")
    ).when(
        F.col("direction") == "DEBIT",
        -F.col("amount_decimal")
    )
})
```

Construct the reconciliation projection:

```python
transactions = typed.select(
    "transaction_id",
    "business_date",
    "currency",
    "signed_amount"
)
```

Inspect:

```python
transactions.printSchema()

transactions.explain("extended")

transactions.show(
    10,
    truncate=False
)
```

## **10.21 Practical laboratory G — SQL and DataFrame equivalence**

DataFrame implementation:

```python
df_result = (
    transactions
    .groupBy(
        "business_date",
        "currency"
    )
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_amount")
    )
)
```

SQL implementation:

```python
transactions.createOrReplaceTempView(
    "lesson19_transactions"
)

sql_result = spark.sql("""
    SELECT
        business_date,
        currency,
        COUNT(*) AS transaction_count,
        SUM(signed_amount) AS net_amount
    FROM lesson19_transactions
    GROUP BY
        business_date,
        currency
""")
```

Compare both directions using multiset difference:

```python
assert (
    df_result
    .exceptAll(sql_result)
    .limit(1)
    .count()
    == 0
)

assert (
    sql_result
    .exceptAll(df_result)
    .limit(1)
    .count()
    == 0
)
```

Also compare schemas:

```python
assert df_result.schema == sql_result.schema
```

The two-way `exceptAll()` comparison checks values and multiplicities. Schema equality separately checks the output contract.

Inspect both plans:

```python
df_result.explain("extended")
sql_result.explain("extended")
```

## **10.22 Practical laboratory H — exact financial reconciliation**

```python
from decimal import Decimal

control_key = (
    "baseline"
    if dataset == "baseline"
    else "normal_totals"
)

expected = {
    key: tuple(value)
    for key, value in
    manifest["expected"][control_key].items()
}

def canonical_result(rows):

    result = {}

    for row in rows:

        key = (
            f"{row.business_date.isoformat()}"
            f"|{row.currency}"
        )

        assert key not in result
        assert row.net_amount is not None

        scaled = (
            row.net_amount * Decimal(10000)
        )

        assert scaled == scaled.to_integral_value()

        result[key] = (
            row.transaction_count,
            int(scaled)
        )

    return result

assert canonical_result(
    df_result.collect()
) == expected

assert canonical_result(
    sql_result.collect()
) == expected
```

Collecting four or 75 aggregate rows is reasonable for this laboratory.

Do not collect the complete production transaction dataset into driver memory.

## **10.23 Practical laboratory I — ANSI and null semantics**

```python
spark.sql("""
    SELECT
        TRY_CAST('invalid' AS INT) AS invalid_int,
        TRY_CAST('125.4500' AS DECIMAL(20,4)) AS amount,
        NULL + 100 AS null_arithmetic,
        COALESCE(NULL, 100) AS replaced_null,
        TRY_DIVIDE(100, 0) AS undefined_ratio
""").show()
```

Expected values:

| Expression            | Expected result |
| --------------------- | --------------- |
| Invalid tolerant cast | NULL            |
| Valid decimal         | 125.4500        |
| Null arithmetic       | NULL            |
| Coalesced value       | 100             |
| Division by zero      | NULL            |

For null-safe equality:

```python
spark.sql("""
    SELECT
        NULL = NULL AS ordinary_equality,
        NULL <=> NULL AS null_safe_equality
""").show()
```

Expected:

```plaintext
ordinary_equality = NULL
null_safe_equality = TRUE
```

## **10.24 Practical laboratory J — execution-work comparison**

Construct two queries.

```python
query_a = (
    transactions
    .select("*")
    .filter(F.col("currency") == "SGD")
    .select(
        "transaction_id",
        "business_date",
        "currency",
        "signed_amount"
    )
)

query_b = (
    transactions
    .filter(F.col("currency") == "SGD")
    .select(
        "transaction_id",
        "business_date",
        "currency",
        "signed_amount"
    )
)
```

Inspect:

```python
query_a.explain("extended")
query_b.explain("extended")
```

Catalyst may remove the redundant projection and produce equivalent optimized plans.

The purpose of this experiment is to understand that different application-level expression sequences do not necessarily imply different physical work.

Use the M03 methodology to compare actual plans and metrics rather than assuming that shorter Python code is always faster.

# **11. Troubleshooting, anti-patterns and production best practices**

## **11.1 Common errors**

| Error or symptom                | Likely cause                        | Resolution                         |
| ------------------------------- | ----------------------------------- | ---------------------------------- |
| Unresolved column               | Incorrect name or missing attribute | Inspect schema and plan            |
| Ambiguous reference             | Multiple columns with the same name | Qualify relation aliases           |
| Cannot convert Column into bool | Python boolean operators used       | Use Spark Column operators         |
| Cast invalid input              | Malformed source value              | Validate or use tolerant cast      |
| Arithmetic overflow             | Insufficient numeric capacity       | Review precision and result type   |
| Unexpected nulls                | Null propagation or tolerant cast   | Inspect validation predicates      |
| Incorrect business date         | Timezone conversion error           | Set timezone and verify boundaries |
| Unexpected duplicate rows       | Join expansion or duplicate input   | Validate grain and identity        |
| Large driver memory use         | Excessive collection                | Keep processing distributed        |
| Very deep logical plan          | Repeated projections                | Combine independent expressions    |
| Slow Python UDF                 | Serialization and worker overhead   | Prefer built-in expressions        |
| Missing financial records       | Null predicate excluded rows        | Audit accepted and rejected counts |

## **11.2 Transformation anti-patterns**

| Anti-pattern                                  | Preferred approach                     |
| --------------------------------------------- | -------------------------------------- |
| Infer every production schema                 | Maintain explicit data contracts       |
| Store monetary values as Double               | Use validated DecimalType              |
| Convert malformed amounts to zero             | Reject or quarantine                   |
| Treat every non-credit as debit               | Validate allowed directions            |
| Drop invalid records silently                 | Preserve rejection evidence            |
| Use session-default timezone implicitly       | Establish explicit timezone policy     |
| Use generated IDs for business identity       | Preserve stable source IDs             |
| Iterate through `collect()` results           | Use distributed expressions            |
| Use Python UDFs for simple arithmetic         | Use built-in functions                 |
| Repartition every DataFrame                   | Introduce exchanges deliberately       |
| Assume output row order                       | Apply explicit ordering where required |
| Treat SQL and DataFrame equality as automatic | Compare schemas and result multisets   |

## **11.3 Data-quality accounting invariant**

For an input batch:

\\[ N\_{input}=N\_{accepted}+N\_{rejected} \\]

If deduplication is performed as a separate stage:

\\[ N\_{input} = N\_{accepted} + N\_{rejected} + N\_{duplicates} \\]

The categories must be mutually exclusive under the chosen accounting definition.

For financial publication, row-count reconciliation alone is insufficient.

Validate:

\\[ Count\_{actual}(d,c)=Count\_{expected}(d,c) \\]

\\[ Amount\_{actual}(d,c)=Amount\_{expected}(d,c) \\]

for every business date \\(d\\) and currency \\(c\\).

## **11.4 Production transformation architecture**

This architecture extends our previous banking lakehouse design without changing its original financial controls.

## **11.5 Choosing SQL versus PySpark**

| Requirement                            | Preferred starting point       |
| -------------------------------------- | ------------------------------ |
| Standard relational transformation     | Either                         |
| Business reporting query               | SQL                            |
| Programmatically generated expressions | PySpark                        |
| Reusable transformation functions      | PySpark                        |
| Analyst-maintained business logic      | SQL                            |
| Dynamic schema-driven processing       | PySpark                        |
| Complex pipeline orchestration         | Python with SQL/DataFrames     |
| Query optimization                     | Compare actual execution plans |

For enterprise engineering, proficiency in both interfaces is essential.

A strong data engineer should be able to express the same transformation in SQL and PySpark, explain the resulting logical plan and identify the physical execution costs.

# **12. Lesson completion, references and next lesson**

## **12.1 Implementation completion status**

| Engineering objective                         | Status         |
| --------------------------------------------- | -------------- |
| Recover actual M03 implementation             | Completed      |
| Verify original M01 fixture hashes            | Passed         |
| Reuse original 100-row baseline               | Passed         |
| Reuse original 20,000-row workload            | Passed         |
| Implement strict source-schema validation     | Completed      |
| Implement exact decimal normalization         | Completed      |
| Implement Singapore business-date conversion  | Completed      |
| Validate malformed source records             | Passed         |
| Compare Python and SQL aggregation            | Passed locally |
| Compare previous Lesson 13 results            | Passed         |
| Verify exact financial reconciliation         | Passed         |
| Measure selection and projection cardinality  | Completed      |
| Inspect actual SQLite query plan              | Completed      |
| Rerun M01, Lesson 09 and M02 tests            | 37/37 passed   |
| Execute new Lesson 19 tests                   | 5/5 passed     |
| Execute native PySpark laboratory             | Pending        |
| Execute Databricks Free Edition laboratory    | Pending        |
| Verify native Spark SQL/DataFrame equivalence | Pending        |
| Capture actual Spark execution plans          | Pending        |

## **12.2 Verification boundaries**

The completed implementation is deliberately scoped to a reproducible local transformation laboratory.

Important limitations:

- PySpark was unavailable in the local environment. No native Spark execution results are claimed.
- SQLite verifies relational aggregation over normalized records, not Spark-specific ANSI behavior or decimal type coercion.
- The field-count comparison measures logical cardinality, not measured Spark I/O or runtime speedup.
- The implementation validates a strict snapshot contract but does not replace the complete M01 CDC, foreign-key and quarantine pipeline.
- The original M03 implementations were retained, but the complete Lessons 14–18 regression sweeps were not rerun.
- Apache Spark source-code navigation was provided without inspecting a specific upstream release during this lesson.
- The original roadmap was recovered successfully. Its numbering differs from our actual teaching sequence, and I have not silently modified it.

## **12.3 Key engineering takeaways**

A DataFrame is a declarative relational computation, not simply a distributed Python collection.

The schema defines its typed data contract. Column objects define expression trees. Catalyst resolves and optimizes those expressions. The physical execution engine determines how the computation is performed across distributed resources.

For banking data engineering, the most important principle is:

**Transformation correctness must be established before performance optimization.**

A fast pipeline that rounds monetary values incorrectly, drops unknown predicates silently, duplicates transaction effects or assigns transactions to the wrong business date is not a successful pipeline.

## **12.4 Official references**

### **Apache Spark**

| Reference                                                                                                                    | Subject                    |
| ---------------------------------------------------------------------------------------------------------------------------- | -------------------------- |
| [PySpark API reference](https://spark.apache.org/docs/latest/api/python/?utm_source=chatgpt.com)                             | DataFrame programming      |
| [DataFrame API](https://spark.apache.org/docs/latest/api/python/reference/pyspark.sql/dataframe.html?utm_source=chatgpt.com) | DataFrame operations       |
| [Column API](https://spark.apache.org/docs/latest/api/python/reference/pyspark.sql/column.html?utm_source=chatgpt.com)       | Expression construction    |
| [Spark SQL data types](https://spark.apache.org/docs/latest/sql-ref-datatypes.html?utm_source=chatgpt.com)                   | Type system                |
| [ANSI compliance](https://spark.apache.org/docs/latest/sql-ref-ansi-compliance.html?utm_source=chatgpt.com)                  | Casting and overflow       |
| [Null semantics](https://spark.apache.org/docs/latest/sql-ref-null-semantics.html?utm_source=chatgpt.com)                    | Three-valued logic         |
| [Built-in functions](https://spark.apache.org/docs/latest/sql-ref-functions-builtin.html?utm_source=chatgpt.com)             | SQL expressions            |
| [Spark SQL EXPLAIN](https://spark.apache.org/docs/latest/sql-ref-syntax-qry-explain.html?utm_source=chatgpt.com)             | Execution plans            |
| [Spark Connect overview](https://spark.apache.org/docs/latest/spark-connect-overview.html?utm_source=chatgpt.com)            | Client-server architecture |
| [Apache Spark source repository](https://github.com/apache/spark?utm_source=chatgpt.com)                                     | Implementation internals   |

### **Databricks**

| Reference                                                                                                                      | Subject                   |
| ------------------------------------------------------------------------------------------------------------------------------ | ------------------------- |
| [Databricks documentation](https://docs.databricks.com/?utm_source=chatgpt.com)                                                | Platform documentation    |
| [PySpark DataFrames](https://docs.databricks.com/aws/en/pyspark/basics?utm_source=chatgpt.com)                                 | Structured programming    |
| [SQL language reference](https://docs.databricks.com/aws/en/sql/language-manual/?utm_source=chatgpt.com)                       | SQL semantics             |
| [Data types](https://docs.databricks.com/aws/en/sql/language-manual/sql-ref-datatypes?utm_source=chatgpt.com)                  | Databricks type system    |
| [Free Edition limitations](https://docs.databricks.com/aws/en/getting-started/free-edition-limitations?utm_source=chatgpt.com) | Environment compatibility |

### **Microsoft SQL Server**

| Reference                                                                                                                                            | Subject             |
| ---------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------- |
| [Precision, scale and length](https://learn.microsoft.com/en-us/sql/t-sql/data-types/precision-scale-and-length-transact-sql?utm_source=chatgpt.com) | Decimal arithmetic  |
| [Data type precedence](https://learn.microsoft.com/en-us/sql/t-sql/data-types/data-type-precedence-transact-sql?utm_source=chatgpt.com)              | Implicit conversion |
| [CAST and CONVERT](https://learn.microsoft.com/en-us/sql/t-sql/functions/cast-and-convert-transact-sql?utm_source=chatgpt.com)                       | Type conversion     |

These are official reference entry points. Their current contents and URL availability were not independently checked in this lesson.

# **Phase 04 — Curriculum progression**

Because our actual lesson sequence differs from the recovered master roadmap, the following is the proposed continuation of our current teaching sequence, not a claim about the original canonical numbering.

| Lesson | Topic                                                                        | Status   |
| ------ | ---------------------------------------------------------------------------- | -------- |
| 19     | Spark SQL & PySpark DataFrame Programming Fundamentals                       | Covered  |
| 20     | Advanced DataFrame Transformations, Data Cleaning & Data Quality Engineering | Next     |
| 21     | String, Numeric, Date & Timestamp Functions                                  | Proposed |
| 22     | Complex Data Types, Nested Structures & JSON Processing                      | Proposed |
| 23     | Joins & Relational Data Integration                                          | Proposed |
| 24     | Aggregations, Window Functions & Analytical Transformations                  | Proposed |
| 25     | Transformation Performance Engineering & M04 Integration                     | Proposed |

This progression consolidates overlapping topics while preserving the fundamentals-first approach. It should be reconciled with the remaining 80-lesson roadmap before adopting permanent numbering.

# **Next lesson**

## **Proposed Lesson 20 — Advanced DataFrame Transformations, Data Cleaning & Data Quality Engineering**

The next lesson should extend the current typed transformation foundation into production-quality data cleaning, normalization, validation and quarantine engineering.

**Reusable Lesson 20 prompt**

&#x20;Copy

Start Lesson 20 — Advanced DataFrame Transformations, Data Cleaning & Data Quality Engineering.

Continue our established Phase 04 — SQL and PySpark Transformations teaching sequence, distinguishing it from the original roadmap numbering. Follow our established 12-section learning standard.

Teach me in full technical detail, including advanced Column expressions, conditional transformations, CASE WHEN, predicate composition, null handling, null-safe equality, missing versus empty values, NaN, schema validation, type validation, domain validation, referential integrity, transaction identity, duplicate detection, deterministic deduplication, data normalization, invalid-record classification, quarantine architecture, rejection reason codes, fail-fast versus tolerant processing, data-quality rules, reusable transformation functions, DataFrame transform(), SQL and PySpark equivalence, transformation testing, financial reconciliation, data-quality metrics and execution-plan optimization.

Include internal architecture diagrams, worked calculations, SQL Server comparisons, Apache Spark source-code investigation, actual standalone Python implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 fixtures, Lesson 09 notebook, Lesson 11 governed hierarchy, M02 and M03 packages, Lessons 13–18 and Lesson 19 typed transformation implementation.

Reuse the original 100-row golden baseline, 20,000-row normal workload and relevant invalid M01 CDC fixtures. Include actual regression testing, accepted/rejected record accounting, exact financial reconciliation, deterministic recovery and execution-work comparisons.

Distinguish actual implementation results from conceptual architecture and pending live Spark and Databricks experiments.

No knowledge assessment.
