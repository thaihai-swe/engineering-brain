---
Tags:
---
# idempotent-handling
> [!note]+ Definition
> It guarantees that a specific request can be retried many times without side effects.
> 
> That means a specific request gets processed exactly once even after many retries.

> [!note]+ Reason:
> Server error
> ![](images/idempotent-handling-01.png)
> 
> Network error
> ![](images/idempotent-handling-02.png)