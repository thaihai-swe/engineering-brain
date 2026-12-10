---
status: learning
tags: [system-design, architecture]
updated: 2026-12
---

# Enterprise Architecture Taxonomy

Enterprise Architecture
  ├── Business Architecture
  │     ├── Business Strategy & Goals
  │     ├── Operating Model
  │     ├── Capability Mapping
  │     ├── Value Stream Mapping
  │     └── Business Process Management (BPM)
  ├── Data Architecture
  │     ├── Data Modelling
  │     │     ├── Conceptual / Logical / Physical Models
  │     │     ├── Entity-Relationship (ER) Modelling
  │     │     └── Dimensional Modelling (Star/Snowflake Schema)
  │     ├── Data Governance
  │     │     ├── Data Quality
  │     │     ├── Data Lineage
  │     │     └── Master Data Management (MDM)
  │     ├── Data Pipelines & ETL/ELT
  │     ├── Data Warehouse & Data Lake
  │     ├── Data Mesh
  │     └── Analytics & BI
  ├── Security Architecture
  │     ├── Identity & Access Management (IAM)
  │     │     ├── Authentication & Authorisation
  │     │     ├── Single Sign-On (SSO)
  │     │     └── Privileged Access Management (PAM)
  │     ├── Zero Trust Architecture
  │     ├── Application Security (AppSec)
  │     ├── Network Security
  │     ├── Data Security & Encryption
  │     ├── Compliance & Risk Management
  │     │     ├── GDPR / Data Privacy
  │     │     ├── ISO 27001
  │     │     └── SOC 2
  │     └── Security Operations (SecOps)
  ├── Network Architecture
  │     ├── DNS & Domain Management
  │     ├── CDN (Content Delivery Network)
  │     ├── Load Balancing
  │     ├── VPN & Private Networking
  │     ├── Firewall & WAF
  │     ├── VPC & Network Segmentation
  │     └── SD-WAN
  └── Solution Architecture
        ├── Cloud Architecture
        │     ├── Cloud Service Models
        │     │     ├── IaaS / PaaS / SaaS
        │     │     └── FaaS (Serverless)
        │     ├── Cloud Deployment Models
        │     │     ├── Public Cloud
        │     │     ├── Private Cloud
        │     │     ├── Hybrid Cloud
        │     │     └── Multi-cloud
        │     ├── Cloud-native Design
        │     │     ├── 12-Factor App
        │     │     └── Cloud Design Patterns
        │     ├── Cloud Provider Services
        │     │     ├── Compute (EC2, GCE, Azure VM)
        │     │     ├── Storage (S3, GCS, Blob)
        │     │     ├── Managed Databases (RDS, Cloud SQL)
        │     │     └── Managed Kubernetes (EKS, GKE, AKS)
        │     └── FinOps (Cloud Cost Optimisation)
        ├── Integration Architecture
        │     ├── API Design & Management
        │     │     ├── REST
        │     │     ├── GraphQL
        │     │     ├── gRPC
        │     │     └── API Gateway & Lifecycle Management
        │     ├── Event-driven Integration
        │     │     ├── Message Queues (Kafka, RabbitMQ)
        │     │     └── Pub/Sub
        │     ├── Enterprise Service Bus (ESB)
        │     ├── ETL / Data Integration
        │     └── Webhook & Polling Patterns
        └── System Architecture
              ├── Application Architecture
              │     ├── Monolith
              │     ├── Modular Monolith
              │     ├── Microservices
              │     ├── Serverless
              │     ├── Micro-frontends
              │     └── Backend for Frontend (BFF)
              ├── Infrastructure Architecture
              │     ├── Containerisation
              │     │     ├── Docker
              │     │     └── Kubernetes (K8s)
              │     ├── Infrastructure as Code (IaC)
              │     │     ├── Terraform
              │     │     ├── Pulumi
              │     │     └── CloudFormation
              │     ├── Platform Engineering
              │     │     ├── Internal Developer Platform (IDP)
              │     │     └── Developer Experience (DevEx)
              │     ├── CI/CD Pipelines
              │     │     ├── Continuous Integration
              │     │     ├── Continuous Delivery
              │     │     └── GitOps
              │     └── Deployment Strategies
              │           ├── Blue-Green Deployment
              │           ├── Canary Deployment
              │           ├── Rolling Deployment
              │           └── Feature Flags
              └── System Design
                    ├── Software Design
                    │     ├── Design Principles
                    │     │     ├── SOLID
                    │     │     ├── DRY / KISS / YAGNI
                    │     │     └── Separation of Concerns
                    │     ├── Design Patterns (GoF)
                    │     │     ├── Creational Patterns
                    │     │     ├── Structural Patterns
                    │     │     └── Behavioural Patterns
                    │     ├── Domain-Driven Design (DDD)
                    │     │     ├── Bounded Context
                    │     │     ├── Aggregates & Entities
                    │     │     ├── Ubiquitous Language
                    │     │     └── Anti-corruption Layer
                    │     ├── Clean Architecture
                    │     ├── Hexagonal Architecture (Ports & Adapters)
                    │     └── Test-Driven Design (TDD / BDD)
                    ├── Architectural Patterns
                    │     ├── Layered Architecture
                    │     ├── Event-driven Architecture (EDA)
                    │     ├── CQRS (Command Query Responsibility Segregation)
                    │     ├── Event Sourcing
                    │     ├── Saga Pattern
                    │     ├── Strangler Fig Pattern
                    │     └── Service Mesh
                    ├── Integration Patterns
                    │     ├── API Gateway
                    │     ├── Message Queues & Brokers
                    │     ├── Pub/Sub Pattern
                    │     ├── Request/Reply Pattern
                    │     └── Outbox Pattern
                    ├── Data Design
                    │     ├── Relational (SQL)
                    │     ├── Non-relational (NoSQL)
                    │     │     ├── Document Store
                    │     │     ├── Key-Value Store
                    │     │     ├── Column Store
                    │     │     └── Graph Database
                    │     ├── Caching Strategies
                    │     │     ├── Write-through / Write-back
                    │     │     ├── Cache Aside
                    │     │     └── CDN Caching
                    │     ├── Sharding & Partitioning
                    │     ├── Replication Strategies
                    │     ├── Indexing
                    │     └── CAP Theorem / BASE vs ACID
                    ├── Security Design
                    │     ├── Auth (OAuth 2.0, OIDC, JWT)
                    │     ├── Secrets Management
                    │     ├── Threat Modelling (STRIDE)
                    │     ├── Principle of Least Privilege
                    │     └── Defence in Depth
                    └── Performance Engineering
                          ├── Scalability
                          │     ├── Horizontal vs Vertical Scaling
                          │     └── Auto-scaling
                          ├── Reliability & Fault Tolerance
                          │     ├── Circuit Breaker
                          │     ├── Retry & Backoff
                          │     ├── Bulkhead Pattern
                          │     └── Chaos Engineering
                          ├── Availability
                          │     ├── High Availability (HA)
                          │     ├── Disaster Recovery (DR)
                          │     └── SLI / SLO / SLA
                          └── Observability
                                ├── Logging
                                ├── Metrics
                                ├── Distributed Tracing
                                └── Alerting
