# Guide 05 — Architecture Decision Records

Phase 07 — Software Architecture & Governance | Milestone M1 | ADR-ARCH-005 | 2026-12-25

Roadmap objective: record a reversible architecture decision. This handbook uses a synthetic banking cell, not a production certification. Companion files: `architecture-decision-register.json` and `validate-architecture-decisions.py`.

Evidence legend: **O** observed source text; **P** proposed; **I** illustrative; **S** static check; **E** executed local test; **U** unknown; **A** independent approval (none established). References are reading pointers, not newly verified normative requirements. Phase 06 acceptance is unknown.

## 01 — Core principles and mental models

An architectural decision is a commitment that materially constrains the system's structure, behavior, quality attributes, economics or evolution. Significance depends on impact and cost of reversal, not the seniority of the person making it. Choosing a local variable name is usually design; choosing the authority for financial posting is architecture. An ADR captures why a choice was made under particular conditions, not just what the diagram looks like.

| Concept | Meaning | Banking example |
|---|---|---|
| Context | Situation requiring choice | Regional recovery with one financial authority |
| Driver | Desired outcome | Recover without unexplained financial effects |
| Constraint | Non-negotiable boundary | No concurrent independently writable ledger copies |
| Assumption | Testable uncertain premise | Validated SQL envelope of 370 connections |
| Alternative | Feasible competing choice | Managed Instance or SQL VM |
| Rationale | Argument linking evidence to choice | Compatibility and recoverability over convenience |
| Consequence | Result of commitment, positive or negative | Managed platform dependency, less guest maintenance |
| Sensitivity point | Parameter strongly affecting quality | SQL connection hold time |
| Trade-off point | Parameter affecting multiple qualities | Pool size changes throughput and overload risk |
| Risk | Uncertain adverse outcome | Provider failover does not meet business RTO |
| Dependency | Another decision needed for validity | Private DNS and identity before private deployment |
| Reversibility | Ability to change without unacceptable loss | Routing rollback with compatible schema; not undoing committed journals |

Decision scope must identify capability, environments, tenants, data classes and affected authorities. Ownership means maintaining the rationale and initiating review; authority means the delegated right to decide. Neither automatically confers release approval. Separate the proposer, accountable decision owner, verifier, risk acceptor and deployment operator. Uncertainty is not a reason to fabricate precision: record what would falsify an assumption and who will measure it.

ISO/IEC/IEEE 42010 relates architecture descriptions to stakeholders, concerns, viewpoints, views and rationale. Use the architecture description to show where a decision applies and an ADR to preserve its justification. Do not claim the standard mandates a particular Markdown template. ASRs and quality scenarios from Guide 01 supply decision drivers; Guide 02 links them to tests and evidence; Guides 03–04 allocate them to components and contexts. An assurance case makes claims, arguments and evidence explicit; a decision alone is not evidence of its own correctness.

## 02 — Architecture and internal mechanisms

```mermaid
stateDiagram-v2
    [*] --> Proposed
    Proposed --> Accepted
    Proposed --> Rejected
    Proposed --> Deferred
    Deferred --> Proposed
    Deferred --> Rejected
    Accepted --> Deprecated
    Accepted --> Superseded
    Deprecated --> Superseded
```

P: a proposed record is reviewable, accepted means authorized for a specified scope, rejected retains rationale, deferred records the missing information and review date, deprecated discourages new adoption, superseded points to a replacement. A rejected or superseded record is historical; create a new decision rather than resurrecting it. The validator implements this particular policy, not a universal ADR standard. Expiry triggers review and blocks new acceptance where required; it does not automatically authorize rollback.

Maintain separate axes: decision status, implementation status, verification status, risk acceptance, release approval and operational health. A design can be accepted while implementation is incomplete; a deployed artifact can be nonconforming; a passing test can be stale. A new version changes the approval binding. Preserve immutable historical snapshots and append amendment records; Git history alone is not immutable against privileged history rewriting. Protect signed releases and independent evidence custody.

```mermaid
flowchart LR
    BR[Business driver] --> QA[Quality scenario]
    QA --> ADR[Decision]
    ADR --> CMP[Component and context]
    CMP --> IC[Contract]
    IC --> T[Test]
    CT[Control] --> T
    T --> EV[Evidence]
    EV --> A[Independent acceptance]
    A -. review .-> ADR
```

Use typed edges: requires, constrains, allocates, verifies, supersedes, conflicts-with. A dependency graph is directed from dependent to prerequisite; a supersession graph is directed from new to old. Cycles in either require correction, while runtime event feedback loops may be valid. Reverse traversal identifies decisions affected by changed contracts. Do not confuse an inferred adjacency with a proven dependency.

Decision drift means implementation or operational practice differs from the accepted decision; assumption drift means the original rationale is no longer valid even if implementation conforms. Compare runtime configuration, compiled dependency graph, deployed artifact digest and independent receipts with the accepted baseline. Technical debt records the gap, owner, remediation and expiry; an exception is explicit, scoped permission for a deviation, not debt closure.

## 03 — Capability comparison matrices

| Format | Best use | Limitations |
|---|---|---|
| Nygard ADR | Lightweight context, decision, status, consequences | Add scope and evidence for critical decisions |
| MADR | Options, drivers, decision outcome and pros/cons | Template version must be explicit |
| Y-statement | Compact rationale: in context, facing concern, choose option over alternatives to achieve outcome, accepting downside | Insufficient alone for high-risk acceptance |
| Enterprise ADR | Scope, risk, owners, dependencies, evidence, migration | Review overhead; scale by risk |
| Technology decision record | Lifecycle, compatibility, supplier and exit | Cannot replace business rationale |
| Security decision record | Threats, controls, residual risk, independent tests | Must connect to actual financial authority |
| Data decision record | Ownership, consistency, retention, residency | Requires legal and operational input |
| Infrastructure decision record | Placement, network, identity, IaC and recovery | Provider behavior needs runtime proof |
| Governance record | Decision rights, exception, expiry, escalation | Cannot self-authorize release |

| Repository approach | Strength | Weakness | Selection |
|---|---|---|---|
| Markdown only | Human-readable, low cost | Weak reference validation | Generated review view |
| JSON/YAML plus Git | Stable IDs, deterministic checks, review diffs | Schema maintenance and trusted evidence integration | Proposed canonical register |
| Commercial ALM | Workflow, reporting, permissions | License, export, integration and lock-in | Evaluate if scale justifies |
| Graph database | Rich impact traversal | Additional service and consistency burden | Defer until measured need |

| Decision authority | Accountable | Responsible | Consulted | Independent acceptance |
|---|---|---|---|---|
| Local module | Domain lead | Engineer | Consumers | Peer reviewer |
| Cross-context contract | Producer owner | Producer and consumers | Architecture | Consumer acceptance |
| Financial authority | Financial control owner | Payments and DBA | Security, recovery | Independent financial control and risk |
| Cloud placement | Platform owner | Cloud team | DBA, legal, FinOps | Security and recovery reviewers |
| Exception | Delegated risk owner | Requesting team | Control owner | Independent risk authority |
| Production promotion | Release authority | Operator | Product, SRE | Evidence-bound approval separate from author |

Decentralize reversible local decisions within guardrails. Advice process: consult affected parties and experts, document dissent, then accountable owner decides within delegated scope. Escalate cross-tenant, irreversible financial, regulatory, recovery or assurance changes to appropriate review board. The board should resolve trade-offs, not become a queue for trivial choices.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    A[Identify significant decision] --> B{Mandatory constraints satisfied by design?}
    B -- No --> X[Reject or redesign]
    B -- Unknown --> Y[Spike and collect evidence]
    B -- Yes --> C{Reversible and within delegation?}
    C -- Yes --> D[Advice and lightweight ADR]
    C -- No --> E[Cross-functional review and enterprise ADR]
    D --> F[Compare feasible options]
    E --> F
    F --> G[Independent scope-bound acceptance]
    G --> H[Implement and verify separately]
```

ATAM examines quality scenarios, architectural approaches, risks, sensitivity and trade-off points; it is not merely a weighted spreadsheet. CBAM adds estimated utility and cost to compare architectural strategies. A quality attribute workshop discovers scenarios before design; ADD iteratively chooses tactics and structures driven by ASRs. MCDA makes judgments inspectable, but ordinal scores are not physical measurements.

I: compare managed SQL candidate and SQL VM after compatibility, residency and fencing gates. Scores 1–5, higher better. Unknown hard constraints prevent selection for production regardless of score.

| Criterion | Weight | MI | VM |
|---|---:|---:|---:|
| Operational simplicity | 40 | 5 | 2 |
| Compatibility | 30 | 3 | 5 |
| Recovery manageability | 20 | 4 | 3 |
| Exit flexibility | 10 | 2 | 4 |
| Weighted total | 100 | 3.90 | 3.30 |

If compatibility weight increases to 60 and simplicity falls to 10, MI becomes 3.30 and VM 4.20. This illustrates sensitivity, not measured superiority. A failed mandatory SQL feature test rejects MI for that workload even at high score. Record score sources, uncertainty ranges, decision horizon and dissent. An experiment needs a hypothesis, representative fixture, measurement protocol, stop condition and reproducible evidence.

Economics: TCO includes compute, licenses, labor, security, migration, exit, recovery and shared costs without double counting. Opportunity cost is the value of foregone alternatives; cost of delay is time-dependent lost value. Risk-adjusted expected loss can be modeled as probability × impact only when estimates are defensible; catastrophic integrity failures remain hard constraints. Reversible experiments should have bounded cost and no live financial effects. Irreversible changes require stronger evidence and staged migration.

## 05 — Practical implementation examples and integrated laboratories

Repository layout: `architecture/decisions/` for canonical JSON records and immutable historical snapshots; `architecture/views/` for generated Markdown; `architecture/schema/` for versioned schema; `tests/architecture/` for validators and fitness functions; independent evidence store outside deployment writer custody. Use stable IDs independent of titles; do not recycle identifiers. Original source ADRs are preserved verbatim in the companion register. Imported version 1 denotes register representation, not a claim about original source version.

```markdown
# ADR-ARCH-NNN — Title
Status: Proposed
Scope: capability / environment / authority
Owner: accountable role
Context: problem and stakeholders
Drivers: BR / QA / ASR references
Constraints and assumptions: falsifiable, owner, expiry
Alternatives: feasible options and rejected options
Decision and rationale: evidence and uncertainty
Consequences: benefits, costs, risks, debt
Dependencies and supersession: typed IDs
Verification: tests, target, expected evidence
Migration and reversal: compatible transition, stop conditions
Review triggers: threshold, event, owner
Approval: independent record, digest, scope, expiry
```

```yaml
id: ADR-ARCH-005
version: 1
status: PROPOSED
scope: Architecture governance
owner: Architecture governance lead
requires: [ADR-ARCH-001, ADR-ARCH-002, ADR-ARCH-003, ADR-ARCH-004]
implementation: UNVERIFIED
approval: null
```

```json
{"$schema":"https://json-schema.org/draft/2020-12/schema","type":"object","required":["id","version","status","owner","scope"],"properties":{"id":{"type":"string","pattern":"^ADR-(SEC|CLOUD|ARCH)-[0-9]{3}$"},"version":{"type":"integer","minimum":1},"status":{"enum":["PROPOSED","ACCEPTED","REJECTED","DEFERRED","DEPRECATED","SUPERSEDED"]},"owner":{"type":"string","minLength":1},"scope":{"type":"string","minLength":1}}}
```

Schema excerpt only; cross-record constraints require graph validation. The executable companion uses Python standard library and checks selected references, cycles, state transitions, declared conflicts and expiry. It does not validate this JSON Schema or cryptographic signatures. Run `python3 validate-architecture-decisions.py architecture-decision-register.json` from the artifact directory. Release checks intentionally cannot authorize a release.

```yaml
# GitHub Actions excerpt; pin actual action SHA and configure protected branches.
name: architecture-review
on: [pull_request]
jobs:
  structural:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@REPLACE_WITH_REVIEWED_SHA
      - run: python3 validate-architecture-decisions.py architecture-decision-register.json
```

Use CODEOWNERS for review routing, branch protection for required independent reviews, and trusted ephemeral runners for deployment. CODEOWNERS alone is not approval enforcement. Azure DevOps alternative: protected environment checks and branch policies outside pipeline YAML, workload identity federation, reviewed artifact promotion. Do not give untrusted PRs deployment credentials. The CI job above is an excerpt, not executable until the placeholder is replaced. Policy-as-code can deny missing metadata, but semantic approval remains independent.

```csharp
// .NET 10 / C# 14 illustrative release boundary, not a verifier implementation.
public sealed record DecisionBinding(string Id, int Version, string Scope,
    string BaselineDigest, string ArtifactDigest, DateTimeOffset ExpiresAt);
public interface IIndependentApprovalVerifier
{
    Task<bool> VerifyAsync(DecisionBinding binding, CancellationToken ct);
}
public sealed class PromotionGate(IIndependentApprovalVerifier verifier, TimeProvider clock)
{
    public async Task DemandAsync(DecisionBinding binding, CancellationToken ct)
    {
        if (binding.ExpiresAt <= clock.GetUtcNow() ||
            !await verifier.VerifyAsync(binding, ct))
            throw new InvalidOperationException("Independent approval required");
    }
}
```

The verifier must authenticate signatures, trusted issuer, independent role, exact target, baseline and artifact digests, expiry, revocation and evidence completeness. A caller-supplied boolean or JSON `verified` field is not trustworthy. Prevent time-of-check/time-of-use races with a target lease and fresh verification at promotion; target lease is not financial writer fencing. EF Core/SQL Server implementation must retain transactional authorization and idempotency independently of this gate. xUnit tests should substitute TimeProvider and verifier for expiry and denial cases; Testcontainers should exercise real SQL semantics; NetArchTest or ArchUnitNET should inspect compiled module dependencies. None of those tests were executed here.

### Integrated laboratories

| ID | Exercise | Expected evidence / stop condition |
|---|---|---|
| L05-01 | Import source ADRs with SHA-256 | Source section and fingerprint; no invented approval |
| L05-02 | Write Nygard and MADR views of same decision | Equivalent rationale and scope |
| L05-03 | Change an assumption | Review ticket and affected decision traversal |
| L05-04 | Add duplicate ID | Validator rejects |
| L05-05 | Add unknown prerequisite | Validator rejects |
| L05-06 | Introduce dependency cycle | Validator rejects |
| L05-07 | Introduce supersession cycle | Validator rejects |
| L05-08 | Attempt rejected-to-accepted transition | Validator rejects |
| L05-09 | Bind approval to old version | Promotion denied |
| L05-10 | Declare two incompatible writer policies | Conflict reported; no release |
| L05-11 | Compare MI and VM with SQL compatibility fixture | Actual feature and restore evidence |
| L05-12 | Compare ACA and AKS using same digest | Load, cost and operational evidence |
| L05-13 | Simulate cache loss | Bounded SQL fallback, no stale grant authority |
| L05-14 | Simulate broker outage and replay | Durable obligation and inbox receipts |
| L05-15 | Exercise former writer exclusion | Independent exclusion proof; no dual writer |
| L05-16 | Change provider contract | Consumer compatibility and ACL tests |
| L05-17 | Expire emergency exception | Access removed and review recorded |
| L05-18 | Alter evidence manifest | Signature/target verification fails |
| L05-19 | Attempt self-approved deployment | Independent gate rejects |
| L05-20 | Reconcile journal and external receipt | No unexplained financial effects |

Only the companion's local synthetic negative fixtures were executed; the runtime laboratories remain planned.

## 06 — Enterprise banking scenarios

O: source reviews preserve SQL financial authority, current transaction-local grants, tenant isolation, distinct maker/checker, revision-bound single-use proof, immutable journals, durable request identity and hash, atomic ledger/audit/outbox, inbox deduplication with business effect, independent settlement reconciliation, exclusive regional writer fencing, private connectivity and protected evidence custody. Redis is derived only; Service Bus transports durable obligations, not ledger authority. ACA is the candidate; AKS conditional on measured need. MI compatibility against SQL Server baseline is unresolved; SQL VM fallback. Bicep primary, Terraform separately owned sandbox, never dual-manage resources. Entra identity and Key Vault scoped per workload; OpenTelemetry diagnostic, not financial assurance.

| Decision family | Proposed rationale | Review trigger | Required evidence |
|---|---|---|---|
| ARCH-001/003 | Cohesive financial core, separate supporting workloads | Sustained change amplification or scaling asymmetry | Dependency and load evidence, invariant tests |
| ARCH-004 | Context-specific semantics, versioned contracts | Provider schema change | Consumer tests and translation fixtures |
| CLOUD-010 | MI candidate, VM fallback | Unsupported feature or restore miss | Compatibility and recovery drill |
| CLOUD-006/009 | ACA default, AKS conditional | Required policy or workload unsupported | Same workload comparison |
| SEC-003 | SQL current grants at commit | Revocation race or new policy | Concurrent denial and posting tests |
| CLOUD-011 | Fenced active-passive authority | Regional partition or RPO miss | Former writer exclusion, independent reconciliation |
| CLOUD-004/005 | Private paths and scoped identity | DNS or grant change | Positive and negative data-plane probes |
| CLOUD-003/014 | Separate IaC ownership, reviewed promotion | Drift or changed artifact | Plan, scope, digest, approval and runtime probes |

Worked supersession (hypothetical, no new canonical ID allocated): if MI fails a required feature, propose a successor to the relevant placement decision for the specific workload, retain the old rationale, test SQL VM compatibility and recovery, approve the successor independently, then mark the old scoped decision superseded. Do not supersede all cloud decisions. Rollback is a compatible migration, not restoring an old ledger to erase committed effects.

Conflict example: a proposal to permit Redis-only grant checks contradicts transaction-local authorization. Reject before scoring; record affected SEC-003, CLOUD-010 and ARCH-001/003. A proposal for independent active-active ledger writes conflicts with exclusive authority; a copied epoch row in two writable databases cannot provide global exclusion. No exception may authorize these hard invariant violations.

Emergency example: a private endpoint failure may justify a time-bounded, independently approved alternative private route with equivalent authorization and evidence. It does not justify public unrestricted SQL access. Record incident, scope, compensating controls, expiry, operator and independent approver; revoke temporary grants, verify restoration and review residual risk. If equivalent guarantees cannot be established, keep sensitive writes closed.

Service extraction example: a settlement workload may scale independently because its obligations are durable and external outcomes can be ambiguous. Require stable contract, bounded SQL pool, independent workload identity, inbox/outbox and reconciliation evidence, compatible deployment and measured benefit. Do not extract approval into an independently committing authority. Shadow traffic must suppress external side effects and protect personal data.

```mermaid
flowchart LR
    X[Exception request] --> R[Risk and control review]
    R --> G{Hard constraint preserved?}
    G -- No --> D[Deny]
    G -- Yes --> A[Independent scoped approval]
    A --> M[Monitor compensating controls]
    M --> E[Expiry and revoke]
    E --> V[Verify restoration]
```

## 07 — Performance, security and operations

Inherited P13–P15 numbers are illustrative, not measured or approved. Peak 1,200 rps; stress 2,000 rps; 30 million eligible requests and three million independently reconciled transactions per accounting month. At 4 ms CPU/request, peak 4.8 cores, stress 8 cores. At 0.5 CPU per replica and 65% target, effective 0.325 cores; steady ceil(4.8/.325)=15 and ceil(8/.325)=25. Balanced three-zone survival requires 24 and 39 warm replicas respectively, assuming equal placement. Rollout overlap 33/52 processes. Stress SQL allocation 52×3+140=296; 20% reserve requires 370 validated envelope. Peak 33×3+140=239 of 300, 20.33% reserve. Pool limit is per process/pool key, not measured engine capacity. Reopen compute/data decisions if measured hold time or rollout overlap exceeds assumptions.

Cache loss: 960 eligible reads/s, fallback cap 250, shed/degrade 710; preserve 240 writes/s subject to actual capacity. Queue backlog 66,000, arrivals 240/s, service 350/s, ideal drain 600 seconds; 5-minute drain requires 460/s. At 200/s backlog grows 40/s. Review worker scaling and downstream limits; do not simply increase concurrency. Restore model 157.4 minutes versus illustrative 120-minute target; stricter 60-minute objective unresolved. RPO 78 seconds versus 60 seconds fails. Recovery acceptance requires exclusive former-writer exclusion, independently reconciled acknowledged effects and external settlement, privacy replay and controlled reopen, not database availability alone.

Serial independent availability example 99.95% × 99.99% × 99.95% = 99.890035% approximately; common-mode failures invalidate independence. Telemetry cardinality stress 468,000 series at 30-second scrape = 40.4352 billion samples/30 days; distinct from 50 million budget assumption. Review observability decision before adding high-cardinality dimensions. Mandatory audit cannot be sampled away.

I: baseline S$27,807.46768/month, 36 months S$1,001,068.84 operating cost plus S$18,000 transition/exit = S$1,019,068.84. Unit cost S$0.009269 per reconciled transaction at 3 million. Guide 03 distributed increment S$2,340/month; 30 hours saved × S$100 = S$3,000/month; net S$660, simple payback 18,000/660=27.27 months, excluding discounting and risk. If savings fall below 23.4 hours/month, no positive monthly benefit. Reopen on measured cost or benefit deviation, not arbitrary architecture fashion. No live pricing or realized savings.

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Better practice |
|---|---|---|
| ADR written after decision as justification | Hides alternatives and uncertainty | Record context and dissent before commitment |
| Accepted means deployed | False assurance | Separate lifecycle axes |
| Overwriting old ADR | Lost audit trail | Append amendments and supersession |
| Architecture board approves everything | Bottleneck and shallow review | Risk-tiered delegation |
| Weighted score overrides invariant | Unsafe financial architecture | Mandatory gate first |
| Universal decision without scope | Contradictions across workloads | Explicit authority and target |
| Duplicate IDs normalized silently | Broken traceability | Versioned correction request |
| Evidence self-attestation | Fabricated confidence | Independent custody and verification |
| Permanent emergency exception | Unbounded risk | Expiry, revoke and review |
| Git merge equals release | Unverified artifact | Scope-bound approval and runtime checks |
| All dependencies inferred from mentions | False impact graph | Typed reviewed edges |
| No review trigger | Stale assumptions | Owner, threshold and review event |

## 09 — Testing and validation

E: `python3 /mnt/data/validate-architecture-decisions.py` executed successfully against the generated register. Twelve negative fixtures detected duplicate ID, unknown reference, invalid state, invalid transition, missing owner, dependency cycle, supersession cycle, stale approval, expired assumption, declared conflict, missing evidence and unresolved controls. Selected arithmetic assertions passed. Release mode emitted 84 diagnostics including the unconditional independent verification requirement; these are expected blockers against a proposed baseline, not 84 independently discovered production defects.

S: conflict detection only compares explicit claims with identical scope; it cannot infer semantic contradiction from prose or overlapping scopes. Approval checks compare metadata and dates, not signatures or actual independence. Date comparison assumes ISO dates and uses a fixed reproducible date. Missing evidence checks are intentionally conservative. Imported source text is authoritative for original rationale; structured mappings are partial. Empty arrays mean unallocated, not inapplicable. Source requirements' repeated ADR references are deduplicated only in derived views, not modified. No C# compilation, SQL execution, Bicep/Terraform validation, Azure deployment, consumer contract tests, Mermaid rendering, normative standards audit or independent acceptance performed.

## 10 — Production readiness checklist

- [ ] Confirm accountable business objectives and legal scope.
- [ ] Review every source ADR and resolve identifier/title conflicts through versioned change.
- [ ] Complete typed dependencies and control mappings, including original security decisions.
- [ ] Approve explicit scope, owners, alternatives, risks and review triggers.
- [ ] Validate current provider compatibility, region, quota and private paths.
- [ ] Execute financial invariants, tenant isolation, maker-checker and revocation races.
- [ ] Verify durable idempotency, outbox/inbox and ambiguous settlement handling.
- [ ] Prove exclusive writer exclusion and independent recovery reconciliation.
- [ ] Resolve capacity, cache, queue, telemetry and recovery objective gaps.
- [ ] Verify trusted artifact, baseline, target and evidence digests independently.
- [ ] Enforce independent approval, expiry, revocation and target lease.
- [ ] Validate exception expiry and compensating controls.
- [ ] Execute compiled dependency and contract compatibility tests.
- [ ] Establish independent audit custody and privacy restore receipts.
- [ ] Obtain accountable release acceptance; no inherited debt closed by authoring.

## 11 — Architecture Decision Record — ADR-ARCH-005

Status: Proposed. Scope: architecture governance for synthetic banking portfolio. Owner: architecture governance lead (proposed), with independent financial control, security, risk and operations acceptance. Context: Guides 01–04 establish proposed quality, requirements, decomposition and context baselines; original security and cloud ADRs contain rationale and unresolved gates. Decision: maintain canonical versioned machine-readable decision register with verbatim source records, typed reviewed dependencies, generated human-readable views, immutable history and independent evidence-bound acceptance. Preserve stable identifiers; amendments and supersession require reviewed change. Alternatives: document-only log, commercial ALM, graph database. Consequences: reproducible review and impact traversal, additional maintenance and trusted verification requirements. Risks: false assurance, incomplete mappings, stale approval, scope conflicts. Dependencies: ADR-ARCH-001–004. Review triggers: invalidated assumption, failed gate, changed contract, new legal scope, measured cost or operational drift. Verification: local structural fixtures only; semantic and production verification pending. No approval or supersession claimed.

### Milestone M1 integration checkpoint

| Guide | Authored output | Remaining acceptance |
|---|---|---|
| 01 | Quality scenarios and tactics | Measure and approve targets |
| 02 | 90 proposed requirements and traceability | Semantic coverage and evidence |
| 03 | 12 components and decomposition | Compiled and runtime boundaries |
| 04 | 18 contexts, relationships and contracts | Domain expert and consumer validation |
| 05 | Consolidated decision register | Complete mappings, independent approval |

M1 authoring complete, engineering acceptance pending. D01–D16 and GAP-A01–A13 remain open. Phase 06 remains unverified. The next guide is 06 — Architecture Documentation & Views: create stakeholder-specific C4, logical, runtime, deployment, data, trust and recovery views; bind elements to stable IDs and ADRs; validate cross-view correspondence and distinguish proposed from observed deployment.

## 12 — Official references and further reading

Reference pointers (not newly retrieved):

- ISO/IEC/IEEE 42010:2022 — https://www.iso.org/standard/74393.html
- ISO/IEC 25010:2023 — https://www.iso.org/standard/78176.html
- Michael Nygard, Documenting Architecture Decisions — https://cognitect.com/blog/2011/11/15/documenting-architecture-decisions
- MADR — https://adr.github.io/madr/
- SEI architecture methods — https://www.sei.cmu.edu/
- C4 model — https://c4model.com/
- Azure Architecture Center — https://learn.microsoft.com/azure/architecture/
- Azure Well-Architected Framework — https://learn.microsoft.com/azure/well-architected/
- .NET architecture — https://learn.microsoft.com/dotnet/architecture/
- SQL Server — https://learn.microsoft.com/sql/
- GitHub protected branches — https://docs.github.com/repositories/configuring-branches-and-merges-in-your-repository/managing-protected-branches
- Azure Pipelines approvals and checks — https://learn.microsoft.com/azure/devops/pipelines/process/approvals
- JSON Schema — https://json-schema.org/
- Open Policy Agent — https://www.openpolicyagent.org/docs/
- OpenTelemetry — https://opentelemetry.io/docs/
- NIST SSDF — https://csrc.nist.gov/pubs/sp/800/218/final


### Source inventory and consolidated decision index

O: targeted inspection of 40 files, including original Section 11 records from all 15 security and 15 cloud guides. The register retains full source ADR text; the index below is not a replacement for that text.

| ID | Source | Register status | Requirement links |
|---|---|---|---:|
| ADR-ARCH-001 | `architecture-fundamentals-quality-attributes-decision-guide.md` | PROPOSED | 90 |
| ADR-ARCH-002 | `requirements-architecture-traceability-decision-guide.md` | PROPOSED | 0 |
| ADR-ARCH-003 | `architecture-styles-system-decomposition-decision-guide.md` | PROPOSED | 0 |
| ADR-ARCH-004 | `domain-context-mapping-decision-guide.md` | PROPOSED | 0 |
| ADR-ARCH-005 | `architecture-decision-records-decision-guide.md` | PROPOSED | 2 |
| ADR-CLOUD-001 | `cloud-architecture-fundamentals-decision-guide.md` | PROPOSED | 0 |
| ADR-CLOUD-002 | `cloud-landing-zones-governance-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-003 | `cloud-infrastructure-as-code-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-004 | `cloud-networking-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-005 | `cloud-identity-iam-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-006 | `cloud-compute-architecture-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-007 | `cloud-container-engineering-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-008 | `cloud-kubernetes-fundamentals-decision-guide.md` | PROPOSED | 0 |
| ADR-CLOUD-009 | `cloud-kubernetes-production-architecture-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-010 | `cloud-data-platforms-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-011 | `cloud-resilience-multi-region-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-012 | `cloud-observability-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-013 | `cloud-cost-capacity-engineering-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-014 | `cloud-infrastructure-cicd-change-control-decision-guide.md` | PROPOSED | 90 |
| ADR-CLOUD-015 | `cloud-reference-architecture-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-001 | `review-inputs/security-architecture-threat-modeling-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-002 | `review-inputs/security-identity-authentication-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-003 | `review-inputs/security-authorization-access-control-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-004 | `review-inputs/security-oauth2-openid-connect-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-005 | `review-inputs/security-api-web-application-security-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-006 | `review-inputs/security-cryptography-key-management-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-007 | `review-inputs/security-secrets-workload-identity-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-008 | `review-inputs/security-database-data-security-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-009 | `review-inputs/security-zero-trust-network-security-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-010 | `review-inputs/security-secure-software-supply-chain-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-011 | `review-inputs/security-cloud-container-security-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-012 | `review-inputs/security-privacy-data-governance-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-013 | `review-inputs/security-monitoring-incident-response-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-014 | `review-inputs/security-testing-assurance-decision-guide.md` | PROPOSED | 0 |
| ADR-SEC-015 | `review-inputs/security-governance-compliance-decision-guide.md` | PROPOSED | 0 |

### Source fingerprints

| Source | SHA-256 |
|---|---|
| `architecture-fundamentals-quality-attributes-decision-guide.md` | `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58` |
| `requirements-architecture-traceability-decision-guide.md` | `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7` |
| `architecture-styles-system-decomposition-decision-guide.md` | `f881321b0cf7c13645ee6c3ad49313639bd3d8b235f2bf592a6a7516e23b16a0` |
| `domain-context-mapping-decision-guide.md` | `f4195ba310c92c6f2e5fcb4c8b90c399977b1405ff26e65988526febe3857f9a` |
| `phase-04-security-engineering-integration-review.md` | `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7` |
| `phase-05-cloud-infrastructure-engineering-integration-review.md` | `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12` |
| `requirements-traceability-catalog.json` | `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3` |
| `architecture-decomposition-model.json` | `f55f284f5e6958ec920adea8c5c8b825b1e1e2fa23117c6015d739b2910cb3a6` |
| `domain-context-catalog.json` | `092bcedcbc3b7c1b45bfff9c961b296bfdf1a304a1139c6ad5456babfe0f3522` |
| `review-inputs/enterprise-engineering-master-roadmap.md` | `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446` |
| `review-inputs/security-api-web-application-security-decision-guide.md` | `a233af7a89f6a8924d2df2d18455a22a77f95a405805bd5268d6d830a5550ade` |
| `review-inputs/security-architecture-threat-modeling-decision-guide.md` | `5b092c30b00338c4062929e013111f1e5ba584bb3d94986d9973a3db06119649` |
| `review-inputs/security-authorization-access-control-decision-guide.md` | `31309ebb1224c826010d03d8cbe55295d4d54fc942bbaed67d97e3db9343ae8c` |
| `review-inputs/security-cloud-container-security-decision-guide.md` | `463046cce0d5f0c8e56b26416627d7aa1ec48e42d193631fdb9d178b77b57ac7` |
| `review-inputs/security-cryptography-key-management-decision-guide.md` | `d17d5c0967def01f52aa6d37913114b1d19ca34199865de80b2f9f39e9797006` |
| `review-inputs/security-database-data-security-decision-guide.md` | `b6c011e496f281e7da572b93c7e1dbb0e2c4daad41b9e444b181171091eaf9fc` |
| `review-inputs/security-governance-compliance-decision-guide.md` | `97b6b214e6990768c7d856ae7443f35caf2c4694fc8ed2f2213370967dea5014` |
| `review-inputs/security-identity-authentication-decision-guide.md` | `0ea09996182f2e9a696b1e6c207405a36521b35bf6fa59e6e66e08a351d308ef` |
| `review-inputs/security-monitoring-incident-response-decision-guide.md` | `b5c1891cfeb6217803a0dbeb2a68a272baef3ba61e2b6bb500240864a6bdc3bb` |
| `review-inputs/security-oauth2-openid-connect-decision-guide.md` | `2800afbe4e003b785c1713046fa09d20ea9e582fc1d949348d9f0509539e5063` |
| `review-inputs/security-privacy-data-governance-decision-guide.md` | `2541368fe24b75da926026fcfa1002365c967e6987deaabf95aa5fa70df19028` |
| `review-inputs/security-secrets-workload-identity-decision-guide.md` | `61ffbcfdefd34e0589914ce1c17beb1a8b8788369f46ecda0546bae129a34f0f` |
| `review-inputs/security-secure-software-supply-chain-decision-guide.md` | `94906f522f92f74b58d850b2124029eafb8c818c5d8489ad3849795538bcd463` |
| `review-inputs/security-testing-assurance-decision-guide.md` | `aaadfa4a87c89755850d61d9fccaeec0366cb680a85cd4f1bd46d9aaf7f462f5` |
| `review-inputs/security-zero-trust-network-security-decision-guide.md` | `e48bc6ba841e2dcd40b459a94584cb979347a005555e0b692d2df43eec7c99ff` |
| `cloud-architecture-fundamentals-decision-guide.md` | `190ce5f9173bf02ac32d39893bd63e6028623e168a141cb1ff0c8c4617555d31` |
| `cloud-compute-architecture-decision-guide.md` | `3d37c3ab84bcee2b6058e822e95eed53827731278dc1703ce04d1e99a6cc2dd7` |
| `cloud-container-engineering-decision-guide.md` | `19bb96ca513c45d1eb7c1624de464461130b767b459ee78d783da31a0a386070` |
| `cloud-cost-capacity-engineering-decision-guide.md` | `ec843a73057832dcb890e9a0420a449fb9f4b7ceb988c43f36f4d97ea87eae81` |
| `cloud-data-platforms-decision-guide.md` | `ffee9f0c3840722a16d0af4369a59605b83a4764abdda8869f39e33b246c14fc` |
| `cloud-identity-iam-decision-guide.md` | `bf1312bc2d7d5d798a06b65f545b2f059c3d2473f416a20e17135bd93f3d307b` |
| `cloud-infrastructure-as-code-decision-guide.md` | `f7e335293abd6983985dc345fb6c4dbe7f70213473d2b19d14e65f62a6696c2d` |
| `cloud-infrastructure-cicd-change-control-decision-guide.md` | `5495e9cc14a9883f454d06b6f8b48d05e76ddd117306cbc92afb9e6047ffba48` |
| `cloud-kubernetes-fundamentals-decision-guide.md` | `f9408aa29f9def5383c23c0128cb65164937168013eb777e16d22b35d0c5f807` |
| `cloud-kubernetes-production-architecture-decision-guide.md` | `441b6533869dc2cf8669cb59c4eed8daef79cebd6265cd50dfd38693b1139af6` |
| `cloud-landing-zones-governance-decision-guide.md` | `2ef07af0395ae2667ba6357839947fffa3f93f42dfc81afbbae19e759d2049db` |
| `cloud-networking-decision-guide.md` | `449462ce83bf82b3656a8dbc7f7c46edb021648210270c47b21185fd971753b2` |
| `cloud-observability-decision-guide.md` | `e04ad458ca6491688a270cac777513733e99af8fd3f3a860f874728ec39d8bfc` |
| `cloud-reference-architecture-decision-guide.md` | `5f8a9ffa5379ba503e9a0b12df3526bd3c961d656b10f3714eaf38db777154a6` |
| `cloud-resilience-multi-region-decision-guide.md` | `c6ef9af96de61affa061ef98345e5637c54e899c22528bc08aaa91c95f986af4` |

### Preserved baseline identifiers

**requirements (90):** BR-01, BR-02, BR-03, FR-01, FR-02, FR-03, FR-04, FR-05, FR-06, FR-07, FR-08, CON-01, CON-02, CON-03, CON-04, IF-01, IF-02, IF-03, DATA-01, DATA-02, DATA-03, OPS-01, OPS-02, OPS-03, OPS-04, ASM-01, ASM-02, ASM-03, QR-01, QR-02, QR-03, QR-04, QR-05, QR-06, QR-07, QR-08, QR-09, QR-10, QR-11, QR-12, QR-13, QR-14, QR-15, QR-16, QR-17, QR-18, QR-19, QR-20, QR-21, QR-22, QR-23, QR-24, QR-25, QR-26, QR-27, QR-28, QR-29, QR-30, QR-31, QR-32, SEC-001, SEC-002, SEC-003, SEC-004, SEC-005, SEC-006, SEC-007, SEC-008, SEC-009, SEC-010, SEC-011, SEC-012, SEC-013, SEC-014, SEC-015, SEC-016, SEC-017, SEC-018, SEC-019, SEC-020, SEC-021, SEC-022, SEC-023, SEC-024, SEC-025, SEC-026, SEC-027, SEC-028, SEC-029, SEC-030

**components (12):** CMP-01, CMP-02, CMP-03, CMP-04, CMP-05, CMP-06, CMP-07, CMP-08, CMP-09, CMP-10, CMP-11, CMP-12

**contexts (18):** BC-01, BC-02, BC-03, BC-04, BC-05, BC-06, BC-07, BC-08, BC-09, BC-10, BC-11, BC-12, BC-13, BC-14, BC-15, BC-16, BC-17, BC-18

**contracts (18):** IC-01, IC-02, IC-03, IC-04, IC-05, IC-06, IC-07, IC-08, IC-09, IC-10, IC-11, IC-12, IC-13, IC-14, IC-15, IC-16, IC-17, IC-18

**relationships (18):** REL-01, REL-02, REL-03, REL-04, REL-05, REL-06, REL-07, REL-08, REL-09, REL-10, REL-11, REL-12, REL-13, REL-14, REL-15, REL-16, REL-17, REL-18

**controls (30):** CT-001, CT-002, CT-003, CT-004, CT-005, CT-006, CT-007, CT-008, CT-009, CT-010, CT-011, CT-012, CT-013, CT-014, CT-015, CT-016, CT-017, CT-018, CT-019, CT-020, CT-021, CT-022, CT-023, CT-024, CT-025, CT-026, CT-027, CT-028, CT-029, CT-030

**quality_attributes (32):** QA-01, QA-02, QA-03, QA-04, QA-05, QA-06, QA-07, QA-08, QA-09, QA-10, QA-11, QA-12, QA-13, QA-14, QA-15, QA-16, QA-17, QA-18, QA-19, QA-20, QA-21, QA-22, QA-23, QA-24, QA-25, QA-26, QA-27, QA-28, QA-29, QA-30, QA-31, QA-32

**fitness_functions (12):** FF01, FF02, FF03, FF04, FF05, FF06, FF07, FF08, FF09, FF10, FF11, FF12

**tests (90):** RT-BR-01, RT-BR-02, RT-BR-03, RT-FR-01, RT-FR-02, RT-FR-03, RT-FR-04, RT-FR-05, RT-FR-06, RT-FR-07, RT-FR-08, RT-CON-01, RT-CON-02, RT-CON-03, RT-CON-04, RT-IF-01, RT-IF-02, RT-IF-03, RT-DATA-01, RT-DATA-02, RT-DATA-03, RT-OPS-01, RT-OPS-02, RT-OPS-03, RT-OPS-04, RT-ASM-01, RT-ASM-02, RT-ASM-03, RT-QR-01, RT-QR-02, RT-QR-03, RT-QR-04, RT-QR-05, RT-QR-06, RT-QR-07, RT-QR-08, RT-QR-09, RT-QR-10, RT-QR-11, RT-QR-12, RT-QR-13, RT-QR-14, RT-QR-15, RT-QR-16, RT-QR-17, RT-QR-18, RT-QR-19, RT-QR-20, RT-QR-21, RT-QR-22, RT-QR-23, RT-QR-24, RT-QR-25, RT-QR-26, RT-QR-27, RT-QR-28, RT-QR-29, RT-QR-30, RT-QR-31, RT-QR-32, RT-SEC-001, RT-SEC-002, RT-SEC-003, RT-SEC-004, RT-SEC-005, RT-SEC-006, RT-SEC-007, RT-SEC-008, RT-SEC-009, RT-SEC-010, RT-SEC-011, RT-SEC-012, RT-SEC-013, RT-SEC-014, RT-SEC-015, RT-SEC-016, RT-SEC-017, RT-SEC-018, RT-SEC-019, RT-SEC-020, RT-SEC-021, RT-SEC-022, RT-SEC-023, RT-SEC-024, RT-SEC-025, RT-SEC-026, RT-SEC-027, RT-SEC-028, RT-SEC-029, RT-SEC-030

**threats (30):** TH-001, TH-002, TH-003, TH-004, TH-005, TH-006, TH-007, TH-008, TH-009, TH-010, TH-011, TH-012, TH-013, TH-014, TH-015, TH-016, TH-017, TH-018, TH-019, TH-020, TH-021, TH-022, TH-023, TH-024, TH-025, TH-026, TH-027, TH-028, TH-029, TH-030

**security_evidence (30):** EV-001, EV-002, EV-003, EV-004, EV-005, EV-006, EV-007, EV-008, EV-009, EV-010, EV-011, EV-012, EV-013, EV-014, EV-015, EV-016, EV-017, EV-018, EV-019, EV-020, EV-021, EV-022, EV-023, EV-024, EV-025, EV-026, EV-027, EV-028, EV-029, EV-030

**security_tests (50):** TS-001, TS-002, TS-003, TS-004, TS-005, TS-006, TS-007, TS-008, TS-009, TS-010, TS-011, TS-012, TS-013, TS-014, TS-015, TS-016, TS-017, TS-018, TS-019, TS-020, TS-021, TS-022, TS-023, TS-024, TS-025, TS-026, TS-027, TS-028, TS-029, TS-030, TS-031, TS-032, TS-033, TS-034, TS-035, TS-036, TS-037, TS-038, TS-039, TS-040, TS-041, TS-042, TS-043, TS-044, TS-045, TS-046, TS-047, TS-048, TS-049, TS-050

**debt (16):** D01, D02, D03, D04, D05, D06, D07, D08, D09, D10, D11, D12, D13, D14, D15, D16

**gaps (13):** GAP-A01, GAP-A02, GAP-A03, GAP-A04, GAP-A05, GAP-A06, GAP-A07, GAP-A08, GAP-A09, GAP-A10, GAP-A11, GAP-A12, GAP-A13

The original requirement, component and context catalogs were not modified. Security ADRs have not been fully mapped to canonical requirements; original decision text is retained for review. No knowledge assessment.
