---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Programmability Objects — Decision Guide

> Purpose: Choose the simplest database object that satisfies the required behavior, security boundary, execution model, and performance characteristics.

## 1. Core principle

Choose an object according to its contract, not merely its ability to contain SQL. Separate read interfaces, reusable query expressions, explicit commands, and automatic event handling.

| Object | Architectural role | Typical invocation |
|---|---|---|
| View | Named relational interface | `SELECT ... FROM dbo.ViewName` |
| Stored procedure | Explicit command or workflow | `EXEC dbo.ProcedureName` |
| Scalar function | Reusable value expression | `SELECT dbo.FunctionName(...)` |
| Inline table-valued function (iTVF) | Parameterized relational expression | `SELECT ... FROM dbo.FunctionName(...)` |
| Multi-statement table-valued function (MSTVF) | Procedurally constructed table result | `SELECT ... FROM dbo.FunctionName(...)` |
| DML trigger | Implicit event handler | Fires on configured data modification |

## 2. Capability matrix

| Capability | View | Stored procedure | Scalar UDF | TVF | DML trigger |
|---|---|---|---|---|---|
| Input parameters | No | Yes | Yes | Yes | No caller parameters |
| Return scalar value | Not directly | Output parameter | Yes | No | No |
| Expose relational rows | Yes | Result sets | No | Yes | Not an intended contract |
| Compose inside a query | Yes | No | Yes, as expression | Yes, as row source | No |
| Change persistent data | Restricted | Yes | No | No | Yes |
| Explicit transaction management | No | Yes | No | No | Within firing transaction; can roll back |
| Runs automatically on DML | No | No | No | No | Yes |
| Optimization visibility | Usually expanded | Statement-dependent | Inlining-dependent | High for iTVF; limited for MSTVF | Statement-dependent |

Notes:
- An updatable view must satisfy SQL Server's update rules; generally a modification must affect columns of one underlying table. An `INSTEAD OF` trigger can implement additional behavior.
- Views are not inherently read-only or a guarantee of security. Configure permissions on the interface and underlying objects deliberately.
- Cached execution plans belong to compiled statements and modules. Ordinary views and iTVFs are commonly expanded into the calling query; they do not need a separate standalone cached plan to benefit from caching.
- Eligible scalar UDFs may be inlined on supported SQL Server versions and compatibility levels. Eligibility does not guarantee inlining.

## 3. Selection workflow

```mermaid
flowchart TD
    A[Identify requirement] --> B{Must react automatically to DML?}
    B -->|Yes| C{Can a declarative constraint solve it?}
    C -->|Yes| D[Use constraint]
    C -->|No| E[Consider DML trigger]
    B -->|No| F{Need explicit writes or workflow?}
    F -->|Yes| G[Stored procedure]
    F -->|No| H{Must compose inside a query?}
    H -->|No| I[Consider stored procedure or direct query]
    H -->|Yes| J{Return a scalar value?}
    J -->|Yes| K[Expression or scalar UDF]
    J -->|No| L{Need input parameters?}
    L -->|No| M[View]
    L -->|Yes| N[Prefer inline TVF]
```

If a straightforward SQL expression, constraint, index, or direct query already solves the problem, a new programmable object may be unnecessary.

## 4. Practical implementation examples

The following T-SQL examples share a fictional order-management schema. Run them in a disposable SQL Server database, not a production database. `GO` is a batch separator recognized by tools such as SSMS and sqlcmd, not a T-SQL statement. The examples use `CREATE OR ALTER`, available on supported modern SQL Server releases.

### 4.1 Foundation

```sql
CREATE TABLE dbo.Products (
    ProductId int PRIMARY KEY,
    ProductName nvarchar(100) NOT NULL,
    Stock int NOT NULL CHECK (Stock >= 0),
    UnitPrice decimal(12,2) NOT NULL CHECK (UnitPrice >= 0)
);
CREATE TABLE dbo.Orders (
    OrderId int IDENTITY PRIMARY KEY,
    CustomerId int NOT NULL,
    ProductId int NOT NULL REFERENCES dbo.Products(ProductId),
    Quantity int NOT NULL CHECK (Quantity > 0),
    UnitPrice decimal(12,2) NOT NULL,
    CreatedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME()
);
CREATE TABLE dbo.StockAudit (
    AuditId bigint IDENTITY PRIMARY KEY,
    ProductId int NOT NULL,
    OldStock int NOT NULL,
    NewStock int NOT NULL,
    ChangedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME()
);
GO
```

### 4.2 View — stable read interface

```sql
CREATE OR ALTER VIEW dbo.vOrderSummary AS
SELECT o.OrderId, o.CustomerId, p.ProductName,
       o.Quantity, o.UnitPrice, o.Quantity * o.UnitPrice AS Total,
       o.CreatedAt
FROM dbo.Orders AS o
JOIN dbo.Products AS p ON p.ProductId = o.ProductId;
GO
SELECT * FROM dbo.vOrderSummary WHERE CustomerId = 42;
```

Use it for a shared reporting contract. Keep explicit columns in the definition and grant consumers only the required permissions. A standard view does not materialize its rows; indexed views have separate restrictions and maintenance costs.

### 4.3 Stored procedure — transactional command

```sql
CREATE OR ALTER PROCEDURE dbo.PlaceOrder
    @CustomerId int,
    @ProductId int,
    @Quantity int,
    @OrderId int OUTPUT
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    SET @OrderId = NULL;
    IF @Quantity IS NULL OR @Quantity <= 0
        THROW 50001, 'Quantity must be positive.', 1;
    -- This example owns its transaction and disallows ambient transactions.
    IF @@TRANCOUNT <> 0
        THROW 50003, 'An ambient transaction is not supported.', 1;
    BEGIN TRY
        BEGIN TRANSACTION;
        UPDATE dbo.Products
        SET Stock = Stock - @Quantity
        WHERE ProductId = @ProductId AND Stock >= @Quantity;
        IF @@ROWCOUNT <> 1
            THROW 50002, 'Product unavailable or insufficient stock.', 1;
        INSERT dbo.Orders (CustomerId, ProductId, Quantity, UnitPrice)
        SELECT @CustomerId, ProductId, @Quantity, UnitPrice
        FROM dbo.Products WHERE ProductId = @ProductId;
        SET @OrderId = CONVERT(int, SCOPE_IDENTITY());
        COMMIT TRANSACTION;
    END TRY
    BEGIN CATCH
        IF XACT_STATE() <> 0 ROLLBACK TRANSACTION;
        SET @OrderId = NULL;
        THROW;
    END CATCH;
END;
GO
```

The conditional update makes the stock check and decrement one operation, avoiding a separate check-then-update race. The transaction coordinates stock and order creation. Production implementations may additionally require idempotency keys, customer validation, deadlock retry policies, and explicit authorization.

### 4.4 Scalar function — value calculation

```sql
CREATE OR ALTER FUNCTION dbo.CalculateLineTotal (
    @Quantity int, @UnitPrice decimal(12,2)
)
RETURNS decimal(23,2)
AS
BEGIN
    RETURN @Quantity * @UnitPrice;
END;
GO
SELECT dbo.CalculateLineTotal(3, 19.95) AS Total;
```

Prefer a direct expression for simple arithmetic when abstraction adds little value. The example illustrates a function contract, not a claim that a function is faster than multiplication.

### 4.5 Inline TVF — parameterized row source

```sql
CREATE OR ALTER FUNCTION dbo.CustomerOrders (
    @CustomerId int, @From datetime2, @To datetime2
)
RETURNS TABLE
AS
RETURN (
    SELECT OrderId, CustomerId, ProductId, Quantity, UnitPrice, CreatedAt
    FROM dbo.Orders
    WHERE CustomerId = @CustomerId
      AND CreatedAt >= @From AND CreatedAt < @To
);
GO
SELECT o.OrderId, p.ProductName, o.Quantity
FROM dbo.CustomerOrders(42, '20260101', '20270101') AS o
JOIN dbo.Products AS p ON p.ProductId = o.ProductId;
```

Use half-open time intervals to avoid end-of-day precision problems. Prefer an iTVF over an MSTVF when the same requirement can be expressed as one relational query.

### 4.6 DML trigger — automatic transactional audit

```sql
CREATE OR ALTER TRIGGER dbo.trProducts_StockAudit
ON dbo.Products
AFTER UPDATE
AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.StockAudit (ProductId, OldStock, NewStock)
    SELECT i.ProductId, d.Stock, i.Stock
    FROM inserted AS i
    JOIN deleted AS d ON d.ProductId = i.ProductId
    WHERE i.Stock <> d.Stock;
END;
GO
```

This example assumes stable product IDs. It handles multi-row updates using sets, not a single-row variable. Its audit records roll back when the firing transaction rolls back; this is not an independent or tamper-resistant security audit. Evaluate SQL Server Audit, temporal tables, or change data capture according to the actual evidence or history requirement.

### 4.7 Smoke test

Run after creating the preceding objects in a fresh database.

```sql
INSERT dbo.Products VALUES (1, N'Keyboard', 10, 25.00);
DECLARE @OrderId int;
EXEC dbo.PlaceOrder 42, 1, 2, @OrderId OUTPUT;
SELECT @OrderId AS NewOrderId;
SELECT * FROM dbo.vOrderSummary;
SELECT * FROM dbo.Products;
SELECT * FROM dbo.StockAudit;

BEGIN TRY
    EXEC dbo.PlaceOrder 42, 1, 99, @OrderId OUTPUT;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber, ERROR_MESSAGE() AS ErrorMessage;
END CATCH;
```

Expected: one order for two units, stock reduced to eight, one stock audit row, and error 50002 for the second request without another order or stock change. These are expected outcomes; the examples have not been executed against a SQL Server instance.

## 5. Scenario-to-object mapping

| Requirement | Preferred design | Rationale |
|---|---|---|
| Shared operational dashboard | View | Consistent relational contract |
| Hide confidential customer columns | View plus permissions | Restricted read surface |
| Reserve stock and record purchase | Stored procedure | Explicit atomic workflow |
| Generate a calculated fee in a query | Expression or scalar UDF | Scalar result |
| Filter records by tenant and time range | iTVF | Parameterized query composition; enforce tenant authorization separately |
| Reject a negative balance | CHECK constraint, when rule is row-local | Declarative integrity |
| Record stock changes regardless of application write path | DML trigger, if appropriate | Automatic behavior in the transaction |
| Track historical row versions | Temporal table, when suitable | Built-in history mechanism |
| Expose a multi-step administrative report | Stored procedure | Explicit execution and multiple result sets if needed |

## 6. Architecture and production considerations

- **Security:** Grant narrowly scoped `SELECT` or `EXECUTE` permissions. Review ownership chaining, execution context, dynamic SQL, and row-level security where applicable. A tenant filter alone does not establish authorization.
- **Performance:** Compare actual execution plans, logical reads, CPU, elapsed time, and representative cardinalities. Use Query Store where available. Avoid unnecessary nested views and opaque function calls in hot query paths.
- **Consistency:** Prefer constraints for invariants. Make transaction ownership explicit, keep transactions short, and avoid hidden cross-table side effects unless required.
- **Maintainability:** Use clear names, explicit schemas, version-controlled migrations, and documented input/output contracts. Document trigger dependencies and side effects.
- **Testing:** Cover NULLs, empty sets, multi-row statements, permission denial, transaction rollback, concurrency, and realistic data volumes. Test changes to dependent objects before deployment.
- **Observability:** Capture errors and performance regressions. Treat transactional change history and security audit evidence as different requirements.

## 7. Anti-patterns and alternatives

| Anti-pattern | Better approach |
|---|---|
| Scalar UDF around an indexed column in a large filter | Rewrite as a sargable predicate where possible; verify the plan |
| Trigger used as the primary business workflow | Explicit procedure or service workflow |
| Deeply nested views obscuring expensive joins | Focused interfaces and plan review |
| Procedure used only to return rows needed in another query | View or iTVF |
| MSTVF used for a simple single-query result | iTVF |
| Trigger assumes exactly one affected row | Set-based logic using `inserted` and `deleted` |
| View treated as an automatic security boundary | Explicit grants and security testing |

## 8. Design review checklist

- [ ] Is the requirement read-oriented, command-oriented, or event-oriented?
- [ ] Can declarative SQL solve it without a programmable object?
- [ ] Does the caller need query composition or parameters?
- [ ] Are persistent writes, transactions, and error handling required?
- [ ] Is automatic execution genuinely necessary?
- [ ] Are security permissions and transaction ownership documented?
- [ ] Have execution plans and concurrency behavior been evaluated?
- [ ] Have multi-row behavior, failure paths, and deployment dependencies been tested?

## 9. Decision record template

```text
Requirement:
Selected object:
Alternatives considered:
Reason for selection:
Input/output contract:
Security and permissions:
Transaction and side effects:
Performance evidence:
Test and acceptance criteria:
```

## References

- [Microsoft Learn — Choose when to use each option](https://learn.microsoft.com/en-us/training/modules/implement-programmability-objects/7-choosing-when-to-use-each-programmability-object?pivots=text) — conceptual inspiration for the object-selection framework.
- [SQL Server documentation](https://learn.microsoft.com/en-us/sql/sql-server/) — consult the documentation for your deployed version and compatibility level.

This guide is an original engineering-oriented expansion of the referenced lesson. The schema, examples, architecture recommendations, and checklist are illustrative additions, not a reproduction of the lesson.
