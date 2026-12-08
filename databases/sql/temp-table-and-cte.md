---
status: learning
tags: [databases, sql]
updated: 2026-12
---

# Temp Tables and CTEs
**TempTables** and **Common Table Expressions (CTEs)** are both used to store temporary data in SQL Server, but they have distinct characteristics and use cases.
### TempTables
- **Definition:** A temporary table is a physical object created in the tempdb database.
- **Scope:** Exists for the duration of the session.
- **Structure:** Can have indexes, constraints, and triggers.
- **Performance:** Generally slower than CTEs for smaller datasets due to disk I/O.
- **Usage:** Suitable for larger datasets, complex logic, and multiple references within a stored procedure.
### CTEs
- **Definition:** A virtual table defined within a single SELECT, INSERT, UPDATE, or DELETE statement.
- **Scope:** Exists only within the context of the statement where it's defined.
- **Structure:** No indexes, constraints, or triggers.
- **Performance:** Generally faster than temp tables for smaller datasets as they reside in memory.
- **Usage:** Ideal for complex queries, recursive queries, and improving query readability.
### Key Differences
| Feature | TempTable | CTE |
| --- | --- | --- |
| Scope | Session-level | Statement-level |
| Structure | Physical object | Virtual table |
| Indexes | Can have indexes | No indexes |
| Constraints | Can have constraints | No constraints |
| Triggers | Can have triggers | No triggers |
| Performance | Generally slower | Generally faster |
| Usage | Larger datasets, complex logic | Smaller datasets, complex queries, recursion |
Export to Sheets
### When to Use Which
- **TempTables:**
	- When you need to store intermediate results for multiple operations.
	- When you need to create a temporary table with indexes or constraints.
	- When dealing with large datasets that require significant processing.
- **CTEs:**
	- When you need to improve query readability and maintainability.
	- When you need to perform recursive queries.
	- When dealing with smaller datasets that can be processed efficiently in memory.
**In summary**, both TempTables and CTEs have their strengths and weaknesses. The best choice depends on the specific requirements of your query or application. Often, a combination of both can be used to optimize performance and readability.
