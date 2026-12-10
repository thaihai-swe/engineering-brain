---
status: learning
tags: [databases, sql]
updated: 2026-12
---

# SQL Query Optimization
Using EXIST instead of coumt
VARCHAR instead of CHAR
Select only fields we need
Consider DISTINCT and DISTINCT ALL
Avoid using distinct
Avoid using sub queries in WHERE clause.
    We must avoid using subqueries inside the WHERE clause to optimize an SQL query. As the subqueries can be expensive and difficult to execute when they return a large number of rows.
Instead of using the subquery, you can get the same result by using a join operation or writing a correlated subquery. A correlated subquery is a subquery in which the inner query depends on the outer query. And they are very efficient as compared to non-correlated subquery
Join from larger table to smaller table
    Applying the `JOIN`
 operation from a larger table to a smaller table is a common SQL optimization technique. Because joining from a larger table to a smaller table will make your query to execute faster. If we apply a `JOIN`
 operation from a smaller table to a larger table, our SQL engine has to search in a larger table for matching rows. This is more resource-intensive and time-consuming. But on the other hand, if the `JOIN`
 is applied from a larger table to a smaller table, then the SQL engine has to search in a smaller table for matching rows.
Usinf regex exp like instead of like
We can get the database to give us a report of its analysis, called the **query execution plan (QEP)**
