---
status: learning
tags: [roadmaps, enterprise-engineering]
updated: 2026-12
---

# Phase 01 — SQL Server Engineering Roadmap

[Master roadmap](README.md) | Status: **14 guides authored; implementation verification remains open**

## Objective and prerequisites

Relational correctness, performance and recovery.

Prerequisites: Basic SQL, relational concepts and an isolated SQL Server environment. Phase numbers indicate recommended dependencies, not mandatory sequential completion.

## Decision guide sequence

Each row is one future or existing decision guide. The evidence column is an implementation target, not an executed result.

| # | Decision guide | Decision scope | Practical evidence | Status |
|---|---|---|---|---|
| 01.01 | Programmability Objects | Views, procedures, functions, triggers and constraints | Implement controlled database APIs and negative integrity tests | Authored |
| 01.02 | Indexing Strategy | Rowstore, columnstore, filtered and covering indexes | Compare actual plans and write overhead | Authored |
| 01.03 | Query Optimization & Execution Plans | Statistics, cardinality, parameter sensitivity and grants | Measure IO, CPU and regressions | Authored |
| 01.04 | Transactions, Isolation & Concurrency | ACID, RCSI, snapshot, locking and deadlocks | Run two-session anomaly experiments | Authored |
| 01.05 | Database Design & Data Modeling | Normalization, keys, constraints, temporal history | Build tenant-scoped banking schema | Authored |
| 01.06 | Error Handling & Transaction Management | TRY/CATCH, ownership, savepoints and retry | Inject transfer failure and verify rollback | Authored |
| 01.07 | Database Security & Access Control | RBAC, RLS, signing, encryption and audit | Prove denied access and key recovery | Authored |
| 01.08 | Temporary Data & Query Materialization | CTEs, temp tables, TVPs and tempdb | Compare plans and working-set costs | Authored |
| 01.09 | Data Partitioning & Scalability | Partition switching, compression and sharding | Reconcile switched partitions | Authored |
| 01.10 | Database Integration Patterns | CDC, CT, outbox, inbox and sagas | Recover checkpoints and deduplicate messages | Authored |
| 01.11 | Database Observability & Troubleshooting | Query Store, DMVs, XE and SLOs | Diagnose blocking and plan regression | Authored |
| 01.12 | Database DevOps & Schema Evolution | DACPAC, migrations and expand-contract | Rehearse compatible upgrade and recovery | Authored |
| 01.13 | High Availability & Disaster Recovery | Backups, AG, FCI, log shipping and RPO/RTO | Restore and reconcile financial records | Authored |
| 01.14 | Enterprise Database Architecture | OLTP, OLAP, HTAP, DDD and data ownership | Integrate ledger, outbox and read models | Authored |

## Learning milestones

- **M1 — Foundations (guides 01–05):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M2 — Implementation (guides 06–10):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M3 — Production integration (guides 11–14):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.

## Capstone

**Recoverable tenant-scoped financial ledger.** Reuse synthetic banking data and contracts from earlier phases where appropriate. Document component ownership, assumptions, failure modes, tests, and deployment/recovery instructions. Never use real customer data or credentials in laboratories.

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

- https://learn.microsoft.com/en-us/sql/

These are starting points for research, not an exhaustive or version-verified bibliography. Verify specific APIs, support and licensing when authoring each guide.

## Existing handbook

The 14 SQL Server guides were authored in the preceding series. SQL Server 2022 / compatibility level 160 was the shared baseline. Their live SQL and Mermaid execution verification remains outstanding. This roadmap does not duplicate the full guides.
