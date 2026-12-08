---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 6 — Lesson 6.6: Unity Gateway Controls, Cost, Throughput, and Performance Optimization**

Deep Dive · Final Supplemental Lesson · 2026

**Certification:** Databricks Certified Generative AI Engineer Associate\
**Domain:** 6 — Evaluation and Monitoring\
**Prerequisite:** Lesson 5.6 — Advanced Data Governance and Source Quality Controls\
**Learning mode:** First principles, detailed architecture, Databricks implementation, Python and SQL examples, fictional banking scenarios, production engineering, trade-offs, and certification reasoning. No knowledge checks.

## **1. Learning objectives**

Throughout our curriculum, we have designed the Enterprise Banking Knowledge Assistant, established its data and retrieval infrastructure, integrated governed tools, deployed its agent runtime, and designed its security and evaluation controls.

The final supplemental lesson addresses the continuous optimization of the complete system.

**How do we operate a production GenAI application that consistently meets business quality, security, latency, throughput, and cost requirements as demand increases?**

We will cover:

1. Unity Gateway architecture and its relationship to Model Serving and Unity Catalog.
2. Model access, routing, rate limits, and service policies.
3. Inference tables, usage tracking, audit logs, and MLflow traces.
4. Token consumption, context optimization, and prompt caching.
5. Request throughput, concurrency, queueing, and capacity planning.
6. Pay-per-token versus provisioned throughput economics.
7. Model routing, fallback strategies, and circuit breakers.
8. RAG retrieval and agent execution optimization.
9. Batch inference and workload separation.
10. Cost attribution, SQL dashboards, and operational alerts.
11. Quality-preserving optimization and controlled experiments.
12. Production incident diagnosis and certification exam reasoning.

# **Part I — First principles of GenAI optimization**

## **2. Why production optimization is a multi-objective problem**

Suppose Meridian Bank has three candidate configurations for its Enterprise Banking Knowledge Assistant.

| Metric                                   | Configuration A | Configuration B | Configuration C |
| ---------------------------------------- | --------------- | --------------- | --------------- |
| Answer correctness                       | 91%             | 96%             | 98%             |
| Groundedness                             | 90%             | 97%             | 98%             |
| p95 latency                              | 1.8 s           | 3.5 s           | 9.2 s           |
| Cost per request                         | $0.008          | $0.020          | $0.075          |
| Critical authorization failures observed | 0               | 0               | 0               |

These are fictional measurements.

Configuration C has the highest answer quality.

Configuration A has the lowest cost and latency.

Configuration B provides a stronger balance.

Which configuration should the bank deploy?

The answer depends on its business requirements.

Suppose Meridian requires:

- Correctness ≥ 95%.
- Groundedness ≥ 95%.
- p95 latency ≤ 5 seconds.
- Cost per request ≤ $0.03.
- No observed critical authorization failures in release testing.

Only Configuration B satisfies every listed constraint.

### **2.1 Formal optimization objective**

The engineering problem can be represented as:

\\[ \min\_{\theta} C(\theta) \\]

Subject to:

\\[ \begin{aligned} Q(\theta)&\geq Q\_{\min}\\\ G(\theta)&\geq G\_{\min}\\\ L\_{p95}(\theta)&\leq L\_{\max}\\\ T(\theta)&\geq T\_{\min}\\\ R\_{\text{security}}(\theta)&\leq R\_{\max} \end{aligned} \\]

Here, \\(\theta\\) represents the complete application configuration, including models, prompts, retrieval settings, tools, routing, and serving capacity.

**The goal is not the lowest possible cost. It is the lowest sustainable cost that satisfies the required quality, security, and operational constraints.**

## **3. Where the banking agent consumes resources**

End-to-end GenAI resource consumption

**Employee request**

Authentication and application compute

**Agent routing**

Classification and reasoning tokens

**Knowledge retrieval**

Query embeddings, AI Search, reranking

**Business tools**

Genie SQL compute, MCP and external APIs

**Context construction**

Session history, memory and evidence tokens

**Model inference**

Input tokens, output tokens and serving capacity

**Response validation**

Rules, citation checks and optional evaluation models

**Production operations**

Traces, storage, monitoring and background evaluation

An engineer who optimizes only the generation model may overlook the actual cost or performance bottleneck.

For example:

- Repeated Genie queries consume SQL and orchestration resources.
- Excessive retrieval increases model input tokens.
- Unbounded tool retries increase total request duration.
- Full-history prompts grow more expensive with every conversation turn.
- Evaluating every production response with a powerful judge can create a significant additional workload.

This lesson therefore treats optimization as an **end-to-end application responsibility**.

# **Part II — Unity Gateway architecture**

## **4. What is Unity Gateway?**

Unity Gateway is the Databricks control plane for governing access, security, cost, and usage across supported AI models, agents, and MCP services.

Earlier Databricks documentation and certification materials may refer to **AI Gateway** or **Mosaic AI Gateway**.

The current Unity Gateway architecture extends those governance capabilities.

As of November 22, 2026, its documented capabilities include model routing, usage tracking, inference tables, rate limiting, budgets, and supported service policies. Several advanced capabilities remain in Beta, and availability depends on the workspace and region. 

### **4.1 Where Unity Gateway fits**

Meridian — Governed model and tool access

Logical architecture for Gateway-managed services. Independently invoked services may not pass through this control plane.

## **5. Unity Gateway versus other Databricks components**

These services are complementary.

| Component             | Main responsibility                                            |
| --------------------- | -------------------------------------------------------------- |
| Unity Gateway         | Govern supported AI service access, traffic, usage, and policy |
| Unity Catalog         | Govern data, AI assets, connections, and privileges            |
| Model Serving         | Execute model inference                                        |
| Foundation Model APIs | Provide access to supported foundation models                  |
| Agent Runtime         | Host and execute custom agent applications                     |
| MLflow                | Trace, track, and evaluate application behavior                |
| AI Search             | Retrieve relevant indexed evidence                             |
| Databricks SQL        | Execute structured analytical queries                          |

A Gateway is not an LLM.

It does not replace the agent's reasoning or execute every aspect of its workflow.

Likewise, it does not eliminate the need for authorization inside the underlying banking service.

### **5.1 Why centralize model access?**

Without a central access boundary, Meridian might have several teams calling different models directly.

```mermaid
flowchart LR
    A["Fraud team"] --- D["Model provider A"]
    B["Compliance team"] --- E["Model provider B"]
    C["Operations team"] --- F["Model provider C"]
```

Each team may independently implement credentials, quotas, logging, and provider configuration.

A governed architecture can instead establish a common service layer:

```mermaid
flowchart LR
    A["Fraud assistant"] --> D["Unity Gateway"]
    B["Compliance assistant"] --> D
    C["Operations assistant"] --> D
    D --> E["Approved models"]
```

This helps centralize policy and usage management for supported traffic.

The benefit is not just integration simplicity. It is the ability to consistently observe and govern organizational AI consumption.

# **Part III — Rate limits, quotas, and budgets**

## **6. Three mechanisms that are easy to confuse**

| Mechanism     | Controls                           | Example                             |
| ------------- | ---------------------------------- | ----------------------------------- |
| Rate limit    | Consumption during a time interval | 600 model requests per minute       |
| Service quota | Available platform/model capacity  | Maximum supported token throughput  |
| Budget        | Accumulated financial consumption  | Daily or monthly spending threshold |

These concepts solve different problems.

A budget may prevent excessive spending over the month.

A rate limit can prevent one application from consuming all available capacity in a short burst.

A model quota defines the capacity available under the selected platform service.

## **7. Requests per minute and tokens per minute**

Unity Gateway supports configurable requests-per-minute limits and, for applicable model services, tokens-per-minute limits.

Service rate limits are separate from workspace-level model quotas. 

### **7.1 Why requests alone are insufficient**

Consider two applications.

| Application               | Requests/minute | Input tokens/request |
| ------------------------- | --------------- | -------------------- |
| A — Intent classification | 500             | 200                  |
| B — Long policy analysis  | 100             | 20,000               |

Application B sends fewer requests.

But its input-token consumption is:

\\[ 100\times20{,}000=2{,}000{,}000 \\]

Application A consumes:

\\[ 500\times200=100{,}000 \\]

Application B consumes twenty times as many input tokens despite issuing one-fifth as many requests.

Therefore, both request and token limits can be useful.

### **7.2 Banking rate-limit architecture**

Meridian might establish separate limits for different workloads.

| Workload                    | Illustrative requests/min | Illustrative token budget/min |
| --------------------------- | ------------------------- | ----------------------------- |
| Employee policy Q&A         | 600                       | 3,000,000                     |
| Complex compliance analysis | 100                       | 2,000,000                     |
| Development experiments     | 60                        | 300,000                       |
| Scheduled batch processing  | Separate capacity         | Workload-specific             |

These values are hypothetical policy settings, not official service quotas.

The goal is to prevent a development experiment or batch workload from degrading the employee-facing service.

## **8. Handling rate-limit responses**

An application may receive HTTP 429 when a capacity or rate limit is exceeded.

A safe application should investigate whether the constraint is:

- A Gateway service rate limit.
- A per-user rate limit.
- A workspace model quota.
- Provider-specific throttling.
- Excessive concurrency.
- Temporary service capacity pressure.

These require different remedies.

### **8.1 Bounded exponential backoff**

```python
import random
import time


def invoke_with_backoff(
    invoke,
    is_retryable,
    max_attempts=3,
    base_delay=0.25,
):
    for attempt in range(max_attempts):
        try:
            return invoke()
        except Exception as exc:
            if not is_retryable(exc) or attempt == max_attempts - 1:
                raise
            delay = base_delay * (2 ** attempt) + random.uniform(0, 0.1)
            time.sleep(delay)
```

This is application-level retry logic.

A production implementation should also respect `Retry-After` when provided, the remaining request deadline, operation idempotency, and the SDK's own retry behavior.

Do not accidentally implement retries in multiple nested layers without a shared budget.

### **8.2 Retry amplification**

Suppose every employee request triggers two model calls.

Under normal conditions, 100 employee requests create 200 model calls.

During an incident, each call might attempt execution three times.

The potential load becomes:

\\[ 100\times2\times3=600 \\]

Retries can triple the workload precisely when the service is struggling.

A better strategy combines bounded retries, admission control, circuit breaking, and safe degradation.

## **9. Unity Gateway budgets**

Budgets provide financial consumption controls beyond short-term request limits.

The November 12, 2026 Unity Gateway release added daily per-user thresholds alongside monthly thresholds, with supported alert, webhook, and block-usage actions. Daily thresholds reset at 00:00 UTC. 

For Meridian in Singapore, that daily boundary corresponds to 08:00 Singapore time.

This is worth noting because the bank's business reporting day may not align with the platform's UTC budget reset.

### **9.1 Budget architecture**

Meridian can define budgets around:

- Business unit
- Employee usage
- Application
- Development versus production
- Scheduled workloads
- Governed AI services

Actual supported scopes must be configured according to the relevant Databricks budget capabilities.

### **9.2 Budget versus capacity**

Suppose an application has not exceeded its monthly budget.

It can still experience throttling if too many requests arrive at once.

Conversely, a low-volume expensive analytical workload might remain below its rate limits but exceed its financial budget.

**Certification principle:** Diagnose the specific constraint before choosing a control.

# **Part IV — Model routing, fallbacks, and service policies**

## **10. Model service routing**

Unity Gateway model services can route requests across multiple model destinations behind one governed service interface.

Databricks supports traffic splitting, fallbacks, and session affinity for applicable model services. 

### **10.1 Traffic splitting**

Suppose Meridian wants to introduce Generation Model B while retaining Model A as its production baseline.

Controlled model rollout simulator

Candidate traffic allocation

10%

Daily model requests

10,000

Baseline Model A

# **9,000**

Expected requests/day

Candidate Model B

# **1,000**

Expected requests/day

Illustrative traffic allocation. Actual request distribution can vary, particularly when session affinity is enabled.

A controlled rollout enables the bank to compare the models under real workload conditions.

However, traffic splitting does not by itself establish that the experiment is statistically valid.

Engineers must consider comparable user populations, query categories, session consistency, evaluation coverage, and sample size.

### **10.2 Fallback routing**

Fallbacks improve resilience when the primary model cannot serve a request under supported failure conditions.

```mermaid
flowchart TD
    A["Agent request"] --> B["Unity Gateway model service"]
    B --> C["Primary model"]
    C -->|Success| D["Return response"]
    C -->|Eligible failure| E["Approved fallback model"]
    E --> F["Return validated response"]
```

A fallback model must be evaluated before production use.

For Meridian, the fallback must satisfy relevant requirements such as:

- Appropriate data-processing terms.
- Supported tool-call interfaces.
- Sufficient context capacity.
- Required output schemas.
- Banking correctness and groundedness.
- Applicable safety policies.

A model that is available but cannot safely perform the task is not a valid fallback.

### **10.3 Session affinity**

Session affinity helps related model requests remain on the same configured destination.

This can improve consistency across a sequence of interactions.

It does not guarantee identical outputs, and it does not provide conversation memory by itself.

The application still needs appropriate session-state management.

## **11. Traffic splitting versus intelligent model selection**

These are different techniques.

| Technique                       | Decision mechanism                     | Main purpose                         |
| ------------------------------- | -------------------------------------- | ------------------------------------ |
| Traffic splitting               | Configured distribution weights        | Canary rollout and load distribution |
| Fallback                        | Eligible backend failure               | Availability                         |
| Session affinity                | Session identity                       | Destination consistency              |
| Application-level model routing | Task type, complexity, and risk        | Quality/cost optimization            |
| Unity Gateway Smart Routing     | Supported managed coding-agent routing | Coding workload optimization         |

An important current product distinction: Unity Gateway's documented **Smart Routing** capability is specifically associated with supported coding-agent workflows. It should not be assumed to automatically classify and route every arbitrary banking RAG request. 

For our custom banking agent, task-based model selection can be implemented explicitly in the application.

### **11.1 Risk-aware model routing**

```python
def choose_model(intent: str, risk_level: str) -> str:
    if risk_level == "high":
        return "approved-reasoning-model"
    if intent == "classification":
        return "approved-fast-model"
    if intent == "policy_question":
        return "approved-standard-model"
    return "approved-reasoning-model"
```

This is illustrative application code, not a Databricks built-in router.

In production, the inputs must be derived from validated application policy and appropriately tested classifiers.

The model cannot simply label a high-risk request as low-risk to bypass required controls.

### **11.2 Model routing failure**

An employee asks:

> "Compare three conflicting cross-border transfer policies and determine which approval process applies."

A low-cost classification model may be unsuitable for this task.

If the router selects it simply because the question contains familiar keywords, answer quality could deteriorate.

Therefore, routing itself requires evaluation.

Useful metrics include:

- Routing accuracy
- Critical-case misrouting rate
- Fallback rate
- Accuracy by model destination
- Cost per successful task
- Latency by route

## **12. Unity Gateway service policies and guardrails**

Service policies provide controls for supported model and MCP services.

Examples include sensitive-data detection, unsafe-content restrictions, and appropriate policy-driven handling of requests and responses.

These controls complement application-level authorization and validation.

### **12.1 Defense at different boundaries**

| Boundary                   | Example control                                         |
| -------------------------- | ------------------------------------------------------- |
| Ingestion                  | Quarantine unapproved documents                         |
| Retrieval                  | Enforce authorized evidence scope                       |
| Gateway input              | Detect sensitive or disallowed model input              |
| Model output               | Apply applicable response policy                        |
| Tool execution             | Authorize the actual business operation                 |
| Final application response | Validate citations, disclosure and business correctness |

A model gateway cannot independently determine every banking business entitlement.

For example, detecting an account number in a response is different from determining whether a particular employee may access that account.

### **12.2 Streaming versus buffered guardrails**

The November 18, 2026 release notes describe incremental streaming evaluation for supported output service policies, with full-response evaluation also available. Text already delivered to a client cannot subsequently be recalled. 

This creates a meaningful trade-off.

**Streaming evaluation**

Evaluate and release portions incrementally.

Improved responsiveness, but previously released content cannot be withdrawn.

**Full-response evaluation**

Buffer the response before releasing it.

Additional waiting time, but allows evaluation of the complete output.

For high-risk banking responses, full-response validation may be preferable when the business requires complete evidence and disclosure checks before any text reaches the employee.

# **Part V — Observability and usage tracking**

## **13. Four different sources of production evidence**

| Source                | What it measures                                  | Main use                              |
| --------------------- | ------------------------------------------------- | ------------------------------------- |
| Gateway usage table   | AI service consumption and request metadata       | Cost attribution and traffic analysis |
| Inference tables      | Logged request and response payloads              | Debugging and offline evaluation      |
| MLflow traces         | Application execution and intermediate operations | Agent root cause analysis             |
| Billing system tables | Billable resource consumption                     | Financial reporting                   |

Engineers should not confuse these records.

A model request can consume resources without completing a business task.

An application trace can reveal why the request failed.

A billing record can show that the resource was consumed.

Each describes a different perspective of the same system.

## **14. Current versus legacy usage tables**

Databricks currently provides the Unity Gateway usage table:

```text
system.ai_gateway.usage
```

For earlier Model Serving endpoint governance workflows, certification material may refer to:

```text
system.serving.endpoint_usage

system.serving.served_entities
```

The legacy tables remain relevant for their supported endpoint configurations.

They are not interchangeable with the newer Gateway usage table. 

### **14.1 Current Unity Gateway usage tracking**

The Gateway usage table captures supported service invocations, including information about callers, services, model-token consumption, response status, and latency.

Databricks documents typical availability of usage records within approximately one hour. Usage tracking is a billed Gateway feature. 

Consequently, it is useful for historical operational analysis, but should not be the only signal used for immediate outage detection.

### **14.2 Querying the usage table**

```sql
SELECT
    service_name,
    COUNT(*) AS request_count,
    SUM(total_tokens) AS total_tokens
FROM system.ai_gateway.usage
GROUP BY service_name
ORDER BY total_tokens DESC;
```

This queries consumption by AI service.

It assumes that the required system table and permissions are available.

### **14.3 Discovering available fields**

Before creating a production dashboard, inspect the actual schema:

```sql
DESCRIBE TABLE system.ai_gateway.usage;
```

This is particularly important for nested token details, invocation metadata, and features that may be introduced through staged releases.

Avoid copying a query from an older AI Gateway tutorial without confirming the target table schema.

## **15. Request tagging and attribution**

Meridian operates multiple applications through shared AI services.

Without attribution, it might know that the organization's token usage increased but not know which application caused the increase.

Unity Gateway supports request-level tags through the HTTP header:

```text
Databricks-Ai-Gateway-Request-Tags
```

The values can be used to associate supported requests with projects, environments, teams, or other approved identifiers. 

### **15.1 Python request-tag example**

```python
import json

request_tags = {
    "project": "meridian-banking-assistant",
    "environment": "production",
    "component": "policy_generation",
    "release": "2.3.0"
}
headers = {
    "Databricks-Ai-Gateway-Request-Tags": json.dumps(request_tags)
}
```

Pass these headers through the supported model SDK or REST client.

Tags should not contain raw customer account numbers, credentials, or unnecessarily identifying information.

### **15.2 SQL attribution report**

```sql
SELECT
    request_tags['project'] AS project,
    request_tags['component'] AS component,
    COUNT(*) AS request_count,
    SUM(total_tokens) AS consumed_tokens,
    AVG(total_tokens) AS mean_tokens_per_call
FROM system.ai_gateway.usage
WHERE request_tags['project'] = 'meridian-banking-assistant'
GROUP BY
    request_tags['project'],
    request_tags['component']
ORDER BY consumed_tokens DESC;
```

The resulting report might reveal that policy generation consumes most tokens, while intent classification generates the highest request count.

Those observations require different optimization strategies.

## **16. Inference tables**

Inference tables record supported model-service requests and responses in Unity Catalog Delta tables.

They can support:

- Reviewing failed model interactions.
- Building production-derived evaluation cases.
- Detecting abnormal outputs.
- Comparing prompt revisions.
- Investigating response quality.

Databricks documents inference logging as a billed Gateway feature. 

### **16.1 Why inference tables are sensitive**

The banking agent may send retrieved policy content and operational information to a model.

If payload logging is enabled, the corresponding inference records can contain sensitive application context.

Therefore, Meridian should establish appropriate:

- Table permissions
- Retention periods
- Payload minimization
- Sensitive-data restrictions
- Approved evaluation sampling
- Incident-access controls

A log created for debugging must not become a new unrestricted source of confidential banking data.

### **16.2 Inference records versus agent traces**

Suppose an inference table records:

```text
Question: What is the current approval threshold?
Response: SGD 75,000.
```

The record may establish what was sent to and returned from the model.

But it may not establish:

- Which documents were filtered out.
- Whether search returned an obsolete policy.
- Which employee entitlement was checked.
- Whether the agent received conflicting evidence.
- Whether a tool invocation failed before generation.

MLflow application traces help investigate those intermediate operations.

## **17. Monitoring architecture**

Unified banking observability

**MLflow traces**

Execution path and semantic quality

**Inference tables**

Model request/response evidence

**Gateway usage**

Tokens, calls, service performance

**Billing usage**

Resource consumption and financial cost

**Governed analytical reporting**

SQL dashboards · SLO reports · alerts · incident investigation

The bank should correlate these signals using appropriate request, application, release, model-service, and trace identifiers where available.

Do not assume that all tables share one native join key. Explicit correlation metadata may need to be recorded by the application.

# **Part VI — Token optimization and prompt caching**

## **18. Understanding token consumption**

Every model invocation may include several categories of information.

For Meridian's policy assistant:

| Context component    | Example tokens |
| -------------------- | -------------- |
| System instructions  | 1,200          |
| Tool schemas         | 1,500          |
| Conversation history | 3,000          |
| Long-term memory     | 500            |
| Retrieved documents  | 6,000          |
| Employee question    | 150            |
| **Total input**      | **12,350**     |
| Generated output     | 800            |

A large portion of the input is not the employee's actual question.

It is application-supplied context.

This means application architecture, not just model choice, determines token usage.

### **18.1 Sources of unnecessary tokens**

Common causes include:

- Sending every available tool schema.
- Replaying the entire conversation.
- Loading irrelevant long-term memories.
- Retrieving too many document chunks.
- Including duplicate passages.
- Repeating policy instructions across prompts.
- Passing complete tool responses when only a few fields are needed.
- Performing redundant model calls.

Each source should be investigated independently.

## **19. Token-aware context construction**

A well-designed context builder selects the information required for the current task.

```text
Stable instructions
+ Relevant tool schemas
+ Task-relevant session context
+ Current authorized evidence
+ Employee question
```

The application should avoid loading unrelated context merely because it is available.

### **19.1 Selective tool exposure**

Suppose the banking assistant has 30 approved tools.

A general policy question may need only one search tool.

A case-status request may need one operational tool.

Loading all 30 tool definitions into the model context:

- Increases token consumption.
- Makes tool selection more difficult.
- Expands the model-visible action surface.
- Can increase unnecessary invocation attempts.

A routing step can expose the appropriate authorized subset.

### **19.2 Evidence deduplication**

A simplified deduplication function:

```python
import hashlib


def deduplicate_passages(passages: list[dict]) -> list[dict]:
    seen = set()
    selected = []
    for passage in passages:
        normalized = " ".join(passage["text"].split())
        digest = hashlib.sha256(normalized.encode("utf-8")).hexdigest()
        if digest not in seen:
            seen.add(digest)
            selected.append(passage)
    return selected
```

This detects identical normalized text.

A production implementation may need to preserve multiple source references for identical passages and account for near-duplicates.

Never discard distinct applicability or provenance information simply because two passages contain the same words.

## **20. Prompt caching**

Prompt caching is an inference optimization that can reuse computation associated with previously processed prompt content.

When supported by the provider and model, it can reduce the cost and latency associated with repeated input tokens.

The mechanism is different from storing conversations in Agent Memory.

### **20.1 Prefix-based reuse**

Many caching implementations benefit from stable shared prompt prefixes.

Consider two designs.

Prompt layout and cache reuse

**Less cache-friendly layout**

Request A

Variable

Stable

Evidence

Request B

Variable

Stable

Evidence

**More cache-friendly layout**

Request A

Stable prefix

Variable

Evidence

Request B

Stable prefix

Variable

Evidence

Conceptual prefix caching behavior. Actual matching, minimum token lengths, scope, expiration, and pricing depend on the model and provider.

A stable prefix could contain:

- Versioned system instructions.
- Stable business response rules.
- Canonically ordered tool definitions.
- Fixed output schemas.

The variable suffix could contain:

- The current employee question.
- Authorized conversation context.
- Current retrieval evidence.
- Tool results.

This arrangement must preserve required instruction precedence and application semantics.

### **20.2 Prompt caching versus other caches**

| Cache type                 | What is reused               | Primary risk                                     |
| -------------------------- | ---------------------------- | ------------------------------------------------ |
| Provider prompt cache      | Inference computation        | Provider-specific retention and cache conditions |
| Application response cache | Previously generated answer  | Stale or unauthorized answer reuse               |
| Retrieval cache            | Search results               | Stale policies and authorization changes         |
| Embedding cache            | Previously generated vectors | Model-version incompatibility                    |
| Prompt Registry cache      | Loaded prompt template       | Delayed alias updates                            |

The distinction is essential.

A provider prompt cache generally does not mean that the application is retrieving a previously generated final answer.

A response cache does exactly that.

Therefore, response caching has particularly important correctness and authorization implications.

### **20.3 Measuring prompt caching**

The current Unity Gateway usage schema includes supported provider-reported token details associated with prompt-cache creation and other token categories. 

The team should inspect which fields are populated for its model provider.

A useful application-level metric is:

\\[ \text{Cache hit ratio} = \frac{\text{Cached input tokens}} {\text{Total input tokens}} \\]

The definition should account for provider-specific usage reporting.

It should not be assumed that every provider reports or bills cached tokens identically.

### **20.4 Prompt caching does not excuse unnecessary context**

Sending 30,000 irrelevant tokens can still reduce answer quality even when some of them are cached.

Caching reduces repeated computation under supported conditions.

It does not make irrelevant information useful.

The correct order is:

```mermaid
flowchart TD
    A["Remove unnecessary context"] --> B["Stabilize reusable prompt content"]
    B --> C["Enable or exploit supported caching"]
    C --> D["Measure cost, latency, and answer quality"]
```

## **21. Token-cost simulator**

The following calculator demonstrates the potential economic effect of context reduction and cached input pricing.

All prices are hypothetical USD amounts, not current Databricks or provider price quotations.

**Monthly inference cost optimization**

Monthly model calls

Input price / 1M tokens ($)

Output price / 1M tokens ($)

Input tokens per call

12,000

Output tokens per call

800

Input context reduction

30%

Cached share of remaining input

50%

Hypothetical cached-token discount

75%

Baseline monthly inference

## **$3,040.00**

Optimized monthly inference

## **$1,690.00**

Estimated monthly savings

# **$1,350.00**

Inference cost reduction

# **44.4%**

Excludes cache-write premiums, retrieval, tools, infrastructure, retries, taxes, and evaluation costs. Assumes unchanged output length and task volume.

At the default settings, estimated monthly inference cost falls from **$3,040 to $1,690**, a reduction of approximately 44.4%.

The experiment is economically promising, but the optimized configuration still needs to pass the original banking evaluation gates.

# **Part VII — Throughput, concurrency, and latency**

## **22. Latency is not throughput**

| Metric      | Meaning                                        |
| ----------- | ---------------------------------------------- |
| Latency     | Time required to complete one request          |
| Throughput  | Requests or tokens processed per unit of time  |
| Concurrency | Number of requests simultaneously in progress  |
| Queue time  | Time waiting for available processing capacity |
| TTFT        | Time to first generated token                  |
| TPOT        | Time per output token during generation        |

A model service can achieve high throughput while individual requests experience unacceptable latency.

Likewise, a single request may be fast in an unloaded environment while the service performs poorly under concurrency.

### **22.1 LLM prefill and decoding**

Model inference can be understood approximately as two stages.

**Prefill:** Process the input context and prepare the model's internal state.

**Decoding:** Generate output tokens successively.

Long input prompts increase prefill workload.

Long generated responses increase decoding workload.

Prompt caching can reduce some prefill work under supported conditions, but does not eliminate the generation work required for new output tokens.

The optimization strategy therefore depends on whether the bottleneck is input processing, output generation, queueing, or another application component.

## **23. Understanding latency percentiles**

Suppose the bank reports an average latency of 2.4 seconds.

That number may hide a significant tail of slow requests.

0 s4 s8 s12 s16 sp10p25p50p75p90p95p99

Fictional latency distribution.

Here, the median response is relatively fast.

But approximately 5% of requests exceed the p95 value of 5.5 seconds.

The bank should investigate:

- Queueing delays
- Long context requests
- Slow tool calls
- Model fallback behavior
- Cold starts where applicable
- Rate-limit retries
- Long generated answers

Averages are insufficient for tail-sensitive production requirements.

## **24. Little's Law and capacity planning**

For a stable system, Little's Law relates average concurrency, throughput, and elapsed time:

\\[ L=\lambda W \\]

where:

- \\(L\\): Average number of requests in progress
- \\(\lambda\\): Average arrival rate
- \\(W\\): Average time in the system

If Meridian receives 15 requests per second and each takes an average of four seconds:

\\[ L=15\times4=60 \\]

Approximately 60 requests are in flight on average.

This does not mean 60 workers or 60 GPUs are necessarily required.

The correct infrastructure depends on how requests share compute, wait on external tools, and interact with serving systems.

### **24.1 Token throughput**

Suppose each user request produces two model calls, each requiring:

- 4,000 input tokens
- 600 output tokens

At 15 user requests per second:

\\[ QPS\_{\text{models}}=15\times2=30 \\]

\\[ ITPM=30\times4{,}000\times60 \\]

\\[ ITPM=7{,}200{,}000 \\]

\\[ OTPM=30\times600\times60 =1{,}080{,}000 \\]

The model portfolio must accommodate the resulting workload, distributed across the actual model destinations.

This is why reducing unnecessary model calls can be as valuable as changing the model itself.

### **24.2 Queueing under high utilization**

As a service approaches its sustainable capacity, queueing delays can rise disproportionately.

A simple illustrative M/M/1 queue has mean time in system:

\\[ W=\frac{1}{\mu-\lambda} \\]

where \\(\mu\\) is the service rate and \\(\lambda\\) is the arrival rate.

This is a simplified theoretical model, not a representation of Databricks serving internals.

0×6×12×18×24×20%40%60%75%85%90%95%

The important engineering insight is that running every component at maximum utilization can undermine latency and reliability.

Production capacity planning needs appropriate headroom for bursts and failures.

# **Part VIII — Serving economics and workload separation**

## **25. Pay-per-token versus provisioned throughput economics**

In Lesson 4.11, we studied the serving options. Here, we compare their economic behavior.

A simplified pay-per-token cost model is:

\\[ C\_{\text{PPT}}= N\left( \frac{T\_{\text{in}}P\_{\text{in}}+ T\_{\text{out}}P\_{\text{out}}}{10^6} \right) \\]

A simplified provisioned-capacity model is:

\\[ C\_{\text{PT}}=H\times P\_{\text{hour}} \\]

where \\(H\\) is the billed capacity duration.

Actual Databricks billing can include different SKUs, service tiers, capacity commitments, fallback charges, and provider-specific billing rules.

### **25.1 Break-even analysis**

Suppose the following hypothetical costs:

- Pay-per-token: $0.02 per completed inference.
- Provisioned capacity: $100 per operating day.
- Provisioned capacity is sufficient for the evaluated workload.

The theoretical break-even point is:

\\[ N=\frac{100}{0.02}=5{,}000 \\]

At more than 5,000 daily calls, provisioned capacity becomes cheaper under these simplified assumptions.

Pay-per-tokenProvisioned capacity

$0$70$140$210$28002,5005,0007,50010,00012,500

The example assumes a fixed daily provisioned cost and sufficient capacity throughout the illustrated range.

In reality, crossing a capacity boundary may require additional provisioned resources, creating a stepwise cost curve.

### **25.2 When pay-per-token is attractive**

Pay-per-token is often a reasonable starting point when:

- Demand is uncertain.
- The application is still experimental.
- Traffic is sporadic.
- The team wants to avoid idle provisioned capacity.
- Supported quotas and latency meet requirements.

### **25.3 When provisioned throughput is attractive**

Provisioned throughput deserves consideration when:

- Demand is sustained.
- The application is business-critical.
- Predictable capacity is important.
- The existing service experiences capacity pressure.
- Utilization is high enough to justify the cost.

Neither serving approach is automatically better.

The decision requires actual workload and pricing evidence.

## **26. Separate interactive, batch, and evaluation workloads**

Meridian has three major AI consumption categories.

**Interactive**

Employee requests, low latency, priority access

**Batch**

Document processing, classification and enrichment

**Evaluation**

Offline benchmarks and production scoring

If all three workloads compete for the same capacity, an overnight indexing job or large evaluation run could degrade the employee-facing application.

A better architecture isolates them where appropriate through separate service configurations, rate limits, budgets, scheduling, and capacity allocations.

### **26.1 Batch inference example**

A scheduled job classifies synthetic dispute descriptions.

```sql
SELECT
    case_id,
    ai_query(
        'system.ai.gpt-oss-20b',
        CONCAT(
            'Classify as CARD, TRANSFER, or OTHER: ',
            description
        )
    ) AS dispute_category
FROM meridian_dev.disputes.synthetic_cases;
```

This example assumes model availability and compatible Databricks AI Functions compute.

A batch workload should be optimized for completion throughput and cost rather than conversational latency.

### **26.2 Evaluation workloads**

Production evaluations can require additional LLM calls.

Suppose the bank receives 100,000 employee requests each month.

Each evaluation uses two judge-model calls.

Evaluating every response would create:

\\[ 100{,}000\times2=200{,}000 \\]

additional judge calls.

A 10% sample would create approximately 20,000 judge calls.

That can significantly reduce evaluation cost.

However, critical events, rare risk categories, or security-related cases may require separate targeted coverage rather than uniform sampling.

Deterministic runtime authorization must always be enforced; it must never be sampled.

# **Part IX — Optimizing retrieval and agent execution**

## **27. RAG optimization**

RAG performance is heavily influenced by the quantity and quality of retrieved evidence.

### **27.1 Top-K trade-offs**

Suppose the bank measures the following fictional results.

| Final context K | Groundedness | Correctness | Mean input tokens | p95 latency |
| --------------- | ------------ | ----------- | ----------------- | ----------- |
| 3               | 92%          | 91%         | 4,500             | 2.7 s       |
| 5               | 97%          | 96%         | 6,500             | 3.5 s       |
| 10              | 97%          | 96%         | 10,500            | 4.8 s       |
| 20              | 95%          | 94%         | 18,500            | 7.1 s       |

CorrectnessGroundedness

85%88.75%92.5%96.25%100%351020

In this example, returning more context beyond five chunks does not improve quality.

The larger context increases cost and latency, and eventually introduces enough irrelevant information to reduce quality.

This is why retrieval effectiveness matters more than retrieving the maximum available number of chunks.

### **27.2 Candidate retrieval versus final context**

These are distinct settings.

```mermaid
flowchart TD
    A["Retrieve 30 candidate passages"] --> B["Rerank candidates"]
    B --> C["Select 5 most useful passages"]
    C --> D["Construct generation prompt"]
```

Increasing candidate retrieval depth can improve the evidence available to the reranker.

It does not require including every candidate in the final LLM context.

### **27.3 Adaptive retrieval**

Different questions need different amounts of evidence.

| Question type                 | Potential strategy                                         |
| ----------------------------- | ---------------------------------------------------------- |
| Exact policy identifier       | Keyword/hybrid lookup                                      |
| Simple policy question        | Small evidence set                                         |
| Ambiguous procedural question | Hybrid retrieval and reranking                             |
| Complex policy comparison     | Larger controlled evidence set                             |
| Live case status              | Authorized operational tool rather than document retrieval |
| Numerical aggregation         | Genie or governed SQL                                      |

An adaptive strategy can reduce unnecessary retrieval cost while maintaining quality.

The strategy itself must be evaluated for routing and evidence sufficiency.

## **28. Agent loop optimization**

A poorly constrained agent can repeatedly call tools without making meaningful progress.

For example:

```mermaid
flowchart TD
    A["Search policy"] --> B["Search same policy again"]
    B --> C["Ask Genie for unrelated metric"]
    C --> D["Search policy a third time"]
    D --> E["Generate answer"]
```

The unnecessary operations increase latency, cost, and failure probability.

### **28.1 Execution budgets**

A production agent can enforce an application-owned budget.

```python
from dataclasses import dataclass
import time


@dataclass
class ExecutionBudget:
    max_tool_calls: int = 5
    max_model_calls: int = 4
    timeout_seconds: float = 15.0
    tool_calls: int = 0
    model_calls: int = 0
    started_at: float = 0.0

    def start(self):
        self.started_at = time.monotonic()

    def check_deadline(self):
        elapsed = time.monotonic() - self.started_at
        if elapsed >= self.timeout_seconds:
            raise TimeoutError("Execution budget exceeded")

    def consume_tool_call(self):
        self.check_deadline()
        if self.tool_calls >= self.max_tool_calls:
            raise RuntimeError("Tool-call budget exceeded")
        self.tool_calls += 1

    def consume_model_call(self):
        self.check_deadline()
        if self.model_calls >= self.max_model_calls:
            raise RuntimeError("Model-call budget exceeded")
        self.model_calls += 1
```

This illustrates a local execution-budget mechanism.

In production, the application additionally needs enforceable per-operation timeouts, concurrency-safe accounting, and durable budget state when execution can recover across workers.

When a budget is exceeded, the agent should not invent a result. It should return a safe partial response, request clarification, or escalate as appropriate.

### **28.2 Deterministic operations versus LLM operations**

Do not use a reasoning model for tasks that can be reliably performed by ordinary code.

| Task                                     | Preferred mechanism           |
| ---------------------------------------- | ----------------------------- |
| Compare SGD 75,000 against SGD 50,000    | Deterministic computation     |
| Validate a JSON schema                   | Schema validator              |
| Check employee entitlement               | Authorization service         |
| Validate required citation identifiers   | Deterministic lookup          |
| Interpret complex policy wording         | Appropriate LLM with evidence |
| Synthesize findings from several sources | Evaluated generation model    |

Replacing unnecessary model reasoning with deterministic logic improves predictability and usually reduces cost.

## **29. Sequential and parallel execution**

Consider two independent operations:

- Policy retrieval: 1.2 seconds
- Authorized case lookup: 2.8 seconds

Sequential execution:

\\[ L\_{\text{sequential}}=1.2+2.8=4.0s \\]

Ideal parallel critical path:

\\[ L\_{\text{parallel}}=\max(1.2,2.8)=2.8s \\]

Sequential execution

Search

Case lookup

4.0 seconds

Parallel execution

Search

Case lookup

2.8 seconds, excluding coordination overhead

But parallel execution is appropriate only when operations are independent and safe to execute concurrently.

If Genie needs the threshold extracted by policy retrieval, that dependency requires sequential execution.

# **Part X — Financial reporting and SQL dashboards**

## **30. Databricks billing system tables**

The primary billable usage table is:

```text
system.billing.usage
```

Historical SKU pricing is available through:

```text
system.billing.list_prices
```

The usage table records resource consumption and attribution metadata. The pricing table allows estimates using relevant historical list prices. 

### **30.1 Usage is not the same as monetary cost**

A record might contain a quantity measured in DBUs or another defined billing unit.

Different SKUs can have different prices.

Therefore:

\\[ \text{Usage quantity}\neq\text{Monetary cost} \\]

The correct estimation combines usage quantity with a compatible price and effective pricing period.

### **30.2 Product-level usage**

```sql
SELECT
    usage_date,
    billing_origin_product,
    usage_unit,
    SUM(usage_quantity) AS total_usage
FROM system.billing.usage
WHERE usage_date >= current_date() - INTERVAL 30 DAYS
GROUP BY
    usage_date,
    billing_origin_product,
    usage_unit
ORDER BY
    usage_date DESC,
    billing_origin_product;
```

Grouping by usage unit prevents incorrectly combining incompatible units into one quantity.

### **30.3 Estimated model-serving and search cost**

```sql
SELECT
    u.usage_date,
    u.billing_origin_product,
    p.currency_code,
    SUM(u.usage_quantity * p.pricing.effective_list.default) AS estimated_list_cost
FROM system.billing.usage AS u
JOIN system.billing.list_prices AS p
  ON u.sku_name = p.sku_name
 AND u.cloud = p.cloud
 AND u.usage_unit = p.usage_unit
 AND u.usage_end_time >= p.price_start_time
 AND (p.price_end_time IS NULL OR u.usage_end_time < p.price_end_time)
WHERE u.usage_date >= current_date() - INTERVAL 30 DAYS
  AND u.billing_origin_product IN ('MODEL_SERVING', 'VECTOR_SEARCH')
GROUP BY
    u.usage_date,
    u.billing_origin_product,
    p.currency_code
ORDER BY u.usage_date DESC;
```

This is an adaptation of Databricks' documented usage-price join pattern. It estimates selected product costs using historical list pricing, not necessarily the actual contracted invoice amount or the complete application's cost. 

### **30.4 Cost allocation through resource tags**

The bank can attach appropriate supported resource tags such as:

```yaml
project: meridian-banking-assistant
department: fraud-operations
environment: production
cost_center: banking-ai
```

Resource tags can support attribution through billing records.

Request-level Gateway tags provide finer-grained model-call attribution.

The two types of tags serve different purposes and may need explicit mapping.

## **31. Cost per successful task**

Cost per model call is not the strongest economic metric for an agent application.

Suppose two models produce the following fictional outcomes.

| Metric                     | Model A | Model B |
| -------------------------- | ------- | ------- |
| Total application requests | 10,000  | 10,000  |
| Successful compliant tasks | 8,000   | 9,800   |
| Total attributed cost      | $200    | $230    |
| Cost per request           | $0.020  | $0.023  |
| Cost per successful task   | $0.025  | $0.0235 |

Model B costs more per request.

But it delivers more successful tasks, making its cost per successful task lower.

The application should measure:

\\[ C\_{\text{successful}}= \frac{\text{Total attributed application cost}} {\text{Successful policy-compliant tasks}} \\]

A successful task should be defined according to business requirements, not merely an HTTP 200 response.

## **32. Production operations dashboard**

## **Meridian AI Operations**

Fictional monthly production snapshot

Latency review

Completed requests

# **98,420**

Application executions

Model tokens

# **1.42B**

Input and output

Attributed cost

# **$2,460**

Illustrative total

Cost/compliant task

# **$0.026**

Business efficiency

p95 latency

# **5.3 s**

Target ≤ 5.0 s

Groundedness

# **97.2%**

Sampled quality

429 rate

# **1.8%**

Capacity pressure

Fallback rate

# **3.2%**

Destination failures

**Attributed monthly costs**

Model inference

$1,690

AI Search

$260

Genie / SQL

$190

Agent runtime and state

$180

Evaluation and observability

$140

**Daily p95 latency trend**

ObservedSLO target

0 s2 s4 s6 s8 sMonTueWedThuFriSatSun

All figures are synthetic. Model-service consumption, billing attribution, completed-task counts, and sampled quality would need to be correlated in a real dashboard.

This dashboard provides several signals simultaneously.

Groundedness appears healthy, while latency and throttling require investigation.

The team should not respond to every production problem by immediately changing the model or rebuilding the retrieval index.

# **Part XI — Quality-preserving optimization**

## **33. Optimization experiments**

Every material optimization can introduce regressions.

Suppose Meridian plans six changes.

| Experiment | Change                                  | Expected benefit       | Potential regression               |
| ---------- | --------------------------------------- | ---------------------- | ---------------------------------- |
| E1         | Reduce final evidence K from 10 to 5    | Lower context cost     | Missing critical evidence          |
| E2         | Compress conversation history           | Lower token usage      | Lost context                       |
| E3         | Route classification to a smaller model | Lower cost and latency | Incorrect routing                  |
| E4         | Parallelize independent tools           | Lower elapsed time     | Concurrency pressure               |
| E5         | Use stable prompt prefixes              | Better cache reuse     | Incorrect instruction organization |
| E6         | Reduce judge sampling                   | Lower evaluation cost  | Missed quality deterioration       |

Each experiment should be evaluated using consistent datasets, model configurations, and measurement procedures.

### **33.1 Baseline versus optimized release**

Fictional controlled optimization results

| Metric                   | Baseline   | Optimized  |
| ------------------------ | ---------- | ---------- |
| Correctness              | 96.0%      | 96.2%      |
| Groundedness             | 97.0%      | 97.1%      |
| Citation support         | 97.0%      | 97.0%      |
| Mean input tokens        | 12,000     | 8,400      |
| p95 latency              | 5.8 s      | 3.9 s      |
| Cost/request             | $0.0304    | $0.0169    |
| Critical safety failures | 0 observed | 0 observed |

# **30%**

Fewer input tokens

# **32.8%**

Lower p95 latency

# **44.4%**

Lower inference cost

Synthetic results, not actual benchmark evidence. Small quality differences may not be statistically meaningful.

The optimized candidate looks promising.

However, its evaluation must also inspect critical cases, paired disagreements, confidence intervals, and production-representative load.

## **34. Implementing an optimization release gate**

A candidate must satisfy the bank's hard requirements before cost savings are considered sufficient.

```python
import math


def qualify_candidate(
    baseline: dict,
    candidate: dict,
) -> list[str]:
    failures = []
    minimums = {
        "correctness": 0.95,
        "groundedness": 0.95,
        "citation_support": 0.96,
    }
    for metric, minimum in minimums.items():
        value = candidate.get(metric)
        if (
            value is None
            or not math.isfinite(value)
            or not minimum <= value <= 1
        ):
            failures.append(f"Quality gate failed: {metric}")
        previous = baseline.get(metric)
        if (
            value is not None
            and previous is not None
            and previous - value > 0.01
        ):
            failures.append(
                f"Regression gate failed: {metric} regressed by {previous - value:.3f}"
            )
    return failures
```

This is application-owned release policy logic, not a Databricks built-in API.

A production pipeline should also validate the dataset revision, sample size, confidence intervals, evaluation coverage, and approved workload assumptions.

# **Part XII — Production incident diagnosis**

## **35. Scenario A: Token consumption increases sharply**

Meridian observes a 70% increase in model token usage.

The number of employee requests remains approximately unchanged.

### **Investigation**

Inspect:

- Mean input and output tokens per call.
- Number of model calls per user request.
- Prompt and tool-schema versions.
- Session-history growth.
- Retrieval depth.
- Retry and fallback frequency.

### **Fictional root cause**

A new agent release accidentally includes the complete customer-case history in every prompt.

### **Corrective action**

Restore task-specific context selection, apply data minimization, and evaluate the corrected release.

Increasing provisioned capacity might conceal the performance symptom without addressing cost or privacy risks.

## **36. Scenario B: HTTP 429 responses increase**

The model service begins returning throttling responses during morning reporting periods.

### **Investigation**

Determine whether requests exceed:

- Gateway service rate limits.
- Per-user limits.
- Workspace quotas.
- Model-provider capacity.
- Allocated serving capacity.

Inspect whether retry amplification is worsening demand.

### **Corrective action**

Depending on the identified constraint:

- Apply admission control.
- Reduce unnecessary model calls.
- Separate batch traffic.
- Respect retry hints and deadlines.
- Evaluate appropriate additional capacity.
- Introduce approved fallbacks.

Changing the embedding model is not an appropriate response unless retrieval-related inference load is actually contributing to the incident.

## **37. Scenario C: Cost falls but groundedness deteriorates**

The bank reduces final retrieval context from ten passages to two.

Monthly inference spending falls.

However, groundedness drops below its required threshold.

### **Root cause**

Important policy exceptions are no longer consistently retrieved or preserved in the final context.

### **Corrective action**

Investigate candidate recall and context sufficiency.

A better configuration might retrieve a larger candidate set, rerank it, and select five useful passages instead of forcing a universal two-passage limit.

The cost reduction is not a successful optimization if the quality requirements fail.

## **38. Scenario D: Fallback model causes tool errors**

The primary model experiences capacity issues.

Unity Gateway routes eligible requests to the fallback model.

The fallback returns valid text but uses an incompatible tool-call format.

### **Root cause**

The fallback was qualified for text generation but not for the bank's agent tool contract.

### **Corrective action**

Evaluate fallback compatibility for:

- Tool selection.
- Argument schemas.
- Structured output.
- Context capacity.
- Security and data-processing requirements.
- End-to-end business outcomes.

If compatibility cannot be established, restrict fallback usage to the supported workload or return a safe unavailable response.

## **39. Scenario E: Production monitoring itself becomes expensive**

The team enables detailed payload logging and multiple semantic scorers for every model invocation.

Operational cost increases despite stable employee traffic.

### **Investigation**

Separate:

- Gateway logging and tracking usage.
- Payload storage.
- SQL dashboard compute.
- Judge-model tokens.
- Full agent evaluation executions.
- Long-term retention costs.

### **Corrective action**

Use privacy-aware logging, risk-stratified semantic evaluation, efficient SQL aggregations, and approved retention policies.

Maintain mandatory security controls and audit evidence.

The goal is not to eliminate observability. It is to make observability economically sustainable without losing important coverage.

# **Part XIII — Complete Enterprise Banking Knowledge Assistant architecture**

## **40. The final reference architecture**

We can now integrate the six curriculum domains into one logical system.

Meridian — Complete governed GenAI architecture

**Enterprise access channels**

Web application · Teams · approved APIs

**Identity and authorization**

OAuth · trusted principal · employee entitlements

**Agent Runtime / Databricks Apps**

Orchestration · durable execution · model routing

**AI Search**

Governed policy retrieval

**Genie / SQL**

Structured analytics

**MCP / functions**

Authorized business tools

**Sessions / memory**

Conversation and workflow state

**Unity Gateway**

Supported model/tool traffic, routing, budgets and policies

Fast model

Standard model

Reasoning model

**Validated banking response**

Grounded facts · citations · safe abstention

Unity Catalog

Data and AI governance

MLflow

Tracing, scoring and registries

CI/CD

Versioned releases and gates

AI/BI dashboards

Quality, cost and capacity

Logical reference architecture, not a literal network sequence. Only supported Gateway-managed traffic is covered by the corresponding Gateway controls.

## **41. Complete request walkthrough**

An employee asks:

> "What does the current Singapore international transfer policy require, how many October disputes exceeded its threshold, and can you prepare an escalation draft for CASE-4821?"

The production architecture performs the following stages.

| Stage | Mechanism         | Responsibility                                 |
| ----- | ----------------- | ---------------------------------------------- |
| 1     | Authentication    | Establish trusted employee identity            |
| 2     | Agent routing     | Identify policy, analytics, and case subtasks  |
| 3     | Authorization     | Determine permitted capabilities               |
| 4     | AI Search         | Retrieve applicable approved policy            |
| 5     | Policy validation | Extract threshold and applicability            |
| 6     | Genie             | Calculate authorized October statistics        |
| 7     | Case API/MCP      | Retrieve current case facts                    |
| 8     | Business rules    | Determine draft-creation eligibility           |
| 9     | Durable operation | Create draft idempotently if authorized        |
| 10    | Model inference   | Synthesize validated evidence                  |
| 11    | Final validation  | Check citations and disclosure                 |
| 12    | MLflow            | Record execution evidence                      |
| 13    | Gateway telemetry | Attribute supported AI service consumption     |
| 14    | Monitoring        | Measure quality, reliability, latency and cost |

The defining feature of the architecture is that no single component is responsible for everything.

The LLM interprets and synthesizes information.

The agent coordinates operations.

The appropriate systems establish live facts.

The authorization layer enforces permissions.

The registries and release pipeline govern versions.

The monitoring system observes quality and consumption.

# **Part XIV — Certification exam reasoning**

## **42. Important decision patterns**

| Exam scenario                                        | Preferred engineering reasoning                  |
| ---------------------------------------------------- | ------------------------------------------------ |
| Centralize access to approved AI models              | Unity Gateway                                    |
| Limit short-term model consumption                   | Rate limits                                      |
| Limit cumulative AI expenditure                      | Budgets                                          |
| Gradually introduce a new model                      | Traffic splitting and controlled evaluation      |
| Maintain availability during eligible model failures | Approved fallback model                          |
| Maintain destination consistency across a session    | Session affinity                                 |
| Inspect logged model inputs and outputs              | Inference tables                                 |
| Measure current Gateway model-token usage            | `system.ai_gateway.usage`                        |
| Check legacy endpoint-token consumption              | `system.serving.endpoint_usage`                  |
| Monitor Databricks resource expenditure              | `system.billing.usage` and pricing tables        |
| Attribute shared model calls to applications         | Request tagging                                  |
| Diagnose an incorrect agent answer                   | MLflow traces                                    |
| Reduce repeated stable prompt processing             | Supported prompt caching                         |
| Reduce excessive context tokens                      | Context selection, compaction and deduplication  |
| Improve ranking without enlarging final context      | Candidate retrieval and reranking                |
| Reduce interactive traffic contention                | Separate batch and evaluation workloads          |
| Reduce unnecessary inference cost                    | Deterministic logic and risk-aware model routing |
| Investigate slow requests                            | Trace critical path and latency percentiles      |
| Investigate 429 errors                               | Identify the actual quota or capacity constraint |
| Evaluate an optimization before release              | Paired quality, cost and performance comparison  |
| Protect sensitive streamed output                    | Appropriate output-validation strategy           |

## **43. Common certification traps**

**Trap 1 — "Unity Gateway replaces Unity Catalog."**

Incorrect. Gateway governs supported AI service traffic; Unity Catalog governs data and AI assets and their permissions.

**Trap 2 — "A financial budget and a rate limit are the same."**

Incorrect. They control accumulated spending and short-term consumption respectively.

**Trap 3 — "Inference tables and MLflow traces provide identical evidence."**

Incorrect. Inference tables record model interactions, while application traces can capture intermediate workflow operations.

**Trap 4 — "The cheapest model is the cheapest application."**

Incorrect. Tool calls, retrieval, retries, output length, and task success rate all affect application economics.

**Trap 5 — "Every Gateway feature applies to every Databricks AI request."**

Incorrect. Feature coverage depends on the supported service path, configuration, and workspace.

**Trap 6 — "Prompt caching is long-term conversation memory."**

Incorrect. Caching reuses supported inference computation; memory preserves information across interactions.

**Trap 7 — "Increasing Top-K always improves RAG."**

Incorrect. Additional evidence can introduce noise, conflicting sources, cost, and latency.

**Trap 8 — "Provisioned throughput automatically lowers cost."**

Incorrect. Its economics depend on utilization, demand, and applicable pricing.

**Trap 9 — "High throughput guarantees low latency."**

Incorrect. Queueing, concurrency, long requests, and external dependencies can create high tail latency.

**Trap 10 — "Reducing evaluation sampling means runtime security checks can also be sampled."**

Incorrect. Authorization and mandatory execution controls must apply to every relevant operation.

**Trap 11 — "A fallback model needs only to return valid text."**

Incorrect. It must satisfy the applicable agent interface, security, and business-quality requirements.

**Trap 12 — "A cost-saving change can be promoted without quality evaluation."**

Incorrect. Optimization is successful only when the resulting application continues to satisfy its release requirements.

## **44. Official Databricks documentation**

The most relevant references for this lesson are:

| Resource                                                                                                                                                      | Focus                                |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [Unity Gateway overview](https://docs.databricks.com/aws/en/ai-gateway/?utm_source=chatgpt.com)                                                               | Governance architecture              |
| [Routing and fallbacks](https://docs.databricks.com/aws/en/ai-gateway/configure-traffic-splitting?utm_source=chatgpt.com)                                     | Traffic distribution and resilience  |
| [Service rate limits](https://docs.databricks.com/gcp/en/ai-gateway/rate-limits?utm_source=chatgpt.com)                                                       | QPM and TPM                          |
| [Model usage tracking](https://docs.databricks.com/aws/en/ai-gateway/usage-tracking?trk=article-ssr-frontend-pulse_little-text-block\&utm_source=chatgpt.com) | Gateway consumption and request tags |
| [Inference tables](https://docs.databricks.com/aws/en/ai-gateway/inference-tables?utm_source=chatgpt.com)                                                     | Model payload logging                |
| [Billable usage schema](https://docs.databricks.com/aws/en/admin/system-tables/billing?utm_source=chatgpt.com)                                                | Resource consumption                 |
| [Pricing system table](https://docs.databricks.com/aws/en/admin/system-tables/pricing?utm_source=chatgpt.com)                                                 | Historical list prices               |
| [Monitor costs](https://docs.databricks.com/aws/en/admin/usage/system-tables?utm_source=chatgpt.com)                                                          | SQL cost analysis                    |
| [Unity Gateway release notes](https://docs.databricks.com/aws/en/release-notes/unity-gateway/?utm_source=chatgpt.com)                                         | Current features and changes         |
