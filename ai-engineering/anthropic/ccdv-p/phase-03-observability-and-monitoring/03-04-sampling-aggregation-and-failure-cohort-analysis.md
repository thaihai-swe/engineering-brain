---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 3.4 — Sampling, Aggregation and Failure-Cohort Analysis**

**CCDV-P Professional Certification Preparation**

Phase 3 — Observability and Production Monitoring

3.1 — Distributed Agent and Tool Tracing

3.2 — Token, Cache, Cost and Privacy-Aware Telemetry

3.3 — SLIs, SLOs, Drift Detection and Alert Design

3.4 — Sampling, Aggregation and Failure-Cohort Analysis

## **1. Learning objectives**

In the previous lessons, we learned how to instrument AI applications, collect distributed traces, monitor resource consumption and establish reliability objectives.

In this lesson, we focus on how to analyze production telemetry at enterprise scale without introducing excessive storage costs, biased conclusions or unnecessary exposure of confidential information.

By the end of this lesson, you should understand:

- Head-based, tail-based, probabilistic, adaptive and stratified sampling.
- Metrics aggregation and dimensional analysis.
- Sampling bias and statistical representativeness.
- Failure-cohort identification and analysis.
- Trace-based root cause investigation.
- Privacy-aware telemetry retention.
- Release regression and systemic failure detection.
- Enterprise-scale observability architecture.

We will continue using an **Enterprise Banking Knowledge Assistant** as our reference application.

## **2. Understanding the problem from first principles**

Imagine an enterprise Claude application processes millions of requests every month.

Each request potentially generates telemetry from authentication, context construction, retrieval, model inference, tool execution, policy validation and response generation.

### **Illustrative monthly production workload**

User requests

# **10M**

Spans per request

# **15**

Total spans

# **150M**

Estimated raw telemetry

# **300 GB**

Assumes an average serialized span size of 2 KB, excluding storage overhead.

Collecting and retaining everything indefinitely creates several problems.

| Problem                        | Consequence                                 |
| ------------------------------ | ------------------------------------------- |
| Excessive telemetry volume     | High ingestion and storage costs            |
| Confidential content retention | Privacy and compliance risks                |
| High-cardinality dimensions    | Expensive and inefficient queries           |
| Unstructured logs              | Difficult root cause investigation          |
| Rare failure events            | Important failures become difficult to find |
| Aggregate-only monitoring      | Localized failures remain hidden            |
| Unrepresentative sampling      | Incorrect engineering conclusions           |

The solution is not simply to collect less data.

The solution is to design a telemetry strategy that preserves the evidence required for engineering decisions.

### **2.1 Three complementary capabilities**

| Capability              | Fundamental question                       |
| ----------------------- | ------------------------------------------ |
| Sampling                | Which execution evidence should we retain? |
| Aggregation             | What patterns exist across executions?     |
| Failure-cohort analysis | Which groups are failing, and why?         |

Together, these capabilities transform raw observability data into actionable engineering intelligence.

## **3. Sampling in distributed AI applications**

### **3.1 What is sampling?**

Sampling is the process of selecting a subset of telemetry events or traces for collection, processing or retention.

For example, instead of storing detailed traces for every successful request, an application might retain detailed traces for 5% of successful requests and all detected critical failures, subject to privacy controls.

Sampling should not be confused with disabling observability.

An enterprise system can maintain complete lightweight request counters while retaining detailed execution traces selectively.

### **3.2 Metrics versus trace sampling**

| Telemetry type              | Recommended design principle                      |
| --------------------------- | ------------------------------------------------- |
| Request counters            | Measure all eligible requests where feasible      |
| Error counters              | Measure all relevant failures                     |
| Latency histograms          | Record all relevant observations where feasible   |
| Detailed execution traces   | Apply controlled sampling                         |
| Evaluation records          | Use representative and risk-based sampling        |
| Prompt and response content | Minimize capture and apply explicit authorization |
| Security audit events       | Follow mandatory audit and retention requirements |

This distinction is fundamental.

**Sampling detailed traces should not automatically reduce the accuracy of reliability metrics or remove mandatory audit evidence.**

## **4. Major sampling strategies**

### **4.1 Head-based sampling**

Head-based sampling makes the retention decision at the beginning of a distributed trace.

The system has not yet observed the complete execution outcome.

For example, a trace-ID-based sampler selects approximately 5% of incoming requests.

**Advantages:** Low processing overhead, predictable telemetry volume and relatively simple implementation.

**Disadvantages:** The sampler does not know whether the request will fail, experience high latency or produce an unusual agent behavior.

A rare but important failure may therefore be excluded from detailed tracing.

### **4.2 Tail-based sampling**

Tail-based sampling makes its retention decision after observing sufficient information about the trace.

Example retention policy:

| Execution outcome                    | Trace retention                        |
| ------------------------------------ | -------------------------------------- |
| Normal successful request            | 5%                                     |
| High-latency request                 | 50%                                    |
| Tool execution failure               | 100%                                   |
| Invalid structured output            | 100%                                   |
| Detected critical security violation | 100% of authorized diagnostic evidence |

Tail-based sampling is especially useful for distributed AI applications because important behaviors may only become apparent after model inference or tool execution.

However, it requires trace buffering, additional collector resources and correlation of spans belonging to the same trace.

Late-arriving spans and long-running agent workflows must also be handled appropriately.

Importantly, tail-based sampling cannot recover spans that were already discarded by an upstream head sampler.

### **4.3 Head-based versus tail-based sampling**

| Dimension                 | Head-based                          | Tail-based                          |
| ------------------------- | ----------------------------------- | ----------------------------------- |
| Decision timing           | Before complete execution           | After sufficient execution evidence |
| Outcome awareness         | Limited                             | High                                |
| Collector overhead        | Lower                               | Higher                              |
| Rare failure capture      | Less reliable                       | More effective                      |
| Implementation complexity | Lower                               | Higher                              |
| Storage predictability    | Higher                              | Depends on policy and workload      |
| Best use                  | High-volume representative sampling | Failure-focused diagnostic tracing  |

### **4.4 Probabilistic sampling**

Probabilistic sampling selects traces according to a specified probability.

For example, each eligible trace may have a 10% probability of being retained.

This is a selection method rather than a separate decision stage. It can be used in head-based or tail-based sampling policies.

Consistent trace-ID-based decisions help prevent different services from independently discarding spans from the same distributed trace.

### **4.5 Stratified sampling**

Stratified sampling divides the production population into meaningful groups and samples each group separately.

For a banking application, the strata may include:

| Business workflow         | Traffic share | Sampling rate |
| ------------------------- | ------------- | ------------- |
| General banking questions | 60%           | 5%            |
| Corporate banking         | 25%           | 10%           |
| Regulatory compliance     | 10%           | 50%           |
| High-risk operations      | 5%            | 100%          |

This approach improves coverage of workflows that would otherwise be underrepresented.

It is particularly important when rare workflows have disproportionately high business or security consequences.

### **4.6 Adaptive sampling**

Adaptive sampling changes sampling rates according to operating conditions.

Examples include increasing trace retention during a new release, increasing diagnostic coverage when error rates rise, and reducing normal-success trace retention during traffic surges.

Adaptive sampling policies should include minimum coverage requirements and resource limits.

Otherwise, the telemetry system may become overloaded precisely when a production incident occurs.

### **4.7 Risk-based sampling**

Risk-based sampling prioritizes execution evidence according to business, operational or security risk.

A low-risk FAQ request does not necessarily need the same evaluation coverage as a regulated financial workflow.

However, retaining more diagnostic evidence for sensitive workflows does not mean retaining unrestricted confidential content.

Privacy controls must remain independent of the sampling decision.

## **5. Sampling bias and statistical representativeness**

Sampling is not simply an infrastructure optimization. It also affects the validity of engineering conclusions.

### **5.1 Understanding sampling bias**

Suppose the banking assistant processes 100,000 requests.

- 99,000 requests succeed.
- 1,000 requests fail.
- The actual production failure rate is 1%.

The observability system retains 5% of successful traces and 100% of failed traces.

### **Production population versus retained traces**

Actual production traffic — 100,000 requests

99,000 successful

1,000 failed

Retained sample — 5,950 traces

4,950 successful

1,000 failed

Actual failure rate

# **1%**

Unweighted sample failure rate

# **16.81%**

The sampled traces appear to show a failure rate of 16.81%.

But the actual production failure rate is only 1%.

The discrepancy exists because the sampling strategy intentionally overrepresents failures.

This is useful for debugging but unsuitable for directly calculating the production failure rate.

### **5.2 Correcting sampling bias through weighting**

When inclusion probabilities are known, inverse-probability weighting can help estimate population-level metrics.

\\[ w_i=\frac{1}{p_i} \\]

Where:

- \\(w_i\\) is the observation weight.
- \\(p_i\\) is the probability that the observation is retained.

For successful requests sampled at 5%, each retained observation represents an estimated 20 production requests.

For failed requests sampled at 100%, each observation represents one production request.

| Outcome    | Sample count | Weight | Estimated population |
| ---------- | ------------ | ------ | -------------------- |
| Successful | 4,950        | 20     | 99,000               |
| Failed     | 1,000        | 1      | 1,000                |
| Total      | 5,950        | —      | 100,000              |

The weighted failure-rate estimate is:

\\[ \frac{1000}{99000+1000}=1\\% \\]

In this illustrative example, the estimate exactly matches the population.

In practice, probabilistic samples introduce uncertainty, and weighting requires known, nonzero inclusion probabilities.

Whenever reliable full-population counters are available, prefer those counters for calculating operational failure rates.

### **5.3 Interactive sampling simulator**

Population: 100,000 production requests

Actual failure rate

1%

Successful trace sampling

5%

Failed trace sampling

100%

Actual failure rate

# **1.00%**

Sample failure rate

# **16.81%**

Retained traces

# **5,950**

Trace volume reduction

# **94.05%**

Actual production distribution

Retained trace distribution

Successful

Failed

Reset exampleIllustrative expected counts, rounded to whole requests. Actual probabilistic samples may differ.

Notice how reducing the successful trace sampling rate increases the apparent proportion of failures in the retained dataset, even though the production failure rate has not changed.

**Certification principle:** A failure-enriched sample is appropriate for root cause investigation but must not be treated as a representative population without correction.

## **6. Telemetry aggregation**

### **6.1 What is aggregation?**

Aggregation transforms individual execution observations into meaningful summary measurements.

Instead of inspecting millions of individual traces, engineering teams can calculate indicators such as request volume, error rates, latency distributions, model costs and tool failure rates.

### **6.2 Common aggregation methods**

| Method         | Meaning                     | AI application example      |
| -------------- | --------------------------- | --------------------------- |
| Count          | Number of observations      | Total tool invocations      |
| Sum            | Total accumulated value     | Total input tokens          |
| Mean           | Arithmetic average          | Average tokens per request  |
| Minimum        | Smallest observation        | Fastest request             |
| Maximum        | Largest observation         | Slowest request             |
| Percentile     | Distribution position       | P95 end-to-end latency      |
| Histogram      | Counts across value ranges  | Latency distribution        |
| Ratio          | Relationship between counts | Tool failure rate           |
| Rate           | Change per unit of time     | Requests per second         |
| Distinct count | Unique entities             | Distinct affected workflows |

Different aggregation methods answer different operational questions.

An average may describe typical resource consumption, while a percentile may better represent latency objectives.

### **6.3 Why averages can be misleading**

Consider two AI application releases.

**Release A**

Average latency

# **3.0 s**

P95 latency

# **4.5 s**

**Release B**

Average latency

# **3.0 s**

P95 latency

# **12.0 s**

Release ARelease B

0 s5 s10 s15 s20 sP50P75P90P95P99

Both releases have the same illustrative average latency, but Release B provides a substantially worse experience for users in the upper latency percentiles.

A production dashboard that reports only average latency may fail to detect this regression.

### **6.4 Correct aggregation across distributed services**

One common engineering mistake is averaging percentages or percentiles across instances.

Consider two application instances.

| Instance | Requests | Failures | Failure rate |
| -------- | -------- | -------- | ------------ |
| A        | 100      | 10       | 10%          |
| B        | 9,900    | 99       | 1%           |

An unweighted average of their failure rates produces:

\\[ \frac{10\\%+1\\%}{2}=5.5\\% \\]

The correct combined failure rate is:

\\[ \frac{10+99}{100+9900}=1.09\\% \\]

Similarly, global P95 latency cannot generally be calculated by averaging individual instance P95 values.

Use mergeable histograms or appropriate distribution summaries instead.

**Engineering principle:** Aggregate the underlying counts or distributions before calculating ratios and percentiles.

## **7. Dimensional aggregation and cardinality**

### **7.1 What is a dimension?**

A dimension is an attribute used to group, filter or compare telemetry observations.

For an AI application, useful dimensions include:

| Dimension           | Example values                   |
| ------------------- | -------------------------------- |
| Application release | v1.8, v1.9                       |
| Model family        | Sonnet, Haiku                    |
| Prompt version      | prompt-v12, prompt-v13           |
| Workflow            | Policy search, compliance review |
| Tool                | Document search, policy lookup   |
| Retrieval version   | index-v3, index-v4               |
| Outcome             | Success, failure, timeout        |
| Risk category       | Low, medium, high                |
| Environment         | Production, staging              |
| Dependency          | Model API, search service        |

Dimensional aggregation allows an engineering team to investigate whether a failure affects all executions or only specific groups.

### **7.2 Cardinality**

Cardinality refers to the number of distinct values associated with an attribute.

Low-cardinality dimensions generally have a bounded number of values. High-cardinality attributes may have thousands or millions of unique values.

| Attribute       | Cardinality      | Metric label suitability             |
| --------------- | ---------------- | ------------------------------------ |
| Environment     | Low              | Suitable                             |
| Outcome         | Low              | Suitable                             |
| Risk category   | Low              | Suitable                             |
| Tool name       | Usually bounded  | Suitable                             |
| Release version | Controlled       | Suitable with lifecycle management   |
| Tenant ID       | Potentially high | Requires careful design              |
| Request ID      | Very high        | Unsuitable                           |
| Trace ID        | Very high        | Unsuitable as ordinary metric label  |
| Raw user prompt | Unbounded        | Unsuitable and potentially sensitive |

High-cardinality identifiers are often valuable in access-controlled traces and logs, but they should not automatically become metric labels.

### **7.3 Cardinality explosion**

Consider the following dimensions:

| Dimension | Distinct values |
| --------- | --------------- |
| Release   | 10              |
| Model     | 4               |
| Workflow  | 20              |
| Tool      | 15              |
| Outcome   | 5               |
| Tenant    | 1,000           |

If every possible combination occurred, this could produce 60 million distinct metric series for a single metric.

Not every combination necessarily exists, but the potential cost illustrates why label design matters.

### **Metric cardinality simulator**

Fixed dimensions: 10 releases × 4 models × 20 workflows × 15 tools × 5 outcomes

Include tenant ID as a metric label

Number of tenants

10 tenants

100 tenants

1,000 tenants

10,000 tenants

Theoretical maximum series combinations

# **60,000,000**

Actual active series depend on observed combinations and metric implementation.

A scalable architecture generally maintains low-cardinality operational metrics and uses a trace or analytical event store for detailed, authorized cohort investigations.

## **8. Failure-cohort analysis**

### **8.1 What is a failure cohort?**

A failure cohort is a group of executions that share relevant characteristics and exhibit a common failure pattern.

For example:

> Regulatory compliance requests using prompt version 13 and retrieval index version 4 experience elevated groundedness failures.

This is more useful than simply knowing that the application failure rate has increased.

### **8.2 Global monitoring versus cohort analysis**

Global task success rate

# **98.4%**

Overall target: 98%

### **Success rate by business workflow**

General banking

99.5%

Corporate banking

99%

Operations

98.5%

Regulatory compliance

85%

Illustrative cohort results. Aggregate success depends on each workflow's traffic volume.

The global metric suggests the application is meeting its objective, while regulatory compliance requests are experiencing significant failures.

Cohort analysis reveals systemic issues that aggregate dashboards can conceal.

### **8.3 Important cohort dimensions**

| Cohort category   | Investigation question                                         |
| ----------------- | -------------------------------------------------------------- |
| Release cohort    | Did the issue begin after a deployment?                        |
| Prompt cohort     | Is a specific prompt version responsible?                      |
| Model cohort      | Is the issue associated with a particular model configuration? |
| Workflow cohort   | Does the failure affect a specific business task?              |
| Retrieval cohort  | Is an index or document category affected?                     |
| Tool cohort       | Does the problem occur when a tool is invoked?                 |
| Tenant cohort     | Is a particular authorized customer population affected?       |
| Risk cohort       | Are higher-risk requests disproportionately failing?           |
| Dependency cohort | Is a downstream service responsible?                           |
| Temporal cohort   | Does the issue occur during specific operating periods?        |

### **8.4 Comparing cohorts correctly**

Failure counts alone are insufficient because different cohorts may have different traffic volumes.

| Workflow              | Requests | Failures | Failure rate |
| --------------------- | -------- | -------- | ------------ |
| General banking       | 80,000   | 400      | 0.5%         |
| Corporate banking     | 15,000   | 300      | 2%           |
| Regulatory compliance | 5,000    | 750      | 15%          |

0%4%8%12%16%General bankingCorporate bankingCompliance

Regulatory compliance represents only 5% of traffic but accounts for approximately 52% of failures.

Its failure rate is 30 times that of general banking.

This makes it a particularly important investigation target, especially given its business risk.

### **8.5 Relative risk and failure lift**

Failure lift measures how much more frequently a failure occurs in one group relative to a reference group.

\\[ Failure\ lift=\frac{Cohort\ failure\ rate}{Reference\ failure\ rate} \\]

A cohort failure rate of 15%, compared with a reference failure rate of 0.5%, produces a lift of 30.

However, a large lift in a very small cohort may not provide reliable evidence.

Engineering teams should consider sample size, confidence intervals, business impact and the absolute number of affected requests.

## **9. Systemic failure versus isolated failure**

Not every execution failure represents a systemic problem.

An AI application may occasionally encounter an unusual input, a transient dependency error or an ambiguous user request.

A systemic failure occurs when a shared underlying mechanism causes repeated degradation across a meaningful group of executions.

| Isolated failure               | Systemic failure                                                |
| ------------------------------ | --------------------------------------------------------------- |
| One unusual request fails      | Many similar requests fail                                      |
| Temporary network interruption | Persistent dependency degradation                               |
| Individual ambiguous input     | Prompt design consistently misinterprets a task                 |
| Single invalid response        | Structured output regression after deployment                   |
| Occasional irrelevant document | Retrieval configuration consistently returns irrelevant context |

### **9.1 Failure signatures**

A failure signature is a normalized representation of an execution failure that helps group related incidents.

Useful attributes may include the error category, failed component, tool name, execution phase, contract version and normalized error code.

For example:

```
{
  "failure_signature": {
    "category": "structured_output_failure",
    "component": "response_validator",
    "error_code": "REQUIRED_FIELD_MISSING",
    "schema_version": "v3",
    "prompt_version": "v13"
  }
}
```

Failure signatures allow related failures to be grouped without requiring the complete user prompt or generated response to be retained.

### **9.2 Failure taxonomy**

Illustrative failure classification. Security and policy incidents may additionally require dedicated classifications.

A consistent failure taxonomy makes aggregation, alerting and root cause investigation more reliable.

It also helps distinguish ordinary software defects from AI-specific failure modes.

## **10. Trace-based root cause analysis**

Metrics identify the existence and magnitude of a problem. Distributed traces help explain the execution path that produced it.

### **10.1 Correlating metrics with traces**

1. **Detect an anomaly**

   Grounded answer rate decreases below its expected threshold.
2. **Identify the affected cohort**

   Most failures occur in regulatory compliance requests using the latest retrieval version.
3. **Locate representative traces**

   Select failed executions and comparable successful executions.
4. **Inspect execution spans**

   Compare retrieval results, model metadata, tool outcomes and validation events.
5. **Develop a root cause hypothesis**

   The new retrieval filter excludes relevant regulatory documents.
6. **Validate the hypothesis**

   Replay authorized test cases against previous and current configurations.
7. **Mitigate and verify**

   Correct the retrieval configuration and measure recovery.

### **10.2 Comparing successful and failed traces**

### **Successful execution**

Authentication

Context construction

Document retrieval

Claude inference

Response validation

### **Failed execution**

Authentication

Context construction

Document retrieval — no relevant results

Claude inference

Groundedness validation — failed

Illustrative normalized execution timelines. The downstream validation failure may be a symptom of an upstream retrieval problem.

Notice that Claude inference may complete successfully at the API level even when the overall business task fails.

The root cause may originate in the context supplied to the model.

### **10.3 Correlation does not establish causation**

Suppose most failed requests use prompt version 13.

This does not automatically prove that prompt version 13 is defective.

The same release might also have introduced a new model configuration, a retrieval index update, a tool schema change or a different traffic distribution.

Use controlled replay, version comparisons, dependency analysis and representative evaluation datasets to isolate the responsible change.

**Certification principle:** Use cohort analysis to identify hypotheses, then use controlled evidence to validate root causes.

## **11. Querying production telemetry**

### **11.1 Example structured event**

An application might emit the following privacy-conscious execution record.

```
{
  "trace_id": "trace-example-001",
  "release": "v1.9",
  "workflow": "regulatory_compliance",
  "risk_category": "high",
  "model_family": "claude-sonnet",
  "prompt_version": "v13",
  "retrieval_version": "v4",
  "tool_name": "policy_search",
  "duration_ms": 4100,
  "input_tokens": 3200,
  "output_tokens": 450,
  "outcome": "failure",
  "failure_category": "grounding_failure",
  "sampling_probability": 1.0,
  "content_captured": false
}
```

This record provides significant diagnostic value without storing the complete prompt, retrieved documents or generated response.

### **11.2 SQL-based cohort investigation**

Assume `request_outcomes` contains one lightweight record per eligible production request.

The following conceptual SQL identifies high-failure cohorts.

```
SELECT
    release,
    workflow,
    prompt_version,
    retrieval_version,
    COUNT(*) AS total_requests,
    SUM(
        CASE WHEN outcome = 'failure'
        THEN 1 ELSE 0 END
    ) AS failed_requests,
    AVG(
        CASE WHEN outcome = 'failure'
        THEN 1.0 ELSE 0.0 END
    ) AS failure_rate
FROM request_outcomes
WHERE event_timestamp >= :window_start
GROUP BY
    release,
    workflow,
    prompt_version,
    retrieval_version
HAVING COUNT(*) >= 100
ORDER BY failure_rate DESC;
```

The query groups execution outcomes by relevant engineering dimensions, calculates normalized failure rates and excludes very small cohorts.

If the underlying dataset contains selectively sampled traces instead of complete request outcomes, the calculated rates may be biased.

### **11.3 Weighted analysis for sampled data**

```
SELECT
    workflow,
    SUM(
        CASE WHEN outcome = 'failure'
        THEN 1.0 / sampling_probability
        ELSE 0.0 END
    )
    /
    SUM(
        1.0 / sampling_probability
    ) AS estimated_failure_rate
FROM sampled_request_outcomes
WHERE sampling_probability > 0
GROUP BY workflow;
```

This estimates failure rates using inverse-probability weights.

The method requires valid inclusion probabilities and request-level records rather than duplicated span-level records.

Production implementations should additionally report effective sample sizes and uncertainty.

## **12. Privacy-aware telemetry sampling and retention**

AI application traces may contain substantially more sensitive information than ordinary application metrics.

A trace could contain confidential documents, personal information, internal policies, tool arguments or generated financial recommendations.

### **12.1 Separate metadata from content**

| Telemetry field                  | Default design approach               |
| -------------------------------- | ------------------------------------- |
| Trace ID                         | Retain for correlation                |
| Model identifier                 | Retain                                |
| Prompt template version          | Retain                                |
| Token counts                     | Retain                                |
| Execution duration               | Retain                                |
| Tool name                        | Retain                                |
| Normalized error code            | Retain                                |
| Full system prompt               | Avoid routine capture                 |
| Raw user input                   | Minimize and restrict                 |
| Retrieved confidential documents | Avoid routine capture                 |
| Tool arguments and results       | Redact or restrict                    |
| Authentication credentials       | Never include in ordinary telemetry   |
| Hidden reasoning content         | Do not depend on or routinely capture |

### **12.2 Privacy-aware telemetry architecture**

Privacy controls should be applied before telemetry leaves the appropriate trust boundary.

Retaining 100% of failure traces must not mean retaining 100% of sensitive content.

### **12.3 Retention strategies**

| Storage category               | Example policy                                        |
| ------------------------------ | ----------------------------------------------------- |
| Aggregated operational metrics | Longer-term trend analysis                            |
| Detailed successful traces     | Short diagnostic retention                            |
| Failed execution traces        | Extended controlled retention when justified          |
| Approved evaluation records    | Versioned dataset governance                          |
| Sensitive diagnostic content   | Exceptional access and limited retention              |
| Security audit records         | Applicable organizational and regulatory requirements |

Actual retention periods must be determined by legal, security, compliance and business requirements.

Sampling is not a substitute for access control, encryption, deletion policies or data governance.

## **13. Enterprise observability reference architecture**

We can now combine distributed tracing, token telemetry, SLO monitoring, sampling and failure-cohort analysis into an integrated architecture.

### **13.1 Architecture responsibilities**

| Layer                   | Responsibility                                     |
| ----------------------- | -------------------------------------------------- |
| Runtime instrumentation | Capture consistent execution evidence              |
| Privacy gateway         | Enforce authorized telemetry content               |
| Metrics pipeline        | Preserve accurate operational measurements         |
| Trace pipeline          | Retain useful diagnostic executions                |
| Audit pipeline          | Preserve required security and governance evidence |
| Reliability analytics   | Calculate trends, SLOs and failure patterns        |
| Cohort analysis         | Identify disproportionately affected groups        |
| Operational response    | Investigate and mitigate incidents                 |
| Engineering feedback    | Convert production failures into improvements      |

A significant architectural decision is keeping metrics, diagnostic traces and mandatory audit records as separate logical pipelines.

They have different accuracy, sampling, access and retention requirements.

## **14. End-to-end case study — Prompt release regression**

### **14.1 Business scenario**

A bank releases a new prompt template for its Claude-powered assistant.

The release is intended to improve the completeness of regulatory compliance responses.

After deployment, global availability remains healthy, but business task failures increase.

### **Production monitoring dashboard**

Simulated release comparison

Availability

# **99.96%**

Healthy

Task success

# **96.8%**

Previously 98.9%

P95 latency

# **5.8 s**

Previously 3.9 s

Schema compliance

# **94.2%**

Previously 99.8%

Tool calls / task

# **4.7**

Previously 2.3

Cost / successful task

# **$0.076**

Previously $0.041

### **14.2 Identify the affected cohorts**

### **Failure rate by workflow**

Previous releaseNew releaseCompare

General banking

0.6%

Corporate banking

1.4%

Operations

1.1%

Compliance review

12.8%

Regulatory reporting

18.5%

Bar scale: 0–20% failure rate. All results are illustrative.

The new release produces substantial failure increases in compliance review and regulatory reporting.

Other workflows remain comparatively stable.

### **14.3 Analyze failure signatures**

| Failure category                  | Share of affected failures |
| --------------------------------- | -------------------------- |
| Required structured field missing | 48%                        |
| Invalid tool parameters           | 27%                        |
| Excessive tool iterations         | 15%                        |
| Other failures                    | 10%                        |

Excessive iterations

Invalid parameters

Missing fields

Other

Most failures are related to structured execution contracts rather than infrastructure availability.

### **14.4 Investigate representative traces**

The team selects detailed traces from failed compliance requests, successful compliance requests, equivalent previous-release requests and unaffected workflows.

The investigation finds that the new prompt encourages more comprehensive responses but may conflict with an existing structured output contract.

This is a plausible root cause hypothesis.

### **14.5 Validate using controlled replay**

The team evaluates the previous and current prompt versions using the same model configuration, tool contracts, retrieval configuration, evaluation dataset and comparable execution conditions.

| Evaluation metric       | Previous prompt | New prompt |
| ----------------------- | --------------- | ---------- |
| Schema compliance       | 99.8%           | 94.2%      |
| Tool parameter validity | 99.5%           | 93.1%      |
| Task success            | 98.9%           | 96.8%      |
| Average tool calls      | 2.3             | 4.7        |

These hypothetical replay results provide stronger evidence that the prompt change contributes to the regression.

Because LLM outputs can vary, an actual experiment would require sufficient sample sizes and repeated or appropriately controlled evaluations.

### **14.6 Mitigate and improve**

The appropriate engineering response is to roll back or correct the defective prompt, restore the structured execution contract, run regression evaluations and verify production recovery.

The incident should also produce new evaluation fixtures covering missing required fields, invalid tool parameters and unnecessary tool iterations.

Production observability should feed directly into the software engineering and evaluation lifecycle.

## **15. Sampling as an engineering configuration contract**

A production observability policy should be explicit, version-controlled and independently reviewable.

```
observability:
  metrics:
    collection: all_eligible_requests

    dimensions:
      - release
      - model_family
      - workflow
      - risk_category
      - outcome

    prohibited_labels:
      - request_id
      - trace_id
      - raw_prompt
      - customer_identifier

  traces:
    sampling:
      strategy: tail_based

      rules:
        - condition: critical_failure
          retention_probability: 1.0

        - condition: execution_failure
          retention_probability: 1.0

        - condition: high_latency
          retention_probability: 0.5

        - condition: high_risk_workflow
          retention_probability: 0.5

        - condition: default
          retention_probability: 0.05

      rule_precedence: first_match
      record_sampling_probability: true

  privacy:
    capture_prompt_content: false
    capture_response_content: false
    redact_sensitive_attributes: true
    capture_hidden_reasoning: false

  cohort_analysis:
    dimensions:
      - release
      - workflow
      - prompt_version
      - retrieval_version
      - tool_name
      - failure_category

    minimum_cohort_size: 100
    compare_against: approved_baseline

  audit:
    sampling: disabled
    retention: governed_by_audit_policy
```

This is a conceptual configuration contract, not the configuration schema of a specific observability product.

Its purpose is to define observability behavior independently from runtime implementation.

A production implementation must additionally handle trace buffering limits, late spans, missing telemetry, access controls, resource exhaustion and exceptional incidents.

## **16. Architectural trade-offs**

| Design decision           | Benefit                           | Trade-off                                   |
| ------------------------- | --------------------------------- | ------------------------------------------- |
| Head-based sampling       | Lower overhead                    | May miss rare failures                      |
| Tail-based sampling       | Outcome-aware trace retention     | Higher processing and buffering costs       |
| Stratified sampling       | Better subgroup coverage          | Requires weighting for population estimates |
| Adaptive sampling         | Responds to changing conditions   | More complex monitoring policy              |
| Full lightweight counters | Accurate operational SLIs         | Additional instrumentation overhead         |
| Low-cardinality metrics   | Scalable aggregation              | Less diagnostic detail                      |
| Detailed trace storage    | Strong root cause evidence        | Storage and privacy costs                   |
| Failure-cohort analysis   | Reveals localized degradation     | Requires adequate sample sizes              |
| Content minimization      | Protects confidential information | Limits some diagnostic investigations       |
| Mandatory audit pipeline  | Supports governance               | Separate operational requirements           |

There is no single sampling strategy that satisfies every requirement.

A mature enterprise architecture combines different approaches according to telemetry purpose, workload characteristics and business risk.

## **17. Certification exam reasoning**

### **17.1 Recognizing the appropriate solution**

| Question scenario                                    | Preferred engineering approach                                   |
| ---------------------------------------------------- | ---------------------------------------------------------------- |
| Trace collection is too expensive                    | Introduce controlled trace sampling                              |
| Rare failures are missing from traces                | Use outcome-aware tail-based sampling                            |
| Sampling must be decided before execution            | Use head-based sampling                                          |
| High-risk workflows are underrepresented             | Apply stratified or risk-based sampling                          |
| Failure-enriched traces produce inflated error rates | Use complete counters or correctly weighted estimates            |
| Average latency conceals slow requests               | Monitor latency distributions and percentiles                    |
| Global quality is healthy but one workflow fails     | Perform failure-cohort analysis                                  |
| Metric storage grows excessively                     | Control label cardinality                                        |
| Failures increase after deployment                   | Compare release cohorts and validate through controlled replay   |
| Logs contain confidential prompts                    | Apply data minimization and redaction                            |
| Related errors appear across multiple components     | Correlate distributed traces and failure signatures              |
| Critical audit evidence might be discarded           | Separate mandatory audit collection from trace sampling          |
| Production failures repeatedly recur                 | Convert representative failures into regression evaluation cases |

### **17.2 Common certification traps**

| Incorrect approach                                        | Why it is insufficient                               |
| --------------------------------------------------------- | ---------------------------------------------------- |
| Retain every prompt and response indefinitely             | Excessive privacy and storage risks                  |
| Randomly sample everything at the same rate               | May miss rare or high-risk failure patterns          |
| Calculate failure rates directly from biased traces       | Produces misleading reliability measurements         |
| Average individual service percentiles                    | Does not generally produce a valid global percentile |
| Use request IDs as metric labels                          | Causes high-cardinality metric series                |
| Monitor only global aggregate metrics                     | Conceals localized failures                          |
| Treat correlation as proven causation                     | Does not isolate the responsible mechanism           |
| Immediately change the model after quality degradation    | May address the wrong component                      |
| Retain complete sensitive content for every error         | Violates data minimization principles                |
| Remove all tracing to reduce costs                        | Eliminates essential diagnostic evidence             |
| Sample mandatory security audit events like normal traces | May violate governance requirements                  |

## **18. Key terminology**

| Term                | Definition                                                         |
| ------------------- | ------------------------------------------------------------------ |
| Sampling            | Selecting a subset of telemetry observations                       |
| Head-based sampling | Selecting traces before their full outcomes are known              |
| Tail-based sampling | Selecting traces after examining execution evidence                |
| Stratified sampling | Sampling separately across defined population groups               |
| Adaptive sampling   | Adjusting sampling rates according to operating conditions         |
| Sampling bias       | Systematic distortion introduced by the selection process          |
| Aggregation         | Combining observations into summary measurements                   |
| Cardinality         | Number of distinct attribute values or combinations                |
| Cohort              | Group of executions sharing relevant characteristics               |
| Failure signature   | Normalized representation of a failure pattern                     |
| Failure lift        | Cohort failure rate relative to a reference rate                   |
| Systemic failure    | Repeated failure associated with a shared underlying mechanism     |
| Controlled replay   | Reexecuting comparable cases to investigate behavioral differences |
| Data minimization   | Collecting only information necessary for an authorized purpose    |

## **19. Lesson summary**

01

**Sampling**

Preserve useful execution evidence while controlling telemetry volume.

02

**Aggregation**

Convert individual observations into accurate operational measurements.

03

**Dimensional analysis**

Compare behavior across releases, models, workflows and dependencies.

04

**Failure-cohort analysis**

Identify groups experiencing disproportionately high failure rates.

05

**Root cause investigation**

Correlate traces and validate hypotheses through controlled experiments.

06

**Privacy and governance**

Preserve diagnostic value without unnecessary confidential content retention.

07

**Engineering feedback**

Convert production failure evidence into regression tests and release quality gates.

## **Phase 3 — Consolidated understanding**

| Lesson | Engineering capability                    | Fundamental question                           |
| ------ | ----------------------------------------- | ---------------------------------------------- |
| 3.1    | Distributed tracing                       | What happened during execution?                |
| 3.2    | Token, cache and cost telemetry           | What resources were consumed?                  |
| 3.3    | SLIs, SLOs, drift and alerts              | When is intervention necessary?                |
| 3.4    | Sampling, aggregation and cohort analysis | Who is affected, what patterns exist, and why? |

The central principle of this lesson is:

**Collect telemetry selectively, measure reliability accurately, investigate failures systematically and protect confidential information throughout the observability lifecycle.**

All banking scenarios, numerical results and configuration examples in this lesson are illustrative, rather than official certification thresholds or validated production results.
