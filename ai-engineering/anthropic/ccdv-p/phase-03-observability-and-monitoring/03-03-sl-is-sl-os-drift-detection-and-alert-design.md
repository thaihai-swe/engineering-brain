---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 3.3 — SLIs, SLOs, Drift Detection and Alert Design**

**CCAR-P Certification Preparation — Production AI Engineering**

Domain 3 — Observability and Production Reliability

3.1 — Distributed Agent and Tool Tracing

3.2 — Token, Cache, Cost and Privacy-Aware Telemetry

3.3 — SLIs, SLOs, Drift Detection and Alert Design

## **1. Learning objectives**

In the previous two lessons, we focused on collecting telemetry and understanding what happens inside production AI applications.

This lesson focuses on transforming that telemetry into measurable reliability objectives, detecting degradation, and designing operational alerts.

By the end of this lesson, you should understand:

- Service Level Indicators (SLIs), Service Level Objectives (SLOs), and Service Level Agreements (SLAs).
- Error budgets and burn-rate monitoring.
- Reliability, performance, quality, safety and cost indicators.
- Input, retrieval, output, concept and behavioral drift.
- Baselines, statistical thresholds and evaluation datasets.
- Multi-window alerting and alert fatigue prevention.
- Incident response and automated mitigation.
- Enterprise monitoring architecture for Claude-powered applications.

Throughout this lesson, we will use an **Enterprise Banking Knowledge Assistant** as our reference application.

## **2. Understanding production reliability from first principles**

Consider a banking assistant powered by Claude that supports employees in retrieving internal policies, understanding regulatory requirements and answering operational questions.

The application uses retrieval-augmented generation (RAG), enterprise tools, authentication, policy enforcement and response validation.

Even when all infrastructure components are healthy, the AI application can still fail.

| Traditional software failure | AI-specific failure                               |
| ---------------------------- | ------------------------------------------------- |
| HTTP 500 error               | Hallucinated banking policy                       |
| Database connection failure  | Incorrect retrieved context                       |
| Request timeout              | Excessively long reasoning or tool execution      |
| Invalid JSON response        | Valid JSON containing incorrect information       |
| Authentication failure       | Inappropriate disclosure of sensitive information |
| Service unavailable          | Available service producing unreliable answers    |

Traditional monitoring primarily asks:

**Is the system running correctly?**

AI monitoring must also ask:

**Is the system producing correct, useful, safe and economically sustainable outcomes?**

### **2.1 The production observability control loop**

Continuous production reliability feedback loop

Observability provides evidence. SLOs define acceptable behavior. Drift detection identifies changes. Alerts initiate action. Mitigation restores acceptable behavior.

These capabilities form a closed-loop reliability management system.

## **3. SLIs, SLOs and SLAs**

### **3.1 Service Level Indicator (SLI)**

An SLI is a quantitative measurement of a particular aspect of service behavior.

For example:

\\[ SLI=\frac{\text{Good events}}{\text{Eligible events}}\times100\\% \\]

Suppose our banking assistant receives 100,000 eligible requests, of which 99,800 complete successfully.

The availability SLI is 99.8%.

An SLI describes what actually happened, not what we intended to happen.

### **3.2 Service Level Objective (SLO)**

An SLO defines the acceptable target for an SLI over a specified measurement window.

Examples:

| SLI                    | Example SLO            | Window           |
| ---------------------- | ---------------------- | ---------------- |
| Request availability   | ≥ 99.9%                | 30 days          |
| End-to-end latency     | ≥ 95% within 5 seconds | 7 days           |
| Tool execution success | ≥ 99.5%                | 30 days          |
| Grounded answer rate   | ≥ 98%                  | 7 days           |
| Schema compliance      | ≥ 99.9%                | 30 days          |
| Retrieval recall\@5    | ≥ 95%                  | Daily evaluation |

These are illustrative engineering targets, not universal requirements or official certification thresholds.

A well-designed SLO specifies the measurement, target, population, time window and ownership.

### **3.3 Service Level Agreement (SLA)**

An SLA is a formal agreement between a service provider and its customer that defines service commitments and potentially the consequences of failing to meet them.

For example, a provider may commit to 99.5% monthly availability under a contractual agreement.

The engineering team might internally target 99.9% to maintain a reliability buffer.

### **SLI vs SLO vs SLA**

SLI — Actual measurement

## **99.95%**

What the service actually delivered

SLO — Internal target

## **99.90%**

What the engineering team aims to deliver

SLA — Formal commitment

## **99.50%**

What the service provider has agreed to deliver

| Concept | Purpose               | Key question                |
| ------- | --------------------- | --------------------------- |
| SLI     | Measurement           | How well are we performing? |
| SLO     | Engineering objective | How well should we perform? |
| SLA     | Formal commitment     | What have we promised?      |

**Certification principle:** Define measurable SLIs and SLOs before implementing dashboards and alert rules. Otherwise, monitoring may collect large volumes of data without establishing what constitutes acceptable behavior.

## **4. Designing SLIs for Claude-powered applications**

An enterprise AI application should not rely on a single reliability metric.

### **4.1 Six dimensions of AI reliability**

**Availability**

Successful request completion

**Performance**

Latency and throughput

**Quality**

Accuracy and groundedness

**Safety**

Policy and security compliance

**Execution**

Tool and workflow reliability

**Efficiency**

Token and cost sustainability

### **4.2 Availability indicators**

Availability should be measured from the perspective of the end user.

\\[ Availability=\frac{Successful\ requests}{Eligible\ requests} \\]

An HTTP 200 response should not automatically count as a successful request.

For example, the assistant may return HTTP 200 while its downstream tool has failed or its output cannot be interpreted.

Define successful completion explicitly, including appropriate handling of expected refusals.

### **4.3 Latency indicators**

AI applications have several latency components.

### **Example request latency breakdown**

Authentication

0.2 s

Retrieval

0.6 s

Model inference

1.6 s

Tool execution

1.0 s

Response validation

0.6 s

Total end-to-end latency

## **4.0 s**

Important metrics include:

| Metric             | Meaning                                                |
| ------------------ | ------------------------------------------------------ |
| TTFT               | Time to first token                                    |
| End-to-end latency | Time until the complete result is available            |
| Tool latency       | Time spent executing a tool                            |
| Retrieval latency  | Time spent retrieving context                          |
| Queue latency      | Time spent waiting for execution                       |
| P50                | Median request latency                                 |
| P95                | Latency below which approximately 95% of requests fall |
| P99                | Latency below which approximately 99% of requests fall |

Average latency can conceal slow requests. Percentile-based monitoring reveals the experience of users affected by tail latency.

### **4.4 Quality indicators**

Quality measurement is more complex because AI answers are frequently nondeterministic.

| SLI                          | Measurement                                                                     |
| ---------------------------- | ------------------------------------------------------------------------------- |
| Task success rate            | Requests that achieve their intended outcome                                    |
| Groundedness rate            | Answers supported by trusted source material                                    |
| Citation correctness         | Citations that substantiate the relevant claims                                 |
| Answer correctness           | Answers passing reference or expert evaluation                                  |
| Retrieval recall\@K          | Relevant documents retrieved among the top K relative to the known relevant set |
| Human override rate          | AI decisions overridden by authorized reviewers                                 |
| Structured output compliance | Responses conforming to the required schema                                     |

Quality SLIs may require human annotation, deterministic validation, reference datasets or calibrated model-based evaluators.

A model-based evaluator should not automatically be considered ground truth. Its reliability must itself be evaluated.

### **4.5 Safety indicators**

Safety monitoring may include:

- Sensitive information disclosure.
- Unauthorized tool execution.
- Prompt injection susceptibility.
- Inappropriate refusal rates.
- Policy violations.
- Cross-tenant data exposure.

Critical security controls must be enforced independently of monitoring.

An SLO does not authorize a small number of unauthorized transactions or sensitive data disclosures. Such events may require immediate incident response regardless of the remaining error budget.

### **4.6 Cost indicators**

| Indicator                 | Purpose                                       |
| ------------------------- | --------------------------------------------- |
| Cost per request          | Overall serving efficiency                    |
| Cost per successful task  | Cost relative to business outcomes            |
| Input tokens per request  | Context consumption                           |
| Output tokens per request | Generation consumption                        |
| Cache hit rate            | Prompt-cache effectiveness                    |
| Tool calls per task       | Workflow execution efficiency                 |
| Retry amplification       | Extra resource consumption caused by failures |

Cost per successful task is often more meaningful than cost per API request.

An inexpensive request that fails repeatedly may be less economical than a more expensive request that completes correctly the first time.

## **5. Error budgets**

An error budget represents the amount of unreliability permitted by a reliability objective.

\\[ Error\ budget=1-SLO \\]

For a 99.9% availability SLO, the permitted bad-event proportion is 0.1%.

For 1,000,000 eligible requests, this corresponds to 1,000 unsuccessful requests.

### **5.1 Interactive error budget calculator**

Availability SLO

99%99.5%99.9%99.99%

Eligible requests

Failed requests

Actual availability

# **99.935%**

Allowed failures

# **1,000**

Remaining budget

# **350**

Budget consumed

# **65.0%**

Within error budget

### **5.2 Error budgets as engineering governance**

Error budgets help organizations balance reliability and innovation.

| Budget condition         | Example engineering response                       |
| ------------------------ | -------------------------------------------------- |
| Healthy                  | Continue controlled feature releases               |
| Rapidly declining        | Investigate degradation                            |
| Nearly exhausted         | Restrict high-risk releases                        |
| Exhausted                | Prioritize reliability improvements                |
| Critical safety incident | Activate incident response independently of budget |

Suppose a new Claude prompt template improves answer completeness but causes more invalid structured outputs.

If the application is consuming its error budget too rapidly, the team may suspend the rollout, restore the previous prompt version and investigate.

This connects reliability measurement directly to deployment governance.

## **6. Burn-rate monitoring**

An error budget tells us how much failure is permitted. Burn rate tells us how quickly that budget is being consumed.

\\[ Burn\ rate=\frac{Observed\ error\ rate}{Allowed\ error\ rate} \\]

For a 99.9% SLO, the allowed error rate is 0.1%.

| Observed error rate | Burn rate | Interpretation            |
| ------------------- | --------- | ------------------------- |
| 0.05%               | 0.5×      | Below permitted rate      |
| 0.1%                | 1×        | Sustainable at the target |
| 0.5%                | 5×        | Accelerated consumption   |
| 1%                  | 10×       | Significant degradation   |
| 5%                  | 50×       | Severe degradation        |

### **Error budget depletion over 30 days**

1× burn rate

5× burn rate

10× burn rate

Illustrative constant request-volume and constant error-rate scenario, starting with a full budget.

### **6.1 Why burn rate is better than waiting for an SLO violation**

Imagine an application has performed reliably for 25 days, but today its request failure rate suddenly increases to 5%.

The aggregate monthly SLI may initially remain within its target because historical successful requests conceal the recent deterioration.

Burn-rate monitoring identifies the immediate reliability risk before the entire budget is exhausted.

This distinction is important:

- SLO compliance measures performance over the objective window.
- Burn rate measures the speed of reliability degradation.

## **7. Drift detection in generative AI applications**

Drift refers to changes in the data, operating environment or behavioral characteristics of an AI system relative to an established baseline.

A production application can experience drift even when its model, prompt and application code remain unchanged.

For example, a banking assistant originally evaluated against retail banking policies may gradually receive more complex regulatory and corporate banking questions.

Its original evaluation results may no longer represent its production workload.

### **7.1 Types of drift**

Drift can occur at different stages of the AI execution lifecycle.

| Drift type        | What changes?                                    | Banking example                            |
| ----------------- | ------------------------------------------------ | ------------------------------------------ |
| Input drift       | Distribution of incoming requests                | More corporate banking questions           |
| Retrieval drift   | Retrieved documents or relevance                 | Outdated policies dominate search results  |
| Output drift      | Distribution of generated responses              | Answers become longer or less grounded     |
| Concept drift     | Relationship between inputs and correct outcomes | New regulations change the correct answer  |
| Behavioral drift  | Model or agent execution behavior                | Agent begins making unnecessary tool calls |
| Performance drift | Operational or evaluation outcomes               | Task success decreases over time           |
| Cost drift        | Resource consumption                             | Increasing context and retry costs         |

### **7.2 Input drift**

Input drift occurs when the characteristics of production requests change relative to the reference distribution.

### **Banking assistant request distribution**

Baseline

Current

Retail banking

50%

25%

Corporate banking

20%

35%

Compliance

15%

30%

Operations

15%

10%

Illustrative distributions before and after a workload change.

The model has not necessarily become worse. Instead, the workload has changed.

Potential responses include expanding evaluation coverage, improving retrieval coverage and reviewing whether the application remains appropriate for the new use cases.

### **7.3 Retrieval drift**

Retrieval drift is particularly important for enterprise RAG applications.

Common causes include:

- Newly ingested documents.
- Outdated or duplicated policies.
- Embedding model changes.
- Index configuration changes.
- Chunking strategy changes.
- Metadata filtering errors.
- Changes in document access permissions.

Relevant monitoring metrics include recall\@K, precision\@K, ranking quality, empty-result rate, document freshness and citation coverage.

A degradation in retrieval quality should not automatically trigger a model replacement. The root cause may be entirely within the retrieval pipeline.

### **7.4 Concept drift**

Concept drift occurs when the relationship between the input and its expected correct outcome changes.

For example, consider a hypothetical banking policy update.

|                   | Before policy update             | After policy update              |
| ----------------- | -------------------------------- | -------------------------------- |
| User question     | Is supervisor approval required? | Is supervisor approval required? |
| Correct answer    | No                               | Yes                              |
| User input        | Unchanged                        | Unchanged                        |
| Expected behavior | Different                        | Different                        |

The model might provide the previously correct answer consistently, yet its current correctness has degraded.

The appropriate remediation may include updating authoritative documents, invalidating stale caches, refreshing the retrieval index and updating evaluation reference answers.

Changing the model is not necessarily required.

### **7.5 Behavioral drift**

Behavioral drift concerns how the model or agent performs its work.

For example:

| Indicator                      | Baseline | Current |
| ------------------------------ | -------- | ------- |
| Average tool calls per request | 2.1      | 5.8     |
| Retry rate                     | 1%       | 8%      |
| Output tokens per request      | 450      | 1,200   |
| Refusal rate                   | 3%       | 12%     |
| Task completion rate           | 98%      | 93%     |

The service may remain operational while its execution behavior becomes increasingly inefficient or unreliable.

Distributed tracing from Lesson 3.1 and token telemetry from Lesson 3.2 are essential for identifying these changes.

## **8. Establishing baselines and detecting drift**

### **8.1 What is a baseline?**

A baseline is a reference representation of expected system behavior under defined operating conditions.

A production AI baseline should include versioned information about:

| Baseline component       | Purpose                                   |
| ------------------------ | ----------------------------------------- |
| Model version            | Identify model-related changes            |
| Prompt version           | Attribute prompt-related regressions      |
| Tool contract version    | Detect integration changes                |
| Retrieval configuration  | Identify RAG-related degradation          |
| Input distribution       | Compare production workloads              |
| Evaluation dataset       | Measure task quality consistently         |
| Performance distribution | Establish expected latency and throughput |
| Safety evaluation        | Establish expected policy compliance      |
| Cost distribution        | Identify efficiency changes               |

Use both a stable reference baseline and a recent rolling baseline when appropriate.

A rolling baseline adapts to normal changes but can conceal slow degradation. A fixed baseline preserves historical comparability but may become less representative as legitimate workloads evolve.

### **8.2 Drift detection methods**

| Method                     | Appropriate use                                |
| -------------------------- | ---------------------------------------------- |
| Absolute thresholds        | Known unacceptable operating conditions        |
| Relative changes           | Comparing metrics against baseline values      |
| Moving averages            | Reducing short-term noise                      |
| Control charts             | Detecting unusual process variation            |
| Kolmogorov–Smirnov test    | Comparing continuous distributions             |
| Jensen–Shannon divergence  | Comparing probability distributions            |
| Population Stability Index | Monitoring distribution changes                |
| Embedding distance         | Identifying semantic shifts in requests        |
| Golden dataset evaluation  | Detecting changes in model or workflow quality |
| Human review               | Validating complex or high-risk outcomes       |

Statistical significance does not necessarily imply business significance.

With sufficiently large samples, even a small and harmless distribution change may appear statistically significant.

Production drift detection should consider statistical evidence, effect size, sample volume and business impact.

### **8.3 Distinguishing drift from actual quality degradation**

### **Input drift versus quality degradation**

Grounded answer rateQuality SLO

80%85%90%95%100%W1W2W3W4W5W6W7W8

Input drift scoreInvestigation threshold

00.10.20.30.4W1W2W3W4W5W6W7W8

Synthetic example: an input drift signal crosses its threshold in week 4, before quality falls below the SLO in week 5.

Drift detection can provide an early warning, but drift does not prove that the application is failing.

Similarly, quality degradation can occur without detectable input drift, such as after a defective prompt deployment.

### **8.4 Combining live monitoring and offline evaluation**

A mature enterprise architecture uses complementary evaluation methods.

| Evaluation strategy           | Primary purpose                                           |
| ----------------------------- | --------------------------------------------------------- |
| Fixed golden dataset          | Detect regressions against stable expectations            |
| Production traffic sampling   | Assess real-world performance                             |
| Risk-stratified sampling      | Increase coverage of sensitive workflows                  |
| Synthetic adversarial testing | Detect security and safety weaknesses                     |
| Human expert evaluation       | Validate nuanced domain-specific correctness              |
| Shadow evaluation             | Compare candidate versions without exposing their outputs |
| Canary evaluation             | Assess limited production rollout impact                  |

When high-risk cases are deliberately oversampled, use appropriate weighting or separate segment reporting to avoid producing a misleading overall quality estimate.

## **9. Designing production alerts**

An alert is not simply a notification that a metric changed.

An effective alert signals a meaningful condition that requires an identified operational response.

### **9.1 The components of an alert specification**

| Component              | Example                                           |
| ---------------------- | ------------------------------------------------- |
| Alert identifier       | `AI-GROUNDING-DEGRADATION`                        |
| Monitored indicator    | Grounded answer rate                              |
| Trigger condition      | Below 98%                                         |
| Evaluation window      | Rolling 60 minutes                                |
| Minimum sample         | 200 evaluated requests                            |
| Severity               | High                                              |
| Responsible team       | AI application operations                         |
| Diagnostic information | Model, prompt, index version and affected segment |
| Runbook                | Grounding degradation investigation               |
| Recovery condition     | Sustained return to acceptable performance        |

This specification should be designed before alert instrumentation is implemented.

### **9.2 Alert categories**

**Critical — Immediate incident response**

Confirmed sensitive data exposure or unauthorized execution.

**High — Urgent operational investigation**

Rapid availability error-budget consumption or widespread task failure.

**Warning — Planned investigation**

Sustained retrieval drift or increasing cost per successful task.

**Informational — Operational visibility**

Expected workload changes or completed deployments.

Severity should reflect business impact, urgency, affected users and potential security consequences rather than metric magnitude alone.

### **9.3 Static versus dynamic thresholds**

| Static thresholds                                 | Dynamic thresholds                |
| ------------------------------------------------- | --------------------------------- |
| Fixed limits                                      | Adaptive reference levels         |
| Easier to interpret and audit                     | Better for variable workloads     |
| Useful for explicit SLO boundaries                | Useful for anomaly detection      |
| May generate excessive alerts during normal peaks | May conceal gradual deterioration |

Enterprise applications generally benefit from combining both approaches.

For example, use fixed thresholds for explicit safety and reliability objectives, while using dynamic baselines to identify unexpected token consumption patterns.

### **9.4 Multi-window, multi-burn-rate alerting**

A single measurement window creates a trade-off.

A short window detects incidents quickly but is susceptible to noise. A long window is more stable but may respond too slowly.

A multi-window approach combines short and long observation windows, while multiple burn-rate thresholds detect both rapid outages and slower degradation.

The Google SRE Workbook provides the following example for a 30-day SLO period.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://sre.google\&sz=32)

Prometheus Alerting: Turn SLOs into Alerts



| Burn rate | Long window | Short window | Response |
| --------- | ----------- | ------------ | -------- |
| 14.4×     | 1 hour      | 5 minutes    | Page     |
| 6×        | 6 hours     | 30 minutes   | Page     |
| 1×        | 3 days      | 6 hours      | Ticket   |

Each individual rule requires its long-window and short-window conditions to be satisfied together.

Different rules can independently trigger notifications.

For a 99.9% SLO, a burn rate of 14.4× corresponds to an observed error rate of 1.44%.

Under constant traffic, sustaining this burn rate for one hour consumes approximately 2% of the entire 30-day error budget.

The thresholds are starting points for operational design, not mandatory settings for every application.

## **10. Preventing alert fatigue**

Alert fatigue occurs when operators receive so many low-value or repetitive alerts that important incidents become difficult to recognize.

An AI application can generate thousands of metrics across models, tools, retrieval systems, tenants and request categories.

Alerting on every abnormal metric is not an effective monitoring strategy.

| Technique              | Purpose                                              |
| ---------------------- | ---------------------------------------------------- |
| Deduplication          | Prevent repeated notifications for the same incident |
| Alert grouping         | Combine related failures                             |
| Correlation            | Identify shared root causes                          |
| Suppression            | Avoid redundant downstream notifications             |
| Hysteresis             | Prevent repeated firing near a threshold             |
| Minimum sample sizes   | Avoid unreliable statistical conclusions             |
| Persistence windows    | Filter transient anomalies                           |
| Severity-based routing | Notify the appropriate response team                 |
| Maintenance controls   | Manage expected maintenance-related noise            |
| Runbook integration    | Make alerts actionable                               |

### **10.1 Symptom-based versus cause-based alerting**

Suppose a vector search service becomes unavailable.

The following metrics may all degrade:

- Retrieval success.
- End-to-end latency.
- Answer groundedness.
- Tool execution success.
- Task completion rate.
- Cost per successful task.

Sending six independent pages for a single incident creates unnecessary operational noise.

Instead, page on material user-facing degradation and attach correlated component failures as diagnostic evidence. Independent critical security alerts must remain appropriately actionable.

### **10.2 Alert lifecycle**

Illustrative alert lifecycle. Acknowledgment does not mean that an incident has been resolved.

An alert should only be resolved after recovery has been verified against appropriate operating and quality indicators.

## **11. Enterprise monitoring reference architecture**

The following architecture combines the capabilities from Lessons 3.1, 3.2 and 3.3 into a unified production monitoring system.

Enterprise AI production monitoring reference architecture.

### **11.1 Component responsibilities**

| Component             | Responsibility                                           |
| --------------------- | -------------------------------------------------------- |
| Telemetry gateway     | Collect, redact and normalize execution telemetry        |
| Metrics store         | Store operational time-series measurements               |
| Trace store           | Preserve distributed execution evidence                  |
| Evaluation pipeline   | Measure correctness, groundedness and safety             |
| Baseline registry     | Maintain versioned reference measurements                |
| SLO engine            | Calculate compliance and error-budget consumption        |
| Drift engine          | Compare current behavior against reference distributions |
| Alert manager         | Correlate, deduplicate and route incidents               |
| Mitigation controller | Execute authorized recovery actions                      |
| Operations dashboard  | Present reliability and business outcomes                |

### **11.2 Synchronous versus asynchronous monitoring**

| Synchronous                    | Asynchronous                 |
| ------------------------------ | ---------------------------- |
| Authorization enforcement      | Distribution drift analysis  |
| Mandatory policy validation    | Golden dataset evaluation    |
| Sensitive output protection    | Production quality sampling  |
| Structured output validation   | Historical cost analysis     |
| Critical execution constraints | Long-term reliability trends |

Mandatory security controls must not depend on an asynchronous evaluation pipeline.

Expensive semantic evaluations, however, can often run asynchronously to avoid adding unnecessary latency to customer requests.

### **11.3 Metric segmentation**

Aggregate metrics can conceal localized failures.

Consider the following example.

Overall task success rate

# **98.55%**

Target: 98%

**Retail banking**

99.5%

60% of production traffic

**Corporate banking**

98%

25% of production traffic

**Operations**

99%

10% of production traffic

**Regulatory compliance**

89%

5% of production traffic

Although the overall application meets its quality SLO, the regulatory compliance workflow is performing poorly.

This demonstrates why enterprise monitoring requires segmentation by business workflow, risk category, model version, prompt version and relevant execution characteristics.

Avoid using sensitive customer identifiers or unrestricted high-cardinality values as metric labels.

## **12. End-to-end case study — Banking RAG degradation**

### **12.1 Business scenario**

An enterprise bank deploys a new retrieval configuration for its internal Claude-powered knowledge assistant.

The deployment intends to improve document coverage and retrieval relevance.

However, after deployment, several production indicators begin deteriorating.

### **Production incident dashboard**

Simulated monitoring data

HTTP availability

# **99.95%**

Target: 99.9%

P95 latency

# **6.1 s**

Previous: 3.8 s

Grounded answers

# **91%**

Target: 98%

Retrieval recall\@5

# **79%**

Previous: 96%

Cost per successful task

# **$0.084**

Previous: $0.042

Human override rate

# **14%**

Previous: 3%

#### **Grounded answer rate**

ActualSLO

85%88.75%92.5%96.25%100%09:0010:0011:0012:0013:0014:0015:0016:0017:00

Illustrative degradation followed by recovery after mitigation.

### **12.2 Investigation workflow**

| Step | Action                                             | Purpose                          |
| ---- | -------------------------------------------------- | -------------------------------- |
| 1    | Detect quality degradation                         | Establish user impact            |
| 2    | Identify affected request segments                 | Determine incident scope         |
| 3    | Compare deployment versions                        | Identify recent changes          |
| 4    | Inspect retrieval traces                           | Examine retrieved context        |
| 5    | Evaluate retrieval recall                          | Isolate retrieval quality        |
| 6    | Compare against fixed evaluation data              | Confirm regression               |
| 7    | Roll back the retrieval configuration if justified | Restore previous behavior        |
| 8    | Verify quality and latency recovery                | Confirm mitigation effectiveness |
| 9    | Conduct incident review                            | Prevent recurrence               |

### **12.3 Root cause reasoning**

The HTTP availability metric remains healthy. Therefore, traditional availability monitoring alone would not detect this incident.

The Claude model and prompt versions remain unchanged in this hypothetical scenario.

Meanwhile, retrieval recall has deteriorated after the retrieval deployment.

The appropriate initial hypothesis is a retrieval regression rather than a model regression.

The engineering team should test this hypothesis before replacing the model, modifying the prompt or introducing additional infrastructure.

### **12.4 Controlled mitigation**

1. **Detect** — Quality indicators cross alert thresholds.
2. **Diagnose** — Correlate degradation with the new index configuration.
3. **Mitigate** — Restore the previous validated retrieval configuration if the evidence supports rollback.
4. **Evaluate** — Run reference and sampled production evaluations.
5. **Verify** — Confirm recovery of groundedness, retrieval recall and latency.
6. **Improve** — Introduce retrieval regression gates for future deployments.

This is the complete production reliability loop: detection, diagnosis, mitigation, verification and continuous improvement.

## **13. Monitoring as a configuration contract**

Enterprise monitoring requirements should be explicit, version-controlled and reviewable.

The following conceptual YAML configuration illustrates how an engineering team might define monitoring requirements.

```
monitoring:
  service: banking-knowledge-assistant

  indicators:
    - id: availability
      type: event_ratio
      numerator: successful_requests
      denominator: eligible_requests

      slo:
        target: 0.999
        window: 30d

      alerts:
        - severity: high
          burn_rate: 14.4
          long_window: 1h
          short_window: 5m
          condition: both_windows

        - severity: high
          burn_rate: 6
          long_window: 6h
          short_window: 30m
          condition: both_windows

    - id: grounded_answer_rate
      type: evaluation_ratio
      numerator: grounded_evaluated_answers
      denominator: evaluated_eligible_answers

      slo:
        target: 0.98
        window: 7d

      evaluation:
        sampling: risk_stratified
        minimum_samples: 200
        coverage_metric: evaluation_coverage

      alerts:
        - severity: high
          threshold: 0.98
          operator: below
          window: 1h
          minimum_samples: 200
          runbook: grounding_degradation

  drift_detection:
    baseline: approved_reference_version

    indicators:
      - input_topic_distribution
      - retrieval_recall
      - tool_call_distribution
      - token_consumption
      - refusal_rate

  safety:
    unauthorized_tool_execution:
      response: immediate_incident

    sensitive_data_disclosure:
      response: immediate_incident
```

This is an illustrative monitoring contract, not a vendor-specific configuration schema.

Its purpose is to separate monitoring policy from implementation.

An actual implementation must additionally define aggregation semantics, evaluator weighting, missing-data handling, recovery conditions and authorized operational ownership.

## **14. Certification exam reasoning**

For scenario-based certification questions, focus on identifying the underlying engineering problem before selecting a monitoring mechanism.

| Question scenario                                               | Preferred engineering approach                                       |
| --------------------------------------------------------------- | -------------------------------------------------------------------- |
| Organization has not defined acceptable reliability             | Establish SLIs, SLOs and measurement specifications                  |
| Monthly availability remains healthy despite recent failures    | Implement burn-rate alerting                                         |
| Incoming request distribution has changed                       | Detect input drift and evaluate business impact                      |
| Previously correct answers become outdated after policy changes | Investigate concept drift and refresh authoritative knowledge        |
| RAG answer quality deteriorates                                 | Evaluate retrieval and generation separately                         |
| Agent makes increasingly unnecessary tool calls                 | Investigate behavioral drift using distributed traces                |
| Global quality metrics conceal workflow failures                | Introduce segmented evaluation                                       |
| Operators receive excessive notifications                       | Correlate, deduplicate and prioritize actionable alerts              |
| Model-based evaluator produces inconsistent scores              | Calibrate against human-labeled reference data                       |
| Unauthorized tool execution occurs                              | Activate security incident response                                  |
| New prompt version reduces task success                         | Compare against versioned regression baselines                       |
| Production evaluation data is missing                           | Investigate evaluation coverage rather than assuming healthy quality |

### **14.1 Common exam traps**

| Incorrect approach                             | Why it is insufficient                                   |
| ---------------------------------------------- | -------------------------------------------------------- |
| Build dashboards before defining objectives    | Measurements lack acceptance criteria                    |
| Monitor only HTTP status codes                 | Misses semantic and business failures                    |
| Monitor only average latency                   | Conceals tail latency                                    |
| Retrain immediately when drift is detected     | Drift does not necessarily indicate model degradation    |
| Alert on every anomalous metric                | Produces alert fatigue                                   |
| Wait until an SLO is violated                  | Delays intervention                                      |
| Use only historical evaluation datasets        | Misses emerging production workloads                     |
| Use only production feedback                   | Weakens controlled regression detection                  |
| Allow security violations within error budgets | Confuses reliability tolerance with security enforcement |
| Resolve incidents immediately after rollback   | Does not establish verified recovery                     |

## **15. Lesson summary**

SLI

Measures actual service behavior.

SLO

Defines acceptable service performance over a window.

SLA

Establishes formal service commitments.

Error budget

Quantifies permitted reliability failures.

Burn rate

Measures how rapidly reliability tolerance is consumed.

Drift detection

Identifies changes relative to established baselines.

Alert design

Turns meaningful degradation into actionable operational responses.

Mitigation

Restores acceptable behavior and verifies recovery.

The most important principle from this lesson is:

**Production AI reliability must measure the quality, safety and effectiveness of business outcomes—not merely whether infrastructure components are operational.**

Lessons 3.1–3.3 now establish three complementary capabilities:

| Lesson | Capability                      | Purpose                                  |
| ------ | ------------------------------- | ---------------------------------------- |
| 3.1    | Distributed tracing             | Understand what happened and why         |
| 3.2    | Token, cache and cost telemetry | Understand resource consumption          |
| 3.3    | SLOs, drift and alerting        | Determine when intervention is necessary |

All numerical targets, monitoring dashboards and banking incidents used in this lesson are illustrative engineering examples, rather than official certification requirements or actual production results.

## **Download lesson**

**Lesson 3.3 — SLIs, SLOs, Drift Detection and Alert Design**

Markdown · Standalone offline study notes covering all core lesson topics

Download Markdown file
