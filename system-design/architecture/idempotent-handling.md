---
status: learning
tags: [system-design, architecture]
updated: 2026-12
---

# Idempotent Handling

## Definition

It guarantees that a specific request can be retried many times without side effects.

That means a specific request gets processed exactly once even after many retries.

## Reason:

Server error
![](assets/idempotent-handling-01.png)

Network error
![](assets/idempotent-handling-02.png)
