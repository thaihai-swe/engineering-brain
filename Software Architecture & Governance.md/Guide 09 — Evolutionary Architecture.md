# Evolutionary Architecture Decision Guide

Phase 07 · Guide 09 · ADR-ARCH-009 · Proposed · 2026-12-25

**Scope:** synthetic banking cell; no real customer records. Roadmap 07.09: fitness functions, modularity and dependency enforcement; automate a boundary and compatibility check. Evidence labels: V-DOC = observed source; P = proposed; I = illustrative; S = static; E = executed; U = unknown; A = independently approved (none). No external references newly verified. No knowledge assessment.

## 01 — Core principles and mental models

Evolutionary architecture is guided incremental change across multiple architectural dimensions. It is not continual decomposition into services. Intentional architecture sets constraints and ownership; emergent architecture discovers implementation structure through feedback. Continuous architecture revisits decisions when assumptions change. Evolvability is the ability to change safely at reasonable cost; flexibility offers options, adaptability responds to environmental change, changeability measures effort. Entropy describes increasing disorder, erosion is degradation of intended structure, drift is observed divergence from a declared baseline; debt is an explicit liability with owner and treatment. A deliberate deviation may be justified but must be recorded, scoped and reviewed.

A fitness function is a repeatable evaluation of an architectural characteristic. An atomic check tests one property; a holistic check evaluates interacting properties (e.g. failover, reconciliation and privacy together). Triggered checks run on a change; continuous checks observe runtime signals. Static checks inspect artifacts, dynamic checks execute behavior. Automated checks are repeatable but limited to their specification; manual checks are necessary for judgment, independent assurance and legal scope. Objective checks have units and thresholds; qualitative checks need a rubric and reviewers. Compose mandatory checks with AND, not weighted averaging. Unknown is not pass. A soft cost threshold triggers review, not a waiver of a hard invariant.

Architectural fitness differs from functional correctness (business behavior), performance tests (measured workload), security tests (specific threat/control), regulatory assessment (applicable obligations), architecture acceptance (decision authority) and release readiness (artifact-specific evidence). A dependency test cannot prove SQL authorization or independent reconciliation.

```mermaid
flowchart LR
 A[Business drivers] --> B[Quality scenarios and invariants] --> C[Versioned fitness functions] --> D[Change and evaluate] --> E{Evidence complete?}
 E -->|No| F[Block or investigate] --> B
 E -->|Yes| G[Independent review] --> H[Controlled rollout] --> I[Observe drift] --> B
```

## 02 — Architecture and internal mechanisms

Keep CMP-03 as sole journal authority. CMP-02 calls its posting port; CMP-01 BFF has no direct SQL path. CMP-05 leases committed outbox records and publishes to CMP-06; CMP-07 handles settlement obligations with durable inbox; CMP-08 compares independently acquired records and CMP-09 protects evidence. CMP-04 cache is derived only. CMP-11 recovery coordinates external exclusion before local epoch advancement. CMP-10 manages infrastructure, CMP-12 observes operations. A bounded context is a semantic boundary, not a deployment mandate.

```mermaid
flowchart LR
 B[CMP-01] --> C[CMP-02] --> S[CMP-03 SQL]
 C --> R[CMP-04 Redis]
 O[CMP-05] --> S
 O --> Q[CMP-06 Bus]
 W[CMP-07] --> Q
 W --> S
 X[CMP-08] --> S
 X --> E[CMP-09 Evidence]
 F[CMP-11] --> S
```

Arrows denote logical dependencies, not runtime grants. The inherited graph omits external provider and provisioning relationships. Compile-time module DAG, runtime call graph, data lineage and trust graph require different edge types. Count afferent/efferent coupling separately; instability Ce/(Ca+Ce) is undefined for isolated modules. Cohesion measures related responsibilities; information hiding protects volatile decisions; encapsulation prevents consumers from bypassing ports. Namespace restrictions are useful but reflection, dynamic loading, generated code, SQL grants and network routes require additional checks. Compare observed assembly references with an explicit allowlist, then compare runtime traces and inventory; absence of a sampled trace is not proof of absence.

### Original fitness functions (V-DOC, verbatim rows)

| ID | Scenario | Check | Frequency/evidence |
|---|---|---|---|

| FF01 | QA-15 | Project dependency DAG and forbidden references | Every PR / graph |
| FF02 | QA-16 | Backward contract compatibility | Every contract change / version matrix |
| FF03 | QA-09–13 | SQL race, authorization and invariant tests | Every release / independent expected manifest |
| FF04 | QA-14 | Former writer exclusion and stale epoch rejection | Recovery drill / external fence evidence |
| FF05 | QA-03 | Pool envelope with surge and termination | Every sizing change / measured safe capacity |
| FF06 | QA-04,06 | Cache loss and unique backlog drain | Dependency change / fault report |
| FF07 | QA-18,30 | Digest, scope, expiry, independent approval and lock | Every promotion / signed receipt |
| FF08 | QA-20,28 | Sensitive field and label policy | Every telemetry change / sink report |
| FF09 | QA-22 | Exclusive cost buckets and invoice bridge | Monthly / finance review |
| FF10 | QA-27 | Allowed and denied network and identity paths | Every network/grant change / probes |
| FF11 | QA-07,08,24 | Timed recovery and privacy replay | Approved drill / independent reconciliation |
| FF12 | QA-19,21 | Telemetry gap and evidence custody | Release and incident drill / receipt inventory |

New FFC identifiers are child checks, not renamed FF identifiers. Version 1.1 proposals retain original intent and require owner review. The parent checks remain binding, including QA-19 detection, QA-28 cardinality, QA-18 supply chain and QA-07/08 recovery even where a child only tests a subset. No inherited threshold is silently changed.

## 03 — Capability comparison matrices

| Mechanism | Strength | Limitation | Use |
|---|---|---|---|
| NetArchTest / ArchUnitNET | Assembly dependency rules | Not effective grants | PR |
| Contract fixtures | Consumer behavior | Finite versions and semantics | Contract change |
| SQL integration races | Real transaction semantics | Fixture coverage | Release |
| OPA/Rego | Declarative plan guardrails | Unknown values, runtime drift | IaC review |
| k6 | End-to-end open-loop workload | Environment dependent | Capacity gate |
| BenchmarkDotNet | Isolated CPU/allocation cost | Not service p95 | Local optimization |
| Independent drill | Recovery and evidence | Expensive, scoped | Scheduled or material change |

| Pattern | Appropriate change | Stop condition |
|---|---|---|
| Strangler fig | Route selected capability to new adapter | Duplicate financial effect |
| Branch by abstraction | Replace provider implementation behind port | Semantic mismatch |
| Parallel change / expand-contract | Add compatible schema, migrate, retire | Old consumer still active |
| Rolling deployment | Compatible versions overlap | Pool envelope exceeded |
| Blue-green | Separate revisions, controlled traffic | Both writers active independently |
| Canary | Small admitted cohort | Missing evidence or invariant failure |
| Feature flag | Reversible routing | Flag bypasses authorization |
| Shadow traffic | Read-only or synthetic replay | Real external side effects |
| Parallel run | Compare outputs independently | Unexplained discrepancy |

### Fitness matrix (P)

| Child | Parent | Characteristic | Metric / threshold | Trigger | Owner |
|---|---|---|---|---|---|

| FFC-01 | FF01 | Module direction | forbidden edges <= 0 count | PR | Engineering |
| FFC-02 | FF01 | Context isolation | cross-context violations <= 0 count | PR | Engineering |
| FFC-03 | FF01 | Dependency cycles | cycles <= 0 count | PR | Engineering |
| FFC-04 | FF02 | Contract compatibility | incompatible changes <= 0 count | contract change | Integration |
| FFC-05 | FF03 | Financial authority | unauthorized writers <= 0 count | release | Financial control |
| FFC-06 | FF03 | Current authorization | unauthorized commits <= 0 count | release | Identity |
| FFC-07 | FF03 | Maker checker | invalid approvals consumed <= 0 count | release | Financial control |
| FFC-08 | FF03 | Journal atomicity | invariant violations <= 0 count | release | Financial control |
| FFC-09 | FF03 | Idempotency | duplicate effects <= 0 count | release | Payments |
| FFC-10 | FF12 | Independent reconciliation | unexplained effects <= 0 count | release/drill | Audit |
| FFC-11 | FF04 | Writer fencing | old writer commits <= 0 count | recovery drill | Recovery |
| FFC-12 | FF10 | Tenant isolation | cross tenant effects <= 0 count | grant change | Security |
| FFC-13 | FF05 | SQL reserve | reserve >= 20 percent | sizing change | DBA |
| FFC-14 | FF05 | Zone loss | surviving capacity >= 1200 rps | placement change | SRE |
| FFC-15 | FF06 | Cache fallback | fallback reads <= 250 rps | dependency change | Payments |
| FFC-16 | FF06 | Queue drain | drain time <= 600 seconds | dependency change | Integration |
| FFC-17 | FF08 | Telemetry privacy | sensitive markers <= 0 count | telemetry change | Privacy |
| FFC-18 | FF12 | Lineage quality | missing expected receipts <= 0 count | data change | Audit |
| FFC-19 | FF11 | Privacy restore | missing lifecycle receipts <= 0 count | restore drill | Privacy |
| FFC-20 | FF10 | Infrastructure isolation | forbidden paths <= 0 count | IaC change | Security |
| FFC-21 | FF07 | Release integrity | invalid approvals <= 0 count | promotion | Risk |
| FFC-22 | FF09 | Cost complexity | unexplained invoice variance <= 0 SGD | monthly | Finance |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Change proposal] --> B{Mandatory invariants preserved?}
 B -->|No or unknown| X[Block]
 B -->|Yes by evidence| C{Compatible during overlap?}
 C -->|No| D[Expand or isolate migration]
 C -->|Yes| E{Measured extraction benefit?}
 E -->|No| F[Keep modular core]
 E -->|Yes| G{Capacity and independent ownership proven?}
 G -->|No| F
 G -->|Yes| H[Independent approval and canary]
```

Guide03 extraction criteria remain proposed: observe eight weeks; >30% releases solely candidate or >2x independent resource demand with savings; >=90% candidate changes independent of coordinated schema/API release; named on-call owner, approved p95/p99, N/N-1 compatibility, no forbidden references, zero invariant violations in approved suite and positive economics. A local module is preferred when a network boundary adds latency and failure modes without measurable value. Advice process: owner consults affected teams and experts, records rationale and dissent; independent control owners retain veto over mandatory constraints. Exceptions have scope, expiry, compensating controls and accountable risk acceptance; never waive financial invariants.

## 05 — Practical implementation examples and integrated laboratories

All code below is authored illustrative excerpt, not compiled or executed. Use .NET 10/C#14, pinned packages, SQL Server test container matching production compatibility, synthetic fixtures. SQL MI compatibility requires separate testing.

### Assembly boundary

```csharp
using NetArchTest.Rules;
using Xunit;
public class BoundaryTests {
 [Fact] public void DomainDoesNotDependOnInfrastructure() {
   var result = Types.InAssembly(typeof(Payments.Domain.Money).Assembly)
     .ShouldNot().HaveDependencyOn("Payments.Infrastructure").GetResult();
   Assert.True(result.IsSuccessful);
 }
}
```

ArchUnitNET alternative (fixture types and package versions must be supplied):

```csharp
using ArchUnitNET.Loader;
using ArchUnitNET.xUnit;
using static ArchUnitNET.Fluent.ArchRuleDefinition;
var architecture = new ArchLoader().LoadAssemblies(typeof(Payments.Domain.Money).Assembly,
    typeof(Payments.Infrastructure.PostingAdapter).Assembly).Build();
Types().That().ResideInNamespace("Payments.Domain", true)
 .Should().NotDependOnAny(Types().That().ResideInNamespace("Payments.Infrastructure", true))
 .Check(architecture);
```

Use project-reference extraction in CI too; a forbidden type can be unused in compiled IL. ASP.NET Core BFF calls an application port; EF Core handles non-authoritative reads, Microsoft.Data.SqlClient executes the versioned posting procedure. Never substitute cached grants for current authorization.

### Expand-contract outbox schema

```sql
-- Expansion only; verify actual table and lock behavior in staging.
ALTER TABLE dbo.Outbox ADD LineageRef uniqueidentifier NULL;
-- Deploy readers tolerant of NULL, then writers supplying lineage.
-- Backfill only from verified provenance; do not invent historical IDs.
```

```mermaid
stateDiagram-v2
 [*] --> Expand
 Expand --> CompatibleReaders
 CompatibleReaders --> NewWriters
 NewWriters --> VerifiedBackfill
 VerifiedBackfill --> RetireOldReaders
 RetireOldReaders --> Contract
 NewWriters --> CompatibleReaders: rollback routing
```

N/N-1 matrix: old writer/new reader must accept absent optional field; new writer/old reader must tolerate added field or use versioned routing; new/new verifies semantic provenance; old/old baseline. Do not drop old columns until rollback window, consumer inventory, replay retention and independent evidence are satisfied. EF migration runner is distinct from runtime principal. Batch backfill by stable key with bounded log usage and checkpoint; no long transaction across all rows. Test lock escalation and replication lag.

### Contract and invariant tests

```python
def compatible(old, new):
    return all(new['required'].get(k) == v for k,v in old['required'].items())
# This checks required field types only, not semantics or strict consumers.
```

```csharp
// xUnit integration fixture must use real SQL via Testcontainers.
[Fact] public async Task RetryDoesNotDuplicateJournal() {
    var request = await fixture.CreateApprovedSyntheticPaymentAsync();
    var first = await fixture.PostAsync(request);
    var retry = await fixture.PostAsync(request);
    Assert.Equal(first.JournalId, retry.JournalId);
    Assert.Equal(1, await fixture.CountJournalsAsync(request.TenantId, request.Key));
    await fixture.AssertIndependentManifestAsync(request);
}
```

Add changed-hash rejection, concurrent requests, commit-response loss, grant revocation serialized before posting, revision-bound checker proof, rollback after each write, cross-tenant attempts and independent expected journal/outbox receipts. Testcontainers starts a disposable SQL instance; do not use EF InMemory for locks, isolation or constraints. Provider timeout fixture must assert pending/unknown and no blind second payment. Reversal is a new balanced journal, not mutation.

### Policy-as-code and release gate

```rego
package bank.guardrails
import rego.v1
deny contains "dual infrastructure ownership" if {
 some r in input.resources
 count(r.owners) != 1
}
deny contains "unapproved public financial endpoint" if {
 some r in input.resources
 r.financial == true
 r.public_access != false
}
```

Normalize Bicep what-if and Terraform plan into a reviewed input schema; unknown or absent security properties must block independently. Never let both tools own the same resource. GitHub Actions example (use pinned actions and protected environment in real deployment):

```yaml
name: architecture-fitness
on: [pull_request]
jobs:
  static:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4 # illustrative; pin reviewed SHA in production
      - run: python3 validate-architecture-fitness.py architecture-fitness-catalog.json
      - run: dotnet test --filter Category=Architecture
```

Azure DevOps equivalent runs the same commands in an isolated build stage; protected release environment checks must be administered independently. Build success is not release approval. Evidence manifest fields: artifact SHA256, model SHA256, test version, fixture hash, target scope, execution timestamps, raw result digest, independent expected receipt inventory, reviewer identity, expiry and target lease. Sign and verify via separate trust root; verifier is not implemented. Entra workload identity, Key Vault and protected Blob evidence custody are candidate mechanisms. Never store secrets in manifest or telemetry.

### Drift detection

```python
def drift(expected, observed):
    return {'missing': sorted(expected-observed), 'unexpected': sorted(observed-expected)}
```

Compare typed edge sets with inventory timestamp, source completeness and environment. Missing inventory is UNKNOWN. OpenTelemetry traces and Purview lineage supplement but cannot replace independent inventory. BenchmarkDotNet measures adapter translation allocation/CPU; k6 constant-arrival-rate scenarios measure p95/p99 and rejected/dropped requests at 1200 and 2000 rps. Use read-only or isolated synthetic write endpoints. No benchmark results claimed.

### Integrated laboratory plan

**LAB-01 — Module direction** (not executed). Prepare isolated synthetic fixture; Compare compiled references against allowlist; include reflection review. Negative fixture: Inject BFF direct SQL dependency. Candidate acceptance: forbidden edges <= 0 count; additionally retain parent FF01 and QA-15 criteria. Capture Diff and dependency report; owner Engineering reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-02 — Context isolation** (not executed). Prepare isolated synthetic fixture; Inspect public ports and internal visibility. Negative fixture: Reference another context internal entity. Candidate acceptance: cross-context violations <= 0 count; additionally retain parent FF01 and QA-15 criteria. Capture Diff and dependency report; owner Engineering reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-03 — Dependency cycles** (not executed). Prepare isolated synthetic fixture; DFS on typed module edges. Negative fixture: Introduce reverse edge. Candidate acceptance: cycles <= 0 count; additionally retain parent FF01 and QA-15 criteria. Capture Diff and dependency report; owner Engineering reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-04 — Contract compatibility** (not executed). Prepare isolated synthetic fixture; Run old/new producer consumer matrix. Negative fixture: Remove required field. Candidate acceptance: incompatible changes <= 0 count; additionally retain parent FF02 and QA-16 criteria. Capture Version matrix contract tests; owner Integration reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-05 — Financial authority** (not executed). Prepare isolated synthetic fixture; Inspect effective SQL grants and execute denied writes. Negative fixture: Grant projection writer journal access. Candidate acceptance: unauthorized writers <= 0 count; additionally retain parent FF03 and QA-13 criteria. Capture Independent queries and fault injection; owner Financial control reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-06 — Current authorization** (not executed). Prepare isolated synthetic fixture; Race revoke against posting under same serialization protocol. Negative fixture: Revoke before posting linearization. Candidate acceptance: unauthorized commits <= 0 count; additionally retain parent FF03 and QA-09 criteria. Capture Race tests and journal assertions; owner Identity reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-07 — Maker checker** (not executed). Prepare isolated synthetic fixture; Race revision changes and proof reuse. Negative fixture: Self approval. Candidate acceptance: invalid approvals consumed <= 0 count; additionally retain parent FF03 and QA-11 criteria. Capture Race and replay tests; owner Financial control reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-08 — Journal atomicity** (not executed). Prepare isolated synthetic fixture; Inject faults between journal balance audit outbox operations. Negative fixture: Kill transaction before commit. Candidate acceptance: invariant violations <= 0 count; additionally retain parent FF03 and QA-13 criteria. Capture Independent queries and fault injection; owner Financial control reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-09 — Idempotency** (not executed). Prepare isolated synthetic fixture; Retry same scoped key and changed hash; inbox duplicate. Negative fixture: Lose commit response. Candidate acceptance: duplicate effects <= 0 count; additionally retain parent FF03 and QA-12 criteria. Capture Concurrent replay and expected manifest; owner Payments reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-10 — Independent reconciliation** (not executed). Prepare isolated synthetic fixture; Compare independently acquired expected and actual receipts. Negative fixture: Omit provider receipt. Candidate acceptance: unexplained effects <= 0 count; additionally retain parent FF12 and QA-21 criteria. Capture Failure drill and receipt manifest; owner Audit reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-11 — Writer fencing** (not executed). Prepare isolated synthetic fixture; Prove external exclusion then reject stale epochs. Negative fixture: Partition former primary. Candidate acceptance: old writer commits <= 0 count; additionally retain parent FF04 and QA-14 criteria. Capture Independent former-writer exclusion test; owner Recovery reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-12 — Tenant isolation** (not executed). Prepare isolated synthetic fixture; Positive and negative principal/tenant matrix. Negative fixture: Reuse another tenant key. Candidate acceptance: cross tenant effects <= 0 count; additionally retain parent FF10 and QA-10 criteria. Capture Positive and negative principal tests; owner Security reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-13 — SQL reserve** (not executed). Prepare isolated synthetic fixture; Measure safe envelope and rollout overlap. Negative fixture: Add fourth pool connection. Candidate acceptance: reserve >= 20 percent; additionally retain parent FF05 and QA-03 criteria. Capture Connection inventory and load report; owner DBA reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-14 — Zone loss** (not executed). Prepare isolated synthetic fixture; Remove zone and measure admitted throughput. Negative fixture: Concentrate replicas. Candidate acceptance: surviving capacity >= 1200 rps; additionally retain parent FF05 and QA-05 criteria. Capture Zone drill / placement and latency; owner SRE reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-15 — Cache fallback** (not executed). Prepare isolated synthetic fixture; Disable cache and observe admission. Negative fixture: Send 960 reads/s. Candidate acceptance: fallback reads <= 250 rps; additionally retain parent FF06 and QA-04 criteria. Capture Fault run / SQL and rejection counters; owner Payments reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-16 — Queue drain** (not executed). Prepare isolated synthetic fixture; Measure unique completions with arrivals. Negative fixture: Reduce downstream capacity to 200/s. Candidate acceptance: drain time <= 600 seconds; additionally retain parent FF06 and QA-06 criteria. Capture Independent obligation manifest; owner Integration reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-17 — Telemetry privacy** (not executed). Prepare isolated synthetic fixture; Inspect sinks and cardinality separately under QA-28. Negative fixture: Inject synthetic secret marker. Candidate acceptance: sensitive markers <= 0 count; additionally retain parent FF08 and QA-20 criteria. Capture Sink scan and source inventory; owner Privacy reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-18 — Lineage quality** (not executed). Prepare isolated synthetic fixture; Compare expected independent manifest and lineage. Negative fixture: Remove source record. Candidate acceptance: missing expected receipts <= 0 count; additionally retain parent FF12 and QA-21 criteria. Capture Failure drill and receipt manifest; owner Audit reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-19 — Privacy restore** (not executed). Prepare isolated synthetic fixture; Quarantine restore until all holds/deletions replayed. Negative fixture: Omit deletion receipt. Candidate acceptance: missing lifecycle receipts <= 0 count; additionally retain parent FF11 and QA-24 criteria. Capture Independent restore receipts; owner Privacy reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-20 — Infrastructure isolation** (not executed). Prepare isolated synthetic fixture; Compare ownership and probe effective DNS route TLS auth. Negative fixture: Dual IaC ownership. Candidate acceptance: forbidden paths <= 0 count; additionally retain parent FF10 and QA-27 criteria. Capture DNS TCP TLS and authorization reports; owner Security reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-21 — Release integrity** (not executed). Prepare isolated synthetic fixture; Verify digest scope expiry independence and target lease. Negative fixture: Change artifact after approval. Candidate acceptance: invalid approvals <= 0 count; additionally retain parent FF07 and QA-30 criteria. Capture Independent negative tests; owner Risk reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

**LAB-22 — Cost complexity** (not executed). Prepare isolated synthetic fixture; Bridge exclusive cost buckets; separately review change amplification. Negative fixture: Double count shared network. Candidate acceptance: unexplained invoice variance <= 0 SGD; additionally retain parent FF09 and QA-22 criteria. Capture Actual and amortized ledger separately; owner Finance reviews and independent reviewer confirms. Abort on unexpected effects; restore fixture and retain failure evidence.

## 06 — Enterprise banking scenarios

**Payment extraction:** introduce an internal port, measure change amplification, move only orchestration if warranted. Keep SQL current grants, distinct checker, revision-bound proof, journal/balance/audit/outbox in one transaction. Route a cohort by stable tenant-safe key; never dual-post. Rollback routes to compatible implementation, not database restore.

**Provider adapter replacement:** branch by abstraction; map external statuses through ACL; shadow only queries or synthetic submissions. Keep stable provider reference and unknown outcome state. Independent reconciliation must compare actual provider receipts, not adapter self-report. Retire old adapter only after outstanding obligations and replay windows are covered.

**Redis rebuild:** create a new projection generation from authoritative SQL snapshot and subsequent committed changes; validate watermark and totals before atomic generation switch. Bound fallback to 250 reads/s; shed excess and preserve writes. Never promote cache to financial authority.

**Settlement scaling:** increase workers only after SQL pool and downstream unique completion capacity are measured. Stable EventId and inbox transaction prevent duplicate local effects; external provider effect needs independent idempotency/outcome verification. Poison messages quarantine with reason and controlled replay.

**Regional recovery:** freeze and independently establish former writer exclusion before new writer activation; copied epoch rows alone cannot fence two writable databases. Reconcile acknowledged IDs and provider outcomes, replay privacy receipts in quarantine, verify protected evidence. Failback uses higher epoch. Availability cannot override exclusive writer safety.

**Infrastructure migration:** choose Bicep primary or separately scoped Terraform, inventory resource ownership and import/transfer under approved target lock. Private DNS, routing, TLS and effective identity probes before traffic. ACA preferred candidate; AKS only justified by measured requirements. Do not treat logical diagram as deployed inventory.

## 07 — Performance, security and operations

Inherited P13–P15 values are illustrative, not measured. 1200 peak rps, 2000 stress, 30m eligible requests/month, 3m independently reconciled payments/month; 240 offered writes/s at peak. CPU 4ms/request; .5 core at 65% gives 81.25 rps/replica. Peak steady ceil(1200/81.25)=15; balanced 24 survives one zone with 16 replicas; stress steady 25, balanced 39. Placement and warm readiness must be tested. 33/52 overlapping processes with 3 SQL connections each plus 140 other =239/296. Safe envelope for 20% reserve is ceil(296/.8)=370. Adding one per stress process yields 348 and envelope 435. Connection hold time and pool fragmentation require measurement.

| Evolution model | Worked calculation | Interpretation |
|---|---|---|
| Change amplification | 50 touches/20 changes=2.5; candidate 1.5 | Measure coordinated units, not commits |
| Dependency growth (new I) | 12 nodes max directed non-self edges 132; 9 to 12 edges +33.3% | Density alone not quality |
| Migration overlap | 52×4+140=348 connections | 435 envelope at 20% reserve |
| Deployment coordination | 6 changes/h, 20 min target lock =3/h per target | Backlog 3/h on one target |
| Extraction economics | 30h×100−2340=660 SGD/month; 18000/660=27.27 months | No realized savings |
| Compatibility window (new I) | max(14d rollout,30d replay,7d rollback)=30d minimum if concurrent | Verify actual retention and consumers |
| Backfill (new I) | 3m rows/500 rows/s=6000s=100min | Lower bound, log/locks may dominate |
| Replay | 66000/(350−240)=600s | Unique completions, not deliveries |
| Cache loss | 960 reads/s−250=710 shed/degrade | Preserve 240 writes/s |
| Debt cost (new I) | 12h/month×100=1200 SGD/month | Compare remediation and uncertainty |
| Fitness execution (new I) | 40 PRs×5min×2 runners=400 runner-min/month | Add actual runner and reviewer costs |
| Restore | 600GiB×1024/100MiB/s/60+55=157.4min | 30/60/120min objectives unresolved |
| RPO | 10:02:00−10:00:42=78s | Fails candidate 60s; not actual lost count |
| Telemetry | 36k label combinations×13=468k series | Reject tenant/payment labels |
| Cost | 27807.46768 SGD/month /3m=0.00926916 SGD/reconciled payment | Exclusive cost buckets, not quote |

Retry amplification: three nested layers with three attempts each can cause 27 downstream attempts; bound retry budget and avoid retrying ambiguous financial effects. Queue startup 60s at 240 arrivals adds 14400 obligations; total drain from initial outage backlog becomes 60+80400/110=790.9s. Observe oldest age and unique completion. Operational runbook: detect, stop unsafe promotion, preserve evidence, identify owner, mitigate, independently reconcile, resume only with authority. Security telemetry must not include sensitive payloads or high-cardinality identifiers. Missing signal is unknown. SLO and cost thresholds need approved denominators.

## 08 — Best practices and anti-patterns

| Anti-pattern | Correction |
|---|---|
| Architecture tests only in PR | Add runtime grant, recovery and evidence checks |
| One bounded context per service | Extract only when evidence supports benefit |
| Green pipeline equals approval | Separate independent evidence-bound acceptance |
| Dual-write migration | Single authority and compatible routing |
| Contract type check equals compatibility | Consumer behavior and semantic fixtures |
| Permanent exception | Owner, expiry, compensating control and review |
| Drift automatically overwritten | Investigate provenance and approved changes |
| Shared credentials for reconciliation | Independent read-only identity and custody |
| Rollback by restoring financial database | Compatible forward/rollback routing, reconcile effects |

## 09 — Testing and validation

The companion Python validator checks catalog references, component graph cycles, selected forbidden edges, required-field equality and selected authority rules. It rejects all approval claims because trusted verification is absent; this is deliberately fail-closed, not a complete expiry verifier. Run:

```bash
python3 validate-architecture-fitness.py architecture-fitness-catalog.json
```

Actual final output: structural diagnostics []; 12 negative fixtures; six arithmetic assertions; release BLOCKED. Initial run failed because inherited Guide08 ADR list omitted ADR-ARCH-007 and 008; the derived catalog adds those references, with original sources unchanged. No runtime tests, schema conformance, rendering, cloud deployment or reference retrieval executed. The component graph is logical, not compiled. Selected checks cannot establish arbitrary semantic compatibility or full authority correctness. Child mappings inherit primary allocations and are partial; domain experts must review. Source fingerprints below record inspected inputs; inspection targeted relevant rows and catalog structures, not exhaustive semantic audit.

### Source provenance (V-DOC)

- `architecture-decision-records-decision-guide.md` — `3af793f36e495afee9fd3a22baca433981e2fb89ad0d318a925310a615f63d3d`
- `architecture-documentation-views-decision-guide.md` — `18b3e90304abd4985834dfe295e901a7fe8aac283267435cc0e3cb4e3e1c3e25`
- `architecture-evaluation-tradeoff-analysis-decision-guide.md` — `8495a149c430225335b25d9a537f3f5a3179ab8bc65de0b65797574897862388`
- `architecture-fundamentals-quality-attributes-decision-guide.md` — `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58`
- `architecture-styles-system-decomposition-decision-guide.md` — `f881321b0cf7c13645ee6c3ad49313639bd3d8b235f2bf592a6a7516e23b16a0`
- `requirements-architecture-traceability-decision-guide.md` — `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7`
- `domain-context-mapping-decision-guide.md` — `f4195ba310c92c6f2e5fcb4c8b90c399977b1405ff26e65988526febe3857f9a`
- `integration-data-governance-decision-guide.md` — `e05011dcea0512865c2fc05b7b02c279f6508395e67a4cc450a1879ef1c507df`
- `architecture-decision-register.json` — `8c7e63d557e77658996f90cd71a46c4c544057dd6f0355df584812e5e9036339`
- `architecture-decomposition-model.json` — `f55f284f5e6958ec920adea8c5c8b825b1e1e2fa23117c6015d739b2910cb3a6`
- `architecture-description-model.json` — `c6d8b5c2c85538b7f02f3ca0c5b1e5bb7787aaff1dde388ba77e2b2f8af98b25`
- `architecture-evaluation-catalog.json` — `b6a775c8de649fc29e558f34bb4d7a1b739f905d187d791a28f8e86a07df8f3b`
- `domain-context-catalog.json` — `092bcedcbc3b7c1b45bfff9c961b296bfdf1a304a1139c6ad5456babfe0f3522`
- `integration-data-governance-catalog.json` — `9c9659449ac923eb4a0d165ade7fd2abf7445994c2134df3c0df76681b7c5e9f`
- `requirements-traceability-catalog.json` — `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3`
- `review-inputs/enterprise-engineering-master-roadmap.md` — `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446`
- `phase-04-security-engineering-integration-review.md` — `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7`
- `phase-05-cloud-infrastructure-engineering-integration-review.md` — `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12`

## 10 — Production readiness checklist

All gates pending independent evidence. Mandatory failures block affected release; unknown evidence blocks acceptance.

- [ ] FFC-01 Module direction: Compare compiled references against allowlist; include reflection review; independent evidence and owner acceptance.
- [ ] FFC-02 Context isolation: Inspect public ports and internal visibility; independent evidence and owner acceptance.
- [ ] FFC-03 Dependency cycles: DFS on typed module edges; independent evidence and owner acceptance.
- [ ] FFC-04 Contract compatibility: Run old/new producer consumer matrix; independent evidence and owner acceptance.
- [ ] FFC-05 Financial authority: Inspect effective SQL grants and execute denied writes; independent evidence and owner acceptance.
- [ ] FFC-06 Current authorization: Race revoke against posting under same serialization protocol; independent evidence and owner acceptance.
- [ ] FFC-07 Maker checker: Race revision changes and proof reuse; independent evidence and owner acceptance.
- [ ] FFC-08 Journal atomicity: Inject faults between journal balance audit outbox operations; independent evidence and owner acceptance.
- [ ] FFC-09 Idempotency: Retry same scoped key and changed hash; inbox duplicate; independent evidence and owner acceptance.
- [ ] FFC-10 Independent reconciliation: Compare independently acquired expected and actual receipts; independent evidence and owner acceptance.
- [ ] FFC-11 Writer fencing: Prove external exclusion then reject stale epochs; independent evidence and owner acceptance.
- [ ] FFC-12 Tenant isolation: Positive and negative principal/tenant matrix; independent evidence and owner acceptance.
- [ ] FFC-13 SQL reserve: Measure safe envelope and rollout overlap; independent evidence and owner acceptance.
- [ ] FFC-14 Zone loss: Remove zone and measure admitted throughput; independent evidence and owner acceptance.
- [ ] FFC-15 Cache fallback: Disable cache and observe admission; independent evidence and owner acceptance.
- [ ] FFC-16 Queue drain: Measure unique completions with arrivals; independent evidence and owner acceptance.
- [ ] FFC-17 Telemetry privacy: Inspect sinks and cardinality separately under QA-28; independent evidence and owner acceptance.
- [ ] FFC-18 Lineage quality: Compare expected independent manifest and lineage; independent evidence and owner acceptance.
- [ ] FFC-19 Privacy restore: Quarantine restore until all holds/deletions replayed; independent evidence and owner acceptance.
- [ ] FFC-20 Infrastructure isolation: Compare ownership and probe effective DNS route TLS auth; independent evidence and owner acceptance.
- [ ] FFC-21 Release integrity: Verify digest scope expiry independence and target lease; independent evidence and owner acceptance.
- [ ] FFC-22 Cost complexity: Bridge exclusive cost buckets; separately review change amplification; independent evidence and owner acceptance.

- [ ] All D01–D16 and GAP-A01–A13 remain open; do not infer closure from new documentation.
- [ ] CRQ-06-01–04, CRQ-07-01–02 and CRQ-08-01–02 reviewed; no silent source changes.
- [ ] Review CRQ-09-01 derived ADR index omissions and child mapping completeness; CRQ-09-02 implement trusted evidence verifier and runtime fixtures.

## 11 — Architecture Decision Record

**ADR-ARCH-009 — Guided incremental evolution with versioned fitness functions. Status: PROPOSED.** Context: inherited modular financial core and incomplete runtime evidence. Drivers: safe change, independent control, measurable capacity and semantic compatibility. Alternatives: manual review only (slow feedback), automated checks as sole approval (insufficient assurance), layered fitness functions plus independent acceptance (preferred). Decision: preserve FF01–FF12, introduce FFC-01–22 as proposed children, evaluate at PR, release, runtime and drill triggers, require hard constraints before economic optimization. Consequences: increased fixture maintenance and pipeline cost; earlier drift detection; no guarantee of completeness. Review triggers: measured change amplification, failed compatibility, capacity breach, new legal scope, provider change, expired exception. Owners: architecture and affected control owners; actual appointments unverified. Evidence: catalog, raw results, independent manifest, artifact-bound approval. No supersession, implementation or approval. All inherited identifiers retained through source snapshots and catalog references; AE and data lineage objects copied, not redefined.

## 12 — Official references and further reading

Reference pointers (not newly retrieved):

- [Evolutionary Architecture](https://www.evolutionaryarchitecture.com/)
- [Martin Fowler — Parallel Change](https://martinfowler.com/bliki/ParallelChange.html)
- [Martin Fowler — Strangler Fig Application](https://martinfowler.com/bliki/StranglerFigApplication.html)
- [NetArchTest](https://github.com/BenMorris/NetArchTest)
- [ArchUnitNET](https://archunitnet.readthedocs.io/)
- [Microsoft EF Core migrations](https://learn.microsoft.com/ef/core/managing-schemas/migrations/)
- [SQL Server transaction locking and row versioning](https://learn.microsoft.com/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
- [Testcontainers for .NET](https://dotnet.testcontainers.org/)
- [BenchmarkDotNet](https://benchmarkdotnet.org/)
- [Grafana k6](https://grafana.com/docs/k6/latest/)
- [OPA policy language](https://www.openpolicyagent.org/docs/policy-language)
- [Azure Architecture Center](https://learn.microsoft.com/azure/architecture/)
- [Azure Service Bus](https://learn.microsoft.com/azure/service-bus-messaging/)
- [OpenTelemetry](https://opentelemetry.io/docs/)
- [GitHub Actions security](https://docs.github.com/actions/security-for-github-actions)
- [JSON Schema](https://json-schema.org/)

**Next:** Guide 10 — Enterprise Standards & Exceptions, ADR-ARCH-010. Establish a versioned standards register, mandatory guardrails, delegated authority, risk acceptance, compensating controls, expiry and exception review; integrate FF/FFC checks and evidence without allowing exceptions to weaken financial invariants. Complete M2 authoring checkpoint; engineering acceptance remains pending.
