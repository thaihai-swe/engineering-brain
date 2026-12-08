---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Databricks SQL Deep Dive: `variant_explode()`, `explode()`, `posexplode()`, `explode_outer()`, and `from_json()`

These five functions are commonly confused because they all deal with structured or semi-structured data, but they do not perform the same operation.

We'll use sample data, SQL queries, and expected outputs for each function.

## 1. Quick comparison

| Function            | Input                   | Main purpose                              | Output                                |
| ------------------- | ----------------------- | ----------------------------------------- | ------------------------------------- |
| `variant_explode()` | VARIANT array or object | Flatten VARIANT into rows                 | `pos`, `key`, `value`                 |
| `explode()`         | ARRAY or MAP            | Expand elements into rows                 | `col` or `key`, `value`               |
| `posexplode()`      | ARRAY or MAP            | Expand elements with positions            | `pos`, `col` or `pos`, `key`, `value` |
| `explode_outer()`   | ARRAY or MAP            | Expand while preserving null/empty inputs | Element rows, including NULL          |
| `from_json()`       | JSON STRING             | Parse JSON into a typed SQL structure     | ARRAY, STRUCT, or MAP value           |

## 2. `variant_explode()` — Flatten a VARIANT array or object

Purpose: Convert a VARIANT array or object into multiple rows.

This is particularly useful when processing output from `ai_parse_document()`.

### Example A: VARIANT array

```sql
SELECT
    e.pos,
    e.key,
    e.value
FROM variant_explode(
    parse_json('["Legal", "Financial", "Technical"]')
) AS e;

```

Expected output:

| pos | key  | value         |
| --- | ---- | ------------- |
| 0   | NULL | `"Legal"`     |
| 1   | NULL | `"Financial"` |
| 2   | NULL | `"Technical"` |

Explanation:

- `pos` is the zero-based array position.
- `key` is NULL because the input is an array.
- `value` is the corresponding VARIANT element.

### Example B: VARIANT object

```sql
SELECT
    e.pos,
    e.key,
    e.value
FROM variant_explode(
    parse_json('{"name":"Alice","age":30,"city":"Singapore"}')
) AS e;

```

Illustrative output:

| pos | key  | value         |
| --- | ---- | ------------- |
| 0   | name | `"Alice"`     |
| 1   | age  | `30`          |
| 2   | city | `"Singapore"` |

For objects, `key` contains the property name. Do not rely on a particular object-field order or position.

### Example C: Extract nested fields

Suppose a VARIANT array contains parsed document elements.

```sql
SELECT
    e.pos,
    e.value:type::STRING AS element_type,
    e.value:content::STRING AS content
FROM variant_explode(
    parse_json('[
      {"type":"title","content":"Consent Form"},
      {"type":"text","content":"I agree to the terms."},
      {"type":"text","content":"I authorize data processing."}
    ]')
) AS e;

```

Expected output:

| pos | element_type | content                      |
| --- | ------------ | ---------------------------- |
| 0   | title        | Consent Form                 |
| 1   | text         | I agree to the terms.        |
| 2   | text         | I authorize data processing. |

This is the pattern used in your earlier Databricks quiz.

## 3. `explode()` — Flatten an ARRAY or MAP

Purpose: Convert a SQL ARRAY or MAP into multiple rows.

Unlike `variant_explode()`, it works with ordinary typed SQL collections.

### Example A: ARRAY

```sql
SELECT
    col AS category
FROM explode(
    ARRAY('Legal', 'Financial', 'Technical')
);

```

Expected output:

| category  |
| --------- |
| Legal     |
| Financial |
| Technical |

The array contains three values, so the function produces three rows.

### Example B: MAP

```sql
SELECT
    key,
    value
FROM explode(
    MAP(
        'Legal', 10,
        'Financial', 20,
        'Technical', 30
    )
);

```

Expected output (row order not guaranteed):

| key       | value |
| --------- | ----- |
| Legal     | 10    |
| Financial | 20    |
| Technical | 30    |

For a MAP, `explode()` returns two columns: `key` and `value`.

### Important difference

`explode()` on an ARRAY returns only the element values. It does not provide their positions.

If you need positions, use `posexplode()`.

## 4. `posexplode()` — Flatten with positions

Purpose: Expand an ARRAY or MAP into rows while including an element position.

The name means positional explode.

### Example A: ARRAY

```sql
SELECT
    pos,
    col AS category
FROM posexplode(
    ARRAY('Legal', 'Financial', 'Technical')
);

```

Expected output:

| pos | category  |
| --- | --------- |
| 0   | Legal     |
| 1   | Financial |
| 2   | Technical |

Notice the difference from `explode()`:

- `explode()` returns the category.
- `posexplode()` returns the position and category.

### Example B: MAP

```sql
SELECT
    pos,
    key,
    value
FROM posexplode(
    MAP(
        'Legal', 10,
        'Financial', 20
    )
);

```

Illustrative output:

| pos | key       | value |
| --- | --------- | ----- |
| 0   | Legal     | 10    |
| 1   | Financial | 20    |

The position reflects the map's iteration order, which should not be treated as a guaranteed semantic ordering.

### When is `posexplode()` useful?

Imagine a document represented as a typed SQL array:

```json
[
  "Introduction",
  "Eligibility Requirements",
  "Payment Terms"
]

```

You want to preserve the sequence of sections.

```sql
SELECT
    pos AS section_number,
    col AS section_name
FROM posexplode(
    ARRAY(
        'Introduction',
        'Eligibility Requirements',
        'Payment Terms'
    )
);

```

Output:

| section_number | section_name             |
| -------------- | ------------------------ |
| 0              | Introduction             |
| 1              | Eligibility Requirements |
| 2              | Payment Terms            |

This is useful when document order matters.

## 5. `explode_outer()` — Preserve NULL and empty collections

Purpose: Expand an ARRAY or MAP while retaining a row for NULL or empty inputs.

This is the key difference between `explode()` and `explode_outer()`.

### Example A: Empty ARRAY

Run:

```sql
SELECT col
FROM explode(ARRAY());

```

Output: No rows.

Now run:

```sql
SELECT col
FROM explode_outer(ARRAY());

```

Output:

| col  |
| ---- |
| NULL |

### Example B: NULL ARRAY

```sql
SELECT col
FROM explode_outer(
    CAST(NULL AS ARRAY<STRING>)
);

```

Output:

| col  |
| ---- |
| NULL |

### Example C: Multiple records

Suppose a table contains:

| id | tags                     |
| -- | ------------------------ |
| 1  | `["Legal", "Financial"]` |
| 2  | `[]`                     |
| 3  | NULL                     |

With ordinary `explode()`:

```sql
SELECT
    id,
    tag
FROM documents,
LATERAL explode(tags) AS t(tag);

```

Output:

| id | tag       |
| -- | --------- |
| 1  | Legal     |
| 1  | Financial |

Rows 2 and 3 disappear because their collections contain no elements.

With `explode_outer()`:

```sql
SELECT
    id,
    tag
FROM documents,
LATERAL explode_outer(tags) AS t(tag);

```

Output:

| id | tag       |
| -- | --------- |
| 1  | Legal     |
| 1  | Financial |
| 2  | NULL      |
| 3  | NULL      |

This is useful when you want to preserve the original records even when their arrays are empty or missing.

## 6. `from_json()` — Convert JSON text into typed SQL data

Purpose: Parse a JSON string into a typed SQL structure.

Unlike the explode functions, `from_json()` does not automatically create multiple rows.

### Example A: JSON string to STRUCT

```sql
SELECT from_json(
    '{"name":"Alice","age":30}',
    'STRUCT<name:STRING, age:INT>'
) AS person;

```

Expected output (one row):

| person                   |
| ------------------------ |
| `{name: Alice, age: 30}` |

The returned value is a SQL STRUCT with named fields.

You can access those fields:

```sql
WITH data AS (
    SELECT from_json(
        '{"name":"Alice","age":30}',
        'STRUCT<name:STRING, age:INT>'
    ) AS person
)
SELECT
    person.name,
    person.age
FROM data;

```

Output:

| name  | age |
| ----- | --- |
| Alice | 30  |

### Example B: JSON string to ARRAY

```sql
SELECT from_json(
    '["Legal","Financial","Technical"]',
    'ARRAY<STRING>'
) AS categories;

```

Output (one row):

| categories                          |
| ----------------------------------- |
| `["Legal","Financial","Technical"]` |

Notice: The array still occupies one row.

### Example C: Combine `from_json()` and `explode()`

To turn the JSON array into multiple rows, combine the functions.

```sql
WITH parsed AS (
    SELECT from_json(
        '["Legal","Financial","Technical"]',
        'ARRAY<STRING>'
    ) AS categories
)
SELECT
    category
FROM parsed,
LATERAL explode(categories) AS e(category);

```

Output:

| category  |
| --------- |
| Legal     |
| Financial |
| Technical |

This demonstrates the difference:

- `from_json()` parses the JSON string.
- `explode()` expands the resulting SQL array into rows.

## 7. Same input, different functions

Consider these three values:

```sql
-- Ordinary SQL array
ARRAY('A', 'B', 'C')

-- JSON string
'["A","B","C"]'

-- VARIANT array
parse_json('["A","B","C"]')

```

They may look similar, but their data types are different.

| Input                         | Data type | Appropriate function          |
| ----------------------------- | --------- | ----------------------------- |
| `ARRAY('A','B','C')`          | ARRAY     | `explode()` or `posexplode()` |
| `'["A","B","C"]'`             | STRING    | `from_json()` to parse        |
| `parse_json('["A","B","C"]')` | VARIANT   | `variant_explode()`           |

### Visual comparison

## 8. Bonus: `variant_explode_outer()`

Databricks also provides `variant_explode_outer()`, which is useful when you want to preserve a row for an empty or NULL VARIANT collection.

```sql
SELECT
    e.pos,
    e.key,
    e.value
FROM variant_explode_outer(
    parse_json('[]')
) AS e;

```

Expected output:

| pos  | key  | value |
| ---- | ---- | ----- |
| NULL | NULL | NULL  |

By comparison, `variant_explode(parse_json('[]'))` returns no rows.

This is the VARIANT-oriented counterpart to the difference between `explode()` and `explode_outer()`.

## 9. Exam cheat sheet

| If the question says…                             | Choose                    |
| ------------------------------------------------- | ------------------------- |
| Flatten a VARIANT array into rows                 | `variant_explode()`       |
| Flatten a VARIANT object into key/value rows      | `variant_explode()`       |
| Flatten an ordinary SQL ARRAY                     | `explode()`               |
| Flatten an ARRAY and retain element positions     | `posexplode()`            |
| Preserve rows when ARRAY is empty or NULL         | `explode_outer()`         |
| Preserve rows when VARIANT array is empty or NULL | `variant_explode_outer()` |
| Parse a JSON STRING into a STRUCT or ARRAY        | `from_json()`             |
| Convert a JSON STRING directly into VARIANT       | `parse_json()`            |
| Extract a nested field from VARIANT               | `:`                       |
| Cast a VARIANT field to STRING                    | `::STRING`                |

Most important distinction for your Databricks quiz:

`variant_explode()` is appropriate when `ai_parse_document()` has produced a structured VARIANT and you need one row per document element.

`posexplode()` is appropriate when the input is already a typed SQL ARRAY or MAP and you want positional information.

`from_json()` parses text into a structure; it does not flatten that structure by itself.

Confidence: High Verification Status: Not Live-Verified. The SQL examples illustrate established Databricks SQL behavior; they have not been executed against a live Databricks warehouse.
