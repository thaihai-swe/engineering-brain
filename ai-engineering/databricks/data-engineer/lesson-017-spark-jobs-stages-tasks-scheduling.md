# **Lesson 17 — Spark SQL Architecture, Catalyst Optimizer & Query Planning**

Spark SQL is not simply a SQL interface built on top of distributed computing. It is a query compilation, optimization and execution subsystem that transforms declarative expressions into distributed physical operations.

In Lessons 13–16, we studied how Spark executes distributed tasks, schedules stages, exchanges partitioned data, allocates memory and spills intermediate results.

In this lesson, we study the subsystem that determines **what operations Spark should execute in the first place, in what order, and using which physical algorithms.**

# **1. Learning objectives and prerequisites**

## **1.1 Learning objectives**

By the end of this lesson, you should understand the complete journey from a SQL statement or DataFrame expression to distributed execution.

| Engineering domain      | Technical coverage                                                      |
| ----------------------- | ----------------------------------------------------------------------- |
| Query compilation       | SQL parsing, ANTLR, expressions and logical plans                       |
| Semantic analysis       | Catalog resolution, attribute binding, expression IDs and type coercion |
| Logical optimization    | Catalyst trees, transformation rules and fixed-point execution          |
| Cost-based optimization | Statistics, selectivity, cardinality and join ordering                  |
| Physical planning       | Physical operators, strategies, distribution and ordering               |
| Distributed execution   | Exchanges, stages, tasks and shuffle                                    |
| CPU optimization        | Tungsten, whole-stage code generation and Photon                        |
| Runtime optimization    | Adaptive Query Execution                                                |
| Diagnostics             | EXPLAIN modes and execution-plan investigation                          |
| Implementation          | Standalone Python relational algebra and rule-based optimizer           |

## **1.2 Relationship to previous lessons**

Lesson 13

**Distributed computing**

Partitioned data processing

Lesson 14

**Execution and scheduling**

Jobs, stages and tasks

Lesson 15

**Partitioning and shuffle**

Data distribution between operators

Lesson 16

**Memory management**

Operator working memory and spill

Lesson 17

**Catalyst and query planning**

Choosing and optimizing those operations

The distinction between planning and execution is fundamental:

- Catalyst determines which operations should be performed.
- Spark's scheduler determines how distributed work is organized.
- Executors perform the actual computation.
- Memory management and shuffle services support that computation.

## **1.3 Certification relevance**

This lesson establishes foundations for DataFrame transformations, Spark SQL, join selection, query performance, partitioning and execution diagnostics.

The depth goes beyond typical Databricks Data Engineer Associate examination requirements. We are studying Spark as an engineering system, not merely learning its APIs.

# **2. Spark SQL fundamentals and terminology**

## **2.1 Declarative versus imperative programming**

Consider a banking requirement:

> Calculate the daily net amount of posted transactions for each currency.

An imperative Python implementation explicitly describes how to process the records.

```python
from collections import defaultdict
from decimal import Decimal

totals = defaultdict(Decimal)

for transaction in transactions:
    if transaction["status"] != "POSTED":
        continue

    key = (
        transaction["business_date"],
        transaction["currency"]
    )

    amount = Decimal(transaction["amount"])

    if transaction["direction"] == "DEBIT":
        amount = -amount

    totals[key] += amount
```

A SQL implementation describes the required result.

```sql
SELECT
    business_date,
    currency,
    SUM(signed_amount) AS net_amount
FROM banking_silver.transactions
WHERE status = 'POSTED'
GROUP BY
    business_date,
    currency;
```

SQL does not explicitly specify:

- Which partitions to read.
- Which physical aggregation algorithm to use.
- How much memory to allocate.
- Whether to perform partial aggregation.
- How to distribute the data between workers.
- Whether to generate specialized execution code.

The query engine makes these decisions.

## **2.2 SQL and DataFrame equivalence**

The corresponding PySpark expression is:

```python
from pyspark.sql import functions as F

result = (
    transactions
    .filter(F.col("status") == "POSTED")
    .groupBy("business_date", "currency")
    .agg(
        F.sum("signed_amount").alias("net_amount")
    )
)
```

Both interfaces can produce equivalent Catalyst logical plans.

SQL statement

DataFrame API

Catalyst logical plan

Shared optimization and planning subsystem

Distributed physical execution

The DataFrame API does not inherently execute faster than equivalent SQL. Performance depends primarily on the resulting plans and runtime behavior.

## **2.3 Essential terminology**

| Term              | Meaning                                                 |
| ----------------- | ------------------------------------------------------- |
| Expression        | Computation producing a value                           |
| Predicate         | Boolean-valued expression used in conditions            |
| Relation          | Logical tabular data source                             |
| Attribute         | Named, typed column reference                           |
| Logical operator  | Describes a relational operation                        |
| Physical operator | Implements an execution algorithm                       |
| Logical plan      | Tree describing what must be computed                   |
| Physical plan     | Tree describing how to compute it                       |
| Rule              | Transformation applied to a plan or expression          |
| Strategy          | Mechanism for producing physical plan alternatives      |
| Statistics        | Estimated data properties used during planning          |
| Cardinality       | Number of rows or distinct values, depending on context |
| Selectivity       | Fraction of rows satisfying a condition                 |
| Exchange          | Physical operation establishing required distribution   |

## **2.4 Relational algebra**

Catalyst's logical operators are closely related to relational algebra.

| Operation   | Notation               | Spark equivalent                            |
| ----------- | ---------------------- | ------------------------------------------- |
| Selection   | \\(\sigma_p(R)\\)      | Filter                                      |
| Projection  | \\(\pi_A(R)\\)         | Project                                     |
| Join        | \\(R\bowtie S\\)       | Join                                        |
| Aggregation | \\(\gamma\_{G,F}(R)\\) | Aggregate                                   |
| Union       | \\(R\cup S\\)          | Union, with appropriate duplicate semantics |
| Ordering    | \\(\tau_A(R)\\)        | Sort                                        |
| Rename      | \\(\rho(R)\\)          | Alias                                       |

SQL generally uses bag semantics, meaning duplicate rows are retained unless explicitly removed. Classical relational algebra is commonly defined using sets.

This distinction matters when proving optimizer transformations correct.

# **3. Problem statement — Why Spark needs a query optimizer**

Suppose our banking system executes the following query:

```sql
SELECT
    t.business_date,
    t.currency,
    SUM(t.signed_amount) AS net_amount
FROM transactions AS t
JOIN accounts AS a
    ON t.account_id = a.account_id
WHERE t.status = 'POSTED'
    AND t.currency = 'SGD'
    AND a.account_status = 'ACTIVE'
GROUP BY
    t.business_date,
    t.currency;
```

Assume the following illustrative enterprise workload:

| Property                    | Transactions | Accounts  |
| --------------------------- | ------------ | --------- |
| Rows                        | 200 million  | 5 million |
| Average row width           | 240 bytes    | 160 bytes |
| Required columns            | 5            | 2         |
| Relevant filter selectivity | 20%          | 80%       |

A naive execution engine could read every column, join every record, filter the joined output and finally aggregate it.

An optimizer attempts to reduce unnecessary work.

**Naive plan**

Read all columns

Join full inputs

Apply filters

Project columns

Aggregate

**Optimized plan**

Read required columns

Filter each input

Join reduced inputs

Partial aggregation

Final aggregation

## **3.1 Data reduction mathematics**

Original transaction data volume:

\\[ 200,000,000\times240=48\ GB \\]

After filtering to 20% of the rows:

\\[ 200,000,000\times0.2=40,000,000 \\]

Assume projection reduces the working row width to 64 bytes.

\\[ 40,000,000\times64=2.56\ GB \\]

Modeled reduction in transaction-side data presented to the join:

\\[ 1-\frac{2.56}{48}=94.67\\% \\]

Original logical data volume

48 GB

After filtering and projection

2.56 GB

Illustrative uncompressed logical byte model, not measured storage or shuffle traffic.

This reduction can influence network transfer, memory allocation, spill volume and CPU processing.

However, the optimizer must preserve query semantics.

The fundamental optimization contract is:

\\[ \llbracket P\_{original}\rrbracket = \llbracket P\_{optimized}\rrbracket \\]

Where the brackets represent the observable result of executing a plan.

For financial systems, a faster plan that changes monetary totals is incorrect.

# **4. Spark SQL internal architecture**

## **4.1 Complete query compilation pipeline**

**SQL text / DataFrame expressions**

User-facing query interface

**Parser / logical plan construction**

Syntax and expression trees

**Unresolved logical plan**

Names not fully bound

**Analyzer**

Catalog, attributes, functions and types

**Analyzed logical plan**

Resolved and semantically valid

**Catalyst Optimizer**

Rule-based and cost-based transformations

**Optimized logical plan**

Equivalent reduced computation

**SparkPlanner**

Physical strategy selection

**Physical plan preparation**

Exchange, ordering and execution preparation

**Execution engine**

JVM operators, code generation or Photon

**Adaptive Query Execution**

Applicable runtime plan adjustments

**Scheduler and executors**

Distributed stages, tasks and results

Conceptual compilation sequence. AQE interacts with execution and query-stage materialization rather than acting as a single terminal compilation pass.

## **4.2 SparkSession**

`SparkSession` is the principal entry point for structured Spark workloads.

```python
from pyspark.sql import SparkSession

spark = (
    SparkSession.builder
    .appName("BankingQueryEngineering")
    .getOrCreate()
)
```

In Databricks notebooks, a session is normally provided automatically.

Conceptually, a conventional SparkSession interacts with:

```plaintext
SparkSession
├── SharedState
│   ├── CacheManager
│   └── Shared catalog-related state
├── SessionState
│   ├── SQLConf
│   ├── SQL parser
│   ├── Analyzer
│   ├── Optimizer
│   ├── Planner
│   └── Session catalog
└── SparkContext
    ├── DAGScheduler
    ├── TaskScheduler
    └── Executor coordination
```

This describes conventional Spark architecture. Spark Connect introduces a client-server boundary, and Databricks extends the architecture with platform-specific services.

## **4.3 QueryExecution**

`QueryExecution` coordinates the successive representations of a structured query.

Important representations include:

```plaintext
logical
analyzed
withCachedData
optimizedPlan
sparkPlan
executedPlan
```

Conceptually:

| Representation   | Responsibility                       |
| ---------------- | ------------------------------------ |
| `logical`        | Original logical plan                |
| `analyzed`       | Resolved and validated logical plan  |
| `withCachedData` | Applicable cached-plan substitutions |
| `optimizedPlan`  | Optimized logical plan               |
| `sparkPlan`      | Selected physical plan               |
| `executedPlan`   | Prepared physical execution plan     |

Some stages are evaluated lazily.

Calling an action causes the necessary planning and execution work to occur. Other operations, including schema inspection or explanation, can trigger analysis or planning without executing the entire dataset.

## **4.4 SQL parsing and ANTLR**

Apache Spark SQL uses ANTLR-generated parsing components.

Consider:

```sql
SELECT currency, SUM(amount)
FROM transactions
WHERE status = 'POSTED'
GROUP BY currency;
```

The parser processes lexical tokens and grammatical structures.

```plaintext
SELECT
IDENTIFIER(currency)
COMMA
IDENTIFIER(SUM)
LEFT_PAREN
IDENTIFIER(amount)
RIGHT_PAREN
FROM
IDENTIFIER(transactions)
WHERE
IDENTIFIER(status)
EQUAL
STRING_LITERAL('POSTED')
GROUP
BY
IDENTIFIER(currency)
```

The parse tree is subsequently translated into Catalyst expressions and logical operators.

SQL textLexerToken streamANTLR parserParse treeAST builderCatalyst logical plan

Relevant upstream components include `SqlBaseLexer.g4`, `SqlBaseParser.g4`, `AbstractSqlParser` and `AstBuilder`.

## **4.5 Syntax errors versus analysis errors**

A syntax error occurs when the SQL text violates the grammar.

```sql
SELECT FROM WHERE;
```

An analysis error can occur even when the SQL is grammatically valid.

```sql
SELECT nonexistent_column
FROM transactions;
```

The parser may successfully construct a logical plan, but the Analyzer cannot resolve the requested attribute.

An execution error is different again. For example, an invalid value may cause a cast to fail during execution under ANSI semantics.

| Failure phase         | Example                                                  |
| --------------------- | -------------------------------------------------------- |
| Parsing               | Invalid SQL grammar                                      |
| Analysis              | Unknown column or ambiguous reference                    |
| Optimization/planning | Unsupported or invalid plan transformation               |
| Execution             | Invalid runtime cast, resource exhaustion or I/O failure |

# **5. Catalyst internals — TreeNode, expressions and semantic analysis**

## **5.1 Catalyst architecture**

Catalyst is Spark SQL's extensible query analysis and optimization framework.

Its architecture relies heavily on immutable trees, Scala pattern matching, recursive transformations and collections of optimization rules.

```plaintext
Catalyst
├── Trees
│   └── TreeNode
├── Expressions
│   ├── Literal
│   ├── AttributeReference
│   ├── Add
│   ├── EqualTo
│   └── AggregateExpression
├── Logical plans
│   ├── Project
│   ├── Filter
│   ├── Join
│   └── Aggregate
├── Analysis
│   └── Analyzer
├── Optimization
│   └── Optimizer
└── Rules
    └── RuleExecutor
```

Catalyst is not exclusively a cost-based optimizer. It combines semantic analysis, rule-based optimization and applicable cost-based decisions.

## **5.2 TreeNode abstraction**

`TreeNode` provides foundational tree-manipulation capabilities.

Conceptually, a tree node exposes:

```scala
abstract class TreeNode[BaseType] {
    def children: Seq[BaseType]

    // Tree traversal and transformation operations
}
```

This is a simplified representation, not the actual complete Spark class.

Consider the expression:

```sql
amount * exchange_rate + fee
```

Expression tree for a monetary calculation.

The expression can be represented as:

```scala
Add(
    Multiply(
        AttributeReference("amount", ...),
        AttributeReference("exchange_rate", ...)
    ),
    AttributeReference("fee", ...)
)
```

Tree representations allow the optimizer to reason about expression structure rather than treating SQL as arbitrary text.

## **5.3 Tree traversal**

Two important traversal directions are top-down and bottom-up.

**Top-down traversal**

Visit the parent before its descendants.

**Bottom-up traversal**

Transform descendants before their parent.

Spark exposes tree transformation mechanisms such as `transformDown` and `transformUp`, alongside specialized traversal methods.

Bottom-up traversal is particularly useful when a parent expression can be simplified only after its children have been simplified.

For example:

```plaintext
Add(
    Multiply(2, 3),
    4
)
```

First simplify multiplication:

```plaintext
Add(6, 4)
```

Then simplify addition:

```plaintext
Literal(10)
```

## **5.4 Catalyst expressions**

Expressions describe value-producing computations.

| Expression         | Example                         |
| ------------------ | ------------------------------- |
| Literal            | `100`                           |
| AttributeReference | `amount`                        |
| Add                | `amount + fee`                  |
| Multiply           | `amount * rate`                 |
| EqualTo            | `currency = 'SGD'`              |
| And                | `posted AND active`             |
| IsNull             | `amount IS NULL`                |
| Cast               | `CAST(amount AS DECIMAL(20,4))` |
| Alias              | `amount AS transaction_amount`  |
| CaseWhen           | `CASE WHEN ... END`             |

Expressions have properties that influence optimization.

```plaintext
dataType
nullable
deterministic
foldable
references
resolved
```

For example:

| Expression       | Deterministic | Foldable |
| ---------------- | ------------- | -------- |
| `10 + 20`        | Yes           | Yes      |
| `amount + 20`    | Yes           | No       |
| `rand()`         | No            | No       |
| `amount IS NULL` | Yes           | No       |

A deterministic expression is not necessarily foldable. It may still depend on input rows.

## **5.5 Logical plan trees**

Consider:

```sql
SELECT currency, SUM(amount)
FROM transactions
WHERE status = 'POSTED'
GROUP BY currency;
```

A simplified logical plan is:

```plaintext
Aggregate
  grouping: currency
  expressions: currency, SUM(amount)
  |
  Filter
    condition: status = 'POSTED'
    |
    Relation: transactions
```

Logical plans describe relational operations without necessarily specifying their physical algorithms.

For example, a logical `Join` does not inherently mean a broadcast hash join or sort-merge join.

## **5.6 Unresolved logical plans**

Immediately after parsing, references may not yet have concrete data types or catalog identities.

Illustrative parsed plan:

```plaintext
'Aggregate ['currency],
    ['currency, 'SUM('amount)]
+- 'Filter ('status = POSTED)
   +- 'UnresolvedRelation [transactions]
```

The apostrophe notation commonly appears in Spark plan displays for unresolved expressions and operators.

At this point, Spark may not know:

- Which table named `transactions` is intended.
- Whether `currency` exists.
- The type and precision of `amount`.
- Which implementation of `SUM` should be used.
- Whether the grouping expression is valid.

## **5.7 Analyzer**

The Analyzer transforms unresolved logical plans into resolved logical plans.

Its responsibilities include:

| Responsibility       | Example                                       |
| -------------------- | --------------------------------------------- |
| Relation resolution  | Resolve a table through a catalog             |
| Attribute resolution | Bind `amount` to an actual output column      |
| Function resolution  | Resolve `SUM` to an aggregate function        |
| Alias resolution     | Resolve applicable named expressions          |
| Type coercion        | Insert required casts                         |
| Aggregate resolution | Validate grouping and aggregate expressions   |
| Window resolution    | Resolve partitioning and ordering expressions |
| Semantic validation  | Reject invalid or ambiguous operations        |

## **5.8 Catalog resolution and Unity Catalog**

Our governed banking hierarchy from Lesson 11 provides the catalog context.

```sql
SELECT *
FROM workspace.banking_silver.transactions;
```

UnresolvedRelation

Catalog and namespace resolution

Catalogworkspace

Schemabanking_silver

Tabletransactions

Resolved relation and typed output attributes

The Databricks catalog integration must also enforce applicable governance and authorization requirements.

Catalyst optimization does not bypass Unity Catalog access controls.

## **5.9 AttributeReference and expression IDs**

Column names alone are insufficient to identify attributes.

Consider:

```sql
SELECT
    t.account_id,
    a.account_id
FROM transactions t
JOIN accounts a
    ON t.account_id = a.account_id;
```

Both columns have the same visible name.

Catalyst distinguishes their identities using expression IDs.

Illustrative plan:

```plaintext
Join Inner, (account_id#12 = account_id#47)
:- Relation [account_id#12, amount#13]
+- Relation [account_id#47, account_type#48]
```

Here:

```plaintext
account_id#12 ≠ account_id#47
```

An `ExprId` contains an identifier and JVM identity information in conventional Spark implementations.

Expression IDs help preserve correct attribute binding during transformations.

They are not database primary keys, persistent column IDs or stable identifiers across independent query executions.

## **5.10 Type coercion**

Consider:

```sql
SELECT amount + 1
FROM transactions;
```

Assume:

```plaintext
amount: DECIMAL(20,4)
1:      INTEGER
```

The Analyzer determines compatible arithmetic types and may insert casts.

Conceptually:

```plaintext
Add(
    amount,
    Cast(1, compatible_decimal_type)
)
```

For decimal addition, a common Spark precision calculation is:

\\[ s=\max(s_1,s_2) \\]

\\[ p=\max(p_1-s_1,p_2-s_2)+s+1 \\]

For:

```plaintext
DECIMAL(20,4) + DECIMAL(18,2)
```

The preliminary result is:

\\[ s=\max(4,2)=4 \\]

\\[ p=\max(16,16)+4+1=21 \\]

Result:

```plaintext
DECIMAL(21,4)
```

Spark's maximum supported decimal precision is 38. Additional precision adjustment and overflow behavior depend on the operation and applicable SQL configuration.

For banking workloads, implicit conversion to floating-point arithmetic must be treated carefully.

```python
from pyspark.sql import functions as F

df = df.withColumn(
    "amount",
    F.col("amount").cast("decimal(20,4)")
)
```

## **5.11 SQL NULL semantics**

SQL uses three-valued logic:

```plaintext
TRUE
FALSE
UNKNOWN
```

| Expression       | Result            |
| ---------------- | ----------------- |
| `TRUE AND NULL`  | NULL              |
| `FALSE AND NULL` | FALSE             |
| `TRUE OR NULL`   | TRUE              |
| `FALSE OR NULL`  | NULL              |
| `NULL = NULL`    | NULL              |
| `NULL IS NULL`   | TRUE              |
| `NULL <=> NULL`  | TRUE in Spark SQL |

A `WHERE` condition retains rows only when the predicate evaluates to TRUE.

This is critical for optimizer correctness.

For example:

```sql
amount = amount
```

Cannot always be replaced by TRUE because nullable amounts can produce UNKNOWN.

## **5.12 Analyzer execution sequence**

Semantic validationResolution rulesCatalogAnalyzerSQL parserUser querySemantic validationResolution rulesCatalogAnalyzerSQL parserUser querySQL statementUnresolved logical planResolve relationSchema and relation metadataResolve attributes and functionsUpdated logical planApply type coercionTyped expressionsValidate analyzed planValid plan or analysis errorResolved logical representation

# **6. Catalyst logical optimization and RuleExecutor**

## **6.1 Rule-based optimization**

A rule transforms one plan into an equivalent plan.

\\[ Rule:P\rightarrow P' \\]

Subject to:

\\[ Result(P)=Result(P') \\]

A conceptual Scala rule might resemble:

```scala
object RemoveIdentityProjection
    extends Rule[LogicalPlan] {

    def apply(plan: LogicalPlan): LogicalPlan = {
        plan.transformUp {
            case Project(projectList, child)
                if projectList == child.output =>
                    child
        }
    }
}
```

This is educational pseudocode illustrating Spark-style pattern matching, not a replacement for Spark's actual projection-elimination rules.

## **6.2 RuleExecutor**

`RuleExecutor` organizes rules into batches and controls their execution strategies.

```plaintext
RuleExecutor
├── Batch A
│   ├── Rule 1
│   └── Rule 2
├── Batch B
│   ├── Rule 3
│   ├── Rule 4
│   └── Rule 5
└── Batch C
    └── Rule 6
```

Common execution strategies include:

| Strategy   | Behavior                                                          |
| ---------- | ----------------------------------------------------------------- |
| Once       | Execute the batch once                                            |
| FixedPoint | Repeat until the plan stabilizes or an iteration limit is reached |

The Analyzer and Optimizer both use rule-execution infrastructure, but their rules serve different purposes.

## **6.3 Fixed-point execution**

Suppose the initial plan is:

```plaintext
Project(currency)
  Filter(TRUE AND currency = 'SGD')
    Project(currency, amount)
      Scan(transactions)
```

A simplification rule removes the constant TRUE:

```plaintext
Project(currency)
  Filter(currency = 'SGD')
    Project(currency, amount)
      Scan(transactions)
```

Predicate movement produces:

```plaintext
Project(currency)
  Project(currency, amount)
    Filter(currency = 'SGD')
      Scan(transactions)
```

Projection collapsing produces:

```plaintext
Project(currency)
  Filter(currency = 'SGD')
    Scan(transactions)
```

Column pruning and applicable source pushdown may further reduce the scan.

0

**Iteration 0**Original plan

1

**Iteration 1**Simplify expressions

2

**Iteration 2**Move eligible predicates

3

**Iteration 3**Collapse projections and prune columns

4

**Iteration 4**No structural change — fixed point

Illustrative convergence sequence, not an actual Spark rule-execution trace.

Fixed-point condition:

\\[ P\_{i+1}=P_i \\]

Rule design must avoid uncontrolled oscillation.

For example, two incompatible rules could repeatedly transform:

```plaintext
A → B → A → B
```

Iteration limits protect against nontermination, but they do not make an incorrectly designed rule correct.

## **6.4 Predicate pushdown**

Predicate pushdown moves eligible filtering operations closer to the data source.

Before:

```plaintext
Filter(currency = SGD)
  Project(currency, amount)
    Scan(transactions)
```

After:

```plaintext
Project(currency, amount)
  Filter(currency = SGD)
    Scan(transactions)
```

Potential benefits include fewer rows passed between operators, smaller join inputs and reduced downstream memory demand.

There are two important forms.

| Type                           | Meaning                                            |
| ------------------------------ | -------------------------------------------------- |
| Logical predicate pushdown     | Move filters through eligible logical operators    |
| Data-source predicate pushdown | Delegate supported filtering to the storage reader |

These are related but not equivalent.

A filter can move close to a scan without the underlying storage format being able to skip physical data.

## **6.5 Parquet predicate pushdown**

Consider:

```sql
SELECT amount
FROM transactions
WHERE currency = 'SGD';
```

A Parquet reader may use applicable metadata and supported predicates to avoid reading or decoding irrelevant data.

### **Illustrative Parquet row-group elimination**

**Row group 1**

Min EUR · Max EUR

Skip

**Row group 2**

Min SGD · Max SGD

Read

**Row group 3**

Min USD · Max USD

Skip

**Row group 4**

Min GBP · Max USD

Read

Predicate: currency = 'SGD'. Overlapping minimum and maximum statistics do not prove that a matching row exists.

Delta Lake can additionally perform applicable file-level data skipping using transaction-log statistics.

Distinguish the following mechanisms:

| Mechanism                    | Elimination granularity                     |
| ---------------------------- | ------------------------------------------- |
| Partition pruning            | Storage partitions                          |
| Delta data skipping          | Data files                                  |
| Parquet statistics filtering | Row groups and applicable reader structures |
| Row filtering                | Individual decoded records                  |

## **6.6 Predicate pushdown through joins**

For an inner join:

\\[ \sigma\_{p(R)}(R\bowtie S) = \sigma\_{p(R)}(R)\bowtie S \\]

Provided the predicate references only \\(R\\) and the transformation preserves applicable expression semantics.

Example:

```sql
SELECT *
FROM transactions t
JOIN accounts a
    ON t.account_id = a.account_id
WHERE t.currency = 'SGD';
```

The transaction-side filter can generally be moved before the inner join.

**Before**

Filter SGD

Inner join

Transactions

Accounts

**After**

Inner join

Filter SGD

Transactions

Accounts

Outer joins require additional care.

Moving a predicate across a left outer join can change whether unmatched rows are preserved.

Catalyst must consider null rejection, join type and attribute dependencies.

## **6.7 Column pruning**

Column pruning removes attributes that are not required by downstream operators.

Original scan:

```plaintext
transaction_id
account_id
amount
currency
direction
event_at
posted_at
operation
source_version
status
```

Query:

```sql
SELECT currency, SUM(amount)
FROM transactions
WHERE status = 'POSTED'
GROUP BY currency;
```

Required source columns:

```plaintext
currency
amount
status
```

The status column remains necessary to evaluate the filter even though it is absent from the final output.

For our banking reconciliation calculation, the required fields additionally include `posted_at` and `direction`.

Column dependency analysis must distinguish columns required for output from columns required internally for predicate evaluation.

## **6.8 Constant folding**

Constant folding evaluates eligible constant expressions during optimization.

Before:

```sql
SELECT amount * (2 + 3)
FROM transactions;
```

After:

```sql
SELECT amount * 5
FROM transactions;
```

For 200 million records, a naive per-row implementation could perform 200 million redundant additions.

The actual savings depend on code generation and other compiler optimizations.

Constant folding must preserve SQL type, overflow and error semantics.

## **6.9 Null propagation**

Examples of potentially simplifiable expressions:

```sql
CAST(NULL AS DECIMAL(20,4))
```

```sql
NULL + amount
```

```sql
ISNULL(NULL)
```

For null-intolerant operations, known null inputs can allow simplification.

However, not every function is null-intolerant.

```sql
COALESCE(NULL, 100)
```

Returns 100, not NULL.

## **6.10 Boolean simplification**

Examples:

\\[ p\land TRUE=p \\]

\\[ p\lor FALSE=p \\]

\\[ p\land FALSE=FALSE \\]

These identities also hold for the corresponding SQL three-valued logic expressions.

Additional care is required for nondeterministic expressions and expressions that can raise runtime errors.

## **6.11 Projection elimination and collapsing**

Consider:

```python
a = transactions.select(
    "currency",
    "amount",
    "status"
)

b = a.select(
    "currency",
    "amount"
)

c = b.select("currency")
```

A simplified logical plan:

```plaintext
Project(currency)
  Project(currency, amount)
    Project(currency, amount, status)
      Scan
```

After eligible projection collapsing:

```plaintext
Project(currency)
  Scan
```

The optimizer cannot blindly collapse every projection. Aliases, nondeterministic expressions, expression duplication and evaluation cost can affect the transformation.

## **6.12 Constraint propagation**

Suppose an inner join establishes:

```plaintext
transactions.account_id = accounts.account_id
```

And the transaction input has:

```plaintext
transactions.account_id = 'A001'
```

The optimizer may infer:

```plaintext
accounts.account_id = 'A001'
```

Mathematically:

\\[ a=b\land a=c\Rightarrow b=c \\]

In SQL, constraint inference must account for nullability and applicable relational semantics.

## **6.13 Important Catalyst rules**

| Rule or rule family           | Purpose                          |
| ----------------------------- | -------------------------------- |
| `PushDownPredicates`          | Move eligible predicates         |
| `ColumnPruning`               | Remove unused attributes         |
| `ConstantFolding`             | Evaluate eligible constants      |
| `NullPropagation`             | Simplify known null behavior     |
| `BooleanSimplification`       | Simplify Boolean expressions     |
| `CollapseProject`             | Combine eligible projections     |
| `CombineFilters`              | Combine compatible filters       |
| `InferFiltersFromConstraints` | Derive additional filters        |
| `EliminateOuterJoin`          | Simplify outer joins where valid |
| `ReorderJoin`                 | Reorganize eligible joins        |
| `CostBasedJoinReorder`        | Cost-based join-order selection  |

The precise batches, ordering and availability of rules vary across Spark versions and Databricks Runtime implementations.

# **7. Statistics, cardinality estimation and cost-based optimization**

## **7.1 Why statistics matter**

Logical equivalence does not imply equal execution cost.

Consider three relations:

```plaintext
Transactions: 200 million rows
Accounts:       5 million rows
Customers:      2 million rows
```

Possible join orders include:

\\[ (T\bowtie A)\bowtie C \\]

\\[ T\bowtie(A\bowtie C) \\]

The best order depends on filters, cardinalities, row widths, join-key distribution and available physical algorithms.

## **7.2 Statistics architecture**

Spark logical plans can expose estimated statistics.

Conceptually:

```plaintext
Statistics
├── sizeInBytes
├── rowCount
└── attributeStats
    ├── distinctCount
    ├── nullCount
    ├── min
    ├── max
    ├── avgLen
    ├── maxLen
    └── histogram, where available
```

Not every plan or table has every statistic available.

Missing or stale statistics can reduce the quality of planning decisions.

## **7.3 Cardinality estimation**

For a filter:

\\[ N\_{out}=N\_{in}\times Sel(p) \\]

Where \\(Sel(p)\\) is the estimated selectivity.

Suppose:

```plaintext
Transactions: 200 million
Distinct currencies: 5
```

Under a uniform distribution assumption:

\\[ Sel(currency='SGD')=\frac15=0.2 \\]

Estimated output:

\\[ 200,000,000\times0.2=40,000,000 \\]

Uniformity is an assumption, not a guarantee.

Our actual 20,000-row normal banking fixture contains 7,221 SGD transactions.

Actual selectivity:

\\[ \frac{7221}{20000}=36.105\\% \\]

Uniform estimate:

\\[ 20000/5=4000 \\]

Estimation error factor:

\\[ \frac{7221}{4000}=1.80525 \\]

The actual result is approximately 1.81 times the uniform estimate.

## **7.4 Actual normal-workload currency distribution**

Transaction count

Uniform estimate

02K4K6K8KSGDUSDJPYEURGBP

The SGD count was directly confirmed by this lesson's execution. The other currency counts are carried forward from our earlier workload analysis.

This illustrates why uniform selectivity assumptions can be inaccurate even for a simple currency predicate.

## **7.5 Multiple predicate selectivity**

For independent predicates:

\\[ Sel(A\land B)=Sel(A)Sel(B) \\]

Suppose:

```plaintext
SGD selectivity:      0.36
Posted selectivity:   0.95
```

Estimated combined selectivity:

\\[ 0.36\times0.95=0.342 \\]

However, currency and status may be correlated.

For example, if one currency's settlement network has more pending transactions, the independence assumption may be incorrect.

The true relationship is:

\\[ P(A\cap B)=P(A)P(B\mid A) \\]

## **7.6 Join cardinality estimation**

A common simplified equality-join model is:

\\[ |R\bowtie S| \approx \frac{|R||S|} {\max(V(R,k),V(S,k))} \\]

Where \\(V(R,k)\\) is the number of distinct join-key values.

Example:

| Property             | Transactions | Accounts  |
| -------------------- | ------------ | --------- |
| Rows                 | 200,000,000  | 5,000,000 |
| Distinct account IDs | 5,000,000    | 5,000,000 |

Estimated join cardinality:

\\[ \frac{200,000,000\times5,000,000} {5,000,000} =200,000,000 \\]

This is reasonable for a complete many-to-one join with matching keys.

The estimate can fail when keys are skewed, domains do not overlap, keys contain nulls or supposedly unique keys contain duplicates.

## **7.7 Cardinality estimation error propagation**

Suppose a query contains three joins, and each estimated intermediate cardinality is underestimated by a factor of two relative to the corresponding conditional estimate.

An illustrative multiplicative model gives:

\\[ Error\_{combined}=2^3=8 \\]

Such errors can influence:

- Join strategy.
- Broadcast eligibility.
- Memory requirements.
- Shuffle partition sizing.
- Intermediate materialization.
- Join order.

The exact propagation is workload-dependent.

## **7.8 Query cost model**

A general distributed execution cost model can be written as:

\\[ C= w_cC\_{CPU} +w_iC\_{IO} +w_nC\_{network} +w_mC\_{memory} +w_sC\_{spill} \\]

This is an engineering model, not Spark Catalyst's exact internal cost formula.

A simplified time model is:

\\[ T\approx \frac{B\_{read}}{BW\_{read}} + \frac{B\_{shuffle}}{BW\_{network}} + \frac{Operations}{CPU\_{rate}} + T\_{spill} \\]

Real execution overlaps CPU, network and I/O. Wall-clock time also depends on task concurrency and critical paths.

## **7.9 Interactive cardinality and broadcast sizing**

### **Query cardinality and relation-size calculator**

Input rows

20 million

Predicate selectivity20%

Projected row width

64 bytes

Illustrative broadcast threshold

10 MiB

Estimated filtered rows

# **4,000,000**

Estimated relation size

# **244.14 MiB**

**Estimated size exceeds the selected threshold.**

Size eligibility alone does not guarantee a broadcast join. Join type, hints, statistics, runtime constraints and memory safety also matter.

## **7.10 Cost-based join reordering**

For \\(n\\) relations, the number of possible left-deep join orders can grow factorially.

\\[ Orders=n! \\]

| Relations | Permutations |
| --------- | ------------ |
| 3         | 6            |
| 5         | 120          |
| 8         | 40,320       |
| 10        | 3,628,800    |

Optimizers use pruning, heuristics, dynamic programming and search limits rather than exhaustively exploring every possible physical execution tree.

A dynamic-programming recurrence can be expressed conceptually as:

\\[ Best(S)= \min\_{A\cup B=S} \left[ Best(A)+Best(B)+JoinCost(A,B) \right] \\]

Subject to valid join relationships and optimizer search constraints.

Spark's cost-based join reorder implementation uses statistics and bounded dynamic-programming search for eligible join graphs.

## **7.11 Statistics collection**

On supported Spark SQL tables:

```sql
ANALYZE TABLE
workspace.banking_silver.transactions
COMPUTE STATISTICS;
```

Column statistics:

```sql
ANALYZE TABLE
workspace.banking_silver.transactions
COMPUTE STATISTICS FOR COLUMNS
account_id,
currency,
status;
```

Inspect estimated statistics:

```sql
EXPLAIN COST
SELECT
    currency,
    SUM(signed_amount)
FROM workspace.banking_silver.transactions
GROUP BY currency;
```

Databricks support and automatic statistics behavior depend on table type, compute and runtime.

These statements are prepared laboratory examples, not executed cloud commands.

## **7.12 Relevant conventional Spark configurations**

| Configuration                            | Responsibility                            |
| ---------------------------------------- | ----------------------------------------- |
| `spark.sql.cbo.enabled`                  | Enable applicable cost-based optimization |
| `spark.sql.cbo.joinReorder.enabled`      | Enable cost-based join reordering         |
| `spark.sql.cbo.joinReorder.dp.threshold` | Limit eligible dynamic-programming search |
| `spark.sql.statistics.histogram.enabled` | Enable applicable histogram collection    |
| `spark.sql.autoBroadcastJoinThreshold`   | Automatic broadcast-size threshold        |

Inspect effective runtime settings rather than assuming upstream defaults apply unchanged to Databricks.

# **8. Physical planning, execution operators, code generation and AQE**

## **8.1 Logical versus physical operators**

A logical operator describes a computation.

A physical operator selects an algorithm that implements it.

| Logical operator | Possible physical implementations                                        |
| ---------------- | ------------------------------------------------------------------------ |
| Filter           | `FilterExec`                                                             |
| Project          | `ProjectExec`                                                            |
| Aggregate        | `HashAggregateExec`, `SortAggregateExec`, `ObjectHashAggregateExec`      |
| Join             | Broadcast hash, shuffled hash, sort-merge or nested-loop implementations |
| Sort             | `SortExec`                                                               |
| Relation         | File scan, batch scan or other scan operators                            |
| Limit            | Local limit, global limit or specialized top-N execution                 |

Databricks Photon may implement supported operations using different native physical operators.

## **8.2 SparkStrategy**

A physical planning strategy examines logical operators and produces candidate physical implementations.

Conceptually:

```scala
abstract class SparkStrategy {

    def apply(
        plan: LogicalPlan
    ): Seq[SparkPlan]
}
```

For an eligible equality join, planning may consider:

```plaintext
Logical Join
├── BroadcastHashJoinExec
├── ShuffledHashJoinExec
└── SortMergeJoinExec
```

Spark physical planning uses strategy ordering, statistics, hints and algorithm-specific conditions.

It should not be described as an unrestricted exhaustive cost-based search over every possible physical plan.

## **8.3 SparkPlan**

`SparkPlan` is the base abstraction for conventional Spark SQL physical operators.

It participates in:

```plaintext
Physical output attributes
Child physical operators
Output partitioning
Output ordering
Required child distribution
Required child ordering
Execution metrics
Execution entry points
```

Representative physical execution methods include row-based and applicable columnar execution paths.

## **8.4 Distribution and partitioning**

Distribution describes what data placement an operator requires.

Partitioning describes how its child output is actually organized.

| Distribution requirement  | Meaning                                             |
| ------------------------- | --------------------------------------------------- |
| `UnspecifiedDistribution` | No particular distribution required                 |
| `AllTuples`               | All rows must be available in one partition         |
| `ClusteredDistribution`   | Equal grouping keys must be appropriately colocated |
| `OrderedDistribution`     | Required ordering-related distribution              |
| `BroadcastDistribution`   | Required broadcast representation                   |

Corresponding partitioning representations can include:

```plaintext
HashPartitioning
RangePartitioning
SinglePartition
RoundRobinPartitioning
UnknownPartitioning
BroadcastPartitioning
```

## **8.5 EnsureRequirements**

`EnsureRequirements` is an important physical preparation rule.

It helps establish the distribution and ordering requirements of physical operators.

Suppose a sort-merge join requires both inputs to be partitioned compatibly by `account_id` and sorted by that key.

If the children do not satisfy these requirements, Spark may insert exchanges and sorts.

SortMergeJoin(account_id)

Sort(account_id)

Shuffle Exchange

Transactions

Sort(account_id)

Shuffle Exchange

Accounts

Physical plan shown from parent to children. Data flows upward during the computation.

The exchange operators connect directly to our Lesson 15 shuffle architecture.

## **8.6 Exchange insertion and stage boundaries**

Consider:

```python
transactions.groupBy(
    "business_date",
    "currency"
).sum("signed_amount")
```

A conventional physical plan might resemble:

```plaintext
HashAggregate
  keys: business_date, currency
  functions: final_sum
  |
  Exchange
    hashpartitioning(business_date, currency)
    |
    HashAggregate
      functions: partial_sum
      |
      Scan
```

Execution:

### **Distributed aggregation**

Map task 0Partial sum

Map task 1Partial sum

Map task 2Partial sum

Shuffle exchange — group-key partitioning

Reduce task 0Final sum

Reduce task 1Final sum

Reduce task 2Final sum

A physical exchange is therefore not just a plan-display annotation. It represents a potentially expensive distributed data movement requirement.

## **8.7 Join algorithm comparisons**

| Algorithm                  | Main resource requirement                   | Typical use                                         |
| -------------------------- | ------------------------------------------- | --------------------------------------------------- |
| Broadcast hash join        | Build-side memory and broadcast transfer    | Small eligible build relation                       |
| Shuffled hash join         | Shuffle and per-partition hash state        | Suitable partitioned equality joins                 |
| Sort-merge join            | Shuffle, sorting and merge processing       | Large equality-join inputs                          |
| Broadcast nested-loop join | Broadcast plus pairwise comparisons         | Certain non-equality or unsupported hash conditions |
| Cartesian product          | Potentially very large pairwise computation | Explicit or necessary cross joins                   |

## **8.8 Broadcast hash join cost example**

Assume:

```plaintext
Fact relation:       40 GiB
Dimension relation:  20 MiB
Executors:           20
```

A simplified replication-volume estimate is:

\\[ 20\times20=400\ MiB \\]

A full shuffle of the fact relation could involve tens of GiB of logical shuffle data.

Broadcasting may therefore be attractive.

However, the actual network transfer depends on broadcast implementation and topology. The in-memory hash representation may also be substantially larger than the serialized dimension size.

## **8.9 Sort-merge join cost**

For two unsorted inputs:

\\[ C\_{sortmerge} \approx C\_{shuffle}(R) +C\_{shuffle}(S) +C\_{sort}(R) +C\_{sort}(S) +C\_{merge} \\]

The local sorting cost is approximately:

\\[ O(n\log n) \\]

The merge traversal is approximately linear in input size plus output-generation cost.

When both inputs contain repeated join keys, output cardinality can dominate execution cost.

## **8.10 Whole-stage code generation**

Traditional interpreted operator pipelines can introduce repeated virtual method calls and intermediate object handling.

Whole-stage code generation fuses supported physical operators into generated JVM code.

**Separate operators**

Scan

Operator boundary

Filter

Operator boundary

Project

Operator boundary

Aggregate

**Fused execution**

Generated Java execution pipeline

Read row

Evaluate predicate

Compute projection

Update aggregate

Reduced intermediate operator overhead where fusion is supported.

## **8.11 Generated Java code**

Consider:

```python
df.filter(
    F.col("amount") > 100
).select(
    (F.col("amount") * 2).alias("adjusted")
)
```

A conceptual generated loop could resemble:

```java
while (input.hasNext()) {
    InternalRow row = input.next();

    boolean isNull = row.isNullAt(0);

    if (!isNull) {
        long amount = row.getLong(0);

        if (amount > 100L) {
            long adjusted = amount * 2L;

            // Write or pass the result downstream.
        }
    }
}
```

Actual generated code contains runtime-specific types, null handling, mutable state, row writers and operator-specific logic.

The example assumes a long-valued input and is not actual generated decimal arithmetic code.

## **8.12 Tungsten relationship**

From Lesson 16:

| Technology                  | Primary responsibility                 |
| --------------------------- | -------------------------------------- |
| UnsafeRow                   | Compact internal binary representation |
| Memory pages                | Efficient working-memory allocation    |
| Binary hash maps            | Compact key-value processing           |
| Whole-stage code generation | CPU-efficient fused execution          |
| External sorters            | Bounded-memory sorting and spill       |

Tungsten improves how operators execute. Catalyst determines how the query is analyzed, optimized and planned.

They are complementary technologies.

## **8.13 Photon execution**

Photon is Databricks' native vectorized execution engine for supported workloads.

SQL / DataFrame query

Databricks planning and optimization

**JVM execution**

Conventional supported Spark operators

Generated Java / JVM execution

**Photon execution**

Supported native vectorized operators

Native batch processing

Distributed execution and result production

Photon does not mean that every Spark operator is executed through native vectorized code.

Unsupported operations can require other execution paths.

Its proprietary implementation should not be inferred directly from open-source Spark JVM source files.

## **8.14 Adaptive Query Execution**

Traditional planning uses estimates available before execution.

Adaptive Query Execution, or AQE, can use runtime statistics obtained from materialized query stages.

**Initial physical plan**

Estimated statistics

**Execute query stage**

Materialize applicable exchange output

**Collect runtime statistics**

Actual partition sizes and data volume

**Adapt remaining plan**

Eligible join and partition optimizations

**Continue execution**

Use revised physical plan

Important AQE capabilities include:

- Coalescing small shuffle partitions.
- Handling eligible skewed shuffle partitions.
- Converting eligible join strategies using runtime statistics.
- Optimizing certain shuffle-read arrangements.

AQE is not a general mechanism that can arbitrarily rewrite every running operator.

## **8.15 Adaptive partition coalescing**

Suppose an initial shuffle produces eight partitions.

### **Illustrative adaptive coalescing**

Initial partition sizes

8

P0

12

P1

5

P2

15

P3

18

P4

10

P5

6

P6

14

P7

Coalesce adjacent small partitions

40 MiB

Coalesced partition 0

48 MiB

Coalesced partition 1

Illustrative grouping with unchanged total data volume of 88 MiB. Actual coalescing follows runtime partition specifications and configuration.

Reducing excessive small tasks can lower scheduling overhead.

It does not necessarily reduce the original shuffle-write volume.

## **8.16 Adaptive skew handling**

Suppose a join receives the following partition sizes:

0 MiB200 MiB400 MiB600 MiB800 MiBP0P1P2P3P4P5

Median:

\\[ Median=\frac{60+65}{2}=62.5\ MiB \\]

Skew ratio:

\\[ \frac{720}{62.5}=11.52 \\]

AQE can split eligible skewed join partitions and arrange corresponding input reads.

This can reduce straggler duration at the expense of additional reads or replicated work.

## **8.17 EXPLAIN modes**

```python
df.explain("simple")
df.explain("extended")
df.explain("formatted")
df.explain("cost")
df.explain("codegen")
```

| Mode        | Information                                              |
| ----------- | -------------------------------------------------------- |
| `simple`    | Physical plan                                            |
| `extended`  | Parsed, analyzed, optimized and physical plans           |
| `formatted` | Physical outline and operator details                    |
| `cost`      | Logical plan with available statistics and physical plan |
| `codegen`   | Applicable generated code and code-generation subtrees   |

SQL equivalents include:

```sql
EXPLAIN EXTENDED
SELECT currency, SUM(amount)
FROM transactions
GROUP BY currency;
```

```sql
EXPLAIN FORMATTED
SELECT currency, SUM(amount)
FROM transactions
GROUP BY currency;
```

An EXPLAIN result is not automatically a complete actual execution profile.

For AQE workloads, the final executed plan may differ from the initial plan.

# **9. SQL Server optimizer comparisons and enterprise banking architecture**

## **9.1 Spark SQL versus SQL Server compilation**

Your earlier SQL Server database performance engineering studies provide a useful comparison.

**SQL Server**

T-SQL parser

Binding / algebrizer

Query optimizer

Physical execution plan

Execution engine

**Spark SQL**

ANTLR parser

Catalyst Analyzer

Catalyst Optimizer

Physical planner

Distributed execution / AQE

## **9.2 Detailed comparison**

| SQL Server                       | Spark SQL                                             |
| -------------------------------- | ----------------------------------------------------- |
| Algebrizer and binding           | Analyzer                                              |
| Logical operator tree            | Catalyst logical plan                                 |
| Query optimizer transformations  | Catalyst optimization rules                           |
| Memo-based optimization concepts | Different rule and planning architecture              |
| Cardinality estimator            | Logical-plan statistics and estimation                |
| Index seek                       | No general direct equivalent for ordinary Delta scans |
| Table or index scan              | File or table scan                                    |
| Hash Match                       | Hash join or aggregation operators                    |
| Merge Join                       | Sort-merge join                                       |
| Nested Loops                     | Nested-loop physical strategies                       |
| Parallel exchange operators      | Distributed exchange operators                        |
| Query memory grant               | Dynamic task and operator memory allocation           |
| TempDB spill                     | Local execution spill                                 |
| Batch mode                       | Related columnar and vectorized execution concepts    |
| Actual execution plan            | Executed Spark plan and runtime metrics               |
| Query Store                      | Related query-history and monitoring capabilities     |

SQL Server's parallel exchanges typically distribute work among execution threads within an instance. Spark exchanges can transfer data across different machines.

## **9.3 SQL Server optimizer diagnostics**

Prepared SQL Server example:

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;

SELECT
    t.Currency,
    SUM(t.SignedAmount)
FROM dbo.Transactions AS t
WHERE t.Status = 'POSTED'
GROUP BY t.Currency;
```

Estimated plan:

```sql
SET SHOWPLAN_XML ON;
GO

SELECT
    Currency,
    SUM(SignedAmount)
FROM dbo.Transactions
GROUP BY Currency;
GO

SET SHOWPLAN_XML OFF;
GO
```

Comparable Spark diagnostic workflow:

```python
query.explain("extended")
query.explain("cost")

result = query.collect()
```

Then inspect the actual execution metrics through supported Spark UI or Databricks query-profile facilities.

## **9.4 Enterprise banking query architecture**

**Bronze — Raw banking data**

File pruning, partition pruning, schema-aware scans and source integrity.

**Silver — Validated transactions**

Predicate pushdown, column pruning, governed joins, exact decimal expressions and deduplication.

**Gold — Financial reporting**

Partial aggregation, suitable distribution, adaptive execution and controlled materialization.

Independent reconciliation and publication approval

## **9.5 Enterprise optimization scenario**

Suppose a daily settlement query joins:

```plaintext
Transactions
Accounts
Customers
Branches
Exchange rates
```

Recommended engineering approach:

1. Restrict transactions to the required settlement period.
2. Project only required attributes.
3. Validate uniqueness of dimension join keys.
4. Ensure applicable statistics are available.
5. Inspect selected join algorithms.
6. Investigate exchange volume and partition skew.
7. Verify decimal precision and currency conversion.
8. Reconcile every date-and-currency group against independent controls.

Join optimization must not conceal dimension duplicates that multiply financial transactions.

For a many-to-one dimension join, a useful correctness control is:

\\[ Count\_{after\ join}=Count\_{before\ join} \\]

This applies when every input transaction must match exactly one dimension row. Other join contracts require different controls.

# **10. Actual Python implementation and practical laboratories**

## **10.1 Downloadable Lesson 17 implementation**

I implemented and executed a standalone relational-plan optimizer against our original banking fixtures.

**Download Lesson 17 — Relational Algebra and Query Optimizer**

Executable Python implementation, regression runner, actual results and reproduction instructions.

| File                    | Responsibility                                             |
| ----------------------- | ---------------------------------------------------------- |
| `lesson17/optimizer.py` | Logical plan nodes, optimizer and execution engine         |
| `lesson17/run.py`       | Banking experiments and previous implementation regression |
| `lesson17/results.json` | Actual execution evidence and plan-rewrite history         |
| `lesson17/README.md`    | Reproduction instructions and limitations                  |

## **10.2 Actual previous implementation reuse**

I recovered the existing packages from our earlier lessons.

| Component | Reuse in Lesson 17                                              |
| --------- | --------------------------------------------------------------- |
| M01       | Original golden and normal transaction fixtures                 |
| Lesson 09 | Golden reconciliation through previous regression               |
| Lesson 11 | Governed hierarchy retained for cloud laboratories              |
| M02       | Original fixture manifest and integration verification          |
| Lesson 13 | Existing distributed partial-aggregation implementation         |
| Lesson 14 | Scheduler indirectly exercised through shuffle regression       |
| Lesson 15 | Indexed shuffle and missing-output recovery                     |
| Lesson 16 | Memory allocation, cache eviction and external-spill regression |

The original M01 golden and normal fixture bytes were compared directly against their copies in M02. Both comparisons passed.

The earlier packages were not modified.

## **10.3 Actual implementation architecture**

Original banking JSONL fixtures

**Original plan**

Scan → Filter → Project → Aggregate

**Optimized plan**

Predicate-aware projected scan → Aggregate

Instrumented iterator execution engine

Work counters

Exact financial totals

Original M01 manifest comparison

This is a deliberately restricted educational optimizer. It is not a complete SQL engine or a reimplementation of Catalyst.

## **Laboratory 1 — Actual immutable logical plan nodes**

The implementation defines four relational operators using immutable Python dataclasses.

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class Scan:
    columns: tuple
    predicate: tuple = ()


@dataclass(frozen=True)
class Filter:
    child: object
    predicate: tuple


@dataclass(frozen=True)
class Project:
    child: object
    columns: tuple


@dataclass(frozen=True)
class Aggregate:
    child: object
```

The `Aggregate` operator implements our banking-specific date-and-currency reconciliation contract.

It is not a general-purpose implementation of arbitrary SQL aggregate functions.

## **Laboratory 2 — Construct the original logical plan**

```python
required = (
    "posted_at",
    "currency",
    "amount",
    "direction"
)

predicate = (
    ("status", "POSTED"),
    ("currency", "SGD")
)

original = Aggregate(
    Project(
        Filter(
            Scan(all_columns),
            predicate
        ),
        required
    )
)
```

Logical representation:

```plaintext
Aggregate
  Project(posted_at, currency, amount, direction)
    Filter(status = POSTED AND currency = SGD)
      Scan(all 10 columns)
```

## **Laboratory 3 — Actual rule-based optimizer**

The following is the core optimizer from the executed package.

```python
def optimize(p):

    if isinstance(p, Aggregate):
        return Aggregate(
            optimize(p.child)
        )

    if isinstance(p, Project):
        child = optimize(p.child)

        if isinstance(child, Scan):
            return Scan(
                p.columns,
                child.predicate
            )

        return Project(
            child,
            p.columns
        )

    if isinstance(p, Filter):
        child = optimize(p.child)

        if isinstance(child, Scan):
            return Scan(
                child.columns,
                child.predicate + p.predicate
            )

        return Filter(
            child,
            p.predicate
        )

    return p
```

The implementation performs two primary rewrites:

\\[ Filter(Scan(R),p) \rightarrow Scan(R,p) \\]

\\[ Project(Scan(R,p),A) \rightarrow Scan(R,A,p) \\]

These transformations are valid for the restricted plan shapes and equality predicates used in the experiment.

They are not sufficient for arbitrary SQL plans involving aliases, joins, nondeterministic expressions or unresolved attributes.

## **Laboratory 4 — Actual fixed-point convergence**

```python
def fixed(p):

    history = [repr(p)]

    for _ in range(20):

        q = optimize(p)

        if q == p:
            return p, history

        history.append(repr(q))
        p = q

    raise RuntimeError(
        "nonconvergence"
    )
```

The runner verifies optimizer idempotence:

```python
optimized, history = fixed(original)

assert fixed(optimized)[0] == optimized
```

All six banking scenarios converged and passed the idempotence check.

The current recursive optimizer can apply both supported transformations within one changing pass, followed by a stabilization check.

## **Laboratory 5 — Actual before-and-after plan visualization**

OriginalOptimizedCompare

**Original plan**

Aggregate

Project4 output fields

FilterPOSTED and SGD

Scan10 output fields

**Optimized plan**

Aggregate

Scan

4 output fieldsPOSTED and SGD predicates

Actual plan structure used by the local Python optimizer. The separate Filter and Project nodes are fused into the scan.

The plan node count decreases from four to two.

That is a structural simplification, not a measured 50% runtime improvement.

## **Laboratory 6 — Actual instrumented scan execution**

The scan implementation reads the original JSONL source one record at a time.

```python
def matches(row, predicate):

    return all(
        row.get(key) is not None
        and row[key] == value

        for key, value in predicate
    )
```

Core scan execution:

```python
if isinstance(plan, Scan):

    with path.open() as file:

        for line in file:

            row = json.loads(line)

            metrics["decoded_rows"] += 1

            metrics["source_bytes"] += len(
                line.encode()
            )

            if matches(row, plan.predicate):

                metrics["scan_rows"] += 1

                metrics["scan_fields"] += len(
                    plan.columns
                )

                yield {
                    key: row[key]
                    for key in plan.columns
                }
```

Important distinction:

**The Python JSON reader still decodes every source record and every JSON field.**

Projection pruning reduces the number of fields emitted by the scan, but it does not physically skip JSON fields during decoding.

A columnar Parquet reader can support more substantial physical read elimination.

## **Laboratory 7 — Actual exact financial aggregation**

The implementation preserves the scaled-integer arithmetic used throughout our banking laboratories.

```python
from collections import Counter
from decimal import Decimal
from datetime import datetime
from zoneinfo import ZoneInfo

counts = Counter()
totals = Counter()

for row in execute(plan.child, path, metrics):

    amount = Decimal(row["amount"])

    assert amount.is_finite()
    assert amount >= 0
    assert amount.as_tuple().exponent >= -4

    assert row["direction"] in (
        "CREDIT",
        "DEBIT"
    )

    posted_at = datetime.fromisoformat(
        row["posted_at"]
    )

    assert posted_at.tzinfo is not None

    business_date = (
        posted_at
        .astimezone(ZoneInfo("Asia/Singapore"))
        .date()
        .isoformat()
    )

    key = (
        business_date
        + "|"
        + row["currency"]
    )

    units = int(amount * 10000)

    if row["direction"] == "DEBIT":
        units = -units

    counts[key] += 1
    totals[key] += units
```

This preserves exact four-decimal-place monetary calculations for the original fixtures.

Python integer arithmetic does not reproduce Spark's bounded decimal overflow behavior.

## **Laboratory 8 — Actual execution-work measurements**

The optimizer was executed against both original datasets using three predicate configurations:

| Dataset | Currency filter          | Result |
| ------- | ------------------------ | ------ |
| Golden  | All posted currencies    | PASS   |
| Golden  | SGD                      | PASS   |
| Golden  | ZZZ, no matching records | PASS   |
| Normal  | All posted currencies    | PASS   |
| Normal  | SGD                      | PASS   |
| Normal  | ZZZ, no matching records | PASS   |

Every original and optimized result was compared with the corresponding independent M01 manifest control.

### **Actual normal workload results**

Original emitted fields

Optimized emitted fields

055K110K165K220KAllSGDNo match

| Predicate | Original scan fields | Optimized scan fields | Reduction |
| --------- | -------------------- | --------------------- | --------- |
| All       | 200,000              | 80,000                | 60.00%    |
| SGD       | 200,000              | 28,884                | 85.56%    |
| No match  | 200,000              | 0                     | 100.00%   |

For the SGD experiment:

\\[ Fields\_{before}=20,000\times10=200,000 \\]

\\[ Fields\_{after}=7,221\times4=28,884 \\]

\\[ Reduction= 1-\frac{28,884}{200,000} =85.558\\% \\]

The measured reduction is in emitted field values, not bytes read from storage.

## **Laboratory 9 — Actual predicate pushdown measurements**

Original scan output — SGD query

# **20,000**

Rows passed to the separate Filter operator

Optimized scan output — SGD query

# **7,221**

Rows passed directly to aggregation

Actual reduction in scan-output rows:

\\[ 1-\frac{7221}{20000} =63.895\\% \\]

The optimized execution eliminates the separate filter and projection iterators.

Predicate evaluation still occurs inside the scan.

## **Laboratory 10 — Interactive actual measurement explorer**

### **Lesson 17 — Executed optimizer scenarios**

Golden · 100 rowsNormal · 20,000 rows

All currencies

SGD

No match

Original scan output fields

200,000

Optimized scan output fields

28,884

Matching transactions

# **7,221**

Field-output reduction

# **85.56%**

Source rows decoded, both plans

# **20,000**

Source bytes read, both plans

## **4,895,810**

&#x20;Exact financial reconciliation passed

All six selectable scenarios were executed locally. This explorer displays recorded results rather than running a new Spark workload.

## **Laboratory 11 — Actual source I/O verification**

| Dataset | Original source bytes | Optimized source bytes |
| ------- | --------------------- | ---------------------- |
| Golden  | 24,342                | 24,342                 |
| Normal  | 4,895,810             | 4,895,810              |

Physical source-byte reduction:

\\[ 0\\% \\]

This result is particularly important.

The optimizer successfully reduces downstream data representation and operator boundaries, but the JSON storage reader does not support physical column elimination.

The same logical optimization applied to a suitable columnar source could produce a different physical I/O result.

## **Laboratory 12 — Actual financial reconciliation**

### **Golden baseline**

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

The SGD-filtered result contains:

```plaintext
Transactions: 50
Date/currency groups: 2
Net SGD amount: 480.0000
```

The optimized and original plans preserve these controls.

### **Normal workload**

Original transactions

# **20,000**

Reference date/currency groups

# **75**

SGD transactions

# **7,221**

Optimizer scenarios passed

# **6/6**

The comparison checks the complete dictionary of grouping keys, counts and scaled monetary amounts.

It does not merely compare global row counts.

## **Laboratory 13 — Previous implementation regression**

The Lesson 17 runner also executed the original Lesson 16 `main()` regression.

This indirectly exercises the earlier distributed aggregation, scheduling and shuffle implementations.

| Regression                                    | Actual result |
| --------------------------------------------- | ------------- |
| M02 manifest verification                     | 11/11 files   |
| Lesson 16 memory and cache assertions         | Passed        |
| External aggregation scenarios                | 12/12         |
| Deleted spill-run reconstruction              | 6/6           |
| Lesson 15 selected shuffle recovery scenarios | 2/2           |
| Lesson 17 original/optimized comparisons      | 6/6           |
| Lesson 17 optimizer idempotence               | 6/6           |

The earlier full scheduler and distributed-processing experiment matrices were not independently rerun in their entirety.

## **Laboratory 14 — Reproduce the implementation**

Extract the existing archives into a common directory.

```plaintext
banking-labs/
├── m02/
│   ├── banking-m01/
│   ├── lesson09/
│   └── integrate.py
├── lesson13/
│   └── simulate.py
├── lesson14/
│   └── scheduler.py
├── lesson15/
│   └── shuffle.py
├── lesson16/
│   └── memory_lab.py
└── lesson17/
    ├── optimizer.py
    ├── run.py
    ├── results.json
    └── README.md
```

Execute:

```bash
python lesson17/run.py
```

Save fresh evidence:

```bash
python lesson17/run.py > lesson17-run.json
```

Inspect the results:

```python
import json

with open("lesson17-run.json") as file:
    evidence = json.load(file)

for trial in evidence["trials"]:
    print(
        trial["dataset"],
        trial["currency"],
        trial["rows"],
        trial["before"],
        trial["after"]
    )
```

The implementation requires only the Python standard library and the existing lesson packages.

## **Laboratory 15 — PySpark logical-plan inspection**

The remaining laboratories are prepared for execution in a compatible Spark or Databricks environment. They have not been executed against live Spark compute in this lesson.

Reuse the validated DataFrame from our Lesson 09 and M02 integration notebooks.

```python
from pyspark.sql import functions as F

query = (
    transactions
    .filter(F.col("status") == "POSTED")
    .filter(F.col("currency") == "SGD")
    .groupBy("business_date", "currency")
    .agg(
        F.count("*").alias("transaction_count"),
        F.sum("signed_amount").alias("net_amount")
    )
)
```

Inspect:

```python
query.explain("extended")
```

Identify:

```plaintext
Parsed Logical Plan
Analyzed Logical Plan
Optimized Logical Plan
Physical Plan
```

Verify the original golden result:

```python
from decimal import Decimal

expected = {
    ("2026-12-25", "SGD"): (
        25,
        Decimal("115.0000")
    ),
    ("2026-12-26", "SGD"): (
        25,
        Decimal("365.0000")
    )
}

actual = {
    (str(row.business_date), row.currency): (
        row.transaction_count,
        row.net_amount
    )
    for row in query.collect()
}

assert actual == expected
```

Use the golden fixture for this specific assertion.

## **Laboratory 16 — SQL and DataFrame plan comparison**

```python
transactions.createOrReplaceTempView(
    "lesson17_transactions"
)
```

SQL version:

```python
sql_query = spark.sql("""
    SELECT
        business_date,
        currency,
        COUNT(*) AS transaction_count,
        SUM(signed_amount) AS net_amount
    FROM lesson17_transactions
    WHERE status = 'POSTED'
      AND currency = 'SGD'
    GROUP BY
        business_date,
        currency
""")
```

Verify equivalence:

```python
assert query.exceptAll(sql_query).count() == 0
assert sql_query.exceptAll(query).count() == 0
```

Inspect both physical plans.

```python
query.explain("formatted")
sql_query.explain("formatted")
```

Equivalent results do not require identical plan text or identical expression IDs.

## **Laboratory 17 — Constant folding**

```python
constant_query = spark.range(10).select(
    (
        F.lit(2) * F.lit(3) + F.lit(4)
    ).alias("constant_value")
)

constant_query.explain("extended")
```

Expected optimized expression:

```plaintext
10 AS constant_value
```

Verify:

```python
assert all(
    row.constant_value == 10
    for row in constant_query.collect()
)
```

## **Laboratory 18 — Projection collapsing**

```python
projection_query = (
    transactions
    .select(
        "transaction_id",
        "currency",
        "signed_amount",
        "status"
    )
    .select(
        "currency",
        "signed_amount"
    )
    .select("currency")
)

projection_query.explain("extended")
```

Compare the number of logical `Project` operators before and after optimization.

## **Laboratory 19 — Parquet column pruning and predicate pushdown**

Create a dedicated scratch Delta table from the validated fixture.

```python
target = (
    "workspace.banking_lab12."
    "lesson17_transactions"
)

(
    transactions.write
    .format("delta")
    .mode("errorifexists")
    .saveAsTable(target)
)
```

Using `errorifexists` avoids silently overwriting unrelated existing data.

Inspect a selective query:

```python
scan_query = (
    spark.table(target)
    .filter(F.col("currency") == "SGD")
    .select("currency", "signed_amount")
)

scan_query.explain("formatted")
```

Look for applicable information such as:

```plaintext
ReadSchema
PushedFilters
DataFilters
PartitionFilters
```

Exact names and visibility depend on the runtime, scan implementation and Photon usage.

Compare source scan metrics rather than inferring physical I/O savings from the plan alone.

## **Laboratory 20 — Broadcast versus sort-merge join**

Create controlled synthetic inputs separately from the original banking fixtures.

```python
fact = (
    spark.range(100000)
    .withColumn(
        "account_id",
        F.pmod(F.col("id"), F.lit(1000))
    )
)

dimension = (
    spark.range(1000)
    .withColumnRenamed("id", "account_id")
    .withColumn(
        "account_type",
        F.lit("SAVINGS")
    )
)
```

Broadcast candidate:

```python
broadcast_query = fact.join(
    F.broadcast(dimension),
    "account_id"
)

broadcast_query.explain("formatted")
```

Merge-join candidate:

```python
merge_query = (
    fact.hint("merge")
    .join(
        dimension.hint("merge"),
        "account_id"
    )
)

merge_query.explain("formatted")
```

Verify equivalent results:

```python
assert broadcast_query.exceptAll(
    merge_query
).count() == 0

assert merge_query.exceptAll(
    broadcast_query
).count() == 0
```

Join hints influence planning but are not unconditional guarantees.

## **Laboratory 21 — Exchange and distribution requirements**

```python
aggregation = (
    fact
    .groupBy("account_id")
    .agg(F.count("*").alias("n"))
)

aggregation.explain("formatted")
```

Inspect:

```plaintext
Partial aggregation
Exchange
Final aggregation
```

Then compare:

```python
repartitioned = fact.repartition(
    8,
    "account_id"
)

repartitioned.groupBy(
    "account_id"
).count().explain("formatted")
```

An explicit repartition may introduce additional shuffle work. It does not automatically improve the query.

## **Laboratory 22 — Whole-stage code generation**

On a compatible JVM-based Spark runtime:

```python
codegen_query = (
    spark.range(10000)
    .filter(F.col("id") > 100)
    .select(
        (F.col("id") * 2).alias("value")
    )
)

codegen_query.explain("codegen")
```

Inspect generated loops, null checks, mutable state and operator fusion.

Databricks Photon and serverless execution may expose different details or restrict this diagnostic path.

## **Laboratory 23 — AQE comparison**

On compute that permits the relevant configuration changes:

```python
key = "spark.sql.adaptive.enabled"

original_setting = spark.conf.get(key)

try:
    for enabled in ("false", "true"):

        spark.conf.set(key, enabled)

        result = (
            fact
            .groupBy("account_id")
            .count()
        )

        rows = result.collect()

        assert sum(row["count"] for row in rows) == 100000

        result.explain("formatted")

finally:
    spark.conf.set(
        key,
        original_setting
    )
```

Capture the initial and final executed plans where available.

The experiment should compare task counts, shuffle partition sizes and actual execution metrics, not just query latency.

## **Laboratory 24 — Databricks Free Edition execution strategy**

Use the existing governed hierarchy:

```plaintext
workspace
├── banking_bronze
│   └── m01_fixtures
├── banking_silver
├── banking_gold
├── banking_control
└── banking_lab12
```

For Free Edition, prioritize supported DataFrame and SQL APIs:

| Experiment               | Recommended approach                     |
| ------------------------ | ---------------------------------------- |
| Logical-plan analysis    | `explain("extended")`                    |
| Physical-plan analysis   | `explain("formatted")`                   |
| Statistics               | Supported SQL EXPLAIN and table metadata |
| Scan optimization        | Governed Delta scratch table             |
| Join strategies          | Supported SQL or DataFrame hints         |
| Runtime execution        | Available query profile                  |
| Photon inspection        | Available operator and execution details |
| Low-level JVM inspection | Traditional compatible Spark environment |

Do not depend on private `_jdf`, `_jvm` or SparkContext APIs in Spark Connect environments.

## **Laboratory 25 — Cloud evidence collection**

### **Lesson 17 cloud laboratory checklist**

0/12

Verify original fixture integrity

Execute the golden reconciliation query

Execute the normal workload reconciliation

Capture parsed and analyzed logical plans

Capture optimized logical plan

Inspect column pruning and pushed predicates

Compare SQL and DataFrame results

Inspect broadcast and sort-merge candidates

Inspect exchanges and partial aggregation

Inspect generated code where supported

Inspect initial and final AQE plans

Capture actual runtime metrics and limitations

Pending cloud experiments. Local Python execution evidence is recorded separately.

# **11. Troubleshooting, anti-patterns and engineering best practices**

## **11.1 Query-plan troubleshooting matrix**

| Symptom                     | Potential cause                     | Investigation                   |
| --------------------------- | ----------------------------------- | ------------------------------- |
| Excessive source reads      | Ineffective pruning                 | Scan schema and filters         |
| Unexpectedly large join     | Duplicate keys or poor estimates    | Join cardinality and uniqueness |
| Broadcast OOM               | Build relation larger than expected | Runtime size and worker memory  |
| Large shuffle               | Incompatible distribution           | Exchange operators              |
| Long-running tasks          | Skew or large partitions            | Task-level shuffle metrics      |
| High spill                  | Large operator state                | Sort and aggregation metrics    |
| High Python overhead        | Python UDF boundaries               | Physical evaluation operators   |
| Slow planning               | Excessively complex logical plan    | Plan size and analysis time     |
| Unexpected decimal results  | Type coercion or overflow           | Analyzed expressions and types  |
| AQE not improving execution | Ineligible operators or constraints | Initial and final plans         |

## **11.2 Anti-pattern — Python UDF for simple predicates**

Avoid unnecessary Python UDFs:

```python
@F.udf("boolean")
def is_sgd(currency):
    return currency == "SGD"

result = transactions.filter(
    is_sgd("currency")
)
```

Prefer built-in expressions:

```python
result = transactions.filter(
    F.col("currency") == "SGD"
)
```

The built-in expression exposes its semantics to Catalyst.

A Python UDF can introduce a separate execution boundary and restrict applicable optimizer transformations.

## **11.3 Anti-pattern — Functions around filter columns**

Consider:

```sql
WHERE DATE(posted_at) = '2026-12-25'
```

Depending on storage and optimizer support, a direct timestamp range may be more amenable to pruning.

For the Singapore business date of December 25, 2026, the corresponding UTC range is:

```sql
WHERE posted_at >= TIMESTAMP '2026-12-24 16:00:00'
  AND posted_at <  TIMESTAMP '2026-12-25 16:00:00'
```

This example assumes the session timezone is UTC and `posted_at` represents an appropriate timestamp instant.

Financial date boundaries must be preserved when rewriting predicates.

## **11.4 Anti-pattern — Blind broadcast hints**

Avoid forcing a large dimension to broadcast merely because broadcast joins are often faster.

```python
transactions.join(
    F.broadcast(large_dimension),
    "account_id"
)
```

Investigate the serialized relation size, expanded hash-table size, executor memory, driver requirements and concurrent workload first.

## **11.5 Anti-pattern — Repartitioning every DataFrame**

```python
df = df.repartition(200)
df = df.filter(...)
df = df.repartition(200)
df = df.groupBy(...).count()
```

Each explicit repartition can introduce an exchange.

Allow the planner to establish necessary distribution unless there is a measured reason to control it explicitly.

## **11.6 Anti-pattern — Treating EXPLAIN estimates as actual measurements**

An estimated relation size of 100 MiB does not prove that 100 MiB was read, shuffled or retained in memory.

Distinguish:

```plaintext
Estimated size
Actual source bytes
Actual shuffle bytes
Actual operator output rows
Actual peak execution memory
Actual spill bytes
```

These are different metrics.

## **11.7 Anti-pattern — Excessive logical-plan growth**

Repeated transformations can produce deeply nested plans.

```python
for i in range(1000):

    df = df.withColumn(
        f"derived_{i}",
        F.col("amount") + i
    )
```

Where appropriate, construct multiple independent expressions in one projection.

```python
df = df.select(
    "*",
    *[
        (F.col("amount") + i).alias(
            f"derived_{i}"
        )
        for i in range(1000)
    ]
)
```

This can reduce plan nesting, although extremely wide projections still have planning and execution costs.

## **11.8 Recommended optimization methodology**

Establish financial referenceresultsInspect analyzed planInspect optimized logicalplanInspect physical planExecute controlled workloadCapture actual operatormetricsPrimary bottleneckImprove pruning and layoutImprove estimates andstrategyImprove distributionReduce state or adjustresourcesImprove expressions andexecution pathReexecuteVerify exact financialreconciliationCompare cost andperformanceScanJoinShuffleMemoryCPU

The optimizer is only one part of the performance engineering process.

Storage layout, workload characteristics, runtime resource availability and financial correctness all influence the final result.

# **12. Source-code investigation, technical summary and progression**

## **12.1 Apache Spark source-code investigation**

Use a fixed Spark release tag when studying internal behavior.

The following source-reading references use Apache Spark 3.5.2 as a concrete baseline, consistent with our earlier source-investigation approach.

These are investigation entry points based on upstream architecture. I have not freshly fetched or compiled the Apache Spark source repository during this lesson.

### **SQL parsing and session architecture**

| Source file                                                                                                                                                              | Investigation focus          |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ---------------------------- |
| [SparkSession.scala](https://github.com/apache/spark/blob/v3.5.2/sql/core/src/main/scala/org/apache/spark/sql/SparkSession.scala?utm_source=chatgpt.com)                 | Structured query entry point |
| [QueryExecution.scala](https://github.com/apache/spark/blob/v3.5.2/sql/core/src/main/scala/org/apache/spark/sql/execution/QueryExecution.scala?utm_source=chatgpt.com)   | Query compilation lifecycle  |
| [SqlBaseLexer.g4](https://github.com/apache/spark/blob/v3.5.2/sql/api/src/main/antlr4/org/apache/spark/sql/catalyst/parser/SqlBaseLexer.g4?utm_source=chatgpt.com)       | SQL lexical grammar          |
| [SqlBaseParser.g4](https://github.com/apache/spark/blob/v3.5.2/sql/api/src/main/antlr4/org/apache/spark/sql/catalyst/parser/SqlBaseParser.g4?utm_source=chatgpt.com)     | SQL parser grammar           |
| [AstBuilder.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/parser/AstBuilder.scala?utm_source=chatgpt.com) | Parse-tree conversion        |

### **Catalyst analysis and trees**

| Source file                                                                                                                                                                               | Investigation focus                    |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------- |
| [TreeNode.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/trees/TreeNode.scala?utm_source=chatgpt.com)                       | Tree traversal and transformation      |
| [Expression.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/expressions/Expression.scala?utm_source=chatgpt.com)             | Expression contracts                   |
| [namedExpressions.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/expressions/namedExpressions.scala?utm_source=chatgpt.com) | Attributes, aliases and expression IDs |
| [Analyzer.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/analysis/Analyzer.scala?utm_source=chatgpt.com)                    | Semantic resolution                    |
| [TypeCoercion.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/analysis/TypeCoercion.scala?utm_source=chatgpt.com)            | Type compatibility and conversion      |
| [RuleExecutor.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/rules/RuleExecutor.scala?utm_source=chatgpt.com)               | Batches and fixed-point execution      |

### **Logical optimization**

| Source file                                                                                                                                                                                                 | Investigation focus                       |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- |
| [Optimizer.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/optimizer/Optimizer.scala?utm_source=chatgpt.com)                                   | Optimization batches and relational rules |
| [expressions.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/optimizer/expressions.scala?utm_source=chatgpt.com)                               | Expression simplification                 |
| [CostBasedJoinReorder.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/optimizer/CostBasedJoinReorder.scala?utm_source=chatgpt.com)             | Cost-based join ordering                  |
| [FilterEstimation.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/plans/logical/statsEstimation/FilterEstimation.scala?utm_source=chatgpt.com) | Predicate selectivity                     |
| [JoinEstimation.scala](https://github.com/apache/spark/blob/v3.5.2/sql/catalyst/src/main/scala/org/apache/spark/sql/catalyst/plans/logical/statsEstimation/JoinEstimation.scala?utm_source=chatgpt.com)     | Join cardinality estimation               |

### **Physical execution**

| Source file                                                                                                                                                                                   | Investigation focus                    |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------- |
| [SparkPlanner.scala](https://github.com/apache/spark/blob/v3.5.2/sql/core/src/main/scala/org/apache/spark/sql/execution/SparkPlanner.scala?utm_source=chatgpt.com)                            | Physical planning                      |
| [SparkStrategies.scala](https://github.com/apache/spark/blob/v3.5.2/sql/core/src/main/scala/org/apache/spark/sql/execution/SparkStrategies.scala?utm_source=chatgpt.com)                      | Physical strategy selection            |
| [SparkPlan.scala](https://github.com/apache/spark/blob/v3.5.2/sql/core/src/main/scala/org/apache/spark/sql/execution/SparkPlan.scala?utm_source=chatgpt.com)                                  | Physical operator abstraction          |
| [EnsureRequirements.scala](https://github.com/apache/spark/blob/v3.5.2/sql/core/src/main/scala/org/apache/spark/sql/execution/exchange/EnsureRequirements.scala?utm_source=chatgpt.com)       | Distribution and ordering requirements |
| [WholeStageCodegenExec.scala](https://github.com/apache/spark/blob/v3.5.2/sql/core/src/main/scala/org/apache/spark/sql/execution/WholeStageCodegenExec.scala?utm_source=chatgpt.com)          | Generated execution pipelines          |
| [AdaptiveSparkPlanExec.scala](https://github.com/apache/spark/blob/v3.5.2/sql/core/src/main/scala/org/apache/spark/sql/execution/adaptive/AdaptiveSparkPlanExec.scala?utm_source=chatgpt.com) | Adaptive execution                     |

## **12.2 Recommended source-reading sequence**

SparkSession.sql

SQL parser and AstBuilder

QueryExecution

Analyzer and RuleExecutor

Optimizer and statistics estimation

SparkPlanner and SparkStrategies

EnsureRequirements

SparkPlan and WholeStageCodegenExec

AdaptiveSparkPlanExec

DAGScheduler and task execution

Conceptual source investigation path rather than a guaranteed exact runtime call stack.

## **12.3 Official technical references**

| Reference                                                                                                                                                         | Subject                                 |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------- |
| [Apache Spark SQL programming guide](https://spark.apache.org/docs/latest/sql-programming-guide.html?utm_source=chatgpt.com)                                      | Structured query architecture           |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)                                           | Joins, statistics and AQE               |
| [Spark SQL EXPLAIN](https://spark.apache.org/docs/latest/sql-ref-syntax-qry-explain.html?utm_source=chatgpt.com)                                                  | Execution-plan inspection               |
| [Spark SQL ANALYZE TABLE](https://spark.apache.org/docs/latest/sql-ref-syntax-aux-analyze-table.html?utm_source=chatgpt.com)                                      | Statistics collection                   |
| [Spark configuration](https://spark.apache.org/docs/latest/configuration.html?utm_source=chatgpt.com)                                                             | Optimizer and execution settings        |
| [Spark SQL NULL semantics](https://spark.apache.org/docs/latest/sql-ref-null-semantics.html?utm_source=chatgpt.com)                                               | Three-valued logic                      |
| [Spark SQL ANSI compliance](https://spark.apache.org/docs/latest/sql-ref-ansi-compliance.html?utm_source=chatgpt.com)                                             | Type coercion and overflow              |
| [Databricks Photon](https://docs.databricks.com/aws/en/compute/photon?utm_source=chatgpt.com)                                                                     | Native vectorized execution             |
| [Databricks adaptive query execution](https://docs.databricks.com/aws/en/optimizations/aqe?utm_source=chatgpt.com)                                                | Runtime plan optimization               |
| [SQL Server query processing architecture](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com) | Relational query compilation comparison |

## **12.4 Consolidated technical reference**

| Component          | Responsibility                               |
| ------------------ | -------------------------------------------- |
| SparkSession       | Structured query interface                   |
| ANTLR              | SQL lexical and grammatical parsing          |
| AstBuilder         | Catalyst tree construction                   |
| TreeNode           | Tree traversal and transformation            |
| Expression         | Value computation                            |
| LogicalPlan        | Relational computation description           |
| Analyzer           | Semantic resolution                          |
| ExprId             | Attribute identity                           |
| RuleExecutor       | Rule-batch execution                         |
| Optimizer          | Equivalent logical transformations           |
| Statistics         | Estimated relation properties                |
| SparkStrategy      | Physical planning alternatives               |
| SparkPlanner       | Physical plan construction                   |
| SparkPlan          | Physical operator abstraction                |
| EnsureRequirements | Distribution and ordering enforcement        |
| Exchange           | Data redistribution                          |
| WholeStageCodegen  | Fused JVM execution                          |
| Tungsten           | Efficient binary and CPU-oriented processing |
| Photon             | Native vectorized execution                  |
| AQE                | Applicable runtime plan adaptation           |

## **12.5 Key mathematical formulas**

Filter cardinality:

\\[ N\_{out}=N\_{in}\times Sel(p) \\]

Uniform equality selectivity:

\\[ Sel(k=v)\approx\frac{1}{V(k)} \\]

Independent predicate estimation:

\\[ Sel(A\land B)\approx Sel(A)Sel(B) \\]

Simplified equality-join cardinality:

\\[ |R\bowtie S| \approx \frac{|R||S|} {\max(V(R,k),V(S,k))} \\]

Estimated logical data size:

\\[ B=N\times RowWidth \\]

Fixed-point convergence:

\\[ P\_{i+1}=P_i \\]

Optimization correctness:

\\[ Result(P\_{original}) = Result(P\_{optimized}) \\]

Banking reconciliation invariant:

\\[ Result\_{original} = Result\_{optimized} = Result\_{manifest} \\]

## **12.6 Actual implementation status**

### **Lesson 17 — Actual execution evidence**

Original fixture comparisons

# **2/2**

Manifest integrity checks

# **11/11**

Optimizer execution scenarios

# **6/6**

Fixed-point idempotence checks

# **6/6**

Previous external-spill regression

# **12/12**

Normal SGD emitted-field reduction

# **85.56%**

&#x20;Exact financial reconciliation preserved

&#x20;Original fixtures and earlier packages retained

&#x20;Live Spark and Databricks execution pending

## **12.7 Implementation limitations and engineering decisions**

| Component                                    | Status                         |
| -------------------------------------------- | ------------------------------ |
| Immutable relational plan nodes              | Implemented                    |
| Equality-predicate pushdown                  | Implemented                    |
| Scan-output column pruning                   | Implemented                    |
| Fixed-point convergence                      | Implemented and verified       |
| Exact financial aggregation                  | Implemented and verified       |
| Original and optimized execution comparison  | Executed                       |
| Previous memory and spill regression         | Executed                       |
| General SQL parser                           | Conceptual coverage only       |
| General-purpose Analyzer                     | Conceptual coverage only       |
| Constant folding and null-propagation engine | Conceptual coverage only       |
| Cost-based join optimizer implementation     | Conceptual coverage only       |
| Physical join implementation                 | Not added to Lesson 17 package |
| Actual Spark-generated Java inspection       | Pending                        |
| Live AQE and Photon experiments              | Pending                        |

I chose a restricted immutable plan representation and a streaming JSONL execution engine to make the optimizer's transformations and work counters reproducible.

The implementation does not claim general relational-algebra correctness beyond its supported plan shapes. It also does not measure Spark runtime speedup, physical columnar I/O elimination or production memory usage.

The original roadmap remains unchanged. The lesson follows the explicitly established Phase 03 sequence.

**Implementation package:** Download lesson17-optimizer.zip

# **Curriculum progression**

Master roadmap lesson coverage

# **17 / 80 lessons**

# **21.25%**

Phase 01 — Data Engineering Foundations

M01 completed

Phase 02 — Databricks Platform Fundamentals

M02 local integration completed; cloud acceptance pending

Phase 03 — Spark Architecture and Execution

Lessons 13–17 covered

Phase 04 — SQL and PySpark Transformations

Phase 05 — Delta Lake

Phase 06 — Medallion Architecture and Data Modeling

Phase 07 — Batch Data Ingestion

Phase 08 — Streaming Data Ingestion

Phase 09 — Pipeline Development and Orchestration

Phase 10 — Governance and Security

Phase 11 — Production Engineering and Deployment

Phase 12 — Certification Preparation

## **Phase 03 progression**

| Lesson | Topic                                                              | Status  |
| ------ | ------------------------------------------------------------------ | ------- |
| 13     | Spark Fundamentals & Distributed Computing                         | Covered |
| 14     | Spark Execution Internals                                          | Covered |
| 15     | Partitioning, Distribution & Shuffle Internals                     | Covered |
| 16     | Memory Management, Caching, Persistence & Serialization            | Covered |
| 17     | Spark SQL Architecture, Catalyst Optimizer & Query Planning        | Covered |
| 18     | Proposed Spark Execution Performance Engineering & M03 Integration | Next    |

M03 cloud execution-analysis acceptance remains pending.

# **Next lesson**

## **Proposed Lesson 18 — Spark Execution Performance Engineering & Milestone M03**

Lesson 18 should consolidate the complete Spark execution architecture studied throughout Phase 03.

**Query optimization**

Catalyst, statistics and physical planning

**Distributed execution**

Jobs, stages, tasks and scheduling

**Data movement**

Partitioning, shuffle and skew

**Resource management**

Memory, caching, spill and serialization

**Execution observability**

Spark UI, event logs and query profiles

**Performance engineering**

Diagnosis, controlled optimization and reconciliation

## **Reusable Lesson 18 prompt**

Start Lesson 18 — Spark Execution Performance Engineering & Milestone M03.

Follow our Databricks Data Engineering Master Roadmap v2.0 and established 12-section learning standard. Complete Phase 03 — Spark Architecture and Execution, following our established lesson sequence.

Teach me in full technical detail, consolidating Lessons 13–17, including Spark execution architecture, distributed computing, DAG scheduling, jobs, stages, tasks, task attempts, speculative execution, partition sizing, shuffle optimization, data skew, memory management, caching, serialization, disk spill, Catalyst optimization, cardinality estimation, physical planning, join strategy selection, WholeStageCodegen, Photon and Adaptive Query Execution.

Include Spark UI internals, SparkListener, event logs, History Server, SQL execution metrics, operator metrics, task-duration distributions, p50/p95/p99, executor CPU utilization, garbage collection, scheduler delay, shuffle fetch wait, input and output metrics, peak execution memory, spill metrics, straggler diagnosis, critical-path analysis, execution cost models, performance benchmarking, execution-plan forensics, SQL Server execution-plan comparisons and enterprise banking optimization scenarios.

Include internal architecture diagrams, sequence diagrams, worked mathematical calculations, Apache Spark source-code investigation, actual standalone Python execution instrumentation, event logging, execution-plan analysis, workload profiling and performance diagnostic implementations.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 integration package, Lesson 13 distributed-processing implementation, Lesson 14 scheduler, Lesson 15 indexed shuffle implementation, Lesson 16 memory management and external spill implementation and Lesson 17 relational algebra and rule-based query optimizer.

Reuse the original 100-row golden baseline and 20,000-row normal workload. Implement a reproducible end-to-end Spark execution-analysis laboratory with actual regression testing, controlled workload experiments, before-and-after work measurements, partition and skew analysis, spill analysis, optimizer convergence, failure recovery and exact financial reconciliation.

Include practical PySpark and Databricks Free Edition laboratories. Complete Milestone M03 — Spark Architecture and Execution Analysis, distinguishing completed local engineering evidence from pending live Spark and Databricks acceptance criteria.

No knowledge assessment.
