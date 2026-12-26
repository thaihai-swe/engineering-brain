# Guide 13 — Architecture Change Impact Analysis

Phase 07 · M3 · ADR-ARCH-013 · Proposed · 2026-12-25

Evidence notation: V-DOC = observed source record; P = proposal; I = illustrative; E = locally executed; U = unknown. No independent approvals. This guide is a bounded engineering baseline, not an exhaustive inventory.

## 01 — Core principles and mental models

Change impact analysis asks what must be reconsidered when a baseline changes. A change request records business driver, exact old/new versions, scope, owner, alternatives, migration and rollback constraints. Classify changes as documentation-only, compatible candidate, breaking, critical financial/security, or emergency; classification is provisional until evidence is reviewed. An emergency does not waive financial constraints. A change to rounding, issuer mapping or authorization may be one line yet invalidate many controls.

| Discipline | Question | Output |

|---|---|---|

| Source impact | Which symbols and compiled callers change? | Build/test selection |

| Dependency analysis | Which packages and services rely on a capability? | Graph and inventory |

| Lineage | Where does data originate and transform? | Provenance paths |

| Threat modeling | What new abuse paths appear? | Threat/control updates |

| Risk assessment | What loss and uncertainty change? | Treatment and owner |

| Architecture evaluation | Does design meet quality scenarios? | Trade-offs |

| Regression testing | Does observed behavior remain correct? | Scoped test results |

| Change approval | Is residual risk acceptable for exact scope? | Independent decision |

Structural coupling is a reference; runtime coupling is a call or shared resource; temporal coupling requires simultaneous availability; semantic coupling shares meaning; deployment coupling requires coordinated rollout; organizational coupling requires coordination across owners. None implies all others. Change amplification measures touched units per business change; count independently owned deployables separately from files. Forward impact follows effects to consumers; backward analysis finds prerequisites and authority sources. Direct impacts are one hop; transitive impacts follow multiple hops; cascading failures require a separate failure propagation model. Cross-domain, cross-system, infrastructure, data, integration, security, compliance, operations and financial effects must each be reviewed.

## 02 — Architecture and internal mechanisms

```mermaid
flowchart LR
 A[Change manifest] --> B[Typed graph]
 B --> C[Potential impact closure]
 C --> D[Owner semantic review]
 D --> E[Migration DAG]
 D --> F[Evidence invalidation]
 E --> G[Isolated verification]
 F --> G
 G --> H[Independent acceptance]
```

The companion graph uses impact-oriented edges, not a runtime call graph. A logical dependency A depends on B is represented B→A for change propagation. Information supply follows producer→contract→consumer; lineage follows source→derived asset. Allocation connects component to context or requirement. Control mapping and evidence invalidation are assurance relationships, not network traffic. The financial authority self-marker identifies CMP-03 and is excluded from traversal. Actual authorization, runtime call and physical deployment graphs remain unobserved; do not infer them from information supply. Every edge needs source, scope, version, owner and verification. The graph contains placeholder owners requiring resolution.

```mermaid
flowchart LR
 BFF --> Core
 Core --> SQL[(Exclusive SQL authority)]
 SQL --> Relay
 Relay --> Bus
 Bus --> Settlement
 Settlement --> Provider
 SQL --> Recon
 Provider --> Recon
 Recon --> Custody
 SQL --> Projection
```

The diagram depicts conceptual flow, not all runtime dependencies. SQL journal, balance, audit and outbox commit atomically; settlement uses stable provider references and independently reconciles ambiguous outcomes. Redis and Bus never own financial facts. Private paths, workload identities and separate evidence custody are mandatory. A copied epoch row cannot fence two independently writable databases.

BFS uses a queue and visited set, O(V+E); DFS uses stack or recursion, useful for cycles and path discovery. Reverse indexing swaps edges, but only for the selected relationship semantics. Strongly connected components (SCCs) group mutually reachable nodes; cycles in information flow may be legitimate, cycles in migration prerequisites block scheduling. Condense SCCs to a DAG for ordering; do not force a runtime graph into a migration plan. Degree centrality counts direct edges, betweenness counts shortest-path mediation, neither measures financial criticality. Critical path uses longest weighted path on a DAG, not shortest path.

## 03 — Capability comparison matrices

| Change | Compatibility concern | Required owner review |

|---|---|---|

| API optional field | Strict parsers, hash, privacy | Channel and payments |

| Event semantic change | Old replay and consumer meaning | Integration and settlement |

| SQL schema | Old binaries, locks, data conversion | DBA and financial control |

| Identity issuer | Stable tenant/actor mapping, current grants | Identity and security |

| Network | DNS, routes, TLS, target grants | Platform and security |

| Retention | Holds, restored copies, replay | Privacy and records |

| Recovery | Exclusive writer and external receipts | Recovery and financial control |

| Telemetry | Sensitive labels, cardinality | SRE and privacy |

| Governance policy | Delegation, evidence scope | Risk and audit |

Backward compatibility means new consumer reads old producer data; forward compatibility means old consumer reads new data (state the direction explicitly). Structural schema compatibility does not establish semantic compatibility. Rolling upgrade requires both versions coexist. Expand-contract adds compatible structures, backfills, switches, observes, then removes old structures. Branch by abstraction introduces an adapter seam; strangler fig replaces capabilities gradually. Shadow traffic must suppress financial effects; parallel run compares outputs without dual financial authority. Progressive delivery limits exposure but cannot excuse an invariant violation. Irreversible migrations require forward repair, not blind restore.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Proposed change] --> B{Mandatory invariant affected?}
 B -->|Yes| C[Critical review and full invariant suite]
 B -->|No| D{Compatibility demonstrated?}
 D -->|No or unknown| E[Versioned migration]
 D -->|Yes| F[Bounded rollout]
 C --> G[Independent evidence review]
 E --> G
 F --> G
 G --> H{Evidence current and sufficient?}
 H -->|No| I[Block promotion]
 H -->|Yes| J[Authorized scoped decision]
```

Change owner prepares manifest; domain owners validate meaning; technology owner validates compatibility; control owner specifies tests; independent assurance validates evidence; delegated authority decides within scope. Architecture board resolves cross-domain decisions; change advisory process coordinates timing, not substitute for financial authorization. Unknown ownership, unknown compatibility or missing evidence blocks affected acceptance. Reassess when scope, digest, control/test definition, environment, assumption, dependency or legal applicability changes. Selective regression is a lower bound; mandatory invariant suite remains required for financial changes.

## 05 — Practical implementation examples and integrated laboratories

### Graph algorithms (Python excerpts; not separately executed)

```python
from collections import defaultdict, deque
from graphlib import TopologicalSorter

def index(edges, types, reverse=False):
    a = defaultdict(set)
    for e in edges:
        if e['type'] in types:
            u,v = e['source'],e['target']
            if reverse: u,v = v,u
            a[u].add(v)
    return a

def bfs(a, roots):
    seen=set(roots); q=deque(roots)
    while q:
        for v in a[q.popleft()] - seen:
            seen.add(v); q.append(v)
    return seen

def scc(a, nodes):
    # Simple mutual-reachability reference implementation, not linear Tarjan.
    remaining=set(nodes)
    while remaining:
        u=min(remaining)
        group={v for v in bfs(a,[u]) & remaining if u in bfs(a,[v])}
        yield group
        remaining -= group

order=list(TopologicalSorter({'expand':set(),'verify':{'expand'},
    'switch':{'verify'},'contract':{'switch'}}).static_order())
```

Use separate propagation profiles for runtime outage, schema change and evidence invalidation. The companion validator uses a conservative union of modeled impact edges, not semantic inference. Recompute closure after adding edges; retain unknown relationships as explicit review items. Select tests from impacted requirements and controls, then add mandatory suites and owner-discovered cases.

### Change manifest (candidate)

```json
{"change":"CHG-001","baseline":"IC-01@1.0","candidate":"IC-01@1.1-proposed","artifactDigest":null,"scope":"synthetic banking cell","compatibility":"UNKNOWN","approval":null}
```

### Contract and hash policy

```csharp
public sealed record CreateIntentV11(string TenantId, string ActorId,
    string RequestKey, string Hash, string? ClientReference = null);
```

C# 14/.NET 10 candidate. ASP.NET Core must derive tenant and actor from validated identity rather than trust body values. ClientReference is a proposed non-financial optional correlation field; prohibit secrets and free-form personal data. Decide whether it participates in canonical request hash before release. If excluded, it cannot change financial meaning or approval. If included, use explicit hash version, canonical encoding and old-version replay support; never recompute old hashes under new rules. A JSON Schema optional property is not enough: old consumers with additionalProperties=false may reject it. Test missing, null, unknown and maximum-length cases with actual old/new consumers. A change from minor units to decimal major units is incompatible even if JSON type remains numeric; introduce a new major contract and explicit conversion rules, never reinterpret stored values.

```sql
-- Expand-only candidate, execute only in isolated migration lab.
ALTER TABLE dbo.PaymentIntent ADD ClientReference nvarchar(64) NULL;
```

EF Core migration and Microsoft.Data.SqlClient procedure calls must preserve transaction-local grant checks, revision-bound single-use approval, tenant isolation and idempotency. Use integer minor units and currency. Do not add direct DML grants to runtime identities. Backfill in bounded batches with lock/log measurements; do not update immutable journals. SQL Server and Azure SQL MI compatibility requires actual engine tests.

### CI gate and test excerpts

```yaml
# GitHub Actions step; equivalent Azure DevOps script task uses same command.
- run: python validate-architecture-change-impact.py architecture-dependency-graph.json architecture-change-impact-register.json
```

Structural success only allows further review, not promotion. Bind actual artifact digest, environment, graph version, test definitions and independent approval. OPA/Rego policy example (not executed):

```rego
package architecture.change
import rego.v1
deny contains "unverified acceptance" if {
  input.release_requested
  not input.trusted_verifier_receipt
}
```

A receipt flag must come from trusted verification, never a self-asserted input. NetArchTest or ArchUnitNET should test compiled module references; include reflection, configuration and SQL grants separately. xUnit/Testcontainers SQL tests should run old/new clients against expanded schema, inject failure before/after commit, assert one journal effect for same key/hash, reject changed hash, reject revoked grant and self-approval. Run replay with mixed event versions, compare independent settlement receipts. No C# or SQL tests were executed here.

## 06 — Enterprise banking scenarios

### Payment contract evolution: end-to-end

V-DOC: IC-01 CreateIntent baseline 1.0 lists TenantId, ActorId, RequestKey and Hash as required strings; BC-01 supplies BC-03. This is candidate vocabulary, not a deployed API. IC-02 approval and IC-03 posting remain transaction-local; IC-06 committed obligation, IC-07 publish, IC-08 settlement, IC-09 provider outcome, IC-10 journal receipt, IC-11 reconciliation manifest and IC-14 reporting are separate contracts. Do not silently replace any identifier.

```mermaid
sequenceDiagram
 participant B as BFF
 participant C as Core
 participant S as SQL
 participant R as Relay
 participant Q as Bus
 participant P as Settlement
 participant F as Independent reconciliation
 B->>C: IC-01 versioned intent
 C->>S: Current grants and revision proof
 S->>S: Atomic journal balance audit outbox
 S-->>R: Committed obligation
 R->>Q: Stable EventId
 Q->>P: At-least-once delivery
 P->>P: Inbox and provider reference
 P-->>F: External receipt or pending
 S-->>F: Journal receipt
 F->>F: Compare independent populations
```

1. Inventory all consumers, including replay tools and old mobile clients; unknown consumers block contraction.
2. Propose optional ClientReference in IC-01 1.1; classify and bound it, keep financial semantics unchanged.
3. Reject silent amount-unit changes; propose 2.0 and explicit translation with currency/rounding rules.
4. Bind approval to immutable revision and canonical hash; changed financial content requires new approval. Same idempotency key with different financial content rejects.
5. Expand SQL schema and version stored procedures, preserve old callers and grants.
6. Outbox schema carries event version and stable EventId; publish only committed obligations.
7. Service Bus consumers tolerate supported versions or quarantine unknown versions; inbox and business effect commit together. Broker duplicate detection is not permanent idempotency.
8. Settlement adapter maps explicit version and stable provider reference; timeout remains pending, query outcome before retry.
9. Reconciliation independently compares acknowledged IDs, journal and provider receipts, not merely producer counts.
10. Reporting projections rebuild from versioned lineage; reversals are new journals, never overwrites.
11. Privacy owner reviews classification, residency, retention, holds and restore quarantine; do not copy reference into telemetry.
12. Update FF02 contract checks, FF03 financial races, FF08 telemetry privacy and relevant FFC checks after semantic review.
13. Invalidate affected AREV requirements and old artifact approvals; missing evidence stays missing, not stale-pass.
14. Deploy readers first, expand database, verify mixed versions, enable writers gradually, drain/replay old messages, contract only after independently established consumer population and retention review.
15. Independent acceptance binds exact digest and scope. Rollback to old binary only if new writes remain compatible; otherwise forward repair and reconciliation. No blind database restore.

### Additional change scenarios

| Scenario | Key migration condition | Required evidence |

|---|---|---|

| SQL Server engine upgrade | Feature/compatibility and plan regression; downgrade may be impossible | Restore rehearsal, concurrency and query plans |

| SQL MI migration | Private connectivity, feature parity, exclusive cutover | Reconciliation and former writer exclusion |

| Redis replacement | Generation rebuild, no authority transfer | Cache loss and bounded fallback |

| Conditional AKS | Justified independent workload, private identity, zone placement | Capacity, network and upgrade drills |

| Identity issuer | Explicit issuer/subject mapping, no tenant alias | Revocation race and cross-tenant denial |

| Writer fencing | External exclusion before higher epoch activation | Partition and stale-writer tests |

| Bicep/Terraform transfer | Freeze changes, remove old ownership before new | State/import and target lease receipts |

| Telemetry schema | Bounded labels, no sensitive fields | Cardinality and redaction tests |

| Provider replacement | Stable references, outstanding obligations tracked | Parallel read-only reconciliation and exit drill |

## 07 — Performance, security and operations

Inherited I baseline: 1,200 rps peak, 2,000 stress, 30m eligible requests and 3m independently reconciled transactions/month; 24/39 zone-resilient replicas; 33/52 rollout processes. At 0.5 CPU and 65% utilization with 4ms demand, 81.25 rps per replica; 16 surviving peak replicas support 1,300 rps theoretically. Placement and latency unverified. SQL stress 52×3+140=296 connections; 20% reserve requires 370 safe envelope. Adding 12 old-version processes at 3 each gives 332, envelope 415; cannot assume SQL engine supports it. Peak 33×3+140=239. Cache outage: 960 read/s offered, cap 250, shed/degrade 710; preserve 240 writes. Queue backlog 66,000 / (350−240)=600 seconds ideal; with 60s zero-completion startup backlog becomes 80,400 and total recovery 790.9s. Regional warm recovery illustrative 53min; isolated restore 157.4min; RTO 30/60/120 unresolved, candidate RPO 60s not approved. Last recovered timestamp gap 78s fails candidate. Telemetry stress 36,000 label combinations ×13 histogram series =468,000 series; 30s scrape yields 40.4352 billion samples/30d. Avoid tenant/payment labels.

| New I model | Calculation | Result |

|---|---|---|

| Change amplification | 50 touched units /20 changes | 2.5 |

| Weighted blast radius | 3 critical×5 +4 major×3 +8 minor×1 | 35 points, not loss probability |

| Critical path | expand 2d + max(backfill 3d, consumer 4d) + verify 2d + switch 1d | 9 days |

| Compatibility overlap | S$600/month ×2 months | S$1,200 |

| Regression selection | 24 selected /90 candidate requirement tests | 26.7%, not coverage |

| Evidence backlog | 18 +4×(12−10) | 26 reviews |

| Cost of delay | 3 weeks ×S$2,000/week | S$6,000 |

| Rollback labor | 12h ×S$120/h | S$1,440 excluding harm |

| Risk-adjusted migration | S$18k migration +0.1×S$20k loss +S$1.2k overlap | S$21,200 expected cost |

Baseline expenditure S$27,807.46768/month; 36 months plus S$18k transition = S$1,019,068.84. Avoid double counting overlap and transition. Expected cost cannot authorize mandatory invariant violations. Fan-in/fan-out and reachability are computed on explicit edge profiles; high-degree control nodes may reflect mapping style rather than runtime centrality. For CHG-001, the union closure includes 47 nodes including seed; not a complete impact count. Approval invalidation is triggered by digest/scope/definition/assumption changes even if no graph path exists.

## 08 — Best practices and anti-patterns

Use immutable versioned source snapshots, typed edges, separate runtime and lineage views, owner-reviewed semantic impact, consumer inventories and bounded migrations. Record negative evidence and unknowns. Anti-patterns: treating every edge as a call; using graph centrality as financial risk; assuming optional fields are compatible; dropping old schemas before replay horizon; using dual writers for shadow tests; trusting cache for authorization; treating signed artifacts as assurance; accepting stale approvals; rolling back SQL by restoring over acknowledged payments; counting mapped controls as effective. Never close debt based on structural checks.

## 09 — Testing and validation

Run from the companion directory:

```bash
python validate-architecture-change-impact.py architecture-dependency-graph.json architecture-change-impact-register.json
```

E: Structural diagnostics []; 12 negative fixtures; 4 arithmetic assertions; release BLOCKED. Fixtures cover duplicate node, missing endpoint, unknown type, wrong direction token, empty owner, forbidden authority marker, incomplete impact, invalid evidence declaration, migration cycle, unsupported compatibility, unsupported approval and unsupported release. The validator recomputes union reachability and topological order. It rejects all approvals rather than verifying signatures. It does not verify actual relationship semantics, complete ownership, all identifier families, runtime inventory, schema compatibility, SCC implementation, source hashes at runtime or evidence population. No cloud deployment, C# compilation, SQL execution, Rego execution, Mermaid rendering or external documentation verification.

### Integrated laboratories (plans, not executed)

**Lab CHG-001 — Optional payment field.** Use synthetic data and isolated environment. Seed `IC-01`; modeled direct 4, additional transitive 42, evidence requirements 0. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-002 — Incompatible payment meaning.** Use synthetic data and isolated environment. Seed `IC-01`; modeled direct 4, additional transitive 42, evidence requirements 0. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-003 — SQL engine upgrade.** Use synthetic data and isolated environment. Seed `CMP-03`; modeled direct 45, additional transitive 137, evidence requirements 19. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-004 — SQL MI migration.** Use synthetic data and isolated environment. Seed `TECH-007`; modeled direct 1, additional transitive 182, evidence requirements 19. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-005 — Redis replacement.** Use synthetic data and isolated environment. Seed `CMP-04`; modeled direct 8, additional transitive 89, evidence requirements 10. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-006 — Conditional AKS.** Use synthetic data and isolated environment. Seed `TECH-012`; modeled direct 2, additional transitive 41, evidence requirements 9. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-007 — Identity issuer change.** Use synthetic data and isolated environment. Seed `CMP-01`; modeled direct 8, additional transitive 61, evidence requirements 5. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-008 — Writer fencing change.** Use synthetic data and isolated environment. Seed `CMP-11`; modeled direct 20, additional transitive 52, evidence requirements 5. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-009 — Infrastructure ownership transfer.** Use synthetic data and isolated environment. Seed `CMP-10`; modeled direct 38, additional transitive 69, evidence requirements 9. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-010 — Telemetry schema change.** Use synthetic data and isolated environment. Seed `CMP-12`; modeled direct 9, additional transitive 9, evidence requirements 3. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

**Lab CHG-011 — Settlement provider replacement.** Use synthetic data and isolated environment. Seed `CMP-07`; modeled direct 10, additional transitive 21, evidence requirements 6. Reproduce closure, ask owners for missing dependencies, inject incompatible or failed migration, verify mandatory financial and security invariants, capture raw results and exact digest, independently review before switch. Expected outcome: no unexplained effects; unknown evidence blocks acceptance.

## 10 — Production readiness checklist

- [ ] Exact old/new versions and scope recorded
- [ ] Observed dependency inventory and owner review
- [ ] All consumers and replay windows established
- [ ] Mandatory financial invariants tested
- [ ] Current grants and tenant isolation tested
- [ ] Exclusive writer fencing demonstrated
- [ ] Capacity under overlap and zone loss measured
- [ ] Privacy classification and legal holds reviewed
- [ ] Migration DAG and rollback limitations tested
- [ ] Evidence invalidation and independent reacceptance
- [ ] Artifact digest and delegated authority verified
- [ ] Reconciliation population independently established
- [ ] No unresolved mandatory gaps

## 11 — Architecture Decision Record

ADR-ARCH-013 — Proposed typed change impact graph and evidence-gated migration. Context: accumulated catalogs contain incomplete semantic mappings and missing observed inventory. Alternatives: manual checklist only (insufficient repeatability); untyped graph (conflates relationships); typed graph plus owner review and independent acceptance (preferred). Consequences: additional stewardship and review cost; conservative over-selection; improved reproducibility but no automatic semantic assurance. Review on contract, authority, deployment, control or evidence changes. No prior ADR superseded. CRQ-13-01: reconcile missing detailed ADRs and verify typed edges/owners. CRQ-13-02: implement trusted approval and actual compatibility/evidence verification. All inherited debt and change requests remain open.

## 12 — Official references and further reading

Reference pointers (not freshly verified):

- Microsoft Azure Architecture Center: https://learn.microsoft.com/azure/architecture/
- Azure Service Bus: https://learn.microsoft.com/azure/service-bus-messaging/
- EF Core migrations: https://learn.microsoft.com/ef/core/managing-schemas/migrations/
- SQL Server: https://learn.microsoft.com/sql/
- JSON Schema: https://json-schema.org/
- Python graphlib: https://docs.python.org/3/library/graphlib.html
- OpenTelemetry: https://opentelemetry.io/docs/
- NIST SP 800-53A: https://csrc.nist.gov/publications/detail/sp/800-53a/rev-5/final
- OPA: https://www.openpolicyagent.org/docs/
- Testcontainers: https://dotnet.testcontainers.org/

### Source inventory and limitations

Targeted source inspection and fingerprinting, not exhaustive semantic review. The detailed decision array still has 35 records; newer identifiers are not equivalent to complete decisions. Previous validators lack trusted approval verification and runtime inventory. Original control rows copied unchanged; inherited identifier index preserved, not all identifiers have graph edges. No original files modified.

- `architecture-description-model.json` — SHA-256 `c6d8b5c2c85538b7f02f3ca0c5b1e5bb7787aaff1dde388ba77e2b2f8af98b25`
- `architecture-assurance-evidence-catalog.json` — SHA-256 `813cc8df91bc0f0e6ae076a75eb59985c376255522e68e87f0d802f8b12281e6`
- `architecture-risk-register.json` — SHA-256 `53db0636fa775060e745b10fc0c5f1ace8e5f4e82829164a260264fde3947e70`
- `enterprise-architecture-standards-catalog.json` — SHA-256 `5365dc924648e07c62727d9b7c2c86e454d905636f792f6570f8729a73a99f5a`
- `architecture-decision-register.json` — SHA-256 `8c7e63d557e77658996f90cd71a46c4c544057dd6f0355df584812e5e9036339`
- `requirements-traceability-catalog.json` — SHA-256 `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3`
- `technology-portfolio-catalog.json` — SHA-256 `80213b67250754e3bd137b4fe48374d9dd437b53ca62602ad3e223c394fd6fab`
- `architecture-decomposition-model.json` — SHA-256 `f55f284f5e6958ec920adea8c5c8b825b1e1e2fa23117c6015d739b2910cb3a6`
- `domain-context-catalog.json` — SHA-256 `092bcedcbc3b7c1b45bfff9c961b296bfdf1a304a1139c6ad5456babfe0f3522`
- `technology-lifecycle-modernization-register.json` — SHA-256 `421cc01e97051fa58801402ea32d0b48112ef644699bf78ae30f7783db92ee2e`
- `integration-data-governance-catalog.json` — SHA-256 `9c9659449ac923eb4a0d165ade7fd2abf7445994c2134df3c0df76681b7c5e9f`
- `architecture-fitness-catalog.json` — SHA-256 `dba235927dee17ed9612273f70f42e1d1585fec6e4515a1e9f55c7c7b4b6df8e`
- `architecture-exception-register.json` — SHA-256 `99fb8c7129f1a60ffb690e84a92816dee7b95ca13b3fa67cfcb2b5971498a0bc`
- `architecture-evaluation-catalog.json` — SHA-256 `b6a775c8de649fc29e558f34bb4d7a1b739f905d187d791a28f8e86a07df8f3b`
- `requirements-architecture-traceability-decision-guide.md` — SHA-256 `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7`
- `evolutionary-architecture-decision-guide.md` — SHA-256 `5c3d6009212606ed4872a9d0840d3b698935ea2202dde9a999a2622cba6c31b5`
- `architecture-fundamentals-quality-attributes-decision-guide.md` — SHA-256 `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58`
- `technology-portfolio-lifecycle-decision-guide.md` — SHA-256 `5dd459acf34754e4c5c5cbbca2b2920e1e3b7022076071b554d9dba233e69eaa`
- `architecture-evaluation-tradeoff-analysis-decision-guide.md` — SHA-256 `8495a149c430225335b25d9a537f3f5a3179ab8bc65de0b65797574897862388`
- `architecture-decision-records-decision-guide.md` — SHA-256 `3af793f36e495afee9fd3a22baca433981e2fb89ad0d318a925310a615f63d3d`
- `architecture-risk-compliance-evidence-decision-guide.md` — SHA-256 `bdc9fd130c0ae4617bbc105e53fe45324f801b8753e4605b83813116d3396dce`
- `architecture-documentation-views-decision-guide.md` — SHA-256 `18b3e90304abd4985834dfe295e901a7fe8aac283267435cc0e3cb4e3e1c3e25`
- `integration-data-governance-decision-guide.md` — SHA-256 `e05011dcea0512865c2fc05b7b02c279f6508395e67a4cc450a1879ef1c507df`
- `domain-context-mapping-decision-guide.md` — SHA-256 `f4195ba310c92c6f2e5fcb4c8b90c399977b1405ff26e65988526febe3857f9a`
- `enterprise-standards-exceptions-decision-guide.md` — SHA-256 `43c624c6758f534ed5b272109d15d55ef74c8d7c933d57a76d5a046aa9bfd725`
- `architecture-styles-system-decomposition-decision-guide.md` — SHA-256 `f881321b0cf7c13645ee6c3ad49313639bd3d8b235f2bf592a6a7516e23b16a0`
- `phase-05-cloud-infrastructure-engineering-integration-review.md` — SHA-256 `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12`
- `phase-04-security-engineering-integration-review.md` — SHA-256 `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7`
- `enterprise-engineering-master-roadmap.md` — SHA-256 `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446`

### Recommended next step

Guide 14 — Architecture Review & Release Governance. Establish review gates, delegated authority, independent sign-off, evidence-bound release manifests, emergency changes, target leases, progressive rollout and reconciliation. Preserve all open gaps and require actual acceptance evidence. No knowledge assessment.
