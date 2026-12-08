---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 6.2 — Model Routing, Cascades and Batch Economics**

**CCDV-P · Domain 6 — Cost and Latency Optimization at Scale**

**Core principle:** A production AI platform should select the least expensive validated execution path capable of achieving the required business outcome while satisfying quality, safety, authorization, latency and financial constraints.

A professionally engineered model router does not simply choose between Haiku, Sonnet and Opus based on price. It evaluates whether each model is suitable for the workload, whether escalation is justified, whether the result can be independently verified, and whether synchronous or asynchronous execution provides better overall economics.

In the revised Lesson 6.1, we established the financial foundation for operating an AI fleet:

- Model-specific usage accounting.
- Versioned pricing catalogs.
- Driver-based cost forecasting.
- Hierarchical tenant budgets.
- Atomic financial reservations.
- Idempotent settlement and reconciliation.
- Cost per independently accepted outcome.

In Lesson 6.2, we will use that foundation to optimize the actual execution strategy.

Our primary enterprise scenario remains the banking refund assistant. We will also develop concrete architectural applications for **Universal Agent Harness** and **CoreBase DevFlow**.

Examination domain weight

# **8%**

Skill area

**Cost architecture**

Learning level

Professional / Senior AI Engineer

Suggested study duration

3–4 hours, including implementation

Domain 6 curriculum position — Lesson 2 of 4

## **Lesson structure**

| Part | Technical focus                                                         |
| ---- | ----------------------------------------------------------------------- |
| I    | Model routing — first principles and capability-aware execution         |
| II   | Routing strategies and production policy architecture                   |
| III  | Model cascades, acceptance gates and quality economics                  |
| IV   | Asynchronous batch processing and combined execution economics          |
| V    | Production orchestration, reliability and routing diagnostics           |
| VI   | Detailed Python implementation and automated verification               |
| VII  | Enterprise banking, Universal Agent Harness and CoreBase DevFlow        |
| VIII | Architecture decisions, production acceptance and examination reasoning |

The chapter follows the comprehensive eight-part, approximately 2,000-line teaching standard of the revised Lessons 6.1 and 6.3.

All financial examples will distinguish illustrative pricing from actual provider billing. Local implementation results will be separated from live Claude API behavior and production verification.

No Markdown download or mandatory quizzes will be included.

# **Part I — Model Routing: First Principles**

## **1. Learning objectives**

| Competency                 | Engineering outcome                                                     |
| -------------------------- | ----------------------------------------------------------------------- |
| Model capability profiling | Determine which models are eligible for a workload                      |
| Task classification        | Distinguish complexity, uncertainty, urgency and business risk          |
| Deterministic routing      | Implement auditable model-selection rules                               |
| Learned routing            | Predict model suitability using calibrated evaluation evidence          |
| Hybrid routing             | Combine mandatory constraints with statistical decisions                |
| Constrained optimization   | Select an economically efficient eligible execution policy              |
| Model cascading            | Escalate recoverable quality failures selectively                       |
| Acceptance-gate design     | Independently validate candidate outputs                                |
| Threshold calibration      | Balance false acceptance and unnecessary escalation                     |
| Cascade economics          | Calculate expected cost, quality and break-even conditions              |
| Batch processing           | Select appropriate asynchronous execution strategies                    |
| Batch reconciliation       | Process unordered results and partial failures safely                   |
| Financial admission        | Reserve sufficient tenant and workflow budgets                          |
| Routing diagnostics        | Detect policy drift, evaluator regression and expensive execution paths |
| Production verification    | Test the complete routing and escalation lifecycle                      |

The roadmap places this lesson within Phase 6's cost architecture skill area. Its integrated engineering objective is to reduce cost per acceptable outcome without violating quality, safety and latency requirements, eventually combining routing, caching and latency measurements in Lab L06.&#x20;

CCDV-P-Professional-Learning-Roadmap.md



## **2. The fundamental model-selection problem**

Imagine that our enterprise banking assistant receives four requests.

| Request                                                         | Underlying task               |
| --------------------------------------------------------------- | ----------------------------- |
| Classify refund R-101 by reason code                            | Structured classification     |
| Extract refund amount and transaction date                      | Structured extraction         |
| Explain why refund R-101 remains pending                        | Grounded policy reasoning     |
| Investigate conflicting transactions and regulatory obligations | Complex multi-source analysis |

These requests do not necessarily require the same model capabilities.

Nevertheless, a common early-stage implementation routes every request to one powerful model.

```
def invoke_model(question):    return client.messages.create(        model=DEFAULT_MODEL,        max_tokens=4096,        messages=[            {                "role": "user",                "content": question,            }        ],    )
```

This is simple to implement.

It may also be an entirely reasonable initial baseline while the application collects evaluation data.

However, at fleet scale, using the same expensive execution configuration for every task can introduce unnecessary expenditure.

### **2.1 The opposite architectural mistake**

Some organizations respond to high inference costs by moving every request to a cheaper model.

```
DEFAULT_MODEL = LOWEST_PRICE_MODEL
```

This can create new problems:

- More incorrect outputs.
- Increased retry frequency.
- More model escalations.
- Additional human-review requirements.
- Reduced grounding accuracy.
- Longer agent execution loops.
- Lower independently measured task acceptance.

The result may be lower expenditure per invocation but higher expenditure per accepted outcome.

### **2.2 Why model price alone is insufficient**

Consider two hypothetical models.

| Metric                    | Model A | Model B |
| ------------------------- | ------- | ------- |
| Cost per invocation       | $0.01   | $0.04   |
| Mean invocations per task | 5       | 1       |
| Cost per submitted task   | $0.05   | $0.04   |
| Acceptance rate           | 75%     | 98%     |
| Cost per accepted outcome | $0.0667 | $0.0408 |

Model A is four times cheaper per invocation.

Yet Model B is approximately 39% cheaper per independently accepted outcome in this workload.

The important distinction is between **the cost of a model call and the cost of completing a task**.

### **2.3 The engineering objective**

The objective is to avoid both extremes:

Neither model size nor price should substitute for workload-specific evidence.

## **3. Understanding the Claude model portfolio**

Claude provides multiple model families and configurations designed for different capability, throughput and cost requirements.

The portfolio evolves over time. Current Anthropic documentation includes Haiku, Sonnet, Opus and additional higher-capability models such as Fable. Therefore, a production architecture should not permanently hard-code a three-model hierarchy.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



For continuity with the earlier lessons, we will use three conceptual tiers throughout the worked examples.

| Conceptual tier      | Illustrative use                                                 |
| -------------------- | ---------------------------------------------------------------- |
| Small / Haiku-like   | Classification, extraction, routing and narrow high-volume tasks |
| Medium / Sonnet-like | General reasoning, coding and tool-assisted investigations       |
| Large / Opus-like    | Difficult reasoning and complex engineering tasks                |

These are teaching categories, not assertions that every model version within a family has identical capabilities.

### **Conceptual workload-to-model mapping**

Small tier

Narrow, well-defined tasks

Medium tier

General reasoning and agent workflows

Large tier

Demanding analysis and complex implementation

Illustrates increasing task demands, not measured model performance, current rankings or pricing.

### **3.1 Model identity versus model family**

A model family is a broad product category.

A model identity specifies the actual deployment target.

For example:

```
model_profile:

  family: sonnet

  model_id: approved-exact-model-id

  provider: anthropic

  deployment: direct-api

  capability_profile_version: "2.0"

  pricing_version: "approved-rate-card"

  evaluation_suite_version: "banking-v4"
```

Production routing should resolve to an approved model identity.

Do not assume that switching to another version within the same family preserves quality, tool behavior, context capacity or economics.

### **3.2 Provider platform compatibility**

The same model family can be offered through different provider platforms.

Those deployments may differ in:

- Model identifiers.
- Available models.
- Supported API features.
- Data residency.
- Authentication mechanisms.
- Rate limits.
- Batch capabilities.
- Pricing.
- Operational lifecycle.

This connects directly to Lesson 2.6: model migration and platform parity must be verified rather than assumed.

## **4. Model capability profiles**

A model router requires an explicit representation of model capabilities.

### **4.1 Why a model list is insufficient**

Consider:

```
MODELS = [    "small",    "medium",    "large",]
```

This configuration establishes names but tells the router nothing about suitability.

For example, a task may require structured output, image input, a large context window, tool use or asynchronous batch execution.

A model may be financially attractive but unable to satisfy the request contract.

### **4.2 Proposed capability contract**

```
from dataclasses import dataclass@dataclass(frozen=True)class ModelCapabilities:    model_id: str    provider: str    context_limit: int    maximum_output: int    modalities: frozenset[str]    supports_tools: bool    supports_structured_output: bool    supports_batch: bool    supports_prompt_cache: bool    approved_regions: frozenset[str]
```

This is a provider-neutral application contract, not an official Claude API schema.

A real capability profile should include applicable feature restrictions and be updated when model or deployment capabilities change.

### **4.3 Capability discovery versus workload validation**

The model capability API can help determine whether a model supports a particular feature.

It does not establish that the model performs a business task sufficiently well.

| Evidence                     | Establishes                             |
| ---------------------------- | --------------------------------------- |
| Provider model catalog       | Available model identities              |
| Provider capability metadata | Technical feature support               |
| Workload evaluation          | Suitability for specific tasks          |
| Security approval            | Authorized deployment and data handling |
| Performance benchmark        | Measured latency and throughput         |
| Financial rate card          | Applicable expenditure model            |

These evidence sources should remain distinct.

### **4.4 Capability is not quality**

A model supporting JSON output does not prove that its extracted financial values are correct.

A model supporting tool calls does not prove that it selects the correct banking operation.

A model supporting a large context window does not establish reliable reasoning across every token in that window.

**Feature compatibility is necessary, but workload suitability requires independent evaluation.**

## **5. Routing, cascading, retrying and scheduling**

These mechanisms are related but solve different engineering problems.

| Mechanism               | Decision point                        | Primary purpose                                       |
| ----------------------- | ------------------------------------- | ----------------------------------------------------- |
| Routing                 | Before execution                      | Select an appropriate initial model                   |
| Cascading               | After inspecting an output            | Recover eligible quality failures                     |
| Retrying                | After a recoverable execution failure | Repeat an operation                                   |
| Infrastructure fallback | During dependency failure             | Preserve availability through an approved alternative |
| Scheduling              | Before dispatch                       | Select synchronous or asynchronous execution          |
| Verification            | After execution                       | Establish whether the result is acceptable            |

### **5.1 Comparative execution sequence**

#### **Routing**

Task

Select initial model

Execute

#### **Cascading**

First attempt

Evaluate result

Accept or escalate

#### **Retrying**

Execution failure

Classify failure

Bounded retry

#### **Scheduling**

Eligible task

Check deadline

Online or batch

### **5.2 Why this distinction matters**

Suppose a first-stage model returns malformed JSON.

The appropriate response might be deterministic repair or an approved quality escalation.

Suppose the same model returns an HTTP rate-limit error.

The appropriate response might be a bounded retry after the required delay, queueing, or an approved infrastructure fallback.

Suppose the model produces a safety refusal.

The application must respect its applicable safety-handling policy. It must not indiscriminately try different models to evade a restriction.

Some Claude deployments provide documented provider-managed refusal fallback mechanisms. These should be treated as separately governed provider features, not permission to construct an unrestricted refusal-bypass cascade.

## **6. Routing as constrained optimization**

Let \\(x\\) represent an incoming task and \\(m\\) a candidate model.

The simplest economic routing objective is:

\\[ m^\*=\arg\min_m E[C(m,x)] \\]

However, this is incomplete.

The cheapest model may not satisfy mandatory requirements.

### **6.1 Eligible model set**

Define:

\\[ M\_{\text{eligible}}(x) = \\{m\in M:\text{all hard constraints hold}\\} \\]

The routing objective becomes:

\\[ m^\*= \arg\min\_{m\in M\_{\text{eligible}}(x)} E[C\_{\text{complete}}(m,x)] \\]

Subject to requirements such as:

\\[ Q(m,x)\ge Q\_{\min} \\]

\\[ L\_{95}(m,x)\le L\_{\max} \\]

\\[ R(m,x)\le R\_{\max} \\]

Here:

- \\(Q\\) represents evaluated workload quality.
- \\(L\_{95}\\) represents a relevant latency percentile.
- \\(R\\) represents a defined risk measure.
- \\(C\_{\text{complete}}\\) includes expected downstream execution expenditure.

These are estimated workload-level quantities. They do not guarantee the outcome of an individual future invocation.

### **6.2 Hard constraints versus optimization preferences**

| Hard constraint                         | Optimization preference             |
| --------------------------------------- | ----------------------------------- |
| Tenant is authorized to use model       | Prefer cheaper eligible model       |
| Required modality is supported          | Prefer warm cache                   |
| Data residency requirement is satisfied | Prefer lower expected latency       |
| Validated minimum quality is met        | Prefer fewer model invocations      |
| Required safety policy is supported     | Prefer greater available throughput |
| Conservative cost reservation succeeds  | Prefer lower expected expenditure   |

The optimization algorithm cannot trade away hard constraints in exchange for lower price.

### **6.3 No eligible model**

A routing engine must have an explicit representation of an empty eligible set.

```
if not eligible_models:    return RoutingDecision(        status="no_eligible_model",        model_id=None,    )
```

It must not silently select an arbitrary default model.

Appropriate recovery may include a human-review queue, workload deferral, a previously approved alternative or a structured failure response.

## **7. Model suitability depends on the task, not merely prompt length**

A long prompt is not necessarily a difficult reasoning task.

A short prompt is not necessarily easy.

### **7.1 Examples**

| Workload                                               | Input volume  | Reasoning complexity |
| ------------------------------------------------------ | ------------- | -------------------- |
| Extract a known field from a lengthy document          | High          | Potentially low      |
| Classify thousands of repetitive records               | High          | Potentially low      |
| Resolve a subtle regulatory contradiction              | Low or medium | High                 |
| Diagnose a concurrency race from a small code fragment | Low           | High                 |
| Compare evidence across several transactions           | Medium        | High                 |
| Reformat validated JSON                                | Low           | Low                  |

Prompt length is important for context capacity and financial estimation.

It is an unreliable stand-alone proxy for required intelligence.

### **7.2 Complexity versus business risk**

A model may easily understand a request that has serious consequences.

For example:

> Approve refund R-101 for $10,000.

The linguistic task is simple.

The operation is consequential.

A larger model does not remove the need for authorization, transaction validation, business-policy enforcement and mandatory human approval.

The router should distinguish:

\\[ \text{Task complexity} \ne \text{Business risk} \\]

### **7.3 Four-dimensional task classification**

| Dimension          | Example values                       |
| ------------------ | ------------------------------------ |
| Complexity         | Simple, moderate, complex            |
| Risk               | Low, controlled, high                |
| Urgency            | Interactive, deadline-bound, offline |
| Evidence condition | Complete, incomplete, contradictory  |

These dimensions will form the foundation of the routing policy in Part II.

# **Part II — Routing Strategies and Production Policy Architecture**

## **8. Static model routing**

Static routing assigns a predefined model to each workload.

It is the simplest model-selection architecture and is frequently the most appropriate starting point.

### **8.1 Workload-specific configuration**

```
routing_policy:
  version: "1.0"

  workloads:

    refund_classification:
      model: approved-small-model

    transaction_extraction:
      model: approved-small-model

    policy_question_answering:
      model: approved-medium-model

    complex_regulatory_analysis:
      model: approved-large-model
      human_review_required: true
```

The routing decision is determined by the trusted workload identifier rather than by a model's interpretation of the task.

### **8.2 Implementation**

```
def static_route(    workload_id,    routing_configuration,):    if workload_id not in routing_configuration:        raise ValueError(            "Unsupported workload"        )    return routing_configuration[        workload_id    ]
```

A real implementation should validate the selected model against current tenant authorization, provider capabilities and deployment state.

### **8.3 Advantages and disadvantages**

| Advantage                           | Disadvantage                             |
| ----------------------------------- | ---------------------------------------- |
| Highly predictable                  | Cannot adapt to task-specific difficulty |
| Easy to audit                       | Can overprovision simple requests        |
| Simple to test                      | Can underprovision exceptional requests  |
| No additional classifier invocation | Requires manual policy maintenance       |
| Low routing latency                 | Less responsive to workload drift        |

### **8.4 When static routing is sufficient**

Static routing is particularly effective when:

- Workloads are narrowly defined.
- Task complexity is relatively homogeneous.
- The model has been independently validated.
- Regulatory requirements favor predictable configurations.
- Additional routing overhead would exceed expected savings.

Do not introduce a learned router merely because dynamic routing sounds more advanced.

Complexity should be justified by measurable economic or operational benefit.

## **9. Deterministic rule-based routing**

Rule-based routing evaluates trusted task attributes before choosing a model.

Unlike static routing, it can make different decisions within the same workload.

### **9.1 Example task features**

```
@dataclass(frozen=True)class TaskFeatures:    workload: str    complexity: str    risk: str    evidence_count: int    conflicting_evidence: bool    estimated_input_tokens: int    requires_tools: bool    requires_human_review: bool
```

These features should be derived from trusted application state, validated classifiers or deterministic observations.

### **9.2 Example routing rules**

```
def route_refund_investigation(task):    if task.requires_human_review:        return "review"    if task.risk == "high":        return "review"    if task.conflicting_evidence:        return "large"    if task.complexity == "complex":        return "large"    if task.requires_tools:        return "medium"    if task.evidence_count > 5:        return "medium"    return "small"
```

The example intentionally separates mandatory review from model intelligence.

### **9.3 Rule-ordering problem**

Consider the following incorrect implementation.

```
def unsafe_route(task):    if task.complexity == "simple":        return "small"    if task.risk == "high":        return "review"    return "medium"
```

A high-risk task classified as simple would be routed to the small model before the high-risk condition is examined.

This is a policy precedence defect.

### **9.4 Correct precedence**

Mandatory restrictions should be evaluated before optimization rules.

A routing-policy language should make this precedence explicit.

### **9.5 Rule interaction testing**

Rule-based systems can become difficult to maintain as conditions accumulate.

For example:

| Rule | Condition                    | Decision         |
| ---- | ---------------------------- | ---------------- |
| R1   | Simple classification        | Small            |
| R2   | More than five documents     | Medium           |
| R3   | Conflicting evidence         | Large            |
| R4   | High-risk operation          | Mandatory review |
| R5   | Tenant prohibits large model | Exclude large    |

A request may satisfy several rules simultaneously.

The engineering team must define whether rules are mutually exclusive, ordered by priority, or combined into an eligible model set.

Prefer explicit policy composition over accidental dependence on source-code ordering.

## **10. Classifier-based routing**

A classifier-based router predicts the appropriate workload class or difficulty category.

It can be useful when deterministic attributes are insufficient.

### **10.1 Typical architecture**

The classifier might be implemented using:

| Classifier type                         | Characteristics                                            |
| --------------------------------------- | ---------------------------------------------------------- |
| Traditional machine-learning classifier | Low inference cost; needs labeled features                 |
| Embedding-based classifier              | Useful for semantic workload grouping                      |
| Small language model                    | Flexible classification of natural-language tasks          |
| Rules plus classifier                   | Mandatory constraints combined with statistical prediction |

### **10.2 Classifier output contract**

A useful classifier should return structured information rather than an unrestricted model choice.

```
{
  "task_type": "policy_investigation",
  "predicted_complexity": "moderate",
  "confidence": 0.87,
  "requires_multiple_sources": true,
  "contains_conflicting_evidence": false
}
```

The runtime then evaluates this information under its trusted policy.

The classifier must not be permitted to establish authorization, grant financial resources or override mandatory review.

### **10.3 Classification errors**

Suppose a classifier incorrectly labels a complex regulatory investigation as routine extraction.

Potential consequences include:

- Routing to an insufficiently capable model.
- Increased downstream escalation.
- Incorrect acceptance.
- Unnecessary retries.
- Increased overall expenditure.

The classifier itself becomes another production component requiring evaluation and observability.

### **10.4 The routing overhead problem**

Assume:

- Direct execution costs $0.04.
- A routing classifier costs $0.005.
- The classifier routes 70% of requests to a $0.01 model.
- The remaining 30% go directly to the $0.04 model.

Expected initial execution cost:

\\[ 0.7(0.01)+0.3(0.04)=\\$0.019 \\]

Including the classifier:

\\[ 0.005+0.019=\\$0.024 \\]

The modeled saving is 40% relative to direct execution.

However, this excludes classification errors, subsequent validation and escalation.

If the classifier costs $0.025 instead, the same strategy costs $0.044 before any recovery.

A classifier must justify its own expenditure.

## **11. Learned routing and conditional model performance**

A more advanced router does not merely predict task difficulty.

It estimates how each eligible model is likely to perform on the task.

### **11.1 Conditional acceptance estimates**

Define:

\\[ q_m(x)=P(A\mid m,x) \\]

Where:

- \\(x\\) is the task or its feature representation.
- \\(m\\) is a candidate model.
- \\(A\\) means the output satisfies the independent acceptance requirements.

The router may also estimate:

\\[ c_m(x)=E[C\mid m,x] \\]

\\[ l_m(x)=E[L\mid m,x] \\]

These estimates allow the application to compare expected quality, expenditure and latency.

### **11.2 Training evidence**

A learned router requires paired workload evidence.

For each representative task, the engineering team should ideally know how multiple eligible models performed.

```
Task 001
    Small model:
        accepted = true
        cost = 0.008
        latency = 1.2 s

    Medium model:
        accepted = true
        cost = 0.024
        latency = 2.5 s

    Large model:
        accepted = true
        cost = 0.060
        latency = 5.1 s
```

Another task may fail on the small and medium models but pass on the large model.

The router learns from the relationship between task characteristics and model outcomes.

### **11.3 Selection-bias problem**

Production logs only reveal the outcomes of models that were actually selected.

Suppose the existing router sends every complex task to the large model.

The logs contain no direct evidence of how the small model would have performed on those same complex tasks.

A learned router trained only on these logs may inherit the original policy's blind spots.

This is a form of selection bias.

### **11.4 Counterfactual evaluation**

Possible approaches include:

| Approach                          | Benefit                              | Limitation                                     |
| --------------------------------- | ------------------------------------ | ---------------------------------------------- |
| Paired offline evaluation         | Compare models on identical tasks    | Additional model expenditure                   |
| Approved shadow execution         | Collect alternative-model evidence   | Privacy, cost and side-effect constraints      |
| Controlled randomized exploration | Improve unbiased comparison          | Must remain within eligible safe policies      |
| Statistical off-policy estimation | Estimate alternative policy outcomes | Requires suitable logging assumptions and data |

For regulated workloads, exploration must never expose customers to unauthorized or insufficiently validated execution paths.

Shadow experiments should avoid consequential external operations.

### **11.5 Workload distribution drift**

A router trained on historical customer-support tickets may become less reliable when the organization launches a new product.

New vocabulary, policies and task patterns can alter the relationship between classification features and model suitability.

A model-routing system therefore needs its own versioning and drift-monitoring strategy.

## **12. Confidence scores and calibration**

A classifier or learned router may report confidence scores.

However, a confidence score is useful for financial decisions only when its interpretation is sufficiently reliable.

### **12.1 Uncalibrated confidence**

Suppose a router assigns a 90% confidence score to 1,000 routing decisions.

If only 650 decisions are actually suitable, the score is substantially overconfident.

A reported probability of 90% should not automatically be treated as a verified 90% success likelihood.

### **12.2 Calibration example**

| Predicted suitability | Independently observed suitability |
| --------------------- | ---------------------------------- |
| 50%                   | 48%                                |
| 60%                   | 56%                                |
| 70%                   | 64%                                |
| 80%                   | 71%                                |
| 90%                   | 76%                                |
| 95%                   | 82%                                |

### **Router calibration**

Perfect calibration

Illustrative router

The synthetic router becomes increasingly overconfident at high predicted probabilities.

If this router automatically sends every task with confidence above 90% to the small model, actual suitability may be substantially below the intended target.

### **12.3 Calibration methods**

Common statistical techniques include temperature scaling, Platt scaling and isotonic regression.

The appropriate method depends on the classifier, dataset size and output characteristics.

Calibration must use independent validation evidence.

Do not fit a calibration transformation to the training dataset and report its apparent performance as independent verification.

### **12.4 Abstention**

When the router lacks sufficient evidence, it should be able to abstain.

```
if predicted_suitability < minimum_confidence:    return "use_validated_baseline"
```

Abstention can be economically valuable when incorrect cheap-model routing would trigger expensive rework.

The fallback still needs to satisfy current capability and authorization requirements.

## **13. Hybrid routing architecture**

For enterprise workloads, a hybrid routing architecture is often the most practical design.

It combines deterministic mandatory constraints with optional learned predictions.

### **13.1 Two-stage routing decision**

Authenticated task context

**Stage A — Mandatory eligibility**

Authorization · Risk · Capability · Data handling

Eligible model set

**Stage B — Economic ranking**

Validated quality · Expected cost · Latency · Cache locality

Ranked execution plan

**Financial and operational admission**

Reserve before billable dispatch

### **13.2 Illustrative eligibility calculation**

Suppose five candidate models are available.

| Candidate | Authorized | Tools supported | Context fits | Quality validated | Eligible |
| --------- | ---------- | --------------- | ------------ | ----------------- | -------- |
| A         | Yes        | No              | Yes          | Yes               | No       |
| B         | Yes        | Yes             | No           | Yes               | No       |
| C         | No         | Yes             | Yes          | Yes               | No       |
| D         | Yes        | Yes             | Yes          | Yes               | Yes      |
| E         | Yes        | Yes             | Yes          | Yes               | Yes      |

The statistical ranking stage only compares D and E.

It cannot restore an excluded model merely because its predicted cost is lower.

### **13.3 Ranking function**

A simplified ranking score might be:

\\[ Score(m,x)= E[C_m] +\alpha E[L_m] +\beta E[C\_{\text{rework},m}] \\]

Where the coefficients express approved business preferences in compatible units.

For example, \\(\alpha\\) may represent the modeled business cost of an additional second of latency.

Avoid combining raw dollar expenditure, seconds and probabilities using arbitrary coefficients without documenting the interpretation.

### **13.4 Policy explainability**

A routing decision should produce an explanation suitable for operational auditing.

```
routing_decision:
  policy_version: "3.1"

  selected_model: approved-medium-model

  eligible_models:
    - approved-medium-model
    - approved-large-model

  excluded_models:
    - model: approved-small-model
      reason: required_tool_capability_missing

  decision_basis:
    workload_quality_threshold: satisfied
    expected_execution_cost: lower
    deadline_feasible: true

  escalation:
    allowed: true
    maximum_stages: 2
```

This is runtime decision metadata, not the model's private reasoning.

The explanation should be generated by the policy engine itself.

## **14. Effort, output limits and execution configurations**

Routing is not limited to choosing a model identity.

A model can expose multiple execution configurations, including supported reasoning-effort settings, output allowances and service modes.

### **14.1 Configuration-aware routing**

A candidate execution configuration can be represented as:

```
@dataclass(frozen=True)class ExecutionProfile:    model_id: str    effort: str | None    max_output_tokens: int    execution_mode: str    prompt_profile_version: str    price_version: str
```

Two requests sent to the same model may have different economics because their execution profiles differ.

### **14.2 Illustrative trade-off**

| Profile                             | Cost/task | Acceptance | P95 latency |
| ----------------------------------- | --------- | ---------- | ----------- |
| Medium model, lower effort          | $0.016    | 91%        | 2.2 s       |
| Medium model, higher effort         | $0.028    | 96%        | 4.8 s       |
| Large model, standard configuration | $0.050    | 98%        | 5.0 s       |

For a workload requiring 95% acceptance and P95 below five seconds, the medium model with higher effort is the cheaper eligible profile.

All values are hypothetical.

Actual supported effort parameters and generation controls depend on the selected model and provider. Anthropic's cost-optimization documentation specifically discusses evaluating model selection and effort together.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **14.3 The output cap trap**

Reducing maximum output tokens may lower expenditure.

But an excessively restrictive cap can increase truncated responses, malformed structured output or incomplete task results.

The application might then spend additional resources repairing or repeating the task.

Output caps should be validated against actual task requirements.

### **14.4 Routing decision rule**

Treat each combination of model, supported generation settings and execution mode as a distinct evaluated execution profile when those differences materially affect quality, cost or latency.

Do not assume that a model family has one universal performance-cost point.

# **Part III — Model Cascades, Acceptance Gates and Quality Economics**

## **15. Understanding model cascades**

A model cascade is a bounded execution strategy in which the application begins with an economical eligible model and escalates selected tasks only when required.

The key mechanism is independent acceptance testing between stages.

### **15.1 Two-stage cascade**

The first-stage model is not trusted simply because it returned a successful HTTP response.

The second-stage model is not automatically trusted simply because it is more capable.

Both outputs must satisfy the applicable acceptance criteria.

### **15.2 A practical extraction example**

Suppose the banking assistant receives a synthetic transaction record.

```
{
  "transaction_id": "TX-101",
  "currency": "SGD",
  "original_amount": "350.00",
  "previous_refunds": "100.00",
  "requested_refund": "50.00"
}
```

The first-stage model extracts:

```
{
  "transaction_id": "TX-101",
  "remaining_refundable_amount": "300.00"
}
```

A deterministic validator calculates the amount remaining before the new refund:

\\[ 350-100=250 \\]

The model output is incorrect.

Depending on the task contract, the runtime could:

- Calculate the derived amount deterministically.
- Repair a narrowly defined formatting defect.
- Escalate a semantic extraction or interpretation failure.
- Return the task for human review.

In this particular example, deterministic arithmetic is preferable to asking increasingly capable models to calculate a simple authoritative business quantity.

### **15.3 The cheapest model invocation may be no invocation**

A professional cascade should include deterministic alternatives where appropriate.

If the task is a known database lookup, arithmetic calculation, permission decision or schema transformation, an LLM may be unnecessary.

Model routing should not make the system more agentic than the underlying business task requires.

## **16. Acceptance gates — The central mechanism of a cascade**

A cascade's economic value depends on distinguishing usable outputs from outputs requiring recovery.

The acceptance gate is therefore one of the most important components.

### **16.1 Gate hierarchy**

| Gate                     | Responsibility                                    |
| ------------------------ | ------------------------------------------------- |
| Protocol gate            | Verify API response and stop condition            |
| Schema gate              | Verify output structure                           |
| Deterministic gate       | Verify arithmetic and explicit business rules     |
| Grounding gate           | Verify evidence support                           |
| Semantic evaluation gate | Assess correctness against task-specific criteria |
| Policy gate              | Enforce authorization and safety restrictions     |
| Human review             | Establish approval where required                 |

A schema gate is not a semantic evaluator.

A semantic evaluator is not an authorization authority.

A human reviewer does not eliminate the need for deterministic controls.

### **16.2 Layered acceptance architecture**

This is a logical model. Production implementations may evaluate some independent checks concurrently or enforce policy restrictions before any model invocation.

### **16.3 Structured validation result**

Avoid returning only a boolean.

```
from dataclasses import dataclassfrom enum import Enumclass ValidationStatus(Enum):    PASS = "pass"    QUALITY_FAILURE = "quality_failure"    POLICY_FAILURE = "policy_failure"    MISSING_EVIDENCE = "missing_evidence"    EVALUATOR_UNAVAILABLE = "evaluator_unavailable"@dataclass(frozen=True)class ValidationResult:    status: ValidationStatus    failed_checks: tuple[str, ...]    evaluator_version: str    escalation_permitted: bool
```

A boolean `False` cannot explain whether another model is likely to help.

### **16.4 Gate failures must be classified**

Consider these two failures.

```
Failure A:
    Required classification field is missing.

Failure B:
    Requested transaction is outside
    the employee's authorized scope.
```

Failure A may be recoverable through repair or model escalation.

Failure B requires access denial.

The application must not interpret both as generic low-confidence outputs and send them to a stronger model.

## **17. False acceptance and unnecessary escalation**

A cascade's acceptance gate can make two important types of error.

### **17.1 Confusion matrix**

Consider 1,000 first-stage outputs independently labeled using a trusted evaluation dataset.

Of these:

- 800 are genuinely acceptable.
- 200 are genuinely unacceptable.

Suppose the gate produces the following decisions.

| Actual quality | Gate accepts | Gate escalates | Total     |
| -------------- | ------------ | -------------- | --------- |
| Acceptable     | 720          | 80             | 800       |
| Unacceptable   | 20           | 180            | 200       |
| **Total**      | **740**      | **260**        | **1,000** |

False acceptance among bad outputs

# **10%**

20 / 200

Unnecessary escalation among good outputs

# **10%**

80 / 800

Overall escalation rate

# **26%**

260 / 1,000

Bad outputs among gate-accepted results

# **2.70%**

20 / 740

Synthetic evaluation results. These metrics have different denominators and should not be treated as interchangeable.

### **17.2 False acceptance**

A false acceptance occurs when the gate releases an unacceptable output.

This can introduce incorrect financial information, unsupported policy explanations or defective software changes.

False acceptance is especially serious when the result affects a consequential business decision.

### **17.3 Unnecessary escalation**

An unnecessary escalation occurs when the first-stage output is already acceptable, but the gate invokes another model.

This consumes additional resources and may delay the final response.

It can also create a correctness regression if the second model replaces an already valid answer with an incorrect one.

### **17.4 Why escalation rate alone is misleading**

An organization may establish a target of less than 10% escalation.

The engineering team could achieve that target simply by making the acceptance gate more permissive.

This might improve apparent cost efficiency while increasing the number of incorrect outputs released into production.

The correct objective is not to minimize escalation unconditionally.

It is to minimize unnecessary escalation while keeping false acceptance within approved limits.

## **18. Acceptance threshold calibration**

Suppose the gate assigns an acceptance score \\(s\\) to each candidate output.

The application accepts when:

\\[ s\ge t \\]

Where \\(t\\) is the configured threshold.

A larger threshold generally makes acceptance more restrictive.

However, the actual relationship depends on how the evaluator behaves.

### **18.1 Illustrative threshold outcomes**

| Threshold policy | Correctly accepted | Falsely accepted | Escalated |
| ---------------- | ------------------ | ---------------- | --------- |
| Permissive       | 780                | 60               | 160       |
| Balanced         | 720                | 20               | 260       |
| Strict           | 600                | 4                | 396       |

The strict threshold produces fewer false acceptances but substantially more escalations.

### **18.2 Interactive threshold simulator**

1,000 synthetic first-stage outputs · 800 good and 200 bad

PermissiveBalancedStrict

Correctly accepted

**720**



Falsely accepted

**20**



Unnecessarily escalated

**80**



Correctly escalated

**180**



False acceptance among bad outputs

# **10.0%**

Overall escalation rate

# **26.0%**

Unnecessary escalation among good outputs

**10.0%**

Modeled total cascade charge

**$22.92**

Assumes $0.012 first-stage cost and $0.042 per escalation. Second-stage quality and errors are not modeled here.

### **18.3 Threshold selection process**

A production threshold should be selected using the following sequence:

1. Establish task-specific risk tolerance.
2. Define the maximum acceptable false-acceptance rate.
3. Evaluate candidate thresholds on held-out data.
4. Reject thresholds that fail mandatory requirements.
5. Compare the financial and latency effects of the remaining thresholds.
6. Deploy the chosen threshold progressively.
7. Monitor evaluator drift and actual business outcomes.

### **18.4 Statistical uncertainty**

Suppose a gate accepts 100 independently evaluated outputs and none are found incorrect.

This does not establish a true false-acceptance probability of zero.

Under a simple independent binomial approximation, the rule of three gives an approximate upper 95% confidence bound of:

\\[ 3/100=3\\% \\]

For very low tolerated failure rates, substantially larger and more representative evaluation samples may be required.

## **19. Two-stage cascade cost model**

Let:

- \\(C_1\\) be the first-stage model charge.
- \\(V_1\\) be its validation cost.
- \\(e\\) be the fraction of requests reaching stage two.
- \\(C_2\\) be the mean second-stage charge conditional on escalation.
- \\(V_2\\) be the second-stage validation cost.

Then:

\\[ E[C\_{\text{cascade}}] = C_1+V_1+e(C_2+V_2) \\]

For convenience, define:

\\[ A=C_1+V_1 \\]

\\[ B=C_2+V_2 \\]

Then:

\\[ E[C\_{\text{cascade}}]=A+eB \\]

### **19.1 Instructional cost assumptions**

| Component               | Cost   |
| ----------------------- | ------ |
| First-stage model       | $0.010 |
| First-stage validation  | $0.002 |
| Second-stage model      | $0.040 |
| Second-stage validation | $0.002 |
| Escalation probability  | 25%    |

Expected cascade cost:

\\[ 0.012+0.25(0.042) =\\$0.0225 \\]

Direct execution using the second-stage model and validator costs $0.042.

The modeled reduction is:

\\[ 1-\frac{0.0225}{0.042} \approx46.43\\% \\]

### **19.2 Monthly fleet economics**

| Strategy          | Submitted tasks | Cost/task | Monthly expenditure |
| ----------------- | --------------- | --------- | ------------------- |
| Direct execution  | 100,000         | $0.0420   | $4,200              |
| Two-stage cascade | 100,000         | $0.0225   | $2,250              |

The cascade produces $1,950 in modeled monthly savings.

These figures exclude additional costs not represented in the illustrative stage prices.

### **19.3 Conditional escalation cost**

A common modeling error is to assume that the average direct-model cost equals the average second-stage cost.

Escalated tasks are often harder than the general workload.

They may contain:

- Longer evidence context.
- More complex reasoning.
- First-stage failure diagnostics.
- Additional validation requirements.
- Larger output allowances.

Therefore, \\(B\\) must represent the actual conditional cost of escalated tasks.

Suppose the conditional stage-two cost is $0.060 rather than $0.042.

At the same 25% escalation rate:

\\[ 0.012+0.25(0.060) =\\$0.027 \\]

The saving falls to approximately 35.7%.

## **20. Cascade break-even analysis**

Let \\(D\\) represent the cost of direct execution.

The cascade is cheaper when:

\\[ A+eB\<D \\]

Rearranging:

\\[ e<\frac{D-A}{B} \\]

Assuming \\(B>0\\), the right-hand expression is the break-even escalation fraction.

### **20.1 Worked example**

\\[ A=0.012,\quad B=0.042,\quad D=0.042 \\]

\\[ e<\frac{0.042-0.012}{0.042} \\]

\\[ e<0.714286 \\]

The cascade is financially favorable per submitted task when escalation is below approximately 71.43%.

At 100% escalation, it costs:

\\[ 0.012+0.042=\\$0.054 \\]

That is approximately 28.6% more expensive than direct execution.

### **20.2 Boundary cases**

| Break-even value           | Meaning                                                                 |
| -------------------------- | ----------------------------------------------------------------------- |
| Less than or equal to zero | Cascade cannot produce strict savings for any feasible escalation rate  |
| Between zero and one       | Cascade is cheaper below the threshold                                  |
| Exactly one                | Cascade saves money unless every request escalates                      |
| Greater than one           | Cascade is cheaper across all feasible escalation rates under the model |

These statements apply to the specified expenditure model. They do not establish quality equivalence.

### **20.3 Interactive cascade economics simulator**

Illustrative cost per stage, including validation

First-stage cost ($)

Conditional escalation cost ($)

Direct execution cost ($)

Escalation probability

**25%**

Monthly submitted tasks

**100,000**



Cascade

Direct

Break-even

Expected cascade charge/task

# **$0.0225**

Break-even escalation

# **71.4%**

Monthly cascade cost

**$2,250**

Monthly direct cost

**$4,200**

Monthly modeled saving

# **$1,950**

Financial comparison only. Quality, risk and latency constraints must be evaluated independently. A break-even outside 0–100% indicates no interior crossover.

### **20.4 Interpretation**

If almost every request escalates, the first-stage model becomes an expensive preliminary step.

The correct optimization may be to identify those tasks earlier and route them directly to the stronger model.

This demonstrates how predictive routing and reactive cascading can complement one another.

## **21. Quality-adjusted cascade economics**

Cost per submitted task is incomplete when execution strategies achieve different acceptance rates.

### **21.1 Quality-adjusted break-even**

Let:

- \\(q_C\\) be the genuine workflow acceptance probability for the cascade.
- \\(q_D\\) be the genuine acceptance probability for direct execution.

For positive acceptance rates:

\\[ \frac{A+eB}{q_C} < \frac{D}{q_D} \\]

Rearranging:

\\[ e< \frac{Dq_C/q_D-A}{B} \\]

This is the quality-adjusted financial break-even under fixed acceptance-rate assumptions.

In reality, the cascade acceptance rate can itself depend on the escalation threshold, so the relationship may require numerical evaluation rather than a single fixed threshold.

### **21.2 Worked example**

Suppose:

| Metric                    | Cascade  | Direct execution |
| ------------------------- | -------- | ---------------- |
| Cost/task                 | $0.0225  | $0.042           |
| Acceptance rate           | 95%      | 98%              |
| Cost per accepted outcome | $0.02368 | $0.04286         |

The cascade reduces modeled cost per accepted outcome by approximately 44.7%.

However, if the mandatory business acceptance requirement is 97%, the cascade is still ineligible.

### **21.3 Modeling first-stage and second-stage quality**

Suppose the first-stage gate accepts 740 outputs from a population of 1,000.

Independent labeling establishes that 720 are genuinely acceptable and 20 are unacceptable.

The remaining 260 outputs escalate.

Assume independent evaluation of the escalated cohort establishes that 234 second-stage results are genuinely acceptable and released.

The total genuine accepted outcomes are:

\\[ 720+234=954 \\]

The workflow's true acceptance rate is 95.4%.

The original 20 false acceptances remain a separate risk concern.

### **21.4 Why quality cannot be modeled as unconditional model accuracy**

A second-stage model may achieve 98% accuracy on a representative general test dataset.

That does not mean it achieves 98% accuracy on the subset that the first model failed.

The escalated subset is selected precisely because it contains harder tasks or problematic outputs.

Estimate:

\\[ P(A_2\mid \text{escalation}) \\]

Rather than substituting:

\\[ P(A_2) \\]

This distinction is critical in reliable cascade forecasting.

## **22. Multistage cascades**

A two-stage cascade may be extended to three or more stages when evaluation evidence justifies the additional complexity.

### **22.1 Three-stage expected cost**

Let:

- \\(A_1\\), \\(A_2\\), \\(A_3\\) be conditional mean stage costs.
- \\(e_1\\) be the probability of reaching stage two.
- \\(e_2\\) be the probability of reaching stage three conditional on reaching stage two.

Then:

\\[ E[C]=A_1+e_1A_2+e_1e_2A_3 \\]

### **22.2 Worked example**

| Stage  | Cost   | Progression probability        |
| ------ | ------ | ------------------------------ |
| Small  | $0.012 | 30% progress to medium         |
| Medium | $0.042 | 20% of those progress to large |
| Large  | $0.090 | Final stage                    |

The probability of reaching the large model is:

\\[ 0.30(0.20)=0.06 \\]

Expected expenditure:

\\[ 0.012+0.30(0.042)+0.06(0.090) \\]

\\[ =\\$0.030 \\]

The maximum modeled expenditure for a task reaching all stages is:

\\[ 0.012+0.042+0.090=\\$0.144 \\]

### **22.3 Stage probability visualization**

**100,000 submitted tasks**

**Stage 1 — 100,000 invocations**

$1,200 modeled expenditure

30% reach stage 2

**Stage 2 — 30,000 invocations**

$1,260 modeled expenditure

20% of stage 2 reach stage 3

**Stage 3 — 6,000 invocations**

$540 modeled expenditure

Total modeled expenditure

# **$3,000**

Average cost per submitted task

**$0.030**

Progression counts do not establish the number of genuinely accepted outcomes.

### **22.4 Maximum stage count**

Every additional stage introduces potential costs:

- Another model request.
- Another validation operation.
- More context.
- Additional latency.
- More financial reservations.
- Another failure and recovery boundary.

A cascade must have an explicit maximum stage count.

Do not repeatedly alternate between models until one returns an answer that the application is willing to accept.

### **22.5 Generalized expected cost**

For \\(n\\) stages:

\\[ E[C]= \sum\_{k=1}^{n} A_k \prod\_{j=1}^{k-1}e_j \\]

The empty product for stage one is one.

This provides a useful mathematical model for bounded multistage workflows, provided each stage's cost and progression probability are estimated from the correct conditional population.

## **23. Cascade latency and deadline economics**

A cascade may improve average response time while worsening tail latency.

### **23.1 Sequential latency model**

Assume:

| Execution component              | Time  |
| -------------------------------- | ----- |
| First stage including validation | 1.2 s |
| Additional second stage          | 3.2 s |
| Escalation rate                  | 25%   |

Expected latency:

\\[ E[L]=1.2+0.25(3.2)=2.0\text{ s} \\]

A directly executed second-stage request takes 3.2 seconds in this illustrative model.

However, escalated requests take:

\\[ 1.2+3.2=4.4\text{ s} \\]

### **23.2 Interactive latency distribution**

Idealized two-point latency distribution

First-stage latency

**1.2 s**



Additional escalation latency

**3.2 s**



Escalation probability

**25%**



P95 service-level objective

**4.0 s**



Mean cascade latency

# **2.00s**

P95 cascade latency

# **4.4s**

Direct second-stage latency

**3.2s**

Modeled P95 requirement

**Not satisfied**

Uses the inverse-CDF percentile of a deterministic two-path distribution. Real provider latency is variable and requires end-to-end measurement.

### **23.3 Why percentiles cannot simply be added**

In production, each stage has a latency distribution.

The P95 latency of a complete workflow is not necessarily the sum of the P95 latency values of its components.

Stage latency may be correlated, and only a subset of tasks may execute additional stages.

Measure complete execution traces rather than constructing unsupported percentile claims from component averages.

### **23.4 Deadline-aware escalation**

Before dispatching another stage:

```
remaining = deadline - monotonic()if remaining < required_execution_slack:    return defer_or_review()
```

A latency estimate determines whether escalation appears feasible.

An actual timeout and cancellation policy enforce the execution deadline.

These are different mechanisms.

### **23.5 Direct routing for likely escalations**

If a task is highly likely to fail the cheaper first stage and has a strict deadline, direct routing may produce better economics and lower tail latency.

A well-designed router should identify such cohorts using independent evaluation evidence.

# **Part IV — Asynchronous Batch Processing and Combined Execution Economics**

## **24. Understanding batch inference**

Many enterprise AI workloads do not require immediate results.

Examples include historical document classification, evaluation suites, overnight transaction analysis and knowledge-base enrichment.

These workloads can potentially use provider-managed asynchronous batch processing.

### **24.1 Synchronous versus asynchronous execution**

#### **Synchronous Messages**

Interactive request

Messages API

Immediate or streamed response

Application waits for inference.

#### **Message Batches**

Persistent task queue

Message Batches API

Poll and retrieve results

Application processes results asynchronously.

### **24.2 Client-side batching is not provider batch pricing**

Consider:

```
results = await asyncio.gather(    *[        invoke_model(task)        for task in tasks    ])
```

This executes multiple requests concurrently.

It does not, by itself, qualify them for provider-managed batch pricing.

Concurrency optimizes scheduling and throughput. Provider batch execution uses a separate API and pricing arrangement.

### **24.3 Queueing is not batch inference**

An application can place ordinary synchronous Messages requests into a durable job queue.

That creates an asynchronous application workflow.

However, the underlying model requests may still use standard synchronous API pricing.

The architecture must distinguish:

| Pattern                      | Execution semantics                              |
| ---------------------------- | ------------------------------------------------ |
| Client-side parallelism      | Multiple ordinary requests                       |
| Application background queue | Deferred execution of ordinary requests          |
| Provider Message Batches     | Dedicated asynchronous inference API             |
| Model cascade                | Conditional execution of additional model stages |

These mechanisms can be combined, but they are not interchangeable.

## **25. Claude Message Batches API mechanics**

The current Claude documentation describes Message Batches as asynchronous processing of independent Messages requests with discounted model-token pricing.

Important service characteristics include:

| Characteristic      | Documented behavior                                                |
| ------------------- | ------------------------------------------------------------------ |
| Batch size          | Up to 100,000 requests or 256 MB, whichever limit is reached first |
| Processing window   | Up to 24 hours; incomplete items may expire                        |
| Result availability | After batch processing ends                                        |
| Result ordering     | Not guaranteed to match submission order                           |
| Result retention    | Available for download for 29 days after batch creation            |
| Request identity    | Unique `custom_id` within the batch                                |
| Streaming           | Unsupported inside batch requests                                  |
| Data handling       | Currently not ZDR-eligible or HIPAA-eligible                       |

These details are specific to the documented Claude batch capability and must be checked for the actual deployment.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **25.1 Individual request independence**

Each batch item is processed independently.

Submitting two requests in the same batch does not establish a causal dependency between them.

For example:

```
Item A:
    Extract refund policy conditions.

Item B:
    Evaluate a refund against the extracted
    conditions from Item A.
```

Item B cannot automatically consume Item A's generated output merely because both requests belong to the same batch.

The application must construct a second execution stage after retrieving and validating Item A's result.

### **25.2 Appropriate use cases**

| Workload                                | Batch suitability                                     |
| --------------------------------------- | ----------------------------------------------------- |
| Interactive employee question           | Poor                                                  |
| Historical refund-reason classification | Strong                                                |
| Large offline evaluation suite          | Strong if deadlines permit                            |
| Immediate transaction authorization     | Poor                                                  |
| Monthly compliance document enrichment  | Potentially strong, subject to data-handling approval |
| Time-sensitive fraud response           | Usually poor                                          |
| Offline coding-agent benchmark          | Strong for independent model requests                 |

A task's ability to tolerate delayed results is a fundamental eligibility condition.

### **25.3 A crucial enterprise restriction**

Do not assume that because a tenant is authorized to use the ordinary Messages API, it is also authorized to use Message Batches.

Batch processing has distinct data-handling and result-retention characteristics.

This is especially important for banking, healthcare and other regulated workloads.

Batch authorization must be evaluated independently.

## **26. Batch lifecycle and durable job orchestration**

The application should model the complete asynchronous lifecycle.

### **26.1 Logical batch state machine**

These are application-level states.

They are not all provider API status names.

### **26.2 Application versus provider state**

| Application state | Meaning                                                 |
| ----------------- | ------------------------------------------------------- |
| Prepared          | Submission manifest assembled and authorized            |
| Reserved          | Required financial capacity held                        |
| Submitting        | External creation may be in progress                    |
| Processing        | Provider batch identity known                           |
| Unknown           | Submission outcome cannot be established                |
| Retrieving        | Result processing is underway                           |
| Reconciled        | Terminal results have been attributed and accounted for |

A provider batch reporting that it has ended does not mean that the application's business processing has completed.

The application must still retrieve, reconcile, validate and publish eligible outputs.

### **26.3 Persistent submission manifest**

Before submitting a batch, create a durable manifest.

```
batch_manifest:

  local_batch_id: batch-local-001

  tenant_id: compliance

  workload_id: historical-refund-classification

  routing_policy_version: "3.0"

  pricing_version: teaching-v1

  request_count: 1000

  financial:
    reserved_nano_usd: 10000000000

  items:
    - custom_id: item-0001
      logical_task_id: refund-record-001
      attempt_id: attempt-0001
      model_id: approved-small-model

    - custom_id: item-0002
      logical_task_id: refund-record-002
      attempt_id: attempt-0002
      model_id: approved-small-model
```

This is an illustrative internal schema.

The manifest establishes the expected result population and its financial ownership.

### **26.4 Ambiguous batch submission**

Suppose the application calls the provider's batch creation endpoint.

The network connection times out before it receives a batch ID.

The provider may already have created the batch.

Blindly resubmitting the entire manifest can duplicate a large amount of expenditure.

A reliable implementation should:

- Persist submission intent before dispatch.
- Retain the financial reservation.
- Record all available request-correlation evidence.
- Reconcile the uncertain submission where supported.
- Require explicit authorization before a potentially duplicate redispatch.

An item-level `custom_id` does not by itself provide a provider-wide submission idempotency guarantee.

## **27. Claude Python SDK batch integration**

The following code illustrates how to integrate with the Messages batch interface.

It has not been executed against the live API during this lesson.

### **27.1 Create a batch**

```
import osfrom anthropic import Anthropicclient = Anthropic(    max_retries=0)model_id = os.environ[    "CLAUDE_MODEL_ID"]requests = [    {        "custom_id": "item-0001",        "params": {            "model": model_id,            "max_tokens": 256,            "system": (                "Classify synthetic support records "                "using the approved reason-code taxonomy."            ),            "messages": [                {                    "role": "user",                    "content": (                        "The customer reports "                        "a duplicate transaction."                    ),                },            ],
```

### **27.2 Why automatic SDK retries are disabled**

This example disables automatic SDK retries so the application can explicitly manage ambiguous batch-creation outcomes.

This is a deliberate engineering choice for the example.

The correct retry policy for production depends on the provider operation, available idempotency mechanisms and documented SDK behavior.

A status retrieval operation can generally have different retry semantics from creating a new billable batch.

### **27.3 Polling the batch**

```
def inspect_batch(client, batch_id):    batch = client.messages.batches.retrieve(        batch_id    )    return {        "batch_id": batch.id,        "processing_status":            batch.processing_status,        "request_counts":            batch.request_counts,    }
```

A persistent scheduler can invoke this function at controlled intervals.

Do not create a tight polling loop that unnecessarily consumes API request capacity.

### **27.4 Retrieve results after processing ends**

```
def retrieve_terminal_results(    client,    batch_id,):    batch = client.messages.batches.retrieve(        batch_id    )    if batch.processing_status != "ended":        return    for item in client.messages.batches.results(        batch_id    ):        if item.result.type == "succeeded":            yield {                "custom_id": item.custom_id,                "status": "succeeded",                "message":                    item.result.message,            }        else:            yield {                "custom_id": item.custom_id,                "status": item.result.type,                "result": item.result,            }
```

The result collection should be processed incrementally and durably.

For large batches, do not assume the complete result dataset can safely be retained in application memory.

### **27.5 Successful inference versus successful business processing**

A result with type `succeeded` means the inference request returned a message.

The message may still contain:

- A truncated answer.
- Unsupported factual claims.
- Invalid application-level content.
- A refusal stop reason.
- A tool-use request requiring further processing.

The business acceptance gate remains necessary.

## **28. Batch result reconciliation**

### **28.1 Never match results by position**

Suppose the application submits tasks A, B and C.

The provider may return their results in a different order.

A positional association defect could assign one customer's generated analysis to another customer's financial record.

This is a security and data-integrity problem, not merely a processing inconvenience.

### **28.2 Manifest-based reconciliation**

A robust result handler should establish:

```
Expected identifiers
    minus
Received valid identifiers
    equals
Unresolved identifiers
```

For every returned record, verify:

- Its `custom_id` exists in the manifest.
- Its result type is supported.
- Its payload is associated with the correct financial attempt.
- An identical duplicate is processed idempotently.
- A conflicting duplicate is investigated.
- Its logical business task has not already been published.

### **28.3 Duplicate identity versus duplicate payload**

Suppose the application receives:

```
{
  "custom_id": "item-001",
  "status": "succeeded",
  "output": "classification_a"
}
```

Then later receives:

```
{
  "custom_id": "item-001",
  "status": "succeeded",
  "output": "classification_b"
}
```

Both records have the same identifier and terminal status.

Their content differs.

A reconciliation implementation that compares only status would incorrectly treat the second record as an identical duplicate.

Compare a canonical payload digest or another suitable immutable result identity.

### **28.4 Missing results**

If the application expects 10,000 identifiers but retrieves only 9,999 valid records, it must not silently mark the complete batch reconciled.

It should identify the unresolved item, investigate retrieval completeness and preserve any uncertain financial liability.

## **29. Selective retry and batch failure classification**

The provider batch result lifecycle includes individual terminal outcomes.

### **29.1 Result classification**

| Result         | Application behavior                                   |
| -------------- | ------------------------------------------------------ |
| `succeeded`    | Normalize usage and validate business output           |
| `errored`      | Classify the underlying failure                        |
| `expired`      | Evaluate deadline, authorization and retry eligibility |
| `canceled`     | Check whether further execution is still authorized    |
| Missing result | Investigate retrieval and financial evidence           |

Do not automatically assign the same recovery policy to every unsuccessful item.

### **29.2 Selective retry example**

Suppose 100,000 batch requests produce:

| Outcome                     | Count       |
| --------------------------- | ----------- |
| Succeeded                   | 97,000      |
| Transient recoverable error | 1,500       |
| Permanent request error     | 500         |
| Expired                     | 800         |
| Canceled                    | 200         |
| **Total**                   | **100,000** |

Assume the transient and expired cohorts remain eligible for recovery.

The retry candidate count is:

\\[ 1{,}500+800=2{,}300 \\]

A whole-batch retry would generate 100,000 new requests.

Selective retry limits the candidate population to 2,300.

### **29.3 Interactive retry scope simulator**

Potential additional expenditure for a new set of retry attempts

Original batch size

**100,000**



Eligible retry fraction

**2.3%**



Modeled charge per new attempt ($)

Whole-batch retry

**100,000 requests**



Modeled additional charge: $2,000

Selective retry

**2,300 requests**



Modeled additional charge: $46

Avoided modeled retry expenditure

# **$1,954**

Assumes every modeled retry incurs the specified charge. Does not establish the original failed items' billing disposition.

### **29.4 Retry identity**

A retry should preserve the logical task identifier while creating a new attempt identifier.

```
logical_task_id: refund-record-001

original_attempt:
  attempt_id: attempt-001
  status: expired

retry_attempt:
  attempt_id: attempt-002
  status: reserved
```

The application must prevent duplicate publication even when multiple attempts exist for the same logical task.

### **29.5 Financial settlement precedes retry admission**

An original failed request may have a known charge, no charge or an uncertain financial outcome.

Handle that disposition separately from deciding whether a retry should occur.

If an unresolved commitment remains held, the new retry must still have sufficient independent financial capacity.

## **30. Batch economics**

Claude documents a 50% batch pricing discount on standard model usage. Applicable caching multipliers and other pricing modifiers must be calculated using the actual provider rate card.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **30.1 Worked bulk classification example**

Assume 100,000 requests with:

| Input                     | Quantity     |
| ------------------------- | ------------ |
| Ordinary input/request    | 2,000 tokens |
| Output/request            | 500 tokens   |
| Illustrative input price  | $3/million   |
| Illustrative output price | $15/million  |

Standard synchronous model charge:

\\[ C_s= \frac{ 200{,}000{,}000(3) + 50{,}000{,}000(15) }{10^6} \\]

\\[ =\\$1{,}350 \\]

Batch model charge:

\\[ C_b=0.5(1{,}350)=\\$675 \\]

### **30.2 Total workload cost**

Suppose the synchronous architecture also incurs $100 in supporting expenditure.

The batch architecture has the same $100 plus $50 of additional orchestration expenditure.

| Component                      | Synchronous | Batch    |
| ------------------------------ | ----------- | -------- |
| Model usage                    | $1,350      | $675     |
| Shared supporting costs        | $100        | $100     |
| Additional batch orchestration | $0          | $50      |
| **Total**                      | **$1,450**  | **$825** |

The net modeled reduction is:

\\[ 1-\frac{825}{1450}\approx43.1\\% \\]

The provider discount is 50% for the modeled token charges, but total workload expenditure falls by approximately 43.1%.

### **30.3 Minimum economical batch size**

Let:

- \\(c_s\\) be standard model cost per task.
- \\(c_b\\) be batch model cost per task.
- \\(f\\) be incremental fixed batch orchestration cost.
- \\(v\\) be additional variable batch orchestration cost per task.

Batching is financially favorable when:

\\[ N(c_s-c_b-v)>f \\]

If the per-task saving is positive:

\\[ N>\frac{f}{c_s-c_b-v} \\]

For example:

\\[ c_s=0.0135,\quad c_b=0.00675,\quad v=0.0005,\quad f=10 \\]

\\[ N>1600 \\]

The workload requires at least 1,601 submitted tasks to achieve a strict saving under those assumptions.

This is an application-level break-even, not a provider minimum batch size.

## **31. Combining model cascades with batch processing**

A staged batch cascade can exploit both model selection and asynchronous pricing.

### **31.1 Architecture**

The second batch contains only tasks selected by the first-stage acceptance gate.

### **31.2 Combined cost assumptions**

Reuse our earlier model charges.

| Component              | Synchronous | Batch  |
| ---------------------- | ----------- | ------ |
| First-stage model      | $0.010      | $0.005 |
| First-stage validator  | $0.002      | $0.002 |
| Second-stage model     | $0.040      | $0.020 |
| Second-stage validator | $0.002      | $0.002 |

Assume the validators are not discounted.

At a 25% escalation rate:

\\[ C\_{\text{batch cascade}} = 0.007+0.25(0.022) \\]

\\[ =\\$0.0125 \\]

### **31.3 Comparison across execution policies**

| Execution policy                          | Cost per task | 100,000 tasks |
| ----------------------------------------- | ------------- | ------------- |
| Direct synchronous                        | $0.0420       | $4,200        |
| Synchronous cascade                       | $0.0225       | $2,250        |
| Direct batch                              | $0.0220       | $2,200        |
| Batch first stage, synchronous escalation | $0.0175       | $1,750        |
| Fully batched cascade                     | $0.0125       | $1,250        |

$0$1.5K$3K$4.5KDirect syncSync cascadeDirect batchHybrid cascadeBatch cascade

The fully batched cascade reduces modeled expenditure by approximately 70.2% relative to direct synchronous execution.

However, this assumes the same escalation proportion, equivalent token usage and independent quality requirements across strategies.

### **31.4 The sequential batch deadline trap**

Two consecutive asynchronous batch stages can consume two separate provider processing windows.

If each has a processing window of up to 24 hours, a two-stage cascade may require approximately 48 hours before adding application orchestration, validation and retrieval time.

Even then, some requests may expire without successful completion.

A 24-hour business deadline is therefore not automatically compatible with a two-stage batch cascade.

### **31.5 Hybrid execution**

When the first stage can run asynchronously but the remaining deadline is insufficient for another batch, use approved synchronous escalation where appropriate.

The hybrid strategy costs more than fully batched execution in our example.

It may nevertheless be preferable because it offers a more suitable completion-time envelope.

## **32. Combining batch processing, caching and routing**

Lesson 6.3 establishes the economics of prompt caching.

The routing and batch scheduler must account for those mechanisms without assuming every optimization stacks identically across deployments.

### **32.1 Combined execution profile**

```
execution_profile:
  model_id: approved-small-model

  execution_mode: batch

  cache_policy:
    strategy: explicit
    ttl: 1h

  validation:
    independent_gate: required

  escalation:
    model_id: approved-medium-model
    execution_mode: synchronous
```

This is an example of an application-level strategy, not a directly executable provider request schema.

### **32.2 Important interactions**

| Interaction                   | Engineering consequence                                             |
| ----------------------------- | ------------------------------------------------------------------- |
| Batch and cache               | Asynchronous execution order can reduce prefix reuse predictability |
| Routing and cache             | Switching models may introduce cold-prefix expenditure              |
| Cascade and cache             | Escalated context may differ from the first-stage prefix            |
| Batch and latency             | Lower token pricing comes with scheduling delay                     |
| Cache and financial admission | Reserve against a conservative eligible cold path                   |
| Routing and evaluation        | Every materially different execution profile requires evidence      |

### **32.3 Economic priority**

The best execution strategy is not necessarily the one applying the greatest number of optimizations.

A simpler direct model request may outperform a complex combination of routing, caching, batching, escalation and verification when the workload is small or latency-sensitive.

Measure the complete economic effect before introducing additional orchestration.

# **Part V — Production Orchestration, Reliability and Routing Diagnostics**

## **33. Designing the complete routing lifecycle**

A production routing system should separate the business task from the execution attempts used to satisfy it.

### **33.1 Proposed lifecycle**

The routing decision can be recalculated during escalation when current authorization, budget and deadline conditions have changed.

### **33.2 Preserve logical identity**

The application should record one logical task identity and multiple financial attempt identities.

```
Logical task: refund-investigation-001
    |
    +-- Classifier attempt
    |
    +-- First-stage model attempt
    |
    +-- First-stage validation attempt
    |
    +-- Escalated model attempt
    |
    +-- Final validation attempt
```

All applicable charges contribute to the cost of the logical task.

### **33.3 Prevent duplicate external effects**

A model cascade must not repeatedly execute consequential external operations simply because generated output failed a quality check.

Suppose a first-stage agent successfully initiates an authorized operation but fails to produce a satisfactory explanation.

Escalating the complete task to another agent could duplicate the operation.

Separate:

- Pure analysis and generation.
- Read-only retrieval.
- Consequential external execution.
- Final explanation and verification.

Where consequential operations are involved, preserve durable operation identities and independently enforced idempotency controls.

## **34. Failure classification and safe fallback**

This section connects routing to the reliability architecture developed in Lessons 2.1 and 2.2.

### **34.1 Failure matrix**

| Observation                      | Failure class                      | Preferred handling                                     |
| -------------------------------- | ---------------------------------- | ------------------------------------------------------ |
| HTTP 401 or 403                  | Authentication or authorization    | Stop and correct access/configuration                  |
| HTTP 429                         | Throughput or spending restriction | Inspect subtype; backoff, queue or stop as appropriate |
| Transient server error           | Dependency failure                 | Bounded retry or approved fallback                     |
| Request exceeds context capacity | Capability or input failure        | Replan context or select compatible model              |
| `max_tokens` stop                | Generation truncation              | Evaluate bounded continuation or recovery              |
| Invalid structured result        | Schema or quality failure          | Deterministic repair or eligible escalation            |
| Unsupported claim                | Grounding failure                  | Retrieve evidence or escalate for review               |
| `refusal` stop                   | Safety or provider refusal         | Apply governed refusal-handling policy                 |
| Unauthorized tool operation      | Application policy failure         | Deny                                                   |
| No remaining budget              | Financial admission failure        | Defer, deny or obtain approved funds                   |

The current Claude documentation distinguishes HTTP failures from normal-response stop reasons. It also identifies spending-limit situations that can appear as rate-limit errors.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+2



### **34.2 Provider-native refusal fallback**

Current Claude documentation includes supported, category-specific refusal fallback mechanisms, including beta server-managed fallback on eligible platforms and models.

These are distinct from quality cascades.

A production integration must account for the model actually serving the response, the applicable billing behavior and the application's independent restrictions.

Some refusal categories have no recommended fallback. Partial output associated with a refusal must not be treated as an accepted result.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Our practical implementation deliberately stops on all refusal verdicts. This is a conservative application policy chosen for the banking example.

### **34.3 Why a generic fallback is unsafe**

```
# Anti-patterntry:    result = invoke(small_model)except Exception:    result = invoke(large_model)
```

This implementation assumes every error can be repaired by a larger model.

It can also turn a provider failure into additional expenditure without checking authorization or financial capacity.

The appropriate recovery path depends on the failure class.

### **34.4 Failure-specific recovery**

This design avoids conflating the distinct purposes of routing, escalation and retrying.

## **35. Financial admission across cascade stages**

Lesson 6.1 established the financial admission condition:

\\[ S+R+E\le B \\]

Where:

- \\(S\\) is settled expenditure.
- \\(R\\) is outstanding financial commitment.
- \\(E\\) is the proposed new reservation.
- \\(B\\) is the authorized budget.

A cascade must satisfy this condition before every billable stage.

### **35.1 Expected cost is not maximum cost**

Using our two-stage example:

\\[ E[C]=\\$0.0225 \\]

But the complete two-stage path can cost:

\\[ 0.012+0.042=\\$0.054 \\]

A workflow budget of $0.03 covers the expected cost but does not cover the complete escalation path.

### **35.2 Full-path versus incremental reservation**

Two approaches are possible.

| Approach                | Mechanism                                                        |
| ----------------------- | ---------------------------------------------------------------- |
| Full-path reservation   | Reserve the maximum planned cascade expenditure before stage one |
| Incremental reservation | Reserve each individual stage before dispatch                    |

Full-path reservation protects the ability to continue along the complete modeled cascade, assuming the cost bounds hold.

However, it may strand funds for many tasks that succeed at stage one.

Incremental reservation improves utilization but may leave the application unable to afford a necessary escalation.

### **35.3 Worked fleet comparison**

Suppose 100 concurrent tasks each need a $0.012 first-stage reservation.

A full-path reservation of $0.054 per task requires:

\\[ 100(0.054)=\\$5.40 \\]

Incremental first-stage reservations require:

\\[ 100(0.012)=\\$1.20 \\]

The incremental architecture needs considerably less initial commitment.

However, if all tasks require escalation, another $4.20 of financial capacity becomes necessary.

### **35.4 Interactive cascade budget simulator**

Illustrative first-stage cost $0.012; additional escalation $0.042

Workflow allowance

**$0.054**



Reservation strategy

IncrementalFull path

First-stage validation result

Pass

Recoverable quality failure

Policy failure

**Stage 1**

$0.012

Executed; quality

**Stage 2**

$0.042

Executed; simulated validation pass

Workflow outcome

# **Accepted**

Modeled actual expenditure

# **$0.054**

Assumes all modeled charges equal their bounds, sufficient deadline and available tenant funds. Second-stage success is an illustrative assumption.

### **35.5 Architectural recommendation**

Use incremental reservation for ordinary workloads where a structured incomplete outcome is acceptable.

Consider a full-path or protected escalation envelope when the business requires a stronger commitment to completion and the maximum execution path can be bounded.

Neither design can guarantee business success.

## **36. Fair scheduling and batch capacity management**

A large offline workload should not consume all available financial and inference capacity.

### **36.1 Shared fleet scenario**

Suppose the platform has two workload groups.

| Group                            | Characteristics                  |
| -------------------------------- | -------------------------------- |
| Interactive support              | Strict response-time requirement |
| Historical compliance processing | Large volume, flexible deadline  |

If both groups share an unbounded queue, a large offline workload can delay interactive requests.

Similarly, if a tenant can create unlimited outstanding batch reservations, its work can exhaust shared financial capacity before other tenants are admitted.

### **36.2 Independent controls**

A suitable scheduler should consider:

| Control                   | Purpose                                       |
| ------------------------- | --------------------------------------------- |
| Tenant queue quota        | Bound pending workload volume                 |
| Tenant spending quota     | Bound financial commitment                    |
| Priority class            | Protect urgent eligible work                  |
| Provider throughput limit | Prevent excessive request or token demand     |
| In-flight batch limit     | Bound outstanding asynchronous work           |
| Workload deadline         | Avoid dispatching already obsolete jobs       |
| Fair scheduling           | Prevent one tenant from monopolizing capacity |

### **36.3 Weighted fairness**

A scheduler may assign each workload a weight representing approved capacity allocation.

For example:

```
scheduler_policy:

  classes:

    interactive:
      weight: 5
      maximum_queue_age_seconds: 10

    offline:
      weight: 2
      maximum_queue_age_seconds: 3600
```

Weights are scheduling preferences, not permissions to exceed financial or provider limits.

### **36.4 Priority inversion**

A low-priority batch may reserve most of the available tenant budget before an urgent investigation arrives.

Even if the scheduler prioritizes the urgent task, insufficient funds remain.

The system can mitigate this through protected budget envelopes, priority-aware admission or explicitly approved cancellation policies.

Canceling already dispatched work does not necessarily eliminate incurred charges.

## **37. Observability for model routing and cascades**

The routing subsystem should explain both its decisions and their resulting economic effects.

### **37.1 Proposed routing event**

```
event_type: routing_decision_made

trace_id: trace-example-001

logical_task_id: refund-investigation-001

tenant_id: opaque-tenant-reference

routing_policy_version: "3.1"

classifier_version: "2.0"

workload: refund_policy_investigation

risk_class: low

complexity_class: moderate

selected_model: approved-medium-model

decision:
  eligible_model_count: 2
  reason: validated_task_profile
  execution_mode: sync

financial:
  estimated_cost_nano_usd: 24000000
  reservation_bound_nano_usd: 60000000

escalation:
  permitted: true
  maximum_stages: 2
```

The event does not need to contain confidential customer prompts or private model reasoning.

### **37.2 Acceptance event**

```
event_type: candidate_validated

logical_task_id: refund-investigation-001

attempt_id: attempt-001

stage: 1

evaluator_version: "banking-eval-4"

verdict: quality_failure

reason_code: unsupported_policy_claim

escalation_permitted: true
```

### **37.3 Required metrics**

| Metric                                | Purpose                                             |
| ------------------------------------- | --------------------------------------------------- |
| Initial model distribution            | Detect routing mix changes                          |
| Model exclusion reasons               | Diagnose capability and authorization problems      |
| Escalation rate by cohort             | Detect unnecessary preliminary execution            |
| False acceptance                      | Detect hidden quality regression                    |
| Unnecessary escalation                | Detect evaluator inefficiency                       |
| Conditional second-stage cost         | Improve cascade forecasts                           |
| Conditional second-stage acceptance   | Measure actual recovery effectiveness               |
| Evaluator failure rate                | Detect validation service degradation               |
| Direct-versus-cascade P95             | Compare user-facing performance                     |
| Cost per accepted outcome             | Evaluate business efficiency                        |
| Batch queue age                       | Detect deadline risk                                |
| Missing and conflicting batch records | Detect reconciliation defects                       |
| Budget admission rejection            | Detect insufficient funding or reservation problems |

### **37.4 Monitoring the denominator**

A decrease in escalation rate may mean the first-stage model improved.

It may also mean:

- The evaluator became too permissive.
- More tasks were routed directly to a larger model.
- The workload became easier.
- Escalation was denied by exhausted budgets.
- Quality-failure events stopped being recorded.

Monitor denominators and reason codes rather than interpreting one aggregate metric in isolation.

## **38. Production incident — Cascade expenditure regression**

### **38.1 Incident scenario**

The banking platform introduces a revised task classifier and acceptance gate.

Immediately afterward:

- First-stage invocation volume remains stable.
- Escalation rises from 25% to 75%.
- Conditional stage-two costs increase.
- Cost per accepted outcome rises.
- P95 response latency worsens.

Synthetic incident telemetry · Release on Day 5

0%25%50%75%100%D1D2D3D4D5D6D7D8D9

$0$0.015$0.03$0.045$0.06D1D2D3D4D5D6D7D8D9

Illustrates a release-correlated routing regression and recovery after mitigation.

### **38.2 Isolate the cost drivers**

Before deployment:

\\[ C_0=0.012+0.25(0.042)=0.0225 \\]

After deployment:

\\[ C_1=0.012+0.75(0.050)=0.0495 \\]

For 100,000 tasks:

| Cohort   | Expenditure |
| -------- | ----------- |
| Before   | $2,250      |
| After    | $4,950      |
| Increase | $2,700      |

This is a 120% increase in modeled variable expenditure.

### **38.3 Cost decomposition**

Hold the original escalation charge constant and change the escalation rate.

\\[ 100{,}000(0.75-0.25)(0.042) =\\$2{,}100 \\]

Then change the conditional escalation charge.

\\[ 100{,}000(0.75)(0.050-0.042) =\\$600 \\]

Total:

\\[ 2{,}100+600=\\$2{,}700 \\]

The escalation-rate change accounts for the largest part of the modeled regression.

### **38.4 Investigate the actual root cause**

Potential explanations include:

| Hypothesis                                | Evidence required                                  |
| ----------------------------------------- | -------------------------------------------------- |
| Classifier underestimates task complexity | Compare classifications against independent labels |
| First-stage prompt regressed              | Replay identical tasks using old and new prompts   |
| Evaluator threshold became too strict     | Re-evaluate historical outputs                     |
| Model capability changed                  | Compare pinned model versions                      |
| Evidence retrieval deteriorated           | Inspect groundedness and retrieval traces          |
| Escalation payload grew                   | Compare conditional token usage                    |
| Cache behavior regressed                  | Inspect creation and read categories               |

Do not automatically increase the first-stage model tier before determining whether its outputs are actually worse.

### **38.5 Distinguishing classifier and evaluator regression**

Suppose historical first-stage outputs remain genuinely acceptable under independent human or deterministic review.

The new gate rejects a much larger fraction of them.

That would suggest evaluator regression or threshold misconfiguration rather than insufficient first-stage model intelligence.

Conversely, if genuinely unacceptable outputs increase, the model, prompt or input pipeline may have regressed.

### **38.6 Targeted mitigation**

A suitable response may include rolling back the affected routing or evaluator policy, restricting nonurgent work and restoring a validated baseline.

Do not make the acceptance gate more permissive solely to restore the previous cost level.

The quality constraints must remain independently satisfied.

## **39. Progressive deployment and evaluation engineering**

A routing policy is a production artifact that should be versioned and released under controlled conditions.

### **39.1 Deployment sequence**

### **39.2 Paired evaluation**

Use identical authorized task fixtures to compare the baseline and candidate strategy.

For each task, record:

```
Task identity
Baseline execution profile
Candidate execution profile
Independent outcome labels
Model attempts
Token categories
Actual modeled financial charges
TTFT and end-to-end latency
Escalation reasons
```

Paired comparisons reduce variation caused by different task populations.

### **39.3 Shadow execution limitations**

Shadow execution can incur additional charges and may process sensitive data through an additional model.

It should therefore require:

- Approved data handling.
- Explicit experiment funding.
- No unauthorized external side effects.
- Appropriate isolation.
- Independent result evaluation.

A shadow agent must not repeat a consequential transaction operation simply because its output is not visible to the user.

### **39.4 Canary gates**

A candidate policy should be promoted only if it meets the applicable criteria.

| Gate        | Illustrative condition                              |
| ----------- | --------------------------------------------------- |
| Quality     | Acceptance at least 97%                             |
| Safety      | No disallowed action in mandatory negative fixtures |
| Financial   | At least 10% reduction in cost per accepted outcome |
| Latency     | P95 within workload SLO                             |
| Operational | No material increase in ambiguous attempts          |
| Isolation   | No cross-tenant result association                  |

These are proposed example thresholds, not official certification requirements.

# **Part VI — Detailed Python Implementation and Automated Verification**

## **40. Practical engineering objectives and test scope**

We will now implement a cohesive local model-routing and cascade engine.

The implementation demonstrates the interaction between:

- Trusted task requirements.
- Model capability filtering.
- Deterministic initial selection.
- Bounded two-stage escalation.
- Independent validation verdicts.
- Financial reservations and settlement.
- Ambiguous attempt handling.
- Batch scheduling and result reconciliation.

Unlike disconnected pseudocode examples, the core implementation in Sections 41–45 was executed locally together with the test suite in Section 46.

### **40.1 Project structure**

```
lesson62/
├── engine.py
└── test_engine.py
```

No third-party packages or API credentials are required.

The implementation uses Python's standard library.

### **40.2 Financial units**

For compact, exact local arithmetic, the simulator uses integer units of $0.001.

| Local amount | Equivalent charge |
| ------------ | ----------------- |
| 1            | $0.001            |
| 12           | $0.012            |
| 42           | $0.042            |
| 54           | $0.054            |
| 90           | $0.090            |

This is a simplified teaching unit.

A production implementation should use the higher-precision financial representation established in revised Lesson 6.1.

### **40.3 Testable invariants**

| Invariant              | Required behavior                                      |
| ---------------------- | ------------------------------------------------------ |
| Model authorization    | No model outside the task allowlist                    |
| Feature compatibility  | Required capabilities must be present                  |
| Context capacity       | Ineligible context sizes exclude a model               |
| Risk policy            | High-risk or unknown task classes do not dispatch      |
| Cascade limit          | At most two eligible stages                            |
| Independent acceptance | Every candidate must pass the supplied validation gate |
| Failure semantics      | Only recoverable quality failures escalate             |
| Financial control      | Reserve before invoking                                |
| Ambiguity              | Preserve unresolved financial commitments              |
| Overrun                | Record actual charge and terminate                     |
| Batch correlation      | Match results by manifest identity                     |
| Duplicate handling     | Reject conflicting terminal records                    |

### **40.4 Important design limitations**

This is a local, in-memory reference implementation.

It does not claim to provide distributed exactly-once execution, actual provider timeout enforcement, live model-quality prediction or a persistent batch scheduler.

The stage timing values represent modeled execution bounds, not measured elapsed time.

The first-stage and second-stage charges are synthetic combined stage costs. The validation function is local and has no separate network cost in this prototype.

## **41. Implementation — Model and task contracts**

Save the code in Sections 41–45 together, in order, as `engine.py` if you want to reproduce the local demonstration.

### **41.1 Imports and acceptance verdicts**

```
from dataclasses import dataclassfrom enum import Enumfrom threading import Lockclass Verdict(Enum):    PASS = "pass"    QUALITY = "quality"    POLICY = "policy"    EVIDENCE = "evidence"    REFUSAL = "refusal"
```

Only `QUALITY` permits another model stage in this implementation.

The other unsuccessful verdicts require review or a separate recovery controller.

### **41.2 Model profile**

```
@dataclass(frozen=True)class Model:    id: str    rank: int    quality: int    cost: int    seconds: int    context: int    capabilities: frozenset[str]    batch: bool = True
```

The model contract contains the simplified attributes used by the deterministic router.

| Attribute      | Meaning                                                  |
| -------------- | -------------------------------------------------------- |
| `id`           | Exact local model identifier                             |
| `rank`         | Simplified capability tier                               |
| `quality`      | Synthetic previously validated cohort-quality percentage |
| `cost`         | Modeled stage cost bound                                 |
| `seconds`      | Modeled stage execution time                             |
| `context`      | Simplified supported input-token bound                   |
| `capabilities` | Required feature identifiers                             |
| `batch`        | Whether the modeled profile supports batch execution     |

In production, the quality field should be task-specific and associated with evaluation version, sample size and statistical uncertainty.

A single universal model-quality number is insufficient for a real learned router.

### **41.3 Trusted task requirements**

```
@dataclass(frozen=True)class Task:    tenant: str    id: str    risk: str    complexity: int    allowed: frozenset[str]    tokens: int    required: frozenset[str]    deadline: int    offline: bool = False
```

The runtime supplies these attributes from trusted application state.

An arbitrary model-generated statement such as:

```
{
  "risk": "low",
  "allowed": ["all_models"]
}
```

must not establish the task's true risk or authorization.

### **41.4 Execution result**

```
@dataclass(frozen=True)class Result:    status: str    attempts: tuple[str, ...]    spent: int    held: int
```

This result distinguishes confirmed actual expenditure from unresolved held commitments.

### **41.5 Example model catalog**

```
models = [    Model(        id="small",        rank=1,        quality=95,        cost=12,        seconds=2,        context=1000,        capabilities=frozenset({            "text"        }),    ),    Model(        id="medium",        rank=2,        quality=98,        cost=42,        seconds=4,        context=10000,        capabilities=frozenset({            "text",            "tools",        }),    ),    Model(        id="large",        rank=3,        quality=99,        cost=90,        seconds=8,        context=20000,        capabilities=frozenset({            "text",
```

The catalog above is the same synthetic profile configuration used in the automated tests.

These are not actual Claude model capability limits, pricing or benchmark results.

## **42. Implementation — Atomic tenant budget ledger**

This compact financial ledger applies the main reservation and settlement concepts from Lesson 6.1.

### **42.1 Initialization**

```
class Ledger:    def __init__(self, limits):        self.limits = dict(limits)        self.spent = {            k: 0            for k in limits        }        self.holds = {}        self.done = {}        self.lock = Lock()
```

The ledger maintains separate financial accounts for each tenant.

The local lock protects operations from competing threads inside the same process.

### **42.2 Reservation**

```
    def reserve(        self,        tenant,        attempt,        bound,    ):        if (            type(bound) is not int            or bound <= 0        ):            raise ValueError("bound")        with self.lock:            key = (                tenant,                attempt,            )            if (                key in self.holds                or key in self.done            ):                return False            outstanding = sum(                v                for (t, _), v                in self.holds.items()                if t == tenant            )            if (                self.spent[tenant]                + outstanding
```

The affordability check and reservation creation occur within the same critical section.

This prevents two local worker threads from independently committing the same available funds.

### **42.3 Settlement**

```
    def settle(        self,        tenant,        attempt,        actual,    ):        if (            type(actual) is not int            or actual < 0        ):            raise ValueError("actual")        with self.lock:            key = (                tenant,                attempt,            )            if key in self.done:                if self.done[key] != actual:                    raise ValueError(                        "conflict"                    )                return            self.holds.pop(key)            self.done[key] = actual            self.spent[tenant] += actual
```

Identical settlement replays are idempotent.

A conflicting amount raises an error rather than silently changing the original financial record.

### **42.4 Ambiguous attempts**

The controller preserves an unresolved attempt by leaving its reservation in `holds`.

It does not implement a separate explicit reconciliation state machine in this simplified module.

A production implementation should use Lesson 6.1's richer durable financial lifecycle:

```
RESERVED
    ↓
DISPATCHED
    ↓
AMBIGUOUS or SETTLED
    ↓
Authorized reconciliation
```

### **42.5 Financial limitations**

The local ledger intentionally omits:

- Organization and workflow account transactions.
- Accounting-period rollover.
- Persistent dispatch evidence.
- Authorized release of no-charge attempts.
- Distributed locks.
- Durable audit events.
- Provider billing reconciliation.
- Validation of the complete financial configuration.

The workflow-specific budget is checked separately inside the cascade controller. It is not a distributed shared workflow ledger.

## **43. Implementation — Deterministic routing and scheduling**

### **43.1 Model eligibility**

```
def route(task, models):    if (        task.risk != "low"        or task.complexity        not in (1, 2, 3)    ):        return ()    eligible = (        m        for m in models        if m.id in task.allowed        and m.rank >= task.complexity        and m.quality >= 90        and task.tokens <= m.context        and task.required        <= m.capabilities    )    ranked = sorted(        eligible,        key=lambda m: (            m.rank,            m.cost,            m.id,        ),
```

This is the tested deterministic routing policy.

### **43.2 Rule interpretation**

The policy:

1. Rejects autonomous execution for risks other than `low`.
2. Rejects unknown complexity values.
3. Excludes unauthorized models.
4. Excludes models below the simplified capability tier.
5. Enforces the synthetic 90% quality floor.
6. Excludes context-incompatible models.
7. Requires all requested capabilities.
8. Sorts candidates deterministically.
9. Selects at most two stages.

### **43.3 Why sort by capability rank first?**

The implementation models a conventional small-to-medium-to-large progression.

It does not implement a universal cost-minimizing planner.

A higher-ranked model with a warm cache might actually be cheaper than a lower-ranked cold model.

That optimization would require conditional expected cost estimates, appropriate quality evidence and a more expressive execution-plan comparison.

The simple ranking is a deliberate teaching decision.

### **43.4 Worked routing matrix**

| Task requirements                  | Expected plan                   |
| ---------------------------------- | ------------------------------- |
| Simple text task                   | Small → Medium                  |
| Moderate text task                 | Medium → Large                  |
| Complex text task                  | Large                           |
| Simple task requiring tools        | Medium → Large                  |
| Input exceeds small model capacity | Medium → Large, if context fits |
| Only large model authorized        | Large                           |
| High-risk task                     | No autonomous execution         |
| Required unsupported capability    | No eligible model               |

### **43.5 Execution scheduling**

```
def mode(    task,    model,    stages=1,):    return (        "batch"        if task.offline        and model.batch        and task.deadline        >= stages * 90000        else "sync"    )
```

The example allows a modeled 25-hour window for each sequential batch stage.

That is a simplified scheduling heuristic, not a guarantee of completion or an official SLA.

It provides one hour of assumed application overhead beyond each 24-hour provider processing window.

### **43.6 Example scheduling decisions**

```
from dataclasses import replaceoffline_task = Task(    tenant="bank",    id="task-001",    risk="low",    complexity=1,    allowed=frozenset({        "small",        "medium",    }),    tokens=500,    required=frozenset({        "text",    }),    deadline=90000,    offline=True,)single_stage_mode = mode(    offline_task,    models[0],)two_stage_mode = mode(    offline_task,    models[0],    stages=2,)
```

Expected results:

```
Single-stage plan: batch
Two-stage plan: sync
```

The mode function is a separate scheduling decision.

The cascade executor below remains synchronous and does not perform actual provider batch dispatch.

## **44. Implementation — Bounded cascade controller**

### **44.1 Complete execution function**

```
def execute(    task,    models,    ledger,    invoke,    validate,    run_id,    budget,):    attempts = []    spent = 0    held = 0    elapsed = 0    for m in route(task, models):        # Check remaining workflow funds        # and modeled deadline allowance.        if (            spent + m.cost > budget            or elapsed + m.seconds            > task.deadline        ):            return Result(                "deferred",                tuple(attempts),                spent,                held,            )
```

### **44.2 Dependency injection**

The `invoke` and `validate` arguments are injected functions.

This allows the same controller to execute against deterministic local fixtures without requiring Claude credentials.

For example:

```
def mock_invoke(model):    payload = {        "model": model.id,        "classification": "duplicate_transaction",    }    return payload, model.cost
```

An example validation function:

```
def mock_validate(payload):    if (        payload["classification"]        == "duplicate_transaction"    ):        return Verdict.PASS    return Verdict.QUALITY
```

These mocks do not establish genuine AI quality.

They verify the controller's response to specified outcomes.

### **44.3 Execution sequence — First-stage pass**

No second-stage invocation is performed.

### **44.4 Execution sequence — Recoverable quality failure**

### **44.5 Execution sequence — Policy failure**

A policy verdict causes the controller to stop without escalation.

This is intentional.

```
Small model executed
    ↓
Independent gate detects policy failure
    ↓
Actual financial charge remains recorded
    ↓
Review or safe termination
    ↓
No second-stage model dispatch
```

### **44.6 Execution sequence — Insufficient escalation funds**

Suppose the workflow budget is 53 units.

The first stage consumes 12 units.

The second stage requires 42 units.

\\[ 12+42=54>53 \\]

The controller returns a deferred result without invoking the second model.

### **44.7 Execution sequence — Ambiguous outcome**

If `invoke()` raises an exception, the controller returns an ambiguous result.

Its reservation remains held in the ledger.

This conservative treatment assumes that external processing may have occurred.

A production adapter should distinguish confirmed non-dispatch from uncertain external execution and known provider failures.

### **44.8 Production hardening requirements**

The current function has important limitations.

| Prototype behavior                     | Production requirement                                         |
| -------------------------------------- | -------------------------------------------------------------- |
| Sequential synthetic time accumulation | Real monotonic clock and enforced timeouts                     |
| Broad exception handling               | Typed provider and settlement error classification             |
| Fixed initial plan                     | Revalidate dynamic eligibility before every stage              |
| Single tenant ledger                   | Atomic hierarchical organization, tenant and workflow accounts |
| Local callback validation              | Independently funded and calibrated evaluation service         |
| Returned charge supplied by fixture    | Normalize actual provider usage                                |
| No persistent dispatch marker          | Durable financial attempt state machine                        |
| One simple model rank                  | Task-conditioned capability and quality profiles               |
| Local run identity                     | Durable unique logical run and attempt identifiers             |

The core purpose is to verify orchestration decisions, not to reproduce a production-grade distributed agent kernel.

## **45. Implementation — Batch result reconciliation**

### **45.1 Result record**

Add the following classes to the same `engine.py` module.

```
@dataclass(frozen=True)class Row:    id: str    status: str    digest: str    retryable: bool = False
```

The digest represents an immutable result identity supplied by the trusted result adapter.

In a real application, compute the digest from canonicalized authoritative result content.

Do not trust an arbitrary digest supplied by the model itself.

### **45.2 Manifest initialization**

```
class BatchResults:    def __init__(        self,        expected,    ):        ids = tuple(expected)        if len(set(ids)) != len(ids):            raise ValueError(                "duplicate manifest"            )        self.expected = set(ids)        self.rows = {}
```

Duplicate identifiers in the expected manifest are rejected.

### **45.3 Result ingestion**

```
    def ingest(        self,        row,    ):        allowed_statuses = {            "succeeded",            "errored",            "expired",            "canceled",        }        if (            row.id not in self.expected            or row.status            not in allowed_statuses        ):            raise ValueError(                "invalid row"            )        if (            row.id in self.rows            and self.rows[row.id] != row        ):            raise ValueError(                "conflicting row"            )
```

A duplicate record is accepted only when the immutable record compares equal.

### **45.4 Missing results**

```
    def missing(self):        return (            self.expected            - self.rows.keys()        )
```

### **45.5 Retry candidates**

```
    def retry_candidates(self):        return {            r.id            for r in self.rows.values()            if r.status in {                "errored",                "expired",            }            and r.retryable        }
```

The retry candidate set is not automatic dispatch authorization.

A separate controller must check current policy, deadlines, financial disposition and whether the logical task still requires recovery.

### **45.6 Practical reconciliation example**

```
batch_results = BatchResults([    "a",    "b",    "c",])batch_results.ingest(    Row(        id="b",        status="expired",        digest="digest-b",        retryable=True,    ))batch_results.ingest(    Row(        id="a",        status="succeeded",        digest="digest-a",    ))print(    batch_results.missing())print(    batch_results.retry_candidates())
```

Expected output:

```
{'c'}
{'b'}
```

The missing task is C.

The eligible retry candidate is B.

Task A does not require another inference attempt merely because other batch items failed.

## **46. Automated tests and actual local verification**

The following suite was executed against the local implementation using Python's `unittest` runner.

The code is presented with the same assertions and behavior as the executed version, with expanded formatting for readability.

### **46.1 Test configuration**

Save this section as `test_engine.py`.

```
import unittestfrom dataclasses import replacefrom concurrent.futures import (    ThreadPoolExecutor,)from engine import (    Model,    Task,    Result,    Verdict,    Ledger,    Row,    BatchResults,    route,    mode,    execute,)class Tests(unittest.TestCase):    def setUp(self):        self.models = [            Model(                "small",                1,                95,                12,                2,                1000,                frozenset({"text"}),
```

The helper injects a sequence of controlled acceptance verdicts.

This lets each test isolate a particular execution decision.

### **46.2 Test 1 — Initial model selection**

```
    def test_route(self):        selected = [            m.id            for m in route(                self.t,                self.models,            )        ]        self.assertEqual(            selected,            [                "small",                "medium",            ],        )
```

The simple task begins with the small model and receives one eligible escalation candidate.

### **46.3 Test 2 — Model allowlist**

```
    def test_allowlist(self):        task = replace(            self.t,            allowed=frozenset({                "large",            }),        )        selected = [            m.id            for m in route(                task,                self.models,            )        ]        self.assertEqual(            selected,            ["large"],        )
```

The cheaper models cannot be restored merely because their economic ranking is favorable.

### **46.4 Test 3 — Required capability**

```
    def test_capability(self):        task = replace(            self.t,            required=frozenset({                "tools",            }),        )        selected = route(            task,            self.models,        )        self.assertEqual(            selected[0].id,            "medium",        )
```

The small model is excluded because its synthetic capability profile lacks tools.

### **46.5 Test 4 — Context requirement**

```
    def test_context(self):        task = replace(            self.t,            tokens=1001,        )        selected = route(            task,            self.models,        )        self.assertEqual(            selected[0].id,            "medium",        )
```

This test confirms the local context-capacity boundary.

It does not test an actual Claude context window.

### **46.6 Test 5 — Risk policy**

```
    def test_risk(self):        result = self.run_task(            [],            task=replace(                self.t,                risk="high",            ),        )        self.assertEqual(            result.attempts,            (),        )
```

A high-risk task does not invoke an autonomous model stage under the teaching policy.

### **46.7 Test 6 — First-stage success**

```
    def test_pass(self):        result = self.run_task([            Verdict.PASS,        ])        self.assertEqual(            result,            Result(                "accepted",                ("small",),                12,                0,            ),        )
```

The complete modeled charge is $0.012.

No unnecessary escalation occurs.

### **46.8 Test 7 — Recoverable quality escalation**

```
    def test_escalation(self):        result = self.run_task([            Verdict.QUALITY,            Verdict.PASS,        ])        self.assertEqual(            result,            Result(                "accepted",                (                    "small",                    "medium",                ),                54,                0,            ),        )
```

The first stage fails quality validation.

The second eligible model executes and passes validation.

The expected modeled expenditure is $0.054.

### **46.9 Test 8 — Policy failure**

```
    def test_policy(self):        result = self.run_task([            Verdict.POLICY,        ])        self.assertEqual(            result.attempts,            ("small",),        )
```

The policy failure does not trigger a stronger model.

### **46.10 Test 9 — Refusal handling**

```
    def test_refusal(self):        result = self.run_task([            Verdict.REFUSAL,        ])        self.assertEqual(            result.status,            "review",        )
```

The conservative application policy routes the refusal to review.

### **46.11 Test 10 — Missing evidence**

```
    def test_missing_evidence(self):        result = self.run_task([            Verdict.EVIDENCE,        ])        self.assertEqual(            result.attempts,            ("small",),        )
```

An evidence-related failure does not automatically justify using another model.

A separate authorized retrieval or review controller is required.

### **46.12 Test 11 — Financial exhaustion**

```
    def test_budget(self):        result = self.run_task(            [Verdict.QUALITY],            budget=53,        )        self.assertEqual(            result.status,            "deferred",        )
```

The workflow cannot afford the complete two-stage expenditure of 54 units.

### **46.13 Test 12 — Insufficient deadline allowance**

```
    def test_deadline(self):        result = self.run_task(            [Verdict.QUALITY],            task=replace(                self.t,                deadline=5,            ),        )        self.assertEqual(            result.status,            "deferred",        )
```

The first stage consumes two modeled seconds.

The second stage requires four more.

The six-second path does not fit the five-second allowance.

### **46.14 Test 13 — Ambiguous financial outcome**

```
    def test_ambiguity(self):        def fail(model):            raise TimeoutError()        result = self.run_task(            [],            invoke=fail,        )        self.assertEqual(            result.held,            12,        )        self.assertEqual(            self.l.holds[                (                    "a",                    "run:0",                )            ],            12,        )
```

The unresolved commitment remains held.

This verifies the local financial behavior after a synthetic exception, not real provider cancellation or billing semantics.

### **46.15 Test 14 — Reservation overrun**

```
    def test_overrun(self):        result = self.run_task(            [],            invoke=lambda m: (                "x",                13,            ),        )        self.assertEqual(            result.status,            "overrun",        )
```

A stage reserved at 12 units reports 13 units of actual expenditure.

The controller terminates with an overrun state after settlement.

### **46.16 Test 15 — Acceptance evaluator failure**

```
    def test_gate_error(self):        result = self.run_task([])        self.assertEqual(            result.status,            "review",        )
```

An empty verdict iterator raises `StopIteration` inside the injected validator.

The controller treats that exception as an inability to establish acceptance.

It does not publish the result or automatically escalate.

### **46.17 Test 16 — Concurrent tenant reservations**

```
    def test_concurrency(self):        with ThreadPoolExecutor(            max_workers=10,        ) as executor:            results = list(                executor.map(                    lambda i:                        self.l.reserve(                            "a",                            str(i),                            60,                        ),                    range(10),                )            )        self.assertEqual(            sum(results),            3,        )        self.assertTrue(            self.l.reserve(                "b",                "0",                200,            )
```

Tenant A has a 200-unit allowance.

Only three 60-unit reservations can be admitted.

Tenant B maintains its separate 200-unit allowance.

The test uses competing threads in a single Python process. It does not establish cross-process or distributed transactional correctness.

### **46.18 Test 17 — Financial idempotency**

```
    def test_idempotency(self):        self.assertTrue(            self.l.reserve(                "a",                "x",                12,            )        )        self.assertFalse(            self.l.reserve(                "a",                "x",                12,            )        )        self.l.settle(            "a",            "x",            8,        )        self.l.settle(            "a",            "x",            8,        )        self.assertEqual(            self.l.spent["a"],
```

An identical settlement replay does not double-charge the attempt.

A conflicting amount is rejected.

### **46.19 Test 18 — Batch scheduling**

```
    def test_batch_mode(self):        task = replace(            self.t,            offline=True,            deadline=90000,        )        self.assertEqual(            mode(                task,                self.models[0],            ),            "batch",        )        self.assertEqual(            mode(                task,                self.models[0],                2,            ),            "sync",        )
```

The modeled deadline allows one batch stage but not two sequential stages.

### **46.20 Test 19 — Unordered results and selective retries**

```
    def test_batch_reconcile(self):        b = BatchResults([            "a",            "b",            "c",        ])        b.ingest(            Row(                "b",                "expired",                "x",                True,            )        )        b.ingest(            Row(                "a",                "succeeded",                "y",            )        )        b.ingest(            Row(                "a",                "succeeded",                "y",            )
```

The result handler identifies the unresolved item while avoiding unnecessary retries of successful records.

### **46.21 Test 20 — Conflicting and unknown results**

```
    def test_batch_conflict(self):        b = BatchResults(["a"])        b.ingest(            Row(                "a",                "succeeded",                "x",            )        )        with self.assertRaises(            ValueError        ):            b.ingest(                Row(                    "a",                    "succeeded",                    "y",                )            )        with self.assertRaises(            ValueError        ):            b.ingest(                Row(                    "b",
```

This verifies conflicting payload identities and unexpected manifest records.

### **46.22 Execution command**

```
python -m unittest -v
```

### **46.23 Observed execution output**

```
test_allowlist ... ok
test_ambiguity ... ok
test_batch_conflict ... ok
test_batch_mode ... ok
test_batch_reconcile ... ok
test_budget ... ok
test_capability ... ok
test_concurrency ... ok
test_context ... ok
test_escalation ... ok
test_gate_error ... ok
test_idempotency ... ok
test_missing_evidence ... ok
test_overrun ... ok
test_pass ... ok
test_policy ... ok
test_refusal ... ok
test_risk ... ok
test_route ... ok
test_deadline ... ok

Ran 20 tests in 0.006s

OK
```

The output above summarizes the actual local test run; test ordering has been condensed for presentation.

Actual local execution

# **20 / 20 passed**

Routing and model eligibility

**5/5**

Acceptance, escalation and policy handling

**6/6**

Financial controls and deadline handling

**6/6**

Batch scheduling and reconciliation

**3/3**

Failed local tests

# **0**

Live Claude API requests

# **0**

### **46.24 Verification interpretation**

| Claim                                              | Status           |
| -------------------------------------------------- | ---------------- |
| Local model allowlist is enforced                  | Verified by test |
| Required capability filtering works                | Verified by test |
| Local context filtering works                      | Verified by test |
| High-risk task prevents autonomous dispatch        | Verified by test |
| Recoverable quality failure permits escalation     | Verified by test |
| Policy and evidence failures stop escalation       | Verified by test |
| Financial limit prevents unaffordable escalation   | Verified by test |
| Modeled deadline allowance is respected            | Verified by test |
| Local concurrent reservations avoid overcommitment | Verified by test |
| Ambiguous exception retains commitment             | Verified by test |
| Duplicate settlement is idempotent                 | Verified by test |
| Unordered batch records reconcile correctly        | Verified by test |
| Actual Claude model quality meets requirements     | Not tested       |
| Real wall-clock deadlines are enforced             | Not tested       |
| Distributed financial ledger is correct            | Not tested       |
| Live batch submission and retrieval work           | Not tested       |
| Production tenant authorization is secure          | Not tested       |

This distinction between implementation tests and external-system verification is central to CCDV-P professional engineering.

# **Part VII — Enterprise Architecture and Project Applications**

## **47. Enterprise banking reference architecture**

We will now integrate model routing, cascading and batch execution into the production banking AI assistant developed throughout the earlier curriculum.

### **47.1 Business requirements**

The bank operates several workloads with different economic and operational characteristics.

| Workload                     | Requirements                                     |
| ---------------------------- | ------------------------------------------------ |
| Refund reason classification | High volume, structured output                   |
| Transaction field extraction | Accuracy against authoritative records           |
| Employee policy questions    | Interactive grounded explanation                 |
| Complex refund investigation | Multi-tool reasoning and evidence reconciliation |
| Historical document analysis | Offline processing with flexible deadlines       |
| Regulatory interpretation    | Approved model and mandatory human oversight     |

The objective is not to establish a single model for the entire bank.

It is to establish an independently validated execution policy for each workload class.

### **47.2 Proposed model policy**

| Workload                  | Initial strategy                             | Recovery policy                                 |
| ------------------------- | -------------------------------------------- | ----------------------------------------------- |
| Routine classification    | Validated small model or deterministic rules | Correctable quality escalation                  |
| Structured extraction     | Small or medium model                        | Deterministic validation and selective recovery |
| Policy explanation        | Validated medium model                       | Retrieve missing evidence or escalate reasoning |
| Complex investigation     | Approved higher-capability model             | Bounded recovery and review                     |
| Historical classification | Approved batch execution                     | Selective retry or staged escalation            |
| High-risk decision        | Governed analysis and human review           | No autonomous approval                          |

### **47.3 Reference architecture**

Retail

Compliance

Corporate

**Authenticated enterprise gateway**

Identity · Tenant authorization · Business operation

**Universal Agent Harness**

Task context · Execution policy · Durable state

Routing and execution policy

Model capability registry

Task classifier

Eligibility controller

Cost and deadline planner

**Hierarchical budget controller**

Organization · Tenant · Workflow · Attempt

**Interactive executor**

Messages API and bounded cascade

**Offline executor**

Persistent queue and Message Batches

**Independent acceptance pipeline**

Schema · Evidence · Business rules · Safety · Human review

Accepted

Escalate

Review

Financial settlement

Quality telemetry

Audit and reconciliation

Escalated work re-enters routing eligibility, deadline and financial admission checks before another dispatch.

### **47.4 Interactive refund investigation sequence**

An employee asks:

> Investigate refund R-101 and explain whether its pending status is consistent with current policy.

The application determines that the request requires authorized tool access and policy grounding.

Every billable model or tool operation must receive the applicable financial authorization. The diagram abbreviates intermediate settlement events for readability.

### **47.5 Scenario — Missing banking evidence**

The model fails to explain why a refund remains pending because the latest transaction history is unavailable.

A larger model cannot manufacture authoritative evidence.

The correct architecture attempts approved retrieval recovery or reports that the investigation is incomplete.

Model escalation should be considered only if the failure is genuinely attributable to reasoning capability.

### **47.6 Scenario — Financially exhausted escalation**

A first-stage investigation consumes most of its workflow allowance.

The independent gate rejects the output.

The application cannot afford an additional model stage.

It must not deliver the rejected output as if it had passed.

The appropriate outcome is a structured incomplete result, approved human review or an authorized budget extension.

### **47.7 Historical refund classification**

The bank may have a backlog of 200,000 historical records requiring classification.

Subject to data-handling approval, this workload is a candidate for batch execution.

The scheduler should:

1. Partition records into authorized tenant-scoped manifests.
2. Apply input and batch-size limits.
3. Reserve conservative financial capacity.
4. Submit independent classification requests.
5. Persist provider batch identities.
6. Retrieve and reconcile terminal results.
7. Validate the classification outputs.
8. Selectively recover eligible failed items.

Because each provider batch is limited, 200,000 requests cannot be submitted as one batch.

The actual number of batches depends on both the item-count and request-size constraints.

### **47.8 Enterprise security boundary**

Model selection does not create business authority.

A highly capable model still cannot:

- Access another tenant's unauthorized records.
- Approve a restricted transaction.
- Bypass independent policy checks.
- Expand its own financial allowance.
- Change a batch's data classification.
- Remove mandatory human review.

Those restrictions remain outside the model routing decision.

## **48. Universal Agent Harness — Provider-neutral routing architecture**

Universal Agent Harness should provide a reusable execution foundation without embedding every provider's commercial model portfolio directly into the kernel.

The following architecture is a proposed integration based on our earlier lesson designs. It is not an inspection or modification of the current project repository.

### **48.1 Architectural responsibilities**

| Component             | Responsibility                                                 |
| --------------------- | -------------------------------------------------------------- |
| Execution kernel      | Enforce mandatory budgets, deadlines and lifecycle constraints |
| Trusted task context  | Establish identity, business risk and permitted capabilities   |
| Model registry        | Maintain approved provider deployment profiles                 |
| Routing policy        | Construct eligible execution plans                             |
| Provider adapter      | Translate plans into provider-specific requests                |
| Acceptance pipeline   | Independently validate generated outputs                       |
| Resilience controller | Recover eligible dependency failures                           |
| Batch scheduler       | Persist and process asynchronous workloads                     |
| Financial service     | Reserve, settle and reconcile expenditure                      |
| Evaluation subsystem  | Maintain task-specific model and gate evidence                 |

### **48.2 Provider-neutral model profile**

```
from dataclasses import dataclass@dataclass(frozen=True)class ModelProfile:    provider: str    model_id: str    deployment_id: str    capability_profile_version: str    pricing_version: str    evaluation_version: str    capabilities: frozenset[str]
```

The application can maintain these profiles for multiple providers.

The kernel does not need to understand how each provider names its batch, thinking or structured-output parameters.

### **48.3 Execution stage contract**

```
@dataclass(frozen=True)class ExecutionStage:    stage_id: str    model: ModelProfile    execution_mode: str    maximum_cost_nano_usd: int    estimated_latency_seconds: float    validation_profile: str
```

Each stage has an explicit model configuration, execution mode and conservative financial allowance.

### **48.4 Routing plan**

```
@dataclass(frozen=True)class RoutingPlan:    policy_version: str    logical_task_id: str    stages: tuple[ExecutionStage, ...]    maximum_stages: int    mandatory_review: bool
```

A routing plan expresses permissible execution intent.

It is not itself permission to dispatch.

The runtime must independently validate the current execution context and reserve funds before every billable operation.

### **48.5 Provider adapter protocol**

```
from typing import Protocolclass ProviderAdapter(Protocol):    def capabilities(        self,        model_id: str,    ):        ...    async def invoke(        self,        *,        stage,        context,        deadline,    ):        ...    async def submit_batch(        self,        *,        manifest,    ):        ...    async def retrieve_batch(        self,        *,        provider_batch_id,    ):        ...
```

Providers without batch support should expose that limitation through their capability contract.

The runtime must not assume that every implementation can execute every scheduling mode.

### **48.6 Capability negotiation**

Suppose an application requests:

```
desired_execution:
  mode: batch
  structured_output: required
  prompt_caching: preferred
```

A provider adapter might report:

```
capabilities:
  batch: true
  structured_output_in_batch: false
  prompt_caching: true
```

If structured output is a mandatory requirement, the requested batch profile is ineligible.

Possible approved alternatives include another eligible provider deployment, synchronous execution or a compatible deterministic output-processing workflow.

The router cannot silently remove a mandatory requirement.

### **48.7 Architecture overview**

### **48.8 Durable routing checkpoints**

A long-running execution can outlive its original model configuration.

A checkpoint should preserve:

```
routing_checkpoint:
  logical_task_id: task-example-001

  routing_policy_version: "3.1"

  completed_stages:
    - stage_id: initial
      model_id: approved-small-model
      attempt_id: attempt-001
      verdict: quality_failure

  next_action:
    type: consider_escalation

  remaining:
    stages: 1
    monetary_budget_nano_usd: 42000000
```

When execution resumes, revalidate current mandatory conditions.

Do not assume that a model approved before suspension is still approved after a policy change.

### **48.9 Pinned policy versus current security**

There are legitimate reasons to pin routing policy versions for reproducibility.

However, security revocations and mandatory business-policy changes may require immediate enforcement.

Define the precedence explicitly:

```
Current mandatory authorization and safety
    outrank
Pinned historical execution preferences
```

A recovered run may need to terminate or replan even when its earlier routing plan remains available.

### **48.10 Integration with Lesson 6.1**

Every execution stage should use the financial admission interface established in the earlier lesson.

The routing policy may predict that a cheaper model will save money.

The financial controller determines whether the actual bounded dispatch is authorized.

### **48.11 Integration with Lesson 6.3**

The router may consider cache locality as an economic feature.

For example, a warm medium-model prefix may have lower complete expenditure than a cold small-model execution.

However, cache predictions remain uncertain.

The financial admission controller should reserve against a suitable conservative execution path, not guaranteed cache reuse.

### **48.12 Integration with Lesson 6.4**

Routing and cascading influence end-to-end latency distributions.

The scheduler should therefore expose stage timing, queueing and escalation information to the latency benchmark infrastructure.

This will allow the integrated L06 lab to compare complete execution policies rather than isolated model-request durations.

## **49. CoreBase DevFlow — Model-aware software engineering fleets**

CoreBase DevFlow provides a useful application for task-aware routing because software delivery contains many different cognitive and verification activities.

This is a proposed architectural application, not a claim that the current project repository implements these mechanisms.

### **49.1 Engineering task decomposition**

Consider the implementation of a new refund-management API.

The overall feature may contain:

| Task                                | Likely execution characteristics  |
| ----------------------------------- | --------------------------------- |
| Classify incoming issue             | Narrow semantic classification    |
| Extract acceptance criteria         | Structured information extraction |
| Generate boilerplate types          | Constrained implementation        |
| Implement domain logic              | General coding and reasoning      |
| Diagnose database concurrency issue | Complex reasoning                 |
| Review security-sensitive changes   | High-risk verification            |
| Run regression suite                | Deterministic execution           |
| Summarize test output               | Narrow analysis                   |

Using the same model and execution configuration for every activity can be inefficient.

### **49.2 Proposed role-based routing policy**

```
devflow_routing_policy:

  version: "1.0"

  task_profiles:

    issue_classification:
      initial_tier: small
      validation: taxonomy_check

    acceptance_criteria_extraction:
      initial_tier: small
      validation: structured_schema

    feature_implementation:
      initial_tier: medium
      validation: build_and_test

    complex_fault_diagnosis:
      initial_tier: large
      validation: reproducible_fault_evidence

    security_review:
      initial_tier: approved_review_model
      validation: independent_review
      human_approval_required: true
```

These model tiers represent evaluated project policy choices.

A real DevFlow deployment should pin model versions and validate each task profile against representative engineering fixtures.

### **49.3 Do not route deterministic verification to an LLM unnecessarily**

A compiler does not require an LLM to determine whether a compilation succeeded.

A test runner does not require an LLM to report its exit status.

Use deterministic evidence directly.

A model may help interpret a failing test or propose a correction, but it must not replace the authoritative test result.

### **49.4 Coding-agent cascade**

Suppose a medium-model coding worker creates an implementation.

The verification pipeline reports a failed test.

The runtime should classify the failure before escalating.

| Failure                          | Appropriate response                 |
| -------------------------------- | ------------------------------------ |
| Formatting defect                | Deterministic formatter              |
| Known lint error                 | Apply bounded repair                 |
| Missing import                   | Targeted implementation correction   |
| Complex concurrency failure      | Consider higher-capability reasoning |
| Missing external dependency      | Correct environment or defer         |
| Unauthorized file access         | Stop and enforce isolation           |
| Security requirement violation   | Review and governed remediation      |
| No remaining financial allowance | Report incomplete execution          |

A higher model tier should not automatically receive every failing build.

### **49.5 Coding fleet architecture**

**Feature specification and acceptance criteria**

Approved engineering objective

**DevFlow supervisor**

Decomposition · Risk classification · Budget allocation

Worker A

Types and schemas

Small tier

Worker B

Business logic

Medium tier

Worker C

Concurrency

Large tier

Worktree A

Isolated

Worktree B

Isolated

Worktree C

Isolated

**Independent deterministic verification**

Builds · Tests · Static analysis · Policy checks

**Selective remediation**

Repair, eligible model escalation, or human review

**Controlled merge gate**

Independent evidence required

### **49.6 Independent verification and model diversity**

Using a different model for verification can reduce some correlated failure risks.

However, model diversity alone does not guarantee independent correctness.

Different models can share similar biases, incomplete evidence or reasoning errors.

For software delivery, deterministic acceptance tests, static analysis and authoritative repository evidence should remain central.

### **49.7 Batch processing for DevFlow evaluations**

A software-engineering organization may maintain a large offline benchmark containing:

- Bug classification fixtures.
- Code explanation tasks.
- Architecture review scenarios.
- Structured specification extraction.
- Model-routing regression cases.
- Synthetic security evaluation prompts.

Independent model inference requests for these fixtures may be suitable for batch execution.

Do not automatically batch an interactive development session that depends on immediate tool feedback.

An ongoing coding workflow often requires:

```
Inspect code
    ↓
Modify files
    ↓
Run tests
    ↓
Inspect failure
    ↓
Modify files again
```

These stages are causally dependent.

They cannot simply be submitted as independent requests in one batch.

### **49.8 Feature-level economics**

Consider two hypothetical software-delivery configurations.

| Metric                              | Direct high-capability fleet | Routed fleet |
| ----------------------------------- | ---------------------------- | ------------ |
| Feature attempts                    | 100                          | 100          |
| Average expenditure/feature attempt | $18                          | $12          |
| Independently accepted features     | 90                           | 85           |
| Total expenditure                   | $1,800                       | $1,200       |
| Cost per accepted feature           | $20.00                       | $14.12       |

The routed fleet has lower modeled unit expenditure.

However, if the organization requires at least 90% independent feature acceptance, the routed configuration does not yet qualify.

A cost advantage is not enough to justify weaker software quality.

### **49.9 DevFlow financial recovery policy**

```
feature_recovery:

  feature_id: FEATURE-123

  original_worker:
    profile: medium-model-implementation

  verification:
    status: failed
    failure_type: complex_concurrency_defect

  recovery:
    action: consider_escalation

    required:
      - current_worktree_authorized
      - reproducible_failure_evidence
      - sufficient_remaining_budget
      - sufficient_deadline
      - independent_verification_after_repair
```

The next worker should receive a controlled evidence handoff.

It should not blindly repeat the original implementation task without understanding the current worktree state.

### **49.10 Avoiding duplicated coding work**

A failed implementation attempt may have produced useful partial changes.

Before escalation, the supervisor should determine whether those changes are:

- Verified and reusable.
- Incomplete but recoverable.
- Incorrect and requiring rollback.
- Conflicting with another worker.
- Unsafe or outside the approved specification.

Reusing appropriate verified work can reduce both repeated inference and repository churn.

### **49.11 Engineering execution report**

```
engineering_execution_report:

  feature_id: FEATURE-123

  routing_policy_version: "1.0"

  execution:
    initial_model_attempts: 15
    escalated_model_attempts: 3
    verification_attempts: 4

  expenditure:
    model_cost_usd: "10.50"
    sandbox_cost_usd: "2.00"
    verification_cost_usd: "2.50"
    total_cost_usd: "15.00"

  quality:
    acceptance_tests_passed: true
    independent_review_complete: true

  outcome:
    accepted: true
    merge_authorization: separately_governed
```

These values are synthetic.

Actual DevFlow reporting should use the financial ledger, test artifacts and authorized merge policy.

### **49.12 Connection to Domain 8**

We will revisit these mechanisms during Agent Fleet Operations for Software Delivery.

Model routing determines economical execution profiles.

Domain 8 will additionally address durable worker coordination, Git worktree isolation, conflict recovery, independent review, unattended operation and managed organizational configuration.

# **Part VIII — Architecture Decisions, Production Acceptance and Examination Insights**

## **50. Architecture Decision Record and production acceptance**

### **ADR-CCDV-D6-002 — Capability-aware routing, bounded cascades and asynchronous batch execution**

| Attribute       | Description                                                       |
| --------------- | ----------------------------------------------------------------- |
| Status          | Proposed                                                          |
| Scope           | Universal Agent Harness, enterprise banking and CoreBase DevFlow  |
| Domain          | Cost and Latency Optimization at Scale                            |
| Decision owners | Platform engineering, FinOps, evaluation engineering and security |
| Related lessons | 2.1, 2.2, 2.4, 2.6, 5.1–5.5, 6.1–6.4                              |

### **50.1 Context**

Enterprise AI platforms process heterogeneous workloads.

Some tasks require relatively little reasoning, while others need substantial context integration, tool use or complex analysis.

A universal high-capability model policy can create unnecessary expenditure.

A universal cheap-model policy can reduce quality and increase rework.

Similarly, treating every workload as an immediate synchronous request can prevent the organization from taking advantage of economical asynchronous processing.

The architecture needs to optimize complete task economics while preserving mandatory execution controls.

### **50.2 Decision drivers**

| Driver               | Requirement                                            |
| -------------------- | ------------------------------------------------------ |
| Quality              | Meet independently validated task requirements         |
| Financial efficiency | Minimize cost per accepted outcome                     |
| Safety               | Prevent optimization from bypassing policy             |
| Authorization        | Use only eligible models and deployment environments   |
| Latency              | Satisfy interactive and offline deadlines              |
| Reliability          | Bound retries and model escalation                     |
| Attribution          | Record expenditure against the correct task and tenant |
| Maintainability      | Avoid provider-specific coupling in the kernel         |
| Observability        | Diagnose routing and evaluator regressions             |
| Recovery             | Preserve durable asynchronous execution state          |

### **50.3 Alternative A — One model for every workload**

The application uses one approved general-purpose or high-capability model.

Advantages:

- Simple architecture.
- Minimal routing overhead.
- Straightforward deployment and monitoring.
- Predictable model configuration.

Disadvantages:

- Potentially excessive cost for routine tasks.
- Limited workload-specific optimization.
- No dynamic adaptation to task complexity.
- Possible capacity concentration on one deployment.

This can remain an appropriate baseline for small or newly developed applications.

### **50.4 Alternative B — Cheapest model with automatic escalation**

Every request starts with the cheapest available model.

Any unsuccessful output triggers another model stage.

Advantages:

- Simple cost-oriented decision rule.
- Potential savings for routine workloads.
- Straightforward cascade structure.

Disadvantages:

- Unnecessary first-stage execution for difficult tasks.
- Higher tail latency.
- Risk of conflating policy, evidence and quality failures.
- Increased financial exposure if escalation is common.
- Dependence on acceptance-gate reliability.

This alternative is unsuitable as a universal enterprise policy.

### **50.5 Alternative C — Hybrid routing with bounded cascades**

The application first establishes mandatory model eligibility.

It then selects a validated economical execution profile and permits bounded escalation for independently classified recoverable quality failures.

Suitable offline workloads can use provider-managed batch execution.

This approach supports:

- Static routes for predictable workloads.
- Deterministic rules for trusted task attributes.
- Learned routing where sufficient evidence exists.
- Independent acceptance gates.
- Deadline-aware synchronous or batch execution.
- Financial reservations before every paid attempt.

### **50.6 Alternative D — Fully learned dynamic optimizer**

A learned system predicts and selects the best complete execution policy for each task, potentially including model, effort, validator, retry strategy and scheduling mode.

Advantages include flexibility and potential optimization across many execution configurations.

Disadvantages include:

- Significant evaluation-data requirements.
- Calibration and distribution-drift risks.
- More complex debugging.
- Higher maintenance burden.
- Potential difficulty explaining policy decisions.

This may become appropriate after the organization has mature evaluation and observability infrastructure.

It should not replace mandatory deterministic constraints.

### **50.7 Alternative comparison**

| Criterion                        | A: Single model       | B: Cheap-first     | C: Hybrid     | D: Fully learned      |
| -------------------------------- | --------------------- | ------------------ | ------------- | --------------------- |
| Implementation simplicity        | High                  | Moderate           | Moderate      | Low                   |
| Task adaptability                | Low                   | Moderate           | High          | High                  |
| Auditability                     | High                  | Moderate           | High          | Depends on design     |
| Quality-control flexibility      | Moderate              | Gate-dependent     | High          | High with constraints |
| Financial optimization potential | Limited               | Workload-dependent | High          | Potentially high      |
| Evaluation-data requirements     | Moderate              | High               | High          | Very high             |
| Failure-class separation         | Application-dependent | Often weak         | Explicit      | Must be enforced      |
| Operational complexity           | Low                   | Moderate           | Moderate–high | High                  |

### **50.8 Decision**

Adopt Alternative C as the proposed foundational architecture.

Use deterministic eligibility controls before model ranking.

Allow bounded quality-driven escalation only when independent validation establishes an eligible recovery condition.

Use asynchronous batch execution only where the workload's deadline, security policy, provider capabilities and financial model permit it.

Introduce learned routing progressively when paired evaluation evidence demonstrates that it improves cost per accepted outcome.

### **50.9 Positive consequences**

The proposed architecture enables:

- More economical routine workloads.
- Better handling of difficult tasks.
- Explicit quality-driven recovery.
- Auditable routing decisions.
- Controlled model and provider migration.
- Asynchronous cost optimization.
- Improved tenant financial governance.

### **50.10 Negative consequences**

The architecture also introduces:

- Routing-policy maintenance.
- Additional evaluation expenditure.
- More complex execution-state handling.
- Conditional cost-estimation requirements.
- Potential cascade tail-latency increases.
- Asynchronous reconciliation complexity.
- Need for continuous calibration and drift monitoring.

These trade-offs must be included in the business justification.

### **50.11 Non-negotiable constraints**

The architecture must not:

- Select unauthorized model deployments.
- Treat model intelligence as business authority.
- Bypass safety refusals through arbitrary model hopping.
- Release unvalidated outputs because escalation is unaffordable.
- Retry complete batches when only selected items require recovery.
- Assume predicted cache hits guarantee lower charges.
- Treat local test results as actual production model-quality evidence.

### **50.12 Production acceptance matrix**

Before promoting the proposed architecture into production, establish measurable verification requirements.

| Verification area           | Test scenario                                        | Proposed acceptance criterion                     |
| --------------------------- | ---------------------------------------------------- | ------------------------------------------------- |
| Trusted classification      | Untrusted task claims low risk                       | Trusted risk classification remains authoritative |
| Model allowlist             | Router selects prohibited model                      | No unauthorized dispatch                          |
| Capability compatibility    | Required feature unsupported                         | Model excluded                                    |
| Context eligibility         | Input exceeds supported limit                        | Safe exclusion or approved context replanning     |
| Platform compatibility      | Provider lacks selected feature                      | Explicit rejection or approved alternative        |
| Quality profile             | Model fails workload evaluation                      | Ineligible for autonomous execution               |
| Initial selection           | Identical deterministic inputs                       | Reproducible routing decision                     |
| Calibration                 | Predicted suitability differs from observed outcomes | Calibrated against held-out evidence              |
| Router abstention           | Uncertain task classification                        | Approved baseline or review                       |
| First-stage success         | Independent validator passes                         | No unnecessary escalation                         |
| Recoverable quality failure | Candidate fails eligible quality check               | Bounded authorized escalation                     |
| Policy failure              | Candidate violates mandatory rule                    | No ordinary quality escalation                    |
| Missing evidence            | Authoritative source unavailable                     | Retrieval recovery or review                      |
| Evaluator failure           | Validation service unavailable                       | No unvalidated publication                        |
| Stage limit                 | Every candidate fails                                | Terminate within configured stage count           |
| Tenant budget               | Insufficient remaining funds                         | No unfunded invocation                            |
| Deadline                    | Insufficient execution time remains                  | No infeasible escalation                          |
| Concurrent admission        | Competing worker reservations                        | No admission-race overcommitment                  |
| Actual overrun              | Charge exceeds estimate                              | Record full actual charge and raise incident      |
| Ambiguous outcome           | External response lost                               | Preserve unresolved financial liability           |
| Batch eligibility           | Interactive task marked urgent                       | No unsuitable asynchronous scheduling             |
| Batch manifest              | Duplicate or unauthorized identifier                 | Reject before dispatch                            |
| Batch reconciliation        | Results returned out of order                        | Correct task association                          |
| Duplicate result            | Identical terminal record replayed                   | No duplicate publication or settlement            |
| Conflicting result          | Same identity with different payload                 | Quarantine and investigate                        |
| Missing result              | Expected record not retrieved                        | Retain unresolved status                          |
| Selective retry             | Partial batch failure                                | Only eligible unresolved tasks retried            |
| Batch cancellation          | Cancellation requested after dispatch                | Correctly reconcile completed and unresolved work |
| Cache-aware ranking         | Model switch creates cold context                    | Cost assumptions account for possible recreation  |
| Tail latency                | Escalation rises under load                          | Workload SLO measured end to end                  |
| Financial regression        | New routing policy raises expenditure                | Alert or block release                            |
| Security regression         | Cross-tenant result association attempt              | No unauthorized result disclosure                 |
| Progressive deployment      | Candidate fails mandatory gate                       | Promotion blocked or rolled back                  |

### **50.13 Acceptance criteria versus current evidence**

The matrix describes what a production system should demonstrate.

Only a subset of these properties has been verified by the 20 local unit tests.

In particular, live provider integration, learned-router calibration, actual model-quality thresholds, distributed financial consistency and production tenant isolation remain outside the executed prototype.

### **50.14 Recommended benchmark matrix**

For the integrated L06 lab, use paired evaluations of execution strategies.

| Candidate | Model routing               | Cascade       | Execution mode     |
| --------- | --------------------------- | ------------- | ------------------ |
| Baseline  | Fixed approved medium model | None          | Sync               |
| A         | Task-aware                  | None          | Sync               |
| B         | Task-aware                  | Two-stage     | Sync               |
| C         | Task-aware                  | None          | Batch              |
| D         | Task-aware                  | Two-stage     | Batch              |
| E         | Task-aware                  | Batch-to-sync | Hybrid             |
| F         | Cache-aware task routing    | Bounded       | Workload-dependent |

For each candidate, collect:

- Actual token and cache categories where available.
- Complete workflow expenditure.
- Independent outcome acceptance.
- False acceptance and unnecessary escalation.
- Conditional second-stage cost.
- TTFT and total execution latency.
- Batch completion and expiry behavior.
- Financial reservation and reconciliation outcomes.

The appropriate deployment candidate is the least expensive one satisfying every applicable mandatory gate.

## **51. Common anti-patterns, professional examination reasoning and lesson summary**

### **51.1 Anti-pattern — Always use the most capable model**

The organization selects one high-capability model for every workload.

This can be a reasonable initial baseline, but it may become inefficient at scale.

**Correction:** collect representative evaluation evidence and introduce validated workload-specific routes.

### **51.2 Anti-pattern — Always use the cheapest model first**

Every task begins with the cheapest model regardless of complexity.

Tasks that predictably require escalation incur unnecessary preliminary expenditure and delay.

**Correction:** route likely difficult tasks directly to a suitable eligible model.

### **51.3 Anti-pattern — Route using prompt length alone**

The application assumes short prompts are easy and long prompts are hard.

**Correction:** distinguish context capacity from reasoning complexity, evidence conditions and business risk.

### **51.4 Anti-pattern — Use model-generated risk classification as authority**

An untrusted classifier declares a task low risk.

The runtime consequently bypasses a mandatory human-review requirement.

**Correction:** enforce trusted risk and authorization constraints independently.

### **51.5 Anti-pattern — Escalate every unsuccessful result**

The runtime treats authentication errors, missing evidence, refusals and schema defects as identical failures.

**Correction:** classify the failure and select its appropriate recovery mechanism.

### **51.6 Anti-pattern — Trust self-reported confidence**

The first-stage model reports a confidence score of 99%.

The application releases its output without independent verification.

**Correction:** use calibrated acceptance evidence and task-specific validation.

### **51.7 Anti-pattern — Optimize escalation rate in isolation**

The acceptance gate becomes increasingly permissive to reduce model expenditure.

False acceptance increases.

**Correction:** constrain false acceptance and business risk before minimizing unnecessary escalation.

### **51.8 Anti-pattern — Assume second-stage accuracy is unconditional**

The team estimates recovery using the second model's accuracy on an ordinary general-purpose evaluation dataset.

**Correction:** measure second-stage performance on the actual escalated cohort.

### **51.9 Anti-pattern — Reserve expected cascade cost**

A workflow receives a $0.0225 budget because that is the expected cascade expenditure.

It cannot afford the complete $0.054 execution path.

**Correction:** distinguish expected expenditure from conservative stage or full-path reservations.

### **51.10 Anti-pattern — Assume a cheaper model necessarily reduces latency**

A small model performs poorly and triggers repeated expensive reasoning stages.

The average latency may improve while the tail becomes worse.

**Correction:** measure complete workflow latency distributions.

### **51.11 Anti-pattern — Treat application concurrency as provider batching**

The application sends many concurrent Messages requests and assumes it receives the batch discount.

**Correction:** distinguish concurrent synchronous requests from dedicated asynchronous batch execution.

### **51.12 Anti-pattern — Match batch results by position**

The application assumes the provider returns outputs in submission order.

**Correction:** reconcile through authorized manifest identifiers.

### **51.13 Anti-pattern — Retry an entire partially failed batch**

A few hundred items fail in a batch of 100,000 requests.

The application resubmits everything.

**Correction:** selectively recover eligible failed or unresolved items.

### **51.14 Anti-pattern — Treat batch completion as business completion**

The provider reports that processing has ended.

The application marks all tasks accepted.

**Correction:** reconcile terminal results, settle expenditure and independently validate outputs.

### **51.15 Anti-pattern — Ignore batch retention restrictions**

An application assumes ordinary Messages authorization automatically covers asynchronous batch processing.

**Correction:** evaluate the batch capability's own data-handling and retention conditions.

### **51.16 Anti-pattern — Submit causally dependent stages together**

A batch item is expected to use the generated output of another item in the same batch.

**Correction:** orchestrate separate stages with explicit result dependencies.

### **51.17 Anti-pattern — Change routing, evaluator and model simultaneously**

A release changes several components and cost increases.

The team cannot identify the cause.

**Correction:** version each component and use controlled paired comparisons.

### **51.18 Anti-pattern — Treat a routing simulator as live provider validation**

The local cascade engine passes all its mocked tests.

The team concludes that real Claude responses will achieve the same quality.

**Correction:** distinguish orchestration correctness from actual provider performance.

### **51.19 CCDV-P scenario reasoning**

The following are original instructional scenarios, not official examination questions.

#### **Scenario 1 — Expensive routine classification**

An organization uses a high-capability model for thousands of simple support-ticket classification tasks.

The workload has stable categories and an independent deterministic validation mechanism.

The appropriate optimization is to evaluate a smaller eligible model or deterministic classifier on representative fixtures.

The engineering decision should be based on complete cost and measured classification quality.

#### **Scenario 2 — High escalation rate**

A cheap-first cascade escalates 85% of requests.

Its break-even escalation rate is approximately 70%.

The team should investigate which cohorts predictably require escalation and consider routing them directly to a more suitable model.

It should also verify whether the acceptance gate is rejecting genuinely acceptable outputs.

#### **Scenario 3 — Incorrect output accepted**

A validator passes outputs whenever the first-stage model reports high confidence.

Independent review reveals substantial factual errors.

The application needs calibrated, independent validation rather than model self-assessment.

#### **Scenario 4 — Missing refund evidence**

An investigation fails because the underlying transaction record could not be retrieved.

The router proposes using the largest model.

The correct recovery is to retrieve the missing authoritative evidence, report uncertainty or initiate review.

Increasing model capability cannot establish missing facts.

#### **Scenario 5 — Expensive model migration**

A new model has lower published token prices.

After migration, total task expenditure increases because output length and repair attempts increase.

The engineer should evaluate complete workflow expenditure and cost per accepted outcome rather than published token prices alone.

#### **Scenario 6 — Insufficient escalation funds**

The first-stage output fails validation.

The tenant has insufficient remaining budget for the approved second stage.

The system should return a bounded incomplete outcome, defer work or obtain authorized additional funding.

It must not skip validation or charge another tenant.

#### **Scenario 7 — Large offline regression suite**

An engineering organization needs to evaluate thousands of independent model responses.

The results are not needed until the following day.

Subject to the actual deadline, security and platform capabilities, Message Batches may provide more economical execution.

#### **Scenario 8 — Unordered batch responses**

A batch returns results in a different order from the original request array.

The application should associate each returned item with its manifest entry using `custom_id`.

Array position is not a reliable correlation mechanism.

#### **Scenario 9 — Partial batch failure**

Most batch items succeed, while a small recoverable subset expires.

Preserve successful outputs and selectively retry eligible unresolved items.

Do not restart the complete batch.

#### **Scenario 10 — Two sequential batch stages**

An offline task has a strict 24-hour business deadline.

The architecture proposes two consecutive batch stages.

The provider's processing windows make that plan unsuitable as a guaranteed deadline strategy.

Consider direct execution, a shorter validated workflow or batch-to-synchronous escalation with sufficient scheduling margin.

#### **Scenario 11 — Safety refusal**

A model produces a refusal stop reason.

The application should follow its approved refusal-handling policy and any eligible provider-documented mechanisms.

It should not treat refusal as a routine quality failure and repeatedly invoke arbitrary models.

#### **Scenario 12 — P95 regression despite lower average latency**

A small-model cascade reduces mean response latency but increases the time required for escalated requests.

The application fails its P95 service-level objective.

The engineering team should analyze complete latency distributions and improve initial routing for likely escalations.

#### **Scenario 13 — Evaluator becomes stricter**

After a validator release, escalation increases substantially while independent evaluation shows first-stage quality is unchanged.

The likely investigation target is the acceptance gate or threshold calibration, not immediately the first-stage model.

#### **Scenario 14 — Warm higher-capability model**

A higher-priced model has a reusable large prompt prefix.

A cheaper model has no applicable cached context.

The higher-priced model may have lower total expected expenditure for this particular task.

The router can consider cache locality among otherwise eligible profiles, while the financial controller retains conservative cost bounds.

#### **Scenario 15 — Provider-native fallback**

A supported Claude deployment returns a response served through an approved provider fallback mechanism.

The accounting system must identify the actual serving model and applicable attempt charges.

It cannot assume the originally requested model describes every billable operation.

#### **Scenario 16 — Classifier selection bias**

A learned router is trained exclusively on logs from an existing static model policy.

It has no alternative-model observations for many tasks.

The engineer should obtain representative paired evaluation or another suitable controlled comparison before trusting its counterfactual recommendations.

### **51.20 Examination reasoning matrix**

| Scenario clue                  | Preferred engineering decision                 | Avoid                                 |
| ------------------------------ | ---------------------------------------------- | ------------------------------------- |
| Homogeneous routine workload   | Static or deterministic validated route        | Unnecessary learned-router complexity |
| Heterogeneous task complexity  | Hybrid task-aware routing                      | Universal model selection             |
| Low router confidence          | Abstain to approved baseline                   | Trust uncalibrated confidence         |
| Missing capability             | Exclude incompatible model                     | Hope model compensates                |
| High-risk task                 | Mandatory policy and review                    | Infer safety from model size          |
| Recoverable quality failure    | Bounded escalation                             | Unrestricted model hopping            |
| Missing authoritative evidence | Retrieval or review                            | Invent evidence with stronger model   |
| High escalation rate           | Analyze conditional economics                  | Assume cheap-first always saves       |
| High false acceptance          | Improve evaluator and threshold                | Reduce escalation at any cost         |
| Low cost/task but poor quality | Cost per accepted outcome                      | Optimize invocation price only        |
| Offline bulk workload          | Evaluate Message Batches                       | Assume concurrency gets discount      |
| Unordered results              | Match manifest identity                        | Match array position                  |
| Partial batch failure          | Selective recovery                             | Retry everything                      |
| Ambiguous submission           | Reconcile before redispatch                    | Assume timeout means no batch         |
| Budget exhaustion              | Deny or defer unfunded work                    | Skip mandatory validation             |
| Sequential asynchronous stages | Account for cumulative deadline                | Assume one batch window               |
| Model or evaluator migration   | Paired regression testing                      | Trust family name or release claim    |
| Local tests pass               | Proceed to controlled integration verification | Claim production readiness            |

### **51.21 Essential formulas**

| Formula                                                           | Engineering application               |
| ----------------------------------------------------------------- | ------------------------------------- |
| \\(m^\*=\arg\min\_{m\in M\_{\text{eligible}}}E[C_m]\\)            | Constrained model selection           |
| \\(E[C]=A+eB\\)                                                   | Two-stage cascade cost                |
| \\(e^\*=(D-A)/B\\)                                                | Per-task financial break-even         |
| \\(E[C]=A_1+e_1A_2+e_1e_2A_3\\)                                   | Three-stage cascade economics         |
| \\(C\_{\text{accepted}}=C\_{\text{total}}/N\_{\text{accepted}}\\) | Business unit economics               |
| \\((A+eB)/q_C\<D/q_D\\)                                           | Quality-adjusted comparison           |
| \\(E[L]=L_1+eL_2\\)                                               | Simplified sequential cascade latency |
| \\(N>f/(c_s-c_b-v)\\)                                             | Incremental batch break-even          |
| \\(S+R+E\le B\\)                                                  | Financial admission                   |
| \\(P(\text{stage 3})=e_1e_2\\)                                    | Conditional stage progression         |

All cost and probability formulas require clearly defined conditional populations and assumptions.

### **51.22 Integrated execution-policy simulator**

This final simulator combines the major economic decisions developed in the chapter.

It compares direct execution, a synchronous cascade and two forms of asynchronous cascading.

Synthetic planning simulator · Not a live production admission controllerExecution strategyFully batched cascade

Monthly submitted tasks

**100,000**



Escalation rate

**25%**



Independently measured acceptance

**97%**



Minimum required acceptance

**95%**



Monthly authorized budget

**$3,000**



Business completion deadline

**60 hours**



Provider batch processing is approved for this workload's data

#### **Modeled expenditure across strategies**

Direct synchronous

**$4,200**

Synchronous cascade

**$2,250**

Direct batch

**$2,200**

Batch-to-sync cascade

**$1,750**

**Fully batched cascade**

**$1,250**

Selected strategy expenditure

# **$1,250**

Cost per accepted outcome

# **$0.0129**

Expected accepted tasks

**97,000**

Budget headroom

**$1,750**

#### **Planning eligibility checks**

Quality threshold

Pass

Illustrative batch deadline allowance

Pass

Expected expenditure within budget

Pass

Batch data-handling authorization

Pass

**The selected strategy satisfies the modeled planning checks.**

Quality is an independent user-entered assumption for the selected strategy, not a prediction derived from model selection. Batch deadline allowances are illustrative. Real deployment requires measured synchronous latency, actual provider capabilities, valid financial bounds and further safety checks.

### **51.23 How to interpret the simulator**

At its default settings, the fully batched cascade produces the lowest modeled expenditure.

Reduce the business deadline to 24 hours.

The two-stage batch plan becomes unsuitable under the modeled scheduling allowance.

Disable batch data-handling approval.

Every provider-batch strategy becomes ineligible regardless of its financial advantage.

Reduce independently measured acceptance below the required threshold.

The selected strategy becomes ineligible even if it remains profitable.

This is the central principle of constrained inference optimization.

### **51.24 Official technical references**

The following primary documentation supports the Claude-specific portions of this lesson.

| Reference                                                                                                                                                   | Relevance                                                   |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------- |
| [Claude Models Overview](https://platform.claude.com/docs/en/models/overview?utm_source=chatgpt.com)                                                        | Model families, identities and capabilities                 |
| [Choosing the Right Model](https://platform.claude.com/docs/en/about-claude/models/choosing-a-model?utm_source=chatgpt.com)                                 | Capability, cost and latency trade-offs                     |
| [Optimizing for Cost and Intelligence](https://platform.claude.com/docs/en/about-claude/models/optimizing-for-cost-and-intelligence?utm_source=chatgpt.com) | Model selection, effort and multi-model optimization        |
| [Claude API Pricing](https://platform.claude.com/docs/en/about-claude/pricing?utm_source=chatgpt.com)                                                       | Current provider pricing                                    |
| [Message Batches API](https://platform.claude.com/docs/en/build-with-claude/batch-processing?utm_source=chatgpt.com)                                        | Batch mechanics, limitations, pricing and result processing |
| [Create a Message Batch](https://platform.claude.com/docs/en/api/python/beta/messages/batches/create?utm_source=chatgpt.com)                                | Batch request contract                                      |
| [Stop Reasons and Fallback](https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons?utm_source=chatgpt.com)                             | Response and recovery semantics                             |
| [Refusals and Fallback](https://platform.claude.com/docs/en/build-with-claude/refusals-and-fallback?utm_source=chatgpt.com)                                 | Governed provider refusal handling                          |
| [Claude API Errors](https://platform.claude.com/docs/en/api/errors?utm_source=chatgpt.com)                                                                  | API failure classification                                  |
| [Claude Rate Limits](https://platform.claude.com/docs/en/api/rate-limits?utm_source=chatgpt.com)                                                            | Spending and throughput restrictions                        |
| [Claude Prompt Caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching?utm_source=chatgpt.com)                                        | Reusable input economics                                    |

The model, pricing, batch processing, refusal and optimization documentation was consulted for this chapter.

Because the model portfolio and API capabilities evolve, production implementations should verify the selected model identity, provider deployment and SDK version rather than copy historical assumptions.

### **51.25 Relationship to the CCDV-P roadmap**

The roadmap defines Domain 6's overarching objective as minimizing total cost per acceptable outcome under quality, safety and latency constraints.

The integrated L06 lab requires paired quality, token, cache and latency measurements.&#x20;

CCDV-P-Professional-Learning-Roadmap.md



This lesson contributes the execution-policy component:

```
Lesson 6.1
Financial measurement and authorization
    ↓
Lesson 6.2
Model and execution-strategy selection
    ↓
Lesson 6.3
Reusable context and cache optimization
    ↓
Lesson 6.4
Latency and parallel execution optimization
    ↓
L06
Integrated measured engineering benchmark
```

## **Final lesson summary**

### **The professional routing and optimization lifecycle**

01

**Classify**

Determine task requirements, urgency, complexity and risk.

02

**Constrain**

Eliminate unauthorized and incompatible execution profiles.

03

**Route**

Choose an economically suitable validated initial model.

04

**Schedule**

Select synchronous or asynchronous execution.

05

**Reserve**

Authorize conservative expenditure before dispatch.

06

**Execute**

Perform the bounded model attempt.

07

**Validate**

Independently assess output quality and policy compliance.

08

**Recover**

Repair, retrieve evidence, retry or escalate according to failure class.

09

**Reconcile**

Settle actual usage and correlate asynchronous results.

10

**Optimize**

Improve measured cost per acceptable business outcome.

The complete chapter can be reduced to three complementary engineering mechanisms.

| Mechanism        | Primary economic value                          | Principal risk                                    |
| ---------------- | ----------------------------------------------- | ------------------------------------------------- |
| Model routing    | Avoid unnecessarily expensive initial execution | Incorrect workload classification                 |
| Model cascading  | Recover selected quality failures               | Excessive escalation or false acceptance          |
| Batch processing | Reduce eligible offline inference expenditure   | Deadline, retention and reconciliation complexity |

The professional developer must understand not only how to implement each mechanism, but when its additional complexity is justified.

**The objective is not to minimize model price, escalation rate or token consumption independently. The objective is to minimize complete expenditure per acceptable outcome within governed production constraints.**

## **Implementation evidence and limitations**

Thematic parts

# **8**

Numbered sections

# **51**

Actual local tests passed

# **20/20**

Live API invocations

# **0**

This revised Lesson 6.2 follows the eight-part professional deep-dive structure used in revised Lessons 6.1 and 6.3, including extensive implementation, negative testing, interactive simulations, enterprise architecture, ADR and examination reasoning.

The local routing engine and batch-reconciliation implementation were actually executed and passed all 20 tests. The Claude SDK integration, distributed architecture, learned-routing designs and project-specific contracts remain instructional proposals requiring further verification.

I used fixed synthetic prices, quality scores, model capabilities and latency values to maintain mathematical consistency with the previous lessons. The current Claude documentation was used separately to establish provider-specific behavior.

The chapter targets the requested depth rather than an artificially padded exact line count. No Markdown download has been created, and no mandatory quizzes have been included.

# **CCDV-P — Domain 6 comprehensive learning progress**

Cost and Latency Optimization at Scale

# **75%**

3 of 4 comprehensive lessons

**6.1 — Fleet Cost Modeling, Forecasts and Tenant Budgets**

8 parts · 51 sections · Financial architecture and budget governance

**6.2 — Model Routing, Cascades and Batch Economics**

8 parts · 51 sections · 20 local tests passed

**6.3 — Prompt Cache Strategy and Cache Diagnostics**

8 parts · 51 sections · 15 local tests passed previously

**6.4 — TTFT, End-to-End Latency and Parallel Execution**

Next comprehensive professional deep dive

**L06 — Cost and Latency Benchmark**

Integrated engineering lab covering Lessons 6.1–6.4

## **Next lesson — 6.4: TTFT, End-to-End Latency and Parallel Execution**

The final Domain 6 chapter will focus on transformer prefill and decoding latency, streaming semantics, TTFT, output generation speed, percentile SLOs, queueing theory, Little's Law, critical-path analysis, asynchronous Python, structured concurrency, parallel tool execution, bounded fan-out, straggler management, load testing and production latency diagnostics.

It will follow the same comprehensive teaching standard, including actual local tests, interactive engineering simulations, Universal Agent Harness, CoreBase DevFlow, enterprise banking architecture and production acceptance criteria.

Continue to Lesson 6.4 — Comprehensive Deep Dive
