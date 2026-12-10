---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 2.3 — Rate Limits, Token Throughput, Queues and Backpressure**

**CCDV-P · Domain 2 — Production Integration, Reliability and Knowledge Grounding · Lesson 13/54**

**Core principle:** A production AI system must regulate the amount of work entering its execution pipeline according to the capacity of its model providers, integration services and internal infrastructure.

A reliable agent does not simply send every request immediately and retry whenever the provider returns an error. It proactively manages request admission, token consumption, concurrency, queues and workload priorities.

In Lesson 2.2, we studied how to recover when dependencies fail. In this lesson, we study how to prevent excessive demand from creating those failures in the first place.

## **1. Lesson objectives**

| Competency            | Engineering outcome                                         |
| --------------------- | ----------------------------------------------------------- |
| API rate limits       | Understand provider-imposed capacity restrictions           |
| RPM, ITPM and OTPM    | Manage request and token throughput independently           |
| Concurrency           | Bound simultaneous in-flight operations                     |
| Token bucket          | Implement burst-aware rate limiting                         |
| Leaky bucket          | Regulate outgoing request flow                              |
| Admission control     | Decide whether incoming work can be accepted                |
| Queue management      | Buffer temporary demand safely                              |
| Backpressure          | Prevent upstream producers from overwhelming consumers      |
| Load shedding         | Reject excess work before system instability                |
| Tenant fairness       | Prevent one customer from exhausting shared capacity        |
| Prompt caching        | Understand its relationship with token throughput           |
| Adaptive concurrency  | Adjust execution capacity according to operational evidence |
| Capacity verification | Test overload and recovery behavior                         |

Our primary example is a multi-tenant enterprise banking AI gateway that supports customer inquiries, dispute investigations, document analysis and background compliance processing.

# **Part I — Rate Limits and Token Throughput**

## **2. Why AI applications require specialized capacity management**

Traditional API applications frequently regulate traffic according to the number of requests.

LLM applications are more complicated because different requests can consume dramatically different computational resources.

Consider three requests submitted to the same Claude model.

**Request A — Classify an inquiry**

Input tokens

**1,000**

Output tokens

**100**

**Request B — Investigate a dispute**

Input tokens

**15,000**

Output tokens

**2,000**

**Request C — Analyze financial documents**

Input tokens

**80,000**

Output tokens

**8,000**

Illustrative request sizes, not measured Claude API usage.

All three operations count as one API request each.

However, the document-analysis request consumes 80 times more input tokens than the classification request.

A request-count limiter alone cannot adequately regulate this workload.

### **Additional complexity in agent applications**

One user request can generate several model invocations and external tool operations.

\#chatgpt-mermaid-\_r_5vv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5vv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5vv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5vv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5vv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5vv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5vv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5vv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5vv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5vv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5vv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5vv\_ p{margin:0;}#chatgpt-mermaid-\_r_5vv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5vv\_ .label text,#chatgpt-mermaid-\_r_5vv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vv\_ .node rect,#chatgpt-mermaid-\_r_5vv\_ .node circle,#chatgpt-mermaid-\_r_5vv\_ .node ellipse,#chatgpt-mermaid-\_r_5vv\_ .node polygon,#chatgpt-mermaid-\_r_5vv\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5vv\_ .rough-node .label text,#chatgpt-mermaid-\_r_5vv\_ .node .label text,#chatgpt-mermaid-\_r_5vv\_ .image-shape .label,#chatgpt-mermaid-\_r_5vv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5vv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5vv\_ .rough-node .label,#chatgpt-mermaid-\_r_5vv\_ .node .label,#chatgpt-mermaid-\_r_5vv\_ .image-shape .label,#chatgpt-mermaid-\_r_5vv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5vv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5vv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5vv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5vv\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_5vv\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_5vv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_5vv\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_5vv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5vv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5vv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5vv\_ .icon-shape,#chatgpt-mermaid-\_r_5vv\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_5vv\_ .icon-shape p,#chatgpt-mermaid-\_r_5vv\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_5vv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5vv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_5vv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5vv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5vv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5vv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5vv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5vv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5vv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5vv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5vv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5vv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5vv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5vv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5vv\_ .node rect,#chatgpt-mermaid-\_r_5vv\_ .node circle,#chatgpt-mermaid-\_r_5vv\_ .node ellipse,#chatgpt-mermaid-\_r_5vv\_ .node polygon,#chatgpt-mermaid-\_r_5vv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5vv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5vv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5vv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5vv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}One user requestModel planningTransaction lookupPolicy retrievalModel reasoningAdditional investigationFinal model synthesis

One logical banking investigation might consume four model requests, six tool invocations and tens of thousands of tokens.

The gateway must account for both individual API calls and the complete agent execution.

**User requests, model requests, tool calls and token consumption are different capacity units.**

## **3. The three principal Claude API rate limits**

Claude's Messages API uses three important throughput dimensions.

# **RPM**

**Requests**

Requests per minute

# **ITPM**

**Input tokens**

Input tokens per minute

# **OTPM**

**Output tokens**

Output tokens per minute

| Limit | Controls                         | Typical bottleneck                              |
| ----- | -------------------------------- | ----------------------------------------------- |
| RPM   | Number of API requests           | High-frequency classification or short requests |
| ITPM  | Accounted input-token throughput | RAG, document analysis and large contexts       |
| OTPM  | Generated-token throughput       | Long responses, reasoning and code generation   |

A request must operate within all applicable limits.

The limits depend on the model class, account configuration, usage tier and deployment platform. Some models share rate-limit pools. Consult the actual account limits instead of hardcoding a universal Claude rate limit.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Illustrative organization limits**

For the following calculations, assume our banking gateway has these limits:

| Capacity dimension       | Hypothetical limit |
| ------------------------ | ------------------ |
| Requests per minute      | 600                |
| Input tokens per minute  | 1,200,000          |
| Output tokens per minute | 120,000            |

These are fictional planning limits, not Anthropic's current tier entitlements.

## **4. Rate limits versus other resource limits**

| Limit                | Scope                       | Example                   |
| -------------------- | --------------------------- | ------------------------- |
| Rate limit           | Consumption over time       | 600 requests/minute       |
| Concurrency limit    | Simultaneous work           | 20 active model calls     |
| Context-window limit | Individual model invocation | Maximum supported context |
| Output limit         | Individual response         | Configured `max_tokens`   |
| Spending limit       | Monetary consumption        | Monthly spending cap      |
| Tenant quota         | Allocated customer capacity | 100 requests/minute       |
| Execution budget     | Individual agent run        | Maximum 10 tool calls     |
| Queue capacity       | Pending work                | Maximum 200 waiting jobs  |

Increasing a context window does not increase ITPM.

Increasing concurrency does not increase provider throughput limits.

Increasing a monthly spending limit does not necessarily resolve a short-term rate restriction.

**Each capacity constraint has a different scope and requires a corresponding control.**

## **5. Calculating maximum sustainable throughput**

Suppose the average model invocation consumes:

- 6,000 accounted input tokens.
- 1,000 generated output tokens.

Using our hypothetical provider limits, we can calculate the throughput supported by each dimension.

### **Request capacity**

\\[ R\_{\text{RPM}}=600 \\]

### **Input-token capacity**

\\[ R\_{\text{input}}=\frac{1,200,000}{6,000}=200 \\]

### **Output-token capacity**

\\[ R\_{\text{output}}=\frac{120,000}{1,000}=120 \\]

The sustainable theoretical request throughput is constrained by the smallest of those values.

\\[ R\_{\max}= \min\left( RPM,\frac{ITPM}{\bar I},\frac{OTPM}{\bar O} \right) \\]

**Throughput ceiling by resource**

Request-count limit

**600 requests/min**

Input-token limit

**200 requests/min**

Output-token limit

**120 requests/min**

Binding constraint: output-token throughput

# **120 requests/min**

Theoretical steady-state throughput under fixed average consumption. Production traffic requires additional headroom.

Although the organization is allowed 600 requests per minute, the workload can sustain only approximately 120 model calls per minute under these assumptions.

Increasing the RPM limit would not solve this bottleneck.

### **Logical agent throughput**

Suppose each complete banking investigation requires four model calls.

The theoretical user-task throughput becomes:

\\[ R\_{\text{task}}=\frac{120}{4}=30 \\]

That is approximately 30 complete investigations per minute, before considering tool capacity, retries, workload variability and other overhead.

## **6. Interactive throughput capacity calculator**

**Provider capacity and workload profile**

Requests/min limit

**600**

Input tokens/min limit

**1,200,000**

Output tokens/min limit

**120,000**

Average accounted input per call

**6,000**

Average output per call

**1,000**

Model calls per agent task

**4**

Reserved capacity headroom (%)

**20**

**RPM**

600.0 calls/min

**ITPM**

200.0 calls/min

**OTPM — Bottleneck**

120.0 calls/min

Theoretical model throughput

# **120.0**

calls/min

Planned model throughput

# **96.0**

calls/min after reserve

Planned agent throughput

# **24.0**

tasks/min

Planned model throughput/hour

# **5,760**

Planning model based on average consumption. Does not guarantee throughput under short-window limits, shared quotas, bursts, retries or dependency failures.

Notice how increasing input size or output size can change which resource becomes the binding constraint.

Capacity optimization should focus on the actual bottleneck.

## **7. Cache-aware input-token rate limits**

This is an important connection to Lesson 1.6 — Cache-Safe Instructions and Large Tool Catalogs.

The current Claude API's default cache-aware ITPM accounting distinguishes three categories of input.

| Usage field                   | Meaning                  | Counts toward cache-aware ITPM? |
| ----------------------------- | ------------------------ | ------------------------------- |
| `input_tokens`                | Ordinary uncached input  | Yes                             |
| `cache_creation_input_tokens` | Input written into cache | Yes                             |
| `cache_read_input_tokens`     | Input reused from cache  | No                              |

Input-token consumption is estimated when a request begins and subsequently adjusted to reflect actual usage. Output throughput is based on tokens generated, rather than the requested `max_tokens` ceiling.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



The cache-aware rule is:

\\[ IT\_{\text{accounted}}=I+W \\]

However, the complete input context remains:

\\[ IT\_{\text{total}}=I+W+R \\]

Where \\(I\\) represents ordinary input, \\(W\\) cache writes and \\(R\\) cache reads.

### **Important workspace qualification**

Claude also supports workspace limiter types that count cached input. A workspace using such a limiter may restrict a request even when the organization's cache-aware limiter has sufficient capacity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude API Reference



Therefore, establish which limiter applies before calculating effective capacity.

## **8. Prompt caching as a throughput optimization**

Consider a banking assistant using a stable 20,000-token instruction and reference prefix, followed by 5,000 tokens of dynamic task information.

**First invocation — cache creation**

20,000 cache-write tokens

5,000

Active context

**25,000 tokens**

Accounted ITPM consumption

**25,000 tokens**

**Subsequent invocation — full prefix hit**

20,000 cache-read tokens

5,000

Active context

**25,000 tokens**

Accounted ITPM consumption

**5,000 tokens**

Assumes a cache-aware limiter and an eligible complete prefix hit.

With a hypothetical 1.2 million ITPM limit:

| Scenario                     | Accounted input per call | Input-limited throughput |
| ---------------------------- | ------------------------ | ------------------------ |
| No cache reuse               | 25,000                   | 48 calls/min             |
| Complete stable-prefix reuse | 5,000                    | 240 calls/min            |

This represents a fivefold improvement in the input-limited throughput ceiling.

But consider the complete capacity model from Section 5. If every call still generates 1,000 output tokens and the OTPM limit remains 120,000, actual theoretical throughput is capped at 120 calls per minute.

Caching improves one resource constraint. Another may become the bottleneck.

### **Operational implications**

A production scheduler should distinguish:

| Condition                         | Scheduling consideration          |
| --------------------------------- | --------------------------------- |
| Warm cache                        | Lower expected accounted input    |
| Cold cache                        | Reserve additional input capacity |
| Cache expiration                  | Expect new cache writes           |
| Instruction or tool changes       | Reassess prefix reuse             |
| Sudden deployment of a new prompt | Anticipate cold-cache demand      |
| Workspace counts cache reads      | Apply its stricter accounting     |

Do not reserve capacity based exclusively on an assumed perfect cache-hit rate.

## **9. Output-token throughput and local reservations**

A common misunderstanding is treating `max_tokens` as the number of output tokens already consumed by a request.

Suppose a model invocation specifies:

```
max_tokens = 8192
```

But the actual response generates 500 tokens.

The provider's documented OTPM accounting uses actual generation, not an automatic charge of 8,192 tokens against the output rate limit.

Nevertheless, an application may choose to reserve estimated or maximum output capacity locally before admitting a request.

These are two different mechanisms.

| Provider accounting                              | Application capacity reservation        |
| ------------------------------------------------ | --------------------------------------- |
| Measures actual generated tokens                 | Estimates future generation             |
| Enforced by the provider                         | Enforced by the gateway                 |
| Represents consumed throughput                   | Represents anticipated demand           |
| Cannot be controlled directly by the application | Can be configured according to workload |

A conservative reservation of `max_tokens` can reduce the risk of local oversubscription, but may also leave much of the available capacity unused.

An adaptive reservation based on observed output distributions can improve utilization, provided the gateway handles estimation errors.

For example, the gateway might reserve the historical P95 output size for each workload category and reconcile reservations against actual usage.

This is a proposed scheduling policy, not a Claude API requirement.

## **10. Token counting before admission**

Anthropic provides a token-counting interface to estimate input consumption before generating a model response.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Python reference implementation**

```
import osfrom anthropic import Anthropicclient = Anthropic()messages = [    {        "role": "user",        "content": "Investigate refund R-101."    }]count = client.messages.count_tokens(    model=os.environ["CLAUDE_MODEL"],    system=SYSTEM_INSTRUCTIONS,    tools=AUTHORIZED_TOOLS,    messages=messages)print(count.input_tokens)
```

The example assumes that `SYSTEM_INSTRUCTIONS` and `AUTHORIZED_TOOLS` have already been resolved by the application's context harness.

The count is useful for capacity planning but does not establish whether a subsequent generation will achieve a cache hit.

### **Recommended admission sequence**

\#chatgpt-mermaid-\_r_630\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_630\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_630\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_630\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_630\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_630\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_630\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_630\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_630\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_630\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_630\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_630\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_630\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_630\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_630\_ p{margin:0;}#chatgpt-mermaid-\_r_630\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_630\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_630\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_630\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_630\_ .label text,#chatgpt-mermaid-\_r_630\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_630\_ .node rect,#chatgpt-mermaid-\_r_630\_ .node circle,#chatgpt-mermaid-\_r_630\_ .node ellipse,#chatgpt-mermaid-\_r_630\_ .node polygon,#chatgpt-mermaid-\_r_630\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_630\_ .rough-node .label text,#chatgpt-mermaid-\_r_630\_ .node .label text,#chatgpt-mermaid-\_r_630\_ .image-shape .label,#chatgpt-mermaid-\_r_630\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_630\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_630\_ .rough-node .label,#chatgpt-mermaid-\_r_630\_ .node .label,#chatgpt-mermaid-\_r_630\_ .image-shape .label,#chatgpt-mermaid-\_r_630\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_630\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_630\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_630\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_630\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_630\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_630\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_630\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_630\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_630\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_630\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_630\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_630\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_630\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_630\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_630\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_630\_ .icon-shape,#chatgpt-mermaid-\_r_630\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_630\_ .icon-shape p,#chatgpt-mermaid-\_r_630\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_630\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_630\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_630\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_630\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_630\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_630\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_630\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_630\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_630\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_630\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_630\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_630\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_630\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_630\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_630\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_630\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_630\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_630\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_630\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_630\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_630\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_630\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_630\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_630\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_630\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_630\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_630\_ .node rect,#chatgpt-mermaid-\_r_630\_ .node circle,#chatgpt-mermaid-\_r_630\_ .node ellipse,#chatgpt-mermaid-\_r_630\_ .node polygon,#chatgpt-mermaid-\_r_630\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_630\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_630\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_630\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_630\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_630\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming model requestAssemble authorized contextEstimate complete inputtokensEstimate cache-aware inputconsumptionEstimate output consumptionCheck applicable capacitybudgetsCapacity available?Reserve and dispatchQueue, defer or rejectObserve actual usageReconcile local accountingYesNo

For very high-volume systems, calling a remote token-counting endpoint before every invocation may introduce unnecessary overhead.

Use reliable local estimates where appropriate, retain conservative margins, and periodically validate estimates against the provider's actual usage.

# **Part II — Rate-Limiting Algorithms**

## **11. Rate limiting — first principles**

Rate limiting controls how much work may be admitted over a specified period.

Consider an application with a capacity of 600 requests per minute.

A naïve implementation might assume that the application can send all 600 requests immediately at the beginning of each minute.

However, this could overwhelm the provider's instantaneous processing capacity.

Provider limits may be enforced over shorter intervals, and sudden traffic increases can trigger additional restrictions.

A production gateway therefore needs to regulate both sustained consumption and bursts.

### **Common rate-limiting algorithms**

| Algorithm              | Mechanism                                       | Main characteristic                |
| ---------------------- | ----------------------------------------------- | ---------------------------------- |
| Fixed window           | Count requests within fixed intervals           | Simple but permits boundary bursts |
| Sliding window log     | Track individual request timestamps             | Accurate but storage-intensive     |
| Sliding window counter | Approximate consumption across adjacent windows | Balanced accuracy and efficiency   |
| Token bucket           | Replenish capacity credits continuously         | Supports controlled bursts         |
| Leaky bucket           | Regulate work at a controlled outgoing rate     | Smooths traffic                    |

## **12. Fixed-window rate limiting**

A fixed-window limiter divides time into discrete intervals.

For example:

```
Maximum: 100 requests per minute

10:00:00–10:00:59 → Window 1
10:01:00–10:01:59 → Window 2
```

The limiter counts requests within each window and resets the counter when the next window begins.

### **Boundary-burst problem**

Up to 100 requests immediately before the boundary and another 100 immediately afterward can satisfy a fixed-window policy.

Although both windows comply individually, the downstream service may receive approximately 200 requests in a very short interval.

Fixed-window limiting can be appropriate for simple usage counters, but it is less suitable when smooth traffic and controlled bursts are important.

## **13. Sliding-window rate limiting**

A sliding window evaluates consumption relative to the current time rather than fixed calendar boundaries.

For example, at 10:01:15, a 60-second sliding window considers consumption between 10:00:15 and 10:01:15.

### **Comparison**

| Fixed window                  | Sliding window                |
| ----------------------------- | ----------------------------- |
| Resets at discrete boundaries | Moves continuously            |
| Simpler implementation        | More complex accounting       |
| Vulnerable to boundary bursts | Better boundary-burst control |
| Low storage overhead          | Depends on implementation     |

An exact sliding-window log might store timestamps for every admitted request.

At high throughput, the application may instead use approximate counters or another rate-limiting algorithm to reduce memory and computational overhead.

## **14. Token bucket — first principles**

The token-bucket algorithm is particularly useful for AI gateways because it supports sustained rates together with controlled bursts.

Imagine a bucket containing capacity credits.

Each admitted operation consumes credits. The bucket is replenished continuously at a configured rate.

### **Three important parameters**

| Parameter               | Meaning                                    |
| ----------------------- | ------------------------------------------ |
| Bucket capacity \\(B\\) | Maximum accumulated credits                |
| Refill rate \\(r\\)     | Credits added per second                   |
| Request cost \\(c\\)    | Credits consumed by a particular operation |

The available balance evolves according to:

\\[ b\_{\text{new}}=\min(B,b\_{\text{old}}+r\Delta t) \\]

An operation is admitted when:

\\[ b\_{\text{new}}\geq c \\]

After admission:

\\[ b\_{\text{remaining}}=b\_{\text{new}}-c \\]

If insufficient credits exist, the operation must wait, be deferred or be rejected according to policy.

## **15. Why token buckets are useful for LLM workloads**

A token bucket does not require every operation to have the same cost.

Consider an input-token bucket containing 100,000 credits.

| Request               | Estimated input cost | Balance after admission |
| --------------------- | -------------------- | ----------------------- |
| Initial balance       | —                    | 100,000                 |
| Classification        | 1,000                | 99,000                  |
| Dispute investigation | 15,000               | 84,000                  |
| Document analysis     | 80,000               | 4,000                   |

A fourth request requiring 10,000 input tokens cannot be admitted immediately.

The limiter must wait for sufficient capacity to replenish.

### **Interactive token-bucket simulator**

Bucket capacity**10,000**

Refill credits per second**2,000**

Cost per request**4,000**

Available capacity credits

**10,000 / 10,000**

Admitted requests

# **0**

Rejected admission attempts

# **0**

Submit requestAdvance 1 secondEarliest estimated admission, assuming no competing requests

**0.00 seconds**\
Bucket initialized

Reset simulationManual-time simulator. Credits represent local rate-limiting capacity, not additional model-generated tokens.

Try increasing the request cost above the bucket's maximum capacity.

Waiting longer will not solve that problem because the bucket can never accumulate enough credits.

The application must instead reduce the request size, change its approved allocation or reject it.

## **16. Leaky bucket — smoothing outgoing traffic**

A leaky-bucket shaper accepts work into a bounded buffer and releases it at a controlled rate.

### **Token bucket versus leaky-bucket shaping**

| Dimension         | Token bucket                                 | Leaky-bucket shaper            |
| ----------------- | -------------------------------------------- | ------------------------------ |
| Burst handling    | Allows accumulated credits to support bursts | Smooths outgoing traffic       |
| Waiting           | Depends on admission policy                  | Work may wait in a buffer      |
| Primary objective | Control average rate and burst allowance     | Control outgoing dispatch rate |
| AI use case       | RPM and token-throughput budgets             | Background request scheduling  |
| Main risk         | Excessively large burst capacity             | Queue latency and overflow     |

A production architecture can combine both.

For example, a token bucket determines whether provider capacity is available, while a paced scheduler regulates how rapidly admitted jobs are dispatched.

## **17. Multi-dimensional rate limiting**

Claude throughput cannot be managed using only one bucket.

A local gateway may maintain independent capacity buckets for requests, input tokens and estimated output tokens.

\#chatgpt-mermaid-\_r_63n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_63n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_63n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_63n\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_63n\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_63n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_63n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_63n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_63n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_63n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_63n\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63n\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_63n\_ p{margin:0;}#chatgpt-mermaid-\_r_63n\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63n\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63n\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63n\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_63n\_ .label text,#chatgpt-mermaid-\_r_63n\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63n\_ .node rect,#chatgpt-mermaid-\_r_63n\_ .node circle,#chatgpt-mermaid-\_r_63n\_ .node ellipse,#chatgpt-mermaid-\_r_63n\_ .node polygon,#chatgpt-mermaid-\_r_63n\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_63n\_ .rough-node .label text,#chatgpt-mermaid-\_r_63n\_ .node .label text,#chatgpt-mermaid-\_r_63n\_ .image-shape .label,#chatgpt-mermaid-\_r_63n\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_63n\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_63n\_ .rough-node .label,#chatgpt-mermaid-\_r_63n\_ .node .label,#chatgpt-mermaid-\_r_63n\_ .image-shape .label,#chatgpt-mermaid-\_r_63n\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_63n\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_63n\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63n\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63n\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_63n\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_63n\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_63n\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_63n\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_63n\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_63n\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_63n\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63n\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63n\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_63n\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_63n\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_63n\_ .icon-shape,#chatgpt-mermaid-\_r_63n\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_63n\_ .icon-shape p,#chatgpt-mermaid-\_r_63n\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_63n\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_63n\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_63n\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_63n\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_63n\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_63n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_63n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_63n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_63n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_63n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63n\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_63n\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_63n\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_63n\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_63n\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_63n\_ .node rect,#chatgpt-mermaid-\_r_63n\_ .node circle,#chatgpt-mermaid-\_r_63n\_ .node ellipse,#chatgpt-mermaid-\_r_63n\_ .node polygon,#chatgpt-mermaid-\_r_63n\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_63n\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_63n\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_63n\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_63n\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_63n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming Claude requestEstimate resource demandRPM bucketITPM bucketLocal output reservationbucketAll capacity checks pass?Atomically reserve capacityWait, defer or rejectDispatch requestYesNo

### **Example**

| Resource           | Available credits | Request demand | Eligible? |
| ------------------ | ----------------- | -------------- | --------- |
| Requests           | 10                | 1              | Yes       |
| Input tokens       | 5,000             | 8,000          | No        |
| Output reservation | 3,000             | 1,000          | Yes       |

The request must not be admitted because its input-token demand exceeds available capacity.

### **Atomic reservation**

A dangerous implementation consumes a request credit before checking whether enough input-token credits exist.

```
request_bucket.consume(1)if not input_bucket.has_capacity(8000):    return "rejected"
```

This can leak request capacity even though no request was dispatched.

A stronger implementation checks all required resources and reserves them as one atomic admission decision.

In a distributed gateway, the transaction or coordination mechanism must prevent multiple workers from simultaneously claiming the same capacity.

# **Part III — Concurrency and Queue Management**

## **18. Concurrency versus throughput**

Concurrency measures the number of operations currently in progress.

Throughput measures the number of operations completed per unit of time.

These concepts are related but not interchangeable.

Consider two workloads.

| Workload                 | Concurrent operations | Mean execution duration |
| ------------------------ | --------------------- | ----------------------- |
| A — Short classification | 10                    | 1 second                |
| B — Document analysis    | 10                    | 10 seconds              |

Under idealized steady-state conditions:

| Workload | Approximate throughput |
| -------- | ---------------------- |
| A        | 10 requests/second     |
| B        | 1 request/second       |

Both have the same concurrency, but Workload A completes ten times as many requests.

Increasing concurrency may improve throughput until another resource becomes saturated.

Beyond that point, additional concurrency can increase queueing, latency, memory consumption and failures without increasing completed work.

## **19. Little's Law**

Little's Law provides a useful relationship between average work in a stable system, throughput and average time spent in that system.

\\[ L=\lambda W \\]

Where:

| Variable      | Meaning                                                     |
| ------------- | ----------------------------------------------------------- |
| \\(L\\)       | Average number of items within the selected system boundary |
| \\(\lambda\\) | Average throughput                                          |
| \\(W\\)       | Average time spent within that boundary                     |

If the boundary covers only actively executing requests, this can help estimate average active concurrency.

### **Worked example**

Suppose the gateway sustains two completed model calls per second, and each call spends an average of six seconds executing.

\\[ L=2\times6=12 \\]

Approximately 12 model calls are active on average.

If the system boundary includes both queueing and execution, the result includes both waiting and active requests.

### **Interactive concurrency planner**

Target model calls/minute**120**

Mean active execution time (seconds)**6**

Configured concurrency limit**15**

Required mean active concurrency

# **12.0**

Ideal concurrency-limited throughput

# **150.0**

calls/min

The configured limit exceeds the modeled average requirement. Variability and tail latency still require headroom.Steady-state planning model, not a guarantee of safe concurrency or provider throughput.

Little's Law is not a formula for a guaranteed optimal concurrency limit.

Latency itself can change as concurrency increases, particularly when the dependency becomes saturated.

## **20. Understanding queues**

A queue temporarily stores work that cannot be executed immediately.

\#chatgpt-mermaid-\_r_64a\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_64a\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_64a\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_64a\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_64a\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_64a\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_64a\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_64a\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_64a\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_64a\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_64a\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_64a\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_64a\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_64a\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_64a\_ p{margin:0;}#chatgpt-mermaid-\_r_64a\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_64a\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_64a\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_64a\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_64a\_ .label text,#chatgpt-mermaid-\_r_64a\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_64a\_ .node rect,#chatgpt-mermaid-\_r_64a\_ .node circle,#chatgpt-mermaid-\_r_64a\_ .node ellipse,#chatgpt-mermaid-\_r_64a\_ .node polygon,#chatgpt-mermaid-\_r_64a\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_64a\_ .rough-node .label text,#chatgpt-mermaid-\_r_64a\_ .node .label text,#chatgpt-mermaid-\_r_64a\_ .image-shape .label,#chatgpt-mermaid-\_r_64a\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_64a\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_64a\_ .rough-node .label,#chatgpt-mermaid-\_r_64a\_ .node .label,#chatgpt-mermaid-\_r_64a\_ .image-shape .label,#chatgpt-mermaid-\_r_64a\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_64a\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_64a\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_64a\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_64a\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_64a\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_64a\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_64a\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_64a\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_64a\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_64a\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_64a\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_64a\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_64a\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_64a\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_64a\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_64a\_ .icon-shape,#chatgpt-mermaid-\_r_64a\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_64a\_ .icon-shape p,#chatgpt-mermaid-\_r_64a\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_64a\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_64a\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_64a\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_64a\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_64a\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_64a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_64a\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_64a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_64a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64a\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_64a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64a\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_64a\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_64a\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_64a\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_64a\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_64a\_ .node rect,#chatgpt-mermaid-\_r_64a\_ .node circle,#chatgpt-mermaid-\_r_64a\_ .node ellipse,#chatgpt-mermaid-\_r_64a\_ .node polygon,#chatgpt-mermaid-\_r_64a\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_64a\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_64a\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_64a\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_64a\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_64a\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming requestsAdmission controlBounded queueSchedulerExecution workersResults

A queue is useful when demand temporarily exceeds processing capacity.

However, it cannot permanently compensate for inadequate processing throughput.

### **Arrival rate versus service rate**

Let:

- \\(\lambda\\) represent incoming work per second.
- \\(\mu\\) represent completed work per second.

| Condition         | Expected behavior                                         |
| ----------------- | --------------------------------------------------------- |
| \\(\lambda<\mu\\) | Backlog can drain                                         |
| \\(\lambda=\mu\\) | No spare capacity to drain backlog in the idealized model |
| \\(\lambda>\mu\\) | Backlog grows                                             |

A system designed around 100% average utilization has little ability to absorb workload variability.

Production systems generally need operational headroom.

## **21. Queue backlog accumulation**

Suppose incoming demand is 180 requests per minute, but the gateway can process only 120 requests per minute.

The backlog grows by:

\\[ 180-120=60 \\]

After five minutes of sustained overload, the queue contains approximately 300 additional waiting requests, assuming no rejection or cancellation.

180 arrivals / 120 completions per minute120 arrivals / 120 completions per minute

0150300450600036910

Deterministic illustration assuming constant arrival and completion rates.

Increasing queue capacity delays rejection, but it does not increase the underlying service rate.

At some point, queued requests may already have exceeded their useful lifetime before execution begins.

## **22. Queue backlog recovery**

Suppose the backlog has reached 300 requests.

The arrival rate subsequently falls to 60 requests per minute while processing capacity remains 120 requests per minute.

The net drain rate is:

\\[ 120-60=60 \\]

The estimated time to clear the backlog is:

\\[ T\_{\text{drain}}=\frac{300}{60}=5\text{ minutes} \\]

Notice that the drain rate is not 120 requests per minute because new requests continue to arrive.

### **Interactive bounded-queue simulator**

Incoming requests/minute**180**

Processing capacity/minute**120**

Maximum waiting queue**200**

Simulation duration (minutes)**5**

Completed

# **600**

Waiting

# **200**

Rejected

# **100**

Idealized one-minute simulation with service capacity applied before queue overflow. Excludes individual arrival timing, retries, cancellation and variable request sizes.

With the default parameters, 900 requests arrive, 600 complete, 200 remain queued and 100 are rejected.

This demonstrates why bounded queues make overload behavior explicit instead of allowing an indefinitely increasing backlog.

## **23. Bounded versus unbounded queues**

| Unbounded queue                            | Bounded queue                        |
| ------------------------------------------ | ------------------------------------ |
| Continues accumulating work                | Enforces maximum waiting capacity    |
| Can conceal overload temporarily           | Makes overload visible               |
| Can exhaust memory or storage              | Limits resource growth               |
| Produces potentially extreme waiting times | Supports explicit rejection policies |
| Difficult to maintain predictable latency  | Better operational containment       |

AWS's reliability guidance recommends limiting queues and failing early when continued waiting is unlikely to be useful.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.aws.amazon.com\&sz=32)

AWS Well-Architected Framework (2022-03-31)



### **AI-specific queue capacity**

A queue containing 100 short classification requests is not equivalent to a queue containing 100 large document-analysis requests.

A professional AI gateway may bound its queues using several dimensions.

| Queue constraint               | Purpose                              |
| ------------------------------ | ------------------------------------ |
| Maximum job count              | Bound queued objects                 |
| Estimated queued input tokens  | Bound anticipated model-input demand |
| Estimated queued output tokens | Bound generation demand              |
| Maximum queue age              | Prevent stale execution              |
| Maximum queued bytes           | Bound storage consumption            |
| Per-tenant queued work         | Preserve fairness                    |

A queue should be designed around anticipated work, not only object count.

## **24. Queue scheduling strategies**

Not every queued job needs the same execution priority.

| Scheduling strategy     | Behavior                              | Main limitation                   |
| ----------------------- | ------------------------------------- | --------------------------------- |
| FIFO                    | Execute in arrival order              | Large jobs can delay small ones   |
| Priority queue          | Execute higher-priority jobs first    | Low-priority jobs may starve      |
| Round robin             | Rotate among workloads                | Ignores unequal job cost          |
| Weighted round robin    | Allocate different service shares     | Weight configuration required     |
| Deficit round robin     | Account for variable job costs        | Requires suitable cost estimation |
| Earliest deadline first | Prioritize jobs with nearer deadlines | Can disadvantage longer jobs      |

### **Head-of-line blocking**

Consider the following queue.

FIFO queue — first job cannot obtain sufficient input capacity

**Job A**

80k tokens

**B**

2k

**C**

2k

**D**

2k

Available input capacity

**20,000 tokens**

Capacity-aware scheduler with bounded fairness

**B**

Eligible

**C**

Eligible

**D**

Eligible

**Job A**

Wait with aging

A capacity-aware scheduler may allow smaller eligible jobs to proceed while a large job waits.

However, always selecting small jobs can indefinitely starve large jobs.

A production scheduler therefore needs a fairness or aging mechanism that provides eventual service to eligible large workloads.

# **Part IV — Backpressure and Admission Control**

## **25. What is backpressure?**

Backpressure is a mechanism by which a downstream consumer signals that upstream production or submission must slow down.

Imagine a document-processing pipeline.

\#chatgpt-mermaid-\_r_65h\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_65h\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65h\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65h\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_65h\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65h\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_65h\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_65h\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_65h\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_65h\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_65h\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_65h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65h\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65h\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_65h\_ p{margin:0;}#chatgpt-mermaid-\_r_65h\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65h\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65h\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65h\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_65h\_ .label text,#chatgpt-mermaid-\_r_65h\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65h\_ .node rect,#chatgpt-mermaid-\_r_65h\_ .node circle,#chatgpt-mermaid-\_r_65h\_ .node ellipse,#chatgpt-mermaid-\_r_65h\_ .node polygon,#chatgpt-mermaid-\_r_65h\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_65h\_ .rough-node .label text,#chatgpt-mermaid-\_r_65h\_ .node .label text,#chatgpt-mermaid-\_r_65h\_ .image-shape .label,#chatgpt-mermaid-\_r_65h\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_65h\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_65h\_ .rough-node .label,#chatgpt-mermaid-\_r_65h\_ .node .label,#chatgpt-mermaid-\_r_65h\_ .image-shape .label,#chatgpt-mermaid-\_r_65h\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_65h\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_65h\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65h\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65h\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_65h\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_65h\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_65h\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_65h\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_65h\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_65h\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_65h\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65h\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65h\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_65h\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65h\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_65h\_ .icon-shape,#chatgpt-mermaid-\_r_65h\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_65h\_ .icon-shape p,#chatgpt-mermaid-\_r_65h\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_65h\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_65h\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_65h\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_65h\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_65h\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_65h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_65h\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_65h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_65h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65h\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_65h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65h\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_65h\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_65h\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_65h\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_65h\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_65h\_ .node rect,#chatgpt-mermaid-\_r_65h\_ .node circle,#chatgpt-mermaid-\_r_65h\_ .node ellipse,#chatgpt-mermaid-\_r_65h\_ .node polygon,#chatgpt-mermaid-\_r_65h\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_65h\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_65h\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_65h\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_65h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65h\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Document ingestionParsingChunk generationClaude analysisResult storageCapacity pressureSlow productionReduce ingestion

If Claude analysis processes only 100 chunks per minute but chunk generation produces 500 chunks per minute, the system must eventually reduce upstream production.

Otherwise, intermediate queues will accumulate indefinitely.

### **Backpressure is a feedback mechanism**

The downstream service communicates capacity pressure, and the upstream producer changes its behavior.

Examples include blocking a coroutine until queue space is available, reducing a worker's production rate, rejecting requests with an appropriate retry delay or temporarily suspending background processing.

## **26. Backpressure versus rate limiting versus load shedding**

These mechanisms are closely related but solve different problems.

| Mechanism            | Primary purpose                                         | Example                                        |
| -------------------- | ------------------------------------------------------- | ---------------------------------------------- |
| Rate limiting        | Regulate consumption over time                          | Admit no more than configured token throughput |
| Concurrency limiting | Bound simultaneous work                                 | Maximum 15 active requests                     |
| Backpressure         | Reduce upstream production when downstream is saturated | Pause document ingestion                       |
| Load shedding        | Reject or drop excess eligible work                     | Reject requests when the queue is full         |
| Circuit breaker      | Avoid a repeatedly failing dependency                   | Temporarily stop refund API calls              |

### **Integrated overload response**

**Normal demand**

Admit requests within rate and concurrency limits.

**Temporary demand spike**

Buffer work in bounded queues.

**Growing capacity pressure**

Signal upstream producers to slow down.

**Queue or deadline exhausted**

Defer background work or reject excess requests.

**Dependency failing repeatedly**

Apply dependency-scoped circuit-breaker policy.

Illustrative responses to different operating conditions. These controls may activate independently or concurrently.

**Backpressure attempts to reduce incoming demand. Load shedding explicitly rejects demand that cannot be handled safely.**

## **27. Admission control**

Admission control determines whether an incoming request may enter the execution pipeline.

The decision should occur before expensive or irreversible work begins.

### **Admission-control flow**

\#chatgpt-mermaid-\_r_65o\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_65o\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65o\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65o\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_65o\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65o\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_65o\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_65o\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_65o\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_65o\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_65o\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_65o\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65o\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65o\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_65o\_ p{margin:0;}#chatgpt-mermaid-\_r_65o\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65o\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65o\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65o\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_65o\_ .label text,#chatgpt-mermaid-\_r_65o\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65o\_ .node rect,#chatgpt-mermaid-\_r_65o\_ .node circle,#chatgpt-mermaid-\_r_65o\_ .node ellipse,#chatgpt-mermaid-\_r_65o\_ .node polygon,#chatgpt-mermaid-\_r_65o\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_65o\_ .rough-node .label text,#chatgpt-mermaid-\_r_65o\_ .node .label text,#chatgpt-mermaid-\_r_65o\_ .image-shape .label,#chatgpt-mermaid-\_r_65o\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_65o\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_65o\_ .rough-node .label,#chatgpt-mermaid-\_r_65o\_ .node .label,#chatgpt-mermaid-\_r_65o\_ .image-shape .label,#chatgpt-mermaid-\_r_65o\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_65o\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_65o\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65o\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65o\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_65o\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_65o\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_65o\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_65o\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_65o\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_65o\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_65o\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65o\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65o\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_65o\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_65o\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_65o\_ .icon-shape,#chatgpt-mermaid-\_r_65o\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_65o\_ .icon-shape p,#chatgpt-mermaid-\_r_65o\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_65o\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_65o\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_65o\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_65o\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_65o\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_65o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_65o\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_65o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_65o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65o\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_65o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65o\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_65o\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_65o\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_65o\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_65o\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_65o\_ .node rect,#chatgpt-mermaid-\_r_65o\_ .node circle,#chatgpt-mermaid-\_r_65o\_ .node ellipse,#chatgpt-mermaid-\_r_65o\_ .node polygon,#chatgpt-mermaid-\_r_65o\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_65o\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_65o\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_65o\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_65o\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_65o\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming requestAuthenticate and authorizeValidate request andworkload classEstimate resource demandWithin tenant and runbudgets?RejectDependency healthy?Approved fallback or deferRate and concurrencycapacity available?Reserve and dispatchQueue capacity and deadlinesufficient?EnqueueNoYesNoYesYesNoYesNo

### **Admission outcomes**

| Outcome            | Meaning                                                |
| ------------------ | ------------------------------------------------------ |
| `ADMITTED`         | Work may execute immediately                           |
| `QUEUED`           | Work accepted for bounded waiting                      |
| `DEFERRED`         | Work may continue in an authorized background workflow |
| `RATE_LIMITED`     | Allocated throughput currently unavailable             |
| `OVERLOADED`       | Service capacity cannot safely accept the request      |
| `BUDGET_EXHAUSTED` | Applicable execution or consumption budget exceeded    |
| `ACCESS_DENIED`    | Request is not authorized                              |

These are proposed application-level outcomes, not official Claude API status values.

## **28. Deadline-aware queue admission**

A queue should not accept interactive work that is unlikely to finish before its deadline.

Suppose an employee's request has an eight-second remaining deadline.

The gateway estimates:

| Component        | Estimated duration |
| ---------------- | ------------------ |
| Queue waiting    | 7 seconds          |
| Model execution  | 5 seconds          |
| Final validation | 1 second           |
| **Total**        | **13 seconds**     |

The estimated completion time exceeds the remaining deadline.

Admitting this request may create unnecessary model cost and produce an answer after it is no longer useful.

### **Appropriate alternatives**

The gateway can return temporary unavailability, offer qualified functionality, or defer the task through an approved asynchronous workflow.

Deferring work is only appropriate if the business process and user interaction permit asynchronous completion.

For interactive requests, the queue deadline should include the time already spent waiting.

Do not reset the original execution deadline when a worker finally dequeues the request.

## **29. HTTP overload responses**

An API gateway should communicate overload using a meaningful contract.

| HTTP response           | Typical gateway interpretation                                              |
| ----------------------- | --------------------------------------------------------------------------- |
| 429 Too Many Requests   | Caller exceeded an applicable rate or quota policy                          |
| 503 Service Unavailable | Service temporarily lacks processing capacity                               |
| 202 Accepted            | Work accepted for asynchronous processing under an established job contract |

For example:

```
HTTP/1.1 429 Too Many Requests
Retry-After: 5
Content-Type: application/json
```

```
{
  "code": "TENANT_RATE_LIMITED",
  "message": "Current request capacity is temporarily exhausted.",
  "retry_after_seconds": 5
}
```

A 202 response must not imply that the job has completed. Where durable acceptance is promised, the system should commit the job and its identity before acknowledging acceptance.

A retry delay should be supplied only when the gateway has a reasonable basis for it.

# **Part V — Claude API Capacity Management**

## **30. Reading Claude rate-limit response headers**

Provider response headers help a gateway understand its current capacity environment.

The relevant documented Claude header families include:

| Header family                         | Information                            |
| ------------------------------------- | -------------------------------------- |
| `anthropic-ratelimit-requests-*`      | Request-limit observations             |
| `anthropic-ratelimit-input-tokens-*`  | Input-token-limit observations         |
| `anthropic-ratelimit-output-tokens-*` | Output-token-limit observations        |
| `retry-after`                         | Suggested minimum wait before retrying |

The corresponding `limit`, `remaining` and `reset` headers describe applicable capacity. Some token counts are rounded, and reset values use timestamp formats rather than countdown seconds.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Python reference implementation**

```
import osfrom anthropic import Anthropicclient = Anthropic(max_retries=0)raw = client.messages.with_raw_response.create(    model=os.environ["CLAUDE_MODEL"],    max_tokens=1024,    messages=[        {            "role": "user",            "content": "Summarize this synthetic inquiry."        }    ])response = raw.parse()for name, value in raw.headers.items():    if (        name.startswith("anthropic-ratelimit-")        or name == "retry-after"    ):        print(name, value)
```

This reference example illustrates access to response headers. It was not executed against a live Claude API.

### **Why headers are not sufficient by themselves**

A response header is an observation of capacity at a particular point in time.

By the time another worker reads that information, other requests may already have consumed the reported remaining capacity.

A distributed application should not treat the header as an exclusive reservation.

Use provider observations to inform a coordinated local scheduler, not as a substitute for atomic capacity management.

## **31. Handling Claude HTTP 429 correctly**

A 429 response may result from exceeding a request limit, input-token limit, output-token limit or another applicable capacity restriction.

The gateway should inspect the error details rather than immediately resubmit the same request.

\#chatgpt-mermaid-\_r_66c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_66c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_66c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_66c\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_66c\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_66c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_66c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_66c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_66c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_66c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_66c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_66c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_66c\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_66c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_66c\_ p{margin:0;}#chatgpt-mermaid-\_r_66c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_66c\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_66c\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_66c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_66c\_ .label text,#chatgpt-mermaid-\_r_66c\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_66c\_ .node rect,#chatgpt-mermaid-\_r_66c\_ .node circle,#chatgpt-mermaid-\_r_66c\_ .node ellipse,#chatgpt-mermaid-\_r_66c\_ .node polygon,#chatgpt-mermaid-\_r_66c\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_66c\_ .rough-node .label text,#chatgpt-mermaid-\_r_66c\_ .node .label text,#chatgpt-mermaid-\_r_66c\_ .image-shape .label,#chatgpt-mermaid-\_r_66c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_66c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_66c\_ .rough-node .label,#chatgpt-mermaid-\_r_66c\_ .node .label,#chatgpt-mermaid-\_r_66c\_ .image-shape .label,#chatgpt-mermaid-\_r_66c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_66c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_66c\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_66c\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_66c\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_66c\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_66c\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_66c\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_66c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_66c\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_66c\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_66c\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_66c\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_66c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_66c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_66c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_66c\_ .icon-shape,#chatgpt-mermaid-\_r_66c\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_66c\_ .icon-shape p,#chatgpt-mermaid-\_r_66c\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_66c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_66c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_66c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_66c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_66c\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_66c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_66c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_66c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_66c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_66c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_66c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_66c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_66c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_66c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_66c\_ .node rect,#chatgpt-mermaid-\_r_66c\_ .node circle,#chatgpt-mermaid-\_r_66c\_ .node ellipse,#chatgpt-mermaid-\_r_66c\_ .node polygon,#chatgpt-mermaid-\_r_66c\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_66c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_66c\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_66c\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_66c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_66c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Claude returns 429Inspect error and headersWhich constraint applies?Request throughputInput-token throughputOutput-token throughputOther account or capacityrestrictionReduce request admissionReduce uncached inputdemandReduce or schedulegeneration demandInspect quota andconfigurationControlled recovery

### **Constraint-specific responses**

| Binding constraint          | Potential optimization                                                       |
| --------------------------- | ---------------------------------------------------------------------------- |
| RPM                         | Reduce unnecessary model turns; use deterministic logic for fixed operations |
| ITPM                        | Compact context; improve retrieval selection; improve eligible cache reuse   |
| OTPM                        | Reduce unnecessary generation; select appropriate output formats             |
| Short-window burst pressure | Pace dispatch and gradually ramp traffic                                     |
| Workspace quota             | Rebalance authorized allocations                                             |
| Spending restriction        | Apply budget policy or obtain authorized capacity changes                    |

Do not try to bypass organization limits by arbitrarily rotating API keys.

Multiple keys or workspaces may still share underlying organization-wide limits.

## **32. Acceleration limits and traffic ramp-up**

Even when an application appears to be operating below its nominal capacity limits, a sudden increase in usage may encounter additional provider restrictions.

Anthropic documents acceleration-related rate limiting following sharp traffic increases.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Consider a newly deployed gateway.

Abrupt traffic rampGradual traffic ramp

01503004506000369

Hypothetical request rates. This is not a prescribed Claude ramp-up schedule.

Gradual traffic increases allow the application to observe rate-limit behavior, latency changes and dependency health before introducing additional load.

There is no universal guarantee that a particular ramp schedule will avoid provider throttling.

The gateway should use actual operational feedback.

## **33. Adaptive concurrency management**

A fixed concurrency limit is simple, but the appropriate limit may change as dependency performance changes.

An adaptive controller adjusts concurrency based on observed conditions.

One conceptual approach is **additive increase, multiplicative decrease (AIMD)**.

| Condition                         | Illustrative controller behavior          |
| --------------------------------- | ----------------------------------------- |
| Stable latency and low error rate | Increase concurrency gradually            |
| Increasing latency                | Hold or reduce concurrency                |
| Significant throttling            | Reduce concurrency more aggressively      |
| Sustained dependency failure      | Allow circuit-breaker policy to intervene |

Example controller parameters:

```
adaptive_concurrency:
  minimum: 2
  initial: 10
  maximum: 50

  increase_by: 1
  decrease_factor: 0.5

  observation_window_seconds: 30
```

These are illustrative application settings.

### **Interactive adaptive concurrency simulator**

Current permitted concurrency

## **10 requests**

Healthy interval

Elevated latency

Provider throttling

**Initial concurrency limit**

Reset controllerConceptual controller simulation. A real adaptive limiter needs stable observations, minimum sample sizes and safeguards against oscillation.

Adaptive concurrency is not a replacement for RPM or token-throughput limits.

It regulates simultaneous execution based on observed service behavior, while rate limiters regulate consumption over time.

# **Part VI — Multi-Tenant Capacity and Fairness**

## **34. The noisy-neighbor problem**

Consider three banking departments sharing the same AI gateway.

| Tenant           | Workload                                  |
| ---------------- | ----------------------------------------- |
| Customer service | Interactive customer inquiries            |
| Compliance       | Large background document-processing jobs |
| Operations       | Transaction investigations                |

The compliance department submits thousands of document-processing jobs.

If all workloads share one unrestricted queue and one concurrency pool, interactive customer-service requests may become delayed.

This is the **noisy-neighbor problem**.

### **Shared versus isolated capacity**

**Unrestricted shared pool**

Compliance — 85%

One workload dominates available capacity.

**Illustrative protected allocations**

Customer — 50%

Compliance 30%

Ops 20%

Reserved or weighted capacity can protect latency-sensitive workloads.

Tenant fairness should apply to multiple resource dimensions.

Allocating equal request counts is not sufficient if one tenant's requests consume much more input or output capacity than another's.

## **35. Hierarchical rate limiting**

A professional gateway can enforce both global and tenant-specific limits.

\#chatgpt-mermaid-\_r_679\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_679\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_679\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_679\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_679\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_679\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_679\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_679\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_679\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_679\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_679\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_679\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_679\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_679\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_679\_ p{margin:0;}#chatgpt-mermaid-\_r_679\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_679\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_679\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_679\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_679\_ .label text,#chatgpt-mermaid-\_r_679\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_679\_ .node rect,#chatgpt-mermaid-\_r_679\_ .node circle,#chatgpt-mermaid-\_r_679\_ .node ellipse,#chatgpt-mermaid-\_r_679\_ .node polygon,#chatgpt-mermaid-\_r_679\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_679\_ .rough-node .label text,#chatgpt-mermaid-\_r_679\_ .node .label text,#chatgpt-mermaid-\_r_679\_ .image-shape .label,#chatgpt-mermaid-\_r_679\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_679\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_679\_ .rough-node .label,#chatgpt-mermaid-\_r_679\_ .node .label,#chatgpt-mermaid-\_r_679\_ .image-shape .label,#chatgpt-mermaid-\_r_679\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_679\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_679\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_679\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_679\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_679\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_679\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_679\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_679\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_679\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_679\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_679\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_679\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_679\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_679\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_679\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_679\_ .icon-shape,#chatgpt-mermaid-\_r_679\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_679\_ .icon-shape p,#chatgpt-mermaid-\_r_679\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_679\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_679\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_679\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_679\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_679\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_679\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_679\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_679\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_679\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_679\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_679\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_679\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_679\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_679\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_679\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_679\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_679\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_679\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_679\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_679\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_679\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_679\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_679\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_679\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_679\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_679\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_679\_ .node rect,#chatgpt-mermaid-\_r_679\_ .node circle,#chatgpt-mermaid-\_r_679\_ .node ellipse,#chatgpt-mermaid-\_r_679\_ .node polygon,#chatgpt-mermaid-\_r_679\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_679\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_679\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_679\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_679\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_679\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Organization capacity limitsCustomer-service tenantCompliance tenantOperations tenantInteractive workload limitsBackground workload limitsInvestigation workload limitsIndividual run budgets

Each request must satisfy every applicable capacity boundary.

### **Example allocation**

| Capacity dimension | Organization | Customer service | Compliance | Operations |
| ------------------ | ------------ | ---------------- | ---------- | ---------- |
| RPM                | 600          | 300              | 180        | 120        |
| ITPM               | 1,200,000    | 600,000          | 360,000    | 240,000    |
| OTPM               | 120,000      | 60,000           | 36,000     | 24,000     |

These are hypothetical hard allocations.

An alternative work-conserving design could allow tenants to borrow unused capacity under explicit fairness rules.

The global limit must still apply.

### **Important distributed invariant**

A tenant's request should not consume global capacity if its own tenant-level reservation fails.

Multi-dimensional and hierarchical reservation must therefore be coordinated as one decision wherever strict shared-budget consistency is required.

## **36. Priority and fairness policies**

| Policy                  | Appropriate use                                   | Risk                                            |
| ----------------------- | ------------------------------------------------- | ----------------------------------------------- |
| Strict tenant quota     | Strong isolation                                  | Unused capacity may be wasted                   |
| Shared global pool      | Simple, efficient use                             | Noisy-neighbor behavior                         |
| Reserved capacity       | Protect critical workloads                        | Requires allocation planning                    |
| Weighted fairness       | Different business priorities                     | Complex tuning                                  |
| Opportunistic borrowing | Use otherwise idle capacity                       | Requires preemption or future admission control |
| Priority with aging     | Protect urgent work without indefinite starvation | Additional scheduling complexity                |

For our banking scenario, a reasonable starting architecture is protected interactive capacity, bounded background queues and controlled borrowing of unused resources.

Actual allocation values require business requirements and load-test evidence.

More detailed tenant quotas and background batch scheduling will be covered in Lesson 2.4.

# **Part VII — Practical Python Implementation**

## **37. Building a multi-dimensional token-bucket limiter**

We will now implement a compact provider-independent admission-control primitive.

The goal is to verify these properties:

- Request, input and output capacity are checked together.
- Capacity replenishes over elapsed time.
- A rejected admission does not partially consume credits.
- Requests exceeding maximum bucket capacity are distinguished from temporary shortages.
- Invalid resource demands are rejected.

The implementation uses a synthetic clock so that verification does not require waiting for real time.

### **Step 1 — Implement the bucket**

```
from dataclasses import dataclass@dataclassclass Bucket:    capacity: float    rate: float    balance: float    updated: float = 0    def refill(self, now):        if now < self.updated:            raise ValueError("clock")        elapsed = now - self.updated        self.balance = min(            self.capacity,            self.balance + elapsed * self.rate        )        self.updated = now
```

The bucket replenishes credits according to elapsed time without exceeding its configured capacity.

### **Step 2 — Implement multi-dimensional admission**

```
class Gate:    def __init__(self):        self.b = [            Bucket(10, 2, 10),            Bucket(100, 20, 100),            Bucket(50, 10, 50)        ]    def admit(self, costs, now):        if (            len(costs) != 3            or any(                type(x) is not int or x < 0                for x in costs            )            or costs[0] != 1        ):            raise ValueError("cost")        for bucket in self.b:            bucket.refill(now)        if any(            cost > bucket.capacity            for bucket, cost            in zip(self.b, costs)        ):            return "too_large"        if any(            cost > bucket.balance
```

### **Capacity configuration**

| Bucket                           | Capacity | Refill per second |
| -------------------------------- | -------- | ----------------- |
| Request credits                  | 10       | 2                 |
| Input-token credits              | 100      | 20                |
| Local output reservation credits | 50       | 10                |

The values are deliberately small synthetic units used for deterministic testing.

### **Step 3 — Admit the first request**

```
gate = Gate()result = gate.admit(    costs=(1, 80, 20),    now=0)assert result == "admitted"
```

The remaining capacity is:

| Resource           | Initial | Consumed | Remaining |
| ------------------ | ------- | -------- | --------- |
| Requests           | 10      | 1        | 9         |
| Input              | 100     | 80       | 20        |
| Output reservation | 50      | 20       | 30        |

### **Step 4 — Reject an operation with insufficient input capacity**

```
result = gate.admit(    costs=(1, 30, 1),    now=0)assert result == "wait"
```

The request requires 30 input credits, but only 20 are available.

Because all resource checks happen before deduction, no request or output credits are consumed by the rejected admission.

```
assert [    bucket.balance    for bucket in gate.b] == [9, 20, 30]
```

### **Step 5 — Replenish capacity and retry admission**

```
result = gate.admit(    costs=(1, 30, 1),    now=0.5)assert result == "admitted"
```

The input bucket replenishes ten credits during the simulated half-second interval.

The previously blocked request can now be admitted.

## **38. Actual executed verification**

I executed the equivalent Python implementation locally using a synthetic clock.

Verification checks

# **8**

Passed

# **8**

Failed

# **0**

Valid multi-dimensional request admitted

Insufficient input credits prevent admission

Rejected admission does not deduct other credits

Elapsed time replenishes capacity

Oversized input request rejected

Oversized output reservation rejected

Replenishment respects bucket maximum capacity

Negative resource demand rejected

Actual local Python verification. Single-threaded execution with synthetic rate-limit credits.

### **Observed console output**

```
8 assertions passed (synthetic clock, single-threaded)
```

### **Representative negative test — oversized request**

```
assert gate.admit(    (1, 101, 1),    now=0.5) == "too_large"
```

### **Representative negative test — invalid resource demand**

```
try:    gate.admit(        (1, -1, 0),        now=100    )except ValueError:    passelse:    raise AssertionError(        "Invalid demand accepted"    )
```

### **Verification limitations**

| Verified locally                     | Not established                        |
| ------------------------------------ | -------------------------------------- |
| Multi-resource admission logic       | Actual Claude rate-limit behavior      |
| Refill calculation                   | Distributed clock consistency          |
| Rejection without partial deductions | Atomicity across concurrent workers    |
| Oversized-request rejection          | Production capacity configuration      |
| Synthetic resource accounting        | Cache-aware token estimation           |
| Invalid demand rejection             | Comprehensive configuration validation |

The implementation is sequential. In production, multiple threads, coroutines or processes must not be allowed to interleave resource checks and deductions without appropriate coordination.

It also does not implement output-reservation reconciliation, provider-header synchronization, tenant hierarchy, actual request dispatch or adaptive rate management.

## **39. Implementing bounded asynchronous queues**

Python's `asyncio.Queue` provides a useful in-process example of backpressure.

```
import asyncioqueue = asyncio.Queue(maxsize=100)async def producer(jobs):    for job in jobs:        await queue.put(job)async def worker(handler):    while True:        job = await queue.get()        try:            await handler(job)        finally:            queue.task_done()
```

When the queue reaches its configured maximum size, `await queue.put(job)` waits until space becomes available.

This introduces backpressure against the producer.

### **Nonblocking admission**

For an interactive gateway, waiting indefinitely may be unacceptable.

```
def submit(job):    try:        queue.put_nowait(job)        return "queued"    except asyncio.QueueFull:        return "overloaded"
```

### **Deadline-aware submission**

```
async def submit_with_timeout(job, seconds):    try:        async with asyncio.timeout(seconds):            await queue.put(job)        return "queued"    except TimeoutError:        return "admission_timeout"
```

This example requires Python 3.11 or later.

### **Important production considerations**

An in-memory queue does not survive process loss.

If accepting a background job creates a durable business commitment, use a persistent job store or suitable message broker.

Also note that `queue.task_done()` indicates completion of the queue item's handling for queue accounting. It does not prove that the business operation succeeded.

Business success, failure and recovery must be recorded independently.

## **40. Coordinating rate limits with concurrency**

A simplified asynchronous gateway might combine a local rate limiter with a concurrency semaphore.

```
import asynciosemaphore = asyncio.Semaphore(15)async def execute_job(job):    async with semaphore:        # Resolve current authority and deadline.        # Estimate applicable resource demand.        # Obtain coordinated rate-limit reservation.        # Dispatch through the provider adapter.        # Reconcile actual usage.        return await invoke_provider(job)
```

This is architectural pseudocode rather than a complete implementation.

### **The important scheduling trade-off**

If a worker acquires a concurrency slot and then waits a long time for rate-limit capacity, the slot remains occupied without useful execution.

Conversely, if the worker reserves rate credits before waiting for a concurrency slot, the reservation may be held unnecessarily.

A stronger scheduler coordinates both resource types before dispatching the operation.

\#chatgpt-mermaid-\_r_6a3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6a3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6a3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6a3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6a3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6a3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6a3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6a3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6a3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6a3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6a3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6a3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6a3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6a3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6a3\_ p{margin:0;}#chatgpt-mermaid-\_r_6a3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6a3\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6a3\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6a3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6a3\_ .label text,#chatgpt-mermaid-\_r_6a3\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6a3\_ .node rect,#chatgpt-mermaid-\_r_6a3\_ .node circle,#chatgpt-mermaid-\_r_6a3\_ .node ellipse,#chatgpt-mermaid-\_r_6a3\_ .node polygon,#chatgpt-mermaid-\_r_6a3\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6a3\_ .rough-node .label text,#chatgpt-mermaid-\_r_6a3\_ .node .label text,#chatgpt-mermaid-\_r_6a3\_ .image-shape .label,#chatgpt-mermaid-\_r_6a3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6a3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6a3\_ .rough-node .label,#chatgpt-mermaid-\_r_6a3\_ .node .label,#chatgpt-mermaid-\_r_6a3\_ .image-shape .label,#chatgpt-mermaid-\_r_6a3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6a3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6a3\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6a3\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6a3\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6a3\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6a3\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6a3\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6a3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6a3\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_6a3\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6a3\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6a3\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6a3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6a3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6a3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6a3\_ .icon-shape,#chatgpt-mermaid-\_r_6a3\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6a3\_ .icon-shape p,#chatgpt-mermaid-\_r_6a3\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_6a3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6a3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6a3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6a3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6a3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6a3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6a3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6a3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6a3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6a3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6a3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6a3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6a3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6a3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6a3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6a3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6a3\_ .node rect,#chatgpt-mermaid-\_r_6a3\_ .node circle,#chatgpt-mermaid-\_r_6a3\_ .node ellipse,#chatgpt-mermaid-\_r_6a3\_ .node polygon,#chatgpt-mermaid-\_r_6a3\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6a3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6a3\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6a3\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6a3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6a3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Queued workSelect eligible jobEvaluate deadline andauthorizationConcurrency and ratecapacity available?Retain in bounded schedulerReserve required resourcesExecute provider requestObserve actual usageRelease concurrency andreconcile accountingNoYes

The scheduler should avoid resource-acquisition deadlocks, excessive reservation holding and indefinite waiting.

Cancellation before dispatch should release unused reservations according to their accounting contract.

After dispatch, do not assume cancellation means that the provider consumed no tokens.

# **Part VIII — Production Enterprise Architecture**

## **41. Reference AI gateway architecture**

The concepts from Lessons 2.1, 2.2 and 2.3 can now be combined into a governed, resilient AI gateway.

Conceptual enterprise architecture. Logical components need not be deployed as separate services.

### **Architectural responsibilities**

| Component            | Responsibility                            |
| -------------------- | ----------------------------------------- |
| Identity resolver    | Establish trusted tenant and principal    |
| Admission controller | Determine whether work can enter          |
| Token estimator      | Estimate input and output demand          |
| Rate limiter         | Enforce throughput allocations            |
| Queue scheduler      | Coordinate waiting work and priorities    |
| Concurrency limiter  | Bound simultaneous execution              |
| Bulkhead manager     | Isolate workloads and dependencies        |
| Provider adapter     | Handle Claude-specific protocol and usage |
| Recovery controller  | Apply bounded retries and safe fallback   |
| Usage accountant     | Reconcile observed consumption            |
| Telemetry            | Expose capacity and reliability evidence  |

A small application may implement these controls within its own process.

A shared distributed gateway becomes more attractive when many applications must coordinate access to common provider limits.

## **42. Distributed rate-limiter implementation choices**

| Architecture                           | Advantage                             | Limitation                                                  |
| -------------------------------------- | ------------------------------------- | ----------------------------------------------------------- |
| In-memory limiter                      | Simple, fast and inexpensive          | Not globally coordinated across processes                   |
| Central database-backed limiter        | Strong transaction options            | Database latency and contention                             |
| Redis-backed limiter                   | Fast shared accounting                | Requires appropriate atomic operations and failure handling |
| Dedicated admission service            | Centralized capacity coordination     | Additional service dependency                               |
| Local limiters with leased allocations | Reduces central coordination overhead | More complex allocation and expiry semantics                |

### **Multi-replica problem**

Suppose four gateway replicas each independently configure a 600 RPM limiter.

The combined gateway could admit 2,400 requests per minute.

If the provider's shared organization limit is actually 600 RPM, this architecture is incorrect.

Possible solutions include distributing conservative allocations to each replica or using a coordinated shared limiter.

### **Failure policy**

What happens if the distributed limiter itself becomes unavailable?

For ordinary low-risk workloads, an explicitly approved conservative local fallback allocation might be appropriate.

For workloads requiring strict global consumption guarantees, the gateway may need to fail closed or defer work.

The correct choice depends on the capacity, cost and business-integrity requirements.

## **43. Enterprise banking capacity case study**

Consider our hypothetical gateway with the following workload distribution.

| Workload               | Arrivals/min | Model calls/task | Input/call | Output/call |
| ---------------------- | ------------ | ---------------- | ---------- | ----------- |
| Customer inquiries     | 50           | 1                | 2,000      | 300         |
| Dispute investigations | 20           | 4                | 6,000      | 1,000       |
| Compliance analysis    | 10           | 2                | 20,000     | 2,000       |

### **Aggregate demand**

| Workload               | RPM     | ITPM        | OTPM        |
| ---------------------- | ------- | ----------- | ----------- |
| Customer inquiries     | 50      | 100,000     | 15,000      |
| Dispute investigations | 80      | 480,000     | 80,000      |
| Compliance analysis    | 20      | 400,000     | 40,000      |
| **Total**              | **150** | **980,000** | **135,000** |

Compare this against our original hypothetical provider limits.

**Request throughput**

25.0%

150 demand / 600 capacity per minute

**Input-token throughput**

81.7%

980,000 demand / 1,200,000 capacity per minute

**Output-token throughput**

112.5%

135,000 demand / 120,000 capacity per minute

**Binding constraint: output-token throughput**

Demand exceeds the hypothetical OTPM limit by 15,000 tokens per minute.

### **Optimization candidates**

| Candidate                                 | Effect on the bottleneck                                     |
| ----------------------------------------- | ------------------------------------------------------------ |
| Increase RPM                              | Does not resolve OTPM shortage                               |
| Improve prompt caching                    | Improves eligible ITPM consumption, not this OTPM shortage   |
| Shorten unnecessary generated output      | Directly reduces OTPM demand                                 |
| Reduce unnecessary agent iterations       | Reduces model requests and potentially both token dimensions |
| Defer compliance jobs                     | Reduces immediate shared demand                              |
| Request approved additional OTPM capacity | Increases the binding capacity limit                         |

Suppose compliance arrivals are temporarily reduced from ten to five tasks per minute.

The revised demand becomes:

| Dimension | Before  | After   |
| --------- | ------- | ------- |
| RPM       | 150     | 140     |
| ITPM      | 980,000 | 780,000 |
| OTPM      | 135,000 | 115,000 |

The workload now fits within the hypothetical limits, but output utilization remains approximately 95.8%.

That leaves little headroom for variability or retry traffic.

A production rollout should target a lower sustainable demand level or obtain additional capacity.

## **44. Capacity observability**

A gateway should expose both provider consumption and internal scheduling behavior.

### **Example admission event**

```
{
  "event": "request_admission_decision",
  "run_id": "run-101",
  "tenant_ref": "customer-service",
  "model_pool": "approved-model-group",
  "estimated_input_tokens": 6000,
  "estimated_output_tokens": 1000,
  "decision": "queued",
  "binding_constraint": "output_reservation",
  "queue_depth": 18,
  "remaining_deadline_ms": 8000
}
```

### **Example completion event**

```
{
  "event": "model_request_completed",
  "run_id": "run-101",
  "queue_wait_ms": 450,
  "execution_duration_ms": 3200,
  "input_tokens": 1500,
  "cache_creation_input_tokens": 0,
  "cache_read_input_tokens": 4500,
  "output_tokens": 870,
  "attempts": 1
}
```

These are illustrative telemetry records.

### **Recommended monitoring metrics**

| Metric                     | Purpose                                  |
| -------------------------- | ---------------------------------------- |
| RPM utilization            | Detect request-capacity pressure         |
| Accounted ITPM utilization | Detect input-token bottlenecks           |
| OTPM utilization           | Detect generation bottlenecks            |
| HTTP 429 rate              | Detect provider throttling               |
| Cache-read ratio           | Understand cache-aware input consumption |
| Queue depth                | Detect accumulating work                 |
| Oldest queued-job age      | Detect potential starvation              |
| Queue-wait P95             | Monitor user-visible scheduling delay    |
| Active concurrency         | Detect in-flight resource pressure       |
| Admission-rejection rate   | Measure excess demand                    |
| Load-shedding rate         | Measure overload protection              |
| Tenant capacity share      | Detect fairness problems                 |
| Token estimation error     | Improve reservation policies             |
| Retry amplification        | Detect unnecessary additional demand     |
| Cost per accepted task     | Measure business efficiency              |

Queue depth alone is insufficient.

A queue containing ten jobs that have waited for 30 minutes may represent a more serious operational problem than a queue containing 100 jobs that arrived one second ago.

Monitor queue age as well as count.

## **45. Load testing and capacity verification**

Capacity configuration should be based on representative workload behavior.

### **Recommended test profiles**

**Steady-state test**

Verify sustainable throughput

**Ramp test**

Identify the saturation point

**Spike test**

Verify bounded burst absorption

**Soak test**

Detect long-duration resource leaks

**Overload and recovery**

Verify rejection and backlog drainage

Conceptual workload profiles, not actual measured load tests.

### **Acceptance metrics**

A load test should establish whether the gateway maintains acceptable behavior under the specified workload.

For example, verify task completion, tail latency, queue bounds, tenant fairness, provider throttling and correct rejection behavior.

The application should not be considered successful merely because it eventually processes every submitted request.

A system that responds correctly after several hours may still fail its interactive-service requirements.

## **46. Proposed production acceptance matrix**

| ID        | Scenario                                   | Required behavior                                     |
| --------- | ------------------------------------------ | ----------------------------------------------------- |
| RATE-01   | Request exceeds available RPM credits      | Wait or reject                                        |
| RATE-02   | Input demand exceeds available capacity    | Do not dispatch                                       |
| RATE-03   | Output reservation unavailable             | Defer according to policy                             |
| RATE-04   | One resource check fails                   | Do not partially deduct other resources               |
| RATE-05   | Time advances                              | Replenish eligible credits                            |
| RATE-06   | Request exceeds maximum bucket capacity    | Reject or restructure                                 |
| RATE-07   | Cache-aware input is supported             | Account for applicable cached and uncached categories |
| RATE-08   | Cache miss occurs unexpectedly             | Reconcile actual usage                                |
| RATE-09   | Provider returns 429                       | Apply constraint-specific recovery                    |
| RATE-10   | Multiple replicas compete for capacity     | Preserve global limits                                |
| QUEUE-01  | Temporary traffic spike                    | Buffer within configured bounds                       |
| QUEUE-02  | Queue becomes full                         | Apply backpressure or load shedding                   |
| QUEUE-03  | Job expires while waiting                  | Prevent stale dispatch                                |
| QUEUE-04  | Producer exceeds consumer capacity         | Reduce upstream production                            |
| QUEUE-05  | Queue backlog remains after load decreases | Drain according to spare capacity                     |
| QUEUE-06  | Large job blocks smaller jobs              | Apply approved scheduling policy                      |
| QUEUE-07  | Low-priority job waits excessively         | Apply fairness or aging policy                        |
| TENANT-01 | One tenant exhausts its quota              | Preserve other tenants' allocations                   |
| TENANT-02 | Tenant reservation fails                   | Do not leak global capacity                           |
| CONC-01   | Concurrent execution reaches maximum       | Prevent additional dispatch                           |
| CONC-02   | Provider throttling increases              | Apply configured adaptive response                    |
| CONC-03   | Request is cancelled before dispatch       | Release unused reservations                           |
| CONC-04   | Request fails after dispatch               | Reconcile consumption appropriately                   |
| OBS-01    | Capacity decision occurs                   | Emit relevant structured telemetry                    |

The eight executed local checks cover selected `RATE-01` through `RATE-06` properties of the sequential limiter.

The broader matrix remains proposed integration, concurrency, distributed-system and load-testing scope.

# **Part IX — Applying the Lesson to Our Projects**

## **47. Universal Agent Harness — resource management architecture**

Rate limiting and capacity management are relevant to Universal Agent Harness, but they must respect its established lightweight, model-agnostic product boundaries.

Conceptual responsibility mapping, not an inspection or modification of the existing repository.

### **Responsibility allocation**

| Responsibility                     | Recommended boundary                |
| ---------------------------------- | ----------------------------------- |
| Per-run model and tool budgets     | Kernel                              |
| Immutable effective configuration  | Kernel                              |
| Mandatory authorization            | Kernel policy gate                  |
| Provider-specific token accounting | Provider adapter                    |
| Rate-limit response parsing        | Provider adapter                    |
| Normalized usage evidence          | Kernel and adapter contracts        |
| Shared provider-capacity control   | Optional integration                |
| Distributed tenant scheduling      | Application or external gateway     |
| Durable queued execution           | Application and optional durability |
| Capacity and overload verification | Evaluation tooling                  |

A provider-specific `429` response should be normalized appropriately without requiring Claude-specific concepts to define the entire kernel.

Similarly, dependency throttling, waiting for capacity and queue saturation do not inherently require adding public run states.

Preserve the existing product characteristics:

- Exactly 13 public run states.
- Python-first SDK and model-agnostic kernel.
- Immutable effective configuration pinned per run.
- Mandatory kernel tool policy gate.
- Optional durable execution and recovery.
- No built-in subagents or managed Agent Profile Registry.

The baseline of 57 development steps, 171 step requirements and 114 POS/NEG test identifiers remains unchanged.

## **48. CoreBase DevFlow — capacity-aware engineering execution**

For CoreBase DevFlow, the main application is managing the execution of AI-assisted engineering activities without unnecessarily exhausting context, tokens or provider capacity.

Consider several engineering Skills being executed concurrently across development steps.

| Engineering workload  | Capacity consideration                            |
| --------------------- | ------------------------------------------------- |
| Architecture analysis | Potentially large input context                   |
| Technical design      | Large structured-artifact generation              |
| Implementation        | Repeated model and tool operations                |
| Verification          | Source reads, test execution and failure analysis |
| Documentation         | Potentially large output generation               |

A capacity-aware workflow should account for the different costs of these activities.

### **Recommended execution architecture**

\#chatgpt-mermaid-\_r_6b8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6b8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6b8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6b8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6b8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6b8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6b8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6b8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6b8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6b8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6b8\_ p{margin:0;}#chatgpt-mermaid-\_r_6b8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b8\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b8\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6b8\_ .label text,#chatgpt-mermaid-\_r_6b8\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b8\_ .node rect,#chatgpt-mermaid-\_r_6b8\_ .node circle,#chatgpt-mermaid-\_r_6b8\_ .node ellipse,#chatgpt-mermaid-\_r_6b8\_ .node polygon,#chatgpt-mermaid-\_r_6b8\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .rough-node .label text,#chatgpt-mermaid-\_r_6b8\_ .node .label text,#chatgpt-mermaid-\_r_6b8\_ .image-shape .label,#chatgpt-mermaid-\_r_6b8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6b8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .rough-node .label,#chatgpt-mermaid-\_r_6b8\_ .node .label,#chatgpt-mermaid-\_r_6b8\_ .image-shape .label,#chatgpt-mermaid-\_r_6b8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6b8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6b8\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b8\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b8\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6b8\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6b8\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6b8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6b8\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_6b8\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b8\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6b8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6b8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6b8\_ .icon-shape,#chatgpt-mermaid-\_r_6b8\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6b8\_ .icon-shape p,#chatgpt-mermaid-\_r_6b8\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_6b8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6b8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6b8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6b8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6b8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6b8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6b8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6b8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6b8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6b8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6b8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6b8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .node rect,#chatgpt-mermaid-\_r_6b8\_ .node circle,#chatgpt-mermaid-\_r_6b8\_ .node ellipse,#chatgpt-mermaid-\_r_6b8\_ .node polygon,#chatgpt-mermaid-\_r_6b8\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6b8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6b8\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6b8\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6b8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6b8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Eligible engineering activityResolve required Skill andartifactsEstimate task resourcedemandDependencies and capacityavailable?Hold or defer eligible workCreate scoped executioncontextExecute SkillPersist structured artifactsRecord actual usage andverification evidenceIndependent acceptanceNoYes

### **Important engineering implications**

| Concern                                 | Recommended design                                  |
| --------------------------------------- | --------------------------------------------------- |
| Too many simultaneous coding activities | Bound execution concurrency                         |
| Repeated rate-limit failures            | Coordinate retries and workload admission           |
| Large documentation context             | Load relevant artifacts selectively                 |
| Previous Skill context carryover        | Preserve independent task contexts                  |
| Excessive generation                    | Use focused artifact contracts                      |
| Failed engineering checks               | Diagnose defects rather than retry blindly          |
| Interrupted work                        | Recover verified progress from persistent artifacts |

For a repository-level engineering kit, a full distributed scheduling platform may be unnecessary.

Start with simple execution controls, deterministic artifacts and host-supported capacity management.

Continue treating Deep Refactored V4 as the authoritative CoreBase DevFlow baseline. Introduce new infrastructure only when dependency analysis and comparative verification demonstrate concrete benefits.

No project files were inspected or modified during this lesson.

## **49. Architecture Decision Record**

### **ADR-CCDV-D2-003 — Multi-dimensional capacity control and bounded scheduling**

| Field                    | Decision                                                                                                    |
| ------------------------ | ----------------------------------------------------------------------------------------------------------- |
| Status                   | Proposed instructional decision                                                                             |
| Context                  | Enterprise AI workloads consume unequal request, input-token, output-token and concurrency capacity         |
| Decision                 | Coordinate multi-dimensional rate limiting, bounded queues, deadline-aware admission and concurrency limits |
| Rate limiting            | Apply burst-aware capacity accounting                                                                       |
| Queue policy             | Bound waiting work and reject or defer excess demand                                                        |
| Tenant policy            | Apply hierarchical allocations and appropriate fairness                                                     |
| Provider integration     | Observe actual token usage and applicable rate-limit metadata                                               |
| Alternatives             | Request-count-only limiting, unrestricted queues, independent local limiters and centralized coordination   |
| Rationale                | Prevent overload, reduce retry amplification and protect latency-sensitive workloads                        |
| Evidence                 | Eight local sequential admission checks passed                                                              |
| Consequences             | Additional accounting, scheduling, configuration and operational responsibilities                           |
| Reconsideration criteria | Adjust controls based on representative throughput, latency, fairness and accepted-outcome evidence         |

The ADR describes an instructional architecture, not an approved production implementation.

## **50. Common engineering anti-patterns**

| Anti-pattern                                                 | Better architecture                                  |
| ------------------------------------------------------------ | ---------------------------------------------------- |
| Manage only requests per minute                              | Account for request and token dimensions             |
| Assume a large context window increases throughput           | Treat context capacity and rate limits separately    |
| Assume `max_tokens` equals actual provider OTPM consumption  | Distinguish actual generation from local reservation |
| Assume every input request achieves a cache hit              | Include cache-miss capacity                          |
| Increase RPM when OTPM is the bottleneck                     | Optimize the binding constraint                      |
| Dispatch every request immediately                           | Apply admission control                              |
| Configure independent unrestricted limiters on every replica | Coordinate global capacity                           |
| Consume one resource before checking all others              | Reserve required resources atomically                |
| Allow queues to grow indefinitely                            | Enforce queue bounds                                 |
| Reset deadlines when jobs leave the queue                    | Preserve original execution deadlines                |
| Treat larger queues as increased processing capacity         | Reduce arrivals or increase service rate             |
| Count queued requests without considering token cost         | Measure anticipated workload                         |
| Allow background processing to dominate interactive capacity | Protect priority workloads                           |
| Always favor smaller jobs                                    | Apply appropriate fairness                           |
| Increase concurrency indefinitely                            | Measure saturation and tail latency                  |
| Retry every provider 429 immediately                         | Inspect constraints and apply controlled recovery    |
| Treat provider headers as exclusive reservations             | Coordinate local accounting                          |
| Interpret queue completion as business success               | Verify actual execution outcomes                     |
| Assume local prototype tests prove distributed correctness   | Perform concurrency and load testing                 |

## **51. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                                          | Correct engineering reasoning                                       |
| ---------------------------------------------------------------------- | ------------------------------------------------------------------- |
| API reports available RPM but requests receive 429                     | Inspect input-token, output-token and other applicable restrictions |
| Large RAG requests exhaust input capacity                              | Reduce irrelevant context and improve eligible cache reuse          |
| Generated responses exhaust output throughput                          | Reduce unnecessary output or obtain approved capacity               |
| Application sets high `max_tokens`                                     | Distinguish provider generation accounting from local reservation   |
| Stable instructions are repeatedly cached                              | Account for cache-aware input throughput where applicable           |
| New deployment experiences cold-cache misses                           | Reserve additional input capacity and control ramp-up               |
| Requests arrive faster than workers process them                       | Expect backlog growth                                               |
| Queue continually grows                                                | Introduce backpressure or load shedding                             |
| Fixed-window reset produces sudden bursts                              | Consider token-bucket or sliding-window limiting                    |
| Large request exceeds bucket capacity                                  | Restructure or reject; waiting alone cannot resolve it              |
| A multi-resource admission fails partway through                       | Prevent partial reservation leakage                                 |
| A background tenant dominates capacity                                 | Introduce tenant fairness and workload isolation                    |
| Interactive requests expire while queued                               | Apply deadline-aware admission                                      |
| One large queued job blocks smaller eligible jobs                      | Address head-of-line blocking                                       |
| Small jobs indefinitely delay larger jobs                              | Apply aging or cost-aware fairness                                  |
| All gateway replicas enforce the full organization limit independently | Coordinate shared capacity                                          |
| Provider latency rises as concurrency increases                        | Reduce or adapt concurrency                                         |
| Circuit breaker remains closed despite throughput exhaustion           | Apply rate or concurrency limiting                                  |
| Provider returns `retry-after`                                         | Respect eligible retry scheduling                                   |
| Usage headers show remaining capacity                                  | Treat them as observations, not reservations                        |
| Overall completion rate is high but queue latency is unacceptable      | Evaluate service objectives, not eventual completion alone          |

### **High-value distinctions**

| Do not confuse                                  | Correct distinction                                           |
| ----------------------------------------------- | ------------------------------------------------------------- |
| RPM and concurrency                             | Requests over time versus simultaneous execution              |
| ITPM and context window                         | Aggregate input throughput versus per-invocation capacity     |
| OTPM and `max_tokens`                           | Actual generation throughput versus individual output ceiling |
| Provider token accounting and local reservation | Observed consumption versus anticipated demand                |
| Token bucket and LLM tokens                     | Capacity-credit algorithm versus text-processing units        |
| Rate limiting and backpressure                  | Consumption control versus upstream slowdown                  |
| Backpressure and load shedding                  | Reduce production versus reject excess work                   |
| Circuit breaker and rate limiter                | Dependency-health control versus capacity control             |
| Queue capacity and service capacity             | Waiting-work storage versus processing throughput             |
| Tenant quota and organization limit             | Allocated share versus shared global boundary                 |
| Cache hit and context reduction                 | Processing/accounting reuse versus smaller model input        |

## **52. Official technical references**

| Reference                                                                                                                                                               | Learning purpose                          |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- |
| [Claude API rate limits](https://platform.claude.com/docs/en/api/rate-limits?utm_source=chatgpt.com)                                                                    | RPM, ITPM, OTPM and response headers      |
| [Claude workspace rate-limit API](https://platform.claude.com/docs/en/api/organization/workspaces/rate_limits?utm_source=chatgpt.com)                                   | Workspace-specific capacity configuration |
| [Claude token counting](https://platform.claude.com/docs/en/build-with-claude/token-counting?utm_source=chatgpt.com)                                                    | Input-demand estimation                   |
| [Claude prompt caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching?utm_source=chatgpt.com)                                                    | Cache-aware context processing            |
| [AWS — Fail fast and limit queues](https://docs.aws.amazon.com/wellarchitected/latest/framework/rel_mitigate_interaction_failure_fail_fast.html?utm_source=chatgpt.com) | Bounded waiting and overload containment  |
| [AWS — Throttle requests](https://docs.aws.amazon.com/wellarchitected/latest/framework/rel_mitigate_interaction_failure_throttle_requests.html?utm_source=chatgpt.com)  | Throughput protection                     |
| [Python asyncio queues](https://docs.python.org/3/library/asyncio-queue.html?utm_source=chatgpt.com)                                                                    | Asynchronous queue implementation         |

The Claude-specific capacity and token-accounting distinctions were checked against current documentation. Exact limits depend on the selected model, organization, workspace and deployment platform.

The capacity allocations, banking workload, simulators and proposed architecture are hypothetical teaching examples. Eight local Python checks were executed, but no live Claude requests, distributed limiter tests or production load benchmarks were performed.

## **53. Lesson summary**

**Multi-dimensional rate limits**

Manage request, input-token and output-token throughput independently.

**Cache-aware throughput**

Account for applicable cache reads, cache creation and uncached input.

**Token bucket**

Regulate sustained consumption while permitting bounded bursts.

**Atomic admission**

Check and reserve all required capacity dimensions together.

**Concurrency**

Limit simultaneous execution independently of throughput.

**Bounded queues**

Buffer temporary demand without permitting unlimited backlog.

**Backpressure**

Signal upstream workloads to reduce production.

**Load shedding**

Reject excess work before it destabilizes the system.

**Tenant fairness**

Protect workload allocations against noisy neighbors.

**Adaptive concurrency**

Adjust in-flight capacity according to operational observations.

**Capacity verification**

Test overload, recovery, fairness and actual business outcomes.

### **Final professional developer decision rule**

**Authenticate → Classify workload → Estimate resource demand → Check tenant and global capacity → Reserve resources atomically → Apply bounded queueing → Propagate backpressure → Dispatch within rate and concurrency limits → Reconcile actual usage → Adapt using operational evidence.**

The most important principles to retain:

**Rate limits ≠ concurrency limits.**

**Context capacity ≠ token throughput.**

**Cache reuse ≠ unlimited capacity.**

**Larger queues ≠ higher throughput.**

**Backpressure ≠ retry.**

**Equal request allocation ≠ equal computational resource allocation.**

**A reliable AI gateway admits only the work it can safely process within its capacity, security and business constraints.**

# **CCDV-P learning progress**

**Overall curriculum**

# **13/54 · 24.1%**

**Phase 0 — Developer Foundations**

4/4 completed

**Domain 1 — Advanced Agent Architecture**

6/6 completed

**Domain 2 — Production Integration**

3/7 · 42.9%

2.1 — Production Tool Integration and Contract Design

2.2 — Timeouts, Retries, Circuit Breakers and Recovery

2.3 — Rate Limits, Token Throughput, Queues and Backpressure

2.4 — Batch Pipelines, Tenant Quotas and Capacity Planning

2.5 — Remote MCP, Authentication and Tool Contract Versioning

2.6 — Model/Prompt Migration, Platform Parity and Progressive Delivery

2.7 — Production RAG, Agentic Search and Grounding Diagnostics

Progress represents completed instructional walkthroughs, not independently demonstrated certification proficiency.

**Lesson 2.3 complete.**

## **Next: Lesson 2.4 — Batch Pipelines, Tenant Quotas and Capacity Planning**

We will extend this lesson into large-scale enterprise processing, covering Claude Message Batches API, synchronous versus asynchronous inference, durable batch pipelines, partial batch failures, tenant quotas, workload prioritization, capacity forecasting, throughput economics and production capacity planning.
