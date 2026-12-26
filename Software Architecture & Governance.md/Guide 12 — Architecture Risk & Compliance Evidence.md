# Guide 12 — Architecture Risk & Compliance Evidence

Phase 07 · M3 · ADR-ARCH-012 · 2026-12-25 · Proposed engineering baseline

**Evidence vocabulary:** V-DOC = observed source text; V-REF = selected official reference checked; P = proposal; I = illustrative model; S = structural check; E = executed local check; U = unknown; A = independently approved. No A claims are made. Synthetic Singapore banking cell; no customer data. This guide supplements rather than supersedes Guides 01–11.

## 01 — Core principles and mental models

Risk is uncertainty affecting objectives, not merely a vulnerability. A risk scenario names an asset, threat or failure, initiating conditions, consequences, affected business objectives and accountable owner. Inherent risk excludes specified treatments; residual risk is the exposure after treatments, not an automatically reduced score. Risk appetite describes the broad exposure an organization is willing to pursue or retain; tolerance is an operational boundary. Neither is a permission to violate mandatory constraints. Acceptance is a scoped decision by delegated authority, not a developer marking a ticket done.

Identify risks from quality scenarios, threat models, dependency graphs, supplier notices, incidents, data lineage, architecture changes and failed fitness functions. Analyze frequency and consequence separately, evaluate against approved tolerance, select avoidance, reduction, transfer or retention, implement controls, monitor and revisit on change. Transfer through insurance or contract does not transfer accountability for financial integrity. Aggregate risks by common cause and exposure, not by adding ordinal scores. A shared identity provider, DNS path, key store or deployment pipeline can defeat apparently independent recovery paths. Technical debt is a future cost and uncertainty source; not every debt is a security defect. Supplier lifecycle risk includes support expiry, contractual restrictions, unavailable capacity and untested export.

```mermaid
flowchart LR
 I[Identify] --> A[Analyze] --> V[Evaluate] --> T[Treat] --> M[Monitor]
 M --> I
 T --> E[Collect evidence] --> R[Independent review] --> M
```

Qualitative assessment uses anchored scales: likelihood rare/possible/likely, impact minor/material/severe/critical, with documented horizon and uncertainty. Unknown is not rare. Quantitative assessment uses frequency per year and loss per event; FAIR separates loss event frequency and loss magnitude, including primary and secondary loss. Estimate distributions from credible data, record ranges and dependencies, report percentiles rather than pretending a point estimate is precise. Scenario analysis tests alternate assumptions; sensitivity varies inputs; bow-tie links causes, preventive barriers, top event, mitigations and consequences. FMEA records failure mode, effect, cause, detection, severity and treatment; ordinal risk priority numbers are prioritization aids, not probabilities.

## 02 — Architecture and internal mechanisms

The proposed modular financial core retains SQL as exclusive posting authority. BFF, relay, settlement, independent reconciliation and evidence custody have separate identities and duties. Redis is derived; Service Bus transports obligations; neither authorizes posting. SQL transactions validate tenant, current grants, distinct maker/checker and revision-bound single-use proof, epoch, idempotency and funds before atomic journal, balance, audit and outbox writes. A provider timeout remains pending until independent evidence resolves the outcome. A copied epoch row alone cannot fence two writable databases.

```mermaid
flowchart LR
 B[BFF] --> C[Payment core] --> S[(SQL financial authority)]
 C --> R[(Derived Redis)]
 S --> O[Outbox relay] --> Q[Service Bus] --> P[Settlement]
 P --> X[External provider]
 S --> N[Independent reconciliation]
 X --> N --> E[Protected evidence custody]
 F[External exclusive fence] --> S
```

Control objective states the desired outcome; requirement states enforceable behavior. Preventive controls block a bad action, detective controls expose it, corrective controls contain or repair, compensating controls address a specific permitted deviation. Manual controls need sampled operating evidence; automated controls need configuration, positive and negative tests and monitoring. Design effectiveness asks whether the mechanism could meet the objective; operating effectiveness asks whether it actually did over the specified population and period. Independence requires separate authority and access, not just a different username.

Assurance cases decompose a claim into arguments, context, assumptions and evidence. GSN represents goals, strategies, contexts, assumptions and solutions; the following is a simplified graph, not a formally validated GSN model. Defeaters (counterexamples, missing coverage, stale evidence) remain explicit.

```mermaid
flowchart TD
 G[Goal: authorized financial effects only] --> S[Strategy: authority and invariant decomposition]
 S --> G1[Current grant and maker checker]
 S --> G2[Atomic journal and durable idempotency]
 S --> G3[Exclusive writer and reconciliation]
 G1 --> E1[Race and denial transcripts]
 G2 --> E2[Crash and duplicate tests]
 G3 --> E3[Partition drill and independent receipts]
```

Evidence architecture: producer emits raw results and manifest; verifier checks digest, signature, trusted identity, timestamp, environment, scope, expected population and test definition; custodian stores protected artifacts and access logs; independent authority binds approval to artifact, policy, scope and expiry. Revocation or change invalidates dependent acceptance. A hash proves byte identity only. A signature proves possession of a signing key only under a trusted verification policy. A timestamp asserted by a producer is not a trusted timestamp. Immutable storage does not prove completeness or truth.

```mermaid
flowchart LR
 T[Test runner] --> M[Manifest and artifact digest]
 M --> V[Independent verifier]
 V --> C[Protected custody]
 C --> A[Scoped acceptance]
 R[Revocation and change events] --> A
```

## 03 — Capability comparison matrices

| Activity | Question | Evidence | Does not establish |
|---|---|---|---|
| Architecture risk assessment | What threatens objectives? | Scenarios and treatment plan | Implemented controls |
| Security risk assessment | What threatens confidentiality, integrity, availability? | Threat model and exposure | All business risks |
| Conformance | Does implementation follow specified design? | Dependency and policy checks | Correctness of design |
| Control effectiveness | Does control meet objective in scope? | Design and operating tests | Unrelated controls |
| Regulatory applicability | Which obligations apply? | Legal entity, activity, jurisdiction analysis | Compliance |
| Regulatory compliance | Are applicable obligations met? | Reviewed obligation evidence | Universal certification |
| Audit readiness | Is evidence accessible and complete for audit? | Population and custody checks | Auditor opinion |
| Certification | Has authorized body assessed specified scope? | Valid certificate and scope | Every workload |
| Independent assurance | Is claim supported by independent evaluation? | Reviewed case and defeaters | Automatic release |
| Production acceptance | Is exact release authorized? | Bound approval, operational readiness | Future changes |

| Framework | Candidate use | Applicability boundary |
|---|---|---|
| ISO 31000 | Risk principles and process | Guidance, not certification claim |
| ISO/IEC 27001 / 27002 | ISMS requirements / control guidance | Scope and statement of applicability needed |
| NIST CSF 2.0 | Govern, identify, protect, detect, respond, recover | Outcome framework |
| NIST RMF | Categorize, select, implement, assess, authorize, monitor with preparation | Tailor to organization |
| SP 800-53 / 53A | Control catalog / assessment procedures | Select exact revision and tailoring |
| COBIT | Governance and management objectives | Enterprise scope |
| SOC 2 | Trust services criteria and attestation | Report scope and period |
| PCI DSS | Cardholder data environment | Determine actual card data flows |
| MAS TRM | Financial institution technology risk guidance | Legal/compliance owner determines applicable notices and obligations |
| Singapore PDPA | Personal data obligations | Determine processing, exceptions, transfer and retention duties |

V-REF: NIST SP 800-53A Rev.5 final January 2022, with August 2025 minor update, provides tailored assessment procedures aligned to SP 800-53. NIST announced release 5.2.0 of both publications on 27 August 2025. MAS official site identifies TRM guidelines dated 18 January 2021; the retrieved notice 1114 is marked cancelled, so do not treat it as a current binding notice. Other framework mappings are proposed, not legal conclusions.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Change or risk] --> B{Mandatory invariant threatened?}
 B -- Yes --> C[Block and remediate]
 B -- No --> D{Applicable scope and authority known?}
 D -- No --> E[Resolve unknowns]
 D -- Yes --> F{Evidence sufficient and current?}
 F -- No --> G[Collect or repeat tests]
 F -- Yes --> H{Independent acceptance valid?}
 H -- No --> G
 H -- Yes --> I[Scoped release with monitoring]
```

Risk matrix example (P): severe impact plus possible likelihood warrants high-priority treatment; critical financial invariant failure blocks regardless of likelihood. Low impact and rare likelihood may be eligible for delegated acceptance only after scope and evidence are established. Do not multiply arbitrary ordinal scales and call the result expected loss. Evidence sufficiency requires relevance to claim, reliable collection, completeness against independent expected population, integrity, freshness, provenance and independence. Any unknown mandatory dimension blocks. A passing unit test, signed artifact, successful deployment, Azure Policy result or vendor certificate proves only its bounded proposition.

## 05 — Practical implementation examples and integrated laboratories

All excerpts are authored, not compiled or deployed. Use synthetic data, isolated infrastructure and an explicit abort condition. The 22 cases below double as lab specifications: prepare baseline and positive control, inject the specified fault, collect complete expected and actual results, independently review, restore isolated environment. Never run partition or destructive tests against production without authorized drill controls.

### ASSUR-001 — Exclusive SQL financial authority

Risk ARISK-001; owner DBA; status OPEN / NOT_EXECUTED. Claim: Exclusive SQL financial authority holds within approved scope. Requirements: CON-01, FR-03. Components: CMP-03. Controls: CT-012, CT-026; original tests: TS-012, TS-026, RT-CON-01, RT-FR-03; original evidence: EV-012, EV-026.

**Laboratory:** Attempt direct DML using every runtime principal; compare journal and balance effects. Collect AREV-001: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-002 — Transaction-local authorization

Risk ARISK-002; owner Payments; status OPEN / NOT_EXECUTED. Claim: Transaction-local authorization holds within approved scope. Requirements: FR-02, QR-09. Components: CMP-03. Controls: CT-002, CT-024; original tests: TS-002, TS-024, RT-FR-02, RT-QR-09; original evidence: EV-002, EV-024.

**Laboratory:** Race grant revocation against posting at the serialization boundary; stale cache cannot authorize. Collect AREV-002: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-003 — Tenant isolation

Risk ARISK-003; owner Security; status OPEN / NOT_EXECUTED. Claim: Tenant isolation holds within approved scope. Requirements: QR-10, DATA-01. Components: CMP-01, CMP-03. Controls: CT-003; original tests: TS-003, RT-QR-10, RT-DATA-01; original evidence: EV-003.

**Laboratory:** Use two tenants with identical local IDs; test read and write paths and composite foreign keys. Collect AREV-003: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-004 — Maker-checker authorization

Risk ARISK-004; owner Financial control; status OPEN / NOT_EXECUTED. Claim: Maker-checker authorization holds within approved scope. Requirements: FR-02, QR-11. Components: CMP-03. Controls: CT-004; original tests: TS-004, RT-FR-02, RT-QR-11; original evidence: EV-004.

**Laboratory:** Attempt self approval, stale revision, reused proof and concurrent consumption. Collect AREV-004: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-005 — Immutable journal and atomic posting

Risk ARISK-005; owner Financial control; status OPEN / NOT_EXECUTED. Claim: Immutable journal and atomic posting holds within approved scope. Requirements: FR-03, FR-07, QR-13. Components: CMP-03. Controls: CT-012, CT-017, CT-026; original tests: TS-012, TS-017, TS-026, RT-FR-03, RT-FR-07, RT-QR-13; original evidence: EV-012, EV-017, EV-026.

**Laboratory:** Inject audit/outbox failure; assert rollback, zero sum per currency and no overdraft; reversal is a new journal. Collect AREV-005: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-006 — Durable idempotency

Risk ARISK-006; owner Payments; status OPEN / NOT_EXECUTED. Claim: Durable idempotency holds within approved scope. Requirements: FR-04, QR-12. Components: CMP-02, CMP-03. Controls: CT-022; original tests: TS-022, RT-FR-04, RT-QR-12; original evidence: EV-022.

**Laboratory:** Race same key and hash, then changed hash; simulate lost commit response and query durable receipt. Collect AREV-006: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-007 — Transactional outbox and inbox

Risk ARISK-007; owner Integration; status OPEN / NOT_EXECUTED. Claim: Transactional outbox and inbox holds within approved scope. Requirements: FR-05, IF-02. Components: CMP-03, CMP-05, CMP-06, CMP-07. Controls: CT-023; original tests: TS-023, RT-FR-05, RT-IF-02; original evidence: EV-023.

**Laboratory:** Crash after broker acceptance before lease acknowledgement; duplicate delivery must yield one effect. Collect AREV-007: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-008 — Independent settlement reconciliation

Risk ARISK-008; owner Financial control; status OPEN / NOT_EXECUTED. Claim: Independent settlement reconciliation holds within approved scope. Requirements: FR-06, QR-25, BR-01. Components: CMP-07, CMP-08, CMP-09. Controls: CT-027; original tests: TS-027, RT-FR-06, RT-QR-25, RT-BR-01; original evidence: EV-027.

**Laboratory:** Simulate provider timeout after acceptance; compare independent provider and ledger receipts, preserve pending state. Collect AREV-008: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-009 — Exclusive regional writer fencing

Risk ARISK-009; owner Recovery; status OPEN / NOT_EXECUTED. Claim: Exclusive regional writer fencing holds within approved scope. Requirements: FR-08, QR-14. Components: CMP-03, CMP-11. Controls: CT-025; original tests: TS-025, RT-FR-08, RT-QR-14; original evidence: EV-025.

**Laboratory:** Partition old primary, establish external exclusion before new epoch, attempt old writer commits. Collect AREV-009: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-010 — Private connectivity and workload identity

Risk ARISK-010; owner Platform; status OPEN / NOT_EXECUTED. Claim: Private connectivity and workload identity holds within approved scope. Requirements: CON-02, QR-27. Components: CMP-01, CMP-02, CMP-10. Controls: CT-008, CT-011, CT-013; original tests: TS-008, TS-011, TS-013, RT-CON-02, RT-QR-27; original evidence: EV-008, EV-011, EV-013.

**Laboratory:** Probe denied routes and identities plus positive controls from each actual workload. Collect AREV-010: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-011 — Encryption and key recovery

Risk ARISK-011; owner Crypto; status OPEN / NOT_EXECUTED. Claim: Encryption and key recovery holds within approved scope. Requirements: DATA-03, QR-32. Components: CMP-03, CMP-09, CMP-11. Controls: CT-009, CT-010; original tests: TS-009, TS-010, RT-DATA-03, RT-QR-32; original evidence: EV-009, EV-010.

**Laboratory:** Restore old encrypted backup with approved historical key; deny wrong identity and AAD. Collect AREV-011: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-012 — Independent evidence custody

Risk ARISK-012; owner Audit; status OPEN / NOT_EXECUTED. Claim: Independent evidence custody holds within approved scope. Requirements: CON-04, QR-21. Components: CMP-09, CMP-10. Controls: CT-017, CT-020; original tests: TS-017, TS-020, RT-CON-04, RT-QR-21; original evidence: EV-017, EV-020.

**Laboratory:** Reconcile expected evidence population; attempt deletion by producer; verify independent access and retention. Collect AREV-012: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-013 — Data lineage and privacy lifecycle

Risk ARISK-013; owner Privacy; status OPEN / NOT_EXECUTED. Claim: Data lineage and privacy lifecycle holds within approved scope. Requirements: DATA-02, QR-24. Components: CMP-04, CMP-08, CMP-09, CMP-11. Controls: CT-016, CT-017; original tests: TS-016, TS-017, RT-DATA-02, RT-QR-24; original evidence: EV-016, EV-017.

**Laboratory:** Restore quarantined backup; replay deletion and hold receipts before access; trace sampled journal to report. Collect AREV-013: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-014 — Integration contract compatibility

Risk ARISK-014; owner Integration; status OPEN / NOT_EXECUTED. Claim: Integration contract compatibility holds within approved scope. Requirements: IF-01, IF-02, IF-03, QR-16. Components: CMP-02, CMP-05, CMP-06, CMP-07. Controls: CT-007, CT-023; original tests: TS-007, TS-023, RT-IF-01, RT-IF-02, RT-IF-03, RT-QR-16; original evidence: EV-007, EV-023.

**Laboratory:** Replay old and new messages against supported consumers; compare semantic outcomes. Collect AREV-014: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-015 — SQL connection capacity and zone resilience

Risk ARISK-015; owner SRE; status OPEN / NOT_EXECUTED. Claim: SQL connection capacity and zone resilience holds within approved scope. Requirements: OPS-04, QR-03, QR-05. Components: CMP-02, CMP-03. Controls: CT-030; original tests: TS-030, RT-OPS-04, RT-QR-03, RT-QR-05; original evidence: EV-030.

**Laboratory:** Stress rollout with zone loss, measure actual pool occupancy and admission outcomes. Collect AREV-015: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-016 — Cache-loss fallback and queue recovery

Risk ARISK-016; owner SRE; status OPEN / NOT_EXECUTED. Claim: Cache-loss fallback and queue recovery holds within approved scope. Requirements: QR-04, QR-06. Components: CMP-04, CMP-05, CMP-06, CMP-07. Controls: CT-024, CT-030; original tests: TS-024, TS-030, RT-QR-04, RT-QR-06; original evidence: EV-024, EV-030.

**Laboratory:** Disable cache, cap SQL fallback, inject backlog and measure unique completion and startup delay. Collect AREV-016: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-017 — Regional recovery and approved RTO/RPO

Risk ARISK-017; owner Recovery; status OPEN / NOT_EXECUTED. Claim: Regional recovery and approved RTO/RPO holds within approved scope. Requirements: QR-07, QR-08, FR-08. Components: CMP-03, CMP-08, CMP-11. Controls: CT-025, CT-027; original tests: TS-025, TS-027, RT-QR-07, RT-QR-08, RT-FR-08; original evidence: EV-025, EV-027.

**Laboratory:** Measure recovery critical path and last durable acknowledged instruction; reconcile before reopening. Collect AREV-017: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-018 — Telemetry privacy and cardinality

Risk ARISK-018; owner SOC; status OPEN / NOT_EXECUTED. Claim: Telemetry privacy and cardinality holds within approved scope. Requirements: QR-20, QR-28. Components: CMP-12. Controls: CT-018, CT-028; original tests: TS-018, TS-028, RT-QR-20, RT-QR-28; original evidence: EV-018, EV-028.

**Laboratory:** Inject synthetic sensitive markers, reject unbounded labels, verify detection and missing-signal alert. Collect AREV-018: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-019 — Software supply chain and artifact integrity

Risk ARISK-019; owner Supply chain; status OPEN / NOT_EXECUTED. Claim: Software supply chain and artifact integrity holds within approved scope. Requirements: QR-18, OPS-01. Components: CMP-10. Controls: CT-014, CT-029; original tests: TS-014, TS-029, RT-QR-18, RT-OPS-01; original evidence: EV-014, EV-029.

**Laboratory:** Tamper with artifact and provenance; verify trusted signer and exact digest before promotion. Collect AREV-019: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-020 — Infrastructure ownership and release governance

Risk ARISK-020; owner Platform; status OPEN / NOT_EXECUTED. Claim: Infrastructure ownership and release governance holds within approved scope. Requirements: CON-03, OPS-01, QR-30. Components: CMP-10. Controls: CT-020, CT-021; original tests: TS-020, TS-021, RT-CON-03, RT-OPS-01, RT-QR-30; original evidence: EV-020, EV-021.

**Laboratory:** Reject concurrent IaC ownership and stale scope-bound approval; exercise target lease separately from writer fence. Collect AREV-020: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-021 — Technology lifecycle and supplier exit

Risk ARISK-021; owner Architecture; status OPEN / NOT_EXECUTED. Claim: Technology lifecycle and supplier exit holds within approved scope. Requirements: QR-29, OPS-03. Components: CMP-03, CMP-07, CMP-10. Controls: CT-029; original tests: TS-029, RT-QR-29, RT-OPS-03; original evidence: EV-029.

**Laboratory:** Inventory exact versions and entitlements; restore export to replacement and reconcile obligations. Collect AREV-021: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### ASSUR-022 — Standards exceptions and residual risk acceptance

Risk ARISK-022; owner Risk; status OPEN / NOT_EXECUTED. Claim: Standards exceptions and residual risk acceptance holds within approved scope. Requirements: BR-03, QR-30. Components: CMP-10. Controls: CT-021; original tests: TS-021, RT-BR-03, RT-QR-30; original evidence: EV-021.

**Laboratory:** Reject prohibited deviation, self approval, expired exception and mismatched artifact. Collect AREV-022: Complete scoped transcript, expected/actual results, failures and independent review. Fail closed if expected records are missing or if any forbidden effect occurs. Independent reviewer must inspect raw evidence and counterexamples; 30-day freshness is a proposed upper bound, invalidated earlier by relevant change. Retention remains unresolved.

### Evidence manifest and verification contract

```json
{"schemaVersion":1,"claim":"ASSUR-006","artifactDigest":null,"testDefinitionDigest":null,"environment":"isolated test","scope":"synthetic banking cell","producer":null,"verifier":null,"collectedAt":null,"expectedPopulation":null,"observedPopulation":null,"result":"NOT_EXECUTED","signature":null,"approval":null}
```

JSON Schema excerpt (draft 2020-12):
```json
{"type":"object","required":["claim","artifactDigest","environment","scope","result"],"properties":{"artifactDigest":{"type":["string","null"],"pattern":"^[a-f0-9]{64}$"},"result":{"enum":["NOT_EXECUTED","PASS","FAIL","UNKNOWN"]}}}
```

Schema validation is syntax only. For actual evidence require non-null digests and compare to independently retrieved bytes. Example Python:
```python
from hashlib import sha256
from hmac import compare_digest
from pathlib import Path
def verify_bytes(path, expected):
    return compare_digest(sha256(Path(path).read_bytes()).hexdigest(), expected)
```

Signed attestation example (requires configured trust root, pinned tool and verified issuer/subject; not executed):
```sh
cosign verify-attestation --type slsaprovenance \
  --certificate-identity "$EXPECTED_WORKFLOW_IDENTITY" \
  --certificate-oidc-issuer https://token.actions.githubusercontent.com \
  "$IMAGE_AT_DIGEST"
```

Then parse the verified statement, verify subject digest, predicate type, build inputs, expected workflow and policy version, check revocation and trusted time. A build attestation is not an independent financial test approval. Store raw results and signed review separately in Azure Blob Storage with independently governed retention and access. Key Vault protects keys; verify historical recovery and separation. Purview supports catalog and lineage discovery, not proof of complete financial lineage.

C# 14/.NET 10 xUnit excerpt for a fixture with real SQL via Testcontainers (fixture implementation required):
```csharp
[Fact]
public async Task DuplicateRequestsHaveOneFinancialEffect()
{
    var intent = await fixture.CreateApprovedIntentAsync();
    await Task.WhenAll(Enumerable.Range(0, 20)
        .Select(_ => fixture.PostAsync(intent)));
    Assert.Equal(1, await fixture.CountJournalsAsync(intent.Id));
    Assert.Equal(0L, await fixture.SumJournalMinorUnitsAsync(intent.Id));
}
```

Use ASP.NET Core authentication to map issuer/subject to internal actor; EF Core or SqlClient invokes scoped SQL procedure. Do not trust cached roles for posting. NetArchTest/ArchUnitNET checks compiled module dependencies, not SQL grants. Testcontainers SQL tests cannot establish Azure SQL MI regional recovery. Run k6 end-to-end tests with bounded admission and independent reconciliation; BenchmarkDotNet isolates CPU behavior only. Azure Container Apps and conditional AKS need separate observed identity, network and rollout evidence. Bicep/Terraform plans require single ownership, exact artifact and target lease. GitHub Actions/Azure DevOps collect provenance but independent reviewers authorize promotion.

OPA/Rego example (not executed):
```rego
package release
import rego.v1
default allow := false
allow if {
  input.trusted_verifier_result == "PASS"
  input.artifact_digest == input.approval.artifact_digest
  input.scope == input.approval.scope
  input.producer != input.approval.approver
  input.mandatory_failures == 0
  input.missing_evidence == 0
  input.approval.expiry_ns > time.now_ns()
}
```

The trusted verifier result must come from an authenticated external decision, never caller-supplied JSON. Add authority, revocation, policy version, target and environment checks before deployment.

## 06 — Enterprise banking scenarios

### Bow-tie: duplicate or unauthorized financial effect
```mermaid
flowchart LR
 A[Lost commit response] --> P[Durable idempotency]
 B[Stale grant] --> Q[Transactional grant check]
 P --> T[Potential invalid financial effect]
 Q --> T
 T --> D[Independent reconciliation] --> C[Contain and investigate]
 T --> E[Freeze and approved reversal] --> F[Preserve evidence]
```

The arrows represent barriers in the causal path, not successful passage. For an unknown commit, query durable receipt using original tenant and intent hash. Never issue a fresh key merely because the client timed out. Reconciliation must use independent provider receipts and expected journal population, not only application logs. Corrections are append-only reversals, not journal edits.

### Fault tree: regional recovery fails
```mermaid
flowchart TD
 T[Unsafe or unavailable recovery] --> O[OR]
 O --> A[Former writer not excluded]
 O --> B[Keys or identity unavailable]
 O --> C[Recovery exceeds approved objective]
 O --> D[Reconciliation incomplete]
```

FMEA examples: SQL connection exhaustion causes bounded rejection; detect pool wait and timeout, preserve write admission. Broker outage accumulates durable obligations; detect oldest pending age and compare outbox/inbox. Evidence store outage prevents independent release approval; preserve atomic audit locally and quarantine release, never bypass custody. Shared DNS/identity outage may simultaneously prevent primary and standby access. A recovery drill must measure actual acknowledged instructions, not just replication lag. No approved RTO/RPO is present in inherited material.

## 07 — Performance, security and operations

Inherited illustrative P13–P15 baseline: 1,200 rps peak, 2,000 stress, 30m eligible requests/month and 3m independently reconciled transactions/month; 24/39 balanced replicas, 33/52 overlapping processes. At 4ms CPU/request and 0.325 effective cores/replica, 81.25 rps per replica; after one of three zones fails, 16/26 remain, theoretically 1,300/2,112.5 rps. Placement and dependency capacity unverified. Stress connections = 52×3+140=296; 20% reserve requires 370 validated safe connections; peak 33×3+140=239. Pool limits are not measured capacity. Cache loss: 960 reads/s versus 250 fallback, shed/degrade 710, preserve 240 writes. Queue: 66,000/(350−240)=600s ideal; 60s startup adds 14,400 obligations, total 790.9s. Warm recovery 53min illustrative; isolated restore 157.4min at 100MiB/s; 78s observed-in-model loss window exceeds candidate 60s RPO. Neither is a measured drill. Telemetry stress 468,000 series and 40.4352 billion samples/month under inherited label model; cap labels and separate unsampled financial audit. Monthly cost S$27,807.46768, 36 months plus S$18,000 transition = S$1,019,068.83648; not actual invoice.

New illustrative risk models (I): frequency 0.4/year × S$250,000 conditional mean loss = S$100,000/year. If frequency ranges 0.2–0.8 and magnitude S$100k–500k, corner scenarios S$20k–400k/year; not confidence intervals. With Poisson constant rate 0.4/year, probability of at least one event in 30 days = 1−exp(−0.4×30/365) ≈3.23%; assumption fails for clustered incidents. Treatment costing S$30k/year and reducing frequency by 60% yields S$40k residual expected loss and S$30k net expected benefit; at 20% effectiveness residual S$80k, net benefit −S$10k. No economic result authorizes forbidden effects. Avoid double-counting common consequences and correlated failures.

Independent pair unavailability q² with q=.001 gives .000001; common-mode probability c=.0005 gives c+(1−c)q²=.0005009995, or 21.643 minutes per 30 days. This is a time fraction model, not annual loss frequency. A 99.95% objective permits 21.6 minutes; shared cause alone defeats the target. Switching delay adds exposure.

Evidence economics (I): 22 cases × 2 hours × S$120/hour = S$5,280 review labor per cycle. If 12 new cases/week arrive and independent capacity is 10/week, backlog grows 2/week; starting 18 becomes 26 after four weeks. At 15/week capacity, drain 18 in six weeks assuming steady arrivals. Evidence coverage: 30 controls, 24 mapped, 18 tested, 12 independently supported => 80% mapping, 60% test coverage, 40% evidence coverage against all 30; 12/18 is conditional evidence coverage only. Current actual case evidence is missing for all 22 proposed cases. Freshness depends on changes as well as age; even a one-day-old receipt is stale after relevant artifact replacement. Azure Monitor, OpenTelemetry, Sentinel and Defender for Cloud supply operational signals, not independent financial proof. Missing signals are UNKNOWN.

## 08 — Best practices and anti-patterns

Use stable IDs and versioned mapping proposals; separate claim, evidence requirement, evidence instance and approval. Preserve negative results and independent expected populations. Separate producer, verifier, custodian and risk authority. Review after incident, dependency change, policy change, supplier notice, recovery drill or expiry. Restrict evidence access and avoid raw tokens/PII. Never count a planned test as executed, a mapped control as effective, a signed digest as safe code, or an exception as a permanent standard. Never close a risk because a dashboard is green. Never let statistical confidence substitute for deterministic financial invariants. Never infer regulatory compliance from framework alignment.

## 09 — Testing and validation

Actual command (E): `python validate-architecture-assurance.py architecture-risk-register.json architecture-assurance-evidence-catalog.json`.

Output: `Structural diagnostics: []` and `Negative fixtures: 15; arithmetic/digest assertions: 6; release BLOCKED`.

Negative fixtures: duplicate ID, unknown requirement/control/component, missing owner, invalid impact, unsupported risk acceptance, missing evidence, invalid digest syntax, scope mismatch, self approval, stale timestamp, unsupported effectiveness, compliance and release. Digest assertion uses known SHA-256 of abc, not a signed artifact. Fixed synthetic clock 2026-12-25. Checks selected reference edges, not semantic graph completeness. Validator deliberately rejects approvals and verified evidence because trusted verification is absent. It does not verify signatures, delegated authority, retention, full schema, evidence completeness or actual runtime. No C# compilation, SQL execution, cloud deployment, diagram rendering or independent acceptance performed.

### Original control traceability (V-DOC, unchanged source rows)

| Threat | Scenario | Control | Guide | Test | Evidence | Owner |
|---|---|---|---|---|---|---|

| TH-001 | Unmodeled trust boundary | CT-001: DFD inventory and threat review | 01 | TS-001: All sensitive flows mapped | EV-001: Reviewed model (pending) | Architecture |
| TH-002 | Credential takeover | CT-002: MFA, session policy and current actor mapping | 02 | TS-002: Revoked actor denied | EV-002: Issuer and API logs (pending) | Identity |
| TH-003 | Cross-tenant access | CT-003: Composite keys and resource authorization | 03,08 | TS-003: No unauthorized records or effects | EV-003: SQL and API tests (pending) | Payments |
| TH-004 | Self-approval | CT-004: Current transactional maker-checker | 03 | TS-004: Same actor denied | EV-004: Journal assertions (pending) | Payments |
| TH-005 | Token substitution | CT-005: Issuer/audience/lifetime/profile validation | 04 | TS-005: Wrong profile rejected | EV-005: Issuer test report (pending) | Identity |
| TH-006 | Unsafe browser action | CT-006: BFF anti-CSRF and secure session | 05 | TS-006: Cross-origin action denied | EV-006: Browser test report (pending) | AppSec |
| TH-007 | Malformed input | CT-007: Strict DTO, parameterized SQL and validation | 05 | TS-007: Invalid input has no effect | EV-007: API test results (pending) | AppSec |
| TH-008 | Untrusted outbound call | CT-008: Allowlisted destinations and egress | 05,09 | TS-008: Denied sandbox destinations | EV-008: Network evidence (pending) | Platform |
| TH-009 | Data exposure | CT-009: AEAD and versioned key custody | 06 | TS-009: Wrong AAD and unauthorized key use denied | EV-009: Crypto test report (pending) | Crypto |
| TH-010 | Key loss | CT-010: Rotation and recovery dual control | 06 | TS-010: Old backup decrypts with approved key | EV-010: Restore transcript (pending) | Crypto |
| TH-011 | Static credentials | CT-011: Separate managed/workload identities | 07 | TS-011: Wrong identity denied by target | EV-011: Resource logs (pending) | Platform |
| TH-012 | Privileged data mutation | CT-012: Procedure-only writes, scoped reads | 08 | TS-012: Direct DML denied | EV-012: SQL principal test (pending) | DBA |
| TH-013 | Network lateral movement | CT-013: Private endpoints and segmentation | 09 | TS-013: Forbidden path denied | EV-013: Connectivity matrix (pending) | Network |
| TH-014 | Artifact tampering | CT-014: Signed digest, SBOM, provenance | 10 | TS-014: Modified image rejected | EV-014: Signature verification (pending) | Supply chain |
| TH-015 | Container escape exposure | CT-015: Restricted pod security and admission | 11 | TS-015: Privileged pod denied | EV-015: Admission logs (pending) | Platform |
| TH-016 | Privacy over-retention | CT-016: Purpose and hold-aware lifecycle | 12 | TS-016: All required sink receipts or pending | EV-016: Lifecycle evidence (pending) | Privacy |
| TH-017 | Audit deletion | CT-017: Atomic audit + immutable independent export | 08,13 | TS-017: Posting rollback on audit failure | EV-017: Audit manifest (pending) | Audit owner |
| TH-018 | Detection blind spot | CT-018: Structured events and detection tests | 13 | TS-018: Synthetic event creates expected alert | EV-018: Alert timeline (pending) | SOC |
| TH-019 | Unsafe containment | CT-019: Scoped response and dual approval | 13 | TS-019: Unauthorized freeze/reopen denied | EV-019: Action audit (pending) | SOC |
| TH-020 | Undetected regression | CT-020: Risk-based CI and independent assurance | 14 | TS-020: Critical test set all passes | EV-020: Signed CI manifest (pending) | QA |
| TH-021 | Unapproved risk | CT-021: Versioned control catalog and expiry | 15 | TS-021: Stale exception blocks promotion | EV-021: Release decision (pending) | Risk |
| TH-022 | Duplicate posting | CT-022: Durable idempotency and hash binding | 03,05,08 | TS-022: One journal per approved intent | EV-022: SQL race results (pending) | Payments |
| TH-023 | Lost message | CT-023: Transactional outbox and inbox | 08,13 | TS-023: Crash/redelivery preserves obligation | EV-023: Broker and SQL evidence (pending) | Integration |
| TH-024 | Stale cache authorization | CT-024: Derived Redis only, SQL grants | 03,08 | TS-024: Revocation enforced with stale cache | EV-024: Cache fault test (pending) | Payments |
| TH-025 | Split brain | CT-025: Independent exclusive writer fencing | 09,13,15 | TS-025: Old writer denied after failover | EV-025: Recovery evidence (pending) | Recovery |
| TH-026 | Unbalanced ledger | CT-026: Atomic signed entries and procedure guards | 03,08 | TS-026: Zero sum by journal/currency | EV-026: Independent query (pending) | Financial control |
| TH-027 | Ambiguous settlement | CT-027: Stable provider reference and independent reconciliation | 13,14 | TS-027: Uncertain outcome stays pending | EV-027: Provider simulator log (pending) | Financial control |
| TH-028 | Sensitive telemetry | CT-028: Allowlisted fields and redaction | 12,13 | TS-028: No token or PII in captured telemetry | EV-028: Redaction report (pending) | SOC |
| TH-029 | Supplier compromise | CT-029: Dependency policy and vendor controls | 10,15 | TS-029: Unapproved dependency blocks build | EV-029: SBOM and review (pending) | Procurement |
| TH-030 | Unbounded resource exhaustion | CT-030: Quotas, concurrency limits and backpressure | 05,09,11 | TS-030: Overload bounded; no bypass | EV-030: Load report (pending) | SRE |

### Source reconciliation and open issues

Targeted source inventory and fingerprints below; not exhaustive semantic inspection. Guide 05 detailed decision array contains 35 records, whereas later derived indices extend through ADR-ARCH-011. Preserve original records, do not fabricate missing details. Guide 06 correspondence checks are structural; Guide 09 fitness checks are not runtime results; Guide 10 mappings and exception authority checks are preliminary; Guide 11 observed versions and trusted approval remain unknown. CRQ-12-01 proposes reviewed versioned mapping and decision reconciliation; CRQ-12-02 proposes actual trusted evidence verification and independent case execution. All inherited CRQs, debt and gaps remain open. Catalog mappings are selected proposals, not full coverage; original controls retained verbatim.

| Source | SHA-256 |
|---|---|

| technology-portfolio-lifecycle-decision-guide.md | `5dd459acf34754e4c5c5cbbca2b2920e1e3b7022076071b554d9dba233e69eaa` |
| phase-04-security-engineering-integration-review.md | `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7` |
| phase-05-cloud-infrastructure-engineering-integration-review.md | `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12` |
| domain-context-mapping-decision-guide.md | `f4195ba310c92c6f2e5fcb4c8b90c399977b1405ff26e65988526febe3857f9a` |
| evolutionary-architecture-decision-guide.md | `5c3d6009212606ed4872a9d0840d3b698935ea2202dde9a999a2622cba6c31b5` |
| architecture-documentation-views-decision-guide.md | `18b3e90304abd4985834dfe295e901a7fe8aac283267435cc0e3cb4e3e1c3e25` |
| enterprise-standards-exceptions-decision-guide.md | `43c624c6758f534ed5b272109d15d55ef74c8d7c933d57a76d5a046aa9bfd725` |
| architecture-decision-records-decision-guide.md | `3af793f36e495afee9fd3a22baca433981e2fb89ad0d318a925310a615f63d3d` |
| architecture-evaluation-tradeoff-analysis-decision-guide.md | `8495a149c430225335b25d9a537f3f5a3179ab8bc65de0b65797574897862388` |
| integration-data-governance-decision-guide.md | `e05011dcea0512865c2fc05b7b02c279f6508395e67a4cc450a1879ef1c507df` |
| architecture-styles-system-decomposition-decision-guide.md | `f881321b0cf7c13645ee6c3ad49313639bd3d8b235f2bf592a6a7516e23b16a0` |
| architecture-fundamentals-quality-attributes-decision-guide.md | `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58` |
| requirements-architecture-traceability-decision-guide.md | `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7` |
| requirements-traceability-catalog.json | `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3` |
| architecture-fitness-catalog.json | `dba235927dee17ed9612273f70f42e1d1585fec6e4515a1e9f55c7c7b4b6df8e` |
| technology-lifecycle-modernization-register.json | `421cc01e97051fa58801402ea32d0b48112ef644699bf78ae30f7783db92ee2e` |
| architecture-exception-register.json | `99fb8c7129f1a60ffb690e84a92816dee7b95ca13b3fa67cfcb2b5971498a0bc` |
| enterprise-architecture-standards-catalog.json | `5365dc924648e07c62727d9b7c2c86e454d905636f792f6570f8729a73a99f5a` |
| architecture-decision-register.json | `8c7e63d557e77658996f90cd71a46c4c544057dd6f0355df584812e5e9036339` |
| architecture-decomposition-model.json | `f55f284f5e6958ec920adea8c5c8b825b1e1e2fa23117c6015d739b2910cb3a6` |
| technology-portfolio-catalog.json | `80213b67250754e3bd137b4fe48374d9dd437b53ca62602ad3e223c394fd6fab` |
| architecture-description-model.json | `c6d8b5c2c85538b7f02f3ca0c5b1e5bb7787aaff1dde388ba77e2b2f8af98b25` |
| architecture-evaluation-catalog.json | `b6a775c8de649fc29e558f34bb4d7a1b739f905d187d791a28f8e86a07df8f3b` |
| domain-context-catalog.json | `092bcedcbc3b7c1b45bfff9c961b296bfdf1a304a1139c6ad5456babfe0f3522` |
| integration-data-governance-catalog.json | `9c9659449ac923eb4a0d165ade7fd2abf7445994c2134df3c0df76681b7c5e9f` |
| enterprise-engineering-master-roadmap.md | `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446` |

### Preserved identifier inventory

- requirements: BR-01, BR-02, BR-03, FR-01, FR-02, FR-03, FR-04, FR-05, FR-06, FR-07, FR-08, CON-01, CON-02, CON-03, CON-04, IF-01, IF-02, IF-03, DATA-01, DATA-02, DATA-03, OPS-01, OPS-02, OPS-03, OPS-04, ASM-01, ASM-02, ASM-03, QR-01, QR-02, QR-03, QR-04, QR-05, QR-06, QR-07, QR-08, QR-09, QR-10, QR-11, QR-12, QR-13, QR-14, QR-15, QR-16, QR-17, QR-18, QR-19, QR-20, QR-21, QR-22, QR-23, QR-24, QR-25, QR-26, QR-27, QR-28, QR-29, QR-30, QR-31, QR-32, SEC-001, SEC-002, SEC-003, SEC-004, SEC-005, SEC-006, SEC-007, SEC-008, SEC-009, SEC-010, SEC-011, SEC-012, SEC-013, SEC-014, SEC-015, SEC-016, SEC-017, SEC-018, SEC-019, SEC-020, SEC-021, SEC-022, SEC-023, SEC-024, SEC-025, SEC-026, SEC-027, SEC-028, SEC-029, SEC-030
- components: CMP-01, CMP-02, CMP-03, CMP-04, CMP-05, CMP-06, CMP-07, CMP-08, CMP-09, CMP-10, CMP-11, CMP-12
- contexts: BC-01, BC-02, BC-03, BC-04, BC-05, BC-06, BC-07, BC-08, BC-09, BC-10, BC-11, BC-12, BC-13, BC-14, BC-15, BC-16, BC-17, BC-18
- contracts: IC-01, IC-02, IC-03, IC-04, IC-05, IC-06, IC-07, IC-08, IC-09, IC-10, IC-11, IC-12, IC-13, IC-14, IC-15, IC-16, IC-17, IC-18
- relationships: REL-01, REL-02, REL-03, REL-04, REL-05, REL-06, REL-07, REL-08, REL-09, REL-10, REL-11, REL-12, REL-13, REL-14, REL-15, REL-16, REL-17, REL-18
- controls: CT-001, CT-002, CT-003, CT-004, CT-005, CT-006, CT-007, CT-008, CT-009, CT-010, CT-011, CT-012, CT-013, CT-014, CT-015, CT-016, CT-017, CT-018, CT-019, CT-020, CT-021, CT-022, CT-023, CT-024, CT-025, CT-026, CT-027, CT-028, CT-029, CT-030
- quality_attributes: QA-01, QA-02, QA-03, QA-04, QA-05, QA-06, QA-07, QA-08, QA-09, QA-10, QA-11, QA-12, QA-13, QA-14, QA-15, QA-16, QA-17, QA-18, QA-19, QA-20, QA-21, QA-22, QA-23, QA-24, QA-25, QA-26, QA-27, QA-28, QA-29, QA-30, QA-31, QA-32
- fitness_functions: FF01, FF02, FF03, FF04, FF05, FF06, FF07, FF08, FF09, FF10, FF11, FF12
- tests: RT-BR-01, RT-BR-02, RT-BR-03, RT-FR-01, RT-FR-02, RT-FR-03, RT-FR-04, RT-FR-05, RT-FR-06, RT-FR-07, RT-FR-08, RT-CON-01, RT-CON-02, RT-CON-03, RT-CON-04, RT-IF-01, RT-IF-02, RT-IF-03, RT-DATA-01, RT-DATA-02, RT-DATA-03, RT-OPS-01, RT-OPS-02, RT-OPS-03, RT-OPS-04, RT-ASM-01, RT-ASM-02, RT-ASM-03, RT-QR-01, RT-QR-02, RT-QR-03, RT-QR-04, RT-QR-05, RT-QR-06, RT-QR-07, RT-QR-08, RT-QR-09, RT-QR-10, RT-QR-11, RT-QR-12, RT-QR-13, RT-QR-14, RT-QR-15, RT-QR-16, RT-QR-17, RT-QR-18, RT-QR-19, RT-QR-20, RT-QR-21, RT-QR-22, RT-QR-23, RT-QR-24, RT-QR-25, RT-QR-26, RT-QR-27, RT-QR-28, RT-QR-29, RT-QR-30, RT-QR-31, RT-QR-32, RT-SEC-001, RT-SEC-002, RT-SEC-003, RT-SEC-004, RT-SEC-005, RT-SEC-006, RT-SEC-007, RT-SEC-008, RT-SEC-009, RT-SEC-010, RT-SEC-011, RT-SEC-012, RT-SEC-013, RT-SEC-014, RT-SEC-015, RT-SEC-016, RT-SEC-017, RT-SEC-018, RT-SEC-019, RT-SEC-020, RT-SEC-021, RT-SEC-022, RT-SEC-023, RT-SEC-024, RT-SEC-025, RT-SEC-026, RT-SEC-027, RT-SEC-028, RT-SEC-029, RT-SEC-030
- threats: TH-001, TH-002, TH-003, TH-004, TH-005, TH-006, TH-007, TH-008, TH-009, TH-010, TH-011, TH-012, TH-013, TH-014, TH-015, TH-016, TH-017, TH-018, TH-019, TH-020, TH-021, TH-022, TH-023, TH-024, TH-025, TH-026, TH-027, TH-028, TH-029, TH-030
- security_evidence: EV-001, EV-002, EV-003, EV-004, EV-005, EV-006, EV-007, EV-008, EV-009, EV-010, EV-011, EV-012, EV-013, EV-014, EV-015, EV-016, EV-017, EV-018, EV-019, EV-020, EV-021, EV-022, EV-023, EV-024, EV-025, EV-026, EV-027, EV-028, EV-029, EV-030
- security_tests: TS-001, TS-002, TS-003, TS-004, TS-005, TS-006, TS-007, TS-008, TS-009, TS-010, TS-011, TS-012, TS-013, TS-014, TS-015, TS-016, TS-017, TS-018, TS-019, TS-020, TS-021, TS-022, TS-023, TS-024, TS-025, TS-026, TS-027, TS-028, TS-029, TS-030, TS-031, TS-032, TS-033, TS-034, TS-035, TS-036, TS-037, TS-038, TS-039, TS-040, TS-041, TS-042, TS-043, TS-044, TS-045, TS-046, TS-047, TS-048, TS-049, TS-050
- debt: D01, D02, D03, D04, D05, D06, D07, D08, D09, D10, D11, D12, D13, D14, D15, D16
- gaps: GAP-A01, GAP-A02, GAP-A03, GAP-A04, GAP-A05, GAP-A06, GAP-A07, GAP-A08, GAP-A09, GAP-A10, GAP-A11, GAP-A12, GAP-A13
- adrs: ADR-ARCH-001, ADR-ARCH-002, ADR-ARCH-003, ADR-ARCH-004, ADR-ARCH-005, ADR-ARCH-006, ADR-ARCH-007, ADR-ARCH-008, ADR-ARCH-009, ADR-ARCH-010, ADR-ARCH-011, ADR-CLOUD-001, ADR-CLOUD-002, ADR-CLOUD-003, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-006, ADR-CLOUD-007, ADR-CLOUD-008, ADR-CLOUD-009, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-012, ADR-CLOUD-013, ADR-CLOUD-014, ADR-CLOUD-015, ADR-SEC-001, ADR-SEC-002, ADR-SEC-003, ADR-SEC-004, ADR-SEC-005, ADR-SEC-006, ADR-SEC-007, ADR-SEC-008, ADR-SEC-009, ADR-SEC-010, ADR-SEC-011, ADR-SEC-012, ADR-SEC-013, ADR-SEC-014, ADR-SEC-015, ADR-ARCH-012
- views: VIEW-01, VIEW-02, VIEW-03, VIEW-04, VIEW-05, VIEW-06, VIEW-07, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-12, VIEW-13, VIEW-14, VIEW-15, VIEW-16, VIEW-17, VIEW-18, VIEW-19, VIEW-20
- viewpoints: VP-01, VP-02, VP-03, VP-04, VP-05, VP-06, VP-07, VP-08, VP-09, VP-10, VP-11, VP-12, VP-13, VP-14, VP-15, VP-16, VP-17, VP-18, VP-19, VP-20
- checks: FFC-01, FFC-02, FFC-03, FFC-04, FFC-05, FFC-06, FFC-07, FFC-08, FFC-09, FFC-10, FFC-11, FFC-12, FFC-13, FFC-14, FFC-15, FFC-16, FFC-17, FFC-18, FFC-19, FFC-20, FFC-21, FFC-22
- assets: DA-01, DA-02, DA-03, DA-04, DA-05, DA-06, DA-07, DA-08, DA-09, DA-10, DA-11, DA-12, DA-13, DA-14, DA-15, DA-16, DA-17, DA-18, DA-19, DA-20, DA-21
- lineage: LN-01, LN-02, LN-03, LN-04, LN-05, LN-06, LN-07, LN-08, LN-09, LN-10, LN-11, LN-12, LN-13, LN-14, LN-15, LN-16, LN-17, LN-18, LN-19, LN-20, LN-21
- quality_rules: DQ-01, DQ-02, DQ-03, DQ-04, DQ-05, DQ-06, DQ-07, DQ-08, DQ-09, DQ-10, DQ-11, DQ-12, DQ-13, DQ-14, DQ-15, DQ-16, DQ-17, DQ-18, DQ-19, DQ-20, DQ-21
- evaluations: AE-01, AE-02, AE-03, AE-04, AE-05, AE-06, AE-07, AE-08, AE-09, AE-10, AE-11, AE-12, AE-13, AE-14, AE-15, AE-16, AE-17, AE-18, AE-19, AE-20, AE-21, AE-22, AE-23, AE-24, AE-25, AE-26, AE-27, AE-28, AE-29, AE-30, AE-31, AE-32
- standards: STD-001, STD-002, STD-003, STD-004, STD-005, STD-006, STD-007, STD-008, STD-009, STD-010, STD-011, STD-012, STD-013, STD-014, STD-015, STD-016, STD-017, STD-018, STD-019, STD-020, STD-021, STD-022, STD-023, STD-024, STD-025, STD-026, STD-027, STD-028, STD-029
- exceptions: EX-001, EX-002, EX-003, EX-004, EX-005, EX-006, EX-007, EX-008, EX-009, EX-010
- technologies: TECH-001, TECH-002, TECH-003, TECH-004, TECH-005, TECH-006, TECH-007, TECH-008, TECH-009, TECH-010, TECH-011, TECH-012, TECH-013, TECH-014, TECH-015, TECH-016, TECH-017, TECH-018, TECH-019, TECH-020, TECH-021, TECH-022, TECH-023, TECH-024, TECH-025, TECH-026, TECH-027, TECH-028, TECH-029, TECH-030, TECH-031, TECH-032, TECH-033
- lifecycle: LC-001, LC-002, LC-003, LC-004, LC-005, LC-006, LC-007, LC-008, LC-009, LC-010, LC-011, LC-012, LC-013, LC-014, LC-015, LC-016, LC-017, LC-018, LC-019, LC-020, LC-021, LC-022, LC-023, LC-024, LC-025, LC-026, LC-027, LC-028, LC-029, LC-030, LC-031, LC-032, LC-033

## 10 — Production readiness checklist

- [ ] Approved risk appetite, tolerance, delegated authority and legal applicability.
- [ ] All 22 claims reviewed; mandatory invariants proven in scoped runtime tests.
- [ ] Independent expected population and complete evidence manifests.
- [ ] Actual inventory, versions, support, dependencies and supplier exit verified.
- [ ] SQL race, tenant, maker-checker, idempotency, journal and outbox/inbox tests executed.
- [ ] Former writer exclusion and regional recovery measured; RTO/RPO approved.
- [ ] Capacity, cache fallback, queue drain and telemetry limits measured.
- [ ] Privacy restore, historical key recovery and evidence custody verified.
- [ ] Contract compatibility and lineage independently reviewed.
- [ ] Exceptions valid, scoped, time-bound and not prohibited.
- [ ] Trusted signature, timestamp, revocation, digest and scope verification implemented.
- [ ] Independent release acceptance bound to exact artifact and environment.

All unchecked; authoring is not acceptance.

## 11 — Architecture Decision Record

ADR-ARCH-012 — Proposed: versioned risk register and claim-based assurance with independent evidence-bound acceptance. Context: prior architecture catalogs specify intended controls but lack observed operating evidence. Options: checklist-only (reject: no proof), centralized evidence without claim mapping (reject: weak relevance), federated evidence production with independent custody and claim-based review (preferred). Consequences: additional review effort, storage and integration; explicit ownership and traceability; promotion blocked when evidence missing. No previous ADR superseded. Review on material architecture change, incident, supplier change, control failure, evidence expiry or new legal obligation. Acceptance requires actual trusted verification and independent delegated decision. CRQ-12-01 and CRQ-12-02 remain proposed.

## 12 — Official references and further reading

Checked 2026-12-25 (selected official search results):
- NIST SP 800-53A Rev.5: https://csrc.nist.gov/pubs/sp/800/53/a/r5/final
- NIST 5.2.0 release announcement: https://csrc.nist.gov/news/2025/nist-releases-revision-to-sp-800-53-controls
- MAS notice 1114 (cancelled; links to 2021 TRM guidelines): https://www.mas.gov.sg/regulation/notices/notice-1114

Further official reference pointers (not independently checked this run): https://www.iso.org/ (ISO 31000, 27001, 27002); https://www.nist.gov/cyberframework ; https://csrc.nist.gov/projects/risk-management ; https://www.isaca.org/resources/cobit ; https://www.aicpa-cima.com/ ; https://www.pcisecuritystandards.org/ ; https://www.pdpc.gov.sg/ ; https://www.fairinstitute.org/ ; https://learn.microsoft.com/azure/ ; https://opentelemetry.io/docs/ ; https://www.openpolicyagent.org/docs/ ; https://docs.sigstore.dev/ . Verify exact edition and applicability before mapping obligations.

**Next:** Guide 13 — Architecture Change Impact Analysis. Extend the risk and assurance graph with typed dependency edges, impact propagation, blast radius, compatibility windows, migration sequencing, evidence invalidation and a payment contract change case. Preserve all inherited IDs and unresolved issues. No knowledge assessment.
