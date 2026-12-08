---
status: learning
tags: [systems, concurrency]
updated: 2026-12
---

# Out of Order Concurrency Handling
Validation at consumer
**Handling out of order event**: updated message don't arrive in desired time
    Check  flag and message get out of order
    Log
    Skip and commit kafka message
    Save event to database
    Out of order message should be ignored: event notication/upserted,replicate. Dropping outdated message should not result in consistency
    Outdated message could result in data inconsistency, domain to need process and recover:
**Handling concurrency conflicts: **updates are sent by multiple producers for the same record at the sametime
| Canh handle concurrency update | Can not handle concurrency update |
| --- | --- |
| Decide the base approach to handle concurrency update | Skip, commit Kafka message<br>Log<br>Save event to database |
