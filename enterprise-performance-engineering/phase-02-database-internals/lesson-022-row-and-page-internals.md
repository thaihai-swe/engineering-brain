# **Lesson 21 — Advanced Database Internals Engineering**

## **Database Engine Architecture, Source Code & Complete Query Lifecycle**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

Current learning phase

## **Phase 02 — Advanced Database Internals Engineering**

Lesson 21

Master curriculum progress

**20 / 104 lessons covered**

Database platforms

SQL Server 2022 / 2025

PostgreSQL 18

MySQL 8.4 LTS

Implementation languages

Python 3

C# / .NET

C and C++ source investigation

Phase capstone project

**Build a mini relational database engine — Lessons 21–32**

# **Part I — Fundamental theory**

## **1. From understanding execution plans to implementing database engines**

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

## **1.1 Phase 02 learning roadmap**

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

## **1.2 Lesson 21 learning objectives**

By the end of this lesson, you should understand the complete journey of a SQL statement from application submission to result delivery, including parsing, binding, rewriting, optimization, physical execution, storage access and transaction integration.

You should also understand how execution-plan operators map to internal engine components and be able to navigate the relevant PostgreSQL and MySQL source-code directories.

# **2. What is a database engine?**

A relational database engine is a coordinated collection of subsystems responsible for executing declarative data operations while maintaining defined correctness, concurrency, durability and performance guarantees.

A SQL statement is declarative:

```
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

# **3. Complete relational database engine architecture**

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

## **3.1 Control path versus data path**

One of the most important architectural distinctions is between the control path and the data path.

**Control path**

Determines what work should happen

**Data path**

Performs and returns actual data work

The optimizer primarily constructs the control structure. The executor uses that structure to process actual data.

A query may spend substantial time in either path.

For example:

```
Query A:
    Compilation: 500 ms
    Execution:     2 ms

Query B:
    Compilation:  10 ms
    Execution: 5,000 ms
```

Query A requires compilation-related investigation. Query B requires execution-related investigation.

They should not be optimized using the same methodology.

# **4. Complete SQL query lifecycle**

We will use a query from the established six-table capstone schema throughout this lesson.

```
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

## **4.1 End-to-end processing sequence**

Buffer ManagerStorage EngineExecutorOptimizerSQL FrontendProtocol LayerApplicationBuffer ManagerStorage EngineExecutorOptimizerSQL FrontendProtocol LayerApplication#chatgpt-mermaid-\_r_35g\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_35g\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_35g\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_35g\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_35g\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_35g\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_35g\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_35g\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_35g\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_35g\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_35g\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_35g\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_35g\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_35g\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_35g\_ p{margin:0;}#chatgpt-mermaid-\_r_35g\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_35g\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_35g\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_35g\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_35g\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_35g\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_35g\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_35g\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_35g\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_35g\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_35g\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_35g\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_35g\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_35g\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_35g\_ .labelText,#chatgpt-mermaid-\_r_35g\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_35g\_ .loopText,#chatgpt-mermaid-\_r_35g\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_35g\_ .sectionTitle,#chatgpt-mermaid-\_r_35g\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_35g\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_35g\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_35g\_ .noteText,#chatgpt-mermaid-\_r_35g\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_35g\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_35g\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_35g\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_35g\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_35g\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_35g\_ .actor-man circle,#chatgpt-mermaid-\_r_35g\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_35g\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_35g\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_35g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_35g\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_35g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_35g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_35g\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_35g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_35g\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Submit SQL and parametersProcess statementTokenize and parseBind names and typesRewrite logical queryBound logical representationEstimate cardinalitiesCompare physical alternativesSelected physical planOpen access pathRequest pagesCached or loaded pagesVisible qualifying rowsFilter and projectResult rowsResult stream

This diagram shows a conceptual sequence for a new statement that needs optimization. A reusable prepared or cached plan can bypass portions of compilation.

## **4.2 Intermediate representation at each stage**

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

# **5. Connection, session, request, task and worker architecture**

These concepts are frequently confused.

## **5.1 Definitions**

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

## **5.2 Cross-engine process architecture**

**SQL Server — task and worker scheduling**

**PostgreSQL — process-oriented architecture**

**MySQL — thread-oriented architecture**

Simplified default architectural models. Parallel workers, background tasks, thread-pool configurations and other specialized execution modes are omitted.

### **Architectural comparison**

| Property                  | SQL Server        | PostgreSQL                    | MySQL                                                   |
| ------------------------- | ----------------- | ----------------------------- | ------------------------------------------------------- |
| Main architecture         | Multithreaded     | Multiprocess                  | Multithreaded                                           |
| Client execution          | Tasks and workers | Backend process               | Usually connection-associated thread                    |
| Shared memory             | Engine-managed    | Shared-memory structures      | Shared process address space                            |
| Parallel query processing | Parallel workers  | Additional worker processes   | Limited general-purpose InnoDB parallel query execution |
| Scheduling                | SQLOS and OS      | Primarily OS                  | Primarily OS                                            |
| Session memory            | Engine-managed    | Backend-local memory contexts | Thread/session-associated memory                        |

An excessive connection count affects each engine differently. PostgreSQL can incur substantial backend-process memory consumption. SQL Server can experience worker starvation. MySQL can experience thread scheduling and session-memory pressure.

# **6. Database network protocols**

Before SQL reaches the parser, it must pass through the database communication protocol.

| Engine     | Protocol                     | Parameter notation example |
| ---------- | ---------------------------- | -------------------------- |
| SQL Server | TDS                          | `@user_id`                 |
| PostgreSQL | Frontend/Backend protocol    | `$1`                       |
| MySQL      | MySQL client/server protocol | `?`                        |

A typical physical connection involves TCP establishment, optional TLS negotiation, authentication and session initialization.

Connection pooling avoids repeating much of this work for every application operation.

## **6.1 PostgreSQL simple versus extended query protocol**

PostgreSQL distinguishes between submitting a complete SQL statement and executing a prepared statement using separate protocol operations.

Simplified extended-query protocol exchange. Clients can pipeline messages rather than waiting after each individual step.

The PostgreSQL extended protocol separates Parse, Bind and Execute operations. Bind creates a portal associated with parameter values, while Execute runs the portal.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



**Important:** Protocol-level Bind is not identical to compiler-level binding.

- Compiler binding resolves SQL identifiers and types.
- Protocol Bind associates values with prepared-statement parameters and creates execution context.

Both mechanisms matter when investigating query compilation and parameter-sensitive behavior.

## **6.2 C# application example**

Using `Microsoft.Data.SqlClient`:

```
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

# **Part II — Mathematical foundations**

# **7. Query lifecycle performance model**

A serial request's end-to-end latency can be approximated as:

\\[ T\_{request}= T\_{pool} +T\_{network} +T\_{compile} +T\_{execute} +T\_{transfer} +T\_{client} \\]

Real systems can overlap some of these operations, so the formula is a simplified additive model.

Consider the following example.

Illustrative request latency

# **240 ms**

Connection-pool wait

80 ms

Network and protocol

20 ms

Compilation

30 ms

Database execution

70 ms

Result transfer

30 ms

Client processing

10 ms

Database execution represents:

\\[ 70/240\times100=29.17\\% \\]

Even if database execution became instantaneous, the request would still require approximately 170 ms under this model.

## **7.1 Interactive compilation and execution calculator**

Compilation CPU time

**20 ms**

Execution CPU time

**5 ms**

Requests per second

**1,000**

Plan reuse rate

**95%**

Compilation CPU demand

# **1.00**

CPU-seconds/second

Execution CPU demand

# **5.00**

CPU-seconds/second

Total modeled CPU cores

# **6.00**

Compilation share

# **16.7%**

Assumes the specified compilation and execution values are CPU time, not elapsed time. Excludes additional system overhead.Reset example

At 1,000 queries per second, each consuming 20 ms compilation CPU and 5 ms execution CPU:

Without reuse:

\\[ CPU=1000(0.020+0.005)=25 \\]

The workload demands approximately 25 CPU cores' worth of processing capacity.

With 95% plan reuse:

\\[ CPU=1000(0.05)(0.020)+1000(0.005) \\]

\\[ CPU=1+5=6 \\]

The modeled CPU demand falls from 25 to six cores.

This explains why inefficient plan reuse can be a major production problem even when individual execution plans are efficient.

# **Part III — SQL frontend internals**

# **8. Lexical analysis: SQL text to tokens**

The lexer is responsible for recognizing meaningful lexical units in a SQL statement.

Input:

```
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

## **8.1 Lexer state transitions**

Conceptual lexical-analysis state machine. Real SQL lexers support substantially more token types and lexical rules.

Lexical analysis must handle string escapes, quoted identifiers, comments, operators, numeric literals, reserved words and dialect-specific syntax.

## **8.2 Complexity**

For a deterministic scanner consuming \\(N\\) characters:

\\[ T\_{lexer}=O(N) \\]

The token storage requirement is generally proportional to the number of generated tokens.

\\[ M\_{lexer}=O(K) \\]

Where \\(K\\) is the token count, excluding the original input and representation-specific overhead.

Parsing and optimization are different computational problems. A short query can be syntactically inexpensive but computationally expensive to optimize because of its join search space.

# **9. SQL parsing and abstract syntax trees**

The parser determines whether the token stream conforms to the SQL grammar and creates a hierarchical representation.

## **9.1 SQL grammar**

A deliberately simplified grammar:

```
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

## **9.2 AST structure**

For our query:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';
```

Figure 21.2 — Simplified abstract syntax tree before semantic binding.

The AST preserves the logical structure of the statement. It is not yet an executable physical plan.

## **9.3 Syntax versus semantic errors**

Syntax error:

```
SELECT FROM orders WHERE = 10001;
```

Semantic error:

```
SELECT nonexistent_column
FROM orders;
```

The second statement can be grammatically valid even though its column reference is invalid.

A useful compiler architecture separates these error classes.

# **10. Semantic analysis and binding**

The binder transforms symbolic identifiers into resolved database-object references.

Consider:

```
SELECT o.total_amount
FROM orders AS o
WHERE o.user_id = 10001;
```

Before binding:

```
ColumnReference
    qualifier: o
    name: total_amount
```

After conceptual binding:

```
BoundColumn
    relation_id: 100
    column_id: 4
    data_type: DECIMAL(19,4)
    nullable: false
```

The numeric identifiers above are illustrative.

## **10.1 Binder responsibilities**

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

## **10.2 Ambiguous identifiers**

```
SELECT user_id
FROM users u
JOIN orders o
    ON u.user_id = o.user_id;
```

Both relations expose `user_id`.

The reference must be disambiguated:

```
SELECT u.user_id
FROM users u
JOIN orders o
    ON u.user_id = o.user_id;
```

The binder cannot simply choose a matching column arbitrarily.

## **10.3 Type resolution and index performance**

Suppose an indexed identifier column has a character type:

```
CREATE TABLE payments (
    payment_id BIGINT PRIMARY KEY,
    reference_code VARCHAR(30) NOT NULL
);

CREATE INDEX ix_payment_reference
ON payments(reference_code);
```

A problematic SQL Server parameter:

```
DECLARE @reference_code NVARCHAR(30) = N'PAY-001';

SELECT payment_id
FROM payments
WHERE reference_code = @reference_code;
```

Depending on data types, collation and optimizer behavior, an implicit conversion can interfere with efficient index access.

A better-aligned parameter:

```
DECLARE @reference_code VARCHAR(30) = 'PAY-001';

SELECT payment_id
FROM payments
WHERE reference_code = @reference_code;
```

The root cause may originate in type binding rather than index design.

Always inspect the actual plan for conversion expressions and warnings before concluding that a conversion prevented a seek.

# **11. System catalogs and metadata management**

The optimizer and executor depend on metadata about relations, columns, constraints, indexes, functions and statistics.

### **Cross-engine catalog mapping**

| Metadata    | SQL Server                              | PostgreSQL                 | MySQL                                  |
| ----------- | --------------------------------------- | -------------------------- | -------------------------------------- |
| Tables      | `sys.tables`                            | `pg_class`                 | `information_schema.tables`            |
| Columns     | `sys.columns`                           | `pg_attribute`             | `information_schema.columns`           |
| Indexes     | `sys.indexes`                           | `pg_index`                 | `information_schema.statistics`        |
| Data types  | `sys.types`                             | `pg_type`                  | Column metadata                        |
| Constraints | `sys.key_constraints` and related views | `pg_constraint`            | `information_schema.table_constraints` |
| Statistics  | `sys.stats`                             | `pg_statistic`, `pg_stats` | Index statistics and column histograms |

## **11.1 SQL Server metadata inspection**

```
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

## **11.2 PostgreSQL metadata inspection**

```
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

## **11.3 MySQL metadata inspection**

```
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

# **Part IV — Logical planning and query optimization**

# **12. Relational algebra**

Relational algebra provides a mathematical representation of relational operations.

| Symbol        | Operation                     | SQL equivalent |
| ------------- | ----------------------------- | -------------- |
| \\(\sigma\\)  | Selection                     | WHERE          |
| \\(\pi\\)     | Projection                    | SELECT columns |
| \\(\bowtie\\) | Join                          | JOIN           |
| \\(\gamma\\)  | Grouping and aggregation      | GROUP BY       |
| \\(\cup\\)    | Union                         | UNION          |
| \\(\delta\\)  | Duplicate elimination         | DISTINCT       |
| \\(\tau\\)    | Ordering, in extended algebra | ORDER BY       |

SQL normally operates with bag semantics, NULL values and three-valued logic. Classical relational algebra alone does not capture every SQL semantic rule.

## **12.1 SQL to relational algebra**

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';
```

Logical representation:

\\[ \pi\_{order\\\_id,total\\\_amount} \left( \sigma\_{user\\\_id=10001\land status='completed'} (orders) \right) \\]

Logical tree:

```
Projection(order_id, total_amount)
└── Selection(user_id = 10001
              AND status = 'completed')
    └── Relation(orders)
```

This tree describes relational operations, not storage-access algorithms.

# **13. Query rewriting**

Query rewriting transforms a logical expression into a semantically equivalent representation.

## **13.1 Predicate pushdown**

Original logical query:

```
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

\\[ \sigma\_{p(R)}(R\bowtie S) = \sigma_p(R)\bowtie S \\]

This transformation cannot be transferred blindly to outer joins.

### **Outer-join counterexample**

```
SELECT u.user_id, o.order_id
FROM users u
LEFT JOIN orders o
    ON u.user_id = o.user_id
WHERE o.status = 'completed';
```

Moving the predicate into `ON` changes the result:

```
SELECT u.user_id, o.order_id
FROM users u
LEFT JOIN orders o
    ON u.user_id = o.user_id
   AND o.status = 'completed';
```

The second query preserves users without qualifying orders. The first does not.

An optimizer transformation is valid only when it preserves the required semantics.

## **13.2 Projection pushdown**

Suppose an intermediate relation contains 20 million rows.

Before projection pushdown:

```
Row width: 200 bytes
```

After projection pushdown:

```
Row width: 40 bytes
```

Raw intermediate payload:

\\[ 20,000,000\times200=4,000,000,000 \\]

After:

\\[ 20,000,000\times40=800,000,000 \\]

A fivefold reduction in modeled data volume.

This can reduce hash memory, sorting memory, CPU cache pressure and distributed network movement.

It does not necessarily reduce base-table page reads by fivefold.

# **14. Logical plans versus physical plans**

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

# **15. Cascades-style optimizer architecture**

Cascades-style optimization is an important architecture for understanding transformation-based query optimization.

It uses representations of logically equivalent expressions, transformation rules, implementation rules, physical-property requirements and cost-based search.

SQL Server is commonly described in terms of this optimizer lineage. Its full proprietary implementation and current internal function-level behavior are not publicly available.

PostgreSQL and MySQL have their own optimizer architectures. We should not assume that they implement the same memo mechanism.

## **15.1 Memo structures**

Suppose a query joins three tables:

```
SELECT *
FROM users u
JOIN orders o ON o.user_id = u.user_id
JOIN order_items i ON i.order_id = o.order_id;
```

Possible logical alternatives include:

\\[ (U\bowtie O)\bowtie I \\]

\\[ U\bowtie(O\bowtie I) \\]

A memo can represent equivalent subexpressions without independently duplicating every possible tree.

Conceptual memo representation, not an extracted SQL Server internal memo.

## **15.2 Transformation and implementation rules**

Transformation rule:

```
Join(A, B)
    → Join(B, A)
```

Implementation rule:

```
LogicalInnerJoin(A, B)
    → PhysicalHashJoin(A, B)
    → PhysicalNestedLoop(A, B)
    → PhysicalMergeJoin(A, B)
```

These transformations have preconditions. Outer joins, correlations, ordering requirements and volatile expressions can restrict legal alternatives.

## **15.3 Required physical properties**

An optimizer must consider more than total cost.

Suppose a parent operator requires sorted input.

| Candidate        | Cost | Output ordering    |
| ---------------- | ---- | ------------------ |
| Hash Join        | 100  | No useful ordering |
| Merge Join       | 120  | Required ordering  |
| Hash Join + Sort | 180  | Required ordering  |

Although Hash Join has the lowest standalone cost, Merge Join has the lowest cost when the required output property is considered.

This is why optimizer search cannot be reduced to independently selecting the cheapest operator at every node.

# **16. Join enumeration and search complexity**

For \\(N\\) relations, the number of possible left-deep relation permutations, before eliminating equivalent or illegal arrangements, is:

\\[ N! \\]

The number of ordered full binary tree shapes with \\(N\\) leaves is the Catalan number:

\\[ C\_{N-1}= \frac{1}{N} \binom{2N-2}{N-1} \\]

Combining labeled relation permutations and tree shapes gives a conceptual upper enumeration space:

\\[ N!\times C\_{N-1} \\]

| Relations | Left-deep permutations | Ordered labeled binary trees |
| --------- | ---------------------- | ---------------------------- |
| 3         | 6                      | 12                           |
| 4         | 24                     | 120                          |
| 5         | 120                    | 1,680                        |
| 6         | 720                    | 30,240                       |
| 8         | 40,320                 | 17,297,280                   |
| 10        | 3,628,800              | 17,643,225,600               |

These counts are mathematical search-space illustrations. Actual optimizers eliminate redundant arrangements, restrict illegal joins and use pruning strategies.

### **Interactive join search-space calculator**

Number of joined relations

## **6**

Left-deep permutations

# **720**

Ordered labeled binary-tree possibilities

# **30,240**

2

3

4

5

6

Logarithmic bar scale. Physical join algorithms and access alternatives can further increase optimization complexity.

This combinatorial explosion explains the need for dynamic programming, search budgets, branch-and-bound techniques, pruning and heuristic optimization.

# **17. Cost model implementation fundamentals**

The optimizer needs an approximate way to compare access paths without executing every candidate.

A simplified cost model:

\\[ Cost= C\_{IO}\times Pages +C\_{CPU}\times Rows +C\_{memory} +C\_{network} \\]

Actual engine cost models are more sophisticated and use engine-specific units.

## **17.1 Full table scan**

Assume:

```
Table rows:                 50,000,000
Average rows per page:             60
Modeled sequential page cost:       1
Modeled CPU cost per row:       0.001
```

Estimated pages:

\\[ \left\lceil\frac{50,000,000}{60}\right\rceil =833,334 \\]

Modeled scan cost:

\\[ 833,334+50,000,000(0.001) =883,334 \\]

## **17.2 Index access**

Assume:

```
B-tree traversal:             4 pages
Estimated matching rows:           10
Modeled random page cost:           4
```

Simplified lookup cost:

\\[ 4(4)+10(4)+10(0.001)=56.01 \\]

An index access path is much less expensive in this example.

But if millions of rows qualify, repeated base-table lookups may exceed scan cost.

### **Interactive scan versus index crossover**

Estimated matching rows

**10,000**

Random page cost

**4**

Model a covering index

Table scan cost

# **883,334**

Index access cost

# **40,026**

Table scanIndex access

**Modeled choice: Index access**

Educational cost model only. Real estimates account for caching, page correlation, index width, clustering, prefetching and other properties.

This explains a fundamental lesson from Phase 01:

**An Index Seek is not intrinsically better than a Table Scan.**

The physical choice depends on the expected work.

# **Part V — Query execution engine internals**

# **18. The Volcano iterator model**

A traditional iterator-oriented execution engine represents operators as components exposing operations conceptually similar to:

```
Open()
Next()
Close()
```

- `Open()` initializes execution state.
- `Next()` produces another row or signals end of input.
- `Close()` releases execution resources.

The names and implementation details vary between engines.

## **18.1 Pull-based execution**

Consider:

```
Limit(2)
└── Project(order_id, total_amount)
    └── Filter(status = 'completed')
        └── TableScan(orders)
```

The parent requests a row from its child. The child may request additional rows from its own children until it can produce an output.

The Filter may consume several input rows before returning one matching row.

## **18.2 Execution trace**

Input:

| order_id | status    | total_amount |
| -------- | --------- | ------------ |
| 1        | pending   | 100          |
| 2        | completed | 200          |
| 3        | cancelled | 300          |
| 4        | completed | 400          |
| 5        | completed | 500          |

Query:

```
SELECT order_id, total_amount
FROM orders
WHERE status = 'completed'
LIMIT 2;
```

Interactive execution simulation:

#### **Iterator execution simulator**

Ready

1

Order 1

pending

$100

Unread

2

Order 2

completed

$200

Unread

3

Order 3

cancelled

$300

Unread

4

Order 4

completed

$400

Unread

5

Order 5

completed

$500

Unread

Rows examined

# **0**

Rows returned

# **0**

Read next input rowReset

The fifth row does not need to be examined once two qualifying rows have been produced.

This is the implementation-level explanation of early termination and row goals.

Without an `ORDER BY`, the identity and ordering of the returned rows are not guaranteed by SQL.

# **19. Streaming and blocking operators**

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

## **19.1 Pipeline breakers**

Pipeline breakers introduce buffering, startup latency and potential memory pressure.

For a query requiring a complete sort, first-row latency may be close to total execution latency.

An ordered index can sometimes eliminate the pipeline breaker entirely.

# **20. Pull-based versus push-based execution**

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

## **20.1 C# pull-based execution**

```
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

```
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

# **21. Row-oriented versus vectorized execution**

Traditional row-oriented processing passes individual rows through operators.

Vectorized or batch processing groups multiple values or rows into a single processing unit.

#### **Row-oriented processing**

#### **Batch-oriented processing**

Batch processing can amortize dispatch overhead and improve data locality. Vectorized execution and SIMD are related but not identical concepts.

## **21.1 Mathematical illustration**

Assume:

```
Input rows: 10,000,000
Batch size: 1,024
Modeled dispatch overhead: 20 ns per call
```

Row-at-a-time dispatch calls:

\\[ 10,000,000 \\]

Batch dispatch calls:

\\[ \left\lceil10,000,000/1024\right\rceil =9,766 \\]

Modeled row dispatch overhead:

\\[ 10,000,000\times20ns=200ms \\]

Modeled batch dispatch overhead:

\\[ 9,766\times20ns=0.19532ms \\]

The calculation isolates dispatch overhead. Actual batch execution still performs predicate evaluation, memory access and result production.

## **21.2 Cross-engine execution modes**

| Engine        | General execution architecture                                                         |
| ------------- | -------------------------------------------------------------------------------------- |
| SQL Server    | Row mode and supported batch-mode execution                                            |
| PostgreSQL 18 | Primarily tuple-oriented native executor with specialized and parallel execution paths |
| MySQL 8.4     | Iterator-oriented execution, with specialized storage and access operations            |

SQL Server documents both row-mode and batch-mode query processing. Batch mode is not restricted to queries that necessarily use columnstore indexes in supported configurations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Do not assume that native PostgreSQL or ordinary MySQL/InnoDB provides an equivalent general-purpose SQL Server batch-mode execution architecture.

# **Part VI — Storage and transaction integration**

# **22. Storage engine interfaces**

The query executor should not need to understand every physical page-format detail.

Instead, it uses access methods or storage interfaces.

Conceptual interface:

```
public interface ITableAccess
{
    IEnumerable<Row> Scan();

    IEnumerable<Row> Seek(
        string indexName,
        object key);
}
```

The executor asks for rows. The access method determines how those rows are retrieved.

## **22.1 Storage access flow**

A logical page access can be satisfied from memory. A physical page access requires storage activity.

This distinction explains why an identical execution plan can perform differently under cold-cache and warm-cache conditions.

## **22.2 Cross-engine storage organization**

| Property                      | SQL Server                       | PostgreSQL                     | MySQL/InnoDB                   |
| ----------------------------- | -------------------------------- | ------------------------------ | ------------------------------ |
| Common page size              | 8 KiB                            | Usually 8 KiB                  | Default 16 KiB                 |
| Base-table organization       | Heap or clustered index          | Heap                           | Clustered index                |
| Secondary-index row reference | RID or clustering key            | Heap tuple identifier          | Clustered primary-key value    |
| Buffer architecture           | Buffer pool                      | Shared buffers                 | InnoDB buffer pool             |
| Primary-key organization      | May be clustered or nonclustered | Normally separate unique index | Clustered storage organization |

We will examine the precise binary page and row formats in Lesson 22.

# **23. Transaction manager integration**

The executor cannot simply return every physically stored row.

It must return rows according to transaction visibility and isolation rules.

For example:

```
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

## **23.1 Simplified MVCC visibility model**

Conceptual version history, assuming the reader's snapshot includes T20 but excludes T30. Real visibility rules also account for active and aborted transactions.

A storage interface may encounter row versions that must not be returned to the current transaction.

Consequently, physical rows examined can exceed visible rows returned even in the absence of an ordinary SQL filter.

### **Engine-specific version storage**

| Engine       | Versioning mechanism                                                                             |
| ------------ | ------------------------------------------------------------------------------------------------ |
| SQL Server   | Row versioning under applicable isolation/settings, with version-store placement affected by ADR |
| PostgreSQL   | MVCC tuple versions in heap storage                                                              |
| MySQL/InnoDB | Current clustered record and historical information through undo records                         |

The logical objective is similar, but implementation differs significantly.

We will implement a simplified transaction manager in Lesson 28.

# **24. Locks, latches and synchronization**

Locks and latches solve different problems.

| Property         | Transaction lock                   | Latch / internal synchronization          |
| ---------------- | ---------------------------------- | ----------------------------------------- |
| Primary purpose  | Logical data consistency           | Physical data-structure safety            |
| Typical duration | Transaction or statement dependent | Short critical section                    |
| Example          | Row or key lock                    | Buffer-page latch                         |
| Visibility       | Often exposed in lock diagnostics  | Engine-specific internal wait diagnostics |
| Failure symptom  | Blocking or deadlock               | Contention or synchronization pressure    |

Example:

```
Transaction lock:
    Prevent conflicting account modifications.

Page latch:
    Prevent concurrent unsafe changes to a B-tree page.
```

A query may encounter latch contention even though no transaction is blocking its logical row access.

SQL Server's `LCK_M_*` and `PAGELATCH_*` wait families illustrate this distinction.

Detailed lock-manager and latch implementations will be covered in Lesson 29.

# **25. Transaction logging integration**

Consider a modifying statement:

```
UPDATE orders
SET status = 'completed'
WHERE order_id = 10001;
```

Conceptual processing:

\#chatgpt-mermaid-\_r_3em\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3em\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3em\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3em\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3em\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3em\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3em\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3em\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3em\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3em\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3em\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3em\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3em\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3em\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3em\_ p{margin:0;}#chatgpt-mermaid-\_r_3em\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3em\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3em\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3em\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3em\_ .label text,#chatgpt-mermaid-\_r_3em\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3em\_ .node rect,#chatgpt-mermaid-\_r_3em\_ .node circle,#chatgpt-mermaid-\_r_3em\_ .node ellipse,#chatgpt-mermaid-\_r_3em\_ .node polygon,#chatgpt-mermaid-\_r_3em\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3em\_ .rough-node .label text,#chatgpt-mermaid-\_r_3em\_ .node .label text,#chatgpt-mermaid-\_r_3em\_ .image-shape .label,#chatgpt-mermaid-\_r_3em\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3em\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3em\_ .rough-node .label,#chatgpt-mermaid-\_r_3em\_ .node .label,#chatgpt-mermaid-\_r_3em\_ .image-shape .label,#chatgpt-mermaid-\_r_3em\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3em\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3em\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3em\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3em\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3em\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3em\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3em\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3em\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3em\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3em\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3em\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3em\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3em\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3em\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3em\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3em\_ .icon-shape,#chatgpt-mermaid-\_r_3em\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3em\_ .icon-shape p,#chatgpt-mermaid-\_r_3em\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3em\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3em\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3em\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3em\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3em\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3em\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3em\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3em\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3em\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3em\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3em\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3em\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3em\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3em\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3em\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3em\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3em\_ .node rect,#chatgpt-mermaid-\_r_3em\_ .node circle,#chatgpt-mermaid-\_r_3em\_ .node ellipse,#chatgpt-mermaid-\_r_3em\_ .node polygon,#chatgpt-mermaid-\_r_3em\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3em\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3em\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3em\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3em\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3em\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}UPDATE statementParse and bindOptimize access pathLocate target rowAcquire requiredconcurrency protectionGenerate log and rowchangesModify buffered data pageCommit processingDurability requirementssatisfiedReturn successful commitPage flushed later

For logged durable operations, write-ahead logging requires the relevant log information to be made durable before the corresponding modified data pages are allowed to reach durable storage.

A synchronously durable commit additionally requires the relevant commit-log information to be durable before successful commit acknowledgment.

| Engine       | Relevant mechanism                                                  |
| ------------ | ------------------------------------------------------------------- |
| SQL Server   | Transaction log                                                     |
| PostgreSQL   | WAL                                                                 |
| MySQL/InnoDB | Redo and undo logging, plus binary-log coordination when applicable |

The precise ordering of internal log-record construction, page modification, flushing and commit coordination varies by engine.

Detailed recovery algorithms will be covered in Lesson 30.

# **Part VII — Cross-engine architecture and source-code investigation**

# **26. SQL Server 2022/2025 architecture**

SQL Server source code is proprietary. Therefore, our investigation is based on documented architecture, observable execution plans, supported DMVs, documented interfaces and runtime behavior.

We should not invent private C++ class names or internal function call sequences.

## **26.1 Major architectural components**

Conceptual SQL Server architecture based on documented subsystem responsibilities.

Microsoft's query processing architecture guide describes the interaction between query processing, access-plan selection, storage access and execution-plan reuse.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **26.2 Execution plan mapping**

Illustrative query:

```
SELECT order_id, total_amount
FROM dbo.orders
WHERE user_id = 10001
  AND status = 'completed';
```

Illustrative plan:

```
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

## **26.3 SQL Server runtime inspection**

Inspect active tasks:

```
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

```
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

```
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

# **27. PostgreSQL 18 architecture and source code**

PostgreSQL provides publicly accessible C source code.

This allows us to investigate actual implementation structures rather than relying exclusively on conceptual models.

## **27.1 Source-code organization**

```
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

The PostgreSQL 18 internals documentation provides the high-level query-processing stages, including parsing, rewriting, planning and execution.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL+1



## **27.2 Obtain the PostgreSQL 18 source**

```
git clone \
  --depth 1 \
  --branch REL_18_STABLE \
  https://github.com/postgres/postgres.git \
  postgres18

cd postgres18

git rev-parse HEAD
```

Record the commit hash when performing source investigations. A stable maintenance branch can change over time.

## **27.3 Query entry point**

Primary source file:

```
src/backend/tcop/postgres.c
```

Inspect:

```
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

The PostgreSQL 18 branch provides the actual source for tracing these paths.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub



## **27.4 Conceptual PostgreSQL query call flow**

```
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

## **27.5 PostgreSQL parser implementation**

Relevant files:

```
src/backend/parser/scan.l
src/backend/parser/gram.y
src/backend/parser/analyze.c
```

Inspect:

```
rg -n \
  'raw_parser|parse_analyze_fixedparams|transformSelectStmt' \
  src/backend/parser
```

The scanner specification defines lexical rules. The grammar defines valid SQL structures. Parse analysis resolves and transforms the raw syntax representation.

The interesting distinction is between the raw parse tree and the analyzed `Query` representation.

## **27.6 PostgreSQL planner implementation**

Relevant source areas:

```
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

```
rg -n \
  'standard_planner|subquery_planner|grouping_planner' \
  src/backend/optimizer/plan/planner.c
```

```
rg -n \
  'cost_seqscan|cost_index|cost_sort' \
  src/backend/optimizer/path/costsize.c
```

```
rg -n \
  'add_path|set_cheapest' \
  src/backend/optimizer/util/pathnode.c
```

The planner works with candidate paths representing alternative execution strategies and later converts selected paths into executable plan structures.

The optimizer's own README is particularly valuable for understanding this architecture.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub



### **Simplified PostgreSQL optimizer workflow**

```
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

## **27.7 PostgreSQL executor implementation**

Inspect:

```
rg -n \
  'standard_ExecutorStart|standard_ExecutorRun|ExecutePlan' \
  src/backend/executor/execMain.c
```

```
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

PostgreSQL's executor source exposes the implementation of its query-execution entry points and node lifecycle.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub+1



## **27.8 Example: trace a sequential scan**

Run:

```
rg -n \
  'ExecSeqScan|SeqNext|ExecInitSeqScan' \
  src/backend/executor/nodeSeqscan.c
```

Then follow the table-access interface into:

```
src/include/access/tableam.h
src/backend/access/heap/
```

Continue into buffer management:

```
src/backend/storage/buffer/bufmgr.c
```

The conceptual relationship is:

```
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

# **28. MySQL 8.4 LTS architecture and source code**

MySQL provides publicly accessible C++ source code.

A major architectural characteristic is the separation between the server SQL layer and pluggable storage-engine implementations.

## **28.1 Source-code organization**

```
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

MySQL's developer documentation exposes the server SQL directory and its query-processing modules.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL



## **28.2 Obtain MySQL 8.4 source**

```
git clone \
  --depth 1 \
  --branch 8.4 \
  https://github.com/mysql/mysql-server.git \
  mysql84

cd mysql84

git rev-parse HEAD
```

## **28.3 SQL frontend investigation**

```
rg -n \
  'dispatch_command|mysql_parse|mysql_execute_command' \
  sql/sql_parse.cc
```

Investigate:

```
sql/sql_lex.cc
sql/sql_yacc.yy
sql/parse_tree_nodes.cc
sql/sql_resolver.cc
```

The SQL parser entry and command-dispatch implementation can be examined directly in the MySQL 8.4 source branch.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub



## **28.4 MySQL optimizer**

Explore:

```
rg -n \
  'JOIN::optimize|make_join_plan' \
  sql/sql_optimizer.cc
```

```
rg -n \
  'Query_expression::optimize|ExecuteIteratorQuery' \
  sql
```

MySQL has multiple optimizer components and alternative code paths. The presence of a particular optimizer implementation in source code does not establish that every configuration or query uses it.

When investigating, identify the optimizer path selected by the running version and configuration.

## **28.5 MySQL RowIterator interface**

The MySQL iterator interface is especially useful for understanding execution plans.

Conceptually:

```
class RowIterator
{
public:
    virtual bool Init() = 0;
    virtual int Read() = 0;

    virtual ~RowIterator() = default;
};
```

This is an educational excerpt of the interface concept, not the complete class definition.

In the documented implementation, initialization establishes or resets iterator state, while repeated reads retrieve records until end-of-input or error.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL+1



Inspect the actual source:

```
rg -n \
  'class RowIterator|virtual bool Init|virtual int Read' \
  sql/iterators/row_iterator.h
```

## **28.6 MySQL iterator hierarchy**

Selected iterator types represented conceptually; intermediate inheritance classes are omitted.

### **MySQL timing instrumentation**

MySQL also exposes a `TimingIterator` wrapper that measures underlying iterator calls for runtime analysis.

This creates a direct connection between the implementation and the `EXPLAIN ANALYZE` measurements we studied in Lesson 20.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL



```
rg -n 'TimingIterator' sql
```

An instrumented iterator can count initializations, time operations and capture produced rows.

## **28.7 MySQL storage-engine interface**

The SQL layer interacts with storage engines through handler abstractions.

Explore:

```
rg -n \
  'ha_rnd_next|ha_index_read_map' \
  sql/handler.h sql/handler.cc
```

InnoDB implementation:

```
rg -n \
  'ha_innobase::rnd_next|ha_innobase::index_read' \
  storage/innobase/handler/ha_innodb.cc
```

Conceptual call flow:

```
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

# **29. Complete cross-engine source and architecture mapping**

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

# **Part VIII — Practical implementation**

# **30. Build our mini relational database engine**

## **Project 01 — MiniDB v0.1**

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

## **30.1 MiniDB architecture**

\#chatgpt-mermaid-\_r_3kv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3kv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3kv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3kv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3kv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3kv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3kv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3kv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3kv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3kv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3kv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3kv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3kv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3kv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3kv\_ p{margin:0;}#chatgpt-mermaid-\_r_3kv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3kv\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3kv\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3kv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3kv\_ .label text,#chatgpt-mermaid-\_r_3kv\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3kv\_ .node rect,#chatgpt-mermaid-\_r_3kv\_ .node circle,#chatgpt-mermaid-\_r_3kv\_ .node ellipse,#chatgpt-mermaid-\_r_3kv\_ .node polygon,#chatgpt-mermaid-\_r_3kv\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3kv\_ .rough-node .label text,#chatgpt-mermaid-\_r_3kv\_ .node .label text,#chatgpt-mermaid-\_r_3kv\_ .image-shape .label,#chatgpt-mermaid-\_r_3kv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3kv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3kv\_ .rough-node .label,#chatgpt-mermaid-\_r_3kv\_ .node .label,#chatgpt-mermaid-\_r_3kv\_ .image-shape .label,#chatgpt-mermaid-\_r_3kv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3kv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3kv\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3kv\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3kv\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3kv\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3kv\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3kv\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3kv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3kv\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3kv\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3kv\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3kv\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3kv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3kv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3kv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3kv\_ .icon-shape,#chatgpt-mermaid-\_r_3kv\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3kv\_ .icon-shape p,#chatgpt-mermaid-\_r_3kv\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3kv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3kv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3kv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3kv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3kv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3kv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3kv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3kv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3kv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3kv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3kv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3kv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3kv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3kv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3kv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3kv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3kv\_ .node rect,#chatgpt-mermaid-\_r_3kv\_ .node circle,#chatgpt-mermaid-\_r_3kv\_ .node ellipse,#chatgpt-mermaid-\_r_3kv\_ .node polygon,#chatgpt-mermaid-\_r_3kv\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3kv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3kv\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3kv\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3kv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3kv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL stringLexerParserASTBinderCatalogLogical PlannerOptimizerPhysical PlanIterator ExecutorStorage InterfaceIn-memory TableEquality IndexRows and Runtime Metrics

## **30.2 Project structure**

```
minidb/
├── minidb.py
├── demo.py
├── benchmark.py
├── test_minidb.py
└── README.md
```

For this lesson, the implementation is consolidated into one module to make it easier to study. Subsequent lessons can separate the modules as the engine grows.

Use Python 3.11 or later.

No third-party dependencies are required for the core implementation.

# **31. Implementation — SQL lexer**

Create `minidb.py`.

```
from __future__ import annotationsimport reimport operatorfrom dataclasses import dataclass, fieldfrom decimal import Decimalfrom itertools import islicefrom time import perf_counter_nsfrom typing import Any, Iteratorclass SqlError(Exception):    passclass SqlSyntaxError(SqlError):    passclass SqlBindingError(SqlError):    pass@dataclass(frozen=True)class Token:    kind: str    value: str    position: intKEYWORDS = {    "SELECT",    "FROM",    "WHERE",    "AND",
```

### **Design considerations**

The lexer:

- Preserves token positions for error messages.
- Recognizes keywords case-insensitively.
- Supports escaped SQL string literals using doubled quotes.
- Rejects unsupported characters rather than silently skipping them.
- Adds an explicit EOF token.

Test:

```
from minidb import tokenizesql = """SELECT order_id, total_amountFROM ordersWHERE user_id = 10001;"""for token in tokenize(sql):    print(token)
```

Expected output begins:

```
Token(kind='SELECT', value='SELECT', ...)
Token(kind='IDENT', value='order_id', ...)
Token(kind='COMMA', value=',', ...)
Token(kind='IDENT', value='total_amount', ...)
```

# **32. Implementation — AST and parser**

Append to `minidb.py`:

```
@dataclass(frozen=True)class Comparison:    column: str    op: str    value: Any@dataclass(frozen=True)class SelectStatement:    table: str    columns: tuple[str, ...]    predicates: tuple[Comparison, ...] = ()    limit: int | None = Noneclass Parser:    def __init__(self, tokens: list[Token]):        self.tokens = tokens        self.position = 0    @property    def current(self) -> Token:        return self.tokens[self.position]    def accept(self, kind: str) -> Token | None:        if self.current.kind == kind:            token = self.current            self.position += 1            return token        return None
```

Example:

```
from minidb import parseast = parse("""SELECT order_id, total_amountFROM ordersWHERE user_id = 10001  AND status = 'completed'LIMIT 5;""")print(ast)
```

Expected conceptual output:

```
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

```
SQL text → Token stream → AST
```

# **33. Implementation — Catalog and in-memory storage**

Append:

```
@dataclass(frozen=True)class Column:    name: str    data_type: type    nullable: bool = True@dataclassclass Table:    name: str    columns: tuple[Column, ...]    rows: list[dict[str, Any]] = field(        default_factory=list    )    indexes: dict[        str,        dict[Any, list[int]]    ] = field(default_factory=dict)    @property    def column_map(self) -> dict[str, Column]:        return {            c.name: c            for c in self.columns        }    def insert(self, values: dict[str, Any]):        expected = set(            self.column_map        )        if set(values) != expected:
```

The catalog now contains table metadata, column types, row storage and available indexes.

The in-memory equality index maps:

```
Indexed value → list of row identifiers
```

Example:

```
10001 → [0, 5, 8]
10002 → [1, 4]
10003 → [2, 3, 6, 7]
```

This is suitable for teaching access-path selection. It does not provide ordered traversal or range-search behavior like a B-tree.

# **34. Implementation — Semantic binder**

Append:

```
@dataclass(frozen=True)class BoundQuery:    table: Table    columns: tuple[str, ...]    predicates: tuple[Comparison, ...]    limit: int | Nonedef bind(    statement: SelectStatement,    catalog: Catalog) -> BoundQuery:    table = catalog.get_table(        statement.table    )    metadata = table.column_map    columns = statement.columns    if columns == ("*",):        columns = tuple(            c.name            for c in table.columns        )    for name in columns:        if name not in metadata:            raise SqlBindingError(                f"Unknown column: {name}"            )    predicates = []
```

The binder now distinguishes invalid SQL structure from invalid relation, column and type references.

Unlike a real database, MiniDB does not support complex type precedence, collations, function resolution, aliases, subquery scopes or authorization.

Unsupported syntax and type combinations are deliberately rejected.

# **35. Implementation — Logical planner**

Append:

```
@dataclassclass LogicalNode:    name: str    attributes: dict[str, Any] = field(        default_factory=dict    )    children: list[LogicalNode] = field(        default_factory=list    )def logical_plan(    query: BoundQuery) -> LogicalNode:    root = LogicalNode(        "Relation",        {            "table": query.table.name        }    )    if query.predicates:        root = LogicalNode(            "Selection",            {                "predicates": query.predicates            },            [root]        )    root = LogicalNode(        "Projection",
```

Logical plan output:

```
Limit(count=5)
└── Projection(order_id, total_amount)
    └── Selection(user_id=10001 AND status=completed)
        └── Relation(orders)
```

Notice that no table scan or index access has been selected yet.

# **36. Implementation — Expression evaluation**

Append:

```
OPERATORS = {    "=": operator.eq,    "!=": operator.ne,    "<>": operator.ne,    ">": operator.gt,    "<": operator.lt,    ">=": operator.ge,    "<=": operator.le}def evaluate(    predicate: Comparison,    row: dict[str, Any]) -> bool | None:    left = row[predicate.column]    right = predicate.value    # Ordinary SQL comparisons involving NULL    # produce UNKNOWN, represented here by None.    if left is None or right is None:        return None    function = OPERATORS[        predicate.op    ]    return function(left, right)def matches(    predicates: tuple[Comparison, ...],    row: dict[str, Any]) -> bool:
```

Why does this matter?

In SQL:

```
WHERE rating = NULL
```

does not match NULL ratings through ordinary equality. The comparison yields UNKNOWN.

For this restricted conjunctive grammar, retaining a row only when every comparison is TRUE correctly implements the supported WHERE behavior.

A complete SQL expression engine would need full three-valued logic, including OR, NOT and `IS NULL`.

# **37. Implementation — Physical iterator operators**

Append:

```
@dataclassclass Metrics:    loops: int = 0    rows: int = 0    rows_examined: int = 0    inclusive_ns: int = 0class PhysicalOperator:    def __init__(        self,        name: str,        estimated_rows: float,        children=None    ):        self.name = name        self.estimated_rows = estimated_rows        self.children = children or []        self.metrics = Metrics()    def produce(self) -> Iterator:        raise NotImplementedError    def execute(self) -> Iterator:        self.metrics.loops += 1        iterator = iter(            self.produce()        )        try:
```

### **Timing semantics**

The wrapper measures the time spent requesting rows from the underlying producer.

It does not include the entire interval while the iterator is suspended after yielding a row to its caller.

Because parent calls include time spent in child execution, these measurements are inclusive.

Do not sum all operator durations to obtain overall query latency.

## **37.1 Table Scan**

```
class TableScan(PhysicalOperator):    def __init__(self, table: Table):        super().__init__(            "TableScan",            len(table.rows)        )        self.table = table    def produce(self):        for row in self.table.rows:            self.metrics.rows_examined += 1            yield row
```

## **37.2 Equality Index Scan**

```
class EqualityIndexScan(PhysicalOperator):    def __init__(        self,        table: Table,        column: str,        key: Any,        estimated_rows: float    ):        super().__init__(            f"EqualityIndexScan({column})",            estimated_rows        )        self.table = table        self.column = column        self.key = key    def produce(self):        index = self.table.indexes[            self.column        ]        row_ids = index.get(            self.key,            []        )        for row_id in row_ids:            self.metrics.rows_examined += 1            yield self.table.rows[row_id]
```

## **37.3 Filter**

```
class Filter(PhysicalOperator):    def __init__(        self,        child: PhysicalOperator,        predicates: tuple[Comparison, ...],        estimated_rows: float    ):        super().__init__(            "Filter",            estimated_rows,            [child]        )        self.child = child        self.predicates = predicates    def produce(self):        source = self.child.execute()        try:            for row in source:                self.metrics.rows_examined += 1                if matches(                    self.predicates,                    row                ):                    yield row        finally:            source.close()
```

## **37.4 Projection**

```
class Projection(PhysicalOperator):    def __init__(        self,        child: PhysicalOperator,        columns: tuple[str, ...]    ):        super().__init__(            "Projection",            child.estimated_rows,            [child]        )        self.child = child        self.columns = columns    def produce(self):        source = self.child.execute()        try:            for row in source:                yield tuple(                    row[name]                    for name in self.columns                )        finally:            source.close()
```

Projection produces tuples rather than dictionaries so repeated selected columns can be preserved.

## **37.5 Limit**

```
class Limit(PhysicalOperator):    def __init__(        self,        child: PhysicalOperator,        count: int    ):        super().__init__(            f"Limit({count})",            min(                child.estimated_rows,                count            ),            [child]        )        self.child = child        self.count = count    def produce(self):        if self.count == 0:            return        source = self.child.execute()        try:            yield from islice(                source,                self.count            )        finally:            source.close()
```

Using `islice` prevents an extra upstream fetch after the required row count has already been reached.

Explicit generator closure propagates early termination to child iterators.

# **38. Implementation — Basic cost-based optimizer**

Our optimizer compares a full table scan with eligible equality-index access paths.

It uses a simple uniform-distribution estimate.

\\[ EstimatedMatches=\frac{N}{NDV} \\]

Where NDV is the number of distinct values.

Append:

```
@dataclassclass AccessCandidate:    name: str    cost: float    estimated_rows: float    column: str | None = None    key: Any = None    consumed_predicate: int | None = Noneclass Optimizer:    def __init__(        self,        index_startup_cost: float = 5.0,        index_row_cost: float = 2.0    ):        self.index_startup_cost = (            index_startup_cost        )        self.index_row_cost = (            index_row_cost        )    def candidates(        self,        query: BoundQuery    ) -> list[AccessCandidate]:        table = query.table        total_rows = len(
```

### **Optimization decisions**

The optimizer now performs three meaningful operations:

1. Enumerates eligible access paths.
2. Assigns a modeled cost to each path.
3. Selects the lowest-cost candidate.

It then distinguishes predicates consumed by index access from predicates remaining in a Filter operator.

This is a miniature implementation of the access-predicate versus residual-predicate distinction from Phase 01.

### **Important limitation**

This is a rule-based physical pipeline builder with a basic cost-based access-path selector.

It is not a complete relational optimizer, does not implement a Cascades memo and does not incorporate LIMIT row goals into access-path costing.

Those features will be developed in later lessons.

# **39. Implementation — EXPLAIN and runtime instrumentation**

Append:

```
def explain(    node: PhysicalOperator,    actual: bool = False,    depth: int = 0) -> str:    prefix = "    " * depth    line = (        f"{prefix}{node.name} "        f"(estimated_rows="        f"{node.estimated_rows:.2f}"    )    if actual:        metrics = node.metrics        line += (            f", actual_rows={metrics.rows}"            f", loops={metrics.loops}"            f", rows_examined="            f"{metrics.rows_examined}"            f", inclusive_ms="            f"{metrics.inclusive_ns / 1e6:.4f}"        )    line += ")"    lines = [line]    for child in node.children:        lines.append(            explain(                child,
```

Append the engine facade:

```
class MiniDB:    def __init__(self):        self.catalog = Catalog()        self.optimizer = Optimizer()    def compile(self, sql: str):        start = perf_counter_ns()        tokens = tokenize(sql)        token_end = perf_counter_ns()        ast = Parser(tokens).parse()        parse_end = perf_counter_ns()        bound = bind(            ast,            self.catalog        )        bind_end = perf_counter_ns()        logical = logical_plan(bound)        logical_end = perf_counter_ns()        physical = self.optimizer.optimize(            bound        )        optimize_end = perf_counter_ns()
```

We now have the complete basic query lifecycle:

```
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

# **40. Connect MiniDB to the established six-table schema**

Create `demo.py`.

```
from decimal import Decimalfrom minidb import (    MiniDB,    Table,    Column,    explain)db = MiniDB()schemas = {    "users": (        Column("user_id", int, False),        Column("email", str, False),        Column("country_code", str, False),        Column("tier", str, False),        Column("created_at", str, False),        Column("is_active", bool, False)    ),    "categories": (        Column("category_id", int, False),        Column("name", str, False),        Column("parent_id", int)    ),    "products": (        Column("product_id", int, False),        Column("category_id", int, False),        Column("name", str, False),        Column("price", Decimal, False),        Column("stock", int, False),        Column("is_published", bool, False)
```

The six-table catalog is established, but only `orders` contains demonstration data in this version. Primary keys, foreign keys, SQL DDL, persistence and multi-table joins are not enforced or implemented yet.

We will extend the storage and relational components throughout Phase 02.

# **41. Expected MiniDB execution plans**

Without an index:

```
Limit(5)
    Projection
        Filter
            TableScan
```

With the equality index:

```
Limit(5)
    Projection
        Filter
            EqualityIndexScan(user_id)
```

The candidate still contains a Filter because `status = 'completed'` is not supported by the equality index on `user_id`.

### **Modeled access-path costs**

```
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

# **42. Automated implementation tests**

Create `test_minidb.py`.

```
import unittestfrom decimal import Decimalfrom minidb import (    MiniDB,    Table,    Column,    SqlSyntaxError,    SqlBindingError,    parse)class MiniDBTests(unittest.TestCase):    def setUp(self):        self.db = MiniDB()        self.table = Table(            "orders",            (                Column("order_id", int, False),                Column("user_id", int, False),                Column("status", str),                Column("amount", Decimal, False)            )        )        self.db.catalog.register(            self.table        )        for i in range(1, 101):
```

Run:

```
python -m unittest -v
```

Expected result if all tests pass:

```
Ran 9 tests

OK
```

These are software correctness tests for the implementation, not learning assessments.

The code is presented as a reference implementation with expected behavior. It has not been executed in this response, so actual test results and benchmark measurements remain to be collected.

# **Part IX — Performance analysis**

# **43. Benchmarking MiniDB**

Create `benchmark.py`.

```
from statistics import medianfrom time import perf_counter_nsfrom demo import dbsql = """SELECT order_id, total_amountFROM ordersWHERE user_id = 1000  AND status = 'completed';"""def measure(function, repetitions=30):    samples = []    for _ in range(repetitions):        start = perf_counter_ns()        function()        elapsed = (            perf_counter_ns() - start        ) / 1e6        samples.append(elapsed)    return {        "min_ms": min(samples),        "median_ms": median(samples),        "max_ms": max(samples)    }
```

Importing `demo.py` also executes its demonstration statements. For a larger project, move fixture creation into a separate function and guard demonstration execution with `if __name__ == "__main__":`.

## **43.1 What to investigate**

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

```
def execution_only():    compiled = db.compile(sql)    start = perf_counter_ns()    rows = list(        compiled["physical"].execute()    )    return (        perf_counter_ns() - start    ) / 1e6
```

This function measures physical execution after compilation.

Each call creates a fresh physical tree, avoiding reuse of cumulative operator metrics.

# **44. Compilation versus execution performance**

Consider two hypothetical MiniDB benchmarks.

Full scan

Indexed access

0 ms25 ms50 ms75 ms100 msCompilationExecution

Illustrative values only, not measured MiniDB results.

The optimized query can become compilation-dominated after execution work is reduced sufficiently.

That motivates plan caching.

## **44.1 Conceptual plan-cache architecture**

```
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

```
Immutable reusable plan
         ↓
Fresh per-execution operator state
```

This distinction is central to real database execution-engine design.

# **Part X — Observability and diagnostics**

# **45. SQL Server compilation and execution profiling**

Collect:

```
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

```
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

# **46. PostgreSQL query lifecycle instrumentation**

PostgreSQL exposes debugging settings that can reveal representations at different processing stages.

In an isolated session:

```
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

```
RESET debug_print_parse;
RESET debug_print_rewritten;
RESET debug_print_plan;
RESET debug_pretty_print;
```

These settings can produce extensive logs and potentially expose sensitive data. Do not enable them broadly in a busy production environment.

### **Stage resource statistics**

Where permitted:

```
SET log_statement_stats = off;
SET log_parser_stats = on;
SET log_planner_stats = on;
SET log_executor_stats = on;
```

Run the target query, inspect logs, then restore the original session settings.

For normal query performance investigation:

```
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

PostgreSQL also supports separate logging of extended-protocol Parse, Bind and Execute durations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



# **47. MySQL lifecycle instrumentation**

Inspect optimizer decisions:

```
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

```
EXPLAIN ANALYZE FORMAT=TREE
SELECT
    order_id,
    total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';
```

Investigate available stage instruments:

```
SELECT
    NAME,
    ENABLED,
    TIMED
FROM performance_schema.setup_instruments
WHERE NAME LIKE 'stage/sql/%';
```

When the relevant instrumentation and consumers are enabled:

```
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

# **Part XI — Failure scenarios and optimization engineering**

# **48. Common architecture-level failure scenarios**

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

## **48.1 Architectural diagnostic decision tree**

\#chatgpt-mermaid-\_r_3ss\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ss\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ss\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ss\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3ss\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ss\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ss\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ss\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ss\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ss\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ss\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ss\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ss\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ss\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ss\_ p{margin:0;}#chatgpt-mermaid-\_r_3ss\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ss\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ss\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ss\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3ss\_ .label text,#chatgpt-mermaid-\_r_3ss\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ss\_ .node rect,#chatgpt-mermaid-\_r_3ss\_ .node circle,#chatgpt-mermaid-\_r_3ss\_ .node ellipse,#chatgpt-mermaid-\_r_3ss\_ .node polygon,#chatgpt-mermaid-\_r_3ss\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3ss\_ .rough-node .label text,#chatgpt-mermaid-\_r_3ss\_ .node .label text,#chatgpt-mermaid-\_r_3ss\_ .image-shape .label,#chatgpt-mermaid-\_r_3ss\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3ss\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3ss\_ .rough-node .label,#chatgpt-mermaid-\_r_3ss\_ .node .label,#chatgpt-mermaid-\_r_3ss\_ .image-shape .label,#chatgpt-mermaid-\_r_3ss\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3ss\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3ss\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ss\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ss\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3ss\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3ss\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3ss\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3ss\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3ss\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3ss\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3ss\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ss\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ss\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3ss\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ss\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3ss\_ .icon-shape,#chatgpt-mermaid-\_r_3ss\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3ss\_ .icon-shape p,#chatgpt-mermaid-\_r_3ss\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3ss\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3ss\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3ss\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3ss\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3ss\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ss\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ss\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ss\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3ss\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3ss\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3ss\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3ss\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3ss\_ .node rect,#chatgpt-mermaid-\_r_3ss\_ .node circle,#chatgpt-mermaid-\_r_3ss\_ .node ellipse,#chatgpt-mermaid-\_r_3ss\_ .node polygon,#chatgpt-mermaid-\_r_3ss\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3ss\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3ss\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3ss\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3ss\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ss\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Slow SQL requestDatabase execution slow?Investigate pool, network,applicationCompilation dominates?Investigate plan reuse andoptimizer complexityLarge unexpectedcardinality?Investigate statistics andbindingExcessive execution work?Investigate access paths andoperatorsWaiting dominates?Investigate locks, memory,scheduling and I/OInvestigate CPU and runtimeexpressionsNoYesYesNoYesNoYesNoYesNo

# **49. Architecture-level performance anti-patterns**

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

# **Part XII — Enterprise banking scenarios**

# **50. Case study 1 — Compilation storm in payment processing**

A payment API generates unique SQL strings:

```
string sql =
    $"SELECT * FROM payments " +
    $"WHERE payment_id = {paymentId}";
```

The application produces a different SQL text for each payment ID.

Some database engines may automatically parameterize eligible statements, but relying on that behavior is not a robust application strategy.

Use explicit parameters:

```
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

\\[ 2000(0.010+0.002)=24 \\]

After:

\\[ 2000(0.01)(0.010)+2000(0.002) =4.2 \\]

Modeled reduction:

\\[ \frac{24-4.2}{24}\times100=82.5\\% \\]

This example demonstrates potential compilation-demand savings. It does not guarantee the same outcome on a real engine.

Validate parameter-sensitive behavior as well as plan reuse.

# **51. Case study 2 — High first-row latency in transaction history**

A banking application requests recent transactions:

```
SELECT
    transaction_id,
    amount,
    created_at
FROM transactions
WHERE account_id = 10001
ORDER BY created_at DESC, transaction_id DESC;
```

Illustrative baseline:

```
Sort
└── Filter
    └── Large table scan
```

The Sort is a pipeline breaker.

Candidate access path:

```
CREATE INDEX ix_transactions_account_date
ON transactions(
    account_id,
    created_at DESC,
    transaction_id DESC
);
```

The proposed index may provide the required ordering and permit incremental result production.

For a SQL Server covering strategy, consider appropriate included columns. For MySQL, evaluate index-key width and clustered-key storage. For PostgreSQL, evaluate index-only visibility requirements.

### **Forensic distinction**

The improvement originates from eliminating a pipeline breaker and reducing access work, not merely changing the operator name from Sort to Index Scan or Seek.

# **52. Case study 3 — Financial result corruption through an invalid rewrite**

Suppose an engineer moves a predicate across a LEFT JOIN to improve performance.

Original:

```
SELECT
    a.account_id,
    p.payment_id
FROM accounts a
LEFT JOIN payments p
    ON p.account_id = a.account_id
WHERE p.status = 'settled';
```

Candidate:

```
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

# **Part XIII — Practical laboratories**

# **53. Laboratory roadmap**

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

## **54. Laboratory 01 — Trace a complete query lifecycle**

**Objective:** Connect internal architecture to observable query behavior.

**Prerequisites:** Lesson 20's `orders` table and baseline indexes.

Run:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 10001
  AND status = 'completed';
```

Investigation sequence:

```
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

# **55. Laboratory 02 — Lexer and parser inspection**

Execute:

```
from minidb import tokenize, parsequeries = [    "SELECT * FROM orders;",    "SELECT order_id FROM orders LIMIT 5;",    "SELECT order_id FROM orders "    "WHERE user_id = 10;",    "SELECT order_id FROM orders "    "WHERE status = 'completed';"]for sql in queries:    print("\nSQL:", sql)    for token in tokenize(sql):        print(token)    print("AST:", parse(sql))
```

Investigate token counts, grammar structure and AST contents.

Expected observation: semantically similar SQL statements can differ in textual representation while producing similar internal syntax structures.

# **56. Laboratory 03 — Binding investigation**

Run the following independently in the engine and in supported MiniDB syntax:

```
SELECT missing_column
FROM orders;
```

```
SELECT order_id
FROM missing_table;
```

```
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

# **57. Laboratories 04–07 — Engine source and architecture exploration**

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

# **58. Laboratory 08 — Iterator early termination**

Run MiniDB:

```
result = db.execute("""SELECT order_idFROM ordersLIMIT 5;""")print(    explain(        result["physical"],        actual=True    ))
```

Expected plan:

```
Limit(5): actual_rows=5
    Projection: actual_rows=5
        TableScan: actual_rows=5
```

Then add a filter:

```
result = db.execute("""SELECT order_idFROM ordersWHERE status = 'completed'LIMIT 5;""")
```

Expected observation: the scan may examine more than five rows because some inputs fail the filter.

Add a blocking operator in a later lesson and compare first-row latency.

# **59. Laboratory 09 — Index selection and residual predicates**

Execute the MiniDB baseline:

```
SELECT order_id, total_amount
FROM orders
WHERE user_id = 1000
  AND status = 'completed';
```

Inspect access alternatives:

```
compiled = db.compile(sql)for candidate in db.optimizer.candidates(    compiled["bound"]):    print(candidate)
```

Create the equality index:

```
orders.create_index("user_id")
```

Recompile and compare.

Expected observation:

```
Before:
    TableScan → Filter

After:
    EqualityIndexScan → residual Filter
```

Validate output equivalence, operator rows examined and modeled cost.

# **60. Laboratory 10 — Reproduce a cardinality estimation error**

MiniDB currently assumes uniform data distribution.

Create skewed data:

```
from minidb import (    MiniDB,    Table,    Column,    explain)db = MiniDB()table = Table(    "transactions",    (        Column("transaction_id", int, False),        Column("account_id", int, False)    ))db.catalog.register(table)for i in range(100000):    account_id = (        1        if i < 90000        else i - 89998    )    table.insert({        "transaction_id": i,        "account_id": account_id    })table.create_index("account_id")result = db.execute("""SELECT transaction_id
```

The fixture contains:

```
Total rows:          100,000
Hot account rows:     90,000
Distinct accounts:    10,001
```

Uniform estimate:

\\[ 100,000/10,001\approx9.999 \\]

Actual:

\\[ 90,000 \\]

Q-error:

\\[ 90,000/9.999\approx9,000.9 \\]

### **Interactive estimator demonstration**

Table population

**100,000**

Distinct values

**10,001**

Hot-key population share

**90%**

Uniform estimated rows

# **10**

Actual hot-key rows

# **90,000**

Cardinality Q-error

# **9,000.9×**

Modeled index cost

## **25**

Uniform-distribution model. Some slider combinations may not correspond to feasible actual distributions; a real table must have enough remaining rows to represent all other distinct values.

This laboratory establishes the motivation for Lesson 27 — Advanced Cardinality Estimation.

Our optimizer needs distribution information, not just table size and NDV.

# **61. Laboratories 11–15 — Performance and integration**

| Lab | Practical activity                                        | Validation                          |
| --- | --------------------------------------------------------- | ----------------------------------- |
| 11  | Compare uniform and exact hot-key estimates               | Cardinality Q-error                 |
| 12  | Execute the compilation/ execution benchmark              | Median and individual timings       |
| 13  | Compare lazy C# iterators with `ToList()` materialization | Allocation and first-row behavior   |
| 14  | Investigate predicate pushdown and outer joins            | Result equivalence                  |
| 15  | Run the complete MiniDB demo and software tests           | Working pipeline and correct output |

For Lab 11, a diagnostic estimator could use the actual index-key population:

```
def exact_index_estimate(    table,    column,    value):    return len(        table.indexes[column].get(            value,            []        )    )
```

This is an educational oracle estimate based on the in-memory index representation. It is not a general production estimator: real indexes do not necessarily expose exact result cardinality cheaply without additional work.

Compare it against the uniform estimate and investigate how the selected access path would change.

# **Part XIV — Production readiness**

# **62. Database architecture troubleshooting runbook**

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

## **63. Production readiness checklist**

### **Architecture-level production checklist**

**0/16**

SQL statements are appropriately parameterized

Parameter types match database schema

Compilation and execution time are distinguished

System catalog dependencies are understood

Statistics and cardinality estimates are validated

Actual execution plans are captured safely

Streaming and blocking operators are identified

Access predicates and residual predicates are distinguished

Memory and storage consumption are measured

Transaction visibility and isolation are preserved

Locks and latches are investigated separately

Plan reuse and invalidation behavior are monitored

Application connection-pool latency is measured

Result transfer and client processing are measured

Financial result equivalence is validated

Representative parameter and concurrency tests are completed

&#x20;Copy checklist

# **Part XV — Engineering decision matrices**

# **64. Execution architecture decision matrix**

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

# **65. Essential architecture formulas**

| Formula                           | Application                             |
| --------------------------------- | --------------------------------------- |
| \\(T\_{request}\approx\sum T_i\\) | Serial latency decomposition            |
| \\(N/NDV\\)                       | Uniform equality cardinality model      |
| \\(N!\\)                          | Left-deep relation permutations         |
| \\(C\_{N-1}N!\\)                  | Ordered labeled binary join trees       |
| \\(N\times RowWidth\\)            | Raw intermediate volume                 |
| \\(N\times CPUCostPerRow\\)       | Modeled row-processing cost             |
| \\(\lceil N/RowsPerPage\rceil\\)  | Modeled page population                 |
| \\(\lceil N/BatchSize\rceil\\)    | Batch processing invocations            |
| \\(ActualRows/EstimatedRows\\)    | Cardinality direction and amplification |
| \\(\lambda(1-r)C\\)               | Compilation CPU demand                  |
| \\(\lambda E\\)                   | Execution CPU demand                    |

In the last two formulas, \\(\lambda\\) is request frequency, \\(r\\) is plan-reuse fraction, and \\(C\\) and \\(E\\) are CPU seconds per compilation and execution respectively.

These are explanatory models rather than exact vendor cost formulas.

# **Part XVI — References and lesson summary**

# **66. Official documentation and source-code references**

## **SQL Server 2022/2025**

| Resource                      | Reference                                                                                                                                                                         |
| ----------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Query processing architecture | [Microsoft Learn — SQL Server 2025](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?view=sql-server-ver17\&utm_source=chatgpt.com) |
| Execution plan operators      | [Showplan operator reference](https://learn.microsoft.com/en-us/sql/relational-databases/showplan-logical-and-physical-operators-reference?utm_source=chatgpt.com)                |
| Task architecture             | [sys.dm_os_tasks](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-tasks-transact-sql?utm_source=chatgpt.com)                 |
| Scheduling                    | [sys.dm_os_schedulers](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-schedulers-transact-sql?utm_source=chatgpt.com)       |
| Intelligent query processing  | [IQP documentation](https://learn.microsoft.com/en-us/sql/relational-databases/performance/intelligent-query-processing?utm_source=chatgpt.com)                                   |

## **PostgreSQL 18**

| Resource          | Reference                                                                                                                       |
| ----------------- | ------------------------------------------------------------------------------------------------------------------------------- |
| Architecture      | [Overview of PostgreSQL internals](https://www.postgresql.org/docs/18/overview.html?utm_source=chatgpt.com)                     |
| Query lifecycle   | [The path of a query](https://www.postgresql.org/docs/18/query-path.html?utm_source=chatgpt.com)                                |
| Protocol          | [Frontend/backend message flow](https://www.postgresql.org/docs/18/protocol-flow.html?utm_source=chatgpt.com)                   |
| Execution plans   | [Using EXPLAIN](https://www.postgresql.org/docs/18/using-explain.html?utm_source=chatgpt.com)                                   |
| Source repository | [PostgreSQL REL_18_STABLE](https://github.com/postgres/postgres/tree/REL_18_STABLE?utm_source=chatgpt.com)                      |
| Query entry point | [postgres.c](https://github.com/postgres/postgres/blob/REL_18_STABLE/src/backend/tcop/postgres.c?utm_source=chatgpt.com)        |
| Optimizer design  | [Optimizer README](https://github.com/postgres/postgres/blob/REL_18_STABLE/src/backend/optimizer/README?utm_source=chatgpt.com) |

## **MySQL 8.4 LTS**

| Resource                      | Reference                                                                                                            |
| ----------------------------- | -------------------------------------------------------------------------------------------------------------------- |
| Reference manual              | [MySQL 8.4 documentation](https://dev.mysql.com/doc/refman/8.4/en/?utm_source=chatgpt.com)                           |
| Execution plans               | [EXPLAIN documentation](https://dev.mysql.com/doc/refman/8.4/en/explain.html?utm_source=chatgpt.com)                 |
| Source repository             | [MySQL Server 8.4](https://github.com/mysql/mysql-server/tree/8.4?utm_source=chatgpt.com)                            |
| Command processing            | [sql_parse.cc](https://github.com/mysql/mysql-server/blob/8.4/sql/sql_parse.cc?utm_source=chatgpt.com)               |
| Iterator implementation       | [row_iterator.h](https://github.com/mysql/mysql-server/blob/8.4/sql/iterators/row_iterator.h?utm_source=chatgpt.com) |
| Storage-engine implementation | [InnoDB source directory](https://github.com/mysql/mysql-server/tree/8.4/storage/innobase?utm_source=chatgpt.com)    |

# **67. MiniDB implementation progress**

## **MiniDB v0.1 — SQL Frontend & Executor**

Components supplied in Lesson 21; local execution and verification are still required.

Lexer and tokenizer

Recursive-descent parser

Abstract syntax tree

Table and column catalog

Semantic binding

Logical plan generation

Cost-based access selection

In-memory table storage

Equality index

Physical iterator operators

EXPLAIN instrumentation

Software correctness tests

Next implementation milestone

**Binary row serialization and slotted-page storage**

## **Current implementation limitations**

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

The source-code investigations in this lesson are condensed navigation guides rather than exhaustive debugger-verified call traces. No live database benchmarks or MiniDB test executions were performed here.

# **68. Lesson 21 — Final engineering summary**

The complete query lifecycle is:

1

**SQL submission**

Application, connection and protocol

2

**Lexical analysis**

Characters become tokens

3

**Parsing**

Tokens become an abstract syntax tree

4

**Semantic binding**

Identifiers, metadata and types are resolved

5

**Query rewriting**

Equivalent logical expressions are constructed

6

**Cost-based optimization**

Alternative access paths and operators are evaluated

7

**Physical planning**

An executable operator tree is selected

8

**Execution**

Operators produce and consume rows or batches

9

**Storage and transactions**

Pages, visibility, locking and logging are managed

10

**Result delivery**

Results are encoded and returned to the client

The key transition from Phase 01 to Phase 02 is that execution plans are no longer mysterious output generated by the database.

You can now understand them as data structures constructed by a compiler, selected by an optimizer and executed by a tree of physical operators interacting with storage and transaction subsystems.

This provides the foundation for understanding physical database internals.
