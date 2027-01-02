# **Lesson 20 — Advanced DataFrame Transformations, Data Cleaning & Data Quality Engineering**

## **Phase 04 — SQL and PySpark Transformations**

In Lesson 19, we established the foundations of typed DataFrame programming, expression resolution, decimal arithmetic, SQL semantics and financial reconciliation.

In this lesson, we move from transforming **structurally valid data** to engineering pipelines that can safely process **imperfect, duplicated, inconsistent and potentially invalid data**.

We will treat data quality as an engineering subsystem with explicit contracts, deterministic behavior, measurable invariants, exception handling and publication controls.

This lesson follows our established teaching sequence rather than the original Master Roadmap v2.0 numbering, as clarified in Lesson 19.

# **1. Learning objectives and engineering foundations**

## **1.1 Learning objectives**

| Knowledge area              | Engineering competency                              |
| --------------------------- | --------------------------------------------------- |
| Advanced Column expressions | Construct reusable declarative transformations      |
| Conditional logic           | Implement complex business rules                    |
| Predicate composition       | Combine validation rules safely                     |
| Missing data                | Distinguish NULL, empty strings, whitespace and NaN |
| Schema validation           | Enforce structural data contracts                   |
| Domain validation           | Enforce business constraints                        |
| Referential integrity       | Detect orphaned financial records                   |
| Transaction identity        | Distinguish business keys from event identities     |
| Deduplication               | Resolve repeated deliveries deterministically       |
| Data normalization          | Standardize representations without losing meaning  |
| Quarantine                  | Preserve invalid records and rejection evidence     |
| Data-quality metrics        | Quantify completeness, validity and uniqueness      |
| Recovery                    | Reproduce results after interruption                |
| Performance                 | Optimize validation and transformation execution    |
| Financial reconciliation    | Prevent incorrect downstream publication            |

## **1.2 Relationship to previous lessons**

| Previous lesson | Foundation reused                             |
| --------------- | --------------------------------------------- |
| Lesson 06       | CDC, incremental processing and idempotency   |
| Lesson 09       | Parameterized banking reconciliation notebook |
| Lesson 11       | Unity Catalog governed hierarchy              |
| Lesson 12       | M02 platform integration                      |
| Lessons 13–16   | Distributed execution, shuffle and memory     |
| Lesson 17       | Catalyst optimization                         |
| Lesson 18       | Execution metrics and performance analysis    |
| Lesson 19       | Typed transformations and SQL equivalence     |
| Lesson 20       | Production data-quality engineering           |

## **1.3 The fundamental data-quality problem**

A successful Spark job is not necessarily a successful data pipeline.

Consider a pipeline that processes 20,000 transactions and finishes without an exception, but silently drops 100 malformed records.

Its computational execution succeeded. Its financial processing may have failed.

We must distinguish four types of correctness:

| Correctness dimension     | Question                                                     |
| ------------------------- | ------------------------------------------------------------ |
| Computational correctness | Did the program execute as intended?                         |
| Structural correctness    | Does the data conform to its schema?                         |
| Semantic correctness      | Does the data satisfy business rules?                        |
| Financial correctness     | Do the resulting balances and transaction effects reconcile? |

A production-quality pipeline must satisfy all four.

# **2. Data-quality fundamentals and formal contracts**

## **2.1 Data-quality dimensions**

Data quality is not a single property.

| Dimension    | Definition                                  | Banking example                             |
| ------------ | ------------------------------------------- | ------------------------------------------- |
| Completeness | Required information exists                 | Every transaction has an account ID         |
| Validity     | Values satisfy defined constraints          | Currency has an approved code               |
| Accuracy     | Values represent real-world facts correctly | Amount matches the source ledger            |
| Consistency  | Related representations agree               | Transaction currency matches account policy |
| Uniqueness   | Identity constraints are satisfied          | One accepted event per event identity       |
| Timeliness   | Data arrives within required limits         | Settlement data arrives before cutoff       |
| Integrity    | Relationships remain valid                  | Account exists in the reference dataset     |
| Conformity   | Values follow representation standards      | Amount has at most four fractional digits   |
| Traceability | Results can be traced to their origins      | Source file and version are preserved       |

Validity does not imply accuracy. A transaction amount of `100.0000` may satisfy every formatting rule while still being incorrect according to the original ledger.

## **2.2 Formal validation model**

Let the input dataset be:

\\[ D=\\{r_1,r_2,\ldots,r_n\\} \\]

Let the validation rules be:

\\[ V=\\{v_1,v_2,\ldots,v_m\\} \\]

Each rule evaluates a record and potentially a reference-data snapshot:

\\[ v_j(r_i,R)\in\\{TRUE,FALSE,UNKNOWN\\} \\]

For mandatory validation rules, a conservative acceptance policy is:

\\[ Accept(r_i)= \bigwedge\_{j=1}^{m} [v_j(r_i,R)=TRUE] \\]

Both FALSE and UNKNOWN prevent acceptance.

The rejection reason set is:

\\[ Reasons(r_i)= \\{j\mid v_j(r_i,R)\ne TRUE\\} \\]

A record can violate multiple rules. Consequently, the number of rule violations can exceed the number of rejected records.

## **2.3 Data-quality processing architecture**

Quarantine is not merely a destination for bad data. It is part of the pipeline's accounting and recovery model.

## **2.4 Validation versus normalization versus repair**

These operations must be distinguished.

| Operation     | Example                                                   |
| ------------- | --------------------------------------------------------- |
| Validation    | Determine whether `SGD` is an allowed currency            |
| Normalization | Convert an approved lowercase representation to uppercase |
| Repair        | Correct a value using authoritative reference data        |
| Imputation    | Estimate or substitute a missing value                    |
| Quarantine    | Isolate a record that cannot safely be accepted           |
| Rejection     | Prevent a record from entering the accepted dataset       |

For financial records, repair and imputation require much stronger controls than simple normalization.

For example, trimming a descriptive text field may be harmless. Replacing an unknown transaction amount with zero changes financial meaning.

# **3. Advanced Column expressions and conditional transformations**

## **3.1 Expression trees**

Recall from Lesson 19 that a PySpark Column is a declarative expression, not a local Python variable containing the current row's value.

Consider a banking validation expression:

```python
from pyspark.sql import functions as F

valid_amount = (
    F.col("amount_decimal").isNotNull()
    & (F.col("amount_decimal") > 0)
    & (F.col("amount_decimal") <= 1000000)
)
```

The corresponding expression tree is approximately:

The upper amount limit in this example is illustrative, not part of our original M01 financial contract.

## **3.2 Advanced Column API**

| API            | Purpose                     | Example                        |
| -------------- | --------------------------- | ------------------------------ |
| `between()`    | Inclusive range comparison  | `amount.between(1, 1000)`      |
| `isin()`       | Membership testing          | `currency.isin("SGD", "USD")`  |
| `like()`       | SQL wildcard matching       | `account_id.like("A%")`        |
| `rlike()`      | Regular expression matching | Validate currency format       |
| `startswith()` | Prefix comparison           | Validate identifier prefix     |
| `endswith()`   | Suffix comparison           | Validate reference suffix      |
| `isNull()`     | Missing value detection     | Required-field validation      |
| `isNotNull()`  | Non-null detection          | Completeness checks            |
| `eqNullSafe()` | Null-safe equality          | CDC value comparison           |
| `cast()`       | Type conversion             | Decimal normalization          |
| `getField()`   | Nested struct access        | Extract transaction attributes |
| `getItem()`    | Array/map element access    | Extract nested values          |
| `alias()`      | Expression naming           | Assign output field name       |

Example:

```python
valid_currency = F.col("currency").isin(
    "SGD", "USD", "EUR", "JPY", "GBP"
)

valid_account_format = F.col("account_id").rlike(
    r"^A[0-9]+$"
)

valid_version = F.col("source_version").between(
    1, 9223372036854775807
)
```

## **3.3 Conditional transformations with CASE WHEN**

SQL:

```sql
SELECT
    transaction_id,
    amount,
    CASE
        WHEN amount >= 100000 THEN 'HIGH'
        WHEN amount >= 10000 THEN 'MEDIUM'
        WHEN amount >= 0 THEN 'STANDARD'
        ELSE 'INVALID'
    END AS transaction_category
FROM transactions;
```

PySpark:

```python
category = (
    F.when(F.col("amount") >= 100000, "HIGH")
    .when(F.col("amount") >= 10000, "MEDIUM")
    .when(F.col("amount") >= 0, "STANDARD")
    .otherwise("INVALID")
)

result = transactions.withColumn(
    "transaction_category",
    category
)
```

CASE evaluates conditions in order and selects the first matching branch.

| Amount  | First matching condition | Result   |
| ------- | ------------------------ | -------- |
| 150,000 | Amount ≥ 100,000         | HIGH     |
| 25,000  | Amount ≥ 10,000          | MEDIUM   |
| 500     | Amount ≥ 0               | STANDARD |
| -100    | None                     | INVALID  |
| NULL    | None                     | INVALID  |

The classification thresholds are examples rather than regulatory or banking-policy thresholds.

## **3.4 Incorrect condition ordering**

```python
F.when(F.col("amount") >= 0, "STANDARD") \
 .when(F.col("amount") >= 100000, "HIGH")
```

The HIGH branch becomes unreachable for valid positive amounts.

Mathematically:

\\[ x\ge100000\implies x\ge0 \\]

Therefore, the broader predicate shadows the more restrictive predicate.

This is a logical correctness defect, not a Spark execution error.

## **3.5 Predicate composition**

Reusable predicate functions make business rules easier to test.

```python
def required_string(name):
    c = F.col(name)

    return (
        c.isNotNull()
        & (F.length(F.trim(c)) > 0)
    )


def valid_currency(name):
    return F.col(name).isin(
        "SGD", "USD", "EUR", "JPY", "GBP"
    )


def valid_direction(name):
    return F.col(name).isin(
        "CREDIT", "DEBIT"
    )
```

Combine them:

```python
valid = (
    required_string("transaction_id")
    & required_string("account_id")
    & valid_currency("currency")
    & valid_direction("direction")
)
```

These functions construct expression trees. They are not Python UDFs and do not introduce Python row-by-row execution.

## **3.6 Do not rely on boolean short-circuit evaluation**

In ordinary Python:

```python
value is not None and int(value) > 0
```

Python evaluates the second expression only when necessary.

Spark SQL is declarative. The optimizer may reorder or restructure predicates.

Avoid relying on a filter condition to protect another expression from an invalid cast.

Potentially unsafe:

```python
df.filter(
    F.col("amount").rlike(r"^[0-9]+$")
    & (F.col("amount").cast("int") > 0)
)
```

Safer:

```python
df.withColumn(
    "parsed_amount",
    F.expr("try_cast(amount AS INT)")
).filter(
    F.col("parsed_amount") > 0
)
```

For our financial pipeline, tolerant parsing must still be accompanied by strict precision, scale and domain validation.

## **3.7 Predicate algebra**

For deterministic expressions under SQL three-valued logic, De Morgan's laws hold:

\\[ \neg(A\land B)=\neg A\lor\neg B \\]

\\[ \neg(A\lor B)=\neg A\land\neg B \\]

However, classical excluded-middle assumptions do not always hold.

\\[ A\lor\neg A \\]

If \\(A=UNKNOWN\\), the result is UNKNOWN rather than TRUE.

This matters when constructing accepted and rejected datasets.

Incorrect:

```python
accepted = df.filter(valid)
rejected = df.filter(~valid)
```

Rows for which `valid` is NULL disappear from both datasets.

Correct:

```python
classified = df.withColumn(
    "is_valid",
    F.coalesce(valid, F.lit(False))
)

accepted = classified.filter("is_valid")

rejected = classified.filter(
    ~F.col("is_valid")
)
```

Now every row belongs to exactly one category.

# **4. Missing values, empty values, NaN and normalization**

## **4.1 Different representations of missing information**

| Representation     | Meaning                                        |
| ------------------ | ---------------------------------------------- |
| Missing JSON key   | Attribute was not supplied                     |
| Explicit JSON null | Attribute was supplied without a value         |
| SQL NULL           | Missing or unknown relational value            |
| Empty string `""`  | Known string of length zero                    |
| Whitespace `"   "` | String containing whitespace                   |
| `"NULL"`           | Literal four-character string                  |
| `"N/A"`            | Application-defined placeholder                |
| `NaN`              | Special floating-point value                   |
| `0`                | Valid numeric zero unless prohibited by domain |

These representations must not be treated as interchangeable.

A conventional Spark JSON reader may map both an absent field and an explicit JSON null into SQL NULL. If the distinction is important, preserve and inspect the raw payload.

## **4.2 Completeness classification**

```python
def classify_string(name):

    c = F.col(name)

    return (
        F.when(c.isNull(), "NULL")
        .when(F.length(c) == 0, "EMPTY")
        .when(
            F.length(F.trim(c)) == 0,
            "WHITESPACE"
        )
        .otherwise("PRESENT")
    )
```

Example:

| Input    | Classification |
| -------- | -------------- |
| NULL     | NULL           |
| `""`     | EMPTY          |
| `"   "`  | WHITESPACE     |
| `"A001"` | PRESENT        |
| `"NULL"` | PRESENT        |

The literal string `"NULL"` may require a separate domain rule.

Also note that ordinary trimming does not necessarily remove every Unicode whitespace character. A production text contract should define precisely which characters are permitted.

## **4.3 Null-safe equality in CDC**

Suppose a customer attribute changes from an old value to a new value.

```python
changed = ~F.col("old_value").eqNullSafe(
    F.col("new_value")
)
```

| Old value | New value | Changed |
| --------- | --------- | ------- |
| RETAIL    | RETAIL    | FALSE   |
| RETAIL    | PREMIER   | TRUE    |
| NULL      | RETAIL    | TRUE    |
| RETAIL    | NULL      | TRUE    |
| NULL      | NULL      | FALSE   |

Ordinary inequality cannot correctly classify all these cases.

SQL equivalent:

```sql
NOT (old_value <=> new_value)
```

## **4.4 NaN and infinity**

For approximate numeric columns:

```python
invalid_float = (
    F.col("value").isNull()
    | F.isnan("value")
    | (F.abs(F.col("value")) == float("inf"))
)
```

Spark treats NaN specially in comparisons, grouping and ordering. Do not assume that ordinary Python IEEE floating-point comparison behavior applies identically to Spark SQL.

For transaction amounts, our pipeline uses validated decimal strings rather than floating-point values.

The original M01 invalid CDC fixtures include the string `"NaN"` as an invalid monetary amount.

## **4.5 Normalization functions**

Common normalization operations include:

```python
normalized = raw.withColumns({
    "normalized_currency": F.upper(
        F.trim("currency")
    ),

    "normalized_direction": F.upper(
        F.trim("direction")
    ),

    "normalized_description": F.regexp_replace(
        F.trim("description"),
        r"\s+",
        " "
    )
})
```

This example assumes the relevant columns exist.

The important design decision is whether normalization is authorized.

| Field                 | Suggested policy                             |
| --------------------- | -------------------------------------------- |
| Free-text description | Controlled whitespace normalization          |
| Currency              | Uppercase only if source contract permits    |
| Direction             | Normalize only approved representations      |
| Transaction ID        | Preserve exact identity                      |
| Account ID            | Preserve leading zeros and exact identity    |
| Amount                | Validate precision before conversion         |
| Timestamp             | Parse explicit timezone and preserve instant |

For our original M01 fixtures, we retain the strict source contract rather than silently accepting new representations.

## **4.6 Idempotent normalization**

A normalization function should ideally satisfy:

\\[ N(N(x))=N(x) \\]

For example:

\\[ Upper(Upper(x))=Upper(x) \\]

\\[ Trim(Trim(x))=Trim(x) \\]

Non-idempotent transformations can corrupt data during replay.

```python
def unsafe_normalization(value):
    return "BANK-" + value
```

Repeated execution produces:

```plaintext
A001
BANK-A001
BANK-BANK-A001
```

This is especially dangerous in at-least-once processing systems.

## **4.7 Preserve raw and normalized representations**

A useful design is:

```plaintext
raw_currency         = " sgd "
normalized_currency  = "SGD"
normalization_rule   = "CURRENCY_UPPER_TRIM"
rule_version         = "1"
```

This allows the engineering team to distinguish an upstream contract violation from an approved representation transformation.

Never overwrite the only available copy of the source evidence.

# **5. Schema validation, type validation and referential integrity**

## **5.1 Validation layers**

A production validation system should distinguish several layers.

| Layer                  | Example failure                          |
| ---------------------- | ---------------------------------------- |
| File integrity         | Source hash mismatch                     |
| Record syntax          | Malformed JSON                           |
| Structural schema      | Required field missing                   |
| Type validation        | Source version is a boolean              |
| Domain validation      | Direction is neither CREDIT nor DEBIT    |
| Cross-field validation | Currency conflicts with account currency |
| Referential integrity  | Account does not exist                   |
| Temporal validation    | Posting timestamp lacks timezone         |
| Identity validation    | Repeated transaction event               |
| Batch validation       | Financial totals do not reconcile        |

These layers have different failure and recovery policies.

A file hash mismatch should normally block ingestion of that file entirely. A malformed individual record may instead be quarantined.

## **5.2 Exact source schema**

Our snapshot contract from Lesson 19 contains ten required fields.

```python
REQUIRED_FIELDS = {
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
}
```

A strict Python validator:

```python
def validate_schema(record):

    actual = set(record)

    missing = REQUIRED_FIELDS - actual
    unexpected = actual - REQUIRED_FIELDS

    return {
        "missing": sorted(missing),
        "unexpected": sorted(unexpected)
    }
```

The original M01 CDC contract differs slightly: it permits the approved optional `channel` field.

This distinction is intentional. A strict snapshot schema and an evolving CDC schema need not be identical.

## **5.3 Structural schema versus Spark schema**

```python
raw = (
    spark.read
    .schema(raw_schema)
    .option("mode", "FAILFAST")
    .json(path)
)
```

This establishes a Spark reader schema, but it is not equivalent to a complete source-contract validator.

Depending on reader behavior:

- Unexpected fields can be ignored.
- Missing fields can become null.
- Some incompatible values can become null or cause parsing failures.
- Original JSON representation details may be lost.

For strict source auditing, retain raw text or raw bytes before typed parsing.

## **5.4 Decimal amount validation**

The original M01 CDC contract requires a positive, finite monetary amount with at most four fractional digits and fewer than 17 integer digits.

A strict lexical representation can be expressed as:

```python
amount_pattern = (
    r"^[0-9]{1,16}(\.[0-9]{1,4})?$"
)

amount_valid = (
    F.col("amount").rlike(amount_pattern)
    & F.col("amount_decimal").isNotNull()
    & (F.col("amount_decimal") > 0)
)
```

| Raw amount            | Classification                           |
| --------------------- | ---------------------------------------- |
| `"125.4500"`          | Valid                                    |
| `"0.0001"`            | Valid                                    |
| `"0.0000"`            | Invalid under M01 positive-amount policy |
| `"-10.0000"`          | Invalid                                  |
| `"1.00001"`           | Invalid scale                            |
| `"NaN"`               | Invalid                                  |
| `"10000000000000000"` | Invalid precision                        |
| NULL                  | Missing amount                           |

The lexical rule is slightly stricter than M01's Decimal parser because it excludes scientific notation and other noncanonical representations.

## **5.5 Referential integrity**

Let \\(T\\) be transactions and \\(A\\) be the account reference dataset.

The orphan transaction set is:

\\[ Orphans=T\triangleright\\!\\!\not\ A \\]

This is a left anti join on the account identifier.

PySpark:

```python
orphans = transactions.join(
    accounts.select("account_id"),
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

## **5.6 Reference uniqueness must be validated first**

Suppose the account reference table contains two records for account A001.

A transaction joined against that reference can appear twice.

If transaction \\(i\\) matches \\(m_i\\) reference records:

\\[ N\_{joined}=\sum\_{i=1}^{n}m_i \\]

For a left join, unmatched rows still produce one output row:

\\[ N\_{left}=\sum\_{i=1}^{n}\max(1,m_i) \\]

Validate reference uniqueness:

```python
duplicate_accounts = (
    accounts
    .groupBy("account_id")
    .count()
    .filter(F.col("count") > 1)
)

if duplicate_accounts.limit(1).count() != 0:
    raise ValueError(
        "Account reference key is not unique"
    )
```

Do not solve ambiguous reference data by arbitrarily calling `dropDuplicates()`.

## **5.7 Cross-field validation**

```python
joined = (
    transactions.alias("t")
    .join(
        accounts.alias("a"),
        F.col("t.account_id")
        == F.col("a.account_id"),
        "left"
    )
)
```

Rules:

```python
account_exists = F.col(
    "a.account_id"
).isNotNull()

currency_matches = F.col(
    "t.currency"
).eqNullSafe(
    F.col("a.currency")
)
```

Account existence must be checked separately. Two null currency values should not automatically constitute a valid account-currency relationship.

## **5.8 Temporal reference integrity**

A transaction may reference an account or exchange rate that exists today but did not exist at the relevant business time.

A temporal reference match generally requires:

\\[ EffectiveFrom\le EventTime\<EffectiveTo \\]

For exchange rates, our M01 contract requires exactly one applicable rate for:

```plaintext
business_date
from_currency
to_currency = SGD
```

Both zero matching rates and multiple matching rates constitute reference-data failures.

This is stronger than merely checking whether a currency appears in an exchange-rate table.

# **6. Transaction identity, duplicates and deterministic deduplication**

## **6.1 Identity layers**

A financial pipeline may contain several different identities.

| Identity            | Example                           |
| ------------------- | --------------------------------- |
| Delivery identity   | Batch sequence and record ordinal |
| Business identity   | Transaction ID                    |
| Event identity      | Transaction ID and source version |
| Payload identity    | Canonical payload hash            |
| Processing identity | Pipeline run ID                   |
| Storage identity    | Physical row or file location     |

These identities solve different problems.

A physical row number is not a stable business transaction identity.

## **6.2 Duplicate classification**

Consider the following deliveries.

| Delivery | Transaction | Version | Amount | Classification   |
| -------- | ----------- | ------- | ------ | ---------------- |
| D1       | T001        | 1       | 100    | Initial event    |
| D2       | T001        | 1       | 100    | Exact duplicate  |
| D3       | T001        | 2       | 120    | New version      |
| D4       | T001        | 1       | 100    | Exact duplicate  |
| D5       | T001        | 2       | 150    | Version conflict |
| D6       | T001        | 3       | 120    | New version      |

The key insight is that duplicate transaction IDs are not necessarily duplicate events.

An UPDATE legitimately reuses the transaction ID while increasing its source version.

## **6.3 Snapshot deduplication versus CDC resolution**

For a clean snapshot, the intended grain is one record per transaction ID.

For CDC, the event grain is:

\\[ EventKey=(TransactionID,SourceVersion) \\]

The current-state grain is:

\\[ StateKey=TransactionID \\]

| Scenario                          | Appropriate policy     |
| --------------------------------- | ---------------------- |
| Duplicate ID in strict snapshot   | Reject or investigate  |
| Same event key, same payload      | Idempotent duplicate   |
| Same event key, different payload | Version conflict       |
| New higher version                | Apply state transition |
| Previously unseen lower version   | Record as stale        |
| DELETE with higher version        | Preserve tombstone     |

Our new local snapshot laboratory rejects every member of a repeated-ID group. The existing M01 CDC engine uses the version-aware policy.

## **6.4&#x20;**`distinct()`**&#x20;versus&#x20;**`dropDuplicates()`

```python
df.distinct()
```

Removes duplicate complete rows.

```python
df.dropDuplicates([
    "transaction_id"
])
```

Removes repeated transaction IDs, but does not establish a reliable business rule for which conflicting record survives.

This is unsafe for versioned financial events.

```python
latest = df.dropDuplicates(
    ["transaction_id"]
)
```

The surviving record is not guaranteed to be the highest version.

## **6.5 Deterministic latest-version selection**

```python
from pyspark.sql.window import Window

window = (
    Window
    .partitionBy("transaction_id")
    .orderBy(
        F.col("source_version").desc()
    )
)

latest = (
    validated_events
    .withColumn(
        "row_number",
        F.row_number().over(window)
    )
    .filter(F.col("row_number") == 1)
    .drop("row_number")
)
```

This is deterministic with respect to record values only after ensuring that each transaction/version combination has one unambiguous payload.

If two conflicting payloads have the same version, the ordering is incomplete.

A payload hash can provide a technical tie-breaker, but choosing the smallest hash does not determine which financial record is correct. Conflicts should be explicitly resolved or quarantined.

## **6.6 Canonical payload hashing**

A payload fingerprint is useful for duplicate detection.

```python
import hashlib
import json

def payload_hash(record):

    canonical = json.dumps(
        record,
        sort_keys=True,
        separators=(",", ":"),
        ensure_ascii=False,
        allow_nan=False
    )

    return hashlib.sha256(
        canonical.encode("utf-8")
    ).hexdigest()
```

Canonicalization rules must define:

- Field ordering and inclusion.
- Decimal representations.
- Timestamp representation.
- Null and missing-field behavior.
- Character encoding.
- Schema version.

Python's canonical JSON serialization and Spark's `to_json(struct(...))` do not automatically produce identical bytes. Cross-engine hashing requires an explicitly tested serialization contract.

## **6.7 Detect version conflicts before deduplication**

```python
event_keys = [
    "transaction_id",
    "source_version"
]

payload_fields = sorted(raw.columns)

fingerprinted = raw.withColumn(
    "payload_hash",
    F.sha2(
        F.to_json(
            F.struct(*payload_fields),
            {"ignoreNullFields": "false"}
        ),
        256
    )
)
```

Identify conflicting event keys:

```python
conflicts = (
    fingerprinted
    .groupBy(*event_keys)
    .agg(
        F.countDistinct(
            "payload_hash"
        ).alias("payload_variants")
    )
    .filter(
        F.col("payload_variants") > 1
    )
)
```

Separate conflicting records:

```python
conflicting_records = fingerprinted.join(
    conflicts.select(*event_keys),
    event_keys,
    "inner"
)

unambiguous = fingerprinted.join(
    conflicts.select(*event_keys),
    event_keys,
    "left_anti"
)
```

Collapse exact duplicates:

```python
unique_events = unambiguous.dropDuplicates(
    event_keys + ["payload_hash"]
)
```

This is a conservative **batch conflict-isolation policy**. It rejects all conflicting variants of an event key in the examined dataset.

Our existing M01 sequential CDC engine instead preserves the first accepted version payload and quarantines a later conflicting delivery. The two policies are not equivalent and should not be mixed without an explicit migration decision.

## **6.8 CDC state transitions**

This represents the version-resolution logic of our existing M01 implementation after structural and domain validation.

## **6.9 Deduplication complexity**

For \\(N\\) records and \\(U\\) unique identities:

| Algorithm                | Time complexity            | Additional state          |
| ------------------------ | -------------------------- | ------------------------- |
| Pairwise comparison      | \\(O(N^2)\\)               | Depends on implementation |
| Hash-based deduplication | Expected \\(O(N)\\)        | \\(O(U)\\)                |
| Sort-based deduplication | \\(O(N\log N)\\)           | Memory or external spill  |
| Indexed persistent state | Typically \\(O(N\log U)\\) | Persistent index          |

Distributed Spark deduplication also introduces partitioning, shuffle, serialization and possible spill costs.

Hash-based processing can be efficient, but skewed keys may concentrate work on individual reducers.

## **6.10 Exactly-once effects versus exactly-once delivery**

A source can deliver the same event multiple times.

The pipeline must ensure that the business effect is applied once:

\\[ Apply(Apply(S,e),e)=Apply(S,e) \\]

This is an idempotent state transition.

Exactly-once business effects require coordinated identity tracking, state updates and checkpoint management. Calling `dropDuplicates()` on a DataFrame alone is not sufficient.

# **7. Data-quality rules, quarantine and publication controls**

## **7.1 Rule taxonomy**

A reusable validation framework should distinguish rule identifiers, severity, evaluation logic and remediation policies.

| Rule ID | Rule                                      | Severity |
| ------- | ----------------------------------------- | -------- |
| DQ001   | Transaction identity is present           | Critical |
| DQ002   | Account identity is present               | Critical |
| DQ003   | Amount has valid decimal representation   | Critical |
| DQ004   | Amount satisfies domain constraints       | Critical |
| DQ005   | Direction is approved                     | Critical |
| DQ006   | Currency is approved                      | Critical |
| DQ007   | Posting timestamp is valid                | Critical |
| DQ008   | Account reference exists                  | Critical |
| DQ009   | Account currency matches                  | Critical |
| DQ010   | Exchange rate is unambiguous              | Critical |
| DQ011   | Event identity has no conflicting payload | Critical |
| DQ012   | Optional description is present           | Warning  |

These are proposed rule identifiers for a reusable Spark framework. The existing M01 engine retains its original reason-code names.

## **7.2 Single-reason versus multi-reason validation**

A first-error validator returns immediately after detecting an invalid condition.

```python
def validate(record):

    if not record.get("transaction_id"):
        return "MISSING_ID"

    if record.get("amount") is None:
        return "INVALID_AMOUNT"

    return None
```

A multi-reason validator evaluates independent rules:

```python
def validate_all(record):

    reasons = []

    if not record.get("transaction_id"):
        reasons.append("MISSING_ID")

    if record.get("amount") is None:
        reasons.append("INVALID_AMOUNT")

    return reasons
```

| Property          | First-error                 | Multi-reason                        |
| ----------------- | --------------------------- | ----------------------------------- |
| Evaluation work   | Can stop early              | Usually evaluates more rules        |
| Diagnostic detail | Limited                     | Richer                              |
| Remediation       | May require multiple cycles | Can resolve several issues together |
| Rule counts       | First failure only          | Multiple violations per record      |
| Implementation    | Simpler                     | Requires dependency management      |

Dependent rules should not produce misleading errors.

For example, when an account ID is missing, reporting both `MISSING_ACCOUNT_ID` and `ACCOUNT_CURRENCY_MISMATCH` may be unhelpful because the latter rule cannot meaningfully be evaluated.

A mature rule engine can distinguish PASS, FAIL and NOT_EVALUATED.

## **7.3 Declarative PySpark rule engine**

```python
from dataclasses import dataclass
from pyspark.sql import Column
from pyspark.sql import functions as F


@dataclass(frozen=True)
class Rule:
    code: str
    predicate: Column
    severity: str = "CRITICAL"
```

Construct reusable rules:

```python
rules = [
    Rule(
        "MISSING_ID",
        required_string("transaction_id")
    ),

    Rule(
        "INVALID_AMOUNT",
        amount_valid
    ),

    Rule(
        "INVALID_DIRECTION",
        valid_direction("direction")
    ),

    Rule(
        "INVALID_CURRENCY",
        valid_currency("currency")
    )
]
```

Compile them into an array of rejection reasons:

```python
def apply_rules(df, rules):

    violations = F.array(*[
        F.when(
            ~F.coalesce(
                rule.predicate,
                F.lit(False)
            ),
            F.lit(rule.code)
        )
        for rule in rules
        if rule.severity == "CRITICAL"
    ])

    return (
        df
        .withColumn(
            "rejection_reasons",
            F.filter(
                violations,
                lambda reason: reason.isNotNull()
            )
        )
        .withColumn(
            "is_valid",
            F.size("rejection_reasons") == 0
        )
    )
```

The higher-order `filter()` lambda constructs a Spark expression. It is not a conventional Python row-processing UDF.

## **7.4 Example classification**

| Transaction | Amount | Direction | Rejection reasons              |
| ----------- | ------ | --------- | ------------------------------ |
| T001        | 100    | CREDIT    | `[]`                           |
| T002        | NULL   | DEBIT     | `[INVALID_AMOUNT]`             |
| T003        | 200    | X         | `[INVALID_DIRECTION]`          |
| NULL        | NaN    | CREDIT    | `[MISSING_ID, INVALID_AMOUNT]` |

The accepted dataset contains T001.

The rejected dataset contains three records and four rule violations.

## **7.5 Quarantine schema design**

A production quarantine record should contain sufficient evidence for investigation and replay.

| Field                   | Suggested type  | Purpose                        |
| ----------------------- | --------------- | ------------------------------ |
| `quarantine_id`         | STRING          | Stable exception identity      |
| `source_batch_id`       | STRING          | Original delivery              |
| `source_ordinal`        | BIGINT          | Record location                |
| `transaction_id`        | STRING          | Business identity              |
| `source_version`        | BIGINT          | Event version                  |
| `raw_payload`           | STRING/BINARY   | Original source evidence       |
| `payload_hash`          | STRING          | Integrity verification         |
| `rejection_reasons`     | ARRAY of STRING | Failed rules                   |
| `rule_set_version`      | STRING          | Reproducible validation policy |
| `reference_snapshot_id` | STRING          | Reference-data version         |
| `detected_at`           | TIMESTAMP       | Detection time                 |
| `pipeline_run_id`       | STRING          | Operational correlation        |
| `resolution_status`     | STRING          | Investigation state            |

Quarantine should have restricted access because it can contain unredacted financial or customer information.

## **7.6 Quarantine lifecycle**

Invalid source recordQuarantinedInvestigationResolutionControlled replayRevalidate original evidenceClose exceptionReconciliationPublication controls pass?PublishCorrected source eventApproved rule changeConfirmed invalidYesNo

A correction should normally arrive as a traceable source correction or an authorized remediation event.

Avoid directly editing the original quarantined payload and losing the historical evidence.

## **7.7 Fail-fast versus tolerant processing**

| Failure                             | Preferred policy               |
| ----------------------------------- | ------------------------------ |
| File checksum mismatch              | Fail entire file               |
| Unexpected critical schema change   | Block ingestion or publication |
| Individual invalid amount           | Quarantine record              |
| Missing mandatory account reference | Quarantine record              |
| Duplicate delivery                  | Idempotent handling            |
| Conflicting event version           | Quarantine and investigate     |
| Financial reconciliation mismatch   | Block publication              |
| Optional description missing        | Warning                        |
| Temporary infrastructure failure    | Retry with bounded policy      |

A tolerant pipeline does not mean a permissive financial publication policy.

Our M01 architecture allows valid state processing to continue while preventing final publication when unresolved critical exceptions exist.

## **7.8 Data-quality metrics**

### **Validity rate**

\\[ Validity=\frac{N\_{valid}}{N\_{input}} \\]

### **Rejection rate**

\\[ RejectionRate=\frac{N\_{rejected}}{N\_{input}} \\]

### **Field completeness**

\\[ Completeness(f)= \frac{N\_{present}(f)}{N\_{input}} \\]

### **Reference integrity rate**

\\[ Integrity= \frac{N\_{matched}}{N\_{eligible}} \\]

### **Unique-event rate**

\\[ Uniqueness= \frac{N\_{unique\ events}}{N\_{eligible\ deliveries}} \\]

The denominator must be explicitly defined for each metric.

For an empty dataset, these ratios are undefined unless the business contract specifies another interpretation. Returning 100% automatically can conceal a missing-data incident.

## **7.9 Interactive data-quality calculator**

The following calculator starts with the actual M01 CDC delivery counts. Adjust the inputs to explore the distinction between valid deliveries, unique events and applied effects.

### **Delivery accounting and data-quality metrics**

Applied

Duplicate

Stale

Quarantined

| Total deliveries              | 114    |
| ----------------------------- | ------ |
| Non-quarantined delivery rate | 94.74% |
| Applied delivery rate         | 92.11% |
| Duplicate rate                | 1.75%  |
| Stale delivery rate           | 0.88%  |
| Quarantine rate               | 5.26%  |
| Unique valid events           | 106    |

Critical-exception gate

BLOCKED

This gate checks critical exceptions only. Production publication additionally requires reconciliation, completeness and checkpoint controls.Reset to actual M01 results

## **7.10 Publication gate**

A financial publication decision should combine multiple controls:

\\[ Publish= IntegrityPass \land SchemaPass \land ReconciliationPass \land CheckpointPass \land CriticalExceptionsResolved \\]

The existence of a successful output table does not imply that publication is authorized.

In particular, our original M01 CDC workload reconciles to its expected final state while its publication gate remains BLOCKED because of six intentional exceptions.

# **8. Reusable transformations, Catalyst internals and performance engineering**

## **8.1 DataFrame&#x20;**`transform()`

The `transform()` API enables composition of reusable DataFrame-to-DataFrame functions.

```python
def parse_amount(df):

    return df.withColumn(
        "amount_decimal",
        F.expr(
            "try_cast(amount AS DECIMAL(20,4))"
        )
    )


def parse_timestamps(df):

    return df.withColumns({
        "posted_timestamp": F.expr(
            "try_cast(posted_at AS TIMESTAMP)"
        ),
        "event_timestamp": F.expr(
            "try_cast(event_at AS TIMESTAMP)"
        )
    })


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

Compose:

```python
result = (
    raw
    .transform(parse_amount)
    .transform(parse_timestamps)
    .transform(derive_business_date)
)
```

Conceptually:

\\[ Pipeline=T_3\circ T_2\circ T_1 \\]

\\[ Result=T_3(T_2(T_1(D))) \\]

The transformation functions are invoked to construct DataFrame plans. They do not automatically materialize intermediate results.

## **8.2 Parameterized transformations**

```python
def add_business_date(
    df,
    timestamp_column,
    timezone
):

    return df.withColumn(
        "business_date",
        F.to_date(
            F.from_utc_timestamp(
                F.col(timestamp_column),
                timezone
            )
        )
    )
```

Usage:

```python
result = parsed.transform(
    add_business_date,
    "posted_timestamp",
    "Asia/Singapore"
)
```

Reusable transformations should avoid hidden actions, mutable global state and unexpected writes.

## **8.3 SQL and DataFrame equivalence**

SQL:

```sql
SELECT
    *,
    CASE
        WHEN amount_decimal IS NOT NULL
         AND amount_decimal > 0
         AND direction IN ('CREDIT', 'DEBIT')
        THEN TRUE
        ELSE FALSE
    END AS is_valid
FROM parsed_transactions;
```

PySpark:

```python
condition = (
    F.col("amount_decimal").isNotNull()
    & (F.col("amount_decimal") > 0)
    & F.col("direction").isin(
        "CREDIT", "DEBIT"
    )
)

classified = parsed.withColumn(
    "is_valid",
    F.coalesce(
        condition,
        F.lit(False)
    )
)
```

Both implement the same classification policy for the specified expressions.

Native Spark equivalence should be verified using schema comparisons and two-way multiset differences, as established in Lesson 19.

## **8.4 Catalyst optimization opportunities**

Consider this application-level pipeline:

```plaintext
Project: add parsed amount
    ↓
Project: add parsed timestamp
    ↓
Project: add business date
    ↓
Project: add rejection reasons
    ↓
Filter: accepted records
    ↓
Project: selected financial columns
```

Catalyst may apply optimizations such as:

| Optimization                     | Potential benefit                         |
| -------------------------------- | ----------------------------------------- |
| CollapseProject                  | Reduce redundant projection layers        |
| ColumnPruning                    | Remove unused attributes                  |
| ConstantFolding                  | Evaluate constant expressions early       |
| BooleanSimplification            | Simplify predicates                       |
| NullPropagation                  | Simplify expressions involving null       |
| PushDownPredicates               | Move eligible filters closer to scans     |
| SimplifyConditionals             | Simplify eligible CASE expressions        |
| Common subexpression elimination | Avoid some repeated expression evaluation |

These optimizations are conditional. They depend on the expression semantics, operator boundaries, source capabilities and Spark version.

## **8.5 Internal execution architecture**

The validation framework should expose expressions that Catalyst can inspect.

Arbitrary Python UDFs should be reserved for logic that cannot reasonably be expressed using built-in Spark functions.

## **8.6 Referential validation strategies**

Suppose there are:

\\[ N=20,000\ transactions \\]

\\[ M=2,000\ accounts \\]

A naive nested-loop comparison has worst-case work:

\\[ W=N\times M \\]

\\[ W=40,000,000 \\]

An idealized hash lookup strategy requires approximately:

\\[ W=O(M+N) \\]

This consists of building the reference hash structure and probing it for each transaction.

In Spark, a small account reference dataset may be eligible for a broadcast hash join:

```python
checked = transactions.join(
    F.broadcast(accounts),
    on="account_id",
    how="left"
)
```

Broadcasting avoids repartitioning the large transaction side for that join, but consumes memory on participating executors.

Do not force broadcast for a reference dataset that is too large to distribute safely.

## **8.7 Broadcast join cost model**

If a serialized reference dataset has size \\(B\\), and \\(E\\) executors need a copy, a simplified replicated storage model is:

\\[ Memory\_{replicated}\approx E\times B \\]

For an illustrative 20 MiB reference dataset and eight executors:

\\[ 8\times20=160\ MiB \\]

Actual memory use may be higher due to deserialization, hash-table structures and execution overhead.

## **8.8 Avoid repeated validation scans**

An inefficient implementation:

```python
for rule in rules:

    failures = raw.filter(
        ~rule.predicate
    ).count()

    print(rule.code, failures)
```

For 20 independent rules over 20,000 rows, this can request approximately:

\\[ 20\times20,000=400,000 \\]

logical row visits across repeated actions.

A consolidated metrics aggregation:

```python
metrics = raw.agg(*[
    F.sum(
        F.when(
            ~F.coalesce(
                rule.predicate,
                F.lit(False)
            ),
            1
        ).otherwise(0)
    ).alias(rule.code)
    for rule in rules
])
```

This can evaluate the rules within one aggregation pipeline.

It does not eliminate the need to evaluate all relevant predicates, but it can avoid repeated source scans and job setup overhead.

## **8.9 Validation fan-out and caching**

If the same classified DataFrame is used for:

- Accepted records.
- Quarantine records.
- Rule metrics.
- Financial reconciliation.

Spark may recompute its lineage across multiple actions.

A supported persistence strategy can reduce recomputation:

```python
from pyspark import StorageLevel

classified.persist(
    StorageLevel.MEMORY_AND_DISK
)

try:
    # Materialize and execute downstream operations.
    classified.count()

    # Accepted, rejected and metrics processing.

finally:
    classified.unpersist()
```

Use persistence only when supported by the compute environment and when measured reuse justifies its memory and materialization costs.

Databricks serverless environments can restrict these APIs.

## **8.10 Apache Spark source-code investigation map**

The following components are relevant to this lesson.

| Component                      | Investigation target                 |
| ------------------------------ | ------------------------------------ |
| `conditionalExpressions.scala` | CASE WHEN and IF evaluation          |
| `predicates.scala`             | AND, OR, NOT and comparisons         |
| `nullExpressions.scala`        | COALESCE and null checks             |
| `higherOrderFunctions.scala`   | Array filtering and transformation   |
| `Optimizer.scala`              | Logical optimization batches         |
| `expressions.scala`            | Expression optimization rules        |
| `HashAggregateExec.scala`      | Rule metrics and grouped aggregation |
| `BroadcastHashJoinExec.scala`  | Small-reference validation joins     |
| `SortMergeJoinExec.scala`      | Large-reference validation joins     |
| `WindowExec.scala`             | Deterministic version selection      |

For example, the conceptual path of:

```python
F.when(
    F.col("amount") > 0,
    F.lit("VALID")
).otherwise("INVALID")
```

is:

```plaintext
Python Column expression
        ↓
CASE WHEN expression representation
        ↓
Catalyst CaseWhen
        ↓
Type resolution and branch coercion
        ↓
Expression evaluation or code generation
        ↓
Physical projection
```

Source entry points:

[Apache Spark Catalyst expressions](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/expressions?utm_source=chatgpt.com)

[Apache Spark Catalyst optimizer](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/optimizer?utm_source=chatgpt.com)

[Apache Spark physical execution](https://github.com/apache/spark/tree/master/sql/core/src/main/scala/org/apache/spark/sql/execution?utm_source=chatgpt.com)

These are source-navigation targets. I have not fetched and inspected a pinned upstream Spark release in this lesson, so this is an architectural investigation guide rather than a verified source-code trace.

# **9. SQL Server comparisons and enterprise banking scenarios**

## **9.1 Data-quality engineering comparison**

| Capability                 | SQL Server              | Spark SQL / Databricks                                          |
| -------------------------- | ----------------------- | --------------------------------------------------------------- |
| Conditional transformation | CASE WHEN               | CASE WHEN / `when()`                                            |
| Tolerant conversion        | TRY_CAST, TRY_CONVERT   | TRY_CAST                                                        |
| Required-field enforcement | NOT NULL                | Validation and supported table constraints                      |
| Domain enforcement         | CHECK constraints       | Validation and supported CHECK constraints                      |
| Referential integrity      | Enforced foreign keys   | Explicit validation; UC key constraints generally informational |
| Identity enforcement       | UNIQUE / PRIMARY KEY    | Explicit validation; UC key constraints generally informational |
| Duplicate detection        | GROUP BY / indexes      | GROUP BY / distributed aggregation                              |
| Version selection          | ROW_NUMBER              | Window functions                                                |
| Orphan detection           | NOT EXISTS              | LEFT ANTI JOIN                                                  |
| Quarantine storage         | Exception tables        | Governed Delta tables                                           |
| Transaction processing     | Relational transactions | Depends on storage and transaction capabilities                 |
| Execution diagnostics      | Showplan and DMVs       | Spark UI, EXPLAIN and query profiles                            |

Do not assume that declaring a primary or foreign key in a lakehouse automatically provides SQL Server-style enforcement.

## **9.2 SQL Server reference validation**

```sql
SELECT t.*
FROM dbo.Transactions AS t
WHERE NOT EXISTS (
    SELECT 1
    FROM dbo.Accounts AS a
    WHERE a.AccountId = t.AccountId
);
```

Spark SQL:

```sql
SELECT t.*
FROM transactions t
LEFT ANTI JOIN accounts a
    ON t.account_id = a.account_id;
```

Both identify unmatched transactions.

The physical execution differs. SQL Server may use indexed seeks, nested loops, hash joins or merge joins. Spark may use broadcast hash joins or distributed shuffle-based joins.

## **9.3 Banking scenario — duplicate payment delivery**

A payment processor sends the same transaction three times.

```plaintext
Transaction: PAY-001
Version: 1
Amount: SGD 500.0000
Deliveries: 3
```

Incorrect effect:

\\[ 500+500+500=1500 \\]

Correct idempotent effect:

\\[ 500 \\]

The duplicate deliveries remain part of the ingestion audit but do not generate additional financial effects.

## **9.4 Banking scenario — version conflict**

Two records have:

```plaintext
Transaction ID = PAY-001
Source version = 2
```

But their amounts are different.

| Record | Amount   |
| ------ | -------- |
| A      | 550.0000 |
| B      | 750.0000 |

Neither arrival order nor payload hash determines which amount is financially correct.

A deterministic technical policy can preserve a previously committed state and quarantine the conflict. Final publication should remain blocked until the authoritative source resolves the discrepancy.

## **9.5 Banking scenario — stale update**

Current transaction version:

```plaintext
Version 3
Amount 710.0000
```

An older version arrives:

```plaintext
Version 2
Amount 610.0000
```

Applying it would regress the current state.

The version-aware condition is:

\\[ Apply(e)\iff Version(e)>Version(Current) \\]

A previously unseen stale event may still be recorded in the event ledger for audit.

## **9.6 Banking scenario — tombstone preservation**

Suppose:

```plaintext
Version 1: INSERT
Version 2: DELETE
```

If the current state is physically removed without retaining the deletion version, a replay of version 1 may recreate the deleted transaction.

Preserving the tombstone prevents this.

```plaintext
Current state:
    transaction_id = T001
    source_version = 2
    deleted = true
```

This is an important correctness property for CDC systems.

## **9.7 Banking scenario — missing FX rate**

A transaction can have a valid amount, valid account, valid currency and valid timestamp while lacking an applicable exchange rate.

Under our original M01 contract, that record is quarantined with:

```plaintext
MISSING_OR_AMBIGUOUS_FX
```

This prevents downstream reporting from silently substituting an arbitrary rate.

A later remediation must identify the correct reference snapshot and rerun the relevant validation and reconciliation controls.

# **10. Actual implementation, execution evidence and practical laboratories**

## **10.1 Lesson 20 implementation package**

I recovered the actual M03 archive, including Lessons 13–18, and the Lesson 19 transformation package. I then implemented and executed a new data-quality laboratory using the original M01 fixtures and existing engineering code.

**Lesson 20 — Banking Data Quality Engineering**

Python implementation, actual execution results, regression logs and reproducibility instructions

Download lesson20-quality.zip

The package is incremental. It does not duplicate the previous M03 and Lesson 19 archives.

## **10.2 Actual implementation structure**

```plaintext
banking-engineering/
│
├── m02/
│   ├── banking-m01/
│   │   ├── fixtures/
│   │   ├── pipeline.py
│   │   └── test_pipeline.py
│   ├── lesson09/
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
│
└── lesson20/
    ├── quality.py
    ├── test_quality.py
    ├── results.json
    ├── m01-tests.txt
    ├── notebook-tests.txt
    ├── m02-tests.txt
    ├── lesson19-tests.txt
    ├── lesson20-tests.txt
    └── README.md
```

The new laboratory directly reuses:

| Existing component    | Actual reuse                                        |
| --------------------- | --------------------------------------------------- |
| M01 fixtures          | Original snapshots, references and CDC batches      |
| M01 validation engine | Account, currency, FX and domain validation         |
| M01 CDC engine        | Durable state transitions and replay                |
| Lesson 09             | Regression-tested reconciliation implementation     |
| M02                   | Source manifest verification                        |
| M03                   | Recovered previous engineering package              |
| Lesson 19             | Strict snapshot normalization and exact aggregation |

The Lesson 11 governed hierarchy is retained as the target for the Databricks laboratory, not as a newly verified live deployment.

## **10.3 Actual standalone Python classification**

The implemented classifier combines the existing Lesson 19 snapshot validator with the original M01 domain and reference validator.

```python
def classify(r, accounts, rates):

    reasons = []

    try:
        typed = normalize(r)

    except (ValueError, TypeError, KeyError) as e:
        typed = None
        reasons.append("SNAPSHOT_" + str(e))

    try:
        reason = p.validate(
            r,
            accounts,
            rates
        )

    except (ValueError, TypeError, KeyError):
        reason = "INVALID_STRUCTURE"

    if reason:
        reasons.append(reason)

    return typed, sorted(set(reasons))
```

Here:

```python
normalize()
```

is the actual Lesson 19 typed normalization function.

```python
p.validate()
```

is the original M01 validation function.

This classifier can collect errors from both validators, but each reused validator can stop at its first error. It is therefore a partial multi-reason classifier, not an exhaustive independent rule engine.

## **10.4 Actual snapshot identity validation**

```python
from collections import Counter


def snapshot(rows, accounts, rates):

    accepted = []
    rejected = []

    counts = Counter(
        r.get("transaction_id")
        for r in rows
        if isinstance(
            r.get("transaction_id"), str
        )
    )

    for i, r in enumerate(rows):

        typed, reasons = classify(
            r,
            accounts,
            rates
        )

        if (
            isinstance(
                r.get("transaction_id"), str
            )
            and counts[r["transaction_id"]] > 1
        ):
            reasons.append(
                "DUPLICATE_SNAPSHOT_ID"
            )

        if reasons:
            rejected.append(
                (i, r, reasons)
            )
        else:
            accepted.append(typed)

    assert len(rows) == (
        len(accepted) + len(rejected)
    )

    return accepted, rejected
```

This implementation deliberately rejects all records belonging to a repeated snapshot identity.

It does not arbitrarily select a surviving transaction.

The version-aware CDC implementation remains separate.

## **10.5 Actual source integrity verification**

Manifest-covered files verified

# **11 / 11**

Original snapshot transactions processed

# **20,100**

Original account references

# **2,000**

Original CDC deliveries replayed

# **114**

All 11 original manifest-covered files passed SHA-256 integrity verification.

The new implementation did not regenerate or replace the original banking datasets.

## **10.6 Actual snapshot validation results**

| Metric                           | Golden baseline | Normal workload |
| -------------------------------- | --------------- | --------------- |
| Input records                    | 100             | 20,000          |
| Accepted records                 | 100             | 20,000          |
| Rejected records                 | 0               | 0               |
| Reconciliation groups            | 4               | 75              |
| Strict snapshot validation       | Passed          | Passed          |
| Reference validation             | Passed          | Passed          |
| Snapshot identity validation     | Passed          | Passed          |
| Original manifest reconciliation | Passed          | Passed          |

For both original clean snapshots:

\\[ N\_{input}=N\_{accepted}+N\_{rejected} \\]

Golden baseline:

\\[ 100=100+0 \\]

Normal workload:

\\[ 20000=20000+0 \\]

Both datasets reconciled exactly against the original manifest's expected business-date and currency controls.

## **10.7 Actual CDC classification results**

The original four CDC batches were replayed using the existing M01 SQLite engine.

Actual CDC delivery outcomes

# **114 deliveries**

Applied

105

92.11%

Duplicate

2

1.75%

Stale

1

0.88%

Quarantined

6

5.26%

The accounting invariant passed:

\\[ 114=105+2+1+6 \\]

Unique valid event versions:

\\[ 106=105+1 \\]

Final current state:

| State metric               | Actual result |
| -------------------------- | ------------- |
| Live transactions          | 101           |
| Tombstones                 | 1             |
| Unique valid versions      | 106           |
| Committed batch checkpoint | 4             |
| Publication gate           | BLOCKED       |

Notice that 105 applied events do not imply 105 live transactions. Updates and deletes change existing state rather than always adding new live rows.

## **10.8 Actual quarantine reason distribution**

01234Invalid amountMissing IDOrphan accountVersion conflictMissing/ambiguous FX

| Original M01 reason code  | Count |
| ------------------------- | ----- |
| `INVALID_AMOUNT`          | 2     |
| `MISSING_ID`              | 1     |
| `ORPHAN_ACCOUNT`          | 1     |
| `VERSION_CONFLICT`        | 1     |
| `MISSING_OR_AMBIGUOUS_FX` | 1     |
| **Total**                 | **6** |

The actual quarantine records were recovered from the persistent raw delivery ledger.

| Batch | Zero-based record ordinal | Rejection reason        |
| ----- | ------------------------- | ----------------------- |
| 4     | 2                         | MISSING_ID              |
| 4     | 3                         | INVALID_AMOUNT          |
| 4     | 4                         | ORPHAN_ACCOUNT          |
| 4     | 5                         | INVALID_AMOUNT          |
| 4     | 6                         | VERSION_CONFLICT        |
| 4     | 7                         | MISSING_OR_AMBIGUOUS_FX |

These are original invalid CDC fixtures, not newly fabricated demonstration records.

## **10.9 Actual final financial reconciliation**

| Business date | Currency | Golden count | Final count | Golden net | Final net |
| ------------- | -------- | ------------ | ----------- | ---------- | --------- |
| Dec 25, 2026  | SGD      | 25           | 25          | 115.0000   | 139.3456  |
| Dec 25, 2026  | USD      | 25           | 25          | -140.0000  | -140.0000 |
| Dec 26, 2026  | SGD      | 25           | 25          | 365.0000   | 385.0000  |
| Dec 26, 2026  | USD      | 25           | 25          | -390.0000  | -390.0000 |
| Dec 27, 2026  | USD      | 0            | 1           | 0.0000     | -5.0000   |

All five final groups matched the original expected controls exactly.

Golden baseline

Final state

0 SGD150 SGD300 SGD450 SGDDec 25Dec 26

The SGD chart compares amounts within the same currency. USD remains a separate financial unit.

## **10.10 Actual data-quality rates**

For the original CDC workload:

\\[ NonQuarantinedRate= \frac{108}{114} =94.7368\\% \\]

\\[ QuarantineRate= \frac{6}{114} =5.2632\\% \\]

\\[ DuplicateRate= \frac{2}{114} =1.7544\\% \\]

\\[ StaleRate= \frac{1}{114} =0.8772\\% \\]

\\[ AppliedRate= \frac{105}{114} =92.1053\\% \\]

A non-quarantined delivery is not necessarily an applied state transition.

The metrics must preserve this distinction.

## **10.11 Actual reference-validation execution-work experiment**

The laboratory executed a naive linear account lookup for every original snapshot transaction and counted the actual account-key comparisons.

It then compared those counts with the number of indexed dictionary lookups required by the reference-validation approach.

The measured linear search:

```python
linear = 0

for r in rows:

    for k in account_ids:

        linear += 1

        if k == r["account_id"]:
            break
```

Results:

| Work metric                                | Golden baseline | Normal workload |
| ------------------------------------------ | --------------- | --------------- |
| Transaction records                        | 100             | 20,000          |
| Account reference records                  | 2,000           | 2,000           |
| Actual linear key comparisons              | 550             | 16,002,549      |
| Indexed lookups required                   | 100             | 20,000          |
| Average linear comparisons per transaction | 5.5             | 800.13          |

### **Normal workload — reference lookup work**

Linear key comparisons

**16,002,549**

Indexed lookup requests

**20,000**

Linear scale. Indexed lookup requests are approximately 0.125% of the linear comparison count.

Operation-count ratio

# **800.13×**

Count reduction

# **99.875%**

The ratio is:

\\[ \frac{16002549}{20000} =800.12745 \\]

This is an operation-count comparison, not an 800× measured speedup.

Dictionary lookups involve hashing and internal comparisons, and the dictionary itself must be constructed. Spark joins additionally involve distributed execution, serialization, memory and possibly shuffle.

The experiment demonstrates why selecting the correct algorithm matters before optimizing individual expressions.

## **10.12 Actual deterministic recovery experiments**

The laboratory reused the existing transactional M01 engine and injected failures at three processing boundaries.

| Experiment                        | Observed result              |
| --------------------------------- | ---------------------------- |
| Mid-batch injected failure        | State and report rolled back |
| Before-commit injected failure    | State and report rolled back |
| After-commit lost acknowledgement | Committed state retained     |
| Database reopen                   | Checkpoint recovered         |
| Replay committed batch            | Returned `REPLAY`            |
| Replay all four batches           | No change to final report    |
| Fresh rebuild comparison          | Exact equality               |

The recovered state matched a separately rebuilt reference database and the original manifest's final financial controls.

These are actual local SQLite transaction and reopen experiments. They are not distributed Spark executor-failure tests or physical machine-crash tests.

## **10.13 Actual regression test results**

Executed software regression tests

# **46 / 46 passed**

M01 banking pipeline

18/18

Lesson 09 reconciliation

11/11

M02 integration

8/8

Lesson 19 transformations

5/5

Lesson 20 data quality

4/4

| Test suite | Passed | Observed runtime |
| ---------- | ------ | ---------------- |
| M01        | 18     | 1.193 s          |
| Lesson 09  | 11     | 0.004 s          |
| M02        | 8      | 0.045 s          |
| Lesson 19  | 5      | 0.641 s          |
| Lesson 20  | 4      | 1.182 s          |

The new Lesson 20 tests cover clean-record acceptance, repeated snapshot identity rejection, multiple invalid-input subcases and complete integration with recovery.

The earlier Lessons 13–18 engineering implementations were recovered and preserved. Their complete performance and fault-injection sweeps were not rerun in this turn.

## **10.14 Reproduce the actual laboratory**

Extract the existing archives and the new package into a common directory.

```bash
mkdir banking-engineering

unzip banking-m03-execution-analysis.zip \
    -d banking-engineering

unzip lesson19-transformations.zip \
    -d banking-engineering

unzip lesson20-quality.zip \
    -d banking-engineering

cd banking-engineering
```

Execute:

```bash
python lesson20/quality.py
```

Run the new tests:

```bash
cd lesson20

python -m unittest -v
```

The implementation uses Python standard-library components, including `sqlite3`, `decimal`, `collections` and `zoneinfo`.

Do not run the laboratory with assertions disabled.

## **10.15 Practical PySpark laboratory A — governed source setup**

The remaining laboratories are prepared for execution in PySpark or Databricks Free Edition. PySpark is not installed in the local environment used for the actual tests.

Reuse the established hierarchy:

```plaintext
workspace
├── banking_bronze
│   └── m01_fixtures
├── banking_silver
├── banking_gold
└── banking_control
```

Create a separate Lesson 20 notebook.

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

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)
```

Verify the original manifest hash using the Lesson 19 procedure before processing the selected source.

## **10.16 Practical laboratory B — preserve raw source evidence**

```python
raw_text = (
    spark.read.text(source_path)
    .withColumnRenamed(
        "value",
        "raw_payload"
    )
    .withColumn(
        "payload_hash",
        F.sha2("raw_payload", 256)
    )
)
```

Parse the raw payload using the explicit Lesson 19 schema:

```python
parsed = (
    raw_text
    .withColumn(
        "record",
        F.from_json(
            "raw_payload",
            raw_schema
        )
    )
    .select(
        "raw_payload",
        "payload_hash",
        "record.*"
    )
)
```

Preserving raw payloads allows later inspection of fields that are not retained by the typed schema.

This example does not establish a stable record ordinal or exact JSON key-set validation. Production ingestion must supply a stable delivery identity separately.

## **10.17 Practical laboratory C — parse and classify**

```python
typed = (
    parsed
    .transform(parse_amount)
    .transform(parse_timestamps)
    .transform(derive_business_date)
)
```

Build validation rules:

```python
snapshot_rules = [
    Rule(
        "MISSING_ID",
        required_string("transaction_id")
    ),

    Rule(
        "MISSING_ACCOUNT_ID",
        required_string("account_id")
    ),

    Rule(
        "INVALID_AMOUNT",
        F.col("amount").rlike(
            r"^[0-9]{1,16}(\.[0-9]{1,4})?$"
        )
        & F.col("amount_decimal").isNotNull()
        & (F.col("amount_decimal") > 0)
    ),

    Rule(
        "INVALID_DIRECTION",
        valid_direction("direction")
    ),

    Rule(
        "INVALID_CURRENCY",
        valid_currency("currency")
    ),

    Rule(
        "INVALID_VERSION",
        F.col("source_version") >= 1
    ),

    Rule(
        "INVALID_STATUS",
        F.col("status") == "POSTED"
    ),

    Rule(
        "INVALID_OPERATION",
        F.col("operation").isin(
            "INSERT", "UPDATE", "DELETE"
        )
    ),

    Rule(
        "INVALID_TIMESTAMP",
        F.col("posted_timestamp").isNotNull()
        & F.col("event_timestamp").isNotNull()
        & F.col("posted_at").rlike(
            r"(Z|\+00:00)$"
        )
        & F.col("event_at").rlike(
            r"(Z|\+00:00)$"
        )
    )
]
```

The UTC representation rule is intentionally strict for this laboratory.

```python
classified = apply_rules(
    typed,
    snapshot_rules
)
```

## **10.18 Practical laboratory D — account and FX reference validation**

Assuming the original reference files were uploaded under the Lesson 11 `reference` directory:

```python
accounts = (
    spark.read
    .option("header", True)
    .schema(
        "account_id STRING, "
        "customer_id STRING, "
        "branch_id STRING, "
        "product_id STRING, "
        "currency STRING, "
        "opening_balance STRING, "
        "opened_at STRING, "
        "status STRING"
    )
    .csv(f"{root}/reference/accounts.csv")
)
```

Validate reference uniqueness:

```python
assert (
    accounts
    .groupBy("account_id")
    .count()
    .filter(F.col("count") != 1)
    .limit(1)
    .count()
    == 0
)

assert (
    accounts
    .filter(F.col("account_id").isNull())
    .limit(1)
    .count()
    == 0
)
```

Load FX reference records:

```python
fx = (
    spark.read
    .schema(
        "rate_date DATE, "
        "from_currency STRING, "
        "to_currency STRING, "
        "rate STRING, "
        "source_version LONG, "
        "source STRING"
    )
    .json(
        f"{root}/reference/exchange_rates.jsonl"
    )
)
```

Group FX references before joining to prevent ambiguous rates from multiplying transactions.

```python
fx_counts = (
    fx.filter(
        F.col("to_currency") == "SGD"
    )
    .groupBy(
        "rate_date",
        "from_currency"
    )
    .agg(
        F.count("*").alias("fx_matches")
    )
)
```

Join references:

```python
account_reference = accounts.select(
    F.col("account_id").alias("ref_account_id"),
    F.col("currency").alias("ref_currency")
)

checked = (
    classified
    .join(
        F.broadcast(account_reference),
        F.col("account_id")
        == F.col("ref_account_id"),
        "left"
    )
    .join(
        fx_counts,
        (
            F.col("business_date")
            == F.col("rate_date")
        )
        & (
            F.col("currency")
            == F.col("from_currency")
        ),
        "left"
    )
)
```

Construct reference rules:

```python
reference_reasons = F.filter(
    F.array(
        F.when(
            F.col("ref_account_id").isNull(),
            "ORPHAN_ACCOUNT"
        ),

        F.when(
            F.col("ref_account_id").isNotNull()
            & ~F.col("currency").eqNullSafe(
                F.col("ref_currency")
            ),
            "CURRENCY_MISMATCH"
        ),

        F.when(
            F.coalesce(
                F.col("fx_matches"),
                F.lit(0)
            ) != 1,
            "MISSING_OR_AMBIGUOUS_FX"
        )
    ),
    lambda x: x.isNotNull()
)
```

Append the new reasons:

```python
checked = (
    checked
    .withColumn(
        "rejection_reasons",
        F.concat(
            "rejection_reasons",
            reference_reasons
        )
    )
)
```

The laboratory checks FX reference cardinality, matching the original M01 reference policy. A complete FX conversion pipeline must additionally validate the rate value, effective version and valuation rules.

## **10.19 Practical laboratory E — snapshot duplicate classification**

```python
duplicate_ids = (
    checked
    .filter(
        F.col("transaction_id").isNotNull()
    )
    .groupBy("transaction_id")
    .count()
    .filter(F.col("count") > 1)
    .select(
        "transaction_id",
        F.lit(True).alias("duplicate_id")
    )
)
```

Join the duplicate indicator:

```python
checked = checked.join(
    duplicate_ids,
    "transaction_id",
    "left"
)
```

Append duplicate rejection reasons:

```python
checked = checked.withColumn(
    "rejection_reasons",

    F.when(
        F.coalesce(
            F.col("duplicate_id"),
            F.lit(False)
        ),

        F.concat(
            "rejection_reasons",
            F.array(
                F.lit("DUPLICATE_SNAPSHOT_ID")
            )
        )
    ).otherwise(
        F.col("rejection_reasons")
    )
)
```

Recompute final validity:

```python
classified = checked.withColumn(
    "is_valid",
    F.size("rejection_reasons") == 0
)
```

This reproduces the new local snapshot laboratory's conservative duplicate-ID policy in intent.

## **10.20 Practical laboratory F — data-quality metrics**

```python
metrics = classified.agg(
    F.count("*").alias("input_count"),

    F.sum(
        F.when(
            F.col("is_valid"), 1
        ).otherwise(0)
    ).alias("accepted_count"),

    F.sum(
        F.when(
            ~F.col("is_valid"), 1
        ).otherwise(0)
    ).alias("rejected_count")
)
```

Collect the single metrics row:

```python
m = metrics.first()

accepted_count = m.accepted_count or 0
rejected_count = m.rejected_count or 0

assert m.input_count == (
    accepted_count + rejected_count
)
```

Rule-level counts:

```python
reason_metrics = (
    classified
    .select(
        F.explode(
            "rejection_reasons"
        ).alias("reason")
    )
    .groupBy("reason")
    .count()
)

reason_metrics.show(truncate=False)
```

Expected clean snapshot results:

| Dataset  | Input  | Accepted | Rejected |
| -------- | ------ | -------- | -------- |
| Baseline | 100    | 100      | 0        |
| Normal   | 20,000 | 20,000   | 0        |

These expectations are supported by the actual local implementation, but native Spark execution remains pending.

## **10.21 Practical laboratory G — financial reconciliation**

```python
accepted = (
    classified
    .filter("is_valid")
    .withColumn(
        "signed_amount",
        F.when(
            F.col("direction") == "CREDIT",
            F.col("amount_decimal")
        ).when(
            F.col("direction") == "DEBIT",
            -F.col("amount_decimal")
        )
    )
)
```

Aggregate:

```python
reconciliation = (
    accepted
    .groupBy(
        "business_date",
        "currency"
    )
    .agg(
        F.count("*").alias(
            "transaction_count"
        ),
        F.sum("signed_amount").alias(
            "net_amount"
        )
    )
)
```

Use the original manifest controls:

```python
control_key = (
    "baseline"
    if dataset == "baseline"
    else "normal_totals"
)

expected = {
    k: tuple(v)
    for k, v in
    manifest["expected"][control_key].items()
}
```

Reuse the Lesson 19 `canonical_result()` function to compare exact scaled-integer amounts:

```python
assert canonical_result(
    reconciliation.collect()
) == expected
```

Publication should require both exact reconciliation and an acceptable critical-exception count.

## **10.22 Practical laboratory H — SQL equivalence**

Register the accepted typed dataset:

```python
accepted.createOrReplaceTempView(
    "lesson20_accepted"
)
```

SQL:

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(signed_amount) AS net_amount
FROM lesson20_accepted
GROUP BY
    business_date,
    currency;
```

PySpark comparison:

```python
sql_result = spark.sql("""
    SELECT
        business_date,
        currency,
        COUNT(*) AS transaction_count,
        SUM(signed_amount) AS net_amount
    FROM lesson20_accepted
    GROUP BY business_date, currency
""")

assert reconciliation.schema == sql_result.schema

assert (
    reconciliation
    .exceptAll(sql_result)
    .limit(1)
    .count() == 0
)

assert (
    sql_result
    .exceptAll(reconciliation)
    .limit(1)
    .count() == 0
)
```

This checks aggregation equivalence over the same accepted dataset. To verify the entire validation implementation independently, implement the same rule set and reference joins in SQL and compare the accepted and rejected multisets separately.

## **10.23 Practical laboratory I — execution-plan inspection**

```python
classified.explain("extended")

classified.explain("formatted")

reconciliation.explain("formatted")
```

Investigate:

| Operator or property | Engineering question                         |
| -------------------- | -------------------------------------------- |
| Scan                 | Which source columns are required?           |
| Project              | Are validation expressions consolidated?     |
| Filter               | Which predicates were pushed down?           |
| BroadcastHashJoin    | Was the account reference broadcast?         |
| Exchange             | Where does distributed redistribution occur? |
| HashAggregate        | How are duplicate IDs and metrics grouped?   |
| Sort                 | Is ordering required?                        |
| AdaptiveSparkPlan    | Did AQE alter execution?                     |

Apply the M03 execution-analysis methodology to compare actual input rows, shuffle bytes, spill, task durations and output cardinality.

Do not infer physical performance solely from the number of DataFrame API calls.

## **10.24 Practical laboratory J — governed quarantine storage**

Proposed target tables:

```plaintext
workspace.banking_control.lesson20_quarantine
workspace.banking_control.lesson20_quality_metrics
workspace.banking_control.lesson20_publication_runs
```

Example quarantine DDL:

```sql
CREATE TABLE IF NOT EXISTS
workspace.banking_control.lesson20_quarantine
(
    quarantine_id STRING,
    source_batch_id STRING,
    source_ordinal BIGINT,
    transaction_id STRING,
    source_version BIGINT,
    raw_payload STRING,
    payload_hash STRING,
    rejection_reasons ARRAY<STRING>,
    rule_set_version STRING,
    detected_at TIMESTAMP,
    pipeline_run_id STRING,
    resolution_status STRING
)
USING DELTA;
```

A stable `quarantine_id` should be derived from a stable source delivery identity and validation context.

Avoid blind append operations during replay. An idempotent write strategy must ensure that rerunning the same delivery does not create duplicate quarantine records.

The full multi-table transactional publication protocol will require additional Delta Lake and orchestration concepts in later phases.

# **11. Troubleshooting, anti-patterns and production engineering practices**

## **11.1 Common data-quality failures**

| Symptom                                    | Root cause                                        | Resolution                                       |
| ------------------------------------------ | ------------------------------------------------- | ------------------------------------------------ |
| Accepted + rejected does not equal input   | NULL predicate results                            | Convert unknown validity to FALSE                |
| Duplicate transaction effects              | Delivery identity confused with business identity | Maintain an event ledger                         |
| Incorrect latest version                   | Arbitrary `dropDuplicates()`                      | Validate versions and use deterministic ordering |
| Unexpected row multiplication              | Duplicate reference keys                          | Validate reference uniqueness before joining     |
| Missing financial amounts                  | Invalid casts or silent null replacement          | Preserve source values and quarantine            |
| Incorrect daily totals                     | Timezone or business-date mismatch                | Apply explicit temporal semantics                |
| Stale record overwrites newer state        | Missing version comparison                        | Enforce monotonic state transitions              |
| Deleted record reappears                   | Tombstone removed prematurely                     | Preserve deletion version                        |
| Quarantine grows during replay             | Non-idempotent exception writes                   | Use stable quarantine identity                   |
| Different validation results after restart | Reference data or rule definitions changed        | Pin reference and rule versions                  |
| Slow validation pipeline                   | Repeated scans and actions                        | Consolidate expressions and metrics              |
| Executor memory pressure                   | Oversized broadcast or aggregation state          | Inspect execution metrics and join strategy      |

## **11.2 Data-quality anti-patterns**

### **Anti-pattern A — silently dropping invalid records**

```python
clean = raw.dropna()
```

This loses exception evidence and may remove records that contain legitimate optional nulls.

Prefer explicit classification and accounting.

### **Anti-pattern B — replacing invalid monetary amounts with zero**

```python
df.fillna({
    "amount": 0
})
```

A missing financial amount and a zero financial amount are different business states.

### **Anti-pattern C — arbitrary deduplication**

```python
df.dropDuplicates(["transaction_id"])
```

This can discard valid newer versions or conceal conflicting payloads.

### **Anti-pattern D — using Python UDFs for every validation rule**

```python
@udf("boolean")
def valid_amount(value):
    ...
```

Prefer built-in expressions when they can express the required semantics. They expose more information to Catalyst and avoid unnecessary Python execution boundaries.

### **Anti-pattern E — counting each validation rule separately**

```python
for rule in rules:
    df.filter(~rule.predicate).count()
```

Prefer consolidated aggregations and explicit NULL handling.

### **Anti-pattern F — equating successful processing with publication approval**

```plaintext
Spark job succeeded
    ↓
Publish financial output
```

Instead:

```plaintext
Spark job succeeded
    ↓
Validate accounting invariants
    ↓
Validate financial reconciliation
    ↓
Evaluate critical exceptions
    ↓
Verify publication controls
    ↓
Publish or block
```

## **11.3 Rule versioning**

A reproducible pipeline should record the exact validation policy used.

For example:

```json
{
  "rule_set": "banking-transaction-quality",
  "rule_set_version": "1",
  "amount_precision": 20,
  "amount_scale": 4,
  "business_timezone": "Asia/Singapore",
  "duplicate_snapshot_policy": "reject_all",
  "cdc_conflict_policy": "preserve_committed_quarantine_conflict",
  "critical_exception_policy": "block_publication"
}
```

This is a proposed configuration representation, not an additional executed configuration file in the Lesson 20 package.

If the rule set changes, historical replay must explicitly decide whether to use the original rule version or revalidate under the new policy.

## **11.4 Deterministic replay model**

A useful formal model is:

\\[ Output=F(D,R,V,C,S_0) \\]

Where:

- \\(D\\): ordered source deliveries.
- \\(R\\): reference-data snapshot.
- \\(V\\): validation rule version.
- \\(C\\): processing configuration.
- \\(S_0\\): initial committed state.

For deterministic replay:

\\[ F(D,R,V,C,S_0) = F(D,R,V,C,S_0) \\]

This apparently simple equality has important implications.

Changing reference data, timezone settings, source ordering, conflict policy or validation rules can change the result even when the source files remain identical.

## **11.5 Financial pipeline invariants**

The following invariants should be enforced throughout the banking pipeline.

| Invariant                | Requirement                                            |
| ------------------------ | ------------------------------------------------------ |
| Source integrity         | Input digest matches approved manifest                 |
| Delivery accounting      | Every delivery has one terminal processing status      |
| Event identity           | No conflicting payload silently overwrites an event    |
| Version monotonicity     | Current-state version never regresses                  |
| Tombstone integrity      | Deleted state cannot be resurrected by stale replay    |
| Reference integrity      | Required reference relationships are valid             |
| Monetary precision       | No unauthorized rounding or floating-point conversion  |
| Currency integrity       | Different currencies are not summed without conversion |
| Temporal integrity       | Business dates follow the approved timezone            |
| Financial reconciliation | Every expected date/currency group matches             |
| Recovery integrity       | Committed effects are not applied twice                |
| Publication integrity    | Critical exceptions prevent unauthorized publication   |

## **11.6 Enterprise production architecture**

This is the target architecture for the subsequent Delta Lake, Medallion Architecture and production engineering phases.

# **12. Lesson completion, official references and next lesson**

## **12.1 Engineering completion status**

| Engineering objective                       | Status                 |
| ------------------------------------------- | ---------------------- |
| Recover actual M02 and M03 implementations  | Completed              |
| Recover actual Lesson 19 implementation     | Completed              |
| Verify original fixture integrity           | 11/11 passed           |
| Process original golden baseline            | 100/100 accepted       |
| Process original normal workload            | 20,000/20,000 accepted |
| Validate snapshot identity                  | Passed                 |
| Validate account and FX references          | Passed locally         |
| Replay original invalid CDC fixtures        | Completed              |
| Account for all CDC deliveries              | 114/114                |
| Reproduce original quarantine reasons       | 6/6                    |
| Verify final financial reconciliation       | 5/5 groups             |
| Execute reference lookup work experiment    | Completed              |
| Execute transactional failure injection     | Passed                 |
| Verify deterministic replay                 | Passed                 |
| Execute regression tests                    | 46/46 passed           |
| Execute native PySpark validation           | Pending                |
| Execute Databricks Free Edition laboratory  | Pending                |
| Verify live Spark SQL/DataFrame equivalence | Pending                |
| Capture native Spark execution metrics      | Pending                |

## **12.2 Actual implementation versus conceptual architecture**

The local engineering results and the prepared Spark laboratories must remain clearly distinguished.

| Capability                       | Evidence                  |
| -------------------------------- | ------------------------- |
| Python snapshot validation       | Actually executed         |
| Original reference validation    | Actually executed         |
| SQLite CDC state transitions     | Actually executed         |
| Local rollback and restart       | Actually executed         |
| Financial reconciliation         | Actually verified         |
| Linear lookup comparison counts  | Actually measured         |
| Catalyst optimization behavior   | Conceptual explanation    |
| Spark broadcast join performance | Analytical model          |
| Spark validation rule framework  | Prepared, not executed    |
| Databricks quarantine tables     | Proposed design           |
| Distributed recovery             | Not tested in this lesson |

Important implementation boundaries:

- The new local classifier reuses existing validators rather than replacing them with a fully independent validation engine.
- Its rejection reason collection is partial rather than exhaustive.
- The strict snapshot duplicate policy rejects all repeated identities. The existing CDC engine retains its different version-aware policy.
- The full Lessons 13–18 performance and recovery regression sweeps were not rerun.
- No native PySpark installation or live Databricks environment was available.
- Apache Spark source-code entry points were provided, but a pinned upstream release was not independently inspected.
- The measured operation-count reduction must not be interpreted as a measured Spark runtime improvement.

## **12.3 Core engineering takeaways**

Data cleaning is not merely removing null values, trimming strings or eliminating duplicates.

Production data-quality engineering combines:

\\[ \begin{aligned} DataQuality={}&Contracts\\\ &+Validation\\\ &+Identity\\\ &+Determinism\\\ &+Reconciliation\\\ &+Recoverability \end{aligned} \\]

The most important distinction established in this lesson is between a valid delivery, a unique event, an applied state transition and a live business record.

These quantities are related but not interchangeable.

Our actual CDC workload demonstrates this clearly:

Source deliveries

# **114**

Unique valid event versions

# **106**

Applied state transitions

# **105**

Final live transactions

# **101**

All expected financial totals reconciled, but publication remained blocked because six critical exceptions were unresolved.

That is the intended behavior of a controlled financial data pipeline.

## **12.4 Official references**

### **Apache Spark**

| Reference                                                                                                                            | Subject                              |
| ------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------ |
| [PySpark DataFrame API](https://spark.apache.org/docs/latest/api/python/reference/pyspark.sql/dataframe.html?utm_source=chatgpt.com) | Structured transformations           |
| [PySpark Column API](https://spark.apache.org/docs/latest/api/python/reference/pyspark.sql/column.html?utm_source=chatgpt.com)       | Advanced expressions                 |
| [Built-in SQL functions](https://spark.apache.org/docs/latest/sql-ref-functions-builtin.html?utm_source=chatgpt.com)                 | Conditional and validation functions |
| [SQL null semantics](https://spark.apache.org/docs/latest/sql-ref-null-semantics.html?utm_source=chatgpt.com)                        | Three-valued logic                   |
| [ANSI compliance](https://spark.apache.org/docs/latest/sql-ref-ansi-compliance.html?utm_source=chatgpt.com)                          | Casting and overflow                 |
| [SQL joins](https://spark.apache.org/docs/latest/sql-ref-syntax-qry-select-join.html?utm_source=chatgpt.com)                         | Referential validation               |
| [Window functions](https://spark.apache.org/docs/latest/sql-ref-syntax-qry-select-window.html?utm_source=chatgpt.com)                | Deterministic version selection      |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)              | Join and query optimization          |
| [Apache Spark source repository](https://github.com/apache/spark?utm_source=chatgpt.com)                                             | Internal implementation              |

### **Databricks**

| Reference                                                                                                                      | Subject                           |
| ------------------------------------------------------------------------------------------------------------------------------ | --------------------------------- |
| [Databricks documentation](https://docs.databricks.com/?utm_source=chatgpt.com)                                                | Platform engineering              |
| [Databricks SQL language reference](https://docs.databricks.com/aws/en/sql/language-manual/?utm_source=chatgpt.com)            | SQL transformations               |
| [Lakeflow expectations](https://docs.databricks.com/aws/en/ldp/expectations?utm_source=chatgpt.com)                            | Declarative data-quality controls |
| [Databricks constraints](https://docs.databricks.com/aws/en/tables/constraints?utm_source=chatgpt.com)                         | Table constraints                 |
| [Free Edition limitations](https://docs.databricks.com/aws/en/getting-started/free-edition-limitations?utm_source=chatgpt.com) | Laboratory compatibility          |

### **Microsoft SQL Server**

| Reference                                                                                                                                                           | Subject               |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------- |
| [Primary and foreign key constraints](https://learn.microsoft.com/en-us/sql/relational-databases/tables/primary-and-foreign-key-constraints?utm_source=chatgpt.com) | Referential integrity |
| [Unique and check constraints](https://learn.microsoft.com/en-us/sql/relational-databases/tables/unique-constraints-and-check-constraints?utm_source=chatgpt.com)   | Domain enforcement    |
| [TRY_CAST](https://learn.microsoft.com/en-us/sql/t-sql/functions/try-cast-transact-sql?utm_source=chatgpt.com)                                                      | Tolerant conversion   |
| [ROW_NUMBER](https://learn.microsoft.com/en-us/sql/t-sql/functions/row-number-transact-sql?utm_source=chatgpt.com)                                                  | Version selection     |

These are official reference entry points. Their current contents and URL availability were not independently checked during this lesson.

# **Phase 04 — Learning progression**

Following our established teaching sequence rather than the original roadmap numbering:

Lesson 19 — Spark SQL & PySpark DataFrame Programming Fundamentals

Covered

Lesson 20 — Advanced DataFrame Transformations, Data Cleaning & Data Quality Engineering

Covered

21

Lesson 21 — String, Numeric, Date & Timestamp Functions

Next lesson

22

Lesson 22 — Complex Data Types, Nested Structures & JSON Processing

23

Lesson 23 — Joins & Relational Data Integration

24

Lesson 24 — Aggregations, Window Functions & Analytical Transformations

25

Lesson 25 — Transformation Performance Engineering & M04 Integration

# **Next lesson**

## **Lesson 21 — String, Numeric, Date & Timestamp Functions**

The next lesson will focus on the internal semantics, correctness and performance of Spark's built-in scalar functions. It will extend the data-quality framework developed here with more sophisticated financial, textual and temporal transformations.

Start Lesson 21 — String, Numeric, Date & Timestamp Functions.

Continue our established Phase 04 — SQL and PySpark Transformations teaching sequence, distinguishing it from the original roadmap numbering. Follow our established 12-section learning standard.

Teach me in full technical detail, including Spark SQL and PySpark built-in scalar functions, string representations, UTF-8 and Unicode semantics, collation, trim, ltrim, rtrim, upper, lower, length, substring, split, concat, concat_ws, translate, regexp_replace, regexp_extract, regular expression processing, string normalization, hashing, sha2, numeric functions, abs, sign, round, bround, floor, ceil, greatest, least, decimal arithmetic, precision and scale propagation, rounding modes, overflow, financial calculations, exchange-rate conversion, date and timestamp parsing, formatting patterns, DateType, TimestampType, TimestampNTZType, Unix epoch representations, microsecond precision, timezone conversion, daylight-saving transitions, date_add, date_sub, datediff, months_between, add_months, date_trunc, extract, year, month, day, business-date calculation, settlement dates, calendar boundaries, deterministic temporal transformations, ANSI semantics, null propagation and execution-plan optimization.

Include internal architecture diagrams, mathematical derivations, worked financial and temporal calculations, SQL Server comparisons, Apache Spark source-code investigation, actual standalone Python implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 and M03 packages, Lessons 13–18, Lesson 19 typed transformation implementation and Lesson 20 data-quality implementation.

Reuse the original 100-row golden baseline, 20,000-row normal workload, original exchange-rate reference data and relevant CDC fixtures.

Include actual execution tests, exact decimal calculations, rounding validation, Unicode normalization experiments, timezone-boundary tests, foreign-exchange reconciliation, deterministic replay and execution-work comparisons.

Distinguish actual implementation results from conceptual architecture and pending live Spark and Databricks experiments.

No knowledge assessment.
