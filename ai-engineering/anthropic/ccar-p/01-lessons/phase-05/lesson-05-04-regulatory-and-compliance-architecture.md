---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Lesson 5.4 — Regulatory and Compliance Architecture

**Curriculum:** Phase 5 · Week 11 · Domain 5 — Governance, Safety & Risk (16%, coach baseline)  
**Mode:** Deep Dive · one lesson · no mandatory knowledge checks  
**Scope source:** `ccar-p-certification-coach/professional-roadmap.md`, Lesson 5.4, read from the user-provided certification-coach ZIP.  
**Educational notice:** This is architecture instruction, not a determination of legal compliance or legal advice. The obligations, business roles, vendor terms, and jurisdictions must be confirmed by qualified compliance and legal teams.

> **Core design principle:** Compliance must be executable in architecture and verifiable through evidence—not a promise in a system prompt or a vendor marketing claim.

## 1. Learning objectives and case study

The certification coach specifies three objectives:

- **5.4.1:** Data location, access controls, retention, and deletion obligations.
- **5.4.2:** Deployment-specific compliance control mapping for GDPR, HIPAA, SOC 2, and financial regulation.
- **5.4.3:** Control evidence collection, audit readiness, and responsible owner assignment.

The roadmap also asks for a **ComplianceControlMatrix** containing an obligation, applicability (Y/N), architectural control, owner, evidence, and verification method; an enterprise deployment decision between shared-tenant and single-tenant options; and a response to a developer proposing to index every document in a RAG corpus “just in case.”

**Scenario:** A fictional multinational financial-services organization offers a Claude-supported customer service platform to EU customers. A specialized health-insurance support workflow may handle medical claims and protected health information (PHI). The application retrieves policy/claims documents, summarizes authorized case data, prepares support replies, and proposes—but does not independently authorize—consequential workflow actions. Users, documents, and workflows are partitioned by tenant and purpose. GDPR applies to in-scope processing of EU personal data. HIPAA is evaluated **conditionally** for a US covered-entity/business-associate workflow, not assumed simply because health data appears. SOC 2 is an assurance framework for service-organization controls, not a law that automatically applies to all firms.

We are designing a control strategy, not claiming the fictional service is compliant.

## 2. Translate legal and contractual requirements into engineering controls

Regulatory compliance has four layers:

1. **Determine applicability** — jurisdiction, data subject, legal entity, controller/processor relationship, covered entity or business associate status, contract terms, and specific processing purpose.
2. **Define an obligation** — e.g., process only necessary data, protect it, keep it for a justified period, provide applicable deletion rights, establish vendor agreements, and log controlled access.
3. **Engineer a control** — purpose-aware retrieval restrictions, identity and tenant authorization, region-aware routing, field minimization, deletion propagation, immutable audit metadata, approval and retention services.
4. **Gather evidence** — configuration exports, passing tests, system logs, contract records, deletion receipts, access reviews, remediation tickets, and independent assurance reports where relevant.

A control must be tied to an **owner**, a verification method, and a named artifact. “We follow GDPR” is not a testable control. “Before retrieval, verify tenant, role, purpose, and document classification, and block out-of-scope chunks” is testable.

### 2.1 Responsibility is shared, not outsourced

A model provider can supply contractual commitments and platform controls, but the application operator remains responsible for correct data classification, permitted usage, user authorization, retention choices, and downstream systems. An API provider's SOC 2 report does not constitute an audit of your own custom RAG pipeline. A BAA does not authorize all product endpoints automatically. The organization's precise contractual role must be mapped for every service.

### 2.2 The data inventory is the starting point

For each information asset, record **source**, **category** (public, internal, personal, sensitive/PHI), **controller/owner**, **permitted purpose**, **jurisdictions**, **storage locations**, **subprocessors**, **access roles**, **retention rule**, **deletion trigger**, and **audit requirements**.

| Data asset | Sensitivity | Typical location | Key risks | Design approach |
|---|---|---|---|---|
| Public benefit brochures | Public | Search index | Outdated advice | Versioned, approved sources |
| Customer claims notes | Personal | Claims store | Over-broad exposure | Case-level, purpose-bound access |
| Health claim details | Potential PHI/special-category data | Restricted claims vault | Sensitive disclosure | Conditional legal assessment, encrypted workflow |
| Retrieval chunks/embeddings | Derived, often personal | Vector index | Side channels, undeleted copies | Source linkage, metadata filtering, deletion propagation |
| Model input/output | May contain personal data | Provider and application processing layers | Unexpected retention | Minimize before transmission, confirm contract and settings |
| Logs, traces and evaluations | Can contain identifiers | Telemetry services | Secondary disclosure | Structured allowlist, masking, role-based access, retention |
| Backups and caches | May duplicate sensitive data | Backup/cache systems | Incomplete erasure | Retention schedule, crypto-erasure where suitable, traceable expiry |

**Important:** Embeddings and derived summaries are not automatically anonymous. Treat them as potentially personal if associated with a person, document, account, or recoverable identifying context.

## 3. GDPR: design principles and rights become data-flow rules

The GDPR applies according to its jurisdictional rules and the nature of processing; being a US company or deploying outside Europe does not automatically remove obligations. This lesson emphasizes:

- **Article 5(1)(c), data minimization:** data must be adequate, relevant and limited to what is necessary for the specified purpose.
- **Article 5(1)(e), storage limitation:** identify and keep data no longer than necessary, subject to lawful retention needs.
- **Article 25, protection by design and by default:** safeguards and default limitations must be built into the design and processing configuration.
- **Article 17, erasure:** provide a workable erasure process when the right applies; document exceptions such as applicable legal obligations or legal claims.
- **Articles 28 and 32:** processor contracts and appropriate security measures, respectively.
- **Chapter V:** international transfers require a valid legal basis and relevant safeguards; regional hosting alone does not resolve every international transfer question.

These are **source-based summaries** of GDPR articles, not complete legal interpretations. See the official EUR-Lex text at https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng/.

### 3.1 Data minimization for RAG: what should be indexed?

**Developer proposal:** “Index every document now so retrieval recall is as high as possible.”

**Architectural response:** Retrieval performance does not justify indiscriminate ingestion. First map each permitted business purpose to eligible document classes and user populations. Only ingest approved source fields and document types. Restrict search by authorized tenant, role, purpose, document sensitivity, and version **before** model context assembly. A global vector index without reliable metadata and enforcement can inadvertently expose information even if the model prompt says not to.

Recommended design:

1. Ingestion inventory: register approved repositories, lawful processing purpose, owner, and classifications.
2. Pre-index exclusion: exclude irrelevant sources; redact or transform unnecessary identifiers; respect legal purpose constraints.
3. Segregation: partition data by tenant/purpose/classification where justified.
4. Query authorization: validate user's identity, tenant, purpose, and case-level entitlement before retrieval.
5. Metadata filtering: only candidate documents satisfying policy enter semantic search; apply source-level permissions in backend as well.
6. Retrieval payload minimization: send Claude only necessary passages, with safe references; do not send entire files by default.
7. Cache/embedding lifecycle: carry lineage IDs so source expiry or deletion affects all derived representations.
8. Tests: attempt cross-tenant, wrong-purpose, expired document, unauthorized case, and deleted-source retrieval.

**Design rule:** Minimum necessary retrieval is not just shortening prompts. It begins before documents enter the index.

### 3.2 Right to erasure is a distributed workflow

A user deletion request may implicate the operational database, object store, search index, vector embeddings, prompt caches, application logs, analytics datasets, evaluation corpora, archived exports, and backups. The erasure process must distinguish (1) copies requiring deletion; (2) legitimately retained records subject to a documented legal basis; and (3) derived records that can no longer be linked or need to be regenerated. The identity and scope of the request must be verified.

```mermaid
flowchart TD
    A[Verified erasure request] --> B[Determine scope and applicable exceptions]
    B --> C[Generate deletion job and inventory]
    C --> D[Primary records]
    C --> E[Search index and embeddings]
    C --> F[Application caches and datasets]
    C --> G[Provider-side requests where contract supports]
    D --> H[Completion receipts]
    E --> H
    F --> H
    G --> H
    H --> I[Verify retrieval is no longer possible]
    I --> J[Record fulfillment or documented exception]
```

Backups may require controlled retention, restricted restoration practices, and deletion upon restoration or expiry under the applicable legal framework; do not promise instantaneous removal from every immutable backup. Never delete legally required financial or audit records solely because a broad deletion request arrives: evaluate exceptions and limit continued access/use appropriately.

### 3.3 Data residency is not the same as compliance

A deployment region answers *where some processing/storage occurs*, not *whether all the legal obligations are satisfied*. Investigate inference region, retrieval storage region, support access, telemetry export, subprocessors, incident response, backup locations, remote access, and cross-border transfers. Map each data flow to applicable contract and transfer requirements. Record assumptions rather than asserting all Anthropic services guarantee EU-only processing.

## 4. HIPAA: a separate conditional control overlay

**Applicability gate:** HIPAA governs qualifying covered entities and business associates and the PHI they handle. Not every European healthcare or insurance service is a HIPAA covered entity. A US regulated care-delivery or payer workflow could be covered; the compliance team must verify status and service role. HIPAA's **minimum necessary** standard has specific exceptions and context; do not assume it applies identically to every treatment disclosure.

For an in-scope PHI workflow:

- Confirm the organization/service's HIPAA role and permitted uses/disclosures.
- Execute a suitable **business associate agreement (BAA)** with the relevant provider before using covered services with ePHI, and verify the **specific models, products, API features, and configurations** covered by that agreement.
- Limit access to PHI on role- and purpose-appropriate terms, and apply Security Rule administrative, physical, and technical safeguards as appropriate.
- Restrict retrieved data to necessary claims or relevant authorized records; no broad index joins with unrelated patient files.
- Preserve access, incident, and security evidence under controlled, purpose-specific retention.
- Establish incident reporting, recovery, workforce training, and subcontractor management responsibilities.

**Anthropic-specific verification:** Current Claude Platform documentation describes HIPAA-ready API arrangements and product-specific retention configurations. The **signed BAA is authoritative for covered functionality**, and a general privacy or enterprise security page cannot substitute for it. Check current official documentation and the actual customer contract before passing PHI to any feature. Sources: https://platform.claude.com/docs/en/manage-claude/api-and-data-retention and https://privacy.claude.com/en/articles/8114513-business-associate-agreements-baa-for-commercial-customers. HHS primary guidance: https://www.hhs.gov/hipaa/for-professionals/special-topics/health-information-technology/cloud-computing/index.html and https://www.hhs.gov/hipaa/for-professionals/privacy/guidance/minimum-necessary-requirement/index.html.

**Example control:** A care-support agent processing a patient's claim may retrieve the relevant visit authorization and a plan benefit excerpt, but not their entire treatment history merely because the tool can access it. Apply the scope filter **before the retrieval tool runs** and measure denied over-broad requests.

## 5. SOC 2 and financial-sector requirements

### 5.1 SOC 2 is an assurance report, not a privacy law

SOC 2 evaluates defined service-organization controls against the AICPA Trust Services Criteria for **security, availability, processing integrity, confidentiality, and/or privacy**, according to the audit's scope. Do not confuse it with a universal compliance certificate, and do not assume a provider's examination covers your whole solution. Inspect the report scope, period, exceptions, subservice-organization method, complementary user entity controls, and whether an appropriate bridge letter or current evidence is needed. See https://www.aicpa-cima.com/cpe-learning/publication/soc-2-reporting-on-an-examination-of-controls-at-a-service-organization-relevant-to-security-availability-processing-integrity-confidentiality-or-privacy.

Architectural evidence examples:

- Security: role-grant reviews, access-denial tests, authentication policies, secrets rotation.
- Availability: recovery tests, availability SLOs, incident response exercise records.
- Processing integrity: reconciliation, exactly-once business effects where achievable, change/test evidence.
- Confidentiality: encryption, data classification, tenant isolation tests.
- Privacy: purpose/retention/deletion controls and evidence where in report scope.

### 5.2 Financial regulation is jurisdiction- and activity-specific

The lesson's banking service may be subject to financial-services outsourcing, technology risk, operational resilience, data secrecy, conduct, recordkeeping, and consumer-protection rules. Applicability depends on legal entity, regulator, region, and whether the assistant provides a regulated activity. Do not invent a universal MAS/EBA/PRA/US financial compliance checklist. Instead maintain a **regulatory obligation register** identifying the source and legal interpretation, and map it to evidence and control owners.

Banking examples: independently authorized transactions; segregation of duties; durable approvals; customer-data secrecy; immutable case audit trail; dispute/reconciliation pathways; outage planning; vendor exit plan; and tested rollback without erasing legally required records.

## 6. Reference deployment architecture and trust boundaries

```mermaid
flowchart TD
    U[Authenticated EU support user] --> I[SSO + purpose and role policy]
    I --> O[AI orchestrator]
    O --> G[Pre-retrieval policy gateway]
    G --> R[Partitioned source records]
    G --> V[Permission-aware vector search]
    R --> M[Minimal approved passages]
    V --> M
    M --> P[Model endpoint: contract-verified configuration]
    P --> X[Output validation and PII release policy]
    X --> U
    P --> T[Proposed external tool]
    T --> A[Independent authorization/approval gateway]
    A --> B[Enterprise backend]
    O --> E[Minimized telemetry + audit evidence]
    G --> E
    A --> E
    D[Retention and erasure controller] --> R
    D --> V
    D --> E
```

**Trust boundaries:** user identity; data repository authorization; RAG index; external Claude endpoint; tool execution; observability/audit storage; vendor/subprocessor network. Sensitive-data classification and region requirements must be enforced at every relevant handoff. The tool policy gateway remains mandatory even after retrieval and output safeguards pass.

## 7. Deployment decision: shared-tenant or single-tenant?

| Criterion | Shared-tenant infrastructure with tenant isolation | Dedicated single-tenant deployment |
|---|---|---|
| Cost and operations | Lower per-tenant cost, simpler upgrades | Higher infrastructure and maintenance cost |
| Isolation | Strong logical isolation and tested enforcement needed | More dedicated isolation possibilities |
| Data-region controls | Must support per-tenant routing and data policies | Dedicated configurations may simplify requirements |
| Blast radius | Broader common control plane if compromised | Reduced cross-tenant exposure but not zero risk |
| Compliance evidence | Need proven tenant segregation and shared-control scope | Need evidence for dedicated stack and any shared providers |
| Availability / upgrades | Easier centralized changes | More scheduling and configuration variation |

**Decision for this teaching case:** Default to **shared application infrastructure with independently verified tenant- and purpose-aware authorization**, but place highly sensitive PHI retrieval/processing into a more strictly segmented workload. Choose dedicated tenant infrastructure where actual risk assessment, customer contract, regulatory requirements, or inability to guarantee segregation justify it. A dedicated tenant does **not** itself create HIPAA/GDPR compliance. Crucially, a single-tenant application can still call a shared external model API; verify actual provider isolation and data handling instead of assuming ownership of the entire stack.

**Decision evidence:** documented data-flow diagram; processor and subprocessor inventory; data residency assessment; tenant penetration tests; vendor BAA/DPA verification; retention/erasure tests; cost and operating model; residual risk approval.

## 8. ComplianceControlMatrix — populated design-stage artifact

The following matrix reflects the roadmap's requested columns. “Y” means the obligation is treated as applicable to the **defined hypothetical workload**; “Conditional” means it depends on verified facts, and should be resolved before go-live. This is a control-mapping exercise, not legal attestation.

| ID | Obligation | Applies? | Architectural control | Control owner (role) | Evidence artifact | Test/verification |
|---|---|---|---|---|---|---|
| C01 | GDPR Article 5 data minimization | Y | Source allowlist; purpose filter; minimal chunks | Privacy Engineering | Data inventory + ingestion configuration | Unauthorized source cannot enter retrieval |
| C02 | GDPR Article 25 privacy by design/default | Y | Default deny, least privilege, documented privacy reviews | Privacy Officer | Privacy design assessment | Default role cannot access extra data |
| C03 | GDPR Article 17 erasure where applicable | Y | Linked primary/index/cache deletion workflow, exceptions | Data Governance | Erasure log and receipts | Deleted subject absent from permitted search |
| C04 | GDPR Article 5 storage limitation | Y | Record-category retention scheduler | Records Management | Retention policy and expiry runs | Expired artifacts removed or justified |
| C05 | GDPR Article 28 processor governance | Y, conditional on roles | Vendor due diligence and DPA | Legal/Vendor Risk | Executed DPA and subprocessor inventory | Contract and scope review |
| C06 | GDPR Chapter V international transfers | Conditional | Region/transfer control and legal safeguards | Legal/Privacy | Transfer assessment | Map each cross-border flow |
| C07 | GDPR Article 32 security | Y | Encryption, access control, monitoring | Security Engineering | Control configs, assessment | Access and encryption tests |
| C08 | HIPAA minimum necessary, in-scope PHI | Conditional | Role/purpose/case-limited retrieval | HIPAA Privacy Officer | Access matrix | Cross-patient request denied |
| C09 | HIPAA BAA and covered services | Conditional | Block PHI flows until BAA/feature check | Compliance/Vendor Risk | Signed BAA, scope checklist | Non-covered feature denied PHI |
| C10 | HIPAA security safeguards | Conditional | Access, integrity, contingency protections | HIPAA Security Officer | Risk assessment and logs | Restore/access control exercises |
| C11 | SOC 2 security control evidence | In-scope target | Least privilege, access reviews, monitoring | Security Assurance | Access review and audit trail | Reperform sample access decisions |
| C12 | SOC 2 audit logging / processing integrity | In-scope target | Correlated events, reconciliation, tamper checks | Platform Operations | Trace and audit export | Reconstruct sample transaction |
| C13 | Financial recordkeeping, secrecy, and authorization | Conditional by regulator | Role-bound action gateway, regulated retention | Banking Compliance | Regulator-specific obligation register | Negative tool execution tests |
| C14 | Vendor data retention / deletion terms | Y as contract control | Verify actual product settings, deletion workflow | Vendor Risk + Platform | Vendor terms and settings export | End-to-end vendor data-flow review |
| C15 | Control evidence accountability | Y as governance control | Evidence register with cadence and escalation | GRC Lead | Owner matrix, exceptions register | Missing evidence escalation drill |

**Owner titles are proposed roles, not claims about real appointed staff.** Each obligation must be traced to an actual organizational owner and interpreted legal requirement before deployment.

## 9. Audit evidence: make controls inspectable

An evidence repository should store **control ID, policy version, owner, system/environment, sampled period, control execution result, timestamp, test run, approval, exception status, and artifact location**. Use metadata and opaque references rather than dumping customer prompts or PHI into audit logs. Encrypt evidence, tightly control access, and distinguish operational logs from legally mandated records.

A practical control verification flow:

1. Select a defined sample and period.
2. Establish the legal/control version applicable to that period.
3. Execute a repeatable verification procedure.
4. Save immutable or integrity-protected evidence and a result summary.
5. Record deviations, severity, accountable remediator, and deadline.
6. Re-test remediation and retain decision history.
7. Have GRC/legal/security review exceptions and residual risk before release.

**Control ≠ evidence ≠ compliance conclusion.** A passing deletion integration test is evidence that one technical route worked, not a general assertion that all rights requests or vendor systems have been covered.

### 9.1 Illustrative release gate

**NO-GO** if: missing required BAA for an actual HIPAA-covered flow; unresolved unauthorized cross-tenant access; undocumented and impermissible international transfer; no defensible retention/deletion procedure where required; or no accountable decision owner for a mandatory control.

**Conditional review** if: a provider's product/region/data-retention feature cannot be verified, a SOC 2 report is outdated or out of scope, or a deletion exception needs legal interpretation. A model's generated answer cannot approve the exception.

## 10. Implementation blueprint: prevent “index everything”

Illustrative policy-aware ingestion pseudocode:

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Document:
    doc_id: str
    tenant: str
    classification: str
    purpose: str
    retention_active: bool
    approved_source: bool


def eligible_for_index(doc: Document, allowed_purposes: set[str]) -> bool:
    return (
        doc.approved_source
        and doc.retention_active
        and doc.purpose in allowed_purposes
        and doc.classification != "prohibited"
    )


def eligible_for_query(doc: Document, *, user_tenant: str,
                       authorized_purposes: set[str]) -> bool:
    return (
        eligible_for_index(doc, authorized_purposes)
        and doc.tenant == user_tenant
    )
```

The function illustrates *part* of a control, not a secure authorization implementation. Real checks must use trusted identity, document-level ACLs, case ownership, legal basis/purpose policy, classification, regional restrictions, and fresh entitlement data. Filtering after vector search or asking Claude not to reveal unauthorized chunks is insufficient if the retrieval result already crossed the policy boundary. Enforcement must be secure even when the search tool, model, or user prompt behaves unexpectedly.

### 10.1 Test design (not executed here)

- **C01:** Ingestion of a prohibited source fails; no embeddings created.
- **C02:** Newly created service account has no sensitive-data access by default.
- **C03:** A verified erasure request propagates to allowed copies; exceptions are logged.
- **C04:** Expiry produces a deletion receipt and denies retrieval from stale caches.
- **C06:** Disallowed region/transfer route is blocked before payload transmission.
- **C08:** User A cannot retrieve patient B's PHI without authorized treatment/operations purpose and entitlement.
- **C09:** A non-covered model/API feature cannot receive PHI, even if configured as an available tool.
- **C12:** Audit events correlate source document, decision, execution, reviewer, and reconciliation without raw sensitive content.
- **C13:** Claude cannot authorize itself or bypass financial limits.
- **C15:** Missing evidence escalates to the named role, without fabricating a compliance pass.

The full system also needs restore/backup deletion testing, third-party subprocessor review, role revocation timing tests, disaster recovery, and real operational evidence.

## 11. Important design trade-offs

**Locality vs capability:** A desired model feature may be available only in an unapproved processing path. Do not silently route restricted data to that path; choose an approved configuration, reduce data, or do not provide the feature.

**Audit completeness vs privacy:** Auditors need enough evidence to reconstruct control behavior; that does not justify unrestricted raw prompt capture. Store trace IDs, policy decisions, document IDs, hashes where appropriate, and restricted access to actual records when necessary.

**Erasure vs regulated retention:** Delete when the right applies; restrict and document lawful retention when an exception applies. Make the distinction traceable.

**Recall vs minimization:** Broader indexes may improve recall, but irrelevant sensitive data increases exposure. Build purpose-specific indexes and test retrieval quality within permitted boundaries.

**Shared vs dedicated:** Dedicated workloads may improve compartmentalization but increase cost and management burden. Prove actual isolation, not merely deployment naming.

**Vendor controls vs customer controls:** Procurement due diligence and vendor attestations help, but application architecture remains responsible for user-level authorization and minimizing payloads.

## 12. Failure walkthrough: EU customer's claim document leaks through RAG

An EU support employee asks for policy coverage. A shared vector index returns another customer's health-claim note because its embedding resembles the question. Claude includes the note in its answer. The organization now has potential GDPR and, depending on actual context, HIPAA and contractual exposure.

**Root cause:** document-level authorization and purpose filtering failed *before retrieval*. Output PII screening may reduce exposure but cannot be the only containment mechanism.

**Immediate response:** stop affected retrieval path; preserve privacy-safe incident evidence; determine what data was disclosed and to whom; notify legal/privacy responders; investigate regulatory notification duties; remove over-broad index entries and privileges; run cross-tenant regression tests; perform a documented release review. Do not assert a particular reporting deadline without verifying the actual applicable regime and incident facts.

**Preventive design:** separate source classification; attach immutable tenant/resource ACL metadata; enforce trusted principal policy at search; retrieve only authorized IDs; protect derived embeddings and caches; run canary and periodic authorization tests; maintain an owner and exception register.

## 13. Exam decision patterns

| Question clue | Strong architectural answer | Weak answer |
|---|---|---|
| Developer wants to index all customer records | Purpose-bound ingestion and pre-retrieval access controls | Add a prompt saying “do not reveal PII” |
| Customer asks for data erasure | Scope and orchestrate deletion plus lawful exceptions | Delete only the chat history |
| PHI sent to Claude API | Confirm covered service, signed BAA, configuration, safeguards | Assume HIPAA compliance from a marketing page |
| Vendor says “SOC 2 compliant” | Inspect report scope, period, exceptions and customer controls | Treat assertion as complete audit evidence |
| EU data stored in one region | Map full transfers, telemetry, backups, subprocessors | Assume region alone fulfills GDPR |
| Single-tenant system proposed | Evaluate threat model, isolation guarantees and costs | Assume dedicated automatically equals compliant |
| Auditor asks for control proof | Produce mapped owner, evidence, testing and exceptions | Show a policy-only document |
| Bank has mandatory recordkeeping | Document legal retention exception and restrict access | Delete all audit records unconditionally |

## 14. Architecture decision record (teaching example)

**ADR:** Deploy a purpose-segregated, policy-enforced customer-service agent with special handling for in-scope PHI.

**Context:** EU customer personal data, potential US healthcare workflow, financial-services audit requirements, and an external model endpoint.

**Decision:** Permit only approved data classes and document sources; enforce tenant/purpose/resource authorization before RAG; minimize Claude payload; maintain explicit deletion and retention orchestration; verify vendor contracts and feature scopes; store audit evidence separately; prefer shared infrastructure where isolation controls are independently validated, with dedicated segmentation for sensitive workflows when risk/contract demands it.

**Consequences:** Higher up-front data governance, testing, and integration work; reduced blast radius and more auditable data processing; some features and retrieval scope may be unavailable when contracts or restrictions do not permit them.

**Residual risks:** Data copied outside tracked pipelines; delayed backup expiry; user-role errors; vendor feature changes; ambiguous regulatory applicability. Assign accountable owners and evidence requirements; do not assume these are fully mitigated.

**Release prerequisites:** approved data-flow inventory and lawful purpose; signed required agreements; tested access controls, retention/erasure and fail-closed processing; documented transfer and vendor assessments; incident response; exception approvals by legitimate owners.

## 15. Final synthesis

**Determine applicability → Map data flows → Classify data → Minimize ingestion and retrieval → Enforce access and residency → Implement retention and deletion → Verify vendor scope → Collect control evidence → Review residual risk → Authorize deployment.**

The certification-level lesson is that compliance is a **traceable engineering system**. Data purpose, access, deletion, retention, contracts, testing and accountability must align at every boundary, not just appear in documentation. A provider's security posture helps but cannot replace the application's own controls.

### Sources and verification references

**Coach source:** `ccar-p-certification-coach-dec7-2026.zip` → `ccar-p-certification-coach/professional-roadmap.md` → Lesson 5.4. The three objectives, regulated scenario, control-matrix columns, and shared-versus-single-tenant decision come from this user-provided roadmap. Implementation recommendations and detailed examples expand the roadmap.

- European Parliament and Council, GDPR text, especially Articles 5, 17, 25, 28, 32 and Chapter V: https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng/
- US HHS, Minimum Necessary Requirement: https://www.hhs.gov/hipaa/for-professionals/privacy/guidance/minimum-necessary-requirement/index.html
- US HHS, Guidance on HIPAA and Cloud Computing: https://www.hhs.gov/hipaa/for-professionals/special-topics/health-information-technology/cloud-computing/index.html
- Anthropic Claude Platform, API and data retention: https://platform.claude.com/docs/en/manage-claude/api-and-data-retention
- Anthropic Privacy Center, Business Associate Agreements for Commercial Customers: https://privacy.claude.com/en/articles/8114513-business-associate-agreements-baa-for-commercial-customers
- AICPA, SOC 2 reporting: https://www.aicpa-cima.com/cpe-learning/publication/soc-2-reporting-on-an-examination-of-controls-at-a-service-organization-relevant-to-security-availability-processing-integrity-confidentiality-or-privacy

**Limitations:** No real institution's agreements, configurations, processing locations, legal interpretations, audit reports, or operational evidence were reviewed. No production compliance testing was performed. The fictional control matrix illustrates design planning and is not a compliance attestation.
