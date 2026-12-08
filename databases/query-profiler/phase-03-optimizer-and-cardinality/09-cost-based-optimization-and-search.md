---
status: learning
tags: [databases, query-profiler, optimizer-and-cardinality]
updated: 2026-12
---

# **Lesson 09 — Cost-Based Optimization, Join Ordering, Plan Search & Query Transformations**

Phase 3 — Query Optimizer & Cardinality Estimation Mastery

In Lesson 08, we learned how database engines estimate the number of records produced by filters, joins and aggregations.

In this lesson, we will investigate what happens when the optimizer uses those estimates to construct an execution plan.

The central question is:

**Given hundreds, thousands or even millions of possible execution strategies, how does a database engine decide which one to execute?**

Consider our six-table e-commerce query. The optimizer must decide which table to access first, which indexes to use, when to apply filters, which join algorithms to select, whether to preserve ordering, whether to materialize intermediate results and whether to use parallel execution.

All these decisions interact.

An excellent index can be ineffective under a poor join order. An efficient join algorithm can become expensive when applied to an unnecessarily large intermediate relation. A locally inexpensive operation can produce an expensive overall plan.

Understanding these interactions is what separates execution-plan reading from advanced query optimization.

## **Lesson roadmap**

| Section | Topic                                                 |
| ------- | ----------------------------------------------------- |
| 01      | Cost-based optimizer architecture                     |
| 02      | Relational algebra                                    |
| 03      | Logical and physical properties                       |
| 04      | Logical equivalence and transformation rules          |
| 05      | Join commutativity and associativity                  |
| 06      | Left-deep, right-deep and bushy trees                 |
| 07      | Optimizer search-space complexity                     |
| 08      | Memo structures and transformation-based optimization |
| 09      | Dynamic programming and join enumeration              |
| 10      | Search pruning and optimization budgets               |
| 11      | Cost models and access-path calculations              |
| 12      | Interesting orders and physical properties            |
| 13      | Startup cost, total cost and row goals                |
| 14      | Predicate pushdown                                    |
| 15      | Projection pruning                                    |
| 16      | Join elimination                                      |
| 17      | Subquery unnesting and decorrelation                  |
| 18      | Aggregate pushdown                                    |
| 19      | Sargability and expression transformations            |
| 20      | SQL Server optimizer internals                        |
| 21      | PostgreSQL planner internals                          |
| 22      | MySQL optimizer internals and Optimizer Trace         |
| 23      | Query hints and controlled plan experiments           |
| 24      | Complete before-and-after investigations              |
| 25      | Six-table anchor-query optimization                   |
| 26      | Practical laboratories                                |
| 27      | Production troubleshooting framework                  |
| 28      | Reference cheat sheet                                 |

Our reference platforms remain modern SQL Server, PostgreSQL 18 and MySQL 8.4 InnoDB.

We will use our established production-scale dataset:

| Table       | Records     |
| ----------- | ----------- |
| users       | 5 million   |
| orders      | 50 million  |
| order_items | 150 million |
| products    | 500,000     |
| reviews     | 20 million  |
| categories  | 5,000       |

The cost calculations and execution plans are educational models unless explicitly stated otherwise.

# **1. Cost-based optimizer architecture**

## **1.1 The optimizer's fundamental responsibility**

Consider:

```
SELECT
    u.country_code,
    SUM(o.total_amount) AS revenue
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code;
```

SQL is declarative.

You describe the required result, while the database determines an appropriate implementation.

The optimizer must explore questions such as:

| Decision             | Alternatives                                       |
| -------------------- | -------------------------------------------------- |
| Access users         | Table scan, index access                           |
| Access orders        | Table scan, range access, repeated lookups         |
| Join order           | Users first, orders first                          |
| Join implementation  | Nested Loop, Hash Join, Merge Join where supported |
| Aggregation          | Hash-based or ordered aggregation                  |
| Execution mode       | Row mode or applicable batch processing            |
| Parallelism          | Serial or eligible parallel execution              |
| Intermediate storage | Pipeline, buffer, materialize                      |

## **1.2 Internal optimization architecture**

Conceptual architecture. Exploration, property derivation and costing often interact repeatedly rather than occurring as isolated sequential phases.

## **1.3 Optimizer versus execution engine**

| Optimizer                           | Execution engine                |
| ----------------------------------- | ------------------------------- |
| Predicts cardinality                | Processes actual records        |
| Estimates costs                     | Consumes actual CPU and I/O     |
| Explores alternatives               | Executes selected operations    |
| Selects join order                  | Performs matching               |
| Estimates resource requirements     | Allocates and uses resources    |
| Reasons about properties            | Produces actual streams         |
| Works under compilation constraints | Works under runtime constraints |

A bad execution plan may originate from several different problems:

- Incorrect cardinality estimates.
- Inaccurate cost assumptions.
- Missing physical access paths.
- Restricted transformation opportunities.
- Limited optimizer search.
- Different compilation and runtime parameter values.
- Runtime resource contention.

Not every slow execution indicates an optimizer failure.

## **1.4 The optimizer does not guarantee the globally optimal plan**

Suppose an optimizer discovers the following candidate plans:

| Candidate | Estimated cost | Actual elapsed time |
| --------- | -------------- | ------------------- |
| A         | 15             | 8 s                 |
| B         | 22             | 3 s                 |
| C         | 35             | 12 s                |
| D         | 80             | 25 s                |

It may choose Plan A because its estimated cost is lowest.

Plan B happens to execute faster in the current environment.

There are two important distinctions:

**Estimated best plan:** the most attractive valid alternative according to the optimizer's information and search.

**Actual best plan:** the alternative that performs best under a particular real workload and resource condition.

These are not always the same.

Furthermore, the optimizer may not have discovered every possible alternative.

# **2. Relational algebra — the mathematical foundation of query optimization**

Before understanding optimizer search, you must understand what the optimizer is actually transforming.

Relational algebra provides a mathematical representation of database operations.

SQL syntax is not itself the final execution strategy.

The optimizer works with internal representations of relational expressions and their properties.

## **2.1 Fundamental relational operators**

| Operator              | Symbol        | SQL equivalent           |
| --------------------- | ------------- | ------------------------ |
| Selection             | \\(\sigma\\)  | WHERE                    |
| Projection            | \\(\pi\\)     | SELECT columns           |
| Cartesian product     | \\(\times\\)  | CROSS JOIN               |
| Join                  | \\(\bowtie\\) | INNER JOIN               |
| Union                 | \\(\cup\\)    | UNION                    |
| Difference            | \\(-\\)       | EXCEPT                   |
| Intersection          | \\(\cap\\)    | INTERSECT                |
| Grouping              | \\(\gamma\\)  | GROUP BY                 |
| Rename                | \\(\rho\\)    | Table and column aliases |
| Duplicate elimination | \\(\delta\\)  | DISTINCT                 |

Traditional relational algebra uses set semantics.

SQL normally uses multiset, or bag, semantics, permits NULL values and uses three-valued predicate logic.

Therefore, algebraic transformations must be applied with appropriate SQL semantic safeguards.

## **2.2 Selection**

SQL:

```
SELECT *
FROM orders
WHERE status = 'completed';
```

Relational representation:

\\[ \sigma\_{\text{status='completed'}}(orders) \\]

Selection reduces row cardinality.

Its physical implementation could be an Index Seek, range scan, bitmap operation or residual Filter.

## **2.3 Projection**

SQL:

```
SELECT
    order_id,
    total_amount
FROM orders;
```

Relational representation:

\\[ \pi\_{\text{order\\\_id,total\\\_amount}}(orders) \\]

SQL projection without DISTINCT preserves row multiplicity while reducing the columns carried forward.

Projection can reduce retained row width, memory pressure, exchange payload and the amount of data copied between operators.

It does not necessarily reduce physical table-page reads for a rowstore scan.

## **2.4 Cartesian product and join**

An inner join can be represented conceptually as a selection applied to a Cartesian product:

\\[ R\bowtie\_\theta S = \sigma\_\theta(R\times S) \\]

Suppose:

```
R: 1,000 records
S: 5,000 records
```

Cartesian product:

\\[ 1,000\times5,000=5,000,000 \\]

A join predicate may reduce that to 10,000 matching records.

Modern execution engines generally avoid constructing the entire Cartesian product for ordinary indexed or hashable joins.

They use physical matching algorithms that implement the required relational result more efficiently.

## **2.5 Aggregation**

SQL:

```
SELECT
    status,
    SUM(total_amount)
FROM orders
GROUP BY status;
```

Relational representation:

\\[ \gamma\_{\text{status; SUM(total\\\_amount)}}(orders) \\]

Aggregation changes the relational grain.

Before:

```
One record per order
```

After:

```
One record per status
```

Recognizing changes in relational grain is essential when transforming queries.

## **2.6 Relational representation of a complete query**

```
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.tier = 'premium'
  AND o.status = 'completed'
GROUP BY u.country_code;
```

A logical representation is:

```
Aggregate by country_code
           |
         Join
        /    \
   Selection  Selection
      |           |
    users       orders
```

One possible algebraic expression:

\\[ \gamma\_{\text{country;SUM(amount)}} \left( \sigma\_{\text{tier='premium'}}(U) \bowtie\_{U.id=O.uid} \sigma\_{\text{status='completed'}}(O) \right) \\]

The optimizer can implement this logical expression using different physical plans without changing its intended result.

# **3. Logical properties versus physical properties**

This distinction is fundamental to understanding optimizer memo structures and search algorithms.

## **3.1 Logical properties**

Logical properties describe what a relational expression represents.

Examples:

| Property                  | Example                                 |
| ------------------------- | --------------------------------------- |
| Output columns            | user_id, total_amount                   |
| Estimated cardinality     | 150,000 records                         |
| Uniqueness                | user_id is unique                       |
| Candidate keys            | order_id                                |
| Functional dependencies   | product_id determines category_id       |
| Nullability               | order_id cannot be NULL                 |
| Predicate constraints     | status = completed                      |
| Referential relationships | orders.user_id references users.user_id |

Logically equivalent alternatives are expected to represent the same required result under SQL semantics.

## **3.2 Physical properties**

Physical properties describe how a result is produced or represented.

| Property                | Example                         |
| ----------------------- | ------------------------------- |
| Ordering                | user_id ascending               |
| Distribution            | Hash partitioned by user_id     |
| Execution mode          | Row or batch processing         |
| Parameterization        | Requires an outer user_id value |
| Rewindability           | Supports repeated consumption   |
| Materialization         | Retained intermediate records   |
| Startup characteristics | Blocking or streaming           |

A physical property may allow a downstream operation to avoid extra work.

For example, ordered input may eliminate a Sort before a Merge Join.

## **3.3 Equivalent result, different physical properties**

**Sequential access**

No guaranteed user_id ordering.

**Ordered index access**

Can supply required key ordering.

Both alternatives may return the same logical records.

But their downstream costs can be very different.

## **3.4 Required versus delivered properties**

Consider:

```
SELECT
    user_id,
    SUM(total_amount)
FROM orders
GROUP BY user_id
ORDER BY user_id;
```

An ordered Stream Aggregate strategy might require ordered input.

The optimizer has several alternatives:

```
Option A:
    Ordered index scan
       → Stream Aggregate

Option B:
    Unordered scan
       → Sort
       → Stream Aggregate

Option C:
    Unordered scan
       → Hash Aggregate
       → Sort groups
```

The optimizer must compare the complete strategy, not merely the individual access operator.

An Index Scan with a higher local cost may be preferable if its ordering removes an expensive downstream Sort.

## **3.5 Physical enforcers**

In optimizer theory, an enforcer introduces a required physical property.

Examples:

| Required property                | Potential enforcing operation |
| -------------------------------- | ----------------------------- |
| Ordered output                   | Sort                          |
| Compatible parallel distribution | Repartition Streams           |
| Single consumer stream           | Gather                        |
| Reusable intermediate result     | Materialize or Spool          |

The cost of enforcing a property must be included when comparing plans.

# **4. Logical equivalence and transformation rules**

## **4.1 What is a transformation rule?**

A transformation rule replaces one relational expression with another expression that preserves the required result.

For example:

\\[ \sigma_A(\sigma_B(R)) = \sigma\_{A\land B}(R) \\]

The optimizer can combine consecutive filters.

It may also split a compound filter so individual predicates can be applied at different locations.

## **4.2 Selection commutativity**

For ordinary deterministic predicates under appropriate SQL semantics:

\\[ \sigma_A(\sigma_B(R)) = \sigma_B(\sigma_A(R)) \\]

SQL:

```
WHERE status = 'completed'
  AND total_amount > 100
```

Reversing the textual order generally does not force the optimizer to evaluate those predicates in that order.

Do not rely on WHERE-clause order for short-circuit evaluation or for preventing expression errors.

## **4.3 Selection pushdown**

For an inner join, a predicate that references only R can often be moved below the join:

\\[ \sigma_p(R\bowtie S) = \sigma_p(R)\bowtie S \\]

Where \\(p\\) references only R.

This can reduce join input cardinality substantially.

## **4.4 Constant folding**

```
SELECT *
FROM orders
WHERE total_amount > 100 + 50;
```

The optimizer may simplify the constant expression to:

```
WHERE total_amount > 150;
```

Constant folding can improve estimation and avoid repeated expression computation.

Not every expression is foldable. Volatility, configuration dependencies, data types and evaluation semantics can restrict it.

## **4.5 Equality propagation**

Consider:

```
SELECT *
FROM orders o
JOIN users u
    ON o.user_id = u.user_id
WHERE u.user_id = 1001;
```

From the equality relationship, the optimizer may infer:

```
o.user_id = 1001
```

Conceptually:

```
u.user_id = 1001

o.user_id = u.user_id

Therefore:

o.user_id = 1001
```

That inferred predicate can enable a more selective orders access path.

This is commonly described as transitive predicate inference or equality propagation.

## **4.6 Transformation rule categories**

| Category                 | Example                       |
| ------------------------ | ----------------------------- |
| Simplification           | Constant folding              |
| Logical exploration      | Join reordering               |
| Predicate transformation | Push filters into subtrees    |
| Subquery transformation  | Convert EXISTS to semi join   |
| Redundancy removal       | Eliminate an unnecessary join |
| Physical implementation  | Logical join → Hash Join      |
| Property enforcement     | Add Sort to satisfy ordering  |

The exact internal terminology and rule organization differ across database engines.

## **4.7 Rules must preserve semantics**

A transformation that changes duplicate counts, NULL handling, outer-join preservation, error behavior or expression volatility may be invalid.

This is why an optimizer cannot simply rearrange arbitrary SQL operations.

Logical equivalence is a prerequisite for legal optimization.

# **5. Join commutativity and associativity**

These two properties are the foundation of many inner-join reorderings.

## **5.1 Join commutativity**

For an ordinary inner join, accounting for equivalent output-column mapping:

\\[ R\bowtie S=S\bowtie R \\]

Example:

```
SELECT
    o.order_id,
    u.email
FROM orders o
JOIN users u
    ON o.user_id = u.user_id;
```

And:

```
SELECT
    o.order_id,
    u.email
FROM users u
JOIN orders o
    ON u.user_id = o.user_id;
```

These describe equivalent logical matching.

They do not necessarily imply that the physical outer and inner inputs have the same costs.

## **5.2 Logical commutativity versus physical asymmetry**

For Nested Loop:

```
R as outer:
    R rows × lookup cost in S

S as outer:
    S rows × lookup cost in R
```

Suppose:

```
R contains 100 rows.
S contains 1,000,000 rows.
```

Driving an indexed lookup from R may require only 100 searches.

Reversing the physical roles may require one million searches.

Similarly, Hash Join build-side selection affects memory requirements.

A logically commutative join can have highly asymmetric physical costs.

## **5.3 Join associativity**

For compatible inner joins, with predicates assigned wherever their referenced columns are available:

\\[ (R\bowtie S)\bowtie T = R\bowtie(S\bowtie T) \\]

Consider:

```
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id
```

The optimizer can consider joining users and orders first, or orders and order_items first.

### **Same final result, different intermediate work**

The final output can be identical even if one strategy creates a much larger intermediate result.

## **5.4 Calculate intermediate workload**

Assume:

| Stage                            | Strategy A | Strategy B  |
| -------------------------------- | ---------- | ----------- |
| First join output                | 600,000    | 150,000,000 |
| Final join output                | 1,800,000  | 1,800,000   |
| Sum of intermediate join outputs | 2.4M       | 151.8M      |

Modeled intermediate output difference:

\\[ 151.8M/2.4M=63.25 \\]

Strategy B produces approximately 63 times as many intermediate join-output records in this example.

This is not a runtime speedup calculation because access, matching algorithms and other costs still matter.

## **5.5 Outer joins restrict reordering**

Consider:

```
SELECT *
FROM users u
LEFT JOIN orders o
    ON o.user_id = u.user_id;
```

The query preserves users without orders.

Simply reversing the inputs of the LEFT JOIN changes which relation is preserved.

Therefore:

\\[ R\\;\text{LEFT JOIN}\\;S \\]

is not generally equivalent to:

\\[ S\\;\text{LEFT JOIN}\\;R \\]

Outer joins may allow some reorderings under proven conditions, but ordinary inner-join algebra cannot be applied indiscriminately.

We will investigate null-rejecting predicates and outer-join simplification in section 14.

# **6. Left-deep, right-deep and bushy execution trees**

Join order describes more than the sequence in which table names appear.

It also describes the shape of the intermediate relational expressions.

## **6.1 Left-deep join tree**

A left-deep join tree repeatedly combines an existing intermediate result with another base relation.

```
             Join
            /    \
          Join    D
         /    \
       Join    C
      /    \
     A      B
```

Equivalent expression:

\\[ ((A\bowtie B)\bowtie C)\bowtie D \\]

This shape can be particularly useful for indexed Nested Loop strategies because the intermediate result can drive access into another base relation.

## **6.2 Right-deep join tree**

```
        Join
       /    \
      A     Join
           /    \
          B     Join
               /    \
              C      D
```

Equivalent expression:

\\[ A\bowtie(B\bowtie(C\bowtie D)) \\]

Depending on the physical implementations, right-deep arrangements can provide different pipelining, hashing and resource-lifetime opportunities.

However, right-deep is a structural classification, not a guarantee of a particular execution order or memory advantage.

## **6.3 Bushy join tree**

```
             Join
            /    \
          Join   Join
         /   \   /   \
        A     B C     D
```

Equivalent expression:

\\[ (A\bowtie B)\bowtie(C\bowtie D) \\]

Both subtrees can be independently reduced before the final join.

### **Three major join-tree structures**

**Left-deep**

Extend an intermediate relation one base relation at a time.

**Right-deep**

Nest subsequent joins on the opposite branch.

**Bushy**

Combine independently optimized intermediate subtrees.

## **6.4 Bushy tree in our e-commerce database**

Consider two independently restrictive branches.

```
Branch A:
    Filter users
       JOIN orders

Branch B:
    Filter products
       JOIN order_items
```

Assume:

```
Users/orders branch:           600,000 rows
Products/order_items branch: 2,000,000 rows
```

A final join on order_id combines the reduced intermediate relations.

```
                  Final Join
                  /        \
         Users ⋈ Orders   Products ⋈ Items
             /    \           /       \
          Users  Orders   Products   Items
```

A bushy plan can be attractive when separate groups of relations have effective local predicates.

But the optimizer must still account for:

- The cost of constructing both subtrees.
- Cardinality of the final matching relation.
- Availability of suitable indexes.
- Memory consumed by intermediate operations.
- Whether each subtree can be pipelined.
- Required ordering and distribution.

A bushy tree is not inherently superior to a left-deep tree.

## **6.5 Engine differences**

| Engine     | General planning approach                                                                                                           |
| ---------- | ----------------------------------------------------------------------------------------------------------------------------------- |
| SQL Server | Transformation-based exploration can produce different binary join-tree shapes                                                      |
| PostgreSQL | Standard join search can consider join combinations including bushy alternatives                                                    |
| MySQL 8.4  | Traditional optimizer commonly emphasizes join-prefix enumeration; do not assume it explores all SQL Server-style memo alternatives |

Each engine restricts its search according to legal join relationships, optimizer capabilities and search budgets.

# **7. Optimizer search-space complexity**

## **7.1 How quickly join alternatives grow**

For \\(n\\) different relations, the number of permutations is:

\\[ n! \\]

For six tables:

\\[ 6!=720 \\]

For twelve tables:

\\[ 12!=479,001,600 \\]

Those are only permutations.

They do not include the additional possibilities introduced by binary tree shapes, access paths, join implementations and physical properties.

## **7.2 Number of binary join-tree shapes**

The number of ordered full binary tree shapes with \\(n\\) leaves is the Catalan number:

\\[ C\_{n-1} = \frac{1}{n}\binom{2n-2}{n-1} \\]

A theoretical count of labeled, ordered binary join trees is:

\\[ n!\times C\_{n-1} \\]

| Relations | Linear permutations | Binary tree shapes | Labeled ordered trees |
| --------- | ------------------- | ------------------ | --------------------- |
| 3         | 6                   | 2                  | 12                    |
| 4         | 24                  | 5                  | 120                   |
| 5         | 120                 | 14                 | 1,680                 |
| 6         | 720                 | 42                 | 30,240                |
| 8         | 40,320              | 429                | 17,297,280            |
| 10        | 3,628,800           | 4,862              | 17,643,225,600        |

These are theoretical combinatorial counts. They include alternatives that may be equivalent by commutativity or invalid because of join dependencies.

Real optimizers avoid many such alternatives.

## **7.3 Physical alternatives multiply the search space**

Suppose a six-table join has:

```
6 base relations
2 candidate access paths per relation
5 binary joins
3 possible join algorithms per join
```

For one fixed binary tree, a naive combination count is:

\\[ 2^6\times3^5 =64\times243 =15,552 \\]

Combined with 30,240 theoretical ordered trees:

\\[ 30,240\times15,552 =470,292,480 \\]

This excludes physical ordering, parallelism, materialization and many other decisions.

Not every access method or join algorithm is valid for every combination. The calculation demonstrates why exhaustive enumeration is impractical.

## **7.4 Interactive search-space simulator**

### **Theoretical optimizer search space**

Number of joined relations

**6**

Access alternatives per relation

**2**

Algorithms per join

**3**

Linear permutations

## **720**

Binary tree shapes

## **42**

Labeled ordered logical trees

# **30,240**

Naive physical combinations

# **470,292,480**

Educational upper-combination model. It does not remove invalid joins, equivalent trees or incompatible physical properties and does not represent actual optimizer enumeration counts.

## **7.5 Why a six-table query can be difficult to optimize**

Our anchor query joins:

```
users
orders
order_items
products
reviews
categories
```

But the tables are not all directly related.

The join graph is:

An optimizer can prioritize connected join combinations and avoid unnecessary Cartesian products.

Even a relatively small number of tables can produce a complex search problem when each table has multiple indexes and skewed predicate distributions.

# **8. Optimizer memo structures — deep dive**

A memo is a compact representation of equivalent relational expressions and alternative implementations.

This concept is particularly associated with transformation-based optimizer frameworks such as Cascades.

It is important not to confuse an optimizer memo with the PostgreSQL runtime `Memoize` operator studied in Lesson 06.

| Optimizer memo                           | Runtime Memoize                       |
| ---------------------------------------- | ------------------------------------- |
| Used during optimization                 | Used during execution                 |
| Stores alternative expressions and plans | Stores query results by parameter key |
| Avoids repeated optimization work        | Avoids repeated data-access work      |
| Contains optimizer metadata              | Contains actual runtime tuples        |

## **8.1 Why a memo is needed**

Consider:

\\[ (A\bowtie B)\bowtie C \\]

Applying commutativity and associativity produces alternatives such as:

\\[ (B\bowtie A)\bowtie C \\]

\\[ A\bowtie(B\bowtie C) \\]

\\[ C\bowtie(A\bowtie B) \\]

A naive optimizer could store every complete tree separately.

That would repeatedly represent identical subexpressions, particularly base relations and common join subsets.

A memo instead allows equivalent expressions to share groups.

## **8.2 Groups and group expressions**

Consider three base relations.

```
Group G1 = A
Group G2 = B
Group G3 = C

Group G4 = A JOIN B

Group G5 = B JOIN C

Group G6 = A JOIN B JOIN C
```

Group G4 may contain several alternative expressions.

```
G4:
    LogicalJoin(G1, G2)
    LogicalJoin(G2, G1)

    HashJoin(G1, G2)
    HashJoin(G2, G1)
    NestedLoop(G1, G2)
    NestedLoop(G2, G1)
    MergeJoin(G1, G2)
```

Not every listed physical implementation is necessarily valid.

The important idea is that they belong to an equivalence class representing the same logical result.

## **8.3 Internal memo diagram**

### **Conceptual Cascades-style optimizer memo**

This is a teaching representation of the Cascades design, not a dump of SQL Server's private optimizer data structures.

## **8.4 What a memo group may need to retain**

Conceptually, a group can maintain:

```
Logical result identity

Output columns
Cardinality estimates
Candidate keys
Nullability
Known constraints

Logical alternatives
Physical alternatives

Optimization context:
    Required ordering
    Required distribution
    Available outer references
    Applicable cost bound

Best candidate for that context
```

A single globally cheapest candidate per group is often insufficient.

Different consumers may require different physical properties.

## **8.5 Best plan per required physical property**

Suppose Group G4 represents the same 600,000 matching orders.

It has these alternatives:

| Physical implementation | Cost | Delivered property               |
| ----------------------- | ---- | -------------------------------- |
| Hash Join               | 40   | Unordered                        |
| Nested Loop             | 55   | Ordered by user_id, if preserved |
| Merge Join              | 48   | Ordered by user_id, if supported |

If a downstream operation requires no ordering, Hash Join may be preferable.

If the consumer requires `user_id` ordering, the comparison becomes:

| Alternative | Base cost | Additional Sort | Total |
| ----------- | --------- | --------------- | ----- |
| Hash Join   | 40        | 30              | 70    |
| Nested Loop | 55        | 0               | 55    |
| Merge Join  | 48        | 0               | 48    |

Now Merge Join becomes the preferred alternative.

An optimizer that discarded every plan except the locally cheapest Hash Join would lose an important candidate.

## **8.6 Transformation rule application**

A logical join expression might match a commutativity rule:

```
Pattern:
    Join(X, Y)

Result:
    Join(Y, X)
```

The optimizer can insert the new expression into the same equivalence group rather than duplicating the complete query tree.

An implementation rule might match:

```
Pattern:
    Inner equality join
```

And generate:

```
Hash Join
Merge Join, when valid
Nested Loop
```

The physical alternatives are then costed under applicable requirements.

## **8.7 Goal-directed optimization**

A conceptual top-down optimization call might look like:

```
Optimize(
    group = G6,
    required_order = category_id,
    required_distribution = single_stream,
    upper_cost_bound = 120
)
```

The optimizer explores relevant expressions, derives required properties for their children and looks for suitable lower-cost alternatives.

It can avoid exploring alternatives that cannot meet the current requirements or cost bound.

This is a powerful way of combining transformation rules, memoization and bounded search.

## **8.8 What you can actually inspect**

For ordinary SQL Server troubleshooting, you generally cannot retrieve the complete private optimizer memo using a documented, supported Showplan operation.

The final execution plan exposes the chosen strategy and selected optimization metadata.

It does not expose every rejected memo expression.

For PostgreSQL, ordinary `EXPLAIN` similarly exposes the selected path rather than a complete internal inventory of every candidate path.

MySQL Optimizer Trace provides more direct visibility into selected parts of alternative evaluation, although it is also not a universal complete memo dump.

**An actual execution plan is the result of optimizer search, not a recording of every optimizer decision.**

# **9. Dynamic programming and join enumeration**

Dynamic programming is a fundamental technique for reducing repeated optimization work.

Instead of evaluating every complete join permutation independently, the optimizer can retain useful solutions to smaller subproblems.

## **9.1 Principle of optimal substructure**

Suppose we want the cheapest strategy for:

\\[ A\bowtie B\bowtie C\bowtie D \\]

We can first evaluate:

```
Single relations:
A, B, C, D

Two-relation subsets:
AB, AC, AD, BC, BD, CD

Three-relation subsets:
ABC, ABD, ACD, BCD

Four-relation subset:
ABCD
```

Then construct larger candidates using smaller solutions.

The challenge is that a smaller solution may need to retain multiple physical-property alternatives rather than only one scalar minimum.

## **9.2 Join-subset lattice**

The number of nonempty subsets of \\(n\\) relations is:

\\[ 2^n-1 \\]

For six relations:

\\[ 2^6-1=63 \\]

For twelve:

\\[ 2^{12}-1=4095 \\]

The number of subsets is not the total optimization cost. Each subset can still have many partitionings, implementations and property-specific alternatives.

A conventional subset DP for left-deep trees commonly has approximately \\(O(n2^n)\\) combinations under simplifying assumptions. Enumerating general binary partitions can have roughly \\(O(3^n)\\) search complexity before physical alternatives.

## **9.3 Simplified dynamic-programming recurrence**

Let \\(C(S)\\) represent the cheapest modeled cost for joining all relations in set \\(S\\).

For a left-deep strategy:

\\[ C(S)= \min\_{r\in S} \left[ C(S-\\{r\\})+C(r)+J(S-\\{r\\},r) \right] \\]

For a general binary-tree strategy:

\\[ C(S)= \min\_{A\cup B=S,\ A\cap B=\varnothing} \left[ C(A)+C(B)+J(A,B) \right] \\]

Where \\(J(A,B)\\) represents the modeled cost of combining those inputs.

A real optimizer must additionally account for cardinality, ordering, parameterization, physical implementation and other requirements.

## **9.4 Worked example — four relations**

Assume:

| Relation        | Filtered rows | Access cost |
| --------------- | ------------- | ----------- |
| A — users       | 100           | 10          |
| B — orders      | 100,000       | 200         |
| C — order_items | 300,000       | 500         |
| D — products    | 1,000         | 20          |

Join graph:

```
A —— B —— C —— D
```

For illustration, use a simple cost function:

\\[ J(L,R)= \frac{|L|+|R|+|L\bowtie R|}{1000} \\]

The numbers are arbitrary teaching cost units.

Assume the following estimated subset cardinalities:

| Subset | Output rows |
| ------ | ----------- |
| AB     | 1,000       |
| BC     | 300,000     |
| CD     | 3,000       |
| ABC    | 3,000       |
| BCD    | 3,000       |
| ABCD   | 30          |

These subset estimates define a deliberately selective, correlated example.

## **9.5 Level 1 — base access**

```
C(A) = 10
C(B) = 200
C(C) = 500
C(D) = 20
```

## **9.6 Level 2 — connected pairs**

For AB:

\\[ 10+200+\frac{100+100000+1000}{1000} =311.1 \\]

For BC:

\\[ 200+500+\frac{100000+300000+300000}{1000} =1400 \\]

For CD:

\\[ 500+20+\frac{300000+1000+3000}{1000} =824 \\]

| Subset | Estimated rows | Best modeled cost |
| ------ | -------------- | ----------------- |
| AB     | 1,000          | 311.1             |
| BC     | 300,000        | 1,400             |
| CD     | 3,000          | 824               |

Disconnected pairs AC, AD and BD are omitted here to avoid Cartesian joins.

## **9.7 Level 3 — three-relation subsets**

ABC alternative 1:

\\[ C(AB)+C(C)+J(AB,C) \\]

\\[ 311.1+500+(1000+300000+3000)/1000 =1115.1 \\]

ABC alternative 2:

\\[ C(A)+C(BC)+J(A,BC) \\]

\\[ 10+1400+(100+300000+3000)/1000 =1713.1 \\]

Retain:

```
Best ABC = (AB) JOIN C
Cost = 1115.1
Rows = 3000
```

For BCD:

```
(BC) JOIN D:
1400 + 20 + (300000 + 1000 + 3000)/1000
= 1724

B JOIN (CD):
200 + 824 + (100000 + 3000 + 3000)/1000
= 1130
```

Retain:

```
Best BCD = B JOIN (CD)
Cost = 1130
Rows = 3000
```

## **9.8 Level 4 — complete join**

Compare three connected binary partitions.

| Partition | Calculation        | Cost    |
| --------- | ------------------ | ------- |
| ABC + D   | 1115.1 + 20 + 4.03 | 1139.13 |
| AB + CD   | 311.1 + 824 + 4.03 | 1139.13 |
| A + BCD   | 10 + 1130 + 3.13   | 1143.13 |

The first two alternatives tie under this simplified cost model.

A real optimizer could distinguish them using physical ordering, memory requirements, startup behavior and alternative join implementations.

## **9.9 Interactive dynamic-programming join explorer**

The following simulator enumerates all legal connected binary partitions for the four-relation chain.

Change the modeled join cardinalities and observe which tree wins.

### **Cost-based join enumeration laboratory**

Base costs and source cardinalities are held constant. Only estimated intermediate cardinalities change.

AB rows

**1,000**

BC rows

**300,000**

CD rows

**3,000**

ABC rows

**3,000**

BCD rows

**3,000**

**Level 2 — pair costs**

AB

## **311.10**

BC

## **1400.00**

CD

## **824.00**

**Level 3 — preferred subsets**

((A ⋈ B) ⋈ C)

**1115.10**

(B ⋈ (C ⋈ D))

**1130.00**

**Level 4 — complete candidates**

((A ⋈ B) ⋈ C) ⋈ D

**1139.13**

(A ⋈ B) ⋈ (C ⋈ D)

**1139.13**

A ⋈ (B ⋈ (C ⋈ D))

**1143.13**

Lowest modeled cost

## **((A ⋈ B) ⋈ C) ⋈ D or (A ⋈ B) ⋈ (C ⋈ D)**

Reset worked exampleThis is a teaching implementation of subset optimization. Arbitrarily chosen intermediate estimates may be inconsistent with a realizable dataset, and actual optimizers use much more sophisticated costs and property handling.

Try increasing AB's estimated cardinality.

Notice how that changes the attractiveness of plans involving the AB subset.

This directly connects Lesson 08's cardinality-estimation errors with Lesson 09's join-search decisions.

# **10. Search pruning and optimization budgets**

## **10.1 Why pruning is necessary**

A database must balance compilation cost against execution-plan quality.

Imagine a query that executes in 2 milliseconds.

Spending 30 seconds exploring every possible plan would be unreasonable.

Conversely, a recurring analytical query that runs for several hours could justify more optimization effort.

Optimizers use several mechanisms to limit exploration.

## **10.2 Cost-bound pruning**

Suppose an existing valid plan costs 100 units.

The optimizer begins exploring another candidate.

```
Already required child cost: 120
Best complete plan cost:     100
```

If the remaining operations cannot reduce the modeled accumulated cost, that alternative cannot beat the incumbent plan.

The optimizer may prune it.

## **10.3 Dominance pruning**

Suppose two alternatives have the same logical result and equivalent relevant physical properties.

| Candidate | Startup cost | Total cost | Ordering |
| --------- | ------------ | ---------- | -------- |
| A         | 10           | 100        | user_id  |
| B         | 15           | 150        | user_id  |

Candidate A dominates B on the displayed cost dimensions.

The optimizer can potentially discard B.

But compare:

| Candidate | Startup cost | Total cost | Ordering |
| --------- | ------------ | ---------- | -------- |
| C         | 1            | 500        | user_id  |
| D         | 100          | 200        | user_id  |

Neither clearly dominates the other.

Candidate C has lower startup cost.

Candidate D has lower total cost.

A query that requires only one record might prefer C, while a full-result query might prefer D.

This is why pruning requires context.

## **10.4 Heuristic pruning**

Heuristic strategies can reduce the search without proving that discarded candidates are always inferior.

Examples include:

| Heuristic                                  | Purpose                              |
| ------------------------------------------ | ------------------------------------ |
| Prefer connected joins                     | Avoid unnecessary Cartesian products |
| Limit exploration depth                    | Reduce combinatorial growth          |
| Explore promising alternatives first       | Obtain a good incumbent early        |
| Restrict certain tree shapes               | Reduce search complexity             |
| Use genetic search for large join problems | Approximate a good join order        |
| Stop after an optimization budget          | Bound compilation overhead           |

A heuristic search may miss the globally best plan.

That trade-off is often necessary.

## **10.5 Optimization timeout versus execution timeout**

In SQL Server, inspect:

```
<StmtSimple
    StatementOptmLevel="FULL"
    StatementOptmEarlyAbortReason="TimeOut"
    ... >
```

An optimization timeout means the optimizer ended its exploration under applicable search limits.

It does not mean the SQL statement failed to execute.

It also does not necessarily mean that the selected plan is poor.

Similarly, `GoodEnoughPlanFound` can indicate that further search was not considered worthwhile under the optimizer's applicable criteria.

## **10.6 How to distinguish search problems from costing problems**

Suppose you obtain a better plan using a join-order hint.

| Observation                                                  | Possible interpretation                                                 |
| ------------------------------------------------------------ | ----------------------------------------------------------------------- |
| Forced alternative has lower estimated cost                  | Default search may not have explored it, or compilation contexts differ |
| Forced alternative has higher estimated cost but runs faster | Cardinality or cost-model assumptions may be inaccurate                 |
| Both alternatives have similar estimates and runtime         | Little practical benefit                                                |
| Forced alternative helps one parameter but hurts others      | Parameter sensitivity                                                   |
| Forced alternative helps alone but hurts concurrency         | Resource-efficiency problem                                             |

A lower-cost hinted plan does not independently prove an optimizer bug. Hints can alter search behavior, costing context and transformations.

# **11. Cost models and access-path calculations**

The optimizer's cost model converts estimated cardinalities and physical operation characteristics into comparable estimates of resource consumption.

## **11.1 Fundamental cost components**

A simplified general cost model is:

\\[ C\_{\text{plan}}= C\_{\text{I/O}}+ C\_{\text{CPU}}+ C\_{\text{startup}}+ C\_{\text{communication}}+ C\_{\text{other}} \\]

Actual engines combine these components differently.

| Component            | Examples                                   |
| -------------------- | ------------------------------------------ |
| I/O                  | Sequential reads, random page access       |
| CPU                  | Predicate evaluation, hashing, comparisons |
| Startup              | Hash-table construction, sorting           |
| Communication        | Parallel exchanges, tuple transfer         |
| Intermediate storage | Materialization, temporary tables          |
| Repeated execution   | Parameterized lookups, rescans             |

Optimizer costs are not measured milliseconds.

They are mathematical estimates used to compare candidate strategies.

## **11.2 Sequential scan cost**

Suppose a relation contains:

```
Records:           10,000,000
Data pages:           100,000
Sequential page cost:     1.0
CPU tuple cost:          0.01
Predicate CPU cost:      0.0025
```

A simplified PostgreSQL-style model:

\\[ C\_{\text{scan}}= 100,000(1.0) +10,000,000(0.01+0.0025) \\]

\\[ C\_{\text{scan}}=225,000 \\]

Even if only 100 records qualify, a sequential scan may still need to examine the entire relation.

The filter's selectivity reduces output cardinality but does not necessarily reduce the number of pages accessed.

## **11.3 Index access cost**

Consider a noncovering index.

```
B-tree traversal cost:          12 units
Estimated matching records:  5,000
Index leaf pages:               50
Random page accesses:        4,000
Random page cost:                4
```

Simplified model:

\\[ C\_{\text{index}}= 12+50+(4000\times4)+(5000\times0.01) \\]

\\[ C\_{\text{index}}=16,112 \\]

Compared with the previous sequential scan:

| Access method   | Modeled cost |
| --------------- | ------------ |
| Sequential scan | 225,000      |
| Index access    | 16,112       |

Index access appears attractive.

However, if the number of matching records increases substantially, repeated base-row retrieval can become expensive.

## **11.4 The scan-versus-seek tipping point**

Suppose:

```
Full scan cost:                   100,000
Index startup cost:                   100
Effective retrieval cost per row:     0.8
```

The index strategy becomes more expensive when:

\\[ 100+0.8N>100,000 \\]

Break-even cardinality:

\\[ N=\frac{100,000-100}{0.8} =124,875 \\]

There is no universal rule that an index should be used below a particular percentage of table cardinality.

The tipping point depends on covering behavior, page locality, caching, data width and actual storage characteristics.

## **11.5 Interactive access-path cost simulator**

### **Scan versus index access cost model**

Table records

**10,000,000**

Predicate selectivity

**1.0%**

Modeled scan cost

**100,000**

Lookup cost per qualifying record

**0.80**

Simulate a covering index with cheaper retrieval

Full scan

**100,000**

Index access

**80,100**

Qualifying records

# **100,000**

Preferred modeled access

## **Index access**

Break-even qualifying cardinality

# **124,875 rows**

Simplified linear model with fixed scan cost and an illustrative covering-index cost reduction. Real optimizers account for page reuse, clustering and many other factors.

Try increasing selectivity from 1% to 30%, then enable the covering-index option.

This demonstrates why covering indexes can change the optimizer's access-path crossover substantially.

## **11.6 Join algorithm cost models**

### **Nested Loop**

A simplified model:

\\[ C\_{NL}=C\_{\text{outer}} +N\_{\text{outer}}C\_{\text{inner lookup}} \\]

Nested Loop benefits from small outer inputs and inexpensive parameterized access.

### **Hash Join**

\\[ C_H=C\_{\text{build input}} +C\_{\text{probe input}} +C\_{\text{hash build}} +C\_{\text{hash probe}} +C\_{\text{spill}} \\]

Hash Join generally has a construction phase and can become expensive when the build relation is large or the hash operation spills.

### **Merge Join**

\\[ C_M=C_L+C_R+C\_{\text{sort L}} +C\_{\text{sort R}}+C\_{\text{merge}} \\]

If both relations already have appropriate ordering, the sorting contributions may be zero.

## **11.7 Worked comparison**

Assume:

```
Outer relation: 100,000 rows
Inner relation: 5,000,000 rows
Outer access cost: 5,000 units
```

| Strategy              | Cost calculation                | Modeled total |
| --------------------- | ------------------------------- | ------------- |
| Nested Loop           | 5,000 + 100,000 × 0.5           | 55,000        |
| Hash Join             | 5,000 + 30,000 + 8,000          | 43,000        |
| Merge Join, unordered | 5,000 + 30,000 + 25,000 + 4,000 | 64,000        |
| Merge Join, ordered   | 5,000 + 30,000 + 4,000          | 39,000        |

020K40K60K80KNested LoopHash JoinMerge + SortOrdered Merge

Notice how an existing physical property can change the preferred join algorithm.

## **11.8 SQL Server cost information**

In an actual execution plan, inspect:

```
Estimated Operator Cost
Estimated I/O Cost
Estimated CPU Cost
Estimated Subtree Cost
Estimated Number of Rows
Estimated Number of Executions
```

Illustrative example:

```
Index Seek:
    Estimated I/O Cost: 0.003125
    Estimated CPU Cost: 0.000158

Nested Loops:
    Estimated Subtree Cost: 32.25
```

These are optimizer estimates, not actual seconds.

An operator showing 90% of the estimated graphical plan cost is not necessarily responsible for 90% of the actual elapsed time.

The optimizer might have underestimated another operation by thousands of times.

## **11.9 PostgreSQL cost parameters**

```
SHOW seq_page_cost;
SHOW random_page_cost;
SHOW cpu_tuple_cost;
SHOW cpu_index_tuple_cost;
SHOW cpu_operator_cost;
SHOW effective_cache_size;
SHOW parallel_setup_cost;
SHOW parallel_tuple_cost;
```

Common defaults include:

| Setting              | Standard default | Interpretation                       |
| -------------------- | ---------------- | ------------------------------------ |
| seq_page_cost        | 1.0              | Relative sequential-page access cost |
| random_page_cost     | 4.0              | Relative random-page access cost     |
| cpu_tuple_cost       | 0.01             | Processing a tuple                   |
| cpu_index_tuple_cost | 0.005            | Processing an index entry            |
| cpu_operator_cost    | 0.0025           | Applicable expression/operator work  |

These parameters influence cost calculations, not actual hardware speed.

`effective_cache_size` is a planner assumption about available caching, not a memory allocation.

PostgreSQL allows these assumptions to be adjusted to reflect relevant storage and workload conditions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **11.10 MySQL optimizer cost model**

For appropriately privileged administrators:

```
SELECT *
FROM mysql.server_cost;

SELECT *
FROM mysql.engine_cost;
```

Relevant cost categories include:

```
row_evaluate_cost
key_compare_cost
memory_temptable_create_cost
memory_temptable_row_cost
disk_temptable_create_cost
disk_temptable_row_cost
io_block_read_cost
memory_block_read_cost
```

These configurable assumptions influence how MySQL compares candidate execution strategies.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



Changing cost-model tables is not a normal first-line solution for a single poorly performing query.

Investigate statistics, indexes and query semantics first.

# **12. Interesting orders and physical-property-aware optimization**

## **12.1 What is an interesting order?**

An interesting order is an ordering of intermediate records that may be useful to another operation later in the plan.

Examples include ordering needed by:

- Merge Join.
- Stream or Group Aggregate.
- DISTINCT.
- Window functions.
- ORDER BY.
- TOP or LIMIT with ordered retrieval.

The important principle is that an optimizer may retain an alternative that is not locally cheapest because its ordering is useful downstream.

## **12.2 Worked example**

```
SELECT
    user_id,
    SUM(total_amount)
FROM orders
WHERE status = 'completed'
GROUP BY user_id
ORDER BY user_id;
```

Candidate A:

```
Table Scan
    → Hash Aggregate
    → Sort
```

Candidate B:

```
Ordered Index Scan
    → Stream Aggregate
```

**Candidate A**

Table Scan

## **100**

Hash Aggregate

## **40**

Sort

## **35**

Total modeled cost

# **175**

**Candidate B**

Ordered Index Scan

## **120**

Stream Aggregate

## **15**

Total modeled cost

# **135**

The locally more expensive access path produces the cheaper complete plan.

## **12.3 Composite index design**

SQL Server:

```
CREATE INDEX IX_orders_status_user
ON dbo.orders (status, user_id)
INCLUDE (total_amount);
```

PostgreSQL:

```
CREATE INDEX ix_orders_status_user
ON orders (status, user_id)
INCLUDE (total_amount);
```

MySQL:

```
CREATE INDEX ix_orders_status_user_amount
ON orders (status, user_id, total_amount);
```

With the equality predicate:

```
WHERE status = 'completed'
```

the relevant index range can supply records ordered by `user_id`.

This can support ordered aggregation or result production where the optimizer selects an appropriate access strategy.

## **12.4 Understand lexicographic ordering**

An index on:

```
(status, user_id)
```

is logically ordered like:

```
completed, 1
completed, 2
completed, 3

pending, 1
pending, 2
pending, 3
```

If only `completed` is requested, `user_id` is ordered within the selected range.

But:

```
WHERE status IN ('completed', 'pending')
ORDER BY user_id
```

does not automatically receive globally ordered user IDs from a straightforward traversal of both status ranges.

The output might be:

```
1, 2, 3, 1, 2, 3
```

An additional merge or Sort may be required.

## **12.5 Ordering can be destroyed**

| Operator             | Ordering behavior                              |
| -------------------- | ---------------------------------------------- |
| Filter               | Commonly preserves input ordering              |
| Ordered index access | Can deliver index-key ordering                 |
| Nested Loop          | May preserve applicable outer ordering         |
| Hash Join            | Generally does not guarantee required ordering |
| Hash Aggregate       | Generally does not guarantee ordering          |
| Repartition Streams  | May destroy existing ordering                  |
| Ordinary Gather      | Does not generally preserve global ordering    |
| Gather Merge         | Preserves applicable required ordering         |
| Sort                 | Establishes a specified ordering               |

Always inspect the applicable physical properties.

Only an appropriate final `ORDER BY` guarantees the requested result ordering at the SQL interface.

## **12.6 Partial ordering and incremental sorting**

PostgreSQL can use Incremental Sort when an input already satisfies a prefix of the required ordering.

Example:

```
SELECT
    user_id,
    created_at,
    order_id
FROM orders
ORDER BY user_id, created_at;
```

Suppose an index supplies `user_id` ordering, but not `created_at`.

Illustrative plan:

```
Incremental Sort
  Sort Key: user_id, created_at
  Presorted Key: user_id

  -> Index Scan using idx_orders_user
```

Rather than sorting the complete result from scratch, the engine can sort within groups of equal `user_id`.

For 1 million records divided evenly into 1,000 groups:

Full comparison-sort work model:

\\[ 1M\log_2(1M)\approx19.93M \\]

Grouped sorting model:

\\[ 1000(1000\log_2(1000)) \approx9.97M \\]

This idealized model suggests substantially fewer comparison operations, as well as potentially smaller active sorting workspaces.

PostgreSQL considers ordering properties both for final results and for other operations such as merge joining.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



# **13. Startup cost, total cost and row goals**

A plan that returns the first ten rows quickly is not necessarily the same plan that returns all rows most efficiently.

## **13.1 Startup versus total cost**

Suppose two candidate paths each return one million records.

| Candidate                    | Startup cost | Total cost |
| ---------------------------- | ------------ | ---------- |
| A — streaming index strategy | 1            | 1,000      |
| B — blocking hash strategy   | 100          | 300        |

Candidate B has lower total cost.

Candidate A can begin producing records much earlier.

For:

```
LIMIT 10
```

the optimizer may prefer Candidate A.

## **13.2 Fractional cost approximation**

A simplified startup/total interpolation is:

\\[ C(f)=C\_{\text{startup}} +f(C\_{\text{total}}-C\_{\text{startup}}) \\]

Where \\(f\\) represents the fraction of output required.

At ten of one million records:

\\[ f=0.00001 \\]

Candidate A:

\\[ 1+0.00001(999)=1.00999 \\]

Candidate B:

\\[ 100+0.00001(200)=100.002 \\]

Candidate A is much more attractive under this early-output model.

PostgreSQL considers startup and total cost when optimizing applicable LIMIT queries.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **13.3 Interactive row-goal simulator**

### **Fast-first-row versus full-result optimization**

Required output fraction

**1.0%**

Streaming path

# **10.99**

Blocking path

# **102.00**

Preferred modeled strategy

## **Streaming path**

Linear interpolation teaching model. Actual early-termination behavior depends on selectivity, ordering, blocking operators and where qualifying records occur.

## **13.4 SQL Server row goals**

SQL Server can apply row-goal-related costing to queries involving operations such as applicable `TOP`, `FAST n`, `EXISTS` and related constructs.

```
SELECT TOP (10)
    o.order_id,
    o.created_at,
    u.email
FROM dbo.orders o
JOIN dbo.users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed'
ORDER BY o.created_at DESC, o.order_id DESC;
```

Possible plan:

```
Top
  |
Nested Loops
  |
  +-- Ordered Index Scan: orders
  |
  +-- Clustered Index Seek: users
```

The strategy attempts to produce ten qualifying records quickly.

If the records appear early in the ordered access path, this may be excellent.

If qualifying records are difficult to find, the plan can perform enormous unexpected work.

## **13.5 The row-goal selectivity trap**

Assume an ordered scan processes records looking for ten matches.

If matching records are independently distributed with selectivity 1%:

\\[ E[\text{records examined}] \approx10/0.01=1000 \\]

But suppose the newest one million records contain no qualifying users.

The engine may need to scan those one million records before finding its first match.

### **Same global selectivity, different ordered distribution**

Global selectivity alone may not describe where matches occur in an ordered access path.

This is a particularly important issue in latest-transaction and recent-order queries.

## **13.6 Diagnose SQL Server row-goal problems**

Inspect applicable actual-plan properties, including:

```
EstimateRowsWithoutRowGoal
Estimated Number of Rows
Actual Number of Rows
Actual Number of Rows Read
Actual Number of Executions
```

Compare the original query with:

```
SELECT TOP (10)
    o.order_id,
    o.created_at,
    u.email
FROM dbo.orders o
JOIN dbo.users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed'
ORDER BY o.created_at DESC, o.order_id DESC
OPTION (
    USE HINT('DISABLE_OPTIMIZER_ROWGOAL')
);
```

This disables applicable optimizer row-goal modifications, not the logical TOP requirement.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



It is a diagnostic experiment rather than a universal correction.

## **13.7 PostgreSQL LIMIT**

```
EXPLAIN (ANALYZE, BUFFERS)
SELECT
    order_id,
    created_at
FROM orders
WHERE status = 'completed'
ORDER BY created_at DESC, order_id DESC
LIMIT 10;
```

Illustrative plan:

```
Limit
  (actual rows=10 loops=1)

  -> Index Scan Backward
       using idx_orders_created_at

       Filter: (status = 'completed')

       Rows Removed by Filter: 950000
```

Although only ten records are returned, the underlying access examines approximately 950,010 records.

The small final result hides the expensive search.

## **13.8 MySQL LIMIT optimization**

```
EXPLAIN ANALYZE
SELECT
    order_id,
    created_at
FROM orders
WHERE status = 'completed'
ORDER BY created_at DESC, order_id DESC
LIMIT 10;
```

MySQL can favor applicable ordered access strategies.

A suitable index across all three engines is:

```
CREATE INDEX idx_orders_status_created_id
ON orders (
    status,
    created_at DESC,
    order_id DESC
);
```

The index can restrict access to the completed status while supplying the requested ordering.

This is stronger than merely disabling early-result optimization because it addresses the mismatch between filtering and ordering.

## **13.9 LIMIT does not make every query cheap**

Consider our anchor query:

```
GROUP BY c.category_id, c.name
HAVING AVG(r.rating) > 4.0
ORDER BY total_revenue DESC
LIMIT 5;
```

The database generally must calculate the relevant aggregate results before knowing which five categories have the greatest revenue.

A top-N Sort can reduce final sorting work.

But it does not automatically eliminate the preceding 72-million-row join.

# **14. Predicate pushdown — deep dive**

## **14.1 Push predicates before expensive operations**

Consider:

```
SELECT
    o.order_id,
    u.email
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE u.country_code = 'SG'
  AND u.tier = 'premium';
```

Assume:

```
Users:            5 million
Eligible users: 150,000
Orders:          50 million
```

Conceptually, filtering users first reduces the potential build or outer relation by:

\\[ 5M/150,000=33.33\times \\]

All three engines can perform eligible predicate pushdown automatically.

Rewriting an ordinary INNER JOIN into a derived table does not necessarily improve the plan because the optimizer may already apply the transformation.

## **14.2 Before-and-after conceptual plans**

**Late filtering**

Join all users/orders

## **50M rows**

Apply users filter

## **600K rows**

Return result

## **600K rows**

**Early filtering**

Filter users

## **150K users**

Join eligible users

## **600K rows**

Return result

## **600K rows**

Conceptual transformation. An actual optimizer may combine filtering and access or choose a different physical strategy.

## **14.3 Predicate pushdown through a derived table**

```
SELECT *
FROM (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
) AS d
WHERE d.user_id = 1001;
```

An eligible optimizer transformation can produce the equivalent access:

```
SELECT
    order_id,
    user_id,
    total_amount
FROM orders
WHERE status = 'completed'
  AND user_id = 1001;
```

This allows a composite index on `(user_id, status)` to support a narrow access path.

## **14.4 PostgreSQL CTE optimization boundaries**

Compare:

```
WITH selected_orders AS MATERIALIZED (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
)
SELECT *
FROM selected_orders
WHERE user_id = 1001;
```

With:

```
WITH selected_orders AS NOT MATERIALIZED (
    SELECT
        order_id,
        user_id,
        total_amount
    FROM orders
    WHERE status = 'completed'
)
SELECT *
FROM selected_orders
WHERE user_id = 1001;
```

For this eligible side-effect-free CTE, the second form allows joint optimization of the parent and child expressions.

The first can create a boundary that prevents the parent user filter from restricting the original scan.

This connects directly to Lesson 06.

## **14.5 Push predicates through aggregation**

Consider:

```
SELECT *
FROM (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM orders
    GROUP BY user_id
) AS totals
WHERE user_id = 1001
  AND revenue > 5000;
```

The predicate on the grouping key can potentially move below the aggregation.

The predicate on the aggregate result cannot simply become an ordinary row filter.

Equivalent SQL:

```
SELECT
    user_id,
    SUM(total_amount) AS revenue
FROM orders
WHERE user_id = 1001
GROUP BY user_id
HAVING SUM(total_amount) > 5000;
```

Logical flow:

```
Filter user_id
     |
Aggregate matching orders
     |
Filter aggregate revenue
```

For MySQL, eligible derived-condition-pushdown transformations can move grouping-key conditions into the derived query's WHERE clause and aggregate-result conditions into HAVING.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **14.6 Outer joins and null-rejecting predicates**

This is one of the most important semantic issues in query optimization.

Consider three users:

| user_id | User |
| ------- | ---- |
| 1       | A    |
| 2       | B    |
| 3       | C    |

Orders:

| order_id | user_id | status    |
| -------- | ------- | --------- |
| 10       | 1       | completed |
| 20       | 2       | pending   |

### **Query A — predicate in ON**

```
SELECT
    u.user_id,
    o.order_id
FROM users u
LEFT JOIN orders o
    ON o.user_id = u.user_id
   AND o.status = 'completed';
```

Result:

| user_id | order_id |
| ------- | -------- |
| 1       | 10       |
| 2       | NULL     |
| 3       | NULL     |

All users are preserved.

### **Query B — predicate in WHERE**

```
SELECT
    u.user_id,
    o.order_id
FROM users u
LEFT JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed';
```

Result:

| user_id | order_id |
| ------- | -------- |
| 1       | 10       |

The WHERE predicate rejects the NULL-extended records.

It also rejects the pending order.

For this query, the optimizer can potentially simplify the LEFT JOIN into an INNER JOIN.

**Filter in ON**

1

10

2

NULL

3

NULL

Three preserved users.

**Filter in WHERE**

1

10

~~User 2~~

~~User 3~~

Only matching completed orders survive.

Never move an outer-join predicate from ON to WHERE merely to make it appear more sargable or easier to push down.

The two queries may have different business meanings.

## **14.7 Outer-join simplification expands optimizer search**

An outer join imposes preservation dependencies.

When the optimizer can prove that a later predicate eliminates all NULL-extended rows, the operation may legally become an inner join.

That can expose additional join-order alternatives.

MySQL explicitly documents this optimization and its effect on available join orders.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **14.8 MySQL Index Condition Pushdown**

Index Condition Pushdown, or ICP, differs from general relational predicate pushdown.

Suppose:

```
CREATE INDEX idx_orders_user_status_amount
ON orders (user_id, status, total_amount);
```

Query:

```
SELECT *
FROM orders
WHERE user_id BETWEEN 1000 AND 2000
  AND status = 'completed';
```

The leading user range determines a relevant index-access region.

The storage engine may evaluate the status condition using index entries before retrieving complete table records.

Illustrative noncovering secondary-index access with ICP. The access range and pushed index condition serve different purposes.

Without ICP, more candidate index entries might require full-row retrieval before filtering.

Traditional MySQL EXPLAIN can expose:

```
Using index condition
```

Do not confuse that with:

```
Using index
```

The latter commonly indicates covering-index access.

MySQL documents ICP for eligible access methods and storage-engine conditions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



# **15. Projection pruning and required-column propagation**

## **15.1 Why intermediate row width matters**

Consider two physically retained representations of one million orders.

| Representation | Bytes per record | Modeled payload |
| -------------- | ---------------- | --------------- |
| Wide           | 240              | 240 MB          |
| Narrow         | 32               | 32 MB           |

Reduction:

\\[ 240/32=7.5\times \\]

Projection pruning can reduce:

- Hash-table payload.
- Sort workspace.
- Intermediate storage.
- Parallel communication.
- Memory copying.
- Columnstore access requirements.

## **15.2 Required-column analysis**

Suppose the final query is:

```
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;
```

Required orders columns:

```
user_id
total_amount
status
```

Required users columns:

```
user_id
country_code
```

After the status predicate has been evaluated, the intermediate relation may no longer need to retain `status`.

After the join, it may no longer need to retain `user_id`.

## **15.3 SELECT \* inside a derived table**

Consider:

```
SELECT d.user_id
FROM (
    SELECT *
    FROM orders
) AS d;
```

An optimizer can often eliminate unused columns automatically.

Merely replacing `SELECT *` inside an eligible, merged derived table may not change the execution plan.

Projection becomes more important when the wide result is actually materialized, returned to a client or retained across an optimization boundary.

## **15.4 Inspect row width in each engine**

| Engine     | Useful evidence                                                               |
| ---------- | ----------------------------------------------------------------------------- |
| SQL Server | Estimated Row Size, Output List, memory grant                                 |
| PostgreSQL | Estimated width, VERBOSE output columns                                       |
| MySQL      | JSON plan used_columns where available, temporary-table and iterator evidence |

Remember that estimated row width is not necessarily the exact in-memory representation of a physical operator.

## **15.5 Interactive intermediate-payload calculator**

### **Projection pruning and intermediate data volume**

Intermediate records

**72M**

Original retained width

**160 bytes**

Reduced retained width

**32 bytes**

Original modeled payload

# **11.520 GB**

Narrow modeled payload

# **2.304 GB**

Payload reduction

# **80.0%**

Reduced data movement

# **9.216 GB**

Raw payload model using decimal GB. Excludes tuple headers, alignment, indexes, compression and operator-specific overhead.

# **16. Join elimination — remove unnecessary relational operations**

Join elimination is more powerful than optimizing a join algorithm.

It removes an unnecessary join altogether when the optimizer can prove that doing so preserves the required result.

## **16.1 Primary-key/foreign-key example**

Suppose:

```
users.user_id:
    PRIMARY KEY

orders.user_id:
    NOT NULL
    Validated foreign key referencing users.user_id
```

Query:

```
SELECT
    o.order_id,
    o.total_amount
FROM orders o
JOIN users u
    ON u.user_id = o.user_id;
```

The query does not use columns from users.

Every order is guaranteed to match exactly one user.

Therefore, logically:

```
SELECT
    order_id,
    total_amount
FROM orders;
```

is equivalent under the stated constraints.

## **16.2 Logical proof**

For each orders record:

```
Foreign key guarantees at least one match.
Primary key guarantees at most one match.
Together they guarantee exactly one match.
```

The join neither eliminates nor duplicates orders.

## **16.3 SQL Server trusted foreign keys**

Inspect:

```
SELECT
    name,
    is_disabled,
    is_not_trusted,
    parent_object_id,
    referenced_object_id
FROM sys.foreign_keys
WHERE parent_object_id = OBJECT_ID(N'dbo.orders');
```

A foreign key that is enabled but not trusted may not provide the same proof opportunities to the optimizer.

For an appropriate existing constraint, validation can be performed using:

```
ALTER TABLE dbo.orders
WITH CHECK CHECK CONSTRAINT FK_orders_users;
```

This can require substantial validation work on a large table.

Do not run it indiscriminately in production.

## **16.4 LEFT JOIN elimination**

Consider:

```
SELECT
    o.order_id
FROM orders o
LEFT JOIN users u
    ON u.user_id = o.user_id;
```

If `users.user_id` is unique and no user columns or user-dependent predicates are required, each orders record produces exactly one output record whether or not a user exists.

For this LEFT JOIN case, a foreign-key guarantee of existence is not necessary for the same logical proof.

Uniqueness is essential to prevent duplicate multiplication.

PostgreSQL can eliminate eligible unused LEFT JOIN inputs when the required uniqueness conditions are established.

## **16.5 When elimination is invalid**

| Situation                           | Why the join may be necessary                  |
| ----------------------------------- | ---------------------------------------------- |
| Parent columns are selected         | Their values must be retrieved                 |
| Parent predicate filters results    | It affects qualifying rows                     |
| INNER JOIN has unmatched children   | Removing it adds records                       |
| Nullable foreign key                | NULL children may be removed by the inner join |
| Parent key is not unique            | Join may multiply records                      |
| Security or visibility rules differ | Access can affect the visible result           |

Consider our anchor query:

```
JOIN products p
    ON p.product_id = oi.product_id
WHERE p.is_published = TRUE
```

The products relation supplies both a filter and category information.

It cannot simply be removed because a foreign key exists.

## **16.6 Cross-engine differences**

| Engine     | Investigation                                                                                           |
| ---------- | ------------------------------------------------------------------------------------------------------- |
| SQL Server | Check trusted constraints and whether the parent appears in the final plan                              |
| PostgreSQL | Test eligible unused LEFT JOIN removal; do not assume general FK-based INNER JOIN elimination           |
| MySQL      | Inspect simplification and final table access; do not assume SQL Server-equivalent FK-based elimination |

Logical redundancy and implemented optimizer capability are different questions.

A transformation may be mathematically valid even if a particular database version does not discover or implement it.

# **17. Subquery unnesting and decorrelation**

Subqueries often describe operations in a nested logical form.

The optimizer may transform them into joins or other more efficient relational strategies.

## **17.1 EXISTS and semi joins**

```
SELECT
    u.user_id,
    u.email
FROM users u
WHERE EXISTS (
    SELECT 1
    FROM orders o
    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

This does not require all matching order records to be returned.

It only requires establishing whether each user has at least one match.

That is semi-join semantics.

### **Inner Join versus Semi Join**

## **17.2 Execution-plan translations**

| Engine     | Possible implementation                                                                    |
| ---------- | ------------------------------------------------------------------------------------------ |
| SQL Server | Left Semi Join using Hash Match or Nested Loops                                            |
| PostgreSQL | Hash Semi Join, Merge Semi Join, Nested Loop Semi Join or equivalent unique-inner strategy |
| MySQL      | Semijoin transformations using applicable strategies                                       |

MySQL semijoin strategies include FirstMatch, LooseScan, Duplicate Weedout, materialization and applicable table pullout.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **17.3 Correlated scalar aggregate**

Consider:

```
SELECT
    u.user_id,

    (
        SELECT SUM(o.total_amount)
        FROM orders o
        WHERE o.user_id = u.user_id
    ) AS revenue

FROM users u
WHERE u.country_code = 'SG';
```

A possible implementation:

```
Users access
   |
For every selected user:
   |
Orders index lookup
   |
Aggregate
```

If 150,000 users qualify, the inner operation may execute 150,000 times.

Some optimizers can decorrelate eligible subqueries.

Other cases benefit from an explicit rewrite.

## **17.4 Grouped LEFT JOIN rewrite**

```
WITH order_totals AS (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM orders
    GROUP BY user_id
)
SELECT
    u.user_id,
    t.revenue
FROM users u
LEFT JOIN order_totals t
    ON t.user_id = u.user_id
WHERE u.country_code = 'SG';
```

Potential alternative:

```
Aggregate orders once
        |
Join user summaries
        |
Return selected users
```

The LEFT JOIN preserves users with no orders, for whom the original SUM subquery returns NULL.

## **17.5 Important COUNT correction**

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

A scalar COUNT without matching records returns zero.

A grouped relation joined with LEFT JOIN produces NULL when the group does not exist.

Therefore, the equivalent rewrite needs:

```
WITH order_counts AS (
    SELECT
        user_id,
        COUNT(*) AS order_count
    FROM orders
    GROUP BY user_id
)
SELECT
    u.user_id,
    COALESCE(t.order_count, 0) AS order_count
FROM users u
LEFT JOIN order_counts t
    ON t.user_id = u.user_id;
```

Without `COALESCE`, the rewrite changes the result.

## **17.6 Compare repeated access versus decorrelation**

Assume:

```
Selected users:             150,000
Average lookup cost:         0.04 ms
Broad orders aggregation:     2,500 ms
Final join:                     700 ms
```

Correlated modeled lookup cost:

\\[ 150,000\times0.04=6,000\text{ ms} \\]

Grouped alternative:

\\[ 2500+700=3200\text{ ms} \\]

Potential advantage:

\\[ 6000/3200=1.875\times \\]

But if only ten users qualify:

\\[ 10\times0.04=0.4\text{ ms} \\]

Aggregating the entire orders table would likely be excessive.

This is why decorrelation is not universally beneficial.

## **17.7 Scalar subqueries with multiple matches**

```
SELECT
    u.user_id,
    (
        SELECT o.total_amount
        FROM orders o
        WHERE o.user_id = u.user_id
    )
FROM users u;
```

If a user has multiple orders, this scalar subquery can raise a multiple-row error.

Blindly rewriting it to an ordinary join would instead produce multiple output records.

That is not equivalent.

Some optimizer transformations must preserve scalar-subquery cardinality enforcement.

## **17.8 NOT EXISTS and anti joins**

```
SELECT
    u.user_id
FROM users u
WHERE NOT EXISTS (
    SELECT 1
    FROM orders o
    WHERE o.user_id = u.user_id
);
```

This can become an anti-join strategy.

It returns users for whom no matching order exists.

## **17.9 NOT IN and NULL semantics**

Suppose the inner result contains:

```
1, 2, NULL
```

Query:

```
WHERE user_id NOT IN (
    SELECT user_id FROM some_table
)
```

For a user ID of 3, the comparison against the inner NULL can cause the overall predicate to evaluate to UNKNOWN.

That row is not returned.

An apparently similar NOT EXISTS query can return user 3.

Therefore, NOT IN and NOT EXISTS are not generally interchangeable when NULL values are possible.

Verify nullability and intended semantics before rewriting.

# **18. Aggregate pushdown and preaggregation**

Aggregate pushdown is one of the most effective transformations for high-volume analytical queries.

It can reduce the amount of data entering a join.

## **18.1 Original query**

```
SELECT
    u.country_code,
    SUM(o.total_amount) AS revenue
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;
```

Assume:

```
Completed orders: 35 million
Distinct buyers:   4 million
Country groups:         200
```

The original logical plan may join 35 million order records to users and then aggregate.

## **18.2 Preaggregate orders by user**

```
WITH user_totals AS (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT
    u.country_code,
    SUM(t.revenue) AS revenue
FROM user_totals t
JOIN users u
    ON u.user_id = t.user_id
GROUP BY u.country_code;
```

Assuming compatible arithmetic semantics and a unique user dimension, the result can be equivalent.

## **18.3 Internal transformation**

**Join first**

Completed orders

# **35M**

Join users

# **35M**

Aggregate by country

# **200**

**Aggregate first**

Completed orders

# **35M**

Aggregate by user

# **4M**

Join users

# **4M**

Aggregate by country

# **200**

The preaggregation introduces its own work but can reduce downstream join volume from 35 million to four million records.

Join-input reduction:

\\[ 35M/4M=8.75\times \\]

This is not automatically an 8.75× runtime improvement because preaggregation has a construction cost.

## **18.4 Which aggregate functions can be combined?**

| Aggregate            | Partial state                         | Final combination               |
| -------------------- | ------------------------------------- | ------------------------------- |
| SUM                  | Partial sum                           | Sum of partial sums             |
| COUNT                | Partial count                         | Sum of partial counts           |
| MIN                  | Partial minimum                       | Minimum of partial minima       |
| MAX                  | Partial maximum                       | Maximum of partial maxima       |
| AVG                  | Sum and non-null count                | Total sum / total count         |
| Exact COUNT DISTINCT | Set or equivalent deduplication state | Union and count distinct        |
| Median               | Richer distribution/order state       | Not generally median of medians |

Floating-point rounding, numeric overflow and engine-specific aggregate return types must also be considered.

## **18.5 Why AVG of averages is incorrect**

Suppose:

| Group | Records | Average |
| ----- | ------- | ------- |
| A     | 100     | 10      |
| B     | 10      | 100     |

Incorrect:

\\[ (10+100)/2=55 \\]

Correct weighted average:

\\[ \frac{100(10)+10(100)}{110} =\frac{2000}{110} \approx18.18 \\]

For safe average preaggregation, retain both sum and non-null count.

## **18.6 Aggregate pushdown and cross-table fan-out**

Our anchor query joins orders and reviews.

If a product has:

```
100 sold items
40 reviews
```

the original join produces:

\\[ 100\times40=4000 \\]

combinations.

A review summary per product can retain:

```
review_count
rating_count
rating_sum
```

The query can then calculate the original weighted result without materializing all 4,000 combinations.

This is a mathematical factorization of the original expression, not merely a physical join hint.

# **19. Sargability and expression transformations**

Sargability is one of the most practical topics in query optimization.

A sargable predicate is generally one that can support an effective search argument against a suitable access structure.

## **19.1 Non-sargable date expression**

SQL Server:

```
SELECT *
FROM dbo.orders
WHERE YEAR(created_at) = 2026
  AND MONTH(created_at) = 12;
```

An ordinary index on `created_at` stores timestamp values, not necessarily the extracted year and month expression.

The engine may scan a broad relation and evaluate the functions for many records.

## **19.2 Sargable range rewrite**

```
SELECT *
FROM dbo.orders
WHERE created_at >= '2026-12-01'
  AND created_at <  '2027-01-01';
```

The half-open date range preserves all timestamps in December without requiring assumptions about fractional-second precision.

### **Function evaluation versus direct index range**

## **19.3 PostgreSQL and MySQL equivalents**

PostgreSQL:

```
-- Candidate non-sargable form
SELECT *
FROM orders
WHERE DATE_TRUNC('month', created_at)
      = TIMESTAMP '2026-12-01';
```

MySQL:

```
-- Candidate non-sargable form
SELECT *
FROM orders
WHERE YEAR(created_at) = 2026
  AND MONTH(created_at) = 12;
```

Both can use the corresponding half-open range approach.

For timezone-aware timestamps, calculate boundaries using the intended business timezone rather than assuming every timestamp is stored or interpreted in the same timezone.

## **19.4 Common sargability patterns**

| Problematic expression                | Candidate alternative                           |
| ------------------------------------- | ----------------------------------------------- |
| `YEAR(created_at) = 2026`             | Half-open annual date range                     |
| `amount + 10 = 100`                   | `amount = 90`, if arithmetic semantics permit   |
| `LOWER(email) = 'a@example.com'`      | Matching expression index or normalized column  |
| `LIKE '%example.com'`                 | Suitable specialized search strategy            |
| Column converted to another data type | Match parameter and column types                |
| `COALESCE(status,'x') = 'x'`          | Equivalent explicit NULL logic where applicable |

These are candidate transformations, not universal syntactic rules.

Some engines can automatically rewrite particular functions or use expression-based indexes.

## **19.5 Implicit conversion problems**

SQL Server example:

```
DECLARE @code NVARCHAR(50) = N'ABC123';

SELECT *
FROM dbo.customers
WHERE customer_code = @code;
```

Suppose `customer_code` is `VARCHAR(50)`.

Depending on type precedence, collation and optimization behavior, the comparison can introduce conversion on the indexed column.

Inspect:

```
CONVERT_IMPLICIT
PlanAffectingConvert warning
Seek Predicates
Predicate
Actual Rows Read
```

A potential correction is matching the parameter data type:

```
DECLARE @code VARCHAR(50) = 'ABC123';
```

Do not blindly cast values if doing so changes Unicode behavior, precision or comparison semantics.

## **19.6 SQL Server computed-column index**

If the application genuinely needs to search by a normalized expression:

```
ALTER TABLE dbo.users
ADD normalized_email AS LOWER(email) PERSISTED;
```

```
CREATE INDEX IX_users_normalized_email
ON dbo.users (normalized_email);
```

Query:

```
SELECT *
FROM dbo.users
WHERE normalized_email = 'user@example.com';
```

Indexed computed columns have applicable determinism, precision, data-type and SET-option requirements.

## **19.7 PostgreSQL expression index**

```
CREATE INDEX idx_users_lower_email
ON users (LOWER(email));
```

Query:

```
SELECT *
FROM users
WHERE LOWER(email) = 'user@example.com';
```

This allows a matching indexed expression to support the predicate.

The index does not make every arbitrary expression involving `email` searchable.

## **19.8 MySQL functional index**

```
CREATE INDEX idx_users_lower_email
ON users ((LOWER(email)));
```

This requires a supported expression and an indexable resulting data type.

An alternative is an indexed generated column.

## **19.9 Equality, range and composite keys**

Consider:

```
CREATE INDEX idx_orders_user_created_status
ON orders (user_id, created_at, status);
```

Query:

```
WHERE user_id = 1001
  AND created_at >= '2026-12-01'
  AND status = 'completed'
```

The equality on `user_id` and range on `created_at` can define an index region.

The later status key may assist residual filtering or other applicable index mechanisms, but it does not necessarily narrow the contiguous range in the same way as a leading equality.

An alternative index:

```
CREATE INDEX idx_orders_user_status_created
ON orders (user_id, status, created_at);
```

may provide a more targeted range for this query.

**Index A — (user_id, created_at, status)**

Search a user/date range, then evaluate status within that range.

C

P

R

C

P

C

C

P

C

R

10 illustrated entries examined · 5 completed

**Index B — (user_id, status, created_at)**

Search directly within the completed-status date range.

C

C

C

C

C

P

P

P

R

R

5 illustrated entries in the targeted range

Actual index behavior depends on the engine and available optimizations.

PostgreSQL 18 and MySQL also have applicable skip-scan mechanisms, so the conventional leftmost-prefix principle should not be interpreted as an absolute prohibition on using later index columns.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



# **20. SQL Server optimizer internals**

## **20.1 SQL Server compilation architecture**

A useful conceptual representation is:

```
SQL text
   |
Parsing
   |
Binding / algebrization
   |
Simplification
   |
Optimization
   |
Physical execution plan
```

The optimizer explores alternatives using metadata, statistics and applicable transformation and implementation rules.

Its goal is to find a sufficiently efficient plan within reasonable compilation effort, not to exhaustively prove global optimality.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **20.2 Trivial versus full optimization**

Inspect plan XML:

```
<StmtSimple
    StatementOptmLevel="TRIVIAL"
    StatementSubTreeCost="0.0032831"
    ... >
```

Or:

```
<StmtSimple
    StatementOptmLevel="FULL"
    StatementOptmEarlyAbortReason="GoodEnoughPlanFound"
    StatementSubTreeCost="25.14"
    ... >
```

| Property            | Interpretation                       |
| ------------------- | ------------------------------------ |
| TRIVIAL             | Applicable simpler optimization path |
| FULL                | Full optimization framework was used |
| GoodEnoughPlanFound | Applicable early stopping criterion  |
| TimeOut             | Optimizer exploration limit reached  |

A FULL optimization does not guarantee exhaustive search.

A TRIVIAL plan is not inherently inefficient.

## **20.3 Capture estimated Showplan without executing**

```
SET SHOWPLAN_XML ON;
GO

SELECT
    u.country_code,
    SUM(o.total_amount)
FROM dbo.users u
JOIN dbo.orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code;
GO

SET SHOWPLAN_XML OFF;
GO
```

`GO` is a client batch separator, not a T-SQL statement.

Estimated Showplan is useful when examining a potentially very expensive query without executing its data-processing operations.

Actual cardinalities and runtime resource usage will not be available.

## **20.4 Capture actual plan and compilation timing**

```
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SET STATISTICS XML ON;

SELECT
    u.country_code,
    SUM(o.total_amount)
FROM dbo.users u
JOIN dbo.orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed'
GROUP BY u.country_code
OPTION (RECOMPILE);

SET STATISTICS XML OFF;
SET STATISTICS TIME OFF;
SET STATISTICS IO OFF;
```

Illustrative output:

```
SQL Server parse and compile time:
    CPU time = 80 ms
    elapsed time = 95 ms

SQL Server Execution Times:
    CPU time = 3200 ms
    elapsed time = 1800 ms
```

Separate:

```
Compilation latency
Execution latency
Total request/application latency
```

They are not necessarily identical.

## **20.5 Inspect compilation information**

Relevant plan XML attributes may include:

```
<QueryPlan
    CompileTime="95"
    CompileCPU="80"
    CompileMemory="4096"
    ... >
```

For complex statements, these metrics can help identify excessive planning effort.

## **20.6 Instance-level optimizer diagnostics**

```
SELECT
    counter,
    occurrence,
    value
FROM sys.dm_exec_query_optimizer_info
ORDER BY counter;
```

Inspect applicable counters relating to:

```
optimizations
elapsed time
trivial plan
timeout
memory limit exceeded
```

These are cumulative optimizer-level diagnostics, not a complete per-query record of rejected alternatives.

Their meanings depend on the particular counter. Do not assume `value` always represents a cumulative count.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **20.7 Inspect cached execution plans**

```
SELECT TOP (20)
    qs.execution_count,
    qs.total_worker_time,
    qs.total_elapsed_time,
    qs.total_logical_reads,
    qs.query_hash,
    qs.query_plan_hash,
    st.text,
    qp.query_plan
FROM sys.dm_exec_query_stats qs
CROSS APPLY sys.dm_exec_sql_text(
    qs.sql_handle
) st
CROSS APPLY sys.dm_exec_query_plan(
    qs.plan_handle
) qp
ORDER BY qs.total_worker_time DESC;
```

This helps investigate compiled plan reuse and cumulative workload consumption.

The cached plan is not automatically an actual runtime plan containing complete per-execution operator counters.

## **20.8 Optimizer timeout troubleshooting**

For a complex query containing many joins:

```
StatementOptmEarlyAbortReason = TimeOut
```

Investigate:

| Investigation               | Reason                               |
| --------------------------- | ------------------------------------ |
| Number of joined relations  | Search-space complexity              |
| Nested views and CTEs       | Hidden relation expansion            |
| Repeated subqueries         | Additional transformations           |
| Cardinality errors          | Poor pruning and plan alternatives   |
| Missing indexes             | Limited economical access strategies |
| Compilation time and memory | Actual optimization overhead         |

Possible corrections include simplification, better statistical information and carefully selected staging boundaries.

A temporary table can divide one large optimization problem into smaller ones, but it introduces execution and storage costs.

Microsoft provides specific guidance for optimizer timeout investigations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



# **21. PostgreSQL planner internals**

PostgreSQL's terminology differs from SQL Server's transformation-based optimizer vocabulary.

## **21.1 Query processing architecture**

```
Parser
   |
Analyzed query tree
   |
Rewrite system
   |
Planner / optimizer
   |
Plan tree
   |
Executor
```

The rewrite system can expand views and apply applicable query rewriting.

The planner then considers access paths and join combinations.

## **21.2 Paths versus plans**

A path is a candidate execution strategy represented during planning.

A plan is the executable representation ultimately created from the selected path.

Conceptual planner structures include:

| Structure        | General responsibility                           |
| ---------------- | ------------------------------------------------ |
| PlannerInfo      | Planning context and query-related state         |
| RelOptInfo       | Information about a base or joined relation      |
| Path             | Candidate physical access or processing strategy |
| PathKey          | Representation of useful ordering                |
| RestrictInfo     | Applicable clause information                    |
| EquivalenceClass | Equality-related expressions and properties      |

These are source-code-level concepts, not ordinary SQL catalog tables.

## **21.3 Conceptual RelOptInfo architecture**

```
RelOptInfo: orders
    Estimated rows
    Restriction clauses
    Available indexes
    Candidate paths:
        Seq Scan
        Index Scan
        Bitmap Heap Scan
        Parallel access

RelOptInfo: users
    Estimated rows
    Restriction clauses
    Candidate paths:
        Seq Scan
        Index Scan

RelOptInfo: orders JOIN users
    Estimated join rows
    Join clauses
    Candidate paths:
        Nested Loop
        Hash Join
        Merge Join
```

The planner retains useful alternatives according to their costs and relevant properties.

PostgreSQL's documentation explains the construction of scan and join paths and the final selection of an execution plan.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **21.4 Standard join search**

For ordinary-sized join problems, PostgreSQL can construct join relations level by level.

Conceptually:

```
Level 1: base relations
Level 2: legal two-relation joins
Level 3: legal three-relation joins
...
Final level: complete join relation
```

This resembles the dynamic-programming approach studied earlier, but the implementation handles much more than a single scalar cost per subset.

## **21.5 GEQO — Genetic Query Optimizer**

For large join problems, PostgreSQL can switch to GEQO.

Inspect:

```
SHOW geqo;
SHOW geqo_threshold;
SHOW geqo_effort;
SHOW geqo_pool_size;
SHOW geqo_generations;
SHOW geqo_seed;
```

The standard `geqo_threshold` is 12 FROM items, subject to applicable planning and query-flattening behavior.

GEQO uses heuristic search rather than exhaustively enumerating the normal set of join combinations.

Conceptual genetic search, not a complete representation of PostgreSQL's GEQO implementation.

GEQO can reduce planning effort substantially for large join queries, while potentially missing better join orders.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **21.6 Controlling explicit join order**

```
BEGIN;

SET LOCAL join_collapse_limit = 1;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id;

ROLLBACK;
```

This can make applicable explicit JOIN structures constrain join-order planning.

PostgreSQL also exposes `from_collapse_limit`, which influences eligible subquery flattening.

These are different controls.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **21.7 Compare competing join implementations**

```
BEGIN;

SET LOCAL enable_hashjoin = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
GROUP BY u.country_code;

ROLLBACK;
```

Other applicable controls:

```
SET LOCAL enable_nestloop = off;
SET LOCAL enable_mergejoin = off;
SET LOCAL enable_seqscan = off;
SET LOCAL enable_bitmapscan = off;
```

These settings discourage or disable consideration of applicable strategies where alternatives exist.

They do not always guarantee the complete absence of a required operation.

## **21.8 Inspect planning overhead**

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    VERBOSE,
    SETTINGS
)
SELECT ...
```

Replace the placeholder with a valid target query.

Typical output:

```
Planning Time: 14.821 ms
Execution Time: 982.120 ms
```

For historical workload analysis, `pg_stat_statements` can expose planning metrics when planning tracking is enabled.

```
SELECT
    queryid,
    calls,
    plans,
    mean_plan_time,
    mean_exec_time,
    total_plan_time,
    total_exec_time
FROM pg_stat_statements
ORDER BY total_plan_time DESC
LIMIT 20;
```

Planning tracking introduces instrumentation overhead and must be appropriately configured.

## **21.9 When planning becomes a production bottleneck**

Suppose a statement executes 10,000 times per minute.

```
Planning cost per execution: 5 ms
Execution cost per execution: 2 ms
```

Modeled planning time consumed across calls:

\\[ 10,000\times5=50,000\text{ ms/minute} \\]

Modeled execution time:

\\[ 10,000\times2=20,000\text{ ms/minute} \\]

Planning represents:

\\[ 50,000/(50,000+20,000)=71.43\\% \\]

of the combined modeled work-duration total.

These are accumulated durations, not necessarily CPU time.

Prepared statements and appropriate plan reuse can matter substantially for very frequently executed inexpensive queries.

# **22. MySQL optimizer internals and Optimizer Trace**

MySQL offers an especially useful interface for inspecting parts of its optimization decision process.

## **22.1 Conceptual optimization phases**

```
SQL query block
   |
Preparation and transformations
   |
Predicate and equality analysis
   |
Range/access-path estimation
   |
Join-order enumeration
   |
Join strategy and access selection
   |
Ordering and aggregation decisions
   |
Execution plan
```

MySQL supports transformation of eligible subqueries, derived-table merging, condition pushdown and semijoin strategies.

The exact optimization sequence depends on the query and implementation.

## **22.2 Three plan inspection formats**

Traditional EXPLAIN:

```
EXPLAIN
SELECT *
FROM orders
WHERE user_id = 1001;
```

JSON plan:

```
EXPLAIN FORMAT=JSON
SELECT *
FROM orders
WHERE user_id = 1001;
```

Actual iterator execution:

```
EXPLAIN ANALYZE
SELECT *
FROM orders
WHERE user_id = 1001;
```

| Interface           | Main purpose                         |
| ------------------- | ------------------------------------ |
| Traditional EXPLAIN | Compact access and join summary      |
| JSON EXPLAIN        | Detailed estimated plan information  |
| EXPLAIN ANALYZE     | Actual iterator execution statistics |
| Optimizer Trace     | Selected internal decision evidence  |

## **22.3 Enable Optimizer Trace**

```
SET @old_trace = @@SESSION.optimizer_trace;

SET @old_trace_mem =
    @@SESSION.optimizer_trace_max_mem_size;

SET SESSION optimizer_trace = 'enabled=on';

SET SESSION optimizer_trace_max_mem_size = 1048576;
```

Execute the target optimization:

```
EXPLAIN
SELECT
    u.user_id,
    o.order_id
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
WHERE u.country_code = 'SG'
  AND o.status = 'completed';
```

Retrieve the trace immediately:

```
SELECT
    QUERY,
    JSON_PRETTY(TRACE) AS optimizer_trace,
    MISSING_BYTES_BEYOND_MAX_MEM_SIZE,
    INSUFFICIENT_PRIVILEGES
FROM information_schema.OPTIMIZER_TRACE;
```

Restore settings:

```
SET SESSION optimizer_trace = @old_trace;

SET SESSION optimizer_trace_max_mem_size =
    @old_trace_mem;
```

## **22.4 Trace structure**

Typical areas of interest include:

```
{
  "steps": [
    {
      "join_preparation": {}
    },
    {
      "join_optimization": {}
    },
    {
      "join_execution": {}
    }
  ]
}
```

The above is a schematic structure.

A real trace can contain extensive nested details about expressions, ranges, costs and candidate join prefixes.

An EXPLAIN trace need not contain meaningful runtime execution information.

## **22.5 Inspect predicate transformation**

Illustrative excerpt:

```
{
  "condition_processing": {
    "condition": "WHERE",
    "original_condition": "...",
    "steps": [
      {
        "transformation": "equality_propagation",
        "resulting_condition": "..."
      },
      {
        "transformation": "constant_propagation",
        "resulting_condition": "..."
      },
      {
        "transformation": "trivial_condition_removal",
        "resulting_condition": "..."
      }
    ]
  }
}
```

This helps investigate whether the optimizer simplified the predicates or inferred additional conditions.

## **22.6 Inspect range-analysis alternatives**

Illustrative excerpt:

```
{
  "range_analysis": {
    "table_scan": {
      "rows": 1000000,
      "cost": 100100
    },
    "analyzing_range_alternatives": {
      "range_scan_alternatives": [
        {
          "index": "idx_orders_user",
          "rows": 100,
          "cost": 110,
          "chosen": true
        },
        {
          "index": "idx_orders_status",
          "rows": 800000,
          "cost": 250000,
          "chosen": false,
          "cause": "cost"
        }
      ]
    }
  }
}
```

This is a constructed trace example, not captured MySQL output.

Interpretation:

| Candidate    | Estimated rows | Estimated cost |
| ------------ | -------------- | -------------- |
| Table scan   | 1M             | 100,100        |
| User index   | 100            | 110            |
| Status index | 800K           | 250,000        |

The user index is much more economical in this hypothetical situation.

## **22.7 Inspect considered join prefixes**

Illustrative trace:

```
{
  "considered_execution_plans": [
    {
      "plan_prefix": [],
      "table": "u",
      "rows_for_plan": 1000,
      "cost_for_plan": 300
    },
    {
      "plan_prefix": ["u"],
      "table": "o",
      "rows_for_plan": 100000,
      "cost_for_plan": 15000
    },
    {
      "plan_prefix": [],
      "table": "o",
      "rows_for_plan": 800000,
      "cost_for_plan": 120000,
      "pruned_by_cost": true
    }
  ]
}
```

Trace evidence can expose cases where an alternative is rejected for estimated cost.

The exact field names and nesting vary across queries and optimizer behavior.

MySQL documents trace areas for preparation, transformations, range analysis and candidate-plan decisions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **22.8 Interactive trace interpretation example**

### **Illustrative join-prefix costing**

Estimated qualifying users

**1,000**

Estimated qualifying orders

**800,000**

Estimated orders per selected user

**100**

Users-first path

**15,000**

Orders-first path

**200,000**

Preferred modeled join prefix

## **Users → Orders**

Arbitrary teaching cost functions, not the MySQL optimizer's internal cost implementation.

## **22.9 Trace truncation**

Always inspect:

```
MISSING_BYTES_BEYOND_MAX_MEM_SIZE
```

If this value is nonzero, the stored trace is incomplete.

Do not conclude that the optimizer failed to consider an alternative merely because it does not appear in a truncated trace.

The trace memory limit determines how much evidence can be retained.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **22.10 MySQL search controls**

```
SHOW VARIABLES LIKE 'optimizer_search_depth';

SHOW VARIABLES LIKE 'optimizer_prune_level';

SHOW VARIABLES LIKE 'optimizer_switch';
```

For laboratory experiments, these controls can help investigate the relationship between optimization effort and plan choice.

Use session-level changes, save existing values and restore them afterward.

## **22.11 Do not confuse a trace with runtime evidence**

| Optimizer Trace answers            | EXPLAIN ANALYZE answers                    |
| ---------------------------------- | ------------------------------------------ |
| Why was an access path considered? | How many rows did it actually produce?     |
| What was the estimated cost?       | What elapsed iterator timing was observed? |
| Which transformations occurred?    | How many times did the operation execute?  |
| Why was a candidate rejected?      | Did the chosen strategy perform well?      |

The two interfaces complement one another.

# **23. Query hints and controlled optimizer experiments**

Hints allow you to investigate alternative physical strategies.

They should primarily be understood as experimental controls before being considered permanent production policies.

## **23.1 SQL Server join algorithm hints**

Baseline:

```
SELECT
    u.country_code,
    SUM(o.total_amount)
FROM dbo.users u
JOIN dbo.orders o
    ON o.user_id = u.user_id
GROUP BY u.country_code;
```

Compare:

```
OPTION (HASH JOIN);
```

```
OPTION (LOOP JOIN);
```

```
OPTION (MERGE JOIN);
```

Append one applicable OPTION clause to the original statement before its terminating semicolon.

These query-level join hints restrict applicable physical join choices.

They can fail if no valid plan satisfies the imposed restrictions.

## **23.2 SQL Server FORCE ORDER**

```
SELECT
    COUNT_BIG(*)
FROM dbo.users u
JOIN dbo.orders o
    ON o.user_id = u.user_id
JOIN dbo.order_items oi
    ON oi.order_id = o.order_id
OPTION (FORCE ORDER);
```

This preserves the applicable syntactic join order during optimization.

It does not eliminate every possible physical role reversal.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **23.3 SQL Server access-path hints**

```
SELECT *
FROM dbo.orders WITH (FORCESEEK)
WHERE user_id = 1001;
```

Or:

```
SELECT *
FROM dbo.orders WITH (FORCESCAN)
WHERE status = 'completed';
```

These can establish whether another access strategy would be useful.

Do not permanently force a seek simply because the graphical scan operator looks expensive.

## **23.4 PostgreSQL controlled alternatives**

```
BEGIN;

SET LOCAL enable_hashjoin = off;
SET LOCAL enable_mergejoin = off;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id;

ROLLBACK;
```

This encourages an applicable Nested Loop alternative.

PostgreSQL core does not provide a direct general-purpose query-hint syntax equivalent to SQL Server OPTION hints.

Extensions may introduce their own mechanisms.

## **23.5 MySQL join-order hints**

```
EXPLAIN ANALYZE
SELECT /*+ JOIN_ORDER(u, o, oi) */
    COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id;
```

Another available mechanism is:

```
EXPLAIN ANALYZE
SELECT STRAIGHT_JOIN
    COUNT(*)
FROM users u
JOIN orders o
    ON o.user_id = u.user_id
JOIN order_items oi
    ON oi.order_id = o.order_id;
```

`STRAIGHT_JOIN` can also affect other transformations, including applicable semijoin behavior. It is not merely a neutral join-order experiment in every query.

## **23.6 MySQL access-path controls**

```
SELECT *
FROM orders FORCE INDEX (idx_orders_user)
WHERE user_id = 1001;
```

Or:

```
SELECT *
FROM orders IGNORE INDEX (idx_orders_user)
WHERE user_id = 1001;
```

For Hash Join investigation in MySQL 8.4, use the applicable `BNL`/`NO_BNL` controls rather than assuming `HASH_JOIN`/`NO_HASH_JOIN` hints remain effective.

The latter hints have no effect in MySQL 8.4.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **23.7 Cross-engine hint comparison**

| Diagnostic intention             | SQL Server                  | PostgreSQL                    | MySQL                                  |
| -------------------------------- | --------------------------- | ----------------------------- | -------------------------------------- |
| Constrain join order             | FORCE ORDER                 | join_collapse_limit           | JOIN_ORDER / STRAIGHT_JOIN             |
| Investigate Nested Loop          | LOOP JOIN                   | enable_hashjoin/mergejoin     | Applicable optimizer strategy controls |
| Investigate Hash Join            | HASH JOIN                   | enable_hashjoin               | BNL/NO_BNL controls                    |
| Investigate scan                 | FORCESCAN                   | Discourage index paths        | IGNORE INDEX                           |
| Investigate index access         | FORCESEEK                   | Discourage sequential access  | FORCE INDEX                            |
| Investigate materialization      | Applicable hints or staging | MATERIALIZED/NOT MATERIALIZED | MERGE/NO_MERGE                         |
| Investigate early-result costing | DISABLE_OPTIMIZER_ROWGOAL   | LIMIT and path comparisons    | Applicable ordering preferences        |

## **23.8 Hint adoption decision**

Before retaining a permanent hint, establish:

| Requirement                      | Reason                                            |
| -------------------------------- | ------------------------------------------------- |
| Representative parameter testing | Prevent value-specific regressions                |
| Correctness verification         | Preserve intended results                         |
| Concurrency testing              | Avoid workload-level resource regressions         |
| Version compatibility            | Optimizer behavior can change after upgrades      |
| Monitoring                       | Detect when the imposed strategy becomes obsolete |
| Rollback plan                    | Restore normal optimization if necessary          |

A hint that improves one execution can restrict future beneficial optimizer transformations.

# **24. Complete before-and-after optimization investigations**

The following three scenarios demonstrate different root causes.

All timings and plans in this section are illustrative.

## **24.1 SQL Server — bad row-goal strategy**

Target query:

```
SELECT TOP (20)
    order_id,
    user_id,
    created_at,
    total_amount
FROM dbo.orders
WHERE status = 'refunded'
ORDER BY created_at DESC, order_id DESC;
```

Existing index:

```
CREATE INDEX IX_orders_created
ON dbo.orders (created_at DESC, order_id DESC);
```

Assume:

```
Total orders:          50M
Refunded orders:       1M
Recent refund records: Rare in newest order ranges
```

### **Before**

```
Top
  Actual Rows: 20

  -> Index Scan: IX_orders_created
       Actual Rows Read: 2800000
       Actual Rows: 20

       Predicate:
           status = 'refunded'
```

This abbreviated plan represents the ordered-access strategy. A noncovering index can additionally require base-row lookups.

The scan is ordered but not effectively restricted by status.

Rejected or otherwise nonqualifying entries:

\\[ 2,800,000-20=2,799,980 \\]

### **Diagnostic alternative**

```
SELECT TOP (20)
    order_id,
    user_id,
    created_at,
    total_amount
FROM dbo.orders
WHERE status = 'refunded'
ORDER BY created_at DESC, order_id DESC
OPTION (
    USE HINT('DISABLE_OPTIMIZER_ROWGOAL')
);
```

If the alternative plan performs better, investigate why the ordered access was expected to terminate early.

### **Structural correction**

```
CREATE INDEX IX_orders_status_created_cover
ON dbo.orders (
    status,
    created_at DESC,
    order_id DESC
)
INCLUDE (user_id, total_amount);
```

### **Potential after-plan**

```
Top
  Actual Rows: 20

  -> Index Seek:
       IX_orders_status_created_cover

       Seek Predicate:
           status = 'refunded'

       Ordered: True

       Actual Rows Read: 20
       Actual Rows: 20
```

| Metric               | Before       | After        |
| -------------------- | ------------ | ------------ |
| Qualifying output    | 20           | 20           |
| Candidate rows read  | 2.8M         | 20           |
| Sort                 | Not required | Not required |
| Illustrative elapsed | 4,500 ms     | 3 ms         |

Modeled row-access reduction:

\\[ 2,800,000/20=140,000\times \\]

The new index aligns filtering and ordering.

It addresses the structural cause rather than depending on a permanently disabled row goal.

## **24.2 PostgreSQL — optimization fence prevents selective access**

Target:

```
WITH totals AS MATERIALIZED (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT *
FROM totals
WHERE user_id = 1001;
```

Assume:

```
Completed orders: 35M
Groups:            4M
Orders for user:  100
```

### **Before**

```
CTE Scan on totals
  Filter: (user_id = 1001)
  Rows Removed by Filter: 3999999

  CTE totals
    -> HashAggregate
         (actual rows=4000000 loops=1)

         -> Seq Scan on orders
              (actual rows=35000000 loops=1)
```

The database performs a broad aggregation before retaining one user group.

### **Rewrite**

```
WITH totals AS NOT MATERIALIZED (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT *
FROM totals
WHERE user_id = 1001;
```

Suitable index:

```
CREATE INDEX idx_orders_user_status
ON orders (user_id, status)
INCLUDE (total_amount);
```

### **Potential after-plan**

```
GroupAggregate
  (actual rows=1 loops=1)

  Group Key: user_id

  -> Index Only Scan
       using idx_orders_user_status

       Index Cond:
         ((user_id = 1001)
          AND (status = 'completed'))

       (actual rows=100 loops=1)
```

Index-only behavior depends on PostgreSQL visibility information.

| Metric                      | Before                | After        |
| --------------------------- | --------------------- | ------------ |
| Orders entering aggregation | 35M                   | 100          |
| Intermediate groups         | 4M                    | 1            |
| CTE storage                 | Broad retained result | Not required |
| Illustrative elapsed        | 22 s                  | 0.4 ms       |

The original forced boundary prevented a beneficial joint optimization.

## **24.3 MySQL — non-sargable date filtering and inefficient join order**

Original:

```
SELECT
    u.country_code,
    COUNT(*) AS order_count,
    SUM(o.total_amount) AS revenue
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE YEAR(o.created_at) = 2026
  AND MONTH(o.created_at) = 12
  AND o.status = 'completed'
  AND u.country_code = 'SG'
GROUP BY u.country_code;
```

Assume:

```
Orders:             50M
December completed: 500K
Selected SG orders:  50K
```

### **Before**

```
-> Aggregate using temporary table

    -> Nested loop inner join

        -> Filter:
             year(created_at) = 2026
             month(created_at) = 12
             status = 'completed'

            -> Table scan on orders
               (actual rows=50000000 loops=1)

        -> Filter: country_code = 'SG'

            -> Single-row index lookup on users
               (actual rows=1 loops=500000)
```

### **Rewrite**

```
SELECT
    u.country_code,
    COUNT(*) AS order_count,
    SUM(o.total_amount) AS revenue
FROM orders o
JOIN users u
    ON u.user_id = o.user_id
WHERE o.created_at >= '2026-12-01'
  AND o.created_at <  '2027-01-01'
  AND o.status = 'completed'
  AND u.country_code = 'SG'
GROUP BY u.country_code;
```

Candidate index:

```
CREATE INDEX idx_orders_status_date_user_amount
ON orders (
    status,
    created_at,
    user_id,
    total_amount
);
```

Alternative user-driven access index:

```
CREATE INDEX idx_orders_user_status_date_amount
ON orders (
    user_id,
    status,
    created_at,
    total_amount
);
```

The indexes support different join orders.

The first favors date/status-driven orders access.

The second favors parameterized order access from selected users.

Do not automatically retain both without benchmarking their workload value and write cost.

### **Potential after-plan**

```
-> Aggregate

    -> Nested loop inner join

        -> Covering index range scan on orders
           (actual rows=500000 loops=1)

        -> Filter: country_code = 'SG'

            -> Single-row index lookup on users
               (actual rows=1 loops=500000)
```

| Metric                 | Before              | After                       |
| ---------------------- | ------------------- | --------------------------- |
| Orders examined        | 50M                 | 500K matching index entries |
| Qualifying final input | 50K                 | 50K                         |
| Date predicate         | Function evaluation | Direct range                |
| Illustrative elapsed   | 11.8 s              | 1.6 s                       |

The improvement comes from eliminating unnecessary order-side examination.

Use Optimizer Trace to compare the estimated costs of both available index strategies and their associated join prefixes.

## **24.4 Compare the investigations**

Before

After

0 ms6K ms12K ms18K ms24K msSQL ServerPostgreSQLMySQL

Separate constructed workloads. These figures illustrate different transformations and are not measured cross-engine benchmarks.

| Engine     | Root cause                                                 | Structural correction               |
| ---------- | ---------------------------------------------------------- | ----------------------------------- |
| SQL Server | Early termination assumption with inappropriate index      | Align filtering and ordering        |
| PostgreSQL | Materialization boundary blocks selective optimization     | Permit predicate pushdown           |
| MySQL      | Expression-based filtering prevents efficient range access | Sargable rewrite and suitable index |

# **25. Complete six-table anchor-query optimization**

We now apply all the major concepts of this lesson to our established e-commerce reporting query.

## **25.1 Original query**

PostgreSQL syntax:

```
SELECT
    c.name AS category_name,
    COUNT(DISTINCT o.user_id) AS unique_buyers,
    SUM(oi.quantity * oi.unit_price) AS total_revenue,
    AVG(r.rating) AS avg_rating,
    COUNT(DISTINCT oi.product_id) AS products_sold

FROM order_items oi

JOIN orders o
    ON oi.order_id = o.order_id

JOIN users u
    ON o.user_id = u.user_id

JOIN products p
    ON oi.product_id = p.product_id

JOIN categories c
    ON p.category_id = c.category_id

JOIN reviews r
    ON r.product_id = oi.product_id

WHERE o.status = 'completed'
  AND o.created_at >= NOW() - INTERVAL '90 days'
  AND u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND p.is_published = TRUE

GROUP BY c.category_id, c.name

HAVING AVG(r.rating) > 4.0

ORDER BY total_revenue DESC

LIMIT 5;
```

## **25.2 Identify the logical requirements**

| Relation    | Required contribution                        |
| ----------- | -------------------------------------------- |
| users       | Geography and tier filtering                 |
| orders      | User relationship, status and date filtering |
| order_items | Sold products, quantity and price            |
| products    | Published filter and category mapping        |
| reviews     | Rating values and review multiplicity        |
| categories  | Category name and grouping identity          |

Every relation has an intended contribution.

None should be automatically removed merely because foreign-key relationships exist.

## **25.3 Candidate join starting points**

The optimizer could begin from several places.

| Starting relation | Possible advantage                      | Possible disadvantage                   |
| ----------------- | --------------------------------------- | --------------------------------------- |
| users             | Restrictive geography/tier filter       | Many subsequent indexed lookups         |
| orders            | Selective recent-order range            | May retrieve many ineligible users      |
| order_items       | Useful covering or columnstore access   | Largest source relation                 |
| products          | Selective published/category predicates | Publication may retain most products    |
| categories        | Very small dimension                    | No restrictive category filter          |
| reviews           | Useful preaggregation                   | Raw reviews join can amplify sales rows |

The smallest table is not necessarily the best starting point.

A 5,000-row categories table can still lead to enormous downstream fan-out.

## **25.4 Candidate A — selective users first**

Assume the established illustrative row flow:

```
150,000 qualifying users
      |
600,000 recent completed orders
      |
1,800,000 qualifying order items
      |
72,000,000 item-review combinations
      |
3,500 category groups
      |
1,240 groups passing HAVING
      |
5 final categories
```

Users-first can be effective if users filtering is selective and appropriate order access paths exist.

However, an incorrect initial estimate of 300 users can result in a poor repeated-lookup strategy.

That was the major finding of Lesson 08.

## **25.5 Candidate B — recent orders first**

```
Recent completed orders
      |
Join and filter users
      |
Retrieve corresponding items
      |
Filter published products
      |
Join reviews
      |
Aggregate categories
```

This may be more attractive when recent completed orders are highly selective.

Its benefit depends on the true relative selectivity of the users and orders predicates, as well as index availability.

## **25.6 Candidate C — review expansion too early**

Suppose all 150 million order_items are joined with reviews before restrictive user and order filters.

At an illustrative average of 40 matching reviews per item:

\\[ 150M\times40=6\text{ billion rows} \\]

Only a relatively small portion may survive the subsequent sales filters.

### **Why early join amplification is dangerous**

Filter sales before review join

**72M**

Review join before sales filtering

**6B**

Illustrative equal-average-fan-out scenario. Actual global and filtered review multiplicities may differ substantially.

The early-expansion alternative has approximately:

\\[ 6B/72M=83.33\times \\]

more intermediate joined records.

## **25.7 Candidate D — factorize review multiplicity**

As established in previous lessons, we can transform the original mathematical result using a review summary.

```
WITH review_stats AS (
    SELECT
        product_id,
        COUNT(*) AS review_count,
        COUNT(rating) AS rating_count,
        SUM(CAST(rating AS DECIMAL(20,6)))
            AS rating_sum
    FROM reviews
    GROUP BY product_id
)
SELECT
    c.name AS category_name,

    COUNT(DISTINCT o.user_id)
        AS unique_buyers,

    SUM(
        oi.quantity
        * oi.unit_price
        * rs.review_count
    ) AS total_revenue,

    SUM(rs.rating_sum)
        / NULLIF(SUM(rs.rating_count), 0)
        AS avg_rating,

    COUNT(DISTINCT oi.product_id)
        AS products_sold

FROM order_items oi
JOIN orders o
    ON oi.order_id = o.order_id
JOIN users u
    ON o.user_id = u.user_id
JOIN products p
    ON oi.product_id = p.product_id
JOIN categories c
    ON p.category_id = c.category_id
JOIN review_stats rs
    ON rs.product_id = oi.product_id

WHERE o.status = 'completed'
  AND o.created_at >= NOW() - INTERVAL '90 days'
  AND u.tier IN ('premium', 'enterprise')
  AND u.country_code IN ('SG', 'MY')
  AND p.is_published = TRUE

GROUP BY c.category_id, c.name

HAVING
    SUM(rs.rating_sum)
    / NULLIF(SUM(rs.rating_count), 0) > 4.0

ORDER BY
    total_revenue DESC,
    c.category_id

LIMIT 5;
```

This transformation preserves the original review-weighted mathematics, subject to compatible numeric precision, overflow behavior and rounding.

The deterministic category-ID tie-breaker should also be added to the original query when validating equivalence.

## **25.8 Before-and-after internal plan architecture**

This transformation changes the optimizer's search problem.

Instead of choosing physical operations that must process 72 million matching combinations, it can optimize a much narrower relational result.

## **25.9 Candidate indexes for alternative join orders**

| Relation    | Users-driven strategy          | Orders-driven strategy                      |
| ----------- | ------------------------------ | ------------------------------------------- |
| users       | country_code, tier, user_id    | Primary key with applicable covering access |
| orders      | user_id, status, created_at    | status, created_at, user_id                 |
| order_items | order_id, product_id           | order_id, product_id                        |
| products    | Primary key / published access | Primary key / published access              |
| reviews     | product_id, rating             | product_id, rating                          |
| categories  | Primary key                    | Primary key                                 |

These are candidate key orders, not a recommendation to create every index.

Existing clustered keys, covering behavior, write amplification and table-specific workloads must be considered.

### **SQL Server example**

```
CREATE INDEX IX_users_country_tier
ON dbo.users (country_code, tier)
INCLUDE (user_id);

CREATE INDEX IX_orders_user_status_date
ON dbo.orders (
    user_id,
    status,
    created_at
)
INCLUDE (order_id);

CREATE INDEX IX_order_items_order_product
ON dbo.order_items (
    order_id,
    product_id
)
INCLUDE (quantity, unit_price);

CREATE INDEX IX_reviews_product_rating
ON dbo.reviews (product_id)
INCLUDE (rating);
```

### **PostgreSQL example**

```
CREATE INDEX ix_users_country_tier
ON users (country_code, tier)
INCLUDE (user_id);

CREATE INDEX ix_orders_completed_user_date
ON orders (user_id, created_at)
INCLUDE (order_id)
WHERE status = 'completed';

CREATE INDEX ix_order_items_order_product
ON order_items (order_id, product_id)
INCLUDE (quantity, unit_price);

CREATE INDEX ix_reviews_product_rating
ON reviews (product_id)
INCLUDE (rating);
```

The PostgreSQL partial index targets the completed-order subset.

Its usability depends on whether the planner can establish that the query predicate implies the index predicate.

### **MySQL example**

```
CREATE INDEX idx_users_country_tier
ON users (country_code, tier);

CREATE INDEX idx_orders_user_status_date
ON orders (
    user_id,
    status,
    created_at
);

CREATE INDEX idx_order_items_order_cover
ON order_items (
    order_id,
    product_id,
    quantity,
    unit_price
);

CREATE INDEX idx_reviews_product_rating
ON reviews (product_id, rating);
```

These examples assume the established primary-key design. InnoDB secondary indexes retain applicable primary-key values.

## **25.10 Separate physical optimization from business correction**

The original query multiplies item revenue by review multiplicity.

That is probably not the intended business definition of revenue.

A business-corrected version would compute:

```
Sales:
    Every qualifying order item counted once.

Ratings:
    Reviews aggregated across the intended sold-product population.

Buyers:
    Distinct qualifying users.

Products sold:
    Distinct qualifying product IDs.
```

These results should be aggregated independently at category grain before final combination.

The exact definition of average rating must be confirmed: review-weighted, product-weighted or sales-weighted averages are different business metrics.

## **25.11 Complete optimization comparison**

| Variant | Main change                                                | Modeled elapsed |
| ------- | ---------------------------------------------------------- | --------------- |
| A       | Original query, poor estimates                             | 150 s           |
| B       | Improved statistics                                        | 48 s            |
| C       | Improved access paths                                      | 30 s            |
| D       | Factorized review processing                               | 18 s            |
| E       | Combined factorization, statistics and access improvements | 6 s             |

0 s40 s80 s120 s160 sA — OriginalB — StatisticsC — AccessD — FactorizedE — Combined

The most effective optimizer strategy is often not forcing a better plan for an inherently expensive relational expression.

It is supplying a better relational expression, accurate statistical information and suitable physical access paths.

# **26. Practical laboratories**

These laboratories build on the datasets created in Lessons 06–08.

No knowledge assessment is included.

Use disposable database environments. Avoid global configuration changes or cache clearing on production systems.

## **Laboratory 01 — Textual join order versus physical join order**

Execute:

```
SELECT
    COUNT(*)
FROM lab_users u
JOIN lab_orders o
    ON o.user_id = u.user_id
WHERE u.user_id BETWEEN 1 AND 100;
```

Then:

```
SELECT
    COUNT(*)
FROM lab_orders o
JOIN lab_users u
    ON u.user_id = o.user_id
WHERE u.user_id BETWEEN 1 AND 100;
```

Using the original Lesson 06 dataset, both queries return 10,000 matching orders.

Inspect:

| Measurement             | Query A | Query B |
| ----------------------- | ------- | ------- |
| Physical outer relation |         |         |
| Join algorithm          |         |         |
| Access path             |         |         |
| Estimated rows          |         |         |
| Actual rows             | 10,000  | 10,000  |
| Elapsed time            |         |         |

Expected learning outcome: textual INNER JOIN order does not necessarily determine physical join order.

## **Laboratory 02 — Three-table join enumeration**

Create a third relation representing order items.

```
CREATE TABLE lab_items (
    item_id BIGINT NOT NULL PRIMARY KEY,
    order_id BIGINT NOT NULL,
    product_id INT NOT NULL,
    quantity INT NOT NULL
);
```

Populate it from existing orders:

```
INSERT INTO lab_items
SELECT
    order_id * 10 + 1,
    order_id,
    1 + (order_id % 10000),
    1
FROM lab_orders;
```

```
INSERT INTO lab_items
SELECT
    order_id * 10 + 2,
    order_id,
    1 + (order_id % 10000),
    2
FROM lab_orders;
```

```
INSERT INTO lab_items
SELECT
    order_id * 10 + 3,
    order_id,
    1 + (order_id % 10000),
    1
FROM lab_orders;
```

Expected records: three million.

Create a useful index:

```
CREATE INDEX idx_lab_items_order
ON lab_items (order_id);
```

Refresh statistics using the relevant engine command.

Target:

```
SELECT COUNT(*)
FROM lab_users u
JOIN lab_orders o
    ON o.user_id = u.user_id
JOIN lab_items i
    ON i.order_id = o.order_id
WHERE u.user_id BETWEEN 1 AND 100;
```

Expected output:

\\[ 100\times100\times3=30,000 \\]

Compare default optimization with constrained join orders.

SQL Server:

```
OPTION (FORCE ORDER);
```

PostgreSQL:

```
SET LOCAL join_collapse_limit = 1;
```

Use the setting inside a transaction.

MySQL:

```
SELECT /*+ JOIN_ORDER(u,o,i) */
    COUNT(*)
...
```

Complete the statement using the target query's FROM and WHERE clauses.

Compare intermediate cardinality and physical strategies.

## **Laboratory 03 — Write a miniature join optimizer**

The following Python exercise implements a simple cost-based optimizer for connected subsets.

It reproduces the mathematical example in section 9.

```
from itertools import combinationsrelations = {    "A": (100, 10),    "B": (100000, 200),    "C": (300000, 500),    "D": (1000, 20),}cardinality = {    "A": 100,    "B": 100000,    "C": 300000,    "D": 1000,    "AB": 1000,    "BC": 300000,    "CD": 3000,    "ABC": 3000,    "BCD": 3000,    "ABCD": 30,}best = {    name: (cost, name)    for name, (_, cost) in relations.items()}def subsets(values, count):    return [        "".join(x)        for x in combinations(values, count)    ]def join_cost(left, right, result):    return (        cardinality[left]
```

The minimum modeled cost for ABCD is 1,139.13.

Several plans can tie under this cost model. The Python tuple comparison chooses one of them.

Extend this implementation to retain two alternatives per group:

```
Best unordered plan
Best ordered plan
```

Add a Sort cost whenever the consumer requires an order the child cannot deliver.

This demonstrates why retaining physical properties matters to join enumeration.

## **Laboratory 04 — Interesting index orders**

Baseline:

```
SELECT
    user_id,
    SUM(total_amount)
FROM lab_orders
WHERE status = 'completed'
GROUP BY user_id
ORDER BY user_id;
```

Create an appropriate index if absent.

SQL Server and PostgreSQL:

```
CREATE INDEX idx_lab_orders_status_user
ON lab_orders (status, user_id)
INCLUDE (total_amount);
```

MySQL:

```
CREATE INDEX idx_lab_orders_status_user_amount
ON lab_orders (status, user_id, total_amount);
```

Compare:

| Metric                | Before | After |
| --------------------- | ------ | ----- |
| Scan/access strategy  |        |       |
| Explicit Sort         |        |       |
| Aggregation algorithm |        |       |
| Estimated cost        |        |       |
| Actual execution time |        |       |
| Temporary activity    |        |       |

The optimizer may retain an unordered strategy if it estimates that strategy is cheaper.

## **Laboratory 05 — Reproduce a row-goal mismatch**

Create a dedicated test table.

```
CREATE TABLE lab_rowgoal (
    id BIGINT NOT NULL PRIMARY KEY,
    status VARCHAR(20) NOT NULL,
    payload VARCHAR(100) NOT NULL
);
```

Populate using the original million-order dataset:

```
INSERT INTO lab_rowgoal
SELECT
    order_id,

    CASE
        WHEN order_id <= 10000
        THEN 'refunded'
        ELSE 'completed'
    END,

    'Laboratory payload'
FROM lab_orders;
```

Create:

```
CREATE INDEX idx_lab_rowgoal_id_desc
ON lab_rowgoal (id DESC);
```

Query for the latest 20 refunded records.

SQL Server:

```
SELECT TOP (20) *
FROM dbo.lab_rowgoal
WHERE status = 'refunded'
ORDER BY id DESC;
```

PostgreSQL/MySQL:

```
SELECT *
FROM lab_rowgoal
WHERE status = 'refunded'
ORDER BY id DESC
LIMIT 20;
```

Actual returned IDs should range from 10,000 down to 9,981.

If the engine uses a descending ID traversal with residual status filtering, approximately 990,020 records may need to be examined.

Now create:

```
CREATE INDEX idx_lab_rowgoal_status_id
ON lab_rowgoal (status, id DESC);
```

Repeat.

This aligns the restrictive status condition with the required order.

## **Laboratory 06 — Outer join predicate semantics**

Create a small independent dataset:

```
CREATE TABLE lab_outer_users (
    id INT PRIMARY KEY
);

CREATE TABLE lab_outer_orders (
    id INT PRIMARY KEY,
    user_id INT NOT NULL,
    status VARCHAR(20)
);
```

```
INSERT INTO lab_outer_users
VALUES (1), (2), (3);

INSERT INTO lab_outer_orders
VALUES
    (10, 1, 'completed'),
    (20, 2, 'pending');
```

Compare:

```
SELECT u.id, o.id
FROM lab_outer_users u
LEFT JOIN lab_outer_orders o
    ON o.user_id = u.id
   AND o.status = 'completed';
```

Against:

```
SELECT u.id, o.id
FROM lab_outer_users u
LEFT JOIN lab_outer_orders o
    ON o.user_id = u.id
WHERE o.status = 'completed';
```

Expected output cardinalities:

| Query              | Records |
| ------------------ | ------- |
| Predicate in ON    | 3       |
| Predicate in WHERE | 1       |

Inspect whether the second actual plan uses an INNER JOIN or equivalent simplified operation.

## **Laboratory 07 — PostgreSQL materialization versus predicate pushdown**

Use the existing lab_orders table.

```
EXPLAIN (ANALYZE, BUFFERS)
WITH totals AS MATERIALIZED (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM lab_orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT *
FROM totals
WHERE user_id = 1001;
```

Repeat with:

```
AS NOT MATERIALIZED
```

Expected logical result: one group for user 1001, assuming the original laboratory dataset.

Capture:

```
Orders scanned
Aggregate input rows
Aggregate output groups
Rows removed by CTE filter
Index conditions
Temporary activity
Execution Time
```

Compare the retained relation with the selectively optimized alternative.

## **Laboratory 08 — Join elimination**

Create:

```
CREATE TABLE lab_parent (
    parent_id INT PRIMARY KEY,
    parent_name VARCHAR(50) NOT NULL
);
```

```
CREATE TABLE lab_child (
    child_id INT PRIMARY KEY,
    parent_id INT NOT NULL,

    CONSTRAINT fk_lab_child_parent
        FOREIGN KEY (parent_id)
        REFERENCES lab_parent(parent_id)
);
```

Populate:

```
INSERT INTO lab_parent
VALUES (1, 'A'), (2, 'B');

INSERT INTO lab_child
VALUES (10, 1), (20, 1), (30, 2);
```

Query A:

```
SELECT c.child_id
FROM lab_child c
JOIN lab_parent p
    ON p.parent_id = c.parent_id;
```

Query B:

```
SELECT c.child_id
FROM lab_child c
LEFT JOIN lab_parent p
    ON p.parent_id = c.parent_id;
```

Query C:

```
SELECT c.child_id, p.parent_name
FROM lab_child c
LEFT JOIN lab_parent p
    ON p.parent_id = c.parent_id;
```

All three return three records, but Query C requires parent data.

Inspect which joins disappear in each engine.

## **Laboratory 09 — EXISTS versus JOIN DISTINCT**

Baseline:

```
SELECT DISTINCT
    u.user_id
FROM lab_users u
JOIN lab_orders o
    ON o.user_id = u.user_id
WHERE o.status = 'completed';
```

Alternative:

```
SELECT
    u.user_id
FROM lab_users u
WHERE EXISTS (
    SELECT 1
    FROM lab_orders o
    WHERE o.user_id = u.user_id
      AND o.status = 'completed'
);
```

With the original dataset, both return 8,000 users.

Inspect:

| Evidence                         | JOIN DISTINCT | EXISTS |
| -------------------------------- | ------------- | ------ |
| Join output before deduplication |               |        |
| Semi-join strategy               |               |        |
| Explicit Sort / Hash Aggregate   |               |        |
| Repeated inner work              |               |        |
| Temporary activity               |               |        |
| Final records                    | 8,000         | 8,000  |

The optimizer may transform either query into an efficient equivalent strategy.

## **Laboratory 10 — Correlated subquery versus preaggregation**

Baseline:

```
SELECT
    u.user_id,
    (
        SELECT SUM(o.total_amount)
        FROM lab_orders o
        WHERE o.user_id = u.user_id
          AND o.status = 'completed'
    ) AS revenue
FROM lab_users u;
```

Alternative:

```
WITH totals AS (
    SELECT
        user_id,
        SUM(total_amount) AS revenue
    FROM lab_orders
    WHERE status = 'completed'
    GROUP BY user_id
)
SELECT
    u.user_id,
    t.revenue
FROM lab_users u
LEFT JOIN totals t
    ON t.user_id = u.user_id;
```

Compare using:

```
10 selected users
100 selected users
1,000 selected users
10,000 selected users
```

Add the same applicable outer user restriction to both queries.

Investigate the crossover point between targeted correlated access and broad preaggregation.

## **Laboratory 11 — Sargability experiment**

Reuse Lesson 08's original `lab_ce` dataset.

Create the date index if absent:

```
CREATE INDEX idx_lab_ce_date
ON lab_ce (created_at);
```

SQL Server/MySQL baseline:

```
SELECT COUNT(*)
FROM lab_ce
WHERE YEAR(created_at) = 2026
  AND MONTH(created_at) = 6;
```

PostgreSQL baseline:

```
SELECT COUNT(*)
FROM lab_ce
WHERE EXTRACT(YEAR FROM created_at) = 2026
  AND EXTRACT(MONTH FROM created_at) = 6;
```

Portable range alternative:

```
SELECT COUNT(*)
FROM lab_ce
WHERE created_at >= '2026-06-01'
  AND created_at <  '2026-07-01';
```

Inspect:

```
Index condition
Seek predicate
Residual predicate
Rows read
Rows returned
Logical or shared-buffer reads
Execution time
```

Both queries must return the same count.

An engine may use a covering index scan for the baseline even when the expression does not establish an efficient range.

## **Laboratory 12 — MySQL Index Condition Pushdown**

Use the lab_ce table.

```
CREATE INDEX idx_lab_ce_customer_status
ON lab_ce (customer_id, status);
```

Save:

```
SET @old_switch =
    @@SESSION.optimizer_switch;
```

Enable:

```
SET SESSION optimizer_switch =
    'index_condition_pushdown=on';
```

Run:

```
EXPLAIN ANALYZE
SELECT *
FROM lab_ce
WHERE customer_id BETWEEN 100 AND 500
  AND status = 'completed';
```

Then:

```
SET SESSION optimizer_switch =
    'index_condition_pushdown=off';
```

Repeat.

Restore:

```
SET SESSION optimizer_switch = @old_switch;
```

Capture traditional EXPLAIN as well.

Expected learning outcome: distinguish index-range construction from conditions evaluated against candidate index entries before base-row retrieval.

ICP may not be selected if the optimizer prefers a different access path.

## **Laboratory 13 — PostgreSQL planner cost sensitivity**

```
BEGIN;

SET LOCAL random_page_cost = 4.0;

EXPLAIN (ANALYZE, BUFFERS, SETTINGS)
SELECT *
FROM lab_ce
WHERE customer_id BETWEEN 100 AND 500;

ROLLBACK;
```

Repeat with:

```
SET LOCAL random_page_cost = 1.1;
```

Compare:

```
Estimated cost
Index Scan / Bitmap Heap Scan / Seq Scan
Actual buffer usage
Execution Time
```

A lower random-page cost changes the optimizer's assumptions.

It does not make the storage subsystem physically faster.

## **Laboratory 14 — PostgreSQL GEQO investigation**

Use a small reference table:

```
CREATE TABLE lab_geqo (
    id INT PRIMARY KEY,
    value INT NOT NULL
);
```

```
INSERT INTO lab_geqo
SELECT
    n,
    n % 100
FROM generate_series(1, 10000) AS g(n);

ANALYZE lab_geqo;
```

Construct a six-relation join:

```
SELECT COUNT(*)
FROM lab_geqo a
JOIN lab_geqo b ON b.id = a.id
JOIN lab_geqo c ON c.id = b.id
JOIN lab_geqo d ON d.id = c.id
JOIN lab_geqo e ON e.id = d.id
JOIN lab_geqo f ON f.id = e.id
WHERE a.value = 1;
```

Compare planning using:

```
BEGIN;

SET LOCAL geqo = off;

EXPLAIN (ANALYZE, SETTINGS, TIMING OFF)
SELECT COUNT(*)
FROM lab_geqo a
JOIN lab_geqo b ON b.id = a.id
JOIN lab_geqo c ON c.id = b.id
JOIN lab_geqo d ON d.id = c.id
JOIN lab_geqo e ON e.id = d.id
JOIN lab_geqo f ON f.id = e.id
WHERE a.value = 1;

ROLLBACK;
```

Repeat with:

```
SET LOCAL geqo = on;
SET LOCAL geqo_threshold = 4;
```

Inspect Planning Time and plan shape.

The simple equality structure may allow effective simplifications, so more complex connected predicates can be used in an extended experiment.

## **Laboratory 15 — MySQL Optimizer Trace investigation**

Enable session tracing and execute:

```
EXPLAIN
SELECT
    u.user_id,
    o.order_id
FROM lab_users u
JOIN lab_orders o
    ON o.user_id = u.user_id
WHERE u.user_id BETWEEN 1 AND 100
  AND o.status = 'completed';
```

Retrieve the trace.

Locate:

```
condition_processing
rows_estimation
range_analysis
considered_execution_plans
cost_for_plan
rows_for_plan
chosen
```

Record the competing index and join alternatives.

Add a suitable composite index and repeat the trace.

Determine whether the new index:

- Changes estimated cardinality.
- Changes physical access cost.
- Introduces a new join-order alternative.
- Changes the chosen plan.

Check trace truncation and restore tracing settings.

## **Laboratory 16 — Full six-table optimizer investigation**

Use the established anchor query and compare:

| Variant | Optimization strategy                          |
| ------- | ---------------------------------------------- |
| A       | Original SQL and default optimizer             |
| B       | Improved statistics                            |
| C       | Constrained join-order experiment              |
| D       | Improved physical access paths                 |
| E       | Review-summary factorization                   |
| F       | Factorization plus targeted statistics/indexes |
| G       | Separately validated business-corrected query  |

For variants A–F, preserve the same original mathematical result.

Variant G intentionally changes the business semantics and must be evaluated separately.

Capture:

```
Compilation or planning duration
Chosen join order
Physical join algorithms
Estimated cardinalities
Actual cardinalities
Q-error
Repeated execution count
Intermediate row width
Sort and hash workspace
Temporary storage
Parallelism
Logical reads
CPU time where available
Elapsed time
Result equivalence
```

Use a fixed date cutoff for every experiment.

## **Laboratory progress tracker**

### **Lesson 09 practical laboratories**

0 / 16

01 — Textual versus physical join order

02 — Three-table join enumeration

03 — Miniature Python optimizer

04 — Interesting index orders

05 — Row-goal mismatch

06 — Outer-join predicate semantics

07 — CTE predicate pushdown

08 — Join elimination

09 — EXISTS versus JOIN DISTINCT

10 — Correlated subquery decorrelation

11 — Sargability

12 — MySQL Index Condition Pushdown

13 — PostgreSQL cost sensitivity

14 — PostgreSQL GEQO

15 — MySQL Optimizer Trace

16 — Complete six-table investigation

&#x20;Copy progress checklist

# **27. Production optimizer troubleshooting framework**

## **27.1 Universal investigation workflow**

**1**

**Validate business semantics**

Confirm join multiplicity, NULL handling, grouping grain and required result.

**2**

**Capture the actual execution plan**

Collect estimates, actual rows, execution counts and resource evidence.

**3**

**Locate cardinality divergence**

Determine where estimated workload first differs materially from reality.

**4**

**Investigate available access paths**

Check seek predicates, residual filtering, covering and ordering.

**5**

**Inspect join ordering**

Identify unnecessarily large intermediate results.

**6**

**Inspect transformation opportunities**

Pushdown, projection, elimination, unnesting and preaggregation.

**7**

**Investigate optimizer restrictions**

Materialization boundaries, outer joins, row goals, search limits.

**8**

**Test competing strategies**

Use controlled hints and session settings to establish alternative behavior.

**9**

**Apply structural corrections**

Improve relational design, statistics and appropriate physical access.

**10**

**Validate production behavior**

Test representative parameters, concurrency, correctness and tail latency.

## **27.2 Root-cause decision matrix**

| Observation                                        | Likely investigation                            | Candidate correction                    |
| -------------------------------------------------- | ----------------------------------------------- | --------------------------------------- |
| Huge inner lookups                                 | Outer-cardinality error                         | Fix estimate or access strategy         |
| Large intermediate join                            | Inefficient join order or fan-out               | Earlier filtering or relational rewrite |
| Sort after expensive scan                          | Required ordering unavailable                   | Appropriate ordered index               |
| TOP returns few rows but reads millions            | Row goal and ordered-distribution mismatch      | Align filtering with ordering           |
| Wide materialized CTE                              | Projection/pushdown boundary                    | Narrow or merge intermediate result     |
| Unused parent accessed                             | Join elimination opportunity                    | Validate constraints and rewrite        |
| Correlated subquery executes millions of times     | Missing decorrelation or poor lookup path       | Semi join, grouped join or index        |
| DISTINCT removes enormous duplicates               | Incorrect or excessive join multiplicity        | EXISTS or correct join grain            |
| Function predicate scans entire relation           | Expression not supported by access path         | Sargable range or expression index      |
| Optimizer timeout                                  | Complex search problem                          | Simplify, stage or improve estimates    |
| Forced plan faster but more expensive in estimates | Cost or cardinality model mismatch              | Investigate model assumptions           |
| Planning time dominates execution                  | Excessive compilation frequency                 | Appropriate plan reuse                  |
| MySQL trace omits alternatives                     | Pruning, unsupported path or truncation         | Inspect trace completeness              |
| Correct estimate but slow query                    | Inherently expensive work or runtime bottleneck | Investigate CPU, I/O, memory and waits  |

## **27.3 Optimizer anti-patterns**

| Anti-pattern                                     | Why it is harmful                                  |
| ------------------------------------------------ | -------------------------------------------------- |
| Always starting with the smallest table          | Size alone does not determine join economics       |
| Assuming INNER JOIN order equals execution order | Optimizers can reorder joins                       |
| Treating optimizer cost as milliseconds          | Cost is an estimate in engine-specific units       |
| Removing every Sort                              | Some ordering strategies are efficient or required |
| Forcing Index Seek everywhere                    | Repeated lookups can exceed scan cost              |
| Forcing Hash Join everywhere                     | Small selective requests may perform worse         |
| Materializing every CTE                          | Can block beneficial transformations               |
| Moving outer-join predicates indiscriminately    | Can change SQL semantics                           |
| Rewriting NOT IN without checking NULLs          | Can change returned records                        |
| Replacing AVG with AVG of averages               | Can produce incorrect aggregate results            |
| Adding indexes for every possible join order     | Excessive storage and write amplification          |
| Globally changing cost settings for one query    | Can regress unrelated workloads                    |
| Permanently disabling optimizer strategies       | Restricts future valid alternatives                |
| Optimizing an incorrect business calculation     | Produces the wrong answer more efficiently         |

# **28. Lesson 09 — Reference cheat sheet**

## **28.1 Cross-engine optimizer architecture**

| Concept                      | SQL Server                                           | PostgreSQL 18                                   | MySQL 8.4                                                |
| ---------------------------- | ---------------------------------------------------- | ----------------------------------------------- | -------------------------------------------------------- |
| Main optimizer approach      | Transformation-based cost optimization               | Path-based planning and join search             | Cost-based query-block and join-prefix optimization      |
| Large search handling        | Bounded optimization and pruning                     | GEQO and normal search limits                   | Search depth and pruning controls                        |
| Alternative representation   | Conceptual memo-style groups                         | Relation/path structures                        | Candidate access paths and join prefixes                 |
| Estimated plan               | SHOWPLAN XML                                         | EXPLAIN                                         | EXPLAIN / JSON                                           |
| Actual plan                  | STATISTICS XML / SSMS                                | EXPLAIN ANALYZE                                 | EXPLAIN ANALYZE                                          |
| Candidate search diagnostics | Selected Showplan metadata and optimizer diagnostics | Planner settings and source-level investigation | Optimizer Trace                                          |
| Join order control           | FORCE ORDER                                          | join_collapse_limit                             | JOIN_ORDER / STRAIGHT_JOIN                               |
| Ordered paths                | Applicable B-tree index access                       | B-tree pathkeys                                 | Applicable ordered index access                          |
| Row goals                    | TOP, FAST and applicable constructs                  | Startup/total cost interpolation                | LIMIT optimizations                                      |
| Derived-table optimization   | Simplification and transformations                   | Subquery pull-up / CTE folding                  | Merge/materialize                                        |
| General Merge Join           | Yes                                                  | Yes                                             | No general native equivalent in ordinary MySQL 8.4 plans |

## **28.2 Essential calculations**

| Calculation                             | Formula                                           |
| --------------------------------------- | ------------------------------------------------- |
| Linear join permutations                | n!                                                |
| Binary tree shapes                      | Catalan number C(n−1)                             |
| Labeled ordered binary trees            | n! × C(n−1)                                       |
| Nonempty relation subsets               | 2ⁿ − 1                                            |
| Naive physical alternatives             | Tree count × access alternativesⁿ × algorithmsⁿ⁻¹ |
| Nested Loop model                       | Outer cost + outer rows × inner lookup cost       |
| Hash Join model                         | Build + probe + input access + spill costs        |
| Merge Join model                        | Input access + sorting + merge costs              |
| Fractional path cost                    | Startup + fraction × (total − startup)            |
| Intermediate output work                | Sum of relevant intermediate cardinalities        |
| Raw retained payload                    | Rows × retained width                             |
| Expected rows for k independent matches | k / selectivity                                   |
| Lookup/scan break-even                  | (Scan cost − lookup startup) / lookup unit cost   |
| Speedup                                 | Original elapsed / alternative elapsed            |

## **28.3 Essential optimizer diagnostic commands**

| Purpose                      | SQL Server                               | PostgreSQL                           | MySQL                                         |
| ---------------------------- | ---------------------------------------- | ------------------------------------ | --------------------------------------------- |
| Estimated plan               | SET SHOWPLAN_XML ON                      | EXPLAIN                              | EXPLAIN FORMAT=JSON                           |
| Actual plan                  | SET STATISTICS XML ON                    | EXPLAIN ANALYZE                      | EXPLAIN ANALYZE                               |
| I/O                          | SET STATISTICS IO ON                     | BUFFERS                              | Performance Schema                            |
| CPU and elapsed              | SET STATISTICS TIME ON                   | Runtime plus supplemental monitoring | Statement instrumentation                     |
| Compilation investigation    | CompileTime, CompileCPU                  | Planning Time                        | Optimizer Trace and relevant statement stages |
| Join search control          | FORCE ORDER                              | join_collapse_limit                  | JOIN_ORDER                                    |
| Cost assumptions             | Estimated Showplan costs                 | Planner cost settings                | server_cost / engine_cost                     |
| Transformation investigation | Compare final logical/physical operators | EXPLAIN VERBOSE                      | Optimizer Trace                               |

# **29. Build your own optimizer investigation worksheet**

Use this when investigating a production execution plan.

### **Execution-plan alternative comparison**

Enter optimizer estimates and measured runtime counters from the same engine and comparable workload conditions.

Est. cost

CPU ms

Elapsed ms

Speedup vs baseline

**1.00×**

Est. cost

CPU ms

Elapsed ms

Speedup vs baseline

**1.45×**

Est. cost

CPU ms

Elapsed ms

Speedup vs baseline

**4.44×**

&#x20;Add alternative

**Measured elapsed-time comparison**

Default plan

**8,000 ms**

Alternative join order

**5,500 ms**

Structural query rewrite

**1,800 ms**

&#x20;Copy comparison as CSVCost values are only meaningful within a comparable optimizer context. A faster isolated execution may consume more CPU or perform worse under concurrency.

# **30. Official technical references**

## **SQL Server**

| Reference                                                                                                                                                                                    | Focus                                        |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------- |
| [Query Processing Architecture Guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?utm_source=chatgpt.com)                                 | Compilation and optimization                 |
| [Execution Plans](https://learn.microsoft.com/en-us/sql/relational-databases/performance/execution-plans?utm_source=chatgpt.com)                                                             | Estimated and actual plans                   |
| [Query Hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-query?utm_source=chatgpt.com)                                                                           | Join order, algorithms and row-goal controls |
| [Table Hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table?utm_source=chatgpt.com)                                                                           | FORCESEEK, FORCESCAN and index controls      |
| [Optimizer Timeout Troubleshooting](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/troubleshoot-optimizer-timeout-performance?utm_source=chatgpt.com)        | Bounded search                               |
| [Optimizer Information DMV](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-query-optimizer-info-transact-sql?utm_source=chatgpt.com) | Optimization counters                        |

## **PostgreSQL**

| Reference                                                                                                           | Focus                                 |
| ------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [Planner/Optimizer](https://www.postgresql.org/docs/18/planner-optimizer.html?utm_source=chatgpt.com)               | Planner architecture                  |
| [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                       | Cost and execution analysis           |
| [Query Planning Configuration](https://www.postgresql.org/docs/18/runtime-config-query.html?utm_source=chatgpt.com) | Cost parameters and strategy controls |
| [Explicit JOIN Clauses](https://www.postgresql.org/docs/18/explicit-joins.html?utm_source=chatgpt.com)              | Join-order constraints                |
| [Genetic Query Optimization](https://www.postgresql.org/docs/18/geqo.html?utm_source=chatgpt.com)                   | Large join search                     |
| [Indexes and ORDER BY](https://www.postgresql.org/docs/18/indexes-ordering.html?utm_source=chatgpt.com)             | Ordered access                        |
| [Multicolumn Indexes](https://www.postgresql.org/docs/18/indexes-multicolumn.html?utm_source=chatgpt.com)           | Composite-key access                  |

## **MySQL**

| Reference                                                                                                                                 | Focus                           |
| ----------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------- |
| [Controlling the Query Optimizer](https://dev.mysql.com/doc/refman/8.4/en/controlling-optimizer.html?utm_source=chatgpt.com)              | Optimizer configuration         |
| [Optimizer Cost Model](https://dev.mysql.com/doc/refman/8.4/en/cost-model.html?utm_source=chatgpt.com)                                    | Cost constants                  |
| [Optimizer Hints](https://dev.mysql.com/doc/refman/8.4/en/optimizer-hints.html?utm_source=chatgpt.com)                                    | Controlled strategy experiments |
| [Tracing the Optimizer](https://dev.mysql.com/doc/refman/8.4/en/optimizer-tracing.html?utm_source=chatgpt.com)                            | Candidate decision evidence     |
| [Range Optimization](https://dev.mysql.com/doc/refman/8.4/en/range-optimization.html?utm_source=chatgpt.com)                              | Index range construction        |
| [Index Condition Pushdown](https://dev.mysql.com/doc/refman/8.4/en/index-condition-pushdown-optimization.html?utm_source=chatgpt.com)     | Storage-engine filtering        |
| [Outer Join Simplification](https://dev.mysql.com/doc/refman/8.4/en/outer-join-simplification.html?utm_source=chatgpt.com)                | Null-rejecting predicates       |
| [Semijoin and Antijoin Transformations](https://dev.mysql.com/doc/refman/8.4/en/semijoins-antijoins.html?utm_source=chatgpt.com)          | Subquery optimization           |
| [Derived Condition Pushdown](https://dev.mysql.com/doc/refman/8.4/en/derived-condition-pushdown-optimization.html?utm_source=chatgpt.com) | Derived-table filters           |

## **Foundational optimizer research**

For deeper study of optimizer implementation:

| Research                                                                                 | Subject                                                      |
| ---------------------------------------------------------------------------------------- | ------------------------------------------------------------ |
| Access Path Selection in a Relational Database Management System — Selinger et al., 1979 | System R, cost-based join enumeration and interesting orders |
| The Volcano Optimizer Generator — Graefe and McKenna, 1993                               | Extensible transformation-based optimization                 |
| The Cascades Framework for Query Optimization — Graefe, 1995                             | Memo groups, rules and goal-directed search                  |

These foundational frameworks are useful for understanding the architectural ideas behind modern optimizers. They should not be treated as complete specifications of current commercial database internals.

**Validation scope:** Engine-specific behavior was researched against official documentation. Internal diagrams, simplified cost equations, memo representations, execution plans and benchmark figures are teaching constructions. The Python optimizer and SQL laboratories have not been executed against live database instances in this lesson. Actual plan selection, available transformations and performance must be verified on your database version and workload.

# **31. What you must remember from Lesson 09**

The optimizer must solve three related problems:

| Principle                               | Meaning                                                      |
| --------------------------------------- | ------------------------------------------------------------ |
| Logical equivalence comes first         | Transformations must preserve the required result            |
| Join order matters                      | It determines intermediate workload                          |
| Physical properties matter              | A locally expensive ordered path may be globally cheaper     |
| Optimizer search is bounded             | The globally optimal strategy may not be discovered          |
| Cost depends on cardinality             | Bad estimates can drive bad physical choices                 |
| Startup cost differs from total cost    | Early-result queries may favor different plans               |
| Pushdown reduces unnecessary work       | Apply eligible filters before expensive operations           |
| Join elimination is powerful            | Avoid an operation rather than making it slightly faster     |
| Decorrelation is workload-dependent     | Repeated targeted access can beat broad aggregation          |
| Sargability enables access paths        | Correct predicates and indexes must work together            |
| Hints are experimental instruments      | Use them to understand alternatives before imposing policies |
| Optimizer quality is not the only issue | Correct relational grain and efficient SQL still matter      |

The professional optimization hierarchy is:

**1**

**Correct the result**

Business semantics and relational grain

**2**

**Reduce the required work**

Filter, eliminate and preaggregate where valid

**3**

**Improve optimizer information**

Statistics, constraints and cardinality estimates

**4**

**Improve available access paths**

Indexes, coverage and useful ordering

**5**

**Investigate candidate strategies**

Join order, physical algorithms and search restrictions

**6**

**Validate actual execution**

CPU, I/O, memory, waits and concurrent performance

**Do not simply ask why the database chose a Nested Loop. Ask what alternative plans were available, what cardinalities and physical properties were estimated, what transformations were legal, and why the chosen strategy appeared economical during optimization.**

That is the mindset of an advanced database performance engineer.

# **Next lesson — Lesson 10**

## **Plan Caching, Parameter Sensitivity, Parameter Sniffing & Adaptive Query Processing**

We have now studied how optimizers estimate cardinality and search for efficient execution plans.

The next major question is what happens when those plans are reused.

**Plan caching**

Understand compilation, reuse and invalidation.

**Parameter sensitivity**

One SQL statement, dramatically different workloads.

**Plan variants**

Different strategies for different parameter ranges.

**Adaptive processing**

Use runtime evidence to improve future execution.

## **Lesson 10 roadmap**

| Topic                                | Deep-dive focus                                  |
| ------------------------------------ | ------------------------------------------------ |
| Compilation lifecycle                | Parse, optimize, compile, execute and reuse      |
| SQL Server plan cache                | Cached plans, handles, cache keys and memory     |
| Ad hoc versus prepared plans         | Compilation and reuse trade-offs                 |
| Parameterization                     | Simple, forced and explicit parameterization     |
| Parameter sniffing                   | Compiled versus runtime parameter values         |
| Parameter-sensitive workloads        | Skew, hot keys and different cardinality ranges  |
| SQL Server PSP                       | Dispatcher plans and query variants              |
| Optional Parameter Plan Optimization | Optional-search predicate strategies             |
| PostgreSQL prepared statements       | Custom versus generic plans                      |
| PostgreSQL plan_cache_mode           | Controlled plan reuse experiments                |
| MySQL prepared statements            | Preparation, optimization and repreparation      |
| Plan invalidation                    | Statistics, schema and metadata changes          |
| RECOMPILE                            | Value-specific plans and compilation overhead    |
| OPTIMIZE FOR UNKNOWN                 | Generalized estimation                           |
| Dynamic SQL                          | Safe parameterized query-shape specialization    |
| Adaptive Join                        | Runtime join algorithm selection                 |
| Memory Grant Feedback                | Learning from actual workspace usage             |
| Cardinality Estimation Feedback      | Adjusting applicable estimation assumptions      |
| DOP Feedback                         | Adaptive parallelism                             |
| Query Store                          | Historical plan regressions and plan forcing     |
| Cache pollution                      | Ad hoc statements and excessive variants         |
| Compilation storms                   | CPU and concurrency consequences                 |
| Six-table anchor query               | Parameter-sensitive plan investigation           |
| Practical laboratories               | Reproduce, diagnose and correct plan instability |

Start Lesson 10 — Plan Caching & Adaptive Query Processing&#x20;
