---
status: learning
tags: [roadmaps, master-curriculum]
updated: 2026-12
---

# Phase-by-Phase Topic Catalog

A broad, structured checklist of topics organized from core foundations to advanced architecture. It is lighter than the [34-Pillar Master Curriculum](01-34-pillar-curriculum.md) and is designed to plug directly into the `[INSERT TOPIC]` placeholder of the [7-Step Mastery Pipeline](02-mastery-pipeline.md).

## Phase overview

| Phase | Theme | Maps to pillars |
|---|---|---|
| 1 | Technical & CS Fundamentals | 1–6 |
| 2 | Software Engineering & Backend Development | 2–4, 8, 22 |
| 3 | Databases & Data Engineering | 7–11 |
| 4 | Cloud, DevOps & Infrastructure | 19–20, 23 |
| 5 | System Design & Solution Architecture | 12–17, 24–28 |
| 6 | AI Engineering & MLOps | 29–34 |

## Phase 1: Technical & CS Fundamentals (The Foundation)

Start here to understand how computers, networks, and operating systems actually work under the hood.

- Computer Architecture & Operating Systems (Processes, threads, memory management, file systems, Linux internals)
- Computer Networking & Protocols (OSI/TCP-IP models, DNS, HTTP/HTTPS, TLS/SSL, routing, BGP, load balancing)
- Linux & Bash Scripting (Permissions, systemd, networking tools, process monitoring, shell automation)
- Git & Version Control Internals (Branching strategies, rebasing, object storage, CI/CD workflows)

## Phase 2: Software Engineering & Backend Development

Learn how to write clean, maintainable, production-grade applications and APIs.

- Data Structures & Algorithms (Arrays, hash maps, trees, graphs, big-O complexity, problem-solving)
- Programming Language Deep-Dive (e.g., Python Internals, Golang Concurrency, TypeScript/Node.js, or Java/Spring Boot)
- API Design & Communication (RESTful APIs, GraphQL, gRPC, WebSockets, authentication/OAuth2/JWT)
- Software Design Patterns & Clean Architecture (SOLID principles, dependency injection, testing, refactoring, Domain-Driven Design)

## Phase 3: Databases & Data Engineering

Understand how data is stored on disk, queried efficiently, and moved at scale.

- Relational Databases & SQL Internals (PostgreSQL/MySQL, ACID, indexing, B-trees, query optimization, transactions, isolation levels)
- NoSQL & Specialized Databases (Redis/caching, MongoDB/document stores, Cassandra/wide-column, time-series databases)
- Data Engineering & Streaming (Apache Kafka, message queues, ETL/ELT pipelines, data lakes vs. data warehouses)

## Phase 4: Cloud, DevOps & Infrastructure

Learn how to package, deploy, automate, and observe applications in production.

- Containers & Orchestration (Docker internals, Kubernetes architecture, service meshes, Helm)
- Infrastructure as Code (IaC) (Terraform, OpenTofu, CloudFormation, Ansible)
- CI/CD & DevSecOps (GitHub Actions, GitLab CI, automated testing pipelines, secrets management, IAM security)
- Observability & Site Reliability Engineering (SRE) (Prometheus, Grafana, OpenTelemetry, distributed tracing, logging, chaos engineering)

## Phase 5: System Design & Solution Architecture

Combine everything above to design scalable, resilient, cost-effective systems.

- Distributed Systems Fundamentals (CAP theorem, consensus algorithms/Raft, replication, sharding/partitioning, distributed locks)
- High-Level System Design (Designing URL shorteners, rate limiters, chat systems, payment gateways, video streaming)
- Solution Architecture & Cloud Patterns (Event-driven architecture, microservices vs. modular monoliths, disaster recovery, FinOps/cost optimization, multi-region failover)

## Phase 6: AI Engineering & MLOps

Build and deploy intelligent applications on top of modern software and cloud stacks.

- Machine Learning & Deep Learning Foundations (Linear algebra basics, PyTorch, neural networks, transformers, tokenization)
- Applied LLM & GenAI Engineering (Prompt engineering, Retrieval-Augmented Generation (RAG), vector databases, embeddings, function calling)
- AI Agents & Orchestration (LangGraph, agentic workflows, tool use, memory management, evaluation/guardrails)
- MLOps & AI Infrastructure (Model fine-tuning, vLLM/inference optimization, GPU scaling, model monitoring, Azure OpenAI / AWS Bedrock)

## Suggested learning order (if starting from scratch)

1. Networking + Linux → Gives you the mental model of how machines talk.
2. One Language (Python or Go) + SQL/PostgreSQL → Lets you build real backend apps.
3. Docker + Cloud Basics + API Design → Lets you deploy your apps to the real world.
4. System Design + Distributed Systems → Teaches you how to scale those apps.
5. Applied AI Engineering (RAG, Vector DBs, Agents) → Adds modern AI capabilities onto your solid engineering base.

## Related

- [34-Pillar Master Curriculum](01-34-pillar-curriculum.md): canonical deep pillar list and role mapping.
- [Five-Stage Career Roadmap](03-five-stage-roadmap.md): sequenced stage plan with capstones.
- [7-Step Mastery Pipeline](02-mastery-pipeline.md): study workflow for any topic chosen from this catalog.
