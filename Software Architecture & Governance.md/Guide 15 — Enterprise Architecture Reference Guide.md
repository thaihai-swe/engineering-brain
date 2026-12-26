# Guide 15 — Enterprise Architecture Reference Guide

Phase 07 | M3 | ADR-ARCH-015 | 2026-12-25 | Proposed synthetic banking cell

## 01 — Core principles and mental models

Enterprise architecture connects business outcomes to capabilities, information, technology and accountable decisions. A capability describes what the enterprise must be able to do; a value stream describes how value is delivered. Neither implies a microservice. A business capability may span several bounded contexts, and a bounded context may share a process with another context while retaining its own language and ownership. A solution building block realizes an architecture building block under concrete constraints. A repository preserves versioned models, decisions, standards and evidence, rather than merely storing diagrams.

| Concept | Scope | Acceptance distinction |

|---|---|---|

| Enterprise architecture | Portfolio, capabilities, strategic constraints | Enterprise decision rights |

| Solution architecture | One business solution | Scoped design review |

| Software architecture | Code and runtime structures | Implementation verification |

| Reference model | Abstract concepts and relationships | Semantic review |

| Reference architecture | Reusable constrained design | Applicability review |

| Reference implementation | Executable example | Test evidence, not production approval |

| Baseline | Observed current state | Inventory evidence |

| Target | Intended future state | Proposed until approved |

| Transition | Intermediate safe state | Migration prerequisites |

| Standard | Normative rule | Conformance evidence |

| Pattern | Reusable solution shape | Context-dependent selection |

| Production deployment | Actual resources and versions | Independent operational acceptance |

Use a federated operating model: enterprise council owns principles and standards, domain teams own models and implementation, financial control owns independent reconciliation, platform owns landing zones, risk and audit own independent assurance within delegated authority. Architecture review is not deployment authorization. A target lock is not a financial writer fence. A signed artifact is not proof of correct financial behavior.

Evidence labels: V-DOC = observed document content; V-REF = selected public reference verified; P = proposed; I = illustrative; S = static; E = executed; U = unknown; A = independent approval. No A status is established here. Baseline observations refer to handbook files, not a running bank.

## 02 — Architecture and internal mechanisms

The target is a cohesive modular payment core with separate BFF, outbox relay, settlement, reconciliation and evidence custody workloads. SQL is the sole financial authority; Redis is derived, Service Bus transports at-least-once messages, and external provider outcomes are claims requiring reconciliation. ACA is the default candidate; AKS requires a justified separate decision. SQL MI must pass compatibility and financial tests. No live customer data or credentials are required.

```mermaid
flowchart LR
 Customer --> BFF[CMP-01 BFF]
 BFF --> Core[CMP-02 Core]
 Core --> SQL[CMP-03 SQL authority]
 Core --> Cache[CMP-04 Derived cache]
 SQL --> Relay[CMP-05 Relay]
 Relay --> Bus[CMP-06 Bus]
 Bus --> Settlement[CMP-07 Settlement]
 Settlement --> Provider[External provider]
 SQL --> Recon[CMP-08 Independent reconciliation]
 Provider --> Recon
 Recon --> Custody[CMP-09 Evidence custody]
```

The arrows above represent conceptual interaction or information flow, not a discovered runtime dependency graph. CMP-10 coordinates release, CMP-11 recovery and CMP-12 telemetry. Preserve BC-01–18 and IC-01–18 in the original domain catalog. Separate authority from data movement: a relay may lease an outbox row but may not post a journal; reconciliation reads authoritative receipts and cannot rewrite them.

### Payment transaction sequence

```mermaid
sequenceDiagram
 participant C as Customer
 participant B as BFF
 participant P as Payment core
 participant S as SQL authority
 participant R as Relay
 participant Q as Service Bus
 participant T as Settlement
 participant X as Provider
 participant F as Independent reconciliation
 C->>B: Authenticated intent and idempotency key
 B->>P: Validated actor and tenant
 P->>S: Create intent and canonical hash
 P->>S: Distinct checker approves exact revision
 P->>S: Post with current grants and writer epoch
 Note over S: Atomic journal, balances, audit, outbox
 S-->>P: Durable receipt or unknown outcome
 R->>S: Lease committed outbox
 R->>Q: Publish stable EventId
 Q->>T: Deliver, possibly repeatedly
 T->>X: Stable provider reference
 X-->>T: Outcome or ambiguity
 F->>S: Read expected journal population
 F->>X: Independently obtain provider outcomes
 Note over F: Compare expected and actual; custody receipt
```

Canonical request hashing must specify field order, normalization, currency units, tenant, operation and semantic version. A retry with identical key and hash returns the original durable receipt; a different hash conflicts. An unknown commit is resolved by reading durable state, not blind resubmission. Maker and checker must be different actors with current grants; approval is single-use and revision-bound. Lock relevant grants and balances in a consistent order within the posting transaction, verify epoch and freeze status, and use constraints plus transactional checks to enforce zero-sum entries and no overdraft. A reversal is a new journal, not an edit.

### Trust, deployment and recovery

```mermaid
flowchart TB
 Internet --> Gateway[Approved ingress]
 subgraph Primary[Primary private landing zone]
 Gateway --> ACA[ACA workloads]
 ACA --> MI[SQL MI candidate]
 ACA --> Redis[Managed Redis]
 ACA --> SB[Service Bus]
 ACA --> KV[Key Vault]
 end
 subgraph Recovery[Warm recovery region]
 Standby[Standby compute and data]
 end
 Fence[Independent exclusive authority] --> MI
 Fence --> Standby
 MI -. replication .-> Standby
 Recon[Independent financial control] --> Evidence[Protected Blob custody]
```

The fence arrows indicate controlled authority transfer, never simultaneous permission. External fencing must exclude the former writer before a higher transaction-local epoch is activated. A copied database epoch alone cannot establish global exclusion. Quarantine restored data until privacy receipts and key recovery are verified; reconcile acknowledged IDs and provider obligations before canary traffic. Failback requires a new higher epoch and fresh independent approval.

Production and nonproduction subscriptions, identities, private DNS and network paths are isolated. Candidate IPAM: organization 10.40.0.0/14, prod 10.40.0.0/16, nonprod 10.41.0.0/16, DR 10.42.0.0/16, reserved 10.43.0.0/16; staging 10.41.8.0/22 is a proposal, not deployed. MI requires its own supported subnet design. Validate private endpoints, DNS resolution, routing and deny tests from actual workloads. Entra customer identity and workforce identity are distinct; map issuer/subject to internal actor and tenant, never accept tenant from untrusted request headers as authority.

## 03 — Capability comparison matrices

| Capability | Candidate | Alternative | Decision condition |

|---|---|---|---|

| Financial core | Modular .NET 10 | Distributed posting orchestration | Preserve one SQL authority; measure extraction benefit |

| Compute | ACA | AKS | AKS only with justified operational need and ownership |

| Data | SQL MI | SQL on VM | Feature, latency, recovery and license evidence |

| Cache | Managed Redis | No cache | Derived only; bounded SQL fallback |

| Transport | Service Bus | Alternative broker | Durable obligations and consumer compatibility |

| IaC | Bicep | Terraform | Exclusive resource ownership, reviewed state transfer |

| CI/CD | GitHub Actions | Azure DevOps | OIDC, immutable artifacts, independent scoped gates |

| Governance | Federated | Centralized | Delegation, segregation, escalation |

TOGAF ADM provides an iterative architecture development and governance method: preliminary capability, vision, business, information systems, technology, opportunities and solutions, migration planning, implementation governance, change management, with requirements management throughout. ArchiMate provides modeling concepts for layers, motivation and implementation. ISO/IEC/IEEE 42010 concerns architecture descriptions and viewpoints, not certification of the system. C4 separates system context, containers, components and optional code views. CAF addresses cloud adoption and organizational foundations; WAF addresses workload tradeoffs. These methods complement rather than replace financial invariants and evidence.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Business change] --> B{Mandatory invariant preserved?}
 B -- No --> X[Reject or redesign]
 B -- Yes --> C{Observed baseline and owners known?}
 C -- No --> Y[Inventory and review]
 C -- Yes --> D{Compatibility and capacity supported?}
 D -- No --> Z[Controlled laboratory]
 D -- Yes --> E{Independent evidence and authority verified?}
 E -- No --> H[Block release]
 E -- Yes --> F[Scoped deployment authorization]
 F --> G[Reconcile and independently accept]
```

Use constraint-first evaluation: reject dual writers, cached authorization as posting authority, self-approved financial transactions and mutable ledger history before weighted scoring. Guide 03's illustrative B/C/D scores 3.72/4.31/3.48 favor C, not a measured production result. Reassess when requirements, supplier contracts, workload, risk or legal applicability changes. An exception cannot override non-exceptionable invariants or statutory obligations.

## 05 — Practical implementation examples and integrated laboratories

Repository proposal: `src/Channel`, `src/Payments/{Intent,Approval,Posting}`, `src/Relay`, `src/Settlement`, `src/Reconciliation`, `src/Evidence`, `infra/bicep`, `infra/terraform-separate-scope`, `tests/{Architecture,Financial,Integration,Recovery}`, `architecture/{catalogs,views,adrs}`, `release/manifests`. C# 14/.NET 10 and ASP.NET Core host the workloads. EF Core may handle intent reads and nonfinancial persistence; use Microsoft.Data.SqlClient or carefully scoped EF transactions for posting procedures. Do not split a financial transaction across independent DbContexts without a shared transaction.

```csharp
// Illustrative boundary, not a complete implementation.
public sealed record PostCommand(Guid TenantId, Guid IntentId,
    long Revision, Guid ActorId, long WriterEpoch, string RequestHash);
public interface IFinancialPosting {
    Task<PostReceipt> PostAsync(PostCommand command, CancellationToken ct);
}
```

The procedure must independently resolve grants and approval from SQL, not trust ActorId or epoch merely because the caller supplied them. Example assertion inside the same transaction, with appropriate locking and tenant/currency filters:

```sql
-- Illustrative fragment: check candidate journal lines before commit.
IF EXISTS (SELECT CurrencyCode FROM @Lines GROUP BY CurrencyCode
           HAVING SUM(CONVERT(decimal(38,0), AmountMinor)) <> 0)
    THROW 51000, 'Unbalanced journal', 1;
```

This fragment does not implement locking, idempotency, balance constraints, grants or fencing. Use xUnit and Testcontainers to run actual SQL Server race and crash fixtures; use FsCheck-style generated operations to check invariants across histories. NetArchTest or ArchUnitNET can detect forbidden compiled dependencies but cannot prove runtime grants. BenchmarkDotNet measures isolated code paths; k6 drives representative request mixes with rejected and timed-out requests included.

Example contract candidate: `{ "EventId": "synthetic-1", "Version": 1, "IntentId": "synthetic-2", "AmountMinor": 100, "Currency": "SGD" }`. This is an illustrative envelope, not a replacement for IC-01–18. Optional ClientReference or LineageRef additions require strict consumer and hashing tests. Never reinterpret minor units in place.

Infrastructure modules should expose resource IDs, private DNS and workload identity bindings, not secrets. Bicep what-if is refreshed under a target lease; Terraform uses the exact approved saved plan and state lock. GitHub Actions or Azure DevOps must promote immutable digests with independent environment approval; pipeline configuration alone does not prove segregation. OPA/Rego can deny missing required manifest fields, but external signature, delegation, revocation and scope verification are still necessary.

```rego
package release
import rego.v1
deny contains "missing independent evidence" if {
  not input.verified_evidence_receipt
}
```

The input receipt must come from a trusted verifier, not a self-asserted boolean. Example manifest fields: artifact SHA-256, SBOM digest, provenance digest, target/environment, policy version, evidence population digest, approval identity, expiry, revocation status, target lease ID, migration version and reconciliation receipt. Store evidence in independently governed Blob custody; verify actual bytes, signer and authorization. Purview can support lineage discovery but cannot infer every semantic transformation. OpenTelemetry exports bounded telemetry; Azure Monitor, Sentinel and Defender for Cloud provide operational/security signals, not financial authority.

## 06 — Enterprise banking scenarios

| Scenario | Required behavior | Evidence |

|---|---|---|

| Duplicate request | Same hash returns same receipt; different hash rejected | Concurrent key fixture |

| Concurrent payments | No overdraft or lost update | SQL race histories |

| Revoked authorization | Zero unauthorized commits after defined revocation boundary | Transaction-local grant race |

| Insufficient funds | No journal or outbox for rejected posting | Balance and receipt assertions |

| SQL failure | Resolve unknown commit from durable state | Crash/restart fixture |

| Cache loss | Limit fallback, preserve writes | Load and shed metrics |

| Message duplication | Inbox and obligation deduplication | Replay fixture |

| Queue backlog | Bounded recovery without duplicate effects | Unique completion rate |

| Zone loss | Surviving capacity meets admitted contract | Zone drill |

| Regional failure | Former writer excluded before activation | Independent fence evidence |

| Stale writer | Zero old-epoch commits | Partition test |

| Privacy restore | Quarantine until required receipts | Restore drill |

| Supplier failure | Pending ambiguous obligations; no blind retry | Provider reconciliation |

| Deployment failure | Contain and compatible rollback/forward | Release drill |

| Incompatible schema | Reject or version and migrate | Mixed-version tests |

### Data lineage and reconciliation

```mermaid
flowchart LR
 Intent[DA-03 Intent] --> Approval[DA-04 Proof]
 Approval --> Journal[DA-05 Journal]
 Journal --> Outbox[DA-07 Outbox]
 Outbox --> Envelope[DA-08 Envelope]
 Envelope --> Obligation[DA-09 Obligation]
 Provider[DA-21 External source] --> Receipt[DA-10 Receipt]
 Journal --> Recon[DA-11 Reconciliation]
 Receipt --> Recon
 Recon --> Evidence[DA-12 Evidence]
 Journal --> Projection[DA-06 Projection]
 Projection --> Report[DA-15 Report]
```

This is a conceptual projection, not a correction to LN-01–21. In particular the inherited lineage lacks some explicit obligation-to-receipt relationships. Propose reviewed additions rather than silently changing original edges. Independent reconciliation establishes expected population from journal IDs and independently obtained provider receipts; compare amounts, currency, tenant, status and stable reference. Missing or ambiguous outcomes remain pending; report watermark and reconciliation digest must bind to the exact report snapshot.

## 07 — Performance, security and operations

All numbers below are illustrative inherited models, not measurements. Peak 1,200 rps, stress 2,000 rps, 30 million eligible requests/month, 3 million independently reconciled payments/month. At 4 ms CPU/request, peak requires 4.8 cores. A 0.5-core replica at 65% target yields 81.25 rps. Fifteen steady replicas suffice arithmetically; 24 balanced across three zones leave 16 after loss. Stress requires 25 steady and 39 balanced. Rollout processes 33/52 include surge and terminating instances.

| Model | Calculation | Result |

|---|---|---|

| Stress SQL allocation | 52×3+140 | 296 |

| Safe envelope with 20% reserve | ceil(296/0.8) | 370 |

| 12 extra migration processes | ceil((64×3+140)/0.8) | 415 |

| Cache outage | 960 reads/s minus 250 fallback | 710 shed/s |

| Queue drain | 66,000/(350−240) | 600 s |

| Restore transfer | 600 GiB at 100 MiB/s | 102.4 min |

| Full restore path | transfer + 55 min | 157.4 min |

| Warm path | 5+10+max(23,12)+5+10 | 53 min |

| RPO exposure | 240×78 s | 18,720 potential instructions |

| Monthly cost | P13 exclusive buckets | S$27,807.46768 |

| Annual cost | monthly×12 | S$333,689.61216 |

| 36-month TCO | monthly×36+18,000 | S$1,019,068.83648 |

| Unit cost | monthly/3 million | S$0.00926916 |

Connection envelopes are allocation budgets, not proof of engine throughput. Pool cardinality depends on connection string and identity. Cache fallback must preserve 240 offered writes/s and limit read load. Queue service rate must count unique completed obligations, not deliveries. RTO 30/60/120 minutes and RPO 60 seconds remain unresolved candidates. Common-mode probability .0005+(1−.0005)×.001²=.0005009995 yields 99.94990005% availability, worse than 99.95% target. Redundancy is not independence.

Telemetry stress model: 36,000 label combinations ×13 histogram series =468,000 series; 30-second scrape yields 40.4352 billion samples per 30 days. Do not use payment IDs or tenant IDs as metric labels. Distinguish stress telemetry from accounting demand. Missing telemetry is unknown, not healthy. Cost buckets must bridge actual invoices and avoid staff or service overlap. Technical debt example 12 hours/month×S$100= S$1,200/month. Dependency growth from 9 to 12 edges is 33.3%; graph counts alone do not measure semantic complexity. Risk example .4 events/year×S$250,000=S$100,000 expected annual loss, not calibrated. Review arrivals 12/week vs capacity 10/week grow backlog by 2/week. Deployment target lock 20 minutes implies theoretical 3 changes/hour per independent target. Five-percent canary at peak for ten minutes yields 36,000 requests; zero failures gives approximate 0.0083% upper bound under independent representative trials, not proof of correctness.

## 08 — Best practices and anti-patterns

Maintain one versioned source model with stakeholder-specific projections. Keep source records immutable, record corrections as proposals and require owner review. Do not confuse a context with a deployment unit, a data lineage edge with a runtime call, or an evidence reference with an executed test. Do not normalize duplicate ADR references by destroying original history. Avoid universal dependency propagation, unowned diagrams, speculative runtime inventory, automatic approval from green CI, dual IaC ownership and blind rollback of committed financial effects.

Use architecture fitness functions as executable constraints where possible, but retain human review for semantics, risk and legal applicability. Review supplier exit, key recovery, retention, evidence custody and operational ownership before migration. Treat unknown mandatory evidence as a blocker. Architecture standards and exception registers must have explicit scope, expiry, delegated authority and remediation; no exception may authorize prohibited financial effects.

## 09 — Testing and validation

The companion model embeds the original 19 catalogs and preserves their contents, including the 826-node/581-edge graph and supplemental risks. The decision index preserves 35 original records, recovers nine later ADR sections and adds ADR-ARCH-015 (45 total). Recovery is verbatim section extraction, not independently reviewed normalization. The correspondence catalog has one row per canonical requirement; capabilities are derived from primary component allocations, not complete business semantics. Empty mappings are unresolved, not evidence of non-applicability.

### Integrated viewpoint register

| Projection | View | Stakeholder concern / laboratory |

|---|---|---|

| PROJ-01 Business capability | VIEW-02 / VP-02 | Review business capability against source model, verify owner and collect independent evidence |

| PROJ-02 Payment value stream | VIEW-02 / VP-02 | Review payment value stream against source model, verify owner and collect independent evidence |

| PROJ-03 Bounded context | VIEW-07 / VP-07 | Review bounded context against source model, verify owner and collect independent evidence |

| PROJ-04 Application portfolio | VIEW-01 / VP-01 | Review application portfolio against source model, verify owner and collect independent evidence |

| PROJ-05 C4 context | VIEW-03 / VP-03 | Review c4 context against source model, verify owner and collect independent evidence |

| PROJ-06 C4 container | VIEW-04 / VP-04 | Review c4 container against source model, verify owner and collect independent evidence |

| PROJ-07 Core component | VIEW-05 / VP-05 | Review core component against source model, verify owner and collect independent evidence |

| PROJ-08 Module dependency | VIEW-06 / VP-06 | Review module dependency against source model, verify owner and collect independent evidence |

| PROJ-09 API integration | VIEW-10 / VP-10 | Review api integration against source model, verify owner and collect independent evidence |

| PROJ-10 Event driven | VIEW-10 / VP-10 | Review event driven against source model, verify owner and collect independent evidence |

| PROJ-11 Financial authority | VIEW-11 / VP-11 | Review financial authority against source model, verify owner and collect independent evidence |

| PROJ-12 Data lineage | VIEW-21 / VP-21 | Review data lineage against source model, verify owner and collect independent evidence |

| PROJ-13 IAM | VIEW-12 / VP-12 | Review iam against source model, verify owner and collect independent evidence |

| PROJ-14 Trust boundary | VIEW-12 / VP-12 | Review trust boundary against source model, verify owner and collect independent evidence |

| PROJ-15 Landing zone | VIEW-22 / VP-22 | Review landing zone against source model, verify owner and collect independent evidence |

| PROJ-16 Private network | VIEW-13 / VP-13 | Review private network against source model, verify owner and collect independent evidence |

| PROJ-17 Deployment | VIEW-14 / VP-14 | Review deployment against source model, verify owner and collect independent evidence |

| PROJ-18 Managed data platform | VIEW-23 / VP-23 | Review managed data platform against source model, verify owner and collect independent evidence |

| PROJ-19 Recovery | VIEW-15 / VP-15 | Review recovery against source model, verify owner and collect independent evidence |

| PROJ-20 Operations | VIEW-17 / VP-17 | Review operations against source model, verify owner and collect independent evidence |

| PROJ-21 Supply chain | VIEW-18 / VP-18 | Review supply chain against source model, verify owner and collect independent evidence |

| PROJ-22 Fitness | VIEW-24 / VP-24 | Review fitness against source model, verify owner and collect independent evidence |

| PROJ-23 Risk assurance | VIEW-25 / VP-25 | Review risk assurance against source model, verify owner and collect independent evidence |

| PROJ-24 Release governance | VIEW-18 / VP-18 | Review release governance against source model, verify owner and collect independent evidence |

| PROJ-25 Technology lifecycle | VIEW-26 / VP-26 | Review technology lifecycle against source model, verify owner and collect independent evidence |

| PROJ-26 Transition | VIEW-20 / VP-20 | Review transition against source model, verify owner and collect independent evidence |

Existing VIEW-01–20 remain unchanged; VIEW-21–26 are proposed extensions. Multiple projections reuse a view where concerns overlap. The table is a viewpoint plan, not 26 independently rendered architecture diagrams.

### Executed local checks

`python /mnt/data/validate-enterprise-architecture.py`

```text
Structural diagnostics: []
Source fingerprints verified: 79
Negative fixtures: 10
Arithmetic assertions: 6; release BLOCKED
```

Negative fixtures cover duplicate graph node, unknown endpoint, unknown view, incorrect allocation, missing evidence, migration cycle, missing owner, unsupported approval, unsupported release and missing ADR. Source fingerprints verify bytes against the new snapshot, not authenticity or correctness. The validator checks selected structural relationships and migration DAG, not complete dependency cycles, compatibility, cryptographic approvals or semantic correspondence. No runtime test, compilation, deployment, policy execution or diagram rendering was performed.

## 10 — Production readiness checklist

| Gate | Required acceptance | Status |

|---|---|---|

| Inventory | Actual deployment and named owners | Unknown |

| Financial correctness | SQL concurrency, crash and invariant evidence | Blocked |

| Identity and isolation | Current grants and negative route tests | Blocked |

| Integration | Mixed-version and ambiguous provider tests | Blocked |

| Capacity | Measured SQL, zone and cache/queue envelopes | Blocked |

| Recovery | Approved RTO/RPO, fence and privacy restore | Blocked |

| Governance | Verified signatures, delegation and target lease | Blocked |

| Reconciliation | Independent population and custody receipts | Blocked |

| Legal | Qualified applicability and control review | Unknown |

Transition work packages: WP-01 inventory; WP-02 financial laboratory; WP-03 landing zone and identity; WP-04 integration and reconciliation; WP-05 capacity and recovery; WP-06 evidence and release pipeline; WP-07 controlled migration; WP-08 independent acceptance. WP-02/03 depend on 01; 04/05 depend on 02/03; 06 depends on 03; 07 depends on 04/05/06; 08 depends on 07. No dates or funding assumed. Each package has a proposed accountable role and acceptance criterion in the roadmap. Rollback must preserve committed journals and provider obligations; irreversible changes require containment and forward repair.

## 11 — Architecture Decision Record — ADR-ARCH-015

Status: PROPOSED. Context: fourteen architecture guides contain useful but incomplete catalogs, unverified mappings and no independent production acceptance. Decision: maintain a source-preserving versioned enterprise reference model, multiple stakeholder projections, a separate correspondence catalog and dependency-aware transition roadmap. Recover original decision sections with provenance, without silently superseding any prior decision. Alternatives: disconnected documents (poor correspondence), destructive normalization (loses provenance), universal graph (conflates semantics). Consequences: larger repository and review burden, explicit unresolved mappings, reproducible snapshots and safer change review. Review triggers: source digest changes, actual inventory discovery, failed invariant, supplier change, legal review, capacity change or stale evidence. Owner: enterprise architecture role proposed; independent approver unassigned.

CRQ-15-01: review semantic correspondence, risk-node extension, owner assignments, trust/deployment allocation and normalized ADR representations. CRQ-15-02: implement trusted evidence verification, execute financial and recovery labs, approve applicability and independently accept scoped releases. All inherited CRQs, D01–16 and GAP-A01–13 remain open. Original 826-node graph is preserved; supplemental risks remain separate. No production approval.

## 12 — Official references and further reading

Selected public reference checks (V-REF, limited to returned official summaries, not full normative texts):

- The Open Group, [TOGAF and ArchiMate complementarity](https://help.opengroup.org/hc/en-us/articles/32115987894930-How-the-ArchiMate-Language-and-the-TOGAF-Standard-Complement-Each-Other): ADM supports architecture development/governance, ArchiMate supports modeling and communication.
- ISO, [ISO/IEC/IEEE 42010:2022](https://www.iso.org/standard/74393.html): specifies architecture description requirements and distinguishes architecture from its description.
- Microsoft, [Azure Well-Architected Framework pillars](https://learn.microsoft.com/en-us/azure/well-architected/pillars/): reliability, security, cost optimization, operational excellence and performance efficiency.

Further reading pointers, not freshly verified in this run: [C4 model](https://c4model.com/), [Azure CAF](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/), [SQL Server](https://learn.microsoft.com/en-us/sql/), [Azure Architecture Center](https://learn.microsoft.com/en-us/azure/architecture/), [OpenTelemetry](https://opentelemetry.io/docs/), [OPA](https://www.openpolicyagent.org/docs/), [Terraform](https://developer.hashicorp.com/terraform/docs), [Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/), [JSON Schema](https://json-schema.org/). No framework conformance or legal conclusion follows from these references.

### Phase 07 integration review and capstone — next step

Authoring milestone M3 is complete at guide level, not engineering acceptance. Produce an integration review covering all fifteen guides, source inventory, terminology and identifier reconciliation, requirement-to-control-to-test-to-evidence traceability, graph semantics, ADR normalization, standards and exception applicability, technology lifecycle, risk and assurance, release gates and transition work packages. Run inherited validators with their actual inputs, record failures without silently correcting originals, create versioned remediation proposals, and prioritize P0 financial authority, current authorization, release integrity, recovery objectives, SQL capacity, zone resilience, cache/queue fallback and common-mode evidence. Deliver a capstone repository plan and independent acceptance matrix. No knowledge assessment.
