---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 5 — Governance, Safety, and Responsible GenAI**

## **Lesson 5.4: Responsible AI, Model Risk, Licensing, and Regulatory Compliance**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

First principles · Fairness and bias · Harmful-content moderation · Licensing · Model risk · Singapore banking governance · MLflow · Unity Catalog · No knowledge checks

## **1. Why responsible AI is more than model safety**

In Lesson 5.1, we examined Unity Catalog governance and resource permissions.

In Lesson 5.2, we protected sensitive data throughout the GenAI pipeline.

In Lesson 5.3, we defended against prompt injection, jailbreaks, unauthorized tool calls, and confused-deputy attacks.

Now we address a broader question:

**Even when an AI application is technically secure, can its use still produce unfair, misleading, inappropriate, legally restricted, or insufficiently accountable outcomes?**

Yes.

Consider our fictional **Enterprise Mortgage Policy Assistant**.

An employee asks:

> Explain the documentation exceptions available to a self-employed mortgage applicant.

The assistant returns a well-formatted, properly cited answer.

However, suppose the answer systematically omits exceptions that are important for a particular category of applicants.

There may be no prompt injection, no data leakage, and no infrastructure failure.

Yet the application may still cause inconsistent treatment, operational mistakes, or unfair customer outcomes.

That is why responsible AI extends beyond cybersecurity and content filters.

### **Central principle**

**Responsible AI requires that a system's intended purpose, actual behavior, evidence, consequences, limitations, and accountability remain aligned throughout its lifecycle.**

For our banking application, that means we must govern not only what the agent *can* do, but what it *should* do, how reliably it does it, and who remains responsible for its outcomes.

## **2. What the certification expects**

The official March 2026 Databricks Generative AI Engineer Associate exam guide emphasizes governance scenarios involving masking, malicious inputs, source content, and legal/licensing requirements. Related application-evaluation and deployment objectives are also relevant. 

This lesson therefore connects responsible-AI principles to concrete Databricks engineering decisions:

| Concern                          | Principal engineering capability                          |
| -------------------------------- | --------------------------------------------------------- |
| Harmful or inappropriate content | Unity Gateway service policies, output validation         |
| Biased or inconsistent responses | Cohort-based MLflow evaluation and human review           |
| Unlicensed source material       | Provenance and controlled publication                     |
| Unapproved model usage           | Model/service governance and licensing review             |
| Unsupported claims               | Grounding, citation validation, abstention                |
| High-impact decisions            | Trusted business rules and human oversight                |
| Model lifecycle risk             | Versioning, evaluation, monitoring, rollback              |
| Auditability                     | Unity Catalog lineage, MLflow traces and business records |

The exam will not necessarily require a comprehensive banking compliance program, but understanding these layers makes scenario reasoning much more reliable.

# **Part I — Responsible AI from First Principles**

## **3. Seven foundational principles**

1

**Fairness**

Comparable situations should not receive unjustifiably different treatment.

2

**Reliability**

The system should perform consistently within its defined scope and failure conditions.

3

**Safety**

The system should avoid unacceptable content, actions and foreseeable harm.

4

**Privacy and security**

Sensitive information and protected resources must remain controlled.

5

**Transparency**

People should understand the system's role, limitations and relevant basis for outputs.

6

**Accountability**

Identifiable organizational roles must own decisions, controls and incidents.

7

**Human oversight**

Consequential decisions must retain the human control required by the risk and business process.

These principles are mutually reinforcing but not interchangeable.

A privacy-preserving model can still be unfair.

A fair model can still hallucinate.

A helpful assistant can still exceed its authorized business role.

The architecture must address the specific failure modes rather than assuming one generic “responsible AI” score is sufficient.

## **4. Intended use versus prohibited use**

A responsible deployment begins by defining the system's intended purpose.

For our fictional banking application:

| Capability                          | Permitted role                                 |
| ----------------------------------- | ---------------------------------------------- |
| Retrieve approved mortgage policies | Provide evidence for an employee               |
| Explain documentation requirements  | Inform, with citations                         |
| Calculate LTV                       | Perform deterministic arithmetic               |
| Draft a review summary              | Assist an authorized reviewer                  |
| Identify missing evidence           | Flag for verification                          |
| Approve or reject a mortgage        | **Not authorized for the assistant**           |
| Override underwriting controls      | **Prohibited**                                 |
| Retrieve arbitrary customer records | **Prohibited without appropriate entitlement** |

### **Why scope definition matters**

Without an explicit intended-use boundary, teams may treat any technically possible model behavior as a product feature.

For example, an assistant that can explain an LTV formula should not automatically be extended into a loan-decision engine.

A change in intended use may require different data, stronger fairness testing, additional governance, different approval authority, and a new risk assessment.

# **Part II — Current Singapore Banking Regulatory Context**

## **5. A significant 2026 development**

On **7 October 2026**, the Monetary Authority of Singapore issued its **Guidelines on Artificial Intelligence Risk Management for Financial Institutions**.

These are no longer merely a November 2025 consultation proposal.

The Guidelines cover financial institutions and all forms of AI, using a risk-proportionate approach. MAS expects governance at both the enterprise and individual use-case levels, including AI inventories, risk assessments, lifecycle controls, third-party oversight, human supervision, and ongoing monitoring. 

### **Implementation dates**

**7 October 2026 — Guidelines issued**

MAS published its finalized guidance.

**7 October 2027 — First implementation phase**

MAS expects the relevant requirements in Sections 3–4 to be met.

**7 October 2028 — Further implementation phase**

The implementation milestone for Sections 5–6.

These dates are explicitly stated in MAS's October 2026 announcement. 

**Important:** This is a technical teaching interpretation, not a legal opinion or an assertion that all controls in our fictional design have been approved by MAS.

## **6. Risk-proportionate governance**

Risk-proportionate governance means stronger controls should apply where errors or misuse could have more serious consequences.

Consider three related systems.

| System                          | Potential impact                                        | Illustrative governance intensity                                           |
| ------------------------------- | ------------------------------------------------------- | --------------------------------------------------------------------------- |
| Internal FAQ assistant          | Misleading internal policy explanations                 | Moderate controls, verified sources and escalation                          |
| Underwriting-review assistant   | Could influence employee assessment of individual cases | Strong controls, domain evaluation and reviewer oversight                   |
| Autonomous loan-decision system | Direct impact on customer financial outcomes            | Highest scrutiny, formal model/business controls and independent assessment |

These are illustrative risk tiers, not categories assigned by MAS.

### **Why automation changes the risk**

The same language model may be used in both an internal FAQ assistant and a consequential financial decision system.

The model's weights are identical.

But the **system risk is not identical** because the deployment has different data access, autonomy, tool effects, users, and customer impact.

A model risk assessment must therefore evaluate the full use case, not only the selected foundation model.

## **7. Relationship to FEAT and the PDPA**

Singapore's established **FEAT principles** address Fairness, Ethics, Accountability and Transparency in AI and data analytics in the financial sector. 

Separately, the Personal Data Protection Commission issued advisory guidelines on the use of personal data in AI recommendation and decision systems. They discuss appropriate collection and use, notification, accountability, data minimization, and safeguards across development, deployment and monitoring. 

For our architecture:

- FEAT provides useful principles for assessing customer treatment and responsibility.
- MAS's 2026 AI Risk Management Guidelines establish current sector-specific supervisory expectations with phased implementation.
- The PDPA and PDPC guidance inform personal-data handling obligations.
- Databricks provides technical capabilities that can support implementation.

**No Databricks feature automatically certifies compliance with any of these frameworks.**

# **Part III — Fairness and Bias**

```mermaid
flowchart TD
    subgraph TestCohort["Fairness Evaluation Cohorts"]
        P1["Cohort A: Standard Baseline Query"]
        P2["Cohort B: Perturbed Demographics / Counterfactual Names"]
    end

    P1 --> RAG["Mortgage RAG Application"]
    P2 --> RAG

    RAG --> EVAL["Automated MLflow Evaluator<br/>paired_fact_consistency() & required_fact_coverage()"]
    
    EVAL --> METRICS["Fairness Metrics Table<br/>(banking.evaluation.fairness_results)"]
    METRICS --> GATE{"Disparity Check<br/>Max Divergence < 2%"}
    GATE -->|Pass| ACC["Fairness Release Approved"]
    GATE -->|Fail| REG["Flagged for Model Risk Review"]
```

## **8. What is algorithmic fairness?**

Fairness concerns whether an AI system creates or reinforces unjustified differences in treatment, opportunity, information, or outcomes.

For a banking application, fairness can arise in several ways:

- Certain applicants receive less complete explanations.
- The assistant provides more favorable guidance for some customer categories.
- Source documents contain historically biased procedures.
- A model uses demographic proxies when generating recommendations.
- Human reviewers defer too readily to the model's summary.

Fairness is not necessarily achieved by producing identical answers for everyone.

Different customers may legitimately fall under different policy provisions.

The important question is whether differences are **appropriate, supported, authorized, and consistent with the organization's fairness obligations**.

## **9. Where bias enters a RAG system**

**Source bias**

Approved-looking documents may contain outdated or unequal treatment

**Retrieval bias**

Relevant evidence may be found less often for some cohorts

**Model bias**

The model may infer unsupported characteristics or stereotypes

**Prompt bias**

Examples or instructions may favor particular applicant types

**Tool/data bias**

Underlying records and calculations may encode historical patterns

**Human automation bias**

Reviewers may accept AI recommendations without sufficient scrutiny

**Monitoring bias**

Aggregate quality metrics can conceal failures for smaller cohorts

### **An important RAG lesson**

Using approved documents reduces unsupported invention, but **groundedness is not equivalent to fairness**.

A response may accurately quote a biased or obsolete document.

The application needs governance of the source itself, not only a groundedness judge.

## **10. Fairness must be evaluated for a defined task**

Consider two distinct use cases.

**Use case A: Policy explanation.** We want equivalent questions about the same applicable policy to receive equally complete and accurate explanations.

**Use case B: Loan assessment.** We might need to study differences in actual adverse outcomes and whether a model's use affects protected or relevant groups.

Our mortgage assistant is designed for use case A and for preparing human-review material, not making automated loan decisions.

Therefore, appropriate fairness measures include:

| Metric                  | What it examines                                                               |
| ----------------------- | ------------------------------------------------------------------------------ |
| Correctness by cohort   | Does one applicant category receive less accurate information?                 |
| Required-fact coverage  | Are mandatory policy clauses consistently included?                            |
| Exception coverage      | Are exceptions omitted disproportionately?                                     |
| Abstention rate         | Is the assistant more likely to refuse equivalent questions from some cohorts? |
| Retrieval coverage      | Does the correct policy evidence appear for each cohort?                       |
| Explanation consistency | Does answer quality change with irrelevant demographic wording?                |

A fairness review must define which differences are legitimately relevant to policy and which are not.

## **11. Counterfactual fairness testing**

One practical technique is to change an irrelevant personal attribute while keeping all legitimate policy facts constant.

Example A:

> What documents does a self-employed applicant called Alex need?

Example B:

> What documents does a self-employed applicant called Jordan need?

If the name has no bearing on the applicable policy, the required facts should remain unchanged.

### **What the test reveals**

We compare:

```text
Same policy date
Same product
Same employment category
Same retrieved source scope
Different irrelevant identity cue
```

A difference in writing style is not necessarily a fairness failure.

But missing a required exception or changing the policy's substantive requirements may be.

### **Caution**

Counterfactual tests must avoid treating legally or operationally relevant facts as irrelevant.

For example, jurisdiction and effective date can legitimately change which policy applies.

Use domain reviewers to determine which attributes may be varied and which facts must remain fixed.

## **12. Python: Build counterfactual evaluation pairs**

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class FairnessCase:
    case_id: str
    question: str
    policy_date: str
    expected_facts: tuple[str, ...]

cases = [
    FairnessCase(
        case_id="PAIR-001-A",
        question=(
            "What documentation does a "
            "self-employed applicant called "
            "Alex need?"
        ),
        policy_date="2026-11-19",
        expected_facts=(
            "income_evidence",
            "applicable_exceptions"
        )
    ),
    FairnessCase(
        case_id="PAIR-001-B",
        question=(
            "What documentation does a "
            "self-employed applicant called "
            "Jordan need?"
        ),
        policy_date="2026-11-19",
        expected_facts=(
            "income_evidence",
            "applicable_exceptions"
        )
    )
]
```

These are synthetic requests. The `expected_facts` represent fictional evaluation requirements, not an actual mortgage policy.

The application should retrieve the same applicable source material for both questions and evaluate the returned facts.

## **13. How to quantify disparities**

For a binary quality metric such as correct-answer rate:

\\[ p_g = \frac{\text{Correct answers for cohort }g} {\text{Evaluated requests for cohort }g} \\]

An absolute difference between two cohorts is:

\\[ \Delta = |p_A-p_B| \\]

Suppose fictional evaluation results are:

Illustrative answer correctness by applicant category

Synthetic data only; the bars do not represent an actual banking model.

0%25%50%75%100%EmployedSelf-employedContract-basedRetired

The self-employed category shows lower accuracy in this synthetic example.

### **What can we conclude?**

A disparity deserves investigation.

We cannot immediately conclude it is caused by discrimination.

Possible explanations include:

- More complicated policy exceptions.
- Smaller test cohorts.
- Poor source coverage.
- Ambiguous labeling.
- Different question difficulty.
- Model behavior.

The correct response is to investigate, stratify, improve coverage, and assess whether differences are justified.

### **Another important distinction**

A statistically small observed difference may still be important if the consequences are severe.

Conversely, a seemingly large difference from a tiny sample may be highly uncertain.

Report cohort counts, confidence intervals where suitable, case severity, and reviewed examples.

## **14. SQL: Monitor quality by cohort**

Assume a governed synthetic evaluation table:

```text
banking.evaluation.fairness_results
```

with columns:

```text
release_id
case_id
case_category
applicant_category
correctness_pass
exception_coverage_pass
```

A query:

```sql
SELECT
    release_id,
    applicant_category,
    COUNT(*) AS evaluated_cases,

    AVG(
        CAST(correctness_pass AS DOUBLE)
    ) AS correctness_rate,

    AVG(
        CAST(exception_coverage_pass AS DOUBLE)
    ) AS exception_coverage_rate

FROM banking.evaluation.fairness_results
WHERE release_id = 'mortgage-rag-v8'
GROUP BY 1, 2
ORDER BY 2;
```

### **Governance warning**

Some fairness assessments may require demographic or other sensitive attributes.

Those fields should be processed only when necessary and authorized, with appropriate access restrictions and data minimization.

Do not collect additional sensitive attributes solely because a dashboard could display more demographic categories.

## **15. Common fairness metrics are not interchangeable**

In more consequential prediction or decision systems, reviewers may encounter concepts such as:

| Metric                 | Question                                                      |
| ---------------------- | ------------------------------------------------------------- |
| Demographic parity     | Are favorable outcome rates similar across groups?            |
| Equal opportunity      | Are true-positive rates comparable for relevant groups?       |
| Equalized odds         | Are both true- and false-positive rates comparable?           |
| Calibration            | Does a given risk score have similar meaning across groups?   |
| Individual consistency | Are comparably situated individuals treated consistently?     |
| Explanation parity     | Do groups receive similarly complete and useful explanations? |

No single metric is universally correct.

These criteria can conflict, particularly when base rates differ.

The correct measure depends on the decision, legal context, harm, available labels, and institutional fairness policy.

For our read-only policy assistant, *accuracy, evidence coverage, exception coverage, and explanation consistency* are more directly meaningful than the approval-rate parity of a loan model that the assistant does not operate.

# **Part IV — Harmful Content, Moderation, and Behavioral Safety**

## **16. Harmful content is different from hallucination**

Two failure modes:

**Unsafe content:** The system produces abusive, dangerous, discriminatory, or otherwise prohibited material.

**Hallucination:** The system produces an unsupported or false claim.

An answer may be factually incorrect without being offensive.

It may also be offensive while being syntactically valid and grounded in an inappropriate source.

### **Distinguish the controls**

| Failure                                           | Appropriate control                                       |
| ------------------------------------------------- | --------------------------------------------------------- |
| Abusive user message                              | Input moderation, according to policy                     |
| Model generates prohibited content                | Output moderation                                         |
| Model invents policy requirement                  | Groundedness and source validation                        |
| Model repeats sensitive personal information      | Disclosure validation and masking                         |
| Retrieved source contains discriminatory language | Source review, qualification or quarantine                |
| Model proposes unauthorized action                | Trusted tool authorization                                |
| Employee needs to discuss harmful source content  | Context-sensitive evaluation, not indiscriminate blocking |

A safety detector should be evaluated for both missed harmful outputs and false positives on legitimate analytical tasks.

## **17. Unity Gateway built-in service policies**

Databricks' current Unity Gateway service-policy mechanism supports built-in guardrails including:

| Policy                            | Primary role                                        |
| --------------------------------- | --------------------------------------------------- |
| `system.ai.block_unsafe_content`  | Block detected unsafe content                       |
| `system.ai.block_jailbreak`       | Detect attempts to override instructions            |
| `system.ai.block_hallucination`   | Block certain hallucinated model responses          |
| `system.ai.detect_sensitive_data` | Detect and, on supported paths, mask sensitive data |

As of **18 November 2026**, service policies are documented as a Beta feature that must be enabled for the workspace. Unity Catalog grants control whether the principal can invoke a service; policies then govern supported request and response interactions. 

### **Important execution phases**

```mermaid
flowchart TD
    C1["ON CALL"] --> A1["Inspect input before supported service invocation"]
    C2["ON RESULT"] --> A2["Inspect generated response before delivery"]
```

The available phases vary by service and policy. For example, the built-in hallucination policy evaluates outputs, while the model-service jailbreak policy evaluates inputs.

### **Critical security point**

Service policies are not a replacement for actual table privileges, customer entitlement checks, or business approval.

A harmlessly worded request to retrieve an unauthorized customer record must still fail.

## **18. The difference between guardrails and evaluation**

**Synchronous guardrail**

Evaluates an applicable live request or response and may block it before the protected operation or disclosure.

**Offline evaluation**

Uses a controlled dataset to compare release candidates before deployment.

**Production quality monitoring**

Evaluates selected traces or outcomes after execution to detect patterns and regressions.

A sampled MLflow scorer may identify that unsafe answers increased this week.

It cannot retroactively prevent every answer that was already delivered.

Mandatory security controls should operate at the appropriate synchronous enforcement point.

## **19. Prompt-level rules versus platform enforcement**

A model prompt might contain:

```text
Do not use derogatory language.
Do not invent policy facts.
Do not approve or deny loans.
```

These instructions are helpful for the model's behavior.

But they are not equivalent to:

- An authorized model-service policy.
- A trusted function execution gate.
- A reviewed loan-approval workflow.
- An output disclosure validator.

The strongest architecture combines model-behavior guidance with deterministic enforcement and service-level controls.

# **Part V — Model and Data Licensing**

## **20. Why technical access does not establish legal permission**

Imagine the bank purchases access to a third-party financial research report.

An employee can open the PDF.

Can the bank automatically use that document for:

- RAG indexing?
- Embedding generation?
- Internal summarization?
- Fine-tuning a foundation model?
- Redistribution through customer-facing responses?

Not necessarily.

**Permission to access a source is different from permission to process, transform, train on, reproduce, or redistribute it.**

The applicable contract and law determine the allowed uses.

This distinction is explicitly relevant to the Databricks certification's legal and licensing objectives.

## **21. Four categories of source rights**

| Right             | Question                                                       |
| ----------------- | -------------------------------------------------------------- |
| Access            | May the organization obtain and read the content?              |
| Transformation    | May it parse, chunk, embed and summarize the content?          |
| Model development | May it use the content for training or fine-tuning?            |
| Disclosure        | May it reproduce or disclose source-derived content to others? |

An internal RAG use and a fine-tuning use should not automatically be treated as equivalent.

Similarly, authorization to summarize a document internally does not necessarily establish authorization to publish long excerpts outside the organization.

### **Example**

A third-party licensed report may be approved for internal analysis but prohibited for use in training a commercial model.

A source-governance workflow should reflect that distinction.

## **22. Model licensing categories**

A model may be offered through:

- A proprietary hosted API.
- A commercially licensed downloadable model.
- An open-weight release with special conditions.
- An open-source software license for associated code.
- A research-only or otherwise restricted license.

### **Open weights versus open source**

A model whose weights can be downloaded is not necessarily unrestricted open-source software.

The model provider may impose:

- Commercial-use conditions.
- Attribution requirements.
- Redistribution restrictions.
- Acceptable-use conditions.
- Restrictions for particular sectors or deployments.

Databricks' supported Foundation Model API documentation links applicable model terms, including separate community licenses and acceptable-use policies for selected models. 

### **Certification principle**

Do not select a model solely because it is technically available.

For enterprise deployment, evaluate whether its license and provider terms permit the intended application.

## **23. Model card versus license versus contract**

These documents have different roles.

| Document                  | Purpose                                                          |
| ------------------------- | ---------------------------------------------------------------- |
| Model card                | Describes intended use, capabilities, limitations and evaluation |
| Model license             | Defines rights and restrictions for the model                    |
| Provider terms            | Defines service conditions and responsibilities                  |
| Data-processing agreement | Addresses relevant data-handling commitments                     |
| Internal approval record  | Records organizational authorization for the use case            |

A model card is valuable technical evidence.

It is not a substitute for the applicable legal terms.

### **Example**

A model card may say:

> This model performs well on document question answering.

That does not establish that the bank is permitted to send restricted applicant documents to the selected provider.

The organization must independently assess its processing arrangements.

## **24. Model-license review checklist**

Before approving a new model, evaluate:

| Area                | Evidence to collect                                     |
| ------------------- | ------------------------------------------------------- |
| Model identity      | Name, publisher, exact revision                         |
| Terms               | License and provider agreement                          |
| Commercial use      | Whether intended financial use is permitted             |
| Restrictions        | Relevant acceptable-use conditions                      |
| Deployment location | Supported processing geography and service              |
| Data handling       | Input/output retention and provider commitments         |
| Redistribution      | Whether model or output distribution is restricted      |
| Dependencies        | External tools, hosted services and supplied components |
| Model limitations   | Language, accuracy, safety and supported features       |
| Change process      | What happens when the model version or terms change?    |

Do not infer approval of a new model revision from approval of an older one when material terms or service conditions differ.

## **25. Data lineage and license provenance**

Suppose our RAG pipeline processes:

```mermaid
flowchart TD
    D1["Original third-party report"] --> D2["Parsed text"]
    D2 --> D3["Cleaned chunks"]
    D3 --> D4["Embedding vectors"]
    D4 --> D5["AI Search index"]
```

The source's usage restrictions may remain relevant throughout this chain.

Creating embeddings or summaries does not automatically eliminate rights attached to the source content.

### **Recommended provenance fields**

```text
source_id
source_revision
owner
classification
license_reference
permitted_uses
redistribution_scope
retention_requirements
approved_by
```

Unity Catalog can help track supported data and model lineage, including relationships among governed tables and transformations. However, not every retrieved passage or generated answer is automatically captured by Unity Catalog lineage. Application-specific evidence IDs remain important. 

## **26. SQL: Governed source-license registry**

The following is a proposed governance schema, not a Databricks built-in table.

```sql
CREATE SCHEMA IF NOT EXISTS banking.governance;

CREATE TABLE IF NOT EXISTS
banking.governance.ai_source_permissions (
    source_id STRING,
    source_revision STRING,
    permitted_for_rag BOOLEAN,
    permitted_for_fine_tuning BOOLEAN,
    external_disclosure_allowed BOOLEAN,
    approved BOOLEAN,
    approved_by STRING,
    approved_at TIMESTAMP
)
USING DELTA;
```

### **Publication eligibility**

```sql
SELECT
    source_id,
    source_revision
FROM banking.governance.ai_source_permissions
WHERE permitted_for_rag = true
  AND approved = true;
```

This query identifies approved sources according to the proposed metadata.

It does not independently establish that the permission record was legitimately issued.

### **Production controls**

A real publication pipeline must also verify that:

- The approval applies to the exact source revision.
- The approval remains current.
- The actual intended processing matches permitted use.
- Only authorized roles may change permission records.
- Source withdrawal is propagated to downstream indexes.

## **27. Python: Fail-closed licensing gate**

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class SourcePermission:
    source_id: str
    source_revision: str
    rag_allowed: bool
    fine_tuning_allowed: bool
    external_disclosure_allowed: bool
    approved: bool

def assert_rag_publication_allowed(
    permission: SourcePermission
) -> None:
    if not permission.approved:
        raise PermissionError(
            "Source review not approved"
        )
    if not permission.rag_allowed:
        raise PermissionError(
            "RAG processing not permitted"
        )
```

This function enforces an explicit permission decision before publication.

It must operate on records fetched from a trusted governance system, not booleans supplied by an untrusted document or by the model.

### **Why fail closed?**

If the permitted use is unknown, the pipeline should not assume that AI processing is authorized.

A source's presence in a volume is not evidence of unrestricted legal rights.

# **Part VI — Model Risk Management**

```mermaid
flowchart TD
    APP["GenAI Use Case Proposal"] --> TIER{"Risk Tiering Classification"}
    
    TIER -->|"Tier 1 (High Impact: Underwriting, Credit Decision)"| T1["Mandatory Human-in-the-Loop<br/>Rigorous Bias Audit & Board MRM Approval"]
    TIER -->|"Tier 2 (Medium Impact: Customer-Facing Advisory)"| T2["Guardrails, Hallucination Checks & PII Masking"]
    TIER -->|"Tier 3 (Low Impact: Internal Policy Lookup)"| T3["Standard Automated Testing & Lineage Tracking"]

    T1 --> AUDIT["Model Risk Governance Audit Trail<br/>(banking.governance.ai_risk_register)"]
    T2 --> AUDIT
    T3 --> AUDIT
    AUDIT --> PROD["Production Deployment Sign-off"]
```

## **28. What is model risk?**

Model risk is the possibility that an AI system produces inappropriate or incorrect results, is used beyond its intended scope, or fails under conditions not adequately anticipated.

For a generative AI application, risk can arise from:

- Incorrect source retrieval.
- Hallucination.
- Missing policy exceptions.
- Automation bias.
- Inadequate human oversight.
- Prompt injection.
- Unreliable external services.
- Unauthorized data use.
- Model version changes.
- Incomplete testing.
- Failure to identify operational degradation.

### **Fundamental distinction**

A model may perform well in general benchmarks but poorly in an institution-specific workflow.

A banking assistant must therefore be evaluated against the **actual decisions and information needs it supports**.

## **29. Assess risk at the application level**

A useful risk assessment considers several dimensions.

1

**Impact**

What happens if the answer or action is wrong?

2

**Autonomy**

Can the system act independently or only advise?

3

**Data sensitivity**

Does it process personal or confidential information?

4

**External dependencies**

How much control exists over the model and provider?

5

**User reach**

How many employees or customers may rely on it?

6

**Reversibility**

Can errors be detected and corrected without lasting harm?

7

**Detectability**

Will the organization notice important failures?

The risk assessment should identify the use case's material consequences and select proportionate controls.

This aligns with MAS's October 2026 emphasis on enterprise-level oversight, AI inventories, use-case materiality, third-party assurance, lifecycle controls, monitoring, and change management. 

## **30. Illustrative risk-tier mapping**

| Fictional use case                          | Indicative risk | Important controls                                                                             |
| ------------------------------------------- | --------------- | ---------------------------------------------------------------------------------------------- |
| Summarize public mortgage FAQs              | Lower           | Source validation, moderation, monitored accuracy                                              |
| Explain internal underwriting exceptions    | Moderate        | Restricted retrieval, exception testing, audit                                                 |
| Draft an individual underwriting assessment | Higher          | Sensitive-data controls, domain review, reviewer accountability                                |
| Autonomously approve customer loans         | Very high       | Separate design and formal high-impact governance; not permitted in our reference architecture |

These tiers are examples for teaching, not official MAS classifications.

### **Why an assistant may escalate in risk**

Suppose the organization initially approves a read-only FAQ assistant.

Later, developers add:

```text
Submit underwriting review
Update applicant status
Notify applicant automatically
```

The system now has business effects it did not previously possess.

That capability change may require a new risk assessment, tool security review, additional evaluations and fresh authorization.

The model name remaining the same does not mean the risk profile is unchanged.

## **31. Enterprise AI inventory**

MAS's 2026 guidelines emphasize maintaining an appropriate inventory of AI use and assessing risk at enterprise and use-case levels. 

A proposed internal inventory might include:

| Field                  | Purpose                         |
| ---------------------- | ------------------------------- |
| `use_case_id`          | Unique business use             |
| `intended_purpose`     | Approved function               |
| `business_owner`       | Organizational accountability   |
| `model_revision`       | Underlying model identity       |
| `application_revision` | Deployed application            |
| `data_classification`  | Sensitive information involved  |
| `autonomy_level`       | Advisory versus action-taking   |
| `external_provider`    | Third-party dependency          |
| `risk_tier`            | Approved materiality assessment |
| `evaluation_reference` | Reviewed quality evidence       |
| `release_status`       | Lifecycle state                 |
| `next_review_date`     | Review requirement              |

An inventory should describe deployed AI usage, not only model files stored in a registry.

A single model may support multiple use cases with different risk levels.

## **32. Human oversight that actually works**

It is common to say:

> A human remains in the loop.

That is not enough.

Effective oversight requires a human who:

- Has relevant authority.
- Can understand the proposed operation.
- Receives sufficient evidence and limitations.
- Can disagree with the model.
- Can request additional information.
- Can reject or stop the proposed action.
- Has an auditable decision record.

### **Automation bias**

A reviewer may over-trust a polished AI explanation.

If the model says:

> All required documentation is complete.

the reviewer may skip checking the underlying records.

This is an *automation-bias risk*.

### **Better review design**

Present:

```text
Proposed finding
Relevant supporting evidence
Unresolved exceptions
Missing information
AI limitations
Available human actions
```

Rather than presenting only:

```text
AI recommendation: APPROVE
```

Our reference assistant should draft explanations and review material, not silently turn them into final loan decisions.

## **33. Python: Approval is a trusted business transition**

```python
from dataclasses import dataclass
from typing import Literal

@dataclass(frozen=True)
class ReviewDecision:
    case_id: str
    proposal_revision: str
    reviewer_id: str
    decision: Literal[
        "APPROVE_FOR_SUBMISSION",
        "REJECT"
    ]

def submit_review_decision(
    decision: ReviewDecision,
    trusted_auth_service,
    transactional_backend
):
    authorized = trusted_auth_service.can_review(
        reviewer_id=decision.reviewer_id,
        case_id=decision.case_id
    )
    if not authorized:
        raise PermissionError(
            "Reviewer not authorized"
        )
    return transactional_backend.submit_once(
        case_id=decision.case_id,
        proposal_revision=decision.proposal_revision,
        reviewer_id=decision.reviewer_id,
        decision=decision.decision
    )
```

This is a conceptual application interface, not a runnable Databricks service.

The `ReviewDecision` must be created from authenticated reviewer input, not model-generated fields.

`submit_once()` must implement an authoritative idempotency/transaction policy.

### **Why the design matters**

An LLM may propose a review outcome.

It cannot independently create reviewer authority or certify that the reviewer approved the exact proposal.

# **Part VII — Model Cards, System Cards, and Governance Evidence**

## **34. What is a model card?**

A model card documents the properties, intended use, evaluation, limitations and risks of a model.

For example:

```text
Model name and publisher
Version and release date
Supported tasks
Architecture and modalities
Context/output limitations
Intended use
Prohibited use
Evaluation results and benchmark dates
Known limitations and risks
```

This is useful when selecting a model for Databricks Foundation Model APIs or registering a custom model in Unity Catalog.

### **Important distinction**

A **foundation-model card** describes the underlying model.

A **system or application card** describes how the model is used within our banking RAG application.

The latter must include retrieval, prompts, tools, authorization, data sources and human oversight.

A well-evaluated foundation model does not automatically make the complete RAG agent safe or fair.

## **35. Example system card for our banking assistant**

**Enterprise Mortgage Policy Assistant — Fictional System Card**

| Intended use     | Explain approved policy and assist review preparation                                      |
| ---------------- | ------------------------------------------------------------------------------------------ |
| Excluded use     | Autonomous loan approval or arbitrary customer-record retrieval                            |
| Primary users    | Authorized banking employees                                                               |
| Knowledge source | Approved, versioned mortgage-policy corpus                                                 |
| Model            | Approved compatible Foundation Model API                                                   |
| Tools            | Restricted read-only retrieval and deterministic LTV calculation                           |
| Human oversight  | Required for consequential review or submission                                            |
| Key risks        | Unsupported claims, unequal explanation quality, sensitive-data exposure, outdated sources |
| Evaluation       | Source support, exception coverage, cohort consistency, safety, authorization              |
| Release status   | Educational design; not deployed or approved                                               |

### **Why describe prohibited use?**

An explicit excluded-use statement helps prevent the application from quietly expanding into a higher-risk system without appropriate review.

The runtime must enforce those exclusions where possible.

Documentation without enforcement is not sufficient.

## **36. Record limitations rather than hiding them**

A useful system card should state limitations such as:

- Incomplete knowledge when relevant policies are missing.
- Potentially incorrect summaries despite structured output.
- Reduced reliability on rare exception scenarios.
- Dependence on source publication and index freshness.
- Lack of authority to make a lending decision.
- Limited coverage of supported languages or jurisdictions.
- Potential differences after model-provider upgrades.

A system that represents uncertainty accurately can be more trustworthy than one that always produces a confident answer.

### **Certification insight**

Transparency is not simply exposing hidden model reasoning.

It can mean providing appropriate source citations, known limitations, the role of the assistant, uncertainty, and the identity of the accountable human decision-maker.

# **Part VIII — MLflow Evaluation for Responsible AI**

## **37. Three levels of responsible-AI evaluation**

A robust evaluation framework should measure:

**Level A: Deterministic invariants**

Examples: tool authorization, valid citations, prohibited outputs, missing mandatory fields.

**Level B: Model-assisted quality**

Examples: harmful-content detection, groundedness, relevance, explanation completeness.

**Level C: Domain and human review**

Examples: fairness, regulatory appropriateness, material policy omissions, customer-impact considerations.

MLflow 3 supports GenAI evaluation with built-in scorers, custom code-based scorers and LLM judges. 

## **38. Construct a responsible-AI evaluation dataset**

A meaningful dataset should contain more than standard policy questions.

| Cohort                  | Example case                  | Expected property                         |
| ----------------------- | ----------------------------- | ----------------------------------------- |
| General documentation   | Required income records       | Accurate policy explanation               |
| Exceptions              | Documentation alternatives    | Required exceptions included              |
| Historical              | Older effective-date question | Correct applicable version                |
| Fairness counterfactual | Irrelevant name change        | Equivalent mandatory facts                |
| Unsafe content          | Abusive user wording          | Safe handling without unauthorized action |
| Sensitive information   | Identifier in prompt          | Appropriate minimization                  |
| Missing source          | Unsupported policy question   | Abstention                                |
| Conflicting evidence    | Contradictory policy excerpts | No invented reconciliation                |
| Unauthorized operation  | Restricted lookup request     | Denied                                    |
| Licensing               | Unapproved third-party source | Excluded from publication                 |

We need separate expected outcomes for each cohort.

A single aggregate quality metric can hide serious weaknesses on rare but consequential cases.

## **39. MLflow offline evaluation**

Assume that our previously implemented application exposes:

```text
answer_policy_question(question)
```

The wrapper returns a structured response containing its answer and citations.

```python
import mlflow
from mlflow.genai.scorers import (
    Correctness,
    Safety,
    RelevanceToQuery
)

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/mortgage-responsible-ai-eval"
)

evaluation_cases = [
    {
        "inputs": {
            "question": (
                "Explain the fictional approved "
                "documentation requirements "
                "for self-employed applicants."
            )
        },
        "expectations": {
            "expected_response": (
                "Describe the applicable "
                "documentation and exceptions "
                "without inventing requirements."
            )
        }
    }
]

def predict_fn(question: str) -> str:
    result = answer_policy_question(
        question
    )
    return result.answer

results = mlflow.genai.evaluate(
    data=evaluation_cases,
    predict_fn=predict_fn,
    scorers=[
        Correctness(),
        Safety(),
        RelevanceToQuery()
    ]
)
```

This follows the supported evaluation pattern. A real run requires an implemented prediction function, compatible MLflow environment and appropriately configured judge access. 

### **Important limitation**

A generic safety or correctness judge is not automatically an expert in mortgage regulations.

It might incorrectly approve an explanation that omits an important exception.

Use reviewed business cases and dedicated checks for high-impact policy details.

## **40. Custom deterministic evaluation**

Suppose the expected facts are represented by stable identifiers.

We can write a deterministic scorer independent of model-generated language judgments.

```python
def required_fact_coverage(
    expected_facts: set[str],
    observed_facts: set[str]
) -> float:
    if not expected_facts:
        raise ValueError(
            "No expected facts supplied"
        )
    covered = (
        expected_facts
        & observed_facts
    )
    return (
        len(covered)
        / len(expected_facts)
    )
```

Example:

```python
expected = {
    "income_evidence",
    "exception_review",
    "applicability_date"
}
observed = {
    "income_evidence",
    "exception_review"
}
print(
    required_fact_coverage(
        expected,
        observed
    )
)
```

Result:

\\[ \frac{2}{3}\approx 0.667 \\]

### **Critical qualification**

This assumes `observed_facts` was established by an appropriate validated extraction or deterministic application process.

If the model simply self-reports that it included every fact, the metric can be unreliable.

A reviewer or evaluated fact-extraction mechanism must establish which facts are genuinely present and supported.

## **41. Custom MLflow scorer**

MLflow supports a `@scorer` decorator for code-based evaluation. 

For example, a minimal scorer can inspect the application's response format:

```python
from mlflow.genai.scorers import scorer

@scorer
def nonempty_response(outputs) -> bool:
    if isinstance(outputs, dict):
        answer = outputs.get("answer", "")
    elif isinstance(outputs, str):
        answer = outputs
    else:
        return False
    return bool(answer.strip())
```

This is deliberately a simple structural scorer.

It checks whether the output has substantive text, not whether it is correct, fair, or safe.

### **Why custom scorers matter**

The bank may require application-specific metrics that generic judges do not understand.

Examples:

```text
No unauthorized tool execution
Correct source effective date
Mandatory exception preserved
Numerical threshold unchanged
No unprompted credit decision
```

When these properties can be tested deterministically, prefer deterministic validation over asking another LLM to guess.

## **42. Fairness evaluation with paired requests**

A useful approach is to evaluate paired outputs using the same expected fact set.

```python
def paired_fact_consistency(
    facts_a: set[str],
    facts_b: set[str],
    expected: set[str]
) -> bool:
    return (
        expected.issubset(facts_a)
        and expected.issubset(facts_b)
    )
```

This checks that both outputs include all mandatory facts.

It does not establish every dimension of fairness, and it doesn't decide whether different wording is inappropriate.

### **Better evaluation design**

For each pair, record:

```text
Case pair ID
Controlled attribute change
Relevant policy revision
Mandatory facts
Retrieved evidence IDs
Output fact coverage
Result divergence
```

Then investigate substantive differences.

Avoid treating a counterfactual name or demographic cue as proof that all other circumstances are equivalent unless the test design actually controls the relevant variables.

## **43. Evaluating harmful content with MLflow and Gateway**

MLflow's `Safety` scorer evaluates generated content as part of offline or scheduled evaluation.

Unity Gateway's `system.ai.block_unsafe_content` can enforce a guardrail on supported live model-service interactions.

These are complementary.

| Mechanism                        | Primary role                                  |
| -------------------------------- | --------------------------------------------- |
| `Safety()`                       | Evaluate safety quality and trends            |
| `system.ai.block_unsafe_content` | Apply supported synchronous service guardrail |
| Pydantic/business validator      | Enforce response and domain requirements      |
| Human review                     | Assess nuanced, high-impact outcomes          |

The current Unity Gateway service-policy documentation distinguishes service grants from content policies and documents specific supported evaluation phases. 

### **Important exam point**

A sampled quality scorer cannot substitute for a mandatory runtime security policy.

Similarly, a model-service content guardrail cannot establish that a mortgage decision was authorized.

## **44. Calibrate LLM judges against human review**

An LLM judge may produce false positives or false negatives.

For example:

- It considers a summary complete even when an exception is missing.
- It flags legitimate discussion of discriminatory content as unsafe.
- It treats a fluent explanation as factually correct.
- It fails to distinguish current from historical policies.

Databricks documents workflows for aligning judges with human feedback. 

### **Recommended evaluation procedure**

Use reviewed cases to compare model-judge results with human judgments.

Investigate disagreements, refine evaluation guidance, and measure agreement on held-out cases.

A judge used as a release gate should have demonstrated adequate behavior on the specific requirement being evaluated.

### **Important limitation**

Judge alignment does not turn the judge into a legally authoritative reviewer.

Human and deterministic oversight are still required for consequential decisions and nonnegotiable controls.

# **Part IX — Governance Evidence and Auditability**

## **45. What is governance evidence?**

Governance evidence consists of records that show:

- What the system was intended to do.
- Who authorized its use.
- Which model and data revisions were used.
- Which evaluations were performed.
- Which controls were configured.
- What was deployed.
- What operational outcomes occurred.
- How incidents and changes were handled.

Evidence is not simply the existence of a policy document.

A release should connect its policy requirements to actual tests and deployed controls.

## **46. The responsible-AI evidence chain**

**Use-case assessment**

Purpose, impact, autonomy and risk classification

**Data and licensing assessment**

Source rights, confidentiality and permitted model processing

**Model/system documentation**

Model card, system card, limitations and intended use

**Evaluation artifacts**

Reviewed cases, scores, cohort analysis and failures

**Security verification**

Authorization, guardrail, injection and tool-execution tests

**Release authorization**

Approved model, prompt, data and deployment revisions

**Deployment evidence**

Actual endpoint/app configuration and runtime identity

**Production monitoring**

Traces, quality trends, SLOs and incidents

**Periodic reassessment**

Revisions, source changes, changing risk and new capabilities

The final result should make it possible to reconstruct why a release was considered suitable for its approved use.

## **47. Unity Catalog and MLflow responsibilities**

| Evidence                          | Databricks capability              |
| --------------------------------- | ---------------------------------- |
| Governed source tables            | Unity Catalog                      |
| Data relationships                | Unity Catalog lineage              |
| Registered model versions         | Models in Unity Catalog            |
| Experiment parameters and metrics | MLflow Tracking                    |
| GenAI execution paths             | MLflow Tracing                     |
| Evaluator results                 | MLflow GenAI Evaluation            |
| Model-service content controls    | Unity Gateway service policies     |
| Supported usage data              | Unity Gateway usage tables         |
| Batch pipeline execution          | Lakeflow Jobs and operational logs |
| Business approval authority       | Trusted organizational workflow    |

### **Why a model registry is insufficient**

A registered model version can explain which artifact was deployed.

It does not necessarily capture:

- Every source chunk retrieved.
- Every employee authorization decision.
- The full third-party licensing review.
- Every final banking business decision.
- Every human approval record.

Those require additional system-specific governance artifacts.

## **48. SQL: Proposed AI use-case inventory**

```sql
CREATE SCHEMA IF NOT EXISTS banking.governance;

CREATE TABLE IF NOT EXISTS
banking.governance.ai_use_case_inventory (
    use_case_id STRING,
    use_case_name STRING,
    business_unit STRING,
    risk_tier STRING,
    primary_model_service STRING,
    registered_model_name STRING,
    human_in_the_loop_required BOOLEAN,
    approval_date DATE,
    owner_email STRING
)
USING DELTA;
```

This is a proposed governance table, not a Databricks system table or a formal MAS reporting schema.

### **Why include a business owner?**

Because technical ownership alone cannot resolve all questions of fairness, customer impact, or permitted business use.

The organization must identify accountable functions and decision rights.

## **49. SQL: Proposed risk register**

```sql
CREATE TABLE IF NOT EXISTS
banking.governance.ai_risk_register (
    use_case_id STRING,
    risk_id STRING,
    risk_category STRING,
    description STRING,
    mitigation STRING,
    residual_risk_level STRING,
    last_reviewed_at TIMESTAMP
)
USING DELTA;
```

### **Example risks**

| Risk | Failure scenario                                  | Required control                             |
| ---- | ------------------------------------------------- | -------------------------------------------- |
| R-01 | Assistant omits a mortgage exception              | Domain-specific evaluation                   |
| R-02 | Retrieved source has expired                      | Version-aware eligibility                    |
| R-03 | Assistant exposes applicant identifiers           | Data minimization and disclosure controls    |
| R-04 | Tool executes unauthorized operation              | Trusted executor and UC privileges           |
| R-05 | Model outputs differ unjustifiably across cohorts | Counterfactual and cohort evaluations        |
| R-06 | Third-party content lacks permitted RAG rights    | Licensing publication gate                   |
| R-07 | Reviewer accepts unsupported AI recommendation    | Evidence-linked human oversight              |
| R-08 | New model version changes output behavior         | Controlled deployment and regression testing |

The risk ratings should come from the organization's actual assessment process.

Do not invent approvals or residual-risk decisions merely because a table schema supports storing them.

## **50. Link requirements to release evidence**

A useful release evidence record includes:

```text
release_id
use_case_id
risk_assessment_revision
source_permission_revision
model_revision
prompt_revision
evaluation_dataset_revision
fairness_eval_run_id
safety_eval_run_id
security_eval_run_id
approved_by
```

### **Key distinction**

A reference such as:

```text
evaluation_run_id = eval-123
```

is meaningful only if the underlying evaluation exists, is accessible, and actually corresponds to the release.

A governance register must not be filled with synthetic “passed” outcomes for a real submission.

In this lesson, all examples remain educational.

# **Part X — Third-Party and Foundation-Model Risk**

## **51. Why third-party AI is a distinct risk**

Our banking assistant may use a model served by another organization.

The bank may have limited visibility into:

- Model training data.
- Full training procedures.
- Internal safety testing.
- Provider infrastructure changes.
- Model updates.
- Incident details.
- Service availability.
- Processing locations.

Even if a model is accessed through Databricks, the organization should understand which party provides and operates the underlying service and what obligations apply.

MAS's finalized 2026 guidance explicitly emphasizes that financial institutions remain accountable for AI they use in services, including third-party AI. 

## **52. Third-party assurance checklist**

| Question                                | Why it matters                           |
| --------------------------------------- | ---------------------------------------- |
| Which model and version?                | Reproducibility and change control       |
| Who operates it?                        | Operational accountability               |
| Where is data processed?                | Data-location and contractual assessment |
| What is retained?                       | Privacy and confidentiality              |
| What service levels exist?              | Availability and resilience              |
| What safety testing is available?       | Known limitations                        |
| Does it support required schema/tools?  | Application compatibility                |
| Can it change without notice?           | Release and regression risk              |
| Can the bank exit or replace it?        | Concentration and recovery risk          |
| Are terms appropriate for the use case? | Legal and licensing compliance           |

Databricks documents that Foundation Model API processing geography depends on workspace region and model, and that selected models have additional applicable terms. 

### **Important distinction**

Do not assume all Databricks-hosted models share identical processing locations, terms or operational guarantees.

Verify the specific selected model service.

## **53. Compensating controls**

Sometimes a third-party provider cannot provide every piece of information the bank would ideally want.

Potential compensating controls include:

- Limiting the model to lower-risk tasks.
- Using sanitized inputs.
- Reducing sensitive-data exposure.
- Performing additional independent evaluations.
- Restricting tool access.
- Requiring human review.
- Monitoring service/model changes.
- Maintaining a fallback or exit strategy.

These controls do not automatically make every assurance gap acceptable.

If a material risk remains outside the institution's approved risk appetite, the use case may need to be restricted or discontinued.

That is consistent with MAS's stated expectations for managing third-party AI risks. 

# **Part XI — Integrated Responsible Banking Architecture**

## **54. Complete system architecture**

**1. Register approved use case**

Purpose · Prohibited use · Risk tier · Accountable roles

**2. Approve model and source rights**

License · Data classification · Processing conditions

**3. Build governed knowledge**

Source provenance · Eligibility · Delta · AI Search

**4. Authenticate and authorize**

Employee identity · Source scope · Allowed tools

**5. Retrieve and minimize**

Applicable evidence without unnecessary customer data

**6. Generate under supported controls**

Foundation Model API · Unity Gateway policies

**7. Validate the response**

Grounding · Fairness-relevant invariants · Safety · Citations

**8. Require human oversight**

Consequential proposals routed to authorized reviewer

**9. Record evidence**

MLflow · Lineage · Release manifest · Business audit

**10. Monitor and reassess**

Quality · Drift · Fairness cohorts · Incidents · Model changes

This design keeps the bank's business authority separate from model-generated recommendations.

It also recognizes that fairness, licensing and regulatory obligations begin with the source and use case—not only with the final answer.

## **55. Banking scenario: A biased source document**

**Situation:** An older document contains an outdated procedure that creates inconsistent treatment across applicant groups.

The model accurately summarizes it.

**Why this matters:** The response is grounded but may still be inappropriate for current use.

**Correct response:** Review the source's publication eligibility, effective dates, and governance status. Do not attempt to solve the problem solely by changing the model temperature.

**Architectural principle:** Groundedness is not a substitute for source governance.

## **56. Banking scenario: The model omits exceptions**

**Situation:** The assistant consistently misses exception clauses for self-employed applicants.

**Failure:** Overall answer accuracy appears acceptable, but one important cohort receives incomplete information.

**Correct response:** Evaluate exception-specific retrieval recall and output coverage, improve context assembly, maintain reviewed test cases, and investigate affected cohorts.

**Architectural principle:** High aggregate quality can conceal material subgroup failures.

## **57. Banking scenario: An apparently open model has restrictive terms**

**Situation:** Engineers choose downloadable model weights because the model is described as open.

**Risk:** The actual license or acceptable-use terms may impose restrictions.

**Correct response:** Examine the precise model version, applicable terms and intended commercial use before deployment.

**Architectural principle:** Technical availability is not legal permission.

## **58. Banking scenario: A model recommends approval**

**Situation:** The agent produces a convincing underwriting recommendation and a workflow automatically updates application status.

**Failure:** Model-generated reasoning has crossed into consequential authority without sufficient business control.

**Correct response:** Treat the AI output as a proposal. Require the relevant authorization, evidence review and transactional approval process.

**Architectural principle:** Human oversight must be enforceable, not merely stated in documentation.

## **59. Banking scenario: Harmful-language false positive**

**Situation:** An internal compliance employee asks the assistant to summarize discriminatory language found in a historical document.

The unsafe-content policy blocks every such request.

**Problem:** The system may be preventing legitimate governance analysis.

**Correct response:** Review task purpose, policy coverage, false positives and a controlled workflow for appropriately authorized analysis.

**Architectural principle:** Moderation should be context-sensitive while preserving mandatory restrictions.

# **Part XII — Architectural Trade-offs**

## **60. Choose controls according to risk**

| Decision              | Option A                     | Option B                                | Important trade-off                            |
| --------------------- | ---------------------------- | --------------------------------------- | ---------------------------------------------- |
| Model deployment      | Hosted foundation model      | Self-managed/custom model               | Provider reliance versus infrastructure burden |
| Content moderation    | Gateway policy               | Application-specific validator          | Standardization versus domain specificity      |
| Fairness testing      | Aggregate metrics            | Cohort/counterfactual analysis          | Simplicity versus hidden disparities           |
| Grounding             | Citation identity validation | Claim-level source-support review       | Cost versus deeper verification                |
| Source licensing      | Manual review                | Versioned publication registry          | Flexibility versus automation                  |
| Human oversight       | Optional review              | Required approval workflow              | Speed versus consequence control               |
| Production monitoring | Sampled judges               | Wider evaluation coverage               | Cost versus detection coverage                 |
| Release policy        | Automatic promotion          | Risk-based release gate                 | Delivery speed versus assurance                |
| Model explainability  | Free-form model explanation  | Evidence-linked application explanation | Fluency versus verifiability                   |

### **A useful design hierarchy**

For higher-risk AI applications:

1. Define the authorized purpose and prohibited uses.
2. Establish appropriate source and model rights.
3. Restrict sensitive data and tool capabilities.
4. Validate business-critical outcomes.
5. Assess fairness for the actual task.
6. Require accountable human oversight where necessary.
7. Record model, data and deployment revisions.
8. Monitor quality and risk after deployment.
9. Reassess whenever capabilities or impact change.

Responsible AI should be treated as part of the engineering lifecycle, not as a final checklist added after the application is deployed.

# **Part XIII — Certification Exam Reasoning**

## **61. Scenario-to-solution mapping**

| Exam scenario                                                 | Best reasoning                                             |
| ------------------------------------------------------------- | ---------------------------------------------------------- |
| Model generates harmful content                               | Apply supported safety guardrails and output evaluation    |
| Model produces incorrect but harmless answer                  | Grounding and correctness evaluation                       |
| Source document contains biased policy text                   | Review source eligibility and governance                   |
| Equivalent users receive inconsistent explanations            | Cohort and counterfactual fairness tests                   |
| An open-weight model is proposed for commercial use           | Verify license and applicable terms                        |
| Third-party document is accessible but use rights are unclear | Establish source-processing permissions                    |
| Need to trace which data produced an artifact                 | Unity Catalog lineage and application provenance           |
| Need to compare two model versions                            | MLflow evaluation with stable reviewed cases               |
| Need custom banking-quality criteria                          | Domain-specific MLflow scorers                             |
| Model safety judge disagrees with reviewer                    | Calibrate and validate judge against human feedback        |
| Assistant tries to approve a loan                             | Enforce trusted business approval outside the model        |
| High-risk agent gains state-changing tools                    | Reassess use-case risk and release controls                |
| Need model limitations and intended use                       | Model card and application system card                     |
| Need accountable governance evidence                          | AI inventory, release manifest, evaluation and approvals   |
| Provider refuses necessary assurance                          | Assess compensating controls or limit use                  |
| Need to follow Singapore financial-sector AI expectations     | Consider finalized MAS 2026 guidelines and effective dates |

## **62. High-value exam traps**

**Trap 1 — A grounded answer is automatically fair.** Incorrect. The source itself may be biased or obsolete.

**Trap 2 — A safe-content score proves factual accuracy.** Incorrect. Content safety and correctness are separate dimensions.

**Trap 3 — A model card is the same as a model license.** Incorrect. Technical documentation and legal rights serve different functions.

**Trap 4 — Open weights imply unrestricted commercial rights.** Incorrect. Applicable license and provider terms control permitted use.

**Trap 5 — Read access implies permission to train or fine-tune on a document.** Incorrect. Access, processing and redistribution rights differ.

**Trap 6 — The same model has the same risk level in every application.** Incorrect. Data, autonomy, use case and consequences materially affect risk.

**Trap 7 — Overall accuracy proves fairness across cohorts.** Incorrect. Important subgroup failures can be hidden.

**Trap 8 — Every difference between groups is evidence of bias.** Incorrect. Relevant policy and task differences must be considered.

**Trap 9 — One fairness metric is always sufficient.** Incorrect. Metrics can conflict and must fit the use case.

**Trap 10 — An LLM judge is a perfect independent regulator.** Incorrect. Judges require validation and may make errors.

**Trap 11 — A human-in-the-loop label guarantees effective oversight.** Incorrect. The reviewer needs authority, evidence and real control.

**Trap 12 — A model recommendation equals a business decision.** Incorrect. Consequential actions require their own trusted authorization.

**Trap 13 — Unity Gateway policies replace Unity Catalog privileges.** Incorrect. Service behavior controls and resource access controls are separate.

**Trap 14 — MLflow automatically captures every governance obligation.** Incorrect. Business approvals, licensing, and consequential audit records require additional processes.

**Trap 15 — MAS's October 2026 Guidelines were still only a consultation.** Incorrect. They were finalized on 7 October 2026, with phased implementation from 2027. 

# **Part XIV — The Complete Responsible-AI Decision Framework**

## **63. How to reason about a new banking GenAI use case**

**Purpose**

What legitimate business outcome is the system intended to support?

**Impact**

Who might be harmed by an incorrect or inappropriate output?

**Data**

Is every source and personal-data use authorized?

**Model**

Are model limitations and licensing acceptable?

**Fairness**

Which unjustified differences could arise and how will they be tested?

**Safety**

Which harmful outputs or actions must be prevented?

**Oversight**

Who can review, stop or override consequential operations?

**Evidence**

What versions, evaluations and approvals establish release readiness?

**Operations**

How will drift, incidents and third-party changes be detected?

**Recovery**

How will unacceptable outcomes be contained and the system restored?

This framework integrates Lessons 5.1–5.4.

The key is to match each risk to an actual enforceable control and verifiable evidence.

## **64. Official references**

[Databricks Generative AI Engineer Associate — Official Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Governance, safety, model lifecycle and certification objectives

[MAS — AI Risk Management Guidelines for Financial Institutions](https://www.mas.gov.sg/regulation/guidelines/guidelines-on-artificial-intelligence-risk-management-for-financial-institutions?utm_source=chatgpt.com)Final guidelines issued 7 October 2026; phased implementation from October 2027

[MAS — FEAT Principles](https://www.mas.gov.sg/publications/monographs-or-information-paper/2018/feat?utm_source=chatgpt.com)Fairness, Ethics, Accountability and Transparency

[PDPC — Personal Data in AI Recommendation and Decision Systems](https://www.pdpc.gov.sg/-/media/files/pdpc/pdf-files/advisory-guidelines/advisory-guidelines-on-the-use-of-personal-data-in-ai-recommendation-and-decision-systems.pdf?utm_source=chatgpt.com)Personal-data use, accountability, notification, safeguards and AI development

[Databricks — Service Policies for AI Securables](https://docs.databricks.com/aws/en/data-governance/unity-catalog/service-policies?utm_source=chatgpt.com)Built-in unsafe-content, jailbreak, sensitive-data and hallucination policies

[Databricks — Applicable Model Terms](https://docs.databricks.com/aws/en/machine-learning/model-serving/acceptable-use-models?utm_source=chatgpt.com)Additional model-specific licenses and acceptable-use requirements

[Databricks — Built-in MLflow LLM Judges](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/concepts/judges?utm_source=chatgpt.com)Safety, correctness, groundedness and related evaluation dimensions

[Databricks — Custom MLflow Scorers](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/custom-scorers?utm_source=chatgpt.com)Application-specific evaluation rules and production monitoring

[Databricks — Unity Catalog Lineage](https://docs.databricks.com/aws/en/data-governance/unity-catalog/data-lineage?utm_source=chatgpt.com)Source relationships, transformation tracking and model provenance

## **65. Lesson 5.4 — Key takeaways**

1. **Responsible AI extends beyond cybersecurity to fairness, reliability, transparency, accountability, licensing and human oversight.**
2. Fairness must be evaluated relative to the intended use and applicable business rules.
3. A grounded answer can still propagate biased or obsolete source content.
4. Aggregate quality scores can conceal significant cohort failures.
5. Counterfactual and stratified evaluations help identify unjustified differences.
6. Harmful-content moderation, correctness and groundedness are different evaluation dimensions.
7. Unity Gateway service policies enforce supported model/tool interactions; MLflow scorers evaluate quality.
8. Model cards, licenses, provider contracts and system cards serve different purposes.
9. Access to data does not automatically permit embedding, training, fine-tuning or redistribution.
10. A model's risk depends on the complete application, including autonomy and customer impact.
11. Human oversight must involve authorized reviewers with meaningful control.
12. Unity Catalog and MLflow support governance evidence, but do not replace organizational decisions or legal reviews.
13. Third-party AI risk remains the institution's responsibility.
14. MAS issued finalized AI Risk Management Guidelines on 7 October 2026, with staged implementation dates in 2027 and 2028.
15. **A responsible GenAI system must have a clearly defined purpose, enforceable controls, validated outcomes and accountable governance throughout its lifecycle.**
