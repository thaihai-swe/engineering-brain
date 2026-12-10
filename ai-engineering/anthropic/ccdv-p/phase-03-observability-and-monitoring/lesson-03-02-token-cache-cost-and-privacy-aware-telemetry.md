---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 3.2 — Token, Cache, Cost and Privacy-Aware Telemetry**

**CCDV-P · Domain 3 — Observability and Production Monitoring · Lesson 19/54**

**Core principle:** A production AI application must measure not only whether an agent completes its task, but also how many resources it consumes, how much each accepted business outcome costs, and whether its operational telemetry preserves confidentiality.

In Lesson 3.1, we studied distributed agent execution tracing. We learned how to observe model invocations, tool calls, retries, parallel execution and durable recovery.

In this lesson, we build the next layer of production observability: **resource accounting, cost attribution, prompt-cache diagnostics and privacy-aware telemetry.**

Our objective is to develop an architecture that can answer questions such as:

- Why has our Claude API expenditure increased?
- Which agent, tenant, model or workflow is consuming the most tokens?
- Are our prompt caches actually reducing cost?
- Are retries causing duplicate consumption?
- Is a cheaper model producing more expensive business outcomes?
- Can engineers diagnose these problems without exposing confidential banking information?

## **1. Lesson objectives**

| Competency              | Engineering outcome                                        |
| ----------------------- | ---------------------------------------------------------- |
| Token accounting        | Understand and normalize model usage                       |
| Cache accounting        | Distinguish cache creation, cache reads and uncached input |
| Cost calculation        | Calculate model inference expenditure correctly            |
| Usage normalization     | Handle different providers and models                      |
| Cost attribution        | Attribute consumption to requests, runs and tenants        |
| Retry accounting        | Preserve the cost of physical execution attempts           |
| Duplicate prevention    | Avoid counting the same usage multiple times               |
| Budget enforcement      | Control resource consumption before and during execution   |
| Cache diagnostics       | Identify ineffective prompt-cache configurations           |
| Telemetry aggregation   | Produce meaningful operational metrics                     |
| Privacy-aware telemetry | Minimize sensitive information exposure                    |
| Cost observability      | Identify abnormal consumption and efficiency regressions   |
| Business economics      | Measure cost per accepted outcome                          |
| Production verification | Test accounting accuracy and confidentiality controls      |

Our primary scenario is an enterprise banking AI platform supporting customer inquiries, dispute investigations, compliance processing and internal engineering agents.

# **Part I — Resource Observability Fundamentals**

## **2. Why token and cost observability matter**

Imagine that a bank operates four AI workloads.

| Workload                      | Execution pattern                    |
| ----------------------------- | ------------------------------------ |
| Customer-service assistant    | High-volume, short interactions      |
| Dispute investigation agent   | Multiple model and tool calls        |
| Compliance document processor | Large asynchronous batches           |
| Engineering assistant         | Long-context coding and verification |

All four workloads may use Claude, but their resource-consumption patterns are fundamentally different.

Consider the following hypothetical daily expenditure:

$0$200$400$600$800Customer serviceDisputesComplianceEngineering

Illustrative daily inference expenditure in USD, not actual banking usage.

The engineering assistant might consume the most resources despite serving the fewest users.

An investigation agent might make several model requests to complete a single business task.

A compliance pipeline might consume large volumes of tokens but benefit from discounted batch processing.

Without workload-aware accounting, the organization sees only an aggregate API bill.

It cannot reliably establish which architectural decisions are producing unnecessary expenditure.

## **3. Four levels of resource observability**

Resource accounting begins with individual requests and is aggregated into meaningful business and financial boundaries.

| Accounting level | Principal question                                   |
| ---------------- | ---------------------------------------------------- |
| Model request    | What resources did this invocation consume?          |
| Agent run        | What did this complete task consume?                 |
| Tenant/workload  | Which business activity generated the expenditure?   |
| Organization     | Are total consumption and expenditure within budget? |

An accurate production architecture must preserve the relationship between these levels.

## **4. Observability is not the same as accounting**

This is an important architectural distinction.

| Operational telemetry                   | Usage accounting                                  |
| --------------------------------------- | ------------------------------------------------- |
| Supports diagnosis                      | Establishes resource consumption                  |
| May be sampled                          | Financially relevant records require completeness |
| May contain duplicate spans             | Must prevent duplicate charges                    |
| May be delayed or lost                  | Requires reconciliation                           |
| Optimized for engineering investigation | Optimized for attribution and accountability      |

A trace backend may be useful for investigating token consumption, but summing sampled trace attributes is not a reliable financial ledger.

**Diagnostic telemetry and financial accounting should share correlation identities, not necessarily the same persistence or delivery guarantees.**

# **Part II — Understanding Claude Token Accounting**

## **5. What is a token?**

A token is a unit of text or other supported input representation processed by a language model.

Tokens are not equivalent to words or characters.

For example, the following inputs may have different tokenization characteristics:

```
Refund completed.

RFD-2026-001942

{"refund_id": "R-101", "status": "PENDING"}
```

Technical identifiers, JSON structures, source code, multilingual text and natural-language paragraphs can produce significantly different token counts.

### **Why token counts matter**

| Resource dimension | Relationship to tokens                                 |
| ------------------ | ------------------------------------------------------ |
| Inference cost     | Tokens are a principal billing unit                    |
| Context window     | Limits the information available during inference      |
| Rate limits        | Token throughput may constrain request admission       |
| Generation latency | Longer outputs generally require additional processing |
| Prompt caching     | Reusable input tokens may receive discounted pricing   |
| Agent budgets      | Total tokens accumulate across model invocations       |

For production accounting, use provider-reported token usage rather than estimating consumption from character counts.

Estimates are useful for admission control and forecasting, but they are not substitutes for measured usage.

## **6. The anatomy of an AI request**

An agent request can contain substantially more information than the user's visible question.

**Illustrative input composition**

2.5k

3.5k

2k

3.5k



System instructions

**2,500**

Tool definitions

**3,500**

Conversation history

**2,000**

Retrieved evidence and tool results

**3,500**

Current user request

**500**

**Total logical input**

# **12,000 tokens**

Hypothetical allocation. Actual provider tokenization includes applicable message and tool-format overhead.

The user's request represents only approximately 4.2% of the logical input in this example.

An engineer optimizing only user-prompt length would overlook most of the workload.

This is why context harness design, tool-catalog selection and evidence minimization are important economic considerations.

## **7. Claude usage categories**

For Claude API requests involving prompt caching, input consumption is divided into distinct accounting categories.

| Usage field                   | Meaning                                                         |
| ----------------------------- | --------------------------------------------------------------- |
| `input_tokens`                | Input tokens not accounted for as cache creation or cache reads |
| `cache_creation_input_tokens` | Input tokens written into the prompt cache                      |
| `cache_read_input_tokens`     | Input tokens retrieved from the prompt cache                    |
| `output_tokens`               | Total reported output-token consumption                         |
| `cache_creation`              | Additional cache-write breakdown by TTL, where available        |
| `output_tokens_details`       | Additional output-token breakdown, where supported              |

A crucial detail is that Claude's `input_tokens` field does not necessarily represent the complete logical input when prompt caching is used.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Total logical input**

\\[ I\_{\text{total}}=I\_{\text{uncached}}+I\_{\text{write}}+I\_{\text{read}} \\]

### **Total logical token consumption**

\\[ T\_{\text{total}}=I\_{\text{total}}+O\_{\text{total}} \\]

However, these logical totals are not sufficient to calculate cost because each category can have a different price.

## **8. Understanding a Claude usage response**

Consider this synthetic usage record.

```
{
  "input_tokens": 2000,
  "cache_creation_input_tokens": 3000,
  "cache_read_input_tokens": 7000,
  "cache_creation": {
    "ephemeral_5m_input_tokens": 2000,
    "ephemeral_1h_input_tokens": 1000
  },
  "output_tokens": 1500
}
```

The application should interpret it as follows:

| Category                   | Tokens     |
| -------------------------- | ---------- |
| Ordinary uncached input    | 2,000      |
| Five-minute cache creation | 2,000      |
| One-hour cache creation    | 1,000      |
| Cache reads                | 7,000      |
| **Total logical input**    | **12,000** |
| Output                     | 1,500      |
| **Total logical tokens**   | **13,500** |

# **12,000 input tokens**

2k

2k

1k

7k

Uncached

**16.7%**

5-minute cache write

**16.7%**

1-hour cache write

**8.3%**

Cache read

**58.3%**

Do not add the aggregate cache-creation count to its TTL-specific breakdown.

The 3,000 cache-creation tokens already include the 2,000 five-minute tokens and 1,000 one-hour tokens.

Adding both the aggregate and the breakdown would double-count cache creation.

## **9. Thinking tokens and visible output**

Claude may consume output tokens for internal reasoning in addition to the visible answer.

Where supported, the API exposes a thinking-token breakdown through `usage.output_tokens_details.thinking_tokens`. The authoritative `output_tokens` value already includes the billed thinking consumption.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Illustrative example**

```
{
  "output_tokens": 1500,
  "output_tokens_details": {
    "thinking_tokens": 1100
  }
}
```

The correct billed output total is 1,500 tokens, not 2,600.

# **1,500 billed output tokens**

1,100 thinking

400 other

The thinking-token breakdown is a component of the inclusive output total. Other output can include text, tool requests and applicable formatting overhead.

### **Why this matters**

Two models may generate answers of approximately equal visible length but consume very different numbers of billed output tokens.

Possible causes include:

- Different reasoning effort.
- More complex tool-selection behavior.
- Longer structured tool arguments.
- Different output-tokenization characteristics.
- Additional internal processing represented in the provider's usage.

A developer should not calculate Claude expenditure by counting only the final visible response.

Also, measuring thinking-token consumption does not require recording or obtaining the model's private reasoning.

## **10. Estimated usage versus measured usage**

There are three useful levels of token accounting.

| Level                  | Source                                   | Purpose                                |
| ---------------------- | ---------------------------------------- | -------------------------------------- |
| Pre-execution estimate | Token-counting API or approved estimator | Admission, context and budget planning |
| Runtime measured usage | Provider response or streaming usage     | Request and run accounting             |
| Reconciled usage       | Provider usage reports and billing data  | Financial verification                 |

A pre-execution estimate may differ from the final usage because of model processing, generated output, caching behavior, retries and platform-specific accounting.

Therefore, retain separate fields:

```
estimated_input_tokens
reserved_output_tokens
observed_input_tokens
observed_output_tokens
reconciled_cost
```

Do not overwrite the original estimate with the actual value. The difference between estimate and actual usage is itself useful diagnostic information.

## **11. Using the token-counting API**

Claude provides a token-counting endpoint that allows applications to estimate the input size before performing inference. It does not execute the prompt-cache logic, so it should not be interpreted as a prediction of the final cache-hit or cache-write count.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Python reference implementation**

```
import osfrom anthropic import Anthropicclient = Anthropic()request = {    "model": os.environ["CLAUDE_MODEL"],    "system": "You are a banking knowledge assistant.",    "messages": [        {            "role": "user",            "content": "Explain the refund approval procedure."        }    ]}estimate = client.messages.count_tokens(    **request)print(estimate.input_tokens)
```

A production application can use this estimate to decide whether to admit the request, reduce its context or select another approved execution configuration.

### **Pre-execution decisions**

| Condition                                     | Appropriate action                                   |
| --------------------------------------------- | ---------------------------------------------------- |
| Estimated input fits the allocated budget     | Continue                                             |
| Retrieved context exceeds budget              | Reselect evidence                                    |
| Tool catalog is unnecessarily large           | Load relevant approved tools                         |
| Conversation history is too large             | Apply approved compaction                            |
| Estimated total cost exceeds remaining budget | Reject, defer or select approved alternative         |
| Required evidence cannot fit                  | Use another suitable workflow or return a limitation |

The token-counting endpoint is itself a remote dependency. Avoid introducing an unnecessary counting request before every small inference when a conservative local estimate would satisfy the admission requirements.

## **12. Streaming usage accounting**

When streaming a Claude response, some usage measurements arrive incrementally.

The `message_delta` usage counters are cumulative, not independent consumption increments.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Consider three synthetic streaming events:

| Event   | Reported cumulative output |
| ------- | -------------------------- |
| Delta 1 | 100                        |
| Delta 2 | 250                        |
| Delta 3 | 400                        |

The correct final output count is 400 tokens.

It is not:

\\[ 100+250+400=750 \\]

### **Recommended approach**

For a successfully consumed stream, obtain the final assembled message and account for its final usage record once.

```
with client.messages.stream(    **request,    max_tokens=1024) as stream:    for text in stream.text_stream:        consume_text(text)    final_message = stream.get_final_message()    usage = final_message.usage
```

Here, `consume_text` is an application-defined consumer.

For an interrupted stream, preserve the latest trustworthy partial usage and mark the accounting record as incomplete until it can be reconciled.

A disconnected client does not prove that the provider stopped processing immediately or that no further consumption occurred.

# **Part III — Prompt-Cache Accounting**

## **13. Prompt caching from an economic perspective**

In Lesson 1.6, we studied cache-safe instruction design.

Now we examine the actual consumption and cost measurements that establish whether prompt caching is effective.

Consider an application whose requests contain:

```
Stable system instructions:      4,000 tokens
Stable tool catalog:             2,000 tokens
Dynamic user question:             500 tokens
Dynamic evidence:                1,500 tokens
```

Without caching, each request processes 8,000 ordinary input tokens.

With an applicable cache hit, the reusable 6,000-token prefix may be accounted for at a discounted rate.

**First request — populate cache**

6,000 cache write

2,000 input

**Subsequent request — reuse cache**

6,000 cache read

2,000 input

Both requests contain 8,000 logical input tokens, but their billing categories differ.

Caching changes how reusable context is processed and priced.

It does not remove that context from the model's logical input or eliminate the need to manage the context window.

## **14. Cache pricing multipliers**

Anthropic documents different prices for ordinary input, cache writes and cache reads.

As of the documentation checked for this lesson, the standard five-minute cache-write multiplier is 1.25, and the one-hour multiplier is 2.0. Cache-read pricing is model-dependent, including multipliers of 0.1, 0.05 and 0.025 on applicable models.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+2



| Input category          | Illustrative pricing multiplier          |
| ----------------------- | ---------------------------------------- |
| Ordinary input          | 1.00×                                    |
| Five-minute cache write | 1.25×                                    |
| One-hour cache write    | 2.00×                                    |
| Cache read              | 0.10×, or applicable model-specific rate |

### **Important qualification**

Do not hardcode 0.1 as the cache-read multiplier for every Claude model.

For the worked examples in this lesson, we will use the following **hypothetical price schedule**:

| Category                | USD per million tokens |
| ----------------------- | ---------------------- |
| Ordinary input          | $3.00                  |
| Five-minute cache write | $3.75                  |
| One-hour cache write    | $6.00                  |
| Cache read              | $0.30                  |
| Output                  | $15.00                 |

These prices illustrate the accounting mechanics. They are not a quotation for a particular current Claude model.

## **15. Cache break-even analysis**

Caching introduces an initial write premium.

The economic benefit depends on subsequent reuse.

Suppose a stable prefix contains \\(P\\) tokens and is used \\(N\\) times.

Without caching:

\\[ C\_{\text{normal}}=N P r \\]

With one cache write and \\(N-1\\) cache reads:

\\[ C\_{\text{cache}}=Pr[w+(N-1)h] \\]

Where:

| Symbol  | Meaning                         |
| ------- | ------------------------------- |
| \\(P\\) | Stable prefix token count       |
| \\(r\\) | Ordinary input price per token  |
| \\(w\\) | Cache-write multiplier          |
| \\(h\\) | Cache-read multiplier           |
| \\(N\\) | Total requests using the prefix |

Caching becomes cheaper when:

\\[ N>\frac{w-h}{1-h} \\]

Using a cache-read multiplier of 0.1:

| Cache type        | First cheaper total request count |
| ----------------- | --------------------------------- |
| Five-minute cache | 2                                 |
| One-hour cache    | 3                                 |

A five-minute cache can therefore become cheaper after one subsequent hit, while a one-hour cache requires two subsequent hits under these assumptions.

This assumes that all requests actually reuse the cache entry and that no additional writes are necessary.

## **16. Interactive cache economics laboratory**

**Stable prompt-prefix workload**

Reusable prefix tokens**6,000**

Total requests**10**

Actual cache writes**1**

Ordinary input price / million tokens ($)**3**

Cache duration

5 minutes1 hour

Applicable cache-read multiplier

0.1×0.05×0.025×

**Without caching** **$0.1800**

**With caching** **$0.0387**

Modeled prefix cache reads

# **9**

Prefix cost reduction

# **78.5%**

Illustrative USD prefix-only pricing. Assumes each request either writes or reads the entire prefix. Excludes dynamic input, output and additional service charges.

With the default configuration:

- Ten ordinary prefix executions cost $0.18.
- One five-minute write and nine reads cost $0.0387.
- The modeled prefix-cost reduction is 78.5%.

The total application-cost reduction would be smaller because dynamic input, output and other execution costs remain.

## **17. Cache performance metrics**

There are several ways to measure cache effectiveness, and each answers a different question.

| Metric                 | Definition                                                               |
| ---------------------- | ------------------------------------------------------------------------ |
| Request cache-hit rate | Requests reporting any cache read divided by eligible requests           |
| Token cache-read ratio | Cache-read tokens divided by total logical input tokens                  |
| Cache-write ratio      | Cache-creation tokens divided by total logical input tokens              |
| Cache reuse ratio      | Cache-read tokens divided by cache-creation tokens                       |
| Net cache savings      | Estimated uncached equivalent cost minus actual cache-related input cost |

Consider 100 requests.

Suppose 90 of them produce cache reads, but each request contains a substantial amount of dynamic evidence.

| Metric                     | Example   |
| -------------------------- | --------- |
| Request cache-hit rate     | 90%       |
| Cache-read tokens          | 180,000   |
| Total logical input tokens | 1,000,000 |
| Token cache-read ratio     | 18%       |

The cache-hit rate is high, but only a small proportion of the input is reused.

**A high request cache-hit rate does not necessarily mean high cost savings.**

## **18. Cache-aware cost savings**

The uncached equivalent cost provides a useful comparison when the same logical input could have been processed at ordinary input pricing.

\\[ C\_{\text{equivalent}}=I\_{\text{total}}r_i \\]

Actual cache-aware input cost:

\\[ C\_{\text{actual}} =I_u r_i+W_5r_5+W\_{60}r\_{60}+Rr_r \\]

The estimated net savings are:

\\[ S=C\_{\text{equivalent}}-C\_{\text{actual}} \\]

This isolates the effect of cache accounting.

It does not establish what would have happened to latency, model behavior or workload demand in a real uncached deployment.

## **19. Cache miss diagnostics**

A cache miss can occur for multiple reasons.

| Observed symptom                               | Possible explanation                                            |
| ---------------------------------------------- | --------------------------------------------------------------- |
| Cache creation repeatedly occurs               | Prefix changes or cache expires                                 |
| Neither cache reads nor writes appear          | Cache configuration, eligibility or minimum prefix length issue |
| Cache reuse declines after deployment          | Prompt or tool-catalog changes                                  |
| Cache reads cover fewer tokens                 | Earlier reusable boundary changed                               |
| Cache misses increase after routing changes    | Model, platform or cache-isolation differences                  |
| First request is expensive                     | Expected cold-cache write                                       |
| Concurrent cold requests repeatedly write      | Cache entry not yet available for reuse                         |
| One-hour cache is more expensive than expected | Insufficient subsequent reuse                                   |

Different Claude models can have different minimum cacheable lengths and reuse requirements. Verify the applicable model and deployment documentation before diagnosing a suspected cache failure.

## **20. Cache-safe prompt architecture**

**Poorly structured prompt**

Dynamic timestamp and request ID

Stable system instructions

Stable engineering tools

Dynamic retrieved evidence

Frequently changing information near the beginning can invalidate reuse of subsequent content.

**Cache-oriented prompt**

Stable tool definitions and system instructions

Stable task or Skill instructions

Cache breakpoint

Dynamic context and user request

Keep the reusable prefix stable within the provider's actual message and tool serialization order.

For Claude, the effective prefix follows the provider's documented prompt structure, including tools, system instructions and messages.

Do not assume that rearranging Python dictionary keys changes this logical ordering.

Security corrections and authorization changes must still take precedence over cache stability.

# **Part IV — Cost Accounting and Pricing Normalization**

## **21. Calculating the actual inference cost**

A production accounting system should calculate costs using the applicable price for each billable usage category.

For our illustrative five-category pricing model:

\\[ C= \frac{ I_uP_i+ W_5P_5+ W\_{60}P\_{60}+ RP_r+ OP_o }{10^6} \\]

Where:

| Variable      | Meaning                                 |
| ------------- | --------------------------------------- |
| \\(I_u\\)     | Uncached input tokens                   |
| \\(W_5\\)     | Five-minute cache-write tokens          |
| \\(W\_{60}\\) | One-hour cache-write tokens             |
| \\(R\\)       | Cache-read tokens                       |
| \\(O\\)       | Total billed output tokens              |
| \\(P\\)       | Applicable USD price per million tokens |

Any additional service charges must be accounted for separately.

### **Worked example**

Recall the synthetic usage response from Section 8.

| Usage category          | Tokens     | Price/million | Cost        |
| ----------------------- | ---------- | ------------- | ----------- |
| Uncached input          | 2,000      | $3.00         | $0.0060     |
| Five-minute cache write | 2,000      | $3.75         | $0.0075     |
| One-hour cache write    | 1,000      | $6.00         | $0.0060     |
| Cache read              | 7,000      | $0.30         | $0.0021     |
| Output                  | 1,500      | $15.00        | $0.0225     |
| **Total**               | **13,500** | —             | **$0.0441** |

Total estimated inference cost

# **$0.0441**

Uncached input

**$0.0060**

13.6%

5-minute cache write

**$0.0075**

17.0%

1-hour cache write

**$0.0060**

13.6%

Cache read

**$0.0021**

4.8%

Output

**$0.0225**

51.0%

Without caching, the equivalent token cost would be:

\\[ C\_{\text{uncached}} =\frac{12,000(3)+1,500(15)}{10^6} \\]

\\[ C\_{\text{uncached}}=\\$0.0585 \\]

The modeled savings are $0.0144 per request, approximately 24.6%.

Notice that cache reads account for 58.3% of input volume, but total inference cost falls by only 24.6%. Cache-write premiums and output costs remain.

## **22. Interactive Claude cost calculator**

The following calculator allows you to independently modify token categories and their applicable prices.

**Token consumption**

Uncached input**2,000**

5-minute cache write**2,000**

1-hour cache write**1,000**

Cache read**7,000**

Output including billed thinking**1,500**

**Pricing configuration**

Input price/million ($)**$3.00**

Output price/million ($)**$15.00**

Cache-read multiplier

0.1×0.05×0.025×

Model an applicable 50% batch token discount

Uncached input

**$0.00600**

5-minute cache write

**$0.00750**

1-hour cache write

**$0.00600**

Cache read

**$0.00210**

Output

**$0.02250**

Inference cost/request

# **$0.0441**

Cost per 1,000 requests

# **$44.10**

Logical input tokens

# **12,000**

Modeled cache savings

# **24.6%**

Reset exampleHypothetical USD pricing. Assumes fixed token quantities and the selected discount. Excludes server-tool charges, taxes, contractual discounts and other platform fees.

Try increasing output consumption while keeping the cache-read ratio high.

You will notice that expensive generation can offset substantial prompt-cache savings.

## **23. Additional cost categories**

Token pricing is not necessarily the complete cost of an AI execution.

| Cost category          | Example                                          |
| ---------------------- | ------------------------------------------------ |
| Model input            | System instructions and retrieved evidence       |
| Model output           | Responses, thinking and generated tool arguments |
| Cache operations       | Cache creation and reads                         |
| Provider-managed tools | Separately priced server-side capabilities       |
| Embedding requests     | Knowledge indexing and semantic search           |
| Reranking              | Evidence relevance scoring                       |
| External APIs          | Paid enterprise service operations               |
| Compute infrastructure | Agent workers and application services           |
| Storage                | Documents, checkpoints, indexes and telemetry    |
| Human review           | Validation and escalation activities             |

Some deployment configurations may also have region-specific, service-tier or inference-mode pricing differences. Anthropic's pricing documentation identifies these distinctions for applicable models and features.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



A professional developer should distinguish:

```
Model token cost
    ⊂ Provider service cost
        ⊂ Complete execution cost
            ⊂ Business operating cost
```

Reducing model-token cost does not necessarily reduce total operating cost by the same percentage.

## **24. Why pricing must be versioned**

Model prices and applicable billing rules can change over time.

Suppose an organization recalculates its October inference expenditure using prices that became effective in November.

Its historical accounting may become inaccurate.

A production pricing catalog should preserve the effective pricing configuration used for each calculation.

### **Illustrative pricing record**

```
{
  "pricing_version": "pricing-example-v1",
  "provider": "anthropic",
  "platform": "direct_api",
  "model_ref": "approved-model-a",
  "currency": "USD",
  "effective_from": "2026-11-01T00:00:00Z",
  "rates_per_million": {
    "uncached_input": "3.00",
    "cache_write_5m": "3.75",
    "cache_write_1h": "6.00",
    "cache_read": "0.30",
    "output": "15.00"
  }
}
```

This is a fictional pricing configuration, not an actual historical Anthropic price sheet.

### **Pricing lookup dimensions**

| Dimension                          | Reason                                 |
| ---------------------------------- | -------------------------------------- |
| Provider                           | Different billing models               |
| Deployment platform                | Different service prices and contracts |
| Exact model                        | Model-specific rates                   |
| Effective time                     | Historical price accuracy              |
| Execution mode                     | Standard or batch processing           |
| Cache duration                     | Different write charges                |
| Service tier                       | Applicable service differentiation     |
| Region and inference configuration | Potential pricing differences          |
| Contractual adjustment             | Organization-specific discounts        |

Do not retrieve a single public model price and apply it indiscriminately to every platform, account and historical request.

# **Part V — Multi-Provider Usage Normalization**

## **25. Why usage normalization is necessary**

Recall Lesson 2.6 — Model/Prompt Migration, Platform Parity and Progressive Delivery.

A model-agnostic application may support several providers or deployment platforms.

These integrations can expose token counts with different semantics.

For example:

| Provider representation | Possible interpretation                                |
| ----------------------- | ------------------------------------------------------ |
| `input_tokens`          | Uncached input in the Claude response accounting model |
| `prompt_tokens`         | Potentially inclusive prompt total                     |
| `cached_tokens`         | Potentially a subset of another reported input total   |
| `reasoning_tokens`      | Potentially a subset of output consumption             |
| Cache-creation tokens   | May have separate pricing                              |

These meanings must be established using the particular provider's documented response contract.

Field names alone are insufficient.

## **26. Inclusive versus exclusive token counts**

Suppose two hypothetical providers report equivalent logical input usage.

### **Provider A — exclusive accounting categories**

```
{
  "input_tokens": 2000,
  "cache_creation_input_tokens": 1000,
  "cache_read_input_tokens": 7000
}
```

Total logical input:

\\[ 2000+1000+7000=10,000 \\]

### **Provider B — inclusive accounting**

```
{
  "total_input_tokens": 10000,
  "cached_input_tokens": 7000
}
```

The cached count is already included in the total.

The noncached remainder is:

\\[ 10,000-7,000=3,000 \\]

Provider B's record does not tell us whether some of that remainder incurred a cache-write premium.

Consequently, the two records can establish equivalent total input consumption without establishing equivalent pricing.

**Normalize semantics, not merely field names.**

## **27. A normalized resource-accounting contract**

A model-agnostic agent runtime can define a normalized observation containing mutually exclusive usage categories.

```
{
  "schema_version": 1,
  "provider": "anthropic",
  "platform": "direct_api",
  "model_ref": "approved-model-a",
  "input": {
    "uncached_tokens": 2000,
    "cache_write_5m_tokens": 2000,
    "cache_write_1h_tokens": 1000,
    "cache_read_tokens": 7000
  },
  "output": {
    "total_tokens": 1500,
    "thinking_tokens": 1100
  },
  "usage_status": "complete",
  "source": "provider_response"
}
```

### **Contract invariants**

| Invariant                | Required behavior                           |
| ------------------------ | ------------------------------------------- |
| Nonnegative counts       | Reject invalid negative measurements        |
| Integer token quantities | Reject incompatible values                  |
| Input categories         | Mutually exclusive                          |
| Thinking-token breakdown | Subset of total output                      |
| Cache-write breakdown    | Reconciles with aggregate cache-write count |
| Missing usage            | Remains unknown rather than becoming zero   |
| Currency                 | Explicit for all financial values           |
| Pricing version          | Preserved with calculated cost              |

### **Unknown is not zero**

Suppose a target provider does not expose the cache-write TTL breakdown.

Automatically assigning all cache creation to five-minute writes may underestimate cost.

The correct normalized representation should distinguish:

```
Known zero cache-write tokens
```

from:

```
Cache-write breakdown unavailable
```

The application may calculate an explicitly labeled estimate, defer precise pricing or reconcile against provider billing.

## **28. Provider adapter architecture**

\#chatgpt-mermaid-\_r_3rl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3rl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3rl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3rl\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3rl\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3rl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3rl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3rl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3rl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3rl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3rl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rl\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3rl\_ p{margin:0;}#chatgpt-mermaid-\_r_3rl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rl\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rl\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3rl\_ .label text,#chatgpt-mermaid-\_r_3rl\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rl\_ .node rect,#chatgpt-mermaid-\_r_3rl\_ .node circle,#chatgpt-mermaid-\_r_3rl\_ .node ellipse,#chatgpt-mermaid-\_r_3rl\_ .node polygon,#chatgpt-mermaid-\_r_3rl\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3rl\_ .rough-node .label text,#chatgpt-mermaid-\_r_3rl\_ .node .label text,#chatgpt-mermaid-\_r_3rl\_ .image-shape .label,#chatgpt-mermaid-\_r_3rl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3rl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3rl\_ .rough-node .label,#chatgpt-mermaid-\_r_3rl\_ .node .label,#chatgpt-mermaid-\_r_3rl\_ .image-shape .label,#chatgpt-mermaid-\_r_3rl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3rl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3rl\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rl\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rl\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3rl\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3rl\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3rl\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3rl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3rl\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3rl\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3rl\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rl\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3rl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3rl\_ .icon-shape,#chatgpt-mermaid-\_r_3rl\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3rl\_ .icon-shape p,#chatgpt-mermaid-\_r_3rl\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3rl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3rl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3rl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3rl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3rl\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3rl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3rl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3rl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3rl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3rl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3rl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3rl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3rl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3rl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3rl\_ .node rect,#chatgpt-mermaid-\_r_3rl\_ .node circle,#chatgpt-mermaid-\_r_3rl\_ .node ellipse,#chatgpt-mermaid-\_r_3rl\_ .node polygon,#chatgpt-mermaid-\_r_3rl\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3rl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3rl\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3rl\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3rl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Claude API usageAnthropic usage adapterCloud-hosted model usageCloud usage adapterOther provider usageProvider-specific adapterNormalized usage contractContract validationVersioned pricing resolutionUsage ledgerCost allocationBudget reconciliationOperational metrics

The adapter must preserve provider-specific information when it is necessary for accurate pricing or diagnostics.

Do not force all provider billing semantics into a single generic `total_tokens` value.

# **Part VI — Request, Run and Tenant Cost Attribution**

## **29. A model request is not an agent run**

A single user request may trigger several Claude invocations.

Consider the following hypothetical banking investigation.

Four model invocations contributing to a single logical investigation. Costs are hypothetical.

If the application reports only the final model call's cost, it underestimates the run's inference consumption by 80%.

The correct aggregation boundary is:

\\[ C\_{\text{run}}=\sum\_{j=1}^{N}C\_{\text{request},j} \\]

Additional tool, retrieval and infrastructure costs may then be attributed to the same run.

## **30. Logical operations versus physical attempts**

Consider an investigation that encounters a connection timeout during a model invocation.

The application retries.

| Attempt   | Observed result     | Usage   |
| --------- | ------------------- | ------- |
| Attempt 1 | Timeout             | Unknown |
| Attempt 2 | Successful response | $0.025  |

A common accounting mistake is to assume the total consumption is exactly $0.025.

The first attempt might have reached the provider and consumed resources before the connection failed.

### **Correct accounting approach**

Preserve:

- Logical model-invocation identity.
- Individual attempt identities.
- Provider request identities when available.
- Known usage and cost.
- Unknown or partially observed consumption.
- Reconciliation status.

Retrying an operation does not automatically make the previous attempt free.

Conversely, not every failed request incurs inference charges. Actual consumption depends on what happened and the applicable provider billing rules.

## **31. Cost attribution hierarchy**

A useful application ledger can establish the following relationships.

\#chatgpt-mermaid-\_r_3rm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3rm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3rm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3rm\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3rm\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3rm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3rm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3rm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3rm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3rm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rm\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3rm\_ p{margin:0;}#chatgpt-mermaid-\_r_3rm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rm\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rm\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3rm\_ .label text,#chatgpt-mermaid-\_r_3rm\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rm\_ .node rect,#chatgpt-mermaid-\_r_3rm\_ .node circle,#chatgpt-mermaid-\_r_3rm\_ .node ellipse,#chatgpt-mermaid-\_r_3rm\_ .node polygon,#chatgpt-mermaid-\_r_3rm\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .rough-node .label text,#chatgpt-mermaid-\_r_3rm\_ .node .label text,#chatgpt-mermaid-\_r_3rm\_ .image-shape .label,#chatgpt-mermaid-\_r_3rm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3rm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .rough-node .label,#chatgpt-mermaid-\_r_3rm\_ .node .label,#chatgpt-mermaid-\_r_3rm\_ .image-shape .label,#chatgpt-mermaid-\_r_3rm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3rm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3rm\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rm\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rm\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3rm\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3rm\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3rm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3rm\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3rm\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rm\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3rm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3rm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3rm\_ .icon-shape,#chatgpt-mermaid-\_r_3rm\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3rm\_ .icon-shape p,#chatgpt-mermaid-\_r_3rm\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3rm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3rm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3rm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3rm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3rm\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3rm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3rm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3rm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3rm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3rm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .node rect,#chatgpt-mermaid-\_r_3rm\_ .node circle,#chatgpt-mermaid-\_r_3rm\_ .node ellipse,#chatgpt-mermaid-\_r_3rm\_ .node polygon,#chatgpt-mermaid-\_r_3rm\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3rm\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3rm\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3rm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3rm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}OrganizationCustomer serviceDispute operationsDispute investigationworkflowAgent run 101Agent run 102Model invocation 1Model invocation 2Physical attempt 1Physical attempt 2

Every attributable charge should map to the relevant trusted accounting identity.

For shared services, such as a cache-warming task or centrally operated retrieval infrastructure, the organization needs an explicit allocation policy.

Do not arbitrarily assign shared costs to the most recent user.

## **32. Request-level accounting event**

An illustrative normalized ledger record:

```
{
  "record_id": "usage-record-101",
  "organization_ref": "bank-example",
  "tenant_ref": "dispute-operations",
  "workflow": "refund-investigation",
  "run_id": "run-101",
  "invocation_id": "model-invocation-002",
  "attempt_id": "attempt-002",
  "provider_request_id": "request-example",
  "configuration_id": "investigation-v5",
  "pricing_version": "pricing-example-v1",
  "usage": {
    "uncached_input": 2000,
    "cache_write_5m": 2000,
    "cache_write_1h": 1000,
    "cache_read": 7000,
    "output": 1500
  },
  "estimated_cost_usd": "0.0441",
  "usage_status": "complete",
  "reconciliation_status": "pending"
}
```

This record deliberately excludes:

```
Raw user prompt
Raw tool results
Customer account number
Customer name
Access token
Complete conversation history
```

Resource accounting does not normally require those fields.

## **33. Provider workspace versus application tenant**

A provider workspace may help group usage and assign administrative responsibilities.

However, provider workspaces do not necessarily correspond one-to-one with application tenants.

| Application tenant                           | Provider workspace                            |
| -------------------------------------------- | --------------------------------------------- |
| Represents a business customer or department | Represents a provider administrative boundary |
| May share infrastructure with other tenants  | May group multiple applications               |
| Requires application-level attribution       | Provides provider-level consumption evidence  |
| Can span several providers                   | Exists within a specific platform             |

If several banking departments share one API key or workspace, provider reports alone may not identify which department generated each request.

The application must preserve tenant attribution at the time of execution.

# **Part VII — Duplicate Usage and Financial Reconciliation**

## **34. Three common sources of duplicate accounting**

There are three particularly important duplication problems.

**Streaming duplication**\
Summing cumulative usage values from several streaming events.

100 + 250 + 400 instead of final total 400

**Instrumentation duplication**\
Counting usage attached to application, SDK and provider spans as separate consumption.

One inference counted three times

**Delivery duplication**\
Reprocessing the same accounting event after replay or exporter retry.

One usage record inserted twice

These problems require different controls.

| Duplication source                   | Required control                             |
| ------------------------------------ | -------------------------------------------- |
| Cumulative streaming counters        | Assemble final usage once                    |
| Multiple instrumentation layers      | Establish an authoritative accounting source |
| Replayed usage events                | Idempotent persistence                       |
| Distinct physical inference attempts | Preserve each genuine attempt                |

Do not use deduplication to discard legitimate retry consumption.

## **35. Idempotent accounting**

Suppose the usage ledger receives the following records.

| Record | Attempt ID    | Cost    |
| ------ | ------------- | ------- |
| A      | `attempt-101` | $0.0441 |
| B      | `attempt-101` | $0.0441 |
| C      | `attempt-102` | $0.0441 |

Record B is an identical replay of record A.

Record C represents another physical execution.

The correct total is:

\\[ 0.0441+0.0441=\\$0.0882 \\]

It is not $0.1323, and it is not $0.0441.

### **Conflicting duplicate**

Now suppose the same attempt identifier arrives with different usage.

```
attempt-101: 1,500 output tokens

attempt-101: 2,000 output tokens
```

The application must determine whether this is a legitimate progression from partial to final usage, an approved correction or an inconsistent record.

It should not blindly add both records or silently overwrite authoritative accounting.

A production design can use versioned observations and explicit finalization or adjustment records.

## **36. Usage lifecycle**

\#chatgpt-mermaid-\_r_3s4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3s4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3s4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3s4\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3s4\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3s4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3s4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3s4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3s4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3s4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3s4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3s4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3s4\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3s4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3s4\_ p{margin:0;}#chatgpt-mermaid-\_r_3s4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3s4\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3s4\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3s4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3s4\_ .label text,#chatgpt-mermaid-\_r_3s4\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3s4\_ .node rect,#chatgpt-mermaid-\_r_3s4\_ .node circle,#chatgpt-mermaid-\_r_3s4\_ .node ellipse,#chatgpt-mermaid-\_r_3s4\_ .node polygon,#chatgpt-mermaid-\_r_3s4\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3s4\_ .rough-node .label text,#chatgpt-mermaid-\_r_3s4\_ .node .label text,#chatgpt-mermaid-\_r_3s4\_ .image-shape .label,#chatgpt-mermaid-\_r_3s4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3s4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3s4\_ .rough-node .label,#chatgpt-mermaid-\_r_3s4\_ .node .label,#chatgpt-mermaid-\_r_3s4\_ .image-shape .label,#chatgpt-mermaid-\_r_3s4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3s4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3s4\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3s4\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3s4\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3s4\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3s4\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3s4\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3s4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3s4\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3s4\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3s4\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3s4\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3s4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3s4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3s4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3s4\_ .icon-shape,#chatgpt-mermaid-\_r_3s4\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3s4\_ .icon-shape p,#chatgpt-mermaid-\_r_3s4\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3s4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3s4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3s4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3s4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3s4\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3s4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3s4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3s4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3s4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3s4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3s4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3s4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3s4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3s4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3s4\_ .node rect,#chatgpt-mermaid-\_r_3s4\_ .node circle,#chatgpt-mermaid-\_r_3s4\_ .node ellipse,#chatgpt-mermaid-\_r_3s4\_ .node polygon,#chatgpt-mermaid-\_r_3s4\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3s4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3s4\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3s4\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3s4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3s4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request admittedEstimated usage reservedPhysical execution startsFinal usage available?Record measured usageRecord partial or unknownusageCalculate provisional costAwait reconciliationCompare with providerreportsDiscrepancy?Investigate and recordadjustmentReconciled accountingperiodYesNoYesNo

These are application accounting states, not additional public agent run states.

This separation allows a business task to finish while its financial record remains subject to later reconciliation.

## **37. Provider-reported usage and costs**

Anthropic currently provides a Usage and Cost Analytics API for querying organization-level consumption and expenditure across supported dimensions.

It also maintains legacy usage and cost report interfaces. New integrations should evaluate the current Analytics API rather than assume the legacy endpoints are the preferred architecture.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Available accounting perspectives**

Depending on the interface and organization configuration, useful dimensions include:

| Dimension    | Purpose                                  |
| ------------ | ---------------------------------------- |
| Time period  | Daily and periodic reconciliation        |
| Model        | Model-specific consumption               |
| Workspace    | Administrative cost allocation           |
| API key      | Integration-level attribution            |
| Product      | Distinguish applicable Claude products   |
| Actor        | Supported identity-based reporting       |
| Service tier | Understand applicable billing categories |

Provider reports can help identify missing consumption that was not captured by application response accounting.

However, aggregate provider reports may not contain sufficient information to assign every discrepancy to a particular application run.

Preserve unresolved differences explicitly.

## **38. Financial reconciliation example**

Suppose the application's daily accounting reports:

| Workload           | Application estimate |
| ------------------ | -------------------- |
| Customer service   | $250                 |
| Dispute operations | $480                 |
| Compliance         | $320                 |
| Engineering        | $750                 |
| **Total**          | **$1,800**           |

The applicable provider cost report returns $1,842.

Application ledger

# **$1,800**

Provider report

# **$1,842**

Unreconciled difference

# **$42**

The provider report is approximately 2.33% higher than the application estimate.

### **Possible causes**

| Cause                           | Evidence to inspect                |
| ------------------------------- | ---------------------------------- |
| Interrupted requests            | Incomplete usage records           |
| Pricing mismatch                | Applicable price version           |
| Missing server-tool charges     | Additional provider usage          |
| Uninstrumented consumers        | Workspace and API-key activity     |
| Different accounting windows    | Time-zone and timestamp boundaries |
| Duplicate or delayed records    | Event-processing lifecycle         |
| Contractual billing adjustments | Financial reporting configuration  |
| Reporting delay                 | Provider report freshness          |

This discrepancy should be investigated rather than distributed arbitrarily across tenants.

The comparison must use equivalent scopes, currencies, time periods and cost definitions.

# **Part VIII — Token and Cost Budget Enforcement**

## **39. Observability versus resource control**

A dashboard showing that a run exceeded its budget is useful for diagnosis.

It is not equivalent to preventing excessive consumption.

| Resource observation      | Resource enforcement                       |
| ------------------------- | ------------------------------------------ |
| Record consumed tokens    | Prevent excessive additional inference     |
| Record estimated cost     | Reserve and enforce an execution allowance |
| Monitor tool-call count   | Stop unauthorized or excessive iterations  |
| Report tenant consumption | Reject or defer work exceeding allocation  |

A production architecture needs both measurement and enforcement.

## **40. Hierarchical budget architecture**

The budget controller should check all applicable limits.

A run may have sufficient remaining allowance while its tenant has exhausted the monthly budget.

Alternatively, the tenant may have available funds while the particular investigation has reached its permitted model-call count.

## **41. Budget reservation and settlement**

When several concurrent requests share a budget, checking only the current consumed amount can cause oversubscription.

Suppose a tenant has $1.00 remaining.

Three concurrent requests each estimate a maximum cost of $0.50.

Without atomic reservation, all three requests may observe the same available $1.00 and proceed.

The total potential consumption becomes $1.50.

### **Correct execution sequence**

Model providerBudget controllerAgent runtimeModel providerBudget controllerAgent runtime#chatgpt-mermaid-\_r_3s5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3s5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3s5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3s5\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3s5\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3s5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3s5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3s5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3s5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3s5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3s5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3s5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3s5\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3s5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3s5\_ p{margin:0;}#chatgpt-mermaid-\_r_3s5\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_3s5\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s5\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s5\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3s5\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3s5\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_3s5\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3s5\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3s5\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3s5\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3s5\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3s5\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3s5\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3s5\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_3s5\_ .labelText,#chatgpt-mermaid-\_r_3s5\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3s5\_ .loopText,#chatgpt-mermaid-\_r_3s5\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3s5\_ .sectionTitle,#chatgpt-mermaid-\_r_3s5\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3s5\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_3s5\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3s5\_ .noteText,#chatgpt-mermaid-\_r_3s5\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_3s5\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3s5\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3s5\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3s5\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_3s5\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_3s5\_ .actor-man circle,#chatgpt-mermaid-\_r_3s5\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_3s5\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3s5\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3s5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3s5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3s5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3s5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3s5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3s5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request resource reservationAtomically check available allowanceReservation grantedExecute bounded inferenceResponse and measured usageSettle reservation with actual usageRelease unused allowance

The budget controller must maintain appropriate concurrency and idempotency guarantees.

### **Reservation is not a provider-side spending guarantee**

An application can restrict new inference and set applicable generation limits.

But it cannot guarantee an exact absolute financial ceiling if unexpected provider charges, interrupted requests or previously admitted work remain unresolved.

Use conservative reservations, appropriate execution boundaries and reconciliation.

## **42. Interactive agent-run budget simulator**

Total run allowance ($)**$0.15**

Known consumed cost ($)**$0.06**

Outstanding reserved cost ($)**$0.03**

Next invocation reservation ($)**$0.04**

Consumed

**$0.06**

Reserved

**$0.03**

Available

**$0.06**

# **Next invocation eligible**

The modeled run has $0.06 available for the proposed reservation.Single-run budget illustration. Real admission must also satisfy tenant, organization, concurrency and authorization policies.

With the default values:

| Budget component         | Amount |
| ------------------------ | ------ |
| Run allowance            | $0.15  |
| Consumed                 | $0.06  |
| Already reserved         | $0.03  |
| Available                | $0.06  |
| Proposed next invocation | $0.04  |

The proposed invocation is eligible under this particular financial constraint.

## **43. What happens when the budget is exhausted?**

The runtime must have an explicit termination policy.

| Scenario                                  | Appropriate response                                    |
| ----------------------------------------- | ------------------------------------------------------- |
| Evidence collection complete              | Generate the answer within an available reserved budget |
| Optional search would exceed budget       | Skip unnecessary search                                 |
| Required information remains unavailable  | Return a qualified result or escalate                   |
| Background job exceeds allowance          | Defer or stop according to policy                       |
| Consequential operation outcome uncertain | Preserve reconciliation obligations                     |
| Tenant allocation exhausted               | Reject or defer new work                                |

Budget exhaustion must not cause the agent to invent missing evidence.

It also must not prevent required reconciliation of a potentially committed financial operation. Such obligations need separately designed resource and operational provisions.

# **Part IX — OpenTelemetry Usage Instrumentation**

## **44. GenAI usage attributes and metrics**

Recall the OpenTelemetry architecture from Lesson 3.1.

OpenTelemetry GenAI conventions define standardized resource-observation attributes, including model and token-usage information.

The GenAI conventions have moved into their own repository and continue to evolve. Older cache-specific attribute names may be deprecated, so instrumentation must be tied to a verified convention version.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://opentelemetry.io\&sz=32)

OpenTelemetry+1



### **Useful standardized attributes**

| Attribute                    | Purpose                      |
| ---------------------------- | ---------------------------- |
| `gen_ai.operation.name`      | Classify the GenAI operation |
| `gen_ai.provider.name`       | Identify the provider        |
| `gen_ai.request.model`       | Requested model              |
| `gen_ai.response.model`      | Reported response model      |
| `gen_ai.usage.input_tokens`  | Normalized input-token usage |
| `gen_ai.usage.output_tokens` | Output-token usage           |

Verify the selected convention's exact input-token semantics when translating provider data.

In particular, do not copy Claude's uncached input count into an inclusive total-input attribute if the applicable convention requires total input.

### **Application-specific accounting attributes**

```
app.usage.uncached_input_tokens
app.usage.cache_write_5m_tokens
app.usage.cache_write_1h_tokens
app.usage.cache_read_tokens
app.usage.thinking_tokens
app.usage.accounting_status
app.pricing.version
app.cost.estimated_usd
```

These names are illustrative application-defined attributes, not official standardized OpenTelemetry names.

## **45. Counters, histograms and gauges**

Different resource measurements require different metric instruments.

| Instrument | Suitable AI metric                    |
| ---------- | ------------------------------------- |
| Counter    | Total model requests                  |
| Counter    | Cumulative observed token consumption |
| Counter    | Total retry attempts                  |
| Histogram  | Input tokens per model invocation     |
| Histogram  | Cost per completed agent run          |
| Histogram  | Model invocation latency              |
| Gauge      | Outstanding reserved budget           |
| Gauge      | Remaining tenant allowance            |
| Gauge      | Current queued workload               |

### **Important financial qualification**

Monotonic cost counters are useful for gross observed expenditure.

If a financial ledger supports refunds, negative corrections or billing adjustments, those cannot simply be treated as ordinary positive counter increments.

Use an appropriate accounting record and derive net financial totals separately.

## **46. Instrumentation example**

The following reference implementation assumes the usage has already been normalized and validated.

```
from opentelemetry import trace, metricstracer = trace.get_tracer("banking.agent")meter = metrics.get_meter("banking.agent")token_counter = meter.create_counter(    "app.model.tokens",    unit="{token}",    description="Observed model token consumption")cost_histogram = meter.create_histogram(    "app.model.estimated_cost",    unit="USD",    description="Estimated inference cost per invocation")def observe_usage(    usage,    estimated_cost,    model,    workload):    attributes = {        "app.model": model,        "app.workload": workload    }    span = trace.get_current_span()    span.set_attribute(
```

The metric instrument names are application-defined.

This example is intended for one accepted accounting observation per execution attempt. A surrounding accounting controller must prevent replayed events from repeatedly incrementing the same resource counters.

Using floating-point values in operational metrics is acceptable for approximate monitoring. Preserve financial ledger values using suitable exact decimal or integer monetary representations.

This OpenTelemetry example was not executed during this lesson.

## **47. Telemetry cardinality**

Suppose the application produces metrics for:

```
10 models
20 tools
5 workload categories
4 outcome categories
```

A theoretical maximum of all combinations would be:

\\[ 10\times20\times5\times4=4,000 \\]

Now suppose every metric also includes a unique run ID.

If 100,000 runs occur, the number of distinct metric label sets could grow dramatically.

### **Choosing metric dimensions**

| Dimension               | Metric suitability                      |
| ----------------------- | --------------------------------------- |
| Model family            | Generally suitable                      |
| Approved tool name      | Generally suitable                      |
| Workload category       | Suitable                                |
| Outcome category        | Suitable                                |
| Cache category          | Suitable                                |
| Pricing version         | Controlled use                          |
| Tenant ID               | Depends on tenant count and sensitivity |
| Run ID                  | Prefer traces or ledger                 |
| Request ID              | Prefer traces or ledger                 |
| Raw prompt              | Unsuitable                              |
| Customer account number | Unsuitable                              |

High-cardinality identifiers can still be valuable in governed trace or accounting storage.

The appropriate storage and indexing design depends on the diagnostic purpose.

# **Part X — Privacy-Aware Telemetry**

## **48. Why usage telemetry does not require content capture**

Suppose engineers need to investigate a 40% increase in Claude expenditure.

The relevant evidence might include:

| Evidence                      | Necessary? |
| ----------------------------- | ---------- |
| Model identifier              | Yes        |
| Input-token count             | Yes        |
| Output-token count            | Yes        |
| Cache-read count              | Yes        |
| Number of model iterations    | Yes        |
| Prompt version                | Yes        |
| Customer's account balance    | No         |
| Complete conversation history | Usually no |
| Access credentials            | No         |

The team can often identify the economic regression without reading a customer's conversation.

This is the principle of **purpose-limited telemetry collection**.

## **49. Telemetry data classification**

An enterprise should classify diagnostic data according to its sensitivity and required use.

| Category                     | Examples                                             | Recommended handling                      |
| ---------------------------- | ---------------------------------------------------- | ----------------------------------------- |
| Operational metadata         | Model, duration, token counts                        | Ordinary governed telemetry               |
| Internal configuration       | Prompt and tool-contract versions                    | Internal restricted access as appropriate |
| Pseudonymous correlation     | Opaque run and tenant references                     | Controlled diagnostic access              |
| Confidential content         | Prompts, retrieved documents, tool responses         | Explicitly approved diagnostic workflows  |
| Highly sensitive information | Credentials, financial records, personal identifiers | Exclude from ordinary telemetry           |

The exact classification and retention policy belongs to the organization.

A token count can itself reveal aspects of workload activity, especially when combined with sensitive identifiers. Metadata is lower risk than raw content, not automatically risk-free.

## **50. Redaction, masking, pseudonymization and anonymization**

These mechanisms are related but distinct.

| Mechanism        | Example                                                                                     |
| ---------------- | ------------------------------------------------------------------------------------------- |
| Redaction        | Remove the account number entirely                                                          |
| Masking          | Display only the final four digits                                                          |
| Pseudonymization | Replace the identifier with a controlled opaque reference                                   |
| Tokenization     | Replace sensitive values with managed surrogate values                                      |
| Anonymization    | Transform data so individuals cannot reasonably be identified under the applicable standard |

### **Example diagnostic record**

Unsafe:

```
{
  "customer": "Synthetic Customer",
  "account_number": "EXAMPLE-123456789",
  "user_question": "Show my complete account details",
  "input_tokens": 12000
}
```

Minimized:

```
{
  "run_ref": "run-example-101",
  "workload": "account-inquiry",
  "input_tokens": 12000
}
```

The second record supports resource investigation without copying the underlying customer content.

Hashing an account identifier is not automatically anonymization. Predictable identifiers may be recoverable through guessing, and repeated hashes can remain linkable.

## **51. Source-side filtering versus Collector-side redaction**

**Preferred defense-in-depth design**

Minimize data before transmission, then apply additional protection within the telemetry infrastructure.

OpenTelemetry documents Collector processors that can restrict attributes and redact sensitive values.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://opentelemetry.io\&sz=32)

OpenTelemetry



These controls should supplement, not replace, source-side data minimization.

If a prohibited customer record has already reached an unauthorized Collector, removing it before forwarding to the final backend does not undo the original disclosure.

## **52. A privacy-aware telemetry policy**

```
telemetry_policy:
  version: metadata-only-v1

  default_content_capture: false

  allowed_metadata:
    - configuration_id
    - approved_model_id
    - workload_category
    - input_token_count
    - output_token_count
    - cache_read_count
    - cache_write_count
    - execution_duration
    - outcome_category

  restricted_metadata:
    - run_id
    - tenant_reference

  prohibited:
    - authorization_headers
    - access_tokens
    - raw_customer_records
    - unrestricted_prompts
    - unrestricted_tool_results
    - raw_checkpoint_state

  diagnostic_capture:
    requires_explicit_authorization: true
    restricted_destination: true
    bounded_retention: true
```

This is an illustrative application policy, not a ready-to-deploy OpenTelemetry configuration.

A real implementation must define type constraints, allowed values, processing boundaries, retention schedules and access permissions.

## **53. Why attribute allowlisting alone is insufficient**

Consider an approved telemetry attribute:

```
app.error.category
```

A developer accidentally assigns the full exception message:

```
Account EXAMPLE-123456789 could not be accessed
```

The field name is allowed, but its value contains potentially sensitive information.

A robust design validates both:

| Validation layer        | Example                        |
| ----------------------- | ------------------------------ |
| Attribute name          | Only approved fields           |
| Attribute type          | Integer token count            |
| Attribute value         | Approved outcome enumeration   |
| Attribute length        | Restrict uncontrolled strings  |
| Content classification  | Prevent confidential free text |
| Destination eligibility | Approved telemetry backend     |

Prefer fixed error categories:

```
RESOURCE_NOT_FOUND
AUTHORIZATION_DENIED
DEPENDENCY_TIMEOUT
SCHEMA_INVALID
```

over arbitrary exception messages in routine telemetry.

## **54. Privacy-aware diagnostic access**

Sometimes content-level debugging is necessary.

For example, a groundedness regression may require reviewing the retrieved passages and generated claims.

A controlled diagnostic workflow can use:

\#chatgpt-mermaid-\_r_3tf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3tf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3tf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3tf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3tf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3tf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3tf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3tf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3tf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3tf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3tf\_ p{margin:0;}#chatgpt-mermaid-\_r_3tf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tf\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tf\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3tf\_ .label text,#chatgpt-mermaid-\_r_3tf\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tf\_ .node rect,#chatgpt-mermaid-\_r_3tf\_ .node circle,#chatgpt-mermaid-\_r_3tf\_ .node ellipse,#chatgpt-mermaid-\_r_3tf\_ .node polygon,#chatgpt-mermaid-\_r_3tf\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .rough-node .label text,#chatgpt-mermaid-\_r_3tf\_ .node .label text,#chatgpt-mermaid-\_r_3tf\_ .image-shape .label,#chatgpt-mermaid-\_r_3tf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3tf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .rough-node .label,#chatgpt-mermaid-\_r_3tf\_ .node .label,#chatgpt-mermaid-\_r_3tf\_ .image-shape .label,#chatgpt-mermaid-\_r_3tf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3tf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3tf\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tf\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tf\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3tf\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3tf\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3tf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3tf\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3tf\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tf\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3tf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3tf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3tf\_ .icon-shape,#chatgpt-mermaid-\_r_3tf\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3tf\_ .icon-shape p,#chatgpt-mermaid-\_r_3tf\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3tf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3tf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3tf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3tf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3tf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3tf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3tf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3tf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3tf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3tf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3tf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3tf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .node rect,#chatgpt-mermaid-\_r_3tf\_ .node circle,#chatgpt-mermaid-\_r_3tf\_ .node ellipse,#chatgpt-mermaid-\_r_3tf\_ .node polygon,#chatgpt-mermaid-\_r_3tf\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3tf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3tf\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3tf\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3tf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3tf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incident identified throughmetadataDetermine whether contentis necessaryAuthorized diagnosticaccess?Continue metadata-onlyinvestigationRetrieve minimum requiredevidenceApply restricted access andminimizationConduct incident analysisRecord diagnostic accessApply retention and deletionpolicyNoYes

This keeps routine observability separate from exceptional content investigation.

A production tracing tool should not automatically expose every user's prompts to every engineer.

# **Part XI — Cost Diagnostics and Optimization**

## **55. Diagnosing an increase in inference expenditure**

Suppose the banking assistant's daily inference expenditure increases from $1,000 to $1,600.

The development team initially suspects a model-price increase.

However, the following hypothetical telemetry reveals several contributing changes.

| Metric                 | Baseline  | Candidate |
| ---------------------- | --------- | --------- |
| Daily business tasks   | 40,000    | 40,000    |
| Model calls per task   | 2.0       | 2.5       |
| Logical input per call | 6,000     | 7,500     |
| Output per call        | 500       | 650       |
| Token cache-read ratio | 70%       | 45%       |
| Model price schedule   | Unchanged | Unchanged |

Baseline index

Candidate index

04590135180TasksCalls/taskInput/callOutput/callCache reuseCost

Hypothetical normalized measurements. Baseline equals 100 for each metric. The displayed costs are illustrative observations, not a complete price-model calculation from the other values.

The expenditure increase may result from several interacting factors:

- More model calls per task.
- Larger input contexts.
- More generated tokens.
- Reduced cache reuse.
- Additional execution or recovery overhead.

The model's unit price did not change.

Optimizing price alone would miss the architectural regression.

## **56. Factor-based cost analysis**

A simplified inference-cost model is:

\\[ C\_{\text{daily}}= D\times M\times C\_{\text{call}} \\]

Where:

| Variable               | Meaning                      |
| ---------------------- | ---------------------------- |
| \\(D\\)                | Daily business tasks         |
| \\(M\\)                | Average model calls per task |
| \\(C\_{\text{call}}\\) | Average model-call cost      |

The average call cost depends on the token composition and applicable pricing.

When analyzing production data, stratify by model and workload or sum actual request costs. Multiplying unrelated averages across heterogeneous workloads can introduce estimation errors.

### **Diagnostic matrix**

| Observed change          | Recommended investigation                  |
| ------------------------ | ------------------------------------------ |
| More business tasks      | Workload growth                            |
| More calls per task      | Agent orchestration and termination        |
| More input per call      | Context assembly and tool catalogs         |
| More output per call     | Response length and thinking configuration |
| Lower cache-read ratio   | Prefix changes and reuse patterns          |
| Higher cache-write ratio | Expiration or unstable prompts             |
| More retry attempts      | Integration reliability                    |
| Higher unit price        | Model, platform or pricing change          |
| Lower acceptance yield   | Quality regressions and remediation        |

## **57. Cost per accepted business outcome**

This is one of the most important economic metrics for professional AI engineering.

Suppose two model configurations process 10,000 banking investigations.

| Metric                          | Configuration A | Configuration B |
| ------------------------------- | --------------- | --------------- |
| Execution cost                  | $240            | $290            |
| Accepted investigations         | 8,000           | 9,800           |
| Acceptance yield                | 80%             | 98%             |
| Cost per accepted investigation | $0.0300         | $0.0296         |

Configuration B costs more in total but has a slightly lower execution cost per accepted investigation.

If Configuration A also requires more manual remediation, its complete business cost may be significantly higher.

\\[ C\_{\text{accepted}} = \frac{\text{Total attributable cost}} {\text{Number of accepted outcomes}} \\]

All attempted execution costs, including rejected or incomplete outcomes, belong in the numerator when measuring the cohort's complete economic efficiency.

Otherwise, a system that frequently fails could appear artificially inexpensive.

## **58. Interactive workload economics simulator**

Daily business tasks**10,000**

Average model calls per task**3**

Average inference cost/call ($)**0.02**

Accepted outcomes (%)**95**

Tasks requiring human review (%)**10**

Average human-review cost ($)**1**

Inferenc&#x65;**$600**

Human revie&#x77;**$1,000**

Modeled daily cost

# **$1,600**

Accepted business tasks

# **9,500**

Inference cost per accepted task

# **$0.0632**

Combined cost per accepted task

# **$0.1684**

Hypothetical USD workload economics. Includes inference and selected human-review costs, not complete enterprise operating expenses.

With the default assumptions, daily inference costs $600, human review costs $1,000, and the combined modeled cost is approximately $0.1684 per accepted outcome.

This illustrates why reducing manual remediation can be more economically valuable than selecting a marginally cheaper model.

We will explore model routing and fleet-level cost optimization in greater depth in Domain 6.

# **Part XII — Practical Python Implementation**

## **59. Building a deterministic usage-accounting core**

We will now implement a compact accounting component using Python's standard library.

The objectives are to verify:

- Mutually exclusive token categories.
- Correct total-input calculation.
- Decimal-based cost calculation.
- Rejection of invalid token counts.
- Idempotent usage recording.
- Preservation of legitimate distinct attempts.
- Minimal telemetry projection.

The implementation uses synthetic data and a fixed illustrative pricing schedule.

It does not call the Claude API.

### **Step 1 — Define the normalized usage record**

```
from dataclasses import dataclass@dataclass(frozen=True)class Usage:    uncached: int    write5: int    write60: int    read: int    output: int    def __post_init__(self):        if any(            type(v) is not int or v < 0            for v in vars(self).values()        ):            raise ValueError(                "invalid count"            )    @property    def input_total(self):        return (            self.uncached            + self.write5            + self.write60            + self.read        )
```

### **Design explanation**

The record contains five mutually exclusive billable token categories.

The input total is derived rather than independently supplied.

This reduces the possibility of contradictory aggregate values.

The strict integer validation also rejects Boolean values, which otherwise behave as integers in Python.

## **60. Implementing decimal-based pricing**

```
from decimal import Decimal as DRATES = tuple(    map(        D,        [            "3",            "3.75",            "6",            "0.30",            "15"        ]    ))def cost(usage):    return sum(        (            D(value) * rate            for value, rate in zip(                vars(usage).values(),                RATES            )        ),        D(0)    ) / D(1000000)
```

This example matches the declared dataclass field order with the illustrative pricing tuple.

A production pricing implementation should use explicit named category mappings, effective price versions and validated provider-specific billing rules rather than depend on positional field alignment.

### **Example**

```
usage = Usage(    uncached=2000,    write5=2000,    write60=1000,    read=7000,    output=1500)assert usage.input_total == 12000assert cost(usage) == D("0.0441")
```

The result reproduces the worked accounting example from Section 21.

## **61. Implementing an idempotent usage ledger**

```
class Ledger:    def __init__(self):        self.records = {}    def add(self, key, usage):        if key in self.records:            if self.records[key] != usage:                raise ValueError(                    "conflict"                )            return False        self.records[key] = usage        return True    def total(self):        return sum(            map(                cost,                self.records.values()            ),            D(0)        )
```

The ledger distinguishes three conditions.

| Condition                                | Behavior         |
| ---------------------------------------- | ---------------- |
| New execution attempt                    | Record usage     |
| Identical replay                         | Ignore duplicate |
| Same identity, different finalized usage | Reject conflict  |

This is an in-memory sequential example. It does not provide durable storage, concurrent transaction protection or distributed idempotency.

## **62. Recording legitimate retry consumption**

```
ledger = Ledger()assert ledger.add(    "attempt-1",    usage)assert not ledger.add(    "attempt-1",    usage)assert ledger.add(    "attempt-2",    usage)assert ledger.total() == D("0.0882")
```

The second call is a duplicate event.

The third call represents another physical execution attempt.

The ledger counts two legitimate usage records.

## **63. Minimal telemetry projection**

```
def safe_event(usage):    return {        "input_total": usage.input_total,        "output_tokens": usage.output    }
```

The telemetry projection returns only numeric usage information.

```
event = safe_event(usage)assert event == {    "input_total": 12000,    "output_tokens": 1500}
```

This example avoids serializing an entire request, response or execution object into telemetry.

In production, a telemetry projector should also enforce appropriate metadata allowlists and controlled value types.

## **64. Negative verification scenarios**

### **Negative test A — invalid token count**

```
from dataclasses import replacetry:    replace(usage, read=-1)except ValueError:    passelse:    raise AssertionError(        "Negative token count accepted"    )
```

### **Negative test B — conflicting accounting record**

```
try:    ledger.add(        "attempt-1",        replace(            usage,            output=2000        )    )except ValueError:    passelse:    raise AssertionError(        "Conflicting usage accepted"    )
```

The example rejects changes to an already recorded final usage observation.

A complete production ledger would need a controlled adjustment mechanism for legitimate provider corrections.

## **65. Actual executed verification**

I executed the Python usage, cost and ledger implementation locally using the synthetic usage record and fixed decimal price schedule.

Checks executed

# **10**

Passed

# **10**

Failed

# **0**

Logical input total calculated correctly

Decimal cost equals $0.0441

Negative token count rejected

Boolean token count rejected

Initial usage record accepted

Identical replay ignored

Conflicting duplicate rejected

Distinct execution attempt recorded

Total ledger cost equals $0.0882

Telemetry projection contains only expected numeric fields

Actual local Python verification. No model inference, billing API or external telemetry service was involved.

### **Observed console output**

```
PASS input total
PASS cost
PASS negative rejected
PASS boolean rejected
PASS first record
PASS replay ignored
PASS conflict rejected
PASS distinct attempt recorded
PASS total
PASS metadata projection
10/10 passed
```

### **Verification limitations**

| Verified locally                     | Not established                       |
| ------------------------------------ | ------------------------------------- |
| Selected accounting invariants       | Complete provider usage normalization |
| Fixed decimal pricing                | Actual current model prices           |
| Sequential duplicate detection       | Distributed idempotency               |
| Distinct attempt accounting          | Actual provider retry charges         |
| Minimal numeric telemetry projection | Comprehensive privacy protection      |
| Synthetic ledger totals              | Provider financial reconciliation     |

The implementation does not include mixed-TTL response parsing, thinking-token breakdown validation, interrupted stream recovery, pricing-version resolution, durable persistence or atomic budget reservations.

The privacy test establishes only that the example projection contains the expected fields. It does not establish that an entire production telemetry pipeline is free of sensitive information.

# **Part XIII — Production Accounting Architecture**

## **66. Separating telemetry and accounting pipelines**

A mature architecture should avoid coupling accurate financial accounting to a best-effort span exporter.

Conceptual dual-pipeline design separating financial accounting from operational diagnostics.

### **Responsibility allocation**

| Component                 | Responsibility                            |
| ------------------------- | ----------------------------------------- |
| Provider adapter          | Normalize usage observations              |
| Usage validator           | Establish valid accounting semantics      |
| Price catalog             | Resolve applicable versioned rates        |
| Usage ledger              | Preserve attributable consumption         |
| Budget controller         | Reserve and settle resources              |
| Reconciliation process    | Compare application and provider reports  |
| Telemetry projector       | Select safe diagnostic metadata           |
| OpenTelemetry integration | Export supported operational observations |
| Analytics layer           | Calculate efficiency and workload trends  |

The architecture does not require every component to be a separate deployed microservice.

A small application may implement these as modules with one durable database.

## **67. Production observability dashboard design**

A resource dashboard should answer several different operational questions.

### **Illustrative daily overview**

Synthetic banking platform — daily operating snapshot

Inference expenditure

# **$1,800**

Provider-reported cost

# **$1,842**

Logical input volume

# **240M tokens**

Output volume

# **42M tokens**

Cache-read ratio

# **64%**

Attempt amplification

# **1.12×**

**Expenditure by workload**

Engineerin&#x67;**$750**

Dispute&#x73;**$480**

Complianc&#x65;**$320**

Customer servic&#x65;**$250**

Reconciliation exception

**Unresolved difference**

**$42**

All measurements are hypothetical. Token volumes alone do not establish the displayed cost without model- and category-specific pricing.

### **Required dashboard views**

| Dashboard               | Purpose                                 |
| ----------------------- | --------------------------------------- |
| Executive cost overview | Total expenditure and budget status     |
| Workload allocation     | Identify major spending categories      |
| Model efficiency        | Compare cost and accepted outcomes      |
| Cache performance       | Diagnose prefix reuse                   |
| Agent execution         | Identify excessive model iterations     |
| Retry accounting        | Identify repeated physical consumption  |
| Tenant budgets          | Monitor allocation and reservation      |
| Reconciliation          | Identify unknown and discrepant charges |
| Privacy governance      | Monitor telemetry-policy enforcement    |

## **68. Important production metrics**

| Metric                           | Diagnostic value                         |
| -------------------------------- | ---------------------------------------- |
| Logical input tokens             | Overall context consumption              |
| Uncached input tokens            | Ordinary input processing                |
| Cache-write tokens               | Repeated prefix creation                 |
| Cache-read tokens                | Reuse efficiency                         |
| Output tokens                    | Generation expenditure                   |
| Thinking-token proportion        | Supported reasoning-resource diagnostics |
| Tokens per model invocation      | Request efficiency                       |
| Model calls per run              | Agent execution efficiency               |
| Tokens per accepted task         | Business-level efficiency                |
| Estimated inference cost         | Near-real-time expenditure observation   |
| Reconciled provider cost         | Financial comparison                     |
| Cost per accepted task           | Complete workload economics              |
| Unknown usage rate               | Accounting completeness                  |
| Duplicate accounting records     | Delivery and processing reliability      |
| Budget reservation utilization   | Resource-planning effectiveness          |
| Reconciliation discrepancy       | Financial integrity                      |
| Prohibited telemetry-field count | Privacy-control effectiveness            |

The next lesson will establish how to translate appropriate operational measurements into service objectives and actionable alerts.

## **69. Proposed production acceptance matrix**

| ID      | Scenario                                        | Required behavior                                        |
| ------- | ----------------------------------------------- | -------------------------------------------------------- |
| USG-01  | Claude reports cache reads and writes           | Normalize mutually exclusive input categories            |
| USG-02  | Aggregate cache creation includes TTL breakdown | Avoid double-counting                                    |
| USG-03  | Thinking tokens included in output              | Do not add them again                                    |
| USG-04  | Streaming counters are cumulative               | Preserve final accounting once                           |
| USG-05  | Stream interrupted                              | Record incomplete usage                                  |
| USG-06  | Provider usage unavailable                      | Preserve unknown rather than zero                        |
| USG-07  | Invalid negative token count                    | Reject record                                            |
| USG-08  | Provider uses inclusive input totals            | Normalize without double-counting                        |
| COST-01 | Mixed cache durations                           | Apply applicable category-specific rates                 |
| COST-02 | Model-specific cache multiplier changes         | Resolve correct pricing                                  |
| COST-03 | Historical usage recalculated                   | Use applicable price version                             |
| COST-04 | Additional provider-tool fees occur             | Preserve applicable separate charges                     |
| LED-01  | Identical final record replayed                 | Deduplicate                                              |
| LED-02  | Distinct physical attempt recorded              | Preserve additional consumption                          |
| LED-03  | Conflicting final usage record arrives          | Apply correction or conflict policy                      |
| LED-04  | Accounting storage restarts                     | Recover durable records                                  |
| BUD-01  | Run budget exhausted                            | Prevent unauthorized additional inference                |
| BUD-02  | Tenant budget exhausted                         | Reject or defer applicable new work                      |
| BUD-03  | Concurrent reservations requested               | Prevent reservation oversubscription                     |
| BUD-04  | Actual cost below reservation                   | Release unused allowance                                 |
| BUD-05  | Consumption remains uncertain                   | Preserve unresolved reservation or accounting obligation |
| REC-01  | Application cost differs from provider report   | Record reconciliation discrepancy                        |
| REC-02  | Provider report delayed                         | Preserve pending status                                  |
| PRIV-01 | Raw prompt supplied to telemetry projector      | Exclude prohibited content                               |
| PRIV-02 | Allowed attribute contains unapproved free text | Reject or sanitize value                                 |
| PRIV-03 | Collector receives sensitive metadata           | Apply configured secondary protections                   |
| PRIV-04 | Unauthorized user requests diagnostic content   | Deny access                                              |
| OBS-01  | Multiple spans describe the same inference      | Avoid duplicate consumption                              |
| OBS-02  | Run identifier supplied as metric label         | Enforce appropriate cardinality policy                   |

The ten executed local checks cover selected token-validation, cost-calculation, duplicate-record and metadata-projection properties.

The broader matrix remains proposed production verification scope.

# **Part XIV — Enterprise Banking Case Study**

## **70. Multi-tenant AI cost-governance platform**

Consider a bank with four departments sharing Claude-based infrastructure.

| Tenant             | Primary objective                 | Principal cost driver               |
| ------------------ | --------------------------------- | ----------------------------------- |
| Customer service   | Fast policy and account inquiries | High request volume                 |
| Dispute operations | Accurate investigations           | Multi-turn model and tool execution |
| Compliance         | Process document collections      | Large input volume                  |
| Engineering        | Accelerate software delivery      | Long context, tools and reasoning   |

The organization requires:

- Independent departmental cost attribution.
- Controlled monthly resource budgets.
- Accurate request and run consumption records.
- Prompt-cache efficiency monitoring.
- Financial reconciliation.
- Confidentiality-preserving diagnostics.
- Prevention of uncontrolled agent iterations.

### **Proposed enterprise architecture**

\#chatgpt-mermaid-\_r_3vg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3vg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3vg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3vg\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3vg\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3vg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3vg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3vg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3vg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3vg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3vg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vg\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3vg\_ p{margin:0;}#chatgpt-mermaid-\_r_3vg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vg\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vg\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3vg\_ .label text,#chatgpt-mermaid-\_r_3vg\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vg\_ .node rect,#chatgpt-mermaid-\_r_3vg\_ .node circle,#chatgpt-mermaid-\_r_3vg\_ .node ellipse,#chatgpt-mermaid-\_r_3vg\_ .node polygon,#chatgpt-mermaid-\_r_3vg\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3vg\_ .rough-node .label text,#chatgpt-mermaid-\_r_3vg\_ .node .label text,#chatgpt-mermaid-\_r_3vg\_ .image-shape .label,#chatgpt-mermaid-\_r_3vg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3vg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3vg\_ .rough-node .label,#chatgpt-mermaid-\_r_3vg\_ .node .label,#chatgpt-mermaid-\_r_3vg\_ .image-shape .label,#chatgpt-mermaid-\_r_3vg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3vg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3vg\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vg\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vg\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3vg\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3vg\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3vg\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3vg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3vg\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3vg\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3vg\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vg\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3vg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3vg\_ .icon-shape,#chatgpt-mermaid-\_r_3vg\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3vg\_ .icon-shape p,#chatgpt-mermaid-\_r_3vg\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3vg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3vg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3vg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3vg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3vg\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3vg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3vg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3vg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3vg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3vg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3vg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3vg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3vg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3vg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3vg\_ .node rect,#chatgpt-mermaid-\_r_3vg\_ .node circle,#chatgpt-mermaid-\_r_3vg\_ .node ellipse,#chatgpt-mermaid-\_r_3vg\_ .node polygon,#chatgpt-mermaid-\_r_3vg\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3vg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3vg\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3vg\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3vg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking departmentsTrusted identity andworkload routingHierarchical budgetadmissionAgent execution runtimeModel provider adaptersClaude and approved modelservicesNormalized usageobservationsDurable usage ledgerSafe telemetry projectionVersioned cost calculatorBudget settlementProvider reconciliationOpenTelemetry pipelineOperational dashboardsFinancial and tenant reports

### **Architecture decisions**

| Concern               | Proposed decision                        |
| --------------------- | ---------------------------------------- |
| Token usage           | Provider-specific normalization          |
| Pricing               | Versioned applicable price catalog       |
| Financial accuracy    | Decimal-based durable accounting         |
| Duplicate prevention  | Stable physical-attempt identity         |
| Tenant attribution    | Trusted application identity             |
| Budget control        | Hierarchical atomic reservation          |
| Cache optimization    | Measure actual reads, writes and savings |
| Telemetry             | Metadata-only by default                 |
| Sensitive diagnostics | Explicitly authorized access             |
| Provider comparison   | Periodic financial reconciliation        |

The primary design objective is not simply to reduce expenditure.

It is to ensure that the organization understands and controls consumption while preserving required business quality and confidentiality.

## **71. Architecture alternatives**

| Dimension                 | Trace-derived accounting    | Dedicated usage ledger       | Combined architecture        |
| ------------------------- | --------------------------- | ---------------------------- | ---------------------------- |
| Initial implementation    | Simple                      | Moderate                     | Moderate                     |
| Financial completeness    | Weak if sampled or lossy    | Stronger with durable design | Stronger                     |
| Operational investigation | Strong                      | Limited                      | Strong                       |
| Duplicate prevention      | Requires careful processing | Explicit accounting contract | Explicit accounting contract |
| Provider reconciliation   | Difficult                   | Supported                    | Supported                    |
| Privacy exposure          | Depends on trace content    | Can remain metadata-only     | Independently governed       |
| Budget enforcement        | Usually limited             | Directly integrated          | Directly integrated          |

For the enterprise banking scenario, the combined architecture is preferable.

For a small prototype, a simple usage record and console metrics may be sufficient initially.

Scale the infrastructure according to demonstrated requirements rather than automatically introducing a distributed financial-accounting platform.

# **Part XV — Applying the Lesson to Our Projects**

## **72. Universal Agent Harness — resource accounting architecture**

Universal Agent Harness should expose reliable, normalized resource-consumption evidence without becoming a mandatory enterprise billing platform.

Conceptual responsibility mapping. It does not introduce new mandatory packages or public run states.

### **Recommended responsibility allocation**

| Capability                            | Architectural boundary                      |
| ------------------------------------- | ------------------------------------------- |
| Logical model-invocation identity     | Kernel                                      |
| Execution-attempt identity            | Kernel                                      |
| Normalized usage evidence             | Kernel contract and provider adapter        |
| Provider-specific cache semantics     | Provider adapter                            |
| Run-level execution budgets           | Kernel configuration                        |
| Run termination policy                | Kernel                                      |
| Pricing catalog                       | Application or optional integration         |
| Organization financial ledger         | Application                                 |
| Tenant financial allocation           | Application                                 |
| Cross-provider billing reconciliation | Application infrastructure                  |
| Privacy-aware telemetry export        | Optional integration and application policy |

### **Critical design principle**

The kernel should establish resource-consumption semantics independently of a particular provider's pricing model.

For example, changing Claude cache-read pricing should not require changing the agent run lifecycle.

The established baseline remains unchanged:

- Python-first developer-facing SDK.
- Model-agnostic kernel.
- Exactly 13 public run states.
- Immutable effective configuration pinned per run.
- Mandatory kernel tool policy gate.
- Optional durable execution and recovery.
- No built-in subagents.
- No managed Agent Profile Registry.

The existing 57 development steps, 171 step requirements and 114 POS/NEG acceptance identifiers also remain unchanged.

## **73. CoreBase DevFlow — engineering token and context efficiency**

This lesson is especially relevant to the CoreBase DevFlow context harness and Skill execution architecture.

An engineering Skill may consume excessive tokens because it repeatedly loads unrelated documents, previous Skill instructions or complete repository contents.

### **Illustrative Skill token-consumption breakdown**

Unoptimized tokens

Scoped context tokens

05K10K15K20KSkill instructionsPrior Skill historyProject documentsSource codeTool definitionsTask input

Hypothetical engineering context comparison, not measured CoreBase DevFlow repository performance.

| Context component      | Unoptimized | Scoped     |
| ---------------------- | ----------- | ---------- |
| Skill instructions     | 5,000       | 1,800      |
| Previous Skill history | 8,000       | 0          |
| Project documents      | 18,000      | 6,000      |
| Source code            | 12,000      | 5,000      |
| Tool definitions       | 4,000       | 2,500      |
| Task input             | 1,000       | 1,000      |
| **Total**              | **48,000**  | **16,300** |

The hypothetical reduction is approximately 66%.

However, token reduction is acceptable only if the scoped context still contains every requirement and dependency necessary for correct engineering execution.

### **Recommended DevFlow resource-observation contract**

```
{
  "skill_ref": "engineering-capability-example",
  "skill_version": "v4",
  "run_ref": "engineering-run-example",
  "context": {
    "selected_artifacts": 8,
    "estimated_input_tokens": 16300,
    "previous_skill_history_loaded": false
  },
  "usage": {
    "observed_input_tokens": null,
    "observed_output_tokens": null,
    "accounting_status": "not_available"
  },
  "verification": {
    "artifact_contract": "pending",
    "behavioral_equivalence": "pending"
  }
}
```

This example deliberately preserves unavailable usage and unexecuted verification as unknown or pending.

Not every coding-agent host exposes the same token or cost telemetry. DevFlow should not fabricate usage measurements when the host does not make them available.

### **Recommended optimization hierarchy**

| Priority | Engineering approach                                           |
| -------- | -------------------------------------------------------------- |
| 1        | Resolve known artifact paths and identifiers deterministically |
| 2        | Load only required artifact sections or fields                 |
| 3        | Isolate Skill execution context                                |
| 4        | Keep stable instructions cache-compatible                      |
| 5        | Avoid unnecessary tool definitions                             |
| 6        | Bound search and execution iterations                          |
| 7        | Measure actual usage where the host supports it                |
| 8        | Verify artifact correctness and behavioral equivalence         |

Continue treating Deep Refactored V4 as the authoritative CoreBase DevFlow baseline.

Introduce additional accounting or context infrastructure only when measurements and dependency analysis demonstrate concrete benefits.

No Universal Agent Harness or CoreBase DevFlow repository files were inspected or modified during this lesson.

## **74. Architecture Decision Record**

### **ADR-CCDV-D3-002 — Normalized resource accounting and privacy-aware telemetry**

| Field                  | Decision                                                                                                           |
| ---------------------- | ------------------------------------------------------------------------------------------------------------------ |
| Status                 | Proposed instructional decision                                                                                    |
| Context                | Agent execution consumes model, cache, tool and infrastructure resources across multiple requests and tenants      |
| Decision               | Separate authoritative usage accounting from best-effort diagnostic telemetry                                      |
| Usage normalization    | Preserve mutually exclusive provider-specific billable categories                                                  |
| Pricing                | Apply versioned model, platform and execution-mode pricing                                                         |
| Duplicate handling     | Deduplicate accounting observations without discarding legitimate attempts                                         |
| Attribution            | Correlate request, run, workload and trusted tenant identities                                                     |
| Budget enforcement     | Reserve, settle and reconcile resource allowances                                                                  |
| Privacy                | Default to minimized metadata and controlled diagnostic access                                                     |
| Alternatives           | Trace-only accounting, provider reports only, combined ledger and telemetry                                        |
| Rationale              | Improve financial integrity, cost diagnostics and resource control without unnecessary content capture             |
| Evidence               | Ten local synthetic Python checks passed                                                                           |
| Remaining verification | Live usage integration, durable accounting, distributed reservations, financial reconciliation and privacy testing |

This is a teaching ADR, not an approved production architecture decision.

# **Part XVI — CCDV-P Examination Preparation**

## **75. Common engineering anti-patterns**

| Anti-pattern                                                  | Better architecture                            |
| ------------------------------------------------------------- | ---------------------------------------------- |
| Treat Claude `input_tokens` as complete input                 | Include separate cache categories              |
| Add thinking tokens to total output                           | Preserve inclusive output semantics            |
| Add aggregate cache writes to TTL-specific writes             | Avoid overlapping categories                   |
| Sum cumulative streaming usage                                | Use final assembled usage                      |
| Estimate billed output from visible text                      | Use provider-reported consumption              |
| Hardcode cache reads at 0.1× for every model                  | Resolve applicable model-specific pricing      |
| Assume high cache-hit rate guarantees savings                 | Measure token reuse and net cost               |
| Ignore cache-write premiums                                   | Include creation costs                         |
| Change stable prompt prefixes unnecessarily                   | Preserve reusable context                      |
| Use current prices for historical consumption                 | Resolve effective price versions               |
| Treat missing usage as zero                                   | Preserve unknown accounting status             |
| Count application, SDK and provider spans separately          | Establish authoritative usage source           |
| Deduplicate all retries                                       | Preserve genuine physical attempts             |
| Rely exclusively on sampled telemetry for billing             | Use durable accounting records                 |
| Calculate costs using ungoverned floating-point ledger values | Use appropriate exact monetary representation  |
| Allocate provider costs directly to assumed tenants           | Preserve trusted application attribution       |
| Check budgets without reservations                            | Prevent concurrent oversubscription            |
| Optimize cost per API request only                            | Measure cost per accepted outcome              |
| Record all prompts for cost analysis                          | Prefer metadata-only instrumentation           |
| Assume hashing guarantees anonymity                           | Apply appropriate privacy classification       |
| Rely exclusively on Collector redaction                       | Minimize data before export                    |
| Use unique request IDs as metric labels                       | Control cardinality                            |
| Assume local accounting tests establish production readiness  | Verify actual billing and distributed behavior |

## **76. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                           | Correct engineering reasoning                            |
| ------------------------------------------------------- | -------------------------------------------------------- |
| Claude reports input, cache creation and cache reads    | Sum mutually exclusive input categories                  |
| Thinking-token breakdown is available                   | Treat it as part of inclusive output usage               |
| Five-minute and one-hour writes occur together          | Price the categories separately                          |
| Streaming output counts are 100, 250 and 400            | Use final cumulative count of 400                        |
| First inference is more expensive with caching          | Recognize cache-write premium                            |
| Cache-hit rate is high but savings are low              | Inspect token-level cache coverage and output costs      |
| Cache reuse decreases after prompt deployment           | Inspect changes to stable prefixes                       |
| Different models have different cache-read prices       | Use model-specific pricing                               |
| Same inference appears in several telemetry spans       | Deduplicate accounting semantics                         |
| One accounting event arrives twice                      | Apply idempotent record processing                       |
| Two physical attempts genuinely execute                 | Preserve both eligible charges                           |
| API connection times out before usage is returned       | Record incomplete or unknown consumption                 |
| Tenant exceeds its allocated budget                     | Apply trusted hierarchical budget enforcement            |
| Multiple workers admit requests simultaneously          | Use atomic reservation                                   |
| Cheaper model causes more failed business tasks         | Compare cost per accepted outcome                        |
| Provider invoice exceeds application estimate           | Reconcile scope, pricing and missing usage               |
| Model expenditure increases with unchanged price        | Inspect workload volume, context, iterations and retries |
| Metric labels contain unique customer IDs               | Reduce cardinality and privacy exposure                  |
| Cost investigation does not require raw prompts         | Collect minimized metadata                               |
| Sensitive content is removed only after external export | Apply source-side protection                             |
| Required cache billing breakdown is unavailable         | Preserve uncertainty or reconcile                        |
| Local ledger passes tests                               | Continue actual provider and production verification     |

## **77. High-value distinctions**

| Do not confuse                                    | Correct distinction                                               |
| ------------------------------------------------- | ----------------------------------------------------------------- |
| Token estimate and actual usage                   | Preflight prediction versus measured consumption                  |
| Logical input and uncached input                  | Complete model input versus one billing category                  |
| Cache creation and cache read                     | Initial reusable storage versus subsequent reuse                  |
| Request cache-hit rate and token cache-read ratio | Frequency versus reused input proportion                          |
| Cache-read ratio and cost savings                 | Token volume versus priced economic effect                        |
| Visible response and billed output                | User-facing text versus inclusive generated consumption           |
| Thinking tokens and additional output charges     | Component of output versus separate billing total                 |
| Model request and agent run                       | Individual inference versus complete task                         |
| Logical invocation and physical attempt           | Intended operation versus execution attempt                       |
| Duplicate event and repeated inference            | Replayed observation versus genuine resource consumption          |
| Provisional cost and reconciled cost              | Application estimate versus verified financial comparison         |
| Usage ledger and telemetry backend                | Accounting persistence versus diagnostic infrastructure           |
| Budget observation and enforcement                | Detect consumption versus control admission                       |
| Available budget and total budget                 | Remaining uncommitted allowance versus original allocation        |
| Provider workspace and tenant                     | Administrative grouping versus business identity                  |
| Cost per attempt and cost per accepted task       | Raw processing expense versus economic outcome                    |
| Redaction and pseudonymization                    | Removal versus controlled replacement                             |
| Pseudonymization and anonymization                | Reduced direct identifiability versus stronger non-identification |
| Attribute allowlist and value safety              | Permitted field names versus permitted content                    |

## **78. Official technical references**

| Reference                                                                                                                                | Learning purpose                                |
| ---------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| [Claude pricing](https://platform.claude.com/docs/en/about-claude/pricing?utm_source=chatgpt.com)                                        | Model and feature-specific pricing              |
| [Claude prompt caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching?utm_source=chatgpt.com)                     | Cache usage, TTLs and billing categories        |
| [Claude thinking](https://platform.claude.com/docs/en/build-with-claude/thinking?utm_source=chatgpt.com)                                 | Reasoning-token consumption                     |
| [Steering thinking and cost](https://platform.claude.com/docs/en/build-with-claude/thinking-steering-and-cost?utm_source=chatgpt.com)    | Thinking usage breakdown                        |
| [Claude token counting](https://platform.claude.com/docs/en/build-with-claude/token-counting?utm_source=chatgpt.com)                     | Pre-execution input estimation                  |
| [Claude streaming messages](https://platform.claude.com/docs/en/build-with-claude/streaming?utm_source=chatgpt.com)                      | Streaming usage semantics                       |
| [Claude Usage and Cost Analytics API](https://platform.claude.com/docs/en/manage-claude/usage-cost-analytics-api?utm_source=chatgpt.com) | Organization-level reporting and reconciliation |
| [Claude legacy Usage and Cost API](https://platform.claude.com/docs/en/manage-claude/usage-cost-api?utm_source=chatgpt.com)              | Existing usage-report integrations              |
| [OpenTelemetry GenAI semantic conventions](https://github.com/open-telemetry/semantic-conventions-genai?utm_source=chatgpt.com)          | Standardized generative AI observations         |
| [OpenTelemetry Collector security practices](https://opentelemetry.io/docs/security/config-best-practices/?utm_source=chatgpt.com)       | Telemetry filtering and redaction               |
| [OpenTelemetry sensitive-data handling](https://opentelemetry.io/docs/security/handling-sensitive-data/?utm_source=chatgpt.com)          | Privacy-aware instrumentation                   |

The Claude token categories, cache-pricing rules, thinking-token accounting, streaming semantics and reporting interfaces were checked against available official documentation.

All banking workloads, example prices, cost thresholds, dashboards and architectural decisions in this lesson are instructional assumptions. Ten local Python accounting checks were actually executed. Live Claude usage collection, real billing reconciliation, distributed budget enforcement and production telemetry privacy remain unverified.

## **79. Lesson summary**

**Token accounting**

Preserve mutually exclusive input categories and inclusive output totals.

**Prompt-cache accounting**

Distinguish cache writes, reads, durations and actual savings.

**Thinking-token consumption**

Measure billed reasoning without double-counting output.

**Versioned pricing**

Apply the appropriate model, platform and historical price configuration.

**Usage normalization**

Translate provider-specific accounting semantics accurately.

**Cost attribution**

Associate consumption with trusted requests, runs and workloads.

**Idempotent accounting**

Deduplicate observations while preserving legitimate execution attempts.

**Budget enforcement**

Reserve and settle resources within hierarchical constraints.

**Financial reconciliation**

Compare application estimates with provider-reported consumption.

**Privacy-aware telemetry**

Collect only necessary information and govern diagnostic access.

**Business economics**

Optimize cost per accepted outcome rather than raw token prices alone.

### **Final professional developer decision rule**

**Estimate consumption → Check hierarchical budgets → Reserve resources → Execute bounded inference → Capture measured usage → Normalize billable categories → Resolve applicable pricing → Persist idempotent accounting → Settle reservations → Export minimized telemetry → Reconcile provider charges → Optimize cost per accepted outcome.**

The most important principles to retain:

**Visible output ≠ billed output.**

**Uncached input ≠ total logical input.**

**Cache-hit rate ≠ economic savings.**

**Unknown usage ≠ zero usage.**

**Duplicate observation ≠ duplicate inference.**

**Sampled telemetry ≠ financial ledger.**

**Cost per request ≠ cost per accepted outcome.**

**Telemetry visibility ≠ permission to disclose sensitive content.**

A professional AI developer builds systems whose resource consumption is measurable, attributable, controllable and economically justified without unnecessarily exposing confidential information.

# **CCDV-P learning progress**

**Overall curriculum**

# **19/54 · 35.2%**

Phase 0 — Developer Foundations

4/4

Domain 1 — Advanced Agent Architecture

6/6

Domain 2 — Production Integration

7/7

Domain 3 — Observability and Monitoring

2/4

Domain 4 — Debugging and Incident Response

0/3

Domain 5 — Evaluation Engineering

0/5

Domain 6 — Cost and Latency Optimization

0/4

Domain 7 — Runtime Guardrails and Security

0/5

Domain 8 — Agent Fleet Operations

0/6

Architecture Labs

0/8

Enterprise Capstones

0/2

**Domain 3 — Observability and Production Monitoring**

50% completed · 12% examination weight in the established roadmap

3.1 — Distributed Agent and Tool Tracing

3.2 — Token, Cache, Cost and Privacy-Aware Telemetry

3.3 — SLIs, SLOs, Drift Detection and Alert Design

3.4 — Sampling, Aggregation and Failure-Cohort Analysis

Progress represents completed instructional walkthroughs, not independently demonstrated certification proficiency.

**Lesson 3.2 complete.**

## **Next: Lesson 3.3 — SLIs, SLOs, Drift Detection and Alert Design**

We will cover:

- Service Level Indicators (SLIs), Service Level Objectives (SLOs) and Service Level Agreements (SLAs).
- AI-specific availability, correctness, latency and grounding objectives.
- Technical success versus business success indicators.
- Error budgets and burn-rate calculations.
- P50, P95 and P99 latency.
- Quality, behavioral, retrieval and workload drift.
- Statistical baselines and anomaly detection.
- Static versus dynamic alert thresholds.
- Multi-window burn-rate alerting.
- Alert fatigue, severity and escalation.
- Production dashboards and actionable operational signals.
- Enterprise banking service-reliability architecture.
- Practical Python SLO and alert-policy implementation.
