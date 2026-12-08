---
status: learning
tags: [databases, sql]
updated: 2026-12
---

# Materialized View
Is selfrefreshing view that stores data results like a table, also a snapshot
Used to replicate data multiple servers
Used to build aggregate table from detailed data to improve performance
<!-- Column 1 -->
MV
Is executed when the MV is refreshed
Results are stored in db and the query only browse the result
Occupies space. Exist the same way as table: on disk and could be indexed or partitioned
Do not reflect real time data. Only update as up to last date time was refreshed
Where: Hide implementation details of complex que
<!-- Column 2 -->
View
Is executed at runtime.
Results are fetched from tables when the view is queried
Occupies no space
Output is built on the fly, shows real time data from tables being queried
Restrict access to data
Create a VM on another database and refresh it periodically. ⇒ use DB link
Base table deleted / rename column ⇒ MV will not be deleted, data still exist. Refresh ⇒ fail
VIEW
A view is nothing more than a query definition, labeled with name, and usable as a table. In fact, views are also known as *virtual tables*, even if this name is seldom used
Views are virtual tables that are created as a result of a SELECT query. They offer a number of advantages such as showing only a subset of data that is meaningful to users or restricting the number of rows and columns shown for security reasons. A view containing columns from multiple tables can simplify queries by changing a multi-table query to a single-table query against a view. Views are stored in the database along with tables.
The virtual table is not precomputed andstored but instead is computed by executing the query whenever the virtual table is used.
Views are not only used to query data; they can also be used to update data in the underlying tables. It is possible to insert or update rows in the base table, and in the same vein, delete rows from the table using an updatable view. In order for a view to become updatable, it must abide by certain conditions. The with clause allows us to to assign a name to a subquery for use as often as desired, but in one particular query only. Here, we present a way to extend this concept beyond a single query by defining a view. It is possible to support a large number of views on top of any given set of actual relations.
The change is visible in the view as well as the underlying Actors table.
The **WITH CHECK OPTION**
 clause restricts users to update or insert data which is visible through the view
<!-- Column 1 -->
<!-- Column 2 -->
