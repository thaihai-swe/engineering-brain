# **Lesson 22 — Complex Data Types, Nested Structures & JSON Processing**

## **Phase 04 — SQL and PySpark Transformations**

In Lesson 19, we established typed DataFrame programming. Lesson 20 introduced data-quality engineering, while Lesson 21 covered scalar functions, exact decimal arithmetic, temporal transformations and foreign-exchange reconciliation.

We now move from individual scalar values to complex, hierarchical data structures.

Modern data engineering systems frequently process data that is not naturally represented as a flat relational table:

- Banking transaction events containing payment instructions, fees and audit metadata.
- Customer profiles containing multiple addresses, telephone numbers and accounts.
- API responses containing nested JSON objects.
- CDC events containing before-and-after record images.
- Streaming messages containing arrays of business events.
- Financial instruments containing schedules, positions and valuation attributes.

Understanding complex data types is essential for building production-grade lakehouse ingestion and transformation pipelines.

We continue our established teaching sequence, rather than the original Master Roadmap v2.0 numbering.

# **1. Learning objectives and engineering foundations**

## **1.1 Learning objectives**

| Knowledge area           | Engineering competency                                      |
| ------------------------ | ----------------------------------------------------------- |
| ArrayType                | Model ordered collections of values                         |
| MapType                  | Model dynamic key-value attributes                          |
| StructType               | Model strongly typed hierarchical records                   |
| Nested nullability       | Define precise structural contracts                         |
| Collection functions     | Transform arrays and maps without unnecessary row expansion |
| Higher-order functions   | Execute native lambda expressions                           |
| Generator functions      | Normalize nested collections into relational rows           |
| JSON processing          | Parse and serialize semi-structured records                 |
| Schema evolution         | Manage compatible and incompatible structural changes       |
| VariantType              | Understand flexible semi-structured storage                 |
| Catalyst                 | Analyze nested expressions and generator operators          |
| Tungsten                 | Understand binary nested representations                    |
| Parquet                  | Understand nested columnar storage                          |
| Cardinality engineering  | Predict and control row multiplication                      |
| Financial reconciliation | Preserve monetary correctness across nested transformations |

## **1.2 Relationship to previous lessons**

| Lesson | Foundation reused                                |
| ------ | ------------------------------------------------ |
| 05     | JSON and Parquet file formats                    |
| 06     | CDC and incremental processing                   |
| 09     | Parameterized banking reconciliation             |
| 11–12  | Unity Catalog and M02 integration                |
| 13–16  | Distributed execution, shuffle and memory        |
| 17     | Catalyst optimization                            |
| 18     | M03 execution analysis                           |
| 19     | Explicit schemas and typed transformations       |
| 20     | Validation and quarantine                        |
| 21     | Scalar functions, decimal arithmetic and FX      |
| 22     | Hierarchical and semi-structured transformations |

## **1.3 Relational versus hierarchical data models**

Consider a bank account with three transactions.

A relational representation:

| account_id | transaction_id | amount   |
| ---------- | -------------- | -------- |
| A001       | T001           | 100.0000 |
| A001       | T002           | 200.0000 |
| A001       | T003           | 300.0000 |

A nested representation:

```json
{
  "account_id": "A001",
  "transactions": [
    {"transaction_id": "T001", "amount": "100.0000"},
    {"transaction_id": "T002", "amount": "200.0000"},
    {"transaction_id": "T003", "amount": "300.0000"}
  ]
}
```

Both representations can describe the same business information, but their physical execution characteristics differ.

One hierarchical account record becomes three relational transaction records.

The choice of representation should depend on access patterns, cardinality, schema stability and the intended analytical grain.

# **2. Spark complex data types and nested schema contracts**

## **2.1 Spark SQL type hierarchy**

```plaintext
DataType
├── Atomic types
│   ├── StringType
│   ├── BooleanType
│   ├── IntegerType
│   ├── LongType
│   ├── DecimalType
│   ├── DateType
│   └── TimestampType
│
└── Complex types
    ├── ArrayType
    │   └── elementType
    ├── MapType
    │   ├── keyType
    │   └── valueType
    └── StructType
        └── StructField[]
```

Complex types can recursively contain other complex types.

For example:

```sql
ARRAY<STRUCT<
    transaction_id: STRING,
    amount: DECIMAL(20,4),
    metadata: MAP<STRING,STRING>
>>
```

## **2.2 ArrayType**

An array represents an ordered collection of values sharing a common element type.

```python
from pyspark.sql.types import (
    ArrayType,
    StringType,
    DecimalType
)

currency_array = ArrayType(
    StringType(),
    containsNull=False
)

amount_array = ArrayType(
    DecimalType(20, 4),
    containsNull=False
)
```

Mathematically:

\\[ A=[a_1,a_2,\ldots,a_n] \\]

Array order is meaningful, duplicates are permitted, and array length can vary between rows.

Example:

```plaintext
["SGD", "USD", "EUR", "USD"]
```

## **2.3 MapType**

A map represents key-value associations.

```python
from pyspark.sql.types import MapType

attributes_type = MapType(
    StringType(),
    StringType(),
    valueContainsNull=True
)
```

Mathematically:

\\[ M:K\rightharpoonup V \\]

A map is a partial mapping from keys to values.

Important constraints:

| Property       | MapType semantics                         |
| -------------- | ----------------------------------------- |
| Key type       | Consistent declared type                  |
| Value type     | Consistent declared type                  |
| Null keys      | Not permitted                             |
| Null values    | Controlled by `valueContainsNull`         |
| Duplicate keys | Not a valid logical map state             |
| Key order      | Not a reliable business ordering contract |

Map construction with duplicate keys can fail or use a configured deduplication policy for applicable functions.

Do not depend on silent last-write-wins behavior for financial attributes.

## **2.4 StructType and StructField**

A struct represents a named, typed record.

```python
from pyspark.sql.types import (
    StructType,
    StructField,
    StringType,
    DecimalType
)

payment_schema = StructType([
    StructField(
        "transaction_id",
        StringType(),
        nullable=False
    ),

    StructField(
        "currency",
        StringType(),
        nullable=False
    ),

    StructField(
        "amount",
        DecimalType(20, 4),
        nullable=False
    )
])
```

Unlike a map, each struct field can have a different data type.

| Feature             | Array             | Map                      | Struct                |
| ------------------- | ----------------- | ------------------------ | --------------------- |
| Ordered elements    | Yes               | Not guaranteed           | Declared field order  |
| Dynamic length      | Yes               | Yes                      | Fixed by schema       |
| Named fields        | No                | Dynamic keys             | Declared names        |
| Heterogeneous types | No                | Separate key/value types | Yes                   |
| Best use            | Repeated entities | Dynamic attributes       | Known business record |

## **2.5 Enterprise banking nested schema**

```python
from pyspark.sql.types import *

transaction_schema = StructType([
    StructField(
        "transaction_id",
        StringType(),
        False
    ),

    StructField(
        "payment",
        StructType([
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
        ]),
        False
    ),

    StructField(
        "metadata",
        MapType(
            StringType(),
            StringType(),
            valueContainsNull=True
        ),
        True
    )
])

account_schema = StructType([
    StructField(
        "account_id",
        StringType(),
        False
    ),

    StructField(
        "transactions",
        ArrayType(
            transaction_schema,
            containsNull=False
        ),
        False
    )
])
```

The resulting schema is conceptually:

```plaintext
root
 |-- account_id: string (nullable = false)
 |-- transactions: array (nullable = false)
 |    |-- element: struct (containsNull = false)
 |    |    |-- transaction_id: string
 |    |    |-- payment: struct
 |    |    |    |-- currency: string
 |    |    |    |-- amount: decimal(20,4)
 |    |    |    |-- direction: string
 |    |    |-- metadata: map
 |    |    |    |-- key: string
 |    |    |    |-- value: string
```

## **2.6 Nested nullability**

There are several independent nullability levels.

These values have different meanings:

| Value               | Meaning                                 |
| ------------------- | --------------------------------------- |
| NULL array          | Collection absent or unknown            |
| `[]`                | Known collection containing no elements |
| `[NULL]`            | Collection containing one null element  |
| `[{"amount":null}]` | Present element with missing amount     |
| NULL map            | Mapping absent                          |
| `{}`                | Present but empty mapping               |
| `{"rate":null}`     | Present key with missing value          |

A schema with `containsNull=False` describes an intended element contract. It is not sufficient by itself to guarantee that all external JSON ingestion paths enforce the contract.

Explicit recursive validation remains necessary.

## **2.7 Missing versus explicit null**

Consider these JSON documents:

```json
{"transaction_id":"T001"}
```

```json
{"transaction_id":"T001","fees":null}
```

```json
{"transaction_id":"T001","fees":[]}
```

When parsed into a fixed struct, the first two can both produce a null `fees` field.

The third produces an empty array.

If the difference between missing and explicitly null has business significance, preserve the original payload or introduce explicit presence indicators before the distinction is lost.

# **3. Array, map and struct construction and access**

## **3.1 Constructing arrays**

```python
from pyspark.sql import functions as F

df = spark.createDataFrame(
    [
        ("A001", "SGD", "USD"),
        ("A002", "EUR", "GBP")
    ],
    "account_id STRING, primary STRING, secondary STRING"
)

result = df.withColumn(
    "currencies",
    F.array("primary", "secondary")
)

result.show(truncate=False)
```

Expected result:

| account_id | primary | secondary | currencies |
| ---------- | ------- | --------- | ---------- |
| A001       | SGD     | USD       | [SGD, USD] |
| A002       | EUR     | GBP       | [EUR, GBP] |

SQL equivalent:

```sql
SELECT
    account_id,
    ARRAY(primary, secondary) AS currencies
FROM accounts;
```

The Analyzer resolves the array's common element type. Mixing incompatible types can cause an analysis error or introduce implicit casts.

For financial arrays, explicitly cast elements to the intended decimal type.

## **3.2 Constructing structs**

```python
df.select(
    "transaction_id",

    F.struct(
        F.col("currency"),
        F.col("amount"),
        F.col("direction")
    ).alias("payment")
)
```

SQL equivalent:

```sql
SELECT
    transaction_id,

    NAMED_STRUCT(
        'currency', currency,
        'amount', amount,
        'direction', direction
    ) AS payment

FROM transactions;
```

`named_struct()` explicitly defines field names.

The resulting struct has a fixed schema even when individual field values are null.

## **3.3 Constructing maps**

```python
df.withColumn(
    "metadata",

    F.create_map(
        F.lit("source"),
        F.lit("M01"),

        F.lit("currency"),
        F.col("currency")
    )
)
```

SQL equivalent:

```sql
SELECT
    MAP(
        'source', 'M01',
        'currency', currency
    ) AS metadata
FROM transactions;
```

Use structs for stable business attributes and maps for genuinely dynamic metadata.

Do not model an entire financial transaction as `MAP<STRING,STRING>` merely to avoid schema design. Doing so sacrifices native type checking and complicates decimal and timestamp semantics.

## **3.4 Accessing nested struct fields**

These expressions are equivalent for a simple nested field:

```python
F.col("payment.amount")
```

```python
F.col("payment").getField("amount")
```

```python
F.col("payment")["amount"]
```

SQL:

```sql
SELECT
    payment.amount,
    payment.currency
FROM transactions;
```

For deeper nesting:

```python
F.col("customer.address.country")
```

The Analyzer resolves each field against the declared nested schema.

If the requested field does not exist, the query can fail during analysis rather than during distributed execution.

## **3.5 Array indexing**

Spark has multiple indexing conventions.

| Expression                       | Index convention |
| -------------------------------- | ---------------- |
| `array_column[0]`                | Zero-based       |
| `getItem(0)`                     | Zero-based       |
| `get(array_column,0)`            | Zero-based       |
| `element_at(array_column,1)`     | One-based        |
| `try_element_at(array_column,1)` | One-based        |

Consider:

```plaintext
["SGD", "USD", "EUR"]
```

Zero-based: 0

## **SGD**

One-based: 1Reverse: -3

Zero-based: 1

## **USD**

One-based: 2Reverse: -2

Zero-based: 2

## **EUR**

One-based: 3Reverse: -1

Examples:

```sql
SELECT
    ELEMENT_AT(ARRAY('SGD','USD','EUR'), 1),
    ELEMENT_AT(ARRAY('SGD','USD','EUR'), -1),
    TRY_ELEMENT_AT(ARRAY('SGD','USD','EUR'), 10);
```

Expected:

```plaintext
SGD | EUR | NULL
```

Index zero is invalid for `element_at()` and `try_element_at()`.

`try_element_at()` tolerates an out-of-bounds array index but does not make zero a valid index.

## **3.6 Map lookup**

```python
F.element_at(
    "metadata",
    F.lit("source")
)
```

SQL:

```sql
SELECT ELEMENT_AT(metadata, 'source')
FROM transactions;
```

A missing map key generally returns null.

This creates an ambiguity:

```plaintext
Map A: {"source": null}
Map B: {}
```

Both can return null when looking up `source`.

Use a key-existence test when the distinction matters:

```sql
MAP_CONTAINS_KEY(metadata, 'source')
```

## **3.7 Updating nested structures**

Struct fields can be added or replaced using `withField()`.

```python
df.withColumn(
    "payment",

    F.col("payment").withField(
        "currency",
        F.upper(
            F.col("payment.currency")
        )
    )
)
```

Remove a nested field:

```python
df.withColumn(
    "payment",
    F.col("payment").dropFields("legacy_code")
)
```

These operations construct new expressions. They do not mutate the original DataFrame in place.

# **4. Advanced array and map transformations**

## **4.1 Array function reference**

| Spark SQL function     | Purpose                        |
| ---------------------- | ------------------------------ |
| `ARRAY(...)`           | Construct array                |
| `SIZE(a)`              | Collection size                |
| `CARDINALITY(a)`       | Collection cardinality         |
| `ARRAY_CONTAINS(a,x)`  | Membership test                |
| `ARRAY_DISTINCT(a)`    | Remove duplicates              |
| `ARRAY_UNION(a,b)`     | Distinct union                 |
| `ARRAY_INTERSECT(a,b)` | Distinct intersection          |
| `ARRAY_EXCEPT(a,b)`    | Distinct difference            |
| `ARRAY_SORT(a)`        | Sort array                     |
| `SORT_ARRAY(a)`        | Sort ascending or descending   |
| `FLATTEN(a)`           | Remove one nesting level       |
| `ARRAYS_ZIP(a,b)`      | Combine corresponding elements |
| `ARRAY_JOIN(a,d)`      | Join elements into a string    |
| `SLICE(a,s,n)`         | Extract array subsequence      |
| `ARRAY_POSITION(a,x)`  | Find element position          |
| `ARRAY_COMPACT(a)`     | Remove null elements           |

API availability depends on the Spark version.

## **4.2 SIZE and CARDINALITY**

```sql
SELECT
    SIZE(ARRAY(10,20,30)),
    CARDINALITY(ARRAY(10,20,30));
```

Both return 3.

However, null collection behavior can depend on ANSI and legacy settings.

Under modern null-returning behavior:

| Input        | Size |
| ------------ | ---- |
| `[10,20,30]` | 3    |
| `[]`         | 0    |
| `[NULL]`     | 1    |
| NULL         | NULL |

Legacy configurations may return `-1` for a null collection.

Do not rely on environment defaults when implementing cardinality-based quality rules.

## **4.3 Array set operations**

Consider:

\\[ A=[SGD,USD,USD,EUR] \\]

\\[ B=[USD,GBP] \\]

| Distinct A       | SGD, USD, EUR      |
| ---------------- | ------------------ |
| Union            | SGD, USD, EUR, GBP |
| Intersection     | USD                |
| Difference A − B | SGD, EUR           |

PySpark:

```python
df.select(
    F.array_distinct("a").alias("distinct_a"),

    F.array_union("a", "b").alias("union"),

    F.array_intersect("a", "b")
        .alias("intersection"),

    F.array_except("a", "b")
        .alias("difference")
)
```

These are distinct set-like operations, not multiset operations.

For example, `array_intersect()` does not preserve the number of times a value appears in both arrays.

Never apply `array_distinct()` to monetary transaction amounts as a substitute for identity-based deduplication. Two legitimate transactions can have identical amounts.

## **4.4 Null semantics of ARRAY_CONTAINS**

SQL three-valued logic applies.

| Array        | Search value | Result |
| ------------ | ------------ | ------ |
| `[1,2,3]`    | 2            | TRUE   |
| `[1,2,3]`    | 4            | FALSE  |
| `[1,NULL,3]` | 4            | NULL   |
| `[1,NULL,3]` | 1            | TRUE   |
| NULL         | 1            | NULL   |

The third case is unknown because the null element could represent the searched value.

When filtering, both FALSE and NULL are excluded.

If the business contract treats unknown membership as false, explicitly use:

```python
F.coalesce(
    F.array_contains("values", 4),
    F.lit(False)
)
```

## **4.5 Sorting arrays**

```sql
SELECT ARRAY_SORT(ARRAY(30,10,20));
```

Result:

```plaintext
[10,20,30]
```

`array_sort()` normally places null elements at the end under its default ordering.

`sort_array()` has different null-placement behavior depending on sort direction.

Custom comparator:

```sql
SELECT ARRAY_SORT(
    ARRAY(30,10,20),

    (a,b) -> CASE
        WHEN a > b THEN -1
        WHEN a < b THEN 1
        ELSE 0
    END
);
```

Result:

```plaintext
[30,20,10]
```

For deterministic transaction ordering, sort using an explicit business key, such as transaction identity or posting timestamp plus a unique tie-breaker.

## **4.6 FLATTEN**

Input:

```plaintext
[[1,2],[3,4],[5]]
```

```sql
SELECT FLATTEN(
    ARRAY(
        ARRAY(1,2),
        ARRAY(3,4),
        ARRAY(5)
    )
);
```

Result:

```plaintext
[1,2,3,4,5]
```

`flatten()` removes one array nesting level.

It does not generate additional DataFrame rows.

For an input containing a null inner array, the result can be null rather than silently ignoring the missing collection.

## **4.7 ARRAYS_ZIP**

Suppose a payment API provides parallel arrays.

```plaintext
currencies = ["SGD","USD","EUR"]
amounts    = [100,200]
```

```python
F.arrays_zip(
    "currencies",
    "amounts"
)
```

Result:

```json
[
  {"currencies":"SGD","amounts":100},
  {"currencies":"USD","amounts":200},
  {"currencies":"EUR","amounts":null}
]
```

`arrays_zip()` aligns arrays by position and pads shorter arrays with nulls.

For financial data, unequal lengths should generally be validated before zipping.

```python
valid = df.filter(
    F.size("currencies")
    == F.size("amounts")
)
```

A null-padded result must not be mistaken for a valid payment.

## **4.8 Map functions**

| Function                | Purpose                               |
| ----------------------- | ------------------------------------- |
| `MAP_KEYS(m)`           | Extract keys                          |
| `MAP_VALUES(m)`         | Extract values                        |
| `MAP_ENTRIES(m)`        | Convert to array of key/value structs |
| `MAP_FROM_ENTRIES(a)`   | Construct map from entry structs      |
| `MAP_FROM_ARRAYS(k,v)`  | Construct map from parallel arrays    |
| `MAP_CONCAT(m1,m2)`     | Combine maps                          |
| `MAP_CONTAINS_KEY(m,k)` | Check key existence                   |

Example:

```sql
SELECT MAP_ENTRIES(
    MAP(
        'source','M01',
        'currency','SGD'
    )
);
```

Conceptual result:

```plaintext
[
    {key: "source", value: "M01"},
    {key: "currency", value: "SGD"}
]
```

The returned entry order should not be treated as a canonical order.

## **4.9 Map concatenation and key conflicts**

```sql
SELECT MAP_CONCAT(
    MAP('currency','SGD'),
    MAP('currency','USD')
);
```

The two maps contain conflicting values for the same key.

Applicable Spark map-construction functions can be affected by:

```python
spark.conf.get(
    "spark.sql.mapKeyDedupPolicy"
)
```

Common policies include:

```plaintext
EXCEPTION
LAST_WIN
```

For governed financial metadata, rejecting conflicting keys is generally safer than silently overwriting values.

## **4.10 Deterministic map canonicalization**

A map does not provide a reliable serialization order.

For a map with string keys and sortable string values:

```python
canonical_entries = F.array_sort(
    F.map_entries("metadata")
)
```

Then serialize the sorted entry array:

```python
F.to_json(canonical_entries)
```

This provides an explicit ordering rather than depending on the map's internal iteration order.

For nested maps with complex, non-orderable values, implement a recursive canonicalization contract instead of assuming that every entry struct is directly sortable.

# **5. Generator functions and row multiplication**

## **5.1 Generator execution model**

A scalar expression generally returns one value per input row.

A generator can return zero, one or many output rows.

\\[ G(r_i)=\\{r\_{i1},r\_{i2},\ldots,r\_{ik_i}\\} \\]

Total output cardinality:

\\[ N\_{out}=\sum\_{i=1}^{N\_{in}}k_i \\]

This is a fundamental distinction in Spark performance engineering.

## **5.2 EXPLODE**

```python
accounts.select(
    "account_id",

    F.explode("transactions")
        .alias("transaction")
)
```

SQL:

```sql
SELECT
    account_id,
    transaction
FROM accounts
LATERAL VIEW EXPLODE(transactions) e AS transaction;
```

A nested account containing three transactions produces three output rows.

Exploding a map produces key and value columns.

```python
df.select(
    "transaction_id",
    F.explode("metadata").alias("key", "value")
)
```

## **5.3 EXPLODE versus EXPLODE_OUTER**

| **Input array** | **EXPLODE** | **EXPLODE_OUTER** |
| --------------- | ----------- | ----------------- |
| [10,20]         | 2           | 2                 |
| []              | 0           | 1                 |
| NULL            | 0           | 1                 |
| [NULL]          | 1           | 1                 |

Outer generation preserves a placeholder row for an absent or empty collection.

For an outer generator:

\\[ N\_{outer}=\sum\_{i=1}^{N}\max(1,k_i) \\]

where null and empty collections are assigned \\(k_i=0\\).

This distinction is important for account coverage reports.

An account without transactions should appear in an account-level coverage report, but it must not create a fictitious financial transaction.

After `explode_outer()`, use:

```sql
COUNT(transaction.transaction_id)
```

rather than:

```sql
COUNT(*)
```

when counting actual transactions with non-null identities.

## **5.4 POSEXPLODE**

`posexplode()` also returns the original element position.

```python
accounts.select(
    "account_id",

    F.posexplode("transactions")
        .alias("position", "transaction")
)
```

Example:

| account_id | position | transaction_id |
| ---------- | -------- | -------------- |
| A001       | 0        | T001           |
| A001       | 1        | T002           |
| A001       | 2        | T003           |

Positions are zero-based.

`posexplode_outer()` additionally preserves null or empty collections with null placeholder positions and values.

Position can be useful for source-order auditing, but it is not automatically a permanent business identity.

## **5.5 INLINE**

`inline()` expands an array of structs directly into columns.

```sql
SELECT INLINE(
    ARRAY(
        NAMED_STRUCT('id','T001','amount',100),
        NAMED_STRUCT('id','T002','amount',200)
    )
);
```

Expected result:

| id   | amount |
| ---- | ------ |
| T001 | 100    |
| T002 | 200    |

Conceptually:

```plaintext
explode(array_of_structs)
    +
project(struct fields)
```

`inline_outer()` provides corresponding outer behavior in supported runtimes.

## **5.6 Cartesian row multiplication**

Consider one transaction with:

```plaintext
fees = [F1,F2,F3]
tags = [T1,T2,T3,T4]
```

Sequentially exploding both independent arrays can produce:

\\[ 3\times4=12 \\]

rows.

Two independent collections generate a Cartesian product within the parent record.

For \\(m\\) independent arrays:

\\[ N\_{out} = \sum\_{i=1}^{N} \prod\_{j=1}^{m}k\_{ij} \\]

This can produce severe cardinality amplification.

## **5.7 Interactive cardinality calculator**

### **Nested collection expansion model**

Parent rows: 10,000Elements in array A: 10Elements in array B: 5

Explode A only

# **100,000**

Explode both independently

# **500,000**

Zip then explode

# **100,000**

Cartesian amplification

# **50×**

Assumes constant array lengths. Zipping is appropriate only when the arrays have a genuine positional relationship.

## **5.8 Financial double-counting risk**

Suppose a transaction has an original amount of SGD 100 and three fees.

After exploding the fees:

| transaction_id | transaction_amount | fee |
| -------------- | ------------------ | --- |
| T001           | 100                | 1   |
| T001           | 100                | 2   |
| T001           | 100                | 3   |

Incorrect aggregation:

\\[ SUM(transaction\\\_amount)=300 \\]

Correct transaction total:

\\[ 100 \\]

Correct fee total:

\\[ 1+2+3=6 \\]

The correct solution is to preserve separate analytical grains:

```plaintext
Transaction fact
    Grain: one row per transaction

Fee fact
    Grain: one row per transaction fee
```

Do not use `SUM(DISTINCT transaction_amount)` as a general correction. Different transactions can legitimately have equal amounts.

# **6. Higher-order functions and native lambda expressions**

## **6.1 Higher-order function fundamentals**

Higher-order functions operate on collections using expressions supplied as arguments.

Mathematically, a transformation is:

\\[ Map(f,A)=[f(a_1),f(a_2),\ldots,f(a_n)] \\]

A filter is:

\\[ Filter(p,A)=[a_i\mid p(a_i)=TRUE] \\]

A reduction is:

\\[ Fold(f,z,A)=f(\ldots f(f(z,a_1),a_2),\ldots,a_n) \\]

Spark SQL supports these operations directly within its expression system.

This allows nested collection processing without necessarily generating relational rows.

## **6.2 TRANSFORM**

SQL:

```sql
SELECT TRANSFORM(
    ARRAY(10,20,30),
    x -> x * 2
);
```

Result:

```plaintext
[20,40,60]
```

PySpark:

```python
df.withColumn(
    "normalized_currencies",

    F.transform(
        "currencies",
        lambda x: F.upper(F.trim(x))
    )
)
```

A lambda can also receive the element index:

```python
F.transform(
    "values",
    lambda x, i: x + i
)
```

For `[10,20,30]`, the result is `[10,21,32]`.

## **6.3 FILTER**

```sql
SELECT FILTER(
    ARRAY(10,-20,30,-40),
    x -> x > 0
);
```

Result:

```plaintext
[10,30]
```

Banking example:

```python
accounts.withColumn(
    "sgd_transactions",

    F.filter(
        "transactions",

        lambda t:
            t["payment"]["currency"] == "SGD"
    )
)
```

The account remains one DataFrame row. Only the contents of its transaction array change.

A null predicate result is not retained by `filter()`.

## **6.4 AGGREGATE**

```sql
SELECT AGGREGATE(
    ARRAY(10,20,30),
    0,
    (acc,x) -> acc + x
);
```

Result:

```plaintext
60
```

Conceptual execution:

For financial arrays, explicitly control the accumulator type.

```python
from pyspark.sql import functions as F

sgd_total = F.aggregate(
    F.filter(
        "transactions",
        lambda t: t["payment"]["currency"] == "SGD"
    ),

    F.lit(0).cast("decimal(28,4)"),

    lambda acc, t: (
        acc + t["payment"]["signed_amount"]
    ).cast("decimal(28,4)")
)
```

The explicit cast ensures that the merge expression returns the same declared accumulator type.

Without it, decimal addition can derive a wider type, causing a higher-order function type mismatch.

The accumulator must have sufficient capacity for the maximum possible group total.

## **6.5 EXISTS and FORALL**

`exists()` implements an existential condition:

\\[ \exists x\in A:p(x) \\]

`forall()` implements a universal condition:

\\[ \forall x\in A:p(x) \\]

Banking examples:

```python
F.exists(
    "transactions",

    lambda t:
        t["payment"]["currency"] == "USD"
)
```

```python
F.forall(
    "transactions",

    lambda t:
        t["payment"]["amount"] >= 0
)
```

Under normal three-valued SQL semantics:

| Predicate results | EXISTS | FORALL |
| ----------------- | ------ | ------ |
| `[TRUE,TRUE]`     | TRUE   | TRUE   |
| `[TRUE,FALSE]`    | TRUE   | FALSE  |
| `[FALSE,FALSE]`   | FALSE  | FALSE  |
| `[FALSE,NULL]`    | NULL   | FALSE  |
| `[TRUE,NULL]`     | TRUE   | NULL   |
| `[NULL]`          | NULL   | NULL   |
| `[]`              | FALSE  | TRUE   |

The empty-array result for `forall()` is known as vacuous truth.

Therefore:

```sql
FORALL(transactions, t -> t.amount >= 0)
```

does not prove that the account contains at least one transaction.

If nonempty collections are required, validate both conditions.

## **6.6 ZIP_WITH**

```sql
SELECT ZIP_WITH(
    ARRAY(10,20,30),
    ARRAY(1,2,3),
    (a,b) -> a + b
);
```

Result:

```plaintext
[11,22,33]
```

If array lengths differ, shorter arrays are padded with nulls before the lambda is evaluated.

Example:

```sql
SELECT ZIP_WITH(
    ARRAY(10,20,30),
    ARRAY(1,2),
    (a,b) -> a + COALESCE(b,0)
);
```

Result:

```plaintext
[11,22,30]
```

The null-to-zero policy must be explicitly justified. For a missing FX rate, substituting zero would be financially incorrect.

## **6.7 TRANSFORM_KEYS**

```sql
SELECT TRANSFORM_KEYS(
    MAP('source','M01','currency','SGD'),
    (k,v) -> UPPER(k)
);
```

Result:

```plaintext
{"SOURCE":"M01","CURRENCY":"SGD"}
```

Key transformations can create collisions.

For example:

```plaintext
{"currency":"SGD","CURRENCY":"USD"}
```

Uppercasing both keys produces the same target key.

Detect or reject these conflicts before normalization.

## **6.8 TRANSFORM_VALUES**

```python
F.transform_values(
    "metadata",

    lambda k, v:
        F.trim(v)
)
```

The keys remain unchanged while values are transformed.

## **6.9 MAP_FILTER**

```python
F.map_filter(
    "metadata",

    lambda k, v:
        v.isNotNull()
)
```

This removes entries whose values are null.

It should only be used when explicit null entries have no distinct business meaning.

## **6.10 Native lambda expressions versus Python functions**

Consider:

```python
F.transform(
    "amounts",
    lambda x: x * 2
)
```

The Python lambda constructs a Spark `Column` expression. It does not execute as an ordinary Python function for every array element.

Conceptually:

Python lambdaColumn expressionconstructionUnresolved lambdaexpressionCatalyst lambda variablebindingNative collection expressionExecutor evaluates arrayelements

Important implications:

- No ordinary per-element Python UDF boundary is introduced by the native lambda.
- Catalyst can resolve types and nested fields.
- Arbitrary Python library functions cannot generally be embedded inside the lambda.
- Native higher-order functions do not guarantee whole-stage code generation for every expression or Spark version.

Some higher-order expressions have interpreted evaluation paths even when surrounding physical operators support code generation.

## **6.11 Higher-order functions versus explode and regroup**

Suppose we need to calculate a total for each account.

### **Strategy A — explode and regroup**

```python
result = (
    accounts
    .select(
        "account_id",
        F.explode("amounts").alias("amount")
    )
    .groupBy("account_id")
    .agg(F.sum("amount").alias("total"))
)
```

### **Strategy B — local collection aggregation**

```python
result = accounts.select(
    "account_id",

    F.aggregate(
        "amounts",
        F.lit(0).cast("long"),
        lambda acc, x: acc + x.cast("long")
    ).alias("total")
)
```

**Explode and regroup**

Useful for cross-parent relational operations.

**Local aggregation**

Avoids row expansion for within-parent calculations.

These strategies are equivalent only when each parent represents the complete intended aggregation group, or when subsequent partial results are correctly merged.

The local approach does not eliminate the need to examine every array element.

Its potential advantage is avoiding intermediate row construction, repeated parent columns and unnecessary redistribution.

# **7. JSON processing and semi-structured data engineering**

## **7.1 JSON data model**

JSON supports:

```plaintext
JSON value
├── Object
├── Array
├── String
├── Number
├── Boolean
└── Null
```

JSON does not directly provide Spark's richer types, such as:

```plaintext
DECIMAL(20,4)
DATE
TIMESTAMP_LTZ
TIMESTAMP_NTZ
BINARY
```

These require an explicit interpretation contract.

For example:

```json
{
  "amount": "125.4567",
  "posted_at": "2026-12-25T16:00:00Z"
}
```

The amount and timestamp are JSON strings, not native decimal and timestamp values.

## **7.2 JSON ingestion architecture**

Raw JSON bytesPreserve source hashDecode textParse JSON structureApply explicit nested schemaRecursive quality validationTyped Silver representationQuarantineRelational or nestedanalytical modelValidInvalid

Parsing, schema validation and business validation are distinct stages.

A syntactically valid JSON document can still contain invalid business data.

## **7.3 FROM_JSON**

`from_json()` parses a JSON string column into a declared complex type.

```python
raw = spark.createDataFrame(
    [
        (
            '{"transaction_id":"T001",'
            '"payment":{"currency":"SGD",'
            '"amount":"125.4567"}}',
        )
    ],
    "payload STRING"
)
```

Define an ingestion schema:

```python
schema = """
    transaction_id STRING,
    payment STRUCT<
        currency: STRING,
        amount: STRING
    >
"""
```

Parse:

```python
parsed = raw.withColumn(
    "record",
    F.from_json("payload", schema)
)
```

Access:

```python
parsed.select(
    "record.transaction_id",
    "record.payment.currency",
    "record.payment.amount"
)
```

For the banking pipeline, parsing amounts as strings first allows Lesson 20 validation to distinguish malformed, overflowing or over-scale decimal inputs before conversion.

## **7.4 TO_JSON**

```python
df.select(
    F.to_json(
        F.struct(
            "transaction_id",
            "payment",
            "metadata"
        )
    ).alias("payload")
)
```

`to_json()` serializes supported complex values into JSON strings.

Serialization options can affect:

- Timestamp formatting.
- Date formatting.
- Null-field inclusion.
- Timezone interpretation.
- Pretty printing.

For explicit null-field preservation:

```python
F.to_json(
    "record",
    options={
        "ignoreNullFields": "false"
    }
)
```

## **7.5 JSON round-trip semantics**

Consider:

\\[ R=Parse(Serialize(R)) \\]

This equality is achievable only under an appropriate schema and serialization contract.

Byte-level equality is a stronger requirement:

\\[ JSON_1=JSON_2 \\]

It can fail even when the decoded business values are identical.

For example:

```json
{"currency":"SGD","amount":100}
```

```json
{"amount":100,"currency":"SGD"}
```

These objects have the same associations but different byte representations.

Other causes of byte-level differences include whitespace, escape sequences, numeric formatting and null omission.

## **7.6 Canonicalization**

A deterministic canonicalization contract should define:

| Property          | Required policy                        |
| ----------------- | -------------------------------------- |
| Object keys       | Explicit ordering                      |
| Array elements    | Preserve semantic order                |
| Unicode           | Explicit normalization or preservation |
| Numbers           | Exact representation                   |
| Decimals          | Defined scale and encoding             |
| Timestamps        | Defined instant and format             |
| Nulls             | Explicit inclusion policy              |
| Duplicate keys    | Reject or explicitly resolve           |
| Nonfinite numbers | Reject for standard JSON               |

Our standalone laboratory uses a Python-specific deterministic JSON representation with sorted object keys and integer monetary units.

It is not a complete implementation of RFC 8785 JSON Canonicalization Scheme.

## **7.7 SCHEMA_OF_JSON**

```sql
SELECT SCHEMA_OF_JSON(
    '{"id":"T001","amount":100,"tags":["PAYMENT"]}'
);
```

Illustrative inferred type:

```plaintext
STRUCT<
    amount: BIGINT,
    id: STRING,
    tags: ARRAY<STRING>
>
```

PySpark:

```python
F.schema_of_json(
    F.lit(
        '{"id":"T001","amount":100}'
    )
)
```

This function is useful for exploration and schema discovery.

It is not a substitute for a governed production schema.

A sample containing only integer amounts might infer an integer type, even though future records contain fractional financial values.

## **7.8 GET_JSON_OBJECT**

```python
raw.select(
    F.get_json_object(
        "payload",
        "$.payment.currency"
    ).alias("currency")
)
```

SQL:

```sql
SELECT GET_JSON_OBJECT(
    payload,
    '$.payment.currency'
)
FROM raw_transactions;
```

This extracts a JSON path and returns a string representation.

Missing paths or malformed input can produce null.

It is useful for lightweight extraction, but repeated calls can introduce repeated parsing work.

## **7.9 JSON_TUPLE**

```sql
SELECT JSON_TUPLE(
    '{"id":"T001","currency":"SGD"}',
    'id',
    'currency'
);
```

Conceptual result:

```plaintext
T001 | SGD
```

`json_tuple()` extracts multiple top-level fields as string columns and is implemented as a generator expression.

It is not a general nested JSON-path parser.

## **7.10 Parse once versus repeated extraction**

Suppose a JSON payload has average length \\(L\\), and we extract \\(k\\) fields from each of \\(N\\) rows.

A simplified repeated-extraction work model:

\\[ W\_{repeated}\approx kNL \\]

A parse-once model:

\\[ W\_{once}\approx NL+kN \\]

For:

```plaintext
N = 20,000 rows
L = 1,024 bytes
k = 8 fields
```

Repeated full-payload examination:

\\[ 8\times20000\times1024 =163,840,000 \\]

byte visits.

Single full-payload examination:

\\[ 20000\times1024 =20,480,000 \\]

byte visits, plus field access.

0 MB45 MB90 MB135 MB180 MBRepeated extractionParse once

This is a theoretical upper-level work model, not an actual Spark benchmark.

Catalyst can optimize some JSON extraction patterns, and a parser may skip unnecessary fields. Inspect the actual execution plan and profile.

## **7.11 Malformed JSON handling**

Spark JSON parsing commonly supports modes such as:

| Mode          | Behavior                                                                  |
| ------------- | ------------------------------------------------------------------------- |
| PERMISSIVE    | Tolerate malformed records and capture information where configured       |
| FAILFAST      | Fail on malformed input                                                   |
| DROPMALFORMED | Available in applicable data-source reads, not supported by `from_json()` |

Example:

```python
schema = """
    transaction_id STRING,
    amount STRING,
    _corrupt_record STRING
"""

parsed = raw.withColumn(
    "record",

    F.from_json(
        "payload",
        schema,
        {
            "mode": "PERMISSIVE",
            "columnNameOfCorruptRecord":
                "_corrupt_record"
        }
    )
)
```

Classify:

```python
classified = parsed.withColumn(
    "rejection_reason",

    F.when(
        F.col("record").isNull(),
        F.lit("NULL_OR_UNPARSABLE_RECORD")
    )
    .when(
        F.col("record._corrupt_record").isNotNull(),
        F.lit("MALFORMED_JSON")
    )
    .when(
        F.col("record.transaction_id").isNull(),
        F.lit("MISSING_TRANSACTION_ID")
    )
)
```

A parser can return a struct containing null fields rather than a null struct. Checking only `record.isNull()` is insufficient.

## **7.12 Duplicate JSON keys**

Consider:

```json
{
  "amount": "100.0000",
  "amount": "900.0000"
}
```

Different parsers can resolve duplicate object names differently.

Some retain the last value, others retain the first, and others reject the document.

A financial ingestion contract should explicitly reject ambiguous duplicate keys where they can alter business meaning.

Our Python implementation detects duplicates before constructing the resulting dictionary.

## **7.13 Schema evolution**

Original schema:

```plaintext
STRUCT<
    transaction_id: STRING,
    amount: DECIMAL(20,4)
>
```

Evolved schema:

```plaintext
STRUCT<
    transaction_id: STRING,
    amount: DECIMAL(20,4),
    channel: STRING
>
```

Adding an optional field is often a compatible evolution.

| Change                    | Typical compatibility                         |
| ------------------------- | --------------------------------------------- |
| Add optional struct field | Often compatible                              |
| Add required field        | Requires migration/default policy             |
| Increase decimal capacity | Requires compatibility verification           |
| Change string to struct   | Generally breaking                            |
| Change array element type | Potentially breaking                          |
| Remove required field     | Breaking                                      |
| Rename field              | Requires explicit mapping or metadata support |
| Change field meaning      | Business-contract breaking                    |

JSON parsing schema evolution and Delta table schema evolution are separate concerns.

A Delta `mergeSchema` option does not automatically solve malformed JSON, ambiguous identities or incompatible business semantics.

## **7.14 VariantType**

Modern Apache Spark and Databricks runtimes support variant-oriented semi-structured representations in applicable versions.

A variant can represent heterogeneous JSON-like values without requiring every nested field to have a fixed type at ingestion time.

Illustrative SQL:

```sql
SELECT PARSE_JSON(
    '{"id":"T001","amount":125.4567}'
) AS payload;
```

Accessing a typed field where supported:

```sql
SELECT VARIANT_GET(
    payload,
    '$.id',
    'string'
)
FROM events;
```

Comparison:

| Representation  | Strength                                 | Limitation                                        |
| --------------- | ---------------------------------------- | ------------------------------------------------- |
| Raw JSON STRING | Exact original text can be preserved     | Repeated parsing                                  |
| Typed STRUCT    | Strong schema and efficient field access | Requires schema management                        |
| MAP             | Flexible homogeneous attributes          | Limited heterogeneous typing                      |
| VARIANT         | Flexible semi-structured representation  | Runtime support and typed extraction requirements |

For banking systems, a useful architecture is:

```plaintext
Bronze:
    Raw JSON and optional parsed variant

Silver:
    Validated typed structs and arrays

Gold:
    Explicit relational financial facts
```

A variant is not a replacement for business validation or immutable source preservation.

# **8. Catalyst, Tungsten and nested Parquet internals**

## **8.1 Nested expression resolution**

Consider:

```python
df.select(
    F.col("payment.amount")
)
```

Conceptually, Catalyst resolves:

```plaintext
UnresolvedAttribute(payment.amount)
                ↓
Resolve payment attribute
                ↓
Inspect StructType
                ↓
Find amount field ordinal
                ↓
GetStructField(payment, ordinal)
                ↓
Typed decimal expression
```

Once resolved, field access can use a field ordinal instead of repeatedly searching JSON field names.

## **8.2 Nested execution architecture**

SQL or PySpark nestedexpressionCatalyst AnalyzerGetStructField /GetArrayItem / GetMapValueLambda variable resolutionGenerator resolutionLogical optimizationPhysical Project or FilterGenerateExecInternalRow / ArrayData /MapData

The distinction between projection and generation is critical.

A nested field projection does not inherently change row cardinality. A generator does.

## **8.3 UnsafeRow**

In conventional JVM Spark SQL execution, `UnsafeRow` represents rows using a compact binary format.

Conceptually:

```plaintext
UnsafeRow
├── Null bitset
├── Fixed-width field slots
└── Variable-width region
    ├── Strings
    ├── Large decimals
    ├── Nested structs
    ├── Arrays
    └── Maps
```

For \\(n\\) fields, the null bitset width is typically:

\\[ B=8\left\lceil\frac{n}{64}\right\rceil \\]

The fixed-width field region is:

\\[ F=8n \\]

For a five-field row:

\\[ B=8,\qquad F=40 \\]

Therefore, the fixed portion occupies:

\\[ 48\ bytes \\]

before variable-width payloads.

This is an internal representation calculation, not the complete executor-memory cost of storing the row.

## **8.4 UnsafeArrayData**

`UnsafeArrayData` provides a binary representation for arrays.

Conceptually:

Fixed-width primitive elements can use compact element slots.

Variable-width elements require offset-and-length information referencing the corresponding payload.

For an illustrative array of 1,000 non-null `LongType` values:

\\[ Header=8 \\]

\\[ NullBitset=8\left\lceil\frac{1000}{64}\right\rceil=128 \\]

\\[ Elements=1000\times8=8000 \\]

Approximate binary array size:

\\[ 8+128+8000=8136\ bytes \\]

This excludes enclosing row overhead, memory alignment outside the array and runtime allocation costs.

## **8.5 UnsafeMapData**

A map can be represented using two associated arrays.

```plaintext
UnsafeMapData
├── Key array byte length
├── UnsafeArrayData: keys
└── UnsafeArrayData: values
```

Key 0

currency

SGD

Value 0

Key 1

source

M01

Value 1

Key 2

channel

API

Value 2

Corresponding key and value positions represent a map entry.

An important performance implication is that Spark's internal map representation is not necessarily a conventional hash table providing constant-time lookup.

Depending on the expression and execution implementation, map lookup can scan keys.

For a large dynamic map with \\(m\\) entries and \\(k\\) repeated lookups, a linear-search implementation can require:

\\[ O(km) \\]

work.

Large maps should not automatically be used as a substitute for indexed relational reference tables.

## **8.6 Nested field pruning**

Suppose a stored struct contains:

```plaintext
customer
├── id
├── name
├── address
├── contact
├── preferences
└── risk_profile
```

The query requires only:

```python
df.select("customer.id")
```

Nested schema pruning can allow compatible columnar readers to read only the required nested fields.

**Stored nested columns**

id

name

address

contact

preferences

risk_profile

**Required read**

customer.id

For Parquet and compatible data-source implementations, inspect the physical plan's `ReadSchema`.

A raw JSON string column cannot provide the same storage-level nested column pruning because its nested fields are encoded within one textual value.

## **8.7 Parquet nested representation**

Parquet uses a columnar representation derived from Dremel-style nested encoding.

Consider:

```plaintext
Account A001:
    transactions = [T001, T002]

Account A002:
    transactions = [T003]
```

A conceptual leaf-column representation is:

| Leaf value | Repetition level | Definition level |
| ---------- | ---------------- | ---------------- |
| T001       | 0                | Fully defined    |
| T002       | 1                | Fully defined    |
| T003       | 0                | Fully defined    |

Repetition levels indicate where repeated structures continue.

Definition levels indicate how much of the optional nested path is defined.

For a common three-level Parquet LIST encoding:

```plaintext
optional group transactions (LIST) {
    repeated group list {
        optional binary element (STRING);
    }
}
```

An illustrative level mapping is:

| Collection state | Definition level |
| ---------------- | ---------------- |
| Null list        | 0                |
| Empty list       | 1                |
| Null element     | 2                |
| Present element  | 3                |

Exact levels depend on the actual Parquet schema and optionality of the enclosing fields.

These levels allow Parquet to distinguish null collections, empty collections and null elements without storing the complete parent structure alongside every leaf value.

## **8.8 Nested Parquet advantages and limitations**

| Property                      | Raw JSON                  | Typed nested Parquet                     |
| ----------------------------- | ------------------------- | ---------------------------------------- |
| Parsing                       | Text parsing required     | Typed binary decoding                    |
| Column pruning                | Limited within raw string | Supported nested pruning where eligible  |
| Compression                   | General file compression  | Column-specific encoding and compression |
| Schema                        | Implicit or external      | Embedded physical schema                 |
| Original byte preservation    | Possible                  | Not generally preserved                  |
| Repeated field representation | JSON delimiters           | Repetition/definition levels             |

Nested Parquet is particularly useful when queries repeatedly access selected attributes from complex records.

It does not eliminate the need to manage extremely large individual arrays or maps.

## **8.9 Apache Spark source-code investigation**

The following components are the principal source-navigation targets for this lesson.

| Component                     | Investigation focus                      |
| ----------------------------- | ---------------------------------------- |
| `ArrayType.scala`             | Element type and nullability             |
| `MapType.scala`               | Key/value type contracts                 |
| `StructType.scala`            | Named nested schema                      |
| `complexTypeCreator.scala`    | Array, map and struct construction       |
| `complexTypeExtractors.scala` | Nested field and collection access       |
| `collectionOperations.scala`  | Array and map operations                 |
| `higherOrderFunctions.scala`  | Lambda binding and collection evaluation |
| `generators.scala`            | Explode, posexplode and inline           |
| `jsonExpressions.scala`       | JSON expressions                         |
| `JacksonParser.scala`         | JSON parsing                             |
| `UnsafeRow.java`              | Binary row representation                |
| `UnsafeArrayData.java`        | Binary array representation              |
| `UnsafeMapData.java`          | Binary map representation                |
| `GenerateExec.scala`          | Physical row generation                  |
| `NestedColumnAliasing.scala`  | Nested projection optimization           |
| `SchemaPruning.scala`         | Data-source nested schema pruning        |

Conceptual source investigation for `transform()`:

```plaintext
PySpark transform()
    ↓
Catalyst ArrayTransform
    ↓
Resolve lambda argument types
    ↓
Bind NamedLambdaVariable
    ↓
Evaluate array expression
    ↓
Iterate over elements
    ↓
Evaluate lambda body
    ↓
Construct result ArrayData
```

For `explode()`:

```plaintext
Explode expression
    ↓
Generator resolution
    ↓
Logical Generate
    ↓
Physical GenerateExec
    ↓
Evaluate generator for each input row
    ↓
Combine generated values with required parent columns
```

Source entry points:

- [Catalyst expressions](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/expressions?utm_source=chatgpt.com)
- [Catalyst optimizer](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/optimizer?utm_source=chatgpt.com)
- [Catalyst binary expressions](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/java/org/apache/spark/sql/catalyst/expressions?utm_source=chatgpt.com)
- [Spark SQL execution](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution?utm_source=chatgpt.com)

These are architectural source-investigation paths. A pinned upstream Spark version was not retrieved and inspected during this lesson, so they are not presented as verified line-by-line source traces.

# **9. Cardinality estimation, performance engineering and SQL Server comparisons**

## **9.1 Nested cardinality estimation**

Let \\(L\\) be the random variable representing the number of transactions per account.

For \\(N\\) accounts:

\\[ E[N\_{explode}]=N E[L] \\]

For 100,000 accounts with an average of 20 transactions:

\\[ E[N\_{explode}]=2,000,000 \\]

However, the average does not describe the distribution.

A small number of accounts can contain extremely large transaction arrays.

This introduces skew even when parent records are evenly distributed.

## **9.2 Actual banking workload skew**

The original 20,000-row M01 workload was grouped by account during the actual Lesson 22 experiment.

Original transactions

# **20,000**

Nested account records

# **2,000**

Mean array length

# **10**

Maximum array length

# **4,005**

The maximum-to-mean array-length ratio is:

\\[ SkewRatio=\frac{4005}{10}=400.5 \\]

One account contains:

\\[ \frac{4005}{20000}\times100 =20.025\\% \\]

of the entire transaction workload.

## **Transaction concentration by account**

Largest account

**4,005**

Other 1,999 accounts

**15,995**

This is measured from the original fixture data, not a hypothetical skew distribution.

It demonstrates an important architectural problem: nested grouping can concentrate previously distributed work into a single large record.

## **9.3 Why repartitioning may not solve nested skew**

Suppose one row contains an array of 4,005 transactions.

A repartition operation distributes rows, not individual elements inside a row.

```plaintext
Partition 0 → Account A001, 4,005 transactions
Partition 1 → Account A002, 8 transactions
Partition 2 → Account A003, 12 transactions
Partition 3 → Account A004, 6 transactions
```

Even with additional partitions, the large array remains inside one row until an operation splits or expands it.

Possible mitigations include:

- Keep transactions relational rather than constructing unbounded account arrays.
- Group by account and bounded reporting period.
- Introduce deterministic account-level chunks.
- Explode before repartitioning when relational processing is required.
- Use local aggregation when only bounded summaries are needed.

AQE skew-join handling does not automatically divide an arbitrary oversized nested record into independently executable elements.

## **9.4 Execution cost model**

Let:

- \\(N\\): parent rows.
- \\(M\\): total nested elements.
- \\(W_p\\): retained parent-column width.
- \\(W_e\\): element width.
- \\(C_e\\): element processing cost.

For explode-based processing:

\\[ W\_{CPU}\approx M C_e \\]

Potential materialized output size:

\\[ B\_{explode}\approx M(W_p+W_e) \\]

For local aggregation:

\\[ W\_{CPU}\approx M C_e \\]

Potential output size:

\\[ B\_{local}\approx N(W_p+W_a) \\]

where \\(W_a\\) is the accumulator-result width.

Both strategies still process the elements. Their intermediate materialization and redistribution costs can differ substantially.

### **Worked example**

Assume:

```plaintext
Parent rows:         2,000
Nested transactions: 20,000
Parent width:        128 bytes
Element width:       64 bytes
Accumulator width:   16 bytes
```

Exploded logical output:

\\[ 20000(128+64)=3,840,000\ bytes \\]

Local summary output:

\\[ 2000(128+16)=288,000\ bytes \\]

0 B1.5M B3M B4.5M BExploded recordsLocal summaries

The modeled size ratio is:

\\[ \frac{3840000}{288000}=13.33 \\]

This is an illustrative logical-size calculation. It is not measured Spark shuffle traffic or process memory.

## **9.5 Partial aggregation and algebraic correctness**

For a transaction set divided into account-level collections:

\\[ T=T_1\cup T_2\cup\ldots\cup T_n \\]

An additive reconciliation can be calculated using partial sums:

\\[ SUM(T)=\sum\_{i=1}^{n}SUM(T_i) \\]

Counts are also additive:

\\[ COUNT(T)=\sum\_{i=1}^{n}COUNT(T_i) \\]

For an average, the mergeable state is:

\\[ State_i=(SUM_i,COUNT_i) \\]

The correct global average is:

\\[ AVG(T)=\frac{\sum SUM_i}{\sum COUNT_i} \\]

Averaging account-level averages without weighting is generally incorrect.

For exact distinct counts, medians and percentiles, a simple scalar partial state is not necessarily sufficient.

## **9.6 SQL Server JSON comparison**

| Capability                    | SQL Server                        | Spark SQL                            |
| ----------------------------- | --------------------------------- | ------------------------------------ |
| Nested record                 | JSON document or relational model | StructType                           |
| Ordered collection            | JSON array                        | ArrayType                            |
| Dynamic attributes            | JSON object                       | MapType                              |
| Scalar JSON extraction        | `JSON_VALUE()`                    | `get_json_object()`                  |
| Object/array extraction       | `JSON_QUERY()`                    | `get_json_object()` or typed parsing |
| Relational expansion          | `OPENJSON()`                      | `explode()`                          |
| Preserve parent rows          | `OUTER APPLY`                     | `explode_outer()`                    |
| JSON generation               | `FOR JSON PATH`                   | `to_json()`                          |
| Explicit JSON schema          | `OPENJSON ... WITH`               | `from_json()`                        |
| Collection lambda expressions | Typically relational rewriting    | Native higher-order functions        |
| Semi-structured native type   | Version-dependent JSON support    | Version-dependent VariantType        |

## **9.7 SQL Server OPENJSON example**

```sql
DECLARE @payload NVARCHAR(MAX) = N'
{
    "account_id": "A001",
    "transactions": [
        {"id":"T001","amount":100.0000},
        {"id":"T002","amount":200.0000}
    ]
}';

SELECT
    JSON_VALUE(@payload, '$.account_id') AS account_id,
    t.transaction_id,
    t.amount
FROM OPENJSON(
    @payload,
    '$.transactions'
)
WITH (
    transaction_id VARCHAR(30) '$.id',
    amount DECIMAL(20,4) '$.amount'
) AS t;
```

Spark equivalent:

```sql
SELECT
    account_id,
    transaction.id,
    transaction.amount
FROM parsed_accounts
LATERAL VIEW EXPLODE(transactions) e AS transaction;
```

Both approaches normalize nested collections into relational rows.

## **9.8 CROSS APPLY versus OUTER APPLY**

SQL Server:

```sql
SELECT
    a.account_id,
    t.transaction_id
FROM accounts a
CROSS APPLY OPENJSON(a.payload, '$.transactions')
WITH (
    transaction_id VARCHAR(30) '$.id'
) t;
```

Accounts with no generated transactions are omitted.

Using `OUTER APPLY` preserves the parent row.

The corresponding Spark concepts are `explode()` and `explode_outer()`.

## **9.9 Optimizer comparison**

| Engineering concern    | SQL Server                              | Spark                                  |
| ---------------------- | --------------------------------------- | -------------------------------------- |
| Row expansion          | Apply/table-valued function             | Generate                               |
| Cardinality estimation | Relational optimizer estimates          | Logical and physical plan statistics   |
| Skew                   | Uneven parallel work                    | Uneven partitions and nested row sizes |
| JSON parsing CPU       | Scalar or table-valued JSON operations  | Native JSON expressions                |
| Memory pressure        | Query memory grants and operator memory | Executor execution memory              |
| Disk spill             | TempDB                                  | Executor spill storage                 |
| Nested storage pruning | Version/index/storage dependent         | Nested Parquet pruning where supported |

The diagnostic methodology from our database performance engineering and M03 Spark execution-analysis lessons remains applicable: identify the operator, quantify cardinality amplification, inspect resource consumption and validate financial correctness before and after optimization.

# **10. Actual implementation, regression tests and practical laboratories**

## **10.1 Lesson 22 implementation package**

The new nested-data laboratory has been implemented and executed using the original banking fixtures and the recovered Lesson 19–21 implementations.

**Lesson 22 — Nested Banking Data Laboratory**

Python implementation, JSON validation, reconciliation, collection experiments and actual test evidence.

Download lesson22-nested.zip

Package structure:

```plaintext
lesson22/
├── nested.py
├── test_nested.py
├── results.json
├── tests.txt
└── regression.txt
```

The package extends the previous engineering artifacts rather than duplicating or replacing the original fixtures.

## **10.2 Actual source verification**

| Source                          | Actual result  |
| ------------------------------- | -------------- |
| Manifest-covered original files | 11/11 verified |
| Golden transactions             | 100            |
| Normal workload transactions    | 20,000         |
| Original FX reference records   | 1,825          |
| Original CDC deliveries         | 114            |

The actual M03 package and Lessons 19–21 archives were extracted into a common working directory.

The new implementation directly imports the existing snapshot validation, typed aggregation, fixture verification and FX functions.

The earlier Lessons 13–18 implementations were recovered through M03 but their complete performance experiments were not rerun.

## **10.3 Derived nested banking representation**

The actual laboratory groups validated transactions by their original account identities.

Each transaction is represented using a nested payment struct and metadata map.

Illustrative derived record:

```json
{
  "account_id": "A001",
  "transactions": [
    {
      "id": "L02-T001",
      "payment": {
        "day": "2026-12-25",
        "currency": "SGD",
        "units": 10000
      },
      "metadata": {
        "source": "M01",
        "currency": "SGD"
      }
    }
  ]
}
```

The monetary representation uses exact scale-four integer units:

\\[ Amount=\frac{Units}{10000} \\]

Thus:

\\[ 10000\ units=1.0000 \\]

This is a derived analytical representation, not a complete replacement for the original raw transaction record. Source attributes not required for this experiment remain available in the original immutable fixtures.

## **10.4 Actual Python nested construction**

The implementation groups transactions and explicitly sorts both accounts and transaction identities.

```python
from collections import defaultdict


def nest(raw, rows):

    accounts = {
        r["transaction_id"]: r["account_id"]
        for r in raw
    }

    groups = defaultdict(list)

    for tid, day, cur, units in rows:

        groups[accounts[tid]].append({
            "id": tid,

            "payment": {
                "day": day,
                "currency": cur,
                "units": units
            },

            "metadata": {
                "source": "M01",
                "currency": cur
            }
        })

    return [
        {
            "account_id": account,

            "transactions": sorted(
                transactions,
                key=lambda t: t["id"]
            )
        }

        for account, transactions
        in sorted(groups.items())
    ]
```

The sorting contract ensures that reversing the original input order does not change the canonical nested output.

The transaction array is ordered by identity for this laboratory. It is not intended to represent chronological payment order.

## **10.5 Actual deterministic canonicalization**

```python
import json


def canonical(value):

    return json.dumps(
        value,
        sort_keys=True,
        separators=(",", ":"),
        ensure_ascii=False,
        allow_nan=False
    )
```

The canonical representation preserves array order while sorting object keys.

Financial values remain exact integers rather than binary floating-point numbers.

## **10.6 Actual duplicate-key detection**

```python
def pairs(items):

    result = {}

    for key, value in items:

        if key in result:
            raise ValueError(
                "DUPLICATE_KEY"
            )

        result[key] = value

    return result
```

The parser passes this function as `object_pairs_hook` to Python's JSON decoder.

Consequently, duplicate keys are detected before the dictionary would otherwise overwrite them.

## **10.7 Actual recursive structural validation**

The implemented parser validates:

```plaintext
Account envelope
    account_id: string
    transactions: array

Transaction element
    id: string
    payment: object
    metadata: map

Payment object
    day: string
    currency: string
    units: integer

Metadata map
    keys: strings
    values: strings or null
```

A particularly important Python detail:

```python
isinstance(True, int)
# True
```

The implementation instead uses:

```python
type(value) is int
```

This rejects JSON Boolean values in monetary integer fields.

The nested parser is a structural validator. Full transaction domain validation is performed upstream using the actual Lesson 20 snapshot validation. It does not independently reimplement every date, currency, identity or reference-integrity rule.

## **10.8 Actual malformed-record classification**

Seven deliberately invalid nested JSON inputs were executed.

| Test input category             | Actual rejection reason |
| ------------------------------- | ----------------------- |
| Incomplete JSON object          | MALFORMED_JSON          |
| Duplicate object key            | DUPLICATE_KEY           |
| Nonfinite JSON numeric constant | NONFINITE               |
| Invalid top-level envelope      | INVALID_ENVELOPE        |
| Null transaction element        | INVALID_ELEMENT         |
| Boolean monetary units          | INVALID_PAYMENT         |
| Numeric metadata value          | INVALID_MAP             |

Invalid test records

# **7**

Successfully classified

# **7 / 7**

These are additional synthetic structural test cases. They are separate from the six original M01 CDC quarantine records.

## **10.9 Actual JSON round-trip and cardinality results**

| Metric                           | Golden baseline | Normal workload | CDC live state |
| -------------------------------- | --------------- | --------------- | -------------- |
| Original transaction rows        | 100             | 20,000          | 101            |
| Nested account records           | 10              | 2,000           | 10             |
| Maximum array length             | 10              | 4,005           | 11             |
| Flattened transaction rows       | 100             | 20,000          | 101            |
| Reconciliation groups            | 4               | 75              | 5              |
| JSON payload bytes               | 13,022          | 2,624,805       | 13,149         |
| Canonical reverse-order equality | Passed          | Passed          | Passed         |
| JSON round-trip equality         | Passed          | Passed          | Passed         |

Nested parent records

Flattened transactions

05.5K11K16.5K22KGoldenNormalCDC live

The JSON byte counts represent the sum of the canonical UTF-8 document sizes, excluding line separators.

They should not be interpreted as a compression benchmark against the original source files because the derived representation contains a different field set.

## **10.10 Actual canonical fingerprints**

The laboratory calculated SHA-256 over the canonical documents joined by newline characters.

| Dataset         | SHA-256                                                            |
| --------------- | ------------------------------------------------------------------ |
| Golden baseline | `ea6a752c3ef7685192ba1b46ef4eeb6ef8067eee3cb195007502eabe36c16cf8` |
| Normal workload | `fe6338de952cf71586227161c0f4deb8f22784aabc2c8e5349b3cae4c2fb9a8c` |
| CDC live state  | `353d8d46de30e320447550bb1068ce30f41176fb1e07eccd517cef62f19aa6eb` |

These are new derived-output fingerprints. They do not replace the original M01 file-integrity hashes.

## **10.11 Actual array and map transformation experiments**

The standalone collection tests executed operations corresponding to distinct, intersection, filtering, transformation, reduction and map-value transformation.

```python
a = [1, 2, 2, 3]
b = [2, 4]

distinct = list(dict.fromkeys(a))

intersection = set(a) & set(b)

transformed = [
    x * 2
    for x in a
    if x > 1
]

total = sum(a)

metadata = {
    "a": 1,
    "b": 2
}

filtered_map = {
    k: v * 2
    for k, v in metadata.items()
    if v > 1
}
```

Actual results:

| Operation                | Result    |
| ------------------------ | --------- |
| Distinct                 | `[1,2,3]` |
| Intersection             | `{2}`     |
| Filter and transform     | `[4,4,6]` |
| Aggregate                | `8`       |
| Filter and transform map | `{"b":4}` |

These are Python equivalents for the tested inputs, not complete emulations of Spark's SQL null semantics or collection-function behavior.

## **10.12 Actual nested filtering results**

The laboratory counted SGD transactions directly inside each nested account collection.

| Dataset         | Total transactions | SGD transactions |
| --------------- | ------------------ | ---------------- |
| Golden baseline | 100                | 50               |
| Normal workload | 20,000             | 7,221            |
| CDC live state  | 101                | 50               |

For the normal workload:

\\[ SGD\ Selectivity=\frac{7221}{20000}=36.105\\% \\]

Filtering nested elements before expansion would therefore generate 7,221 SGD transaction rows rather than 20,000 rows.

The potential generated-row reduction is:

\\[ 1-\frac{7221}{20000}=63.895\\% \\]

The SGD membership count was actually measured. Native Spark generator work and runtime improvements remain to be measured.

## **10.13 Actual partial aggregation work experiment**

The new implementation calculates count and signed monetary totals within each account, grouped by business date and currency.

It then merges those partial states into the global reconciliation result.

```python
from collections import Counter

partial = []

for account in decoded:

    counts = Counter()
    units = Counter()

    for transaction in account["transactions"]:

        payment = transaction["payment"]

        key = (
            payment["day"]
            + "|"
            + payment["currency"]
        )

        counts[key] += 1
        units[key] += payment["units"]

    partial.extend(
        (key, counts[key], units[key])
        for key in counts
    )
```

Merge:

```python
counts = Counter()
units = Counter()

for key, count, amount in partial:

    counts[key] += count
    units[key] += amount
```

The merged result was compared against the existing Lesson 19 aggregation implementation.

All reconciliation groups matched exactly.

| Dataset         | Transaction records | Partial states | State-count reduction |
| --------------- | ------------------- | -------------- | --------------------- |
| Golden baseline | 100                 | 20             | 80.00%                |
| Normal workload | 20,000              | 12,247         | 38.765%               |
| CDC live state  | 101                 | 21             | 79.208%               |

Transaction-level inputs

Account-level partial states

05.5K11K16.5K22KGoldenNormalCDC live

For the normal workload:

\\[ Reduction=20000-12247=7753 \\]

\\[ ReductionRate=\frac{7753}{20000}=38.765\\% \\]

This is an actual intermediate-state count comparison, not a measured execution-time speedup or shuffle-byte reduction.

Spark can already perform partial aggregation after an explode operation, so the equivalent native Spark plan may achieve some of the same reductions.

## **10.14 Actual financial reconciliation**

The original manifest controls were verified before constructing the nested representations.

After JSON serialization, parsing and flattening, the recovered transactions were compared against the original typed transaction tuples.

The original-currency totals and Lesson 21 FX results matched exactly.

### **Golden baseline**

| Business date | Currency | Count | Original net |
| ------------- | -------- | ----- | ------------ |
| 2026-12-25    | SGD      | 25    | 115.0000     |
| 2026-12-25    | USD      | 25    | -140.0000    |
| 2026-12-26    | SGD      | 25    | 365.0000     |
| 2026-12-26    | USD      | 25    | -390.0000    |

### **FX reconciliation across datasets**

| Dataset         | SGD-equivalent net | Reconciliation |
| --------------- | ------------------ | -------------- |
| Golden baseline | -235.5000          | Exact match    |
| Normal workload | -55,436.8113       | Exact match    |
| CDC live state  | -197.9044          | Exact match    |

The FX results use the Lesson 21 row-level HALF_UP rounding policy at four decimal places.

No new valuation policy was introduced.

## **10.15 Actual CDC replay and nested final state**

The original four CDC batches were processed using the existing M01 SQLite engine.

## **Original CDC delivery accounting**

# **114 deliveries**

Applied

**105**

Duplicate

**2**

Stale

**1**

Quarantined

**6**

The original quarantine reasons remain:

| Rejection reason        | Count |
| ----------------------- | ----- |
| INVALID_AMOUNT          | 2     |
| MISSING_ID              | 1     |
| MISSING_OR_AMBIGUOUS_FX | 1     |
| ORPHAN_ACCOUNT          | 1     |
| VERSION_CONFLICT        | 1     |

The final state contains 101 live transactions and one tombstone.

The 101 live transactions were converted into ten nested account records and then flattened back into 101 transaction records.

All five original final-state reconciliation groups passed.

All four committed batches were replayed again, returning `REPLAY`, and the final report remained unchanged.

The financial publication gate remains **BLOCKED** because the six original critical exceptions are unresolved.

## **10.16 Actual regression testing**

Tests executed during Lesson 22

# **11 / 11 passed**

**Lesson 22 nested-data tests**

6/6 passed · 1.244 seconds

**Lesson 21 scalar and FX regression**

5/5 passed · 7.301 seconds

| New test                             | Actual result |
| ------------------------------------ | ------------- |
| Canonical object ordering            | Passed        |
| Array and map operations             | Passed        |
| Duplicate JSON key rejection         | Passed        |
| Empty transaction array acceptance   | Passed        |
| Null transaction array rejection     | Passed        |
| Original fixture and CDC integration | Passed        |

The complete earlier engineering regression suite was not rerun.

The recorded durations are local test-suite elapsed times, not Spark performance measurements.

## **10.17 Reproduce the actual implementation**

Extract the previous packages and the new package into a common directory.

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
```

Run:

```bash
cd banking-engineering

python lesson22/nested.py
```

Execute tests:

```bash
cd lesson22

python -m unittest -v
```

The implementation uses standard-library Python, the previous engineering modules and available IANA timezone data.

Do not disable Python assertions when running the laboratory.

## **10.18 Practical PySpark laboratory A — explicit nested schema**

The following native Spark and Databricks laboratories are prepared for execution. They were not executed against a live Spark runtime during this lesson.

```python
from decimal import Decimal
from pyspark.sql import functions as F
from pyspark.sql.types import *

payment_type = StructType([
    StructField(
        "currency", StringType(), False
    ),
    StructField(
        "signed_amount",
        DecimalType(20, 4),
        False
    )
])

transaction_type = StructType([
    StructField(
        "id", StringType(), False
    ),
    StructField(
        "payment", payment_type, False
    )
])

schema = StructType([
    StructField(
        "account_id", StringType(), False
    ),
    StructField(
        "transactions",
        ArrayType(
            transaction_type,
            containsNull=False
        ),
        True
    )
])
```

Construct test data:

```python
accounts = spark.createDataFrame(
    [
        (
            "A001",
            [
                ("T001", ("SGD", Decimal("100.0000"))),
                ("T002", ("USD", Decimal("-50.0000")))
            ]
        ),
        ("A002", []),
        ("A003", None)
    ],
    schema
)

accounts.printSchema()
accounts.show(truncate=False)
```

## **10.19 Practical laboratory B — generator cardinality**

```python
flat = accounts.select(
    "account_id",
    F.explode("transactions")
        .alias("transaction")
)

outer = accounts.select(
    "account_id",
    F.explode_outer("transactions")
        .alias("transaction")
)
```

Expected assertions:

```python
assert accounts.count() == 3
assert flat.count() == 2
assert outer.count() == 4
```

Check transaction counts:

```python
outer.agg(
    F.count("*").alias("generated_rows"),

    F.count("transaction.id")
        .alias("actual_transactions")
).show()
```

Expected:

```plaintext
generated_rows      = 4
actual_transactions = 2
```

## **10.20 Practical laboratory C — higher-order financial aggregation**

```python
sgd_transactions = F.filter(
    "transactions",

    lambda t:
        t["payment"]["currency"] == "SGD"
)
```

Calculate SGD net per account:

```python
local_totals = accounts.select(
    "account_id",

    F.aggregate(
        sgd_transactions,

        F.lit(0).cast("decimal(28,4)"),

        lambda acc, t: (
            acc + t["payment"]["signed_amount"]
        ).cast("decimal(28,4)")

    ).alias("sgd_net")
)
```

Expected:

| account_id | sgd_net  |
| ---------- | -------- |
| A001       | 100.0000 |
| A002       | 0.0000   |
| A003       | NULL     |

The distinction between empty and absent collections is intentionally preserved.

## **10.21 Practical laboratory D — map transformations**

```python
metadata = spark.sql("""
    SELECT MAP(
        'source', ' M01 ',
        'currency', 'sgd',
        'optional', CAST(NULL AS STRING)
    ) AS attributes
""")
```

Transform:

```python
result = metadata.select(
    F.map_keys("attributes")
        .alias("keys"),

    F.map_entries("attributes")
        .alias("entries"),

    F.transform_values(
        "attributes",
        lambda k, v: F.trim(v)
    ).alias("trimmed"),

    F.map_filter(
        "attributes",
        lambda k, v: v.isNotNull()
    ).alias("nonnull")
)
```

Inspect:

```python
result.show(truncate=False)
result.explain("extended")
```

## **10.22 Practical laboratory E — JSON round-trip**

```python
serialized = accounts.select(
    F.to_json(
        F.struct(
            "account_id",
            "transactions"
        ),
        {"ignoreNullFields": "false"}
    ).alias("payload")
)
```

Decode:

```python
decoded = (
    serialized
    .select(
        F.from_json(
            "payload",
            schema
        ).alias("record")
    )
    .select("record.*")
)
```

Verify typed value equivalence:

```python
assert accounts.exceptAll(decoded).count() == 0

assert decoded.exceptAll(accounts).count() == 0
```

Inspect both schemas separately.

JSON parsing can relax nullability metadata, so value equivalence does not necessarily establish identical schema nullability contracts.

## **10.23 Practical laboratory F — malformed JSON**

```python
raw = spark.createDataFrame(
    [
        ('{"id":"T001","amount":"100.0000"}',),
        ('{"id":"T002","amount":"invalid"}',),
        ('{"id":"T003"',),
        ('{"amount":"100.0000"}',),
        ('null',)
    ],
    "payload STRING"
)
```

Parse:

```python
parsed = raw.withColumn(
    "record",

    F.from_json(
        "payload",

        """
            id STRING,
            amount STRING,
            _corrupt_record STRING
        """,

        {
            "mode": "PERMISSIVE",
            "columnNameOfCorruptRecord":
                "_corrupt_record"
        }
    )
)
```

Apply tolerant decimal conversion:

```python
parsed = parsed.withColumn(
    "typed_amount",

    F.expr(
        "try_cast(record.amount AS DECIMAL(20,4))"
    )
)
```

Classify:

```python
classified = parsed.withColumn(
    "reason",

    F.when(
        F.col("record").isNull(),
        "NULL_OR_UNPARSABLE_RECORD"
    )
    .when(
        F.col("record._corrupt_record").isNotNull(),
        "MALFORMED_JSON"
    )
    .when(
        F.col("record.id").isNull(),
        "MISSING_ID"
    )
    .when(
        F.col("typed_amount").isNull(),
        "INVALID_AMOUNT"
    )
)
```

For production use, additionally apply the Lesson 20 amount-scale, sign, identity and reference-integrity rules.

## **10.24 Practical Databricks Free Edition laboratory — original banking workload**

Reuse the established governed hierarchy:

```plaintext
workspace
├── banking_bronze
│   └── m01_fixtures
├── banking_silver
├── banking_gold
└── banking_control
```

Start from the validated `accepted` DataFrame produced by Lesson 20, with Lesson 21 temporal and decimal semantics preserved.

Construct the nested transaction struct:

```python
transactions = accepted.select(
    "account_id",

    F.struct(
        F.col("transaction_id").alias("id"),

        F.struct(
            "business_date",
            "currency",
            "signed_amount"
        ).alias("payment"),

        F.create_map(
            F.lit("source"),
            F.lit("M01"),

            F.lit("currency"),
            F.col("currency")
        ).alias("metadata")

    ).alias("transaction")
)
```

Group by account:

```python
nested = (
    transactions
    .groupBy("account_id")
    .agg(
        F.collect_list("transaction")
            .alias("transactions")
    )
)
```

`collect_list()` does not guarantee a deterministic ordering after distributed aggregation.

Because the transaction struct contains a map, default struct ordering is not appropriate. Use an explicit comparator based on transaction identity:

```python
nested = nested.withColumn(
    "transactions",

    F.array_sort(
        "transactions",

        lambda a, b:
            F.when(a["id"] < b["id"], -1)
            .when(a["id"] > b["id"], 1)
            .otherwise(0)
    )
)
```

This assumes transaction IDs have already passed uniqueness validation.

## **10.25 Practical laboratory G — nested cardinality profiling**

```python
profile = nested.select(
    "account_id",

    F.size("transactions")
        .alias("array_length")
)
```

```python
profile.agg(
    F.count("*").alias("accounts"),

    F.sum("array_length")
        .alias("transactions"),

    F.avg("array_length")
        .alias("mean_length"),

    F.max("array_length")
        .alias("max_length"),

    F.percentile_approx(
        "array_length",
        [0.50, 0.95, 0.99]
    ).alias("percentiles")
).show(truncate=False)
```

For the original normal workload, the expected controls from the actual Python experiment are:

```plaintext
accounts      = 2,000
transactions  = 20,000
mean_length   = 10
max_length    = 4,005
```

The percentile values must be measured in the native Spark laboratory; they were not calculated in the actual standalone experiment.

## **10.26 Practical laboratory H — filter before explode**

Strategy A:

```python
after_explode = (
    nested
    .select(
        "account_id",

        F.explode("transactions")
            .alias("transaction")
    )
    .filter(
        F.col("transaction.payment.currency")
        == "SGD"
    )
)
```

Strategy B:

```python
before_explode = nested.select(
    "account_id",

    F.explode(
        F.filter(
            "transactions",

            lambda t:
                t["payment"]["currency"] == "SGD"
        )
    ).alias("transaction")
)
```

Expected output:

```plaintext
7,221 rows
```

for both strategies on the original normal workload.

Compare:

```python
def comparable(df):
    return df.select(
        "account_id",
        F.col("transaction.id").alias("id"),
        F.col("transaction.payment").alias("payment")
    )

a = comparable(after_explode)
b = comparable(before_explode)

assert a.exceptAll(b).count() == 0
assert b.exceptAll(a).count() == 0
```

The comparison projects out the metadata map because set operations on map-containing schemas are restricted in applicable Spark versions.

Inspect:

```python
after_explode.explain("formatted")
before_explode.explain("formatted")
```

Determine whether Catalyst already performs an equivalent optimization.

## **10.27 Practical laboratory I — financial reconciliation after explode**

```python
flat = nested.select(
    "account_id",

    F.explode("transactions")
        .alias("transaction")
)
```

```python
restored = flat.select(
    "account_id",

    F.col("transaction.id")
        .alias("transaction_id"),

    F.col("transaction.payment.business_date")
        .alias("business_date"),

    F.col("transaction.payment.currency")
        .alias("currency"),

    F.col("transaction.payment.signed_amount")
        .alias("signed_amount")
)
```

Reconcile:

```python
def reconcile(df):

    return (
        df.groupBy(
            "business_date",
            "currency"
        )
        .agg(
            F.count("*")
                .alias("transaction_count"),

            F.sum("signed_amount")
                .alias("net_amount")
        )
    )
```

```python
expected = reconcile(accepted)
actual = reconcile(restored)

assert expected.exceptAll(actual).count() == 0
assert actual.exceptAll(expected).count() == 0

assert restored.count() == accepted.count()
```

Then reapply the Lesson 21 FX reference join and valuation policy.

Expected normal-workload SGD valuation:

```plaintext
-55436.8113
```

Compare all date/currency groups, not only the grand total.

## **10.28 Practical laboratory J — nested Parquet and field pruning**

Create a disposable laboratory dataset in a permitted storage location.

```python
path = (
    "/Volumes/workspace/banking_bronze/"
    "m01_fixtures/lesson22_nested_lab"
)

nested.write.mode("errorifexists").parquet(path)
```

This uses a new subdirectory rather than overwriting the original fixtures.

Read:

```python
stored = spark.read.parquet(path)
```

Project only required fields:

```python
projected = stored.select(
    "account_id",
    "transactions.id"
)

projected.explain("formatted")
```

Investigate the `ReadSchema` to determine whether nested field pruning occurred.

Compare with:

```python
stored.select(
    "account_id",
    "transactions"
).explain("formatted")
```

The actual pruning behavior depends on the runtime, data-source reader and optimization settings.

## **10.29 Practical laboratory K — M03 execution-plan forensics**

For each strategy, collect applicable native metrics.

| Metric                   | Engineering purpose                 |
| ------------------------ | ----------------------------------- |
| Input parent rows        | Establish original grain            |
| Generated rows           | Measure cardinality amplification   |
| Output rows              | Verify filtering and reconciliation |
| Maximum array length     | Identify nested skew                |
| Task p50/p95/p99         | Identify stragglers                 |
| Peak execution memory    | Detect large collection pressure    |
| Shuffle write/read bytes | Quantify redistribution             |
| Spill bytes              | Detect memory pressure              |
| ReadSchema               | Verify nested field pruning         |
| CPU time                 | Compare expression execution cost   |
| AQE plan changes         | Identify adaptive decisions         |

Potential plan operators:

```plaintext
Project
Filter
Generate
ObjectHashAggregate
SortAggregate
HashAggregate
Exchange
FileScan parquet
AdaptiveSparkPlan
```

Use the established M03 methodology and materialize equivalent outputs before comparing runtime measurements.

A plain `count()` benchmark can be misleading because Catalyst may prune expensive expressions that are unnecessary for counting rows.

# **11. Troubleshooting, anti-patterns and enterprise production architecture**

## **11.1 Common nested transformation failures**

| Symptom                           | Likely cause                      | Engineering resolution                     |
| --------------------------------- | --------------------------------- | ------------------------------------------ |
| Cannot resolve nested field       | Schema mismatch                   | Inspect explicit nested schema             |
| Array index exception             | Incorrect indexing convention     | Use correct index or tolerant access       |
| Null map lookup                   | Missing key or null value         | Check key existence separately             |
| Duplicate map key error           | Conflicting metadata              | Reject or explicitly resolve conflicts     |
| Unexpected null array             | Null propagation                  | Define collection null policy              |
| Parent records disappear          | Ordinary explode                  | Use outer generator where appropriate      |
| Transaction count increases       | Multiple independent explosions   | Validate analytical grain                  |
| Financial totals multiply         | Repeated parent monetary values   | Aggregate at correct grain                 |
| One task runs much longer         | Oversized nested collection       | Chunk or normalize large collections       |
| JSON parsing produces null fields | Malformed or incompatible input   | Capture corrupt records and validate       |
| JSON hashes change                | Serialization order differences   | Define canonical representation            |
| Lambda type mismatch              | Accumulator type changed          | Explicitly cast merge result               |
| Excessive JSON CPU                | Repeated parsing                  | Parse once into typed representation       |
| Large aggregation memory          | Unbounded collect_list            | Bound group size or retain relational data |
| Replay ordering differs           | Nondeterministic collection order | Explicit deterministic sorting             |

## **11.2 Anti-pattern — unbounded account history arrays**

Consider:

```python
transactions.groupBy("account_id").agg(
    F.collect_list(
        F.struct("*")
    ).alias("history")
)
```

This constructs a potentially unbounded collection of every transaction belonging to each account.

For an account with ten million transactions, a single resulting row could become extremely large.

Potential consequences include:

- Aggregation-state memory pressure.
- Executor garbage collection.
- Large serialized records.
- Uneven task duration.
- Reduced parallelism.
- Out-of-memory failures.
- Expensive rewrites when new transactions arrive.

A safer representation for bounded analytical collections is:

```plaintext
account_id
business_date
chunk_id
transactions
```

Alternatively, preserve the transaction fact table and calculate account summaries without constructing complete transaction arrays.

## **11.3 Anti-pattern — collecting all records to the driver**

```python
all_accounts = nested.collect()
```

This transfers every nested record into driver memory.

The nested parent-row count can appear small while the total number of embedded transactions is enormous.

For example:

```plaintext
Parent rows:          2,000
Embedded transactions: 20,000
```

The driver receives the embedded data as well as the parent records.

Use bounded sampling, distributed aggregation or governed table writes instead.

## **11.4 Anti-pattern — deduplicating transactions using ARRAY_DISTINCT**

```python
F.array_distinct("transactions")
```

This compares complete array element values according to the applicable Spark equality semantics.

It does not implement our M01 transaction identity and source-version contract.

Correct CDC deduplication requires:

```plaintext
Transaction identity
    +
Source version
    +
Canonical payload comparison
    +
Conflict classification
    +
Tombstone handling
```

Apply the Lesson 20 identity and quality rules before constructing nested collections.

## **11.5 Anti-pattern — silently replacing null arrays**

```python
F.coalesce(
    "transactions",
    F.array()
)
```

This converts an unknown or absent collection into a known empty collection.

The two states can have different meanings:

```plaintext
NULL:
    Transaction information was unavailable.

[]:
    The account was confirmed to have no transactions.
```

Only apply this conversion when the business contract explicitly treats them as equivalent.

## **11.6 Anti-pattern — hashing unordered collections**

```python
F.sha2(
    F.to_json("metadata"),
    256
)
```

This does not necessarily provide a stable semantic fingerprint across serialization implementations or different map construction orders.

A better approach for simple string maps:

```python
F.sha2(
    F.to_json(
        F.array_sort(
            F.map_entries("metadata")
        )
    ),
    256
)
```

For more complex structures, define recursive canonicalization.

Continue to preserve the original raw payload hash separately.

## **11.7 Anti-pattern — exploding multiple arrays without a grain contract**

Consider a transaction with three fees and four authorization events.

If the two arrays are independently expanded into one table, twelve rows may result.

A better model:

Each child table preserves its own business identity and foreign-key relationship.

## **11.8 Enterprise banking medallion architecture**

Payment API / CDC / EventStreamBronze raw payloadRaw hash and sourcemetadataJSON structural parsingNested schema validationLesson 20 domain andidentity validationQuarantineSilver typed transactionsLesson 21 scalar and FXtransformationsBounded nested analyticalcollectionsRelational transaction factsHigher-order transformationsControlled normalizationFinancial reconciliationPublication controlGold financial reportingInvestigation and replayInvalidInvalidApprovedBlocked

## **11.9 Recommended storage decisions**

| Banking data                         | Recommended representation             |
| ------------------------------------ | -------------------------------------- |
| Original payment event               | Immutable JSON or binary payload       |
| Stable payment instruction           | Typed struct                           |
| Transaction audit attributes         | Map with controlled keys and values    |
| Small bounded fee collection         | Array of structs                       |
| Complete account transaction history | Relational transaction fact            |
| Unknown API extension attributes     | Raw JSON or supported variant          |
| Financial reporting                  | Typed relational facts                 |
| Source before/after CDC images       | Nested structs with operation metadata |
| Business calendar                    | Relational reference dimension         |
| Exchange-rate reference              | Typed relational reference table       |

The fundamental decision is whether the nested collection is a bounded business object or an unbounded relationship.

## **11.10 Production observability**

A nested-data pipeline should expose metrics beyond ordinary input and output row counts.

| Metric                     | Purpose                               |
| -------------------------- | ------------------------------------- |
| Parent record count        | Establish source envelope cardinality |
| Total nested element count | Establish actual business volume      |
| Null collection count      | Detect missing source information     |
| Empty collection count     | Distinguish known empty relationships |
| Null element count         | Detect structural defects             |
| Maximum collection length  | Detect oversized records              |
| Collection length p95/p99  | Detect developing skew                |
| Duplicate key count        | Detect ambiguous metadata             |
| Malformed JSON count       | Monitor parser failures               |
| Schema mismatch count      | Monitor contract evolution            |
| Generated row count        | Detect row multiplication             |
| Canonical fingerprint      | Validate deterministic output         |
| Original-currency net      | Financial integrity                   |
| Converted-currency net     | FX valuation integrity                |

These metrics should be recorded with source snapshot identifiers, schema versions and transformation-policy identifiers.

# **12. Lesson completion, references and next lesson**

## **12.1 Engineering completion status**

| Engineering objective                | Status                        |
| ------------------------------------ | ----------------------------- |
| Original fixture integrity           | 11/11 verified                |
| Original golden baseline             | 100 transactions processed    |
| Original normal workload             | 20,000 transactions processed |
| Original FX reference reuse          | 1,825 records                 |
| Nested account construction          | Executed                      |
| Recursive structural validation      | Executed                      |
| JSON round-trip validation           | Passed                        |
| Deterministic canonicalization       | Passed                        |
| Reverse-order reproducibility        | Passed                        |
| SHA-256 output fingerprints          | Generated                     |
| Array and map transformation tests   | Passed                        |
| Malformed JSON classification        | 7/7 classified                |
| Flattening cardinality accounting    | Passed                        |
| Actual nested skew measurement       | Executed                      |
| Partial aggregation comparison       | Executed                      |
| Original-currency reconciliation     | Exact match                   |
| Lesson 21 FX reconciliation          | Exact match                   |
| Original CDC replay                  | Passed                        |
| Committed-batch replay               | Passed                        |
| New and previous regression tests    | 11/11 passed                  |
| Native PySpark laboratories          | Pending                       |
| Databricks Free Edition laboratories | Pending                       |
| Native Spark execution metrics       | Pending                       |

## **12.2 Actual evidence versus conceptual architecture**

The Python implementation, JSON parsing, nested grouping, canonicalization, cardinality accounting, financial reconciliation and regression tests were actually executed.

The original banking fixtures and previous engineering modules were reused rather than regenerated.

The following limitations and implementation decisions should be retained with the engineering evidence:

- The derived nested representation uses exact scale-four integer monetary units and contains only the fields needed for this laboratory.
- Arrays are sorted by transaction identity for deterministic serialization, rather than chronological ordering.
- The structural JSON validator relies on the upstream Lesson 20 implementation for full financial domain validation.
- The canonicalization function is a controlled Python representation, not a complete cross-language JSON canonicalization standard.
- The execution-work experiment measures intermediate record counts, not native Spark runtime, shuffle bytes or executor memory.
- The complete earlier M03 performance experiments and regression suite were not rerun.
- Native Spark execution, Databricks acceptance, nested Parquet pruning and pinned upstream source-code verification remain pending.

## **12.3 Most important actual engineering findings**

Original 20,000-row banking workload

# **2,000**

Nested account records

# **4,005**

Largest transaction array

# **400.5×**

Maximum-to-mean array length

# **38.765%**

Partial-state count reduction

Exact SGD-equivalent reconciliation after nesting, JSON round-trip and flattening

# **−55,436.8113 SGD**

The experiment demonstrates that nested data can reduce the number of top-level records while simultaneously increasing per-record skew.

Fewer DataFrame rows do not necessarily mean less computational work.

## **12.4 Core engineering takeaways**

| Principle                                       | Engineering implication                |
| ----------------------------------------------- | -------------------------------------- |
| Structs provide explicit typed contracts        | Use them for stable business entities  |
| Arrays represent ordered collections            | Preserve meaningful element order      |
| Maps represent dynamic associations             | Do not assume stable key ordering      |
| Null and empty are different                    | Preserve business semantics            |
| Generators change cardinality                   | Calculate expansion before execution   |
| Higher-order functions operate within rows      | Avoid unnecessary relational expansion |
| JSON parsing is not business validation         | Apply recursive quality rules          |
| Nested grouping can amplify skew                | Bound collection sizes                 |
| Parquet supports nested columnar representation | Exploit eligible field pruning         |
| Financial facts require explicit grain          | Prevent monetary duplication           |
| Canonicalization must be deterministic          | Enable reproducible replay             |

## **12.5 Official references**

### **Apache Spark**

| Reference                                                                                                                            | Subject                                  |
| ------------------------------------------------------------------------------------------------------------------------------------ | ---------------------------------------- |
| [Spark SQL data types](https://spark.apache.org/docs/latest/sql-ref-datatypes.html?utm_source=chatgpt.com)                           | Complex data types                       |
| [Built-in SQL functions](https://spark.apache.org/docs/latest/sql-ref-functions-builtin.html?utm_source=chatgpt.com)                 | Collection, generator and JSON functions |
| [PySpark functions API](https://spark.apache.org/docs/latest/api/python/reference/pyspark.sql/functions.html?utm_source=chatgpt.com) | DataFrame function reference             |
| [Spark SQL JSON data source](https://spark.apache.org/docs/latest/sql-data-sources-json.html?utm_source=chatgpt.com)                 | JSON ingestion                           |
| [Spark SQL Parquet data source](https://spark.apache.org/docs/latest/sql-data-sources-parquet.html?utm_source=chatgpt.com)           | Nested columnar storage                  |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)              | Optimization                             |
| [Apache Spark source repository](https://github.com/apache/spark?utm_source=chatgpt.com)                                             | Internal implementations                 |

### **Databricks**

| Reference                                                                                                                      | Subject                       |
| ------------------------------------------------------------------------------------------------------------------------------ | ----------------------------- |
| [SQL language reference](https://docs.databricks.com/aws/en/sql/language-manual/?utm_source=chatgpt.com)                       | SQL function reference        |
| [Semi-structured data](https://docs.databricks.com/aws/en/semi-structured/?utm_source=chatgpt.com)                             | Nested and variant processing |
| [Schema evolution](https://docs.databricks.com/aws/en/delta/update-schema?utm_source=chatgpt.com)                              | Delta schema management       |
| [Free Edition limitations](https://docs.databricks.com/aws/en/getting-started/free-edition-limitations?utm_source=chatgpt.com) | Laboratory compatibility      |

### **Storage formats and JSON standards**

| Reference                                                                                                            | Subject                              |
| -------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [Apache Parquet nested encoding](https://parquet.apache.org/docs/file-format/nestedencoding/?utm_source=chatgpt.com) | Definition and repetition levels     |
| [Apache Parquet format](https://github.com/apache/parquet-format?utm_source=chatgpt.com)                             | Physical and logical representation  |
| [RFC 8259](https://www.rfc-editor.org/rfc/rfc8259?utm_source=chatgpt.com)                                            | JSON standard                        |
| [RFC 8785](https://www.rfc-editor.org/rfc/rfc8785?utm_source=chatgpt.com)                                            | JSON canonicalization                |
| [Python JSON documentation](https://docs.python.org/3/library/json.html?utm_source=chatgpt.com)                      | Standalone parsing and serialization |

### **Microsoft SQL Server**

| Reference                                                                                                                              | Subject                     |
| -------------------------------------------------------------------------------------------------------------------------------------- | --------------------------- |
| [JSON data in SQL Server](https://learn.microsoft.com/en-us/sql/relational-databases/json/json-data-sql-server?utm_source=chatgpt.com) | Semi-structured data        |
| [OPENJSON](https://learn.microsoft.com/en-us/sql/t-sql/functions/openjson-transact-sql?utm_source=chatgpt.com)                         | Relational expansion        |
| [JSON_VALUE](https://learn.microsoft.com/en-us/sql/t-sql/functions/json-value-transact-sql?utm_source=chatgpt.com)                     | Scalar extraction           |
| [JSON_QUERY](https://learn.microsoft.com/en-us/sql/t-sql/functions/json-query-transact-sql?utm_source=chatgpt.com)                     | Object and array extraction |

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

23

Lesson 23 — Joins & Relational Data Integration

Next lesson

24

Lesson 24 — Aggregations, Window Functions & Analytical Transformations

25

Lesson 25 — Transformation Performance Engineering & M04 Integration

# **Next lesson**

## **Lesson 23 — Joins & Relational Data Integration**

The next lesson investigates how Spark integrates multiple datasets, including relational join semantics, cardinality estimation, physical join algorithms, broadcast joins, shuffle joins, skew handling and financial reconciliation across reference and transactional data.

Start Lesson 23 — Joins & Relational Data Integration.

Continue our established Phase 04 — SQL and PySpark Transformations teaching sequence, distinguishing it from the original roadmap numbering. Follow our established 12-section learning standard.

Teach me in full technical detail, including relational algebra, Cartesian products, join predicates, equi-joins, non-equi joins, inner joins, left outer joins, right outer joins, full outer joins, cross joins, left semi joins, left anti joins, self joins, null-safe joins, composite join keys, natural joins, USING versus ON semantics, duplicate column resolution, one-to-one, one-to-many and many-to-many relationships, join cardinality estimation, join selectivity, referential integrity, orphan detection, duplicate reference keys, join fan-out, temporal joins, effective-dated reference joins, range joins, point-in-time correctness, broadcast hash joins, shuffled hash joins, sort-merge joins, broadcast nested-loop joins, CartesianProductExec, hash-table construction, build and probe phases, hashed relations, BroadcastExchangeExec, ShuffleExchangeExec, EnsureRequirements, distribution and ordering requirements, join hints, broadcast thresholds, join reordering, cost-based optimization, dynamic partition pruning, runtime filtering, data skew, salting, Adaptive Query Execution, skew join optimization, Photon and execution-plan forensics.

Include internal architecture diagrams, sequence diagrams, mathematical derivations, cardinality calculations, join cost models, memory and shuffle calculations, SQL Server query optimizer and physical join comparisons, Apache Spark source-code investigation, actual standalone Python nested-loop, hash and sort-merge join implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 and M03 packages, Lessons 13–18, Lesson 19 typed transformations, Lesson 20 data-quality implementation, Lesson 21 scalar and FX implementation and Lesson 22 nested-data and JSON implementation.

Reuse the original 100-row golden baseline, 20,000-row normal workload, original customers, accounts, branches, products and exchange-rate reference data and relevant CDC fixtures.

Include actual execution tests, join cardinality validation, reference-key uniqueness, orphan detection, duplicate-reference experiments, join fan-out prevention, null semantics, controlled skew experiments, join algorithm work comparisons, exact financial reconciliation, deterministic replay and regression testing.

Distinguish actual implementation results from conceptual architecture and pending live Spark and Databricks experiments.

No knowledge assessment.
