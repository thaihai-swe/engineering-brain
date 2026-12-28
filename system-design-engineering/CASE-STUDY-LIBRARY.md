# Case Study Library

Use these as supplementary exercises, not 90 additional numbered lessons. For each: clarify requirements, estimate load, specify APIs/data model, draw architecture and request flows, analyze correctness, latency, failure modes, security, cost and alternatives. Prototype selected high-risk components; document evidence and limitations.
### Infrastructure and platform
- [ ] C01 — Distributed ID generator
- [ ] C02 — Distributed rate limiter
- [ ] C03 — Distributed cache
- [ ] C04 — Distributed lock service
- [ ] C05 — Distributed task scheduler
- [ ] C06 — Distributed configuration service
- [ ] C07 — Service discovery platform
- [ ] C08 — Metrics monitoring system
- [ ] C09 — Distributed logging platform
- [ ] C10 — Distributed tracing platform

### Consumer applications
- [ ] C11 — URL shortener
- [ ] C12 — WhatsApp-like chat
- [ ] C13 — Instagram-like photo sharing
- [ ] C14 — Social news feed
- [ ] C15 — YouTube-like video sharing
- [ ] C16 — Netflix-like streaming
- [ ] C17 — Dropbox-like sync
- [ ] C18 — Google Drive-like storage
- [ ] C19 — Google Docs-like collaboration
- [ ] C20 — Notification platform

### Search and location
- [ ] C21 — Web search
- [ ] C22 — Web crawler
- [ ] C23 — Autocomplete
- [ ] C24 — Search indexing
- [ ] C25 — Nearby friends
- [ ] C26 — Local business search
- [ ] C27 — Ride hailing
- [ ] C28 — Maps and routing
- [ ] C29 — Recommendation system
- [ ] C30 — Advertising platform

### Commerce and transactions
- [ ] C31 — Marketplace
- [ ] C32 — Ticket reservation
- [ ] C33 — Hotel reservation
- [ ] C34 — Flight reservation
- [ ] C35 — Flash sales
- [ ] C36 — Shopping cart
- [ ] C37 — Inventory management
- [ ] C38 — Payment gateway
- [ ] C39 — Digital wallet
- [ ] C40 — Stock exchange

### Data and storage
- [ ] C41 — Distributed key-value store
- [ ] C42 — Distributed message queue
- [ ] C43 — Kafka-like event log
- [ ] C44 — Distributed file system
- [ ] C45 — Object storage
- [ ] C46 — Time-series database
- [ ] C47 — Distributed SQL database
- [ ] C48 — Web analytics
- [ ] C49 — Stream processing engine
- [ ] C50 — Distributed workflow engine

### AI and enterprise
- [ ] C51 — AI assistant
- [ ] C52 — RAG knowledge platform
- [ ] C53 — Vector search
- [ ] C54 — Model serving
- [ ] C55 — AI recommendation
- [ ] C56 — Feature store
- [ ] C57 — Real-time fraud detection
- [ ] C58 — Multi-tenant SaaS
- [ ] C59 — Core banking ledger
- [ ] C60 — Multi-region payments

### Additional design exercises

- [ ] C61 — Paste and snippet sharing
- [ ] C62 — Feature flag control plane
- [ ] C63 — Food delivery and dispatch
- [ ] C64 — Live presence service
- [ ] C65 — Live sports scoreboard
- [ ] C66 — Bulk asynchronous export service
- [ ] C67 — Enterprise data catalog and lineage
- [ ] C68 — Multi-tenant billing and metering
- [ ] C69 — Webhook delivery platform
- [ ] C70 — Privacy deletion and retention orchestration

### Advanced design variants

These exercises emphasize distinct constraints, even where a baseline design already exists.

- [ ] C71 — Distributed email service
- [ ] C72 — Real-time gaming leaderboard
- [ ] C73 — Advertising click aggregation
- [ ] C74 — Distributed feature store with point-in-time correctness
- [ ] C75 — Live video conferencing
- [ ] C76 — Distributed API analytics platform
- [ ] C77 — Global DNS service
- [ ] C78 — Distributed web application firewall
- [ ] C79 — Multi-region feature flag platform
- [ ] C80 — Distributed secrets management platform
- [ ] C81 — Distributed workflow orchestration with durable execution
- [ ] C82 — Large-scale collaborative whiteboard
- [ ] C83 — Real-time auction platform
- [ ] C84 — IoT device management and telemetry
- [ ] C85 — Distributed configuration and policy enforcement
- [ ] C86 — ML model training and serving platform
- [ ] C87 — Machine translation service
- [ ] C88 — Text-to-image generation service
- [ ] C89 — Multimodal document understanding platform
- [ ] C90 — Enterprise internal developer platform

## Advanced case engineering focus

| Case | Primary deep dive |
|---|---|
| C71 — Distributed email service | Delivery queues, spam controls, mailbox indexing, duplicate suppression |
| C72 — Real-time gaming leaderboard | Rank updates, tie-breaks, hot shards, season resets |
| C73 — Advertising click aggregation | Deduplication, late event correction, fraud signals, billing reconciliation |
| C74 — Distributed feature store with point-in-time correctness | Offline/online parity, time travel, leakage controls, freshness |
| C75 — Live video conferencing | SFU/MCU, NAT traversal, media quality, jitter and regional failover |
| C76 — Distributed API analytics platform | High-cardinality ingestion, sampling, rollups, per-tenant quotas |
| C77 — Global DNS service | Delegation, TTL, anycast, health-aware responses, cache behavior |
| C78 — Distributed web application firewall | Policy distribution, bounded rule evaluation, false positives, failure modes |
| C79 — Multi-region feature flag platform | Regional cache, control-plane isolation, rollout consistency and kill switches |
| C80 — Distributed secrets management platform | Envelope encryption, access audit, lease expiry, rotation and recovery |
| C81 — Distributed workflow orchestration with durable execution | Deterministic replay, timers, compensation, idempotent activities |
| C82 — Large-scale collaborative whiteboard | Offline edits, CRDT/OT, snapshots, presence and viewport fan-out |
| C83 — Real-time auction platform | Ordering, bid cutoff, contention, fairness and payment reconciliation |
| C84 — IoT device management and telemetry | Identity, intermittent connections, telemetry buffering, firmware rollout |
| C85 — Distributed configuration and policy enforcement | Versioned snapshots, drift detection, local enforcement, rollback |
| C86 — ML model training and serving platform | Experiment lineage, model registry, GPU scheduling, quality and drift |
| C87 — Machine translation service | Language routing, batch/online inference, evaluation and latency |
| C88 — Text-to-image generation service | Asynchronous jobs, GPU scheduling, moderation, quotas and delivery |
| C89 — Multimodal document understanding platform | OCR, document layout, extraction accuracy, evidence and access controls |
| C90 — Enterprise internal developer platform | Self-service templates, paved roads, governance, team APIs and adoption |

For every case, record assumptions, an explicit correctness condition, at least two architecture alternatives, a capacity estimate, one failure scenario, measurable SLIs and a cost/recovery trade-off. For variants, explain what changes from the simpler baseline.
