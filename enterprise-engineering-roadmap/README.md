# Enterprise Engineering Learning Roadmap

Eight phases forming a decision-oriented engineering knowledge base, from relational foundations to governed AI systems. The SQL Server series is already authored; the remaining phases are proposed learning and authoring plans.

## Phase index

| Phase | Roadmap | Guides | Status |
|---|---|---:|---|
| 01 | [SQL Server Engineering](01-sql-server-engineering-roadmap.md) | 14 | Authored; verification pending |
| 02 | [Backend Engineering](02-backend-engineering-roadmap.md) | 20 | Planned |
| 03 | [Distributed Systems Engineering](03-distributed-systems-engineering-roadmap.md) | 18 | Planned |
| 04 | [Enterprise Security Engineering](04-enterprise-security-engineering-roadmap.md) | 15 | Planned |
| 05 | [Cloud & Infrastructure Engineering](05-cloud-infrastructure-engineering-roadmap.md) | 15 | Planned |
| 06 | [Platform Engineering & SRE](06-platform-engineering-sre-roadmap.md) | 15 | Planned |
| 07 | [Software Architecture & Governance](07-software-architecture-governance-roadmap.md) | 15 | Planned |
| 08 | [AI Engineering & Agentic Systems](08-ai-engineering-agentic-systems-roadmap.md) | 16 | Planned |
| | **Total** | **128** | **14 authored / 114 planned** |

## Dependency map

```mermaid
flowchart TD
  P1[01 SQL Server] --> P2[02 Backend]
  P2 --> P3[03 Distributed systems]
  P2 --> P4[04 Security]
  P2 --> P5[05 Cloud and infrastructure]
  P4 --> P5
  P3 --> P6[06 Platform and SRE]
  P5 --> P6
  P6 --> P7[07 Architecture and governance]
  P4 --> P8[08 AI and agentic systems]
  P7 --> P8
```

Security and architecture governance are cross-cutting concerns: apply their foundational principles from the first phase rather than deferring them until their dedicated study. The diagram shows recommended learning progression, not rigid prerequisites.

## Shared technology baseline

| Area | Proposed baseline |
|---|---|
| Database | SQL Server 2022, compatibility level 160 (existing handbook) |
| Backend | C#, supported .NET LTS and ASP.NET Core; EF Core / Dapper |
| Integration | RabbitMQ or Azure Service Bus; Redis for appropriate caching |
| Infrastructure | Docker, Kubernetes when justified, Terraform or Bicep |
| Delivery | GitHub Actions or Azure DevOps |
| Observability | OpenTelemetry and suitable metrics/logs/traces backends |
| Tests | xUnit, Testcontainers, contract and architecture tests |
| AI | Provider-neutral model gateway, retrieval, structured tools and evaluation |

These are proposed defaults, not requirements to deploy every technology. Select specific supported versions and vendors after checking official references, licensing and workload needs.

## Guide authoring standard

Every decision guide follows these 12 sections:

1. Core principles and mental models
2. Architecture and internal mechanisms
3. Capability comparison matrices
4. Decision trees and selection criteria
5. Practical implementation examples
6. Enterprise scenarios
7. Performance, security and operations
8. Best practices and anti-patterns
9. Testing and validation
10. Production readiness checklist
11. Architecture Decision Record
12. Official references and further reading

Each guide should include decision criteria, comparison tables, relevant Mermaid diagrams, runnable or clearly labeled illustrative examples, enterprise scenarios, expected outcomes, verification evidence, and a proposed ADR. Separate authored, statically reviewed, executed and production-approved status.

## Working method

1. Choose the next guide and confirm its scope, prerequisites and technology baseline.
2. Research official sources and document trade-offs.
3. Author the guide and design a reproducible isolated laboratory.
4. Review examples, run tests, record actual results and revise.
5. Link the guide into the phase roadmap, update the evidence status and capstone.

## Cross-phase capstone

Evolve one synthetic banking platform: authoritative ledger (01), modular API (02), distributed payment processing (03), security controls (04), infrastructure (05), reliable delivery and operations (06), architectural governance (07), and a constrained engineering assistant (08). Keep financial correctness, tenant isolation, security and recovery explicit at each step.

## Scope and status

The phase lengths and topics beyond the previously agreed SQL Server and Backend sequences are proposed editorial decisions. No completion dates are assumed. A guide being authored does not establish production readiness, and this roadmap does not certify any system. Official starting links are provided in each phase; they have not been live-verified for this planning artifact.
