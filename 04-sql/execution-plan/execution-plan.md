---
Tags:
---
# execution-plan

[[execution-plan]]

> [!note]+ Query execution strategy
> - **Index Scan vs. Table Scan**:
>     - **Index Scan**: Uses an index to quickly locate the desired rows. More efficient for queries with selective predicates.
>         - Index Scan and Iddex Only Scan
>     - **Table Scan**: Reads all rows in the table; typically used when no index is available or the query is not selective.
> - **Join Algorithms**:
>     - **Nested-Loop Join**: Iterates through each row of one table and matches it with rows from another table. Simple but can be inefficient for large tables.
>     - **Merge Join**: Requires sorted input; merges rows from two sorted tables. Efficient for large datasets if the data is already sorted.
>     - **Hash Join**: Uses a hash table to perform joins. Suitable for large tables and effective when the data is not sorted.

> [!note]+ Explain analyze: Explain  the steps that query executes including cost, width, rows
> Cost (time to fetch first and last page)
> 
> Rows: No of rows that DBMS estimate need to scan to run the query
> 
> Width: byte of all selected columns

> [!note]+ Index
> ```sql
> EXPLAIN ANALYZE SELECT * FROM ENGINEER WHERE COUNTRY_ID >= 100;
> 
> ```
> 
> ![](images/execution-plan-01.png)
> 
> ⇒ Sequence scan meaning table scan, scan the whole table
> 
> ```sql
> EXPLAIN ANALYZE SELECT * FROM ENGINEER WHERE COUNTRY_ID >= 150;
> 
> ```
> 
> ![](images/execution-plan-02.png)
> 
> Execution time optimize 30%
> 
> Filter: ≥ 100 there are many records match the condition. Execution plan identify that table scan will optimizer than index scan due to index scan need to look up again table to retrieve records.