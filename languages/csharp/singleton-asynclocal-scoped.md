---
status: learning
tags: [languages, csharp]
updated: 2026-12
---

# Singleton, AsyncLocal, and Scoped Lifetimes
Singleton: Creates a single instance of service for the entire application lifetime and shared across all requests. More efficient, but traditionally does not allow for request specific state
Scoped: Creates a new instance of the service for each request/scope. It is greater for maintaining request-specific state, but it can be less efficient if the service is used frequently across many requests
AsyncLocal: Provides a way to store data that's local to a logical async flow
Singleton with AsyncLocal instead of Scoped is to achieve better performance while maintaining the ability to have request-specific data
    Performance: Created once and reused ⇒ generally more efficient than creating new instances for each request (as with Scope services)
    Memory usage: Singleton typically use less memory as there is one instance, whereas Scoped create new instances of each request
    Cross-cutting concern: Some services might need to be available throughput the application but still require request-specific data. AsyncLocal in a Singleton can achieve this
Singleton with AsyncLocal where:
    Serivce is used very frequently across requests
    Service is expensive to construct
    Maintain some global state along side request-specific state
