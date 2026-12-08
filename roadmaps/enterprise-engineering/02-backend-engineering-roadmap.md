---
status: learning
tags: [roadmaps, enterprise-engineering]
updated: 2026-12
---

# Phase 02 — Backend Engineering Roadmap

[Master roadmap](README.md) | Status: **Planned — guide authoring and labs pending**

## Objective and prerequisites

Maintainable application design and reliable APIs.

Prerequisites: 01. Phase numbers indicate recommended dependencies, not mandatory sequential completion.

## Decision guide sequence

Each row is one future or existing decision guide. The evidence column is an implementation target, not an executed result.

| # | Decision guide | Decision scope | Practical evidence | Status |
|---|---|---|---|---|
| 02.01 | Backend Architecture & Design Patterns | Layered, Clean, Hexagonal, Onion, Vertical Slice, modular monolith | Compare two implementations of a payment use case | Planned |
| 02.02 | Domain-Driven Design | Entities, aggregates, value objects and bounded contexts | Enforce account invariants in domain tests | Planned |
| 02.03 | SOLID & Software Design Principles | SOLID, DRY, KISS, YAGNI, cohesion and coupling | Refactor a coupled service and measure dependency changes | Planned |
| 02.04 | Object-Oriented & Functional Design | Composition, inheritance, immutability and pure functions | Implement deterministic fee calculation | Planned |
| 02.05 | Dependency Injection & IoC | Composition roots, lifetimes and dependency management | Test scoped services and lifetime violations | Planned |
| 02.06 | API Design & Architecture | REST, GraphQL, gRPC, versioning and OpenAPI | Publish and test a versioned payment contract | Planned |
| 02.07 | Application Data Access Patterns | Repository, Unit of Work, ORM, Dapper, EF Core | Benchmark and compare SQL access strategies | Planned |
| 02.08 | Application Transaction Management | Transaction boundaries, consistency and idempotency | Reproduce ambiguous commit and safe replay | Planned |
| 02.09 | CQRS & Command Processing | Commands, queries, handlers and pipelines | Implement command validation and separate query model | Planned |
| 02.10 | Domain Events & Event Sourcing | Event streams, projections and replay | Rebuild a projection from ordered events | Planned |
| 02.11 | Application Validation | Input validation, business rules and invariants | Test malformed and invalid payment requests | Planned |
| 02.12 | Exception Handling & Error Contracts | Result patterns, Problem Details and propagation | Map failures to stable public errors | Planned |
| 02.13 | Caching Strategy | Cache-aside, Redis, invalidation and distributed caching | Test stale balance and cache outage scenarios | Planned |
| 02.14 | Concurrency & Asynchronous Programming | Async/await, parallelism and cancellation | Bound concurrency and demonstrate cancellation | Planned |
| 02.15 | Background Jobs & Scheduling | Workers, durable jobs, scheduling and retries | Resume an interrupted settlement job | Planned |
| 02.16 | Application Security | Authentication, authorization, OAuth, OIDC and JWT | Test tenant authorization and token validation | Planned |
| 02.17 | Application Observability | Structured logging, metrics, traces and OpenTelemetry | Correlate a payment across API and SQL | Planned |
| 02.18 | Software Testing Strategy | Unit, integration, contract, E2E and architecture tests | Build a CI test suite with real SQL integration | Planned |
| 02.19 | Performance & Resilience | Profiling, circuit breakers, retries and rate limiting | Load test and inject dependency faults | Planned |
| 02.20 | Enterprise Backend Reference Architecture | Consolidated production banking architecture | Deliver a modular banking API with evidence | Planned |

## Learning milestones

- **M1 — Foundations (guides 01–07):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M2 — Implementation (guides 08–14):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M3 — Production integration (guides 15–20):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.

## Capstone

**Modular banking API backed by SQL Server.** Reuse synthetic banking data and contracts from earlier phases where appropriate. Document component ownership, assumptions, failure modes, tests, and deployment/recovery instructions. Never use real customer data or credentials in laboratories.

## Exit criteria

- [ ] Every guide authored and technically reviewed against relevant official documentation.
- [ ] Practical examples executed in isolated environments; results captured, not inferred.
- [ ] Positive, negative, failure and security tests pass where applicable.
- [ ] Capstone demonstrates the stated phase objective and business invariants.
- [ ] ADRs record alternatives, consequences and review triggers.
- [ ] Production readiness gaps and residual risks are explicitly documented.

## Guide authoring standard

Follow the shared [12-section standard](README.md#guide-authoring-standard). Keep technology versions, assumptions, source links and validation limitations explicit.

## Official starting references

- https://learn.microsoft.com/en-us/aspnet/core/
- https://learn.microsoft.com/en-us/dotnet/architecture/

These are starting points for research, not an exhaustive or version-verified bibliography. Verify specific APIs, support and licensing when authoring each guide.
