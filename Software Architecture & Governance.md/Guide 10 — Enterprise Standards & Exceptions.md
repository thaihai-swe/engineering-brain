# Guide 10 — Enterprise Standards & Exceptions

Phase 07 | 07.10 | Proposed architecture | ADR-ARCH-010

## 01 — Core principles and mental models

**Evidence vocabulary:** V-DOC = observed source text; P = proposal; I = illustrative arithmetic; S = structural check; E = actually executed; U = unknown; A = independently approved (none here). This guide is not a legal opinion or an authorization to operate. The roadmap identifies 07.10 as guardrails, risk acceptance and expiry; its practical objective is a controlled exception workflow.

A principle expresses a durable direction; a policy states management intent and obligations; a standard specifies testable requirements; a guideline recommends a default; a procedure prescribes steps. A reference architecture is a reusable arrangement, not proof of deployment. A pattern solves a recurring problem within stated forces. An ADR records a contextual choice and consequences; a fitness function evaluates a property; a control reduces a risk; a regulatory obligation derives from applicable law or supervisory requirements, not a repository. An implementation requirement describes behavior; acceptance criteria define evidence needed for a decision. Do not confuse these layers.

| Artifact | Example | Authority |

|---|---|---|

| Principle | One financial fact has one authority | Architecture council |

| Policy | Financial posting must preserve integrity | Accountable business/control owner |

| Standard | STD-005 atomic journal | Delegated standards owner |

| Guideline | Prefer generated views | Engineering community |

| Procedure | Freeze, fence, reconcile, activate | Recovery operations |

| ADR | ADR-ARCH-009 guided evolution | Decision authority |

| Fitness function | FFC-08 fault injection | Test owner |

| Control | Current grant verification | Control owner |

| Acceptance | Independent digest-bound evidence | Release authority |

Centralized governance is useful for hard constraints, shared identity and legal scope; federation delegates context-specific decisions to accountable domains; decentralization uses advice from affected teams and experts within explicit guardrails. Communities of practice develop patterns but cannot accept another owner's risk. An architecture review board adjudicates cross-domain conflicts, not every pull request. A council owns policy and delegation; independent assurance verifies evidence. Risk acceptance is not a waiver of law. Distinguish a deviation (observed departure), exception (authorized bounded departure), waiver/dispensation (permission for specified obligation), exemption (defined non-applicability). Terminology varies by institution; record the actual effect and authority rather than relying on labels.

Non-exceptionable means no authority under this proposed governance model may waive the constraint. A formal architecture redesign is a separate decision and cannot override statutory or financial integrity obligations. Unknown applicability is not exemption. No cached grant, dual writer, self-approved payment, mutable journal, blind provider retry or self-certified evidence is permitted.

## 02 — Architecture and internal mechanisms

```mermaid
flowchart TD
 Council[Architecture council] --> Owners[Standards owners]
 Owners --> Teams[Domain teams and advice process]
 Teams --> PR[Change and evidence]
 PR --> Policy[Policy decision point]
 Policy --> Gate[Enforcement point]
 Gate --> Review[Independent risk and release review]
 Review --> Runtime[Scoped deployment]
 Runtime --> Monitor[Detective controls and drift]
 Monitor --> Owners
```
Policy administration point publishes versioned rules; information point supplies trusted resource inventory, identity and evidence; decision point evaluates scope and rule; enforcement point blocks or permits the operation. A policy decision is not a release approval. Preventive controls deny unsafe changes; detective controls identify drift; corrective controls remediate through reviewed change. Never auto-remediate a financial writer transition.

```mermaid
stateDiagram-v2
 [*] --> Proposed
 Proposed --> Active: independent approval and publication
 Active --> Deprecated: replacement and migration plan
 Deprecated --> Retired: consumers migrated and evidence retained
 Active --> Active: reviewed new version
```
Consult affected teams, record mandatory versus advisory status, applicability, owner, effective date and migration window. Publish a searchable versioned catalog, implementation examples and fitness tests. Review adoption and effectiveness separately. Retire only after dependency inventory, legal retention and approved replacement. Immutable history is retained; a new version does not silently rewrite existing approvals.

```mermaid
stateDiagram-v2
 [*] --> Requested
 Requested --> Assessed
 Assessed --> Rejected
 Assessed --> Approved: independent scoped risk acceptance
 Approved --> Active: verified controls and start date
 Active --> Expired: time limit
 Active --> Revoked: changed risk or evidence
 Active --> Closed: independently verified remediation
 Expired --> Requested: new request not automatic renewal
```
The catalog uses a simplified subset of lifecycle states; the validator does not implement historical transitions. An exception record must bind standard version, exact resources, environment, artifact, risk, approver authority, start/end UTC and compensating controls. The sample records bind standard ID only; version and cryptographic authority binding remain implementation gaps. Expiry blocks new promotion; runtime containment follows a pre-approved safe plan rather than abruptly stopping financial reconciliation. Emergency review accelerates scheduling, not separation of duties. Record incident, affected scope, temporary controls, independent approval, monitoring, expiry and retrospective.

## 03 — Capability comparison matrices

| Activity | Team | Standards owner | Risk board | Assurance | Release authority |

|---|---|---|---|---|---|

| Draft standard | R | A | C | C | I |

| Request deviation | R/A | C | I | C | I |

| Assess risk | R | C | A | C | I |

| Verify evidence | C | C | I | R/A | I |

| Approve eligible exception | I | C | R/A | C | I |

| Promote release | R | I | C | C | A |

| Verify closure | R | A | C | R | I |

R = responsible, A = accountable, C = consulted, I = informed. Roles are proposals, not verified appointments. Actual delegation must constrain risk tier, scope, duration and legal authority. No self-approval, including service identities controlled by the requester.

| ID | Standard | Classification | Exception eligible | Fitness mapping | Requirements (candidate) |

|---|---|---|---|---|---|

| STD-001 | Financial authority | MANDATORY | No | FF03, FFC-05 | QR-13, BR-01 |

| STD-002 | Current authorization | MANDATORY | No | FF03, FFC-06 | QR-09, BR-01 |

| STD-003 | Maker-checker | MANDATORY | No | FF03, FFC-07 | QR-11, BR-01 |

| STD-004 | Tenant isolation | MANDATORY | No | FF10, FFC-12 | QR-10, BR-01 |

| STD-005 | Immutable journal | MANDATORY | No | FF03, FFC-08 | QR-13, BR-01 |

| STD-006 | Durable idempotency | MANDATORY | No | FF03, FFC-09 | QR-12, BR-01 |

| STD-007 | Outbox and inbox | MANDATORY | No | FF03, FFC-09 | QR-12, BR-01 |

| STD-008 | Independent reconciliation | MANDATORY | No | FF12, FFC-10 | QR-21, BR-01 |

| STD-009 | Writer fencing | MANDATORY | No | FF04, FFC-11 | QR-14, BR-01 |

| STD-010 | Private connectivity | MANDATORY | No | FF10, FFC-20 | QR-27, BR-01 |

| STD-011 | Identity isolation | MANDATORY | No | FF10, FFC-12 | QR-10, BR-01 |

| STD-012 | Encryption | MANDATORY | No | FF10, FFC-12 | QR-10, BR-01 |

| STD-013 | Evidence custody | MANDATORY | No | FF12, FFC-10 | QR-21, BR-01 |

| STD-014 | Integration compatibility | MANDATORY | Yes | FF02, FFC-04 | QR-16, BR-01 |

| STD-015 | Data lineage | MANDATORY | No | FF12, FFC-18 | QR-21, BR-01 |

| STD-016 | Classification | MANDATORY | No | FF12, FFC-18 | QR-21, BR-01 |

| STD-017 | Retention | MANDATORY | No | FF11, FFC-19 | QR-24, BR-01 |

| STD-018 | Privacy restore | MANDATORY | No | FF11, FFC-19 | QR-24, BR-01 |

| STD-019 | Telemetry privacy | MANDATORY | No | FF08, FFC-17 | QR-20, BR-01 |

| STD-020 | Capacity | MANDATORY | Yes | FF05, FFC-13 | QR-03, BR-01 |

| STD-021 | Cost governance | MANDATORY | Yes | FF09, FFC-22 | QR-22, BR-01 |

| STD-022 | Infrastructure ownership | MANDATORY | No | FF10, FFC-20 | QR-27, BR-01 |

| STD-023 | Release governance | MANDATORY | No | FF07, FFC-21 | QR-30, BR-01 |

| STD-024 | Technology versions | MANDATORY | Yes | FF01, FFC-01 | QR-15, BR-01 |

| STD-025 | Conditional AKS | MANDATORY | Yes | FF05, FFC-14 | QR-05, BR-01 |

| STD-026 | Migration schedule | MANDATORY | Yes | FF02, FFC-04 | QR-16, BR-01 |

| STD-027 | Network policy implementation | MANDATORY | Yes | FF10, FFC-20 | QR-27, BR-01 |

| STD-028 | Provider capability | MANDATORY | Yes | FF12, FFC-10 | QR-21, BR-01 |

| STD-029 | Documentation style | ADVISORY | No | FF12, FFC-18 | QR-21, BR-01 |

Mappings are initial links copied from related fitness checks, not exhaustive semantic coverage. In particular encryption, retention, telemetry cardinality, capacity, and provider ambiguity require additional dedicated verification beyond the linked check. Advisory STD-029 does not need a waiver. A permitted exception to STD-027 never relaxes STD-010; STD-028 never relaxes STD-008. Capacity exception may reduce admitted service, never reserve by assertion or financial correctness.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Proposed deviation] --> B{Applicable standard?}
 B -- Unknown --> U[Resolve scope; block promotion]
 B -- No --> N[Record non-applicability evidence]
 B -- Yes --> C{Hard constraint or legal obligation?}
 C -- Yes --> D[Reject; redesign safely]
 C -- No --> E{Advisory?}
 E -- Yes --> F[Record engineering rationale]
 E -- No --> G{Delegated authority and compensating controls?}
 G -- No --> D
 G -- Yes --> H{Independent evidence and bounded residual risk?}
 H -- No --> U
 H -- Yes --> I[Approve scoped time-bound exception]
 I --> J[Monitor, remediate, verify closure]
```
Use inherent risk before controls and residual risk after demonstrated control effectiveness. Likelihood and impact ordinal scores are prioritization aids, not calibrated probabilities. Example: likelihood 4 × impact 5 = 20; after independently tested controls likelihood 2 × impact 5 = 10. The impact of a financial invariant breach remains unacceptable regardless of score. Low risk does not confer authority. Evaluate dependency blast radius, data classification, recovery, legal scope, control interaction and alternative design before acceptance. Repeated exceptions indicate standard misfit or technical debt; trigger review rather than blanket renewal.

| Risk | Compensating control | Evidence | Stop condition |

|---|---|---|---|

| Legacy contract | Isolated adapter, versioned schema | Old/new consumer and replay tests | Semantic mismatch |

| Reduced capacity | Admission control | Open-loop load and reserve measurements | Queue growth or unsafe writes |

| Private routing deviation | Equivalent private path | DNS, route, TLS, identity probes | Public path or unauthorized principal |

| Supported version deviation | Pin, scan, patch plan | SBOM and vulnerability disposition | Unsupported dependency or critical exposure |

| Emergency change | Independent expedited review | Scope digest and incident evidence | Missing approval or failed invariant |

## 05 — Practical implementation examples and integrated laboratories

Repository design: `standards/`, `exceptions/`, `policies/`, `tests/`, `evidence/` and generated views. Protect branches, require independent CODEOWNERS review, pin dependencies and run trusted release jobs separately from untrusted PRs. Git history alone is not tamper-proof custody. The executable Python validator is supplied separately; all other snippets are authored, not executed.

OPA/Rego v1 example, evaluating trusted input rather than accepting caller-supplied booleans as proof:
```rego
package banking.release
import rego.v1
default allow := false
allow if {
  input.hard_constraints_pass
  input.independent_verifier_result == "VALID"
  input.approval.artifact_digest == input.artifact_digest
  input.approval.environment == input.environment
  time.parse_rfc3339_ns(input.approval.expiry) > time.now_ns()
  input.target_lease_valid
}
```
The input must be constructed by a trusted verifier and bound to a target lease; the rule cannot verify signatures, completeness or financial correctness. Test deny cases for missing input, expiry, scope mismatch and hard failure. Azure Policy audit then pilot deny public data paths; exemptions must be scoped and expiring, never used to bypass hard controls. Management groups distribute policy; Azure RBAC and Entra PIM constrain who can grant exemptions. Kubernetes ValidatingAdmissionPolicy or a reviewed admission controller can reject privileged workloads; validate effective runtime identity and network paths separately. Bicep what-if is not an immutable executable plan; Terraform saved plan/state locks do not substitute for target lease or financial fencing.

```yaml
# GitHub Actions job excerpt; trusted checkout and permissions omitted
steps:
  - run: python3 validate-enterprise-standards.py enterprise-architecture-standards-catalog.json architecture-exception-register.json
  - run: echo 'Structural checks only; independent promotion gate required'
```
Azure DevOps equivalent: run Python in build stage, publish evidence digest, use independently administered environment checks and exclusive lock before promotion. Do not allow PR authors to modify the approval gate. Both pipelines must fail closed on missing trusted verification.

```csharp
// C# 14 / .NET 10 illustrative xUnit boundary test
[Fact]
public void Channel_must_not_reference_financial_storage() {
    var result = NetArchTest.Rules.Types.InAssembly(typeof(ChannelMarker).Assembly)
        .ShouldNot().HaveDependencyOn("Bank.Financial.Persistence").GetResult();
    Assert.True(result.IsSuccessful);
}
```
ArchUnitNET equivalent uses a loaded architecture and a forbidden dependency rule; neither detects every reflection, SQL grant or runtime route. Testcontainers with SQL Server runs concurrent revoke/post, maker/checker, idempotency and fault injection fixtures; EF Core transaction boundaries must not replace authoritative stored procedure checks. ASP.NET Core BFF validates identity and tenant but cannot grant posting authority. Azure SQL MI versus SQL VM requires feature and recovery proof. Redis is derived; Service Bus transports obligations. Key Vault recovery, Purview lineage and OpenTelemetry privacy checks require independent evidence. ACA default and conditional AKS require actual placement and capacity tests.

Example exception JSON (synthetic, not approved):
```json
{
  "id": "EX-001",
  "standard": "STD-024",
  "requested_deviation": "Temporary supported SDK version",
  "business_justification": "Synthetic scenario for review; no actual request",
  "scope": "banking-cell",
  "resources": [
    "synthetic-resource-1"
  ],
  "environment": "nonprod",
  "artifact_digest": "4b24020e1af57fc78c0735388da31f75318904e33587077922479b126d336b07",
  "risk_assessment": "Illustrative qualitative assessment; validate dependency impact",
  "inherent_risk": "HIGH",
  "compensating_controls": [
    "Pin supported patch; vulnerability scan and rollback"
  ],
  "residual_risk": "MEDIUM",
  "owner": "Engineering",
  "independent_approver": "Independent risk reviewer (candidate)",
  "approval_authority": "Engineering risk board",
  "approval": null,
  "start": "2027-01-01T00:00:00Z",
  "expiry": "2027-01-31T00:00:00Z",
  "remediation_plan": "Restore standard or obtain new independently reviewed decision before expiry",
  "review_schedule": "weekly",
  "closure_criteria": "Verify restored conformance and independent closure receipt",
  "status": "REQUESTED",
  "risk_acceptance": null
}
```
```yaml
standard: STD-024
status: REQUESTED
scope: banking-cell
approval: null
risk_acceptance: null
```
Evidence manifest contract: artifact SHA-256, source commit, standard version, environment/resource IDs, test fixture version, expected IDs, actual results, timestamps, verifier identity, signature, independent approval and expiry. A digest alone is not a signature or proof of completeness.

Laboratories (planned except local Python checks):
1. **Financial authority** — inject a violation of `STD-001`; run Inspect effective SQL grants and execute denied writes; collect Independent queries and fault injection, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
2. **Current authorization** — inject a violation of `STD-002`; run Race revoke against posting under same serialization protocol; collect Race tests and journal assertions, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
3. **Maker-checker** — inject a violation of `STD-003`; run Race revision changes and proof reuse; collect Race and replay tests, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
4. **Tenant isolation** — inject a violation of `STD-004`; run Positive and negative principal/tenant matrix; collect Positive and negative principal tests, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
5. **Immutable journal** — inject a violation of `STD-005`; run Inject faults between journal balance audit outbox operations; collect Independent queries and fault injection, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
6. **Durable idempotency** — inject a violation of `STD-006`; run Retry same scoped key and changed hash; inbox duplicate; collect Concurrent replay and expected manifest, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
7. **Outbox and inbox** — inject a violation of `STD-007`; run Retry same scoped key and changed hash; inbox duplicate; collect Concurrent replay and expected manifest, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
8. **Independent reconciliation** — inject a violation of `STD-008`; run Compare independently acquired expected and actual receipts; collect Failure drill and receipt manifest, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
9. **Writer fencing** — inject a violation of `STD-009`; run Prove external exclusion then reject stale epochs; collect Independent former-writer exclusion test, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
10. **Private connectivity** — inject a violation of `STD-010`; run Compare ownership and probe effective DNS route TLS auth; collect DNS TCP TLS and authorization reports, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
11. **Identity isolation** — inject a violation of `STD-011`; run Positive and negative principal/tenant matrix; collect Positive and negative principal tests, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
12. **Encryption** — inject a violation of `STD-012`; run Positive and negative principal/tenant matrix; collect Positive and negative principal tests, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
13. **Evidence custody** — inject a violation of `STD-013`; run Compare independently acquired expected and actual receipts; collect Failure drill and receipt manifest, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
14. **Integration compatibility** — inject a violation of `STD-014`; run Run old/new producer consumer matrix; collect Version matrix contract tests, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
15. **Data lineage** — inject a violation of `STD-015`; run Compare expected independent manifest and lineage; collect Failure drill and receipt manifest, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
16. **Classification** — inject a violation of `STD-016`; run Compare expected independent manifest and lineage; collect Failure drill and receipt manifest, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
17. **Retention** — inject a violation of `STD-017`; run Quarantine restore until all holds/deletions replayed; collect Independent restore receipts, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
18. **Privacy restore** — inject a violation of `STD-018`; run Quarantine restore until all holds/deletions replayed; collect Independent restore receipts, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
19. **Telemetry privacy** — inject a violation of `STD-019`; run Inspect sinks and cardinality separately under QA-28; collect Sink scan and source inventory, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
20. **Capacity** — inject a violation of `STD-020`; run Measure safe envelope and rollout overlap; collect Connection inventory and load report, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
21. **Cost governance** — inject a violation of `STD-021`; run Bridge exclusive cost buckets; separately review change amplification; collect Actual and amortized ledger separately, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
22. **Infrastructure ownership** — inject a violation of `STD-022`; run Compare ownership and probe effective DNS route TLS auth; collect DNS TCP TLS and authorization reports, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
23. **Release governance** — inject a violation of `STD-023`; run Verify digest scope expiry independence and target lease; collect Independent negative tests, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
24. **Technology versions** — inject a violation of `STD-024`; run Compare compiled references against allowlist; include reflection review; collect Diff and dependency report, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
25. **Conditional AKS** — inject a violation of `STD-025`; run Remove zone and measure admitted throughput; collect Zone drill / placement and latency, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
26. **Migration schedule** — inject a violation of `STD-026`; run Run old/new producer consumer matrix; collect Version matrix contract tests, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
27. **Network policy implementation** — inject a violation of `STD-027`; run Compare ownership and probe effective DNS route TLS auth; collect DNS TCP TLS and authorization reports, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
28. **Provider capability** — inject a violation of `STD-028`; run Compare independently acquired expected and actual receipts; collect Failure drill and receipt manifest, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.
29. **Documentation style** — inject a violation of `STD-029`; run Compare expected independent manifest and lineage; collect Failure drill and receipt manifest, Artifact digest, target, fixture, raw results and independent review. Expected: affected promotion blocked on failure or unknown; verify a positive control separately.

## 06 — Enterprise banking scenarios

The proposed architecture retains CMP-03 SQL authority, independently scoped BFF, relay, settlement, reconciliation and evidence custody. Domain boundaries are not independent financial transaction boundaries. Preserve current grants, maker-checker, tenant-scoped idempotency, immutable journal, outbox/inbox, ambiguous settlement pending state and independent writer fencing.

```mermaid
flowchart LR
 BFF --> Core --> SQL[SQL authority]
 SQL --> Relay --> Bus --> Settlement --> Provider
 SQL --> Recon[Independent reconciliation]
 Provider --> Recon --> Evidence[Protected evidence]
 SQL --> Redis[Derived projection]
```

### EX-001 — Temporary supported SDK version

Affected standard: STD-024. Proposed disposition: **REQUESTED**. Pin supported patch; vulnerability scan and rollback. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. If controls fail or evidence expires, block promotion and follow the containment plan.

### EX-002 — Legacy integration adapter

Affected standard: STD-014. Proposed disposition: **REQUESTED**. Isolate adapter; test N/N-1 semantics and replay. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. If controls fail or evidence expires, block promotion and follow the containment plan.

### EX-003 — Alternative private route policy

Affected standard: STD-027. Proposed disposition: **REQUESTED**. Probe DNS route TLS and auth; deny public path. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. If controls fail or evidence expires, block promotion and follow the containment plan.

### EX-004 — Temporary reduced capacity

Affected standard: STD-020. Proposed disposition: **REQUESTED**. Admission cap and load test; preserve writes and reserve. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. If controls fail or evidence expires, block promotion and follow the containment plan.

### EX-005 — Delayed migration

Affected standard: STD-026. Proposed disposition: **REQUESTED**. Maintain compatible readers and track consumer inventory. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. If controls fail or evidence expires, block promotion and follow the containment plan.

### EX-006 — Conditional AKS adoption

Affected standard: STD-025. Proposed disposition: **REQUESTED**. Isolated pilot; measure placement and operational cost. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. If controls fail or evidence expires, block promotion and follow the containment plan.

### EX-007 — Unsupported provider feature

Affected standard: STD-028. Proposed disposition: **REQUESTED**. Alternative adapter; reconcile ambiguous outcomes. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. If controls fail or evidence expires, block promotion and follow the containment plan.

### EX-008 — Infrastructure ownership transfer

Affected standard: STD-022. Proposed disposition: **REJECTED**. Freeze changes; transfer state; prove single owner. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. Reject waiver; use a compliant migration or emergency procedure instead.

### EX-009 — Emergency production remediation

Affected standard: STD-023. Proposed disposition: **REJECTED**. Independent emergency review; no approval bypass. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. Reject waiver; use a compliant migration or emergency procedure instead.

### EX-010 — Dual writer request

Affected standard: STD-009. Proposed disposition: **REJECTED**. Cannot compensate for independent writable copies. Scope is synthetic nonproduction; no approval exists. Review dependency impact, verify positive and negative controls, bind the exact artifact and resources, and retain independent closure evidence. Reject waiver; use a compliant migration or emergency procedure instead.

An infrastructure ownership transfer is a compliant procedure, not permission for overlapping owners. Freeze deployment, export inventory, remove old state ownership under lock, import to new owner, compare plans and probe runtime; rollback must restore exactly one owner. Emergency remediation similarly cannot waive independent approval. Dual writers remain prohibited even if both copies contain an identical epoch row. Provider timeouts must remain pending until outcome lookup and independent reconciliation establish the next safe action.

## 07 — Performance, security and operations

All figures below are I, not measured or approved. P13–P15 baseline: 1,200 rps peak, 2,000 stress, 30m eligible requests and 3m reconciled payments/month, 240 offered writes/s peak. CPU 4ms/request, 0.5 CPU × 65% utilization = 81.25 rps/replica; 24/39 balanced zone-resilient replicas, 33/52 rollout processes. At stress 52×3+140=296 connections; 20% reserve requires 370 validated safe connections. At pool cap 4, 348 requires 435. Peak 33×3+140=239. A 300 envelope leaves 1.33% at stress, not acceptable under candidate reserve. A reduced workload exception must demonstrate a new safe admitted envelope, not merely accept a capacity violation.

Cache fallback: 960 eligible reads/s, 90% hit gives 96 misses; loss gives 960 reads, cap 250 and shed/degrade 710 while preserving 240 writes. Queue: 66,000 backlog, 350 unique completions/s minus 240 arrivals = 110/s; drain 600s. A 60s startup adds 14,400 and total 790.9s. If completion ≤ arrival, no finite drain. Zone loss at 18 replicas leaves 12×81.25=975 rps, 225 below peak. Regional restore 600GiB at 100MiB/s takes 102.4min transfer alone; 55min other tasks yields 157.4min. Warm path illustrative 53min; 30/60/120min RTO unresolved. RPO 78s vs candidate 60s fails; never infer actual lost transactions from offered rate. Fencing may reduce availability but cannot be waived.

Telemetry 36,000 label combinations ×13 histogram series =468,000 series; 30s scrape ≈40.4352bn samples/month. Cost baseline S$27,807.46768/month; unit S$0.00926915589/reconciled payment. Cost scope and invoice bridge remain unverified.

| Governance model | Worked example (new I) | Interpretation |

|---|---|---|

| Exposure duration | 30 days × 40 affected operations/day = 1,200 operations | Not probability of harm |

| Compensating cost | 2h/week × 4 weeks × S$120 = S$960 | Incremental labor only |

| Remediation | 40h × S$100 + S$500 = S$4,500 | Compare alternatives |

| Cost of delay | S$300/week × 6 = S$1,800 | Opportunity cost, not realized loss |

| Aging | 5, 10, 30 days → median 10 | Report tail and expiry separately |

| Backlog | 12 open + 8 new − 5 closed = 15 | Closure requires evidence |

| Adoption | 90 of 100 applicable workloads = 90% | Unknown applicability excluded only with explicit reporting |

| Conformance coverage | 70 tested of 90 applicable = 77.8% | 20 unknown, not pass |

| Expired exceptions | 3 of 15 open = 20% | Investigate containment |

| Repeat exceptions | 4 of 10 requests = 40% | Review standard fit |

| Debt carrying cost | 12h/month × S$100 = S$1,200 | Separate from remediation |

Risk-adjusted example: hypothetical 2% probability × S$100,000 loss = S$2,000 expected loss per stated period. Do not multiply arbitrary ordinal scores into money or extrapolate independent probabilities without calibration. Hard constraints precede all economics. Monitor expired requests, actual scope, compensating control health, evidence freshness, backlog arrival/service rates, and adoption denominator; never use number of waivers as a performance target alone.

## 08 — Best practices and anti-patterns

Use small testable normative statements, explicit scope, stable IDs, versioned history, independently governed approvals and observable compensating controls. Provide paved roads, supported versions, migration windows and an advice process. Measure effectiveness by actual outcomes and evidence quality, not policy count. Keep policy, implementation and evidence separately owned. Review emergency decisions retrospectively without retroactively inventing approval.

Anti-patterns: universal standards with no applicability; architecture board as bottleneck; copy-pasted exceptions; permanent waivers; self-approved risk; treating Azure Policy exemption as compliance; silently lowering fitness thresholds; blanket network exemptions; allowing dual IaC ownership; treating a passed CI job as financial assurance; automatic renewal; expiry without safe containment; accepting missing evidence as success. Correct by scoped standards, risk-based delegation, independent review, fail-closed promotion, explicit remediation and verified closure.

## 09 — Testing and validation

E: executed `python3 validate-enterprise-standards.py enterprise-architecture-standards-catalog.json architecture-exception-register.json` with fixed synthetic clock 2027-01-15 UTC. Structural diagnostics empty; 15 targeted negative fixtures detected expected diagnostics; six arithmetic assertions passed. Release blocked. The validator rejects all approval and closure claims because no trusted verifier exists. It checks date intervals, selected expiry and artifact/environment/scope binding, not signatures, real identities, authority delegation records, complete lifecycle history or arbitrary schema validity. No C#, SQL, Rego, IaC, cloud, benchmark, diagram rendering or legal verification executed.

V-DOC targeted inspection of 20 sources: nine guides, eight catalogs, roadmap and two integration reviews. Source hashes below. Guide05 partial decision allocations, Guide06 structural correspondence only, Guide07 limited metric vocabulary, Guide08 required-field compatibility only, Guide09 selected graph/authority rules and fail-closed approval. Guide09 inherited ADR index correction adds 007/008 but its actual `decisions` array still contains 35 records (ARCH001–005 plus SEC/CLOUD); new index includes ARCH006–010 without fabricating full decision records. Guide09 `open_change_requests` array contains eight entries and omits its own CRQ-09-01/02; new catalog explicitly includes both from guide text. CRQ-10-01 review mappings and missing decision records; CRQ-10-02 implement trusted verifier and lifecycle tests. No original file modified. All debt and gaps open. Identifier membership does not establish semantic coverage.

Source fingerprints:
- `architecture-fundamentals-quality-attributes-decision-guide.md` — `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58`
- `requirements-architecture-traceability-decision-guide.md` — `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7`
- `architecture-styles-system-decomposition-decision-guide.md` — `f881321b0cf7c13645ee6c3ad49313639bd3d8b235f2bf592a6a7516e23b16a0`
- `domain-context-mapping-decision-guide.md` — `f4195ba310c92c6f2e5fcb4c8b90c399977b1405ff26e65988526febe3857f9a`
- `architecture-decision-records-decision-guide.md` — `3af793f36e495afee9fd3a22baca433981e2fb89ad0d318a925310a615f63d3d`
- `architecture-documentation-views-decision-guide.md` — `18b3e90304abd4985834dfe295e901a7fe8aac283267435cc0e3cb4e3e1c3e25`
- `architecture-evaluation-tradeoff-analysis-decision-guide.md` — `8495a149c430225335b25d9a537f3f5a3179ab8bc65de0b65797574897862388`
- `integration-data-governance-decision-guide.md` — `e05011dcea0512865c2fc05b7b02c279f6508395e67a4cc450a1879ef1c507df`
- `evolutionary-architecture-decision-guide.md` — `5c3d6009212606ed4872a9d0840d3b698935ea2202dde9a999a2622cba6c31b5`
- `requirements-traceability-catalog.json` — `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3`
- `architecture-decomposition-model.json` — `f55f284f5e6958ec920adea8c5c8b825b1e1e2fa23117c6015d739b2910cb3a6`
- `domain-context-catalog.json` — `092bcedcbc3b7c1b45bfff9c961b296bfdf1a304a1139c6ad5456babfe0f3522`
- `architecture-decision-register.json` — `8c7e63d557e77658996f90cd71a46c4c544057dd6f0355df584812e5e9036339`
- `architecture-description-model.json` — `c6d8b5c2c85538b7f02f3ca0c5b1e5bb7787aaff1dde388ba77e2b2f8af98b25`
- `architecture-evaluation-catalog.json` — `b6a775c8de649fc29e558f34bb4d7a1b739f905d187d791a28f8e86a07df8f3b`
- `integration-data-governance-catalog.json` — `9c9659449ac923eb4a0d165ade7fd2abf7445994c2134df3c0df76681b7c5e9f`
- `architecture-fitness-catalog.json` — `dba235927dee17ed9612273f70f42e1d1585fec6e4515a1e9f55c7c7b4b6df8e`
- `review-inputs/enterprise-engineering-master-roadmap.md` — `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446`
- `phase-04-security-engineering-integration-review.md` — `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7`
- `phase-05-cloud-infrastructure-engineering-integration-review.md` — `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12`

## 10 — Production readiness checklist

All gates pending.
- [ ] STD-001 Financial authority: Only CMP-03 may commit journal and authoritative balance effects. Independent evidence and accountable acceptance required.
- [ ] STD-002 Current authorization: Serialize current grants and revision validation with posting. Independent evidence and accountable acceptance required.
- [ ] STD-003 Maker-checker: Distinct authorized maker and checker; consume revision-bound proof once. Independent evidence and accountable acceptance required.
- [ ] STD-004 Tenant isolation: Reject cross-tenant access and effects at every authority. Independent evidence and accountable acceptance required.
- [ ] STD-005 Immutable journal: Append balanced reversals; commit journal, balance, audit and outbox atomically. Independent evidence and accountable acceptance required.
- [ ] STD-006 Durable idempotency: Persist scoped key and request hash; reject changed hash; one effect. Independent evidence and accountable acceptance required.
- [ ] STD-007 Outbox and inbox: Publish committed obligations; deduplicate consumer effect atomically. Independent evidence and accountable acceptance required.
- [ ] STD-008 Independent reconciliation: Compare independent expected and actual receipts; ambiguous provider outcomes remain pending. Independent evidence and accountable acceptance required.
- [ ] STD-009 Writer fencing: Exclude former writer externally before activation; reject stale epochs. Independent evidence and accountable acceptance required.
- [ ] STD-010 Private connectivity: No public financial data path or unauthorized effective route. Independent evidence and accountable acceptance required.
- [ ] STD-011 Identity isolation: Separate scoped runtime, deployment, grant and assurance principals. Independent evidence and accountable acceptance required.
- [ ] STD-012 Encryption: Protect sensitive data in transit and at rest; verify key recovery and authorized use. Independent evidence and accountable acceptance required.
- [ ] STD-013 Evidence custody: Independent protected custody and completeness receipts; no self-certification. Independent evidence and accountable acceptance required.
- [ ] STD-014 Integration compatibility: Support declared consumer versions and semantic compatibility; legacy adapter may be time bounded. Independent evidence and accountable acceptance required.
- [ ] STD-015 Data lineage: Preserve source identity, transformation version and independently expected receipts. Independent evidence and accountable acceptance required.
- [ ] STD-016 Classification: Classify before exposure; unknown classification blocks affected release. Independent evidence and accountable acceptance required.
- [ ] STD-017 Retention: Apply approved retention and holds; unresolved legal scope blocks disposal. Independent evidence and accountable acceptance required.
- [ ] STD-018 Privacy restore: Quarantine restored data until required deletion and hold receipts verified. Independent evidence and accountable acceptance required.
- [ ] STD-019 Telemetry privacy: No sensitive markers in telemetry; bounded cardinality reviewed separately. Independent evidence and accountable acceptance required.
- [ ] STD-020 Capacity: Maintain validated reserve and admitted workload; temporary reduced service envelope requires approval. Independent evidence and accountable acceptance required.
- [ ] STD-021 Cost governance: Bridge exclusive cost buckets; explain variance and review unit economics. Independent evidence and accountable acceptance required.
- [ ] STD-022 Infrastructure ownership: Exactly one IaC owner per resource; no overlapping state writers. Independent evidence and accountable acceptance required.
- [ ] STD-023 Release governance: Independent digest, scope, expiry and target lease verification before promotion. Independent evidence and accountable acceptance required.
- [ ] STD-024 Technology versions: Use supported approved versions; temporary supported deviation requires review. Independent evidence and accountable acceptance required.
- [ ] STD-025 Conditional AKS: Use ACA default; AKS requires workload-specific evidence and ownership. Independent evidence and accountable acceptance required.
- [ ] STD-026 Migration schedule: Retire legacy compatible paths by reviewed deadline. Independent evidence and accountable acceptance required.
- [ ] STD-027 Network policy implementation: Alternative private route control only; no relaxation of STD-010. Independent evidence and accountable acceptance required.
- [ ] STD-028 Provider capability: Use approved alternative capability with equivalent hard controls. Independent evidence and accountable acceptance required.
- [ ] STD-029 Documentation style: Prefer generated architecture views with human rationale. Independent evidence and accountable acceptance required.
- [ ] Validate delegated authority, exact scope, standard version, expiry, signatures and independent identity.
- [ ] Verify compensation in runtime; test expiry containment and remediation closure.
- [ ] Resolve D01–D16, GAP-A01–A13 and CRQ-06 through CRQ-10; no implied closure.
- [ ] Confirm legal applicability and approved recovery objectives; no assumed compliance.

## 11 — Architecture Decision Record

**ADR-ARCH-010 — Versioned enterprise standards and bounded exception governance. Status: PROPOSED.** Context: Guide09 fitness checks lack trusted runtime and independent acceptance. Drivers: consistent hard constraints, decentralized safe change, auditable risk acceptance. Alternatives: centralized approval of every change (bottleneck), unrestricted team discretion (inconsistent risk), federated standards with independent bounded exceptions (preferred). Decision: non-exceptionable hard constraints; eligible deviations only within delegated scope, expiry, tested compensation and independent approval. Advisory guidance requires rationale not waiver. Consequences: additional review cost, clearer accountability, earlier detection; no guarantee of compliance. Owner: architecture council and control owners (candidate). Review triggers: repeated exceptions, failed controls, provider or legal change, invalidated capacity assumptions, stale evidence. No supersession or approval.

## 12 — Official references and further reading

Reference pointers, not newly retrieved or verified for current versions: [ISO architecture description](https://www.iso.org/standard/74393.html), [TOGAF](https://www.opengroup.org/togaf), [NIST CSF](https://www.nist.gov/cyberframework), [NIST RMF](https://csrc.nist.gov/projects/risk-management), [MAS TRM](https://www.mas.gov.sg/regulation/guidelines/technology-risk-management-guidelines), [Singapore PDPC](https://www.pdpc.gov.sg/), [Azure Policy](https://learn.microsoft.com/azure/governance/policy/), [Azure Policy exemptions](https://learn.microsoft.com/azure/governance/policy/concepts/exemption-structure), [Azure RBAC](https://learn.microsoft.com/azure/role-based-access-control/), [OPA](https://www.openpolicyagent.org/docs/), [Kubernetes admission](https://kubernetes.io/docs/reference/access-authn-authz/validating-admission-policy/), [GitHub Actions](https://docs.github.com/actions), [Azure DevOps approvals](https://learn.microsoft.com/azure/devops/pipelines/process/approvals), [JSON Schema](https://json-schema.org/), [Terraform](https://developer.hashicorp.com/terraform), [Bicep](https://learn.microsoft.com/azure/azure-resource-manager/bicep/), [Testcontainers](https://dotnet.testcontainers.org/).

### Milestone M2 — Architecture Implementation checkpoint

| Guide | Artifact | Remaining acceptance work |

|---|---|---|

| 06 | Description model, views and correspondence | Semantic cross-view review and runtime inventory |

| 07 | Evaluation catalog and ATAM-style analysis | Measured scenarios and approved objectives |

| 08 | Data governance catalog | Consumer compatibility, lineage, legal retention and residency |

| 09 | Fitness catalog | Runtime fixtures, trusted evidence, complete decision links |

| 10 | Standards catalog and exception register | Delegation, adoption denominator, compensation tests and independent approval |

M2 authoring checkpoint only; engineering acceptance blocked. 29 proposed standards, 10 synthetic exception cases, no active approved exception. Original FF01–12 and FFC01–22 retained by index; candidate mappings do not cover every concern. Review missing fitness coverage, open debt, risk owners, exception backlog and evidence before acceptance. M3 begins with Guide 11 — Technology Portfolio & Lifecycle: inventory technologies and versions, ownership, support windows, upgrade paths, dependency and supplier risk, exit strategies, lifecycle standards, cost and technical debt. Preserve hard constraints and independent acceptance; create a versioned portfolio and lifecycle register with evidence-gated migration plans. No knowledge assessment.
