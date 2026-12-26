# Guide 07 — Architecture Evaluation & Trade-off Analysis

Phase 07 · M2 · ADR-ARCH-007 · Proposed · 2026-12-25

Evidence vocabulary: V-DOC = observed source text; V-REF = newly verified external documentation (none in this edition); P = proposed; I = illustrative model; S = static inspection; E = executed local check; U = unknown; A = independently approved (none). This is a synthetic banking design, not a deployed bank. No knowledge assessment.

## 01 — Core principles and mental models

Architecture evaluation asks whether architectural approaches plausibly satisfy stakeholder concerns in specified environments. Design creates approaches; decision-making selects among them; conformance checks actual structures against rules; verification checks specified requirements; validation checks stakeholder needs; assurance constructs a claim–argument–evidence case. Review is a structured examination, not proof. Performance benchmarking measures a defined workload; security assessment examines threat/control effectiveness; regulatory assessment needs applicable legal scope and qualified review; production readiness additionally requires operations, recovery, evidence and independent release authorization.

Scope: payment initiation, approval, posting, settlement, reconciliation, private Azure infrastructure and evidence custody. Include business, financial control, DBA, security, privacy, SRE, platform, integration and independent risk representatives. No workshop attendees actually participated; the following is a worked workshop script. Establish scope, versioned architecture, business drivers, scenario stimuli and acceptance criteria before analysis. Record dissent, uncertainty and missing evidence rather than converting unknowns to passes.

A sensitivity point is an architectural property whose change materially affects a quality response (pool cap affects wait and reserve). A trade-off point affects multiple qualities (warm replicas improve resilience but cost money). A risk is a potentially adverse architectural decision or missing decision; a non-risk is a justified approach under stated assumptions, not a certification. Risk themes group related risks to reveal systemic issues. Distinguish aleatory variability (arrival bursts) from epistemic uncertainty (unknown provider capacity); use ranges, experiments and review triggers rather than false precision.

```mermaid
flowchart LR
 Scope --> Drivers --> Scenarios --> Constraints --> Analysis --> Risks --> Experiments --> Review
 Review -->|new evidence| Scenarios
 Review -->|independent acceptance| Baseline
```

## 02 — Architecture and internal mechanisms

ATAM-style process: prepare architecture and stakeholder scope; present method and business drivers; present architecture; identify architectural approaches; construct utility tree; analyze high-priority scenarios; brainstorm and prioritize additional scenarios; analyze those scenarios; report risks, non-risks, sensitivity and trade-off points. Use preparation and follow-up phases to track actions. QAW discovers quality scenarios early, ADD uses drivers to design iteratively, SAAM examines scenario impacts on architecture, ALMA evaluates modifiability through change scenarios, CBAM adds cost and utility to architecture strategy analysis. None replaces execution evidence.

```mermaid
flowchart TD
 U[Utility] --> P[Performance]
 U --> F[Financial integrity and security]
 U --> R[Resilience]
 U --> M[Modifiability and operations]
 P --> Q1[QA-01 peak latency]
 P --> Q3[QA-03 connection reserve]
 F --> Q9[QA-09 current grants]
 F --> Q13[QA-13 atomic journal]
 R --> Q14[QA-14 exclusive writer]
 R --> Q7[QA-07 recovery]
 M --> Q15[QA-15 fee change]
 M --> Q30[QA-30 release approval]
```

Prioritize importance and difficulty independently (H/M/L). Proposed H/H: QA-03,07,08,09,11,13,14,21,25,30; H/M: QA-01,02,04,05,06,10,12,18,24,27,29,32; remaining scenarios need stakeholder ranking. Never deprioritize mandatory constraints merely because implementation is difficult. Business drivers: financial trust, sustainable service and controlled change. Architectural approaches: modular core, SQL atomic authority, bounded admission, derived cache, durable messaging, independent reconciliation and custody, private networks, fenced regional recovery. Non-risk candidates: local transaction eliminates a cross-service atomic commit requirement; stable event ID supports replay detection; private paths reduce exposure. Each is conditional on actual implementation and negative tests.

## 03 — Capability comparison matrices

| Method | Input | Output | Limitation |
|---|---|---|---|
| QAW | Stakeholder concerns | Prioritized scenarios | Not a design proof |
| ADD | ASRs and constraints | Iterative architecture | Needs evaluation |
| ATAM | Architecture and scenarios | Risks and trade-offs | Workshop judgment |
| SAAM | Change/use scenarios | Impact and interaction | Depends on scenario coverage |
| ALMA | Change profile and goals | Modifiability estimate | Future changes uncertain |
| CBAM | Strategies, utility, cost | Relative economic benefit | Utility estimates subjective |
| Benchmark | Controlled workload | Measured distribution | Environment specific |
| Conformance | Actual dependencies | Violations | Does not prove behavior |

| Alternative | Gate disposition | Reason |
|---|---|---|
| A traditional layered monolith | Fail as specified | Independent duties absent; not a universal indictment of monoliths |
| B cohesive modular monolith | Conditional | Independent control and custody must be demonstrated |
| C modular financial core + supporting workloads | Conditional preferred | Preserves local authority and isolates duties in design |
| D distributed intake/authorization/posting | Conditional | Remote decisions cannot replace transaction-local checks |
| E independently writable financial services | Fail | Violates single financial authority for shared invariants |

All candidates lack runtime acceptance. Conditional scores compare design potential only. Mandatory gate failure cannot be compensated by utility. Unknown mandatory evidence blocks release.

| Criterion | Weight | B | C | D |
|---|---:|---:|---:|---:|

| Financial correctness | 15 | 5 | 5 | 4 |
| Security | 12 | 3 | 5 | 3 |
| Performance | 10 | 5 | 4 | 3 |
| Availability | 8 | 3 | 4 | 3 |
| Modifiability | 8 | 4 | 4 | 4 |
| Deployment independence | 7 | 2 | 4 | 5 |
| Scalability | 7 | 3 | 4 | 5 |
| Operational simplicity | 8 | 5 | 4 | 2 |
| Failure isolation | 6 | 2 | 4 | 4 |
| Organizational ownership | 5 | 3 | 4 | 4 |
| Infrastructure cost | 5 | 5 | 4 | 2 |
| Migration risk | 5 | 4 | 4 | 2 |
| Independent evidence | 4 | 2 | 5 | 4 |

Normalize by total weight; scores are inherited judgments, not measurements. Sensitivity: increase performance weight to 60 while retaining other weights; normalize again. A rank reversal triggers investigation of assumptions, not automatic migration. Pareto dominance requires no worse in every objective and strictly better in at least one. Example minimizing illustrative latency and change effort: B=(100 ms,3 days), C=(120,1), D=(150,2); C dominates D; B and C are nondominated. Do not compare infeasible options on the frontier.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Candidate] --> B{Mandatory design constraints met?}
 B -->|No| X[Reject or redesign]
 B -->|Unknown| Y[Experiment and resolve]
 B -->|Yes| C[Compare utility and cost]
 C --> D{Robust under sensitivity?}
 D -->|No| Y
 D -->|Yes| E[Propose reversible decision]
 E --> F{Runtime evidence and independent approval?}
 F -->|No| G[Block production]
 F -->|Yes| H[Controlled release and review]
```

Mandatory constraints: SQL financial authority, current grants within serialization boundary, tenant isolation, distinct maker/checker, revision-bound proof, immutable journals, durable idempotency, atomic audit/outbox and inbox effect, independent reconciliation, exclusive writer fencing, private connectivity, independent evidence custody. Check positive controls as well as denial. Separate risk acceptance from control waivers; no exception may silently remove financial invariants. A reversible decision has bounded rollback scope and compatible state; destructive migration or external settlement is not undone by redeploying a binary. Use architectural spikes with explicit stop criteria and no production side effects.

## 05 — Practical implementation examples and integrated laboratories

### Authored examples (not compiled or executed)

C# 14 / .NET 10 BenchmarkDotNet: measure pure money arithmetic only; compare allocations and distributions, not SQL or end-to-end latency.

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
BenchmarkRunner.Run<MoneyBench>();
[MemoryDiagnoser]
public class MoneyBench {
    [Params(100, 10000)] public long MinorUnits { get; set; }
    [Benchmark] public long AddFee() => checked(MinorUnits + 25L);
}
```

ASP.NET Core endpoint must map authenticated issuer/subject to internal actor and tenant, then call a SQL posting authority through an application port. EF Core may manage nonfinancial projections; use Microsoft.Data.SqlClient parameterized procedure calls for the authoritative contract. No remote grant result or Redis balance can authorize posting. SQL transaction must lock/check current grants, proof revision and epoch, idempotency and available balance; atomically write balanced journal, audit and outbox. A connection failure after commit is unknown, resolved by durable request identity, not blind retry.

```javascript
// k6: synthetic read-only endpoint; separate offered and admitted outcomes.
import http from 'k6/http';
import {check} from 'k6';
export const options={scenarios:{peak:{executor:'constant-arrival-rate',rate:1200,timeUnit:'1s',duration:'2m',preAllocatedVUs:200,maxVUs:600}},thresholds:{http_req_duration:['p(95)<250'],dropped_iterations:['count==0'],checks:['rate==1']}};
export default function(){const r=http.get(__ENV.LAB_URL+'/synthetic/balance');check(r,{'admitted success':r=>r.status===200});}
```

This read-only example is not the inherited 20% write workload; a separate isolated fixture must exercise posting and independent reconciliation. Report generator saturation, timeouts, rejects, p99 and offered/admitted denominators. Do not run against production.

```csharp
// xUnit + Testcontainers contract sketch; fixture and migrations must be supplied.
// Use MsSqlBuilder with a pinned approved SQL Server image and synthetic credentials.
[Fact]
public async Task DuplicateRequestHasOneFinancialEffect() {
    var results = await Task.WhenAll(fixture.PostSameRequest(), fixture.PostSameRequest());
    Assert.Equal(1, await fixture.CountJournalEffectsForRequest());
    Assert.Equal(0, await fixture.CountUnbalancedJournals());
}
```

The fixture is intentionally unspecified; a real test must use separate connections, deterministic race barriers, expected manifest and independent query identity. SQL Server local compatibility does not prove Azure SQL MI compatibility. NetArchTest example: `Types.InAssembly(domainAssembly).ShouldNot().HaveDependencyOn("Payments.Infrastructure").GetResult().IsSuccessful` must be asserted and supplemented by runtime route and permission tests. Bicep primary and Terraform independently scoped sandbox must never own the same resource. GitHub Actions or Azure DevOps should bind digest, target, model revision and independent approval before promotion. OpenTelemetry traces diagnose, not replace authoritative evidence. Entra workload identities, Key Vault key versions and private paths require separate verification.

### Laboratory protocol

Each AE scenario below is a laboratory specification: use synthetic fixtures, record source and artifact digests, environment, seed, offered load, clocks and independent expected outcomes. Execute baseline and adverse condition, retain raw outputs and positive controls, compare acceptance, record NOT_EXECUTED until actual run. For each failure stop admission if financial effects are uncertain, preserve evidence, reconcile, and obtain authorized resumption. The 32 scenario-specific methods and acceptance criteria appear in section 06. Additional labs: compare B/C/D weights; reproduce Pareto frontier; test common-mode failure; vary pool caps; measure provider startup; replay contract compatibility; test stale release approval; run independent reconciliation. Python companion exercises structural and arithmetic checks only.

## 06 — Enterprise banking scenarios

The following catalog preserves Guide 01 scenario wording and Guide 02 acceptance criteria. Primary allocations come from Guides 03–06; they are not complete semantic traceability. Each row has a proposed evaluation owner, method and evidence obligation. The JSON includes component, context, view, ADR and control references. All runtime evaluations remain NOT_EXECUTED.

### AE-01 — QA-01 — customer latency

 QA-01 — Product / customer latency — Client sends valid request — Peak 1200 rps / API — p95 <=250 ms; report p99, rejects and timeouts — Bounded work / cost — Open-loop k6 / raw histogram and outcome counts 

- Requirement: QR-01; component CMP-02; context BC-03; views VIEW-04, VIEW-05, VIEW-08, VIEW-09, VIEW-12, VIEW-13, VIEW-14, VIEW-17.
- Acceptance: p95 <=250 ms; report p99, rejects and timeouts. Owner: Product.
- Method: Open-loop k6 / raw histogram and outcome counts; test RT-QR-01; evidence: Open-loop k6 / raw histogram and outcome counts.
- Sensitivity/risk: Tail latency hides rejected requests. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-02 — QA-02 — growth

 QA-02 — SRE / growth — Load generator offers 2000 rps — Stress / API and SQL — No unbounded queue; explicit admission contract; zero false commits — Bulkhead / availability — Stress run / offered vs admitted and SQL waits 

- Requirement: QR-02; component CMP-02; context BC-03; views VIEW-04, VIEW-05, VIEW-08, VIEW-09, VIEW-12, VIEW-13, VIEW-14, VIEW-17.
- Acceptance: No unbounded queue; explicit admission contract; zero false commits. Owner: SRE.
- Method: Stress run / offered vs admitted and SQL waits; test RT-QR-02; evidence: Stress run / offered vs admitted and SQL waits.
- Sensitivity/risk: Admission overload. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-03 — QA-03 — reserve

 QA-03 — DBA / reserve — Release controller adds replicas — Peak and stress rollout / SQL — At least 20% validated safe connection reserve; measure pool wait — Pool cap / latency — Connection inventory and load report 

- Requirement: QR-03; component CMP-03; context BC-02; views VIEW-04, VIEW-05, VIEW-06, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-13, VIEW-15, VIEW-16, VIEW-17.
- Acceptance: At least 20% validated safe connection reserve; measure pool wait. Owner: DBA.
- Method: Connection inventory and load report; test RT-QR-03; evidence: Connection inventory and load report.
- Sensitivity/risk: Pool exhaustion. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-04 — QA-04 — dependency loss

 QA-04 — Payments / dependency loss — Redis becomes unavailable — Peak / read path — Fallback <=250 reads/s; preserve writes; excess explicitly shed — Admission / read availability — Fault run / SQL and rejection counters 

- Requirement: QR-04; component CMP-04; context BC-06; views VIEW-04, VIEW-11, VIEW-13.
- Acceptance: Fallback <=250 reads/s; preserve writes; excess explicitly shed. Owner: Payments.
- Method: Fault run / SQL and rejection counters; test RT-QR-04; evidence: Fault run / SQL and rejection counters.
- Sensitivity/risk: Cache stampede. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-05 — QA-05 — zone resilience

 QA-05 — SRE / zone resilience — One zone lost — Peak and stress / compute — Surviving capacity meets admitted contract; 24/39 balanced candidate — Warm replicas / cost — Zone drill / placement and latency 

- Requirement: QR-05; component CMP-10; context BC-16; views VIEW-04, VIEW-12, VIEW-13, VIEW-18, VIEW-20.
- Acceptance: Surviving capacity meets admitted contract; 24/39 balanced candidate. Owner: SRE.
- Method: Zone drill / placement and latency; test RT-QR-05; evidence: Zone drill / placement and latency.
- Sensitivity/risk: Placement and shared dependency loss. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-06 — QA-06 — timely obligations

 QA-06 — Integration / timely obligations — Broker backlog 66000 — Recovery / worker and provider — Drain within 600 s ideal target at 350 unique/s and 240 arrivals/s; measure startup — Parallelism / provider limits — Independent obligation manifest 

- Requirement: QR-06; component CMP-07; context BC-09; views VIEW-01, VIEW-03, VIEW-04, VIEW-10, VIEW-14.
- Acceptance: Drain within 600 s ideal target at 350 unique/s and 240 arrivals/s; measure startup. Owner: Integration.
- Method: Independent obligation manifest; test RT-QR-06; evidence: Independent obligation manifest.
- Sensitivity/risk: Provider throttling and startup. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-07 — QA-07 — outage

 QA-07 — Business continuity / outage — Primary region unavailable — DR / full payment chain — Measure 30/60/120 min candidates; unresolved target blocks approval — Warm standby / cost — Timed recovery and reconciliation report 

- Requirement: QR-07; component CMP-11; context BC-15; views VIEW-04, VIEW-15.
- Acceptance: Measure 30/60/120 min candidates; unresolved target blocks approval. Owner: Business continuity.
- Method: Timed recovery and reconciliation report; test RT-QR-07; evidence: Timed recovery and reconciliation report.
- Sensitivity/risk: Unapproved recovery objective. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-08 — QA-08 — loss

 QA-08 — Financial control / loss — Forced failover — DR / acknowledged outcomes — Measure business RPO against 60 s candidate; no unexplained effects — Replication and receipts / latency — Expected versus recovered ID manifest 

- Requirement: QR-08; component CMP-11; context BC-15; views VIEW-04, VIEW-15.
- Acceptance: Measure business RPO against 60 s candidate; no unexplained effects. Owner: Financial control.
- Method: Expected versus recovered ID manifest; test RT-QR-08; evidence: Expected versus recovered ID manifest.
- Sensitivity/risk: Acknowledged outcome loss. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-09 — QA-09 — revoked access

 QA-09 — Identity / revoked access — Administrator revokes grant — Concurrent approval / SQL — Zero unauthorized commits after revocation serialization point — Transactional grant check / contention — Race tests and journal assertions 

- Requirement: QR-09; component CMP-03; context BC-02; views VIEW-04, VIEW-05, VIEW-06, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-13, VIEW-15, VIEW-16, VIEW-17.
- Acceptance: Zero unauthorized commits after revocation serialization point. Owner: Identity.
- Method: Race tests and journal assertions; test RT-QR-09; evidence: Race tests and journal assertions.
- Sensitivity/risk: Revocation race. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-10 — QA-10 — tenant isolation

 QA-10 — Security / tenant isolation — Actor requests other tenant — Normal and stale cache / API SQL — Zero cross-tenant reads or effects — Composite keys and authorization / complexity — Positive and negative principal tests 

- Requirement: QR-10; component CMP-03; context BC-02; views VIEW-04, VIEW-05, VIEW-06, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-13, VIEW-15, VIEW-16, VIEW-17.
- Acceptance: Zero cross-tenant reads or effects. Owner: Security.
- Method: Positive and negative principal tests; test RT-QR-10; evidence: Positive and negative principal tests.
- Sensitivity/risk: Tenant key confusion. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-11 — QA-11 — segregation

 QA-11 — Financial control / segregation — Maker attempts own approval — Normal and concurrent / posting — Zero self-approved journals; revision-bound proof — Current checker guard / latency — Race and replay tests 

- Requirement: QR-11; component CMP-03; context BC-04; views VIEW-04, VIEW-05, VIEW-06, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-13, VIEW-15, VIEW-16, VIEW-17.
- Acceptance: Zero self-approved journals; revision-bound proof. Owner: Financial control.
- Method: Race and replay tests; test RT-QR-11; evidence: Race and replay tests.
- Sensitivity/risk: Stale approval proof. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-12 — QA-12 — duplicate prevention

 QA-12 — Payments / duplicate prevention — Client retries same ID or altered hash — Timeout and restart / SQL — One effect for same hash; changed hash rejected — Durable idempotency / storage — Concurrent replay and expected manifest 

- Requirement: QR-12; component CMP-03; context BC-02; views VIEW-04, VIEW-05, VIEW-06, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-13, VIEW-15, VIEW-16, VIEW-17.
- Acceptance: One effect for same hash; changed hash rejected. Owner: Payments.
- Method: Concurrent replay and expected manifest; test RT-QR-12; evidence: Concurrent replay and expected manifest.
- Sensitivity/risk: Duplicate or altered request. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-13 — QA-13 — accounting

 QA-13 — Financial control / accounting — Concurrent debits and crash — Posting transaction — Zero unbalanced journals, overdrafts, missing mandatory audit/outbox — Atomic SQL / contention — Independent queries and fault injection 

- Requirement: QR-13; component CMP-03; context BC-05; views VIEW-04, VIEW-05, VIEW-06, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-13, VIEW-15, VIEW-16, VIEW-17.
- Acceptance: Zero unbalanced journals, overdrafts, missing mandatory audit/outbox. Owner: Financial control.
- Method: Independent queries and fault injection; test RT-QR-13; evidence: Independent queries and fault injection.
- Sensitivity/risk: Partial financial effect. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-14 — QA-14 — split brain

 QA-14 — Recovery / split brain — Old writer resumes — Failover / both regions — Zero old-writer commits; no new writer before exclusion proof — External fence and epoch / RTO — Independent former-writer exclusion test 

- Requirement: QR-14; component CMP-11; context BC-17; views VIEW-04, VIEW-15.
- Acceptance: Zero old-writer commits; no new writer before exclusion proof. Owner: Recovery.
- Method: Independent former-writer exclusion test; test RT-QR-14; evidence: Independent former-writer exclusion test.
- Sensitivity/risk: Former writer remains active. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-15 — QA-15 — change cost

 QA-15 — Engineering / change cost — Developer changes fee rule — Normal release / modules — Only fee and posting contract owners touched; <=2 production modules candidate — Information hiding / abstraction — Diff and dependency report 

- Requirement: QR-15; component CMP-02; context BC-03; views VIEW-04, VIEW-05, VIEW-08, VIEW-09, VIEW-12, VIEW-13, VIEW-14, VIEW-17.
- Acceptance: Only fee and posting contract owners touched; <=2 production modules candidate. Owner: Engineering.
- Method: Diff and dependency report; test RT-QR-15; evidence: Diff and dependency report.
- Sensitivity/risk: Change amplification. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-16 — QA-16 — compatibility

 QA-16 — Integration / compatibility — Provider adds optional field — Mixed versions / event contract — All supported consumers parse; no semantic change to existing fields — Expand-contract / maintenance — Version matrix contract tests 

- Requirement: QR-16; component CMP-06; context BC-08; views VIEW-04, VIEW-10, VIEW-13, VIEW-17.
- Acceptance: All supported consumers parse; no semantic change to existing fields. Owner: Integration.
- Method: Version matrix contract tests; test RT-QR-16; evidence: Version matrix contract tests.
- Sensitivity/risk: Semantic contract drift. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-17 — QA-17 — reproducibility

 QA-17 — QA / reproducibility — Test runner repeats fixture — Isolated SQL / test suite — Same seed yields same invariant outcomes in 10 runs — Deterministic clocks / realism — Seeded test logs 

- Requirement: QR-17; component CMP-10; context BC-16; views VIEW-04, VIEW-12, VIEW-13, VIEW-18, VIEW-20.
- Acceptance: Same seed yields same invariant outcomes in 10 runs. Owner: QA.
- Method: Seeded test logs; test RT-QR-17; evidence: Seeded test logs.
- Sensitivity/risk: Nondeterministic fixtures. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-18 — QA-18 — trust

 QA-18 — Supply chain / trust — Modified image presented — Promotion / release gate — Zero unverified digest promotions — Signature and provenance / lead time — Independent verification manifest 

- Requirement: QR-18; component CMP-10; context BC-16; views VIEW-04, VIEW-12, VIEW-13, VIEW-18, VIEW-20.
- Acceptance: Zero unverified digest promotions. Owner: Supply chain.
- Method: Independent verification manifest; test RT-QR-18; evidence: Independent verification manifest.
- Sensitivity/risk: Untrusted artifact. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-19 — QA-19 — diagnosis

 QA-19 — SRE / diagnosis — Injected SQL delay — Peak / telemetry — Identify affected dependency within 5 min candidate; missing signal unknown — Correlation / telemetry cost — Incident timeline and trace IDs 

- Requirement: QR-19; component CMP-12; context BC-18; views VIEW-04, VIEW-17.
- Acceptance: Identify affected dependency within 5 min candidate; missing signal unknown. Owner: SRE.
- Method: Incident timeline and trace IDs; test RT-QR-19; evidence: Incident timeline and trace IDs.
- Sensitivity/risk: Missing telemetry. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-20 — QA-20 — confidentiality

 QA-20 — Privacy / confidentiality — Sensitive synthetic marker emitted — All sinks / telemetry — Zero marker or token in exported logs/traces — Allowlist / diagnostic detail — Sink scan and source inventory 

- Requirement: QR-20; component CMP-12; context BC-18; views VIEW-04, VIEW-17.
- Acceptance: Zero marker or token in exported logs/traces. Owner: Privacy.
- Method: Sink scan and source inventory; test RT-QR-20; evidence: Sink scan and source inventory.
- Sensitivity/risk: Sensitive export. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-21 — QA-21 — accountability

 QA-21 — Audit / accountability — Evidence sink fails — Posting and release / audit — Mandatory atomic audit retained; promotion quarantined until complete receipts — Separate custody / availability — Failure drill and receipt manifest 

- Requirement: QR-21; component CMP-09; context BC-11; views VIEW-04, VIEW-11, VIEW-16.
- Acceptance: Mandatory atomic audit retained; promotion quarantined until complete receipts. Owner: Audit.
- Method: Failure drill and receipt manifest; test RT-QR-21; evidence: Failure drill and receipt manifest.
- Sensitivity/risk: Incomplete evidence custody. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-22 — QA-22 — affordability

 QA-22 — Finance / affordability — Monthly cost export arrives — Accounting / all 16 buckets — 100% invoice bridge or explicit unresolved variance; unit cost per reconciled ID — Allocation / operational effort — Actual and amortized ledger separately 

- Requirement: QR-22; component CMP-10; context BC-16; views VIEW-04, VIEW-12, VIEW-13, VIEW-18, VIEW-20.
- Acceptance: 100% invoice bridge or explicit unresolved variance; unit cost per reconciled ID. Owner: Finance.
- Method: Actual and amortized ledger separately; test RT-QR-22; evidence: Actual and amortized ledger separately.
- Sensitivity/risk: Double counted cost. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-23 — QA-23 — inclusion

 QA-23 — Accessibility / inclusion — Keyboard-only operator approves — BFF / workflow — All critical steps keyboard operable; no inaccessible blocker in agreed test set — Accessible interaction / UI effort — Manual and automated accessibility report 

- Requirement: QR-23; component CMP-01; context BC-01; views VIEW-01, VIEW-03, VIEW-04, VIEW-08, VIEW-12.
- Acceptance: All critical steps keyboard operable; no inaccessible blocker in agreed test set. Owner: Accessibility.
- Method: Manual and automated accessibility report; test RT-QR-23; evidence: Manual and automated accessibility report.
- Sensitivity/risk: Inaccessible approval. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-24 — QA-24 — restore

 QA-24 — Privacy / restore — Old backup restored — Quarantine / data sinks — All applicable deletion/hold receipts reconciled before release — Privacy replay / RTO — Independent restore receipts 

- Requirement: QR-24; component CMP-11; context BC-15; views VIEW-04, VIEW-15.
- Acceptance: All applicable deletion/hold receipts reconciled before release. Owner: Privacy.
- Method: Independent restore receipts; test RT-QR-24; evidence: Independent restore receipts.
- Sensitivity/risk: Privacy replay omission. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-25 — QA-25 — ambiguous settlement

 QA-25 — Integration / ambiguous settlement — Provider times out after effect — Worker / provider simulator — No blind duplicate payment; unresolved outcome stays pending — Stable reference / completion latency — Provider and SQL reconciliation 

- Requirement: QR-25; component CMP-08; context BC-10; views VIEW-01, VIEW-03, VIEW-04, VIEW-12, VIEW-16.
- Acceptance: No blind duplicate payment; unresolved outcome stays pending. Owner: Integration.
- Method: Provider and SQL reconciliation; test RT-QR-25; evidence: Provider and SQL reconciliation.
- Sensitivity/risk: Ambiguous external effect. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-26 — QA-26 — deployment

 QA-26 — Platform / deployment — New revision fails health — Canary / ACA — No unauthorized effect; compatible rollback or forward; measure recovery — Progressive delivery / cost — Release timeline and invariant tests 

- Requirement: QR-26; component CMP-10; context BC-16; views VIEW-04, VIEW-12, VIEW-13, VIEW-18, VIEW-20.
- Acceptance: No unauthorized effect; compatible rollback or forward; measure recovery. Owner: Platform.
- Method: Release timeline and invariant tests; test RT-QR-26; evidence: Release timeline and invariant tests.
- Sensitivity/risk: Incompatible rollback. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-27 — QA-27 — network isolation

 QA-27 — Security / network isolation — Nonprod identity attempts prod path — Separate hubs / private endpoint — Zero forbidden routes and target grants; healthy positive control — Segmentation / convenience — DNS TCP TLS and authorization reports 

- Requirement: QR-27; component CMP-10; context BC-16; views VIEW-04, VIEW-12, VIEW-13, VIEW-18, VIEW-20.
- Acceptance: Zero forbidden routes and target grants; healthy positive control. Owner: Security.
- Method: DNS TCP TLS and authorization reports; test RT-QR-27; evidence: DNS TCP TLS and authorization reports.
- Sensitivity/risk: Network or identity bypass. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-28 — QA-28 — cardinality

 QA-28 — SRE / cardinality — New unbounded metric label — Telemetry pipeline — Reject tenant/payment IDs as labels; measure active series against approved budget — Bounded labels / detail — Series inventory and billing export 

- Requirement: QR-28; component CMP-12; context BC-18; views VIEW-04, VIEW-17.
- Acceptance: Reject tenant/payment IDs as labels; measure active series against approved budget. Owner: SRE.
- Method: Series inventory and billing export; test RT-QR-28; evidence: Series inventory and billing export.
- Sensitivity/risk: Unbounded labels. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-29 — QA-29 — portability

 QA-29 — Architecture / portability — DB target changes — SQL MI compatibility lab — All required SQL features and financial tests pass before migration — Compatibility adapter / complexity — Feature matrix and integration results 

- Requirement: QR-29; component CMP-03; context BC-02; views VIEW-04, VIEW-05, VIEW-06, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-13, VIEW-15, VIEW-16, VIEW-17.
- Acceptance: All required SQL features and financial tests pass before migration. Owner: Architecture.
- Method: Feature matrix and integration results; test RT-QR-29; evidence: Feature matrix and integration results.
- Sensitivity/risk: SQL feature mismatch. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-30 — QA-30 — governance

 QA-30 — Risk / governance — Expired approval reused — Deployment gate — Zero stale or mismatched manifest promotions — Digest scope expiry binding / speed — Independent negative tests 

- Requirement: QR-30; component CMP-10; context BC-16; views VIEW-04, VIEW-12, VIEW-13, VIEW-18, VIEW-20.
- Acceptance: Zero stale or mismatched manifest promotions. Owner: Risk.
- Method: Independent negative tests; test RT-QR-30; evidence: Independent negative tests.
- Sensitivity/risk: Stale approval. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-31 — QA-31 — resource use

 QA-31 — Sustainability / resource use — Demand falls — Compute / idle period — Report energy estimate per reconciled transaction with method and uncertainty; target unresolved — Scale down / warm capacity — Meter and emissions-factor provenance 

- Requirement: QR-31; component CMP-10; context BC-16; views VIEW-04, VIEW-12, VIEW-13, VIEW-18, VIEW-20.
- Acceptance: Report energy estimate per reconciled transaction with method and uncertainty; target unresolved. Owner: Sustainability.
- Method: Meter and emissions-factor provenance; test RT-QR-31; evidence: Meter and emissions-factor provenance.
- Sensitivity/risk: Uncertain energy attribution. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

### AE-32 — QA-32 — key recovery

 QA-32 — Operations / key recovery — Historical key needed — Restore / Key Vault and backup — Authorized decrypt succeeds; unauthorized use denied — Versioned custody / complexity — Rotation and restore transcript 

- Requirement: QR-32; component CMP-11; context BC-15; views VIEW-04, VIEW-15.
- Acceptance: Authorized decrypt succeeds; unauthorized use denied. Owner: Operations.
- Method: Rotation and restore transcript; test RT-QR-32; evidence: Rotation and restore transcript.
- Sensitivity/risk: Historical key unavailable. Compare baseline and adverse stimulus; measure the response and record uncertainty. Status: NOT_EXECUTED.

## 07 — Performance, security and operations

### Inherited quantitative models (I)

P13–P15 accounting: 30m eligible requests and 3m independently reconciled payments per 30-day month; 1200 rps peak, 2000 stress, 20% offered writes at peak (240/s). Distinguish offered writes from unique committed and reconciled payments. CPU 4 ms/request, 0.5 cores per replica at 65% utilization gives 81.25 rps/replica; ceil(1200/81.25)=15 steady, ceil(2000/81.25)=25. Balanced three-zone counts 24 and 39 survive loss of one zone with 16 and 26 replicas; 18 replicas survive with 12, theoretical 975 rps. Placement and shared dependencies remain unknown. ACA versus conditional AKS: compare measured zone placement, startup, resource isolation, operator effort, node capacity and deployment overlap; do not assume equivalent SKU or scheduler behavior. AKS requires justified capability, not merely more knobs.

Rollout 24+6+3=33 and 39+10+3=52 processes. Pool cap 3 plus 140 other connections gives 239 and 296; safe envelope for 20% reserve = ceil(296/.8)=370. At 300 capacity stress spare 1.33%; peak 20.33%. Pool cap 4 gives 272 peak and only 9.33% reserve. Multiple identities and strings multiply pools. Little's Law L=λW: 1200 requests/s holding SQL for 100ms require mean 120 concurrent connections, exceeding 72 steady API pool slots. Not all requests hold SQL; measure actual hold time and wait. M/M/1 illustrative mean response 1/(μ−λ), with μ=100/s and λ=80/s gives 50ms; at 95/s gives 200ms. Poisson/exponential and single-server assumptions rarely hold for financial workloads; measure tail and burst behavior.

Cache: 960 eligible reads/s at 90% hit =>96 misses; outage gives 960 misses, safe fallback 250, shed 710 optional reads while preserving 240 writes. Minimum hit ratio 1−250/960=73.96%. Redis never authoritative. Queue: 66000 backlog, 350 unique completions/s minus 240 arrivals/s =>600s; 60s startup adds 14400, total 60+80400/110=790.91s. If capacity <= arrivals backlog cannot drain. Service Bus at-least-once obligations require durable inbox, stable event IDs, bounded retries and independent reconciliation. Synchronous calls suit immediate authoritative response; asynchronous integration decouples completion but introduces lag and ambiguous outcomes.

SQL log 240×32KiB=7.5MiB/s; 30% margin 9.75. Data IOPS 960×6+240×4=6720. SQL MI vs VM: test exact required SQL features, transaction semantics, failover, recovery, performance, licensing and exit; VM alternative retains more operational responsibility. Neither has measured compatibility here.

### New latency and reliability illustrations

A serial path budget example: gateway 20ms, BFF 20, core 35, SQL 100, network 25, reserve 50 =>250ms. These are allocated budgets, not sums of measured p95s; percentile sums are not generally the end-to-end percentile. D adds two remote calls at illustrative 15ms each and 1ms CPU/request, consuming 30ms of reserve and raising peak CPU to 6 cores, stress to 10. If each extra call transfers 4KiB total, peak network amplification =1200×2×4096×8/1e6=78.64 Mbit/s. Three nested retry layers with three attempts each can amplify to 27 downstream attempts; cap aggregate retry budget and use idempotency. Critical path for parallel work is max of branches plus join overhead, not sum; correlated tail delays can defeat independence assumptions.

```mermaid
flowchart LR
 Gateway --> API --> SQL
 SQL --> Receipt
```

Serial independent availability .9995×.9995×.9999=.99890035, approximately 47.5 min downtime/30d. Parallel independent pair with q=.001 has unavailability q²=.000001. Shared common-mode c=.0005 gives c+(1−c)q²=.0005009995, 21.6432 min, exceeding candidate 99.95% budget 21.6 min before switching. Availability is eligible successful requests or time, depending on defined SLI; do not conflate. Fail closed if former writer exclusion cannot be established; a copied epoch row in two writable databases is not a global fence.

```mermaid
flowchart TD
 F[Payment unavailable] --> OR[OR]
 OR --> G[Gateway failure]
 OR --> S[SQL authority unavailable]
 OR --> C[Common mode]
 S --> AND[AND under independent redundancy]
 AND --> P[Primary unavailable]
 AND --> R[Standby unavailable or not safely promotable]
```

Restore 600GiB at 100MiB/s =102.4 min transfer; fixed 55min =>157.4min. For 120min candidate need 157.54MiB/s theoretical; 30/60/120 objectives unresolved. Warm critical path 53min illustrative; hot standby reduces startup but raises cost and may share failure modes; isolated restore protects against some corruption but needs privacy replay, key recovery, fencing and reconciliation. RPO 78s versus candidate 60s exceeds by 18s; 240×78=18720 potential instructions, not actual missing payments. Measure acknowledged outcomes and external receipts. No recovery approval without BIA and drill.

### Economics, telemetry and qualitative evaluation

Inherited monthly SGD 27807.46768; annual 333689.61216; 36 months plus 18000 transition =1019068.83648; per reconciled payment .009269156. Separate actual invoice and amortized allocation; no live pricing. Guide03 distributed increment 2340/month; 30 engineering hours saved at 100/h gives net 660/month; migration 18000 =>27.27 months simple payback, first year −10080. Break-even 23.4 hours/month before migration; first-year break-even 38.4 hours/month. Opportunity cost is forgone alternative value; cost of delay is value lost per time; avoid counting labor savings twice. Risk-adjusted example (new I): 10% probability of 100000 loss gives expected loss 10000; reducing to 4% saves 6000 expected, but mandatory financial controls cannot be justified away by EMV. CBAM-style example: strategy X utility improvement 20 weighted units at 10000 cost =>.002 units/SGD; Y 12 at 4000 =>.003; compare feasible portfolios, dependencies, uncertainty and time horizon. Utility is elicited preference, not currency.

Telemetry stress 950.4m requests/month distinct from accounting 30m. 468000 series at 30s scrape =>40.4352b samples/month; hypothetical 50m budget permits 578.7 average series. Reject tenant/payment labels, use bounded route/outcome dimensions, keep authoritative audit unsampled. C09 stress 1997.46768 vs alternative 1013.376, difference 984.09168 not realized savings. Missing telemetry unknown. Deployment speed versus assurance: parallelize independent checks, never skip digest/scope/expiry binding or target lock. Canary 60rps×600s=36000 requests; zero observed failures gives approximate rule-of-three upper bound .0083% under independence, not proof of correctness.

Qualitative evaluation: measure afferent/efferent dependencies, change amplification (modules and teams touched per change), cohesion by capability, contract compatibility across supported versions, testability by deterministic fixture and fault injection, deployability by independent rollback and migration compatibility, operability by incident diagnosis and runbook success. Cognitive load and team ownership require actual interviews and on-call evidence. Guide03 component DAG is static, not runtime topology. Security review maps trust boundaries to threats, current grants and least privilege, positive/negative tenant tests, workload identity, private DNS/routes/TLS and target authorization separately. Privacy requires source allowlists, retention/hold/deletion and restore receipts. Audit custody independent of release and financial runtime. Performance optimization must preserve serialization and current authorization; cache only derived data. Use threat-to-control-to-test-to-evidence mappings from Phase04/05; no inferred control effectiveness.

### Consolidated risk themes (P)

| Theme | Sensitivity | Trade-off | Proposed owner | Evidence |
|---|---|---|---|---|
| Financial authority | grant serialization, epoch | latency vs correctness | Financial control | race and former-writer drill |
| Capacity | pool cap, zone placement | reserve vs cost | DBA/SRE | open-loop load and rollout |
| Recovery | restore throughput, provider ambiguity | RTO vs custody | Continuity | timed independent reconciliation |
| Integration | unique completion rate | lag vs coupling | Integration | replay and provider simulator |
| Governance | digest binding, independent reviewer | speed vs assurance | Risk | negative promotion tests |
| Observability | cardinality, sampling | detail vs cost | SRE/privacy | sink inventory and billing |

## 08 — Best practices and anti-patterns

Use scenario-specific metrics and denominators; distinguish model inputs from outputs and observations. Maintain immutable baselines and explicit source hashes. Record uncertainty, dissent and review triggers. Do not score failed constraints, average incompatible units, add percentiles as if deterministic, assume independent failures, equate broker acknowledgments with settlement, infer security from private networking, treat zero detected violations as completeness, or use microbenchmarks as production SLO evidence. Do not silently normalize repeated ADR references in source. CRQ-06-01 through CRQ-06-04 remain open: duplicate ADR references, partial security mappings, observed inventory/trust allocations, domain expert review/rendering. Propose CRQ-07-01 to approve evaluation criteria and BIA targets; CRQ-07-02 to bind runtime evidence and scenario versions; neither changes source.

## 09 — Testing and validation

Actual local command: `python validate-architecture-evaluation.py architecture-evaluation-catalog.json`.

```text
Structural diagnostics: []
Negative fixtures: 12
Inherited scores B/C/D: [3.72, 4.31, 3.48]
Performance sensitivity: [4.1466666666666665, 4.206666666666667, 3.32]
Pareto: ['B', 'C']
Arithmetic assertions passed; production acceptance BLOCKED
```

The validator checks reference membership, selected mandatory gate, weights, allowed unit vocabulary, presence of acceptance/evidence fields and unsupported acceptance in this proposed baseline. It does not prove metric dimensional consistency beyond vocabulary, semantic correctness, graph completeness, cryptographic authenticity or actual independent approval. Negative fixtures mutate one field each. Source fingerprints are provenance, not signatures. No runtime C#, SQL, cloud, k6, BenchmarkDotNet, Testcontainers or diagram rendering performed. No official references newly retrieved. Source inspection targeted: original ADR sections, catalog objects, QA rows, roadmap entry, integration review controls and arithmetic, Guide05/06 limitations; not exhaustive semantic audit.

### Source inventory (V-DOC)

| Source | SHA-256 |
|---|---|

| architecture-fundamentals-quality-attributes-decision-guide.md | `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58` |
| requirements-architecture-traceability-decision-guide.md | `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7` |
| architecture-styles-system-decomposition-decision-guide.md | `f881321b0cf7c13645ee6c3ad49313639bd3d8b235f2bf592a6a7516e23b16a0` |
| domain-context-mapping-decision-guide.md | `f4195ba310c92c6f2e5fcb4c8b90c399977b1405ff26e65988526febe3857f9a` |
| architecture-decision-records-decision-guide.md | `3af793f36e495afee9fd3a22baca433981e2fb89ad0d318a925310a615f63d3d` |
| architecture-documentation-views-decision-guide.md | `18b3e90304abd4985834dfe295e901a7fe8aac283267435cc0e3cb4e3e1c3e25` |
| requirements-traceability-catalog.json | `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3` |
| architecture-decomposition-model.json | `f55f284f5e6958ec920adea8c5c8b825b1e1e2fa23117c6015d739b2910cb3a6` |
| domain-context-catalog.json | `092bcedcbc3b7c1b45bfff9c961b296bfdf1a304a1139c6ad5456babfe0f3522` |
| architecture-decision-register.json | `8c7e63d557e77658996f90cd71a46c4c544057dd6f0355df584812e5e9036339` |
| architecture-description-model.json | `c6d8b5c2c85538b7f02f3ca0c5b1e5bb7787aaff1dde388ba77e2b2f8af98b25` |
| review-inputs/enterprise-engineering-master-roadmap.md | `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446` |
| phase-04-security-engineering-integration-review.md | `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7` |
| phase-05-cloud-infrastructure-engineering-integration-review.md | `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12` |

### Inherited identifier inventory (unchanged)

**requirements:** BR-01, BR-02, BR-03, FR-01, FR-02, FR-03, FR-04, FR-05, FR-06, FR-07, FR-08, CON-01, CON-02, CON-03, CON-04, IF-01, IF-02, IF-03, DATA-01, DATA-02, DATA-03, OPS-01, OPS-02, OPS-03, OPS-04, ASM-01, ASM-02, ASM-03, QR-01, QR-02, QR-03, QR-04, QR-05, QR-06, QR-07, QR-08, QR-09, QR-10, QR-11, QR-12, QR-13, QR-14, QR-15, QR-16, QR-17, QR-18, QR-19, QR-20, QR-21, QR-22, QR-23, QR-24, QR-25, QR-26, QR-27, QR-28, QR-29, QR-30, QR-31, QR-32, SEC-001, SEC-002, SEC-003, SEC-004, SEC-005, SEC-006, SEC-007, SEC-008, SEC-009, SEC-010, SEC-011, SEC-012, SEC-013, SEC-014, SEC-015, SEC-016, SEC-017, SEC-018, SEC-019, SEC-020, SEC-021, SEC-022, SEC-023, SEC-024, SEC-025, SEC-026, SEC-027, SEC-028, SEC-029, SEC-030

**components:** CMP-01, CMP-02, CMP-03, CMP-04, CMP-05, CMP-06, CMP-07, CMP-08, CMP-09, CMP-10, CMP-11, CMP-12

**contexts:** BC-01, BC-02, BC-03, BC-04, BC-05, BC-06, BC-07, BC-08, BC-09, BC-10, BC-11, BC-12, BC-13, BC-14, BC-15, BC-16, BC-17, BC-18

**contracts:** IC-01, IC-02, IC-03, IC-04, IC-05, IC-06, IC-07, IC-08, IC-09, IC-10, IC-11, IC-12, IC-13, IC-14, IC-15, IC-16, IC-17, IC-18

**relationships:** REL-01, REL-02, REL-03, REL-04, REL-05, REL-06, REL-07, REL-08, REL-09, REL-10, REL-11, REL-12, REL-13, REL-14, REL-15, REL-16, REL-17, REL-18

**controls:** CT-001, CT-002, CT-003, CT-004, CT-005, CT-006, CT-007, CT-008, CT-009, CT-010, CT-011, CT-012, CT-013, CT-014, CT-015, CT-016, CT-017, CT-018, CT-019, CT-020, CT-021, CT-022, CT-023, CT-024, CT-025, CT-026, CT-027, CT-028, CT-029, CT-030

**quality_attributes:** QA-01, QA-02, QA-03, QA-04, QA-05, QA-06, QA-07, QA-08, QA-09, QA-10, QA-11, QA-12, QA-13, QA-14, QA-15, QA-16, QA-17, QA-18, QA-19, QA-20, QA-21, QA-22, QA-23, QA-24, QA-25, QA-26, QA-27, QA-28, QA-29, QA-30, QA-31, QA-32

**fitness_functions:** FF01, FF02, FF03, FF04, FF05, FF06, FF07, FF08, FF09, FF10, FF11, FF12

**tests:** RT-BR-01, RT-BR-02, RT-BR-03, RT-FR-01, RT-FR-02, RT-FR-03, RT-FR-04, RT-FR-05, RT-FR-06, RT-FR-07, RT-FR-08, RT-CON-01, RT-CON-02, RT-CON-03, RT-CON-04, RT-IF-01, RT-IF-02, RT-IF-03, RT-DATA-01, RT-DATA-02, RT-DATA-03, RT-OPS-01, RT-OPS-02, RT-OPS-03, RT-OPS-04, RT-ASM-01, RT-ASM-02, RT-ASM-03, RT-QR-01, RT-QR-02, RT-QR-03, RT-QR-04, RT-QR-05, RT-QR-06, RT-QR-07, RT-QR-08, RT-QR-09, RT-QR-10, RT-QR-11, RT-QR-12, RT-QR-13, RT-QR-14, RT-QR-15, RT-QR-16, RT-QR-17, RT-QR-18, RT-QR-19, RT-QR-20, RT-QR-21, RT-QR-22, RT-QR-23, RT-QR-24, RT-QR-25, RT-QR-26, RT-QR-27, RT-QR-28, RT-QR-29, RT-QR-30, RT-QR-31, RT-QR-32, RT-SEC-001, RT-SEC-002, RT-SEC-003, RT-SEC-004, RT-SEC-005, RT-SEC-006, RT-SEC-007, RT-SEC-008, RT-SEC-009, RT-SEC-010, RT-SEC-011, RT-SEC-012, RT-SEC-013, RT-SEC-014, RT-SEC-015, RT-SEC-016, RT-SEC-017, RT-SEC-018, RT-SEC-019, RT-SEC-020, RT-SEC-021, RT-SEC-022, RT-SEC-023, RT-SEC-024, RT-SEC-025, RT-SEC-026, RT-SEC-027, RT-SEC-028, RT-SEC-029, RT-SEC-030

**threats:** TH-001, TH-002, TH-003, TH-004, TH-005, TH-006, TH-007, TH-008, TH-009, TH-010, TH-011, TH-012, TH-013, TH-014, TH-015, TH-016, TH-017, TH-018, TH-019, TH-020, TH-021, TH-022, TH-023, TH-024, TH-025, TH-026, TH-027, TH-028, TH-029, TH-030

**security_evidence:** EV-001, EV-002, EV-003, EV-004, EV-005, EV-006, EV-007, EV-008, EV-009, EV-010, EV-011, EV-012, EV-013, EV-014, EV-015, EV-016, EV-017, EV-018, EV-019, EV-020, EV-021, EV-022, EV-023, EV-024, EV-025, EV-026, EV-027, EV-028, EV-029, EV-030

**security_tests:** TS-001, TS-002, TS-003, TS-004, TS-005, TS-006, TS-007, TS-008, TS-009, TS-010, TS-011, TS-012, TS-013, TS-014, TS-015, TS-016, TS-017, TS-018, TS-019, TS-020, TS-021, TS-022, TS-023, TS-024, TS-025, TS-026, TS-027, TS-028, TS-029, TS-030, TS-031, TS-032, TS-033, TS-034, TS-035, TS-036, TS-037, TS-038, TS-039, TS-040, TS-041, TS-042, TS-043, TS-044, TS-045, TS-046, TS-047, TS-048, TS-049, TS-050

**debt:** D01, D02, D03, D04, D05, D06, D07, D08, D09, D10, D11, D12, D13, D14, D15, D16

**gaps:** GAP-A01, GAP-A02, GAP-A03, GAP-A04, GAP-A05, GAP-A06, GAP-A07, GAP-A08, GAP-A09, GAP-A10, GAP-A11, GAP-A12, GAP-A13

**adrs:** ADR-ARCH-001, ADR-ARCH-002, ADR-ARCH-003, ADR-ARCH-004, ADR-ARCH-005, ADR-CLOUD-001, ADR-CLOUD-002, ADR-CLOUD-003, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-006, ADR-CLOUD-007, ADR-CLOUD-008, ADR-CLOUD-009, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-012, ADR-CLOUD-013, ADR-CLOUD-014, ADR-CLOUD-015, ADR-SEC-001, ADR-SEC-002, ADR-SEC-003, ADR-SEC-004, ADR-SEC-005, ADR-SEC-006, ADR-SEC-007, ADR-SEC-008, ADR-SEC-009, ADR-SEC-010, ADR-SEC-011, ADR-SEC-012, ADR-SEC-013, ADR-SEC-014, ADR-SEC-015, ADR-ARCH-006

**views:** VIEW-01, VIEW-02, VIEW-03, VIEW-04, VIEW-05, VIEW-06, VIEW-07, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-12, VIEW-13, VIEW-14, VIEW-15, VIEW-16, VIEW-17, VIEW-18, VIEW-19, VIEW-20

**viewpoints:** VP-01, VP-02, VP-03, VP-04, VP-05, VP-06, VP-07, VP-08, VP-09, VP-10, VP-11, VP-12, VP-13, VP-14, VP-15, VP-16, VP-17, VP-18, VP-19, VP-20

## 10 — Production readiness checklist

All items remain open for engineering acceptance. Require independent evidence for each: approved business objectives and BIA; scenario owners and thresholds; mandatory design constraints; actual SQL feature compatibility; concurrent grant revocation and maker-checker tests; tenant isolation; durable idempotency; atomic journal/audit/outbox; inbox atomic effect; external ambiguous settlement; independent reconciliation; former writer exclusion; zone-loss capacity; SQL reserve under rollout; bounded cache fallback; backlog recovery; private routes and target permissions; privacy restore receipts; key recovery; evidence custody; telemetry cardinality; cost invoice bridge; contract compatibility; deployment rollback/forward; digest and approval expiry; actual infrastructure inventory; independent risk and release sign-off. No inherited D01–D16 or GAP-A01–A13 closed. Record failures as blockers, not exceptions by default.

## 11 — Architecture Decision Record — ADR-ARCH-007

**Title:** Constraint-first scenario evaluation with evidence-gated acceptance. **Status:** Proposed. **Context:** Guide03 favors C; Guide05 metadata partial and Guide06 correspondence checks limited. **Decision:** preserve mandatory gates; evaluate B/C/D using scenario utility, quantitative models and independent tests; reject A/E as specified; retain C as preferred candidate only. **Alternatives:** unstructured review (low effort, weak reproducibility); weighted score alone (unsafe compensation); full scenario-based evaluation (chosen proposal, higher effort). **Consequences:** more explicit uncertainty, review cost, reproducible calculations, no release without evidence. **Owners:** architecture lead proposes; financial control, security, continuity and risk independently accept relevant scope. **Review triggers:** changed requirements, contract, provider feature, capacity or recovery failure, cost variance, stale approval, new regulatory obligation. **Dependencies:** ADR-ARCH-001–006, inherited security/cloud decisions. **Verification:** AE-01–32, companion validator and runtime evidence. **Approval:** none. Supersedes none.

## 12 — Official references and further reading

Reference pointers, not newly verified documentation:

- SEI architecture evaluation and ATAM: https://www.sei.cmu.edu/
- ISO/IEC/IEEE 42010 architecture description: https://www.iso.org/
- ISO/IEC 25010 quality models: https://www.iso.org/
- Microsoft Azure Well-Architected Framework: https://learn.microsoft.com/azure/well-architected/
- Azure SQL Managed Instance: https://learn.microsoft.com/azure/azure-sql/managed-instance/
- Azure Container Apps: https://learn.microsoft.com/azure/container-apps/
- AKS: https://learn.microsoft.com/azure/aks/
- Azure Managed Redis: https://learn.microsoft.com/azure/redis/
- Service Bus: https://learn.microsoft.com/azure/service-bus-messaging/
- Microsoft Entra: https://learn.microsoft.com/entra/
- Key Vault: https://learn.microsoft.com/azure/key-vault/
- OpenTelemetry: https://opentelemetry.io/docs/
- BenchmarkDotNet: https://benchmarkdotnet.org/
- k6: https://grafana.com/docs/k6/
- Testcontainers .NET: https://dotnet.testcontainers.org/
- xUnit: https://xunit.net/
- NetArchTest: https://github.com/BenMorris/NetArchTest
- Bicep: https://learn.microsoft.com/azure/azure-resource-manager/bicep/
- Terraform: https://developer.hashicorp.com/terraform/docs

Next: Guide 08 — Integration & Data Governance. Trace a financial record from origin to report, define contract ownership, lineage, residency, stewardship, retention and independent reconciliation. Preserve all identifiers and unresolved evidence gaps. No knowledge assessment.
