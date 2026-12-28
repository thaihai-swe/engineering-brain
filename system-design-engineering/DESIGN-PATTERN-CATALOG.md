# Design Pattern Catalog

(integrate into existing lessons)

| Lessons | Required additional coverage |
|---|---|
| 012–020, 163, 167 | P99.99, percentile aggregation, HDR Histogram, t-digest, latency SLOs, open/closed load, confidence intervals, coordinated omission |
| 027–029, 063 | Optimistic/pessimistic concurrency, memory ordering, lock-free algorithms, async cancellation |
| 033–040, 059 | L4/L7, head-of-line blocking, ephemeral ports, connection limits |
| 060, 182 | Token/leaky bucket, fixed/sliding windows, distributed quotas |
| 064–069 | Read/write/space amplification, erasure coding, tiered storage |
| 074–080 | EWMA, least connections, power of two choices, weighted routing, adaptive concurrency |
| 081–090 | Write-around, negative caching, stale-while-revalidate, request coalescing |
| 096–110 | Strict serializability, write skew, lost updates, hinted handoff, monotonic reads, gossip, rendezvous hashing, membership, range/hash/directory/geographic sharding, replication lag, split brain, TLA+ |
| 115–120 | Consumer rebalancing, schema registries, offset management, retry topics |
| 134–140, 257–258 | SOLID, GRASP, UML, design patterns, concurrency-safe design, complexity and extensibility |
| 144–150 | Retry storms, thundering herd, brownouts, cell-based architecture, blast radius, active-active/passive |
| 151–160 | STRIDE, RBAC, ABAC, policy as code, workload identity, confidential computing |
| 179–180, 207, 233 | Feature flags, shadow traffic, progressive delivery, DORA metrics, cost/request, egress, reserved capacity |
| 226, 245 | Inverted indexes, BM25, approximate nearest neighbors |

## Object-oriented, enterprise application and domain patterns

| Pattern | Purpose | Trade-off |
|---|---|---|
| Abstract Factory | Create compatible object families | Avoid when a single simple factory suffices |
| Builder | Assemble a complex object stepwise | Guard against invalid intermediate state |
| Factory Method | Delegate product creation behind a method | Avoid unnecessary inheritance |
| Prototype | Clone a configured object | Specify deep versus shallow copy |
| Singleton | Restrict a scope to one instance | Global state harms isolation and tests |
| Adapter | Translate one interface into another | Keep semantics and errors explicit |
| Bridge | Separate abstraction from implementation | Adds layers but avoids class combinations |
| Composite | Treat leaves and trees uniformly | Enforce valid component operations |
| Decorator | Wrap behavior without changing contract | Ordering and stacking affect behavior |
| Facade | Simplify access to a subsystem | May hide necessary control |
| Flyweight | Share immutable intrinsic state | Separate contextual state and measure memory |
| Proxy | Control access through a substitute | Remote proxies have latency and failure |
| Chain of Responsibility | Pass work through handlers | Define termination and ordering |
| Command | Encapsulate an operation as data/object | Define idempotency and undo semantics |
| Interpreter | Represent and evaluate a grammar | Complex grammars need stronger parsers |
| Iterator | Traverse without exposing representation | Specify snapshot and mutation behavior |
| Mediator | Centralize interactions | Avoid a god-object coordinator |
| Memento | Capture restorable state | Snapshot size and integrity matter |
| Observer | Notify subscribers of changes | Manage lifetime, backpressure and ordering |
| State | Delegate behavior to current state | Validate allowed transitions |
| Strategy | Swap algorithms behind a contract | Avoid needless strategy classes |
| Template Method | Fix algorithm skeleton with extension steps | Inheritance couples extension to base class |
| Visitor | Add operations across a stable type hierarchy | New types require visitor changes |
| Transaction Script | Organize business action as procedure | Complex domains may become duplicated logic |
| Domain Model | Encapsulate business behavior and invariants | Requires mapping and modeling discipline |
| Table Module | Organize behavior around table-like datasets | Less expressive for rich entity behavior |
| Service Layer | Expose application use-case boundary | Avoid leaking persistence details |
| Unit of Work | Track changes and commit together | Define transaction scope |
| Identity Map | Reuse one object per identity in a scope | Avoid stale or unbounded cache |
| Data Mapper | Separate domain objects from persistence | Mapping code and consistency overhead |
| Active Record | Object includes persistence operations | Couples domain to storage |
| DTO | Transport explicit serialized data shape | Avoid exposing domain internals |
| Remote Facade | Coarsen remote calls | Avoid chatty RPC and oversized payloads |
| Gateway | Wrap external system access | Preserve meaningful failure semantics |
| Optimistic Offline Lock | Detect conflicting updates via version | Retries under contention |
| Pessimistic Offline Lock | Reserve logical edit ownership | Expiry, deadlocks and abandonment |
| Entity | Model object with stable identity | Distinguish identity from attributes |
| Value Object | Model value by equality not identity | Prefer immutable values |
| Aggregate | Define consistency boundary and root | Avoid oversized transactions |
| Domain Service | Express domain operation not owned by entity | Keep application orchestration separate |
| Repository | Provide collection-like aggregate access | Avoid exposing arbitrary persistence mechanics |
| Factory | Create domain objects respecting constraints | Keep invariants valid at creation |
| Specification | Compose reusable domain predicates | Check translation to database queries |

## Messaging and integration pattern families

| Family | Named patterns and intent | Decision and risk |
|---|---|---|
| Messaging foundation | Message channel: transport path; message: unit of data; pipes and filters: staged processing; message router: destination selection; message translator: representation conversion; message endpoint: application integration boundary | Define contracts, observability and ownership |
| Channel topology | Point-to-point: single logical consumer; publish-subscribe: each subscription receives events; datatype channel: typed stream; invalid message channel: malformed input isolation; dead letter channel: failed delivery isolation; guaranteed delivery: durable transport; channel adapter: integrate external source; messaging bridge: connect systems; message bus: shared integration backbone | Balance delivery guarantees, operational ownership and failure isolation |
| Message construction | Command message: requested action; document message: data transfer; event message: fact notification; request-reply: paired response; return address: destination for response; correlation identifier: link related messages; message sequence: order/position; message expiration: discard stale work; format indicator: identify encoding | Preserve compatibility, semantics and correlation |
| Routing | Content-based router: inspect content; message filter: drop irrelevant work; dynamic router: update routes; recipient list: choose multiple receivers; splitter: divide input; aggregator: combine parts; resequencer: restore logical order; composed message processor: coordinate steps; scatter-gather: parallel dispatch and combine; routing slip: itinerary; process manager: stateful workflow; message broker: central mediation | Bound fan-out, incomplete aggregation, state and routing complexity |
| Transformation | Envelope wrapper: add transport metadata; content enricher: add needed fields; content filter: remove unneeded fields; claim check: store payload separately and pass reference; normalizer: convert equivalent inputs; canonical data model: common representation | Manage access controls, schema evolution and extra I/O |
| Endpoints | Messaging gateway: hide messaging API; messaging mapper: map application objects; transactional client: coordinate send/receive with local transaction; polling consumer: pull periodically; event-driven consumer: receive notification; competing consumers: share workload; message dispatcher: select handler; selective consumer: filter at consumption; durable subscriber: preserve subscription progress; idempotent receiver: suppress duplicate effects; service activator: invoke service from message | Specify acknowledgment, retry, ordering, transactions and idempotency |
| Management | Control bus: management commands; detour: temporary alternate flow; wire tap: copy for inspection; message history: attach path metadata; message store: persist message evidence; smart proxy: track request-reply; test message: verify route; channel purger: remove obsolete messages | Protect sensitive data, enforce retention, and avoid impacting production traffic |
 
## Architecture pattern decision rules

- Layered architecture and modular monolith: choose when local transactions and deployment simplicity matter; enforce module boundaries.
- Microservices and service-based architecture: separate deployment or ownership only when autonomy justifies distributed coordination.
- SOA and mediator: integrate heterogeneous capabilities; beware shared middleware bottlenecks and governance coupling.
- Space-based architecture: move hot state/processing into distributed memory; validate durability/recovery and synchronization.
- Pipeline and filters: compose bounded processing stages; regulate throughput and propagation of failures.
- Peer-to-peer: decentralized coordination; characterize membership, discovery, security and churn.
- Cell-based architecture and shuffle sharding: contain blast radius; measure skew, cross-cell dependencies and recovery.
- GRASP and SOLID: assign responsibility by information ownership, coupling and cohesion; prefer a simple design over speculative abstraction.
