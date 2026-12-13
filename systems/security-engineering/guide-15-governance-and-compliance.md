# Guide 15 — Security Governance, Compliance & Continuous Assurance Decision Guide

> Phase 04 — Enterprise Security Engineering Handbook | Guide 15/15 | ADR-SEC-015
> Reference date: 2026-12-13 | Engineering target: C# 14 / .NET 10, Azure, SQL Server, Redis, Azure Service Bus, Kubernetes

## Reading contract

This guide translates governance obligations into engineering decisions, verifiable controls and operational evidence. It is an engineering reference, not a legal opinion, certification, regulatory attestation or substitute for independent audit. All thresholds, financial estimates, control IDs, roles and sample data are illustrative unless explicitly attributed to an official source. Validate the applicable legal entity, licence, jurisdiction, contract, effective date and assessment period with compliance counsel. The code is a set of implementation excerpts and laboratory specifications, not a compiled or deployed application. No production credentials or customer data are needed.

**Roadmap decision:** The original master roadmap labels Guide 15 Enterprise Security Reference Architecture. This guide follows the requested governance title and incorporates that original architectural objective in the final integration blueprint. Guides 01–14 retain their existing numbering.

## 01 — Core principles and mental models

### 1.1 Governance is the decision system, not the policy repository

Governance determines who may decide, what constraints apply, how risk is escalated, how decisions are recorded and how effectiveness is independently established. Management implements and operates those decisions. Compliance evaluates applicable obligations; security reduces exposure; assurance evaluates claims against evidence. These disciplines overlap but are not interchangeable.

| Concept | Question | Artifact | Failure example |
|---|---|---|---|
| Governance | Who decides and answers for outcomes? | Charter, delegation, committee minutes | Nobody owns payment fraud risk |
| Risk management | What could happen and at what cost? | Risk register, scenarios, treatment plan | Vulnerability score treated as business loss |
| Compliance | Which requirements apply? | Obligation register, applicability rationale | Cloud dashboard assumed to prove legal compliance |
| Control | What changes risk or fulfills an obligation? | Control specification, owner, implementation | MFA policy exists but service accounts bypass it |
| Assurance | What supports the claim that controls work? | Tests, evidence, independent review | Screenshot with no scope or timestamp |
| Audit | Is the claim reliable under defined criteria? | Independent assessment report | Operator approves own evidence |

### 1.2 Principles

1. Business risk belongs to accountable business management, not exclusively to the CISO. The board oversees strategy, appetite and management performance.
2. Every material service has an owner, asset inventory, data classification, dependency graph, criticality and recovery objectives.
3. Requirements must be traceable to controls, tests, evidence, findings, treatments and decisions. A single control may support multiple obligations without establishing equivalence between them.
4. Embed controls at the earliest reliable enforcement point and validate them again at runtime. Prevent where practical; detect and correct where prevention is impossible.
5. Separate decision, implementation and independent assurance. Administrative power is itself a risk; constrain privileged roles, pipelines and policy administrators.
6. Measure the entire in-scope population, including unknowns, stale data, exceptions and failed collectors. Absence of evidence is not evidence of absence.
7. Avoid transferring risk silently to customers, downstream services or other legal entities. Escalate aggregate exposure, concentration and dependencies.
8. A risk acceptance cannot waive a legal requirement. Only the competent authority can grant a regulatory exemption where one is legally available.
9. Decisions have scope, expiry, assumptions, evidence and review triggers. Revise when conditions change.
10. Continuous assurance complements—not replaces—independent assessment and human judgment.

### 1.3 Three Lines Model and operating models

The IIA Three Lines Model [R01] separates management roles from independent internal audit. The governing body oversees both; external assurance providers complement these roles. First-line teams own delivery, risk and controls. Second-line risk/compliance/security oversight provides expertise, monitoring and challenge; a security engineering function that operates controls is acting in a first-line capacity for those controls. Internal audit must preserve independence, including direct access to the governing body. The lines are roles, not mandatory department names.

```mermaid
flowchart TD
 B[Board and risk committee] --> M[Executive management]
 M --> L1[First line: product and control operators]
 M --> L2[Second line: risk and compliance challenge]
 B --> L3[Third line: independent internal audit]
 L1 --> E[Evidence and risk register]
 L2 --> E
 E --> L3
 L3 --> B
 L2 --> B
```

| Model | Strength | Cost/risk | Fit |
|---|---|---|---|
| Centralized | Uniform enforcement, scarce expertise pooled | Bottleneck, weak local context | Small estate or highly standardized platform |
| Federated | Domain ownership and fast decisions | Inconsistent interpretations, duplicated controls | Large bank with autonomous business units |
| Hub-and-spoke | Central baselines, local implementation, shared evidence | Requires explicit interface and escalation | Recommended for regulated multi-team platform |
| Outsourced operations | Specialist capacity | Concentration, access and assurance gaps | Bounded services with retained accountability |

### 1.4 RACI and decision rights

A = accountable, R = responsible, C = consulted, I = informed. Example operating model; one accountable role per activity, not a claim about every bank's structure.

| Activity | Board | Business owner | Platform/product | CISO oversight | Compliance/risk | Internal audit |
|---|---|---|---|---|---|---|
| Approve risk appetite | A | R | I | C | C | I |
| Own service risk | I | A | R | C | C | I |
| Implement control | I | A | R | C | C | I |
| Establish security baseline | I | C | R | A | C | I |
| Determine legal applicability | I | C | C | C | A/R | I |
| Approve within-delegation exception | I | A | R | C | C | I |
| Escalate above appetite | A | R | I | C | C | I |
| Independent audit | I | I | C | C | C | A/R |
| Regulatory reporting | I | C | R | C | A | I |

In a real bank, board approval is often exercised through formal committees and delegation matrices. Do not use this sample to transfer legally assigned duties. Internal audit advises on independence and assurance, not approval of first-line transactions or control operation.

### 1.5 Risk vocabulary and assessment

- **Inherent risk:** exposure before specified controls, using an explicit baseline; not necessarily a fictional world without any controls.
- **Residual risk:** remaining exposure after controls and dependencies are considered, including failure modes.
- **Appetite:** amount and type of risk the institution is willing to pursue or retain in pursuit of objectives. **Tolerance:** operational boundary or permitted deviation from objectives; definitions must be consistent with the board's framework.
- **Capacity:** ability to absorb loss/disruption. Appetite should not exceed capacity. A limit breach triggers action, not silent acceptance.
- **Treatment:** avoid, reduce, transfer/share, or accept. Insurance changes some financial consequences, not accountability or regulatory obligations.
- **Risk scenario:** actor/event, asset, adverse outcome, time horizon, affected population and uncertainty. Example: compromised privileged identity enables unauthorized beneficiary changes before dual approval, causing financial losses and notification costs within one year.

Qualitative scale (illustrative): likelihood 1 rare to 5 frequent; impact 1 limited to 5 severe. A 4×5 scenario scores 20/25; after controls, 2×5 scores 10/25. Define likelihood bands using frequency or probability and impact bands across financial, customer, legal and operational outcomes. Escalate severe impacts even with low likelihood. Ordinal products are prioritization heuristics, not monetary risk or calibrated probabilities.

| ID | Scenario | Inherent | Residual | Owner | Treatment and trigger |
|---|---|---|---|---|---|
| RSK-001 | Unauthorized payment | 4×5 | 2×5 | Payments director | Dual authorization, reconciliation; escalate any confirmed loss |
| RSK-002 | Identity provider outage | 3×5 | 2×5 | Platform owner | Tested resilience and restricted break-glass; review after outage |
| RSK-003 | Unpatched dependency | 4×4 | 2×4 | API owner | Patch SLA, isolation, retest; escalate active exploitation |
| RSK-004 | Cloud vendor concentration | 3×5 | 3×4 | COO | Exit plan and restore exercise; review material contract change |
| RSK-005 | Privacy exposure in logs | 4×4 | 2×4 | Data owner | Allowlisted fields, DLP, retention; review schema change |

A production register also stores legal entity, service, business impact, assessment method/version, uncertainty range, control references, action dates, evidence, acceptance authority, next review, status and dependencies. Aggregate correlated risks separately; summing ordinal scores is misleading.

### 1.6 FAIR and quantitative analysis

Open FAIR [R02] decomposes risk into loss event frequency (LEF) and loss magnitude (LM). Threat event frequency and vulnerability (probability of loss given a threat event, informed by threat capability and resistance strength) contribute to LEF. Loss magnitude includes primary loss and secondary loss arising from stakeholder reactions. Distinguish a simplified expected-loss calculation from a complete FAIR analysis, which uses calibrated distributions and uncertainty.

Example annual scenario in SGD: 12 threat events/year × 0.10 conditional loss probability = 1.2 loss events/year. Mean primary loss S$300,000; secondary loss occurs with probability 0.25 and mean conditional loss S$800,000. Expected loss magnitude = 300,000 + 0.25×800,000 = S$500,000. Expected annual loss = S$600,000. After controls, conditional probability 0.025, primary/secondary magnitude unchanged: LEF 0.3, annual mean S$150,000. Annual control cost S$180,000; modeled net annual benefit S$270,000. This does not imply compliance or account for model error, tail risk, correlation, capital constraints or timing.

For a Poisson assumption, probability of at least one annual loss is 1−exp(−LEF): 69.9% before, 25.9% after. Do not confuse frequency 1.2 with a probability. Use severity distributions (e.g., lognormal), correlated scenarios and Monte Carlo to derive percentiles and exceedance curves; never call expected loss the worst case.

```python
# Illustrative simulation, not a calibrated bank FAIR model.
import random, math, statistics
rng = random.Random(15)
def poisson(lam):
    p, k = 1.0, 0
    while p > math.exp(-lam):
        k += 1
        p *= rng.random()
    return k - 1
samples = []
for _ in range(20000):
    annual = 0.0
    for _ in range(poisson(0.3)):
        # Mean of the primary lognormal is 300k, sigma=0.8.
        annual += rng.lognormvariate(math.log(300000)-0.8**2/2, 0.8)
        if rng.random() < 0.25:
            annual += rng.lognormvariate(math.log(800000)-1.0**2/2, 1.0)
    samples.append(annual)
samples.sort()
print(statistics.mean(samples), samples[int(.95*len(samples))-1])
```

Challenge assumptions with incident history, exposure counts, industry data, control tests and elicited expert ranges. Separate observed data from judgments. Report sensitivity to each parameter, not only a point estimate.

### 1.7 Control design versus operating effectiveness

Design effectiveness asks whether the specified control could meet its objective if operated correctly, including bypass paths. Operating effectiveness asks whether it did so consistently over the relevant population and time period. Implementation evidence is a third distinct concern: the control is deployed as designed. A SQL transaction that enforces dual approval may be sound by design; deployment drift, privileged bypass or a broken reconciliation job may undermine operation.

Control specification: ID, objective, scope, trigger/frequency, preventive/detective/corrective type, owner, operator, independent reviewer, implementation, failure behavior, test method, population, evidence retention, dependencies, exceptions and remediation SLA.

## 02 — Architecture and internal mechanisms

### 2.1 Governance control plane

Separate policy administration, enforcement and evidence. Store policies as versioned artifacts with signed provenance; deploy independently of applications through restricted pipelines. Decision inputs must originate from authoritative sources. A policy decision point (PDP) evaluates policy; enforcement points (PEP) enforce decisions and handle unavailable dependencies. Policy information points supply trusted data. Policy administration points manage policy lifecycle. The governance plane cannot bypass the financial transaction boundary.

```mermaid
flowchart LR
 O[Obligations and risk appetite] --> C[Canonical control catalog]
 C --> P[Versioned policies and tests]
 P --> CI[CI release gate]
 P --> AZ[Azure Policy and admission]
 P --> API[Application PEP]
 CI --> W[Workloads]
 AZ --> W
 API --> W
 W --> T[Telemetry and evidence collectors]
 T --> E[Immutable evidence store]
 E --> A[Independent assurance]
 A --> R[Risk and exception workflow]
 R --> C
```

### 2.2 Canonical data model and mapping

```mermaid
erDiagram
 OBLIGATION ||--o{ MAPPING : maps
 CONTROL ||--o{ MAPPING : supports
 CONTROL ||--o{ IMPLEMENTATION : realized_by
 IMPLEMENTATION ||--o{ TEST_RUN : evaluated_by
 TEST_RUN ||--o{ EVIDENCE : produces
 CONTROL ||--o{ FINDING : has
 RISK ||--o{ FINDING : contextualizes
 RISK ||--o{ EXCEPTION : treated_by
 SERVICE ||--o{ IMPLEMENTATION : scopes
```

Stable identifiers are immutable; version every change. Mapping is many-to-many and must record direction, scope, coverage (full/partial), rationale, source revision, approver and effective dates. Preserve superseded requirements for historical audit periods. Control inheritance from a platform is conditional on service configuration, identity and shared responsibility. An inherited control requires evidence of both platform operation and consuming service integration.

| Entity | Required attributes | Integrity rule |
|---|---|---|
| Obligation | source, clause, entity, applicability, effective dates | No obligation silently deleted |
| Control | objective, owner, scope, frequency, test | Version immutable once approved |
| Implementation | resource ID, service, environment, baseline | Bind to inventory |
| Evidence | hash, artifact URI, source, population, period, collector | Append-only metadata; restricted access |
| Exception | exact control and scope, reason, approvals, expiry | Cannot override mandatory prohibition |
| Finding | observed condition, risk, SLA, validation | Close only after independent retest |
| Decision | version, approver, rationale, outcome | Preserve decision context |

### 2.3 Regulatory change management

Track authoritative publications by jurisdiction and license. Compliance determines whether a change is proposed, issued, effective, superseded or not applicable. Compare old/new obligations, identify affected controls and services, assign owners and funding, test changes, obtain sign-off and retain evidence. Track transition windows separately from enforcement dates. Avoid automatically applying every new published document as law.

```mermaid
stateDiagram-v2
 [*] --> Identified
 Identified --> ApplicabilityReviewed
 ApplicabilityReviewed --> NotApplicable
 ApplicabilityReviewed --> ImpactAssessed
 ImpactAssessed --> Planned
 Planned --> Implemented
 Implemented --> Verified
 Verified --> Approved
 Approved --> Monitoring
 Monitoring --> ImpactAssessed: Change or drift
 NotApplicable --> ApplicabilityReviewed: Scope change
```

### 2.4 Policy as code versus compliance as code

Policy as code encodes and tests decision rules; compliance as code integrates obligations, control mapping, automated assessment, evidence and remediation. Not every obligation can be mechanized (e.g., board oversight). Classify controls as automated, hybrid or manual. Automated tests require input quality, policy provenance, negative cases, availability and change control.

Azure management groups organize subscriptions and allow inherited assignments. Separate platform/connectivity/identity/management subscriptions from workload subscriptions and production from nonproduction. Azure Policy definitions express rules; initiatives group them; assignments apply at scopes; exemptions must be governed and monitored. Effects include audit, deny, modify and deployIfNotExists with effect-specific behavior. Remediation for existing resources may require a managed identity with narrowly scoped roles and a remediation task. Deny does not retroactively remove existing resources. Defender for Cloud regulatory compliance dashboards use initiatives [R14]; they are technical assessments, not certification. Review unsupported controls, scope and assessment freshness.

Kubernetes admission policy governs new or updated objects, not every runtime action. Use Pod Security Admission, native ValidatingAdmissionPolicy/CEL or Gatekeeper/OPA where suitable. Pair with RBAC, NetworkPolicy enforcement, workload identity, image verification, runtime monitoring and periodic inventory scans. Govern policy exclusions, webhook availability, namespace labels and cluster administrator actions.

### 2.5 Evidence and tamper resistance

A trustworthy record binds the control, implementation, population, observation time, test version, artifact digest, collector identity, result and provenance. Hashes detect changes only if reference values are independently protected. Use signed manifests, independent trusted time, immutable object retention, separate security accounts, restricted writers, access logs and external anchoring. Hash chains alone cannot prevent privileged truncation, rewriting or deletion. Avoid copying secrets, full tokens, PANs or raw customer records into audit evidence. Privacy retention and legal holds must be reconciled before enabling immutable storage.

### 2.6 Exception and remediation lifecycle

```mermaid
stateDiagram-v2
 [*] --> Requested
 Requested --> Assessed
 Assessed --> Rejected
 Assessed --> Approved
 Approved --> Active
 Active --> Expired
 Active --> Revoked
 Active --> Remediated
 Expired --> Escalated
 Remediated --> Verified
 Verified --> Closed
 Escalated --> Verified
```

Require exact resource and control scope, owner, rationale, risk scenario, compensating controls, evidence of effectiveness, independent reviewer, authorized approver, expiration in UTC, remediation plan and revocation triggers. Re-evaluate on material change or incident. Expiry must remove the exception automatically from policy evaluation; do not merely send email. For runtime systems, choose a safe transition that does not corrupt transactions or disable critical recovery. No blanket wildcard exceptions, self-approval or indefinite renewals. A technical Azure exemption is not a legal exemption.

## 03 — Capability comparison matrices

### 3.1 Frameworks, regulations and attestations

| Instrument | Main purpose | Typical evidence | Important distinction |
|---|---|---|---|
| ISO/IEC 27001:2022 [R03] | ISMS requirements, risk-based management | Scope, risk treatment, Statement of Applicability, audit | Certification is scope-specific; consider applicable amendments |
| ISO/IEC 27002:2022 [R04] | Information security control guidance | Control implementation and operational records | Guidance, not standalone certification |
| NIST CSF 2.0 [R05] | Cybersecurity outcomes: Govern, Identify, Protect, Detect, Respond, Recover | Current/target profiles, gap plan | Tiers characterize rigor, not a simple certification score |
| NIST RMF [R06] | Prepare, Categorize, Select, Implement, Assess, Authorize, Monitor | System security plan, assessment, authorization | Tailor to organizational context |
| NIST SP 800-53 Rev. 5 [R07] | Security/privacy control catalog | Implementation statements, assessment results | Baselines in 800-53B; procedures in 800-53A |
| CIS Controls v8.1 [R08] | Prioritized safeguards and implementation groups | Inventory, patch and configuration tests | Not equivalent to CIS Benchmarks |
| COBIT [R09] | Enterprise information/technology governance and management | Goals cascade, governance objectives and performance | Use licensed edition adopted by institution; distinguish governance from management |
| SOC 2 [R10] | CPA assurance on relevant Trust Services Criteria | System description, auditor report, exceptions | Type I at a date; Type II design and operation over a period; not a universal certificate |
| PCI DSS v4.0.1 [R11] | Payment account data security | Scope, SAQ/ROC/AOC as applicable, scans | Scope includes connected/security-impacting systems; validate with acquirer/QSA |
| Swift CSP/CSCF [R12] | Security baseline for Swift users | Architecture type, mandatory controls, independent assessment, attestation | Apply correct annual attestation cycle and architecture scope |
| MAS TRM guidelines [R13] | Supervisory expectations for technology risk | Governance, architecture, resilience and control evidence | Guidelines differ from binding notices; check licence and applicable instruments |
| MAS Cyber Hygiene notices [R13] | Mandatory requirements for applicable FIs | Admin security, patching, baselines, network defenses, anti-malware, MFA | Sector-specific notices and effective dates matter |
| Singapore PDPA [R15] | Personal data protection obligations | Purpose, consent/other basis, retention, protection, notification | Check statutory exceptions and applicable sector obligations |
| GDPR [R16] | Personal data protection where territorial/material scope applies | Lawful basis, records, DPIA, rights, security, processor terms | Separate controller/processor duties, transfers and notification triggers |

### 3.2 Singapore banking applicability

Use MAS official operational resilience and third-party risk portals [R13,R17]. Banks and merchant banks have distinct outsourcing instruments: MAS Notice 658 for banks and Notice 1121 for merchant banks, with the corresponding outsourcing guidance. The revised outsourcing regime took effect on 11 December 2024; determine applicability to each arrangement, not just the label “cloud”. Track materiality, customer information, subcontractors, audit/access rights, ongoing monitoring, exit and notification/registration requirements with compliance. Non-bank FIs use their applicable regime. Cyber Hygiene requirements cover six broad areas listed above; identify the correct notice and amendments before asserting compliance. Technology risk incident reporting deadlines must be configured from the actual applicable notice and event criteria rather than copied from privacy law or generic guidance.

PDPA notification: where a breach is determined to be notifiable, notify PDPC as soon as practicable and no later than three calendar days after the day of that determination; affected individuals are notified as required by the Act. Notifiability includes significant harm or significant scale criteria; verify regulations and exceptions. GDPR Article 33 uses a different clock: controller notification without undue delay and, where feasible, within 72 hours of awareness unless the risk exception applies; processors notify controllers without undue delay. Article 34 has a separate high-risk communication requirement. Both can apply simultaneously, and MAS obligations may have other triggers. Keep separate clocks and counsel-owned decisions.

### 3.3 Common control framework example (illustrative crosswalk, not authoritative equivalence)

| Canonical ID | Objective | Example external anchors | Evidence | Gap to check |
|---|---|---|---|---|
| GOV-01 | Accountable risk governance | CSF GV.RR; ISO 27001 clauses 5–6 | Delegations, minutes, risk decisions | Entity scope, approval authority |
| IAM-01 | Least privilege and periodic reviews | NIST AC-2/AC-6; CIS 5/6; PCI DSS 7 | Entitlement inventory, approvals, revocation logs | Service identities and emergency access |
| IAM-02 | Strong authentication | NIST IA-2; PCI DSS 8; MAS Cyber Hygiene | MFA policy, challenge tests, exceptions | Admin vs customer scope |
| SDLC-01 | Secure release and dependencies | NIST SA-11/SR family; CIS 16; PCI DSS 6 | SBOM, tests, provenance, signed approvals | Third-party artifacts and deployment digest |
| LOG-01 | Security event accountability | NIST AU family; CIS 8; PCI DSS 10 | Log completeness, access, retention, detection | Time synchronization, sensitive fields |
| RES-01 | Tested recovery | NIST CP family; CIS 11; CSF Recover | Restore drill, measured RTO/RPO | Business reconciliation and dependencies |
| TPR-01 | Supplier risk and exit | CSF GV.SC; NIST SR; MAS outsourcing instruments | Contract, assessment, monitoring, exit test | Subprocessors and concentration |
| DATA-01 | Data minimization and lifecycle | GDPR Arts 5/25/32; PDPA protection/retention | Data map, deletion tests, DPIA | Legal holds and transfers |
| FIN-01 | Independent payment approval | Institution financial-control policy, applicable SoD requirements | Maker/checker identities, immutable payload digest | Shared credentials, admin bypass |

Map exact clauses using licensed/current text and independent review. A single MFA test does not prove all identity requirements. Record partial mappings and the missing evidence.

### 3.4 Tool selection

| Tool | Enforcement point | Strongest use | Limitation |
|---|---|---|---|
| OPA/Rego | CI or runtime PDP | Portable structured decisions | Requires trusted input and integration |
| Azure Policy | ARM resource management | Subscription baselines, audit/deny/remediate | Limited to supported resource properties/effects |
| Defender for Cloud | Cloud assessment | Posture and initiative tracking | Coverage gaps/manual controls |
| Kubernetes CEL | API admission | Native object validation | Not general-purpose workflow engine |
| Gatekeeper | Admission and audit | Rego-based Kubernetes constraints | Webhook and policy lifecycle overhead |
| SQL constraints/procedures | Transaction boundary | Durable financial invariants | Cannot evaluate external legal context |
| ASP.NET Core authorization | Request/resource boundary | Identity and operation rules | Must enforce again at durable state transition |
| GRC platform | Governance workflow | Obligations, findings, approvals | Cannot substitute for runtime enforcement |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[New requirement or risk] --> B{Applicable mandatory obligation?}
 B -- Yes --> C[Map exact obligation and scope]
 B -- No --> D[Assess business risk and appetite]
 C --> E{Machine-verifiable?}
 D --> E
 E -- Yes --> F[Prevent or detect with versioned policy]
 E -- No --> G[Manual or hybrid control with evidence]
 F --> H{Test and evidence adequate?}
 G --> H
 H -- No --> I[Remediate or stop release]
 H -- Yes --> J[Review residual risk and approve]
 I --> K{Exception legally permissible and delegated?}
 K -- No --> L[Block or redesign]
 K -- Yes --> M[Time-bound approval and compensating control]
 M --> J
 J --> N[Continuous monitoring and independent review]
```

### 4.1 Choose enforcement by failure impact

For irreversible financial authorization, tenant access, unsafe deployment and prohibited data disclosure, prefer synchronous authoritative enforcement with fail-closed behavior. For informational posture checks, bounded asynchronous detection may be appropriate. For control-plane outages, predefine safe degraded modes (e.g., queue unapproved payment requests without execution). Never convert a denied or unknown authorization into approval merely to preserve availability.

| Decision | Choose when | Reject when |
|---|---|---|
| Central PDP | Shared policies need consistency | Latency/outage unacceptable without bounded local policy |
| Embedded policy | Low-latency stable invariants | Uncontrolled policy copies create divergence |
| Preventive gate | Violation is irreversible or prohibited | Gate lacks reliable inputs or safe recovery path |
| Detective control | Operation can be corrected within tolerance | Harm occurs before detection/remediation |
| Manual review | Context/judgment required | High-volume deterministic checks can be automated safely |
| Compensating control | Original control infeasible and alternative formally allowed | Convenience alone or unwaivable requirement |

### 4.2 Risk acceptance decision record

Ask: Is the obligation mandatory? Is the proposed deviation legally allowed? Is residual exposure within delegated authority and appetite? Are alternatives and compensating controls verified? Does the acceptance specify expiry and remediation? If any answer is negative or unknown, escalate or redesign. Independent challenge must be recorded even where the business owner remains accountable. Risk aggregation may require higher authority even if each individual exception is small.

### 4.3 Architecture review board (ARB)

Trigger reviews for new trust boundaries, material service changes, high-risk data, new suppliers, privileged access models, payment state changes, regulatory scope changes and significant exceptions. Submit architecture context, threat model, data flows, options, costs, ADRs, control mapping, assurance plan, recovery evidence and unresolved risks. Outcomes: approved, approved with explicit conditions, deferred or rejected. Conditions need owners and dates; they are not implicit release permission. Version ADRs and supersede rather than overwrite.

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Reference implementation: governance evidence platform

Use a separate governance API and worker, with SQL Server as authoritative workflow storage, Redis for non-authoritative read caching, Service Bus for at-least-once evidence collection requests and immutable object storage for evidence artifacts. ASP.NET Core authenticates operators through the institution identity provider; workload identity accesses infrastructure. EF Core persists risk decisions and outbox messages atomically. OpenTelemetry connects the API, SQL operation, dispatcher and worker. Evidence consumers must authenticate and enforce legal-entity and tenant scope independently.

```mermaid
flowchart LR
 U[Authorized reviewer] --> A[ASP.NET Core governance API]
 A --> S[(SQL risk registry and outbox)]
 A --> R[(Redis read cache)]
 S --> D[Outbox dispatcher]
 D --> Q[Service Bus]
 Q --> W[Evidence worker]
 W --> V[Immutable evidence vault]
 W --> S
 A --> O[OpenTelemetry collector]
 D --> O
 W --> O
 O --> M[Security monitoring]
```

Prerequisites: .NET 10 SDK, approved package feeds, SQL Server developer instance, Redis and isolated Service Bus test namespace, synthetic identities, OPA 1.x CLI, test Kubernetes cluster and disposable Azure subscription. Use current supported package versions, lock files, vulnerability review, least privilege and budget limits. No live financial transactions, real secrets or production customer data. All snippets below are illustrative excerpts; supporting types, registration, schema migrations and infrastructure must be assembled and tested.

```xml
<Project Sdk="Microsoft.NET.Sdk.Web">
  <PropertyGroup>
    <TargetFramework>net10.0</TargetFramework>
    <LangVersion>14.0</LangVersion>
    <Nullable>enable</Nullable>
    <ImplicitUsings>enable</ImplicitUsings>
    <RestorePackagesWithLockFile>true</RestorePackagesWithLockFile>
  </PropertyGroup>
</Project>
```

Packages: Microsoft.AspNetCore.Authentication.JwtBearer, Microsoft.EntityFrameworkCore.SqlServer, Azure.Identity, Azure.Messaging.ServiceBus, StackExchange.Redis, OpenTelemetry.Extensions.Hosting, OpenTelemetry.Instrumentation.AspNetCore, OpenTelemetry.Instrumentation.Http, OpenTelemetry.Exporter.OpenTelemetryProtocol. Align ASP.NET/EF packages to supported .NET 10 versions; independently pin Azure and telemetry packages. Commit lock files; use `dotnet restore --locked-mode` in CI. Never put credentials into launch settings or build arguments.

### 5.2 C# 14 domain rules and immutable decision input

Example: a reviewer may approve a risk exception only for an exact tenant/control/resource, with legal permissibility confirmed, compensation tested, residual risk within delegation and a distinct requester. Treat missing fields as deny. `TimeProvider` supports deterministic expiry tests. C# 14 extension members are optional; security semantics must remain explicit rather than hidden in syntactic conveniences.

```csharp
public sealed record ExceptionRequest(
    Guid Id, string TenantId, string ControlId, string ResourceId,
    string RequesterId, string PayloadDigest, bool LegallyPermissible,
    bool CompensationVerified, decimal AnnualResidualLoss,
    DateTimeOffset ExpiresAt);
public sealed record ReviewAuthority(string SubjectId, string TenantId,
    decimal MaxAnnualLoss, bool CanApprove);
public static class ExceptionRules
{
    public static bool CanApprove(ExceptionRequest r, ReviewAuthority a,
        DateTimeOffset now) =>
        a.CanApprove && r.TenantId == a.TenantId &&
        !string.IsNullOrWhiteSpace(r.ResourceId) &&
        !string.IsNullOrWhiteSpace(r.ControlId) &&
        !string.IsNullOrWhiteSpace(r.PayloadDigest) &&
        !string.IsNullOrWhiteSpace(a.SubjectId) &&
        !string.IsNullOrWhiteSpace(r.RequesterId) &&
        !StringComparer.Ordinal.Equals(r.RequesterId, a.SubjectId) &&
        r.LegallyPermissible && r.CompensationVerified &&
        r.AnnualResidualLoss >= 0 &&
        r.AnnualResidualLoss <= a.MaxAnnualLoss &&
        r.ExpiresAt > now && r.ExpiresAt <= now.AddDays(30);
}
```

The 30-day limit is an illustrative internal policy. Stable subject identifiers must be issuer-qualified and bound to real individuals; distinct accounts alone do not prove distinct humans. The two booleans and delegation are server-side facts sourced from approved records, never request-body claims. A payload digest must cover the exact proposal using versioned canonical serialization and be recomputed before approval. Monetary exposure is only one dimension of delegation: high-impact qualitative limits require separate checks. Rule evaluation alone is not sufficient without atomic persistence and independent challenge.

### 5.3 ASP.NET Core authorization and EF Core workflow

Authenticate with tenant-specific issuer, intended audience, signature/lifetime validation and trusted signing keys. Derive subject and legal-entity claims from validated tokens and map to internal entitlements. Require step-up authentication for high-risk approvals using verified IdP assurance signals and freshness where supported. Do not accept a caller-supplied reviewer ID.

```csharp
using Microsoft.AspNetCore.Authentication.JwtBearer;
var builder = WebApplication.CreateBuilder(args);
builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme)
    .AddJwtBearer(o => {
        o.Authority = builder.Configuration["Identity:Authority"];
        o.Audience = builder.Configuration["Identity:Audience"];
        o.RequireHttpsMetadata = true;
        o.MapInboundClaims = false;
        o.TokenValidationParameters.ValidateIssuer = true;
        o.TokenValidationParameters.ValidateAudience = true;
        o.TokenValidationParameters.ValidateLifetime = true;
        o.TokenValidationParameters.RequireSignedTokens = true;
    });
builder.Services.AddAuthorization(o => o.AddPolicy("GovernanceReview", p =>
    p.RequireAuthenticatedUser().RequireClaim("roles", "Governance.Reviewer")));
var app = builder.Build();
app.UseAuthentication();
app.UseAuthorization();
// Register endpoints and supporting services in the complete application.
app.Run();
```

Role membership is necessary but not sufficient. An endpoint should resolve the request by `(TenantId, Id)`, load current authority and supporting approvals, compare row version and digest, evaluate rules, and perform a guarded transition. Return 404 for out-of-scope resources where appropriate; 409 for stale version or invalid state; 403 for forbidden decisions. Record denied operations without exposing sensitive values. Do not rely solely on EF global query filters: raw SQL, administrative paths and background workers require equivalent protection.

```csharp
// EF Core mapping excerpt; Decision is a persisted aggregate.
modelBuilder.Entity<Decision>(b => {
    b.HasKey(x => new { x.TenantId, x.Id });
    b.Property(x => x.RowVersion).IsRowVersion();
    b.Property(x => x.ResidualLoss).HasPrecision(19, 4);
});
modelBuilder.Entity<OutboxMessage>()
    .HasIndex(x => x.EventId).IsUnique();
```

Transaction algorithm: begin transaction; lock or validate current request and authority versions; ensure legal and compensation attestations are current; validate payload and state; insert append-only approval record; transition aggregate; add outbox event; commit once. A concurrency conflict rolls back all effects. If revocation must be instantaneous, serialize against authoritative entitlement changes using compatible locking/version protocols; an identity token alone cannot guarantee that property. For EF retrying execution strategies, wrap the complete transaction in the supported execution strategy and ensure stable operation IDs for uncertain commit outcomes.

### 5.4 SQL Server durable maker-checker boundary

The following minimal table demonstrates a durable separation invariant. It is not a full payment or governance workflow. Restrict direct DML, use narrowly permissioned procedures, preserve append-only history and enforce legal permissibility and delegation in the transaction. Never allow an ordinary application principal to disable constraints.

```sql
CREATE TABLE dbo.GovernanceDecision (
    TenantId uniqueidentifier NOT NULL,
    DecisionId uniqueidentifier NOT NULL,
    MakerId nvarchar(200) COLLATE Latin1_General_100_BIN2 NOT NULL,
    CheckerId nvarchar(200) COLLATE Latin1_General_100_BIN2 NULL,
    PayloadDigest binary(32) NOT NULL,
    Status varchar(12) NOT NULL DEFAULT 'Pending',
    ExpiresAt datetime2(7) NOT NULL,
    ApprovedAt datetime2(7) NULL,
    RowVer rowversion,
    CONSTRAINT PK_GovernanceDecision PRIMARY KEY (TenantId, DecisionId),
    CONSTRAINT CK_DecisionStatus CHECK (Status IN ('Pending','Approved')),
    CONSTRAINT CK_DualApproval CHECK (
      (Status='Pending' AND CheckerId IS NULL AND ApprovedAt IS NULL) OR
      (Status='Approved' AND CheckerId IS NOT NULL AND ApprovedAt IS NOT NULL
       AND CheckerId<>MakerId AND ApprovedAt<ExpiresAt)
    )
);
```

Canonical issuer-qualified IDs must be validated at entry; SQL string equality and normalization must match identity semantics. The application must prevent editing the approved payload. Use append-only revisions for proposal changes. For privileged users, monitor DDL, permissions and direct DML through SQL Server Audit independently of application logs. Consider signed modules, database role separation, SQL ledger where appropriate, and independently protected digests; none makes an entire system immune to malicious administrators.

```sql
-- Inside a transaction after checking trusted attestations and authority.
DECLARE @now datetime2(7) = SYSUTCDATETIME();
UPDATE dbo.GovernanceDecision
SET CheckerId=@TrustedChecker, ApprovedAt=@now, Status='Approved'
WHERE TenantId=@TenantId AND DecisionId=@DecisionId
  AND Status='Pending' AND MakerId<>@TrustedChecker
  AND ExpiresAt>@now AND RowVer=@ExpectedRowVer
  AND PayloadDigest=@ExpectedDigest;
IF @@ROWCOUNT<>1 THROW 51001, 'Decision rejected or changed', 1;
-- Insert decision history and outbox event in the SAME transaction.
```

For approval concurrency test, launch two distinct checker requests with the same row version. Exactly one transition and one logical outbox event must commit. For maker self-approval, none must commit. Use a real SQL Server instance, not EF InMemory, to test row versions and constraint semantics.

### 5.5 Redis: cache governance views, not authorization truth

Redis is appropriate for read-only dashboard snapshots, expensive aggregated risk views and bounded metadata caching. It must not be the authoritative source of exception validity, privilege revocation or final financial authorization. Include legal-entity/tenant, control version and environment in keys. Avoid storing credentials or personal data in cached values. Configure TLS, private connectivity, workload authentication where supported, least privilege and explicit eviction behavior.

```csharp
// Cache-aside for a non-authoritative dashboard summary.
var key = $"gov:v2:{tenantGuid:N}:summary:{policyVersion}";
var cacheValue = await redis.StringGetAsync(key);
if (cacheValue.HasValue)
    return DeserializeSummary(cacheValue.ToString());
var summary = await repository.ReadScopedSummaryAsync(tenantGuid, ct);
await redis.StringSetAsync(key, SerializeSummary(summary),
    expiry: TimeSpan.FromSeconds(60));
return summary;
```

Handle cache exceptions at the dashboard boundary with a bounded database fallback or explicit unavailable state; protect the database against stampedes. Redis invalidation is advisory. A missing, stale or unavailable cache must not authorize an expired exception. Display observation time and stale indicators; never interpret missing telemetry as a passing control.

### 5.6 Azure Service Bus and transactional outbox

Do not publish before SQL commit: the consumer could observe a decision that never committed. Do not publish only after commit without a durable outbox: a process crash can lose the event. Use stable event IDs, dispatcher leasing, bounded retries and idempotent consumers. Service Bus duplicate detection (when enabled and supported) helps within its configured window; it does not make downstream side effects exactly-once. Sessions can preserve processing order for a session with correct receiver behavior; they do not establish global order.

```csharp
using Azure.Identity;
using Azure.Messaging.ServiceBus;
await using var client = new ServiceBusClient(namespaceFqdn,
    new DefaultAzureCredential());
await using var sender = client.CreateSender("governance-evidence");
// row was read from the committed outbox by a leased dispatcher.
var message = new ServiceBusMessage(BinaryData.FromObjectAsJson(new {
    row.EventId, row.TenantId, row.ControlId, row.DecisionId
})) {
    MessageId = row.EventId.ToString("N"),
    ContentType = "application/json",
    Subject = "ControlEvidenceRequested"
};
await sender.SendMessageAsync(message, ct);
// Mark dispatched with a guarded update; crash may cause repeat delivery.
```

Production workload identity configuration should restrict the credential chain and identities explicitly to prevent unexpected credential selection. Grant sender and receiver roles to separate identities. Worker transaction: validate message schema and scope; insert unique inbox EventId; apply the idempotent durable state change; commit; then complete the message. For object-store side effects, use deterministic object names and conditional creation with digest verification. Dead-letter malformed or exhausted messages, alert on oldest message age and replay only under authorized workflow. Reconcile expected outbox events to observed consumer receipts.

### 5.7 Evidence integrity and audit metadata

```csharp
using System.Security.Cryptography;
// canonicalBytes: defined canonical, schema-versioned evidence serialization.
string digest = Convert.ToHexString(SHA256.HashData(canonicalBytes));
// Persist digest with signed manifest and immutable object version, not just URL.
```

Evidence manifest example:

```json
{
  "schemaVersion": 1,
  "controlId": "IAM-01",
  "controlVersion": "3",
  "serviceId": "payments-sg",
  "scope": "synthetic-lab",
  "populationCount": 120,
  "testedCount": 120,
  "passedCount": 118,
  "failedCount": 2,
  "observedAtUtc": "2026-12-13T01:00:00Z",
  "collectorId": "identity-review-worker",
  "testVersion": "git-commit-placeholder",
  "artifactDigest": "sha256:<computed-digest>",
  "status": "Fail"
}
```

Use a canonical serialization standard or versioned deterministic encoding, protect signing keys using the key-management design in Guide 06, verify signatures on read, timestamp independently, and retain certificate/key identifiers. Evidence access requires purpose and authorization. Test artifact modification, missing artifact, expired signature, replayed stale evidence and unauthorized read. A passing manifest with mismatched inventory is invalid.

### 5.8 Open Policy Agent and Rego v1 release gate

This policy denies when required evidence is missing, stale, incomplete or bound to another digest. Trusted CI must verify provenance and timestamps and supply normalized input; never let a deployment requester populate these facts directly. No generic exception bypass is included.

```rego
package bank.release
import rego.v1

default allow := false

required_controls := {"IAM-01", "SDLC-01", "LOG-01", "RES-01"}

passed contains c if {
    some e in input.evidence
    c := e.control_id
    e.status == "pass"
    e.digest == input.artifact_digest
    e.fresh == true
    e.provenance_verified == true
    e.population_complete == true
}

allow if {
    is_string(input.artifact_digest)
    startswith(input.artifact_digest, "sha256:")
    count(input.artifact_digest) == 71
    input.schema_valid == true
    input.approval_verified == true
    count(required_controls - passed) == 0
}
```

```rego
package bank.release_test
import rego.v1
import data.bank.release

digest := "sha256:aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"

valid_input := {
    "schema_valid": true,
    "approval_verified": true,
    "artifact_digest": digest,
    "evidence": [{
        "control_id": c, "status": "pass", "digest": digest,
        "fresh": true, "provenance_verified": true,
        "population_complete": true
    } | some c in {"IAM-01", "SDLC-01", "LOG-01", "RES-01"}]
}

test_valid if { release.allow with input as valid_input }
test_missing if {
    not release.allow with input as {"artifact_digest": digest}
}
test_no_approval if {
    not release.allow with input as object.union(valid_input, {"approval_verified": false})
}
```

Run `opa test . -v` and evaluate using `opa eval --fail --data policy.rego --input release.json 'data.bank.release.allow == true'`. Validate strict input schema separately, reject contradictory/duplicate evidence records for the same control/scope, validate digest hex, enforce policy version and freshness from trusted times, and require a valid deployment signature. A decision must be bound to exact artifact, target environment, controls and expiry; recheck at deployment to address TOCTOU. This simplified policy does not itself perform signature validation or inspect cloud resources.

### 5.9 Azure Policy and management-group governance

Illustrative definition rule for public IP resources (not a complete private-network baseline):

```json
{
  "mode": "All",
  "displayName": "Deny creation or update of public IP resources",
  "policyRule": {
    "if": {"field": "type", "equals": "Microsoft.Network/publicIPAddresses"},
    "then": {"effect": "deny"}
  }
}
```

Place the definition in a test management group or subscription; initially use an audit effect or non-enforcing assignment to discover impact. Test create/update behavior, inheritance, excluded scope, exemption expiry, existing resources and break-glass procedures. Before production enforcement identify approved internet ingress designs and dependencies; blanket denial is not universally appropriate. Additional policies must cover public access properties of PaaS services, approved regions, diagnostics, encryption settings and identity configuration. Use policy aliases documented for each resource provider. Record initiative and assignment IDs, version, effective scope, policy evaluation time and remediation status. A compliant resource count is not the same as compliant obligations.

### 5.10 Kubernetes native policy example

Use a disposable namespace with Pod Security Admission enforcement for restricted workloads. Pin the policy version to the cluster-supported baseline adopted by the bank; `latest` is convenient for labs but may change after upgrades.

```yaml
apiVersion: v1
kind: Namespace
metadata:
  name: governance-lab
  labels:
    pod-security.kubernetes.io/enforce: restricted
    pod-security.kubernetes.io/audit: restricted
    pod-security.kubernetes.io/warn: restricted
```

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: restricted-negative-test
  namespace: governance-lab
spec:
  containers:
    - name: synthetic
      image: registry.k8s.io/pause:3.10
      securityContext:
        privileged: true
```

Run server-side dry-run (`kubectl apply --dry-run=server -f negative.yaml`) against the authorized test cluster; expect denial. The example uses a public tag only for a non-executed negative admission test; pin approved digests for real workloads. Positive test: use a reviewed non-root image with `runAsNonRoot`, `allowPrivilegeEscalation: false`, dropped capabilities and RuntimeDefault seccomp, then dry-run. Test namespace label modification authorization, admission exclusions, ephemeral containers, upgrades and existing resources. Network policies need a compatible CNI and explicit traffic tests.

### 5.11 Supply chain governance and release gates

Require source branch protection, distinct reviewer, reproducible or verifiable builds where practical, locked dependencies, SCA, secret scanning, SAST, container and IaC assessment, SBOM, signed provenance and artifact digest verification. SBOM describes components; it neither proves safety nor proves absence of undeclared dependencies. Generate SPDX or CycloneDX using a reviewed tool; reconcile with deployed image content and update vulnerability intelligence continuously. VEX assertions need product/version scope, rationale, issuer and expiry; never trust unverified claims from untrusted suppliers.

Example internal remediation targets (not regulatory requirements): actively exploited critical exposure: immediate escalation and containment, target patch within 24 hours; other critical: 7 days; high: 30 days; medium: 90 days. Consider exploitability, reachability, exposure, privilege, compensating controls, business impact and contract/regulatory deadlines. A newer scanner result can reopen a previously closed finding. Start SLA at defined detection/validation event and record any approved pause without erasing age. Track overdue risk-weighted backlog.

### 5.12 Integrated laboratory workbook

Each laboratory has synthetic data, expected evidence and explicit failure criteria. Execute only within approved isolated environments. Record environment versions, command output, artifact digests, test timestamps and cleanup; these are proposed exercises, not executed results.

| Lab | Objective and setup | Actions / negative case | Acceptance and evidence |
|---|---|---|---|
| L01 | Governance charter | Define board, first/second/third-line roles; inject conflicting RACI | One accountable role, no audit operation; charter and review |
| L02 | Risk register | Model RSK-001; omit owner or treatment | Validation rejects incomplete risk; export scoped register |
| L03 | FAIR simulation | Run Python model with alternative frequency/severity assumptions | Report mean, p95 and sensitivity; preserve seed and assumptions |
| L04 | Regulatory mapping | Map IAM-01 to three frameworks; mark partial mapping | Uncovered clauses remain visible; reviewer sign-off |
| L05 | Regulatory change | Add fictional new effective requirement | Owner, impact, deadline and historical version retained |
| L06 | OPA release gate | Run Rego tests; remove evidence or change digest | Denial on missing/stale/mismatched input; decision record |
| L07 | Azure Policy | Sandbox audit then deny public IP test | Expected allowed/denied results; assignment/scope evidence |
| L08 | Kubernetes admission | Apply namespace labels; dry-run negative/positive pod | Privileged pod rejected; allowed test recorded |
| L09 | Governance API | Valid synthetic role, cross-tenant request, missing role | Only in-scope authorized request succeeds; trace and HTTP status |
| L10 | Maker-checker | Two distinct checkers race; maker attempts approval | One approval/outbox event; self-approval rejected |
| L11 | Exception expiry | Fake clock; expired and revoked exception | Denial at expiry boundary; no stale cache bypass |
| L12 | Redis isolation | Two tenants share logical control; flush cache/interrupt Redis | No cross-tenant data; dashboard degrades safely |
| L13 | Outbox recovery | Crash after send before mark, before completion | Repeat delivery produces one logical effect; reconciliation |
| L14 | Evidence integrity | Modify artifact, delete manifest, replay old record | Verification fails and alert generated; signed manifest |
| L15 | Supplier governance | Assess fictional critical SaaS; missing exit plan | Onboarding held pending remediation; documented decision |
| L16 | SBOM and vulnerability SLA | Build sample image, scan known fixture, update package | Same artifact retest, finding closed only after verification |
| L17 | Privilege review | Seed terminated user, orphan service principal, shared maker/checker | Revoke or escalate; evidence includes full population |
| L18 | Privacy lifecycle | Synthetic retention records, legal hold, cross-border transfer review | Eligible data removed, holds preserved, scope documented |
| L19 | Recovery and resilience | Restore isolated database and replay synthetic queue | Measured RTO/RPO, zero unreconciled financial difference |
| L20 | Continuous controls | Stop evidence collector and change policy baseline | Status becomes Unknown/Stale, alert and owner action |
| L21 | Executive dashboard | Inject stale results, exemptions and missing inventory | Denominator transparent; no false green score |
| L22 | Integrated Phase 04 | Run threat model to signed release and incident tabletop | End-to-end trace and independent release recommendation |

Suggested sequence: L01–L05 establish governance data; L06–L14 implement enforcement and evidence; L15–L18 extend scope; L19–L22 validate operation and independence. For every lab record prerequisites, actual results, deviations and teardown. Do not grant production administrator access merely to run a lab.

## 06 — Enterprise banking scenarios

### 6.1 Payment approval and segregation of duties

A bank permits a maker to propose a transfer, a checker to approve the exact beneficiary/amount/currency/value-date payload, and a separate settlement service to execute authorized instructions. A reconciliation team compares core ledger, payment processor and settlement records independently of the transaction creator. Human identities are unique; privileged override is controlled and monitored. Role assignments cannot make a person both maker and checker of the same instruction; static role separation and dynamic transaction separation are complementary.

```mermaid
sequenceDiagram
 participant M as Maker
 participant A as Payment API
 participant D as SQL ledger
 participant C as Checker
 participant S as Settlement worker
 participant R as Independent reconciliation
 M->>A: Propose payment
 A->>D: Save immutable proposal digest
 C->>A: Approve exact proposal
 A->>D: Atomic approval and outbox
 D-->>S: Committed instruction via dispatcher
 S->>D: Idempotent execution record
 R->>D: Compare ledger and external settlement
 R-->>R: Escalate discrepancies
```

Financial invariants: sum of debits and credits per currency equals zero for balanced journals; every posted payment has a valid authorization and stable idempotency key; approvals bind to immutable content; no cross-tenant postings; reversal is a new authorized entry rather than silent history edit. If FX is involved, explicitly model currency legs, rounding and balancing accounts. Reconciliation uses independent source and completeness checks, not the same derived table as both sides. Any unexplained mismatch is a release blocker for financial correctness.

### 6.2 Privileged identity governance

Maintain inventory of human, application, managed and emergency identities. Use least privilege, PIM/JIT where supported, time-bounded access, explicit privileged roles, access review and revocation. Joiner/mover/leaver processing must include cloud, databases, CI/CD, vendor accounts and service identities. Reviewer receives current entitlements, usage signals, ownership and conflict information; failure to respond triggers defined action rather than silent approval. Break-glass accounts have independently tested access, strong protection, monitoring and controlled post-use review; do not design them to depend on the exact failing identity service they mitigate.

Example: 120 privileged identities, 118 reviewed and approved/revoked with evidence, two unresolved. Review completeness 98.33%, not 100%. If either is a high-risk production administrator past deadline, escalate regardless of percentage. Test revocation by attempting an authorized synthetic action after expiry; account for token lifetime and propagation, and define maximum revocation latency.

### 6.3 Third-party and outsourcing governance

Classify suppliers by service criticality, data sensitivity, privileged access, materiality, substitutability, location and subcontractor dependencies. Conduct due diligence on security practices, incident response, continuity, financial health, vulnerability management, assurance reports and known findings. Examine SOC 2 scope, period, subservice organization treatment, complementary user entity controls and exceptions; a clean report does not automatically cover the contracted service.

Contract controls: information security obligations, data processing terms and permitted locations, notification and escalation, audit/access rights, subcontracting restrictions, recovery objectives, data return/deletion, exit assistance and ongoing evidence. Compliance determines applicable MAS obligations [R17]. Maintain an outsourcing register and supplier dependency map. Test exit using data export, restored service and alternative operational procedure; a slide deck is not an exit test. Monitor financial and geographic concentration as well as shared cloud/identity dependencies.

| Supplier condition | Decision | Evidence |
|---|---|---|
| Critical processor with missing audit rights | Escalate; do not silently onboard | Legal review and negotiated contract |
| Vendor report excludes required region | Assess gap and request additional evidence | Scope comparison |
| Subprocessor changes | Reassess impact and contractual notification | Updated register and review |
| Shared IdP across recovery sites | Test common-mode outage | Recovery exercise |
| Terminated provider retains backups | Enforce agreed retention/deletion and verify | Deletion attestation plus contractual review |

### 6.4 Data governance and privacy

Catalog business data, lineage, purpose, steward, classification, retention, legal basis, permitted recipients, transfers and deletion mechanisms. Classification drives encryption, access, monitoring, backups and masking. Distinguish controller/processor or organization/data intermediary responsibilities as applicable. Conduct DPIAs where required, and privacy risk reviews for high-risk changes. Handle access/correction and other applicable rights through verified identity and scoped search. Reconcile deletion with statutory retention, financial record requirements, legal hold and backups; document exceptions and restore-time deletion handling.

Example privacy incident: analytics exporter emits synthetic customer identifiers into logs. Stop leakage, preserve minimized evidence, assess data and recipients, run separate MAS/PDPA/GDPR applicability workflows, determine notification obligations, remediate allowlisted logging and retest. Avoid starting all clocks at the same event by assumption. Record awareness, determination, escalation and notification times separately.

### 6.5 Operational resilience and disaster recovery governance

Business continuity planning sustains critical business services, while disaster recovery restores technology and data. Operational resilience focuses on delivering important services through disruption, including dependencies, people, processes and third parties. Define business impact tolerance separately from technical RTO/RPO. Map dependencies, test severe but plausible scenarios and evaluate cumulative disruption, customer impact and manual fallback capacity.

Example: payments RTO 60 minutes, RPO 5 minutes, business impact tolerance 120 minutes (illustrative, not MAS mandates). A test takes 12 minutes to detect, 8 to decide, 25 to restore and 20 to reconcile: total 65 minutes, misses RTO even though infrastructure restoration takes only 25. Restore point 3 minutes before disruption meets technical RPO; all acknowledged payment obligations must still be recovered or independently reconciled. A backup success metric is not restore evidence. Test ransomware-isolated restore, identity outage, region failover, supplier exit and simultaneous workload peaks. Avoid recovery actions that bypass dual control or corrupt ledgers.

## 07 — Performance, security and operations

### 7.1 Evidence pipeline capacity calculations

Assume 2,000 resources, 40 applicable controls/resource, hourly observations: 80,000 observations/hour, 22.22/second average. At 2 KB per record, 160 MB/hour, 3.84 GB/day and 345.6 GB for 90 days (decimal units), before compression, indexing, replication and manifests. At 5× peak, 111.1/s and 222.2 KB/s. Deduplication may reduce physical storage but must preserve assessment-period evidence and exception history. Partition by tenant/time, batch writes and separate large evidence objects from indexed metadata.

If 12 workers each process 10 observations/s, peak utilization is 111.1/120 = 92.6%; capacity headroom is thin. To target at most 70% utilization, ceil(111.1/(10×0.7)) = 16 workers. Verify actual service quotas, DB contention, collector fan-out and retry amplification; this is a simplified throughput model. A 100,000-message backlog with 160/s processing and 22.22/s arrivals drains in about 726 seconds (12.1 min), assuming constant rates and no failures. At 111.1/s arrivals it takes 34.1 min. Track oldest message age, not only count.

### 7.2 Policy latency and availability

Illustrative serial request: base p50 latency 20 ms, local rule 0.3 ms, remote PDP median 8 ms. The deterministic component estimate is 20.3 vs 28 ms; measured end-to-end percentiles require benchmark, not addition of marginal percentiles. At 1,000 requests/s, 0.3 ms CPU evaluation consumes approximately 0.3 CPU-seconds/s (0.3 core equivalent), excluding overhead. A remote PDP with mean service time 8 ms sees approximately 8 in-flight requests on average by Little's Law (L=λW), not a thread count requirement. If a synchronous PDP and API each have 99.9% independent availability, combined availability is 0.999² = 99.8001%; correlated failures invalidate independence. Define fail-closed paths, signed local policy distribution, safe degraded behavior and explicit outage budgets.

Benchmark matrix: baseline/no external PDP; embedded policy; remote PDP cold/warm; high concurrency; network delay; policy reload; collector backlog; SQL failover; cache outage; recovery. Measure p50/p95/p99 end-to-end, throughput, CPU, memory, SQL waits, queue age, decision error rate, stale-evidence rate and unauthorized success count. Use representative synthetic workloads, identical artifacts, warmed and cold runs, multiple repetitions and confidence ranges. No benchmark was run for this guide.

### 7.3 Security KPIs, KRIs and KCIs

KPI measures performance toward an objective, KRI measures exposure or changing risk, KCI measures control operation/effectiveness. A metric can serve different roles depending on interpretation. Assign a definition, denominator, data owner, refresh time, target, escalation threshold and action. Example thresholds are internal proposals, not mandates.

| Metric | Type | Calculation | Example trigger/action |
|---|---|---|---|
| Critical remediation on time | KPI | 48/50 due findings closed in SLA = 96% | Below 98%: owner review |
| Unresolved exploited critical issues | KRI | Count of validated exposed issues | Any: immediate escalation |
| Privileged reviews complete | KCI | 118/120 = 98.33% | Any overdue critical role: escalation |
| Inventory reconciliation | KCI | 990/1,000 assets matched = 99% | Investigate unmatched population |
| Evidence freshness | KCI | 880/1,000 required assessments fresh = 88% | Below 95%: collector action |
| Exception expiry breaches | KRI | Expired active exceptions count | Any: revoke and investigate |
| Recovery objective met | KCI | Successful drills/required drills | Critical service failure: red |
| Policy adoption | KPI | Enforced eligible services/eligible services | Track unknown eligibility separately |
| Financial reconciliation | KCI | Unexplained variance per currency and count | Any material or unexplained variance: escalate |
| Supplier concentration | KRI | Critical services sharing provider/total | Scenario stress test, not count alone |

### 7.4 Coverage and effectiveness calculations

Inventory: 1,000 applicable control instances. Fresh assessed: 880; of these 810 pass, 70 fail. Remaining 120 = 60 stale, 40 unknown/unassessed, 20 approved exceptions with no fresh passing evidence. Assessment coverage 88%; assessed pass rate 810/880 = 92.05%; evidenced effective coverage 810/1,000 = 81%. Exception rate 2%; exceptions do not become passing results. Report each category without overlap by defining status precedence; track exception metadata separately where exceptions also have assessments. An obligation is fulfilled only if all required mappings and applicable conditions are satisfied, not if its average control score is high.

Risk-weighted coverage example: critical 100 instances weight 5, 90 pass; high 300 weight 3, 260 pass; other 600 weight 1, 460 pass. Weighted effective coverage = (450+780+460)/(500+900+600) = 84.5%. Critical 10 failures still require individual treatment. Weights are prioritization assumptions, not estimated monetary loss. Avoid multiplying uncalibrated control scores to derive residual risk.

Control detection test: 96 of 100 labeled violations detected; 4 missed; 9 of 900 labeled benign cases falsely alerted. Recall 96%, precision 96/105 = 91.43%, false positive rate 1%. Test representativeness and base-rate shift matter. If zero failures in 100 independent representative samples, one-sided 95% upper failure probability is about 2.95% (1−0.05^(1/100)); zero observed failures does not prove zero defects. Judgmental audit samples cannot claim these statistical confidence bounds without appropriate sampling assumptions.

### 7.5 Executive dashboard and maturity

| Dimension | Current example | Target | Management action |
|---|---|---|---|
| Critical payment control | 90/100 effective | 100% required | Hold affected releases, review ten gaps |
| Supplier exit readiness | 3/5 exercised | 5/5 | Fund and schedule two exit tests |
| Evidence freshness | 88% | 95% | Resolve collector and inventory gaps |
| Recovery exercise | 65 min / 60 min RTO | Within RTO | Reduce detection/reconciliation delays |
| Residual annual modeled loss | SGD 150k mean | Within delegated scenario appetite | Review tail loss and assumptions |

An internal maturity rubric: 0 absent; 1 ad hoc; 2 defined; 3 consistently implemented; 4 measured; 5 continuously improved. Require observable criteria and independent evidence for each level. Do not equate this rubric with NIST CSF Tiers, COBIT capability levels, ISO certification or regulatory approval. Use current/target profiles by domain and funded improvement roadmap rather than an unweighted enterprise average.

### 7.6 OpenTelemetry and continuous control monitoring

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;
using OpenTelemetry.Metrics;
using OpenTelemetry.Trace;
var source = new ActivitySource("Bank.Governance");
var meter = new Meter("Bank.Governance");
var decisions = meter.CreateCounter<long>("governance.decisions");
var duration = meter.CreateHistogram<double>("governance.decision.duration", "ms");
// Register on service collection before host build:
services.AddOpenTelemetry()
    .WithTracing(t => t.AddSource("Bank.Governance")
        .AddAspNetCoreInstrumentation().AddOtlpExporter())
    .WithMetrics(m => m.AddMeter("Bank.Governance").AddOtlpExporter());
// Within a decision handler:
using var activity = source.StartActivity("evaluate-control");
var started = Stopwatch.GetTimestamp();
// Evaluate authoritative inputs here, then record bounded outcome tags.
decisions.Add(1, new KeyValuePair<string,object?>("outcome", "deny"));
duration.Record(Stopwatch.GetElapsedTime(started).TotalMilliseconds);
```

This excerpt assumes the referenced instrumentation packages and DI context. Keep labels low cardinality: control family, environment, outcome; avoid customer IDs, payment IDs and secrets. Trace IDs may correlate restricted audit records but are not authorization or durable evidence. Sampled traces cannot prove audit completeness; write mandatory audit events through a durable, separately controlled path. Monitor collector heartbeat, expected vs observed populations, policy revision mismatch, data quality, clock skew, queue age, DLQ and evidence signature errors. Alert on missing assessments. Use event time and ingestion time separately; never silently treat late data as on-time evidence.

### 7.7 Operational cadence and escalation

Daily: triage critical findings, expiring exceptions, missing telemetry, unauthorized changes and reconciliation mismatches. Weekly: risk treatment backlog, policy drift, vendor changes and release exceptions. Monthly: control owner attestations, risk trends, SLA breaches, inventory reconciliation. Quarterly or risk-based: independent samples, privileged access reviews, supplier reviews and recovery drills. Annually or on material change: risk appetite review, scope/applicability, major assessment and strategy. Actual frequencies must satisfy governing obligations and risk. Regulatory incident deadlines override ordinary meeting cadence.

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred design |
|---|---|---|
| Compliance spreadsheet as sole control | No runtime guarantee | Link obligations to enforcement and evidence |
| CISO owns every business risk | Accountability displaced | Business owner with second-line challenge |
| Internal audit approves daily releases | Independence impaired | Independent evaluation, not operation |
| One universal framework score | Scope and obligations obscured | Canonical controls and exact applicability |
| Treat certification as complete security | Unexamined systems and attack paths | Scope-aware risk assessment and testing |
| Copy framework clauses without version | Wrong effective requirement | Versioned obligation catalog |
| Dashboard turns Unknown into Pass | False assurance | Explicit unknown/stale/fail status |
| Permanent exception | Risk debt accumulates | Time-bounded scope and verified remediation |
| Self-approved exception | Conflict of interest | Maker-checker and delegated authority |
| CVSS-only SLA | Business exposure ignored | Exploitability, reachability and impact |
| SBOM only at release | New vulnerabilities missed | Continuous matching to deployed inventory |
| Scanner success despite collection error | False green release | Validate exit codes, scope and freshness |
| Mutable artifact tag | Evidence applies to wrong artifact | Digest and signed provenance |
| Policy applies after deployment only | Prohibited change already live | Preventive admission plus runtime checks |
| Admin can edit evidence and hashes | Tamper protection meaningless | Independent immutable store and verification |
| Audit everything indiscriminately | Privacy, cost and alert overload | Purpose-limited structured events |
| Cache final access decision indefinitely | Revocation bypass | Authoritative check at state transition |
| Assume exactly-once messaging | Duplicate financial effects | Inbox/outbox and durable idempotency |
| Restore infrastructure only | Unreconciled business records | Restore and business reconciliation |
| Vendor questionnaire only | Unverified assertions | Scoped evidence and exit exercise |
| Compliance exception overrides law | Regulatory breach | Legal applicability and competent authority |
| Central policy with no outage plan | Availability/security conflict | Tested safe degraded mode |

## 09 — Testing and validation

### 9.1 Assurance strategy

Build an assurance case with claim, argument, evidence and defeaters. Example claim: only independently approved payment instructions can be settled. Argument: valid identities, tenant scoping, immutable proposal, separate human approval, atomic transition, idempotent settlement and independent reconciliation. Evidence: threat model, negative identity tests, SQL concurrency tests, deployment digest, privileged bypass assessment and reconciliation drills. Defeaters: shared credentials, privileged direct DML, stale policy, compromised deployment pipeline and incomplete external data. Close or explicitly treat each defeater. Guide 14 provides the testing method; this guide defines ownership and release authority.

Use unit tests for pure rules, integration tests for real dependencies, contract tests for message and evidence schemas, policy tests for allowed/denied outcomes, end-to-end tests for workflow and independent review for governance claims. Test synthetic inputs only in authorized environments. A control owner cannot certify their own control as independently effective.

```csharp
// xUnit excerpt using ExceptionRequest, ReviewAuthority, ExceptionRules from 5.2.
[Fact]
public void Expiry_and_self_approval_are_denied()
{
    var now = new DateTimeOffset(2026, 12, 13, 0, 0, 0, TimeSpan.Zero);
    var r = new ExceptionRequest(Guid.NewGuid(), "tenant-a", "IAM-01",
        "resource-a", "issuer:maker", "digest", true, true, 1000m,
        now.AddDays(1));
    var a = new ReviewAuthority("issuer:checker", "tenant-a", 2000m, true);
    Assert.True(ExceptionRules.CanApprove(r, a, now));
    Assert.False(ExceptionRules.CanApprove(r with { ExpiresAt = now }, a, now));
    Assert.False(ExceptionRules.CanApprove(r, a with { SubjectId = r.RequesterId }, now));
    Assert.False(ExceptionRules.CanApprove(r, a with { TenantId = "tenant-b" }, now));
    Assert.False(ExceptionRules.CanApprove(r with { LegallyPermissible = false }, a, now));
}
```

### 9.2 Verification catalog

| ID | Control test | Expected result |
|---|---|---|
| V01 | Missing accountable risk owner | Registration rejected |
| V02 | Conflicting RACI accountability | Review required |
| V03 | Auditor assigned operational approval | Independence finding |
| V04 | Above-delegation acceptance | Escalated, not approved |
| V05 | Mandatory obligation marked exempt by internal owner | Rejected |
| V06 | Superseded obligation queried historically | Original version returned |
| V07 | Partial mapping | Remaining gap visible |
| V08 | Missing asset inventory | Unknown status, escalation |
| V09 | Invalid JWT issuer/audience | Denied |
| V10 | Expired JWT | Denied |
| V11 | Missing reviewer role | Denied |
| V12 | Cross-tenant resource | No data or mutation |
| V13 | Maker checks own request | Denied |
| V14 | Distinct account linked to same human | Denied or escalated |
| V15 | Changed proposal digest | Stale approval rejected |
| V16 | Two concurrent approvals | Exactly one committed transition |
| V17 | Privilege revoked before authoritative decision | Denied according to revocation contract |
| V18 | Exception expired exactly at evaluation instant | Denied |
| V19 | Exception scope mismatch | Denied |
| V20 | Missing compensating control evidence | Denied |
| V21 | Unapproved exception renewal | Denied |
| V22 | Redis unavailable | No authorization bypass |
| V23 | Stale Redis snapshot | Mark stale; authoritative check unchanged |
| V24 | Outbox transaction rollback | No committed event |
| V25 | Dispatch crash after send | Duplicate handled idempotently |
| V26 | Consumer crash after commit | Re-delivery has no duplicate effect |
| V27 | Malformed message | Quarantined/DLQ with alert |
| V28 | Missing evidence artifact | Unknown/fail, not pass |
| V29 | Changed evidence digest | Verification failure |
| V30 | Invalid evidence signature | Verification failure |
| V31 | Stale observation replay | Not eligible for release |
| V32 | Artifact digest mismatch | Release denied |
| V33 | Untrusted CI input | Release denied |
| V34 | Required evidence omitted | Release denied |
| V35 | Contradictory evidence | Schema/aggregation rejects |
| V36 | OPA unavailable | Defined safe failure behavior |
| V37 | Prohibited Azure resource creation | Denied in enforcing scope |
| V38 | Existing noncompliant resource | Detected and tracked |
| V39 | Expired Azure exemption | Reassessment and remediation |
| V40 | Privileged Kubernetes pod | Admission rejects |
| V41 | Unauthorized namespace label change | RBAC denies |
| V42 | Policy upgrade | Baseline regression tests pass |
| V43 | Missing SBOM | Release denied |
| V44 | Newly disclosed critical vulnerability | Finding and SLA initiated |
| V45 | Unverified VEX assertion | Not accepted as closure |
| V46 | Patch retest against old artifact | Closure rejected |
| V47 | Orphan workload identity | Review/remediation |
| V48 | Overdue privileged review | Escalation |
| V49 | Supplier scope missing critical service | Gap recorded |
| V50 | Untested supplier exit | Material risk escalation |
| V51 | Customer data in logs | Detection, containment, remediation |
| V52 | Retention deletion under valid legal hold | Hold preserved |
| V53 | Unauthorized evidence read | Denied and audited |
| V54 | Evidence collector stops | Freshness alert and Unknown/Stale |
| V55 | Clock skew beyond tolerance | Evidence flagged |
| V56 | Missing mandatory audit event | Reconciliation failure |
| V57 | Disaster restore exceeds RTO | Drill failed and action assigned |
| V58 | Ledger differs from settlement | Financial release blocker |
| V59 | Duplicate settlement event | No duplicate posting |
| V60 | Regulatory change effective before implementation | Escalation and treatment |
| V61 | Different privacy notification clocks | Each deadline tracked separately |
| V62 | Dashboard denominator excludes unknowns | Metric validation fails |
| V63 | Break-glass exercised | Authorized access, alert, review and revocation |
| V64 | Governance plane outage | Safe degraded mode, no unauthorized operation |

### 9.3 Evidence review and sampling

Define population and period before selection. Reconcile source inventory against observed records. For automated controls, assess configuration and changes, verify execution coverage and inspect failures. For manual controls, sample decisions across operators, criticality, periods and exceptions; risk-targeted selection complements random sampling but does not support identical statistical claims. Document evidence sufficiency, appropriateness, exceptions, root cause, severity, owner and closure criteria. Retest against the corrected artifact and environment, not the original finding alone.

### 9.4 Acceptance criteria and release gate contract

Release only if required controls for the exact scope have passed with valid evidence, mandatory prohibitions are satisfied, unresolved findings are within authorized policy, exceptions are legally permissible and unexpired, financial invariants hold, recovery and operational readiness are acceptable, and approvers are authorized and distinct where required. Unknown evidence on a mandatory gate blocks release. Emergency changes use an explicitly authorized, logged path with bounded scope and retrospective review; they do not bypass non-waivable requirements. Record rejected attempts and reconcile deployment inventories to approved digests.

## 10 — Production readiness checklist

The following checks are proposed acceptance gates; checking a box requires evidence, not merely a policy document.

### Governance and risk

- [ ] G01 — Board-approved appetite and delegation current.
- [ ] G02 — Every critical service has an accountable owner.
- [ ] G03 — Three Lines roles and independence documented.
- [ ] G04 — RACI conflicts resolved.
- [ ] G05 — Risk scenarios have impact and time horizon.
- [ ] G06 — Residual risk and uncertainty evaluated.
- [ ] G07 — Aggregate and concentration risks reviewed.
- [ ] G08 — Risk decisions and treatment funding recorded.

### Obligations and controls

- [ ] G09 — Legal entity and licence scope established.
- [ ] G10 — Applicable notices and effective dates reviewed.
- [ ] G11 — Framework versions recorded.
- [ ] G12 — Obligation mappings reviewed and gaps visible.
- [ ] G13 — Control design and operation independently evaluated.
- [ ] G14 — Inherited controls and dependencies verified.
- [ ] G15 — Regulatory change owners and deadlines assigned.
- [ ] G16 — No internal waiver of mandatory obligations.

### Identity and financial integrity

- [ ] G17 — Unique human and workload identities inventoried.
- [ ] G18 — Privileged access time bounded and reviewed.
- [ ] G19 — Joiner mover leaver controls tested.
- [ ] G20 — Break-glass access independently exercised.
- [ ] G21 — Tenant scoping tested at durable boundary.
- [ ] G22 — Maker-checker and payload binding enforced.
- [ ] G23 — Idempotent financial execution verified.
- [ ] G24 — Independent reconciliation passed.

### Platform and supply chain

- [ ] G25 — Management group hierarchy and assignments approved.
- [ ] G26 — Azure Policy enforcement and remediation tested.
- [ ] G27 — Kubernetes admission and RBAC verified.
- [ ] G28 — Network and workload identity baselines tested.
- [ ] G29 — Infrastructure changes traceable to reviewed IaC.
- [ ] G30 — SBOM tied to exact artifact digest.
- [ ] G31 — Provenance and deployment signatures verified.
- [ ] G32 — Vulnerability SLAs and retest workflow active.

### Evidence and exceptions

- [ ] G33 — Evidence schema and population completeness validated.
- [ ] G34 — Evidence signatures and immutable retention verified.
- [ ] G35 — Restricted evidence access reviewed.
- [ ] G36 — Exception scope and expiry enforced.
- [ ] G37 — Compensating controls independently tested.
- [ ] G38 — Expired exceptions automatically excluded.
- [ ] G39 — No stale cache authorization bypass.
- [ ] G40 — Outbox and inbox reconciliation tested.

### Suppliers and privacy

- [ ] G41 — Critical supplier inventory reconciled.
- [ ] G42 — Outsourcing applicability and materiality assessed.
- [ ] G43 — Contractual audit access and exit terms reviewed.
- [ ] G44 — Subprocessor and concentration risks assessed.
- [ ] G45 — Supplier exit exercise evidenced.
- [ ] G46 — Data classification and lineage current.
- [ ] G47 — Privacy retention and legal holds tested.
- [ ] G48 — Notification decision clocks configured independently.

### Resilience and operations

- [ ] G49 — Business impact tolerance and RTO/RPO approved.
- [ ] G50 — Critical dependency map complete.
- [ ] G51 — Restore and reconciliation drills passed.
- [ ] G52 — Safe policy outage behavior tested.
- [ ] G53 — Telemetry collector failure alerts tested.
- [ ] G54 — Dashboard includes unknown and stale population.
- [ ] G55 — Security incident escalation exercised.
- [ ] G56 — Continuous monitoring owners and cadence defined.

### Release and independent assurance

- [ ] G57 — Exact artifact and environment bound to approval.
- [ ] G58 — Mandatory negative tests passed.
- [ ] G59 — No unresolved critical release blockers.
- [ ] G60 — Emergency change workflow exercised.
- [ ] G61 — Architecture review conditions closed or authorized.
- [ ] G62 — Independent assurance recommendation recorded.
- [ ] G63 — ADR and rollback plan approved.
- [ ] G64 — Post-release evidence and review scheduled.

## 11 — Architecture Decision Record: ADR-SEC-015

**Title:** Adopt federated enterprise security governance with a canonical control catalog and continuous evidence-based assurance.

**Status:** Proposed reference decision; requires institutional approval. **Date:** 2026-12-13. **Decision owners:** enterprise architecture, business risk owners and security leadership, with compliance challenge and independent audit consultation on assurance boundaries.

### Context

A regulated multi-team banking platform must maintain traceability from obligations and threat models to technical controls and production evidence. Manual audits alone are slow, duplicate effort and may miss drift. Pure automation cannot determine every legal or governance obligation. A centralized decision engine can introduce a common-mode outage; decentralized policies can diverge. Payment correctness must remain authoritative at the durable transaction boundary.

### Options

| Option | Benefits | Drawbacks | Decision |
|---|---|---|---|
| Manual periodic compliance | Low initial integration effort | Stale evidence, poor coverage, repetitive audit | Reject as sole model |
| Fully centralized synchronous policy | Uniform decisions | Latency, common-mode outage, bottleneck | Use selectively |
| Federated control ownership with shared catalog and evidence | Local expertise, consistent baselines, traceability | Integration and ownership discipline | Adopt |
| Completely autonomous domains | Fast local decisions | Control divergence and weak aggregate risk view | Reject for critical shared controls |

### Decision

Adopt a hub-and-spoke model: centrally versioned common controls and obligations, delegated service ownership, independent challenge, policy-as-code for reliable technical checks, authoritative business invariants in applications/databases, signed release decisions, separately protected evidence, runtime drift monitoring, scoped exceptions and independent assurance. Use Azure Policy and Kubernetes admission for infrastructure, OPA where portable structured decisions justify it, SQL Server for transactional invariants, Redis for non-authoritative summaries, Service Bus with outbox/inbox for asynchronous evidence, and OpenTelemetry for correlation rather than mandatory audit completeness.

### Consequences and trade-offs

Benefits include reusable evidence, faster impact analysis, reduced duplicate assessments, explicit residual risk and stronger release decisions. Costs include catalog maintenance, collector reliability, storage retention, policy testing, integration latency, training and independent review. The governance control plane becomes security-sensitive and requires its own threat model, supply chain controls, recovery tests and privileged access governance. Avoid single points of failure on critical transaction paths. Manual controls remain necessary where judgments cannot be reliably automated.

### Implementation and review

Phase A: inventory, ownership, applicability and control catalog. Phase B: baseline policies, CI release gates and evidence schemas. Phase C: transactional approvals, outbox, immutable evidence and operational metrics. Phase D: supplier/privacy/recovery integration and independent assessment. Phase E: phased rollout with baseline comparison, exceptions and production monitoring. Review at least on material regulatory changes, major architecture changes, serious incidents or persistent gate failures; set a risk-based periodic review cadence. Rollback must restore a previously approved policy version without silently reauthorizing prohibited actions. Record migration, rollback and post-change evidence.

## 12 — Official technical references and handbook integration

### 12.1 Reference register

Use official publications as the authority; links are entry points, not a reproduction of licensed standards. The specific baselines below are selected for this guide, not a guarantee of the latest edition or legal applicability. MAS, ISO, NIST, Swift, PCI, GDPR and Microsoft/OPA references were checked through public search during preparation where surfaced; other official links are provided for follow-up verification. Confirm amendments, contractual scope and current editions before implementation.

| Ref | Official source | Purpose |
|---|---|---|
| R01 | [IIA Three Lines Model](https://www.theiia.org/en/content/position-papers/2020/the-iias-three-lines-model-an-update-of-the-three-lines-of-defense/) | Governance roles |
| R02 | [The Open Group — Open FAIR](https://www.opengroup.org/openfair) | Quantitative risk taxonomy and analysis |
| R03 | [ISO/IEC 27001:2022](https://www.iso.org/standard/27001) | ISMS requirements |
| R04 | [ISO/IEC 27002:2022](https://www.iso.org/standard/75652.html) | Control guidance |
| R05 | [NIST Cybersecurity Framework](https://www.nist.gov/cyberframework) | CSF 2.0 profiles and outcomes |
| R06 | [NIST RMF](https://csrc.nist.gov/projects/risk-management) | Risk management lifecycle |
| R07 | [NIST SP 800-53 Rev. 5](https://csrc.nist.gov/pubs/sp/800/53/r5/upd1/final) | Security/privacy controls and updates |
| R08 | [CIS Controls v8.1](https://www.cisecurity.org/controls/v8-1) | Safeguards |
| R09 | [ISACA COBIT](https://www.isaca.org/resources/cobit) | Governance and management framework |
| R10 | [AICPA SOC resources](https://www.aicpa-cima.com/resources/landing/system-and-organization-controls-soc-suite-of-services) | SOC reporting |
| R11 | [PCI SSC document library](https://www.pcisecuritystandards.org/document_library/?class=pcidss&doc=pci_dss) | PCI DSS v4.0.1 |
| R12 | [Swift CSP](https://www.swift.com/myswift/customer-security-programme) and [control cycle](https://www.swift.com/myswift/customer-security-programme/implement-controls) | CSCF and attestation |
| R13 | [MAS operational resilience](https://www.mas.gov.sg/regulation/operational-resilience), [cyber security](https://www.mas.gov.sg/regulation/cyber-security) | TRM, cyber hygiene and resilience instruments |
| R14 | [Defender for Cloud regulatory standards](https://learn.microsoft.com/en-us/azure/defender-for-cloud/assign-regulatory-compliance-standards) | Azure initiative assessments |
| R15 | [Singapore PDPA](https://sso.agc.gov.sg/Act/PDPA2012) | Legal text and breach notification |
| R16 | [GDPR official text](https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng/) | EU data protection |
| R17 | [MAS third-party risk management](https://www.mas.gov.sg/regulation/third-party-risk-management) | Outsourcing instruments |
| R18 | [OPA policy testing](https://www.openpolicyagent.org/docs/policy-testing) | Rego tests |
| R19 | [Azure Policy overview](https://learn.microsoft.com/en-us/azure/governance/policy/overview) | Resource governance |
| R20 | [Azure management groups](https://learn.microsoft.com/en-us/azure/governance/management-groups/overview) | Scope and inheritance |
| R21 | [Kubernetes Pod Security Admission](https://kubernetes.io/docs/concepts/security/pod-security-admission/) | Admission controls |
| R22 | [C# 14](https://learn.microsoft.com/en-us/dotnet/csharp/whats-new/csharp-14/) and [.NET 10](https://learn.microsoft.com/en-us/dotnet/core/whats-new/dotnet-10/overview) | Language/runtime |
| R23 | [ASP.NET Core authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/introduction) | Request authorization |
| R24 | [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency) | Optimistic concurrency |
| R25 | [SQL Server Audit](https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-database-engine) | Database audit |
| R26 | [Redis security](https://redis.io/docs/latest/operate/oss_and_stack/management/security/) | Cache security |
| R27 | [Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection) | Message deduplication |
| R28 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Telemetry |
| R29 | [SPDX](https://spdx.dev/) and [CycloneDX](https://cyclonedx.org/) | SBOM formats |
| R30 | [NIST SSDF](https://csrc.nist.gov/projects/ssdf) | Secure development governance |
| R31 | [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/) | Application verification |
| R32 | [Microsoft Azure immutable storage](https://learn.microsoft.com/en-us/azure/storage/blobs/immutable-storage-overview) | Evidence retention |

### 12.2 Phase 04 integration blueprint — all fifteen guides

The original roadmap's final reference architecture is incorporated here rather than creating an unnumbered replacement for the requested governance guide. The following titles identify the roadmap domains; the first fourteen guides are dependencies, not independently revalidated in this document.

| Guide | Security domain | SDLC deliverable | Runtime control / evidence | Governance linkage |
|---|---|---|---|---|
| 01 | Security Architecture & Threat Modeling | Trust boundaries, threats, security requirements | Threat coverage and architecture review | Risk scenarios and ARB |
| 02 | Identity & Authentication | Identity lifecycle, token validation, MFA | Authentication telemetry and reviews | IAM-02, lifecycle ownership |
| 03 | Authorization & Access Control | Permission model, tenant and resource rules | Denied access and maker-checker tests | IAM-01, FIN-01 |
| 04 | OAuth 2.0 & OpenID Connect | Client registration, flow and token contracts | Issuer/audience and scope tests | Identity standards and exceptions |
| 05 | API & Web Application Security | API threat controls and secure validation | Gateway/application security evidence | SDLC-01, release criteria |
| 06 | Cryptography & Key Management | Key hierarchy, encryption, rotation design | Key lifecycle and integrity verification | Data protection and ownership |
| 07 | Secrets & Workload Identity | Secretless access and rotation plans | Identity grants and credential lifecycle | Privilege and supplier reviews |
| 08 | Database & Data Security | Database authorization, encryption, audit | SQL audit and tenant integrity | DATA-01, FIN-01, LOG-01 |
| 09 | Zero Trust & Network Security | Segmentation and access paths | Network policy and flow evidence | Infrastructure baseline |
| 10 | Secure Software Supply Chain | SBOM, build provenance, signed artifacts | Deployed digest and vulnerability intelligence | SDLC-01, TPR-01 |
| 11 | Cloud & Container Security | IaC and hardened deployment topology | Azure Policy, admission and runtime posture | Infrastructure governance |
| 12 | Privacy & Data Governance | Data classification, purpose and retention | Privacy tests, access and deletion evidence | DATA-01, obligation register |
| 13 | Security Monitoring & Incident Response | Detection use cases and playbooks | SOC events, response timelines and forensics | LOG-01, notification and escalation |
| 14 | Security Testing & Assurance | Threat-control-test traceability and assurance cases | Negative tests and regression evidence | Release recommendation |
| 15 | Security Governance, Compliance & Continuous Assurance | Control catalog, risk decisions, reference architecture | Continuous assurance and independent audit | GOV-01, all control families |

### 12.3 Integrated banking reference architecture

```mermaid
flowchart TB
 subgraph GOV[Governance and assurance plane - Guide 15]
   R[Risk and obligation registry]
   P[Control catalog and policy repository]
   E[Independent evidence vault]
   A[Risk committee and independent assurance]
   R --> P
   E --> A
   A --> R
 end
 subgraph BUILD[Design and delivery - Guides 01, 10, 14]
   T[Threat model and architecture]
   B[Reviewed source and CI]
   G[Security tests and release gates]
   I[Signed artifact registry]
   T --> B --> G --> I
 end
 subgraph RUN[Banking runtime - Guides 02 to 09, 11 and 12]
   ID[Identity provider and MFA]
   GW[Private or approved API gateway]
   API[Payment API and authorization]
   DB[(SQL ledger and outbox)]
   RC[(Redis nonauthoritative cache)]
   SB[Service Bus]
   WK[Settlement and reconciliation workers]
   KV[Key vault and workload identity]
   ID --> GW --> API --> DB
   API --> RC
   DB --> SB --> WK
   WK --> DB
   KV --> API
   KV --> WK
 end
 subgraph OPS[Operations - Guides 13 and 14]
   MON[Security telemetry and SOC]
   IR[Incident response and recovery]
   CT[Continuous verification]
   MON --> IR --> CT
 end
 P --> G
 P --> API
 P --> CT
 I --> API
 API --> MON
 DB --> MON
 G --> E
 CT --> E
 IR --> R
```

Trust boundaries: customer/employee identity boundary, internet/API ingress, service-to-service authorization, legal-entity data partition, SQL transaction boundary, cloud management plane, artifact supply chain, supplier interfaces, and separate evidence/assurance administration. Each has explicit owner, data classification, threat scenarios, access policy, monitoring and recovery. Use private connectivity where appropriate, approved TLS and workload identity; no direct public database access. Separate production and nonproduction subscriptions and identities. Preserve an independently controlled evidence plane so operators cannot erase evidence of their own actions.

### 12.4 SDLC integration and hand-off gates

| Stage | Input → output | Primary guides | Gate owner and evidence |
|---|---|---|---|
| Discover | Business service → criticality, data and obligations | 01,12,15 | Business/compliance: scope and risk register |
| Design | Requirements → threat model, trust boundaries, ADRs | 01–09,11,12,15 | ARB: control design, residual risk |
| Build | Design → reviewed code, policies, IaC | 02–12,15 | Product/platform: review, unit tests |
| Verify | Artifact → negative, integration, financial tests | 05,08,10,11,14 | Control owner and independent reviewer: evidence |
| Release | Signed digest → approved target deployment | 10,11,14,15 | Delegated approver: scoped release decision |
| Operate | Deployment → inventory, telemetry and control results | 02–13,15 | Service owner: posture, drift and reconciliation |
| Respond | Incident → containment, recovery and notification | 06,07,08,12,13,15 | Incident commander/compliance: timelines and evidence |
| Improve | Findings → risk reassessment and architecture change | 01,14,15 | Business owner: treatment, verified closure |
| Retire | Service → revoked identities and lawful data disposition | 07,08,10,12,15 | Data/service owner: deletion, supplier exit and archival |

### 12.5 End-to-end traceability example

Business objective: prevent unauthorized high-value transfers. Threat T-PAY-01 (Guide 01): compromised maker account attempts to approve its own instruction. Control FIN-01 (Guide 03/08/15): distinct authorized human checker and immutable payload digest, enforced in SQL state transition. Identity assurance (Guides 02/04), API validation (05), signed approval evidence (06), workload identity (07), segmentation (09), signed artifact (10), admission policies (11), minimized audit fields (12), detection and escalation (13), concurrent negative tests (14). Governance requirement GOV-01 links risk RSK-001 to approved control versions, test results, deployed digest, owner and independent evidence. Release fails if self-approval, digest mismatch, duplicate execution, unknown critical evidence or unreconciled ledger variance occurs.

```mermaid
flowchart LR
 T[T-PAY-01 threat] --> R[RSK-001 risk]
 R --> C[FIN-01 control]
 C --> V[V13 V15 V16 V58 V59 tests]
 V --> E[Signed evidence manifest]
 E --> D[Scoped release decision]
 D --> M[Production telemetry and reconciliation]
 M --> F[Findings and incidents]
 F --> R
```

### 12.6 Phase 04 completion criteria and transition

The fifteen-guide set provides a reference architecture and engineering knowledge base, not proof that any institution meets compliance obligations. Before declaring an implementation ready, reconcile all guide titles and cross-references against the master roadmap; verify code and diagrams; select supported dependency versions; run integrated labs and negative tests; review legal mappings; measure baseline performance; assign control owners; obtain independent assurance; and close mandatory release blockers. Maintain a single control identifier catalog and ADR index across guides. Do not duplicate incompatible definitions of identity, tenant, financial approval or audit evidence.

Recommended next deliverable: `phase-04-security-engineering-integration-review.md`, a separate phase-level review (not Guide 16 of the fifteen-guide series). Review all actual guide files and master roadmap, identify duplicated or missing controls, normalize identifiers and ADRs, validate links/code/diagrams, and specify an integrated banking capstone with measurable acceptance gates. Then select the next phase from the master roadmap rather than inventing a Phase 05 title.

### 12.7 Validation status

This guide was authored as Markdown. Structural validation checks headings, code fences and sequential lab/test/gate IDs. Code excerpts, Rego, Mermaid, cloud policies, SQL, package compatibility and laboratory outcomes have not been compiled, rendered, deployed or executed. Calculations are illustrative analytical models; no empirical benchmark or regulatory attestation is claimed. Some official reference links are follow-up entry points rather than individually retrieved pages. Obtain current licensed standards and qualified legal/compliance review before relying on clause-level mappings or regulatory decisions.
