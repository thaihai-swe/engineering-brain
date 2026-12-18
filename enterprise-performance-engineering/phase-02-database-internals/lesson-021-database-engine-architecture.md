---
status: learning
tags: [databases, database-internals, query-processing]
updated: 2026-12
---

# Lesson 21 — Advanced Database Internals Engineering

**Database Engine Architecture, Source Code & Complete Query Lifecycle**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Field | Value |
| --- | --- |
| Current learning phase | Phase 02 — Advanced Database Internals Engineering |
| Lesson | Lesson 21 |
| Master curriculum progress | 20 / 104 lessons covered |
| Database platforms | SQL Server 2022 / 2025, PostgreSQL 18, MySQL 8.4 LTS |
| Implementation languages | Python 3, C# / .NET, C and C++ source investigation |
| Phase capstone project | Build a mini relational database engine — Lessons 21–32 |

## Part I — Fundamental theory

### 1. From understanding execution plans to implementing database engines

In Lessons 01–20, we studied database execution plans from the perspective of a database performance engineer.

We investigated questions such as:

- Why did the optimizer select a Nested Loop instead of a Hash Join?
- Why did a cardinality estimation error cause a memory spill?
- Why did an Index Seek perform millions of logical reads?
- Why did parallel execution fail to improve performance?
- Why did joining sales and reviews produce incorrect revenue?

Beginning with Lesson 21, we investigate these problems from the perspective of a **database engine implementer**.

| Previous learning          | New learning                        |
| -------------------------- | ----------------------------------- |
| Read execution plans       | Generate execution plans            |
| Understand Index Seek      | Implement index traversal           |
| Analyze Hash Join          | Implement hash build and probe      |
| Understand query costs     | Implement a cost model              |
| Diagnose memory spills     | Implement memory-bounded processing |
| Understand transactions    | Implement transaction management    |
| Interpret statistics       | Implement cardinality estimation    |
| Diagnose query regressions | Understand optimizer implementation |
| Analyze WAL activity       | Implement write-ahead logging       |

Our ultimate objective in Phase 02 is to build a simplified relational database engine and use that implementation to understand the behavior of industrial database engines.

The implementation will be educational, not a production-ready replacement for SQL Server, PostgreSQL or MySQL.

#### 1.1 Phase 02 learning roadmap

| Lesson | Topic                                   | Mini-engine component                               |
| ------ | --------------------------------------- | --------------------------------------------------- |
| **21** | **Database Engine Architecture**        | SQL frontend, logical planning, optimizer, executor |
| 22     | Physical Row & Page Internals           | Binary rows, slotted pages                          |
| 23     | Advanced B-Tree Implementation          | Persistent indexes                                  |
| 24     | Buffer Pool Implementation              | Page cache and eviction                             |
| 25     | Query Execution Engine Implementation   | Advanced physical operators                         |
| 26     | Query Optimizer Implementation          | Memo, transformation rules, join enumeration        |
| 27     | Advanced Cardinality Estimation         | Histograms and statistical models                   |
| 28     | Transaction Manager Internals           | Transaction state and MVCC                          |
| 29     | Lock Manager & Latch Internals          | Concurrent access control                           |
| 30     | WAL, Redo, Undo & Recovery              | Logging and crash recovery                          |
| 31     | CPU & Hardware Optimization             | Cache locality and vectorized processing            |
| 32     | Build a Mini Relational Database Engine | Complete integration                                |

#### 1.2 Lesson 21 learning objectives

By the end of this lesson, you should understand the complete journey of a SQL statement from application submission to result delivery, including parsing, binding, rewriting, optimization, physical execution, storage access and transaction integration.

You should also understand how execution-plan operators map to internal engine components and be able to navigate the relevant PostgreSQL and MySQL source-code directories.

### 2. What is a database engine?

A relational database engine is a coordinated collection of subsystems responsible for executing declarative data operations while maintaining defined correctness, concurrency, durability and performance guarantees.

A SQL statement is declarative:

```sql
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001;
```

It describes **what result is required**, not exactly how the database must obtain that result.

The database must decide:

| Decision                           | Responsible component          |
| ---------------------------------- | ------------------------------ |
| Is the SQL syntax valid?           | Parser                         |
| Does the table exist?              | Binder / semantic analyzer     |
| Is the column reference valid?     | Binder                         |
| Is the user authorized?            | Authorization subsystem        |
| Can the query be simplified?       | Rewriter / optimizer           |
| Which index should be used?        | Optimizer                      |
| How many rows will match?          | Cardinality estimator          |
| How should rows be processed?      | Execution engine               |
| Where are the rows stored?         | Storage engine                 |
| Are the rows cached?               | Buffer manager                 |
| Which row versions are visible?    | Transaction manager / MVCC     |
| Can concurrent operations proceed? | Concurrency-control subsystem  |
| How are modifications recovered?   | Logging and recovery subsystem |

The execution plan is the connection between the optimizer's decisions and the execution engine's physical behavior.

### 3. Complete relational database engine architecture

Figure 21.1 — Conceptual relational database architecture. Exact subsystem boundaries and execution mechanisms differ between engines.

This architecture can be divided into six major layers.

| Layer                    | Responsibility                           |
| ------------------------ | ---------------------------------------- |
| Protocol                 | Receive requests and transmit results    |
| SQL frontend             | Parse, bind and transform SQL            |
| Optimizer                | Select an appropriate execution strategy |
| Execution engine         | Run physical operators                   |
| Storage and transactions | Read, modify and protect data            |
| Infrastructure           | Manage CPU, memory, scheduling and I/O   |

#### 3.1 Control path versus data path

One of the most important architectural distinctions is between the control path and the data path.

**Control path**

Determines what work should happen

**Data path**

Performs and returns actual data work

The optimizer primarily constructs the control structure. The executor uses that structure to process actual data.

A query may spend substantial time in either path.

For example:

```text
Query A:
    Compilation: 500 ms
    Execution:     2 ms

Query B:
    Compilation:  10 ms
    Execution: 5,000 ms
```

Query A requires compilation-related investigation. Query B requires execution-related investigation.

They should not be optimized using the same methodology.

### 4. Complete SQL query lifecycle

We will use a query from the established six-table capstone schema throughout this lesson.

```sql
SELECT
    o.order_id,
    o.total_amount
FROM orders AS o
WHERE o.user_id = 10001
  AND o.status = 'completed';
```

Assume the following illustrative table properties:

| Property                   | Value             |
| -------------------------- | ----------------- |
| Total orders               | 50,000,000        |
| Distinct users             | 5,000,000         |
| Average orders per user    | 10                |
| Completed-order percentage | 80%               |
| Average physical row width | 120 bytes         |
| Existing index             | `orders(user_id)` |

#### 4.1 End-to-end processing sequence

```mermaid
sequenceDiagram
    participant App as Application
    participant Prot as Protocol Layer
    participant Front as SQL Frontend
    participant Opt as Optimizer
    participant Exec as Executor
    participant Storage as Storage Engine
    participant Buf as Buffer Manager

    App->>Prot: Submit SQL and parameters
    Prot->>Front: Process statement
    Front->>Front: Tokenize and parse
    Front->>Front: Bind names and types
    Front->>Front: Rewrite logical query
    Front->>Front: Bind logical representation
    Front->>Opt: Pass bound logical representation
    Opt->>Opt: Estimate cardinalities
    Opt->>Opt: Compare physical alternatives
    Opt-->>Exec: Selected physical plan
    Exec->>Storage: Open access path
    Storage->>Buf: Request pages
    Buf-->>Storage: Cached or loaded pages
    Storage-->>Exec: Visible qualifying rows
    Exec->>Exec: Filter and project
    Exec-->>Prot: Result rows
    Prot-->>App: Result stream
```

This diagram shows a conceptual sequence for a new statement that needs optimization. A reusable prepared or cached plan can bypass portions of compilation.

#### 4.2 Intermediate representation at each stage

The same query changes representation throughout its lifecycle.

| Stage                   | Internal representation                      |
| ----------------------- | -------------------------------------------- |
| Client submission       | SQL text and parameter values                |
| Lexer                   | Token stream                                 |
| Parser                  | Raw syntax tree                              |
| Binder                  | Resolved table, column and type references   |
| Rewriter                | Semantically equivalent query representation |
| Logical planner         | Relational operations                        |
| Optimizer               | Candidate physical access paths              |
| Physical planner        | Executable operator tree                     |
| Executor initialization | Runtime operator state                       |
| Execution               | Rows, batches, buffers and counters          |
| Result delivery         | Protocol-encoded result data                 |

A database does not repeatedly interpret the original SQL text while processing every row. The frontend transforms SQL into structures suitable for efficient execution.

### 5. Connection, session, request, task and worker architecture

These concepts are frequently confused.

#### 5.1 Definitions

| Concept     | Meaning                                         |
| ----------- | ----------------------------------------------- |
| Connection  | Communication channel between client and server |
| Session     | Server-side client context                      |
| Request     | Submitted unit of database work                 |
| Transaction | Unit of transactional consistency               |
| Task        | Schedulable execution work                      |
| Worker      | Execution resource assigned to work             |
| Thread      | Operating-system execution context              |
| Process     | Operating-system address space                  |

These relationships are not necessarily one-to-one.

A connection can execute many transactions over its lifetime. A request can create multiple parallel tasks. A worker can execute different tasks over time.

#### 5.2 Cross-engine process architecture

- **SQL Server — task and worker scheduling**
- **PostgreSQL — process-oriented architecture**
- **MySQL — thread-oriented architecture**

Simplified default architectural models. Parallel workers, background tasks, thread-pool configurations and other specialized execution modes are omitted.

##### Architectural comparison

| Property                  | SQL Server        | PostgreSQL                    | MySQL                                                   |
| ------------------------- | ----------------- | ----------------------------- | ------------------------------------------------------- |
| Main architecture         | Multithreaded     | Multiprocess                  | Multithreaded                                           |
| Client execution          | Tasks and workers | Backend process               | Usually connection-associated thread                    |
| Shared memory             | Engine-managed    | Shared-memory structures      | Shared process address space                            |
| Parallel query processing | Parallel workers  | Additional worker processes   | Limited general-purpose InnoDB parallel query execution |
| Scheduling                | SQLOS and OS      | Primarily OS                  | Primarily OS                                            |
| Session memory            | Engine-managed    | Backend-local memory contexts | Thread/session-associated memory                        |

An excessive connection count affects each engine differently. PostgreSQL can incur substantial backend-process memory consumption. SQL Server can experience worker starvation. MySQL can experience thread scheduling and session-memory pressure.

### 6. Database network protocols

Before SQL reaches the parser, it must pass through the database communication protocol.

| Engine     | Protocol                     | Parameter notation example |
| ---------- | ---------------------------- | -------------------------- |
| SQL Server | TDS                          | `@user_id`                 |
| PostgreSQL | Frontend/Backend protocol    | `$1`                       |
| MySQL      | MySQL client/server protocol | `?`                        |

A typical physical connection involves TCP establishment, optional TLS negotiation, authentication and session initialization.

Connection pooling avoids repeating much of this work for every application operation.

#### 6.1 PostgreSQL simple versus extended query protocol

PostgreSQL distinguishes between submitting a complete SQL statement and executing a prepared statement using separate protocol operations.

Simplified extended-query protocol exchange. Clients can pipeline messages rather than waiting after each individual step.

The PostgreSQL extended protocol separates Parse, Bind and Execute operations. Bind creates a portal associated with parameter values, while Execute runs the portal.

**Important:** Protocol-level Bind is not identical to compiler-level binding.

- Compiler binding resolves SQL identifiers and types.
- Protocol Bind associates values with prepared-statement parameters and creates execution context.

Both mechanisms matter when investigating query compilation and parameter-sensitive behavior.

#### 6.2 C# application example

Using `Microsoft.Data.SqlClient`:

```csharp
using System.Data;
using Microsoft.Data.SqlClient;

string sql = """
    SELECT order_id, total_amount
    FROM dbo.orders
    WHERE user_id = @user_id
      AND status = @status;
    """;

await using var connection =
    new SqlConnection(connectionString);

await connection.OpenAsync();

await using var command =
    new SqlCommand(sql, connection);

command.Parameters
    .Add("@user_id", SqlDbType.BigInt)
    .Value = 10001L;

command.Parameters
    .Add("@status", SqlDbType.VarChar, 20)
    .Value = "completed";

await using var reader =
    await command.ExecuteReaderAsync();

while (await reader.ReadAsync())
{
    long orderId = reader.GetInt64(0);
    decimal amount = reader.GetDecimal(1);

    Console.WriteLine($"{orderId}: {amount}");
}
```

Explicit parameter typing helps avoid inappropriate implicit conversions and unintended parameter-type variation.

Parameterization also protects against SQL injection when used correctly. Server-side plan reuse, however, depends on the engine, client behavior and compilation context.

## Part II — Mathematical foundations

### 7. Query lifecycle performance model

A serial request's end-to-end latency can be approximated as:

$$T_{\text{request}} = T_{\text{pool}} + T_{\text{network}} + T_{\text{compile}} + T_{\text{execute}} + T_{\text{transfer}} + T_{\text{client}}$$

Real systems can overlap some of these operations, so the formula is a simplified additive model.

Consider the following example.

Illustrative request latency breakdown (total 240 ms):

| Component | Latency |
| --- | ---: |
| Connection-pool wait | 80 ms |
| Network and protocol | 20 ms |
| Compilation | 30 ms |
| Database execution | 70 ms |
| Result transfer | 30 ms |
| Client processing | 10 ms |
| **Total** | **240 ms** |

Database execution represents:

$$70 / 240 \times 100 = 29.17\%$$

Even if database execution became instantaneous, the request would still require approximately 170 ms under this model.

#### 7.1 Worked calculation: compilation and execution CPU demand

Illustrative inputs:

| Input | Value |
| --- | ---: |
| Compilation CPU time per query | 20 ms |
| Execution CPU time per query | 5 ms |
| Requests per second | 1,000 |
| Plan reuse rate | 95% |

Modeled outputs:

| Output | Value |
| --- | ---: |
| Compilation CPU demand | 1.00 CPU-seconds/second |
| Execution CPU demand | 5.00 CPU-seconds/second |
| Total modeled CPU demand | 6.00 CPU cores' worth of capacity |
| Compilation share | 16.7% |

Assumes the specified compilation and execution values are CPU time, not elapsed time. Excludes additional system overhead.

At 1,000 queries per second, each consuming 20 ms compilation CPU and 5 ms execution CPU:

Without reuse:

$$CPU = 1000(0.020 + 0.005) = 25$$

The workload demands approximately 25 CPU cores' worth of processing capacity.

With 95% plan reuse:

$$CPU = 1000(0.05)(0.020) + 1000(0.005)$$

$$CPU = 1 + 5 = 6$$

The modeled CPU demand falls from 25 to six cores.

This explains why inefficient plan reuse can be a major production problem even when individual execution plans are efficient.

## Part III — SQL frontend internals

### 8. Lexical analysis: SQL text to tokens

The lexer is responsible for recognizing meaningful lexical units in a SQL statement.

Input:

```sql
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001;
```

Output:

| Position | Token type | Value        |
| -------- | ---------- | ------------ |
| 1        | KEYWORD    | SELECT       |
| 2        | IDENTIFIER | order_id     |
| 3        | COMMA      | ,            |
| 4        | IDENTIFIER | total_amount |
| 5        | KEYWORD    | FROM         |
| 6        | IDENTIFIER | orders       |
| 7        | KEYWORD    | WHERE        |
| 8        | IDENTIFIER | user_id      |
| 9        | OPERATOR   | =            |
| 10       | INTEGER    | 10001        |
| 11       | SEMICOLON  | ;            |

The lexer does not normally determine whether `orders` actually exists. That is a later semantic operation.

MiniDB's concrete tokenizer names keyword kinds after the keyword itself (for example `SELECT`) and abbreviates identifiers as `IDENT`; the category names in the table above are conceptual.

#### 8.1 Lexer state transitions

Conceptual lexical-analysis state machine. Real SQL lexers support substantially more token types and lexical rules.

Lexical analysis must handle string escapes, quoted identifiers, comments, operators, numeric literals, reserved words and dialect-specific syntax.

#### 8.2 Complexity

For a deterministic scanner consuming $N$ characters:

$$T_{\text{lexer}} = O(N)$$

The token storage requirement is generally proportional to the number of generated tokens.

$$M_{\text{lexer}} = O(K)$$

Where $K$ is the token count, excluding the original input and representation-specific overhead.

Parsing and optimization are different computational problems. A short query can be syntactically inexpensive but computationally expensive to optimize because of its join search space.

### 9. SQL parsing and abstract syntax trees

The parser determines whether the token stream conforms to the SQL grammar and creates a hierarchical representation.

#### 9.1 SQL grammar

A deliberately simplified grammar:

```text
select_statement :=
    SELECT select_list
    FROM table_name
    [WHERE predicate]
    [LIMIT integer]

select_list :=
    identifier { "," identifier }

predicate :=
    comparison { AND comparison }

comparison :=
    identifier operator literal

operator :=
    "=" | "<>" | ">" | "<" | ">=" | "<="
```

Real SQL grammars support many more productions, including joins, subqueries, CTEs, window functions, aggregates, DML, DDL and procedural extensions.

#### 9.2 AST structure

For our query:

```sql
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';
```

Figure 21.2 — Simplified abstract syntax tree before semantic binding.

The AST preserves the logical structure of the statement. It is not yet an executable physical plan.

#### 9.3 Syntax versus semantic errors

Syntax error:

```sql
SELECT FROM orders WHERE = 10001;
```

Semantic error:

```sql
SELECT nonexistent_column
FROM orders;
```

The second statement can be grammatically valid even though its column reference is invalid.

A useful compiler architecture separates these error classes.

### 10. Semantic analysis and binding

The binder transforms symbolic identifiers into resolved database-object references.

Consider:

```sql
SELECT o.total_amount
FROM orders AS o
WHERE o.user_id = 10001;
```

Before binding:

```text
ColumnReference
    qualifier: o
    name: total_amount
```

After conceptual binding:

```text
BoundColumn
    relation_id: 100
    column_id: 4
    data_type: DECIMAL(19,4)
    nullable: false
```

The numeric identifiers above are illustrative.

#### 10.1 Binder responsibilities

| Responsibility        | Example                                   |
| --------------------- | ----------------------------------------- |
| Name resolution       | Resolve `o` to `orders`                   |
| Column resolution     | Resolve `o.total_amount`                  |
| Type resolution       | Determine decimal precision and scale     |
| Function resolution   | Select compatible function overload       |
| Implicit conversion   | Resolve integer versus decimal comparison |
| Scope management      | Resolve correlated subquery references    |
| Aggregate validation  | Verify grouping rules                     |
| Expression validation | Ensure supported operand types            |

Authorization and dependency tracking may occur at several stages, depending on the engine.

#### 10.2 Ambiguous identifiers

```sql
SELECT user_id
FROM users u
JOIN orders o
    ON u.user_id = o.user_id;
```

Both relations expose `user_id`.

The reference must be disambiguated:

```sql
SELECT u.user_id
FROM users u
JOIN orders o
    ON u.user_id = o.user_id;
```

The binder cannot simply choose a matching column arbitrarily.

#### 10.3 Type resolution and index performance

Suppose an indexed identifier column has a character type:

```sql
CREATE TABLE payments (
    payment_id BIGINT PRIMARY KEY,
    reference_code VARCHAR(30) NOT NULL
);

CREATE INDEX ix_payment_reference
ON payments(reference_code);
```

A problematic SQL Server parameter:

```sql
DECLARE @reference_code NVARCHAR(30) = N'PAY-001';

SELECT payment_id
FROM payments
WHERE reference_code = @reference_code;
```

Depending on data types, collation and optimizer behavior, an implicit conversion can interfere with efficient index access.

A better-aligned parameter:

```sql
DECLARE @reference_code VARCHAR(30) = 'PAY-001';

SELECT payment_id
FROM payments
WHERE reference_code = @reference_code;
```

The root cause may originate in type binding rather than index design.

Always inspect the actual plan for conversion expressions and warnings before concluding that a conversion prevented a seek.

### 11. System catalogs and metadata management

The optimizer and executor depend on metadata about relations, columns, constraints, indexes, functions and statistics.

#### Cross-engine catalog mapping

| Metadata    | SQL Server                              | PostgreSQL                 | MySQL                                  |
| ----------- | --------------------------------------- | -------------------------- | -------------------------------------- |
| Tables      | `sys.tables`                            | `pg_class`                 | `information_schema.tables`            |
| Columns     | `sys.columns`                           | `pg_attribute`             | `information_schema.columns`           |
| Indexes     | `sys.indexes`                           | `pg_index`                 | `information_schema.statistics`        |
| Data types  | `sys.types`                             | `pg_type`                  | Column metadata                        |
| Constraints | `sys.key_constraints` and related views | `pg_constraint`            | `information_schema.table_constraints` |
| Statistics  | `sys.stats`                             | `pg_statistic`, `pg_stats` | Index statistics and column histograms |

#### 11.1 SQL Server metadata inspection

```sql
SELECT
    t.object_id,
    t.name AS table_name,
    c.column_id,
    c.name AS column_name,
    ty.name AS data_type,
    c.max_length,
    c.precision,
    c.scale,
    c.is_nullable
FROM sys.tables AS t
JOIN sys.columns AS c
    ON c.object_id = t.object_id
JOIN sys.types AS ty
    ON ty.user_type_id = c.user_type_id
WHERE t.name = 'orders'
ORDER BY c.column_id;
```

#### 11.2 PostgreSQL metadata inspection

```sql
SELECT
    c.oid AS relation_id,
    c.relname,
    a.attnum AS column_id,
    a.attname AS column_name,
    format_type(
        a.atttypid,
        a.atttypmod
    ) AS data_type,
    a.attnotnull
FROM pg_class c
JOIN pg_attribute a
    ON a.attrelid = c.oid
WHERE c.oid = 'public.orders'::regclass
  AND a.attnum > 0
  AND NOT a.attisdropped
ORDER BY a.attnum;
```

#### 11.3 MySQL metadata inspection

```sql
SELECT
    TABLE_SCHEMA,
    TABLE_NAME,
    ORDINAL_POSITION,
    COLUMN_NAME,
    COLUMN_TYPE,
    IS_NULLABLE
FROM information_schema.columns
WHERE TABLE_SCHEMA = DATABASE()
  AND TABLE_NAME = 'orders'
ORDER BY ORDINAL_POSITION;
```

These are the metadata structures that support many of the semantic decisions normally hidden behind SQL execution.

## Part IV — Logical planning and query optimization

### 12. Relational algebra

Relational algebra provides a mathematical representation of relational operations.

| Symbol        | Operation                     | SQL equivalent |
| ------------- | ----------------------------- | -------------- |
| $\sigma$ | Selection | WHERE |
| $\pi$ | Projection | SELECT columns |
| $\bowtie$ | Join | JOIN |
| $\gamma$ | Grouping and aggregation | GROUP BY |
| $\cup$ | Union | UNION |
| $\delta$ | Duplicate elimination | DISTINCT |
| $\tau$ | Ordering, in extended algebra | ORDER BY |

SQL normally operates with bag semantics, NULL values and three-valued logic. Classical relational algebra alone does not capture every SQL semantic rule.

#### 12.1 SQL to relational algebra

```sql
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';
```

Logical representation:

$$\pi_{\text{order\_id},\,\text{total\_amount}}\left(\sigma_{\text{user\_id}=10001 \land \text{status}='completed'}(orders)\right)$$

Logical tree:

```text
Projection(order_id, total_amount)
└── Selection(user_id = 10001
              AND status = 'completed')
    └── Relation(orders)
```

This tree describes relational operations, not storage-access algorithms.

### 13. Query rewriting

Query rewriting transforms a logical expression into a semantically equivalent representation.

#### 13.1 Predicate pushdown

Original logical query:

```sql
SELECT u.user_id, o.order_id
FROM users u
JOIN orders o
    ON u.user_id = o.user_id
WHERE u.country_code = 'SG'
  AND o.status = 'completed';
```

**Before transformation**

**After transformation**

Filtering individual relations before an eligible inner join can significantly reduce join input.

For deterministic predicates local to one side of an inner join:

$$\sigma_{p(R)}(R \bowtie S) = \sigma_p(R) \bowtie S$$

This transformation cannot be transferred blindly to outer joins.

##### Outer-join counterexample

```sql
SELECT u.user_id, o.order_id
FROM users u
LEFT JOIN orders o
    ON u.user_id = o.user_id
WHERE o.status = 'completed';
```

Moving the predicate into `ON` changes the result:

```sql
SELECT u.user_id, o.order_id
FROM users u
LEFT JOIN orders o
    ON u.user_id = o.user_id
   AND o.status = 'completed';
```

The second query preserves users without qualifying orders. The first does not.

An optimizer transformation is valid only when it preserves the required semantics.

#### 13.2 Projection pushdown

Suppose an intermediate relation contains 20 million rows.

Before projection pushdown:

```text
Row width: 200 bytes
```

After projection pushdown:

```text
Row width: 40 bytes
```

Raw intermediate payload:

$$20{,}000{,}000 \times 200 = 4{,}000{,}000{,}000$$

After:

$$20{,}000{,}000 \times 40 = 800{,}000{,}000$$

A fivefold reduction in modeled data volume.

This can reduce hash memory, sorting memory, CPU cache pressure and distributed network movement.

It does not necessarily reduce base-table page reads by fivefold.

### 14. Logical plans versus physical plans

A single logical operation may have several physical implementations.

| Logical operation     | Physical alternatives                  |
| --------------------- | -------------------------------------- |
| Relation access       | Table Scan, Index Scan, Index Seek     |
| Inner Join            | Nested Loop, Hash Join, Merge Join     |
| Aggregation           | Hash Aggregate, Stream/Group Aggregate |
| Ordering              | Explicit Sort, ordered index access    |
| Duplicate elimination | Hash-based, sort-based                 |
| Intermediate reuse    | Spool, Materialize, Memoize            |

Not every engine implements every alternative.

### 15. Cascades-style optimizer architecture

Cascades-style optimization is an important architecture for understanding transformation-based query optimization.

It uses representations of logically equivalent expressions, transformation rules, implementation rules, physical-property requirements and cost-based search.

SQL Server is commonly described in terms of this optimizer lineage. Its full proprietary implementation and current internal function-level behavior are not publicly available.

PostgreSQL and MySQL have their own optimizer architectures. We should not assume that they implement the same memo mechanism.

#### 15.1 Memo structures

Suppose a query joins three tables:

```sql
SELECT *
FROM users u
JOIN orders o ON o.user_id = u.user_id
JOIN order_items i ON i.order_id = o.order_id;
```

Possible logical alternatives include:

$$(U \bowtie O) \bowtie I$$

$$U \bowtie (O \bowtie I)$$

A memo can represent equivalent subexpressions without independently duplicating every possible tree.

Conceptual memo representation, not an extracted SQL Server internal memo.

#### 15.2 Transformation and implementation rules

Transformation rule:

```text
Join(A, B)
    → Join(B, A)
```

Implementation rule:

```text
LogicalInnerJoin(A, B)
    → PhysicalHashJoin(A, B)
    → PhysicalNestedLoop(A, B)
    → PhysicalMergeJoin(A, B)
```

These transformations have preconditions. Outer joins, correlations, ordering requirements and volatile expressions can restrict legal alternatives.

#### 15.3 Required physical properties

An optimizer must consider more than total cost.

Suppose a parent operator requires sorted input.

| Candidate        | Cost | Output ordering    |
| ---------------- | ---- | ------------------ |
| Hash Join        | 100  | No useful ordering |
| Merge Join       | 120  | Required ordering  |
| Hash Join + Sort | 180  | Required ordering  |

Although Hash Join has the lowest standalone cost, Merge Join has the lowest cost when the required output property is considered.

This is why optimizer search cannot be reduced to independently selecting the cheapest operator at every node.

### 16. Join enumeration and search complexity

For $N$ relations, the number of possible left-deep relation permutations, before eliminating equivalent or illegal arrangements, is:

$$N!$$

The number of ordered full binary tree shapes with $N$ leaves is the Catalan number:

$$C_{N-1} = \frac{1}{N}\binom{2N-2}{N-1}$$

Combining labeled relation permutations and tree shapes gives a conceptual upper enumeration space:

$$N! \times C_{N-1}$$

| Relations | Left-deep permutations | Ordered labeled binary trees |
| --------- | ---------------------- | ---------------------------- |
| 3         | 6                      | 12                           |
| 4         | 24                     | 120                          |
| 5         | 120                    | 1,680                        |
| 6         | 720                    | 30,240                       |
| 8         | 40,320                 | 17,297,280                   |
| 10        | 3,628,800              | 17,643,225,600               |

These counts are mathematical search-space illustrations. Actual optimizers eliminate redundant arrangements, restrict illegal joins and use pruning strategies.

#### Worked example for six relations

For $N = 6$ joined relations, the model gives:

| Quantity | Value |
| --- | ---: |
| Left-deep permutations ($N!$) | 720 |
| Ordered labeled binary-tree possibilities ($N! \times C_{N-1}$) | 30,240 |

Physical join algorithms and access alternatives can further increase optimization complexity.

This combinatorial explosion explains the need for dynamic programming, search budgets, branch-and-bound techniques, pruning and heuristic optimization.

### 17. Cost model implementation fundamentals

The optimizer needs an approximate way to compare access paths without executing every candidate.

A simplified cost model:

$$Cost = C_{IO} \times Pages + C_{CPU} \times Rows + C_{memory} + C_{network}$$

Actual engine cost models are more sophisticated and use engine-specific units.

#### 17.1 Full table scan

Assume:

```text
Table rows:                 50,000,000
Average rows per page:             60
Modeled sequential page cost:       1
Modeled CPU cost per row:       0.001
```

Estimated pages:

$$\left\lceil \frac{50,000,000}{60} \right\rceil = 833,334$$

Modeled scan cost:

$$833,334 + 50,000,000(0.001) = 883,334$$

#### 17.2 Index access

Assume:

```text
B-tree traversal:             4 pages
Estimated matching rows:           10
Modeled random page cost:           4
```

Simplified lookup cost:

$$4(4) + 10(4) + 10(0.001) = 56.01$$

An index access path is much less expensive in this example.

But if millions of rows qualify, repeated base-table lookups may exceed scan cost.

##### Worked crossover example

Using the same table and cost model as Section 17.1, assume:

| Input | Value |
| --- | ---: |
| Estimated matching rows | 10,000 |
| Random page cost | 4 |
| Covering-index option | Model a covering index |

| Metric | Modeled cost |
| --- | ---: |
| Table scan cost | 883,334 |
| Index access cost | 40,026 |
| Modeled choice | Index access |

Educational cost model only. Real estimates account for caching, page correlation, index width, clustering, prefetching and other properties.

This explains a fundamental lesson from Phase 01:

**An Index Seek is not intrinsically better than a Table Scan.**

The physical choice depends on the expected work.

## Part V — Query execution engine internals

### 18. The Volcano iterator model

A traditional iterator-oriented execution engine represents operators as components exposing operations conceptually similar to:

```text
Open()
Next()
Close()
```

- `Open()` initializes execution state.
- `Next()` produces another row or signals end of input.
- `Close()` releases execution resources.

The names and implementation details vary between engines.

#### 18.1 Pull-based execution

Consider:

```text
Limit(2)
└── Project(order_id, total_amount)
    └── Filter(status = 'completed')
        └── TableScan(orders)
```

The parent requests a row from its child. The child may request additional rows from its own children until it can produce an output.

The Filter may consume several input rows before returning one matching row.

#### 18.2 Execution trace

Input:

| order_id | status    | total_amount |
| -------- | --------- | ------------ |
| 1        | pending   | 100          |
| 2        | completed | 200          |
| 3        | cancelled | 300          |
| 4        | completed | 400          |
| 5        | completed | 500          |

Query:

```sql
SELECT order_id, total_amount
FROM orders
WHERE status = 'completed'
LIMIT 2;
```

Interactive execution simulation:

##### Iterator execution simulator

The execution trace starts with rows examined = 0 and rows returned = 0. Each call to `Next()` on the `Limit` operator pulls rows through `Projection` and `Filter` from `TableScan`:

| Call | Order | Status | Amount | Passes filter? | Rows examined | Rows returned |
| --- | --- | --- | --- | --- | ---: | ---: |
| 1 | Order 1 | pending | \$100 | No | 1 | 0 |
| 2 | Order 2 | completed | \$200 | Yes | 2 | 1 |
| 3 | Order 3 | cancelled | \$300 | No | 3 | 1 |
| 4 | Order 4 | completed | \$400 | Yes | 4 | 2 |
| — | Order 5 | completed | \$500 | Not read | 4 | 2 |

The fifth row does not need to be examined once two qualifying rows have been produced.

This is the implementation-level explanation of early termination and row goals.

Without an `ORDER BY`, the identity and ordering of the returned rows are not guaranteed by SQL.

### 19. Streaming and blocking operators

Execution operators differ in when they can return their first output.

| Operator                 | Typical behavior                     |
| ------------------------ | ------------------------------------ |
| Table Scan               | Streaming                            |
| Filter                   | Streaming                            |
| Projection               | Streaming                            |
| Nested Loop              | Usually streaming                    |
| Hash Join                | Build-side blocking                  |
| Full Sort                | Blocking                             |
| Top-N Sort               | Usually consumes all unordered input |
| Hash Aggregate           | Generally blocking                   |
| Ordered Stream Aggregate | Can emit completed groups            |
| Limit                    | Streaming with early termination     |
| Materialization          | Depends on implementation            |

#### 19.1 Pipeline breakers

Pipeline breakers introduce buffering, startup latency and potential memory pressure.

For a query requiring a complete sort, first-row latency may be close to total execution latency.

An ordered index can sometimes eliminate the pipeline breaker entirely.

### 20. Pull-based versus push-based execution

| Property             | Pull-based                       | Push-based                            |
| -------------------- | -------------------------------- | ------------------------------------- |
| Control              | Consumer requests rows           | Producer sends rows                   |
| Typical interface    | `Next()`                         | `Consume(row)`                        |
| Early termination    | Natural through reduced requests | Requires stop propagation             |
| Backpressure         | Implicit in consumer demand      | Explicit coordination may be required |
| Operator composition | Simple iterator trees            | Pipeline-oriented execution           |
| Performance risk     | Repeated function dispatch       | Complex buffering and coordination    |

Neither approach is universally faster.

Modern engines may combine techniques, compile execution pipelines, process batches or use specialized execution paths.

#### 20.1 C# pull-based execution

```csharp
public sealed record Order(
    long OrderId,
    long UserId,
    string Status,
    decimal TotalAmount);

public static IEnumerable<Order> Scan(
    IEnumerable<Order> orders)
{
    foreach (var order in orders)
    {
        yield return order;
    }
}

public static IEnumerable<Order> Filter(
    IEnumerable<Order> source,
    Func<Order, bool> predicate)
{
    foreach (var row in source)
    {
        if (predicate(row))
        {
            yield return row;
        }
    }
}
```

Execution:

```csharp
var result = Filter(
        Scan(orders),
        o => o.Status == "completed")
    .Take(2);

foreach (var order in result)
{
    Console.WriteLine(order.OrderId);
}
```

C# iterators provide a convenient educational analogue of lazy database operator execution.

The sequence is not fully materialized merely because the iterator pipeline has been constructed.

### 21. Row-oriented versus vectorized execution

Traditional row-oriented processing passes individual rows through operators.

Vectorized or batch processing groups multiple values or rows into a single processing unit.

| Processing style | Processing unit |
| --- | --- |
| **Row-oriented processing** | Individual rows passed between operators |
| **Batch-oriented processing** | Groups of rows processed as one unit |

Batch processing can amortize dispatch overhead and improve data locality. Vectorized execution and SIMD are related but not identical concepts.

#### 21.1 Mathematical illustration

Assume:

```text
Input rows: 10,000,000
Batch size: 1,024
Modeled dispatch overhead: 20 ns per call
```

Row-at-a-time dispatch calls:

$$10,000,000$$

Batch dispatch calls:

$$\left\lceil 10,000,000 / 1024 \right\rceil = 9,766$$

Modeled row dispatch overhead:

$$10,000,000 \times 20\text{ ns} = 200\text{ ms}$$

Modeled batch dispatch overhead:

$$9,766 \times 20\text{ ns} = 0.19532\text{ ms}$$

The calculation isolates dispatch overhead. Actual batch execution still performs predicate evaluation, memory access and result production.

#### 21.2 Cross-engine execution modes

| Engine        | General execution architecture                                                         |
| ------------- | -------------------------------------------------------------------------------------- |
| SQL Server    | Row mode and supported batch-mode execution                                            |
| PostgreSQL 18 | Primarily tuple-oriented native executor with specialized and parallel execution paths |
| MySQL 8.4     | Iterator-oriented execution, with specialized storage and access operations            |

SQL Server documents both row-mode and batch-mode query processing. Batch mode is not restricted to queries that necessarily use columnstore indexes in supported configurations.

Microsoft Learn

Do not assume that native PostgreSQL or ordinary MySQL/InnoDB provides an equivalent general-purpose SQL Server batch-mode execution architecture.

## Part VI — Storage and transaction integration

### 22. Storage engine interfaces

The query executor should not need to understand every physical page-format detail.

Instead, it uses access methods or storage interfaces.

Conceptual interface:

```csharp
public interface ITableAccess
{
    IEnumerable<Row> Scan();

    IEnumerable<Row> Seek(
        string indexName,
        object key);
}
```

The executor asks for rows. The access method determines how those rows are retrieved.

#### 22.1 Storage access flow

A logical page access can be satisfied from memory. A physical page access requires storage activity.

This distinction explains why an identical execution plan can perform differently under cold-cache and warm-cache conditions.

#### 22.2 Cross-engine storage organization

| Property                      | SQL Server                       | PostgreSQL                     | MySQL/InnoDB                   |
| ----------------------------- | -------------------------------- | ------------------------------ | ------------------------------ |
| Common page size              | 8 KiB                            | Usually 8 KiB                  | Default 16 KiB                 |
| Base-table organization       | Heap or clustered index          | Heap                           | Clustered index                |
| Secondary-index row reference | RID or clustering key            | Heap tuple identifier          | Clustered primary-key value    |
| Buffer architecture           | Buffer pool                      | Shared buffers                 | InnoDB buffer pool             |
| Primary-key organization      | May be clustered or nonclustered | Normally separate unique index | Clustered storage organization |

We will examine the precise binary page and row formats in Lesson 22.

### 23. Transaction manager integration

The executor cannot simply return every physically stored row.

It must return rows according to transaction visibility and isolation rules.

For example:

```text
Transaction T1:
    SELECT balance FROM accounts;

Transaction T2:
    UPDATE accounts SET balance = 500;
```

Whether T1 can observe the updated balance depends on:

- Commit state.
- Isolation level.
- Snapshot timing.
- Locking behavior.
- MVCC implementation.

#### 23.1 Simplified MVCC visibility model

Conceptual version history, assuming the reader's snapshot includes T20 but excludes T30. Real visibility rules also account for active and aborted transactions.

A storage interface may encounter row versions that must not be returned to the current transaction.

Consequently, physical rows examined can exceed visible rows returned even in the absence of an ordinary SQL filter.

##### Engine-specific version storage

| Engine       | Versioning mechanism                                                                             |
| ------------ | ------------------------------------------------------------------------------------------------ |
| SQL Server   | Row versioning under applicable isolation/settings, with version-store placement affected by ADR |
| PostgreSQL   | MVCC tuple versions in heap storage                                                              |
| MySQL/InnoDB | Current clustered record and historical information through undo records                         |

The logical objective is similar, but implementation differs significantly.

We will implement a simplified transaction manager in Lesson 28.

### 24. Locks, latches and synchronization

Locks and latches solve different problems.

| Property         | Transaction lock                   | Latch / internal synchronization          |
| ---------------- | ---------------------------------- | ----------------------------------------- |
| Primary purpose  | Logical data consistency           | Physical data-structure safety            |
| Typical duration | Transaction or statement dependent | Short critical section                    |
| Example          | Row or key lock                    | Buffer-page latch                         |
| Visibility       | Often exposed in lock diagnostics  | Engine-specific internal wait diagnostics |
| Failure symptom  | Blocking or deadlock               | Contention or synchronization pressure    |

Example:

```text
Transaction lock:
    Prevent conflicting account modifications.

Page latch:
    Prevent concurrent unsafe changes to a B-tree page.
```

A query may encounter latch contention even though no transaction is blocking its logical row access.

SQL Server's `LCK_M_*` and `PAGELATCH_*` wait families illustrate this distinction.

Detailed lock-manager and latch implementations will be covered in Lesson 29.

### 25. Transaction logging integration

Consider a modifying statement:

```sql
UPDATE orders
SET status = 'completed'
WHERE order_id = 10001;
```

Conceptual processing:

```mermaid
flowchart TD
    A["UPDATE statement"] --> B["Parse and bind"]
    B --> C["Optimize access path"]
    C --> D["Locate target row"]
    D --> E["Acquire required concurrency protection"]
    E --> F["Generate log and row changes"]
    F --> G["Modify buffered data page"]
    G --> H["Commit processing"]
    H --> I["Return successful commit"]
    G -.->|page flushed later| J["Durable data page"]
```

For logged durable operations, write-ahead logging requires the relevant log information to be made durable before the corresponding modified data pages are allowed to reach durable storage.

A synchronously durable commit additionally requires the relevant commit-log information to be durable before successful commit acknowledgment.

| Engine       | Relevant mechanism                                                  |
| ------------ | ------------------------------------------------------------------- |
| SQL Server   | Transaction log                                                     |
| PostgreSQL   | WAL                                                                 |
| MySQL/InnoDB | Redo and undo logging, plus binary-log coordination when applicable |

The precise ordering of internal log-record construction, page modification, flushing and commit coordination varies by engine.

Detailed recovery algorithms will be covered in Lesson 30.

## Part VII — Cross-engine architecture and source-code investigation

### 26. SQL Server 2022/2025 architecture

SQL Server source code is proprietary. Therefore, our investigation is based on documented architecture, observable execution plans, supported DMVs, documented interfaces and runtime behavior.

We should not invent private C++ class names or internal function call sequences.

#### 26.1 Major architectural components

Conceptual SQL Server architecture based on documented subsystem responsibilities.

Microsoft's query processing architecture guide describes the interaction between query processing, access-plan selection, storage access and execution-plan reuse.

#### 26.2 Execution plan mapping

Illustrative query:

```sql
SELECT order_id, total_amount
FROM dbo.orders
WHERE user_id = 10001
  AND status = 'completed';
```

Illustrative plan:

```text
Nested Loops
├── Index Seek (ix_orders_user)
└── Key Lookup (clustered index)
    └── Predicate: status = 'completed'
```

| Plan property           | Related subsystem                 |
| ----------------------- | --------------------------------- |
| Estimated Rows          | Cardinality estimator             |
| Estimated Operator Cost | Optimizer cost model              |
| Seek Predicates         | Index access method               |
| Predicate               | Expression evaluation             |
| Actual Rows             | Runtime operator instrumentation  |
| Actual Executions       | Executor iteration                |
| Memory Grant            | Query workspace management        |
| WaitStats               | Runtime wait instrumentation      |
| Degree of Parallelism   | Parallel execution and scheduling |

#### 26.3 SQL Server runtime inspection

Inspect active tasks:

```sql
SELECT
    session_id,
    request_id,
    exec_context_id,
    task_state,
    scheduler_id,
    worker_address
FROM sys.dm_os_tasks
WHERE session_id > 50;
```

Inspect schedulers:

```sql
SELECT
    scheduler_id,
    cpu_id,
    current_tasks_count,
    runnable_tasks_count,
    current_workers_count,
    active_workers_count
FROM sys.dm_os_schedulers
WHERE status = 'VISIBLE ONLINE';
```

Inspect cached plan categories:

```sql
SELECT
    cacheobjtype,
    objtype,
    COUNT(*) AS plan_count,
    SUM(CAST(size_in_bytes AS BIGINT))
        / 1048576.0 AS total_mb
FROM sys.dm_exec_cached_plans
GROUP BY cacheobjtype, objtype
ORDER BY total_mb DESC;
```

These queries expose observable aspects of internal architecture without requiring undocumented implementation assumptions.

Appropriate server-state or server-performance-state permissions are required.

### 27. PostgreSQL 18 architecture and source code

PostgreSQL provides publicly accessible C source code.

This allows us to investigate actual implementation structures rather than relying exclusively on conceptual models.

#### 27.1 Source-code organization

```text
postgres/
└── src/
    ├── backend/
    │   ├── tcop/
    │   │   ├── postgres.c
    │   │   └── pquery.c
    │   ├── parser/
    │   │   ├── scan.l
    │   │   ├── gram.y
    │   │   └── analyze.c
    │   ├── rewrite/
    │   │   └── rewriteHandler.c
    │   ├── optimizer/
    │   │   ├── plan/
    │   │   ├── path/
    │   │   ├── prep/
    │   │   ├── util/
    │   │   └── geqo/
    │   ├── executor/
    │   │   ├── execMain.c
    │   │   ├── execProcnode.c
    │   │   ├── nodeSeqscan.c
    │   │   ├── nodeIndexscan.c
    │   │   ├── nodeNestloop.c
    │   │   └── nodeHashjoin.c
    │   ├── access/
    │   │   ├── heap/
    │   │   ├── nbtree/
    │   │   └── transam/
    │   ├── storage/
    │   │   ├── buffer/
    │   │   ├── lmgr/
    │   │   └── smgr/
    │   └── utils/
    │       ├── cache/
    │       └── mmgr/
    └── include/
```

The PostgreSQL 18 internals documentation provides the high-level query-processing stages, including parsing, rewriting, planning and execution.

#### 27.2 Obtain the PostgreSQL 18 source

```bash
git clone \
  --depth 1 \
  --branch REL_18_STABLE \
  https://github.com/postgres/postgres.git \
  postgres18

cd postgres18

git rev-parse HEAD
```

Record the commit hash when performing source investigations. A stable maintenance branch can change over time.

#### 27.3 Query entry point

Primary source file:

```text
src/backend/tcop/postgres.c
```

Inspect:

```bash
rg -n \
  'PostgresMain|exec_simple_query|exec_parse_message|exec_bind_message|exec_execute_message' \
  src/backend/tcop/postgres.c
```

Relevant functions include:

| Function               | Investigation area                   |
| ---------------------- | ------------------------------------ |
| `PostgresMain`         | Backend command-processing lifecycle |
| `exec_simple_query`    | Simple query processing              |
| `exec_parse_message`   | Extended protocol Parse              |
| `exec_bind_message`    | Extended protocol Bind               |
| `exec_execute_message` | Extended protocol Execute            |

The PostgreSQL 18 branch provides the actual source for tracing these paths.

GitHub

#### 27.4 Conceptual PostgreSQL query call flow

```text
PostgresMain
    |
    +-- exec_simple_query
            |
            +-- pg_parse_query
            |
            +-- pg_analyze_and_rewrite_fixedparams
            |
            +-- pg_plan_queries
            |
            +-- Portal initialization
            |
            +-- PortalStart
            |
            +-- PortalRun
                    |
                    +-- ExecutorStart
                    +-- ExecutorRun
                    +-- ExecutorFinish
                    +-- ExecutorEnd
```

This is a condensed source-navigation map for an ordinary planned SELECT. It omits intermediate wrappers, hooks, conditional branches, snapshot handling and utility-command paths.

It should not be interpreted as an exact call stack for every PostgreSQL statement.

#### 27.5 PostgreSQL parser implementation

Relevant files:

```text
src/backend/parser/scan.l
src/backend/parser/gram.y
src/backend/parser/analyze.c
```

Inspect:

```bash
rg -n \
  'raw_parser|parse_analyze_fixedparams|transformSelectStmt' \
  src/backend/parser
```

The scanner specification defines lexical rules. The grammar defines valid SQL structures. Parse analysis resolves and transforms the raw syntax representation.

The interesting distinction is between the raw parse tree and the analyzed `Query` representation.

#### 27.6 PostgreSQL planner implementation

Relevant source areas:

```text
src/backend/optimizer/plan/planner.c
src/backend/optimizer/plan/planmain.c
src/backend/optimizer/plan/createplan.c
src/backend/optimizer/path/allpaths.c
src/backend/optimizer/path/joinrels.c
src/backend/optimizer/path/joinpath.c
src/backend/optimizer/path/costsize.c
src/backend/optimizer/util/pathnode.c
```

Source navigation:

```bash
rg -n \
  'standard_planner|subquery_planner|grouping_planner' \
  src/backend/optimizer/plan/planner.c
```

```bash
rg -n \
  'cost_seqscan|cost_index|cost_sort' \
  src/backend/optimizer/path/costsize.c
```

```bash
rg -n \
  'add_path|set_cheapest' \
  src/backend/optimizer/util/pathnode.c
```

The planner works with candidate paths representing alternative execution strategies and later converts selected paths into executable plan structures.

The optimizer's own README is particularly valuable for understanding this architecture.

GitHub

##### Simplified PostgreSQL optimizer workflow

```text
Analyzed Query
    |
    +-- Preprocess expressions
    +-- Generate base-relation paths
    +-- Generate index paths
    +-- Estimate relation sizes
    +-- Generate join paths
    +-- Compare costs and physical properties
    +-- Select an appropriate path
    +-- Create executable plan
```

This is not the same internal representation as a generic Cascades memo.

#### 27.7 PostgreSQL executor implementation

Inspect:

```bash
rg -n \
  'standard_ExecutorStart|standard_ExecutorRun|ExecutePlan' \
  src/backend/executor/execMain.c
```

```bash
rg -n \
  'ExecInitNode|ExecEndNode' \
  src/backend/executor/execProcnode.c
```

Relevant concepts:

- Plan nodes describe execution structure.
- Plan-state nodes contain execution-time state.
- Tuple slots represent tuples flowing through operators.
- Expression contexts support runtime expression evaluation.
- Executor initialization connects plan nodes to executable state.

Source files for common physical operators:

| Operator        | Source file       |
| --------------- | ----------------- |
| Sequential Scan | `nodeSeqscan.c`   |
| Index Scan      | `nodeIndexscan.c` |
| Nested Loop     | `nodeNestloop.c`  |
| Hash Join       | `nodeHashjoin.c`  |
| Merge Join      | `nodeMergejoin.c` |
| Sort            | `nodeSort.c`      |
| Aggregate       | `nodeAgg.c`       |

PostgreSQL's executor source exposes the implementation of its query-execution entry points and node lifecycle.

#### 27.8 Example: trace a sequential scan

Run:

```bash
rg -n \
  'ExecSeqScan|SeqNext|ExecInitSeqScan' \
  src/backend/executor/nodeSeqscan.c
```

Then follow the table-access interface into:

```text
src/include/access/tableam.h
src/backend/access/heap/
```

Continue into buffer management:

```text
src/backend/storage/buffer/bufmgr.c
```

The conceptual relationship is:

```text
Sequential Scan plan node
    ↓
Executor scan implementation
    ↓
Table access method
    ↓
Heap access
    ↓
Buffer management
    ↓
Storage I/O when necessary
```

This is how you connect a graphical or textual execution-plan operator to implementation-level source code.

### 28. MySQL 8.4 LTS architecture and source code

MySQL provides publicly accessible C++ source code.

A major architectural characteristic is the separation between the server SQL layer and pluggable storage-engine implementations.

#### 28.1 Source-code organization

```text
mysql-server/
├── sql/
│   ├── sql_parse.cc
│   ├── sql_lex.cc
│   ├── sql_yacc.yy
│   ├── parse_tree_nodes.cc
│   ├── sql_resolver.cc
│   ├── sql_optimizer.cc
│   ├── sql_select.cc
│   ├── sql_union.cc
│   ├── handler.h
│   ├── handler.cc
│   ├── join_optimizer/
│   └── iterators/
│       ├── row_iterator.h
│       ├── basic_row_iterators.cc
│       ├── composite_iterators.cc
│       └── hash_join_iterator.cc
└── storage/
    └── innobase/
        ├── handler/
        ├── btr/
        ├── buf/
        ├── row/
        ├── trx/
        ├── lock/
        ├── log/
        └── fil/
```

MySQL's developer documentation exposes the server SQL directory and its query-processing modules.

MySQL

#### 28.2 Obtain MySQL 8.4 source

```bash
git clone \
  --depth 1 \
  --branch 8.4 \
  https://github.com/mysql/mysql-server.git \
  mysql84

cd mysql84

git rev-parse HEAD
```

#### 28.3 SQL frontend investigation

```bash
rg -n \
  'dispatch_command|mysql_parse|mysql_execute_command' \
  sql/sql_parse.cc
```

Investigate:

```text
sql/sql_lex.cc
sql/sql_yacc.yy
sql/parse_tree_nodes.cc
sql/sql_resolver.cc
```

The SQL parser entry and command-dispatch implementation can be examined directly in the MySQL 8.4 source branch.

GitHub

#### 28.4 MySQL optimizer

Explore:

```bash
rg -n \
  'JOIN::optimize|make_join_plan' \
  sql/sql_optimizer.cc
```

```bash
rg -n \
  'Query_expression::optimize|ExecuteIteratorQuery' \
  sql
```

MySQL has multiple optimizer components and alternative code paths. The presence of a particular optimizer implementation in source code does not establish that every configuration or query uses it.

When investigating, identify the optimizer path selected by the running version and configuration.

#### 28.5 MySQL RowIterator interface

The MySQL iterator interface is especially useful for understanding execution plans.

Conceptually:

```cpp
class RowIterator
{
public:
    virtual bool Init() = 0;
    virtual int Read() = 0;

    virtual ~RowIterator() = default;
};
```

This is an educational excerpt of the interface concept, not the complete class definition.

In the documented implementation, initialization establishes or resets iterator state, while repeated reads retrieve records until end-of-input or error.

Inspect the actual source:

```bash
rg -n \
  'class RowIterator|virtual bool Init|virtual int Read' \
  sql/iterators/row_iterator.h
```

#### 28.6 MySQL iterator hierarchy

Selected iterator types represented conceptually; intermediate inheritance classes are omitted.

##### MySQL timing instrumentation

MySQL also exposes a `TimingIterator` wrapper that measures underlying iterator calls for runtime analysis.

This creates a direct connection between the implementation and the `EXPLAIN ANALYZE` measurements we studied in Lesson 20.

MySQL

```bash
rg -n 'TimingIterator' sql
```

An instrumented iterator can count initializations, time operations and capture produced rows.

#### 28.7 MySQL storage-engine interface

The SQL layer interacts with storage engines through handler abstractions.

Explore:

```bash
rg -n \
  'ha_rnd_next|ha_index_read_map' \
  sql/handler.h sql/handler.cc
```

InnoDB implementation:

```bash
rg -n \
  'ha_innobase::rnd_next|ha_innobase::index_read' \
  storage/innobase/handler/ha_innodb.cc
```

Conceptual call flow:

```text
SQL physical iterator
    ↓
Storage-engine handler interface
    ↓
InnoDB handler implementation
    ↓
Record/index access
    ↓
B-tree and buffer manager
    ↓
Physical storage when required
```

This separation helps explain why storage-engine selection affects indexing, locking, recovery and transactional behavior.

### 29. Complete cross-engine source and architecture mapping

| Component          | SQL Server                       | PostgreSQL 18              | MySQL 8.4                              |
| ------------------ | -------------------------------- | -------------------------- | -------------------------------------- |
| Request processing | TDS / session architecture       | `tcop/postgres.c`          | `sql_parse.cc`                         |
| Lexical analysis   | Documented parser subsystem      | `scan.l`                   | `sql_lex.cc`                           |
| Grammar            | Proprietary implementation       | `gram.y`                   | `sql_yacc.yy`                          |
| Semantic analysis  | Algebrizer / binding             | `analyze.c`                | `sql_resolver.cc`                      |
| Rewriting          | Query processor transformations  | `rewrite/`                 | Resolver and optimizer transformations |
| Optimization       | Proprietary cost-based optimizer | `optimizer/`               | SQL optimizer modules                  |
| Execution          | Query execution subsystem        | `executor/`                | `iterators/`                           |
| Storage access     | Access methods                   | Table/index access methods | Handler interface                      |
| B-tree             | Storage-engine indexes           | `access/nbtree/`           | `innobase/btr/`                        |
| Buffer management  | Buffer pool                      | `storage/buffer/`          | `innobase/buf/`                        |
| Transactions       | Transaction services             | `access/transam/`          | `innobase/trx/`                        |
| Locking            | Lock manager                     | `storage/lmgr/`            | `innobase/lock/`                       |
| Logging            | Transaction log                  | WAL implementation         | `innobase/log/`                        |

The important skill is not memorizing every filename. It is understanding which subsystem to investigate when a particular behavior appears in an execution plan.

## Part VIII — Practical implementation

### 30. Build our mini relational database engine

#### Project 01 — MiniDB v0.1

This is the foundational implementation for Lessons 21–32.

In Lesson 21, we will implement:

| Component                    | Status        |
| ---------------------------- | ------------- |
| SQL lexer                    | Implement now |
| SQL parser                   | Implement now |
| Abstract syntax tree         | Implement now |
| Catalog                      | Implement now |
| Semantic binder              | Implement now |
| Logical planner              | Implement now |
| Basic cost-based optimizer   | Implement now |
| Table scan                   | Implement now |
| In-memory equality index     | Implement now |
| Filter                       | Implement now |
| Projection                   | Implement now |
| Limit                        | Implement now |
| EXPLAIN output               | Implement now |
| Runtime instrumentation      | Implement now |
| Binary page storage          | Lesson 22     |
| Persistent B-tree            | Lesson 23     |
| Buffer pool                  | Lesson 24     |
| Advanced execution operators | Lesson 25     |
| Memo optimizer               | Lesson 26     |
| Statistics engine            | Lesson 27     |
| Transactions and MVCC        | Lesson 28     |
| Locks and latches            | Lesson 29     |
| WAL and recovery             | Lesson 30     |

The first version intentionally uses Python dictionaries and lists as in-memory storage.

The equality index is a hash-based mapping, not a persistent B-tree. We will replace it with more realistic access structures in subsequent lessons.

#### 30.1 MiniDB architecture

```mermaid
flowchart LR
    SQL["SQL string"] --> LEX["Lexer"]
    LEX --> P["Parser"]
    P --> AST["AST"]
    AST --> B["Binder"]
    CAT["Catalog"] --> B
    B --> LP["Logical Planner"]
    LP --> OPT["Optimizer"]
    OPT --> PP["Physical Plan"]
    PP --> EX["Iterator Executor"]
    EX --> ST["Storage Interface"]
    ST --> TBL["In-memory Table"]
    ST --> IDX["Equality Index"]
    EX --> MET["Rows and Runtime Metrics"]
```

#### 30.2 Project structure

```text
minidb/
├── minidb.py
├── demo.py
├── benchmark.py
├── test_minidb.py
└── README.md
```

For this lesson, the implementation is consolidated into one module to make it easier to study. Subsequent lessons can separate the modules as the engine grows.

Python 3.11 or later is recommended; the reference code in this note was also executed successfully on Python 3.9.6.

No third-party dependencies are required for the core implementation.

### 31. Implementation — SQL lexer

Create `minidb.py`.

```python
from __future__ import annotations

import re
import operator
from dataclasses import dataclass, field
from decimal import Decimal
from itertools import islice
from time import perf_counter_ns
from typing import Any, Iterator


class SqlError(Exception):
    pass


class SqlSyntaxError(SqlError):
    pass


class SqlBindingError(SqlError):
    pass


@dataclass(frozen=True)
class Token:
    kind: str
    value: str
    position: int


KEYWORDS = {
    "SELECT",
    "FROM",
    "WHERE",
    "AND",
    "LIMIT",
}

_TOKEN_PATTERN = re.compile(
    r"""
    (?P<WS>\s+)
  | (?P<COMMENT>--[^\n]*)
  | (?P<STRING>'(?:''|[^'])*')
  | (?P<NUMBER>\d+)
  | (?P<IDENT>[A-Za-z_][A-Za-z0-9_]*)
  | (?P<OPERATOR><>|>=|<=|!=|=|>|<)
  | (?P<COMMA>,)
  | (?P<SEMICOLON>;)
  | (?P<STAR>\*)
    """,
    re.VERBOSE,
)


def tokenize(sql: str) -> list[Token]:
    tokens: list[Token] = []
    position = 0
    while position < len(sql):
        match = _TOKEN_PATTERN.match(sql, position)
        if match is None:
            raise SqlSyntaxError(
                f"Unsupported character {sql[position]!r} "
                f"at position {position}"
            )
        position = match.end()
        kind = match.lastgroup
        text = match.group()
        start = match.start()
        if kind in ("WS", "COMMENT"):
            continue
        if kind == "STRING":
            tokens.append(
                Token(
                    "STRING",
                    text[1:-1].replace("''", "'"),
                    start,
                )
            )
        elif kind == "NUMBER":
            tokens.append(Token("INTEGER", text, start))
        elif kind == "IDENT":
            upper = text.upper()
            if upper in KEYWORDS:
                tokens.append(Token(upper, upper, start))
            else:
                tokens.append(Token("IDENT", text, start))
        elif kind == "STAR":
            tokens.append(Token("STAR", text, start))
        elif kind == "COMMA":
            tokens.append(Token("COMMA", text, start))
        elif kind == "SEMICOLON":
            tokens.append(Token("SEMICOLON", text, start))
        else:
            tokens.append(Token("OPERATOR", text, start))
    tokens.append(Token("EOF", "", len(sql)))
    return tokens
```

#### Design considerations

The lexer:

- Preserves token positions for error messages.
- Recognizes keywords case-insensitively.
- Supports escaped SQL string literals using doubled quotes.
- Rejects unsupported characters rather than silently skipping them.
- Adds an explicit EOF token.

Test:

```python
from minidb import tokenize

sql = """
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001;
"""

for token in tokenize(sql):
    print(token)
```

Expected output begins:

```text
Token(kind='SELECT', value='SELECT', ...)
Token(kind='IDENT', value='order_id', ...)
Token(kind='COMMA', value=',', ...)
Token(kind='IDENT', value='total_amount', ...)
```

### 32. Implementation — AST and parser

Append to `minidb.py`:

```python
@dataclass(frozen=True)
class Comparison:
    column: str
    op: str
    value: Any


@dataclass(frozen=True)
class SelectStatement:
    table: str
    columns: tuple[str, ...]
    predicates: tuple[Comparison, ...] = ()
    limit: int | None = None


class Parser:
    def __init__(self, tokens: list[Token]):
        self.tokens = tokens
        self.position = 0

    @property
    def current(self) -> Token:
        return self.tokens[self.position]

    def accept(self, kind: str) -> Token | None:
        if self.current.kind == kind:
            token = self.current
            self.position += 1
            return token
        return None

    def expect(self, kind: str) -> Token:
        token = self.accept(kind)
        if token is None:
            raise SqlSyntaxError(
                f"Expected {kind} at position "
                f"{self.current.position}, found "
                f"{self.current.kind}"
            )
        return token

    def parse(self) -> SelectStatement:
        statement = self.parse_select()
        self.expect("SEMICOLON")
        self.expect("EOF")
        return statement

    def parse_select(self) -> SelectStatement:
        self.expect("SELECT")
        columns = self.parse_select_list()
        self.expect("FROM")
        table = self.expect("IDENT").value
        predicates: tuple[Comparison, ...] = ()
        if self.accept("WHERE") is not None:
            predicates = self.parse_predicates()
        limit: int | None = None
        if self.accept("LIMIT") is not None:
            limit = int(self.expect("INTEGER").value)
        return SelectStatement(
            table,
            columns,
            predicates,
            limit,
        )

    def parse_select_list(self) -> tuple[str, ...]:
        if self.accept("STAR") is not None:
            return ("*",)
        names = [self.expect("IDENT").value]
        while self.accept("COMMA") is not None:
            names.append(self.expect("IDENT").value)
        return tuple(names)

    def parse_predicates(self) -> tuple[Comparison, ...]:
        predicates = [self.parse_comparison()]
        while self.accept("AND") is not None:
            predicates.append(self.parse_comparison())
        return tuple(predicates)

    def parse_comparison(self) -> Comparison:
        column = self.expect("IDENT").value
        op = self.expect("OPERATOR").value
        token = self.current
        value: Any
        if token.kind == "INTEGER":
            self.position += 1
            value = int(token.value)
        elif token.kind == "STRING":
            self.position += 1
            value = token.value
        else:
            raise SqlSyntaxError(
                f"Expected literal at position "
                f"{token.position}, found {token.kind}"
            )
        return Comparison(column, op, value)


def parse(sql: str) -> SelectStatement:
    return Parser(tokenize(sql)).parse()
```

Example:

```python
from minidb import parse

ast = parse(
    """
    SELECT order_id, total_amount
    FROM orders
    WHERE user_id = 10001
      AND status = 'completed'
    LIMIT 5;
    """
)

print(ast)
```

Expected conceptual output:

```text
SelectStatement(
    table='orders',
    columns=('order_id', 'total_amount'),
    predicates=(
        Comparison('user_id', '=', 10001),
        Comparison('status', '=', 'completed')
    ),
    limit=5
)
```

The first major subsystem is now implemented:

```text
SQL text → Token stream → AST
```

### 33. Implementation — Catalog and in-memory storage

Append:

```python
@dataclass(frozen=True)
class Column:
    name: str
    data_type: type
    nullable: bool = True


@dataclass
class Table:
    name: str
    columns: tuple[Column, ...]
    rows: list[dict[str, Any]] = field(default_factory=list)
    indexes: dict[str, dict[Any, list[int]]] = field(
        default_factory=dict
    )

    @property
    def column_map(self) -> dict[str, Column]:
        return {c.name: c for c in self.columns}

    def insert(self, values: dict[str, Any]) -> None:
        expected = set(self.column_map)
        if set(values) != expected:
            raise ValueError(
                f"Table {self.name!r} expects columns "
                f"{sorted(expected)}, got {sorted(values)}"
            )
        for name, value in values.items():
            column = self.column_map[name]
            if value is None:
                if not column.nullable:
                    raise ValueError(
                        f"Column {name!r} is not nullable"
                    )
                continue
            if not _matches_type(column.data_type, value):
                raise TypeError(
                    f"Column {name!r} expects "
                    f"{column.data_type.__name__}, got "
                    f"{type(value).__name__}"
                )
        row_id = len(self.rows)
        self.rows.append(dict(values))
        for column, index in self.indexes.items():
            index.setdefault(
                values[column], []
            ).append(row_id)

    def create_index(self, column: str) -> None:
        if column not in self.column_map:
            raise ValueError(f"Unknown column: {column}")
        if column in self.indexes:
            return
        index: dict[Any, list[int]] = {}
        for row_id, row in enumerate(self.rows):
            index.setdefault(
                row[column], []
            ).append(row_id)
        self.indexes[column] = index


class Catalog:
    def __init__(self) -> None:
        self.tables: dict[str, Table] = {}

    def register(self, table: Table) -> None:
        if table.name in self.tables:
            raise ValueError(
                f"Table already registered: {table.name}"
            )
        self.tables[table.name] = table

    def get_table(self, name: str) -> Table:
        if name not in self.tables:
            raise SqlBindingError(f"Unknown table: {name}")
        return self.tables[name]


def _matches_type(data_type: type, value: Any) -> bool:
    if data_type is int:
        return (
            isinstance(value, int)
            and not isinstance(value, bool)
        )
    if data_type is Decimal:
        return isinstance(value, (Decimal, int))
    return isinstance(value, data_type)
```

The catalog now contains table metadata, column types, row storage and available indexes.

The in-memory equality index maps:

```text
Indexed value → list of row identifiers
```

Example:

```text
10001 → [0, 5, 8]
10002 → [1, 4]
10003 → [2, 3, 6, 7]
```

This is suitable for teaching access-path selection. It does not provide ordered traversal or range-search behavior like a B-tree.

### 34. Implementation — Semantic binder

Append:

```python
@dataclass(frozen=True)
class BoundQuery:
    table: Table
    columns: tuple[str, ...]
    predicates: tuple[Comparison, ...]
    limit: int | None


def bind(
    statement: SelectStatement,
    catalog: Catalog,
) -> BoundQuery:
    table = catalog.get_table(statement.table)
    metadata = table.column_map
    columns = statement.columns
    if columns == ("*",):
        columns = tuple(
            c.name
            for c in table.columns
        )
    for name in columns:
        if name not in metadata:
            raise SqlBindingError(
                f"Unknown column: {name}"
            )
    predicates = []
    for comparison in statement.predicates:
        if comparison.column not in metadata:
            raise SqlBindingError(
                f"Unknown column: {comparison.column}"
            )
        column = metadata[comparison.column]
        value = comparison.value
        if not _matches_type(
            column.data_type,
            value,
        ):
            raise SqlBindingError(
                f"Type mismatch: cannot compare "
                f"{comparison.column} "
                f"({column.data_type.__name__}) "
                f"with {value!r}"
            )
        predicates.append(comparison)
    if statement.limit is not None and statement.limit < 0:
        raise SqlBindingError(
            "LIMIT must not be negative"
        )
    return BoundQuery(
        table,
        columns,
        tuple(predicates),
        statement.limit,
    )
```

The binder now distinguishes invalid SQL structure from invalid relation, column and type references.

Unlike a real database, MiniDB does not support complex type precedence, collations, function resolution, aliases, subquery scopes or authorization.

Unsupported syntax and type combinations are deliberately rejected.

### 35. Implementation — Logical planner

Append:

```python
@dataclass
class LogicalNode:
    name: str
    attributes: dict[str, Any] = field(default_factory=dict)
    children: list[LogicalNode] = field(default_factory=list)


def logical_plan(query: BoundQuery) -> LogicalNode:
    root = LogicalNode(
        "Relation",
        {"table": query.table.name},
    )
    if query.predicates:
        root = LogicalNode(
            "Selection",
            {"predicates": query.predicates},
            [root],
        )
    root = LogicalNode(
        "Projection",
        {"columns": query.columns},
        [root],
    )
    if query.limit is not None:
        root = LogicalNode(
            "Limit",
            {"count": query.limit},
            [root],
        )
    return root


def format_logical(
    node: LogicalNode,
    depth: int = 0,
) -> str:
    if node.name == "Relation":
        label = f"Relation({node.attributes['table']})"
    elif node.name == "Selection":
        predicates = " AND ".join(
            f"{p.column}{p.op}{p.value}"
            for p in node.attributes["predicates"]
        )
        label = f"Selection({predicates})"
    elif node.name == "Projection":
        columns = ", ".join(
            node.attributes["columns"]
        )
        label = f"Projection({columns})"
    elif node.name == "Limit":
        label = f"Limit(count={node.attributes['count']})"
    else:
        label = node.name
    lines: list[str] = []
    if depth == 0:
        lines.append(label)
    else:
        lines.append(
            f"{'    ' * (depth - 1)}└── {label}"
        )
    for child in node.children:
        lines.append(
            format_logical(child, depth + 1)
        )
    return "\n".join(lines)
```

Logical plan output:

```text
Limit(count=5)
└── Projection(order_id, total_amount)
    └── Selection(user_id=10001 AND status=completed)
        └── Relation(orders)
```

Notice that no table scan or index access has been selected yet.

### 36. Implementation — Expression evaluation

Append:

```python
OPERATORS = {
    "=": operator.eq,
    "!=": operator.ne,
    "<>": operator.ne,
    ">": operator.gt,
    "<": operator.lt,
    ">=": operator.ge,
    "<=": operator.le,
}


def evaluate(
    predicate: Comparison,
    row: dict[str, Any],
) -> bool | None:
    left = row[predicate.column]
    right = predicate.value
    # Ordinary SQL comparisons involving NULL
    # produce UNKNOWN, represented here by None.
    if left is None or right is None:
        return None
    function = OPERATORS[predicate.op]
    return function(left, right)


def matches(
    predicates: tuple[Comparison, ...],
    row: dict[str, Any],
) -> bool:
    for predicate in predicates:
        result = evaluate(predicate, row)
        if result is not True:
            return False
    return True
```

Why does this matter?

In SQL:

```sql
WHERE rating = NULL
```

does not match NULL ratings through ordinary equality. The comparison yields UNKNOWN.

For this restricted conjunctive grammar, retaining a row only when every comparison is TRUE correctly implements the supported WHERE behavior.

A complete SQL expression engine would need full three-valued logic, including OR, NOT and `IS NULL`.

### 37. Implementation — Physical iterator operators

Append:

```python
@dataclass
class Metrics:
    loops: int = 0
    rows: int = 0
    rows_examined: int = 0
    inclusive_ns: int = 0


class PhysicalOperator:
    def __init__(
        self,
        name: str,
        estimated_rows: float,
        children=None,
    ):
        self.name = name
        self.estimated_rows = estimated_rows
        self.children = children or []
        self.metrics = Metrics()

    def produce(self) -> Iterator:
        raise NotImplementedError

    def execute(self) -> Iterator:
        self.metrics.loops += 1
        iterator = iter(self.produce())
        while True:
            start = perf_counter_ns()
            try:
                row = next(iterator)
            except StopIteration:
                self.metrics.inclusive_ns += (
                    perf_counter_ns() - start
                )
                break
            self.metrics.inclusive_ns += (
                perf_counter_ns() - start
            )
            self.metrics.rows += 1
            yield row
```

#### Timing semantics

The wrapper measures the time spent requesting rows from the underlying producer.

It does not include the entire interval while the iterator is suspended after yielding a row to its caller.

Because parent calls include time spent in child execution, these measurements are inclusive.

Do not sum all operator durations to obtain overall query latency.

#### 37.1 Table Scan

```python
class TableScan(PhysicalOperator):
    def __init__(self, table: Table):
        super().__init__(
            "TableScan",
            len(table.rows),
        )
        self.table = table

    def produce(self):
        for row in self.table.rows:
            self.metrics.rows_examined += 1
            yield row
```

#### 37.2 Equality Index Scan

```python
class EqualityIndexScan(PhysicalOperator):
    def __init__(
        self,
        table: Table,
        column: str,
        key: Any,
        estimated_rows: float,
    ):
        super().__init__(
            f"EqualityIndexScan({column})",
            estimated_rows,
        )
        self.table = table
        self.column = column
        self.key = key

    def produce(self):
        index = self.table.indexes[self.column]
        row_ids = index.get(self.key, [])
        for row_id in row_ids:
            self.metrics.rows_examined += 1
            yield self.table.rows[row_id]
```

#### 37.3 Filter

```python
class Filter(PhysicalOperator):
    def __init__(
        self,
        child: PhysicalOperator,
        predicates: tuple[Comparison, ...],
        estimated_rows: float,
    ):
        super().__init__(
            "Filter",
            estimated_rows,
            [child],
        )
        self.child = child
        self.predicates = predicates

    def produce(self):
        source = self.child.execute()
        try:
            for row in source:
                self.metrics.rows_examined += 1
                if matches(
                    self.predicates,
                    row,
                ):
                    yield row
        finally:
            source.close()
```

#### 37.4 Projection

```python
class Projection(PhysicalOperator):
    def __init__(
        self,
        child: PhysicalOperator,
        columns: tuple[str, ...],
    ):
        super().__init__(
            "Projection",
            child.estimated_rows,
            [child],
        )
        self.child = child
        self.columns = columns

    def produce(self):
        source = self.child.execute()
        try:
            for row in source:
                yield tuple(
                    row[name]
                    for name in self.columns
                )
        finally:
            source.close()
```

Projection produces tuples rather than dictionaries so repeated selected columns can be preserved.

#### 37.5 Limit

```python
class Limit(PhysicalOperator):
    def __init__(
        self,
        child: PhysicalOperator,
        count: int,
    ):
        super().__init__(
            f"Limit({count})",
            min(
                child.estimated_rows,
                count,
            ),
            [child],
        )
        self.child = child
        self.count = count

    def produce(self):
        if self.count == 0:
            return
        source = self.child.execute()
        try:
            yield from islice(
                source,
                self.count,
            )
        finally:
            source.close()
```

Using `islice` prevents an extra upstream fetch after the required row count has already been reached.

Explicit generator closure propagates early termination to child iterators.

### 38. Implementation — Basic cost-based optimizer

Our optimizer compares a full table scan with eligible equality-index access paths.

It uses a simple uniform-distribution estimate.

$$EstimatedMatches = \frac{N}{NDV}$$

Where NDV is the number of distinct values.

Append:

```python
@dataclass
class AccessCandidate:
    name: str
    cost: float
    estimated_rows: float
    column: str | None = None
    key: Any = None
    consumed_predicate: int | None = None


class Optimizer:
    def __init__(
        self,
        index_startup_cost: float = 5.0,
        index_row_cost: float = 2.0,
    ):
        self.index_startup_cost = (
            index_startup_cost
        )
        self.index_row_cost = (
            index_row_cost
        )

    def candidates(
        self,
        query: BoundQuery,
    ) -> list[AccessCandidate]:
        table = query.table
        total_rows = len(table.rows)
        candidates = [
            AccessCandidate(
                "TableScan",
                float(total_rows),
                float(total_rows),
            )
        ]
        for position, predicate in enumerate(
            query.predicates
        ):
            if predicate.op != "=":
                continue
            if predicate.column not in table.indexes:
                continue
            distinct_values = len(
                table.indexes[predicate.column]
            )
            estimated_rows = (
                total_rows / distinct_values
                if distinct_values
                else 0.0
            )
            cost = (
                self.index_startup_cost
                + estimated_rows * self.index_row_cost
            )
            candidates.append(
                AccessCandidate(
                    f"EqualityIndexScan({predicate.column})",
                    cost,
                    estimated_rows,
                    column=predicate.column,
                    key=predicate.value,
                    consumed_predicate=position,
                )
            )
        return candidates

    def choose(
        self,
        query: BoundQuery,
    ) -> AccessCandidate:
        return min(
            self.candidates(query),
            key=lambda c: c.cost,
        )

    def optimize(
        self,
        query: BoundQuery,
    ) -> PhysicalOperator:
        candidate = self.choose(query)
        node: PhysicalOperator
        residual: tuple[Comparison, ...]
        if candidate.column is not None:
            node = EqualityIndexScan(
                query.table,
                candidate.column,
                candidate.key,
                candidate.estimated_rows,
            )
            residual = tuple(
                predicate
                for position, predicate in enumerate(
                    query.predicates
                )
                if position != candidate.consumed_predicate
            )
        else:
            node = TableScan(query.table)
            residual = query.predicates
        if residual:
            node = Filter(
                node,
                residual,
                candidate.estimated_rows,
            )
        node = Projection(node, query.columns)
        if query.limit is not None:
            node = Limit(node, query.limit)
        return node
```

#### Optimization decisions

The optimizer now performs three meaningful operations:

1. Enumerates eligible access paths.
2. Assigns a modeled cost to each path.
3. Selects the lowest-cost candidate.

It then distinguishes predicates consumed by index access from predicates remaining in a Filter operator.

This is a miniature implementation of the access-predicate versus residual-predicate distinction from Phase 01.

#### Important limitation

This is a rule-based physical pipeline builder with a basic cost-based access-path selector.

It is not a complete relational optimizer, does not implement a Cascades memo and does not incorporate LIMIT row goals into access-path costing.

Those features will be developed in later lessons.

### 39. Implementation — EXPLAIN and runtime instrumentation

Append:

```python
def explain(
    node: PhysicalOperator,
    actual: bool = False,
    depth: int = 0,
) -> str:
    prefix = "    " * depth
    line = (
        f"{prefix}{node.name} "
        f"(estimated_rows="
        f"{node.estimated_rows:.2f}"
    )
    if actual:
        metrics = node.metrics
        line += (
            f", actual_rows={metrics.rows}"
            f", loops={metrics.loops}"
            f", rows_examined="
            f"{metrics.rows_examined}"
            f", inclusive_ms="
            f"{metrics.inclusive_ns / 1e6:.4f}"
        )
    line += ")"
    lines = [line]
    for child in node.children:
        lines.append(
            explain(
                child,
                actual,
                depth + 1,
            )
        )
    return "\n".join(lines)
```

Append the engine facade:

```python
class MiniDB:
    def __init__(self) -> None:
        self.catalog = Catalog()
        self.optimizer = Optimizer()

    def compile(self, sql: str) -> dict[str, Any]:
        start = perf_counter_ns()
        tokens = tokenize(sql)
        token_end = perf_counter_ns()
        ast = Parser(tokens).parse()
        parse_end = perf_counter_ns()
        bound = bind(
            ast,
            self.catalog,
        )
        bind_end = perf_counter_ns()
        logical = logical_plan(bound)
        logical_end = perf_counter_ns()
        physical = self.optimizer.optimize(
            bound
        )
        optimize_end = perf_counter_ns()
        return {
            "tokens": tokens,
            "ast": ast,
            "bound": bound,
            "logical": logical,
            "physical": physical,
            "timings_ms": {
                "lexer": (token_end - start) / 1e6,
                "parser": (
                    parse_end - token_end
                ) / 1e6,
                "binder": (
                    bind_end - parse_end
                ) / 1e6,
                "logical_planner": (
                    logical_end - bind_end
                ) / 1e6,
                "optimizer": (
                    optimize_end - logical_end
                ) / 1e6,
            },
        }

    def execute(self, sql: str) -> dict[str, Any]:
        compiled = self.compile(sql)
        physical = compiled["physical"]
        started = perf_counter_ns()
        rows = list(physical.execute())
        execution_ms = (
            perf_counter_ns() - started
        ) / 1e6
        return {
            "rows": rows,
            "plan": compiled["logical"],
            "physical": physical,
            "compiled": compiled,
            "execution_ms": execution_ms,
        }
```

We now have the complete basic query lifecycle:

```text
SQL
  → Lexer
  → Parser
  → AST
  → Binder
  → Logical plan
  → Cost-based access selection
  → Physical plan
  → Iterator execution
  → Result rows
  → Runtime report
```

### 40. Connect MiniDB to the established six-table schema

Create `demo.py`.

```python
from decimal import Decimal

from minidb import Column, MiniDB, Table, explain, format_logical

db = MiniDB()

schemas = {
    "users": (
        Column("user_id", int, False),
        Column("email", str, False),
        Column("country_code", str, False),
        Column("tier", str, False),
        Column("created_at", str, False),
        Column("is_active", bool, False),
    ),
    "categories": (
        Column("category_id", int, False),
        Column("name", str, False),
        Column("parent_id", int),
    ),
    "products": (
        Column("product_id", int, False),
        Column("category_id", int, False),
        Column("name", str, False),
        Column("price", Decimal, False),
        Column("stock", int, False),
        Column("is_published", bool, False),
    ),
    "orders": (
        Column("order_id", int, False),
        Column("user_id", int, False),
        Column("status", str, False),
        Column("total_amount", Decimal, False),
        Column("created_at", str, False),
        Column("shipped_at", str),
    ),
    "order_items": (
        Column("order_item_id", int, False),
        Column("order_id", int, False),
        Column("product_id", int, False),
        Column("quantity", int, False),
        Column("unit_price", Decimal, False),
    ),
    "reviews": (
        Column("review_id", int, False),
        Column("product_id", int, False),
        Column("user_id", int, False),
        Column("rating", int),
        Column("comment", str),
        Column("created_at", str, False),
    ),
}

for name, columns in schemas.items():
    db.catalog.register(Table(name, columns))

orders = db.catalog.get_table("orders")

for i in range(100_000):
    user_id = i % 10_000
    status = "completed" if i % 3 != 0 else "pending"
    orders.insert(
        {
            "order_id": i + 1,
            "user_id": user_id,
            "status": status,
            "total_amount": Decimal("100.00"),
            "created_at": "2026-01-01 00:00:00",
            "shipped_at": (
                "2026-01-02 00:00:00"
                if status == "completed"
                else None
            ),
        }
    )

sql = """
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1000
  AND status = 'completed'
LIMIT 5;
"""

baseline = db.execute(sql)
print("BASELINE PLAN")
print(explain(baseline["physical"], actual=True))
print()

print("LOGICAL PLAN")
print(format_logical(baseline["plan"]))
print()

orders.create_index("user_id")

result = db.execute(sql)
print("INDEXED PLAN")
print(explain(result["physical"], actual=True))
print()

print("ROWS")
for row in result["rows"]:
    print(row)
print()

print("TIMINGS (ms)")
for stage, elapsed in result["compiled"]["timings_ms"].items():
    print(f"{stage:>16}: {elapsed:.4f}")
print(f"{'execution':>16}: {result['execution_ms']:.4f}")
```

The six-table catalog is established, but only `orders` contains demonstration data in this version. Primary keys, foreign keys, SQL DDL, persistence and multi-table joins are not enforced or implemented yet.

We will extend the storage and relational components throughout Phase 02.

### 41. Expected MiniDB execution plans

Without an index:

```text
Limit(5)
    Projection
        Filter
            TableScan
```

With the equality index:

```text
Limit(5)
    Projection
        Filter
            EqualityIndexScan(user_id)
```

The candidate still contains a Filter because `status = 'completed'` is not supported by the equality index on `user_id`.

#### Modeled access-path costs

```text
Orders:             100,000
Distinct users:      10,000
Estimated matches:       10

Table scan cost:    100,000
Index access cost:   5 + 10 × 2 = 25
```

The index is selected under the teaching optimizer's cost model.

Expected behavior:

| Metric               | Baseline         | Candidate                      |
| -------------------- | ---------------- | ------------------------------ |
| Physical access      | TableScan        | EqualityIndexScan              |
| Candidate population | Entire relation  | Ten indexed rows               |
| Residual predicate   | Both comparisons | Status comparison              |
| Early termination    | Supported        | Supported                      |
| Final result         | Five rows        | Same five rows in this fixture |

The baseline does not necessarily inspect all 100,000 rows because LIMIT permits early termination.

The selected fixture preserves insertion order within the equality index. In real SQL, result equivalence for a limited query without `ORDER BY` does not guarantee identical selected rows or ordering.

### 42. Automated implementation tests

Create `test_minidb.py`.

```python
import unittest
from decimal import Decimal

from minidb import (
    Column,
    MiniDB,
    SqlBindingError,
    SqlSyntaxError,
    Table,
    explain,
    parse,
)


class MiniDBTests(unittest.TestCase):
    def setUp(self):
        self.db = MiniDB()
        self.table = Table(
            "orders",
            (
                Column("order_id", int, False),
                Column("user_id", int, False),
                Column("status", str),
                Column("amount", Decimal, False),
            ),
        )
        self.db.catalog.register(self.table)
        for i in range(1, 101):
            self.table.insert(
                {
                    "order_id": i,
                    "user_id": i % 10,
                    "status": (
                        "completed"
                        if i % 2 == 0
                        else "pending"
                    ),
                    "amount": Decimal(i),
                }
            )

    def test_tokenize_recognizes_keywords_identifiers_and_eof(self):
        tokens = self.db.compile(
            "SELECT order_id FROM orders LIMIT 5;"
        )["tokens"]
        kinds = [t.kind for t in tokens]
        self.assertEqual(
            kinds,
            [
                "SELECT",
                "IDENT",
                "FROM",
                "IDENT",
                "LIMIT",
                "INTEGER",
                "SEMICOLON",
                "EOF",
            ],
        )
        self.assertEqual(tokens[-1].value, "")

    def test_parse_builds_ast(self):
        statement = parse(
            "SELECT order_id, amount FROM orders "
            "WHERE user_id = 2 AND status = 'completed' "
            "LIMIT 3;"
        )
        self.assertEqual(
            statement,
            parse(
                "select order_id, amount from orders "
                "where user_id = 2 and status = 'completed' "
                "limit 3;"
            ),
        )
        self.assertEqual(
            statement.columns,
            ("order_id", "amount"),
        )
        self.assertEqual(len(statement.predicates), 2)
        self.assertEqual(statement.limit, 3)

    def test_missing_semicolon_raises_syntax_error(self):
        with self.assertRaises(SqlSyntaxError):
            parse("SELECT order_id FROM orders")

    def test_unknown_table_raises_binding_error(self):
        with self.assertRaises(SqlBindingError):
            self.db.compile(
                "SELECT order_id FROM missing_table;"
            )

    def test_unknown_column_raises_binding_error(self):
        with self.assertRaises(SqlBindingError):
            self.db.compile(
                "SELECT missing_column FROM orders;"
            )

    def test_type_mismatch_raises_binding_error(self):
        with self.assertRaises(SqlBindingError):
            self.db.compile(
                "SELECT order_id FROM orders "
                "WHERE user_id = 'not-a-number';"
            )

    def test_execute_filters_projects_and_limits(self):
        result = self.db.execute(
            "SELECT order_id, amount FROM orders "
            "WHERE user_id = 2 AND status = 'completed' "
            "LIMIT 3;"
        )
        self.assertEqual(
            result["rows"],
            [
                (2, Decimal(2)),
                (12, Decimal(12)),
                (22, Decimal(22)),
            ],
        )

    def test_optimizer_switches_to_equality_index(self):
        sql = (
            "SELECT order_id, amount FROM orders "
            "WHERE user_id = 2 AND status = 'completed' "
            "LIMIT 3;"
        )
        self.assertIn(
            "TableScan",
            explain(self.db.compile(sql)["physical"]),
        )
        self.table.create_index("user_id")
        self.assertIn(
            "EqualityIndexScan(user_id)",
            explain(self.db.compile(sql)["physical"]),
        )

    def test_explain_reports_actual_metrics(self):
        sql = (
            "SELECT order_id, amount FROM orders "
            "WHERE user_id = 2 AND status = 'completed' "
            "LIMIT 3;"
        )
        baseline = self.db.execute(sql)
        self.assertEqual(
            baseline["physical"].metrics.rows,
            3,
        )
        self.assertEqual(
            baseline["physical"].children[0]
            .children[0].metrics.rows_examined,
            22,
        )
        self.table.create_index("user_id")
        indexed = self.db.execute(sql)
        self.assertEqual(
            indexed["physical"].children[0]
            .children[0].metrics.rows_examined,
            3,
        )
        self.assertIn(
            "actual_rows=3",
            explain(indexed["physical"], actual=True),
        )


if __name__ == "__main__":
    unittest.main()
```

Run:

```bash
python -m unittest -v
```

Expected result if all tests pass:

```text
Ran 9 tests

OK
```

These are software correctness tests for the implementation, not learning assessments.

The code is presented as a reference implementation with expected behavior. It was executed locally for this note on Python 3.9.6: all 9 tests pass. Timings are environment-specific and illustrate the compilation-versus-execution distinction only.

## Part IX — Performance analysis

### 43. Benchmarking MiniDB

Create `benchmark.py`.

```python
from statistics import median
from time import perf_counter_ns

from demo import db

sql = """
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1000
  AND status = 'completed';
"""


def measure(function, repetitions=30):
    samples = []
    for _ in range(repetitions):
        start = perf_counter_ns()
        function()
        elapsed = (
            perf_counter_ns() - start
        ) / 1e6
        samples.append(elapsed)
    return {
        "min_ms": min(samples),
        "median_ms": median(samples),
        "max_ms": max(samples),
    }


def compile_only():
    return db.compile(sql)


def execution_only():
    compiled = db.compile(sql)
    start = perf_counter_ns()
    rows = list(
        compiled["physical"].execute()
    )
    return (
        perf_counter_ns() - start
    ) / 1e6


if __name__ == "__main__":
    print("compile_only   ", measure(compile_only))
    print("execution_only ", measure(execution_only))
```

Importing `demo.py` also executes its demonstration statements. For a larger project, move fixture creation into a separate function and guard demonstration execution with `if __name__ == "__main__":`.

#### 43.1 What to investigate

Measure separately:

- Lexer duration.
- Parser duration.
- Binder duration.
- Logical planning duration.
- Optimization duration.
- Execution duration.
- Rows examined.
- Rows returned.

Run an additional benchmark excluding compilation:

```python
def execution_only():
    compiled = db.compile(sql)
    start = perf_counter_ns()
    rows = list(
        compiled["physical"].execute()
    )
    return (
        perf_counter_ns() - start
    ) / 1e6
```

This function measures physical execution after compilation.

Each call creates a fresh physical tree, avoiding reuse of cumulative operator metrics.

### 44. Compilation versus execution performance

Consider two hypothetical MiniDB benchmarks, compared on an illustrative 0–100 ms axis:

| Hypothetical workload | Compared measures |
| --- | --- |
| Full scan | Compilation and execution |
| Indexed access | Compilation and execution |

Illustrative values only, not measured MiniDB results.

The optimized query can become compilation-dominated after execution work is reduced sufficiently.

That motivates plan caching.

#### 44.1 Conceptual plan-cache architecture

```text
SQL request
    |
    +-- Generate cache lookup key
    |
    +-- Cache hit?
         |
         +-- Yes → Validate dependencies
         |          → Instantiate execution state
         |
         +-- No  → Compile
                    → Store reusable plan
                    → Instantiate execution state
```

Do not cache a mutable, already-executed `PhysicalOperator` instance in MiniDB without separating reusable plan definitions from execution state.

Otherwise, you can accidentally reuse:

- Runtime counters.
- Iterator positions.
- Request-specific values.
- Transaction-specific snapshots.
- Stale relation or index references.

A robust implementation separates:

```text
Immutable reusable plan
         ↓
Fresh per-execution operator state
```

This distinction is central to real database execution-engine design.

## Part X — Observability and diagnostics

### 45. SQL Server compilation and execution profiling

Collect:

```sql
SET STATISTICS TIME ON;
SET STATISTICS IO ON;
SET STATISTICS XML ON;

SELECT order_id, total_amount
FROM dbo.orders
WHERE user_id = 10001
  AND status = 'completed';

SET STATISTICS XML OFF;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Inspect the messages and Showplan XML.

Relevant information includes compilation time, compilation CPU, execution time, execution CPU and physical operator properties, where exposed.

For instance-level compilation activity:

```sql
SELECT
    object_name,
    counter_name,
    cntr_value,
    cntr_type
FROM sys.dm_os_performance_counters
WHERE counter_name IN (
    'Batch Requests/sec',
    'SQL Compilations/sec',
    'SQL Re-Compilations/sec'
);
```

These performance counters must be interpreted according to their counter type. Rate counters exposed as cumulative values require interval sampling rather than treating a single raw value as an instantaneous rate.

### 46. PostgreSQL query lifecycle instrumentation

PostgreSQL exposes debugging settings that can reveal representations at different processing stages.

In an isolated session:

```sql
SET debug_print_parse = on;
SET debug_print_rewritten = on;
SET debug_print_plan = on;
SET debug_pretty_print = on;

SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';
```

Inspect the server log.

Cleanup:

```sql
RESET debug_print_parse;
RESET debug_print_rewritten;
RESET debug_print_plan;
RESET debug_pretty_print;
```

These settings can produce extensive logs and potentially expose sensitive data. Do not enable them broadly in a busy production environment.

#### Stage resource statistics

Where permitted:

```sql
SET log_statement_stats = off;
SET log_parser_stats = on;
SET log_planner_stats = on;
SET log_executor_stats = on;
```

Run the target query, inspect logs, then restore the original session settings.

For normal query performance investigation:

```sql
EXPLAIN (
    ANALYZE,
    BUFFERS,
    SETTINGS,
    SUMMARY,
    FORMAT JSON
)
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001;
```

Compare the reported planning and execution times.

Planning Time in EXPLAIN should not be treated as total client-to-server compilation latency, because the reported scope does not necessarily include every frontend processing step.

PostgreSQL also supports separate logging of extended-protocol Parse, Bind and Execute durations.

PostgreSQL

### 47. MySQL lifecycle instrumentation

Inspect optimizer decisions:

```sql
SET SESSION optimizer_trace = 'enabled=on';

SELECT
    order_id,
    total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';

SELECT TRACE
FROM information_schema.OPTIMIZER_TRACE;

SET SESSION optimizer_trace = 'enabled=off';
```

Collect actual execution evidence:

```sql
EXPLAIN ANALYZE FORMAT=TREE
SELECT
    order_id,
    total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';
```

Investigate available stage instruments:

```sql
SELECT
    NAME,
    ENABLED,
    TIMED
FROM performance_schema.setup_instruments
WHERE NAME LIKE 'stage/sql/%';
```

When the relevant instrumentation and consumers are enabled:

```sql
SELECT
    THREAD_ID,
    EVENT_ID,
    EVENT_NAME,
    TIMER_WAIT / 1000000000.0 AS elapsed_ms
FROM performance_schema.events_stages_history_long
ORDER BY EVENT_ID DESC
LIMIT 30;
```

For a precise investigation, filter by the target thread and parent statement event.

Stages are not necessarily clean, universal equivalents of lexer, parser, binder and optimizer timings. Their instrumentation scope must be understood.

## Part XI — Failure scenarios and optimization engineering

### 48. Common architecture-level failure scenarios

| Failure                  | Origin              | Evidence                      |
| ------------------------ | ------------------- | ----------------------------- |
| Invalid syntax           | Parser              | Syntax error                  |
| Missing table            | Binding/catalog     | Object-resolution error       |
| Ambiguous column         | Binding             | Name-resolution error         |
| Inappropriate conversion | Type binding        | Conversion expression in plan |
| Long compilation         | Optimizer           | High compilation duration     |
| Bad join selection       | Estimation/costing  | Cardinality error             |
| Excessive repeated work  | Executor            | High loops/executions         |
| Memory spill             | Execution workspace | Temporary I/O                 |
| High startup latency     | Blocking operator   | First-row timing              |
| Storage bottleneck       | Buffer/storage      | Physical I/O and waits        |
| Lock blocking            | Transaction manager | Blocking relationships        |
| Hot-page contention      | Latches             | Synchronization waits         |
| Stale plan               | Cache/dependencies  | Historical plan regression    |

#### 48.1 Architectural diagnostic decision tree

```mermaid
flowchart TD
    A["Slow SQL request"] --> B{"Database execution slow?"}
    B -- No --> C["Investigate pool, network, application"]
    B -- Yes --> D{"Compilation dominates?"}
    D -- Yes --> E["Investigate plan reuse and optimizer complexity"]
    D -- No --> F{"Large unexpected cardinality?"}
    F -- Yes --> G["Investigate statistics and binding"]
    F -- No --> H{"Excessive execution work?"}
    H -- Yes --> I["Investigate access paths and operators"]
    H -- No --> J{"Waiting dominates?"}
    J -- Yes --> K["Investigate locks, memory, scheduling and I/O"]
    J -- No --> L["Investigate CPU and runtime expressions"]
```

### 49. Architecture-level performance anti-patterns

| Anti-pattern                               | Architectural consequence           | Better approach                                      |
| ------------------------------------------ | ----------------------------------- | ---------------------------------------------------- |
| Generate unique SQL text for every request | Compilation and cache pressure      | Parameterized SQL                                    |
| Use inappropriate parameter types          | Conversion and access-path issues   | Match column types                                   |
| Use `SELECT *` indiscriminately            | Wider row processing                | Required-column projection                           |
| Apply functions to indexed predicates      | Can restrict useful access paths    | Sargable expressions                                 |
| Introduce unnecessary ORDER BY             | Blocking sorts                      | Required ordering only                               |
| Retrieve full datasets before filtering    | Data transfer and client processing | Database predicate evaluation                        |
| Materialize every intermediate result      | Memory and temporary I/O            | Streaming when appropriate                           |
| Force one plan for every parameter         | Parameter-sensitive regressions     | Representative parameter testing                     |
| Treat every index access as cheap          | Lookup amplification                | Actual resource measurements                         |
| Hold transactions across remote calls      | Blocking and pool exhaustion        | Short transactions and suitable integration patterns |

## Part XII — Enterprise banking scenarios

### 50. Case study 1 — Compilation storm in payment processing

A payment API generates unique SQL strings:

```csharp
string sql =
    $"SELECT * FROM payments " +
    $"WHERE payment_id = {paymentId}";
```

The application produces a different SQL text for each payment ID.

Some database engines may automatically parameterize eligible statements, but relying on that behavior is not a robust application strategy.

Use explicit parameters:

```csharp
const string sql = """
SELECT payment_id, status, amount
FROM payments
WHERE payment_id = @payment_id;
""";
```

Illustrative workload:

| Metric                    | Before | Candidate |
| ------------------------- | ------ | --------- |
| Requests/second           | 2,000  | 2,000     |
| Compilation CPU per miss  | 10 ms  | 10 ms     |
| Plan reuse                | 0%     | 99%       |
| Execution CPU per request | 2 ms   | 2 ms      |

Before:

$$2000(0.010 + 0.002) = 24$$

After:

$$2000(0.01)(0.010) + 2000(0.002) = 4.2$$

Modeled reduction:

$$\frac{24 - 4.2}{24} \times 100 = 82.5\%$$

This example demonstrates potential compilation-demand savings. It does not guarantee the same outcome on a real engine.

Validate parameter-sensitive behavior as well as plan reuse.

### 51. Case study 2 — High first-row latency in transaction history

A banking application requests recent transactions:

```sql
SELECT
    transaction_id,
    amount,
    created_at
FROM transactions
WHERE account_id = 10001
ORDER BY created_at DESC, transaction_id DESC;
```

Illustrative baseline:

```text
Sort
└── Filter
    └── Large table scan
```

The Sort is a pipeline breaker.

Candidate access path:

```sql
CREATE INDEX ix_transactions_account_date
ON transactions(
    account_id,
    created_at DESC,
    transaction_id DESC
);
```

The proposed index may provide the required ordering and permit incremental result production.

For a SQL Server covering strategy, consider appropriate included columns. For MySQL, evaluate index-key width and clustered-key storage. For PostgreSQL, evaluate index-only visibility requirements.

#### Forensic distinction

The improvement originates from eliminating a pipeline breaker and reducing access work, not merely changing the operator name from Sort to Index Scan or Seek.

### 52. Case study 3 — Financial result corruption through an invalid rewrite

Suppose an engineer moves a predicate across a LEFT JOIN to improve performance.

Original:

```sql
SELECT
    a.account_id,
    p.payment_id
FROM accounts a
LEFT JOIN payments p
    ON p.account_id = a.account_id
WHERE p.status = 'settled';
```

Candidate:

```sql
SELECT
    a.account_id,
    p.payment_id
FROM accounts a
LEFT JOIN payments p
    ON p.account_id = a.account_id
   AND p.status = 'settled';
```

The second query can include accounts with no settled payments.

The optimization changed business semantics.

A production-grade optimizer must establish transformation legality before considering performance.

This is the same engineering principle we demonstrated with the review-join fan-out in Lesson 20.

## Part XIII — Practical laboratories

### 53. Laboratory roadmap

The following laboratories develop implementation and investigation skills rather than testing theoretical recall.

| Lab | Objective                                 | Platform     |
| --- | ----------------------------------------- | ------------ |
| 01  | Trace complete query lifecycle            | All engines  |
| 02  | Investigate tokens and grammar            | Python       |
| 03  | Distinguish parsing and binding errors    | Python / SQL |
| 04  | Inspect system catalogs                   | All engines  |
| 05  | Investigate PostgreSQL source paths       | PostgreSQL   |
| 06  | Investigate MySQL iterator source         | MySQL        |
| 07  | Inspect SQL Server engine instrumentation | SQL Server   |
| 08  | Implement physical iterator operators     | Python       |
| 09  | Investigate early termination             | All engines  |
| 10  | Compare scan and equality index           | MiniDB       |
| 11  | Investigate cardinality misestimation     | MiniDB       |
| 12  | Measure compilation versus execution      | All engines  |
| 13  | Compare streaming and materialization     | C# / Python  |
| 14  | Investigate optimizer transformations     | SQL          |
| 15  | Complete MiniDB v0.1 integration          | Python       |

### 54. Laboratory 01 — Trace a complete query lifecycle

**Objective:** Connect internal architecture to observable query behavior.

**Prerequisites:** Lesson 20's `orders` table and baseline indexes.

Run:

```sql
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';
```

Investigation sequence:

```text
1. Capture estimated plan.
2. Capture actual plan.
3. Identify relation metadata.
4. Locate the selected access method.
5. Inspect access and residual predicates.
6. Record estimated and actual cardinalities.
7. Collect logical and physical read evidence.
8. Inspect compilation and execution duration.
```

Use Sections 45–47 for instrumentation.

Expected observation: physical operators can be mapped to the optimizer, executor and storage layers, even though the plan does not expose every internal processing stage.

### 55. Laboratory 02 — Lexer and parser inspection

Execute:

```python
from minidb import parse, tokenize

queries = [
    "SELECT * FROM orders;",
    "SELECT order_id FROM orders LIMIT 5;",
    "SELECT order_id FROM orders "
    "WHERE user_id = 10;",
    "SELECT order_id FROM orders "
    "WHERE status = 'completed';",
]

for sql in queries:
    print("\nSQL:", sql)
    for token in tokenize(sql):
        print(token)
    print("AST:", parse(sql))
```

Investigate token counts, grammar structure and AST contents.

Expected observation: semantically similar SQL statements can differ in textual representation while producing similar internal syntax structures.

### 56. Laboratory 03 — Binding investigation

Run the following independently in the engine and in supported MiniDB syntax:

```sql
SELECT missing_column
FROM orders;
```

```sql
SELECT order_id
FROM missing_table;
```

```sql
SELECT order_id
FROM orders
WHERE user_id = 'not-a-number';
```

Compare:

| Error category     | Expected finding                         |
| ------------------ | ---------------------------------------- |
| Invalid column     | Semantic resolution failure              |
| Invalid relation   | Catalog lookup failure                   |
| Invalid comparison | Type conversion or compatibility failure |

Real engines can differ in coercion rules and whether certain conversions produce errors, warnings or unexpected comparisons.

MiniDB deliberately implements stricter type checking.

### 57. Laboratories 04–07 — Engine source and architecture exploration

Use the source-code commands and catalog queries from Parts III and VII.

| Laboratory                 | Deliverable                                        |
| -------------------------- | -------------------------------------------------- |
| Catalog inspection         | Table and column metadata report                   |
| PostgreSQL source tracing  | Query entry → planner → executor call-flow diagram |
| MySQL source tracing       | Command dispatch → iterator → handler diagram      |
| SQL Server instrumentation | Session, task, worker and cached-plan observations |

Record the database version and exact source commit.

Do not claim a particular internal call sequence has been observed merely because its function names exist in the source.

For deeper verification, use a debug build and debugger in an isolated environment.

### 58. Laboratory 08 — Iterator early termination

Run MiniDB:

```python
result = db.execute(
    """
    SELECT order_id
    FROM orders
    LIMIT 5;
    """
)

print(
    explain(
        result["physical"],
        actual=True
    )
)
```

Expected plan:

```text
Limit(5) (estimated_rows=5.00, actual_rows=5, loops=1, rows_examined=0, inclusive_ms=...)
    Projection (estimated_rows=100000.00, actual_rows=5, loops=1, rows_examined=0, inclusive_ms=...)
        TableScan (estimated_rows=100000.00, actual_rows=5, loops=1, rows_examined=5, inclusive_ms=...)
```

Then add a filter:

```python
result = db.execute(
    """
    SELECT order_id
    FROM orders
    WHERE status = 'completed'
    LIMIT 5;
    """
)
```

Expected observation: the scan may examine more than five rows because some inputs fail the filter.

Add a blocking operator in a later lesson and compare first-row latency.

### 59. Laboratory 09 — Index selection and residual predicates

Execute the MiniDB baseline:

```sql
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1000
  AND status = 'completed';
```

Inspect access alternatives:

```python
from demo import db

orders = db.catalog.get_table("orders")
orders.indexes.clear()  # start from the unindexed baseline

sql = """
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1000
  AND status = 'completed';
"""

compiled = db.compile(sql)

for candidate in db.optimizer.candidates(
    compiled["bound"]
):
    print(candidate)
```

Create the equality index:

```python
orders.create_index("user_id")
```

Recompile and compare.

Expected observation:

```text
Before:
    TableScan → Filter

After:
    EqualityIndexScan → residual Filter
```

Validate output equivalence, operator rows examined and modeled cost.

### 60. Laboratory 10 — Reproduce a cardinality estimation error

MiniDB currently assumes uniform data distribution.

Create skewed data:

```python
from minidb import (
    Column,
    MiniDB,
    Table,
    explain,
)

db = MiniDB()
table = Table(
    "transactions",
    (
        Column("transaction_id", int, False),
        Column("account_id", int, False),
    ),
)
db.catalog.register(table)
for i in range(100000):
    account_id = (
        1
        if i < 90000
        else i - 89998
    )
    table.insert({
        "transaction_id": i,
        "account_id": account_id,
    })
table.create_index("account_id")
result = db.execute(
    """
    SELECT transaction_id
    FROM transactions
    WHERE account_id = 1;
    """
)
```

The fixture contains:

```text
Total rows:          100,000
Hot account rows:     90,000
Distinct accounts:    10,001
```

Uniform estimate:

$$100,000 / 10,001 \approx 9.999$$

Actual:

$$90,000$$

Q-error:

$$90,000 / 9.999 \approx 9,000.9$$

#### Worked cardinality comparison

| Quantity | Value |
| --- | ---: |
| Table population | 100,000 |
| Distinct values | 10,001 |
| Hot-key population share | 90% |
| Uniform estimated rows | 10 |
| Actual hot-key rows | 90,000 |
| Cardinality Q-error | 9,000.9× |
| Modeled index cost | 25 |

Uniform-distribution model. Some combinations may not correspond to feasible actual distributions; a real table must have enough remaining rows to represent all other distinct values.

This laboratory establishes the motivation for Lesson 27 — Advanced Cardinality Estimation.

Our optimizer needs distribution information, not just table size and NDV.

### 61. Laboratories 11–15 — Performance and integration

| Lab | Practical activity                                        | Validation                          |
| --- | --------------------------------------------------------- | ----------------------------------- |
| 11  | Compare uniform and exact hot-key estimates               | Cardinality Q-error                 |
| 12  | Execute the compilation/ execution benchmark              | Median and individual timings       |
| 13  | Compare lazy C# iterators with `ToList()` materialization | Allocation and first-row behavior   |
| 14  | Investigate predicate pushdown and outer joins            | Result equivalence                  |
| 15  | Run the complete MiniDB demo and software tests           | Working pipeline and correct output |

For Lab 11, a diagnostic estimator could use the actual index-key population:

```python
def exact_index_estimate(
    table,
    column,
    value,
):
    return len(
        table.indexes[column].get(
            value,
            []
        )
    )
```

This is an educational oracle estimate based on the in-memory index representation. It is not a general production estimator: real indexes do not necessarily expose exact result cardinality cheaply without additional work.

Compare it against the uniform estimate and investigate how the selected access path would change.

## Part XIV — Production readiness

### 62. Database architecture troubleshooting runbook

When investigating a production query, follow the lifecycle rather than starting with arbitrary tuning changes.

| Stage           | Investigation                                            |
| --------------- | -------------------------------------------------------- |
| 1. Application  | Request duration, pool acquisition, parameter types      |
| 2. Protocol     | Round trips, connection reuse, result transfer           |
| 3. Compilation  | Parse/bind errors, compile duration, plan reuse          |
| 4. Optimization | Cardinality, statistics, access paths, plan alternatives |
| 5. Execution    | Actual rows, loops, operator timing, pipeline breakers   |
| 6. Storage      | Logical/physical reads, cache behavior, I/O latency      |
| 7. Transactions | Blocking, snapshots, row versions, isolation             |
| 8. Scheduling   | CPU, worker availability, synchronization                |
| 9. Validation   | Correctness, latency, concurrency and regressions        |

### 63. Production readiness checklist

#### Architecture-level production checklist

- [ ] SQL statements are appropriately parameterized
- [ ] Parameter types match database schema
- [ ] Compilation and execution time are distinguished
- [ ] System catalog dependencies are understood
- [ ] Statistics and cardinality estimates are validated
- [ ] Actual execution plans are captured safely
- [ ] Streaming and blocking operators are identified
- [ ] Access predicates and residual predicates are distinguished
- [ ] Memory and storage consumption are measured
- [ ] Transaction visibility and isolation are preserved
- [ ] Locks and latches are investigated separately
- [ ] Plan reuse and invalidation behavior is monitored
- [ ] Application connection-pool latency is measured
- [ ] Result transfer and client processing are measured
- [ ] Financial result equivalence is validated
- [ ] Representative parameter and concurrency tests are completed

## Part XV — Engineering decision matrices

### 64. Execution architecture decision matrix

| Requirement                    | Preferred mechanism                         | Trade-off                       |
| ------------------------------ | ------------------------------------------- | ------------------------------- |
| Simple row retrieval           | Pull-based iterator                         | Per-row dispatch                |
| Small selective lookup         | Index access                                | Index maintenance               |
| Large analytical processing    | Batch/vectorized processing where supported | Execution complexity            |
| Ordered output                 | Existing useful ordering                    | Index design constraints        |
| Repeated intermediate access   | Materialization or memoization              | Memory/storage consumption      |
| Early result delivery          | Streaming operators                         | Some algorithms unavailable     |
| Large unordered aggregation    | Hash aggregation where appropriate          | Memory consumption              |
| Repeatable statement execution | Prepared/cached plan                        | Parameter sensitivity           |
| Highly variable selectivity    | Parameter-aware optimization                | Compilation or variant overhead |
| Physical page access           | Buffer-managed storage interface            | Cache contention                |

### 65. Essential architecture formulas

| Formula                           | Application                             |
| --------------------------------- | --------------------------------------- |
| $T_{\text{request}} \approx \sum T_i$ | Serial latency decomposition |
| $N / NDV$ | Uniform equality cardinality model |
| $N!$ | Left-deep relation permutations |
| $C_{N-1} N!$ | Ordered labeled binary join trees |
| $N \times RowWidth$ | Raw intermediate volume |
| $N \times CPUCostPerRow$ | Modeled row-processing cost |
| $\lceil N / RowsPerPage \rceil$ | Modeled page population |
| $\lceil N / BatchSize \rceil$ | Batch processing invocations |
| $ActualRows / EstimatedRows$ | Cardinality direction and amplification |
| $\lambda(1-r)C$ | Compilation CPU demand |
| $\lambda E$ | Execution CPU demand |

In the last two formulas, $\lambda$ is request frequency, $r$ is plan-reuse fraction, and $C$ and $E$ are CPU seconds per compilation and execution respectively.

These are explanatory models rather than exact vendor cost formulas.

## Part XVI — References and lesson summary

### 66. Official documentation and source-code references

#### SQL Server 2022/2025

| Resource                      | Reference                                                                                                                                                                         |
| ----------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Query processing architecture | [Microsoft Learn — SQL Server 2025](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?view=sql-server-ver17) |
| Execution plan operators      | [Showplan operator reference](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference)                |
| Task architecture             | [sys.dm_os_tasks](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-tasks-transact-sql)                 |
| Scheduling                    | [sys.dm_os_schedulers](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-schedulers-transact-sql)       |
| Intelligent query processing  | [IQP documentation](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing)                                   |

#### PostgreSQL 18

| Resource          | Reference                                                                                                                       |
| ----------------- | ------------------------------------------------------------------------------------------------------------------------------- |
| Architecture      | [Overview of PostgreSQL internals](https://www.postgresql.org/docs/18/overview.html)                     |
| Query lifecycle   | [The path of a query](https://www.postgresql.org/docs/18/query-path.html)                                |
| Protocol          | [Frontend/backend message flow](https://www.postgresql.org/docs/18/protocol-flow.html)                   |
| Execution plans   | [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html)                                   |
| Source repository | [PostgreSQL REL_18_STABLE](https://github.com/postgres/postgres/tree/REL_18_STABLE)                      |
| Query entry point | [postgres.c](https://github.com/postgres/postgres/blob/REL_18_STABLE/src/backend/tcop/postgres.c)        |
| Optimizer design  | [Optimizer README](https://github.com/postgres/postgres/blob/REL_18_STABLE/src/backend/optimizer/README) |

#### MySQL 8.4 LTS

| Resource                      | Reference                                                                                                            |
| ----------------------------- | -------------------------------------------------------------------------------------------------------------------- |
| Reference manual              | [MySQL 8.4 documentation](https://dev.mysql.com/doc/refman/8.4/en/)                           |
| Execution plans               | [EXPLAIN documentation](https://dev.mysql.com/doc/refman/8.4/en/explain.html)                 |
| Source repository             | [MySQL Server 8.4](https://github.com/mysql/mysql-server/tree/8.4)                            |
| Command processing            | [sql_parse.cc](https://github.com/mysql/mysql-server/blob/8.4/sql/sql_parse.cc)               |
| Iterator implementation       | [row_iterator.h](https://github.com/mysql/mysql-server/blob/8.4/sql/iterators/row_iterator.h) |
| Storage-engine implementation | [InnoDB source directory](https://github.com/mysql/mysql-server/tree/8.4/storage/innobase)    |

### 67. MiniDB implementation progress

#### MiniDB v0.1 — SQL Frontend and Executor

Components implemented and verified in Lesson 21:

| Component | Status |
| --- | --- |
| Lexer and tokenizer | Implemented |
| Recursive-descent parser | Implemented |
| Abstract syntax tree | Implemented |
| Table and column catalog | Implemented |
| Semantic binding | Implemented |
| Logical plan generation | Implemented |
| Cost-based access selection | Implemented |
| In-memory table storage | Implemented |
| Equality index | Implemented |
| Physical iterator operators | Implemented |
| EXPLAIN instrumentation | Implemented |
| Software correctness tests | 9 tests, all passing |

Next implementation milestone: **binary row serialization and slotted-page storage** (Lesson 22).

#### Current implementation limitations

MiniDB v0.1 does not yet implement:

- Persistent disk storage.
- Physical pages and page allocation.
- B-tree indexes.
- SQL joins and aggregation.
- SQL DDL or DML parsing.
- Primary and foreign-key constraints.
- Full SQL expression semantics.
- Transaction isolation and concurrency.
- Plan caching and dependency invalidation.
- Crash recovery.

These limitations are intentional because the remaining Phase 02 lessons progressively introduce those components.

The source-code investigations in this lesson are condensed navigation guides rather than exhaustive debugger-verified call traces. No live commercial-database benchmarks were performed for this note; the MiniDB reference implementation and its nine correctness tests were executed locally to verify the illustrative outputs.

### 68. Lesson 21 — Final engineering summary

The complete query lifecycle is:

1. **SQL submission** — application, connection and protocol
2. **Lexical analysis** — characters become tokens
3. **Parsing** — tokens become an abstract syntax tree
4. **Semantic binding** — identifiers, metadata and types are resolved
5. **Query rewriting** — equivalent logical expressions are constructed
6. **Cost-based optimization** — alternative access paths and operators are evaluated
7. **Physical planning** — an executable operator tree is selected
8. **Execution** — operators produce and consume rows or batches
9. **Storage and transactions** — pages, visibility, locking and logging are managed
10. **Result delivery** — results are encoded and returned to the client

The key transition from Phase 01 to Phase 02 is that execution plans are no longer mysterious output generated by the database.

You can now understand them as data structures constructed by a compiler, selected by an optimizer and executed by a tree of physical operators interacting with storage and transaction subsystems.

This provides the foundation for understanding physical database internals.
