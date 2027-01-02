# **Lesson 21 — String, Numeric, Date & Timestamp Functions**

## **Phase 04 — SQL and PySpark Transformations**

In Lesson 19, we established typed DataFrame transformations. In Lesson 20, we developed data-quality validation, deterministic identity resolution, quarantine processing and financial publication controls.

Lesson 21 builds upon those foundations by investigating the scalar functions responsible for transforming individual values within distributed datasets.

Although functions such as `trim()`, `round()` and `to_timestamp()` appear simple, their internal semantics can have significant consequences for financial correctness, distributed execution performance and reproducibility.

We will continue our established teaching sequence rather than the original Master Roadmap v2.0 numbering.

# **1. Learning objectives and engineering foundations**

## **1.1 Learning objectives**

| Knowledge area           | Engineering competency                               |
| ------------------------ | ---------------------------------------------------- |
| String representations   | Understand UTF-8, Unicode and binary representations |
| String transformations   | Implement deterministic text normalization           |
| Collation                | Understand equality, ordering and case sensitivity   |
| Regular expressions      | Extract, validate and transform structured text      |
| Hashing                  | Construct reproducible payload fingerprints          |
| Numeric functions        | Understand arithmetic and rounding semantics         |
| Decimal arithmetic       | Preserve exact financial precision                   |
| Foreign exchange         | Implement controlled currency conversion             |
| Temporal data types      | Distinguish dates, instants and local timestamps     |
| Timezone conversion      | Correctly derive local business dates                |
| Calendar arithmetic      | Calculate settlement and reporting periods           |
| Daylight saving          | Handle ambiguous and nonexistent local times         |
| Catalyst optimization    | Understand scalar expression execution               |
| Financial reconciliation | Validate transformed monetary results                |

## **1.2 Relationship to previous lessons**

| Lesson | Foundation reused                                     |
| ------ | ----------------------------------------------------- |
| 05     | Data encoding and file representations                |
| 06     | CDC, incremental processing and financial correctness |
| 09     | Parameterized reconciliation                          |
| 11–12  | Unity Catalog and M02 integration                     |
| 13–16  | Distributed execution, shuffle and memory             |
| 17     | Catalyst expression optimization                      |
| 18     | M03 execution analysis                                |
| 19     | Typed DataFrame programming                           |
| 20     | Data-quality validation                               |
| 21     | Scalar transformation semantics                       |

## **1.3 Scalar functions versus other function categories**

A scalar function transforms values associated with an individual row.

\\[ f:D_1\times D_2\times\cdots\times D_k\rightarrow R \\]

For example:

\\[ Upper(\text{"sgd"})=\text{"SGD"} \\]

\\[ Round(125.4567,2)=125.46 \\]

| Function category | Input                       | Output                          |
| ----------------- | --------------------------- | ------------------------------- |
| Scalar            | Individual row values       | One value per row               |
| Aggregate         | Group of rows               | One value per group             |
| Window            | Row and associated window   | One value per row               |
| Generator         | Individual row              | Zero or more output rows        |
| Higher-order      | Array or map and expression | Transformed collection or value |

Scalar functions generally do not require a shuffle by themselves. However, using their results as join, grouping or partitioning keys can introduce distributed redistribution.

## **1.4 Scalar expression execution architecture**

Native Spark functions expose their expression semantics to Catalyst. This is a major advantage over opaque Python UDFs.

# **2. String representations, UTF-8, Unicode and collation**

## **2.1 Characters are not bytes**

A string can be measured in several different ways.

| Measurement             | Meaning                               |
| ----------------------- | ------------------------------------- |
| Byte length             | Number of encoded bytes               |
| Code-point length       | Number of Unicode code points         |
| UTF-16 code-unit length | Number of 16-bit encoding units       |
| Grapheme length         | Number of perceived visual characters |

These measurements are not interchangeable.

For example, the character `é` has at least two common Unicode representations.

- Precomposed: U+00E9.
- Decomposed: U+0065 followed by U+0301.

Both can appear visually identical.

# **é**

**Precomposed**

U+00E9

C3

A9

2 UTF-8 bytes · 1 code point

# **é**

**Decomposed**

U+0065 + U+0301

65

CC

81

3 UTF-8 bytes · 2 code points

Both representations can display as one perceived character, but their binary values and hashes differ.

## **2.2 UTF-8 encoding**

UTF-8 uses variable-length encoding.

| Unicode range                       | Encoded length |
| ----------------------------------- | -------------- |
| U+0000–U+007F                       | 1 byte         |
| U+0080–U+07FF                       | 2 bytes        |
| U+0800–U+FFFF, excluding surrogates | 3 bytes        |
| U+10000–U+10FFFF                    | 4 bytes        |

Example:

| String | Code points | UTF-8 bytes |
| ------ | ----------- | ----------- |
| `SGD`  | 3           | 3           |
| `é`    | 1           | 2           |
| `银行`   | 2           | 6           |
| `😀`   | 1           | 4           |
| `🇸🇬` | 2           | 8           |

For storage, serialization and network cost estimation, byte length is often more relevant than character length.

## **2.3 Spark internal string representation**

In conventional JVM-based Spark SQL execution, strings are commonly represented internally using Spark's `UTF8String` abstraction.

Conceptually:

```plaintext
UTF8String
├── Base memory object
├── Memory offset
└── Number of bytes
        │
        ▼
    UTF-8 encoded data
```

This representation allows Spark to work with UTF-8 data without necessarily converting every value into a Java `String`.

Benefits include reduced object allocation, compatibility with binary row representations and efficient byte-oriented operations.

Some operations still require decoding or conversion, particularly those involving complex Unicode semantics or Java regular expressions.

## **2.4 Spark string length functions**

```python
from pyspark.sql import functions as F

df.select(
    "value",
    F.length("value").alias("characters"),
    F.octet_length("value").alias("bytes"),
    F.hex(
        F.encode("value", "UTF-8")
    ).alias("utf8_hex")
)
```

SQL equivalent:

```sql
SELECT
    value,
    LENGTH(value) AS characters,
    OCTET_LENGTH(value) AS bytes,
    HEX(ENCODE(value, 'UTF-8')) AS utf8_hex
FROM text_examples;
```

Spark string length does not measure user-perceived grapheme clusters.

## **2.5 Unicode normalization**

Unicode defines four standard normalization forms.

| Form | Meaning                                             |
| ---- | --------------------------------------------------- |
| NFC  | Canonical decomposition followed by composition     |
| NFD  | Canonical decomposition                             |
| NFKC | Compatibility decomposition followed by composition |
| NFKD | Compatibility decomposition                         |

For example:

```python
import unicodedata

a = "\u00e9"
b = "e\u0301"

assert a != b

assert (
    unicodedata.normalize("NFC", a)
    == unicodedata.normalize("NFC", b)
)
```

Compatibility normalization is more aggressive.

```python
unicodedata.normalize("NFKC", "Ａ００１")
# 'A001'
```

This can be useful for search fields, but dangerous for financial identifiers.

If `Ａ００１` and `A001` are distinct source identities, compatibility normalization could merge two different records.

**Never normalize business identifiers without an explicitly approved identity contract.**

## **2.6 Collation**

Collation defines how strings are compared and ordered.

A collation can control:

- Case sensitivity.
- Accent sensitivity.
- Binary versus linguistic ordering.
- Locale-specific comparison behavior.
- Trailing-space comparison behavior.

Modern Spark releases and Databricks runtimes support collation capabilities, although the available names and supported operations depend on the runtime version.

Illustrative SQL for a compatible runtime:

```sql
SELECT
    COLLATE('sgd', 'UTF8_LCASE')
        = COLLATE('SGD', 'UTF8_LCASE');
```

Binary comparison would ordinarily distinguish these values.

Case-insensitive comparison can treat them as equivalent.

Collation is not the same operation as Unicode normalization. A comparison policy does not necessarily rewrite the underlying bytes.

## **2.7 Banking implications**

Suppose a customer name is stored in two Unicode forms.

A binary join can fail to match them, even though they look identical.

Conversely, applying an overly aggressive normalization policy to account IDs can incorrectly match distinct accounts.

| Field                 | Appropriate policy                   |
| --------------------- | ------------------------------------ |
| Customer display name | Preserve original text               |
| Customer search name  | Approved normalization and collation |
| Account ID            | Exact identity contract              |
| Transaction ID        | Exact identity contract              |
| Currency code         | Approved ASCII representation        |
| Raw payload hash      | Exact original bytes                 |
| Semantic fingerprint  | Explicit canonical representation    |

The correct normalization policy depends on the business meaning of the field.

# **3. Advanced string functions and text transformations**

## **3.1 Core string function reference**

| Spark SQL             | PySpark                 | Purpose                    |
| --------------------- | ----------------------- | -------------------------- |
| `TRIM(s)`             | `F.trim(s)`             | Remove surrounding spaces  |
| `LTRIM(s)`            | `F.ltrim(s)`            | Remove leading spaces      |
| `RTRIM(s)`            | `F.rtrim(s)`            | Remove trailing spaces     |
| `UPPER(s)`            | `F.upper(s)`            | Uppercase conversion       |
| `LOWER(s)`            | `F.lower(s)`            | Lowercase conversion       |
| `LENGTH(s)`           | `F.length(s)`           | Character length           |
| `OCTET_LENGTH(s)`     | `F.octet_length(s)`     | Byte length                |
| `SUBSTRING(s,p,n)`    | `F.substring(s,p,n)`    | Extract substring          |
| `SPLIT(s,p)`          | `F.split(s,p)`          | Split using regex          |
| `CONCAT(...)`         | `F.concat(...)`         | Concatenate values         |
| `CONCAT_WS(...)`      | `F.concat_ws(...)`      | Concatenate with separator |
| `TRANSLATE(...)`      | `F.translate(...)`      | Character substitution     |
| `REPLACE(...)`        | `F.replace(...)`        | Literal replacement        |
| `REGEXP_REPLACE(...)` | `F.regexp_replace(...)` | Regex replacement          |
| `REGEXP_EXTRACT(...)` | `F.regexp_extract(...)` | Regex extraction           |
| `SHA2(s,256)`         | `F.sha2(s,256)`         | SHA-256 fingerprint        |

API availability and argument flexibility vary by Spark version.

## **3.2 Trimming and case conversion**

```python
normalized = df.withColumns({
    "currency_normalized":
        F.upper(F.trim("currency")),

    "description_normalized":
        F.trim("description")
})
```

| Input     | TRIM    | UPPER(TRIM) |
| --------- | ------- | ----------- |
| `" SGD "` | `"SGD"` | `"SGD"`     |
| `"usd "`  | `"usd"` | `"USD"`     |
| `"   "`   | `""`    | `""`        |
| NULL      | NULL    | NULL        |

Ordinary trimming should not be assumed to remove tabs, nonbreaking spaces or every Unicode whitespace character.

A more explicit whitespace policy might use:

```python
F.regexp_replace(
    "description",
    r"(?U)^\s+|\s+$",
    ""
)
```

The `(?U)` flag enables Unicode character-class behavior in Java regular expressions.

Even then, invisible formatting characters such as zero-width spaces may require separate rules.

## **3.3 Unicode case conversion is not always length-preserving**

Some Unicode characters can expand during case conversion.

For example, uppercasing the German letter `ß` can produce `SS`.

Therefore:

\\[ Length(Upper(s))\ne Length(s) \\]

is possible.

Do not assume a string's length remains constant after normalization.

## **3.4 Substring semantics**

Spark SQL uses one-based positions for ordinary positive substring offsets.

```sql
SELECT SUBSTRING('SGD-20261225-001', 5, 8);
```

Result:

```plaintext
20261225
```

PySpark:

```python
df.withColumn(
    "date_fragment",
    F.substring("reference", 5, 8)
)
```

Negative positions can address characters relative to the end of the string.

This differs from ordinary Python slicing:

```python
reference = "SGD-20261225-001"

reference[4:12]
# '20261225'
```

Spark:

```plaintext
Position:  1 2 3 4 5 6 7 8 9 ...
Value:     S G D - 2 0 2 6 1 ...
                   └───────────
                     Start at 5
```

## **3.5 Split semantics**

```python
df.withColumn(
    "parts",
    F.split("reference", "-")
)
```

For:

```plaintext
SGD-20261225-001
```

The result is:

```plaintext
["SGD", "20261225", "001"]
```

Extract elements:

```python
parts = F.split("reference", "-")

df.select(
    parts.getItem(0).alias("currency"),
    parts.getItem(1).alias("date_fragment"),
    parts.getItem(2).alias("sequence")
)
```

`split()` accepts a regular expression, not simply a literal delimiter.

To split on a period:

```python
F.split("value", r"\.")
```

Using `"."` instead would match almost any character.

## **3.6 CONCAT versus CONCAT_WS**

\| Expression | Result |\
\|---|---|\
\| `concat('A','B')` | `AB` |\
\| `concat('A',NULL,'B')` | NULL |\
\| `concat_ws('|','A','B')` | `A\|B` |\
\| `concat_ws('|','A',NULL,'B')` | `A\|B` |

`concat_ws()` skips null input values.

This is convenient for display strings but potentially dangerous for composite identities.

For example:

```plaintext
Record 1: ["A", NULL, "B"]
Record 2: ["A", "B", NULL]
```

Both can produce:

```plaintext
A|B
```

Consequently, hashing the concatenated result does not solve the ambiguity.

A robust canonical representation must preserve field positions, nulls, types and delimiter boundaries.

## **3.7 Character translation**

```python
F.translate(
    "reference",
    "abc",
    "ABC"
)
```

Translation maps individual characters by position.

For example:

```sql
SELECT TRANSLATE('123-456', '-', '');
```

Result:

```plaintext
123456
```

Unlike regular-expression replacement, `translate()` is not a pattern-matching operation.

Use it for controlled character mappings.

## **3.8 Regular-expression extraction**

Consider a payment reference:

```plaintext
PAY-SGD-20261225-000123
```

Define a validation pattern:

```python
pattern = (
    r"^PAY-([A-Z]{3})-"
    r"([0-9]{8})-([0-9]{6})$"
)
```

Extract fields:

```python
parsed = df.withColumns({
    "currency": F.regexp_extract(
        "reference", pattern, 1
    ),

    "date_fragment": F.regexp_extract(
        "reference", pattern, 2
    ),

    "sequence": F.regexp_extract(
        "reference", pattern, 3
    )
})
```

| Group | Value                       |
| ----- | --------------------------- |
| 0     | Complete matching reference |
| 1     | SGD                         |
| 2     | 20261225                    |
| 3     | 000123                      |

Spark `regexp_extract()` returns an empty string when the pattern or selected group does not match, rather than automatically returning NULL.

A successful regex match also does not establish that `20261225` represents a valid calendar date. Semantic parsing is a separate validation step.

## **3.9 Regex execution cost**

Spark SQL regex functions commonly rely on Java regular-expression processing.

The execution cost depends on:

- Input length.
- Pattern complexity.
- Whether a pattern is constant or varies per row.
- Number of capturing groups.
- Backtracking behavior.
- Number of repeated evaluations.

Avoid nested ambiguous quantifiers when simpler bounded patterns are available.

For structured transaction identifiers, prefer explicit lengths and character classes.

```python
r"^[A-Z]{3}-[0-9]{8}-[0-9]{6}$"
```

This is more predictable than a broad pattern that repeatedly searches arbitrary text.

# **4. Hashing, canonicalization and deterministic identity**

## **4.1 Hash functions**

| Function     | Typical purpose                   |
| ------------ | --------------------------------- |
| `hash()`     | General Spark hashing             |
| `xxhash64()` | Fast noncryptographic fingerprint |
| `crc32()`    | Error-detection checksum          |
| `md5()`      | Legacy digest                     |
| `sha1()`     | Legacy cryptographic digest       |
| `sha2()`     | Cryptographic fingerprint         |

For integrity verification of banking fixtures, we continue using SHA-256.

```python
df.withColumn(
    "payload_sha256",
    F.sha2("raw_payload", 256)
)
```

SHA-256 produces a 256-bit digest, commonly represented as 64 hexadecimal characters.

## **4.2 Hashing architecture**

Source valueCanonical representationUTF-8 bytesSHA-256256-bit digest

A hash function operates on bytes, not on human-perceived meaning.

Two visually equivalent strings can produce different digests if their encoded representations differ.

## **4.3 Raw hashes versus semantic hashes**

A raw hash preserves exact source representation:

```python
import hashlib

raw_hash = hashlib.sha256(
    raw_bytes
).hexdigest()
```

A semantic hash operates on an approved canonical representation:

```python
import json

canonical = json.dumps(
    record,
    sort_keys=True,
    separators=(",", ":"),
    ensure_ascii=False,
    allow_nan=False
)

semantic_hash = hashlib.sha256(
    canonical.encode("utf-8")
).hexdigest()
```

The two hashes serve different purposes.

| Hash            | Purpose                               |
| --------------- | ------------------------------------- |
| Raw file hash   | Verify original source file integrity |
| Raw record hash | Identify exact source payload         |
| Semantic hash   | Compare approved canonical content    |
| Partition hash  | Distribute data among workers         |

A semantic hash must never replace the original file-integrity hash.

## **4.4 Collision probability**

For an ideal uniformly distributed \\(b\\)-bit hash and \\(n\\) distinct inputs, the approximate birthday collision probability is:

\\[ P\approx\frac{n(n-1)}{2^{b+1}} \\]

For one billion distinct records:

| Hash size | Approximate collision probability |
| --------- | --------------------------------- |
| 64 bits   | 2.67%                             |
| 128 bits  | \\(1.47\times10^{-21}\\)          |
| 256 bits  | \\(4.32\times10^{-60}\\)          |

The 64-bit value uses the more accurate birthday approximation \\(1-e^{-n(n-1)/2^{65}}\\).

A 64-bit hash is useful for partitioning and preliminary comparison, but should not be treated as an infallible financial identity.

Also, hashing is not encryption. Hashing low-entropy personal information does not necessarily make it anonymous.

# **5. Numeric functions, decimal arithmetic and financial precision**

## **5.1 Core numeric functions**

| Spark SQL       | PySpark           | Meaning                        |
| --------------- | ----------------- | ------------------------------ |
| `ABS(x)`        | `F.abs(x)`        | Absolute value                 |
| `SIGN(x)`       | `F.sign(x)`       | Sign of a number               |
| `ROUND(x,d)`    | `F.round(x,d)`    | HALF_UP rounding               |
| `BROUND(x,d)`   | `F.bround(x,d)`   | HALF_EVEN rounding             |
| `FLOOR(x)`      | `F.floor(x)`      | Round toward negative infinity |
| `CEIL(x)`       | `F.ceil(x)`       | Round toward positive infinity |
| `GREATEST(...)` | `F.greatest(...)` | Largest non-null value         |
| `LEAST(...)`    | `F.least(...)`    | Smallest non-null value        |
| `SQRT(x)`       | `F.sqrt(x)`       | Square root                    |
| `POWER(x,y)`    | `F.pow(x,y)`      | Exponentiation                 |

Examples:

| Input | ABS | SIGN | FLOOR | CEIL |
| ----- | --- | ---- | ----- | ---- |
| 2.7   | 2.7 | 1    | 2     | 3    |
| -2.7  | 2.7 | -1   | -3    | -2   |
| 0     | 0   | 0    | 0     | 0    |

Floor and truncation are different for negative values.

\\[ Floor(-2.7)=-3 \\]

\\[ Truncate(-2.7)=-2 \\]

## **5.2 Decimal representation**

A fixed-precision decimal can be represented mathematically as:

\\[ x=U\times10^{-s} \\]

Where \\(U\\) is the unscaled integer and \\(s\\) is the scale.

For example:

\\[ 125.4567=1254567\times10^{-4} \\]

For `DECIMAL(p,s)`:

- \\(p\\) is the total precision.
- \\(s\\) is the fractional scale.
- \\(p-s\\) is the maximum number of integer digits.

Maximum positive value:

\\[ Max(p,s)=10^{p-s}-10^{-s} \\]

For our original banking amount type:

```sql
DECIMAL(20,4)
```

The maximum positive value is:

```plaintext
9999999999999999.9999
```

## **5.3 Decimal versus floating-point representation**

Binary floating-point cannot represent many decimal fractions exactly.

For example:

```python
0.1 + 0.2
# 0.30000000000000004
```

Exact decimal arithmetic:

```python
from decimal import Decimal

Decimal("0.1") + Decimal("0.2")
# Decimal('0.3')
```

Avoid constructing financial decimals directly from binary floating-point values.

```python
Decimal(0.1)
```

This captures the binary floating-point approximation rather than the intended decimal literal.

## **5.4 Spark decimal internal architecture**

Spark supports decimal precision up to 38 digits.

Decimal values with precision up to 18 digits are eligible for compact long-based representations. Larger decimals can require additional arithmetic and storage overhead.

The exact physical representation depends on the execution path, including JVM execution, columnar storage and Photon.

## **5.5 Decimal precision and scale propagation**

Let:

\\[ A=DECIMAL(p_1,s_1) \\]

\\[ B=DECIMAL(p_2,s_2) \\]

The conventional Spark decimal result-type derivations, before maximum-precision adjustment, are:

| Operation      | Result precision                            | Result scale                |
| -------------- | ------------------------------------------- | --------------------------- |
| Addition       | \\(\max(p_1-s_1,p_2-s_2)+\max(s_1,s_2)+1\\) | \\(\max(s_1,s_2)\\)         |
| Subtraction    | Same as addition                            | Same as addition            |
| Multiplication | \\(p_1+p_2+1\\)                             | \\(s_1+s_2\\)               |
| Division       | \\(p_1-s_1+s_2+s_r\\)                       | \\(s_r=\max(6,s_1+p_2+1)\\) |
| Remainder      | \\(\min(p_1-s_1,p_2-s_2)+\max(s_1,s_2)\\)   | \\(\max(s_1,s_2)\\)         |

The derived type is subsequently adjusted to respect Spark's maximum precision of 38. Runtime settings and operation-specific rules affect that adjustment.

### **Worked example — addition**

\\[ DECIMAL(20,4)+DECIMAL(18,2) \\]

Integer digits:

\\[ \max(16,16)=16 \\]

Scale:

\\[ \max(4,2)=4 \\]

Result:

\\[ DECIMAL(21,4) \\]

### **Worked example — foreign-exchange multiplication**

Our original M01 contracts use:

```plaintext
Transaction amount: DECIMAL(20,4)
Exchange rate:      DECIMAL(20,8)
```

Unadjusted result:

\\[ p=20+20+1=41 \\]

\\[ s=4+8=12 \\]

\\[ DECIMAL(41,12) \\]

This exceeds Spark's maximum precision.

With the conventional precision-loss adjustment enabled, this multiplication can resolve to `DECIMAL(38,9)`, reducing fractional precision before any explicit business rounding.

This is a subtle but important financial risk.

If the approved rate domain actually fits `DECIMAL(17,8)`, then:

\\[ DECIMAL(20,4)\times DECIMAL(17,8) =DECIMAL(38,12) \\]

The complete twelve-digit fractional scale can be retained.

However, narrowing the rate type is valid only after proving that every permitted rate fits the narrower contract. It is not an arbitrary performance optimization.

## **5.6 Interactive decimal multiplication calculator**

### **Decimal multiplication type derivation**

Operand A

Precision: 20

Scale: 4

Operand B

Precision: 20

Scale: 8

Unadjusted multiplication result

# **DECIMAL(41,12)**

Integer capacity: 29 digitsFractional scale: 12 digits

Exceeds Spark's 38-digit precision limit by 3 digits.

Runtime precision adjustment is required. Inspect the analyzed result type before using it for financial calculations.

## **5.7 Rounding modes**

Spark provides two particularly important rounding functions.

```python
F.round("amount", 2)
```

Uses HALF_UP rounding.

```python
F.bround("amount", 2)
```

Uses HALF_EVEN rounding, commonly called banker's rounding.

Actual decimal examples:

| Input  | HALF_UP | HALF_EVEN |
| ------ | ------- | --------- |
| 2.345  | 2.35    | 2.34      |
| 2.355  | 2.36    | 2.36      |
| -2.345 | -2.35   | -2.34     |
| -2.355 | -2.36   | -2.36     |

These results assume exact decimal inputs rather than binary floating-point approximations.

## **5.8 Why HALF_EVEN reduces systematic tie bias**

Consider four exact values:

```plaintext
2.345
2.355
2.365
2.375
```

**HALF_UP**

2.35 + 2.36 + 2.37 + 2.38

# **9.46**

Error: +0.02

**HALF_EVEN**

2.34 + 2.36 + 2.36 + 2.38

# **9.44**

Error: 0.00

Exact sum:

\\[ 2.345+2.355+2.365+2.375=9.44 \\]

HALF_EVEN reduces systematic bias for suitable distributions of ties. It does not guarantee zero aggregate error for every dataset.

The required rounding mode must come from the applicable accounting, product or settlement contract.

## **5.9 Rounding before versus after aggregation**

In general:

\\[ \sum\_{i=1}^{n}Round(x_i,s) \ne Round\left(\sum\_{i=1}^{n}x_i,s\right) \\]

Consider three converted transactions:

| Transaction | Exact amount | Rounded to 2 decimals |
| ----------- | ------------ | --------------------- |
| T001        | 1.005        | 1.01                  |
| T002        | 1.005        | 1.01                  |
| T003        | 1.005        | 1.01                  |

Row-level rounding:

\\[ 1.01+1.01+1.01=3.03 \\]

Aggregate-level rounding:

\\[ Round(3.015,2)=3.02 \\]

Difference:

\\[ 0.01 \\]

This difference is not necessarily a computational error. It is a difference in valuation policy.

In our actual 20,000-row banking experiment, which we will examine in Section 10, these two policies produced different results in 52 of the 75 reconciliation groups.

## **5.10 Overflow and ANSI semantics**

With ANSI mode enabled, invalid casts and arithmetic overflow generally produce errors instead of silently returning null or wrapping numeric values.

```python
spark.conf.set(
    "spark.sql.ansi.enabled",
    "true"
)
```

Tolerant conversion:

```sql
SELECT TRY_CAST(
    '10000000000000000.0000'
    AS DECIMAL(20,4)
);
```

Expected result:

```plaintext
NULL
```

The result must subsequently be classified as invalid.

Other tolerant functions available in supported Spark versions include:

```sql
TRY_ADD(a,b)
TRY_MULTIPLY(a,b)
TRY_DIVIDE(a,b)
TRY_SUM(a)
```

Tolerant arithmetic is not permission to silently discard failed financial calculations.

# **6. Foreign-exchange conversion and exact financial calculations**

## **6.1 FX conversion model**

For a transaction denominated in currency \\(C\\), converted into SGD:

\\[ Amount\_{SGD} = Amount_C\times Rate\_{C\rightarrow SGD} \\]

For example:

```plaintext
Original amount: USD 125.4567
Exchange rate:   1.35000000 SGD/USD
```

Exact result:

\\[ 125.4567\times1.35000000 =169.366545000000 \\]

Rounded to four decimal places using HALF_UP:

\\[ 169.3665\ SGD \\]

## **6.2 Scaled-integer FX arithmetic**

Our actual standalone laboratory uses integer arithmetic as an independent method of calculating exact conversion.

Let:

\\[ A=Amount\times10^4 \\]

\\[ R=Rate\times10^8 \\]

Then:

\\[ P=A\times R \\]

The product has scale 12:

\\[ Amount\_{SGD}=P\times10^{-12} \\]

To obtain a four-decimal result:

\\[ U\_{SGD}=Round\left(\frac{P}{10^8}\right) \\]

For HALF_UP rounding, using absolute values:

\\[ q=\left\lfloor\frac{|P|}{10^8}\right\rfloor \\]

\\[ r=|P|\bmod10^8 \\]

\\[ U\_{SGD} = Sign(P)\left(q+\mathbf{1}\_{2r\ge10^8}\right) \\]

This avoids floating-point conversion entirely.

## **6.3 Actual standalone Python rounding implementation**

```python
def round_units(product):

    divisor = 10**8

    quotient, remainder = divmod(
        abs(product),
        divisor
    )

    rounded = quotient + (
        2 * remainder >= divisor
    )

    return (
        -rounded
        if product < 0
        else rounded
    )
```

This implementation is included in the actual Lesson 21 laboratory.

It supports both positive credits and negative debits.

## **6.4 FX reference integrity**

A conversion must identify exactly one applicable rate.

Our original fixture contract uses:

```plaintext
rate_date
from_currency
to_currency
```

Additional production attributes could include:

| Attribute             | Purpose                                 |
| --------------------- | --------------------------------------- |
| Rate type             | Spot, settlement, accounting or closing |
| Effective timestamp   | Intraday validity                       |
| Rate source           | Authoritative provider                  |
| Rate version          | Historical corrections                  |
| Bid/ask indicator     | Conversion direction                    |
| Approval status       | Authorized valuation                    |
| Reference snapshot ID | Deterministic replay                    |

A production FX key may therefore be more complex than a simple currency pair.

## **6.5 FX conversion architecture**

Validated transactionDerive business dateMatch approved FX referenceExactly one valid rate?QuarantineExact decimal multiplicationApproved rounding policySGD valuationFinancial reconciliationNoYes

Original-currency amounts must remain available after conversion.

A useful Silver-layer schema includes:

| Field                  | Type                  |
| ---------------------- | --------------------- |
| `original_currency`    | STRING                |
| `original_amount`      | DECIMAL(20,4)         |
| `signed_amount`        | DECIMAL(20,4)         |
| `fx_rate`              | Approved DECIMAL type |
| `fx_rate_date`         | DATE                  |
| `fx_source_version`    | BIGINT                |
| `converted_amount_sgd` | Approved DECIMAL type |
| `rounding_policy`      | STRING                |

## **6.6 Avoid premature rounding**

Incorrect:

```python
converted = (
    F.round("amount", 2)
    * F.round("fx_rate", 2)
)
```

This can introduce error at two independent stages.

Preferred conceptual sequence:

```python
exact_product = (
    F.col("signed_amount")
    * F.col("fx_rate")
)

converted = F.round(
    exact_product,
    4
)
```

The multiplication's analyzed decimal type must first be verified to ensure that Spark has not already reduced precision.

# **7. Date and timestamp architecture**

## **7.1 Spark temporal data types**

| Data type          | Semantic meaning                     | Typical internal representation                 |
| ------------------ | ------------------------------------ | ----------------------------------------------- |
| `DateType`         | Calendar date without time           | Days since Unix epoch                           |
| `TimestampType`    | Instant on the timeline              | Microseconds since Unix epoch                   |
| `TimestampNTZType` | Local date and time without timezone | Microsecond-based local timeline representation |

`TimestampType` is commonly associated with SQL `TIMESTAMP_LTZ` semantics.

An important distinction is that Spark's timestamp-with-local-timezone semantics do not mean that every stored value retains its original timezone identifier.

The instant is preserved; the session timezone affects parsing, display and calendar extraction.

## **7.2 Unix epoch representation**

The Unix epoch is:

```plaintext
1970-01-01T00:00:00Z
```

For an instant \\(t\\):

\\[ EpochMicros(t) = EpochSeconds(t)\times10^6 + MicrosecondFraction \\]

One day contains:

\\[ 86400\times10^6 = 86,400,000,000 \\]

microseconds.

Spark's standard timestamp precision is microseconds. Parsing input with more fractional digits may truncate the excess precision.

## **7.3 Timestamp instant versus local wall-clock time**

Consider the instant:

```plaintext
2026-12-25T16:00:00Z
```

Its Singapore representation is:

```plaintext
2026-12-26T00:00:00+08:00
```

These are two representations of the same instant.

They belong to different calendar dates.

## **7.4 TimestampNTZ semantics**

Consider:

```plaintext
2026-12-25 09:00:00
```

Without a timezone, this does not uniquely identify a global instant.

It might mean 9 AM in Singapore, London or New York.

`TimestampNTZType` is useful for:

- Local branch opening hours.
- Appointment wall-clock times.
- Local contractual deadlines.
- Calendar schedules before timezone assignment.

For payment posting and distributed event ordering, a globally identifiable instant is usually required.

## **7.5 Timestamp parsing**

```python
spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

spark.conf.set(
    "spark.sql.timestampType",
    "TIMESTAMP_LTZ"
)
```

Parse a timestamp:

```python
df.withColumn(
    "posted_timestamp",
    F.to_timestamp("posted_at")
)
```

With an explicit format:

```python
F.to_timestamp(
    "posted_at",
    "yyyy-MM-dd'T'HH:mm:ssXXX"
)
```

For optional fractional seconds:

```plaintext
yyyy-MM-dd'T'HH:mm:ss[.SSSSSS]XXX
```

A tolerant parser in a supported Spark release:

```python
F.try_to_timestamp(
    "posted_at",
    F.lit(
        "yyyy-MM-dd'T'HH:mm:ss[.SSSSSS]XXX"
    )
)
```

Invalid values should become classified exceptions rather than disappear from the accepted dataset.

## **7.6 Date and timestamp formatting patterns**

| Pattern  | Meaning                    |
| -------- | -------------------------- |
| `yyyy`   | Year                       |
| `MM`     | Month                      |
| `dd`     | Day of month               |
| `HH`     | Hour, 24-hour clock        |
| `hh`     | Hour, 12-hour clock        |
| `mm`     | Minute                     |
| `ss`     | Second                     |
| `SSSSSS` | Fractional seconds         |
| `XXX`    | Offset such as `+08:00`    |
| `VV`     | Timezone region identifier |

A common error is confusing `MM` with `mm`.

```plaintext
yyyy-MM-dd HH:mm:ss
```

Month and minute are separate fields.

## **7.7 Formatting is not temporal conversion**

```python
F.date_format(
    "posted_timestamp",
    "yyyy-MM-dd"
)
```

Returns a string representation.

```python
F.to_date("posted_timestamp")
```

Returns a typed date.

Prefer typed dates for grouping, partitioning, comparisons and calendar arithmetic.

Formatting should generally be performed at the presentation or export boundary.

## **7.8 Unix timestamp functions**

| Function              | Purpose                               |
| --------------------- | ------------------------------------- |
| `unix_timestamp()`    | Convert to epoch seconds              |
| `unix_seconds()`      | Extract epoch seconds                 |
| `unix_millis()`       | Extract epoch milliseconds            |
| `unix_micros()`       | Extract epoch microseconds            |
| `timestamp_seconds()` | Construct timestamp from seconds      |
| `timestamp_millis()`  | Construct timestamp from milliseconds |
| `timestamp_micros()`  | Construct timestamp from microseconds |

Using seconds for a microsecond-precision event loses information.

For example:

```plaintext
Event A: 12:00:00.000001
Event B: 12:00:00.999999
```

Both events map to the same epoch second.

Therefore, epoch-second values alone cannot preserve their ordering.

# **8. Timezone conversion, daylight saving and calendar arithmetic**

## **8.1 Timezone conversion**

Spark provides several timezone-related functions.

| Function               | Purpose                                                       |
| ---------------------- | ------------------------------------------------------------- |
| `from_utc_timestamp()` | Shift UTC-based timestamp to target local representation      |
| `to_utc_timestamp()`   | Interpret local representation in a timezone and shift to UTC |
| `convert_timezone()`   | Convert local timestamp representations between zones         |
| `current_timezone()`   | Return the session timezone                                   |
| `current_timestamp()`  | Return the current query timestamp                            |
| `current_date()`       | Return the current query date                                 |

A critical subtlety is that `from_utc_timestamp()` shifts the timestamp value. It does not attach a persistent timezone label to the original instant.

For our banking business-date derivation, we use a UTC session:

```python
spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

df = df.withColumn(
    "business_date",
    F.to_date(
        F.from_utc_timestamp(
            "posted_timestamp",
            "Asia/Singapore"
        )
    )
)
```

Keep the original `posted_timestamp` unchanged for instant-based ordering.

## **8.2 Singapore business-date calculation**

For contemporary Singapore timestamps:

\\[ LocalTime=UTC+8\ hours \\]

Therefore, the local midnight boundary corresponds to 16:00 UTC on the preceding calendar date.

### **UTC to Singapore business-date calculator**

UTC hour: 16UTC minute: 0

UTC · December 25, 2026

# **16:00**

Singapore · December 26, 2026

# **00:00**

**Derived business date: 2026-12-26**

Assumes the Singapore timezone and a midnight business-date boundary.

## **8.3 Actual microsecond-boundary results**

The standalone Python laboratory tested both sides of the Singapore midnight boundary.

| UTC instant            | Singapore local timestamp | Business date |
| ---------------------- | ------------------------- | ------------- |
| Dec 25 15:59:59.999999 | Dec 25 23:59:59.999999    | Dec 25        |
| Dec 25 16:00:00.000000 | Dec 26 00:00:00.000000    | Dec 26        |

A difference of one microsecond changes the reporting date.

This can affect daily settlement, financial reconciliation, exchange-rate selection and regulatory reporting.

## **8.4 Daylight-saving transitions**

Singapore does not currently observe daylight saving. International banking systems must nevertheless support regions that do.

Consider `America/New_York`.

During a spring-forward transition, some local times do not exist.

During a fall-back transition, some local times occur twice.

**Spring forward — nonexistent local time**

**Fall back — ambiguous local time**

Actual timezone experiment results:

| New York local time | Number of valid instants | UTC interpretation |
| ------------------- | ------------------------ | ------------------ |
| Mar 8, 2026 02:30   | 0                        | Nonexistent        |
| Nov 1, 2026 01:30   | 2                        | 05:30Z or 06:30Z   |
| Nov 1, 2026 03:30   | 1                        | 08:30Z             |

## **8.5 Actual Python ambiguity detection**

Simply assigning a `ZoneInfo` timezone does not necessarily reject nonexistent local times.

Our implemented function uses round-trip validation.

```python
from datetime import datetime, timezone
from zoneinfo import ZoneInfo


def local_candidates(value, zone):

    naive = datetime.fromisoformat(value)
    tz = ZoneInfo(zone)

    candidates = set()

    for fold in (0, 1):

        instant = (
            naive
            .replace(tzinfo=tz, fold=fold)
            .astimezone(timezone.utc)
        )

        round_trip = (
            instant
            .astimezone(tz)
            .replace(tzinfo=None)
        )

        if round_trip == naive:
            candidates.add(
                instant.isoformat()
            )

    return sorted(candidates)
```

Interpretation:

```plaintext
0 candidates → Nonexistent local time
1 candidate  → Unambiguous local time
2 candidates → Ambiguous local time
```

A financial ingestion system can reject ambiguous wall-clock timestamps unless an authoritative offset or disambiguation policy is supplied.

## **8.6 Calendar arithmetic functions**

| Spark SQL function      | Purpose                               |
| ----------------------- | ------------------------------------- |
| `DATE_ADD(d,n)`         | Add calendar days                     |
| `DATE_SUB(d,n)`         | Subtract calendar days                |
| `DATEDIFF(end,start)`   | Difference in calendar days           |
| `ADD_MONTHS(d,n)`       | Add calendar months                   |
| `MONTHS_BETWEEN(a,b)`   | Calculate month difference            |
| `LAST_DAY(d)`           | Last day of month                     |
| `NEXT_DAY(d,name)`      | Next specified weekday                |
| `DATE_TRUNC(unit,t)`    | Truncate timestamp to period boundary |
| `TRUNC(d,unit)`         | Truncate date                         |
| `EXTRACT(field FROM t)` | Extract temporal component            |
| `YEAR(d)`               | Extract year                          |
| `MONTH(d)`              | Extract month                         |
| `DAY(d)`                | Extract day of month                  |
| `DAYOFWEEK(d)`          | Day of week, Sunday = 1               |
| `WEEKOFYEAR(d)`         | ISO-style week number                 |

## **8.7 Month-end arithmetic**

Calendar months have variable lengths.

```sql
SELECT
    ADD_MONTHS(DATE '2026-01-31', 1),
    ADD_MONTHS(DATE '2028-01-31', 1),
    ADD_MONTHS(DATE '2026-03-31', -1);
```

Expected results:

| Operation              | Result       |
| ---------------------- | ------------ |
| Jan 31, 2026 + 1 month | Feb 28, 2026 |
| Jan 31, 2028 + 1 month | Feb 29, 2028 |
| Mar 31, 2026 − 1 month | Feb 28, 2026 |

A month is not equivalent to 30 days.

Also, month addition is not generally invertible:

\\[ AddMonths(AddMonths(d,1),-1)\ne d \\]

For January 31, 2026:

```plaintext
January 31
    + 1 month
February 28
    - 1 month
January 28
```

This matters when implementing recurring loan repayment schedules. Calculate each installment from the original schedule anchor and approved end-of-month policy, rather than repeatedly adding one month to the previous adjusted date.

## **8.8 MONTHS_BETWEEN semantics**

Spark's `months_between()` returns an integer-valued month difference when both dates share the same day of month or are both month-end dates.

Otherwise, it uses a 31-day-month convention for the fractional component.

This is not automatically equivalent to:

- Actual/365.
- Actual/360.
- 30/360.
- Actual/Actual.

These are separate financial day-count conventions.

Do not use `months_between()` as a substitute for a contractual interest-accrual formula.

## **8.9 Calendar days versus elapsed duration**

Across a daylight-saving transition, one local calendar day may contain 23 or 25 elapsed hours.

Therefore:

\\[ CalendarDays(t_1,t_2) \\]

and

\\[ \frac{ElapsedSeconds(t_1,t_2)}{86400} \\]

can produce different results.

Use calendar arithmetic for business dates and elapsed-duration arithmetic for latency, SLA measurements and instant-based event timing.

## **8.10 Business settlement dates**

A settlement date usually depends on more than a fixed number of calendar days.

For a T+2 settlement policy:

\\[ SettlementDate= BusinessCalendarAdvance(TradeDate,2) \\]

An illustrative calendar excluding weekends only:

Trade date: Thursday, December 24, 2026

Thu

## **24**

Trade

Fri

## **25**

T+1

Sat

## **26**

Skip

Sun

## **27**

Skip

Mon

## **28**

T+2

This example deliberately excludes holidays. It is not an actual Singapore market settlement calendar; December 25 is a public holiday and must be considered in a real calendar.

A production calendar dimension should include:

```plaintext
calendar_date
calendar_id
market
is_business_day
is_public_holiday
business_day_sequence
previous_business_date
next_business_date
calendar_version
```

Settlement dates can then be calculated using a calendar join and business-day sequence arithmetic.

This approach is more scalable and auditable than invoking a Python date loop for every Spark row.

# **9. Catalyst internals, performance engineering and SQL Server comparisons**

## **9.1 Scalar expression execution sequence**

Internal rowPhysical executionOptimizerCatalyst AnalyzerPySpark / SQLInternal rowPhysical executionOptimizerCatalyst AnalyzerPySpark / SQLFunction and Column expressionsResolve functions and operand typesAnalyzed expression treeFold constants and simplify expressionsOptimized physical planRead typed input valuesUTF-8 / decimal / timestamp valuesEvaluate native expressionsResult after action

## **9.2 Apache Spark source-code investigation**

The following source components are relevant to this lesson.

| Source component            | Investigation focus                              |
| --------------------------- | ------------------------------------------------ |
| `UTF8String.java`           | UTF-8 byte-oriented operations                   |
| `stringExpressions.scala`   | String transformations                           |
| `regexpExpressions.scala`   | Regex compilation and evaluation                 |
| `hash.scala`                | Hash expressions                                 |
| `Decimal.scala`             | Compact and large decimal arithmetic             |
| `DecimalPrecision.scala`    | Precision and scale coercion                     |
| `arithmetic.scala`          | Arithmetic expressions                           |
| `mathExpressions.scala`     | Numeric and rounding functions                   |
| `datetimeExpressions.scala` | Temporal expressions                             |
| `DateTimeUtils.scala`       | Date and timestamp conversion                    |
| `SparkDateTimeUtils.scala`  | Shared temporal utilities in applicable releases |
| `Optimizer.scala`           | Logical optimization batches                     |

For example, the conceptual path of a decimal rounding expression is:

```plaintext
PySpark F.round(amount, 4)
    ↓
Catalyst Round expression
    ↓
Resolve decimal operand type
    ↓
Derive result precision and scale
    ↓
Generate or evaluate decimal rounding
    ↓
Check representability of result
    ↓
Return typed decimal
```

The corresponding string path is:

```plaintext
F.upper(customer_name)
    ↓
Catalyst Upper expression
    ↓
Resolve StringType and applicable collation
    ↓
Read internal UTF8String
    ↓
Perform uppercase transformation
    ↓
Return internal string representation
```

Source navigation:

- [Catalyst expressions](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/expressions?utm_source=chatgpt.com)
- [Catalyst analysis](https://github.com/apache/spark/tree/master/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/analysis?utm_source=chatgpt.com)
- [Spark SQL API source](https://github.com/apache/spark/tree/master/sql/api/src/main/scala/org/apache/spark/sql?utm_source=chatgpt.com)
- [Spark repository](https://github.com/apache/spark?utm_source=chatgpt.com)

These are source-investigation entry points. A pinned upstream Spark release has not been fetched and inspected during this lesson, so the paths and call sequences are architectural guidance rather than a verified line-by-line source trace.

## **9.3 Constant folding**

Consider:

```python
df.select(
    F.upper(
        F.lit("sgd")
    ).alias("currency")
)
```

Catalyst can evaluate this deterministic constant expression during optimization.

Conceptually:

```plaintext
Before optimization:
    Upper(Literal("sgd"))

After optimization:
    Literal("SGD")
```

The constant does not need to be uppercased independently for every row.

## **9.4 Null propagation**

Many scalar functions are null-intolerant.

\\[ Upper(NULL)=NULL \\]

\\[ Abs(NULL)=NULL \\]

\\[ DateAdd(NULL,1)=NULL \\]

However, not all functions follow this behavior.

| Expression                     | Result |
| ------------------------------ | ------ |
| `COALESCE(NULL,5)`             | 5      |
| `GREATEST(NULL,5,3)`           | 5      |
| `LEAST(NULL,5,3)`              | 3      |
| `CONCAT('A',NULL)`             | NULL   |
| `CONCAT_WS('-', 'A',NULL,'B')` | A-B    |

Understanding these distinctions is essential when integrating scalar transformations with our Lesson 20 validation framework.

## **9.5 Predicate pushdown and transformed columns**

Consider:

```python
df.filter(
    F.year("business_date") == 2026
)
```

A more directly pushdown-friendly representation is:

```python
df.filter(
    (F.col("business_date") >=
        F.lit("2026-01-01").cast("date"))
    &
    (F.col("business_date") <
        F.lit("2027-01-01").cast("date"))
)
```

The second expression directly exposes a date range.

**Illustrative date-partition pruning**

Query requires records from 2026 only.

2023

2024

2025

2026

2027

Direct range predicates can enable eligible partitions and file statistics to exclude irrelevant data.

Catalyst and the storage engine may already rewrite or optimize certain transformed predicates. Always inspect the actual physical plan rather than assuming that a rewrite improves performance.

## **9.6 Built-in functions versus Python UDFs**

| Property               | Native Spark expression | Python UDF                  |
| ---------------------- | ----------------------- | --------------------------- |
| Catalyst visibility    | High                    | Limited                     |
| Type resolution        | Native                  | Declared return type        |
| Constant folding       | Eligible                | Generally limited           |
| JVM/Python transfer    | Usually unnecessary     | Often required              |
| Code generation        | Eligible                | Separate execution boundary |
| Photon support         | Depends on expression   | Generally more restricted   |
| Arbitrary Python logic | Limited                 | Supported                   |

For Unicode NFC normalization, a Python UDF may be necessary if the runtime does not provide an appropriate native function.

Even then, consider whether normalization can be performed once during ingestion rather than repeatedly during analytical queries.

## **9.7 String and regex cost model**

Let:

- \\(N\\): number of records.
- \\(L\\): average encoded string length.
- \\(k\\): number of string transformations.

For simple linear string operations:

\\[ W\approx O(kNL) \\]

For 20,000 records, 100 bytes per string and five full-string passes:

\\[ W\approx5\times20000\times100 \\]

\\[ W\approx10,000,000 \\]

byte visits.

This is a simplified work model. It does not include allocation, encoding conversion, regex backtracking or execution-engine optimizations.

## **9.8 SQL Server comparison**

| Capability                | SQL Server                                         | Spark SQL                                  |
| ------------------------- | -------------------------------------------------- | ------------------------------------------ |
| Unicode strings           | NVARCHAR, UTF-8 VARCHAR under supported collations | StringType / UTF-8 internal representation |
| Character length          | LEN, excludes trailing spaces                      | LENGTH                                     |
| Byte length               | DATALENGTH                                         | OCTET_LENGTH                               |
| Substring                 | SUBSTRING                                          | SUBSTRING                                  |
| Concatenation             | CONCAT treats null as empty                        | CONCAT can propagate null                  |
| Collation                 | Extensive collation system                         | Version-dependent collation support        |
| HALF_UP-style rounding    | ROUND, ties away from zero                         | ROUND                                      |
| HALF_EVEN rounding        | Requires explicit implementation                   | BROUND                                     |
| Maximum decimal precision | 38                                                 | 38                                         |
| Calendar-day difference   | DATEDIFF counts specified boundaries               | DATEDIFF returns date difference           |
| Month arithmetic          | DATEADD(month,...)                                 | ADD_MONTHS                                 |
| Timestamp without offset  | DATETIME2                                          | TIMESTAMP_NTZ                              |
| Timestamp with offset     | DATETIMEOFFSET                                     | TIMESTAMP_LTZ has different semantics      |
| Timezone conversion       | AT TIME ZONE                                       | Timezone conversion functions              |
| SHA-256                   | HASHBYTES('SHA2_256',...)                          | SHA2(...,256)                              |

## **9.9 Cross-engine hashing differences**

SQL Server `NVARCHAR` values generally use UTF-16-based encoding. Spark commonly hashes UTF-8 string bytes.

The same visible text can therefore produce different hashes.

A cross-engine integrity contract must define the exact encoding before hashing.

Similarly, SQL Server `DATETIMEOFFSET` retains an offset, whereas Spark `TimestampType` preserves an instant without necessarily retaining the original offset representation.

A migration should preserve the source offset separately when it has business significance.

# **10. Actual implementation, experiments and practical laboratories**

## **10.1 Lesson 21 implementation package**

The new laboratory was implemented and executed using the actual original banking fixtures and the existing Lesson 20 validation framework.

**Lesson 21 — Banking Scalar Functions Laboratory**

Python source code, FX reconciliation, Unicode experiments, timezone tests and regression evidence · 7.3 KB

Download lesson21-scalars.zip

The package extends our existing engineering implementation without regenerating the original source datasets.

## **10.2 Implementation structure**

```plaintext
banking-engineering/
├── m02/
│   ├── banking-m01/
│   │   ├── fixtures/
│   │   ├── pipeline.py
│   │   └── test_pipeline.py
│   ├── lesson09/
│   └── integrate.py
├── lesson13/
├── lesson14/
├── lesson15/
├── lesson16/
├── lesson17/
├── lesson18/
├── lesson19/
├── lesson20/
└── lesson21/
    ├── scalars.py
    ├── test_scalars.py
    ├── results.json
    ├── tests.txt
    ├── lesson20-regression.txt
    └── README.md
```

The previous engineering implementations remain dependencies rather than being duplicated inside the new ZIP archive.

## **10.3 Actual source integrity verification**

Original files verified

# **11 / 11**

Original FX reference records

# **1,825**

Original snapshot transactions

# **20,100**

Original CDC deliveries replayed

# **114**

All original manifest-covered files passed integrity verification.

The exchange-rate reference records were checked for unique keys, positive finite rates and permitted fractional scale.

The new laboratory directly reused:

| Component | Actual reuse                                          |
| --------- | ----------------------------------------------------- |
| M01       | Source fixtures, FX references and CDC engine         |
| Lesson 09 | Recovered parameterized reconciliation implementation |
| M02       | Manifest verification                                 |
| M03       | Previous execution-analysis implementation            |
| Lesson 19 | Typed snapshot normalization and aggregation          |
| Lesson 20 | Snapshot validation and reference validation          |
| Lesson 21 | New FX, Unicode and temporal experiments              |

The earlier Lessons 13–18 implementations were preserved but their complete performance experiments were not rerun.

## **10.4 Actual Unicode experiments**

The Python laboratory executed Unicode encoding, normalization and SHA-256 hashing over six representative strings.

| Input  | Code points | UTF-8 bytes | Hexadecimal encoding     |
| ------ | ----------- | ----------- | ------------------------ |
| `é`    | 1           | 2           | C3A9                     |
| `é`   | 2           | 3           | 65CC81                   |
| `银行`   | 2           | 6           | E993B6E8A18C             |
| `😀`   | 1           | 4           | F09F9880                 |
| `🇸🇬` | 2           | 8           | F09F87B8F09F87AC         |
| `Ａ００１` | 4           | 12          | EFBCA1EFBC90EFBC90EFBC91 |

Unicode code points

UTF-8 bytes

0481216é (NFC)é (NFD)银行😀🇸🇬Ａ００１

Actual validation established that:

- The two representations of `é` have different raw SHA-256 digests.
- NFC normalization makes their canonical representations equal.
- NFKC converts the full-width identifier `Ａ００１` into `A001`.

The complete hashes and normalized values are stored in `results.json`.

## **10.5 Actual foreign-exchange implementation**

The new FX engine uses both scaled-integer arithmetic and Python Decimal arithmetic.

The two methods calculate results from the same validated source records and exchange-rate references.

```python
from collections import defaultdict, Counter
from decimal import (
    Decimal,
    localcontext,
    ROUND_HALF_UP
)


def fx(rows, rates):

    exact = defaultdict(int)
    rounded = defaultdict(int)
    counts = Counter()
    oracle = defaultdict(int)

    with localcontext() as ctx:

        ctx.prec = 60

        for _, day, cur, units in rows:

            rate = rates[
                day, cur, "SGD"
            ]

            key = day + "|" + cur

            product = units * rate

            exact[key] += product

            rounded[key] += round_units(
                product
            )

            counts[key] += 1

            value = (
                Decimal(units).scaleb(-4)
                * Decimal(rate).scaleb(-8)
            )

            oracle[key] += int(
                value.quantize(
                    Decimal(".0001"),
                    rounding=ROUND_HALF_UP
                ) * 10000
            )

    assert dict(rounded) == dict(oracle)

    return {
        key: {
            "count": counts[key],

            "exact_scale12":
                exact[key],

            "row_rounded_scale4":
                rounded[key],

            "group_rounded_scale4":
                round_units(exact[key])
        }
        for key in sorted(counts)
    }
```

The implemented policy uses HALF_UP rounding at four decimal places.

This is an explicit laboratory valuation policy, not an assertion that all banking products or currencies require four-decimal HALF_UP settlement.

## **10.6 Actual golden baseline FX reconciliation**

The original 100-row golden baseline was validated using the Lesson 20 implementation before conversion.

The original manifest reconciliation passed exactly.

| Business date | Currency | Count | Original net | FX rate    | SGD valuation |
| ------------- | -------- | ----- | ------------ | ---------- | ------------- |
| Dec 25        | SGD      | 25    | 115.0000     | 1.00000000 | 115.0000      |
| Dec 25        | USD      | 25    | -140.0000    | 1.35000000 | -189.0000     |
| Dec 26        | SGD      | 25    | 365.0000     | 1.00000000 | 365.0000      |
| Dec 26        | USD      | 25    | -390.0000    | 1.35000000 | -526.5000     |

Daily consolidated SGD valuation:

\\[ Dec25=115-189=-74 \\]

\\[ Dec26=365-526.5=-161.5 \\]

Golden baseline — total SGD-equivalent net

# **−235.5000 SGD**

SGD transactions

USD converted to SGD

Consolidated net

-600 SGD-300 SGD0 SGD300 SGD600 SGDDec 25Dec 26

All displayed amounts are expressed in SGD after applying the original fixture exchange rates.

For this golden baseline, row-level and group-level rounding produced identical results.

## **10.7 Actual 20,000-row workload FX reconciliation**

The original normal workload contains 75 business-date/currency groups.

| Validation                                   | Actual result  |
| -------------------------------------------- | -------------- |
| Input transactions                           | 20,000         |
| Accepted transactions                        | 20,000         |
| Rejected transactions                        | 0              |
| Original manifest groups matched             | 75/75          |
| Scaled-integer versus Decimal groups matched | 75/75          |
| Reverse-order FX calculation                 | Exact equality |

### **Rounding-policy comparison**

Round each transaction

# **−55,436.8113**

SGD

Round each group total

# **−55,436.8068**

SGD

The absolute difference is:

\\[ |-55436.8113-(-55436.8068)| =0.0045 \\]

## **Groups affected by rounding policy**

Different results

**52 groups (69.33%)**

Identical results

**23 groups (30.67%)**

This is an important actual engineering observation.

Although the overall net difference is small, the two policies differ in most reconciliation groups.

A small consolidated discrepancy can conceal larger offsetting discrepancies across dates or currencies.

Therefore, financial reconciliation must operate at the approved business grain rather than checking only a grand total.

The new FX totals are derived laboratory controls. They are not pre-existing FX control totals supplied by the original M01 manifest.

## **10.8 Actual CDC replay and FX valuation**

The original four CDC batches were replayed using the existing M01 SQLite engine.

| Metric            | Actual result |
| ----------------- | ------------- |
| Source deliveries | 114           |
| Applied           | 105           |
| Duplicate         | 2             |
| Stale             | 1             |
| Quarantined       | 6             |
| Live transactions | 101           |
| Tombstones        | 1             |
| Checkpoint        | 4             |

All original final-state reconciliation controls passed.

The new laboratory then converted the 101 live transactions into SGD using the original exchange-rate references.

| Business date | Currency | Original net | SGD valuation |
| ------------- | -------- | ------------ | ------------- |
| Dec 25        | SGD      | 139.3456     | 139.3456      |
| Dec 25        | USD      | -140.0000    | -189.0000     |
| Dec 26        | SGD      | 385.0000     | 385.0000      |
| Dec 26        | USD      | -390.0000    | -526.5000     |
| Dec 27        | USD      | -5.0000      | -6.7500       |

Consolidated valuation:

\\[ 139.3456-189+385-526.5-6.75 \\]

\\[ =-197.9044\ SGD \\]

Golden baseline

CDC final state

-180 SGD-135 SGD-90 SGD-45 SGD0 SGDDec 25Dec 26Dec 27

All four committed batches were replayed again. Each returned `REPLAY`, and the final state report remained unchanged.

The publication gate remains **BLOCKED** because the six original critical exceptions are unresolved.

## **10.9 Actual FX lookup execution-work experiment**

The original exchange-rate reference contains 1,825 records.

The laboratory executed a linear search for each transaction's applicable rate and counted the actual key comparisons.

It compared this work against the number of indexed lookup requests required by the dictionary-based FX engine.

| Metric                     | Golden baseline | Normal workload |
| -------------------------- | --------------- | --------------- |
| Transactions               | 100             | 20,000          |
| Reference records          | 1,825           | 1,825           |
| Linear key comparisons     | 179,400         | 34,129,331      |
| Indexed lookup requests    | 100             | 20,000          |
| Average linear comparisons | 1,794.00        | 1,706.47        |

### **Normal workload — FX reference lookup work**

Linear key comparisons

**34,129,331**

Indexed lookup requests

**20,000**

Operation-count ratio

# **1,706.47×**

Count reduction

# **99.9414%**

Actual linear comparisons versus indexed lookup requests. This is not a measured runtime speedup.

The indexed approach requires an initial reference-index construction cost and additional memory.

In native Spark, a small reference dataset may instead be distributed through a broadcast hash join. The actual physical strategy and cost must be inspected.

## **10.10 Actual regression tests**

Tests executed during Lesson 21

# **9 / 9 passed**

**Lesson 21 scalar functions**

5/5 tests passed · 4.707 s

**Lesson 20 data-quality regression**

4/4 tests passed · 1.142 s

The new test suite covers:

| Test                                         | Result |
| -------------------------------------------- | ------ |
| Positive and negative HALF_UP boundaries     | Passed |
| Exact HALF_UP versus HALF_EVEN arithmetic    | Passed |
| Unicode normalization and hash differences   | Passed |
| DST ambiguity and nonexistent-time detection | Passed |
| Original fixture, FX and CDC integration     | Passed |

The full 46-test regression suite reported in Lesson 20 was not rerun. The four Lesson 20 tests and five new Lesson 21 tests were executed in this turn.

## **10.11 Reproduce the actual laboratory**

Extract the existing packages into a common directory.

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
```

Run the laboratory:

```bash
cd banking-engineering

python lesson21/scalars.py
```

Run the new tests:

```bash
cd lesson21

python -m unittest -v
```

The implementation requires Python 3.10 or newer and available IANA timezone data. It uses only standard-library Python components.

Do not disable assertions when running the validation laboratory.

## **10.12 Practical PySpark laboratory A — string semantics**

The following Spark laboratories are prepared for execution in PySpark or Databricks Free Edition. They were not executed against a live Spark runtime in this lesson.

```python
from pyspark.sql import functions as F

examples = spark.createDataFrame(
    [
        ("é",),
        ("e\u0301",),
        ("银行",),
        ("😀",),
        ("🇸🇬",),
        ("Ａ００１",),
        (" SGD ",),
        (None,)
    ],
    "value STRING"
)
```

Inspect representations:

```python
result = examples.select(
    "value",

    F.length("value")
        .alias("character_length"),

    F.octet_length("value")
        .alias("byte_length"),

    F.hex(
        F.encode("value", "UTF-8")
    ).alias("utf8_hex"),

    F.upper("value")
        .alias("uppercase"),

    F.trim("value")
        .alias("trimmed"),

    F.sha2("value", 256)
        .alias("sha256")
)

result.show(truncate=False)
```

Inspect the execution plan:

```python
result.explain("extended")
result.explain("codegen")
```

Compare the results against the actual Python Unicode experiments.

## **10.13 Practical laboratory B — regular expressions**

```python
references = spark.createDataFrame(
    [
        ("PAY-SGD-20261225-000123",),
        ("PAY-USD-20261226-000124",),
        ("PAY-USD-20260230-000125",),
        ("INVALID",),
        (None,)
    ],
    "reference STRING"
)
```

Extract and validate:

```python
pattern = (
    r"^PAY-([A-Z]{3})-"
    r"([0-9]{8})-([0-9]{6})$"
)

parsed = references.withColumns({
    "currency": F.regexp_extract(
        "reference", pattern, 1
    ),

    "date_fragment": F.regexp_extract(
        "reference", pattern, 2
    ),

    "sequence": F.regexp_extract(
        "reference", pattern, 3
    ),

    "format_valid": F.coalesce(
        F.col("reference").rlike(pattern),
        F.lit(False)
    )
})
```

Parse the date independently:

```python
parsed = parsed.withColumn(
    "parsed_date",

    F.to_date(
        F.try_to_timestamp(
            "date_fragment",
            F.lit("yyyyMMdd")
        )
    )
)
```

The invalid February 30 reference demonstrates the difference between syntactic validation and semantic validation.

## **10.14 Practical laboratory C — decimal type propagation**

```python
decimal_examples = spark.sql("""
    SELECT
        CAST(125.4567 AS DECIMAL(20,4))
            AS amount,

        CAST(1.35000000 AS DECIMAL(20,8))
            AS rate
""")
```

Inspect multiplication:

```python
products = decimal_examples.select(
    "amount",
    "rate",

    (
        F.col("amount")
        * F.col("rate")
    ).alias("product")
)

products.printSchema()
products.show(truncate=False)
```

Compare with a narrower rate type:

```python
narrow_products = decimal_examples.select(
    (
        F.col("amount")
        * F.col("rate").cast("decimal(17,8)")
    ).alias("product")
)

narrow_products.printSchema()
narrow_products.show(truncate=False)
```

The narrower type is for controlled investigation only. A production change requires approval of the rate-domain restriction.

Record the Spark version, ANSI configuration and decimal precision-loss setting before comparing results.

## **10.15 Practical laboratory D — rounding semantics**

```python
rounding = spark.createDataFrame(
    [
        ("2.345",),
        ("2.355",),
        ("-2.345",),
        ("-2.355",)
    ],
    "raw_value STRING"
).withColumn(
    "value",
    F.col("raw_value").cast("decimal(10,3)")
)
```

Compare:

```python
rounding.select(
    "value",

    F.round("value", 2)
        .alias("half_up"),

    F.bround("value", 2)
        .alias("half_even"),

    F.floor("value")
        .alias("floor"),

    F.ceil("value")
        .alias("ceil")
).show()
```

Expected results are the exact decimal rounding values established in the local implementation.

## **10.16 Practical laboratory E — timezone boundaries**

```python
spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

spark.conf.set(
    "spark.sql.timestampType",
    "TIMESTAMP_LTZ"
)

timestamps = spark.createDataFrame(
    [
        ("2026-12-25T15:59:59.999999Z",),
        ("2026-12-25T16:00:00.000000Z",)
    ],
    "raw_timestamp STRING"
)
```

Transform:

```python
timestamps = timestamps.withColumn(
    "utc_timestamp",
    F.to_timestamp("raw_timestamp")
)

timestamps = timestamps.withColumn(
    "singapore_local",
    F.from_utc_timestamp(
        "utc_timestamp",
        "Asia/Singapore"
    )
)

timestamps = timestamps.withColumn(
    "business_date",
    F.to_date("singapore_local")
)

timestamps.select(
    "*",
    F.unix_micros("utc_timestamp")
        .alias("epoch_microseconds")
).show(truncate=False)
```

The expected business dates are December 25 and December 26, respectively.

## **10.17 Practical laboratory F — calendar boundaries**

```sql
SELECT
    ADD_MONTHS(
        DATE '2026-01-31', 1
    ) AS normal_year,

    ADD_MONTHS(
        DATE '2028-01-31', 1
    ) AS leap_year,

    LAST_DAY(
        DATE '2026-02-01'
    ) AS month_end,

    DATEDIFF(
        DATE '2026-03-01',
        DATE '2026-02-28'
    ) AS day_difference,

    DATE_TRUNC(
        'MONTH',
        TIMESTAMP '2026-12-25 15:30:00'
    ) AS month_boundary;
```

Expected values:

| Column         | Result              |
| -------------- | ------------------- |
| normal_year    | 2026-02-28          |
| leap_year      | 2028-02-29          |
| month_end      | 2026-02-28          |
| day_difference | 1                   |
| month_boundary | 2026-12-01 00:00:00 |

These calendar examples are expected Spark results, not newly executed native Spark tests.

## **10.18 Practical Databricks Free Edition laboratory — governed FX pipeline**

Reuse the Lesson 11 hierarchy:

```plaintext
workspace
├── banking_bronze
│   └── m01_fixtures
├── banking_silver
├── banking_gold
└── banking_control
```

Load the original FX reference data.

```python
root = (
    "/Volumes/workspace/"
    "banking_bronze/m01_fixtures"
)

fx_raw = (
    spark.read
    .schema("""
        rate_date DATE,
        from_currency STRING,
        to_currency STRING,
        rate STRING,
        source_version LONG,
        source STRING
    """)
    .json(
        f"{root}/reference/"
        "exchange_rates.jsonl"
    )
)
```

The original fixture path and file hash should be verified using the established manifest mapping before processing.

Validate that the rates fit the proposed narrower decimal type:

```python
fx_checked = fx_raw.withColumn(
    "fx_rate",

    F.expr(
        "try_cast(rate AS DECIMAL(17,8))"
    )
)
```

```python
invalid_rates = fx_checked.filter(
    F.col("fx_rate").isNull()
    | (F.col("fx_rate") <= 0)
    | ~F.coalesce(
        F.col("rate").rlike(
            r"^[0-9]{1,9}(\.[0-9]{1,8})?$"
        ),
        F.lit(False)
    )
)

assert invalid_rates.limit(1).count() == 0
```

Check key uniqueness:

```python
fx_keys = [
    "rate_date",
    "from_currency",
    "to_currency"
]

duplicate_rates = (
    fx_checked
    .groupBy(*fx_keys)
    .count()
    .filter(F.col("count") != 1)
)

assert duplicate_rates.limit(1).count() == 0
```

Use the validated accepted DataFrame from Lesson 20:

```python
rates = (
    fx_checked
    .filter(
        F.col("to_currency") == "SGD"
    )
    .select(
        "rate_date",
        "from_currency",
        "fx_rate",
        F.col("source_version")
            .alias("fx_source_version")
    )
)
```

Join the reference data:

```python
valued = (
    accepted.alias("t")
    .join(
        F.broadcast(rates).alias("r"),

        (
            F.col("t.business_date")
            == F.col("r.rate_date")
        )
        &
        (
            F.col("t.currency")
            == F.col("r.from_currency")
        ),

        "left"
    )
)
```

Block unmatched rates:

```python
assert (
    valued
    .filter(F.col("fx_rate").isNull())
    .limit(1)
    .count() == 0
)
```

Verify cardinality:

```python
assert valued.count() == accepted.count()
```

Calculate the exact product:

```python
valued = valued.withColumn(
    "exact_sgd_amount",

    F.col("signed_amount")
        .cast("decimal(20,4)")
    *
    F.col("fx_rate")
)
```

Inspect the type:

```python
valued.select(
    "exact_sgd_amount"
).printSchema()
```

Expected multiplication type:

```plaintext
decimal(38,12)
```

Apply the approved laboratory rounding policy:

```python
valued = valued.withColumn(
    "rounded_sgd_amount",

    F.round(
        "exact_sgd_amount",
        4
    )
)
```

## **10.19 Practical laboratory G — compare rounding policies**

For these small verified fixtures, first establish that group sums fit the chosen decimal capacity.

Then calculate:

```python
fx_reconciliation = (
    valued
    .groupBy(
        "business_date",
        "currency"
    )
    .agg(
        F.count("*")
            .alias("transaction_count"),

        F.sum("signed_amount")
            .alias("original_net"),

        F.sum("rounded_sgd_amount")
            .alias("row_rounded_net"),

        F.round(
            F.sum("exact_sgd_amount"),
            4
        ).alias("group_rounded_net")
    )
)
```

Calculate the policy difference:

```python
fx_reconciliation = (
    fx_reconciliation
    .withColumn(
        "rounding_difference",

        F.col("row_rounded_net")
        - F.col("group_rounded_net")
    )
)
```

Inspect nonzero differences:

```python
fx_reconciliation.filter(
    F.col("rounding_difference") != 0
).show(truncate=False)
```

Expected controls from the actual Python laboratory:

| Dataset         | Expected groups with differences |
| --------------- | -------------------------------- |
| Golden baseline | 0                                |
| Normal workload | 52                               |

Compare every group against the corresponding `fx_groups` entries in the downloaded `results.json`.

Do not validate only the grand total.

## **10.20 Practical laboratory H — SQL and PySpark equivalence**

Register the valued dataset:

```python
valued.createOrReplaceTempView(
    "lesson21_valued"
)
```

SQL implementation:

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(signed_amount) AS original_net,
    SUM(rounded_sgd_amount) AS row_rounded_net,
    ROUND(
        SUM(exact_sgd_amount),
        4
    ) AS group_rounded_net
FROM lesson21_valued
GROUP BY
    business_date,
    currency;
```

Use the established Lesson 19 two-way `exceptAll()` comparison and schema equality checks.

This verifies aggregation equivalence over the same valued dataset. Independent end-to-end equivalence would additionally require implementing the parsing, reference validation and conversion stages in SQL.

## **10.21 Practical laboratory I — execution-plan forensics**

```python
valued.explain("extended")

fx_reconciliation.explain("formatted")

fx_reconciliation.explain("codegen")
```

Investigate the following:

| Plan property              | Engineering question                        |
| -------------------------- | ------------------------------------------- |
| Project                    | Are scalar expressions consolidated?        |
| Cast                       | What decimal types were introduced?         |
| BroadcastHashJoin          | Was the FX reference broadcast?             |
| Exchange                   | Where does redistribution occur?            |
| HashAggregate              | How is decimal aggregation performed?       |
| ReadSchema                 | Were unused columns pruned?                 |
| PushedFilters              | Were eligible predicates pushed down?       |
| AdaptiveSparkPlan          | Did AQE change the plan?                    |
| Python execution operators | Were unnecessary UDF boundaries introduced? |

Apply the M03 execution-analysis methodology to compare actual input rows, shuffle bytes, task durations, spill, peak execution memory and operator metrics.

No native Spark performance measurements are claimed for these prepared laboratories.

# **11. Troubleshooting, anti-patterns and production engineering**

## **11.1 Common scalar transformation failures**

| Symptom                              | Likely cause                                | Resolution                                        |
| ------------------------------------ | ------------------------------------------- | ------------------------------------------------- |
| Identical-looking names do not match | Unicode normalization differences           | Define canonical comparison policy                |
| Different hashes across systems      | Different encodings                         | Standardize exact byte representation             |
| Incorrect account matches            | Overaggressive normalization                | Preserve business identities                      |
| Regex extraction returns empty       | No match or unmatched group                 | Validate match separately                         |
| Composite keys collide               | Ambiguous concatenation                     | Use structured canonical encoding                 |
| Financial totals differ              | Rounding-stage differences                  | Pin rounding policy                               |
| Decimal multiplication loses digits  | Precision exceeds 38                        | Inspect derived type and validate operand domains |
| Amount unexpectedly becomes NULL     | Tolerant cast or overflow                   | Quarantine failed calculation                     |
| Wrong business date                  | Session timezone mismatch                   | Pin timezone and date derivation                  |
| Duplicate local timestamp            | DST fall-back                               | Preserve instant or explicit offset               |
| Missing local timestamp              | DST spring-forward                          | Reject or apply approved policy                   |
| Loan schedule drifts                 | Repeated month-end adjustment               | Calculate from original schedule anchor           |
| Incorrect settlement date            | Calendar days used instead of business days | Join approved market calendar                     |
| Replay produces different results    | Current time or mutable FX reference        | Pin run parameters and reference versions         |

## **11.2 Anti-pattern — financial floating-point conversion**

Incorrect:

```python
F.col("amount").cast("double") \
    * F.col("fx_rate").cast("double")
```

Preferred:

```python
F.col("amount").cast("decimal(20,4)") \
    * F.col("fx_rate").cast("decimal(17,8)")
```

The second implementation still requires validated operand domains and result-type inspection.

## **11.3 Anti-pattern — formatting timestamps before filtering**

```python
df.filter(
    F.date_format(
        "posted_timestamp",
        "yyyy-MM"
    ) == "2026-12"
)
```

Prefer a typed interval with the correct timezone semantics.

For UTC December:

```python
df.filter(
    (F.col("posted_timestamp") >=
        F.lit("2026-12-01T00:00:00Z")
            .cast("timestamp"))
    &
    (F.col("posted_timestamp") <
        F.lit("2027-01-01T00:00:00Z")
            .cast("timestamp"))
)
```

For Singapore December, derive the equivalent UTC interval from the Singapore calendar boundaries.

The two intervals are not identical.

## **11.4 Anti-pattern — applying current exchange rates to historical events**

```plaintext
Historical transaction
        ↓
Today's exchange rate
        ↓
Historical financial report
```

This destroys reproducibility unless current-rate revaluation is the explicitly intended business process.

Use the applicable historical rate and reference snapshot.

## **11.5 Anti-pattern — nondeterministic business-date derivation**

```python
df.withColumn(
    "business_date",
    F.current_date()
)
```

This assigns the processing date, not the transaction's business date.

Replaying the same transaction tomorrow produces a different result.

Prefer:

```python
df.withColumn(
    "business_date",

    F.to_date(
        F.from_utc_timestamp(
            "posted_timestamp",
            "Asia/Singapore"
        )
    )
)
```

## **11.6 Deterministic transformation contract**

A financial transformation should be modeled as:

\\[ Output= F(Input,Reference,Policy,Configuration) \\]

Where configuration includes:

| Configuration      | Required control                           |
| ------------------ | ------------------------------------------ |
| Text normalization | Approved normalization form                |
| Character encoding | Explicit encoding                          |
| Collation          | Defined comparison semantics               |
| Amount type        | Precision and scale                        |
| Rate type          | Precision and scale                        |
| Rounding mode      | HALF_UP, HALF_EVEN or approved alternative |
| Rounding stage     | Transaction, group or settlement           |
| Business timezone  | IANA timezone identifier                   |
| Calendar           | Versioned business calendar                |
| FX reference       | Immutable or versioned snapshot            |
| Run timestamp      | Explicit parameter when required           |

With identical inputs and configuration, deterministic transformations should reproduce identical business results.

## **11.7 Enterprise banking architecture**

Immutable Bronze sourceLesson 20 quality validationQuarantineApproved text normalizationTyped decimal andtimestamp valuesBusiness date and calendarresolutionVersioned FX reference joinExact financial multiplicationApproved rounding policySilver valued transactionsOriginal currencyreconciliationSGD valuation reconciliationPublication controlsGold financial reportingInvestigation and controlledreplayInvalidValidApprovedBlocked

The scalar transformation subsystem must preserve source identity, original amounts, original timestamps and sufficient policy metadata for historical reproduction.

# **12. Lesson completion, references and next lesson**

## **12.1 Engineering completion status**

| Engineering objective                    | Status                  |
| ---------------------------------------- | ----------------------- |
| Original fixture integrity               | 11/11 verified          |
| Golden baseline validation               | 100/100 accepted        |
| Normal workload validation               | 20,000/20,000 accepted  |
| Original FX reference validation         | 1,825 records processed |
| Original manifest reconciliation         | Passed                  |
| Scaled-integer FX arithmetic             | Executed                |
| Decimal FX comparison                    | Passed                  |
| Rounding boundary tests                  | Passed                  |
| Unicode normalization experiments        | Executed                |
| SHA-256 representation experiments       | Executed                |
| Singapore microsecond boundary           | Passed                  |
| DST ambiguity detection                  | Passed                  |
| Reverse-order FX reproducibility         | Passed                  |
| Original CDC replay                      | Passed                  |
| Committed-batch replay                   | Passed                  |
| FX lookup work experiment                | Executed                |
| New and Lesson 20 regression tests       | 9/9 passed              |
| Native PySpark execution                 | Pending                 |
| Databricks Free Edition execution        | Pending                 |
| Native Spark execution-plan measurements | Pending                 |

## **12.2 Actual evidence versus conceptual architecture**

The following boundaries are important for interpreting this lesson's results.

The Python and SQLite experiments were actually executed using the original fixtures. The FX totals were calculated using two arithmetic implementations, but both share the same source and exchange-rate data. They are not independent external ledger confirmations.

I selected four-decimal HALF_UP valuation as an illustrative laboratory policy. The original M01 manifest verifies original-currency reconciliation, not the newly derived SGD valuation totals.

The native Spark code, SQL equivalence laboratories, calendar calculations and Catalyst investigations are prepared teaching material. They have not been validated against a live Spark or Databricks environment. The earlier full M03 performance sweeps and full 46-test regression suite were not rerun.

## **12.3 Core engineering takeaways**

| Principle                                       | Engineering implication                      |
| ----------------------------------------------- | -------------------------------------------- |
| Characters are not bytes                        | Encoding affects storage and hashes          |
| Visual equality is not binary equality          | Unicode normalization must be explicit       |
| Collation is not normalization                  | Comparison and representation are separate   |
| Decimal precision is finite                     | Intermediate operations can lose scale       |
| Rounding is a business policy                   | Row-level and group-level results can differ |
| A timestamp is not necessarily an instant       | NTZ and LTZ have different semantics         |
| Calendar arithmetic is not duration arithmetic  | Settlement requires approved calendars       |
| Native functions expose expression semantics    | Prefer built-in functions where appropriate  |
| Historical transformations must be reproducible | Pin reference data and configuration         |

The most significant actual result in this lesson is the rounding-policy experiment.

Original normal banking workload

# **20,000**

Transactions

# **75**

Reconciliation groups

# **52**

Groups affected by rounding

# **0.0045**

Consolidated SGD difference

A financially correct pipeline must establish not only which arithmetic operations are performed, but also their precision, ordering, rounding stage and business meaning.

## **12.4 Official references**

### **Apache Spark**

| Reference                                                                                                                        | Subject                    |
| -------------------------------------------------------------------------------------------------------------------------------- | -------------------------- |
| [Built-in SQL functions](https://spark.apache.org/docs/latest/sql-ref-functions-builtin.html?utm_source=chatgpt.com)             | Scalar function reference  |
| [PySpark functions](https://spark.apache.org/docs/latest/api/python/reference/pyspark.sql/functions.html?utm_source=chatgpt.com) | Python function API        |
| [Spark SQL data types](https://spark.apache.org/docs/latest/sql-ref-datatypes.html?utm_source=chatgpt.com)                       | Decimal and temporal types |
| [Datetime patterns](https://spark.apache.org/docs/latest/sql-ref-datetime-pattern.html?utm_source=chatgpt.com)                   | Timestamp parsing          |
| [ANSI compliance](https://spark.apache.org/docs/latest/sql-ref-ansi-compliance.html?utm_source=chatgpt.com)                      | Arithmetic and overflow    |
| [Null semantics](https://spark.apache.org/docs/latest/sql-ref-null-semantics.html?utm_source=chatgpt.com)                        | Null propagation           |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)          | Query optimization         |
| [Apache Spark source repository](https://github.com/apache/spark?utm_source=chatgpt.com)                                         | Internal implementations   |

### **Databricks**

| Reference                                                                                                                      | Subject                  |
| ------------------------------------------------------------------------------------------------------------------------------ | ------------------------ |
| [SQL language reference](https://docs.databricks.com/aws/en/sql/language-manual/?utm_source=chatgpt.com)                       | Databricks SQL functions |
| [Decimal data type](https://docs.databricks.com/aws/en/sql/language-manual/data-types/decimal-type?utm_source=chatgpt.com)     | Financial arithmetic     |
| [Timestamp data type](https://docs.databricks.com/aws/en/sql/language-manual/data-types/timestamp-type?utm_source=chatgpt.com) | Timestamp semantics      |
| [Free Edition limitations](https://docs.databricks.com/aws/en/getting-started/free-edition-limitations?utm_source=chatgpt.com) | Laboratory compatibility |

### **Unicode and Python**

| Reference                                                                                       | Subject                  |
| ----------------------------------------------------------------------------------------------- | ------------------------ |
| [Unicode Standard Annex #15](https://unicode.org/reports/tr15/?utm_source=chatgpt.com)          | Unicode normalization    |
| [Unicode Standard Annex #29](https://unicode.org/reports/tr29/?utm_source=chatgpt.com)          | Text segmentation        |
| [Python Decimal](https://docs.python.org/3/library/decimal.html?utm_source=chatgpt.com)         | Exact decimal arithmetic |
| [Python ZoneInfo](https://docs.python.org/3/library/zoneinfo.html?utm_source=chatgpt.com)       | IANA timezone processing |
| [Python UnicodeData](https://docs.python.org/3/library/unicodedata.html?utm_source=chatgpt.com) | Unicode normalization    |

### **Microsoft SQL Server**

| Reference                                                                                                                                                   | Subject             |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------- |
| [Precision, scale and length](https://learn.microsoft.com/en-us/sql/t-sql/data-types/precision-scale-and-length-transact-sql?utm_source=chatgpt.com)        | Decimal propagation |
| [Collation and Unicode support](https://learn.microsoft.com/en-us/sql/relational-databases/collations/collation-and-unicode-support?utm_source=chatgpt.com) | String comparison   |
| [Date and time functions](https://learn.microsoft.com/en-us/sql/t-sql/functions/date-and-time-data-types-and-functions-transact-sql?utm_source=chatgpt.com) | Temporal arithmetic |

These are official reference entry points; their current contents and availability were not independently checked during this lesson.

# **Phase 04 — Learning progression**

Lesson 19 — Spark SQL & PySpark DataFrame Programming Fundamentals

Covered

Lesson 20 — Advanced DataFrame Transformations, Data Cleaning & Data Quality Engineering

Covered

Lesson 21 — String, Numeric, Date & Timestamp Functions

Covered

22

Lesson 22 — Complex Data Types, Nested Structures & JSON Processing

Next lesson

23

Lesson 23 — Joins & Relational Data Integration

24

Lesson 24 — Aggregations, Window Functions & Analytical Transformations

25

Lesson 25 — Transformation Performance Engineering & M04 Integration

# **Next lesson**

## **Lesson 22 — Complex Data Types, Nested Structures & JSON Processing**

The next lesson moves beyond scalar values into arrays, maps, structs, nested schemas, semi-structured data and higher-order functions.

Start Lesson 22 — Complex Data Types, Nested Structures & JSON Processing.

Continue our established Phase 04 — SQL and PySpark Transformations teaching sequence, distinguishing it from the original roadmap numbering. Follow our established 12-section learning standard.

Teach me in full technical detail, including ArrayType, MapType, StructType, StructField, nested schemas, nested nullability, containsNull, valueContainsNull, array, map, struct, named_struct, create_map, getField, getItem, element_at, try_element_at, size, cardinality, array_contains, array_distinct, array_union, array_intersect, array_except, array_sort, flatten, arrays_zip, map_keys, map_values, map_entries, map_from_entries, map_concat, explode, explode_outer, posexplode, posexplode_outer, inline, higher-order functions, transform, filter, aggregate, exists, forall, zip_with, transform_keys, transform_values, map_filter, lambda expressions, nested field pruning, JSON encoding, JSON parsing, from_json, to_json, schema_of_json, get_json_object, json_tuple, malformed JSON handling, schema evolution, semi-structured data, VariantType where supported, nested data normalization, row multiplication, cardinality estimation, Catalyst optimization, UnsafeArrayData, UnsafeMapData, UnsafeRow and nested Parquet representations.

Include internal architecture diagrams, mathematical derivations, cardinality and execution-cost calculations, SQL Server JSON comparisons, Apache Spark source-code investigation, actual standalone Python implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 and M03 packages, Lessons 13–18, Lesson 19 typed transformations, Lesson 20 data-quality implementation and Lesson 21 scalar transformation and FX implementation.

Reuse the original 100-row golden baseline, 20,000-row normal workload, original reference data and relevant CDC fixtures. Derive nested banking representations without replacing the original source datasets.

Include actual execution tests, nested schema validation, JSON round-trip tests, deterministic canonicalization, array and map transformations, explode cardinality accounting, malformed-record classification, execution-work comparisons, exact financial reconciliation and regression testing.

Distinguish actual implementation results from conceptual architecture and pending live Spark and Databricks experiments.

No knowledge assessment.
