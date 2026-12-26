# Guide 14 — Architecture Review & Release Governance

Phase 07 · M3 · ADR-ARCH-014 · Proposed · 2026-12-25

Evidence labels: V-DOC source observation; P proposal; I illustrative; E executed locally; U unknown; A independently approved (none). Synthetic banking cell only.

## 01 — Core principles and mental models

Architecture governance is the allocation of decision rights and accountability for architectural outcomes. An architecture council owns cross-domain standards and investment direction; a technical design authority owns technical decisions within delegated scope; an architecture review board (ARB) adjudicates material designs and exceptions. A change advisory board coordinates operational changes, not financial correctness. A release manager coordinates evidence and deployment but cannot approve their own work. A risk owner accepts residual risk only within explicit delegation; legal obligations and mandatory financial invariants cannot be waived by ordinary exception.

| Decision | Accountable authority | Does not imply |
|---|---|---|
| Architecture direction | ARB | Implementation correctness |
| Detailed design | Domain design authority | Runtime control effectiveness |
| Verification | Independent test reviewer | Risk acceptance |
| Risk acceptance | Delegated risk owner | Deployment authorization |
| Deployment authorization | Independent release authority | Writer activation |
| Writer activation | Recovery authority plus financial control | Production acceptance |
| Production acceptance | Independent operational and financial authority | Regulatory certification |

Centralized governance gives consistency but creates queues; federated governance delegates routine scope and escalates cross-domain effects. Domain-oriented review keeps semantic ownership local. Lightweight review uses predefined low-risk criteria, not skipped evidence. Continuous architecture uses versioned models and fitness checks to detect drift. Architecture as code enables repeatability but cannot decide legal applicability or semantic correctness. Proposed operating model: federated reviews, centralized mandatory invariants, independent release authority and custody.

Standard changes are repeatable, bounded, pre-authorized procedures with current evidence and explicit expiry; normal changes require case-specific review; emergency changes permit accelerated containment with documented authority and retrospective review, never bypassing fencing, financial atomicity or tenant isolation. A novel payment contract is normal, not standard. A live financial incident may require stopping writes before full review; restoration is a separate authorization.

## 02 — Architecture and internal mechanisms

```mermaid
flowchart TD
 A[Change request] --> B[Classification and impact]
 B --> C[Domain and ARB review]
 C --> D[Independent evidence review]
 D --> E[Scoped deployment authorization]
 E --> F[Target lease and preflight]
 F --> G[Progressive deployment]
 G --> H[Independent reconciliation]
 H --> I[Production acceptance]
 D --> J[Defer or reject]
 G --> K[Contain and recover]
```

Review lifecycle: submit immutable baseline and proposed change; triage scope and authority; identify stakeholders; evaluate alternatives and quality scenarios; record questions and dissent; request evidence; issue scoped decision with expiry; track conditions; reopen on changes. Outcomes are pending, deferred, rejected, or scoped approval. Conditional design approval permits only the explicitly authorized next activity; it is not release permission. The supplied catalogs deliberately represent only pending reviews and blocked releases.

Release manifest binds exact artifact digest, SBOM digest, build provenance, dependency versions, test definitions and results, fitness results, infrastructure plan, migration plan, change impact, risk/exception records, evidence package digest, target resource identity, environment, policy version, and requested action. Use immutable custody separate from builders. Verify signature against trusted issuer/key and workload identity, verify actual bytes, trusted time, revocation, delegated scope and independence. A digest alone proves neither provenance nor correctness. An approval must bind the manifest digest and action, target, environment, expiry and nonce; consume nonce atomically with authorization under a target lease. Recheck revocation and scope at execution. Do not accept a caller-supplied boolean as proof of verification.

```mermaid
stateDiagram-v2
 [*] --> Proposed
 Proposed --> Reviewed
 Reviewed --> Authorized: independent evidence and approval
 Authorized --> Deploying: fresh approval and target lease
 Deploying --> Quarantined: deployment complete
 Deploying --> Contained: failure
 Quarantined --> Accepted: reconciliation and independent acceptance
 Quarantined --> Contained: mismatch or unknown
 Authorized --> Proposed: expiry or changed digest
 Contained --> Proposed: recovery plan
```

A target lease serializes changes to a resource scope; a financial writer fence prevents former writers from committing. A pipeline mutex is not a distributed financial fence. Use external exclusive authority and monotonic epoch validated inside each SQL posting transaction, including after failover. A copied epoch row alone cannot fence a disconnected old primary. On unknown authority, deny writes. A lease must have bounded duration, renewal, fencing token and enforcement at mutation boundary; stale holders must be rejected. Do not release a lease merely because a CI job timed out while its cloud operation continues.

Bicep: bind compiled ARM template and parameters, target and fresh what-if under lease; what-if is advisory and can contain unknowns. Terraform: bind exact saved plan, provider versions, state lineage and target, use state lock plus external coordination; protect sensitive plan/state. Ownership transfer requires freeze, inventory, import, no-op verification, explicit handoff and removal of former ownership without destroying resources. Never allow dual management. Database migration: expand, deploy tolerant readers, backfill in bounded batches, validate, switch writers, observe compatibility window, contract only after old consumers/replay horizon cleared. Rollback is possible only while schema and effects remain compatible. Otherwise contain and forward repair; restoring a database blindly can erase acknowledged payments.

## 03 — Capability comparison matrices

| Review type | Trigger | Evidence |
|---|---|---|
| Conceptual | New capability | Business objectives, options, constraints |
| Solution | Cross-system design | Context/container views, quality scenarios |
| Detailed | Implementation change | Module boundaries, transaction semantics |
| Security | Trust or identity change | Threat model, negative tests, grants |
| Data | Schema or lineage change | Classification, retention, reconciliation |
| Infrastructure | Resource or network change | IaC plans, private paths, capacity |
| Technology adoption | New dependency | Exact version, support, compatibility, exit |
| Exception | Standard deviation | Scope, compensating control, expiry |
| Change impact | Changed baseline | Typed graph, owner-reviewed semantic impacts |
| Operational readiness | New operating behavior | SLO, alerts, runbooks, recovery drill |
| Production readiness | Release candidate | All applicable verified claims, independent acceptance |

| Activity | Change owner | Domain authority | Risk owner | Release authority | Financial control | Custody |
|---|---|---|---|---|---|---|
| Design | R | A | C | I | C | I |
| Residual risk | R | C | A | C | C | I |
| Deploy authorization | R | C | C | A | C | C |
| Reconciliation | C | C | I | I | A/R | C |
| Evidence custody | I | I | I | C | C | A/R |
| Production acceptance | R | C | C | C | A | C |

RACI is proposed; named people and independent delegation remain unknown. Financial control acceptance also requires operational sign-off; no single role can waive mandatory controls.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Change] --> B{Active incident?}
 B -->|Yes| C[Authorized containment]
 B -->|No| D{Preapproved bounded procedure?}
 D -->|Yes| E[Verify scope and current evidence]
 D -->|No| F[Normal review]
 C --> F
 E --> G{Mandatory evidence valid?}
 F --> G
 G -->|No| H[Defer or reject]
 G -->|Yes| I[Independent deployment authorization]
```

Escalate any change to financial authority, identity issuer, payment semantics, region, irreversible migration, or cross-domain contract. Reject proposed independent writable ledgers for the same funds. Missing evidence is unknown, not a pass. An expired exception cannot authorize release; an exception requires a specific standard, risk, compensating control, owner, authority and expiry. Emergency containment may stop traffic, isolate a compromised principal or freeze posting; it does not authorize unverified recovery.

## 05 — Practical implementation examples and integrated laboratories

Companion files: architecture-review-catalog.json (11 review types and exact inherited graph), release-governance-catalog.json (12 gates), release-decision-register.json (12 synthetic requests), validate-release-governance.py. All are proposed and fail closed. The validator checks structure, not trusted signatures. The following contracts are illustrative implementation excerpts, not deployed controls.

```json
{"manifestVersion":1,"artifactDigest":"sha256:<64 hex>","target":"<canonical resource ID>","environment":"isolated-test","evidenceDigest":"sha256:<64 hex>","policyVersion":"v1","migrationDigest":"sha256:<64 hex>","change":"CHG-001","nonce":"<unique authorization ID>"}
```

Approval envelope: manifestDigest, action, target, environment, issuer, subject, delegationId, issuedAt, expiresAt, nonce, signature. Evidence envelope: claimId, testId/version, artifactDigest, environment, fixtureDigest, result, rawTranscriptDigest, producer identity, collectedAt, verifier identity, custody receipt. Reject absent, stale, revoked or scope-mismatched envelopes. Canonicalize with a specified interoperable encoding before signing; never sign an ambiguous serialization. A real verifier must validate certificate/key trust, signature, time and authorization independently. Example byte check:

```python
from hashlib import sha256
from hmac import compare_digest
from pathlib import Path

def matches(path, expected):
    return compare_digest('sha256:' + sha256(Path(path).read_bytes()).hexdigest(), expected)
```

This is not signature verification. Production implementation must prevent TOCTOU by deploying the verified immutable object rather than reopening a mutable path. Use Entra workload identity and Key Vault signing where appropriate, verify provenance and signer role separately. Azure Blob protected custody requires verified retention and access configuration. Purview can aid lineage discovery, not prove complete financial lineage.

```rego
package release
import rego.v1
default allow := false
allow if {
  input.verified_receipt.valid == true
  input.verified_receipt.manifest_digest == input.manifest_digest
  input.verified_receipt.target == input.target
  input.verified_receipt.verifier != input.producer
  input.mandatory_controls_pass == true
}
```

Only a trusted adapter may populate verified_receipt; policy is a secondary check, not cryptographic verification. GitHub Actions: use protected environment reviewers, immutable artifact references, OIDC with narrow target scope, and a required external verifier job; Azure DevOps: protected environments, approvals/checks, exclusive lock and scoped service connection. In either pipeline do not grant production credentials to untrusted pull requests. Example isolated validation step (not a deployment gate):

```yaml
steps:
  - run: python validate-release-governance.py architecture-review-catalog.json release-governance-catalog.json release-decision-register.json
```

The command exits successfully for a structurally valid BLOCKED catalog; never interpret its exit code as permission to deploy. A separate authorization service must deny by default. C# 14/.NET 10 ASP.NET Core endpoints must preserve current authorization at the SQL transaction boundary, EF Core migration execution separated from app startup, SqlClient pools bounded per process/identity/connection string. xUnit/Testcontainers can exercise SQL revocation races and idempotency; NetArchTest/ArchUnitNET enforce module boundaries, not runtime financial authority. SQL MI compatibility requires separate tests; ACA default candidate, AKS only with justified operational ownership. Redis remains a derived projection, Service Bus at-least-once transport. OpenTelemetry diagnostics must exclude sensitive labels and cannot replace durable audit.

## 06 — Enterprise banking scenarios

### Mock ARB: CHG-001 optional ClientReference

V-DOC: Guide 13 records 47 reachable nodes including IC-01; its affected assurance/evidence arrays are empty. That is a graph coverage limitation, not evidence of no impact. The board explicitly requires semantic review and reacceptance; the new release request conservatively requires all 22 assurance packages pending scope refinement. CHG-002 monetary-unit semantic change is not an optional-field evolution.

| Agenda | Mock board finding / required evidence |
|---|---|
| 1 Business | Candidate correlation reference; benefit and owner not confirmed; normal change |
| 2 Baseline | IC-01 existing CreateIntent; one SQL financial authority |
| 3 Impact | 47 modeled nodes; missing semantic edges and actual runtime inventory |
| 4 Compatibility | Test strict old consumers, unknown field handling, replay and downgrade |
| 5 Authorization | Bind revision and canonical hash; changed meaningful fields require new approval; old hashes remain verifiable |
| 6 SQL | Add nullable bounded field; no implicit default altering historical meaning; rehearse stored procedure and schema changes |
| 7 Integration | Version outbox envelope; retain EventId and inbox dedupe; test mixed versions and dead-letter replay |
| 8 Settlement | Do not substitute client reference for stable provider idempotency key; independently reconcile |
| 9 Privacy | Classify field, constrain format, prohibit sensitive free text, review retention and deletion |
| 10 Capacity | 12 extra processes at pool 3 raise 296 to 332; envelope 415 for 20% reserve |
| 11 Security | Threat model injection, spoofing, tenant leakage and replay |
| 12 Fitness | Reexecute dependency, contract, authority, capacity and privacy checks |
| 13 Assurance | Review all affected claims; risk owners and control owners confirm scope |
| 14 Evidence | Invalidate prior receipts for changed artifact/scope/test; do not trust empty graph invalidation |
| 15 Decision | DEFERRED: compatibility, evidence, capacity and ownership unresolved |
| 16 Manifest | No artifact digest or approval available; deployment denied |
| 17 Deployment | Only after independent authorization and target lease; canary with bounded traffic |
| 18 Recovery | Rollback only while compatible; otherwise freeze and forward repair |
| 19 Reconciliation | Compare independent expected journal IDs and provider outcomes; unknown remains pending |
| 20 Acceptance | No production acceptance until independent operational and financial evidence verified |

A reconciliation receipt binds release digest, target, time interval, expected population source and digest, journal IDs, provider references, unmatched and unknown counts, reviewer and custody receipt. Zero unmatched in an incomplete population is not success. Unknown commits must be resolved without blind duplicate payment. Never change monetary units in place; introduce explicit versioned semantics and independent migration proof.

Additional scenarios: SQL upgrade requires query plan and transaction regression, backup/restore rehearsal; MI migration requires feature parity and exclusive cutover; Redis replacement requires projection rebuild and cache-loss admission; AKS adoption requires operational justification, private connectivity and zone capacity; issuer change requires explicit issuer/subject mapping and revocation race tests; regional fencing requires partition drills and former-writer denial; Bicep/Terraform transfer requires one owner; telemetry schema requires privacy/cardinality budget; supplier replacement requires stable references and independent reconciliation; emergency remediation requires authorized containment and subsequent evidence-bound recovery.

## 07 — Performance, security and operations

I baseline: 1200 rps peak, 2000 stress, 30m eligible requests/month, 3m independently reconciled transactions/month, 24/39 zone-resilient replicas, 33/52 rollout processes, S$27807.46768 monthly expenditure. SQL allocation stress 52×3+140=296, 20% reserve envelope 370. Peak 33×3+140=239. Additional 12 processes require 332 connections, 415 envelope. Pool allocation is not measured engine capacity. Cache loss: 960 reads/s vs 250 admitted fallback, shed 710, preserve 240 writes/s. Queue backlog 66000/(350−240)=600 seconds ideal; startup and retry overhead increase time. Regional warm recovery candidate 53 minutes, cold 157.4 minutes; RTO/RPO unresolved. Telemetry cardinality 468000 series at 30s scrape gives 40.4352b samples/month; proposed 50m budget needs bounded labels. All illustrative, not measured.

| Model | Assumptions and result |
|---|---|
| Review capacity | 10 reviews/week, 12 arrivals, backlog 18 → 26 after 4 weeks |
| Approval lead time | Stable system 12 in-flight / 6 completed per week = 2 weeks mean (Little's law); unstable queue cannot use steady-state estimate |
| Evidence cost | 22 packages × 0.5h × S$100/h = S$1100 per review cycle |
| Target lock | 20 min/target → 3 changes/h; 6 arrivals/h → +3/h backlog with one target |
| Pipeline | 100 min serial vs 94 min parallel candidate; do not parallelize conflicting writes |
| Canary | 5% ×1200 ×600 =36000 requests; zero observed failures gives approximate 3/n upper bound 0.0083% under independent representative trials; not financial proof |
| Change failure | 4/40=10%; rework 3/40=7.5%; deployments 40/30=1.33/day |
| Recovery | Illustrative failed deployment recovery median 32.5 min; distinguish from regional RTO |
| Cost of delay | S$200/day × 9 days = S$1800 hypothetical lost value |
| Risk-adjusted cost | S$18000 migration + S$1200 overlap + 0.1×S$20000 loss = S$21200; not calibrated risk |

Progressive delivery: blue-green duplicates capacity, rolling needs mixed-version compatibility, canary needs representative workload and abort criteria, feature flags need independent scope and expiry. Shadow traffic must not generate financial effects. Parallel run must not create dual writers. Monitor errors, saturation, backlog, latency and independent financial invariants. Stop on unexplained discrepancy, missing evidence or authority uncertainty. Release throughput optimization must not bypass mandatory controls.

## 08 — Best practices and anti-patterns

Use versioned review decisions, explicit delegation, independent custody, immutable artifacts, short-lived credentials, bounded target locks, explicit migration compatibility, and independent reconciliation. Separate approval to experiment from approval to deploy. Reopen reviews on changes to digest, target, dependency, assumptions, policy, evidence or authority. Avoid checkbox approval, self-approval, stale screenshots, mutable tags, broad service principals, indefinite exceptions, dual IaC ownership, automatic writer activation, blind restore, and treating passing policy or vendor certification as financial assurance. Record dissent and rejected alternatives. Maintain emergency containment runbooks and rehearse them without real customer data.

## 09 — Testing and validation

E command executed in /mnt/data:

```bash
python validate-release-governance.py architecture-review-catalog.json release-governance-catalog.json release-decision-register.json
```

E output: Structural diagnostics: []; Graph preserved exactly: 826 581; Gate order RG-001 through RG-012 (one valid topological ordering); Negative fixtures: 15; Arithmetic/digest assertions: 6; release BLOCKED.

Initial validation found ARISK-001–022 absent from graph nodes. Original risk records added as supplemental collection; original graph unchanged. The validator checks selected references, gate cycles, missing owners, evidence declarations, failed controls, unsupported exceptions, digest syntax, self-approval, expiry, scope, migration/lease flags and unsupported authorization/acceptance. It rejects every non-null approval because trusted verification is absent. Fixed clock 2026-12-25. SHA-256 known vector only. No actual evidence freshness verification, signature validation, delegated authority verification, real artifact or runtime checks. No C#/SQL/Rego execution, cloud deployment or Mermaid rendering. Source fingerprints cover 32 files; inspection targeted (headings, JSON structure, selected Guide 13 and assurance records), not exhaustive semantic review. Standards and fitness mappings remain empty in review records pending owners; risk references supplemental. All 12 requests conservatively require all gates and evidence; not a fully implemented proportional classifier. Original detailed ADR register remains 35 records; derived IDs do not establish complete decision content.


### Integrated laboratories (planned, not executed)

| Lab | Exercise | Expected evidence |
|---|---|---|
| RGL-01 | Scope and classification: simulate missing and valid candidate inputs in isolated fixture | Scoped classification record; negative and positive transcripts, independent review |
| RGL-02 | Architecture and impact review: simulate missing and valid candidate inputs in isolated fixture | AREV-014, AREV-022; negative and positive transcripts, independent review |
| RGL-03 | Financial design and security: simulate missing and valid candidate inputs in isolated fixture | AREV-001, AREV-002, AREV-003, AREV-004, AREV-005, AREV-006, AREV-007, AREV-009, AREV-010, AREV-011; negative and positive transcripts, independent review |
| RGL-04 | Data and integration: simulate missing and valid candidate inputs in isolated fixture | AREV-008, AREV-013, AREV-014; negative and positive transcripts, independent review |
| RGL-05 | Capacity and recovery: simulate missing and valid candidate inputs in isolated fixture | AREV-015, AREV-016, AREV-017, AREV-018; negative and positive transcripts, independent review |
| RGL-06 | Supply chain and lifecycle: simulate missing and valid candidate inputs in isolated fixture | AREV-019, AREV-021; negative and positive transcripts, independent review |
| RGL-07 | Independent evidence and risk review: simulate missing and valid candidate inputs in isolated fixture | AREV-012, AREV-020, AREV-022; negative and positive transcripts, independent review |
| RGL-08 | Deployment authorization: simulate missing and valid candidate inputs in isolated fixture | AREV-019, AREV-020; negative and positive transcripts, independent review |
| RGL-09 | Target lease and migration preflight: simulate missing and valid candidate inputs in isolated fixture | AREV-015, AREV-020; negative and positive transcripts, independent review |
| RGL-10 | Progressive deployment: simulate missing and valid candidate inputs in isolated fixture | AREV-015, AREV-016; negative and positive transcripts, independent review |
| RGL-11 | Post-deployment reconciliation: simulate missing and valid candidate inputs in isolated fixture | AREV-005, AREV-008, AREV-009; negative and positive transcripts, independent review |
| RGL-12 | Independent production acceptance: simulate missing and valid candidate inputs in isolated fixture | AREV-001, AREV-002, AREV-003, AREV-004, AREV-005, AREV-006, AREV-007, AREV-008, AREV-009, AREV-010, AREV-011, AREV-012, AREV-013, AREV-014, AREV-015, AREV-016, AREV-017, AREV-018, AREV-019, AREV-020, AREV-021, AREV-022; negative and positive transcripts, independent review |

## 10 — Production readiness checklist

- [ ] RG-001 Scope and classification: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-002 Architecture and impact review: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-003 Financial design and security: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-004 Data and integration: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-005 Capacity and recovery: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-006 Supply chain and lifecycle: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-007 Independent evidence and risk review: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-008 Deployment authorization: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-009 Target lease and migration preflight: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-010 Progressive deployment: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-011 Post-deployment reconciliation: Verified evidence and mandatory controls; no unsupported exception.
- [ ] RG-012 Independent production acceptance: Verified evidence and mandatory controls; no unsupported exception.

All gates blocked. No independent approval, actual inventory, verified compatibility, signed evidence or recovery drill. Preserve D01–D16, GAP-A01–A13 and all inherited CRQs. Source graph and catalogs are immutable inputs; proposed mappings require review.

## 11 — Architecture Decision Record

ADR-ARCH-014 — Federated architecture review and independent evidence-bound release governance. Status: PROPOSED. Context: accumulated architecture artifacts have incomplete semantic mappings and missing runtime assurance. Options: centralized approval of every change (queue bottleneck); decentralized self-approval (unacceptable separation of duties); federated risk-proportionate review with independent scoped release authorization and production acceptance (preferred). Consequences: repeatable decisions, explicit authority and evidence custody, additional review cost, required trusted verification and operational ownership. Review triggers: material financial/security change, new supplier, changed authority, stale evidence, regulatory change or review bottleneck. No supersession. CRQ-14-01 reconcile missing graph risk references, detailed ADRs, standards/fitness mappings and accountable ownership; CRQ-14-02 implement trusted approval/evidence verification, target lease enforcement and execute independent release/reconciliation drills. Both open.

## 12 — Official references and further reading

Reference pointers, not freshly verified in this turn:

- Microsoft Azure Well-Architected Framework: https://learn.microsoft.com/azure/well-architected/
- Azure deployment what-if: https://learn.microsoft.com/azure/azure-resource-manager/templates/deploy-what-if
- Terraform plan: https://developer.hashicorp.com/terraform/cli/commands/plan
- Terraform state locking: https://developer.hashicorp.com/terraform/language/state/locking
- GitHub deployment environments: https://docs.github.com/actions/deployment/targeting-different-environments/using-environments-for-deployment
- Azure DevOps approvals and checks: https://learn.microsoft.com/azure/devops/pipelines/process/approvals
- SLSA provenance: https://slsa.dev/
- OPA policy language: https://www.openpolicyagent.org/docs/policy-language
- NIST SSDF: https://csrc.nist.gov/pubs/sp/800/218/final
- NIST control assessment: https://csrc.nist.gov/pubs/sp/800/53/a/r5/final
- OpenTelemetry: https://opentelemetry.io/docs/
- JSON Schema: https://json-schema.org/

Next: Guide 15 — Enterprise Architecture Reference Guide. Consolidate business, application, data and technology views, reconcile missing detailed ADRs and mappings through versioned proposals, integrate the review and release model, and preserve all open acceptance blockers. No knowledge assessment.
