---
status: learning
tags: [databases, query-profiler, physical-design-and-rewriting]
updated: 2026-12
---

# **Lesson 15 — Advanced SQL Query Rewriting, Relational Transformations & Performance Anti-Patterns**

Phase 5 — Advanced Physical Database Design & Enterprise Performance Engineering

In Lesson 14, we learned how to engineer an indexing strategy for an entire database workload.

Now we will investigate something equally important: **how to eliminate unnecessary database work by changing the relational computation itself.**

Consider two SQL statements that produce exactly the same result.

The first processes 72 million intermediate records, performs multiple joins, spills several gigabytes to disk and takes three minutes.

The second processes 1.8 million intermediate records, requires substantially less memory and completes in six seconds.

Both can operate against the same tables, hardware and database engine.

The difference is how the computation is expressed.

This is the distinction between physical access optimization and relational transformation.

The most valuable skill in this lesson is not memorizing SQL rewriting patterns.

It is learning to determine:

- Whether two queries are logically equivalent.
- Which physical operations can be eliminated.
- How transformations affect cardinality, memory, CPU and storage.
- Whether correctness survives NULL values, duplicates and concurrent modifications.
- How to verify the improvement through actual execution plans.

## **Lesson roadmap**

| Section | Topic                                         |
| ------- | --------------------------------------------- |
| 01      | Relational algebra and SQL semantics          |
| 02      | Query equivalence and transformation safety   |
| 03      | Predicate pushdown                            |
| 04      | Projection pushdown                           |
| 05      | Join reordering and elimination               |
| 06      | Semi joins and EXISTS                         |
| 07      | Anti joins, NOT EXISTS and NULL semantics     |
| 08      | Correlated subqueries and decorrelation       |
| 09      | Scalar subqueries                             |
| 10      | APPLY and LATERAL                             |
| 11      | CTEs, materialization and temporary tables    |
| 12      | Preaggregation before joins                   |
| 13      | Many-to-many fan-out                          |
| 14      | Mathematical aggregate factorization          |
| 15      | DISTINCT anti-patterns                        |
| 16      | UNION versus UNION ALL                        |
| 17      | OR predicate decomposition                    |
| 18      | Conditional aggregation                       |
| 19      | Window-function rewrites                      |
| 20      | Top-N per group                               |
| 21      | OFFSET versus keyset pagination               |
| 22      | SARGability and data-type transformations     |
| 23      | Optional predicates and parameter sensitivity |
| 24      | Dynamic SQL and safe parameterization         |
| 25      | Scalar UDFs and function inlining             |
| 26      | Row-by-row versus set-based processing        |
| 27      | Enterprise financial query correctness        |
| 28      | Complete six-table query transformation       |
| 29      | Before-and-after execution-plan analysis      |
| 30      | Practical laboratories                        |
| 31      | Production transformation framework           |

Reference platforms:

| Database engine | Reference version |
| --------------- | ----------------- |
| SQL Server      | 2022 / 2025       |
| PostgreSQL      | 18                |
| MySQL InnoDB    | 8.4 LTS           |

We will continue with our established e-commerce database: users (5M), orders (50M), order_items (150M), products (500K), reviews (20M) and categories (5K).

All performance figures and abbreviated execution plans below are teaching examples, not live benchmarks. SQL result equivalence is examined separately from physical performance.

# **1. Relational algebra and SQL semantics**

## **1.1 SQL describes a result, not an execution algorithm**

Consider:

```
SELECT
    u.user_id,
    o.order_id

FROM users u

JOIN orders o
    ON o.user_id = u.user_id

WHERE u.country_code = 'SG'
  AND o.status = 'completed';
```

The query does not explicitly instruct the database to:

- Scan users first.
- Execute a Nested Loop.
- Perform 100,000 index lookups.
- Build a hash table.
- Allocate 256 MiB of memory.

Those are physical implementation decisions.

The SQL statement defines a logical computation.

The optimizer searches for a suitable physical implementation.

\#chatgpt-mermaid-\_r_cgk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cgk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cgk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cgk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cgk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cgk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cgk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cgk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cgk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cgk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cgk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cgk\_ p{margin:0;}#chatgpt-mermaid-\_r_cgk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cgk\_ .label text,#chatgpt-mermaid-\_r_cgk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgk\_ .node rect,#chatgpt-mermaid-\_r_cgk\_ .node circle,#chatgpt-mermaid-\_r_cgk\_ .node ellipse,#chatgpt-mermaid-\_r_cgk\_ .node polygon,#chatgpt-mermaid-\_r_cgk\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cgk\_ .rough-node .label text,#chatgpt-mermaid-\_r_cgk\_ .node .label text,#chatgpt-mermaid-\_r_cgk\_ .image-shape .label,#chatgpt-mermaid-\_r_cgk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cgk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cgk\_ .rough-node .label,#chatgpt-mermaid-\_r_cgk\_ .node .label,#chatgpt-mermaid-\_r_cgk\_ .image-shape .label,#chatgpt-mermaid-\_r_cgk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cgk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cgk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cgk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cgk\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_cgk\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_cgk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_cgk\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_cgk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cgk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cgk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cgk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cgk\_ .icon-shape,#chatgpt-mermaid-\_r_cgk\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_cgk\_ .icon-shape p,#chatgpt-mermaid-\_r_cgk\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_cgk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cgk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_cgk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cgk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cgk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cgk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cgk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cgk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cgk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cgk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cgk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cgk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cgk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cgk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cgk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cgk\_ .node rect,#chatgpt-mermaid-\_r_cgk\_ .node circle,#chatgpt-mermaid-\_r_cgk\_ .node ellipse,#chatgpt-mermaid-\_r_cgk\_ .node polygon,#chatgpt-mermaid-\_r_cgk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cgk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cgk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cgk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cgk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cgk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL statementLogical relational expressionEquivalent logicaltransformationsPhysical alternativesCost-based plan selectionPhysical execution

A rewrite can change the optimizer's search space even when the required logical result remains unchanged.

## **1.2 Core relational operators**

| Operator              | Symbol          | SQL equivalent     |
| --------------------- | --------------- | ------------------ |
| Selection             | \\(\sigma\\)    | WHERE              |
| Projection            | \\(\pi\\)       | SELECT column list |
| Inner join            | \\(\bowtie\\)   | INNER JOIN         |
| Cartesian product     | \\(\times\\)    | CROSS JOIN         |
| Union                 | \\(\cup\\)      | UNION              |
| Difference            | \\(\setminus\\) | EXCEPT             |
| Intersection          | \\(\cap\\)      | INTERSECT          |
| Grouping              | \\(\gamma\\)    | GROUP BY           |
| Semi join             | \\(\ltimes\\)   | EXISTS             |
| Duplicate elimination | \\(\delta\\)    | DISTINCT           |

For the original query, a simplified relational expression is:

\\[ \pi\_{u.id,o.id} \left( \sigma\_{country=SG\land status=completed} (U\bowtie O) \right) \\]

The optimizer can consider an equivalent form:

\\[ \pi\_{u.id,o.id} \left( \sigma\_{country=SG}(U) \bowtie \sigma\_{status=completed}(O) \right) \\]

Instead of joining all users and orders before filtering, it can filter each relation independently.

This is predicate pushdown.

## **1.3 Classical relational algebra versus SQL bags**

Classical relational algebra normally operates on sets.

SQL normally operates on **multisets**, also called bags.

Suppose:

| user_id |
| ------- |
| 1001    |
| 1001    |
| 1002    |

```
SELECT user_id
FROM example;
```

Returns three records.

```
SELECT DISTINCT user_id
FROM example;
```

Returns two records.

SQL projection does not ordinarily eliminate duplicates.

This distinction is fundamental because a transformation that is valid under set semantics may not preserve SQL multiplicities.

## **1.4 SQL three-valued logic**

SQL conditions can evaluate to:

| Value   | Meaning                                             |
| ------- | --------------------------------------------------- |
| TRUE    | Condition satisfied                                 |
| FALSE   | Condition not satisfied                             |
| UNKNOWN | Result cannot be established, often because of NULL |

A WHERE clause retains only rows for which its condition is TRUE.

For example:

```
WHERE amount <> 100
```

Does not return rows where `amount IS NULL`.

The comparison evaluates to UNKNOWN.

Even this expression:

```
WHERE amount = 100
   OR amount <> 100
```

Does not necessarily return every record.

NULL values are still excluded.

**NULL semantics and duplicate multiplicity must be considered before applying any query transformation.**

# **2. Query equivalence and transformation safety**

Before optimizing SQL, establish precisely what must remain unchanged.

## **2.1 What does equivalent mean?**

Two queries \\(Q_1\\) and \\(Q_2\\) are logically equivalent when, for every valid database state within the assumed constraints, they produce equivalent results.

\\[ Q_1(D)=Q_2(D) \\]

For ordinary SQL, equivalence may require preserving:

| Property                 | Requirement                                              |
| ------------------------ | -------------------------------------------------------- |
| Column values            | Same logical values                                      |
| Row multiplicity         | Same number of occurrences of each row                   |
| NULL behavior            | Same treatment of missing values                         |
| Data types               | Compatible precision, scale and representation           |
| Ordering                 | Same ordering when explicitly required                   |
| Error behavior           | No unintended conversion, overflow or cardinality errors |
| Transactional visibility | Equivalent snapshot assumptions                          |
| Business semantics       | Same intended accounting or operational meaning          |

For volatile functions, side effects or modifying statements, evaluation behavior can also matter.

## **2.2 Common algebraic equivalences**

| Transformation                      | Relational expression                                   |
| ----------------------------------- | ------------------------------------------------------- |
| Selection decomposition             | \\(\sigma\_{p\land q}(R)=\sigma_p(\sigma_q(R))\\)       |
| Selection commutativity             | \\(\sigma_p(\sigma_q(R))=\sigma_q(\sigma_p(R))\\)       |
| Inner join commutativity            | \\(R\bowtie S=S\bowtie R\\)                             |
| Applicable inner join associativity | \\((R\bowtie S)\bowtie T=R\bowtie(S\bowtie T)\\)        |
| Projection composition              | \\(\pi_A(\pi_B(R))=\pi_A(R)\\), when \\(A\subseteq B\\) |
| Selection distribution over union   | \\(\sigma_p(R\cup S)=\sigma_p(R)\cup\sigma_p(S)\\)      |

These rules assume appropriate predicates, compatible schemas and applicable deterministic expressions.

Outer joins, aggregation, duplicate elimination, LIMIT and window functions introduce additional restrictions.

## **2.3 Testing equivalence with EXCEPT**

Suppose you have an original query and an optimized alternative.

A bidirectional difference test checks whether either produces distinct values absent from the other.

```
WITH original_result AS
(
    SELECT user_id
    FROM users
    WHERE country_code = 'SG'
),
rewritten_result AS
(
    SELECT user_id
    FROM users
    WHERE country_code IN ('SG')
)
SELECT user_id
FROM original_result

EXCEPT

SELECT user_id
FROM rewritten_result;
```

Repeat in the opposite direction.

Both differences should be empty.

However, ordinary `EXCEPT` uses distinct-result semantics. It can miss differences in duplicate multiplicity.

## **2.4 Bag-equivalence verification**

Suppose:

```
Original:  [1001, 1001, 1002]
Rewritten: [1001, 1002]
```

Ordinary EXCEPT in both directions can return no differences.

Yet the queries are not bag-equivalent.

A stronger portable technique is to group both results by every output column and compare multiplicities.

```
WITH original_result AS
(
    SELECT user_id
    FROM orders
    WHERE status = 'completed'
),
rewritten_result AS
(
    SELECT user_id
    FROM orders
    WHERE status IN ('completed')
),
combined AS
(
    SELECT
        user_id,
        CAST(1 AS BIGINT) AS original_count,
        CAST(0 AS BIGINT) AS rewritten_count
    FROM original_result

    UNION ALL

    SELECT
        user_id,
        CAST(0 AS BIGINT),
        CAST(1 AS BIGINT)
    FROM rewritten_result
)
SELECT
    user_id,
    SUM(original_count) AS original_count,
    SUM(rewritten_count) AS rewritten_count

FROM combined

GROUP BY user_id

HAVING SUM(original_count)
       <> SUM(rewritten_count);
```

An empty result indicates matching multiplicities for the tested database state.

PostgreSQL and MySQL 8.4 additionally support `EXCEPT ALL` for multiplicity-sensitive differences. SQL Server does not provide `EXCEPT ALL`.

Test ordering separately, and use an appropriate transaction or stable fixture so concurrent modifications do not invalidate the comparison.

# **3. Predicate pushdown**

Predicate pushdown moves applicable filters closer to the data source.

The objective is to reduce records before they enter expensive physical operators.

## **3.1 Internal row-flow transformation**

Conceptual execution flow, with other join inputs omitted. Modern optimizers usually attempt eligible pushdown automatically.

## **3.2 Inner join predicate pushdown**

Original:

```
SELECT
    u.user_id,
    o.order_id

FROM users u
JOIN orders o
    ON o.user_id = u.user_id

WHERE u.country_code = 'SG'
  AND o.status = 'completed';
```

Explicitly separated predicates:

```
SELECT
    u.user_id,
    o.order_id

FROM
(
    SELECT user_id
    FROM users
    WHERE country_code = 'SG'
) u

JOIN
(
    SELECT order_id, user_id
    FROM orders
    WHERE status = 'completed'
) o

ON o.user_id = u.user_id;
```

These ordinarily describe equivalent relational results.

However, the explicit derived-table syntax does not guarantee faster execution. The original statement can already be optimized into the same plan.

## **3.3 Where pushdown becomes difficult**

Certain operators form semantic or optimization boundaries.

| Operator             | Potential restriction                      |
| -------------------- | ------------------------------------------ |
| OUTER JOIN           | Null-extension semantics                   |
| GROUP BY             | Group membership and aggregate calculation |
| DISTINCT             | Duplicate-related semantics                |
| LIMIT/TOP            | Changes which rows are selected            |
| Window functions     | Changes partition contents or ranking      |
| Materialized CTE     | Separate evaluation boundary               |
| Volatile expressions | Evaluation count and side effects          |

Consider:

```
SELECT *
FROM
(
    SELECT order_id, status, created_at
    FROM orders
    ORDER BY created_at DESC, order_id DESC
    LIMIT 100
) recent

WHERE status = 'completed';
```

This means:

> Retrieve the latest 100 orders of any status, then retain completed orders.

Moving the condition inside the derived table means:

> Retrieve the latest 100 completed orders.

These are different queries.

Use `TOP (100)` in SQL Server for the corresponding inner query.

## **3.4 Outer join pushdown and null rejection**

Original:

```
SELECT
    u.user_id,
    o.order_id

FROM users u

LEFT JOIN orders o
    ON o.user_id = u.user_id
   AND o.status = 'completed';
```

All users remain in the result, including users without completed orders.

Alternative:

```
SELECT
    u.user_id,
    o.order_id

FROM users u

LEFT JOIN orders o
    ON o.user_id = u.user_id

WHERE o.status = 'completed';
```

Users without matching completed orders disappear.

The WHERE condition rejects the NULL-extended records.

That can allow the optimizer to simplify the second query to an inner join.

These statements are not equivalent, as PostgreSQL's table-expression documentation explains for outer join conditions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **3.5 Interactive outer join demonstration**

### **LEFT JOIN predicate-placement simulator**

Filter in ONFilter in WHERE

Users: Alice, Bob and Carol. Alice has a completed and pending order; Bob has a pending order; Carol has no orders.

| Customer | Order | Status    |
| -------- | ----- | --------- |
| Alice    | 101   | completed |
| Bob      | NULL  | NULL      |
| Carol    | NULL  | NULL      |

# **3 output rows**

All customers remain; unmatched qualifying orders become NULL.

## **3.6 HAVING-to-WHERE transformation**

Consider:

```
SELECT
    user_id,
    SUM(total_amount) AS total

FROM orders

GROUP BY user_id

HAVING user_id = 1001;
```

Equivalent for this ordinary grouping:

```
SELECT
    user_id,
    SUM(total_amount) AS total

FROM orders

WHERE user_id = 1001

GROUP BY user_id;
```

The condition depends only on the grouping key.

It can be applied before grouping.

But:

```
HAVING SUM(total_amount) > 10000
```

Cannot generally be moved into WHERE.

Filtering individual order amounts is not equivalent to filtering an aggregate over multiple orders.

## **3.7 Cross-engine execution-plan evidence**

| Engine     | Inspect                                                                     |
| ---------- | --------------------------------------------------------------------------- |
| SQL Server | Seek Predicates, Predicate, Filter placement and actual rows read           |
| PostgreSQL | Index Cond, Filter, Join Filter and Rows Removed by Filter                  |
| MySQL      | Attached conditions, pushed index conditions and derived-condition pushdown |

MySQL also supports pushing eligible conditions into derived tables where permitted by their semantics.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



A successful transformation should reduce actual intermediate work—not merely move text around in the SQL statement.

# **4. Projection pushdown**

Predicate pushdown reduces row count.

Projection pushdown reduces row width.

Both affect resource consumption.

## **4.1 The intermediate row-width problem**

Suppose a join receives 10 million records, each containing 500 bytes of payload.

\\[ 10,000,000\times500=5,000,000,000 \\]

Approximately 4.66 GiB of logical row payload.

If only 40 bytes per row are needed:

\\[ 10,000,000\times40=400,000,000 \\]

Approximately 381.47 MiB.

### **Intermediate data movement**

500-byte records

**4.66 GiB**

40-byte records

**381.47 MiB**

92% reduction in modeled row payload, assuming the same cardinality and excluding execution-engine overhead.

Narrower intermediate records can improve:

- Hash-table capacity.
- Sort-memory utilization.
- Parallel exchange throughput.
- Cache locality.
- Temporary-file volume.
- Client network traffic when projected to the final result.

## **4.2 SQL example**

Avoid retrieving unused attributes:

```
SELECT
    u.*,
    o.*,
    oi.*

FROM users u

JOIN orders o
    ON o.user_id = u.user_id

JOIN order_items oi
    ON oi.order_id = o.order_id;
```

If the application requires only these four columns, change the result contract accordingly:

```
SELECT
    u.user_id,
    o.order_id,
    oi.product_id,
    oi.quantity

FROM users u

JOIN orders o
    ON o.user_id = u.user_id

JOIN order_items oi
    ON oi.order_id = o.order_id;
```

These queries have different output schemas.

This is a valid optimization only when the removed columns are genuinely unnecessary to the consumer.

Within a query, optimizers often automatically eliminate intermediate columns that cannot contribute to the required result.

## **4.3 Projection pushdown safety**

Do not remove columns still needed for:

```
Join predicates
Filtering
Grouping
Window partitions and ordering
Final ordering
Aggregate computations
Duplicate elimination
```

For example:

```
SELECT DISTINCT user_id, status
FROM orders;
```

Is not equivalent to:

```
SELECT DISTINCT user_id
FROM orders;
```

The output schema and duplicate-elimination grain both change.

## **4.4 Interactive intermediate-memory model**

### **Row width and workspace model**

Intermediate records

**10,000,000**

Original record payload

**500 bytes**

Alternative record payload

**40 bytes**

Available modeled workspace

**256 MiB**

Original payload

**4768.37 MiB**

Alternative payload

**381.47 MiB**

Modeled payload reduction

# **92.0%**

This estimates row payload only. Actual sort/hash memory also includes metadata, pointers, hash buckets, allocation overhead and parallel-worker behavior.

# **5. Join reordering and join elimination**

## **5.1 Inner join associativity**

For applicable inner joins:

\\[ (A\bowtie B)\bowtie C \equiv A\bowtie(B\bowtie C) \\]

The relational result can remain unchanged, while the intermediate populations differ dramatically.

Suppose:

```
A = users:         5M rows
B = orders:       50M rows
C = order_items: 150M rows
```

A selective user predicate reduces A to 150,000 rows.

Two possible join orders:

**Users first**

Eligible users: 150K

Join orders: 600K

Join items: 1.8M

Small selective population enters the join tree early.

**Orders and items first**

Orders: 50M

Join items: 150M

Join eligible users: 1.8M

A much larger intermediate result may be processed first.

This is a simplified comparison in which additional orders filtering is deferred in the second strategy.

The optimizer can use join reordering, pushdown and access-path selection together.

Writing the tables in a different textual order does not reliably force a different physical join order.

## **5.2 Join elimination**

Consider:

```
SELECT o.order_id

FROM orders o

JOIN users u
    ON u.user_id = o.user_id;
```

Suppose the schema guarantees:

```
users.user_id is unique
orders.user_id is NOT NULL
Every orders.user_id references an existing users row
```

The join contributes:

- No additional projected columns.
- No filtering.
- No multiplicative effect.

The equivalent query is:

```
SELECT order_id
FROM orders;
```

The applicable constraints constitute a proof of equivalence.

## **5.3 Conditions required for eliminating a join**

| Condition                                  | Reason                              |
| ------------------------------------------ | ----------------------------------- |
| Unique parent key                          | Prevents duplicate multiplication   |
| Guaranteed matching parent                 | Prevents loss of child rows         |
| NOT NULL child key, or equivalent handling | Prevents unmatched NULL cases       |
| No required parent columns                 | Parent contributes no result values |
| No additional parent predicates            | Parent contributes no filtering     |
| Valid and enforced constraints             | Makes the proof reliable            |

If the foreign key is nullable, the inner join removes NULL child references.

A more appropriate rewrite may then require:

```
SELECT order_id
FROM orders
WHERE user_id IS NOT NULL;
```

Only when non-NULL references are guaranteed to match the parent.

## **5.4 LEFT JOIN elimination**

```
SELECT o.order_id

FROM orders o

LEFT JOIN users u
    ON u.user_id = o.user_id;
```

If `users.user_id` is unique and no user columns or additional predicates are needed, the left join can be eliminated logically.

Unlike the inner join case, every child row is retained whether or not it matches a parent.

Uniqueness still matters because multiple parent matches would multiply child records.

## **5.5 Cross-engine optimizer behavior**

SQL Server can eliminate certain joins using trusted constraints and other applicable information.

Inspect trusted foreign keys:

```
SELECT
    name,
    is_disabled,
    is_not_trusted

FROM sys.foreign_keys

WHERE parent_object_id =
      OBJECT_ID('dbo.orders');
```

PostgreSQL can remove certain redundant outer joins, among other simplifications. Do not assume that every logically redundant foreign-key inner join is automatically eliminated.

MySQL also performs applicable join simplifications, but a declared foreign key does not guarantee the same elimination behavior as SQL Server.

The important distinction is:

**A transformation can be mathematically valid even if a particular optimizer does not implement or select it.**

# **6. Semi joins and EXISTS**

A semi join answers an existence question without multiplying the left-side population by the number of matching right-side records.

This makes it one of the most important transformations for eliminating unnecessary joins and DISTINCT operations.

## **6.1 Inner join versus semi join**

Suppose:

**Users**

| user_id | name  |
| ------- | ----- |
| 1       | Alice |
| 2       | Bob   |
| 3       | Carol |

**Orders**

| order_id | user_id |
| -------- | ------- |
| 101      | 1       |
| 102      | 1       |
| 103      | 1       |
| 104      | 2       |

Business requirement:

> Return users who have placed at least one order.

A conventional inner join:

```
SELECT u.user_id, u.name
FROM users u

JOIN orders o
    ON o.user_id = u.user_id;
```

Produces:

```
1 Alice
1 Alice
1 Alice
2 Bob
```

But the business requirement is about existence, not order multiplicity.

## **6.2 The EXISTS rewrite**

```
SELECT u.user_id, u.name

FROM users u

WHERE EXISTS
(
    SELECT 1

    FROM orders o

    WHERE o.user_id = u.user_id
);
```

Produces:

```
1 Alice
2 Bob
```

A semi join preserves each qualifying occurrence from the left input once, regardless of the number of matching right-side rows.

If the left input itself contains duplicates, a semi join does not automatically deduplicate them.

## **6.3 Relational algebra**

\\[ U\ltimes O \\]

Under set semantics, a semi join can be understood as projecting the left-side attributes of an inner join.

Under SQL bag semantics, ordinary projection is insufficient because it preserves the join-generated duplicates.

EXISTS directly expresses the required existence condition.

## **6.4 SQL Server execution plan**

```
SELECT u.user_id

FROM dbo.users u

WHERE EXISTS
(
    SELECT 1
    FROM dbo.orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

Potential plan:

```
Nested Loops
  Logical Operation: Left Semi Join

  ├─ Index Scan on users

  └─ Index Seek on orders
       Seek:
         user_id = outer.user_id
         status = completed
```

Another possible implementation:

```
Hash Match (Left Semi Join)
 ├─ users access
 └─ orders access
```

The existence requirement can be implemented through different physical algorithms.

A Nested Loop semi join can stop searching an inner input after the first qualifying match. A hash-based implementation may first process a large build input.

Do not assume that EXISTS always means exactly one physical row read.

## **6.5 PostgreSQL execution plan**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT u.user_id

FROM users u

WHERE EXISTS
(
    SELECT 1
    FROM orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

Possible plan:

```
Hash Semi Join
  Hash Cond: (u.user_id = o.user_id)

  -> Seq Scan on users

  -> Hash
       -> Seq Scan on orders
            Filter: (status = 'completed')
```

An indexed Nested Loop Semi Join is another possible choice.

## **6.6 MySQL semi-join strategies**

MySQL can transform eligible IN and EXISTS predicates into semi-join strategies.

| Strategy          | General purpose                                                     |
| ----------------- | ------------------------------------------------------------------- |
| FirstMatch        | Stop after establishing a suitable match                            |
| Duplicate Weedout | Remove duplicate combinations using applicable temporary structures |
| LooseScan         | Exploit eligible index grouping to avoid repeated matches           |
| Materialization   | Materialize an appropriate subquery result                          |
| Table pullout     | Integrate eligible subquery tables into the join structure          |

The MySQL optimizer selects among applicable alternatives according to query eligibility and cost.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Inspect:

```
EXPLAIN FORMAT=TREE
SELECT u.user_id
FROM users u

WHERE EXISTS
(
    SELECT 1
    FROM orders o
    WHERE o.user_id = u.user_id
);
```

Also:

```
EXPLAIN FORMAT=JSON
SELECT u.user_id
FROM users u

WHERE EXISTS
(
    SELECT 1
    FROM orders o
    WHERE o.user_id = u.user_id
);
```

## **6.7 COUNT greater than zero anti-pattern**

Original:

```
SELECT u.user_id

FROM users u

WHERE
(
    SELECT COUNT(*)

    FROM orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
) > 0;
```

Rewrite:

```
SELECT u.user_id

FROM users u

WHERE EXISTS
(
    SELECT 1
    FROM orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

The original asks for a count and then tests whether it is positive.

The alternative asks directly whether a qualifying record exists.

An optimizer may transform some count-based forms, but explicitly expressing existence makes the intended relational operation clear.

If each qualifying user has 40 matching orders, an existence-based implementation may avoid processing all 40 matches.

# **7. Anti joins, NOT EXISTS and NULL semantics**

An anti join returns records from one input for which no qualifying record exists in another input.

Common enterprise examples include:

| Workload       | Anti-join requirement                                   |
| -------------- | ------------------------------------------------------- |
| Payments       | Find payments without settlement confirmation           |
| Reconciliation | Find internal transactions absent from provider records |
| E-commerce     | Find customers without completed orders                 |
| Inventory      | Find products without current stock records             |
| Audit          | Find required documents that have not been submitted    |

## **7.1 NOT EXISTS**

```
SELECT u.user_id

FROM users u

WHERE NOT EXISTS
(
    SELECT 1
    FROM orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

Relationally:

\\[ U\triangleright O \\]

Where the anti join retains left-side occurrences with no qualifying match.

## **7.2 The NOT IN trap**

Consider:

```
SELECT user_id
FROM users

WHERE user_id NOT IN
(
    SELECT user_id
    FROM orders
);
```

Suppose the subquery produces:

```
1
2
NULL
```

For user 3:

```
3 <> 1       TRUE
3 <> 2       TRUE
3 <> NULL    UNKNOWN
```

Combining these conditions using AND produces UNKNOWN.

The WHERE clause discards the record.

Consequently, one NULL in the right-side population can prevent otherwise unmatched non-NULL values from being returned.

This behavior follows SQL's three-valued logic.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **7.3 Interactive NULL-semantics simulator**

### **NOT EXISTS versus NOT IN**

NOT EXISTSNOT IN

Include a NULL in the right-side subquery

Left input: 1, 2, 3, 4, NULL. Right input: 1, 2, NULL.

| Left value | Predicate result | WHERE outcome |
| ---------- | ---------------- | ------------- |
| 1          | FALSE            | Excluded      |
| 2          | FALSE            | Excluded      |
| 3          | TRUE             | Retained      |
| 4          | TRUE             | Retained      |
| NULL       | TRUE             | Retained      |

Uses ordinary equality correlation for NOT EXISTS. A NULL left key has no ordinary equality match, so NOT EXISTS retains it in this example.

## **7.4 LEFT JOIN IS NULL rewrite**

```
SELECT u.user_id

FROM users u

LEFT JOIN orders o
    ON o.user_id = u.user_id
   AND o.status = 'completed'

WHERE o.order_id IS NULL;
```

This can express an anti join when the tested right-side column is guaranteed non-NULL for matched records.

Here, `order_id` is assumed to be a nonnullable primary key.

Do not test an unrelated nullable attribute:

```
WHERE o.shipped_at IS NULL
```

That could retain genuinely matched orders with an unknown shipment timestamp.

## **7.5 Cross-engine plan comparison**

| Engine     | Potential physical evidence                                                    |
| ---------- | ------------------------------------------------------------------------------ |
| SQL Server | Left Anti Semi Join implemented through Nested Loops, Hash Match or Merge Join |
| PostgreSQL | Hash Anti Join, Nested Loop Anti Join or Merge Anti Join                       |
| MySQL      | Eligible antijoin transformation or applicable subquery strategy               |

NULL-related semantics can restrict anti-join transformations, especially for `NOT IN`.

For an ordinary "find records with no matching related row" requirement, `NOT EXISTS` is generally the clearest expression.

# **8. Correlated subqueries and decorrelation**

A correlated subquery refers to one or more values from an outer query.

## **8.1 Example**

```
SELECT
    u.user_id,

    (
        SELECT SUM(o.total_amount)
        FROM orders o

        WHERE o.user_id = u.user_id
          AND o.status = 'completed'

    ) AS completed_total

FROM users u

WHERE u.country_code = 'SG';
```

The inner computation depends on the current outer user ID.

A naive implementation could execute the aggregate once per qualifying outer user.

## **8.2 Parameterized execution**

This can be efficient for a small outer population with a highly selective supporting index.

But it can become expensive when executed hundreds of thousands of times.

## **8.3 Calculate repeated execution cost**

Suppose:

```
Outer users: 150,000
Inner average execution time: 0.037 ms
```

Modeled cumulative inner execution time:

\\[ 150000\times0.037=5550\text{ ms} \\]

Approximately 5.55 seconds.

This excludes outer processing and other operators.

If the inner computation requires 10 page accesses per invocation:

\\[ 150000\times10=1,500,000 \\]

That is 1.5 million modeled logical page accesses.

## **8.4 Decorrelation through preaggregation**

An alternative:

```
WITH order_totals AS
(
    SELECT
        user_id,
        SUM(total_amount) AS completed_total

    FROM orders

    WHERE status = 'completed'

    GROUP BY user_id
)
SELECT
    u.user_id,
    ot.completed_total

FROM users u

LEFT JOIN order_totals ot
    ON ot.user_id = u.user_id

WHERE u.country_code = 'SG';
```

The rewritten query can compute totals by user and then join the result to the required user population.

\#chatgpt-mermaid-\_r_cq9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cq9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cq9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cq9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cq9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cq9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cq9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cq9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cq9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cq9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cq9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cq9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cq9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cq9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cq9\_ p{margin:0;}#chatgpt-mermaid-\_r_cq9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cq9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cq9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cq9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cq9\_ .label text,#chatgpt-mermaid-\_r_cq9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cq9\_ .node rect,#chatgpt-mermaid-\_r_cq9\_ .node circle,#chatgpt-mermaid-\_r_cq9\_ .node ellipse,#chatgpt-mermaid-\_r_cq9\_ .node polygon,#chatgpt-mermaid-\_r_cq9\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cq9\_ .rough-node .label text,#chatgpt-mermaid-\_r_cq9\_ .node .label text,#chatgpt-mermaid-\_r_cq9\_ .image-shape .label,#chatgpt-mermaid-\_r_cq9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cq9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cq9\_ .rough-node .label,#chatgpt-mermaid-\_r_cq9\_ .node .label,#chatgpt-mermaid-\_r_cq9\_ .image-shape .label,#chatgpt-mermaid-\_r_cq9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cq9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cq9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cq9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cq9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cq9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cq9\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_cq9\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_cq9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_cq9\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_cq9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cq9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cq9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cq9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cq9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cq9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cq9\_ .icon-shape,#chatgpt-mermaid-\_r_cq9\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_cq9\_ .icon-shape p,#chatgpt-mermaid-\_r_cq9\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_cq9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cq9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_cq9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cq9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cq9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cq9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cq9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cq9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cq9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cq9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cq9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cq9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cq9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cq9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cq9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cq9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cq9\_ .node rect,#chatgpt-mermaid-\_r_cq9\_ .node circle,#chatgpt-mermaid-\_r_cq9\_ .node ellipse,#chatgpt-mermaid-\_r_cq9\_ .node polygon,#chatgpt-mermaid-\_r_cq9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cq9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cq9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cq9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cq9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cq9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Eligible order recordsAggregate by user_idOne summary per userEligible usersLeft joinFinal result

The LEFT JOIN preserves users with no qualifying orders.

For `SUM`, the missing group becomes NULL, matching the original scalar aggregate's empty-input behavior.

## **8.5 COUNT requires different handling**

Original:

```
SELECT
    u.user_id,

    (
        SELECT COUNT(*)
        FROM orders o
        WHERE o.user_id = u.user_id
    ) AS order_count

FROM users u;
```

Rewritten:

```
WITH order_counts AS
(
    SELECT
        user_id,
        COUNT(*) AS order_count

    FROM orders
    GROUP BY user_id
)
SELECT
    u.user_id,
    COALESCE(oc.order_count, 0) AS order_count

FROM users u

LEFT JOIN order_counts oc
    ON oc.user_id = u.user_id;
```

Why is `COALESCE` necessary?

A scalar `COUNT(*)` over no matching records returns zero.

A left join to an absent grouped summary produces NULL.

Without COALESCE, the rewrite changes the result.

In SQL Server, consider `COUNT_BIG` when the possible count exceeds the INT range.

## **8.6 Restrict preaggregation to relevant keys**

Preaggregating all 50 million orders can be more expensive than performing ten targeted lookups.

Instead, preaggregate only the relevant user population:

```
WITH eligible_users AS
(
    SELECT user_id
    FROM users
    WHERE country_code = 'SG'
),
order_totals AS
(
    SELECT
        o.user_id,
        SUM(o.total_amount) AS completed_total

    FROM orders o

    JOIN eligible_users u
        ON u.user_id = o.user_id

    WHERE o.status = 'completed'

    GROUP BY o.user_id
)
SELECT
    u.user_id,
    ot.completed_total

FROM eligible_users u

LEFT JOIN order_totals ot
    ON ot.user_id = u.user_id;
```

Assume eligible_users contains at most one row per user ID.

The optimizer is now presented with an explicitly restricted aggregation domain.

## **8.7 Cross-engine behavior**

| Engine     | Important investigation                                                                               |
| ---------- | ----------------------------------------------------------------------------------------------------- |
| SQL Server | Whether scalar or correlated expressions became joins, aggregates, Apply operations or spools         |
| PostgreSQL | SubPlan, InitPlan, actual loops, parameterized scans and Memoize                                      |
| MySQL      | Dependent subquery execution, materialization and eligible scalar-subquery-to-derived transformations |

MySQL supports applicable correlated scalar-subquery transformations when `subquery_to_derived` is enabled and the necessary conditions are met.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Inspect actual execution rather than assuming that every correlated subquery remains correlated after optimization.

## **8.8 Decorrelation break-even calculator**

### **Correlated lookup versus bulk preaggregation**

Outer records

**150,000**

Average inner cost per record

**0.037 ms**

Bulk aggregation and join cost

**1200 ms**

Repeated execution

# **5550.0 ms**

Bulk strategy

# **1,200 ms**

**Modeled break-even: 32,432 outer records**

Simplified serial additive-cost model. Real execution involves cache reuse, parallelism, index selectivity, aggregation memory and optimizer transformations.

The conclusion is not that correlated subqueries are always bad.

The correct question is whether repeated targeted execution or bulk relational processing is more economical for the actual population.

# **9. Scalar subqueries**

A scalar subquery is expected to produce a single column and at most one row.

## **9.1 Cardinality behavior**

| Subquery result | Scalar behavior   |
| --------------- | ----------------- |
| Zero rows       | NULL              |
| One row         | Return its value  |
| Multiple rows   | Cardinality error |

Consider:

```
SELECT
    o.order_id,

    (
        SELECT u.email

        FROM users u

        WHERE u.user_id = o.user_id

    ) AS customer_email

FROM orders o;
```

Assuming `users.user_id` is unique, this can be rewritten as:

```
SELECT
    o.order_id,
    u.email AS customer_email

FROM orders o

LEFT JOIN users u
    ON u.user_id = o.user_id;
```

The LEFT JOIN preserves orders without a matching user.

If the schema also guarantees a matching parent, an inner join may be equivalent.

## **9.2 Why uniqueness is essential**

Suppose the subquery joins on a nonunique attribute.

```
SELECT
    o.order_id,

    (
        SELECT u.email
        FROM users u
        WHERE u.country_code = o.country_code
    ) AS email

FROM orders o;
```

If multiple users match, the scalar subquery raises an error.

Replacing it with a conventional join silently produces multiple records instead.

That is not an equivalent rewrite.

## **9.3 SQL Server Assert operator**

When the optimizer cannot prove that a scalar subquery produces at most one record, SQL Server can introduce an Assert operator with applicable cardinality-checking logic.

Illustrative shape:

```
Nested Loops
 ├─ Outer table access
 └─ Assert
      └─ Stream Aggregate
           └─ Inner access
```

The Assert protects the scalar subquery's required semantics.

A suitable unique constraint may allow the optimizer to remove that check and consider additional physical alternatives.

Do not add a unique index solely to eliminate an Assert unless uniqueness is actually a valid business invariant.

## **9.4 PostgreSQL InitPlan versus SubPlan**

An uncorrelated scalar subquery:

```
SELECT order_id, total_amount

FROM orders

WHERE total_amount >
(
    SELECT AVG(total_amount)
    FROM orders
);
```

May produce an `InitPlan` evaluated to obtain a value reused by the main plan.

A correlated scalar subquery may appear as a `SubPlan` with multiple actual executions.

Inspect:

```
loops
actual rows
Buffers
Actual execution time
```

The distinction is whether the result is independent of the current outer record.

## **9.5 Unsafe TOP 1 or LIMIT 1 repairs**

Developers sometimes fix a multiple-row scalar-subquery error by adding:

```
LIMIT 1
```

Or:

```
TOP (1)
```

This suppresses the error but changes the semantics from "the relationship must contain at most one record" to "choose one record."

Without deterministic ORDER BY, the selected record is not reliably defined.

If the requirement genuinely means the latest related record, make that explicit:

```
ORDER BY created_at DESC, order_id DESC
LIMIT 1
```

The correct rewrite depends on the business relationship, not merely the need to eliminate an error.

# **10. APPLY and LATERAL**

APPLY and LATERAL express parameterized relational access.

Unlike an ordinary scalar subquery, the dependent input can return multiple columns and multiple records.

## **10.1 SQL Server CROSS APPLY**

Business requirement:

> Retrieve the latest order for every eligible customer.

```
SELECT
    u.user_id,
    recent.order_id,
    recent.created_at,
    recent.total_amount

FROM dbo.users u

CROSS APPLY
(
    SELECT TOP (1)
        o.order_id,
        o.created_at,
        o.total_amount

    FROM dbo.orders o

    WHERE o.user_id = u.user_id

    ORDER BY
        o.created_at DESC,
        o.order_id DESC

) recent

WHERE u.country_code = 'SG';
```

Customers without orders are excluded.

To retain them:

```
OUTER APPLY
```

## **10.2 PostgreSQL LATERAL**

```
SELECT
    u.user_id,
    recent.order_id,
    recent.created_at,
    recent.total_amount

FROM users u

LEFT JOIN LATERAL
(
    SELECT
        o.order_id,
        o.created_at,
        o.total_amount

    FROM orders o

    WHERE o.user_id = u.user_id

    ORDER BY
        o.created_at DESC,
        o.order_id DESC

    LIMIT 1

) recent ON TRUE

WHERE u.country_code = 'SG';
```

An inner-style alternative is `CROSS JOIN LATERAL`.

## **10.3 MySQL 8.4 LATERAL**

```
SELECT
    u.user_id,
    recent.order_id,
    recent.created_at,
    recent.total_amount

FROM users u

LEFT JOIN LATERAL
(
    SELECT
        o.order_id,
        o.created_at,
        o.total_amount

    FROM orders o

    WHERE o.user_id = u.user_id

    ORDER BY
        o.created_at DESC,
        o.order_id DESC

    LIMIT 1

) recent ON TRUE

WHERE u.country_code = 'SG';
```

LATERAL permits the derived input to reference applicable preceding FROM items.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **10.4 Cross-engine semantic mapping**

| Requirement                             | SQL Server  | PostgreSQL / MySQL                                  |
| --------------------------------------- | ----------- | --------------------------------------------------- |
| Dependent input; omit empty matches     | CROSS APPLY | CROSS JOIN LATERAL or applicable inner lateral join |
| Dependent input; preserve empty matches | OUTER APPLY | LEFT JOIN LATERAL ... ON TRUE                       |
| Latest one record                       | TOP (1)     | LIMIT 1                                             |
| Latest N records                        | TOP (N)     | LIMIT N                                             |

## **10.5 Internal execution diagram**

Supporting index for SQL Server and PostgreSQL:

```
CREATE INDEX ix_orders_latest

ON orders
(
    user_id,
    created_at DESC,
    order_id DESC
)

INCLUDE(total_amount);
```

MySQL:

```
CREATE INDEX ix_orders_latest

ON orders
(
    user_id,
    created_at DESC,
    order_id DESC,
    total_amount
);
```

## **10.6 When APPLY or LATERAL is preferable**

Suppose:

```
Eligible outer users: 100
Average historical orders per user: 10,000
Required orders per user: 1
```

An efficient ordered parameterized access path may retrieve roughly 100 qualifying leaf entries plus navigation.

A global ranking strategy could process one million historical order records for those users.

Conversely, when nearly all users are required and the inner relation can be scanned efficiently, a bulk window or aggregation strategy might outperform millions of repeated index navigations.

We will compare these strategies explicitly in Section 20.

# **11. CTEs, materialization and temporary tables**

In Lesson 06, we examined Spool, Materialize and Memoize operators.

Now we will apply those mechanisms to query-rewriting decisions.

## **11.1 A CTE is not necessarily a temporary table**

Consider:

```
WITH eligible_orders AS
(
    SELECT
        order_id,
        user_id,
        total_amount

    FROM orders

    WHERE status = 'completed'
      AND created_at >= '2026-09-06'
)
SELECT *
FROM eligible_orders
WHERE user_id = 1001;
```

There are two broad implementation possibilities.

**Merged or inlined**

Original CTE definition

Combine outer predicates

Optimize combined access

Return required rows

May avoid constructing an independent intermediate result.

**Materialized**

Evaluate CTE definition

Store intermediate result

Scan stored result

Apply remaining predicates

May enable reuse, but can introduce additional storage and processing.

## **11.2 SQL Server CTE behavior**

An ordinary SQL Server CTE is a named relational expression within a statement.

It does not inherently establish a separately materialized result.

Multiple references may lead to repeated computation, although the optimizer can introduce applicable Spool operators or other transformations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Consider:

```
WITH order_summary AS
(
    SELECT
        user_id,
        SUM(total_amount) AS total

    FROM dbo.orders

    GROUP BY user_id
)
SELECT
    a.user_id,
    a.total,
    b.total

FROM order_summary a

JOIN order_summary b
    ON b.user_id = a.user_id + 1;
```

Do not assume the expensive aggregation executes exactly once merely because it is defined once in the SQL text.

Inspect the actual plan.

## **11.3 PostgreSQL MATERIALIZED and NOT MATERIALIZED**

PostgreSQL can fold eligible side-effect-free CTEs into the parent query.

A nonrecursive CTE with no volatile functions is normally eligible for folding when referenced once. Multiple references ordinarily favor materialization.

You can influence this decision.

```
WITH eligible_orders AS MATERIALIZED
(
    SELECT
        order_id,
        user_id,
        total_amount

    FROM orders

    WHERE status = 'completed'
)
SELECT *
FROM eligible_orders

WHERE user_id = 1001;
```

Potential plan:

```
CTE Scan on eligible_orders
  Filter: (user_id = 1001)

  CTE eligible_orders
    -> Seq Scan on orders
         Filter: (status = 'completed')
```

Alternative:

```
WITH eligible_orders AS NOT MATERIALIZED
(
    SELECT
        order_id,
        user_id,
        total_amount

    FROM orders

    WHERE status = 'completed'
)
SELECT *
FROM eligible_orders

WHERE user_id = 1001;
```

Potential plan:

```
Index Scan on orders

  Index Cond:
    ((user_id = 1001)
     AND (status = 'completed'))
```

The nonmaterialized form can enable joint optimization and targeted access.

The materialized form may be preferable when expensive shared computation would otherwise be repeated.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **11.4 MySQL CTE and derived-table optimization**

MySQL supports merging and materializing applicable CTEs and derived tables.

Certain operations, such as aggregation, DISTINCT and LIMIT, can prevent merging.

Materialization can be deferred until needed, and MySQL may create applicable internal indexes on materialized results to improve subsequent access.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Inspect:

```
EXPLAIN FORMAT=JSON
WITH order_summary AS
(
    SELECT
        user_id,
        SUM(total_amount) AS total

    FROM orders

    GROUP BY user_id
)
SELECT *
FROM order_summary
WHERE user_id = 1001;
```

Investigate:

```
Materialized derived input
Pushed conditions
Temporary-table processing
Rows examined
Actual iterator loops
```

Do not assume that every derived table is an optimization barrier.

## **11.5 When an explicit temporary table helps**

Suppose a complex query filters 5 million users down to 150,000.

The original optimizer estimates only 300 qualifying users.

This cardinality error propagates into subsequent joins, join selection and workspace sizing.

An explicit intermediate table may establish a new compilation boundary with better statistical information.

### **SQL Server**

```
SELECT user_id

INTO #eligible_users

FROM dbo.users

WHERE country_code IN ('SG', 'MY')
  AND tier IN ('premium', 'enterprise');
```

```
CREATE UNIQUE CLUSTERED INDEX
    IX_eligible_users

ON #eligible_users(user_id);
```

```
SELECT
    o.order_id,
    o.user_id,
    o.total_amount

FROM dbo.orders o

JOIN #eligible_users u
    ON u.user_id = o.user_id

WHERE o.status = 'completed'
  AND o.created_at >= '20260906';
```

SQL Server can use applicable temporary-table statistics and compilation behavior to optimize the second phase.

### **PostgreSQL**

```
CREATE TEMP TABLE eligible_users AS

SELECT user_id

FROM users

WHERE country_code IN ('SG', 'MY')
  AND tier IN ('premium', 'enterprise');
```

```
CREATE UNIQUE INDEX
    ix_eligible_users

ON eligible_users(user_id);
```

```
ANALYZE eligible_users;
```

```
SELECT
    o.order_id,
    o.user_id,
    o.total_amount

FROM orders o

JOIN eligible_users u
    ON u.user_id = o.user_id

WHERE o.status = 'completed'
  AND o.created_at >= DATE '2026-09-06';
```

Explicit ANALYZE is important because ordinary autovacuum workers do not maintain another session's temporary tables.

### **MySQL**

```
CREATE TEMPORARY TABLE eligible_users
(
    user_id BIGINT NOT NULL PRIMARY KEY
)
ENGINE = InnoDB;
```

```
INSERT INTO eligible_users(user_id)

SELECT user_id

FROM users

WHERE country_code IN ('SG', 'MY')
  AND tier IN ('premium', 'enterprise');
```

```
SELECT
    o.order_id,
    o.user_id,
    o.total_amount

FROM orders o

JOIN eligible_users u
    ON u.user_id = o.user_id

WHERE o.status = 'completed'
  AND o.created_at >= '2026-09-06';
```

## **11.6 Materialization cost calculation**

Suppose a shared intermediate calculation costs 2,000 ms and is required four times.

Without reuse:

\\[ 4\times2000=8000\text{ ms} \\]

With materialization:

```
Initial computation:     2,000 ms
Materialization cost:      400 ms
Four reads at 150 ms:      600 ms
Total:                   3,000 ms
```

Modeled saving:

\\[ 8000-3000=5000\text{ ms} \\]

However, if each independent reference requires only a very small subset of the intermediate result, separately optimized selective accesses may be cheaper than materializing the complete population.

## **11.7 CTE versus temporary-table decision matrix**

| Requirement                                 | Candidate approach                          |
| ------------------------------------------- | ------------------------------------------- |
| Improve query readability                   | CTE                                         |
| Allow combined optimization                 | CTE or derived table                        |
| Reuse expensive intermediate data           | Materialization or explicit temporary table |
| Create intermediate indexes                 | Temporary table                             |
| Establish separate statistics               | Temporary table                             |
| Diagnose intermediate results               | Temporary table                             |
| Preserve single-statement snapshot behavior | Prefer single statement where suitable      |
| Reduce unnecessary temporary I/O            | Avoid unneeded materialization              |

Splitting one statement into several statements can change data-visibility behavior.

For financial reporting, use an appropriate isolation strategy to ensure that the phases observe a consistent business state.

# **12. Preaggregation before joins**

Preaggregation is one of the most powerful relational transformations for analytical workloads.

Instead of joining detailed records first and aggregating the expanded result afterward, aggregate at the earliest mathematically valid grain.

## **12.1 Example: customer order totals**

Original:

```
SELECT
    u.user_id,
    u.country_code,
    SUM(o.total_amount) AS total

FROM users u

JOIN orders o
    ON o.user_id = u.user_id

WHERE o.status = 'completed'

GROUP BY
    u.user_id,
    u.country_code;
```

Alternative:

```
WITH order_totals AS
(
    SELECT
        user_id,
        SUM(total_amount) AS total

    FROM orders

    WHERE status = 'completed'

    GROUP BY user_id
)
SELECT
    u.user_id,
    u.country_code,
    ot.total

FROM order_totals ot

JOIN users u
    ON u.user_id = ot.user_id;
```

Assuming one user record per user ID, these express the same aggregate result under appropriate numeric semantics.

The second form aggregates orders before retrieving user attributes.

## **12.2 Row-flow comparison**

Suppose:

```
Completed orders: 35 million
Users with completed orders: 4 million
```

### **Join population before and after preaggregation**

Join detailed orders

**35M rows**

Join user-level summaries

**4M rows**

8.75× fewer records entering the modeled user join. Both strategies still need to process the qualifying orders.

## **12.3 Algebraic interpretation**

Under a suitable many-to-one relationship:

\\[ \gamma\_{k,d;\operatorname{SUM}(x)}(F\bowtie D) \equiv \gamma\_{k;\operatorname{SUM}(x)}(F)\bowtie D \\]

Where:

- \\(F\\) is the detailed fact relation.
- \\(D\\) is the unique dimension relation.
- \\(k\\) is the shared key.
- \\(d\\) is a dimension attribute functionally dependent on that key.

This assumes the applicable join and grouping semantics are preserved.

## **12.4 When preaggregation is unsafe**

Suppose a user has orders belonging to multiple product categories.

Aggregating solely by user ID destroys the category-level detail.

A later join cannot reconstruct how the original total was distributed among categories.

The grouping key must retain every distinction needed by later joins, filters and output groups.

Think in terms of **data grain**:

| Relation       | Grain                     |
| -------------- | ------------------------- |
| orders         | One record per order      |
| order_items    | One record per order line |
| reviews        | One record per review     |
| order_totals   | One record per user       |
| product_sales  | One record per product    |
| category_sales | One record per category   |

Once information has been collapsed into a coarser grain, it cannot generally be reconstructed from the aggregate alone.

## **12.5 Aggregate decomposability**

Not every aggregate can be combined from partial results in the same way.

| Aggregate      | Mergeable partial state                                        |
| -------------- | -------------------------------------------------------------- |
| SUM            | Partial sums                                                   |
| COUNT          | Partial counts                                                 |
| MIN            | Partial minimums                                               |
| MAX            | Partial maximums                                               |
| AVG            | Sum and non-NULL count                                         |
| VARIANCE       | Suitable count, mean and variance state                        |
| COUNT DISTINCT | Exact value sets or another equivalent distinct representation |
| MEDIAN         | Generally requires additional distribution information         |
| Percentile     | Generally requires distribution or suitable summary state      |

This distinction becomes especially important in parallel execution, distributed databases, materialized views and financial summary tables.

# **13. Many-to-many fan-out**

Many-to-many expansion is a major source of both poor SQL performance and incorrect financial calculations.

## **13.1 A simple incorrect query**

Suppose a payment has:

```
Payment amount: $100
Events:           3
Fee records:      2
```

Query:

```
SELECT
    p.payment_id,
    SUM(p.amount) AS payment_total,
    SUM(f.fee_amount) AS total_fee

FROM payments p

JOIN payment_events e
    ON e.payment_id = p.payment_id

JOIN payment_fees f
    ON f.payment_id = p.payment_id

GROUP BY p.payment_id;
```

The join produces:

\\[ 3\times2=6\text{ records} \\]

The payment amount appears six times.

Instead of $100, the query reports $600.

Each fee record is also repeated once per matching event.

## **13.2 Internal fan-out diagram**

Neither the Nested Loop nor the Hash Join is necessarily defective.

The engine is correctly executing the requested relational operation.

The SQL describes the wrong aggregation grain.

## **13.3 Interactive many-to-many fan-out simulator**

### **Many-to-many join amplification**

Parent payments

**100,000**

Events per payment

**3**

Fee records per payment

**2**

Amount per payment

**$100**

Joined detail records

# **600,000**

Fan-out factor

# **6×**

Correct payment total

# **$10,000,000**

Inflated payment total

# **$60,000,000**

Assumes every parent has the specified number of child records and both relationships are joined as ordinary inner joins.

## **13.4 Correct the aggregation grain**

Aggregate each child relationship independently.

```
WITH event_summary AS
(
    SELECT
        payment_id,
        COUNT(*) AS event_count

    FROM payment_events

    GROUP BY payment_id
),
fee_summary AS
(
    SELECT
        payment_id,
        SUM(fee_amount) AS total_fee

    FROM payment_fees

    GROUP BY payment_id
)
SELECT
    p.payment_id,
    p.amount,

    COALESCE(e.event_count, 0) AS event_count,

    COALESCE(f.total_fee, 0) AS total_fee

FROM payments p

LEFT JOIN event_summary e
    ON e.payment_id = p.payment_id

LEFT JOIN fee_summary f
    ON f.payment_id = p.payment_id;
```

Each summary contains at most one row per payment.

The final join therefore preserves the intended payment grain.

\#chatgpt-mermaid-\_r_d3g\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_d3g\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d3g\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_d3g\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_d3g\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3g\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_d3g\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_d3g\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_d3g\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_d3g\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_d3g\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_d3g\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3g\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3g\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_d3g\_ p{margin:0;}#chatgpt-mermaid-\_r_d3g\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3g\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3g\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3g\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_d3g\_ .label text,#chatgpt-mermaid-\_r_d3g\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3g\_ .node rect,#chatgpt-mermaid-\_r_d3g\_ .node circle,#chatgpt-mermaid-\_r_d3g\_ .node ellipse,#chatgpt-mermaid-\_r_d3g\_ .node polygon,#chatgpt-mermaid-\_r_d3g\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_d3g\_ .rough-node .label text,#chatgpt-mermaid-\_r_d3g\_ .node .label text,#chatgpt-mermaid-\_r_d3g\_ .image-shape .label,#chatgpt-mermaid-\_r_d3g\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_d3g\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_d3g\_ .rough-node .label,#chatgpt-mermaid-\_r_d3g\_ .node .label,#chatgpt-mermaid-\_r_d3g\_ .image-shape .label,#chatgpt-mermaid-\_r_d3g\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_d3g\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_d3g\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3g\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3g\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_d3g\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_d3g\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_d3g\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_d3g\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_d3g\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_d3g\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_d3g\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3g\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3g\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_d3g\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_d3g\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_d3g\_ .icon-shape,#chatgpt-mermaid-\_r_d3g\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_d3g\_ .icon-shape p,#chatgpt-mermaid-\_r_d3g\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_d3g\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_d3g\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_d3g\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_d3g\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_d3g\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_d3g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_d3g\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_d3g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_d3g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3g\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_d3g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_d3g\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d3g\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_d3g\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_d3g\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_d3g\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_d3g\_ .node rect,#chatgpt-mermaid-\_r_d3g\_ .node circle,#chatgpt-mermaid-\_r_d3g\_ .node ellipse,#chatgpt-mermaid-\_r_d3g\_ .node polygon,#chatgpt-mermaid-\_r_d3g\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_d3g\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_d3g\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_d3g\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_d3g\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_d3g\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment eventsOne event summary perpaymentPayment feesOne fee summary perpaymentPaymentsJoin payment-levelsummariesOne result per payment

This is a business-corrected query, not an equivalent rewrite of the inflated original.

The LEFT JOIN and COALESCE choices also explicitly define how missing child populations are handled. If a NULL fee represents an unknown amount rather than zero, use the appropriate financial policy instead of automatically converting it to zero.

## **13.5 Detect fan-out in an execution plan**

Look for a sudden increase in actual rows after a join.

| Stage                          | Actual records |
| ------------------------------ | -------------- |
| Payments                       | 1M             |
| Payments joined to events      | 8M             |
| Previous result joined to fees | 32M            |
| Final aggregate                | 1M             |

The query returns one million records but processes 32 million before grouping.

Investigate:

- The intended grain before and after every join.
- Whether each relationship is one-to-one, one-to-many or many-to-many.
- Whether the final aggregate is applied to a multiplied measure.
- Whether a semi join or independently aggregated relation is more appropriate.

# **14. Mathematical aggregate factorization**

Sometimes an expanded join is logically intentional, and you need to preserve its exact aggregate semantics while reducing physical work.

This requires mathematical factorization rather than changing the business definition.

## **14.1 Join cardinality by key frequency**

Suppose relation \\(A\\) contains \\(a_k\\) records for key \\(k\\), and relation \\(B\\) contains \\(b_k\\) records for the same key.

For an ordinary equality inner join:

\\[ |A\bowtie B|=\sum_k a_kb_k \\]

NULL keys are excluded from the ordinary equality matches.

This is the same cardinality principle we studied in Lesson 04.

## **14.2 Factorizing a SUM**

Suppose:

**Sales**

| product_id | Revenue |
| ---------- | ------- |
| 100        | 10      |
| 100        | 20      |

**Reviews**

| product_id | Rating |
| ---------- | ------ |
| 100        | 5      |
| 100        | 4      |
| 100        | 3      |

Joining both relations produces:

| Revenue | Rating |
| ------- | ------ |
| 10      | 5      |
| 10      | 4      |
| 10      | 3      |
| 20      | 5      |
| 20      | 4      |
| 20      | 3      |

Original expanded SUM:

\\[ 10+10+10+20+20+20=90 \\]

Factorized SUM:

\\[ (10+20)\times3=90 \\]

More generally:

\\[ \sum\_{(a,b)\in A_k\bowtie B_k} x(a) = b_k\sum\_{a\in A_k}x(a) \\]

The factorization preserves the expanded mathematical result.

It does not establish that 90 is the correct business revenue.

## **14.3 Factorizing COUNT**

For an ordinary equality inner join:

\\[ \operatorname{COUNT}(\*)=a_kb_k \\]

For `COUNT(rating)`:

\\[ \operatorname{COUNT}(rating)=a_kn_k \\]

Where \\(n_k\\) is the number of non-NULL ratings in the matching review population.

COUNT(\*) and COUNT(column) are not interchangeable when NULL values exist.

## **14.4 Factorizing AVG**

The expanded average is:

\\[ \operatorname{AVG}(r) = \frac{\sum_k a_ks_k} {\sum_k a_kn_k} \\]

Where:

- \\(a_k\\) is the number of matching sales-item records for product \\(k\\).
- \\(s_k\\) is the sum of non-NULL ratings for product \\(k\\).
- \\(n_k\\) is the number of non-NULL ratings for product \\(k\\).

This is a sales-item-weighted review average.

It is not necessarily equal to the average of product averages or the ordinary average over all reviews in the category.

## **14.5 Why AVG of AVG is often wrong**

Consider:

| Product | Review count | Average rating |
| ------- | ------------ | -------------- |
| A       | 2            | 5.0            |
| B       | 100          | 4.0            |

Unweighted average of product averages:

\\[ (5+4)/2=4.5 \\]

Ordinary review-weighted average:

\\[ \frac{2\times5+100\times4}{102} =4.0196078 \\]

Both are legitimate metrics when explicitly defined.

They answer different questions.

## **14.6 Interactive weighted-average simulator**

### **Three different rating metrics**

**Product A**

Review count

**2**

Average rating

**5.0**

Sales-item count

**100**

**Product B**

Review count

**100**

Average rating

**4.0**

Sales-item count

**10**

Product-weighted average

# **4.5000**

Review-weighted average

# **4.0196**

Sales-item × review-weighted average

# **4.1667**

All three calculations use the same products but different weighting rules. Assumes ratings are non-NULL within the entered review counts.

## **14.7 SQL implementation of exact factorization**

```
WITH review_stats AS
(
    SELECT
        product_id,

        COUNT(*) AS review_count,

        COUNT(rating) AS rating_count,

        SUM(
            CAST(rating AS DECIMAL(20,6))
        ) AS rating_sum

    FROM reviews

    GROUP BY product_id
)
SELECT
    s.product_id,

    SUM(s.revenue * r.review_count)
        AS expanded_revenue,

    SUM(r.rating_sum)

        / NULLIF(SUM(r.rating_count), 0)
        AS expanded_avg_rating

FROM sales s

JOIN review_stats r
    ON r.product_id = s.product_id

GROUP BY s.product_id;
```

This performs one review-summary join per sales record rather than one join per sales-record/review pair.

For SQL Server, use suitable `COUNT_BIG` expressions for potentially large populations.

Always select explicit decimal precision and scale compatible with the maximum expected sums and multiplication results.

Floating-point aggregation and intermediate decimal rounding can also prevent bit-for-bit equivalence even when the underlying real-number mathematics is equivalent.

## **14.8 Why factorization improves multiple resources**

Suppose:

```
Original joined records: 72M
Factorized joined records: 1.8M
```

The factorized result entering downstream operators is 40 times smaller.

Potential benefits:

| Resource           | Reason                                          |
| ------------------ | ----------------------------------------------- |
| CPU                | Fewer join-result records and aggregate updates |
| Memory             | Smaller downstream sort/hash populations        |
| Disk               | Reduced spill pressure                          |
| Parallel execution | Less exchange traffic                           |
| Storage access     | Fewer repeated review lookups                   |
| Concurrency        | Shorter resource occupancy                      |

The review aggregation itself still has a cost.

The improvement depends on whether its cost is lower than the eliminated repeated expansion.

# **15. DISTINCT anti-patterns**

DISTINCT is a valid relational operator.

The problem arises when it is used to hide an incorrect join relationship.

## **15.1 JOIN followed by DISTINCT**

```
SELECT DISTINCT
    u.user_id

FROM users u

JOIN orders o
    ON o.user_id = u.user_id

WHERE o.status = 'completed';
```

Possible physical plan:

```
Hash Aggregate / Sort + Unique
             |
Join users and orders
             |
Millions of detailed matching records
```

The SQL requests the detailed join and then removes duplicate user IDs.

An optimizer may recognize and simplify applicable forms, but do not depend on that automatically happening.

Alternative:

```
SELECT u.user_id

FROM users u

WHERE EXISTS
(
    SELECT 1
    FROM orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

If `users.user_id` is unique, the queries produce equivalent user-ID results.

## **15.2 DISTINCT cannot repair incorrect SUM**

Suppose:

| Payment ID | Amount |
| ---------- | ------ |
| 101        | 100    |
| 102        | 100    |

Correct sum:

\\[ 100+100=200 \\]

An attempted duplicate fix:

```
SUM(DISTINCT amount)
```

Produces:

\\[ 100 \\]

Because it deduplicates the amount value, not the payment identity.

This is particularly dangerous in financial systems where many legitimate transactions have identical monetary amounts.

## **15.3 Deduplicate at the correct business grain**

If a source genuinely contains repeated observations of the same payment, establish a deterministic rule for selecting its authoritative record.

For example:

```
WITH ranked AS
(
    SELECT
        payment_id,
        amount,
        event_version,

        ROW_NUMBER() OVER
        (
            PARTITION BY payment_id

            ORDER BY
                event_version DESC,
                event_id DESC

        ) AS rn

    FROM payment_observations
)
SELECT SUM(amount)

FROM ranked

WHERE rn = 1;
```

This is appropriate only if the business contract establishes that the latest version is authoritative.

Do not arbitrarily select a row simply to eliminate duplicates.

## **15.4 DISTINCT performance evidence**

| Engine     | Common physical implementation                                        |
| ---------- | --------------------------------------------------------------------- |
| SQL Server | Stream Aggregate, Hash Match Aggregate or Sort with duplicate removal |
| PostgreSQL | Unique or HashAggregate                                               |
| MySQL      | Applicable grouping, temporary-table or index-based deduplication     |

Inspect memory usage, row counts, temporary storage and whether an upstream relational transformation can remove the need for deduplication.

# **16. UNION versus UNION ALL**

## **16.1 Semantic difference**

Suppose query A returns:

```
1, 2, 2
```

Query B returns:

```
2, 3
```

| Operation | Result multiplicities |
| --------- | --------------------- |
| UNION ALL | 1, 2, 2, 2, 3         |
| UNION     | 1, 2, 3               |

UNION ALL concatenates result populations.

UNION additionally removes duplicate output rows.

## **16.2 Physical execution architecture**

**UNION ALL**

Input A

Input B

Concatenate

Return all occurrences

**UNION**

Input A

Input B

Concatenate

Deduplicate

Return unique rows

The deduplication step can require additional sorting, hashing and workspace.

UNION ALL is not inherently guaranteed to stream without any buffering; other operators can still introduce materialization.

## **16.3 Safe UNION ALL transformation**

```
SELECT order_id, created_at
FROM orders

WHERE created_at >= '2026-01-01'
  AND created_at <  '2026-07-01'

UNION ALL

SELECT order_id, created_at
FROM orders

WHERE created_at >= '2026-07-01'
  AND created_at <  '2027-01-01';
```

If `order_id` is unique and included in the output, these branches cannot produce duplicate result rows within or across the two date intervals.

In that situation, replacing UNION with UNION ALL preserves multiplicities.

But disjoint source predicates alone are not sufficient if the output projection can create duplicates.

For example:

```
SELECT user_id FROM orders
WHERE created_at < '2026-07-01'

UNION

SELECT user_id FROM orders
WHERE created_at >= '2026-07-01';
```

The same user can appear in both intervals and multiple times within either interval.

Changing UNION to UNION ALL changes the result.

## **16.4 Execution-plan comparison**

| Engine     | UNION ALL evidence                         | UNION evidence                                                    |
| ---------- | ------------------------------------------ | ----------------------------------------------------------------- |
| SQL Server | Concatenation                              | Concatenation plus aggregate/sort, or another distinct union plan |
| PostgreSQL | Append                                     | Append plus Unique or HashAggregate                               |
| MySQL      | Applicable concatenation/append processing | Union materialization or duplicate elimination                    |

Always check whether duplicate elimination is part of the business requirement before removing it.

# **17. OR predicate decomposition**

An OR condition can combine predicates that favor different indexes.

## **17.1 Original query**

```
SELECT
    order_id,
    user_id,
    status

FROM orders

WHERE user_id = 1001
   OR status = 'pending';
```

The optimizer may choose:

```
Table scan with OR filter
```

Or combine indexes using the mechanisms from Lesson 14.

Potential alternatives include PostgreSQL BitmapOr, SQL Server index union and MySQL Index Merge.

## **17.2 Unsafe UNION ALL rewrite**

```
SELECT order_id, user_id, status
FROM orders
WHERE user_id = 1001

UNION ALL

SELECT order_id, user_id, status
FROM orders
WHERE status = 'pending';
```

A pending order belonging to user 1001 appears twice.

The original OR predicate returns each qualifying source occurrence once.

## **17.3 Safe disjoint-branch rewrite**

Assuming `user_id` is NOT NULL:

```
SELECT order_id, user_id, status
FROM orders
WHERE user_id = 1001

UNION ALL

SELECT order_id, user_id, status
FROM orders

WHERE status = 'pending'
  AND user_id <> 1001;
```

If `user_id` can be NULL, preserve those records explicitly:

```
WHERE status = 'pending'

  AND
  (
      user_id <> 1001
      OR user_id IS NULL
  )
```

The general principle is:

\\[ P\lor Q = P\cup(Q\land P\text{ is not TRUE}) \\]

The branches are constructed so that the second excludes records already returned by the first.

## **17.4 Internal set diagram**

## **17.5 Cost example**

Suppose:

```
Complete table:       50M rows
Predicate P matches:  100,000
Predicate Q matches:   20,000
Overlap:                1,000
```

Original qualifying population:

\\[ 100000+20000-1000=119000 \\]

An appropriate two-index decomposition may access approximately 120,000 candidate entries and emit 119,000 records.

But if Q qualifies 90% of the table, a complete scan might still be cheaper.

OR decomposition is a candidate strategy, not a universal improvement.

# **18. Conditional aggregation**

Conditional aggregation can combine multiple related aggregate calculations into one relational access.

## **18.1 Repeated scans**

Suppose a dashboard needs:

```
Completed orders
Pending orders
Cancelled orders
Completed revenue
```

An application might issue four separate queries.

Alternative:

```
SELECT
    COUNT(*) AS total_orders,

    SUM(
        CASE WHEN status = 'completed'
             THEN 1 ELSE 0 END
    ) AS completed_count,

    SUM(
        CASE WHEN status = 'pending'
             THEN 1 ELSE 0 END
    ) AS pending_count,

    SUM(
        CASE WHEN status = 'cancelled'
             THEN 1 ELSE 0 END
    ) AS cancelled_count,

    SUM(
        CASE WHEN status = 'completed'
             THEN total_amount END
    ) AS completed_revenue

FROM orders

WHERE created_at >= '2026-12-01'
  AND created_at <  '2027-01-01';
```

This syntax works across the three engines.

For SQL Server, cast the CASE count increments to BIGINT if the aggregate may exceed the INT range.

## **18.2 PostgreSQL FILTER clause**

PostgreSQL supports:

```
SELECT
    COUNT(*) AS total_orders,

    COUNT(*) FILTER
    (
        WHERE status = 'completed'
    ) AS completed_count,

    COUNT(*) FILTER
    (
        WHERE status = 'pending'
    ) AS pending_count,

    SUM(total_amount) FILTER
    (
        WHERE status = 'completed'
    ) AS completed_revenue

FROM orders

WHERE created_at >= '2026-12-01'
  AND created_at <  '2027-01-01';
```

The FILTER syntax makes each aggregate's contributing population explicit.

## **18.3 Empty-input semantics**

These are not always interchangeable:

```
COUNT(CASE WHEN status = 'pending' THEN 1 END)
```

```
SUM(CASE WHEN status = 'pending' THEN 1 ELSE 0 END)
```

On a completely empty input:

- COUNT returns zero.
- SUM returns NULL.

When preserving a reporting contract, handle empty-input behavior deliberately.

## **18.4 When conditional aggregation is slower**

Suppose completed orders make up 80% of the table, while a highly selective filtered index supports pending orders.

Combining every metric into a single broad scan may prevent exploitation of the small pending-only index.

Conditional aggregation is particularly useful when calculations share a substantial common access population.

Measure the combined query against separately optimized access paths.

# **19. Window-function rewrites**

Window functions allow calculations across related records without necessarily collapsing them into one record per group.

They can replace expensive self-joins, repeated scalar aggregates and application-side calculations.

## **19.1 Correlated running total**

Consider a financial ledger:

```
SELECT
    l.entry_id,
    l.account_id,
    l.posting_sequence,
    l.signed_amount,

    (
        SELECT SUM(p.signed_amount)

        FROM ledger_entries p

        WHERE p.account_id = l.account_id

          AND p.posting_sequence <= l.posting_sequence

    ) AS running_balance

FROM ledger_entries l;
```

Assume posting sequence is non-NULL and unique within each account, and the account has a single applicable currency.

For an account containing \\(N\\) records, the correlated calculation may examine:

\\[ 1+2+3+\cdots+N = \frac{N(N+1)}{2} \\]

At 100,000 records:

\\[ \frac{100000\times100001}{2} =5,000,050,000 \\]

Over five billion logical record contributions in a naive repeated-prefix implementation.

## **19.2 Window-function rewrite**

```
SELECT
    entry_id,
    account_id,
    posting_sequence,
    signed_amount,

    SUM(signed_amount) OVER
    (
        PARTITION BY account_id

        ORDER BY posting_sequence

        ROWS BETWEEN
            UNBOUNDED PRECEDING
            AND CURRENT ROW

    ) AS running_balance

FROM ledger_entries;
```

Once records are supplied in the necessary order, a cumulative aggregate can maintain its running state instead of repeatedly recomputing every preceding sum.

### **Running aggregate state**

| Sequence | Movement | Previous balance | New balance |
| -------- | -------- | ---------------- | ----------- |
| 1        | +100     | 0                | **100**     |
| 2        | -30      | 100              | **70**      |
| 3        | +50      | 70               | **120**     |
| 4        | -20      | 120              | **100**     |

Conceptual running-SUM implementation for a single ordered account partition.

The cumulative computation can be linear in the number of ordered records, although obtaining that ordering may require an additional sort.

Not every window function or frame can use equally simple incremental state.

## **19.3 Supporting index**

SQL Server and PostgreSQL:

```
CREATE INDEX ix_ledger_running

ON ledger_entries
(
    account_id,
    posting_sequence
)

INCLUDE
(
    signed_amount,
    entry_id
);
```

MySQL:

```
CREATE INDEX ix_ledger_running

ON ledger_entries
(
    account_id,
    posting_sequence,
    signed_amount,
    entry_id
);
```

The index supplies a useful ordering. Whether the optimizer exploits it and avoids sorting must be confirmed in the actual plan.

MySQL window execution may still introduce applicable sorting and materialization even when a useful index exists.

## **19.4 ROWS versus RANGE**

Suppose two transactions share the same posting date.

| Date  | Entry | Amount |
| ----- | ----- | ------ |
| Dec 1 | 1     | 100    |
| Dec 1 | 2     | 50     |
| Dec 2 | 3     | -20    |

Query:

```
SUM(signed_amount) OVER
(
    ORDER BY posting_date
)
```

The applicable default ordered frame generally includes peers sharing the current ordering value.

The first two records may both receive a cumulative value of 150.

For an individual-entry running balance, specify a deterministic order and an explicit ROWS frame:

```
SUM(signed_amount) OVER
(
    ORDER BY posting_date, entry_id

    ROWS BETWEEN
        UNBOUNDED PRECEDING
        AND CURRENT ROW
)
```

| Entry | Date-level peer accumulation | Entry-level running accumulation |
| ----- | ---------------------------- | -------------------------------- |
| 1     | 150                          | 100                              |
| 2     | 150                          | 150                              |
| 3     | 130                          | 130                              |

PostgreSQL documents the peer and frame behavior of ordered window functions, including why the default frame can produce unintended running calculations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **19.5 Interactive window-frame demonstration**

### **Running balance and window frames**

ROWS by date and IDRANGE by date

| Date  | Entry       | Amount | In frame? |
| ----- | ----------- | ------ | --------- |
| Dec 1 | 1           | +100   | Included  |
| Dec 1 | 2 (current) | +50    | Included  |
| Dec 2 | 3           | -20    | Excluded  |
| Dec 2 | 4           | +40    | Excluded  |
| Dec 3 | 5           | -10    | Excluded  |

Current entry

**2**

Running aggregate for current frame

# **150**

ROWS uses deterministic entry ordering. RANGE uses date ordering and includes all peers with the current date.

## **19.6 Replace repeated group aggregation**

Original:

```
SELECT
    o.order_id,
    o.user_id,
    o.total_amount,

    (
        SELECT AVG(p.total_amount)

        FROM orders p

        WHERE p.user_id = o.user_id
          AND p.status = 'completed'

    ) AS user_average

FROM orders o

WHERE o.status = 'completed';
```

Window version:

```
SELECT
    order_id,
    user_id,
    total_amount,

    AVG(total_amount) OVER
    (
        PARTITION BY user_id
    ) AS user_average

FROM orders

WHERE status = 'completed';
```

Assuming user IDs are non-NULL, the contributing population is the same.

The window expression can eliminate repeated average calculations.

If the outer query and correlated subquery have different filters, the same rewrite may not be valid.

## **19.7 LAG and LEAD replace certain self-joins**

Original, assuming contiguous posting sequences:

```
SELECT
    current_entry.entry_id,
    current_entry.signed_amount,

    previous_entry.signed_amount
        AS previous_amount

FROM ledger_entries current_entry

LEFT JOIN ledger_entries previous_entry

    ON previous_entry.account_id =
       current_entry.account_id

   AND previous_entry.posting_sequence =
       current_entry.posting_sequence - 1;
```

Alternative:

```
SELECT
    entry_id,
    signed_amount,

    LAG(signed_amount) OVER
    (
        PARTITION BY account_id
        ORDER BY posting_sequence
    ) AS previous_amount

FROM ledger_entries;
```

However, LAG means the previous ordered record.

The original self-join means the record whose sequence is exactly one less.

If posting sequences can contain gaps, these queries are not necessarily equivalent.

## **19.8 Window-function execution plans**

| Engine     | Potential operators                                                          |
| ---------- | ---------------------------------------------------------------------------- |
| SQL Server | Segment, Sequence Project, Window Spool, Window Aggregate and Sort           |
| PostgreSQL | WindowAgg, Sort or Incremental Sort                                          |
| MySQL      | Window aggregate operations, sorting and applicable internal materialization |

Observe actual input cardinality, ordering requirements, memory consumption and spill activity.

# **20. Top-N per group**

Top-N per group is a common requirement in e-commerce, banking, fraud detection and operational dashboards.

Examples:

```
Latest 3 orders per customer
Largest 5 payments per merchant
Most recent status event per transaction
Highest-value transactions per account
```

## **20.1 ROW_NUMBER strategy**

This syntax works across SQL Server, PostgreSQL and MySQL 8.4.

```
WITH ranked_orders AS
(
    SELECT
        order_id,
        user_id,
        created_at,
        total_amount,

        ROW_NUMBER() OVER
        (
            PARTITION BY user_id

            ORDER BY
                created_at DESC,
                order_id DESC

        ) AS rn

    FROM orders

    WHERE status = 'completed'
)
SELECT
    order_id,
    user_id,
    created_at,
    total_amount

FROM ranked_orders

WHERE rn <= 3;
```

The ordering is deterministic because `order_id` breaks timestamp ties.

The query returns at most three completed orders per user.

## **20.2 RANK and DENSE_RANK semantics**

| Function   | Meaning                                                          |
| ---------- | ---------------------------------------------------------------- |
| ROW_NUMBER | Individual sequential position                                   |
| RANK       | Equal ordering values share rank; subsequent ranks can have gaps |
| DENSE_RANK | Equal ordering values share rank without gaps                    |

Suppose scores are:

```
100, 90, 90, 80
```

| Score | ROW_NUMBER with deterministic tie-breaker | RANK by score | DENSE_RANK by score |
| ----- | ----------------------------------------- | ------------- | ------------------- |
| 100   | 1                                         | 1             | 1                   |
| 90    | 2                                         | 2             | 2                   |
| 90    | 3                                         | 2             | 2                   |
| 80    | 4                                         | 4             | 3                   |

`ROW_NUMBER <= 2` returns two rows.

`RANK <= 2` returns three rows because of the tie.

Do not replace one ranking function with another solely because its execution plan looks cheaper.

## **20.3 SQL Server APPLY strategy**

For a selective user population:

```
SELECT
    u.user_id,
    o.order_id,
    o.created_at,
    o.total_amount

FROM dbo.users u

CROSS APPLY
(
    SELECT TOP (3)
        order_id,
        created_at,
        total_amount

    FROM dbo.orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'

    ORDER BY
        created_at DESC,
        order_id DESC

) o

WHERE u.country_code = 'SG';
```

## **20.4 PostgreSQL and MySQL LATERAL strategy**

```
SELECT
    u.user_id,
    o.order_id,
    o.created_at,
    o.total_amount

FROM users u

JOIN LATERAL
(
    SELECT
        order_id,
        created_at,
        total_amount

    FROM orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'

    ORDER BY
        created_at DESC,
        order_id DESC

    LIMIT 3

) o ON TRUE

WHERE u.country_code = 'SG';
```

Supporting index:

```
CREATE INDEX ix_orders_topn

ON orders
(
    user_id,
    status,
    created_at DESC,
    order_id DESC
);
```

Add payload coverage only where justified.

## **20.5 Bulk ranking versus parameterized top-N**

**Window strategy**

Read qualifying history

Order/group by user

Calculate rankings

Retain first N

**APPLY/LATERAL strategy**

Read eligible users

Parameterized index search

Read first N matches

Repeat per user

Window processing favors bulk ordered access. Parameterized access favors selective outer populations with efficient supporting indexes.

## **20.6 Interactive top-N cost model**

### **Top-N per group strategy calculator**

Eligible groups

**1,000**

Historical qualifying records per group

**10,000**

Required records per group

**3**

Modeled targeted lookup cost

**0.030 ms**

Modeled ordered bulk processing rate

**1,000,000 rows/sec**

Bulk input population

# **10,000,000**

Targeted qualifying entries

# **3,000**

Modeled bulk duration

# **10.000 s**

Modeled targeted duration

# **0.030 s**

Lookup cost represents an assumed complete top-N operation for one group. The simplified bulk model assumes ordered processing and omits sorting, outer lookup costs, cache effects and parallelism.

## **20.7 PostgreSQL DISTINCT ON**

For top one record per group, PostgreSQL provides another useful alternative:

```
SELECT DISTINCT ON (user_id)
    user_id,
    order_id,
    created_at,
    total_amount

FROM orders

WHERE status = 'completed'

ORDER BY
    user_id,
    created_at DESC,
    order_id DESC;
```

This returns the first record for each user according to the specified order.

A suitable ordered index can help avoid a separate sort.

However, the plan may still need to traverse a large portion of the qualifying history.

DISTINCT ON does not guarantee one physical index lookup per user.

# **21. OFFSET versus keyset pagination**

We introduced keyset pagination in Lesson 14 as a physical index-design technique.

Here we examine the relational transformation and its correctness requirements.

## **21.1 OFFSET execution**

```
SELECT
    payment_id,
    created_at,
    amount

FROM payments

WHERE account_id = 1001

ORDER BY
    created_at DESC,
    payment_id DESC

LIMIT 50 OFFSET 100000;
```

SQL Server equivalent:

```
SELECT
    payment_id,
    created_at,
    amount

FROM dbo.payments

WHERE account_id = 1001

ORDER BY
    created_at DESC,
    payment_id DESC

OFFSET 100000 ROWS
FETCH NEXT 50 ROWS ONLY;
```

Even with a suitable ordered index, the engine may have to traverse the first 100,050 records.

## **21.2 Keyset execution**

Instead of asking for the row at an ordinal position, ask for records after the previous page's ordering boundary.

```
SELECT
    payment_id,
    created_at,
    amount

FROM payments

WHERE account_id = 1001

  AND
  (
      created_at < :last_created_at

      OR
      (
          created_at = :last_created_at

          AND payment_id < :last_payment_id
      )
  )

ORDER BY
    created_at DESC,
    payment_id DESC

LIMIT 50;
```

The `:parameter` notation represents application-bound values.

SQL Server uses parameter names such as `@last_created_at` and `TOP (50)`.

PostgreSQL can also use a row comparison:

```
AND
(
    created_at,
    payment_id
)
<
(
    $2,
    $3
)
```

MySQL supports row-constructor comparisons, but compare its actual range optimization with the expanded OR formulation.

## **21.3 Keyset pagination cost**

### **Pagination traversal model**

Page number

**2,001**

Records per page

**50**

OFFSET candidate traversal

# **100,050**

Efficient keyset traversal

# **50**

Plus index navigation

Modeled traversal amplification

# **2,001×**

Assumes sufficient matching records and a directly searchable ordering boundary. Does not include residual filtering or the cost of obtaining a cursor for an arbitrary page.

## **21.4 Concurrent modifications**

Suppose a customer reads page one and a new payment is inserted before page two is retrieved.

OFFSET pagination may shift the ordinal positions, causing duplicates or missed records between pages.

Keyset pagination avoids that particular ordinal-shift problem by retaining an ordering boundary.

But it is not a complete snapshot-consistency guarantee.

Updates to ordering keys, deletions and changes to filter membership can still affect subsequent pages.

For financial exports requiring a stable complete dataset, use an appropriate transaction snapshot or explicitly established reporting cutoff.

## **21.5 Keyset pagination requirements**

| Requirement                  | Reason                            |
| ---------------------------- | --------------------------------- |
| Deterministic ordering       | Prevent ambiguous boundaries      |
| Unique tie-breaker           | Distinguish equal timestamps      |
| Compatible index             | Enable efficient navigation       |
| Defined NULL ordering        | Preserve comparison semantics     |
| Stable cursor representation | Avoid timestamp-precision loss    |
| Same filters across pages    | Preserve the result domain        |
| Consistency policy           | Define concurrent-change behavior |

Keyset pagination is ideal for next-page navigation.

It does not inherently provide inexpensive random access to page 10,000 without an appropriate existing cursor or separate indexing strategy.

# **22. SARGability and data-type transformations**

A relational rewrite must also consider whether the database can express its predicates as efficient physical access ranges.

## **22.1 Date conversion anti-pattern**

SQL Server:

```
WHERE CONVERT(DATE, created_at) = @report_date
```

PostgreSQL:

```
WHERE created_at::date = $1
```

MySQL:

```
WHERE DATE(created_at) = ?
```

A generally useful candidate is:

```
WHERE created_at >= :start_time
  AND created_at <  :end_time
```

This directly describes a searchable timestamp interval.

Some optimizers support specific function-to-range transformations, so the original expression is not guaranteed to cause a scan.

Inspect the actual access predicate.

## **22.2 Arithmetic transformation**

Original:

```
WHERE amount * 2 = 200
```

Candidate:

```
WHERE amount = 100
```

This may improve index navigation.

But algebraic rearrangements must preserve:

```
Data type
Integer division behavior
Decimal rounding
Overflow behavior
NULL semantics
```

For example:

```
WHERE amount / 3 = 10
```

Is not necessarily equivalent to:

```
WHERE amount = 30
```

Integer division can make additional original values qualify.

## **22.3 COALESCE anti-pattern**

Original:

```
WHERE COALESCE(status, 'pending') = 'pending'
```

Equivalent for ordinary compatible string semantics:

```
WHERE status = 'pending'
   OR status IS NULL
```

The rewritten form explicitly exposes the two qualifying populations.

The optimizer may combine applicable index ranges.

Alternatively, an expression/computed-column index can support the original calculation.

## **22.4 Avoid conversion of indexed columns**

Suppose an indexed column is:

```
reference_code VARCHAR(30)
```

But an application sends a numeric parameter or an incompatible character type.

The engine may apply conversion in a way that changes index eligibility or comparison behavior.

Correct the parameter type at the application boundary when possible.

Do not simply add:

```
CAST(reference_code AS ...)
```

to every query without understanding the resulting access path.

## **22.5 Prefix and substring search**

| Predicate                      | Typical consideration                                                    |
| ------------------------------ | ------------------------------------------------------------------------ |
| LIKE 'PAY%'                    | May support ordered index range access                                   |
| LIKE '%PAY%'                   | Conventional B-tree generally cannot directly locate arbitrary substring |
| LOWER(reference) = value       | Consider compatible collation or expression index                        |
| JSON scalar extraction = value | Consider typed expression/generated-column index                         |
| Document term matching         | Consider engine-specific full-text search                                |

Search semantics must remain correct. Full-text search, substring search and case-insensitive equality are different operations.

# **23. Optional predicates and parameter sensitivity**

Enterprise applications often expose search forms with many optional filters.

The generated SQL must handle radically different qualifying populations.

## **23.1 The optional-parameter pattern**

```
SELECT
    order_id,
    user_id,
    status,
    created_at

FROM orders

WHERE
    (
        :user_id IS NULL
        OR user_id = :user_id
    )

AND
    (
        :status IS NULL
        OR status = :status
    );
```

If both parameters are NULL, the query can return the complete table.

If both are highly selective, the same statement may need only a targeted composite-index search.

The optimal physical plans can be completely different.

## **23.2 Plan-selection problem**

## **23.3 SQL Server recompilation strategy**

```
DECLARE @user_id BIGINT = 1001;

SELECT
    order_id,
    user_id,
    total_amount

FROM dbo.orders

WHERE
(
    @user_id IS NULL

    OR user_id = @user_id
)

OPTION (RECOMPILE);
```

Recompilation allows optimization using the current applicable parameter or local-variable values.

Potential benefit:

```
Simplify optional predicate
Choose more appropriate access path
Improve cardinality estimates
```

Cost:

```
Additional compilation CPU
Reduced plan-reuse benefit
```

For high-frequency queries, compare the compilation cost with the execution savings.

## **23.4 SQL Server 2025 OPPO**

Recall Lesson 10.

Optional Parameter Plan Optimization can provide multiple plan alternatives for eligible optional-parameter queries.

A conceptual architecture:

\#chatgpt-mermaid-\_r_dfp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_dfp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dfp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dfp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_dfp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dfp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_dfp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_dfp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_dfp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_dfp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_dfp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_dfp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dfp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dfp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_dfp\_ p{margin:0;}#chatgpt-mermaid-\_r_dfp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dfp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dfp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dfp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_dfp\_ .label text,#chatgpt-mermaid-\_r_dfp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dfp\_ .node rect,#chatgpt-mermaid-\_r_dfp\_ .node circle,#chatgpt-mermaid-\_r_dfp\_ .node ellipse,#chatgpt-mermaid-\_r_dfp\_ .node polygon,#chatgpt-mermaid-\_r_dfp\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_dfp\_ .rough-node .label text,#chatgpt-mermaid-\_r_dfp\_ .node .label text,#chatgpt-mermaid-\_r_dfp\_ .image-shape .label,#chatgpt-mermaid-\_r_dfp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_dfp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_dfp\_ .rough-node .label,#chatgpt-mermaid-\_r_dfp\_ .node .label,#chatgpt-mermaid-\_r_dfp\_ .image-shape .label,#chatgpt-mermaid-\_r_dfp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_dfp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_dfp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dfp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dfp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_dfp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_dfp\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_dfp\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_dfp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_dfp\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_dfp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_dfp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dfp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dfp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_dfp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dfp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_dfp\_ .icon-shape,#chatgpt-mermaid-\_r_dfp\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_dfp\_ .icon-shape p,#chatgpt-mermaid-\_r_dfp\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_dfp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_dfp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_dfp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_dfp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_dfp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_dfp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_dfp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_dfp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_dfp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dfp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_dfp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dfp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dfp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dfp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_dfp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_dfp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_dfp\_ .node rect,#chatgpt-mermaid-\_r_dfp\_ .node circle,#chatgpt-mermaid-\_r_dfp\_ .node ellipse,#chatgpt-mermaid-\_r_dfp\_ .node polygon,#chatgpt-mermaid-\_r_dfp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_dfp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_dfp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_dfp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_dfp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dfp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Optional-parameter queryDispatcher planParameter is NULLParameter is not NULLApplicable scan-orientedvariantApplicable selective variant

SQL Server 2025 supports OPPO under database compatibility level 170 with the applicable database-scoped setting enabled.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Inspect:

```
SELECT
    name,
    compatibility_level

FROM sys.databases

WHERE database_id = DB_ID();
```

```
SELECT
    name,
    value

FROM sys.database_scoped_configurations

WHERE name IN
(
    'OPTIONAL_PARAMETER_OPTIMIZATION',

    'PARAMETER_SENSITIVE_PLAN_OPTIMIZATION'
);
```

Actual eligibility and variant creation are optimizer decisions.

Do not assume every optional-filter query receives useful variants.

## **23.5 PostgreSQL custom and generic plans**

```
PREPARE search_orders(BIGINT) AS

SELECT
    order_id,
    user_id,
    total_amount

FROM orders

WHERE
(
    $1 IS NULL

    OR user_id = $1
);
```

Test a custom plan:

```
SET plan_cache_mode = force_custom_plan;

EXPLAIN (ANALYZE, BUFFERS)
EXECUTE search_orders(1001);
```

Test a generic plan:

```
SET plan_cache_mode = force_generic_plan;

EXPLAIN (ANALYZE, BUFFERS)
EXECUTE search_orders(1001);
```

Cleanup:

```
RESET plan_cache_mode;

DEALLOCATE search_orders;
```

PostgreSQL normally chooses between custom and generic prepared-statement plans under its automatic plan-cache policy.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



The forced settings above are diagnostic experiments, not general production recommendations.

## **23.6 MySQL optional predicates**

MySQL supports prepared statements with parameter markers.

```
PREPARE search_orders FROM

'SELECT order_id, user_id, total_amount
 FROM orders
 WHERE (? IS NULL OR user_id = ?)';
```

```
SET @user = 1001;

EXECUTE search_orders USING @user, @user;
```

```
DEALLOCATE PREPARE search_orders;
```

Do not assume that MySQL uses the same parameter-sniffing and cached-plan architecture as SQL Server.

Measure the prepared statement's behavior under representative parameter values.

## **23.7 Optional-filter anti-patterns**

These two forms may not be equivalent:

```
WHERE user_id = COALESCE(:user_id, user_id)
```

```
WHERE :user_id IS NULL
   OR user_id = :user_id
```

If `user_id` itself can be NULL, the first form can exclude those rows when the parameter is NULL because `NULL = NULL` evaluates to UNKNOWN.

The second form retains them because the optional predicate is TRUE.

Correctness must come before plan optimization.

# **24. Dynamic SQL and safe parameterization**

Dynamic SQL can build different statement shapes for different combinations of optional filters.

It can improve access-path selection while preserving safe value binding.

## **24.1 Query-shape generation**

Suppose the application accepts:

```
user_id — optional
status — optional
start_date — optional
end_date — optional
```

Instead of including every possible predicate in one statement, construct only those that are required.

Possible shapes:

```
SELECT ...
FROM orders
WHERE user_id = @user_id;
```

```
SELECT ...
FROM orders
WHERE status = @status
  AND created_at >= @start_date;
```

```
SELECT ...
FROM orders
WHERE user_id = @user_id
  AND status = @status
  AND created_at >= @start_date
  AND created_at < @end_date;
```

Each shape can be optimized according to its actual predicate structure.

## **24.2 SQL Server sp_executesql**

```
DECLARE @user_id BIGINT = 1001;
DECLARE @status VARCHAR(20) = 'completed';

DECLARE @sql NVARCHAR(MAX) = N'
SELECT
    order_id,
    user_id,
    total_amount

FROM dbo.orders

WHERE 1 = 1';
```

Append fixed, trusted SQL fragments:

```
IF @user_id IS NOT NULL

    SET @sql += N'
    AND user_id = @p_user_id';

IF @status IS NOT NULL

    SET @sql += N'
    AND status = @p_status';
```

Execute with separately bound values:

```
EXEC sys.sp_executesql

    @sql,

    N'@p_user_id BIGINT,
      @p_status VARCHAR(20)',

    @p_user_id = @user_id,

    @p_status = @status;
```

This permits applicable plan reuse when the statement text and relevant parameter definition remain stable.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Do not concatenate raw user-supplied values into SQL text.

## **24.3 PostgreSQL dynamic SQL**

An application can construct fixed query fragments and bind `$1`, `$2` and subsequent placeholders through its driver.

Within PL/pgSQL, an illustrative function:

```
CREATE OR REPLACE FUNCTION search_orders_dynamic
(
    p_user_id BIGINT,
    p_status TEXT
)
RETURNS TABLE
(
    order_id BIGINT,
    user_id BIGINT,
    total_amount NUMERIC
)
LANGUAGE plpgsql
AS $$
DECLARE
    sql_text TEXT;
BEGIN
    sql_text :=
        'SELECT o.order_id,
                o.user_id,
                o.total_amount
         FROM orders o
         WHERE 1 = 1';

    IF p_user_id IS NOT NULL THEN

        sql_text := sql_text ||
            ' AND o.user_id = $1';

    END IF;

    IF p_status IS NOT NULL THEN

        sql_text := sql_text ||
            ' AND o.status = $2';

    END IF;

    RETURN QUERY EXECUTE sql_text

        USING p_user_id, p_status;
END;
$$;
```

Adapt the returned data types to the actual table definition.

PL/pgSQL dynamic EXECUTE can establish a new plan for the executed command rather than following ordinary static statement caching.

## **24.4 MySQL prepared dynamic statement**

A simple two-shape experiment:

```
SET @user = 1001;

SET @sql = IF
(
    @user IS NULL,

    'SELECT order_id, total_amount
     FROM orders',

    'SELECT order_id, total_amount
     FROM orders
     WHERE user_id = ?'
);
```

```
PREPARE search_stmt FROM @sql;
```

For the non-NULL case:

```
EXECUTE search_stmt USING @user;
```

For the NULL case, execute without a USING parameter because that statement shape has no placeholder.

```
DEALLOCATE PREPARE search_stmt;
```

An application-side query builder can handle placeholder counts and optional predicate combinations more conveniently.

MySQL's prepared-statement documentation describes the required parameter binding and execution behavior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **24.5 Parameters versus identifiers**

SQL parameters generally represent data values.

They do not ordinarily substitute arbitrary table names, column names or SQL keywords.

For a user-selectable sort:

```
Sort choices:
    created_at
    total_amount
    order_id
```

Map the request to an explicitly allowlisted SQL fragment.

Likewise, allow only trusted ASC or DESC keywords.

Identifier quoting is a separate mechanism and does not replace authorization or an allowlist.

## **24.6 Query-shape explosion**

If a search interface has \\(N\\) independently optional predicates, the maximum number of presence/absence combinations is:

\\[ 2^N \\]

| Optional predicates | Maximum statement shapes |
| ------------------- | ------------------------ |
| 4                   | 16                       |
| 8                   | 256                      |
| 12                  | 4,096                    |
| 20                  | 1,048,576                |

Not all combinations will actually occur.

Nevertheless, unstructured dynamic SQL can introduce compilation overhead, excessive cached statements and difficult workload diagnostics.

Use stable predicate ordering, standardized statement construction and representative workload analysis.

## **24.7 Choosing a strategy**

| Situation                                    | Candidate                      |
| -------------------------------------------- | ------------------------------ |
| Stable parameter distribution                | Ordinary parameterized SQL     |
| Infrequent, highly variable query            | Recompile where supported      |
| SQL Server 2025 eligible optional predicates | OPPO                           |
| Distinct search shapes                       | Parameterized dynamic SQL      |
| Complex phase-dependent estimates            | Temporary-table transformation |
| PostgreSQL generic-plan regression           | Evaluate custom-plan behavior  |

Dynamic SQL is not automatically faster.

Its benefit comes from expressing a more appropriate relational and physical search shape.

# **25. Scalar UDFs and function inlining**

User-defined functions can improve application abstraction and SQL readability.

They can also obscure expensive relational processing from the calling query's execution plan.

## **25.1 Row-by-row scalar function problem**

Suppose a SQL Server function computes completed order revenue for one customer.

```
CREATE OR ALTER FUNCTION dbo.fn_customer_revenue
(
    @user_id BIGINT
)
RETURNS DECIMAL(38,4)
AS
BEGIN
    DECLARE @revenue DECIMAL(38,4);

    SELECT @revenue = SUM(total_amount)

    FROM dbo.orders

    WHERE user_id = @user_id
      AND status = 'completed';

    RETURN @revenue;
END;
```

Calling query:

```
SELECT
    u.user_id,

    dbo.fn_customer_revenue(u.user_id)
        AS customer_revenue

FROM dbo.users u

WHERE u.country_code = 'SG';
```

Without applicable inlining, the function can execute repeatedly for the outer user population.

## **25.2 Why traditional scalar UDF execution can be expensive**

Potential overhead includes:

| Mechanism                     | Consequence                                                  |
| ----------------------------- | ------------------------------------------------------------ |
| Repeated invocation           | Function evaluated for many records                          |
| Hidden SQL statements         | Calling plan may not clearly expose complete work            |
| Limited combined optimization | Cross-boundary relational transformations may be unavailable |
| Function execution overhead   | Additional interpretation or invocation cost                 |
| Parallelism restrictions      | Some noninlined scalar UDFs inhibit parallel execution       |

The details depend on the engine, function language and inlining eligibility.

## **25.3 SQL Server scalar UDF inlining**

SQL Server supports scalar T-SQL UDF inlining for eligible functions and query contexts, beginning with SQL Server 2019 at applicable compatibility levels.

The optimizer may substitute suitable function logic into the calling query's relational expression.

**Not inlined**

Outer query

Function call per row

Separate SQL processing

**Inlined**

Outer query + function logic

Combined optimization

Relational execution plan

Inlining can expose the function's relational work to costing and transformations. Not every function or calling context is eligible.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Inspect module metadata:

```
SELECT
    OBJECT_SCHEMA_NAME(sm.object_id)
        AS schema_name,

    OBJECT_NAME(sm.object_id)
        AS function_name,

    sm.is_inlineable,
    sm.inline_type

FROM sys.sql_modules sm

JOIN sys.objects o
    ON o.object_id = sm.object_id

WHERE o.type = 'FN';
```

`is_inlineable = 1` is an eligibility indicator, not proof that every invocation is actually inlined.

Compare actual plans.

For a controlled diagnostic experiment:

```
SELECT
    u.user_id,
    dbo.fn_customer_revenue(u.user_id)

FROM dbo.users u

WHERE u.country_code = 'SG'

OPTION
(
    USE HINT
    (
        'DISABLE_TSQL_SCALAR_UDF_INLINING'
    )
);
```

Compare with the same query without that hint.

## **25.4 Explicit set-based rewrite**

Instead of relying on automatic inlining:

```
WITH customer_revenue AS
(
    SELECT
        user_id,

        SUM(total_amount)
            AS revenue

    FROM dbo.orders

    WHERE status = 'completed'

    GROUP BY user_id
)
SELECT
    u.user_id,
    CAST(cr.revenue AS DECIMAL(38,4))
        AS customer_revenue

FROM dbo.users u

LEFT JOIN customer_revenue cr
    ON cr.user_id = u.user_id

WHERE u.country_code = 'SG';
```

The explicit relational structure allows the optimizer to consider bulk aggregation and join strategies.

The cast preserves the selected function return type, subject to the original function's applicable numeric semantics.

## **25.5 Inline table-valued functions**

SQL Server also supports inline table-valued functions.

```
CREATE OR ALTER FUNCTION dbo.fn_customer_orders
(
    @user_id BIGINT
)
RETURNS TABLE
AS
RETURN
(
    SELECT
        order_id,
        total_amount,
        created_at

    FROM dbo.orders

    WHERE user_id = @user_id
      AND status = 'completed'
);
```

Use:

```
SELECT
    u.user_id,
    o.order_id,
    o.total_amount

FROM dbo.users u

CROSS APPLY
    dbo.fn_customer_orders(u.user_id) o

WHERE u.country_code = 'SG';
```

An inline table-valued function exposes a relational expression that can participate in the calling query's optimization.

Do not confuse this with a multi-statement table-valued function, which has different materialization and estimation characteristics.

## **25.6 PostgreSQL function behavior**

PostgreSQL supports SQL-language and procedural functions.

An example:

```
CREATE FUNCTION fn_customer_revenue
(
    p_user_id BIGINT
)
RETURNS NUMERIC

LANGUAGE SQL

STABLE

AS $$
    SELECT SUM(total_amount)

    FROM orders

    WHERE user_id = p_user_id
      AND status = 'completed';
$$;
```

An SQL-language function may qualify for applicable inlining transformations, depending on its definition and call context.

Do not assume that this aggregate function will necessarily be inlined.

Inspect function metadata:

```
SELECT
    proname,
    provolatile,
    proparallel,
    procost

FROM pg_proc

WHERE proname = 'fn_customer_revenue';
```

Volatility categories:

| Category  | General contract                                           |
| --------- | ---------------------------------------------------------- |
| IMMUTABLE | Result depends only on inputs under its declared contract  |
| STABLE    | Consistent within applicable statement semantics           |
| VOLATILE  | May change across calls or perform applicable side effects |

A function reading mutable order data should not be falsely declared IMMUTABLE simply to improve optimization.

Incorrect volatility or parallel-safety declarations can produce incorrect behavior.

## **25.7 MySQL stored functions**

MySQL supports SQL stored functions.

A simplified example:

```
DELIMITER //

CREATE FUNCTION fn_customer_revenue
(
    p_user_id BIGINT
)
RETURNS DECIMAL(38,4)

NOT DETERMINISTIC

READS SQL DATA

BEGIN
    DECLARE v_revenue DECIMAL(38,4);

    SELECT SUM(total_amount)

    INTO v_revenue

    FROM orders

    WHERE user_id = p_user_id
      AND status = 'completed';

    RETURN v_revenue;
END//

DELIMITER ;
```

`DELIMITER` is a client command used by compatible clients, not a SQL server statement.

Creation may require applicable privileges and binary-logging configuration.

A function that reads mutable table data should not be declared deterministic unless its actual semantics justify that declaration.

Compare the function-based query with the same explicit preaggregation and LEFT JOIN pattern.

Do not assume that MySQL offers the same automatic T-SQL scalar UDF inlining architecture as SQL Server.

## **25.8 Function-rewriting cost example**

Suppose:

```
Outer records: 150,000

Average function overhead and SQL work:
    0.08 ms per invocation
```

Modeled cumulative cost:

\\[ 150000\times0.08=12000\text{ ms} \\]

A bulk aggregate and join costs 1,500 ms.

\\[ 12000/1500=8 \\]

An eightfold modeled improvement.

However, if only five customers qualify and each has an efficient lookup, the targeted function strategy may be cheaper.

# **26. Row-by-row versus set-based processing**

Row-by-row processing is sometimes called RBAR: Row By Agonizing Row.

The central problem is not loops themselves.

It is repeatedly executing expensive database operations when one relational operation can express the same work.

## **26.1 Cursor anti-pattern**

Suppose an application needs to mark 100,000 orders as archived.

A procedural implementation might:

```
Fetch one order
Update one order
Fetch the next order
Update the next order
Repeat 100,000 times
```

Potential costs include repeated statement execution, index navigation, locking, network round trips and logging.

## **26.2 Set-based UPDATE**

```
UPDATE orders

SET status = 'archived'

WHERE status = 'completed'
  AND created_at < '2024-01-01';
```

One statement expresses the required modification population.

The engine can choose a suitable access path and physical modification strategy.

This does not mean the underlying storage engine avoids individual record modifications. It eliminates unnecessary application or procedural statement boundaries.

## **26.3 Join-based UPDATE**

Suppose a staging table contains corrected order amounts.

Assume `staging_order_amounts.order_id` is unique.

### **SQL Server**

```
UPDATE o

SET o.total_amount = s.corrected_amount

FROM dbo.orders o

JOIN dbo.staging_order_amounts s
    ON s.order_id = o.order_id;
```

### **PostgreSQL**

```
UPDATE orders o

SET total_amount = s.corrected_amount

FROM staging_order_amounts s

WHERE s.order_id = o.order_id;
```

### **MySQL**

```
UPDATE orders o

JOIN staging_order_amounts s
    ON s.order_id = o.order_id

SET o.total_amount = s.corrected_amount;
```

Uniqueness of the staging relationship is important.

If multiple conflicting staging rows match one target record, the update may have ambiguous or engine-dependent outcomes.

Enforce one authoritative source record per target.

## **26.4 The N+1 query problem**

A service requests 1,000 customers.

Then, for every customer, it separately requests that customer's latest orders.

```
1 query to fetch customers

+ 1,000 individual related-order queries

= 1,001 database calls
```

Alternatives include:

- One parameterized relational query.
- APPLY or LATERAL.
- A batched query over the required customer IDs.
- An appropriately designed temporary or staging relation.

## **26.5 Network round-trip calculation**

### **Row-by-row network overhead model**

Application records

**10,000**

Network round-trip latency

**2.0 ms**

Batch records per request

**500**

Individual requests

# **10,000**

20.000 s network component

Batched requests

# **20**

0.040 s network component

Assumes sequential requests and no pipelining. Excludes query execution, payload transfer and database-side processing.

## **26.6 When one large set-based operation is undesirable**

A single transaction modifying 50 million records can create:

```
Large transaction-log demand
Extended lock retention
Replication lag
Version-store growth
Large rollback requirements
Checkpoint and I/O pressure
```

A controlled batching strategy may be more appropriate.

For example, SQL Server:

```
WHILE 1 = 1
BEGIN

    ;WITH next_batch AS
    (
        SELECT TOP (1000)
            order_id,
            status

        FROM dbo.orders

        WHERE status = 'completed'
          AND created_at < '20240101'

        ORDER BY order_id
    )
    UPDATE next_batch

    SET status = 'archived';

    IF @@ROWCOUNT = 0
        BREAK;

END;
```

This assumes autocommit operation without an encompassing explicit transaction.

Each batch is set-based.

An actual production job also needs retry policy, concurrency control, operational limits and termination conditions.

Batching changes atomicity: some batches can commit even if later batches fail.

For a financial transaction requiring all related changes to succeed or fail together, splitting the transaction may be unacceptable.

## **26.7 Set-based processing is not always one statement**

A good physical implementation can be:

```
Many individual row operations — avoid when unnecessary

One enormous transaction — avoid when operationally unsuitable

Controlled set-based batches — often useful for maintenance
```

The correct strategy depends on transactional boundaries, resource limits and business semantics.

# **27. Enterprise financial query correctness**

This section applies relational transformations to the kinds of payment, ledger and reconciliation workloads we have used throughout the course.

In financial systems, a query returning an incorrect amount in one millisecond is not an optimization.

## **27.1 Define the grain of every financial measure**

| Measure                   | Intended grain                                   |
| ------------------------- | ------------------------------------------------ |
| Payment amount            | One payment or authoritative payment version     |
| Fee amount                | One fee record                                   |
| Ledger movement           | One posted ledger entry                          |
| Journal total             | One journal and applicable currency              |
| Account balance           | One account/currency at a defined posting cutoff |
| Reconciliation difference | Defined provider/reference/currency grain        |
| Exchange-rate conversion  | Defined amount, rate and effective-time policy   |

Every join and aggregate must respect that grain.

## **27.2 Financial fan-out example**

Suppose:

**Payments**

| Payment | Amount |
| ------- | ------ |
| P1      | 100    |
| P2      | 200    |

**Events**

| Payment | Event      |
| ------- | ---------- |
| P1      | created    |
| P1      | authorized |
| P1      | settled    |
| P2      | created    |

**Fees**

| Payment | Fee |
| ------- | --- |
| P1      | 2   |
| P1      | 3   |
| P2      | 4   |

Correct totals:

\\[ \text{Payments}=100+200=300 \\]

\\[ \text{Fees}=2+3+4=9 \\]

Joining both child relations before aggregation produces:

```
P1: 3 events × 2 fees = 6 rows
P2: 1 event  × 1 fee  = 1 row
```

Incorrect payment total:

\\[ 6\times100+1\times200=800 \\]

Incorrect fee total:

\\[ 3\times(2+3)+4=19 \\]

Both metrics are corrupted by fan-out.

## **27.3 Independently aggregate financial facts**

```
WITH fees_by_payment AS
(
    SELECT
        payment_id,
        SUM(fee_amount) AS total_fee

    FROM payment_fees

    GROUP BY payment_id
),
events_by_payment AS
(
    SELECT
        payment_id,
        COUNT(*) AS event_count

    FROM payment_events

    GROUP BY payment_id
)
SELECT
    p.currency_code,

    SUM(p.amount) AS payment_total,

    SUM(COALESCE(f.total_fee, 0))
        AS fee_total,

    SUM(COALESCE(e.event_count, 0))
        AS event_count

FROM payments p

LEFT JOIN fees_by_payment f
    ON f.payment_id = p.payment_id

LEFT JOIN events_by_payment e
    ON e.payment_id = p.payment_id

GROUP BY p.currency_code;
```

Assumptions:

- One authoritative payment row per payment ID.
- Fees are denominated in the relevant payment currency, or have already been appropriately normalized.
- A missing fee summary means no fee under the business rules.
- NULL fee values are handled according to the data contract.

The result correctly preserves the payment grain.

## **27.4 Never aggregate different currencies silently**

This query is usually insufficient:

```
SELECT SUM(amount)
FROM payments;
```

If the table contains SGD, USD and MYR, the resulting number has no single monetary unit.

Prefer:

```
SELECT
    currency_code,
    SUM(amount) AS amount

FROM payments

GROUP BY currency_code;
```

Or convert each applicable amount using an explicitly defined exchange-rate source, effective timestamp, precision and rounding policy.

## **27.5 Financial arithmetic and rounding**

These expressions are not generally equivalent:

```
SUM(ROUND(amount * rate, 2))
```

```
ROUND(SUM(amount * rate), 2)
```

For three line amounts that each convert to 0.004 monetary units:

```
Round each line:
    0.00 + 0.00 + 0.00 = 0.00

Round after aggregation:
    ROUND(0.012, 2) = 0.01
```

One-cent difference.

At enterprise scale, inconsistent rounding boundaries can create substantial reconciliation discrepancies.

Define where rounding legally and operationally occurs before changing aggregate order.

Use exact decimal types appropriate to the business domain rather than binary floating-point types for ordinary exact monetary calculations.

## **27.6 Debit and credit balancing**

Consider a simplified signed-amount ledger:

```
CREATE TABLE ledger_entries
(
    entry_id BIGINT PRIMARY KEY,

    journal_id BIGINT NOT NULL,

    account_id BIGINT NOT NULL,

    currency_code CHAR(3) NOT NULL,

    posting_sequence BIGINT NOT NULL,

    signed_amount DECIMAL(19,4) NOT NULL,

    posting_status VARCHAR(20) NOT NULL,

    UNIQUE(account_id, posting_sequence)
);
```

For a system whose accounting rules require each posted journal to balance within each currency:

```
SELECT
    journal_id,
    currency_code,

    SUM(signed_amount)
        AS imbalance

FROM ledger_entries

WHERE posting_status = 'posted'

GROUP BY
    journal_id,
    currency_code

HAVING SUM(signed_amount) <> 0;
```

An empty result is expected for the stated invariant.

This query detects violations. It does not enforce the invariant during concurrent journal posting.

A complete production ledger requires appropriate transactional posting controls, immutability rules and journal-level validation.

Multi-currency accounting can require additional accounting structures; the simple per-currency invariant above is a teaching assumption.

## **27.7 Running balance with an opening balance**

A common reporting mistake:

```
SELECT
    entry_id,
    posting_date,

    SUM(signed_amount) OVER
    (
        ORDER BY posting_date, entry_id

        ROWS BETWEEN
            UNBOUNDED PRECEDING
            AND CURRENT ROW
    ) AS balance

FROM ledger_entries

WHERE account_id = 1001
  AND posting_date >= '2026-12-01';
```

The WHERE filter removes all earlier history before the window calculation.

The result is a movement total since December 1, not necessarily the account balance.

Suppose:

```
Opening balance: 1,000
December movement: +100
Next movement:      -40
```

### **Opening balance versus period movement**

| Stage   | Movement | Actual balance | Period-only total |
| ------- | -------- | -------------- | ----------------- |
| Opening | —        | 1,000          | 0                 |
| Entry 1 | +100     | 1,100          | 100               |
| Entry 2 | -40      | 1,060          | 60                |

Corrected strategy:

```
WITH opening AS
(
    SELECT
        COALESCE(SUM(signed_amount), 0)
            AS opening_balance

    FROM ledger_entries

    WHERE account_id = 1001
      AND currency_code = 'SGD'
      AND posting_status = 'posted'
      AND posting_date < '2026-12-01'
),
period_entries AS
(
    SELECT
        entry_id,
        posting_date,
        posting_sequence,
        signed_amount

    FROM ledger_entries

    WHERE account_id = 1001
      AND currency_code = 'SGD'
      AND posting_status = 'posted'
      AND posting_date >= '2026-12-01'
      AND posting_date <  '2027-01-01'
)
SELECT
    p.entry_id,
    p.posting_date,
    p.signed_amount,

    o.opening_balance

    +

    SUM(p.signed_amount) OVER
    (
        ORDER BY
            p.posting_date,
            p.posting_sequence,
            p.entry_id

        ROWS BETWEEN
            UNBOUNDED PRECEDING
            AND CURRENT ROW

    ) AS running_balance

FROM period_entries p

CROSS JOIN opening o

ORDER BY
    p.posting_date,
    p.posting_sequence,
    p.entry_id;
```

Assume the actual ledger contains the `posting_date` column and that posting-date order is the intended accounting order.

If authoritative account-balance snapshots exist, they can provide the opening balance plus subsequent movements instead of requiring full historical aggregation.

That introduces snapshot-maintenance and consistency requirements.

## **27.8 Effective dates and recording dates**

Financial data may contain:

```
transaction_time
posting_time
value_date
settlement_date
recorded_at
```

These are not interchangeable.

A backdated journal can have a historical value date but a recent recording timestamp.

A rewrite that changes which timestamp controls the reporting population can alter financial meaning even when the execution plan improves.

For an as-of report, establish both the relevant business-effective cutoff and, when required, the knowledge/recording cutoff.

## **27.9 Reconciliation through anti joins**

Find internal payments that have no matching provider transaction.

```
SELECT
    p.payment_id,
    p.external_reference,
    p.amount,
    p.currency_code

FROM payments p

WHERE p.payment_status = 'settled'

AND NOT EXISTS
(
    SELECT 1

    FROM provider_settlements s

    WHERE s.provider_id = p.provider_id

      AND s.external_reference =
          p.external_reference

      AND s.currency_code =
          p.currency_code
);
```

The anti join detects absent matching records.

It does not detect mismatched amounts for records that do match.

That requires a separate comparison.

## **27.10 Reconcile independently aggregated populations**

```
WITH internal_totals AS
(
    SELECT
        provider_id,
        external_reference,
        currency_code,

        SUM(amount) AS internal_amount

    FROM payments

    WHERE payment_status = 'settled'

    GROUP BY
        provider_id,
        external_reference,
        currency_code
),
provider_totals AS
(
    SELECT
        provider_id,
        external_reference,
        currency_code,

        SUM(settlement_amount)
            AS provider_amount

    FROM provider_settlements

    GROUP BY
        provider_id,
        external_reference,
        currency_code
)
SELECT
    i.provider_id,
    i.external_reference,
    i.currency_code,

    i.internal_amount,
    p.provider_amount,

    i.internal_amount - p.provider_amount
        AS difference

FROM internal_totals i

JOIN provider_totals p

    ON p.provider_id = i.provider_id

   AND p.external_reference =
       i.external_reference

   AND p.currency_code =
       i.currency_code

WHERE i.internal_amount <> p.provider_amount;
```

This detects amount mismatches within matching reconciliation groups.

For complete reconciliation, add both unmatched directions using NOT EXISTS or an appropriate full outer join.

SQL Server and PostgreSQL support FULL OUTER JOIN.

MySQL requires an alternative, commonly a LEFT JOIN plus the unmatched opposite branch using UNION ALL.

Assume reconciliation keys and monetary amounts are non-NULL, or define explicit missing-value policies.

## **27.11 Financial consistency under concurrency**

Suppose a journal has two entries:

```
Debit:  +100
Credit: -100
```

An improperly synchronized report might observe one entry without the other, or observe different committed states across multiple report statements.

Avoid reading uncommitted financial data merely to reduce blocking.

Instead, select an appropriate consistency model:

| Engine       | Relevant mechanisms                                                |
| ------------ | ------------------------------------------------------------------ |
| SQL Server   | Appropriate locking isolation, RCSI or SNAPSHOT                    |
| PostgreSQL   | MVCC statement snapshots or transaction-level repeatable snapshots |
| MySQL InnoDB | Consistent reads and appropriate transaction isolation             |

Recall Lesson 12: different isolation levels provide different statement and transaction visibility guarantees.

Performance improvements must preserve the required financial reporting contract.

# **28. Complete six-table query transformation**

We now return to the six-table query that has served as our main learning scenario throughout Lessons 01–15.

This is where relational transformations, cardinality estimation, indexing, join algorithms, memory management and storage performance come together.

## **28.1 Database architecture**

## **28.2 Original query**

PostgreSQL version:

```
SELECT
    c.category_id,
    c.name AS category_name,

    COUNT(DISTINCT o.user_id)
        AS unique_buyers,

    SUM(oi.quantity * oi.unit_price)
        AS total_revenue,

    AVG(r.rating)
        AS avg_rating,

    COUNT(DISTINCT oi.product_id)
        AS products_sold

FROM orders o

JOIN users u
    ON u.user_id = o.user_id

JOIN order_items oi
    ON oi.order_id = o.order_id

JOIN products p
    ON p.product_id = oi.product_id

JOIN categories c
    ON c.category_id = p.category_id

JOIN reviews r
    ON r.product_id = oi.product_id

WHERE o.status = 'completed'

  AND o.created_at >=
      TIMESTAMP '2026-09-06 00:00:00'

  AND u.country_code IN ('SG', 'MY')

  AND u.tier IN ('premium', 'enterprise')

  AND p.is_published = TRUE

GROUP BY
    c.category_id,
    c.name

HAVING AVG(r.rating) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id

LIMIT 5;
```

The fixed date makes laboratory comparisons reproducible.

The SQL Server version requires `TOP (5)`, the applicable Boolean representation and a compatible timestamp literal. Cast integer ratings to a suitable decimal type before AVG if fractional-rating semantics are required.

## **28.3 Original cardinality investigation**

| Stage                | Estimated rows | Actual rows | Q-error |
| -------------------- | -------------- | ----------- | ------- |
| Eligible users       | 300            | 150,000     | 500×    |
| Eligible orders      | 1,200          | 600,000     | 500×    |
| Order items          | 3,600          | 1,800,000   | 500×    |
| Review-expanded join | 36,000         | 72,000,000  | 2,000×  |
| Category groups      | 500            | 3,500       | 7×      |
| HAVING output        | 150            | 1,240       | 8.27×   |
| Final output         | 5              | 5           | 1×      |

These are the established illustrative cardinalities from our earlier lessons.

### **Original intermediate row populations**

Eligible users

**150,000**

Eligible orders

**600,000**

Order items

**1,800,000**

Review join

**72,000,000**

Category groups

**3,500**

Final output

**5**

Logarithmic visual scale to make small and large intermediate populations visible together.

The query produces five records.

Yet it can require 72 million records to pass through its most expensive intermediate stage.

## **28.4 Identify the three independent problems**

| Problem               | Mechanism                             | Candidate solution                                   |
| --------------------- | ------------------------------------- | ---------------------------------------------------- |
| Cardinality error     | Correlated country/tier distribution  | Statistics and appropriate estimation strategies     |
| Excessive access work | Repeated noncovering lookups          | Composite and covering indexes                       |
| Relational fan-out    | Each sales line multiplied by reviews | Aggregate factorization or business-grain correction |

It is important not to confuse them.

An index can improve review lookups while leaving the 40-fold logical expansion intact.

Better statistics can improve the join strategy while leaving the incorrect revenue calculation intact.

A business-grain correction can remove unnecessary expansion while still benefiting from better indexes.

## **28.5 Step 1 — isolate eligible sales records**

```
WITH eligible_sales AS
(
    SELECT
        o.user_id,
        oi.product_id,
        p.category_id,

        oi.quantity * oi.unit_price
            AS revenue

    FROM orders o

    JOIN users u
        ON u.user_id = o.user_id

    JOIN order_items oi
        ON oi.order_id = o.order_id

    JOIN products p
        ON p.product_id = oi.product_id

    WHERE o.status = 'completed'

      AND o.created_at >= '2026-09-06'

      AND u.country_code IN ('SG', 'MY')

      AND u.tier IN ('premium', 'enterprise')

      AND p.is_published = TRUE
)
SELECT *
FROM eligible_sales;
```

The intended grain is one eligible sales item.

The CTE is a logical expression. Its written presence does not guarantee materialization or a particular access order.

## **28.6 Step 2 — identify relevant products**

```
WITH eligible_sales AS
(
    -- Eligible sales definition from above
),
eligible_products AS
(
    SELECT DISTINCT product_id

    FROM eligible_sales
)
SELECT product_id
FROM eligible_products;
```

Why is DISTINCT appropriate here?

The required grain is now one record per sold product.

It is intentional duplicate elimination, not an attempt to hide an incorrect join.

## **28.7 Step 3 — aggregate review information**

```
SELECT
    r.product_id,

    COUNT(*) AS review_count,

    COUNT(r.rating) AS rating_count,

    SUM(
        CAST(r.rating AS DECIMAL(20,6))
    ) AS rating_sum

FROM reviews r

GROUP BY r.product_id;
```

For a selective sales population, restrict this calculation to eligible product IDs.

The review summary must preserve the distinct states necessary for reconstructing the original SUM and AVG.

## **28.8 Exact-semantic transformation**

The following is a complete factorized version of the original query.

It preserves the original mathematical weighting, including its inflated revenue definition, under the stated assumptions.

```
WITH eligible_sales AS
(
    SELECT
        o.user_id,
        oi.product_id,
        p.category_id,

        oi.quantity * oi.unit_price
            AS revenue

    FROM orders o

    JOIN users u
        ON u.user_id = o.user_id

    JOIN order_items oi
        ON oi.order_id = o.order_id

    JOIN products p
        ON p.product_id = oi.product_id

    WHERE o.status = 'completed'
      AND o.created_at >= '2026-09-06'

      AND u.country_code IN ('SG', 'MY')
      AND u.tier IN ('premium', 'enterprise')

      AND p.is_published = TRUE
),
eligible_products AS
(
    SELECT DISTINCT product_id
    FROM eligible_sales
),
review_stats AS
(
    SELECT
        r.product_id,

        COUNT(*) AS review_count,

        COUNT(r.rating) AS rating_count,

        SUM(
            CAST(r.rating AS DECIMAL(20,6))
        ) AS rating_sum

    FROM reviews r

    JOIN eligible_products ep
        ON ep.product_id = r.product_id

    GROUP BY r.product_id
),
category_stats AS
(
    SELECT
        s.category_id,

        COUNT(DISTINCT s.user_id)
            AS unique_buyers,

        SUM(s.revenue * r.review_count)
            AS total_revenue,

        SUM(r.rating_sum)

            / NULLIF(SUM(r.rating_count), 0)

            AS avg_rating,

        COUNT(DISTINCT s.product_id)
            AS products_sold

    FROM eligible_sales s

    JOIN review_stats r
        ON r.product_id = s.product_id

    GROUP BY s.category_id
)
SELECT
    c.category_id,
    c.name AS category_name,

    cs.unique_buyers,
    cs.total_revenue,
    cs.avg_rating,
    cs.products_sold

FROM category_stats cs

JOIN categories c
    ON c.category_id = cs.category_id

WHERE cs.avg_rating > 4.0

ORDER BY
    cs.total_revenue DESC,
    c.category_id

LIMIT 5;
```

The inner join to review summaries preserves the original exclusion of products without reviews.

The final categories join assumes the category key is unique.

## **28.9 Mathematical equivalence proof**

For each sales item \\(i\\), define:

\\[ v_i=q_i p_i \\]

Where \\(q_i\\) is quantity and \\(p_i\\) is unit price.

Let \\(R_i\\) be the reviews matching its product.

The original revenue is:

\\[ \sum_i\sum\_{r\in R_i}v_i \\]

Since \\(v_i\\) is independent of the review record:

\\[ =\sum_i v_i|R_i| \\]

This is exactly the factorized revenue expression.

For the rating:

\\[ \operatorname{AVG}(rating) = \frac{\sum_i\sum\_{r\in R_i}rating_r} {\sum_i\operatorname{COUNT}\_{R_i}(rating)} \\]

Replace each inner review population with its precomputed sum and non-NULL count.

The resulting mathematical expression is unchanged.

Actual SQL equivalence must additionally account for numeric precision, overflow, NULL handling, constraints and floating-point evaluation order.

## **28.10 Business-corrected query**

Now define a different, more plausible business requirement:

> Report actual sales revenue from all eligible sales items. Calculate the ordinary review-weighted average over reviews of products sold in the corresponding category. Return the top five categories whose average rating exceeds four.

This does not weight sales revenue by review count.

It also does not weight the reviews by sales-item count.

The definition has changed deliberately.

```
WITH eligible_sales AS
(
    SELECT
        o.user_id,
        oi.product_id,
        p.category_id,

        oi.quantity * oi.unit_price
            AS revenue

    FROM orders o

    JOIN users u
        ON u.user_id = o.user_id

    JOIN order_items oi
        ON oi.order_id = o.order_id

    JOIN products p
        ON p.product_id = oi.product_id

    WHERE o.status = 'completed'
      AND o.created_at >= '2026-09-06'

      AND u.country_code IN ('SG', 'MY')
      AND u.tier IN ('premium', 'enterprise')

      AND p.is_published = TRUE
),
sales_by_category AS
(
    SELECT
        category_id,

        COUNT(DISTINCT user_id)
            AS unique_buyers,

        SUM(revenue)
            AS total_revenue,

        COUNT(DISTINCT product_id)
            AS products_sold

    FROM eligible_sales

    GROUP BY category_id
),
sold_products AS
(
    SELECT DISTINCT
        category_id,
        product_id

    FROM eligible_sales
),
ratings_by_category AS
(
    SELECT
        sp.category_id,

        AVG(
            CAST(r.rating AS DECIMAL(20,6))
        ) AS avg_rating

    FROM sold_products sp

    JOIN reviews r
        ON r.product_id = sp.product_id

    GROUP BY sp.category_id
)
SELECT
    c.category_id,
    c.name AS category_name,

    s.unique_buyers,
    s.total_revenue,
    r.avg_rating,
    s.products_sold

FROM sales_by_category s

JOIN ratings_by_category r
    ON r.category_id = s.category_id

JOIN categories c
    ON c.category_id = s.category_id

WHERE r.avg_rating > 4.0

ORDER BY
    s.total_revenue DESC,
    c.category_id

LIMIT 5;
```

This version includes eligible sales of products without reviews in the sales metrics. Categories without a qualifying non-NULL average rating are excluded by the final filter.

Whether that is the desired policy must be confirmed with the report owner.

## **28.11 Architecture of the corrected query**

## **28.12 Compare the three rating definitions**

| Version             | Revenue definition                      | Rating definition                  |
| ------------------- | --------------------------------------- | ---------------------------------- |
| Original            | Sales amount multiplied by review count | Sales-item × review weighted       |
| Exact factorization | Same as original                        | Same as original                   |
| Business-corrected  | Actual eligible sales revenue           | Review weighted over sold products |

Do not use the business-corrected query as an equivalent-result benchmark against the original.

The factorized query is the appropriate equivalent-result comparison.

The corrected query requires independent business validation.

## **28.13 Advanced optimization: use a narrower review summary**

If many reports query review statistics by product, consider a separately maintained summary:

```
CREATE TABLE product_review_summary
(
    product_id BIGINT PRIMARY KEY,

    review_count BIGINT NOT NULL,

    rating_count BIGINT NOT NULL,

    rating_sum DECIMAL(38,6)
);
```

Then retrieve appropriate product-level review state without repeatedly aggregating 20 million detailed reviews.

Possible maintenance approaches:

| Approach                                         | Trade-off                                             |
| ------------------------------------------------ | ----------------------------------------------------- |
| Transactional summary updates                    | Stronger freshness, more write contention             |
| Scheduled refresh                                | Simpler write path, bounded staleness                 |
| Incremental event-driven maintenance             | Scalable but requires consistency and recovery design |
| Materialized view or engine-specific alternative | Platform-specific eligibility and refresh behavior    |

A maintained summary is an architectural change, not merely a query rewrite.

Define freshness, consistency, rebuild and reconciliation procedures.

# **29. Before-and-after execution-plan analysis**

The following examples show how to connect the rewritten SQL to physical execution evidence.

The numerical plans and measurements are constructed for teaching purposes.

## **29.1 SQL Server — JOIN DISTINCT versus semi join**

Original:

```
SELECT DISTINCT u.user_id

FROM dbo.users u

JOIN dbo.orders o
    ON o.user_id = u.user_id

WHERE o.status = 'completed'
  AND u.country_code = 'SG';
```

Illustrative original plan:

```
Hash Match (Aggregate)
    Actual Rows: 150,000
    Memory Grant: 256 MiB
    Spill: applicable warning

    └─ Hash Match (Inner Join)
          Actual Rows: 6,000,000

          ├─ Users access
          └─ Orders access
```

Rewritten:

```
SELECT u.user_id

FROM dbo.users u

WHERE u.country_code = 'SG'

AND EXISTS
(
    SELECT 1

    FROM dbo.orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

Potential alternative:

```
Nested Loops (Left Semi Join)
    Actual Rows: 150,000

    ├─ Eligible users access
    └─ Index Seek on orders
          Executions: 150,000
          Stop after first qualifying match
```

| Metric                             | Original | Alternative  |
| ---------------------------------- | -------- | ------------ |
| Join output entering deduplication | 6M       | Not required |
| Final records                      | 150K     | 150K         |
| Illustrative logical reads         | 900K     | 450K         |
| Illustrative elapsed               | 8.4 s    | 1.9 s        |

This example assumes a unique user ID, appropriate indexes and a suitable selective semi-join implementation.

## **29.2 PostgreSQL — correlated aggregate decorrelation**

Original plan:

```
Seq Scan on users
  actual rows=150000 loops=1

  SubPlan 1

    -> Aggregate
         actual time=0.036..0.037
         rows=1 loops=150000

         -> Index Scan on orders
              actual rows=4 loops=150000
```

Approximate cumulative inner time:

\\[ 0.037\times150000=5550\text{ ms} \\]

After restricted preaggregation:

```
Hash Left Join
  actual rows=150000 loops=1

  -> Eligible users scan

  -> Hash
       -> HashAggregate
            Group Key: orders.user_id

            -> Eligible orders access
                 actual rows=600000
```

| Metric                              | Before | After            |
| ----------------------------------- | ------ | ---------------- |
| Repeated aggregate invocations      | 150K   | Bulk aggregation |
| Detail contributions                | 600K   | 600K             |
| Illustrative shared-buffer accesses | 1.5M   | 210K             |
| Illustrative elapsed                | 6.4 s  | 1.8 s            |

The important change is not necessarily fewer qualifying order contributions.

It is the elimination of repeated navigation and aggregate initialization.

## **29.3 MySQL — derived aggregation versus repeated scalar execution**

Before:

```
-> Scan eligible users
    -> Dependent scalar subquery
         -> Aggregate: sum(total_amount)
              -> Index lookup on orders
                   loops=150000
```

After:

```
-> Join users to order_summary
    -> Eligible users access
    -> Materialized grouped order summary
         -> Aggregate using eligible orders
```

Inspect:

```
EXPLAIN ANALYZE
SELECT ...;
```

Look for actual rows, loops, materialization operations and time spent in each relevant subtree.

Traditional EXPLAIN may show `DEPENDENT SUBQUERY`, while TREE output expresses the physical iterator structure differently.

## **29.4 Window rewrite of financial running balances**

Suppose one account contains 100,000 ledger entries.

| Metric                          | Correlated prefix SUM      | Ordered running SUM                       |
| ------------------------------- | -------------------------- | ----------------------------------------- |
| Modeled aggregate contributions | 5,000,050,000              | 100,000                                   |
| Growth behavior                 | Quadratic naive processing | Linear after ordered input                |
| Repeated index range access     | Potentially extensive      | Not inherently required                   |
| Additional Sort                 | Workload-dependent         | Required if suitable ordering unavailable |

Conceptual asymptotic growth comparison, not a measured runtime chart. The window strategy may additionally require sorting.

## **29.5 Complete six-table performance comparison**

| Measurement                 | Original | Index improvements | Factorized query with suitable indexes |
| --------------------------- | -------- | ------------------ | -------------------------------------- |
| Expanded downstream records | 72M      | 72M                | 1.8M                                   |
| Logical page accesses       | 18M      | 4M                 | 1.2M                                   |
| Temporary I/O               | 48 GiB   | 35 GiB             | 0.3 GiB                                |
| CPU time                    | 420 s    | 160 s              | 18 s                                   |
| Elapsed time                | 180 s    | 65 s               | 6 s                                    |

0 s50 s100 s150 s200 sOriginalIndex tuningCombined rewrite

Intermediate-row reduction

# **40×**

Temporary I/O reduction

# **160×**

Elapsed speedup

# **30×**

Again, these are illustrative measurements carried forward from our course scenario, not actual database benchmarks.

## **29.6 Why the combination works**

\#chatgpt-mermaid-\_r_du8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_du8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_du8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_du8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_du8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_du8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_du8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_du8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_du8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_du8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_du8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_du8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_du8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_du8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_du8\_ p{margin:0;}#chatgpt-mermaid-\_r_du8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_du8\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_du8\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_du8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_du8\_ .label text,#chatgpt-mermaid-\_r_du8\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_du8\_ .node rect,#chatgpt-mermaid-\_r_du8\_ .node circle,#chatgpt-mermaid-\_r_du8\_ .node ellipse,#chatgpt-mermaid-\_r_du8\_ .node polygon,#chatgpt-mermaid-\_r_du8\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_du8\_ .rough-node .label text,#chatgpt-mermaid-\_r_du8\_ .node .label text,#chatgpt-mermaid-\_r_du8\_ .image-shape .label,#chatgpt-mermaid-\_r_du8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_du8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_du8\_ .rough-node .label,#chatgpt-mermaid-\_r_du8\_ .node .label,#chatgpt-mermaid-\_r_du8\_ .image-shape .label,#chatgpt-mermaid-\_r_du8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_du8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_du8\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_du8\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_du8\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_du8\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_du8\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_du8\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_du8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_du8\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_du8\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_du8\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_du8\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_du8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_du8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_du8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_du8\_ .icon-shape,#chatgpt-mermaid-\_r_du8\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_du8\_ .icon-shape p,#chatgpt-mermaid-\_r_du8\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_du8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_du8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_du8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_du8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_du8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_du8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_du8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_du8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_du8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_du8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_du8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_du8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_du8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_du8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_du8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_du8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_du8\_ .node rect,#chatgpt-mermaid-\_r_du8\_ .node circle,#chatgpt-mermaid-\_r_du8\_ .node ellipse,#chatgpt-mermaid-\_r_du8\_ .node polygon,#chatgpt-mermaid-\_r_du8\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_du8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_du8\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_du8\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_du8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_du8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Correct relational grainSmaller intermediatepopulationsComposite and coveringindexesFewer access operationsAccurate statisticalinformationBetter physical plan choiceLower CPU and memorydemandReduced temporary I/O andwaitsImproved workloadthroughput

This is why advanced database performance engineering should not be reduced to indexing advice.

The complete solution can span the SQL language, relational algebra, optimizer, execution engine, storage engine and application architecture.

# **30. Practical laboratories**

These laboratories consolidate the concepts from Lesson 15.

They are hands-on implementation exercises, not a knowledge assessment.

Use a disposable database, compare equivalent results first, and then measure actual execution plans.

## **30.1 Common laboratory schema**

The following small deterministic fixture is designed to expose duplicate multiplicity, NULL behavior, aggregation errors, missing relationships and ordering ties.

Create these tables in SQL Server, PostgreSQL or MySQL:

```
CREATE TABLE lab_rw_users
(
    user_id INT PRIMARY KEY,

    country_code CHAR(2) NOT NULL,

    tier VARCHAR(20) NOT NULL
);
```

```
CREATE TABLE lab_rw_orders
(
    order_id INT PRIMARY KEY,

    user_id INT,

    status VARCHAR(20) NOT NULL,

    amount DECIMAL(14,2),

    created_at DATE NOT NULL
);
```

```
CREATE TABLE lab_rw_reviews
(
    review_id INT PRIMARY KEY,

    product_id INT NOT NULL,

    rating DECIMAL(5,2)
);
```

```
CREATE TABLE lab_rw_items
(
    item_id INT PRIMARY KEY,

    order_id INT NOT NULL,

    product_id INT NOT NULL,

    quantity INT NOT NULL,

    unit_price DECIMAL(14,2) NOT NULL
);
```

Populate:

```
INSERT INTO lab_rw_users

VALUES
    (1, 'SG', 'premium'),
    (2, 'SG', 'standard'),
    (3, 'MY', 'enterprise'),
    (4, 'MY', 'premium'),
    (5, 'US', 'standard');
```

```
INSERT INTO lab_rw_orders

VALUES
    (101, 1, 'completed', 100, '2026-12-01'),
    (102, 1, 'completed', 100, '2026-12-01'),
    (103, 1, 'pending',    50, '2026-12-02'),
    (104, 2, 'pending',    80, '2026-12-02'),
    (105, 3, 'completed', 200, '2026-12-03'),
    (106, 3, 'completed', NULL,'2026-12-04'),
    (107, NULL, 'pending', 90, '2026-12-04');
```

```
INSERT INTO lab_rw_items

VALUES
    (1, 101, 10, 2, 50),
    (2, 102, 10, 1, 100),
    (3, 105, 20, 1, 200),
    (4, 106, 30, 1, 40);
```

```
INSERT INTO lab_rw_reviews

VALUES
    (1, 10, 5),
    (2, 10, 4),
    (3, 10, NULL),
    (4, 20, 5),
    (5, 20, 3);
```

Important characteristics:

| Fixture property                   | Purpose                                    |
| ---------------------------------- | ------------------------------------------ |
| User 1 has duplicate order amounts | Demonstrate incorrect SUM(DISTINCT amount) |
| User 2 has no completed orders     | Semi-join and outer-join semantics         |
| Users 4 and 5 have no orders       | Empty relationship behavior                |
| Order 107 has a NULL user ID       | NOT IN behavior                            |
| Order 106 has a NULL amount        | Aggregate NULL behavior                    |
| Product 10 has a NULL rating       | COUNT(\*) versus COUNT(rating)             |
| Product 30 has no reviews          | Review-join exclusion                      |
| Orders 101 and 102 share a date    | Deterministic ordering and window peers    |

This fixture intentionally permits NULL references and does not enforce every production relationship.

Use it to verify transformation correctness before scaling experiments.

## **Laboratory 01 — Bag-equivalence testing**

Compare:

```
SELECT user_id
FROM lab_rw_orders
WHERE status = 'completed';
```

With:

```
SELECT DISTINCT user_id
FROM lab_rw_orders
WHERE status = 'completed';
```

Expected:

| Query                | Output     |
| -------------------- | ---------- |
| Original             | 1, 1, 3, 3 |
| DISTINCT alternative | 1, 3       |

Ordinary bidirectional EXCEPT cannot identify the multiplicity difference.

Use the grouped multiplicity comparison from Section 2 to detect it.

## **Laboratory 02 — Predicate pushdown**

Compare:

```
SELECT
    u.user_id,
    o.order_id

FROM lab_rw_users u

JOIN lab_rw_orders o
    ON o.user_id = u.user_id

WHERE u.country_code = 'SG'
  AND o.status = 'completed';
```

With:

```
SELECT
    u.user_id,
    o.order_id

FROM
(
    SELECT user_id

    FROM lab_rw_users

    WHERE country_code = 'SG'
) u

JOIN
(
    SELECT order_id, user_id

    FROM lab_rw_orders

    WHERE status = 'completed'
) o

ON o.user_id = u.user_id;
```

Expected matching order IDs: 101 and 102.

Inspect whether the optimizer already produces the same physical plan.

## **Laboratory 03 — Outer join predicate placement**

Execute:

```
SELECT
    u.user_id,
    o.order_id

FROM lab_rw_users u

LEFT JOIN lab_rw_orders o

    ON o.user_id = u.user_id
   AND o.status = 'completed';
```

Then:

```
SELECT
    u.user_id,
    o.order_id

FROM lab_rw_users u

LEFT JOIN lab_rw_orders o

    ON o.user_id = u.user_id

WHERE o.status = 'completed';
```

Expected:

| Variant            | Records |
| ------------------ | ------- |
| Predicate in ON    | 7       |
| Predicate in WHERE | 4       |

The first preserves every user, including users with no qualifying completed order.

The second excludes them.

## **Laboratory 04 — Projection width**

Use the larger `lab_index_orders` dataset from Lesson 14.

Compare:

```
SELECT *
FROM lab_index_orders

WHERE user_id = 1001

ORDER BY
    created_at DESC,
    order_id DESC;
```

With:

```
SELECT
    order_id,
    created_at,
    amount

FROM lab_index_orders

WHERE user_id = 1001

ORDER BY
    created_at DESC,
    order_id DESC;
```

Measure plan row width, sorting, result-transfer size and elapsed time.

These queries intentionally have different projections. The narrower version is only appropriate if the consumer does not require the removed columns.

## **Laboratory 05 — Join elimination**

Create a constrained parent/child fixture:

```
CREATE TABLE lab_rw_parent
(
    id INT PRIMARY KEY
);
```

```
CREATE TABLE lab_rw_child
(
    id INT PRIMARY KEY,

    parent_id INT NOT NULL,

    FOREIGN KEY(parent_id)

        REFERENCES lab_rw_parent(id)
);
```

```
INSERT INTO lab_rw_parent
VALUES (1), (2);
```

```
INSERT INTO lab_rw_child
VALUES (101, 1), (102, 2);
```

Compare:

```
SELECT c.id

FROM lab_rw_child c

JOIN lab_rw_parent p
    ON p.id = c.parent_id;
```

With:

```
SELECT id
FROM lab_rw_child;
```

Both return 101 and 102.

Inspect whether each engine removes the redundant join automatically.

## **Laboratory 06 — Semi join**

Compare:

```
SELECT DISTINCT u.user_id

FROM lab_rw_users u

JOIN lab_rw_orders o
    ON o.user_id = u.user_id

WHERE o.status = 'completed';
```

With:

```
SELECT u.user_id

FROM lab_rw_users u

WHERE EXISTS
(
    SELECT 1

    FROM lab_rw_orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

Expected: users 1 and 3.

Repeat against a larger workload to investigate whether semi-join execution eliminates downstream duplicate processing.

## **Laboratory 07 — COUNT versus EXISTS**

```
SELECT u.user_id

FROM lab_rw_users u

WHERE
(
    SELECT COUNT(*)

    FROM lab_rw_orders o

    WHERE o.user_id = u.user_id

) > 0;
```

Compare with:

```
SELECT u.user_id

FROM lab_rw_users u

WHERE EXISTS
(
    SELECT 1

    FROM lab_rw_orders o

    WHERE o.user_id = u.user_id
);
```

Expected: users 1, 2 and 3.

Use larger per-user order populations to observe potential early-exit behavior.

## **Laboratory 08 — NOT IN and NULL**

```
SELECT user_id

FROM lab_rw_users

WHERE user_id NOT IN
(
    SELECT user_id
    FROM lab_rw_orders
);
```

Expected: no records.

Now execute:

```
SELECT u.user_id

FROM lab_rw_users u

WHERE NOT EXISTS
(
    SELECT 1

    FROM lab_rw_orders o

    WHERE o.user_id = u.user_id
);
```

Expected: users 4 and 5.

The difference is caused by the NULL user reference in order 107.

## **Laboratory 09 — Anti-join equivalence**

Compare:

```
SELECT u.user_id

FROM lab_rw_users u

WHERE NOT EXISTS
(
    SELECT 1

    FROM lab_rw_orders o

    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

With:

```
SELECT u.user_id

FROM lab_rw_users u

LEFT JOIN lab_rw_orders o

    ON o.user_id = u.user_id
   AND o.status = 'completed'

WHERE o.order_id IS NULL;
```

Expected: users 2, 4 and 5.

The nonnullable primary key provides a reliable unmatched-record test.

## **Laboratory 10 — Correlated SUM decorrelation**

Original:

```
SELECT
    u.user_id,

    (
        SELECT SUM(o.amount)

        FROM lab_rw_orders o

        WHERE o.user_id = u.user_id
          AND o.status = 'completed'

    ) AS completed_total

FROM lab_rw_users u;
```

Alternative:

```
WITH totals AS
(
    SELECT
        user_id,
        SUM(amount) AS completed_total

    FROM lab_rw_orders

    WHERE status = 'completed'

    GROUP BY user_id
)
SELECT
    u.user_id,
    t.completed_total

FROM lab_rw_users u

LEFT JOIN totals t
    ON t.user_id = u.user_id;
```

Expected:

| User | Completed total |
| ---- | --------------- |
| 1    | 200             |
| 2    | NULL            |
| 3    | 200             |
| 4    | NULL            |
| 5    | NULL            |

Scale the fixture and compare actual execution counts.

## **Laboratory 11 — COUNT empty-input preservation**

```
WITH counts AS
(
    SELECT
        user_id,
        COUNT(*) AS order_count

    FROM lab_rw_orders

    GROUP BY user_id
)
SELECT
    u.user_id,

    COALESCE(c.order_count, 0)
        AS order_count

FROM lab_rw_users u

LEFT JOIN counts c
    ON c.user_id = u.user_id;
```

Expected:

```
User 1: 3
User 2: 1
User 3: 2
User 4: 0
User 5: 0
```

Remove COALESCE and observe the changed empty-relationship semantics.

## **Laboratory 12 — Scalar subquery cardinality**

Execute:

```
SELECT
    u.user_id,

    (
        SELECT o.amount

        FROM lab_rw_orders o

        WHERE o.user_id = u.user_id

    ) AS amount

FROM lab_rw_users u;
```

The query raises a multiple-row scalar-subquery error.

Replace the subquery with a deterministic latest-order selection if that is the intended requirement.

Do not confuse suppressing the cardinality error with preserving its original semantics.

## **Laboratory 13 — APPLY and LATERAL**

SQL Server:

```
SELECT
    u.user_id,
    o.order_id

FROM lab_rw_users u

OUTER APPLY
(
    SELECT TOP (1) order_id

    FROM lab_rw_orders o

    WHERE o.user_id = u.user_id

    ORDER BY
        created_at DESC,
        order_id DESC
) o;
```

PostgreSQL and MySQL:

```
SELECT
    u.user_id,
    o.order_id

FROM lab_rw_users u

LEFT JOIN LATERAL
(
    SELECT order_id

    FROM lab_rw_orders o

    WHERE o.user_id = u.user_id

    ORDER BY
        created_at DESC,
        order_id DESC

    LIMIT 1

) o ON TRUE;
```

Expected latest order IDs:

```
User 1: 103
User 2: 104
User 3: 106
User 4: NULL
User 5: NULL
```

Compare with the window-ranking alternative.

## **Laboratory 14 — CTE materialization**

PostgreSQL:

```
EXPLAIN (ANALYZE, BUFFERS)

WITH x AS MATERIALIZED
(
    SELECT *

    FROM lab_rw_orders
)
SELECT *
FROM x
WHERE user_id = 1;
```

Repeat with:

```
WITH x AS NOT MATERIALIZED
```

On a large indexed dataset, compare intermediate processing and access paths.

For SQL Server and MySQL, inspect ordinary CTE and derived-table plans rather than using the PostgreSQL-specific modifiers.

## **Laboratory 15 — Temporary-table phase separation**

Use the eligible-users pattern from Section 11.

Compare:

```
One complex statement

versus

Materialize eligible users
Create appropriate index/statistics
Execute dependent joins
```

Capture the total cost of both phases, including creation and maintenance of the intermediate table.

Do not compare only the second statement against the complete original query.

## **Laboratory 16 — Preaggregation**

```
WITH totals AS
(
    SELECT
        user_id,
        SUM(amount) AS total

    FROM lab_rw_orders

    WHERE status = 'completed'

    GROUP BY user_id
)
SELECT
    u.user_id,
    u.country_code,
    t.total

FROM totals t

JOIN lab_rw_users u
    ON u.user_id = t.user_id;
```

Compare against the corresponding join-first GROUP BY.

Expected:

```
User 1, SG, 200
User 3, MY, 200
```

Increase the number of detailed records per user and observe the join-input reduction.

## **Laboratory 17 — Detect review fan-out**

```
SELECT
    i.product_id,

    COUNT(*) AS joined_rows,

    SUM(i.quantity * i.unit_price)
        AS expanded_revenue

FROM lab_rw_items i

JOIN lab_rw_reviews r
    ON r.product_id = i.product_id

GROUP BY i.product_id;
```

Expected:

| Product | Joined rows | Expanded revenue |
| ------- | ----------- | ---------------- |
| 10      | 6           | 600              |
| 20      | 2           | 400              |

Product 30 is excluded because it has no reviews.

The actual item revenue before joining reviews is 440 across all three products.

## **Laboratory 18 — Exact aggregate factorization**

```
WITH review_stats AS
(
    SELECT
        product_id,
        COUNT(*) AS review_count,

        COUNT(rating) AS rating_count,
        SUM(rating) AS rating_sum

    FROM lab_rw_reviews

    GROUP BY product_id
)
SELECT
    i.product_id,

    SUM(
        i.quantity
        * i.unit_price
        * r.review_count
    ) AS expanded_revenue,

    SUM(r.rating_sum)

        / NULLIF(SUM(r.rating_count), 0)

        AS expanded_rating

FROM lab_rw_items i

JOIN review_stats r
    ON r.product_id = i.product_id

GROUP BY i.product_id;
```

Expected:

| Product | Expanded revenue | Average rating |
| ------- | ---------------- | -------------- |
| 10      | 600              | 4.5            |
| 20      | 400              | 4.0            |

Compare with the original expanded join using SUM and AVG.

## **Laboratory 19 — Correct business revenue**

```
SELECT
    product_id,

    SUM(quantity * unit_price)
        AS actual_revenue

FROM lab_rw_items

GROUP BY product_id;
```

Expected:

| Product | Actual revenue |
| ------- | -------------- |
| 10      | 200            |
| 20      | 200            |
| 30      | 40             |

Total: 440.

Compare this result with the inflated revenue in Laboratory 17.

The corrected result is intentionally different.

## **Laboratory 20 — SUM(DISTINCT) anti-pattern**

```
SELECT
    SUM(amount) AS actual_total,

    SUM(DISTINCT amount)
        AS distinct_amount_total

FROM lab_rw_orders

WHERE user_id = 1
  AND status = 'completed';
```

Expected:

```
Actual total:          200
Distinct amount total: 100
```

Identical monetary values do not imply duplicate transactions.

## **Laboratory 21 — UNION multiplicity**

```
SELECT user_id

FROM lab_rw_orders

WHERE status = 'completed'

UNION

SELECT user_id

FROM lab_rw_orders

WHERE status = 'pending';
```

Repeat using UNION ALL.

Record the complete output multiplicities, including NULL.

Inspect the applicable duplicate-elimination operators.

## **Laboratory 22 — OR decomposition**

Original:

```
SELECT order_id

FROM lab_rw_orders

WHERE user_id = 1
   OR status = 'pending';
```

Equivalent:

```
SELECT order_id

FROM lab_rw_orders

WHERE user_id = 1

UNION ALL

SELECT order_id

FROM lab_rw_orders

WHERE status = 'pending'

AND
(
    user_id <> 1
    OR user_id IS NULL
);
```

Expected IDs:

```
101, 102, 103, 104, 107
```

Remove the NULL-handling branch and observe that order 107 disappears.

## **Laboratory 23 — Conditional aggregation**

```
SELECT
    COUNT(*) AS total_orders,

    COUNT(
        CASE WHEN status = 'completed'
             THEN 1 END
    ) AS completed_orders,

    COUNT(
        CASE WHEN status = 'pending'
             THEN 1 END
    ) AS pending_orders

FROM lab_rw_orders;
```

Expected:

```
Total:      7
Completed:  4
Pending:    3
```

Compare with three independent aggregate queries.

## **Laboratory 24 — Running totals and window frames**

```
SELECT
    order_id,
    created_at,
    amount,

    SUM(amount) OVER
    (
        ORDER BY created_at, order_id

        ROWS BETWEEN
            UNBOUNDED PRECEDING
            AND CURRENT ROW
    ) AS running_total

FROM lab_rw_orders

WHERE user_id = 1;
```

Expected running totals: 100, 200, 250.

Then remove the tie-breaker and use a date-based RANGE frame.

Observe how the equal December 1 timestamps change peer accumulation.

## **Laboratory 25 — Top-N per group**

```
WITH ranked AS
(
    SELECT
        order_id,
        user_id,

        ROW_NUMBER() OVER
        (
            PARTITION BY user_id

            ORDER BY
                created_at DESC,
                order_id DESC
        ) AS rn

    FROM lab_rw_orders

    WHERE user_id IS NOT NULL
)
SELECT
    order_id,
    user_id

FROM ranked

WHERE rn <= 2;
```

Compare with APPLY or LATERAL using two records per user.

Ensure both versions have the same user population and unmatched-user policy.

## **Laboratory 26 — Keyset pagination**

Use the larger laboratory dataset from Lesson 14.

Retrieve the first page of 20 records using:

```
ORDER BY created_at DESC, order_id DESC
```

Capture the final timestamp and order ID from that page.

Retrieve the next page using the corresponding keyset predicate.

Compare against OFFSET 20.

Repeat at a deeper page.

Ensure both forms use a stable dataset for the equivalence comparison.

## **Laboratory 27 — Optional parameters**

Test the optional-user predicate against:

```
NULL parameter
Heavy-hitter user 1001
A user with very few records
A nonexistent user
```

Compare the plans generated by:

| Engine     | Experiment                                                 |
| ---------- | ---------------------------------------------------------- |
| SQL Server | Ordinary cached plan, RECOMPILE and applicable OPPO        |
| PostgreSQL | Custom versus generic prepared plan                        |
| MySQL      | Prepared optional predicate versus specialized query shape |

Record both compilation/planning and execution costs.

## **Laboratory 28 — Parameterized dynamic SQL**

Implement the search-query construction from Section 24.

Verify:

```
No optional filters
One optional filter
Multiple optional filters
NULL parameters
Special characters in parameter values
```

Keep all values separately parameterized.

Allowlist any selectable column names or ordering fragments.

## **Laboratory 29 — Scalar function rewrite**

Create the applicable revenue function from Section 25.

Compare:

```
SELECT
    user_id,
    fn_customer_revenue(user_id)
FROM users;
```

With the explicit grouped-revenue LEFT JOIN.

For SQL Server, also compare eligible inlining behavior with the diagnostic disabling hint.

Record actual function or subplan execution counts where observable, CPU time and elapsed time.

## **Laboratory 30 — Row-by-row versus set-based modification**

Prepare two identically populated disposable tables.

Apply the same 10,000 logical modifications through:

```
Strategy A:
    One SQL statement per record.

Strategy B:
    One set-based UPDATE.

Strategy C:
    Set-based batches of 1,000 records.
```

Measure transaction throughput, statement count, logging, CPU, lock retention and elapsed time.

Keep the transaction-boundary differences explicit.

## **Laboratory 31 — Financial reconciliation**

Create simplified internal payment and provider settlement tables.

Include:

```
One exactly matched payment
One missing provider payment
One missing internal payment
One amount mismatch
Repeated event records
Multiple currencies
```

Implement separate matched-difference and unmatched-record queries.

Verify that no payment is multiplied by its event population and that amounts are not aggregated across currencies without an explicit conversion policy.

## **Laboratory 32 — Complete anchor-query investigation**

Using the full six-table scenario, compare:

| Variant | Transformation                                    |
| ------- | ------------------------------------------------- |
| A       | Original query                                    |
| B       | Improved indexes                                  |
| C       | Improved indexes and statistics                   |
| D       | Explicit eligible-sales relation                  |
| E       | Review preaggregation and factorization           |
| F       | Temporary-table phase separation if beneficial    |
| G       | Combined equivalent-result optimization           |
| H       | Independently validated business-corrected report |

For variants A–G, verify result equivalence under the agreed numeric semantics.

Variant H has a different intended revenue and rating definition and must be validated separately.

## **30.2 Cross-engine profiling commands**

### **SQL Server**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
```

Capture actual graphical or XML execution plans.

### **PostgreSQL**

```
EXPLAIN
(
    ANALYZE,
    BUFFERS,
    SETTINGS,
    WAL
)
SELECT ...;
```

### **MySQL**

```
EXPLAIN ANALYZE
SELECT ...;
```

Also use:

```
EXPLAIN FORMAT=JSON
SELECT ...;
```

Remember that actual execution profiling runs the statement. For modifications, use a disposable environment and understand the transaction behavior.

## **30.3 Practical laboratory tracker**

### **Lesson 15 practical laboratories**

0 / 32 completed

01 — Bag equivalence

02 — Predicate pushdown

03 — Outer join predicates

04 — Projection width

05 — Join elimination

06 — Semi join

07 — COUNT versus EXISTS

08 — NOT IN and NULL

09 — Anti-join equivalence

10 — Correlated SUM

11 — COUNT empty-input semantics

12 — Scalar cardinality

13 — APPLY and LATERAL

14 — CTE materialization

15 — Temporary-table phases

16 — Preaggregation

17 — Review fan-out

18 — Aggregate factorization

19 — Correct business revenue

20 — SUM DISTINCT

21 — UNION multiplicity

22 — OR decomposition

23 — Conditional aggregation

24 — Window frames

25 — Top-N per group

26 — Keyset pagination

27 — Optional parameters

28 — Dynamic SQL

29 — Scalar functions

30 — Set-based modifications

31 — Financial reconciliation

32 — Complete anchor query

&#x20;Copy laboratory checklist

# **31. Production transformation framework**

## **31.1 Query optimization investigation sequence**

\#chatgpt-mermaid-\_r_e9c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_e9c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e9c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e9c\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e9c\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_e9c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_e9c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_e9c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_e9c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_e9c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_e9c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9c\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_e9c\_ p{margin:0;}#chatgpt-mermaid-\_r_e9c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9c\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9c\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_e9c\_ .label text,#chatgpt-mermaid-\_r_e9c\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9c\_ .node rect,#chatgpt-mermaid-\_r_e9c\_ .node circle,#chatgpt-mermaid-\_r_e9c\_ .node ellipse,#chatgpt-mermaid-\_r_e9c\_ .node polygon,#chatgpt-mermaid-\_r_e9c\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_e9c\_ .rough-node .label text,#chatgpt-mermaid-\_r_e9c\_ .node .label text,#chatgpt-mermaid-\_r_e9c\_ .image-shape .label,#chatgpt-mermaid-\_r_e9c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_e9c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_e9c\_ .rough-node .label,#chatgpt-mermaid-\_r_e9c\_ .node .label,#chatgpt-mermaid-\_r_e9c\_ .image-shape .label,#chatgpt-mermaid-\_r_e9c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_e9c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_e9c\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9c\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9c\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_e9c\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_e9c\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_e9c\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_e9c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_e9c\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_e9c\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_e9c\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9c\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_e9c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e9c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_e9c\_ .icon-shape,#chatgpt-mermaid-\_r_e9c\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_e9c\_ .icon-shape p,#chatgpt-mermaid-\_r_e9c\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_e9c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_e9c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_e9c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_e9c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_e9c\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_e9c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_e9c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_e9c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_e9c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_e9c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e9c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e9c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e9c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_e9c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_e9c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_e9c\_ .node rect,#chatgpt-mermaid-\_r_e9c\_ .node circle,#chatgpt-mermaid-\_r_e9c\_ .node ellipse,#chatgpt-mermaid-\_r_e9c\_ .node polygon,#chatgpt-mermaid-\_r_e9c\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_e9c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_e9c\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_e9c\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_e9c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e9c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Define business result andgrainCapture original actualexecution planIdentify expensiveintermediate processingUnnecessary logical work?Design relationaltransformationInvestigate access andruntime resourcesVerify result equivalenceEquivalent?Correct semantics or obtainchanged businessrequirementBenchmark representativeworkloadCheck concurrency andoperational impactControlled deployment andmonitoringYesNoNoYes

## **31.2 SQL rewriting decision matrix**

| Observed problem                        | Candidate transformation                          |
| --------------------------------------- | ------------------------------------------------- |
| Millions of records before filtering    | Predicate pushdown                                |
| Wide intermediate rows                  | Projection reduction                              |
| Unnecessary parent join                 | Constraint-proven join elimination                |
| JOIN followed by DISTINCT               | Semi join where appropriate                       |
| Missing related records                 | NOT EXISTS                                        |
| NOT IN unexpectedly returns nothing     | Investigate NULL semantics                        |
| Repeated correlated aggregate           | Restricted preaggregation                         |
| Repeated latest-record lookup           | APPLY/LATERAL or window ranking                   |
| Scalar subquery cardinality errors      | Verify uniqueness or define explicit selection    |
| Repeated expensive CTE computation      | Consider materialization                          |
| Major cardinality error between phases  | Consider temporary tables and statistics          |
| Many-to-many row explosion              | Aggregate independent relationships               |
| Repeated SUM or AVG over expanded join  | Mathematical factorization                        |
| Unnecessary duplicate elimination       | UNION ALL when proven equivalent                  |
| OR predicate preventing targeted access | Disjoint-branch decomposition                     |
| Multiple related aggregate scans        | Conditional aggregation                           |
| Repeated running-prefix calculation     | Running window aggregate                          |
| Expensive top-N per group               | Compare bulk ranking and ordered lookups          |
| Deep pagination                         | Keyset pagination                                 |
| Functions around indexed columns        | Searchable ranges or expression indexes           |
| Optional parameter plan regression      | Specialized query shapes or adaptive alternatives |
| Expensive scalar function calls         | Inlining or relational rewrite                    |
| Thousands of individual database calls  | Batched set-based processing                      |

## **31.3 Production benchmark template**

### **Before-and-after query transformation worksheet**

Default values use the constructed six-table teaching scenario. Replace them with your measured results.

**Original query**

Elapsed time (ms)

CPU time (ms)

Major intermediate rows

**Rewritten query**

Elapsed time (ms)

CPU time (ms)

Major intermediate rows

Elapsed speedup

# **30.00×**

CPU reduction

# **95.7%**

Row reduction

# **97.5%**

Result equivalence independently verified

Performance comparison is preliminary until the result contract has been verified.

&#x20;Copy benchmark as CSV

## **31.4 Production validation checklist**

### **Query transformation readiness**

0/14

Business grain explicitly defined

Original and rewritten output schemas compared

Duplicate multiplicities verified

NULL and empty-input semantics verified

Aggregate weighting preserved or deliberately corrected

Numeric precision, overflow and rounding verified

Ordering and tie-breaking deterministic

Transaction visibility and concurrency semantics reviewed

Actual execution plans captured

Representative parameter values tested

CPU, memory, reads and temporary I/O compared

Compilation and materialization overhead included

Write-side and locking consequences evaluated

Regression and rollback strategy prepared

&#x20;Copy validation checklist

# **32. Advanced SQL performance anti-patterns**

This is the consolidated anti-pattern reference for Lesson 15.

| Anti-pattern                                       | Preferred investigation                       |
| -------------------------------------------------- | --------------------------------------------- |
| SELECT \* everywhere                               | Required projection and row width             |
| JOIN all tables before aggregation                 | Earlier valid aggregation grain               |
| DISTINCT to hide duplicate joins                   | Correct relationship or semi join             |
| SUM(DISTINCT amount) to fix duplication            | Aggregate by transaction identity             |
| COUNT(\*) > 0 for existence                        | EXISTS                                        |
| NOT IN with nullable population                    | NULL-aware anti-join semantics                |
| LEFT JOIN followed by accidental right-side filter | Intended outer versus inner join              |
| Scalar subquery with nonunique relationship        | Uniqueness or explicit selection rule         |
| Arbitrary TOP 1 to suppress errors                 | Deterministic business ordering               |
| Correlated aggregate for every output row          | Bulk or restricted preaggregation             |
| Repeated costly CTE references                     | Materialization trade-off                     |
| Assuming every CTE materializes                    | Inspect actual plan                           |
| Assuming every CTE is inlined                      | Inspect actual plan                           |
| Materialize every intermediate result              | Account for storage and optimization barriers |
| AVG of AVG without weighting                       | Preserve sum and non-NULL count               |
| SUM after joining independent child collections    | Eliminate many-to-many fan-out                |
| UNION when duplicates are intentionally retained   | UNION ALL                                     |
| OR converted to overlapping UNION ALL branches     | Preserve disjoint multiplicities              |
| Self-join for every running total                  | Ordered window aggregate                      |
| Default window frame without checking peers        | Explicit frame and ordering                   |
| ROW_NUMBER and RANK used interchangeably           | Define tie behavior                           |
| Deep OFFSET pagination                             | Keyset access where appropriate               |
| Functions on indexed columns                       | Searchable predicates                         |
| Incompatible parameter types                       | Correct application binding                   |
| One plan for every optional filter                 | Parameter-aware or shape-aware optimization   |
| Concatenating raw input into dynamic SQL           | Safe parameter binding                        |
| Scalar function invoked for millions of rows       | Inlining or set-based processing              |
| N+1 application queries                            | Batched relational access                     |
| One enormous maintenance transaction               | Controlled batches where atomicity permits    |
| Summing multiple currencies                        | Currency grouping or defined conversion       |
| Running balance without opening balance            | Full history or validated opening state       |
| Uncommitted financial reporting for speed          | Appropriate consistency and isolation         |

# **33. Cross-engine query-rewriting cheat sheet**

## **33.1 Feature comparison**

| Feature                              | SQL Server 2022/2025              | PostgreSQL 18                    | MySQL 8.4                                 |
| ------------------------------------ | --------------------------------- | -------------------------------- | ----------------------------------------- |
| EXISTS / NOT EXISTS                  | Yes                               | Yes                              | Yes                                       |
| Semi/anti-join optimization          | Yes                               | Yes                              | Yes, eligible transformations             |
| CROSS APPLY / OUTER APPLY            | Yes                               | LATERAL alternative              | LATERAL alternative                       |
| LATERAL keyword                      | APPLY alternative                 | Yes                              | Yes                                       |
| Ordinary CTE                         | Yes                               | Yes                              | Yes                                       |
| MATERIALIZED CTE modifier            | No direct equivalent              | Yes                              | No direct equivalent                      |
| NOT MATERIALIZED modifier            | No direct equivalent              | Yes                              | No direct equivalent                      |
| Temporary tables                     | Yes                               | Yes                              | Yes                                       |
| Window functions                     | Yes                               | Yes                              | Yes                                       |
| Aggregate FILTER                     | CASE alternative                  | Yes                              | CASE alternative                          |
| DISTINCT ON                          | No                                | Yes                              | No                                        |
| EXCEPT                               | Yes                               | Yes                              | Yes                                       |
| EXCEPT ALL                           | No                                | Yes                              | Yes                                       |
| FULL OUTER JOIN                      | Yes                               | Yes                              | No native equivalent                      |
| Scalar UDF inlining                  | Eligible T-SQL functions          | Applicable SQL-function inlining | Different stored-function architecture    |
| Optional Parameter Plan Optimization | SQL Server 2025, eligible         | Different plan-cache mechanisms  | Different optimization mechanisms         |
| Custom versus generic prepared plans | Different plan-cache architecture | Yes                              | Different prepared-statement architecture |
| Prepared dynamic SQL                 | sp_executesql                     | Driver binding / EXECUTE USING   | PREPARE / EXECUTE                         |

## **33.2 Essential formulas**

| Concept                        | Formula or model                             |
| ------------------------------ | -------------------------------------------- |
| Join cardinality               | Sum of matching key-frequency products       |
| Intermediate data payload      | Row count × row width                        |
| Candidate amplification        | Examined records / qualifying records        |
| Correlated execution cost      | Outer records × average inner cost           |
| Decorrelation break-even       | Bulk cost / inner cost per record            |
| Many-to-many fan-out           | Product of independent matching child counts |
| Factorized SUM                 | Sum of measures × matching multiplicities    |
| Factorized AVG                 | Weighted sum / weighted non-NULL count       |
| Running prefix recomputation   | N(N+1)/2                                     |
| OFFSET traversal               | Offset + page size                           |
| Dynamic optional-filter shapes | At most 2 raised to optional-predicate count |
| Speedup                        | Original elapsed / rewritten elapsed         |
| CPU reduction                  | 1 − rewritten CPU / original CPU             |

These formulas are reasoning tools. Actual optimizer and executor algorithms include additional implementation-specific behavior.

# **34. Technical references**

## **SQL Server**

| Official documentation                                                                                                                                                   | Subject                               |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------- |
| [Scalar UDF Inlining](https://learn.microsoft.com/en-us/sql/relational-databases/user-defined-functions/scalar-udf-inlining?utm_source=chatgpt.com)                      | Function-to-relational transformation |
| [Intelligent Query Processing](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing?utm_source=chatgpt.com)               | Adaptive optimizer capabilities       |
| [Optional Parameter Plan Optimization](https://learn.microsoft.com/en-us/sql/relational-databases/performance/optional-parameter-optimization?utm_source=chatgpt.com)    | SQL Server 2025 optional predicates   |
| [Common Table Expressions](https://learn.microsoft.com/en-us/sql/t-sql/queries/with-common-table-expression-transact-sql?utm_source=chatgpt.com)                         | CTE behavior                          |
| [FROM, JOIN and APPLY](https://learn.microsoft.com/en-us/sql/t-sql/queries/from-transact-sql?utm_source=chatgpt.com)                                                     | Relational access semantics           |
| [sp_executesql](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-executesql-transact-sql?utm_source=chatgpt.com)                   | Parameterized dynamic SQL             |
| [OVER Clause](https://learn.microsoft.com/en-us/sql/t-sql/queries/select-over-clause-transact-sql?utm_source=chatgpt.com)                                                | Window partitions and frames          |
| [Execution Plan Operator Reference](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com) | Physical execution evidence           |

## **PostgreSQL**

| Official documentation                                                                                              | Subject                               |
| ------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [Table Expressions](https://www.postgresql.org/docs/18/queries-table-expressions.html?utm_source=chatgpt.com)       | Joins and LATERAL                     |
| [Subquery Expressions](https://www.postgresql.org/docs/18/functions-subquery.html?utm_source=chatgpt.com)           | EXISTS, IN and NULL semantics         |
| [WITH Queries](https://www.postgresql.org/docs/18/queries-with.html?utm_source=chatgpt.com)                         | CTE folding and materialization       |
| [Window Functions](https://www.postgresql.org/docs/18/functions-window.html?utm_source=chatgpt.com)                 | Ranking and aggregation               |
| [SELECT](https://www.postgresql.org/docs/18/sql-select.html?utm_source=chatgpt.com)                                 | DISTINCT ON and relational operations |
| [PREPARE](https://www.postgresql.org/docs/18/sql-prepare.html?utm_source=chatgpt.com)                               | Custom and generic plans              |
| [Query Planning Configuration](https://www.postgresql.org/docs/18/runtime-config-query.html?utm_source=chatgpt.com) | Planner controls                      |
| [EXPLAIN](https://www.postgresql.org/docs/18/sql-explain.html?utm_source=chatgpt.com)                               | Execution-plan diagnostics            |
| [SQL Functions](https://www.postgresql.org/docs/18/xfunc-sql.html?utm_source=chatgpt.com)                           | Function execution                    |
| [PL/pgSQL Statements](https://www.postgresql.org/docs/18/plpgsql-statements.html?utm_source=chatgpt.com)            | Dynamic EXECUTE                       |

## **MySQL**

| Official documentation                                                                                                                    | Subject                        |
| ----------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------ |
| [Subquery Optimization](https://dev.mysql.com/doc/refman/8.4/en/subquery-optimization.html?utm_source=chatgpt.com)                        | Relational subquery strategies |
| [Semijoin and Antijoin Transformations](https://dev.mysql.com/doc/refman/8.4/en/semijoins-antijoins.html?utm_source=chatgpt.com)          | Existence optimization         |
| [Correlated Subqueries](https://dev.mysql.com/doc/refman/8.4/en/correlated-subqueries.html?utm_source=chatgpt.com)                        | Eligible decorrelation         |
| [Lateral Derived Tables](https://dev.mysql.com/doc/refman/8.4/en/lateral-derived-tables.html?utm_source=chatgpt.com)                      | Parameterized relational input |
| [Derived Table Optimization](https://dev.mysql.com/doc/refman/8.4/en/derived-table-optimization.html?utm_source=chatgpt.com)              | Merging and materialization    |
| [Derived Condition Pushdown](https://dev.mysql.com/doc/refman/8.4/en/derived-condition-pushdown-optimization.html?utm_source=chatgpt.com) | Predicate transformation       |
| [Prepared Statements](https://dev.mysql.com/doc/refman/8.4/en/sql-prepared-statements.html?utm_source=chatgpt.com)                        | Parameter binding              |
| [Window Functions](https://dev.mysql.com/doc/refman/8.4/en/window-functions.html?utm_source=chatgpt.com)                                  | Analytical transformations     |
| [EXPLAIN Output](https://dev.mysql.com/doc/refman/8.4/en/explain-output.html?utm_source=chatgpt.com)                                      | Physical plan interpretation   |

**Validation scope:** I used SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 for continuity with our established course and checked version-specific optimizer mechanisms against official documentation. The execution plans and numerical performance examples are illustrative. The SQL laboratory scripts have not been executed against live instances of these three engines. The financial schemas are simplified teaching designs, not production-ready accounting implementations. I explicitly selected a review-weighted rating definition for the corrected e-commerce report; that business decision requires confirmation before deployment.

# **35. What you must remember from Lesson 15**

| Fundamental principle                               | Essential understanding                              |
| --------------------------------------------------- | ---------------------------------------------------- |
| SQL uses bag semantics                              | Duplicate multiplicity matters                       |
| SQL uses three-valued logic                         | NULL can invalidate apparent equivalences            |
| Predicate pushdown reduces rows                     | Push only where semantics permit                     |
| Projection pushdown reduces width                   | Narrower records reduce resource demand              |
| Join elimination requires proof                     | Keys and constraints establish correctness           |
| Semi joins express existence                        | Avoid unnecessary result multiplication              |
| Anti joins express absence                          | Understand nullable keys                             |
| Correlation is not always inefficient               | Compare targeted access with bulk processing         |
| Materialization is a trade-off                      | Reuse versus storage and optimization boundaries     |
| Preaggregation requires valid grain                 | Preserve necessary grouping information              |
| Fan-out affects correctness                         | Independent child relationships can multiply amounts |
| Aggregate factorization preserves mathematics       | Retain the necessary partial states                  |
| DISTINCT is not a universal repair                  | Deduplicate according to identity and intent         |
| Window functions can eliminate repeated computation | Frames and ordering must remain correct              |
| Dynamic SQL must be parameterized                   | Optimize query shape without sacrificing security    |
| Function abstraction can hide work                  | Inspect inlining and repeated execution              |
| Set-based processing reduces overhead               | Preserve transaction requirements                    |
| Financial correctness is nonnegotiable              | Preserve currency, precision, grain and visibility   |

**The most important principle of Lesson 15 is that the fastest database operation is often the one that no longer needs to be performed.**

A senior database engineer understands which work is necessary, which work can be eliminated and which transformations are mathematically and operationally safe.

# **Learning progress — Lessons 01–15**

01

Execution Plan Fundamentals

02

Reading Execution Plan Trees

03

Physical Access Operators

04

Join Algorithms

05

Sort, Aggregate, DISTINCT & Window Operators

06

Spool, Materialize & Memoize

07

Parallelism & Exchange Operators

08

Cardinality Estimation & Statistics

09

Cost-Based Optimization & Plan Search

10

Plan Caching & Adaptive Query Processing

11

Memory Architecture & Disk Spill Internals

12

CPU Scheduling, Waits & Runtime Diagnostics

13

Storage Engine, Logging & Recovery Internals

14

Advanced Index Engineering & Physical Design

15

Advanced SQL Rewriting & Relational Transformations

15 lessons covered. Practical laboratory completion and demonstrated proficiency remain separate.

**Execution engine**

Lessons 01–07

**Query optimizer**

Lessons 08–10

**Runtime resource engineering**

Lessons 11–12

**Storage and recovery**

Lesson 13

**Physical database design**

Lesson 14

**Relational transformations**

Lesson 15

# **Next lesson — Lesson 16**

## **Advanced Transaction Processing, Concurrency Control, Isolation Levels & MVCC Internals**

Lesson 12 introduced locking, blocking, deadlocks and runtime waits. Lesson 13 introduced transaction logging and recovery.

Lesson 16 will connect these mechanisms to the theory and implementation of correct concurrent transaction processing.

This is particularly important for enterprise banking, payment processing, financial ledgers, inventory systems and distributed applications.

### **Lesson 16 roadmap**

| Topic                             | Deep-dive focus                                             |
| --------------------------------- | ----------------------------------------------------------- |
| ACID internals                    | Atomicity, consistency, isolation and durability            |
| Transaction state machines        | Begin, execute, commit, abort and rollback                  |
| Transaction schedules             | Serial and concurrent execution                             |
| Conflict serializability          | Precedence graphs and cycle detection                       |
| Concurrency anomalies             | Dirty reads, lost updates, nonrepeatable reads and phantoms |
| Write skew                        | Snapshot-isolation anomalies                                |
| Read skew                         | Inconsistent multi-record observations                      |
| Two-phase locking                 | Growing and shrinking lock phases                           |
| Strict 2PL                        | Lock retention and recoverable schedules                    |
| Lock hierarchy                    | Shared, exclusive, update and intention locks               |
| Predicate and range locking       | Phantom protection                                          |
| SQL Server isolation              | READ COMMITTED, RCSI, SNAPSHOT and SERIALIZABLE             |
| PostgreSQL MVCC                   | xmin, xmax, snapshots and transaction visibility            |
| PostgreSQL SSI                    | Serializable Snapshot Isolation                             |
| InnoDB MVCC                       | Read views, undo chains and consistent reads                |
| InnoDB locking                    | Record, gap, next-key and insert-intention locks            |
| Optimistic concurrency            | Version-based conditional updates                           |
| Pessimistic concurrency           | Explicit locking and conflict control                       |
| Lock escalation                   | Granularity and contention trade-offs                       |
| Deadlock graphs                   | Cycle detection and transaction retry                       |
| Transaction retries               | Safe, bounded retry strategies                              |
| Idempotency                       | Duplicate-request protection                                |
| Financial transaction correctness | Transfers, balances and double-entry posting                |
| Transactional outbox              | Reliable event publication                                  |
| Concurrency performance           | Throughput, contention and transaction duration             |
| Execution-plan interaction        | How access paths influence lock footprints                  |
| Practical laboratories            | Multi-session concurrency experiments                       |

Start Lesson 16 — Advanced Transaction Processing&#x20;
