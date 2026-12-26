---
status: learning
tags: [roadmaps, master-curriculum, study-method]
updated: 2026-12
---

# 7-Step Deep-Dive Mastery Pipeline

A reusable study workflow for mastering any single sub-topic from the [34-Pillar Master Curriculum](01-34-pillar-curriculum.md). It combines Adrian Cantrill's style (visual architecture, "under-the-hood" mechanics, and hands-on builds from scratch) with the Principal-Level lenses: 5W1H, Evolution V1→V2→V3, Trade-Off Matrices, Capacity Math, Day-2 Forensics, Zero-Downtime Migration, Security/Abuse Vectors, Anti-Patterns/FinOps, and Feynman/ADR teach-backs.

> **How to use:** Replace `[INSERT ...]` placeholders in each prompt with a pillar/sub-topic, language, stack, or current level. Run the steps in order. For a focused concept, compress the sequence; for a heavy pillar, run Step 1 once to split it into modules, then run Steps 2–7 per module.

## Pipeline overview

| Step | Name | Primary outcome |
| :--- | :--- | :--- |
| 1 | Scope & Micro-Roadmap | Ordered dependency tree of modules with mastery milestones |
| 2 | Resource Curation | High-signal books, talks, papers, courses, and labs |
| 3 | 5W1H & Evolution ("Chain of Why") | When to use it, when not to, and the bottlenecks that forced it |
| 4 | "Under-the-Hood" Internals & Visual Architecture | Mechanics, diagrams, trade-offs, capacity math, anti-patterns |
| 5 | Build From Scratch (Hands-On Capstone Lab) | Working prototype or real benchmark with measured evidence |
| 6 | Chaos, Security & "Day 2" Forensics | Failure diagnosis and abuse-vector hardening |
| 7 | Migration, ADR & Principal Design Defense | Zero-downtime migration plan, ADR, and teach-back |

## Step 1: Scope & Micro-Roadmap

Deconstruct the sub-topic into an ordered dependency tree of bite-sized modules so you learn in the right sequence.

```text
I want to do a deep, first-principles mastery dive into: [INSERT PILLAR & SUB-TOPIC, e.g., Pillar 7: Database Storage Engines (B+ Trees vs. LSM-Trees) and WAL].
My primary programming language is [INSERT LANGUAGE, e.g., Python / Go] and my current level on this topic is [Beginner / Intermediate].

Act as a Principal Engineer and curriculum architect. Break this specific sub-topic down into an ordered micro-roadmap of modules from foundational mechanics to production edge cases. For each module, provide:
1. Core concepts and "under-the-hood" mechanics to master
2. Key terms, data structures, and mental models I must be able to explain
3. Concrete milestones to verify mastery before moving to the next module
4. Estimated study hours
```

## Step 2: Resource Curation ("Cantrill-Style" Filter)

Find the exact deep-dive materials that explain how things work internally rather than surface-level exam prep.

```text
I am studying [INSERT MODULE / SUB-TOPIC]. I want resources that match Adrian Cantrill's teaching style: deep "under-the-hood" theory, visual architecture diagrams, first-principles explanations, and hands-on building—no surface-level cramming.

Curate the best resources specifically for [INSERT MODULE / SUB-TOPIC], organized by:
1. Best free deep-dive YouTube lectures or engineering talks (e.g., CMU, Hussein Nasser, Arpit Bhayani, Strange Loop)
2. Best foundational book chapters or classic engineering papers/blogs
3. Best structured paid courses or interactive labs

For each resource, explain why it fits this deep-dive style, the exact chapters/timestamps to focus on, and approximate cost.
```

## Step 3: 5W1H & Evolution ("The Chain of Why")

Anchor the technology in reality so you know exactly when to use it—and when NOT to use it.

```text
Before I dive into low-level internals for [INSERT MODULE / SUB-TOPIC], give me a rigorous architectural framing using these two lenses:

1. 5W1H Breakdown:
   - Why: The exact bottleneck or failure that forced engineers to invent this
   - What: Its lowest-level technical primitive (strip away all marketing buzzwords)
   - When (and When NOT): Exact QPS, data volume, latency SLA, or team thresholds where this becomes necessary vs. when it is overkill
   - Where: Where it sits in the request/data lifecycle
   - Who: Who owns and operates it in production, and the operational toil it introduces
   - How: High-level summary of how it works

2. Evolution ("Chain of Why"): Trace the V1 -> V2 -> V3 progression of naive approaches, the physical/scale walls they hit, and how this design solved them.
```

## Step 4: "Under-the-Hood" Internals, Visual Architecture & Math

Learn the exact mechanics in memory, on disk, and over the wire, paired with trade-offs and capacity math.

```text
Explain the internal mechanics of [INSERT MODULE / SUB-TOPIC] from first principles, in the visual, "under-the-hood" style of Adrian Cantrill. Structure your response as follows:

1. Visual Architecture & Lifecycle: Walk step-by-step through what happens in CPU, RAM, disk pages, and network packets, supported by a clean ASCII or Mermaid sequence/architecture diagram.
2. Trade-Off Matrix: Compare this against its top 2-3 alternatives across p50/p99 latency, throughput, consistency model, operational complexity, and cost.
3. Back-of-the-Envelope Physics & Capacity Math: Give concrete formulas and hardware numbers (RAM footprint, disk IOPS, network bandwidth, latency budgets) for sizing this at 10K, 1M, and 100M users.
4. Anti-Patterns & FinOps: List the top 3 common mistakes engineers make with this, plus what drives its cloud/hardware bill at scale.
```

## Step 5: Build From Scratch (Hands-On Capstone Lab)

Lock in the internals by building a simplified engine or running live benchmarks with real diagnostic tools.

```text
Design a non-trivial, hands-on capstone lab to master [INSERT MODULE / SUB-TOPIC] using [INSERT LANGUAGE / STACK, e.g., Go, PostgreSQL, Docker, Linux CLI].

Design a real engineering lab where I either:
- Build a simplified version of the mechanism from scratch (e.g., an append-only WAL + B-tree/LSM index, or a custom TCP/HTTP load balancer), OR
- Deploy a real system, generate realistic concurrent load, and inspect internals using diagnostic tools (e.g., EXPLAIN ANALYZE, tcpdump, strace, perf).

Provide:
1. Lab objectives and an ASCII/Mermaid architecture diagram of what I am building
2. Step-by-step build milestones and verification checkpoints (do not give away all the code upfront unless I ask)
3. Specific internal metrics, latency percentiles, or behaviors I should measure and record
```

## Step 6: Chaos, Security & "Day 2" Forensics

Learn how the system fails at 3:00 AM, how attackers abuse it, and how to debug it under pressure.

```text
Act as a Staff SRE and Security Architect. For the system/concept I just built in [INSERT MODULE / SUB-TOPIC]:

1. "Day 2" Failure Scenarios: Give me 3 realistic production failure scenarios (e.g., cascading retry storms, lock contention, split-brain, cache stampede, or disk IOPS saturation). Describe only the production symptoms (alerts, latency spikes, logs) without revealing the root cause yet, and tell me which diagnostic commands/metrics to inspect first. Wait for my diagnosis before revealing the fix.
2. Security & Abuse Vectors ("Evil User" Lens): Explain the top 3 ways an attacker can exploit or abuse this component (e.g., DoS amplification, injection, poisoning, unauthorized access) and the exact architectural guardrails required to harden it.
```

## Step 7: Migration, ADR & Principal Design Defense

Bridge deep technical mastery with Tech Lead and Technical Architect execution.

```text
Act as a Principal Technical Architect conducting a final review and Feynman teach-back session on [INSERT MODULE / SUB-TOPIC].

1. Brownfield Migration: Ask me how I would migrate an existing legacy system to this architecture with zero downtime (dual-writes, shadow reads, Strangler Fig, rollback safety).
2. Principal Grilling: Ask me 5 tough, scenario-based architectural questions testing trade-offs, capacity math, and edge cases (do not give answers yet).
3. Final Artifacts: After I respond and you critique my reasoning, help me generate:
   - A plain-English ELI5 analogy + a 3-sentence executive summary for non-technical stakeholders
   - A crisp 5-bullet Architecture Decision Record (ADR) for my personal engineering playbook
```

## How to pace yourself through the pipeline

- **Focused concept** (e.g., Consistent Hashing or TCP Congestion Control): complete Steps 1 → 3 → 4 → 5 → 7 across 2–3 focused study sessions.
- **Heavy pillar module** (e.g., Database Storage Engines & Query Execution): run Step 1 once to get 5–6 sub-modules, then run Steps 2–7 for each sub-module.

## Related

- [34-Pillar Master Curriculum](01-34-pillar-curriculum.md): source of pillar and sub-topic prompts.
- [Five-Stage Career Roadmap](03-five-stage-roadmap.md): overall study sequence and capstones.
- [Phase-by-Phase Topic Catalog](04-topic-catalog.md): quick-start topic list for choosing a first sub-topic.
