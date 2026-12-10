---
status: learning
tags: [databases, sql]
updated: 2026-12
---

# SQL Filtering
<!-- Column 1 -->
**IN**
Inner query is Executed first, the list of values obtained as its result is used by outer query. Inner query is executed for only once
<!-- Column 2 -->
**EXIST**
The first row of the outer query is selected, then the inner query is executed, the outer query output uses this result for checking.
This process of inner query execution repeat as many number of times as there are outer query rows.
That is if there are ten rows that can result from outer query, the inner query is executed that many number of times
Having and Where ⇒ Where is used to filter out BEFORE aggregation takes place
Can we delete record from more than one table ⇒ CAN
CONSTRAINT or TRIGGER fire first ⇒ CONSTRAINT
SEQUENCE ⇒ is a database object that auto generates continuous unique numbers ⇒ used when need to populate column with unique columns
WITH clause ⇒ execute sub query once and can reference it multiple times in the main query
**TRANSION**
    Is unit of work
    If a transaction is successful all of data modifications made during transaction are commited and become a permanent part of the database
    If a transaction encounters errors and must be cancelled or rolled back
**ACID**
![](assets/filter-02.png)
![](assets/filter-01.png)
**DATABASE LOCK**
    Is used when multiple users access a database concurrently
    This prevents data from being invalid or corrupted when users try to read while others write database
