---
status: learning
tags: [systems, cs-and-systems-engineering]
updated: 2026-12
---

# 🏛️ MASTER COMPUTER SCIENCE & SYSTEMS ENGINEERING ROADMAP
## *The Definitive Silicon-to-AI Planetary Systems Engineering Curriculum (15 Pillars)*

---

```
========================================================================================================================
       __  __           _____ _______ ______ _____     _______     _______ _______ ______ __  __  _____ 
      |  \/  |   /\    / ____|__   __|  ____|  __ \   / ____\ \   / / ____|__   __|  ____|  \/  |/ ____|
      | \  / |  /  \  | (___    | |  | |__  | |__) | | (___  \ \_/ / (___    | |  | |__  | \  / | (___  
      | |\/| | / /\ \  \___ \   | |  |  __| |  _  /   \___ \  \   / \___ \   | |  |  __| | |\/| |\___ \ 
      | |  | |/ ____ \ ____) |  | |  | |____| | \ \   ____) |  | |  ____) |  | |  | |____| |  | |____) |
      |_|  |_/_/    \_\_____/   |_|  |______|_|  \_\ |_____/   |_| |_____/   |_|  |______|_|  |_|_____/  
                             THE GRAND 15-PILLAR ARCHITECTURE: SILICON TO AI SYSTEMS
========================================================================================================================
```

> **Target Audience:** Senior (L5), Staff (L6), and Principal (L7+) Software Engineers, Systems Architects, Infrastructure Leads, and Engineering Fellows targeting Tier-1 Technology Companies (Google, Meta, OpenAI, Anthropic, Netflix, Apple, Microsoft, Amazon, Stripe, Databricks).  
> **Pedagogical Standard:** Every pillar follows strict **5W1H Taxonomies**, **Mechanical Sympathy**, **Formal Mathematical Invariants**, **Bitfield / Memory Layouts**, **Visual Traces**, **5-Dimension Production Operations**, and **20–30s Spoken Interview Drills**.  
> **Architecture Directory:** All 15 dedicated specifications and production codebases are housed in [`CS_AND_SYSTEMS_ENGINEERING/`](./).

---

## 🧭 EXECUTIVE CURRICULUM DIRECTORY & 15-PILLAR REGISTRY

The curriculum is modularized into 17 dedicated, publication-grade engineering specifications totaling **>18,000 lines** of verified systems content, mathematical proofs, and runnable code in C99, C++20, Go, C# .NET 9, and Python 3.11.

| # | Module / Pillar | Scope & Key Focus Areas | Dedicated Specification File |
|:---:|---|---|---|
| **00** | **Manifesto & Pedagogical Framework** | Mechanical Sympathy, 5W1H Systems Framework, Visual-First Standards, 20–30s Senior Spoken Interview Protocols | [00_MANIFESTO_AND_PEDAGOGICAL_FRAMEWORK.md](00-manifesto-and-pedagogical-framework.md) |
| **01** | **Pillar 1: Hardware Sympathy & Silicon** | CPU Pipelines, Branch Prediction (TAGE, `cmov`), Memory Latencies, False Sharing, MESI/MOESI Coherence, x86 TSO vs ARM Weak Ordering, SIMD AVX-512 | [PILLAR_01_COMPUTER_ARCHITECTURE_AND_HARDWARE_SYMPATHY/ROADMAP.md](01-core-systems/pillar-01-computer-architecture/computer-architecture-roadmap.md) |
| **02** | **Pillar 2: OS & Kernel Internals** | Linux `task_struct`, Context Switch Math, CFS/EEVDF Schedulers, Virtual Memory & 4-Level Paging, Zero-Copy (`sendfile`/`splice`), Linux `io_uring` Rings, Lock-Free Stack | [PILLAR_02_OPERATING_SYSTEMS_AND_KERNEL_INTERNALS/ROADMAP.md](01-core-systems/pillar-02-operating-systems/operating-systems-roadmap.md) |
| **03** | **Pillar 3: Networking & Web Protocols** | Ethernet II, MTU/MSS, IPv4/IPv6, BGP vs OSPF, TCP State Machine, CUBIC vs BBR, Transport HoL Blocking, QUIC/HTTP/3, WebSockets vs SSE, TLS 1.3 ECDHE | [PILLAR_03_NETWORKING_AND_MODERN_WEB_PROTOCOLS/ROADMAP.md](01-core-systems/pillar-03-networking-and-web-protocols/networking-web-protocols-roadmap.md) |
| **04** | **Pillar 4: Database Storage Engines** | Slotted Pages, Buffer Pool 2Q/Clock Sweep, WAL & ARIES Recovery, LSM-Trees (MemTable, Leveled Compaction, Bloom Filters), ACID, Conflict Serializability, SSI | [PILLAR_04_DATABASE_INTERNALS_AND_STORAGE_ENGINES/ROADMAP.md](01-core-systems/pillar-04-database-internals/database-internals-roadmap.md) |
| **05** | **Pillar 5: Distributed Consensus** | CAP & PACELC Theorems, FLP Impossibility, Lamport/Vector Clocks, TrueTime, Raft Protocol & Safety Invariants, Multi-Paxos, 2PC vs Saga Orchestration, CRDTs | [PILLAR_05_DISTRIBUTED_SYSTEMS_AND_CONSENSUS/ROADMAP.md](02-distributed-and-design/pillar-05-distributed-systems-and-consensus/distributed-systems-consensus-roadmap.md) |
| **06** | **Pillar 6: High-Level System Design (HLD)**| BGP Anycast, Edge Ingress, P2C Peak-EWMA Balancing, Rate Limiting, Singleflight Cache Stampede Guard, Inverted Index BM25, 12 Canonical Big Tech Blueprints | [PILLAR_06_HIGH_LEVEL_SYSTEM_DESIGN_HLD/ROADMAP.md](02-distributed-and-design/pillar-06-high-level-system-design/high-level-system-design-roadmap.md) |
| **07** | **Pillar 7: Low-Level System Design (LLD)** | SOLID in Production, GoF Design Patterns, Clean Architecture & Tactical DDD, Concurrency & Thread-Safety, Idempotency-Keys, Keyset Pagination, 4 Problem Suites | [PILLAR_07_LOW_LEVEL_SYSTEM_DESIGN_LLD/ROADMAP.md](02-distributed-and-design/pillar-07-low-level-system-design/low-level-system-design-roadmap.md) |
| **08** | **Pillar 8: Linux SRE & Observability** | Linux Diagnostics Matrix (`top`, `vmstat`, `ss`, `strace`), eBPF Verification & BCC Profilers, Namespaces & cgroups v2 Sandboxing, Prometheus SRE, Tail Latency Trap | [PILLAR_08_LINUX_SYSTEMS_PROGRAMMING_AND_OBSERVABILITY/ROADMAP.md](02-distributed-and-design/pillar-08-linux-systems-and-observability/linux-systems-observability-roadmap.md) |
| **09** | **Pillar 9: Behavioral & Leadership** | Amazon 16 LPs, Google Googlyness, Scope Ladders (L5 vs L6 vs L7), Staff-Level STAR Method, Architectural Trade-Off Defense, Blameless Post-Mortems, Chaos Eng | [pillar-09-behavioral-and-leadership/behavioral-and-engineering-leadership.md](02-distributed-and-design/pillar-09-behavioral-and-leadership/behavioral-and-engineering-leadership.md) |
| **10** | **Pillar 10: AI/ML Systems Infrastructure**| vLLM PagedAttention KV-Cache, Roofline Model, Continuous Batching, Speculative Decoding, HNSW / IVF-PQ Vector DBs, Flink Chandy-Lamport, Spark Tungsten, Iceberg | [PILLAR_10_AI_AND_ML_SYSTEMS_INFRASTRUCTURE/ROADMAP.md](03-modern-and-specialized/pillar-10-ai-and-ml-infrastructure/ai-ml-infrastructure-roadmap.md) |
| **11** | **Pillar 11: Cloud-Native & Kubernetes** | `kube-apiserver` OCC, `etcd` MVCC Raft, `kubelet` PLEG, CRI/CNI/CSI, Envoy Proxy & Service Mesh (Istio / Ambient), SPIFFE/SPIRE mTLS, Zero-Downtime Deployment | [PILLAR_11_CLOUD_NATIVE_KUBERNETES_AND_ORCHESTRATION/ROADMAP.md](03-modern-and-specialized/pillar-11-cloud-native-and-kubernetes/cloud-native-kubernetes-roadmap.md) |
| **12** | **Pillar 12: Security & Cryptography** | OAuth 2.0 PKCE, OIDC Discovery, JWT JWKS Key Rotation, KMS Envelope Encryption (DEK/KEK), STRIDE & DREAD Threat Modeling, IMDSv2 SSRF, Constant-Time Crypto | [PILLAR_12_SECURITY_IDENTITY_AND_APPLIED_CRYPTOGRAPHY/ROADMAP.md](03-modern-and-specialized/pillar-12-security-and-cryptography/security-cryptography-roadmap.md) |
| **13** | **Pillar 13: Compilers & Low-Latency GC**| Generational Tracing GC, Card Tables, Java ZGC Colored Pointers & Load Barriers (<1ms pause), Go Tri-Color Collector, Tiered JIT (C1/C2, V8), Rust Borrow Checker | [PILLAR_13_COMPILERS_RUNTIMES_AND_GARBAGE_COLLECTION/ROADMAP.md](03-modern-and-specialized/pillar-13-compilers-and-runtimes/compilers-runtimes-roadmap.md) |
| **14** | **Pillar 14: Ultra-Low Latency & Bypass**| Linux Stack Overhead vs DPDK PMD (<500ns), RDMA RoCEv2 Zero-Copy DMA, LMAX Disruptor Single-Writer Ring Buffer, Core Pinning (`isolcpus`), PCIe Gen5 / CXL | [PILLAR_14_ULTRA_LOW_LATENCY_AND_KERNEL_BYPASS/ROADMAP.md](03-modern-and-specialized/pillar-14-ultra-low-latency/ultra-low-latency-roadmap.md) |
| **15** | **Pillar 15: Browser Engines & WebAssembly**| Chromium Blink Multi-Process, Critical Rendering Pipeline (Reflow vs Paint vs Compositor), V8 Event Loop Microtask Checkpoint Invariant, Wasm SIMD128, Web Vitals | [PILLAR_15_BROWSER_ENGINES_AND_CLIENT_PLATFORMS/ROADMAP.md](03-modern-and-specialized/pillar-15-browser-engines/browser-engines-roadmap.md) |
| **Compass** | **Master Decision Compass & 24-Week Plan** | Grand 15-Pillar Decision Tree, Cross-Pillar 24-Week Study Calendar, 45-Minute Senior/Staff Interview Playbook, Big Tech Candidate Scoring Audit Rubric | [10_MASTER_DECISION_COMPASS_AND_16_WEEK_ROADMAP.md](10-decision-compass-and-roadmap.md) |

---

## 🏗️ UNIFIED END-TO-END SILICON-TO-AI SYSTEMS ARCHITECTURE

```
========================================================================================================================
                                   UNIFIED 15-PILLAR SYSTEMS ARCHITECTURE STACK
========================================================================================================================

  [ CLIENTS & BROWSERS ]     Chromium Blink / WebKit (DOM -> Render Tree -> GPU Compositor) | WebAssembly SIMD | Mobile
                                      │                                                                  ▲
                                      ▼                                                                  │
  [ GLOBAL EDGE INGRESS ]    BGP Anycast Routing ──► Cloudflare / Fastly Edge ──► TLS 1.3 Termination & WAF
                                      │                                                                  ▲
                                      ▼                                                                  │
  [ TRAFFIC ORCHESTRATION ]  L4 Katran/Maglev ──► L7 Envoy Gateway (Rate Limiter, OAuth2 PKCE, W3C Distributed Tracing)
                                      │                                                                  ▲
                                      ▼                                                                  │
  [ CLOUD-NATIVE FABRIC ]    Kubernetes Cluster (kube-apiserver, etcd MVCC, Cilium eBPF CNI, SPIFFE/SPIRE mTLS Mesh)
                                      │                                                                  │
               ┌──────────────────────┴──────────────────────┬──────────────────────────────────┐        │
               ▼                                             ▼                                  ▼        │
  [ AI & VECTOR RETRIEVAL ]                   [ STREAMING & CACHE FABRIC ]           [ DISTRIBUTED SERVICES ]
    • vLLM PagedAttention KV-Cache              • Apache Kafka Partitioned Commit Log  • Microservices / DDD Domains
    • HNSW / IVF-PQ Vector Databases            • Apache Flink Stateful Checkpoints    • Zero-GC Disruptor Ring Buffers
    • Speculative Decoding Orchestrators        • Redis Cluster (Sliding Window Rate)  • Idempotency-Key / Outbox
               │                                             │                                  │        │
               ▼                                             ▼                                  ▼        │
  [ TRANSACTIONAL ENGINES ]                  [ DISTRIBUTED CONSENSUS ]              [ SECURITY & ENCRYPTION ]
    • B+ Tree OLTP: PostgreSQL / MySQL          • Multi-Raft / Paxos Leader FSM        • KMS Envelope Encryption (DEK/KEK)
    • LSM-Tree Write-Heavy: RocksDB / Cassandra • Vector Clocks & CRDT State Merge     • Constant-Time Crypto (AES-GCM)
    • 2-Phase Commit (2PC) & Saga Engines       • Strict Serializability (SSI)         • Hardware Security Modules (HSM)
               │                                             │                                  │        │
               └──────────────────────┬──────────────────────┴──────────────────────────────────┘        │
                                      ▼                                                                  │
  [ RUNTIMES & LOW-LATENCY ]  Java ZGC (<1ms pause) | Go Tri-Color GC | Tiered JIT | DPDK Poll-Mode Drivers | RDMA RoCEv2
                                      │                                                                  ▲
                                      ▼                                                                  │
  [ LINUX OPERATING SYSTEM ]  Linux 6.x Kernel (Namespaces, cgroups v2, epoll, io_uring, CFS Scheduler, Page Cache, eBPF)
                                      │                                                                  ▲
                                      ▼                                                                  │
  [ PHYSICAL HARDWARE ]       x86-64 / ARMv9 / GPU H100 (64B Cache Lines, MESI Coherence, TSO Memory Model, AVX-512)
========================================================================================================================
```

---

## 🗓️ THE 24-WEEK MASTER STUDY CALENDAR (PHASES 1–6)

```
┌──────────┬────────────────────────────────────────────────────────┬────────────────────────────────────────────────────────┐
│ TIMELINE │ FOCUS MODULE / DOMAIN                                  │ PRIMARY MILESTONE / PRODUCTION ARTIFACT                │
├──────────┼────────────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ PHASE 1  │ SILICON, HARDWARE SYMPATHY & LINUX KERNEL INTERNALS    │                                                        │
│ Week 01  │ 00: Manifesto, 5W1H Pedagogical & Spoken Drill Methods │ Master 20–30s spoken senior technical interview drills │
│ Week 02  │ Pillar 01: CPU Pipelines, Caches & Hardware Sympathy   │ Code cache-padded ring counter & branchless SIMD search│
│ Week 03  │ Pillar 02: Linux Kernel, Memory Paging & Syscalls      │ Implement non-blocking epoll loop & lock-free stack    │
├──────────┼────────────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ PHASE 2  │ PROTOCOLS, STORAGE ENGINES & DISTRIBUTED CONSENSUS     │                                                        │
│ Week 04  │ Pillar 03: Link, Internet & TCP/UDP Internals (Part A) │ Build TCP sliding window & flow control state machine  │
│ Week 05  │ Pillar 03: QUIC, HTTP/3, WebSockets & TLS 1.3 (Part B) │ Implement TLS 1.3 ECDHE key derivation & HPACK parser  │
│ Week 06  │ Pillar 04: Storage Engines: B+ Trees & WAL ARIES       │ Code slotted-page storage engine & buffer pool LRU     │
│ Week 07  │ Pillar 04: Storage Engines: LSM-Trees & Compaction     │ Code LSM-Tree Leveled Compaction & SSTable merge-sort  │
│ Week 08  │ Pillar 05: Distributed Systems: Raft Consensus         │ Implement Raft leader election & log replication FSM   │
│ Week 09  │ Pillar 05: Distributed Transactions & Saga Pattern     │ Code Two-Phase Commit (2PC) & Saga orchestrator engine │
├──────────┼────────────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ PHASE 3  │ SYSTEM ARCHITECTURE (HLD & LLD)                        │                                                        │
│ Week 10  │ Pillar 06: Ingress, Load Balancing & Distributed Cache │ Build distributed rate limiter & consistent hash ring  │
│ Week 11  │ Pillar 06: The 12 Canonical Big Tech HLD Blueprints    │ Design 6 core architectures (TinyURL, Docs, Messenger) │
│ Week 12  │ Pillar 06: Planetary Streaming, Geospatial & Ad-Click  │ Design remaining 6 architectures (Kafka, Uber, Flink)  │
│ Week 13  │ Pillar 07: Low-Level Design (SOLID, Patterns & DDD)    │ Implement O(1) LFU cache & elevator dispatch FSM       │
│ Week 14  │ Pillar 07: Concurrency Patterns & Production LLD       │ Implement token-bucket limiter & clean DDD pipeline    │
├──────────┼────────────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ PHASE 4  │ RELIABILITY, OBSERVABILITY & ENGINEERING LEADERSHIP   │                                                        │
│ Week 15  │ Pillar 08: Linux SRE, Containers & eBPF Instrumentation│ Build C container sandbox & write eBPF network probe   │
│ Week 16  │ Pillar 09: Behavioral, STAR Method & Trade-Off Defense │ Execute full 45-min mock system design & STAR defense  │
├──────────┼────────────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ PHASE 5  │ AI/ML INFRASTRUCTURE & CLOUD-NATIVE ORCHESTRATION      │                                                        │
│ Week 17  │ Pillar 10: AI Systems: LLM Inference & PagedAttention  │ Build PagedAttention virtual memory block allocator    │
│ Week 18  │ Pillar 10: AI Systems: Vector DBs & Lakehouse Fabric   │ Implement multi-layer HNSW graph vector index in C++   │
│ Week 19  │ Pillar 11: Cloud-Native: Kubernetes Control Plane & CRI│ Build custom Kubernetes controller with client-go      │
│ Week 20  │ Pillar 11: Cloud-Native: Service Mesh & Envoy Filters  │ Implement Envoy EWMA latency-aware traffic splitter    │
├──────────┼────────────────────────────────────────────────────────┼────────────────────────────────────────────────────────┤
│ PHASE 6  │ SECURITY, COMPILERS, ULTRA-LOW LATENCY & CLIENT ENGINES│                                                        │
│ Week 21  │ Pillar 12: Production Security, PKCE & Envelope Crypto │ Code OAuth2 PKCE verifier & KMS envelope encryption    │
│ Week 22  │ Pillar 13: Compilers, JIT & Low-Latency Garbage Col.   │ Build C99 generational mark-sweep GC with card tables  │
│ Week 23  │ Pillar 14: Ultra-Low Latency, Kernel Bypass & Disruptor│ Code C++20 lock-free Disruptor ring buffer & DPDK loop │
│ Week 24  │ Pillar 15: Browser Engines, Event Loops & WebAssembly  │ Build Wasm SIMD math module & Fiber reconciliation loop│
└──────────┴────────────────────────────────────────────────────────┴────────────────────────────────────────────────────────┘
```

---

## 🎯 BIG TECH INTERVIEW EXECUTION PROTOCOL (45 MINUTES)

When executing a Senior (L5) or Staff (L6+) System Design interview at Google, Meta, Amazon, Apple, Netflix, or OpenAI, adhere strictly to the following 5-phase breakdown:

1. **Phase 1: Requirements Clarification & Capacity Estimation (00:00 – 05:00)**
   - Distinguish functional requirements (core user workflows) from non-functional invariants (availability vs consistency, P99 latency SLA, geographic durability).
   - Perform back-of-the-envelope capacity estimation: Write RPS, Read RPS, Storage per year, Network egress bandwidth, Cache RAM sizing (80/20 Pareto rule), and GPU / KV-cache VRAM requirements for AI systems.
2. **Phase 2: API Specification & Core Data Model (05:00 – 15:00)**
   - Define exact RPC signatures (REST / gRPC Proto3) including idempotent mutation headers (`Idempotency-Key`) and OAuth2 PKCE authorization contexts.
   - Define schema layouts: Relational tables vs Document/Key-Value vs Wide-Column vs Vector Embeddings, primary keys, partition keys, cluster keys, and secondary/HNSW indices.
3. **Phase 3: High-Level Architecture Topology (15:00 – 30:00)**
   - Draw the ingress topology: DNS Anycast ──► CDN ──► L4 Load Balancer ──► L7 Envoy Gateway ──► Kubernetes Ingress.
   - Decouple stateless compute tiers from stateful storage layers using partitioned event streaming (Kafka / Flink) and distributed caching (Redis / Singleflight).
   - Trace end-to-end read and write paths explicitly through the architecture.
4. **Phase 4: Deep-Dive into Bottlenecks & Algorithmic Invariants (30:00 – 40:00)**
   - Dive deep into critical architectural invariants: consensus safety (Raft), partition rebalancing, cache stampede mitigation, PagedAttention block table paging, DPDK kernel bypass, or transaction isolation (SSI).
   - Ground every engineering choice in mechanical sympathy and foundational theorems (CAP, PACELC, Amdahl's Law, Little's Law, Roofline Model).
5. **Phase 5: Operational Failure Modes, SRE & Observability (40:00 – 45:00)**
   - Analyze blast radius: What happens during an availability zone outage or network partition? How does the system handle noisy neighbors (cgroups v2 throttling) and cascading failures?
   - Define observability posture: Golden Signals (Latency, Traffic, Errors, Saturation), eBPF profiling, Multi-Window Multi-Burn-Rate alerting, and blameless post-mortem remediation.

---

> [!TIP]
> **Recommended Study Path:**
> Start by reading [00_MANIFESTO_AND_PEDAGOGICAL_FRAMEWORK.md](00-manifesto-and-pedagogical-framework.md) to internalize the 5W1H taxonomy and the 20–30s spoken interview drill protocol. Then follow the 24-week progression through [Pillar 1](01-core-systems/pillar-01-computer-architecture/computer-architecture-roadmap.md) to [Pillar 15](03-modern-and-specialized/pillar-15-browser-engines/browser-engines-roadmap.md), and culminate with [The Grand Decision Compass & 24-Week Roadmap](10-decision-compass-and-roadmap.md).
