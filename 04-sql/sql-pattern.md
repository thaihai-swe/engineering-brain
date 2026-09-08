---
Tags: []
---
# sql-pattern
> [!note]+ Aggregation
> > [!note]+ Tally count
> > **Intent:**
> > 
> > To count the number of times a value or combination of values appears in a dataset.
> > 
> > **Motivation:**
> > 
> > We often need to understand how often things happen. Whether it's counting how many orders a customer placed, how many products were sold, or how  frequently each category is purchased, these counts are key to analysis, reporting, and decision-making.
> > 
> > **Also known as:**
> > 
> > - Frequency count
> > - Count by group
> > - Count occurrences
> > 
> > ### Problem structure
> > 
> > We use the Tally count pattern when:
> > 
> > - We want to group records based on one or more columns.
> > - Then, we count how many times each group appears.
> > - Optionally, we can sort by the count to highlight the most or least frequent values.
> > - Look for keywords like: “how many times,” “count of,” “frequency
> > of,” “number of occurrences,” or “most/least common” to identify when
> > this pattern applies.
> > 
> > ```sql
> > SELECT    column_to_group,
> >           COUNT(*) AS tally_count
> > FROM      table_name
> > [WHERE    condition]
> > GROUP BY  column_to_group
> > [ORDER BY tally_count DESC];
> > ```
> 
> > [!note]+ Group bucket
> > **Intent:**
> > 
> > Group continuous or categorical values into logical segments (buckets), and summarize each segment using aggregates.
> > 
> > **Motivation:**
> > 
> > Raw numbers alone aren’t always meaningful. When we bucket data, we convert raw values into human-friendly segments. This helps answer questions like:
> > 
> > - How many products are low in stock?
> > - How many customers are VIPs vs. regular?
> > - What’s the average order value per spending range?
> > 
> > **Also known as:**
> > 
> > - Binning
> > - Range aggregation
> > - Grouping by range
> > - Histogram buckets
> > 
> > ### Problem structure
> > 
> > We use the Group bucket pattern when:
> > 
> > - We need to group data into defined ranges or categories based on a continuous or categorical column.
> > - We define the bucket logic using `CASE`, `IF`, or similar conditional expressions.
> > - Then, we apply aggregation per bucket using `GROUP BY`.
> > - Look for keywords like: “group by range,” “bucket into,” “age groups,”
> > “categories,” or “segments” to identify when this pattern applies.
> > 
> > ```sql
> > SELECT   CASE
> >           WHEN condition1 THEN 'Bucket 1'
> >           WHEN condition2 THEN 'Bucket 2'
> >           ...
> >           ELSE 'Other'
> >          END AS BucketLabel,
> >          AGG_FUNC(column) AS Summary
> > FROM     Table
> > GROUP BY BucketLabel;
> > 
> > 
> > SELECT   CASE
> >           WHEN Stock < 50 THEN 'Low Stock'
> >           WHEN Stock BETWEEN 50 AND 150 THEN 'Medium Stock'
> >           ELSE 'High Stock'
> >          END AS StockLevel,
> >          COUNT(*) AS ProductCount
> > FROM     Products
> > GROUP BY StockLevel;
> > ```
> 
> > [!note]+ Rolling total
> > **Intent:**
> > 
> > To calculate cumulative metrics, such as running totals or moving averages, over a series of ordered records.
> > 
> > **Motivation:**
> > 
> > Understanding growth and change over time is key in data analysis. Rolling totals help us answer questions like:
> > 
> > - How are sales increasing month by month?
> > - What is the cumulative revenue per customer?
> > - What’s the 7-day moving average of daily sales?
> > 
> > These metrics reveal performance trends and help detect surges, drops, or patterns that single-point metrics might miss.
> > 
> > **Also known as:**
> > 
> > - Running Totals
> > - Moving Window Aggregation
> > - Cumulative Sums
> > - Moving Averages
> > 
> > ### Problem structure
> > 
> > We use the Rolling Totals pattern when:
> > 
> > - We need to compute cumulative or rolling aggregates over time-based or sequential data.
> > - We define how the data should be grouped (for example, by customer, product, etc).
> > - We specify the order of the data (for example, by date, timestamp, or another sequential field).
> > - We compute cumulative or rolling totals (for example, total sales up to that point).
> > - Look for keywords like: “running total,” “cumulative,” “up to date,” “total
> > so far,” or “rolling sum” to identify when this pattern applies.
> > 
> > ```sql
> > --Typical structure for cumulative total:
> > SUM(Column) OVER (PARTITION BY ... ORDER BY ...)
> > 
> > --Typical structure for moving average:
> > AVG(Column) OVER (
> >     PARTITION BY
> >     ORDER BY
> >     ROWS BETWEEN N PRECEDING AND CURRENT ROW
> > )
> > 
> > 
> > Write an SQL query to calculate daily sales and the running total of sales for the first 10 days of March 2025. The output should include:OrderDate: The date of the orderDailySales: The total amount of sales for that dayRunningTotal: A cumulative sum of daily sales up to that date (inclusive), ordered by OrderDate
> > 
> > SELECT   OrderDate,
> >          SUM(TotalAmount) AS DailySales,
> >          SUM(SUM(TotalAmount)) OVER (ORDER BY OrderDate) AS RunningTotal
> > FROM     Orders
> > WHERE    OrderDate BETWEEN '2025-03-01' AND '2025-03-10'
> > GROUP BY OrderDate
> > ORDER BY OrderDate;
> > 
> > SELECT 
> >   OrderDate,
> >   DailySales,
> >   SUM(DailySales) OVER (ORDER BY OrderDate) AS RunningTotal
> > FROM (
> >   SELECT 
> >     OrderDate,
> >     SUM(TotalAmount) AS DailySales
> >   FROM Orders
> >   WHERE OrderDate BETWEEN '2025-03-01' AND '2025-03-10'
> >   GROUP BY OrderDate
> > ) AS Daily
> > ORDER BY OrderDate;
> > 
> > 
> > 
> > 
> > Write an SQL query to return a running total of spending for each customer, ordered by the date of their orders. The output should include:CustomerIDOrderDateTotalAmountCustomerRunningTotal: The cumulative total of all their orders up to and including that date
> > 
> > SELECT   CustomerID,
> >          OrderDate,
> >          TotalAmount,
> >          SUM(TotalAmount) OVER (
> >              PARTITION BY CustomerID ORDER BY OrderDate
> >          ) AS CustomerRunningTotal
> > FROM     Orders
> > ORDER BY CustomerID, OrderDate;
> > ```

> [!note]+ Filtering
> > [!note]+ Patch gaps
> > **Intent:**
> > 
> > To fill in missing values or generate absent records so that the data is  complete for accurate analysis, reporting, or visualization.
> > 
> > **Motivation:**
> > 
> > Real-world data often contains gaps, `NULL` values, missing dates, or absent records. If left unpatched, these gaps can distort analytics and lead to incorrect conclusions. For instance, a sales chart might suggest a dip in performance when a date is simply 
> > missing from the dataset.
> > 
> > This pattern helps us detect and fill those holes, making our data analysis more truthful and actionable.
> > 
> > ### Problem structure
> > 
> > We use the Patch Gaps pattern when:
> > 
> > - We need to identify and fill in gaps in our data, such as `NULL` values or missing rows.
> > - We first identify where the gaps are (e.g., `NULL` values or missing records).
> > - Then, we choose an appropriate strategy to patch the gaps:
> >     - Use `COALESCE` or `CASE` to handle `NULL`s.
> >     - Generate a sequence (e.g., a date range) to fill in missing records.
> > - Finally, we join the generated data with the actual data to fill or replace the gaps.
> > - Look for keywords like: “fill missing,” “patch gaps,” “replace `NULL`s,” “handle missing data,” or “complete records” to identify when this pattern applies.
> > 
> > ```sql
> > --Patch NULLs using COALESCE or CASE
> > SELECT COALESCE(<column>, <default_value>) AS filled_value
> > FROM   <table>;
> > --Generate missing rows using a date/calendar table or CTE
> > WITH DateRange AS (...)
> > 
> > SELECT    ...
> > FROM      DateRange
> > LEFT JOIN ActualData ...
> > 
> > -- Generate a 30-day sales chart even when no sales were made.
> > WITH DateRange AS (
> >   SELECT DATE('2025-03-01') + INTERVAL n DAY AS ReportDate
> >   FROM (
> >        SELECT ROW_NUMBER() OVER () - 1 AS n
> >        FROM   Orders
> >        LIMIT  30
> >        ) AS Numbers
> > )
> > SELECT    d.ReportDate, SUM(o.TotalAmount) AS TotalSales
> > FROM      DateRange d
> > LEFT JOIN Orders o ON o.OrderDate = d.ReportDate
> > GROUP BY  d.ReportDate
> > ORDER BY  d.ReportDate;
> > 
> > 
> > ```
> 
> > [!note]+ Existence check
> > **Intent:**
> > 
> > To filter records based on whether related data *exists* or *does not exist* in another table.
> > 
> > **Motivation:**
> > 
> > In relational databases, many decisions hinge on the *presence* or *absence* of related records. Whether we’re identifying customers who haven’t  ordered yet, finding products with suppliers, or excluding items that  appear in another list, we often need to ask “Does a related record  exist?”—and that’s exactly what this pattern helps us solve.
> > 
> > **Also known as:**
> > 
> > - Semi join
> > - Anti join
> > - Subquery filter
> > - Relationship filter
> > 
> > ### Problem structure
> > 
> > We use the Existence Check pattern when:
> > 
> > - We want to test whether related records exist, rather than retrieve their details.
> > - We’re checking for the presence or absence of related data, typically using `EXISTS`, `NOT EXISTS`, or a `LEFT JOIN` followed by a `NULL` check.
> > - We’re answering questions like:
> >     - “Which items have matching records in another table?”
> >     - “Which records lack associated data?”
> >     - “Are there any rows in this group that meet a related condition?”
> > - Look for keywords like: “has/doesn’t have,” “exists,” “no matching record,”
> > “missing relationship,” or “any related row” to identify when this
> > pattern applies.
> > 
> > ```sql
> > -- EXISTS form
> > SELECT ...
> > FROM   MainTable m
> > WHERE  EXISTS (
> >         SELECT 1
> >         FROM RelatedTable r
> >         WHERE r.foreign_key = m.primary_key
> >        );
> > 
> > -- NOT EXISTS form
> > SELECT ...
> > FROM   MainTable m
> > WHERE  NOT EXISTS (
> >         SELECT 1
> >         FROM RelatedTable r
> >         WHERE r.foreign_key = m.primary_key
> >        );
> > ```
> 
> > [!note]+ Deduplication
> > **Intent:**
> > 
> > To remove or filter out duplicate records from a table or result set while preserving only one desired version of each duplicate group.
> > 
> > **Motivation:**
> > 
> > Duplicate data leads to inaccurate calculations and cluttered reports.
> > 
> > Whether we're calculating the number of unique customers, fetching the most recent order, or displaying unique product listings, eliminating duplicates is often a necessary step. Let’s say we want to list the latest purchase made by each customer.
> > 
> > If we don’t de-duplicate properly, we may show multiple purchases per customer, making the result unreliable.
> > 
> > **Also known as:**
> > 
> > - Distinct filter
> > - Unique row selection
> > - Row Deduplication
> > 
> > ### Structure
> > 
> > The Deduplication pattern typically follows one of these approaches:
> > 
> > 1. `DISTINCT` to remove complete row duplicates.
> > 2. `GROUP BY` to group duplicate rows by key and apply aggregation.
> > 3. `ROW_NUMBER()` or `RANK()` window functions to keep a single preferred row per group.
> > 4. `EXISTS` or `NOT EXISTS` to exclude rows that are not the latest/first per group.
> > 
> > ### Problem structure
> > 
> > We use Deduplication when we:
> > 
> > - We have duplicate rows in a table or result set.
> > - We want to group by one or more columns and keep only one row per group.
> > - We need to decide which row to keep based on specific criteria (e.g., latest date, lowest price, highest score).
> > - We're joining or importing data and want to prevent duplication in the final result.
> > - Look for keywords like: “remove duplicates,” “keep the latest,” “distinct
> > rows,” “one record per group,” or “filter duplicates” to identify when
> > this pattern applies.
> 
> > [!note]+ Pattern search
> 

> [!note]+ Comparison
> > [!note]+ Set compare
> > **Intent:**
> > 
> > To compare two sets of rows, either from the same table or different tables, to find:
> > 
> > - Matches
> > - Differences
> > - Items present in one but not the other
> > 
> > **Motivation:**
> > 
> > We often need to answer questions like:
> > 
> > - Which customers bought last month but not this month?
> > - Which products have changed prices?
> > - Which orders haven’t been shipped yet?
> > 
> > In all these cases, we’re comparing two sets and looking for overlap or gaps between them.
> > 
> > **Also known as:**
> > 
> > - Data siff
> > - Set delta
> > - A vs. B Compare
> > 
> > ### Structure
> > 
> > There are three common structures for set comparison:
> > 
> > 1. `EXISTS` / `NOT EXISTS` Compare two sets using `EXISTS` to test presence.
> > 2. `JOIN`s with `NULL` check Use `LEFT JOIN` or `FULL OUTER JOIN` to find mismatches.
> > 3. `EXCEPT` / `INTERSECT` (if supported) Use set operators for clean, intuitive comparison between queries.
> > 
> > ### Problem structure
> > 
> > We use the Set compare pattern when:
> > 
> > - We’re working with two versions of data (e.g., current vs. past).
> > - We’re comparing two related datasets (e.g., products vs. orders).
> > - We want to analyze differences or similarities between two groups (e.g., referred vs. non-referred customers).
> > - We’re answering questions like:
> >     - What’s changed?
> >     - What’s missing?
> >     - What’s the overlap?
> > - Look for keywords like: “compare with,” “differences,” “changes,” “missing
> > data,” or “intersection/overlap” to identify when this pattern applies.
> 
> > [!note]+ Join variant
> > **Intent:**
> > 
> > To connect rows in non-standard ways by comparing values within the same table, excluding matches, or using inequality conditions.
> > 
> > **Motivation:**
> > 
> > Standard `INNER JOIN` and `LEFT JOIN` operations are powerful, but they don’t always get the job done. When we need to find unmatched records, relate rows within the same table, or compare ranges, we turn to join variants.
> > 
> > **Also known as:**
> > 
> > - Self join: Reflexive join
> > - Anti join: Exclusion join
> > - Non-equi join: Inequality join
> > 
> > ### Structure
> > 
> > **1. Self join: **Used to relate a table to itself. This is helpful when rows are connected by a parent-child, referral, or comparison relationship.
> > 
> > **2. Anti join: **Used to find records in one table *not* matched by another. Typically implemented using `LEFT JOIN ... WHERE other_table.column IS NULL` or `NOT EXISTS`.
> > 
> > **3. Non-Equi Join: **Used when the join condition involves inequality (`<`, `>`, `<=`, `>=`) instead of `=`. Often applied in range-based joins.
> > 
> > ### Problem structure
> > 
> > We use the Join Variants pattern when:
> > 
> > - We need to handle more specialized types of joins beyond basic equality matches.
> > - We use a self join to compare rows within the same table using a related key.
> > - We use an anti join to identify rows in one table that don’t have matches in another (e.g., using `LEFT JOIN` + `WHERE NULL`, or `NOT EXISTS`).
> > - We use a non-equi join when we need to join tables based on inequality conditions (e.g., `<`, `>`, `BETWEEN`).
> > - Look for keywords like: “match within the same table,” “no matching record,” “range-based join,” or “compare across rows” to identify when this
> > pattern applies.
> 
> > [!note]+ Nested query
> > **Intent:**
> > 
> > Use a query inside another query to perform conditional logic, filtering, or calculations based on dynamic results.
> > 
> > **Motivation:**
> > 
> > Sometimes we don’t know the value we need to filter or compare against ahead of time. Nested queries allow us to compute this value on the fly and use 
> > it directly in our outer query. This is key for writing flexible, reusable, and intelligent SQL.
> > 
> > **Also known as:**
> > 
> > - Subqueries
> > - Inner Queries
> > - Correlated Subqueries (for row-wise comparisons)
> > 
> > ### Problem structure
> > 
> > We use the Nested Query pattern when:
> > 
> > - We need to dynamically identify a value or set of values (e.g., max price, top customer, latest date).
> > - We write a subquery to compute that value or result set.
> > - We use the subquery in the outer query to filter, compare, or compute additional logic.
> > - We choose between a scalar subquery (single value) or a table subquery (multiple rows/columns) depending on the use case.
> > - Look for keywords like: “based on max,” “use result from another query,”
> > “latest record,” “top item,” or “dynamic filter” to identify when this
> > pattern applies.
> > 
> > ```sql
> > SELECT ...
> > FROM   ...
> > WHERE  column = (SELECT MAX(column) FROM table);
> > 
> > SELECT ...
> > FROM   ...
> > WHERE  column IN (SELECT column FROM table WHERE condition);
> > ```
> > 

> [!note]+ Sequencing & Hierarchical
> > [!note]+ Rank and Row
> > **Intent:**
> > 
> > To assign a position to each row based on a specific order, optionally grouped by categories.
> > 
> > **Motivation:**
> > 
> > There are many real-world scenarios where we need to identify the *first*, *top*, or *ranked* items in a dataset. For example:
> > 
> > - What are the top 3 best-selling products per category?
> > - Which orders were placed first by each customer?
> > - Who are the top 5 VIP customers by loyalty points?
> > 
> > SQL’s ranking functions allow us to answer these questions cleanly without subqueries or procedural loops.
> > 
> > **Also known as:**
> > 
> > - Ranking Functions
> > - Row Numbering
> > - Top-N per Group
> > 
> > ### Problem Structure
> > 
> > We use the Rank and Row pattern when:
> > 
> > - We need to assign a rank or row number to each record within a group.
> > - We define how records should be grouped using `PARTITION BY`.
> > - We specify the order within each group using `ORDER BY`.
> > - We use ranking functions like `ROW_NUMBER()`, `RANK()`, or `DENSE_RANK()` to assign positions.
> > - We filter on rank when we want only the top N records per group.
> > - Look for keywords like: “top N,” “rank within group,” “first/last per group,” “row number,” or “position in sorted group” to identify when this pattern applies.
> > 
> > ```sql
> > SELECT ...,
> >        RANK() OVER (PARTITION BY group_column ORDER BY sort_column DESC) AS rank_value,
> >        ROW_NUMBER() OVER (PARTITION BY group_column ORDER BY sort_column DESC) AS row_num,
> >        DENSE_RANK() OVER (PARTITION BY group_column ORDER BY sort_column DESC) AS dense_rank_value
> > FROM   table_name
> > 
> > --Write an SQL query to return each product's name, category, monthly sales, and its sales rank within its category (1 = highest sales).
> > SELECT p.ProductName,
> >        c.CategoryName,
> >        p.MonthlySales,
> >        RANK() OVER (PARTITION BY c.CategoryID ORDER BY p.MonthlySales DESC) AS sales_rank
> > FROM   Products p
> > JOIN   Categories c ON p.CategoryID = c.CategoryID;
> > 
> > --Find the rank of customers by loyalty points.
> > SELECT CustomerName,
> >        LoyaltyPoints,
> >        DENSE_RANK() OVER (ORDER BY LoyaltyPoints DESC) AS loyalty_rank
> > FROM   Customers;
> > 
> > 
> > ```
> 
> > [!note]+ Recursive Tree
> > **Intent:**
> > 
> > To retrieve hierarchical, parent-child, or tree-structured data using recursive queries.
> > 
> > **Motivation:**
> > 
> > Hierarchical relationships are everywhere in databases: employee-manager structures, referral systems, category-subcategory setups, and more. These relationships can't be fully explored with a simple join, especially when they go multiple levels deep. We need a pattern that can expand a tree-like structure as far as it goes. Recursive queries help us follow  these chains cleanly and efficiently.
> > 
> > **Also known as:**
> > 
> > - Hierarchical queries
> > - Tree traversal
> > - Parent-child expansion
> > - Recursive CTEs
> > 
> > ### Problem structure
> > 
> > We use the Recursive Tree pattern when:
> > 
> > - We need to traverse hierarchical or tree-structured data (e.g., categories, org charts, comment threads).
> > - We start with a base case (anchor query) that selects the top-level or root nodes.
> > - We use a recursive query that repeatedly joins the base result with itself to move through levels of the hierarchy.
> > - The recursion continues until no more child records are found.
> > - Look for keywords like: “hierarchy,” “levels,” “parent-child,” “nested structure,” or “walk the tree” to identify when this pattern applies.
> > 
> > ```sql
> > WITH RECURSIVE TreeCTE (id, parent_id, level) AS (
> >     -- Anchor member: starting point
> >     SELECT id, parent_id, 1 AS level
> >     FROM   SomeTable
> >     WHERE  parent_id IS NULL  -- or other base condition
> > 
> >     UNION ALL
> > 
> >     -- Recursive member: self-join on CTE
> >     SELECT     child.id, child.parent_id, level + 1
> >     FROM       SomeTable AS child
> >     INNER JOIN TreeCTE AS parent ON child.parent_id = parent.id
> > )
> > SELECT * FROM TreeCTE;
> > 
> > --Customer referral network
> > WITH RECURSIVE ReferralTree AS (
> >     -- Anchor: Start from customer ID 1
> >     SELECT CustomerID,
> >            CustomerName,
> >            ReferralID,
> >            0 AS Level
> >     FROM   Customers
> >     WHERE  CustomerID = 1
> > 
> >     UNION ALL
> > 
> >     -- Recursive: Find customers referred by previous level
> >     SELECT     c.CustomerID,
> >                c.CustomerName,
> >                c.ReferralID,
> >                rt.Level + 1
> >     FROM       Customers c
> >     INNER JOIN ReferralTree rt ON c.ReferralID = rt.CustomerID
> > )
> > SELECT * FROM ReferralTree;
> > 
> > 
> > 
> > --Show all referral chains of customer 1 with customer names instead of IDs.
> > 
> > WITH RECURSIVE NamedPath AS (
> >   SELECT CustomerID, ReferralID, CustomerName, CAST(CustomerName AS CHAR(200)) AS Path
> >   FROM   Customers WHERE CustomerID = 1
> > 
> >   UNION ALL
> > 
> >   SELECT c.CustomerID, c.ReferralID, c.CustomerName,
> >          CONCAT(np.Path, ' -> ', c.CustomerName)
> >   FROM   Customers c
> >   JOIN   NamedPath np ON c.ReferralID = np.CustomerID
> > )
> > SELECT * FROM NamedPath;
> > 
> > +------------+------------+---------------+---------------------------------------------------+
> > | CustomerID | ReferralID | CustomerName  | Path                                              |
> > +------------+------------+---------------+---------------------------------------------------+
> > |          1 |       NULL | John Doe      | John Doe                                          |
> > |          3 |          1 | Alice Johnson | John Doe -> Alice Johnson                         |
> > |          6 |          1 | David Clark   | John Doe -> David Clark                           |
> > |          9 |          1 | Grace Hill    | John Doe -> Grace Hill                            |
> > |         15 |          1 | Mia Owens     | John Doe -> Mia Owens                             |
> > |         18 |          1 | Peter Roberts | John Doe -> Peter Roberts                         |
> > |         11 |          3 | Ivy King      | John Doe -> Alice Johnson -> Ivy King             |
> > |         25 |          3 | Wendy Young   | John Doe -> Alice Johnson -> Wendy Young          |
> > |         22 |         11 | Tina Van      | John Doe -> Alice Johnson -> Ivy King -> Tina Van |
> > +------------+------------+---------------+---------------------------------------------------+
> > 
> > ```