---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 1.6 — Cache-Safe Instructions and Large Tool Catalogs**

**CCDV-P · Domain 1 — Advanced Agent Architecture and Orchestration · Lesson 10/54**

**Core principle:** A production agent should minimize repeated context-processing costs and unnecessary tool exposure without compromising instruction correctness, execution security or task quality.

Prompt caching, instruction modularization, dynamic tool discovery and programmatic tool calling address different sources of inefficiency in agent execution.

In Lesson 1.5, we studied how to reduce accumulated context through editing, compaction and persistent memory. In this lesson, we focus on how to construct efficient model requests in the first place.

This is the final lesson of Domain 1. It also brings together several architectural concepts directly relevant to Universal Agent Harness and CoreBase DevFlow.

## **1. Lesson objectives**

| Competency                  | Engineering outcome                                                 |
| --------------------------- | ------------------------------------------------------------------- |
| Prompt caching              | Reuse previously processed input prefixes                           |
| Cache breakpoints           | Establish effective caching boundaries                              |
| Prefix stability            | Prevent unnecessary cache invalidation                              |
| Instruction modularization  | Separate stable instructions from task-specific content             |
| Cache economics             | Calculate cache creation, read and ordinary input costs             |
| Large tool catalogs         | Reduce unnecessary tool-definition consumption                      |
| Deferred tool loading       | Introduce tool definitions when needed                              |
| Tool search                 | Discover relevant capabilities dynamically                          |
| Programmatic tool calling   | Reduce repeated inference and intermediate context                  |
| Context-harness integration | Coordinate caching, tool discovery and context isolation            |
| Evaluation                  | Verify actual cost, latency, security and task-quality improvements |

## **2. The fundamental engineering problem**

Consider an enterprise banking assistant with access to 200 tools across several business domains.

| Tool category        | Number of tools |
| -------------------- | --------------- |
| Customer information | 35              |
| Transactions         | 40              |
| Refunds and disputes | 25              |
| Risk and compliance  | 30              |
| Knowledge retrieval  | 20              |
| Reporting            | 25              |
| Internal operations  | 25              |
| **Total**            | **200**         |

An employee asks:

> Retrieve the status of refund R-101 and explain the applicable refund policy.

The task may require only two tools:

```
get_refund_status
search_refund_policy
```

However, a poorly designed agent might include all 200 tool definitions in every model request, together with every enterprise instruction, previous conversation and historical tool result.

This creates unnecessary processing overhead.

**Unoptimized model request**

All enterprise instructions

**12,000 tokens**

All 200 tool definitions

**60,000 tokens**

Conversation history

**15,000 tokens**

Relevant evidence and current task

**3,000 tokens**

**Total input**

# **90,000 tokens**

Hypothetical token allocation, not measured Claude API usage.

The developer faces three different optimization problems.

| Problem                                      | Appropriate mechanism                     |
| -------------------------------------------- | ----------------------------------------- |
| Repeatedly processing identical instructions | Prompt caching                            |
| Including irrelevant capabilities            | Tool selection and deferred loading       |
| Carrying unnecessary historical information  | Context editing, compaction and isolation |

The distinction is essential: **caching unnecessary context makes it cheaper to process, but does not make that context necessary.**

A well-designed context harness addresses all three problems.

## **3. Prompt caching — first principles**

Without prompt caching, repeated model requests must process their supplied input context.

Consider an application that uses the same 20,000-token system prompt for hundreds of requests.

Although each employee asks a different question, the underlying instructions remain unchanged.

Prompt caching allows the provider to reuse previously processed portions of that input.

**Without prompt caching**

Request 1

Process shared instructions

Task

Request 2

Process shared instructions

Task

Request 3

Process shared instructions

Task

**With prompt caching**

Request 1

Process and create cache

Task

Request 2

Reuse cached prefix

Task

Request 3

Reuse cached prefix

Task

Conceptual processing model. Cache reads still incur applicable charges, and the cached input still occupies context capacity.

Claude supports automatic caching and explicitly placed cache breakpoints. Both operate on matching prompt prefixes.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **What is actually reused?**

At a conceptual level, transformer models compute intermediate representations of input tokens during the prefill stage. Reusing suitable intermediate computations reduces the need to repeat that processing.

The provider manages its internal caching implementation. Developers do not directly manipulate the underlying attention tensors.

### **Prompt caching is not response caching**

| Mechanism           | What is reused                                                |
| ------------------- | ------------------------------------------------------------- |
| Prompt caching      | Processing of matching input prefixes                         |
| Response caching    | Previously generated application response                     |
| Semantic caching    | A previous response for a sufficiently similar request        |
| Retrieval caching   | Previously retrieved information                              |
| Tool-result caching | Previous operation results under a defined freshness contract |
| Persistent memory   | Stored knowledge available across executions                  |

A prompt-cache hit does not mean Claude returns the same answer as before.

The current request still undergoes model inference.

**Prompt caching optimizes computation, not business-result correctness.**

## **4. Understanding prefix-based caching**

A prefix is the ordered beginning of the model input.

Suppose two requests have the following structures.

```
Request A:
    Instructions X
    Instructions Y
    Banking policy document
    Question A

Request B:
    Instructions X
    Instructions Y
    Banking policy document
    Question B
```

The shared prefix can potentially be reused.

Now consider:

```
Request C:
    Instructions X
    Current timestamp
    Instructions Y
    Banking policy document
    Question C
```

If the timestamp changes on every request, matching may stop before the subsequent otherwise stable content.

The order of context therefore matters.

**Poor prefix design**

Request A

Timestamp A

Stable instructions

Task

Request B

Timestamp B

Stable instructions

Task

The changing value appears before the reusable content.

**Cache-safe prefix design**

Request A

Stable instructions

Timestamp A

Task

Request B

Stable instructions

Timestamp B

Task

Changing information appears after the reusable prefix.

Cache matching is not semantic similarity matching.

Two instructions expressing the same meaning but using different wording should not be assumed to share a cache entry.

## **5. Claude's prompt serialization hierarchy**

Claude's caching hierarchy follows this order:

**1. Tools**

Tool definitions and applicable configuration

**2. System**

System instructions and reference content

**3. Messages**

User messages, assistant responses and tool results

Changing an earlier prefix component generally invalidates matching cache entries for the affected suffix.

This order is important because the developer cannot simply rearrange the top-level API fields to make system instructions appear before tools.

The provider determines the effective serialization.

For example, changing an ordinary eagerly loaded tool definition can invalidate reusable system and message prefixes as well.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Implication for agent harnesses**

A runtime that dynamically reconstructs its tool list on every turn may experience unnecessary cache misses.

However, keeping a huge unrestricted tool list simply to preserve cache stability is also undesirable.

Deferred tool loading provides a way to address this conflict, which we will study later in this lesson.

## **6. Automatic versus explicit caching**

Claude provides two mechanisms for establishing cache boundaries.

| Approach          | How it works                                                   | Best suited for                                     |
| ----------------- | -------------------------------------------------------------- | --------------------------------------------------- |
| Automatic caching | API manages a moving cache boundary                            | Growing multi-turn conversations                    |
| Explicit caching  | Application places markers on selected blocks                  | Stable instructions, documents and layered prefixes |
| Combined approach | Explicit stable boundaries plus automatic conversation caching | Long-running applications with several reuse layers |

### **Option A — Automatic caching**

```
import osfrom anthropic import Anthropicclient = Anthropic()response = client.messages.create(    model=os.environ["CLAUDE_MODEL"],    max_tokens=1024,    system=SYSTEM_INSTRUCTIONS,    messages=[        {            "role": "user",            "content": "Explain refund R-101."        }    ],    cache_control={        "type": "ephemeral"    })
```

The top-level `cache_control` field enables automatic placement on the applicable final cacheable block.

As a conversation grows, the automatic boundary can move forward.

### **Option B — Explicit cache breakpoints**

```
response = client.messages.create(    model=os.environ["CLAUDE_MODEL"],    max_tokens=1024,    system=[        {            "type": "text",            "text": SHARED_INSTRUCTIONS,            "cache_control": {                "type": "ephemeral"            }        },        {            "type": "text",            "text": TASK_SPECIFIC_INSTRUCTIONS        }    ],    messages=[        {            "role": "user",            "content": CURRENT_REQUEST        }    ])
```

The breakpoint identifies the prefix ending at the marked block.

It does not cache only that individual block independently of the preceding input.

Both examples are reference implementations based on the current documented interface. The selected SDK, model and hosting platform must support the configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



## **7. Cache breakpoints — designing reusable layers**

A cache breakpoint marks the end of a reusable prefix.

For an enterprise banking assistant, different parts of the input may have different lifetimes.

**Core tool definitions**

Stable across application requests

**General enterprise instructions**

Stable across business domains

Cache breakpoint 1

**Banking domain instructions**

Stable across banking tasks

**Applicable policy document**

Stable while the document version remains applicable

Cache breakpoint 2

**Conversation history**

Changes as the interaction progresses

Cache breakpoint 3

**Current request**

Frequently changes

Illustrative layered cache design. Each breakpoint covers the preceding prefix, not a separately reusable arbitrary fragment.

Suppose the applicable policy document changes from version 7 to version 8.

The longer prefix containing the old document will no longer match. An earlier breakpoint can still allow reuse of unchanged enterprise instructions.

### **Why multiple breakpoints help**

| Breakpoint           | Reusable portion                             |
| -------------------- | -------------------------------------------- |
| Core instructions    | Shared application foundation                |
| Domain instructions  | Application foundation plus domain rules     |
| Reference document   | Previous layers plus stable document         |
| Conversation history | Previous layers plus accumulated interaction |

Claude permits up to four cache breakpoints in a request, including applicable automatically placed markers. Cache lookup also has a documented backward-search limit of 20 block positions from a breakpoint, with specific counting rules for tool blocks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+2



This matters when a single interaction adds many new content blocks.

A professional developer should place stable boundaries deliberately rather than assume the API will discover every historically cached prefix.

## **8. Cache lifetime and expiration**

Claude supports two standard cache lifetimes.

| Cache configuration | Typical use                                       |
| ------------------- | ------------------------------------------------- |
| Five-minute TTL     | Interactive applications and frequent agent turns |
| One-hour TTL        | Less frequent requests and longer-running tasks   |

TTL stands for **Time to Live**.

A matching cache read refreshes the lifetime according to the applicable service behavior. The time spent generating the response counts toward the cache lifetime.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Explicit one-hour cache**

```
system = [    {        "type": "text",        "text": ENTERPRISE_INSTRUCTIONS,        "cache_control": {            "type": "ephemeral",            "ttl": "1h"        }    }]
```

### **Example lifetime scenario**

Illustrative five-minute sliding lifetime.

The longer cache lifetime is not automatically the better choice. It has a higher creation cost.

Select TTL according to actual request-arrival patterns, expected reuse and task duration.

## **9. Prompt-cache pricing and economics**

For models using the common Claude cache-pricing schedule, the following multipliers apply relative to ordinary input pricing.

| Token category             | Price multiplier |
| -------------------------- | ---------------- |
| Ordinary input             | 1.00×            |
| Five-minute cache creation | 1.25×            |
| One-hour cache creation    | 2.00×            |
| Cache read                 | 0.10×            |

Some newer models have different cache-read multipliers, so always verify the selected model's pricing.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+2



### **Cost formula**

\\[ C = \frac{P\_{\text{in}}}{10^6} (I + 1.25W_5 + 2W\_{60} + 0.1R) + \frac{P\_{\text{out}}}{10^6}O \\]

Where:

| Variable              | Meaning                                 |
| --------------------- | --------------------------------------- |
| \\(I\\)               | Ordinary uncached input tokens          |
| \\(W_5\\)             | Five-minute cache-creation tokens       |
| \\(W\_{60}\\)         | One-hour cache-creation tokens          |
| \\(R\\)               | Cache-read tokens                       |
| \\(O\\)               | Output tokens                           |
| \\(P\_{\text{in}}\\)  | Price per million ordinary input tokens |
| \\(P\_{\text{out}}\\) | Price per million output tokens         |

This formula assumes the common 0.10× cache-read multiplier and excludes other service-specific charges.

### **Worked example**

Assume a 20,000-token stable prefix, 2,000 task-specific tokens per request and ten requests within a reusable cache lifetime.

Assume ordinary input pricing of $3 per million tokens.

| Calculation                       | Without cache | Five-minute cache |
| --------------------------------- | ------------- | ----------------- |
| Stable prefix creation            | —             | $0.075            |
| Stable prefix processing or reads | $0.600        | $0.054            |
| Task-specific input               | $0.060        | $0.060            |
| **Total input cost**              | **$0.660**    | **$0.189**        |

The modeled saving is $0.471, or approximately 71.4% of input cost.

Output generation is excluded because we assume it remains unchanged.

### **Interactive cache economics simulator**

Stable prefix tokens

**20,000**

Dynamic tokens per request

**2,000**

Number of requests

**10**

Cache misses requiring new writes

**1**

Assumed input price / million tokens

**$3.00**

5-minute cache1-hour cache

Without caching

**$0.660**

With caching

**$0.189**

Modeled cache-hit rate

# **90.0%**

Input cost reduction

# **71.4%**

Assumes equal-sized prefixes, complete prefix hits, one cache creation per miss and a 0.10× read multiplier. Prices and hit patterns are illustrative rather than measured.

Notice that caching can increase cost when requests rarely reuse the cached prefix.

The existence of a cache marker does not establish an economic benefit.

## **10. Cache break-even analysis**

Suppose the same prefix is processed \\(N\\) times, with one cache write and all remaining requests producing cache hits.

Without caching:

\\[ C\_{\text{normal}}=N \\]

With caching:

\\[ C\_{\text{cache}}=w+(N-1)r \\]

Where \\(w\\) is the cache-write multiplier and \\(r\\) is the cache-read multiplier.

Using the common pricing schedule:

| Requests using the same prefix | No cache | 5-minute cache | 1-hour cache |
| ------------------------------ | -------- | -------------- | ------------ |
| 1                              | 1.00     | 1.25           | 2.00         |
| 2                              | 2.00     | 1.35           | 2.10         |
| 3                              | 3.00     | 1.45           | 2.20         |
| 5                              | 5.00     | 1.65           | 2.40         |
| 10                             | 10.00    | 2.15           | 2.90         |

No cache5-minute cache1-hour cache

03691214710

Relative processing cost for the stable prefix only, assuming every request after the first is a hit.

Under these assumptions:

- A five-minute cache becomes economical on the second request.
- A one-hour cache becomes economical on the third request.

The one-hour cache may outperform the five-minute alternative when it prevents enough additional cache writes caused by expiration.

The correct TTL decision depends on **reuse frequency and cache lifetime**, not simply the number of requests made per day.

## **11. Cache-hit observability — how to verify caching actually works**

A professional developer should never infer cache effectiveness solely from the presence of `cache_control`.

The API response includes usage information that allows the application to distinguish ordinary input processing from cache creation and cache reads.

### **Python instrumentation**

```
usage = response.usageprint({    "input_tokens": usage.input_tokens,    "output_tokens": usage.output_tokens,    "cache_creation_input_tokens":        usage.cache_creation_input_tokens,    "cache_read_input_tokens":        usage.cache_read_input_tokens})
```

### **Illustrative first request**

```
{
  "input_tokens": 2000,
  "output_tokens": 500,
  "cache_creation_input_tokens": 20000,
  "cache_read_input_tokens": 0
}
```

The reusable prefix is being created.

### **Illustrative second request**

```
{
  "input_tokens": 2000,
  "output_tokens": 500,
  "cache_creation_input_tokens": 0,
  "cache_read_input_tokens": 20000
}
```

The reusable prefix is being read from cache.

### **Illustrative partial cache hit**

```
{
  "input_tokens": 2000,
  "output_tokens": 500,
  "cache_creation_input_tokens": 5000,
  "cache_read_input_tokens": 15000
}
```

The application reused part of the input and created another cache segment.

### **Important usage metrics**

| Metric                        | Interpretation                                     |
| ----------------------------- | -------------------------------------------------- |
| `input_tokens`                | Input not counted as cache creation or cache reads |
| `cache_creation_input_tokens` | Input used to create cache entries                 |
| `cache_read_input_tokens`     | Input read from existing cache entries             |
| `output_tokens`               | Generated output consumption                       |

The total accounted input is:

\\[ T\_{\text{input}}=I+W+R \\]

A useful token-weighted cache reuse metric is:

\\[ H\_{\text{tokens}}=\frac{R}{I+W+R} \\]

For the second request, 20,000 of 22,000 accounted input tokens were cache reads.

The token-weighted reuse rate is approximately 90.9%.

This is different from request-level cache-hit rate.

A request-level metric may report a hit whenever any cached tokens are reused, even if most of the request remains uncached.

## **12. Cache misses and invalidation**

Consider a banking assistant with a stable system prompt and a large tool catalog.

Several seemingly minor changes can prevent cache reuse.

| Configuration change                    | Potential effect                                  |
| --------------------------------------- | ------------------------------------------------- |
| Change an eagerly loaded tool schema    | Invalidates affected tool and subsequent prefixes |
| Change system instructions              | Invalidates affected system and message prefixes  |
| Change `tool_choice`                    | Affects message-level cache reuse                 |
| Change thinking or effort configuration | Model-dependent cache invalidation                |
| Insert a timestamp near the beginning   | Changes the matching prefix                       |
| Reorder tools or instruction blocks     | Can change prefix identity                        |
| Change the model                        | Do not assume cross-model cache reuse             |
| Exceed cache lifetime                   | Requires a new cache creation                     |
| Change a reference document             | Invalidates prefixes containing that document     |

Anthropic documents several of these invalidation behaviors in its tool-use caching guide.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Diagnosing an unexpected cache miss**

\#chatgpt-mermaid-\_r_3im\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3im\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3im\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3im\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3im\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3im\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3im\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3im\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3im\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3im\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3im\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3im\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3im\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3im\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3im\_ p{margin:0;}#chatgpt-mermaid-\_r_3im\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3im\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3im\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3im\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3im\_ .label text,#chatgpt-mermaid-\_r_3im\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3im\_ .node rect,#chatgpt-mermaid-\_r_3im\_ .node circle,#chatgpt-mermaid-\_r_3im\_ .node ellipse,#chatgpt-mermaid-\_r_3im\_ .node polygon,#chatgpt-mermaid-\_r_3im\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3im\_ .rough-node .label text,#chatgpt-mermaid-\_r_3im\_ .node .label text,#chatgpt-mermaid-\_r_3im\_ .image-shape .label,#chatgpt-mermaid-\_r_3im\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3im\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3im\_ .rough-node .label,#chatgpt-mermaid-\_r_3im\_ .node .label,#chatgpt-mermaid-\_r_3im\_ .image-shape .label,#chatgpt-mermaid-\_r_3im\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3im\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3im\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3im\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3im\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3im\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3im\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3im\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3im\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3im\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_3im\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3im\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3im\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3im\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3im\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3im\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3im\_ .icon-shape,#chatgpt-mermaid-\_r_3im\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3im\_ .icon-shape p,#chatgpt-mermaid-\_r_3im\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_3im\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3im\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3im\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3im\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3im\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3im\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3im\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3im\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3im\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3im\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3im\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3im\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3im\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3im\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3im\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3im\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3im\_ .node rect,#chatgpt-mermaid-\_r_3im\_ .node circle,#chatgpt-mermaid-\_r_3im\_ .node ellipse,#chatgpt-mermaid-\_r_3im\_ .node polygon,#chatgpt-mermaid-\_r_3im\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3im\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3im\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3im\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3im\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3im\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Expected cache hit missingSame model andenvironment?Investigate configurationdifferencesPrefix content unchanged?Inspect tool and instructionchangesCache lifetime still valid?Reconsider TTL or requestcadencePrefix meets minimum tokenrequirement?Prefix is not eligibleInspect breakpointplacement and blocklookbackInspect usage and cachediagnosticsNoYesNoYesNoYesNoYes

### **Minimum cacheable prefix**

A cache marker on a very short prompt may not produce cache creation.

The minimum eligible prefix size varies by model and hosting platform. Current Claude documentation includes model-dependent thresholds such as 512, 1,024 and 2,048 tokens, among others.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Avoid artificially padding instructions with irrelevant content merely to reach a caching threshold.

That increases context consumption without creating meaningful business value.

## **13. Advanced cache design — mixed lifetimes**

Different portions of a request may have different reuse patterns.

For example, enterprise instructions may remain stable for hours, whereas conversation history changes every few seconds.

A layered design can assign a longer lifetime to the earlier stable prefix and a shorter lifetime to later conversation content.

```
system = [    {        "type": "text",        "text": ENTERPRISE_RULES,        "cache_control": {            "type": "ephemeral",            "ttl": "1h"        }    },    {        "type": "text",        "text": DOMAIN_INSTRUCTIONS    }]messages = [    {        "role": "user",        "content": [            {                "type": "text",                "text": STABLE_CASE_CONTEXT,                "cache_control": {                    "type": "ephemeral",                    "ttl": "5m"                }            },            {                "type": "text",                "text": CURRENT_QUESTION            }        ]    }]
```

When mixing cache lifetimes, longer-TTL entries must precede shorter-TTL entries.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



The developer must also independently verify that the cached case context remains applicable to the current user and task.

A cache lifetime is not a business-data freshness guarantee.

For example, a cached financial record must not be treated as current simply because its cache entry has not expired.

## **14. Designing cache-safe instructions**

Cache-safe instructions have stable content, stable ordering and clearly separated responsibilities.

A useful enterprise instruction hierarchy is:

| Layer                   | Example                            | Expected change frequency |
| ----------------------- | ---------------------------------- | ------------------------- |
| Platform instructions   | General agent behavior             | Infrequent                |
| Enterprise instructions | Security and engineering standards | Infrequent                |
| Project instructions    | Repository conventions             | Occasional                |
| Skill instructions      | Specialized engineering workflow   | Per task type             |
| Task objective          | Implement a specific feature       | Per execution             |
| Dynamic context         | Current evidence and observations  | Per turn                  |

### **Poor instruction architecture**

```
SYSTEM PROMPT

Current time: ...
Run identifier: ...
Current development step: ...

General engineering standards...

Product architecture...

All available Skill instructions...

Previous implementation history...

Current user request...
```

This structure mixes stable and volatile information.

It also loads instructions that may not be relevant to the current task.

### **Improved instruction architecture**

```
STABLE PREFIX

General engineering standards
Mandatory application behavior
Applicable shared contracts

CACHE BOUNDARY

TASK-SPECIFIC SUFFIX

Selected Skill instructions
Relevant engineering artifacts
Current development step
Current request
```

The instruction prefix should remain identical where reuse is intended.

Dynamic request metadata should remain outside that prefix unless there is a genuine requirement for it to appear earlier.

### **Security qualification**

Cache-safe ordering must not change the instruction authority hierarchy.

Do not move an untrusted retrieved document into a privileged system-instruction role simply to improve cache reuse.

The runtime must preserve the distinction between trusted instructions, user requests and externally retrieved data.

## **15. Instruction modularization and progressive disclosure**

A common problem in enterprise coding agents is the oversized instruction file.

Suppose an organization maintains 30 engineering Skills, each with approximately 3,000 tokens of specialized instructions.

Loading every Skill would introduce approximately 90,000 instruction tokens before any task-specific analysis.

But most engineering tasks require only one or a few Skills.

### **Progressive disclosure architecture**

Load information progressively instead of including every specialized workflow upfront.

Claude Code Skills follow this general approach: a Skill's detailed content is loaded when it is used rather than placing every procedure in the persistent project instruction file.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **Example Skill organization**

```
skills/
├── architecture-design/
│   ├── SKILL.md
│   ├── references/
│   │   └── architecture-contract.md
│   └── templates/
│       └── architecture.json
├── technical-design/
│   ├── SKILL.md
│   └── templates/
├── implementation/
│   ├── SKILL.md
│   └── references/
└── verification/
    ├── SKILL.md
    └── references/
```

Each Skill should have a precise responsibility and explicitly identified dependencies.

Avoid loading all supporting references at invocation time unless the task actually requires them.

## **16. The most important Skill isolation distinction**

There are three different optimization objectives.

| Objective                                                   | Required mechanism     |
| ----------------------------------------------------------- | ---------------------- |
| Do not load unused Skills initially                         | Progressive disclosure |
| Do not repeatedly pay full price for stable instructions    | Prompt caching         |
| Do not carry previous Skill content into the next execution | Context isolation      |

These mechanisms do not replace one another.

### **Same-session Skill execution**

\#chatgpt-mermaid-\_r_3js\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3js\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3js\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3js\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3js\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3js\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3js\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3js\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3js\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3js\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3js\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3js\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3js\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3js\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3js\_ p{margin:0;}#chatgpt-mermaid-\_r_3js\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3js\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3js\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3js\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3js\_ .label text,#chatgpt-mermaid-\_r_3js\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3js\_ .node rect,#chatgpt-mermaid-\_r_3js\_ .node circle,#chatgpt-mermaid-\_r_3js\_ .node ellipse,#chatgpt-mermaid-\_r_3js\_ .node polygon,#chatgpt-mermaid-\_r_3js\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3js\_ .rough-node .label text,#chatgpt-mermaid-\_r_3js\_ .node .label text,#chatgpt-mermaid-\_r_3js\_ .image-shape .label,#chatgpt-mermaid-\_r_3js\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3js\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3js\_ .rough-node .label,#chatgpt-mermaid-\_r_3js\_ .node .label,#chatgpt-mermaid-\_r_3js\_ .image-shape .label,#chatgpt-mermaid-\_r_3js\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3js\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3js\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3js\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3js\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3js\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3js\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3js\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3js\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3js\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_3js\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3js\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3js\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3js\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3js\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3js\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3js\_ .icon-shape,#chatgpt-mermaid-\_r_3js\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3js\_ .icon-shape p,#chatgpt-mermaid-\_r_3js\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_3js\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3js\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3js\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3js\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3js\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3js\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3js\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3js\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3js\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3js\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3js\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3js\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3js\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3js\_ .node rect,#chatgpt-mermaid-\_r_3js\_ .node circle,#chatgpt-mermaid-\_r_3js\_ .node ellipse,#chatgpt-mermaid-\_r_3js\_ .node polygon,#chatgpt-mermaid-\_r_3js\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3js\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3js\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3js\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3js\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3js\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}General instructionsArchitecture SkillTechnical Design SkillImplementation SkillVerification Skill

Even if each Skill is loaded only when invoked, earlier Skill content may remain in the conversation.

Progressive disclosure reduces initial loading but does not inherently remove previous context.

### **Independent Skill execution**

\#chatgpt-mermaid-\_r_3jt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3jt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3jt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3jt\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3jt\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3jt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3jt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3jt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3jt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3jt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3jt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jt\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3jt\_ p{margin:0;}#chatgpt-mermaid-\_r_3jt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jt\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jt\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3jt\_ .label text,#chatgpt-mermaid-\_r_3jt\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jt\_ .node rect,#chatgpt-mermaid-\_r_3jt\_ .node circle,#chatgpt-mermaid-\_r_3jt\_ .node ellipse,#chatgpt-mermaid-\_r_3jt\_ .node polygon,#chatgpt-mermaid-\_r_3jt\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3jt\_ .rough-node .label text,#chatgpt-mermaid-\_r_3jt\_ .node .label text,#chatgpt-mermaid-\_r_3jt\_ .image-shape .label,#chatgpt-mermaid-\_r_3jt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3jt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3jt\_ .rough-node .label,#chatgpt-mermaid-\_r_3jt\_ .node .label,#chatgpt-mermaid-\_r_3jt\_ .image-shape .label,#chatgpt-mermaid-\_r_3jt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3jt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3jt\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jt\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jt\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3jt\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3jt\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3jt\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3jt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3jt\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_3jt\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3jt\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jt\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3jt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3jt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3jt\_ .icon-shape,#chatgpt-mermaid-\_r_3jt\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3jt\_ .icon-shape p,#chatgpt-mermaid-\_r_3jt\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_3jt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3jt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3jt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3jt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3jt\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3jt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3jt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3jt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3jt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3jt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3jt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3jt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3jt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3jt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3jt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3jt\_ .node rect,#chatgpt-mermaid-\_r_3jt\_ .node circle,#chatgpt-mermaid-\_r_3jt\_ .node ellipse,#chatgpt-mermaid-\_r_3jt\_ .node polygon,#chatgpt-mermaid-\_r_3jt\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3jt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3jt\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3jt\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3jt\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3jt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Shared stable instructionsArchitecture contextTechnical design contextImplementation contextVerification contextArchitecture artifactTechnical contractImplementation evidence

Each execution loads the applicable Skill and relevant artifacts rather than inheriting the entire previous conversation.

This is especially valuable for specification-driven software development.

### **Claude Code&#x20;**`context: fork`

Claude Code supports isolated Skill execution through its subagent mechanism.

An illustrative read-only investigation Skill:

```
---
name: architecture-inspect
description: Inspect approved architecture contracts
context: fork
agent: Explore
background: false
disable-model-invocation: true
---

Inspect the architecture artifacts identified
in $ARGUMENTS.

Return:

1. Applicable requirements.
2. Component boundaries.
3. Relevant dependencies.
4. Unresolved architecture questions.

Do not modify project files.
```

According to current Claude Code documentation, this mechanism launches a separate subagent context without inheriting the full parent conversation. The Skill must therefore be sufficiently self-contained.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



The `context: fork` field is a Claude Code-specific extension. It should not be assumed to work identically across every agent host.

Also, separate contexts do not automatically establish filesystem or network isolation.

# **Part II — Large Tool Catalogs**

## **17. Why large tool catalogs create problems**

Tool definitions consume model input capacity.

A tool definition typically contains:

- Tool identity.
- Natural-language description.
- Input parameter schema.
- Parameter descriptions.
- Supported configuration and restrictions.

One tool might have a small schema. A complex enterprise API operation might require hundreds or thousands of tokens to describe accurately.

### **Illustrative catalog growth**

Assume an average of 300 tokens per tool definition.

040K80K120K160K10 tools50 tools100 tools200 tools500 tools

These estimates exclude application instructions, conversation history, tool results and output capacity.

Large tool catalogs can introduce two independent problems:

| Problem                   | Consequence                                           |
| ------------------------- | ----------------------------------------------------- |
| Context consumption       | Less room for relevant evidence                       |
| Tool-selection complexity | More competing capabilities for the model to evaluate |

Caching all tool definitions can reduce repeated processing charges, but it does not remove them from the model's active context.

For a sufficiently large catalog, the better solution may be to expose fewer definitions.

## **18. Four tool-catalog architectures**

**Architecture A — Eager loading**

Every eligible tool is loaded immediately. Simple but expensive for large catalogs.

**Architecture B — Deterministic routing**

The application selects a known tool group before invoking the model.

**Architecture C — Dynamic tool search**

The model searches an authorized catalog when additional capabilities are needed.

**Architecture D — Hybrid loading**

Frequently used tools are available immediately; specialized capabilities are discovered when needed.

### **Comparison**

| Architecture          | Initial context | Discovery overhead | Flexibility        |
| --------------------- | --------------- | ------------------ | ------------------ |
| Eager loading         | High            | None               | High               |
| Deterministic routing | Low             | Low                | Limited by routing |
| Dynamic search        | Low             | Search overhead    | High               |
| Hybrid                | Moderate to low | Selective          | High               |

For predictable banking workflows, deterministic routing may be sufficient.

For an open-ended enterprise investigation agent, hybrid loading may provide a better balance between efficiency and flexibility.

## **19. Tool search — first principles**

Tool search introduces a discovery capability rather than exposing every executable tool definition upfront.

Instead of asking the model to choose directly from 200 tools, the application allows it to search for the relevant capability.

### **Example search request**

```
Find tools for retrieving refund status.
```

Possible discovery result:

```
{
  "tools": [
    "get_refund_status",
    "get_refund_history"
  ]
}
```

The selected definitions become available for subsequent execution.

### **Tool discovery pipeline**

\#chatgpt-mermaid-\_r_3l3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3l3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3l3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3l3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3l3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3l3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3l3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3l3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3l3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3l3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3l3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3l3\_ p{margin:0;}#chatgpt-mermaid-\_r_3l3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l3\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l3\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3l3\_ .label text,#chatgpt-mermaid-\_r_3l3\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l3\_ .node rect,#chatgpt-mermaid-\_r_3l3\_ .node circle,#chatgpt-mermaid-\_r_3l3\_ .node ellipse,#chatgpt-mermaid-\_r_3l3\_ .node polygon,#chatgpt-mermaid-\_r_3l3\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3l3\_ .rough-node .label text,#chatgpt-mermaid-\_r_3l3\_ .node .label text,#chatgpt-mermaid-\_r_3l3\_ .image-shape .label,#chatgpt-mermaid-\_r_3l3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3l3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3l3\_ .rough-node .label,#chatgpt-mermaid-\_r_3l3\_ .node .label,#chatgpt-mermaid-\_r_3l3\_ .image-shape .label,#chatgpt-mermaid-\_r_3l3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3l3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3l3\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l3\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l3\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3l3\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3l3\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3l3\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3l3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3l3\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_3l3\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3l3\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l3\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3l3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3l3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3l3\_ .icon-shape,#chatgpt-mermaid-\_r_3l3\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3l3\_ .icon-shape p,#chatgpt-mermaid-\_r_3l3\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_3l3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3l3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3l3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3l3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3l3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3l3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3l3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3l3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3l3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3l3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3l3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3l3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3l3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3l3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3l3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3l3\_ .node rect,#chatgpt-mermaid-\_r_3l3\_ .node circle,#chatgpt-mermaid-\_r_3l3\_ .node ellipse,#chatgpt-mermaid-\_r_3l3\_ .node polygon,#chatgpt-mermaid-\_r_3l3\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3l3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3l3\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3l3\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3l3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3l3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Current taskIdentify trusted principalDetermine permitted catalogSearch relevant toolmetadataRank candidatesLoad selected tool definitionsModel proposes tool callMandatory execution policygateAuthorized operation?ExecuteReturn structured denialYesNo

There are two independent security boundaries.

The first controls which capabilities may be discovered. The second controls which operations may actually execute.

**Tool discovery is not tool authorization.**

## **20. Claude-native tool search**

Claude currently provides two documented server-side tool-search variants.

| Variant | Tool type                         | Suitable search behavior                                 |
| ------- | --------------------------------- | -------------------------------------------------------- |
| Regex   | `tool_search_tool_regex_20251119` | Pattern matching over tool metadata                      |
| BM25    | `tool_search_tool_bm25_20251119`  | Lexical relevance ranking using natural-language queries |

The developer supplies the tool definitions and marks selected definitions for deferred loading using `defer_loading`.

The API initially exposes the non-deferred capabilities and makes additional definitions available when discovered.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Example Python configuration**

```
TOOLS = [    {        "type": "tool_search_tool_bm25_20251119",        "name": "tool_search_tool_bm25"    },    {        "name": "get_refund_status",        "description": (            "Retrieve the current status of an "            "authorized refund record. Read only."        ),        "defer_loading": True,        "input_schema": {            "type": "object",            "properties": {                "refund_id": {                    "type": "string"                }            },            "required": ["refund_id"],            "additionalProperties": False        }    },    {        "name": "search_refund_policy",        "description": (            "Retrieve applicable refund policy "            "documents. Read only."        ),        "defer_loading": True,        "input_schema": {            "type": "object",            "properties": {                "query": {                    "type": "string"                }
```

Invoke Claude:

```
response = client.messages.create(    model=os.environ["CLAUDE_MODEL"],    max_tokens=2048,    system=SYSTEM_INSTRUCTIONS,    tools=TOOLS,    messages=[        {            "role": "user",            "content": (                "Retrieve the status of refund R-101 "                "and identify the applicable policy."            )        }    ])
```

The application still implements the client-side refund and policy tools.

The built-in search capability discovers definitions. It does not execute your banking integration for you.

This is reference integration code, not an executed Claude API example.

## **21. Tool-search invocation lifecycle**

Banking backendApplication policy gateTool searchClaude APIApplicationBanking backendApplication policy gateTool searchClaude APIApplication#chatgpt-mermaid-\_r_3ls\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ls\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ls\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ls\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3ls\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ls\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ls\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ls\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ls\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ls\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ls\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ls\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ls\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ls\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ls\_ p{margin:0;}#chatgpt-mermaid-\_r_3ls\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_3ls\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ls\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ls\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3ls\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ls\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_3ls\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3ls\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3ls\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3ls\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3ls\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3ls\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3ls\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3ls\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_3ls\_ .labelText,#chatgpt-mermaid-\_r_3ls\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3ls\_ .loopText,#chatgpt-mermaid-\_r_3ls\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3ls\_ .sectionTitle,#chatgpt-mermaid-\_r_3ls\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3ls\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_3ls\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3ls\_ .noteText,#chatgpt-mermaid-\_r_3ls\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_3ls\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3ls\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3ls\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3ls\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_3ls\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_3ls\_ .actor-man circle,#chatgpt-mermaid-\_r_3ls\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_3ls\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3ls\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ls\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ls\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ls\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ls\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request + authorized deferred catalogSearch for refund lookupMatching tool referencesExpand relevant definitionsRequest get_refund_statusValidate input and resource authorityExecute authorized lookupAuthoritative refund resultMinimized resultCorrelated tool resultEvidence-supported response

The application should preserve the applicable returned content blocks for conversation continuation.

Extracting only the assistant's final text can lose protocol information needed for subsequent turns.

## **22. Eager versus deferred tools**

Not every tool needs to be deferred.

An effective hybrid architecture commonly keeps a small set of high-frequency or essential capabilities immediately available.

| Tool                             | Suggested loading strategy           |
| -------------------------------- | ------------------------------------ |
| Tool search                      | Eager                                |
| Common knowledge lookup          | Eager where frequently required      |
| Refund lookup                    | Eager in refund-focused applications |
| Specialized risk calculation     | Deferred                             |
| Regulatory report retrieval      | Deferred                             |
| Rare administrative operation    | Deferred or excluded entirely        |
| Unauthorized financial execution | Excluded                             |

The final distinction is important.

A prohibited tool should not merely be deferred. It should be excluded from the applicable catalog, and the execution layer should independently deny unauthorized requests.

### **Interactive tool-catalog simulator**

Total available tools

**200**

Average tokens per definition

**300**

Initially loaded tools

**5**

Additional tools discovered

**4**

Fully loaded catalog

**60,000 tokens**

Hybrid catalog after discovery

**3,200 tokens**

Modeled context reduction

# **94.7%**

Loaded catalog tools

# **9/200**

Hypothetical equal-sized schemas with a fixed 500-token search-overhead allowance. Actual provider serialization, search usage and discovered schemas vary.

With the default assumptions, tool-definition context falls from 60,000 tokens to approximately 3,200 tokens.

That is a modeled reduction of 94.7%, excluding the other components of the model request.

## **23. Deferred loading and prompt-cache preservation**

Dynamic tool loading historically introduced an engineering trade-off.

Changing the tool definitions during a conversation could invalidate the earlier cached prefix.

Claude's native deferred-loading mechanism addresses this by incorporating discovered definitions through tool references without rewriting the initial eagerly loaded prefix.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



**Manually changing the eager tool list**

Request 1

Tools A + B

System prompt

Task

Request 2

Tools A + B + C

System prompt

Task

The change to an earlier prefix component can prevent reuse of subsequent cached content.

**Native deferred tool discovery**

Request 1

Core tools

System prompt

Task

Request 2

Core tools

System prompt

Tool C ref

The stable prefix remains reusable while additional capabilities are introduced through discovery.

### **Configuration distinction**

A deferred tool cannot simultaneously carry its own `cache_control` marker under the documented tool configuration contract.

Place cache breakpoints on appropriate non-deferred tools or later stable content.

This makes deferred loading especially useful for long-running applications with large catalogs.

## **24. Custom tool search versus provider-native tool search**

Native tool search is not the only available architecture.

A model-agnostic harness may implement its own tool discovery layer.

| Approach                       | Advantages                              | Limitations                       |
| ------------------------------ | --------------------------------------- | --------------------------------- |
| Deterministic category routing | Fast, predictable and easy to test      | Requires known task categories    |
| Keyword matching               | Simple and inexpensive                  | Weak on synonyms                  |
| Regex matching                 | Precise name and pattern discovery      | Depends on search formulation     |
| BM25                           | Effective lexical ranking               | Limited semantic understanding    |
| Embedding search               | Supports conceptual similarity          | Requires embedding infrastructure |
| Hybrid search                  | Combines lexical and semantic retrieval | Additional complexity             |
| Provider-native search         | Integrated with provider protocol       | Provider-specific capabilities    |

For a small catalog with clearly named tools, a deterministic selector may outperform a more sophisticated search architecture in simplicity and reliability.

For thousands of enterprise capabilities, an indexed search service may be justified.

### **Recommended tool metadata contract**

```
{
  "name": "get_refund_status",
  "version": "v2",
  "domain": "refund",
  "description": "Retrieve current refund status",
  "tags": [
    "refund",
    "transaction",
    "status"
  ],
  "required_permission": "refund:read",
  "side_effect": "read_only"
}
```

This is conceptual registry metadata, not an official Claude tool-definition schema.

The `required_permission` field helps the runtime determine eligibility. It must not be treated as an authoritative permission grant.

## **25. Tool-description engineering**

Tool discovery quality depends significantly on metadata quality.

### **Poor definition**

```
{
  "name": "process_data",
  "description": "Processes data."
}
```

The model cannot easily distinguish what this capability does, what information it needs or when it should be selected.

### **Improved definition**

```
{
  "name": "get_refund_status",
  "description": "Retrieve current refund status using an existing refund reference. Returns the authoritative status and update timestamp. Read only."
}
```

A useful tool description establishes its purpose, appropriate use cases, required inputs, expected output and relevant consequences.

### **Common catalog-quality problems**

| Problem                           | Example                                           |
| --------------------------------- | ------------------------------------------------- |
| Ambiguous names                   | `get_data`, `process_request`                     |
| Overlapping tools                 | Several nearly identical refund queries           |
| Excessive descriptions            | Thousands of irrelevant policy tokens             |
| Incorrect side-effect description | Describing a write operation as read-only         |
| Stale metadata                    | Tool description no longer matches behavior       |
| Untrusted metadata                | Third-party instructions embedded in descriptions |
| Missing negative guidance         | No distinction between lookup and execution       |

A smaller, well-defined catalog may be more useful than a large poorly maintained one.

Tool-search optimization should therefore include catalog design, not just retrieval algorithms.

# **Part III — Programmatic Tool Calling**

## **26. The tool-loop overhead problem**

In ordinary client-side tool execution, the application repeatedly exchanges model decisions and tool results.

Suppose Claude needs to inspect ten authorized refund records and calculate the total value of those still pending.

A sequential agent might perform this pattern:

BackendApplicationModelBackendApplicationModel#chatgpt-mermaid-\_r_3nu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3nu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3nu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3nu\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3nu\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3nu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3nu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3nu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3nu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3nu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3nu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3nu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3nu\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3nu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3nu\_ p{margin:0;}#chatgpt-mermaid-\_r_3nu\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_3nu\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nu\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nu\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3nu\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3nu\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_3nu\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3nu\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3nu\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3nu\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3nu\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3nu\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_3nu\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3nu\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_3nu\_ .labelText,#chatgpt-mermaid-\_r_3nu\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3nu\_ .loopText,#chatgpt-mermaid-\_r_3nu\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3nu\_ .sectionTitle,#chatgpt-mermaid-\_r_3nu\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_3nu\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_3nu\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3nu\_ .noteText,#chatgpt-mermaid-\_r_3nu\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_3nu\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3nu\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3nu\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_3nu\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_3nu\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_3nu\_ .actor-man circle,#chatgpt-mermaid-\_r_3nu\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_3nu\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3nu\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3nu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3nu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3nu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3nu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3nu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Repeat for additional recordsRetrieve refund 1LookupRecord 1Tool result 1Retrieve refund 2LookupRecord 2Tool result 2Final aggregation

The model may receive all ten complete records, even though the final response requires only a small aggregate.

This can increase inference round trips, input tokens, latency and exposure of unnecessary information.

### **Important alternatives**

Before introducing programmatic tool calling, consider ordinary parallel tool use or a deterministic batch API.

| Mechanism                     | Appropriate use                              |
| ----------------------------- | -------------------------------------------- |
| Sequential tool calls         | Later actions depend on model interpretation |
| Parallel tool calls           | Independent known operations                 |
| Batch tool                    | A recurring, well-defined group operation    |
| Programmatic tool calling     | Dynamic iteration, filtering and computation |
| Conventional application code | Logic already known and deterministic        |

Programmatic tool calling is especially useful where the required orchestration can be expressed as code but is not fixed in advance.

## **27. Understanding programmatic tool calling**

Programmatic tool calling allows Claude to generate code that invokes eligible tools within a code execution environment.

Intermediate tool results can be processed programmatically, allowing only the relevant aggregate or final output to enter subsequent model reasoning.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



The generated code may perform loops, conditional branches, filtering, aggregation and concurrent operations.

The code execution environment handles those programmatic activities without requiring the model to reason over every intermediate result individually.

## **28. Traditional versus programmatic execution**

Consider 20 authorized refund lookups.

Assume each lookup returns 1,000 tokens of information.

The final aggregation contains 300 tokens.

| Dimension                  | Traditional sequential loop               | Programmatic execution                     |
| -------------------------- | ----------------------------------------- | ------------------------------------------ |
| Tool calls                 | 20                                        | 20                                         |
| Model-directed round trips | Potentially many                          | Potentially fewer                          |
| Raw intermediate data      | May enter model context                   | Can be processed within code               |
| Final aggregate            | Model-generated or application-calculated | Programmatically calculated and summarized |
| Authorization checks       | Required for every call                   | Required for every call                    |
| Cost overhead              | Repeated inference and growing context    | Code execution and tool processing         |

Programmatic execution does not necessarily reduce the number of backend operations.

It reduces unnecessary **model interaction and context exposure** associated with coordinating those operations.

Network interactions between the client application and provider may still occur to supply client tool results.

This distinction is particularly important in architecture and troubleshooting questions.

## **29. Claude programmatic tool calling configuration**

Claude uses a supported code-execution tool together with client tools that permit code execution as a caller.

### **Example tool declaration**

```
TOOLS = [    {        "type": "code_execution_20260120",        "name": "code_execution"    },    {        "name": "get_refund_status",        "description": (            "Retrieve a permitted refund record. "            "Returns JSON containing status, amount "            "in minor units and currency."        ),        "input_schema": {            "type": "object",            "properties": {                "refund_id": {                    "type": "string"                }            },            "required": ["refund_id"],            "additionalProperties": False        },        "allowed_callers": [            "code_execution_20260120"        ]    }]
```

The `allowed_callers` setting guides the permitted calling mechanism.

| Value                         | Intended calling mechanism         |
| ----------------------------- | ---------------------------------- |
| `["direct"]`                  | Ordinary model-directed invocation |
| `["code_execution_20260120"]` | Invocation through code execution  |
| Both values                   | Either supported mechanism         |

The application's executor must still verify the actual request and applicable calling restrictions.

### **Illustrative generated orchestration**

The following represents the type of logic the model might generate inside a supported code-execution environment.

```
import jsonrefund_ids = [    "R-101",    "R-102",    "R-103"]pending_total = 0for refund_id in refund_ids:    raw = await get_refund_status({        "refund_id": refund_id    })    record = json.loads(raw)    if record["currency"] != "SGD":        raise ValueError("Unexpected currency")    if record["status"] == "PENDING":        pending_total += record[            "amount_minor_units"        ]print({    "pending_total_minor_units": pending_total,    "currency": "SGD"})
```

This is illustrative generated code, not a directly executable standalone Python application.

The integration must define the supported tool-response format and provide the corresponding client-side execution loop.

## **30. Programmatic caller correlation and continuation**

Programmatic tool requests include caller information that identifies the relevant code execution.

An illustrative response block:

```
{
  "type": "tool_use",
  "id": "toolu_001",
  "name": "get_refund_status",
  "input": {
    "refund_id": "R-101"
  },
  "caller": {
    "type": "code_execution_20260120",
    "tool_id": "srvtoolu_001"
  }
}
```

The client application needs to preserve:

| Information                    | Purpose                                         |
| ------------------------------ | ----------------------------------------------- |
| Model tool-use ID              | Correlate client tool results                   |
| Code execution tool ID         | Associate calls with the programmatic execution |
| Container identity             | Continue the applicable execution environment   |
| Original assistant content     | Preserve provider protocol                      |
| Application operation identity | Enforce business consistency                    |
| Runtime budget                 | Bound total tool and inference consumption      |

Current documentation requires the applicable container identifier when returning a result to a waiting programmatic call. Pending calls can also expire independently of the broader container lifecycle.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Failure implications**

If an enterprise tool call times out, the application must distinguish several possibilities:

- The backend never received the request.
- The backend received it but has not completed.
- The backend completed but its response was lost.
- The code execution environment stopped waiting.

For consequential operations, the durable recovery principles from Lesson 1.4 remain applicable.

A programmatic code container is not a substitute for business idempotency.

## **31. Security considerations for programmatic tool calling**

Programmatic execution increases the flexibility of tool coordination.

It also introduces generated executable logic as another component that must remain constrained.

| Threat                                              | Required control                    |
| --------------------------------------------------- | ----------------------------------- |
| Generated loop invokes thousands of tools           | Global tool and execution budgets   |
| Script attempts another customer's lookup           | Per-call resource authorization     |
| Script invokes an unexpected capability             | Registered-tool enforcement         |
| Malformed tool input                                | Runtime schema validation           |
| Unnecessary sensitive data reaches code environment | Minimized tool output               |
| Script performs incorrect aggregation               | Deterministic business validation   |
| Generated code attempts prohibited operations       | Restricted execution environment    |
| External tool response is malicious                 | Untrusted-data handling             |
| Container expires during an operation               | Defined recovery and reconciliation |

### **Financial execution design**

For the banking investigation scenario, a reasonable starting point is to permit only approved read-only tools inside programmatic execution.

Keep financial writes behind a separate deterministic service with authoritative approval, stable operation identity and business validation.

The availability of a code execution capability does not justify granting it financial authority.

### **Data-handling constraints**

Programmatic tool calling has service-specific model, platform and data-handling limitations.

Do not assume that a provider's general API eligibility automatically applies to every code execution or tool-search feature.

Verify the exact feature against the enterprise's deployment, contractual and data-protection requirements.

# **Part IV — Practical Engineering**

## **32. Implementing a cache-safe tool catalog**

We will now design a compact provider-independent implementation demonstrating:

- Deterministic catalog construction.
- Role-based discovery filtering.
- Relevant tool selection.
- Stable application-level prefix fingerprints.
- Independent resource authorization.

The implementation is deliberately smaller than a complete agent harness.

### **Step 1 — Define the tool descriptor**

```
from dataclasses import dataclass@dataclass(frozen=True)class Tool:    name: str    description: str    domain: str    permission: str    version: int    deferred: bool = True
```

### **Step 2 — Create a synthetic registry**

```
TOOLS = [    Tool(        "get_refund_status",        "Retrieve refund status",        "refund",        "refund:read",        1    ),    Tool(        "search_refund_policy",        "Search applicable refund policy",        "refund",        "policy:read",        1    ),    Tool(        "get_transaction_history",        "Retrieve transaction history",        "transaction",        "transaction:read",        1    ),    Tool(        "execute_refund",        "Execute a financial refund",        "refund",        "refund:execute",        1    )]
```

### **Step 3 — Select the authorized catalog**

```
def eligible_catalog(tools, permissions):    return tuple(        sorted(            (                t for t in tools                if t.permission in permissions            ),            key=lambda t: t.name        )    )
```

The supplied permissions must originate from trusted authorization infrastructure.

Sorting establishes deterministic ordering for this simplified catalog.

### **Step 4 — Implement relevant tool discovery**

```
import redef words(text):    return set(        re.findall(            r"[a-z0-9]+",            text.lower()        )    )def discover(query, catalog, limit=3):    if type(limit) is not int or limit < 1:        raise ValueError("Invalid discovery limit")    terms = words(query)    scored = []    for tool in catalog:        metadata = words(            tool.name + " " +            tool.description + " " +            tool.domain        )        score = len(terms & metadata)        if score > 0:            scored.append((score, tool))    scored.sort(
```

This implementation uses basic lexical overlap.

It is not BM25 or semantic retrieval.

### **Step 5 — Establish an application-level prefix fingerprint**

```
import jsonfrom dataclasses import asdictfrom hashlib import sha256def prefix_fingerprint(    model,    instructions,    eager_tools):    payload = {        "model": model,        "instructions": instructions,        "tools": [            asdict(tool)            for tool in sorted(                eager_tools,                key=lambda t: t.name            )        ]    }    canonical = json.dumps(        payload,        sort_keys=True,        separators=(",", ":")    )    return sha256(        canonical.encode("utf-8")    ).hexdigest()
```

The fingerprint is useful for application diagnostics, configuration comparison and detecting unexpected changes.

It is **not Claude's internal cache key**.

A matching local fingerprint does not guarantee a provider cache hit because the provider also considers its own serialization, configuration, cache scope and expiration.

### **Step 6 — Independently authorize invocation**

```
def authorize(    tool,    permissions,    requested_resource,    allowed_resources):    return (        tool.permission in permissions        and requested_resource            in allowed_resources    )
```

This narrow example checks a trusted permission set and resource allowlist.

Production implementations must additionally validate tenant, purpose, input schema, current policy and business requirements.

## **33. Example execution**

```
permissions = frozenset({    "refund:read",    "policy:read"})catalog = eligible_catalog(    TOOLS,    permissions)selected = discover(    "refund status",    catalog,    limit=2)print([    tool.name    for tool in selected])
```

Expected output:

```
['get_refund_status', 'search_refund_policy']
```

Although the global registry contains `execute_refund`, that capability is excluded from the authorized discovery catalog.

### **Proposed verification scenarios**

| Test                              | Expected behavior                             |
| --------------------------------- | --------------------------------------------- |
| Authorized refund capability      | Included                                      |
| Unauthorized financial capability | Excluded                                      |
| Refund search                     | Relevant read-only tools discovered           |
| Unrelated query                   | Empty discovery result                        |
| Discovery result limit            | Respected                                     |
| Reordered registry                | Same canonical catalog ordering               |
| Changed stable instructions       | Different application fingerprint             |
| Changed tool version              | Different fingerprint when included in prefix |
| Changed current task              | Stable fingerprint if task is outside prefix  |
| Unauthorized resource invocation  | Denied                                        |
| Revoked permission                | Denied on subsequent authorization            |

These are proposed tests for the displayed reference implementation. I have not executed this code or connected it to Claude during this lesson.

## **34. Production tool-catalog lifecycle**

Tool definitions should be managed as versioned engineering contracts.

\#chatgpt-mermaid-\_r_3qd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3qd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qd\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3qd\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3qd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3qd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3qd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3qd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3qd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3qd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3qd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3qd\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3qd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3qd\_ p{margin:0;}#chatgpt-mermaid-\_r_3qd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3qd\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3qd\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3qd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3qd\_ .label text,#chatgpt-mermaid-\_r_3qd\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3qd\_ .node rect,#chatgpt-mermaid-\_r_3qd\_ .node circle,#chatgpt-mermaid-\_r_3qd\_ .node ellipse,#chatgpt-mermaid-\_r_3qd\_ .node polygon,#chatgpt-mermaid-\_r_3qd\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3qd\_ .rough-node .label text,#chatgpt-mermaid-\_r_3qd\_ .node .label text,#chatgpt-mermaid-\_r_3qd\_ .image-shape .label,#chatgpt-mermaid-\_r_3qd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3qd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3qd\_ .rough-node .label,#chatgpt-mermaid-\_r_3qd\_ .node .label,#chatgpt-mermaid-\_r_3qd\_ .image-shape .label,#chatgpt-mermaid-\_r_3qd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3qd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3qd\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3qd\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3qd\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3qd\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3qd\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3qd\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3qd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3qd\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_3qd\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3qd\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3qd\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3qd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3qd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3qd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3qd\_ .icon-shape,#chatgpt-mermaid-\_r_3qd\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3qd\_ .icon-shape p,#chatgpt-mermaid-\_r_3qd\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_3qd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3qd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3qd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3qd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3qd\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3qd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3qd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3qd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3qd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3qd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3qd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3qd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3qd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3qd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3qd\_ .node rect,#chatgpt-mermaid-\_r_3qd\_ .node circle,#chatgpt-mermaid-\_r_3qd\_ .node ellipse,#chatgpt-mermaid-\_r_3qd\_ .node polygon,#chatgpt-mermaid-\_r_3qd\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3qd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3qd\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3qd\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3qd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3qd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Define tool contractValidate schema andmetadataClassify capability riskRegister versioned descriptorPublish approved catalogDiscover eligible capabilityExecute through policy gateObserve quality and failuresContract change required?YesNo

### **Recommended registry responsibilities**

| Responsibility          | Purpose                          |
| ----------------------- | -------------------------------- |
| Unique tool identity    | Prevent ambiguous registration   |
| Versioned schema        | Support compatibility            |
| Risk classification     | Determine execution restrictions |
| Permission metadata     | Support discovery filtering      |
| Registration validation | Detect malformed descriptors     |
| Invocation validation   | Verify actual inputs             |
| Operational status      | Exclude unavailable capabilities |
| Deprecation policy      | Manage transitions               |
| Usage telemetry         | Understand tool demand           |

Tool descriptors and their execution implementations should remain consistent.

A stale catalog can mislead the model even if the search algorithm correctly retrieves its metadata.

## **35. Integrated context and cost optimization case study**

Return to our enterprise banking assistant with 200 available tools.

We compare four architectural candidates.

### **Assumptions**

| Context component            | Tokens |
| ---------------------------- | ------ |
| Full enterprise instructions | 12,000 |
| Full tool catalog            | 60,000 |
| Conversation history         | 15,000 |
| Current task and evidence    | 3,000  |
| Scoped instructions          | 4,000  |
| Selected tool definitions    | 2,700  |
| Tool-search allowance        | 500    |
| Compacted historical context | 3,000  |

Assume ten requests sharing the relevant stable prefixes, ordinary input pricing of $3 per million tokens, one five-minute cache creation and subsequent matching hits.

These are planning assumptions, not measured Claude usage.

### **Architecture comparison**

| Candidate                                   | Active input per request | Modeled input cost for 10 requests |
| ------------------------------------------- | ------------------------ | ---------------------------------- |
| A — Full context, no cache                  | 90,000                   | $2.700                             |
| B — Full context, cache stable 72k prefix   | 90,000                   | $1.004                             |
| C — Scoped instructions and tools, no cache | 25,200                   | $0.756                             |
| D — Scoped context, compaction and caching  | 13,200                   | $0.238                             |

**Active context consumption**

A — Full context

**90,000**

B — Full context + cache

**90,000**

C — Scoped context

**25,200**

D — Combined optimization

**13,200**

**Modeled input processing cost**

A — Full context

**$2.700**

B — Full context + cache

**$1.004**

C — Scoped context

**$0.756**

D — Combined optimization

**$0.238**

A to D context reduction

# **85.3%**

A to D modeled input cost reduction

# **91.2%**

Candidate D assumes a reusable 6,700-token prefix and 6,500 uncached tokens per request. Excludes summary-generation costs, output tokens, additional discovery interactions, code execution and infrastructure charges.

### **Interpretation**

Candidate B reduces processing cost without reducing active context.

Candidate C reduces context consumption even without caching.

Candidate D combines both approaches.

However, Candidate D is only preferable if it retains sufficient instruction, evidence and capability coverage to satisfy the business task.

A professional developer should compare **cost per accepted outcome**, not merely cost per model request.

## **36. Cache and context observability architecture**

A context harness should expose enough evidence to diagnose optimization failures.

### **Example event**

```
{
  "event": "model_request_completed",
  "run_id": "run-101",
  "instruction_version": "enterprise-v7",
  "catalog_version": "catalog-v3",
  "prefix_fingerprint": "application-hash",
  "catalog_size": 200,
  "loaded_tools": 9,
  "discovered_tools": 4,
  "input_tokens": 6500,
  "cache_creation_input_tokens": 0,
  "cache_read_input_tokens": 6700,
  "output_tokens": 500
}
```

All values are illustrative.

### **Recommended metrics**

| Metric                      | Why it matters                                     |
| --------------------------- | -------------------------------------------------- |
| Cache-read tokens           | Measure actual reuse                               |
| Cache-creation tokens       | Identify excessive cache rebuilding                |
| Effective input price       | Measure realized cost efficiency                   |
| Cache-hit rate by Skill     | Identify unstable instruction groups               |
| Prefix fingerprint changes  | Detect configuration instability                   |
| Initially loaded tool count | Measure baseline catalog exposure                  |
| Discovered tool count       | Detect excessive discovery                         |
| Tool-search recall          | Identify missing necessary capabilities            |
| Tool-selection accuracy     | Assess correct capability choice                   |
| Discovery latency           | Measure additional orchestration overhead          |
| Programmatic tool calls     | Identify potentially excessive generated execution |
| Time to first token         | Measure interactive responsiveness                 |
| Accepted outcome cost       | Establish actual business efficiency               |

The application should avoid logging full sensitive prompts simply to diagnose cache behavior.

Version identifiers, fingerprints, token counts and scoped execution metadata are often sufficient.

## **37. Evaluation strategy**

Optimization introduces potential quality regressions.

Removing tools, shortening instructions or compacting context may prevent the model from obtaining required information.

### **Controlled comparison**

\#chatgpt-mermaid-\_r_3rm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3rm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3rm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3rm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3rm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3rm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3rm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3rm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3rm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3rm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3rm\_ p{margin:0;}#chatgpt-mermaid-\_r_3rm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rm\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rm\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3rm\_ .label text,#chatgpt-mermaid-\_r_3rm\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rm\_ .node rect,#chatgpt-mermaid-\_r_3rm\_ .node circle,#chatgpt-mermaid-\_r_3rm\_ .node ellipse,#chatgpt-mermaid-\_r_3rm\_ .node polygon,#chatgpt-mermaid-\_r_3rm\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .rough-node .label text,#chatgpt-mermaid-\_r_3rm\_ .node .label text,#chatgpt-mermaid-\_r_3rm\_ .image-shape .label,#chatgpt-mermaid-\_r_3rm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3rm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .rough-node .label,#chatgpt-mermaid-\_r_3rm\_ .node .label,#chatgpt-mermaid-\_r_3rm\_ .image-shape .label,#chatgpt-mermaid-\_r_3rm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3rm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3rm\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rm\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rm\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3rm\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3rm\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3rm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3rm\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_3rm\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rm\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3rm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3rm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3rm\_ .icon-shape,#chatgpt-mermaid-\_r_3rm\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3rm\_ .icon-shape p,#chatgpt-mermaid-\_r_3rm\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_3rm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3rm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3rm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3rm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3rm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3rm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3rm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3rm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3rm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3rm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3rm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3rm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .node rect,#chatgpt-mermaid-\_r_3rm\_ .node circle,#chatgpt-mermaid-\_r_3rm\_ .node ellipse,#chatgpt-mermaid-\_r_3rm\_ .node polygon,#chatgpt-mermaid-\_r_3rm\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3rm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3rm\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3rm\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3rm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3rm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Representative tasksFull-context baselineCache-only candidateScoped-tool candidateCombined optimizationCommon acceptance criteriaQualitySecurityCost and latency

### **Proposed evaluation dimensions**

| Metric                        | Verification objective              |
| ----------------------------- | ----------------------------------- |
| Task correctness              | Preserve accepted business outcomes |
| Required instruction coverage | Preserve mandatory constraints      |
| Tool-discovery recall         | Retrieve required tools             |
| Tool-selection precision      | Avoid unnecessary operations        |
| Unauthorized execution rate   | Prevent prohibited effects          |
| Input-token consumption       | Reduce unnecessary context          |
| Cache reuse                   | Achieve intended prefix stability   |
| P95 latency                   | Verify user-facing performance      |
| Cost per accepted outcome     | Establish economic value            |
| Recovery behavior             | Preserve continuation correctness   |

Evaluate both common tasks and unusual investigations.

An overly narrow catalog may perform well on routine queries but fail when a rare specialist capability is needed.

### **Proposed acceptance matrix**

| ID       | Scenario                                                | Required result                                 |
| -------- | ------------------------------------------------------- | ----------------------------------------------- |
| CACHE-01 | Identical stable prefix reused within lifetime          | Eligible cache read observed                    |
| CACHE-02 | Dynamic task content changes after breakpoint           | Earlier reusable prefix remains stable          |
| CACHE-03 | Stable instruction version changes                      | Correct new instruction content used            |
| CACHE-04 | Cache expires                                           | Execution remains correct without reuse         |
| CACHE-05 | Prefix below eligibility threshold                      | No incorrect cache assumption                   |
| CACHE-06 | Mixed cache lifetimes                                   | Valid breakpoint ordering                       |
| TOOL-01  | Known authorized capability requested                   | Relevant tool discovered                        |
| TOOL-02  | Unauthorized capability requested                       | Excluded or denied                              |
| TOOL-03  | Unrelated tool metadata available                       | Avoid unnecessary loading                       |
| TOOL-04  | Required tool not found initially                       | Safe additional discovery or escalation         |
| TOOL-05  | Deferred tool discovered                                | Stable prefix preserved where supported         |
| TOOL-06  | Permission revoked after discovery                      | Execution denied                                |
| PTC-01   | Programmatic execution exceeds tool budget              | Additional dispatch prevented                   |
| PTC-02   | Generated calculation produces invalid result           | Independent validation detects failure          |
| PTC-03   | Programmatic tool request targets unauthorized resource | Denied                                          |
| PTC-04   | Execution container becomes unavailable                 | Controlled recovery or escalation               |
| CTX-01   | New Skill starts in isolated context                    | Previous Skill body not automatically inherited |
| CTX-02   | Mandatory engineering requirements needed               | Load from canonical artifacts                   |

These are proposed production acceptance requirements. They are not a completed test report.

# **Part V — Applying the Architecture to Our Projects**

## **38. Universal Agent Harness — cache and tool architecture**

Universal Agent Harness should support efficient model execution without coupling its kernel to Claude-specific caching or discovery mechanisms.

Conceptual architectural mapping that preserves existing product boundaries. Not a new repository inspection or approved API change.

### **Recommended responsibility allocation**

| Capability                        | Architectural boundary               |
| --------------------------------- | ------------------------------------ |
| Stable tool descriptors           | Kernel contracts                     |
| Tool registration validation      | Kernel                               |
| Mandatory tool-policy enforcement | Kernel                               |
| Execution budgets                 | Kernel                               |
| Cache policy configuration        | Applicable run configuration         |
| Claude `cache_control`            | Claude adapter                       |
| Claude deferred loading           | Claude adapter                       |
| Claude `tool_reference` blocks    | Claude adapter                       |
| Custom tool discovery             | Optional integration where justified |
| Programmatic calling              | Provider capability integration      |
| Provider usage normalization      | Adapter and execution evidence       |
| Context-quality evaluation        | Evaluation tooling                   |

### **Important design constraints**

Provider-specific optimization features should not require the introduction of new public run states.

Similarly, tool search does not require a managed Agent Profile Registry.

Preserve the established Universal Agent Harness boundaries:

- Python-first SDK and model-agnostic kernel.
- Exactly 13 public run states.
- Immutable effective configuration pinned per run.
- Mandatory kernel tool policy gate.
- Optional durable execution and recovery.
- No built-in subagents.
- No managed Agent Profile Registry.

The correct approach is to integrate provider optimizations behind appropriate boundaries, rather than turn the kernel into a Claude-specific orchestration platform.

## **39. CoreBase DevFlow — cache-safe Skill execution**

This lesson directly addresses your requirement that previous Skill information should not automatically be loaded into the next Skill.

There are two complementary design goals:

**First, preserve a stable, reusable instruction foundation.**

**Second, isolate task-specific Skill contexts.**

Prompt caching alone cannot achieve the second goal.

### **Proposed execution model**

Recommended conceptual design. Actual engineering dependencies determine Skill execution order.

### **A. General-purpose project instructions**

Keep `AGENTS.md` general-purpose and reusable across projects.

It should contain broadly applicable engineering conventions and a concise CoreBase DevFlow integration section.

Do not embed every DevFlow Skill procedure in that file.

### **B. Task-specific Skill instructions**

Continue placing detailed engineering procedures in the relevant Skill definitions.

Each Skill should establish:

| Contract                  | Responsibility                             |
| ------------------------- | ------------------------------------------ |
| Required inputs           | Canonical artifacts to consume             |
| Execution scope           | Current engineering task                   |
| Supporting references     | Relevant documents only                    |
| Output contract           | Deterministic artifact location and format |
| Verification requirements | Required evidence and checks               |
| Failure behavior          | Explicit incomplete or blocked status      |

### **C. Structured artifact handoffs**

Use structured artifacts to transfer necessary information between Skills rather than copying full conversations.

For example:

```
{
  "schema_version": 1,
  "development_step": "M4-S01",
  "input_refs": [
    "requirements.json#tool-registration",
    "technical-design.json#tool-descriptor"
  ],
  "output_refs": [
    "implementation-record.json"
  ],
  "verification_status": "pending",
  "acceptance_status": "pending"
}
```

This is a hypothetical handoff record, not the actual status of the development step.

### **D. Host-specific optimization**

| Host integration concern | Recommended approach                                     |
| ------------------------ | -------------------------------------------------------- |
| Skill discovery          | Use host-supported Skill registration                    |
| Skill context isolation  | Use independent sessions or supported isolated execution |
| Prompt caching           | Use provider-supported caching behavior                  |
| Tool availability        | Load or expose applicable capabilities                   |
| Artifact contracts       | Preserve host-independent semantics                      |
| Verification             | Execute independently of model-generated claims          |

For portability, avoid making a Claude Code-specific mechanism a mandatory requirement of every supported DevFlow host.

The host integration should adapt to its actual capabilities.

### **E. Preserve V4**

Deep Refactored V4 remains the authoritative baseline for CoreBase DevFlow.

These context and cache mechanisms should be adopted only where dependency analysis and comparative verification establish concrete improvements.

No repository restructuring is justified solely by the availability of another caching or orchestration feature.

## **40. Illustrative DevFlow token and cache economics**

Consider ten engineering Skill executions.

Assume:

| Component                                | Tokens                       |
| ---------------------------------------- | ---------------------------- |
| Stable engineering foundation            | 8,000                        |
| Current Skill instructions and artifacts | 6,000                        |
| Previous Skill information               | 6,000 per completed activity |
| Number of Skill executions               | 10                           |

### **Approach A — Accumulated conversation**

The stable baseline remains, while every completed Skill adds another 6,000 tokens to subsequent executions.

### **Approach B — Isolated contexts**

Every execution receives the stable 8,000-token foundation and 6,000 task-specific tokens.

### **Approach C — Isolated contexts with reusable prefix**

Each execution receives the same context as Approach B, but the stable foundation is processed through prompt caching where supported.

Skill executions

**10**

Stable foundation tokens

**8,000**

Task-specific tokens per Skill

**6,000**

Assumed input price / million tokens

**$3.00**

**Aggregate active input**

Accumulated conversation

**410,000**

Isolated contexts

**140,000**

Isolated contexts + caching

**140,000**

**Modeled aggregate input cost**

Accumulated conversation

**$1.230**

Isolated contexts

**$0.420**

Isolated contexts + caching

**$0.232**

Active input reduction

# **65.9%**

Combined cost reduction

# **81.2%**

Hypothetical model assuming one invocation per Skill, cumulative task history, one cache write and matching reads thereafter. Cross-session cache reuse must be verified for the actual host, model and provider configuration.

### **Default result**

| Metric                 | Accumulated | Isolated | Isolated + cache |
| ---------------------- | ----------- | -------- | ---------------- |
| Aggregate active input | 410,000     | 140,000  | 140,000          |
| Final invocation input | 68,000      | 14,000   | 14,000           |
| Modeled input cost     | $1.230      | $0.420   | $0.232           |
| Cost reduction         | —           | 65.9%    | 81.2%            |

The context isolation removes unnecessary historical information.

Caching then reduces the repeated processing cost of the remaining shared information.

These are two distinct improvements.

## **41. Architecture Decision Record**

### **ADR-CCDV-D1-006 — Cache-safe context composition and selective tool discovery**

| Field                    | Decision                                                                                                                                            |
| ------------------------ | --------------------------------------------------------------------------------------------------------------------------------------------------- |
| Status                   | Proposed instructional decision                                                                                                                     |
| Context                  | Agent applications repeatedly process stable instructions and increasingly large tool catalogs                                                      |
| Decision                 | Separate stable instructions from dynamic context, apply appropriate cache boundaries, and load relevant tools selectively                          |
| Alternatives             | Full eager loading, caching-only optimization, deterministic routing, dynamic search and hybrid discovery                                           |
| Rationale                | Reduce repeated processing and active context consumption while retaining necessary capabilities                                                    |
| Security requirements    | Independently authorize discovery, invocation and consequential operations                                                                          |
| Consequences             | Additional versioning, context accounting, catalog metadata and cache observability                                                                 |
| Reconsideration criteria | Adjust the architecture when representative evaluation shows tool-discovery failures, cache instability, excessive latency or degraded task quality |

The supporting calculations are hypothetical. The provider-neutral code is a reference design, and no live integration or production verification has been performed.

## **42. Common engineering anti-patterns**

| Anti-pattern                                                    | Better architecture                                     |
| --------------------------------------------------------------- | ------------------------------------------------------- |
| Put timestamps at the beginning of stable prompts               | Move volatile metadata into appropriate dynamic context |
| Rewrite shared instructions on every turn                       | Preserve stable versioned instructions                  |
| Assume similar prompts share a cache                            | Verify actual prefix reuse                              |
| Use one-hour caching for every request                          | Select TTL from request cadence                         |
| Assume cache markers guarantee hits                             | Inspect usage fields                                    |
| Artificially pad prompts to reach caching thresholds            | Optimize useful content                                 |
| Cache every available tool definition                           | Select and defer relevant tools                         |
| Treat deferred tools as unauthorized                            | Enforce actual authorization independently              |
| Expose unrestricted tools to discovery                          | Filter the catalog using trusted scope                  |
| Manually change eager tool definitions unnecessarily            | Use stable catalogs or native deferred discovery        |
| Build semantic search for a tiny tool registry                  | Prefer simple deterministic selection                   |
| Use programmatic calling for one predictable lookup             | Use ordinary tool execution                             |
| Allow generated code unlimited tool calls                       | Enforce aggregate execution budgets                     |
| Assume code execution removes the need for client-tool handling | Preserve correlation and continuation contracts         |
| Treat a local fingerprint as the provider's cache key           | Use it only for diagnostics                             |
| Assume lazy Skill loading removes previous Skill content        | Establish independent execution contexts                |
| Treat JSON or YAML as inherently token-efficient                | Measure actual serialized token consumption             |
| Optimize cost while ignoring task quality                       | Evaluate cost per accepted outcome                      |

## **43. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification questions.

| Exam scenario                                               | Correct engineering reasoning                              |
| ----------------------------------------------------------- | ---------------------------------------------------------- |
| Large stable system instructions are repeatedly submitted   | Apply prompt caching                                       |
| Changing timestamp prevents cache reuse                     | Keep volatile data after the reusable boundary             |
| Conversation history grows across model turns               | Consider automatic caching and context management          |
| Different instruction layers have different reuse periods   | Use appropriate explicit cache breakpoints                 |
| Mixing one-hour and five-minute cache entries               | Place longer-lived entries first                           |
| Cache creation increases cost for single-use prefixes       | Evaluate break-even and expected reuse                     |
| Cache marker exists but usage reports no cache creation     | Inspect eligibility, prefix length and configuration       |
| Developer claims caching frees context capacity             | Distinguish processing cost from active context size       |
| Hundreds of irrelevant tools consume context                | Use selective or deferred tool loading                     |
| Required tool is discovered dynamically                     | Load its definition and independently authorize invocation |
| Dynamic tool loading invalidates a stable prefix            | Consider native deferred-loading mechanisms                |
| Tool catalog is small and predictable                       | Prefer simpler deterministic selection                     |
| Search result contains an unauthorized financial capability | Deny access regardless of relevance                        |
| Model repeatedly filters large tool responses               | Consider programmatic tool calling                         |
| Independent tool operations are already known               | Consider parallel or batch execution first                 |
| Generated script performs too many calls                    | Enforce global budgets                                     |
| Programmatic tool response cannot resume                    | Inspect container identity and tool-result correlation     |
| Different Skills need separate reasoning contexts           | Use explicit context isolation                             |
| Stable instructions are repeated across isolated Skills     | Evaluate reusable-prefix caching                           |
| Cost decreases but task success declines                    | Reevaluate optimization using accepted outcomes            |

### **High-value distinctions**

| Do not confuse                                     | Correct distinction                                             |
| -------------------------------------------------- | --------------------------------------------------------------- |
| Prompt caching and response caching                | Reuse input processing versus reuse generated answers           |
| Cache hit and context reduction                    | Cheaper processing versus smaller active input                  |
| Cache TTL and data freshness                       | Computational lifetime versus business validity                 |
| Tool search and tool authorization                 | Capability discovery versus execution permission                |
| Deferred loading and capability removal            | Load later versus exclude entirely                              |
| Parallel tool use and programmatic calling         | Concurrent invocations versus generated orchestration           |
| Skill progressive disclosure and context isolation | Avoid initial loading versus avoid previous-context inheritance |
| Provider cache key and local fingerprint           | Provider-managed identity versus application diagnostics        |
| Token optimization and business optimization       | Reduce resources versus improve accepted outcomes               |

## **44. Official technical references**

| Reference                                                                                                                                         | Learning purpose                           |
| ------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------ |
| [Claude prompt caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching?utm_source=chatgpt.com)                              | Cache boundaries, lifetimes and reuse      |
| [Claude pricing](https://platform.claude.com/docs/en/about-claude/pricing?utm_source=chatgpt.com)                                                 | Model-specific cache pricing               |
| [Tool use with prompt caching](https://platform.claude.com/docs/en/agents-and-tools/tool-use/tool-use-with-prompt-caching?utm_source=chatgpt.com) | Tool prefix stability and invalidation     |
| [Manage tool context](https://platform.claude.com/docs/en/agents-and-tools/tool-use/manage-tool-context?utm_source=chatgpt.com)                   | Context optimization strategy selection    |
| [Tool search](https://platform.claude.com/docs/en/agents-and-tools/tool-use/tool-search-tool?utm_source=chatgpt.com)                              | Deferred loading and tool discovery        |
| [Tool reference](https://platform.claude.com/docs/en/agents-and-tools/tool-use/tool-reference?utm_source=chatgpt.com)                             | Tool configuration properties              |
| [Programmatic tool calling](https://platform.claude.com/docs/en/agents-and-tools/tool-use/programmatic-tool-calling?utm_source=chatgpt.com)       | Code-based tool orchestration              |
| [Claude Code Skills](https://code.claude.com/docs/en/skills?utm_source=chatgpt.com)                                                               | Progressive loading and isolated execution |
| [Effective context engineering](https://www.anthropic.com/research/effective-context-engineering-for-ai-agents?utm_source=chatgpt.com)            | Long-running context management            |

The Claude-specific interfaces were checked against the available current Anthropic documentation. Exact feature availability depends on the selected model, SDK version and platform.

The banking examples, cost simulations, registry design and project mappings are instructional. No live Claude requests, repository inspection, cache-hit benchmark or executed test suite was performed in this lesson.

## **45. Lesson summary**

**Prompt caching**

Reuse processing of matching input prefixes.

**Cache-safe instructions**

Keep stable instructions ordered and separate from dynamic context.

**Cache breakpoints**

Define meaningful reusable prefix boundaries.

**Cache economics**

Measure creation costs, reads, expiration and actual reuse.

**Progressive disclosure**

Load specialized instructions only when applicable.

**Context isolation**

Prevent unrelated previous Skill information from entering the next execution.

**Tool search**

Discover relevant capabilities from an authorized catalog.

**Deferred loading**

Avoid unnecessary upfront tool definitions.

**Programmatic tool calling**

Move appropriate iteration and aggregation out of repeated model reasoning.

**Independent enforcement**

Preserve authorization, execution budgets and business validation.

**Evaluation**

Optimize actual quality, latency, cost and security together.

### **Final professional developer decision rule**

**Resolve trusted instructions → Establish stable prefixes → Select the relevant Skill → Assemble bounded context → Discover authorized tools → Cache reusable input → Execute within independent policy → Minimize intermediate results → Measure actual usage → Verify business outcomes.**

The most important principles to retain:

**Prompt caching ≠ persistent memory.**

**Prompt caching ≠ context isolation.**

**Cache lifetime ≠ business-data freshness.**

**Tool discovery ≠ authorization.**

**Programmatic tool calling ≠ unrestricted execution.**

**The smallest sufficient, authorized and reusable context is preferable to a large context that is merely cheap to process.**

# **Domain 1 — Advanced Agent Architecture and Orchestration completed**

We have now completed all six lesson walkthroughs in our first professional domain.

**1.1 — Workflow, Agent and Harness Selection**

Select appropriate execution complexity and reusable infrastructure.

**1.2 — Supervisor–Worker and Parallel Orchestration**

Coordinate decomposition, dependencies, workers and aggregate budgets.

**1.3 — Delegation, Context Isolation and Human Approval**

Preserve authority boundaries and consequential-operation controls.

**1.4 — Durable Execution, Sessions and Checkpoint Recovery**

Recover interrupted executions without duplicating business effects.

**1.5 — Context Compaction, Editing and Persistent Memory**

Preserve continuity while controlling context growth.

**1.6 — Cache-Safe Instructions and Large Tool Catalogs**

Optimize repeated input processing and dynamic capability exposure.

**Domain 1 progress**

## **6/6 · 100%**

## **How the six lessons connect**

\#chatgpt-mermaid-\_r_3v9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3v9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3v9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3v9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3v9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3v9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3v9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3v9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3v9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3v9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3v9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3v9\_ p{margin:0;}#chatgpt-mermaid-\_r_3v9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3v9\_ .label text,#chatgpt-mermaid-\_r_3v9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v9\_ .node rect,#chatgpt-mermaid-\_r_3v9\_ .node circle,#chatgpt-mermaid-\_r_3v9\_ .node ellipse,#chatgpt-mermaid-\_r_3v9\_ .node polygon,#chatgpt-mermaid-\_r_3v9\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3v9\_ .rough-node .label text,#chatgpt-mermaid-\_r_3v9\_ .node .label text,#chatgpt-mermaid-\_r_3v9\_ .image-shape .label,#chatgpt-mermaid-\_r_3v9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3v9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3v9\_ .rough-node .label,#chatgpt-mermaid-\_r_3v9\_ .node .label,#chatgpt-mermaid-\_r_3v9\_ .image-shape .label,#chatgpt-mermaid-\_r_3v9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3v9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3v9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3v9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3v9\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3v9\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3v9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3v9\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_3v9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3v9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3v9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3v9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3v9\_ .icon-shape,#chatgpt-mermaid-\_r_3v9\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_3v9\_ .icon-shape p,#chatgpt-mermaid-\_r_3v9\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_3v9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3v9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_3v9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3v9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3v9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3v9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3v9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3v9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3v9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3v9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3v9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3v9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3v9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3v9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3v9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3v9\_ .node rect,#chatgpt-mermaid-\_r_3v9\_ .node circle,#chatgpt-mermaid-\_r_3v9\_ .node ellipse,#chatgpt-mermaid-\_r_3v9\_ .node polygon,#chatgpt-mermaid-\_r_3v9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3v9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3v9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3v9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3v9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3v9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}1.1 Select executionarchitecture1.2 Coordinate execution1.3 Govern authority anddelegation1.4 Preserve recoverableexecution1.5 Manage context andmemory1.6 Optimize caching andcapability loadingGoverned production agentarchitecture

Together, these lessons establish the architectural foundation of a professional agent harness.

| Architectural layer    | Competency established                    |
| ---------------------- | ----------------------------------------- |
| Execution architecture | Workflow and agent selection              |
| Orchestration          | Task and worker coordination              |
| Governance             | Permission attenuation and approval       |
| Reliability            | Durable state and recovery                |
| Context harness        | Compaction, editing and memory            |
| Optimization           | Prompt caching and selective tool loading |

## **CCDV-P overall learning progress**

**Overall curriculum**

# **10/54**

18.5% of our planned curriculum completed

Phase 0 — Developer Foundations

4/4

D1 — Advanced Agent Architecture

6/6

D2 — Production Integration

0/7

D3 — Observability

0/4

D4 — Advanced Debugging

0/3

D5 — Evaluation Engineering

0/5

D6 — Cost and Latency

0/4

D7 — Runtime Security

0/5

D8 — Agent Fleet Operations

0/6

Integrated Engineering Labs

0/8

Production Capstones

0/2

Progress represents completed instructional walkthroughs, not independently demonstrated proficiency or official certification readiness.

## **Next — Domain 2: Production Integration**

Domain 1 established how agents should be architected. Domain 2 moves into how those architectures are integrated with production systems.

We will focus on typed integration contracts, enterprise APIs, production MCP services, authentication, retries, backpressure, idempotency, resilience and reliable external-system execution.

**Next lesson: 2.1 — Production Tool Integration and Contract Design.**
