---
status: learning
tags: [systems, cs-and-systems-engineering]
updated: 2026-12
---

# 🧭 THE GRAND 15-PILLAR SYSTEM DESIGN DECISION COMPASS & 24-WEEK ROADMAP SYNTHESIS

> **Navigation:** [⬅️ Previous: Pillar 15: Browser Engines & WebAssembly](03-modern-and-specialized/pillar-15-browser-engines/browser-engines-roadmap.md) | [🏠 Master Navigation Hub](roadmap.md)

---

Architectural mastery is not about memorizing buzzwords; it is the instinctive ability to navigate a multidimensional space of trade-offs under rigid physical, latency, throughput, and business constraints. The following master decision compass provides the unified decision tree that guides systems architecture from silicon hardware and kernel bypass up to global distributed topologies and modern AI inference engines.

---

## 1. 🗺️ The Grand 15-Pillar Systems Design Decision Compass

```
========================================================================================================================
                                     THE GRAND 15-PILLAR SYSTEM DESIGN DECISION COMPASS
========================================================================================================================

                                           [ BUSINESS REQUIREMENTS & SCALE INGRESS ]
                                                              │
                                                              ▼
                                                 Is Write Throughput > 50K RPS
                                                 OR Data Set > 5 TB Single Node?
                                                    │                       │
                                            NO ─────┘                       └─────► YES
                                            ▼                                       ▼
                        ┌──────────────────────────────────────┐  ┌──────────────────────────────────────┐
                        │       SCALE-UP VERTICAL DESIGN       │  │      SCALE-OUT HORIZONTAL DESIGN     │
                        │ • RDBMS: PostgreSQL / MySQL          │  │ • Partitioning / Sharding Strategy   │
                        │ • High Core NVMe / Hardware RAID     │  │ • Distributed Consensus & Message Bus│
                        └──────────────────┬───────────────────┘  └──────────────────┬───────────────────┘
                                           │                                         │
               ┌───────────────────────────┴─────────────────────────────────────────┴───────────────────────────┐
               ▼                                                                                               ▼
   [ WORKLOAD NATURE: AI / VECTOR ]                                                            [ WORKLOAD NATURE: OLTP / RELATIONAL ]
               │                                                                                               │
               ▼                                                                                               ▼
 ┌──────────────────────────────────────────────┐                                            ┌──────────────────────────────────────┐
 │ • Generative AI: vLLM PagedAttention KV-Cache│                                            │ • Distributed SQL (Spanner/Cockroach)│
 │ • Dense Retrieval: HNSW / IVF-PQ Vector DB   │                                            │ • Strict Serializability / Raft Quorum│
 │ • Continuous Batching + Speculative Decode   │                                            │ • Two-Phase Commit + TrueTime / HLC  │
 └──────────────────────┬───────────────────────┘                                            └──────────────────┬───────────────────┘
                        │                                                                                       │
                        └──────────────────────────────────────┬────────────────────────────────────────────────┘
                                                               │
                                                               ▼
                                              LATENCY TOLERANCE & NETWORK FABRIC
                                                               │
                                ┌──────────────────────────────┴──────────────────────────────┐
                                ▼                                                             ▼
                 [ SUB-MICROSECOND ULTRA-LOW LATENCY ]                         [ CLOUD-NATIVE MICROSERVICES ]
                                │                                                             │
                                ▼                                                             ▼
                 • Kernel-Bypass Networking: DPDK PMD                          • Kubernetes Control Plane & CNI eBPF
                 • RDMA RoCEv2 (Zero-Copy RNIC DMA)                            • Envoy Proxy Service Mesh + SPIFFE mTLS
                 • LMAX Disruptor Single-Writer Ring Buffer                    • W3C Distributed Tracing (traceparent)
                 • CPU Core Pinning (`isolcpus` / `numactl`)                   • Ingress Gateway + Rate Limiting
                                │                                                             │
                                └──────────────────────────────┬──────────────────────────────┘
                                                               │
                                                               ▼
                                              RUNTIME, MEMORY & CONCURRENCY MODEL
                                                               │
                                ┌──────────────────────────────┴──────────────────────────────┐
                                ▼                                                             ▼
                 [ DETERMINISTIC ZERO-GC / LOW-LEVEL ]                         [ MANAGED RUNTIMES & CONCURRENT GC ]
                                │                                                             │
                                ▼                                                             ▼
                 • C++20 / Rust Affine Ownership & Lifetimes                   • Java ZGC / Shenandoah (<1ms pause times)
                 • Cache-Conscious Data Layout (64B Padding)                   • Go Concurrent Non-Generational Collector
                 • SIMD Vectorization (AVX-512 / NEON)                         • V8 Tiered JIT (Ignition -> TurboFan)
                 • Lock-Free Tagged Pointer CAS                                • WebAssembly SIMD128 for Client Edge
                                │                                                             │
                                └──────────────────────────────┬──────────────────────────────┘
                                                               │
                                                               ▼
                                              SECURITY, IDENTITY & FAULT GOVERNANCE
                                                               │
                                ┌──────────────────────────────┼──────────────────────────────┐
                                ▼                              ▼                              ▼
                 [ IDENTITY & SECRETS ]             [ OBSERVABILITY & SRE ]        [ CLIENT / BROWSER RUNTIME ]
                 • OAuth2 PKCE + OIDC Discovery     • Prometheus Multi-Burn SLOs   • Chromium Blink Multi-Process
                 • KMS Envelope Encryption (DEK/KEK)• OpenTelemetry Distributed    • Microtask Queue Checkpoint Invariant
                 • Constant-Time Crypto (AES-GCM)   • eBPF kprobes & FlameGraphs   • Streaming SSR + Selective Hydration
========================================================================================================================
```

---

## 2. 🗓️ Cross-Pillar 24-Week Grand Master Systems Curriculum

Achieving Staff / Principal level competence across all 15 Pillars requires a disciplined, multi-phase curriculum spanning 6 distinct phases.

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

## 3. ⚖️ Senior & Staff Engineer Candidate Audit Rubric

```
┌──────────────────────────────┬─────────────────────────────────────────────────────────┬─────────────────────────────────────────────────────────┐
│ EVALUATION DIMENSION         │ SENIOR ENGINEER (L5) PASS THRESHOLD                     │ STAFF / PRINCIPAL ARCHITECT (L6/L7+) BENCHMARK          │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 1. Requirements & Scoping    │ Clarifies core functional vs non-functional metrics.    │ Quantifies failure blast radius, cost/hardware bounds,  │
│                              │ Estimates RPS, storage, and network egress accurately.  │ and multi-year organizational capacity planning.        │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 2. Data Model & Architecture │ Selects correct storage engine (RDBMS vs KV vs LSM).    │ Designs slotted page layouts, custom sharding keys,     │
│                              │ Defines clear REST / gRPC Protobuf API boundaries.      │ transactional outbox CDC, and PagedAttention KV caches. │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 3. Deep-Dive Trade-offs      │ Explains trade-offs using CAP theorem and 2PC vs Saga.  │ Proves safety invariants (Raft leader completeness, SSI │
│                              │ Mitigates hot partitions and cache stampedes.           │ antidependencies, DPDK kernel bypass, constant-time).   │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 4. Reliability & Governance  │ Adds circuit breakers, rate limiters, and retries.      │ Designs multi-window burn rate alerts, eBPF telemetry,  │
│                              │ Plans cross-AZ active-passive failover.                 │ zero-downtime canary shifting, and chaos experiments.   │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 5. Spoken Communication      │ Communicates clearly in 2–3 minute structured segments. │ Delivers crisp 20–30s spoken theses with mechanical     │
│                              │ Listens to hints and pivots constructively.             │ sympathy, leading the technical dialogue effortlessly.  │
└──────────────────────────────┴─────────────────────────────────────────────────────────┴─────────────────────────────────────────────────────────┘
```

---

## 4. 🎓 Epilogue: The Mindset of a Principal Systems Architect

A junior engineer worries about syntax.  
A senior engineer worries about components.  
A **Principal Systems Architect** worries about **invariants, mechanical sympathy, failure boundaries, and business impact**.

May this 15-Pillar Master Curriculum serve as your permanent, battle-tested engineering reference across your career as you build, scale, and lead planetary-class systems.

---

> **Navigation:** [⬅️ Previous: Pillar 15: Browser Engines & WebAssembly](03-modern-and-specialized/pillar-15-browser-engines/browser-engines-roadmap.md) | [🏠 Master Navigation Hub](roadmap.md)
