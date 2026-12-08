---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 6.3 — Prompt Cache Strategy and Cache Diagnostics**

**CCDV-P · Domain 6 — Cost and Latency Optimization at Scale · Lesson 37/54**

**Core principle:** A production AI runtime should avoid repeatedly paying for the processing of unchanged context. However, cache optimization must preserve instruction integrity, evidence freshness, tenant isolation, model compatibility and execution reliability.

An efficient agent is not simply one that consumes fewer tokens. It is one that understands which parts of its execution context are reusable, which must remain dynamic, and how to measure the actual economic benefit of reuse.

In Lesson 6.1, we established fleet cost modeling, expenditure forecasts and tenant budget enforcement.

In Lesson 6.2, we explored task-aware model routing, bounded model cascades and asynchronous batch economics.

In this lesson, we examine the third major cost optimization mechanism: **provider-managed prompt caching**.

Our primary enterprise scenario remains the banking refund assistant introduced in the earlier lessons. We will also apply the engineering patterns to Universal Agent Harness and CoreBase DevFlow.

The teaching structure follows the comprehensive technical approach of your uploaded Lessons 2.1 and 2.2: first principles, progressively developed engineering mechanisms, implementation contracts, failure handling, operational diagnostics and enterprise applications.

Examination domain weight

# **8%**

Skill area

**Cost architecture**

Learning level

Professional / Senior AI Engineer

Suggested study duration

3–4 hours, including implementation

Domain 6 curriculum position — Lesson 3 of 4

## **Lesson structure**

| Part | Technical focus                                   |
| ---- | ------------------------------------------------- |
| I    | Prompt caching — first principles                 |
| II   | Claude prompt caching mechanics                   |
| III  | Cache economics and optimization                  |
| IV   | Production cache architecture                     |
| V    | Cache diagnostics and observability               |
| VI   | Practical implementation and verification         |
| VII  | Enterprise architecture and project applications  |
| VIII | Professional engineering and examination insights |

# **Part I — Prompt Caching: First Principles**

## **1. Lesson objectives**

| Competency                         | Engineering outcome                                            |
| ---------------------------------- | -------------------------------------------------------------- |
| Transformer inference fundamentals | Understand why repeated input processing is expensive          |
| Prefill and decoding               | Distinguish input computation from output generation           |
| KV-cache fundamentals              | Understand the reusable state behind prompt caching            |
| Prefix caching                     | Identify reusable and non-reusable context                     |
| Cache-control configuration        | Correctly configure Claude prompt caching                      |
| Cache breakpoints                  | Design stable and incremental prefix boundaries                |
| TTL management                     | Select suitable cache lifetimes                                |
| Cache eligibility                  | Identify unsupported or undersized prefixes                    |
| Cache invalidation                 | Diagnose prompt and configuration changes                      |
| Cache economics                    | Calculate write premiums, read discounts and break-even points |
| Multi-turn caching                 | Optimize growing conversations and agent execution loops       |
| Fleet caching                      | Coordinate parallel workers without unnecessary cache writes   |
| Context compaction                 | Balance context reduction against lost prefix reuse            |
| Cache-aware routing                | Account for cache locality without weakening model selection   |
| Usage accounting                   | Correctly calculate cached and uncached input expenditure      |
| Cache diagnostics                  | Identify the causes of cache misses                            |
| Tenant isolation                   | Preserve authorization and confidentiality boundaries          |
| Production verification            | Test cache behavior and economic assumptions independently     |

The primary implementation goal is to construct a **cache-aware prompt preparation and diagnostics layer** that can be integrated into a production agent runtime.

## **2. The fundamental repeated-context problem**

Consider an employee asking the banking refund assistant:

> Investigate refund R-101, retrieve the applicable banking policies and explain why the refund remains pending.

The agent needs several categories of context before it can execute the request.

| Context component                  | Illustrative tokens |
| ---------------------------------- | ------------------- |
| Enterprise system instructions     | 3,000               |
| Tool definitions                   | 5,000               |
| Banking policies                   | 20,000              |
| Product and workflow documentation | 12,000              |
| Employee's request                 | 1,000               |
| **Total initial input**            | **41,000**          |

The first 40,000 tokens are relatively stable. The final 1,000 tokens describe the current employee's task.

A conventional stateless API integration may send the full context on every invocation.

The problem becomes more significant when the assistant invokes several tools:

\#chatgpt-mermaid-\_r_3i5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3i5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3i5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3i5\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3i5\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3i5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3i5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3i5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3i5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3i5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3i5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3i5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3i5\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3i5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3i5\_ p{margin:0;}#chatgpt-mermaid-\_r_3i5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3i5\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3i5\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3i5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3i5\_ .label text,#chatgpt-mermaid-\_r_3i5\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3i5\_ .node rect,#chatgpt-mermaid-\_r_3i5\_ .node circle,#chatgpt-mermaid-\_r_3i5\_ .node ellipse,#chatgpt-mermaid-\_r_3i5\_ .node polygon,#chatgpt-mermaid-\_r_3i5\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3i5\_ .rough-node .label text,#chatgpt-mermaid-\_r_3i5\_ .node .label text,#chatgpt-mermaid-\_r_3i5\_ .image-shape .label,#chatgpt-mermaid-\_r_3i5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3i5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3i5\_ .rough-node .label,#chatgpt-mermaid-\_r_3i5\_ .node .label,#chatgpt-mermaid-\_r_3i5\_ .image-shape .label,#chatgpt-mermaid-\_r_3i5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3i5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3i5\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3i5\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3i5\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3i5\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3i5\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3i5\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3i5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3i5\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3i5\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3i5\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3i5\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3i5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3i5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3i5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3i5\_ .icon-shape,#chatgpt-mermaid-\_r_3i5\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3i5\_ .icon-shape p,#chatgpt-mermaid-\_r_3i5\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3i5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3i5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3i5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3i5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3i5\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3i5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3i5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3i5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3i5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3i5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3i5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3i5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3i5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3i5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3i5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3i5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3i5\_ .node rect,#chatgpt-mermaid-\_r_3i5\_ .node circle,#chatgpt-mermaid-\_r_3i5\_ .node ellipse,#chatgpt-mermaid-\_r_3i5\_ .node polygon,#chatgpt-mermaid-\_r_3i5\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3i5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3i5\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3i5\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3i5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3i5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Employee requestModel plans investigationRetrieve refund recordModel evaluates refundstatusRetrieve applicable policyModel compares record withpolicyRetrieve transaction historyModel generates finalexplanation

Each model invocation receives the system instructions, relevant tool definitions and preceding conversation state.

Even if the instructions have not changed, the application still includes them in subsequent requests.

### **2.1 Repeated input amplification**

Suppose a workflow makes six model calls, with a stable 40,000-token prefix.

| Model invocation     | Stable input | Dynamic input | Total input |
| -------------------- | ------------ | ------------- | ----------- |
| Initial planning     | 40,000       | 1,000         | 41,000      |
| Refund inspection    | 40,000       | 2,000         | 42,000      |
| Policy evaluation    | 40,000       | 4,000         | 44,000      |
| Transaction analysis | 40,000       | 6,000         | 46,000      |
| Verification         | 40,000       | 8,000         | 48,000      |
| Final response       | 40,000       | 10,000        | 50,000      |
| **Total**            | **240,000**  | **31,000**    | **271,000** |

The agent submits 240,000 tokens of stable context during one business workflow.

At 100,000 workflows per month, that represents 24 billion stable-prefix input tokens.

This does not mean that all of those tokens are necessarily eligible for the same cache entry. Eligibility depends on the exact prompt, model, deployment scope, cache lifetime and breakpoint configuration.

Nevertheless, the example demonstrates why repeated context deserves explicit architectural attention.

### **Repeated context across an agent execution**

Planning

41k tokens

Refund inspection

42k tokens

Policy evaluation

44k tokens

Transaction analysis

46k tokens

Verification

48k tokens

Final response

50k tokens

Repeated stable prefix

Growing dynamic context

Total submitted input

# **271,000**

Stable-prefix proportion

# **88.6%**

Hypothetical workload, not measured Claude usage.

## **3. Understanding transformer inference**

Before discussing cache-control configuration, we need to understand the computation that caching is intended to avoid.

Large language model inference can broadly be divided into two phases.

| Phase    | Primary responsibility                                                        |
| -------- | ----------------------------------------------------------------------------- |
| Prefill  | Process the input sequence and establish the model's internal attention state |
| Decoding | Generate subsequent output tokens autoregressively                            |

### **3.1 The prefill phase**

When a model receives an input prompt, the prompt is converted into tokens.

Those tokens are processed through the model's layers. In a conventional autoregressive transformer, attention calculations establish relationships between positions in the input sequence.

The computation produces internal representations that can be reused during subsequent token generation.

A larger input generally requires more prefill work, although the precise computation depends on the model architecture and inference implementation.

### **3.2 The decoding phase**

After processing the input, the model begins generating output tokens.

Conceptually:

\\[ P(y_t\mid x,y_1,\ldots,y\_{t-1}) \\]

Where:

- \\(x\\) is the input prompt.
- \\(y_t\\) is the next generated token.
- Earlier generated tokens form part of the context for predicting later tokens.

For standard autoregressive generation, output tokens depend on preceding tokens.

This is why generating 1,000 output tokens is computationally different from processing 1,000 input tokens.

### **Conceptual transformer inference lifecycle**

General inference explanation, not a disclosure of Claude's proprietary serving architecture.

### **3.3 Relationship to latency optimization**

Prompt caching primarily targets repeated input processing.

It does not eliminate the need to generate new output tokens.

Consequently, an application with a very large repeated prompt and short responses may experience a different benefit from an application with a small prompt and lengthy reasoning outputs.

| Workload characteristics         | Expected area of benefit                                 |
| -------------------------------- | -------------------------------------------------------- |
| Large input, short output        | Potentially substantial prefill and TTFT benefit         |
| Large input, large output        | Input processing improves; generation may still dominate |
| Small input, large output        | Limited caching benefit                                  |
| Repeated agent loops             | Potential cumulative benefit across calls                |
| Frequently changing input prefix | Limited reuse                                            |

TTFT means time to first token. We will examine its detailed measurement and optimization in Lesson 6.4.

## **4. KV-cache fundamentals**

### **4.1 What are keys and values?**

In a conventional transformer attention mechanism, input representations are transformed into queries, keys and values.

A simplified attention expression is:

\\[ Q=XW_Q,\qquad K=XW_K,\qquad V=XW_V \\]

\\[ \operatorname{Attention}(Q,K,V) = \operatorname{softmax} \left( \frac{QK^\top}{\sqrt{d_k}} \right)V \\]

The keys and values associated with previously processed positions can be retained for use when processing subsequent positions.

Without this reuse, an autoregressive inference implementation could repeatedly recompute representations for earlier tokens.

The retained state is commonly called a key-value cache or KV cache.

### **4.2 Within-request caching versus cross-request caching**

There are two important forms of reuse.

| Reuse scope    | Example                                                             |
| -------------- | ------------------------------------------------------------------- |
| Within-request | Reusing earlier token state while generating a single response      |
| Cross-request  | Reusing a matching input prefix submitted in another API invocation |

When developers configure Claude prompt caching, they are requesting provider-managed reuse across eligible API calls.

They are not directly manipulating GPU memory or managing transformer-layer tensors.

### **4.3 Conceptual cache memory calculation**

For a simplified conventional transformer, the KV-cache memory requirement can be approximated by:

\\[ M\_{\text{KV}} \approx 2LN H\_{\text{KV}}d_h b \\]

Where:

| Symbol               | Meaning                             |
| -------------------- | ----------------------------------- |
| \\(L\\)              | Number of transformer layers        |
| \\(N\\)              | Cached sequence length              |
| \\(H\_{\text{KV}}\\) | Number of key-value attention heads |
| \\(d_h\\)            | Dimension of each head              |
| \\(b\\)              | Bytes per stored scalar             |
| 2                    | Separate key and value storage      |

Consider a hypothetical model with 32 layers, eight KV heads, head dimension 128, and two bytes per scalar.

For each cached token:

\\[ 2(32)(8)(128)(2)=131{,}072\text{ bytes} \\]

That is 128 KiB per token.

For 32,768 cached tokens, the simplified estimate becomes 4 GiB.

This is not a specification of Claude's architecture or actual memory requirements. Real serving systems may use grouped-query attention, quantization, distributed storage, paging, compression and other optimizations.

The purpose of the example is to explain why indefinite cache retention has real infrastructure costs.

### **4.4 Why caches have finite lifetimes**

A provider cannot necessarily retain every historical prompt representation indefinitely.

Cache retention competes with other workloads for memory and storage resources.

A time-to-live policy allows retained state to expire when it is no longer sufficiently useful.

The economic question for developers is therefore not simply whether a prompt can be cached.

It is whether the prompt is likely to be reused enough, within the available retention window, to justify its cache creation cost.

## **5. Prompt caching versus other caching mechanisms**

The word *cache* is overloaded in AI engineering.

A professional developer must distinguish several different mechanisms.

| Cache mechanism                 | Reused artifact                            | Main objective                         | New inference required?      |
| ------------------------------- | ------------------------------------------ | -------------------------------------- | ---------------------------- |
| Prompt cache                    | Previously processed prompt prefix         | Reduce input processing                | Yes                          |
| Exact response cache            | Previously generated response              | Avoid repeating identical inference    | No on a hit                  |
| Semantic cache                  | Response associated with a similar request | Avoid semantically redundant inference | Usually no on a hit          |
| Retrieval cache                 | Retrieved document identifiers or content  | Reduce search overhead                 | Yes                          |
| Embedding cache                 | Previously generated vector representation | Avoid duplicate embedding work         | Not for embedding generation |
| Tool-result cache               | Previously obtained tool output            | Reduce dependency calls                | Usually yes                  |
| Application configuration cache | Runtime configuration data                 | Reduce configuration lookup overhead   | Yes                          |

### **5.1 Banking example**

Suppose three employees ask:

> What is the maximum refund approval limit?

> When must a refund be escalated?

> Which documents are required for a disputed transaction refund?

The questions may use the same reference policy.

Prompt caching reuses processing of the policy, while the model generates a new answer to each question.

A semantic response cache might instead return an earlier answer if its matching algorithm considers two questions sufficiently similar.

These have substantially different correctness implications.

### **5.2 Why financial facts require special care**

Consider:

> What is the current status of refund R-101?

An application-level tool-result cache could return a historical status if its freshness policy is incorrect.

A provider-managed prompt cache does not independently fetch the current refund status or decide which historical record is authoritative.

The application remains responsible for retrieving fresh business data and including it in the current request.

**Prompt caching optimizes computation. It does not establish data freshness.**

## **6. Prefix caching — understanding cumulative context**

Prompt caching is based on reusable prefixes.

A prefix is an initial contiguous portion of a sequence.

Consider this input:

```
A: Tool definitions
B: System instructions
C: Banking policies
D: Refund record
E: Employee question
```

Suppose a cache entry covers A, B and C.

A subsequent request containing identical A, B and C followed by different D and E may reuse the earlier prefix.

However, changing B prevents the same A+B+C entry from matching, even if C is unchanged.

### **Prefix matching behavior**

Original request — entry created through block C

**A**

**B**

**C**

**D**

**E**

Matching request — dynamic suffix changes

**A**

**B**

**C**

**F**

**G**

The A+B+C prefix matches.

Non-matching request — early block changes

**A**

**B′**

**C**

**D**

**E**

The original A+B+C entry no longer matches.

A shorter previously written entry could still be reusable if one exists at an eligible boundary.

### **6.1 Why caching arbitrary repeated fragments is different**

An unchanged banking policy appearing after different system instructions is not necessarily the same reusable prefix.

The policy's model representations may depend on preceding context.

This is fundamentally different from an application cache that stores a document independently under a document ID.

### **6.2 Implications for prompt assembly**

Prompt builders should be designed to produce predictable stable prefixes.

Common sources of unintended variation include request timestamps, trace identifiers, randomized tool order, inconsistent whitespace, unordered retrieval results and dynamically generated system instructions.

These may be legitimate data, but they should not unnecessarily appear within otherwise reusable content.

## **7. The Claude prompt hierarchy**

Claude's documented prompt caching follows the logical order:

**Tools → System → Messages**

A cache breakpoint covers the cumulative prompt through the marked position.

\#chatgpt-mermaid-\_r_3ka\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ka\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ka\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ka\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3ka\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ka\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ka\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ka\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ka\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ka\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ka\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ka\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ka\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ka\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ka\_ p{margin:0;}#chatgpt-mermaid-\_r_3ka\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ka\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ka\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ka\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3ka\_ .label text,#chatgpt-mermaid-\_r_3ka\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ka\_ .node rect,#chatgpt-mermaid-\_r_3ka\_ .node circle,#chatgpt-mermaid-\_r_3ka\_ .node ellipse,#chatgpt-mermaid-\_r_3ka\_ .node polygon,#chatgpt-mermaid-\_r_3ka\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3ka\_ .rough-node .label text,#chatgpt-mermaid-\_r_3ka\_ .node .label text,#chatgpt-mermaid-\_r_3ka\_ .image-shape .label,#chatgpt-mermaid-\_r_3ka\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3ka\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3ka\_ .rough-node .label,#chatgpt-mermaid-\_r_3ka\_ .node .label,#chatgpt-mermaid-\_r_3ka\_ .image-shape .label,#chatgpt-mermaid-\_r_3ka\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3ka\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3ka\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ka\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ka\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3ka\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3ka\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3ka\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3ka\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3ka\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3ka\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3ka\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ka\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ka\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3ka\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ka\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3ka\_ .icon-shape,#chatgpt-mermaid-\_r_3ka\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3ka\_ .icon-shape p,#chatgpt-mermaid-\_r_3ka\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3ka\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3ka\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3ka\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3ka\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3ka\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ka\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ka\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ka\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ka\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3ka\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3ka\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3ka\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3ka\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3ka\_ .node rect,#chatgpt-mermaid-\_r_3ka\_ .node circle,#chatgpt-mermaid-\_r_3ka\_ .node ellipse,#chatgpt-mermaid-\_r_3ka\_ .node polygon,#chatgpt-mermaid-\_r_3ka\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3ka\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3ka\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3ka\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3ka\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ka\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Tool definitionsSystem instructionsStable policy documentsStable-prefix breakpointPrevious conversationmessagesConversation breakpointCurrent user requestNew model generation

An early change to tool definitions may invalidate reuse of later system and message content. A change confined to a later message may preserve reuse of an earlier cached prefix.

### **7.1 Cache architecture implication**

If you operate a banking agent with:

- A stable set of tool contracts.
- Enterprise-wide operating instructions.
- Versioned banking policies.
- Tenant-specific authorized context.
- Employee-specific requests.

You should avoid unnecessarily rebuilding all of those components into a completely different system prompt on every call.

Instead, construct the prompt from controlled context segments with explicit stability, authorization and freshness characteristics.

That becomes the foundation of our production cache architecture.

# **Part II — Claude Prompt Caching Mechanics**

## **8. Understanding the provider-managed cache lifecycle**

A Claude prompt cache is managed by the inference provider. The application requests caching, but the provider manages the actual storage, matching, reuse and expiration.

Conceptually, the lifecycle consists of five operations.

| Operation  | Meaning                                                   |
| ---------- | --------------------------------------------------------- |
| Lookup     | Determine whether an eligible prefix has a reusable entry |
| Miss       | No eligible matching entry is available                   |
| Write      | Process and retain the designated prefix                  |
| Read       | Reuse previously retained prefix state                    |
| Expiration | Remove the ability to reuse an inactive entry             |

\#chatgpt-mermaid-\_r_3ki\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ki\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ki\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ki\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3ki\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ki\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ki\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ki\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ki\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ki\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ki\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ki\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ki\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ki\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ki\_ p{margin:0;}#chatgpt-mermaid-\_r_3ki\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ki\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_3ki\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_3ki\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ki\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3ki\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_3ki\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_3ki\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_3ki\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_3ki\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3ki\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_3ki\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_3ki\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_3ki\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3ki\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3ki\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3ki\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ki\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ki\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_3ki\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ki\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ki\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_3ki\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_3ki\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3ki\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3ki\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ki\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3ki\_ .cluster-label,#chatgpt-mermaid-\_r_3ki\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ki\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_3ki\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3ki\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_3ki\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_3ki\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3ki\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_3ki\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_3ki\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3ki\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_3ki\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_3ki\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_3ki\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ki\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ki\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_3ki\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_3ki\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_3ki\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_3ki\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ki\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ki\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ki\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ki\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ki\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ki\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ki\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ki\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}LookupReadWriteAvailableExpiredMatching eligible entryNo matching entryResponse beginsRefresh lifetimeSubsequent requestInactivityNew request

The application does not receive a reusable cache object that it attaches to subsequent API calls.

Instead, it supplies the appropriate prompt content again, along with the relevant cache configuration. The provider determines whether an existing prefix can be reused.

### **8.1 The application-provider responsibility boundary**

| Application responsibility | Provider responsibility               |
| -------------------------- | ------------------------------------- |
| Construct stable prompts   | Process input                         |
| Select cache breakpoints   | Match eligible prefixes               |
| Select supported TTL       | Manage cache retention                |
| Preserve tenant boundaries | Enforce documented provider isolation |
| Measure cache usage        | Report usage categories               |
| Diagnose prompt changes    | Operate inference infrastructure      |
| Reserve execution budget   | Apply applicable provider billing     |

A local application cache registry can help predict likely reuse. However, it cannot authoritatively establish that a provider-side cache entry still exists.

This distinction will become important when we integrate prompt caching with Lesson 6.1's hard budget controls.

## **9. Automatic caching versus explicit cache breakpoints**

The Claude Messages API provides two configuration approaches.

### **9.1 Automatic caching**

Automatic caching uses a request-level cache configuration.

```
response = client.messages.create(    model=model_id,    max_tokens=1024,    cache_control={        "type": "ephemeral"    },    system=SYSTEM_INSTRUCTIONS,    messages=conversation_history,)
```

The provider determines the final eligible caching position and moves it as the conversation grows.

This is especially convenient for append-only multi-turn conversations.

### **9.2 Explicit cache breakpoints**

Explicit caching allows the application to mark a particular content block.

```
response = client.messages.create(    model=model_id,    max_tokens=1024,    system=[        {            "type": "text",            "text": SYSTEM_INSTRUCTIONS,        },        {            "type": "text",            "text": BANKING_POLICY_DOCUMENT,            "cache_control": {                "type": "ephemeral"            },        },    ],    messages=[        {            "role": "user",            "content": "Explain the refund approval process.",        }    ],)
```

The breakpoint identifies the end of the intended stable prefix.

The first system block is included in the cached prefix even though it does not have its own marker.

### **9.3 Choosing the configuration approach**

| Workload                                                    | Preferred starting strategy                |
| ----------------------------------------------------------- | ------------------------------------------ |
| Growing chat conversation                                   | Automatic caching                          |
| Repeated questions against a fixed document                 | Explicit stable-prefix breakpoint          |
| Large fixed system instructions with changing user requests | Explicit system breakpoint                 |
| Long-running tool-use agent                                 | Automatic or combined breakpoints          |
| Multiple context segments with different lifetimes          | Explicit layered breakpoints               |
| Managed agent session                                       | Use the product's supported cache behavior |

Anthropic documents automatic and explicit caching for the Messages API. Its Managed Agents product manages caching automatically, so the request-construction responsibility differs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



**Automatic caching is not automatically optimal for every prompt structure.**

If every request contains an unrelated dynamic suffix, explicitly marking the last stable block is often more appropriate.

## **10. Explicit breakpoint semantics**

Consider a system prompt consisting of four blocks.

```
system = [    {        "type": "text",        "text": "Enterprise operating instructions...",    },    {        "type": "text",        "text": "Security and compliance requirements...",    },    {        "type": "text",        "text": "Refund policy reference document...",        "cache_control": {            "type": "ephemeral",        },    },    {        "type": "text",        "text": "Current operational date: 2026-11-29",    },]
```

The breakpoint is positioned after the refund policy.

The cached prefix includes the enterprise instructions, security requirements and refund policy.

The current date remains outside that explicitly marked prefix.

Enterprise instructions

Security requirements

Refund policy

Explicit cache boundary

Current operational date

Current employee question

When the date changes, the earlier prefix can still match.

### **10.1 Breakpoints are not independent document caches**

Suppose three breakpoints are defined.

```
A [breakpoint 1]
B [breakpoint 2]
C [breakpoint 3]
D [uncached suffix]
```

The potential entries correspond to:

| Breakpoint | Cumulative prefix |
| ---------- | ----------------- |
| 1          | A                 |
| 2          | A+B               |
| 3          | A+B+C             |

They do not correspond to three independent fragment caches for A, B and C.

If B changes, the earlier A entry may remain reusable, but both downstream entries can stop matching.

### **10.2 Why this matters for layered enterprise context**

A useful architecture might place one breakpoint after global instructions and another after tenant-specific policy documents.

A tenant policy update can then invalidate the second prefix while preserving the reusable global prefix, subject to provider eligibility and isolation rules.

This is a partial cache hit rather than an all-or-nothing cache outcome.

## **11. The breakpoint lookback window**

One of the more subtle aspects of Claude prompt caching is the relationship between cache writes, cache breakpoints and lookup positions.

When a breakpoint is added, the provider writes an entry for the cumulative prefix ending at that point.

It does not necessarily create independent entries at every preceding block.

During lookup, the provider can examine earlier block positions to locate a previously written matching prefix.

Claude's documentation describes a lookback window of 20 positions, including the current breakpoint. Consecutive groups of certain tool-use and tool-result blocks have special counting behavior. Up to four explicit breakpoint positions are supported.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **11.1 Example — A growing conversation**

Consider a simplified conversation containing individually counted text blocks.

The first request creates a cache entry at block 10.

The next request extends the conversation to block 18.

The previous entry is eight positions behind the current breakpoint.

It is still within the simplified 20-position lookup window.

Now consider a request that extends directly from block 10 to block 35.

The earlier entry is 25 positions behind the new breakpoint.

Without an additional suitable breakpoint, the lookup may not reach the earlier entry.

### **Breakpoint lookback simulator**

Previous cache write position

**Block 10**

Additional text blocks

**12**

Retain an explicit breakpoint at the previous boundary

Previous write

Current lookback

Current breakpoint

**Block 22**

Earliest examined position

**Block 3**

## **Previous entry can be located**

Assumes identical prefix, sufficient tokens, valid cache lifetime and individually counted text blocks. Models the lookup boundary, not the provider's complete cache implementation.

### **11.2 The off-by-one distinction**

Because the current breakpoint itself counts as the first examined position:

- A prior entry 19 positions earlier is within the window.
- A prior entry 20 positions earlier is outside that particular window.

This matters when implementing diagnostic simulations and reasoning about rapidly growing agent conversations.

### **11.3 Multiple-breakpoint mitigation**

A robust long-running agent may retain an explicit anchor after stable system content while using another breakpoint for its growing conversation history.

Even if conversation growth exceeds the current lookup window, the stable system anchor may continue to provide reuse.

Do not add breakpoints indiscriminately. Use them to represent useful context stability boundaries.

## **12. Cache time-to-live — 5 minutes versus 1 hour**

Claude supports short-lived prompt caching using the `ephemeral` cache type.

The common configuration options are:

```
short_cache = {    "type": "ephemeral",    "ttl": "5m",}long_cache = {    "type": "ephemeral",    "ttl": "1h",}
```

The five-minute lifetime is the default. The one-hour option costs more to create.

Successful reuse refreshes the retention period. Importantly, the documented lifetime is measured from the beginning of the request that creates or reads the entry, not from the end of output generation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **12.1 Sliding expiration example**

Assume an idealized five-minute inactivity window.

| Time  | Event                        | Nominal expiry                |
| ----- | ---------------------------- | ----------------------------- |
| 09:00 | Initial write                | 09:05                         |
| 09:03 | Cache read                   | 09:08                         |
| 09:07 | Cache read                   | 09:12                         |
| 09:11 | Cache read                   | 09:16                         |
| 09:18 | New request after inactivity | New write needed in the model |

The entry has been reused for more than five minutes overall because each successful read refreshed its lifetime.

### **Sliding cache lifetime**

Illustrative expiration model. Provider retention and matching remain authoritative.

### **12.2 Long generation and cache expiry**

Consider a long-running reasoning request:

| Event                    | Time                 |
| ------------------------ | -------------------- |
| Request starts           | 10:00                |
| Cache entry created      | Once response begins |
| Response completes       | 10:04                |
| Follow-up request starts | 10:06                |

It would be incorrect to assume that the five-minute inactivity window started at 10:04.

This is particularly relevant to coding agents and reasoning-intensive workflows. Long generations can consume much of the available cache reuse window.

### **12.3 TTL selection principles**

Use the shorter TTL when traffic is frequent enough to keep entries warm.

Consider the longer TTL when tasks have substantial pauses caused by:

- Tool execution.
- Human approval.
- Long-running reasoning.
- Development and test commands.
- Intermittent employee activity.
- Asynchronous worker scheduling.

However, longer retention is not automatically more economical because it has a greater write premium.

We will derive the economic decision in Part III.

## **13. Mixed TTLs and layered cache design**

A production prompt can contain sections with different expected reuse patterns.

Consider the following logical prompt.

| Segment                           | Update frequency            | Candidate TTL       |
| --------------------------------- | --------------------------- | ------------------- |
| Enterprise operating instructions | Infrequent                  | 1 hour              |
| Approved tool definitions         | Infrequent                  | 1 hour              |
| Banking policy snapshot           | Periodic                    | 5 minutes or 1 hour |
| Current investigation history     | Frequently appended         | 5 minutes           |
| Live refund record                | Changes with business state | Dynamic             |

An explicit layered configuration may resemble:

```
system = [    {        "type": "text",        "text": ENTERPRISE_INSTRUCTIONS,        "cache_control": {            "type": "ephemeral",            "ttl": "1h",        },    },    {        "type": "text",        "text": AUTHORIZED_POLICY_CONTEXT,        "cache_control": {            "type": "ephemeral",            "ttl": "5m",        },    },]
```

When mixing cache durations, longer-duration cached sections must precede shorter-duration sections under the documented Claude mixed-TTL rules.

### **13.1 Cumulative prefixes and billing regions**

Suppose the input consists of:

- 10,000 tokens in the long-lived section.
- 20,000 additional tokens in the short-lived section.
- 2,000 uncached dynamic tokens.

On an idealized cold request, the token categories may be represented as:

| Billing region          | Tokens |
| ----------------------- | ------ |
| 1-hour cache creation   | 10,000 |
| 5-minute cache creation | 20,000 |
| Ordinary input          | 2,000  |
| Total input             | 32,000 |

Now suppose the longer-lived prefix remains reusable but the short-lived section must be rewritten.

| Billing region          | Tokens |
| ----------------------- | ------ |
| Cache read              | 10,000 |
| 5-minute cache creation | 20,000 |
| Ordinary input          | 2,000  |
| Total input             | 32,000 |

The same request can contain both cache-read and cache-creation tokens.

This is a crucial point for cost telemetry. A request with nonzero cache creation is not necessarily a complete miss.

## **14. Cache eligibility and minimum token requirements**

A cache breakpoint does not guarantee that the marked prefix is eligible.

The provider can impose minimum cacheable lengths that differ by model and deployment.

Illustrative examples from the current Claude documentation include:

| Model version     | Documented minimum cacheable prefix |
| ----------------- | ----------------------------------- |
| Claude Sonnet 4.6 | 1,024 tokens                        |
| Claude Opus 4.6   | 4,096 tokens                        |
| Claude Haiku 4.5  | 4,096 tokens                        |
| Claude Opus 4.7   | 2,048 tokens                        |

These examples deliberately demonstrate that the threshold is not universal. They are not recommendations to deploy older models. Consult the current capability documentation for the exact model and platform in use.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **14.1 A short-prefix failure example**

Suppose the application supplies:

- 300 stable instruction tokens.
- 5,000 tokens of dynamic user content.

The breakpoint is attached after the instructions.

The total prompt exceeds 5,000 tokens, but the intended cached prefix contains only 300 tokens.

If the applicable minimum is 1,024, the prefix is ineligible.

The important measurement is the cumulative length **through the breakpoint**, not necessarily the total request length.

### **14.2 Why the application may receive no error**

An undersized cacheable prefix can be processed as ordinary input instead of producing an API exception.

A developer who only monitors HTTP status codes may therefore incorrectly believe that caching is working.

Inspect the response usage fields to verify the actual outcome.

### **14.3 Should we deliberately pad prompts?**

Suppose a stable prefix has 900 tokens and the applicable threshold is 1,024.

Adding useful stable examples may make the prefix eligible and improve both caching economics and task performance.

Adding meaningless text solely to meet the threshold has disadvantages:

| Potential benefit                   | Potential drawback                     |
| ----------------------------------- | -------------------------------------- |
| Makes prefix eligible               | Increases context consumption          |
| May reduce repeated input cost      | Can introduce distracting content      |
| May improve reuse                   | Additional maintenance burden          |
| Useful examples can improve quality | Artificial padding may degrade quality |

Treat padding as an experimentally evaluated optimization, not a default technique.

Whenever possible, add meaningful reusable context rather than arbitrary filler.

## **15. Cache invalidation and model-specific behavior**

A cache entry can stop being useful because its lifetime expired, its scope changed, or the current prompt no longer matches.

These mechanisms need to be distinguished during investigation.

### **15.1 Invalidation hierarchy**

| Change                          | Tool prefix           | System prefix         | Message prefix                      |
| ------------------------------- | --------------------- | --------------------- | ----------------------------------- |
| Tool definition modification    | Affected              | Affected              | Affected                            |
| System instruction modification | Potentially preserved | Affected              | Affected                            |
| Earlier message edit            | Potentially preserved | Potentially preserved | Affected                            |
| Append new messages             | Potentially preserved | Potentially preserved | Earlier prefix potentially reusable |
| Model change                    | Different model cache | Different model cache | Different model cache               |

Additional request parameters can influence the effective prompt, including thinking, effort, tool selection, citations and search features. Some effects depend on the model.

The correct production strategy is to maintain a versioned capability profile instead of hard-coding assumptions about every Claude model.

### **15.2 Thinking blocks**

Thinking-enabled tool workflows require special handling because previous assistant content may include provider-specific blocks beyond ordinary text.

Preserve the provider's required message structure during tool-use continuation.

Do not discard or reconstruct thinking-related blocks simply to make a prompt easier to serialize.

The documented rules for retaining earlier thinking content differ among model versions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



A useful implementation principle is:

```
history.append({    "role": "assistant",    "content": response.content,})
```

Rather than rebuilding history only from the visible textual answer.

This preserves structured tool-use and other required content blocks.

### **15.3 Cache invalidation is sometimes desirable**

Not every cache miss is an engineering defect.

Suppose the bank publishes a revised refund policy requiring additional approval for certain transactions.

The application must include the authoritative revised policy.

Any loss of cache reuse is an acceptable consequence of maintaining correctness.

The wrong optimization would be to retain the old policy to preserve cache hit rate.

**Policy freshness has priority over cache locality.**

# **Part III — Cache Economics and Optimization**

## **16. Understanding the cache pricing model**

In Lesson 6.1, we established that the cost of a Claude request is not necessarily proportional to its total token count.

Different input categories can be charged at different rates.

For this lesson, we will reuse the illustrative rate card from Lesson 6.1.

| Token category          | Illustrative USD / million tokens | Relative input multiplier |
| ----------------------- | --------------------------------- | ------------------------- |
| Ordinary input          | $3.00                             | 1.00×                     |
| 5-minute cache creation | $3.75                             | 1.25×                     |
| 1-hour cache creation   | $6.00                             | 2.00×                     |
| Cache read              | $0.30                             | 0.10×                     |
| Output                  | $15.00                            | 5.00×                     |

These figures are a consistent teaching assumption, not a quotation for a current Claude model. Anthropic's current pricing documentation includes model-specific cache-read discounts, so the 0.10 multiplier must not be treated as universal.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **16.1 Why cache creation costs more**

A cache write incurs ordinary input processing and the additional infrastructure work associated with retaining reusable state.

A cache read avoids some of that repeated processing.

From the application's perspective, cache creation represents an investment whose value depends on subsequent reuse.

### **Relative input pricing**

Cache read

**0.10×**



Ordinary input

**1.00×**



5-minute write

**1.25×**



1-hour write

**2.00×**



Illustrative multipliers. Actual prices depend on the model and applicable provider rate card.

### **16.2 Total request cost**

Let:

- \\(I\\) represent ordinary input tokens.
- \\(W_5\\) represent five-minute cache creation tokens.
- \\(W\_{60}\\) represent one-hour cache creation tokens.
- \\(R\\) represent cache-read input tokens.
- \\(O\\) represent output tokens.

The total model charge is:

\\[ C= \frac{ IP_i+W_5P_5+W\_{60}P\_{60}+RP_r+OP_o }{10^6} \\]

The relevant prices are expressed in dollars per million tokens.

Total submitted input volume is:

\\[ T\_{\text{input}}=I+W_5+W\_{60}+R \\]

This separates two different questions:

1. How much context was included in the request?
2. How much did processing that context cost?

A cache read lowers the second quantity. It does not remove the corresponding tokens from the logical context window.

### **16.3 Example — A partially cached request**

Suppose a model invocation reports the following usage.

| Category        | Tokens     | Rate per million | Cost        |
| --------------- | ---------- | ---------------- | ----------- |
| Ordinary input  | 2,000      | $3.00            | $0.0060     |
| 5-minute writes | 10,000     | $3.75            | $0.0375     |
| 1-hour writes   | 0          | $6.00            | $0          |
| Cache reads     | 30,000     | $0.30            | $0.0090     |
| Output          | 1,000      | $15.00           | $0.0150     |
| **Total**       | **43,000** |                  | **$0.0675** |

Without caching, assuming the same input and output volume:

\\[ C\_{\text{uncached}} =\frac{42{,}000(3)+1{,}000(15)}{10^6} \\]

\\[ =\\$0.141 \\]

The modeled saving is $0.0735, or approximately 52.1%.

Notice that this request incurred cache creation costs and still generated a substantial saving because another portion of the input was read from cache.

## **17. Cache break-even analysis**

### **17.1 Deriving the general formula**

Consider a stable prefix containing \\(S\\) tokens.

Assume the prefix is processed \\(n\\) times, with the first request creating a cache entry and every subsequent request successfully reading it.

Let:

- \\(p\\) be the ordinary input price per token.
- \\(w\\) be the cache-write multiplier.
- \\(r\\) be the cache-read multiplier.

Without caching:

\\[ C\_{\text{ordinary}}=nSp \\]

With caching:

\\[ C\_{\text{cache}}=Sp[w+(n-1)r] \\]

Caching becomes financially beneficial when:

\\[ w+(n-1)r\<n \\]

Rearranging:

\\[ n>\frac{w-r}{1-r} \\]

This formula assumes \\(r<1\\) and one initial write followed by successful reads of the same prefix.

### **17.2 Five-minute cache break-even**

Using \\(w=1.25\\) and \\(r=0.10\\):

\\[ n>\frac{1.25-0.10}{1-0.10} \\]

\\[ n>1.2778 \\]

Therefore, two total accesses — one write and one read — are enough to make the prefix cheaper than processing it twice at the ordinary rate.

| Total accesses | Uncached cost units | Cached cost units | Result             |
| -------------- | ------------------- | ----------------- | ------------------ |
| 1              | 1.00                | 1.25              | 25% more expensive |
| 2              | 2.00                | 1.35              | 32.5% saving       |
| 3              | 3.00                | 1.45              | 51.7% saving       |
| 5              | 5.00                | 1.65              | 67% saving         |
| 10             | 10.00               | 2.15              | 78.5% saving       |
| 100            | 100.00              | 11.15             | 88.85% saving      |

### **17.3 One-hour cache break-even**

Using \\(w=2\\) and \\(r=0.10\\):

\\[ n>\frac{2-0.10}{1-0.10} \\]

\\[ n>2.1111 \\]

At least three total accesses are needed under this illustrative pricing model.

| Total accesses | Uncached cost units | Cached cost units | Result              |
| -------------- | ------------------- | ----------------- | ------------------- |
| 1              | 1.00                | 2.00              | 100% more expensive |
| 2              | 2.00                | 2.10              | 5% more expensive   |
| 3              | 3.00                | 2.20              | 26.7% saving        |
| 5              | 5.00                | 2.40              | 52% saving          |
| 10             | 10.00               | 2.90              | 71% saving          |

This explains why a longer TTL is not automatically a better choice.

### **17.4 Generalization to a cache-hit probability**

Instead of assuming a single write followed by a fixed number of reads, consider a stream of requests.

Let \\(h\\) represent the fraction of accesses that read the entire eligible prefix. Assume every miss writes that prefix.

The average relative prefix cost is:

\\[ \bar c=(1-h)w+hr \\]

The cache is cheaper than ordinary input when:

\\[ h>\frac{w-1}{w-r} \\]

For the illustrative multipliers:

| TTL       | Minimum hit fraction for positive savings |
| --------- | ----------------------------------------- |
| 5 minutes | More than 21.74%                          |
| 1 hour    | More than 52.63%                          |

These are **prefix-level financial break-even rates**, not target production cache-hit SLOs.

A real system may have partial reads, ordinary uncached portions, different token weights and varying prefix lengths. Use token-weighted measurements for actual financial analysis.

## **18. Interactive cache economics simulator**

This simulator allows you to investigate how stable-prefix size, reuse frequency and write premiums affect the total cost of a workload.

One initial write followed by successful reads · Illustrative USD rate card

Stable prefix size

**40,000 tokens**



Dynamic input per request

**2,000 tokens**



Output per request

**1,000 tokens**



Total accesses

**10**



Cache lifetime

5 minutes1 hour

Illustrative cache-read price multiplier

10% of base5% of base

Without caching

**$1.4100**

With caching

**$0.4680**

Total modeled saving

# **66.8%**

Minimum profitable accesses

# **2**

Cache creation cost

**$0.1500**

Subsequent read cost

**$0.0120**

#### **Cumulative cost versus accesses**

Ordinary input

Cached input

Assumes a cache-eligible stable prefix and no expiration between modeled accesses. Dynamic input and output remain unchanged.

### **18.1 Experiment interpretation**

Change the total accesses to one. The caching strategy becomes more expensive because the application pays the write premium without obtaining any subsequent read benefit.

Increase the accesses to ten or more. The write premium becomes a smaller fraction of the total cost.

Now increase the output size substantially. The percentage saving across the entire request decreases because output generation is unaffected by the input cache.

These interactions are important when estimating the business value of caching.

**A 90% cache-read discount does not mean a 90% reduction in total application cost.**

## **19. Selecting a TTL using workload arrival patterns**

TTL selection should depend on the distribution of time between requests sharing the same eligible prefix.

Fleet-wide request volume alone is insufficient.

### **19.1 Two workloads with identical volume**

Consider two services, each receiving 100 requests per hour.

| Workload   | Traffic distribution                                        |
| ---------- | ----------------------------------------------------------- |
| Workload A | Requests evenly distributed throughout the hour             |
| Workload B | All requests arrive in a short burst followed by inactivity |

Both have the same hourly volume.

However, their caching behavior may differ considerably.

Workload A may keep an eligible entry warm continuously. Workload B may incur a fresh write at the beginning of each burst.

Now suppose the 100 requests are distributed among 100 tenants, each using a different authorized context.

The per-prefix access frequency may fall to one access per hour.

This is why cache locality must be evaluated at the relevant prefix and isolation scope.

### **19.2 Poisson arrival approximation**

For an idealized workload whose requests for a particular prefix follow a Poisson arrival process with rate \\(\lambda\\), the probability of an interarrival gap no greater than \\(T\\) is:

\\[ P(\Delta t\le T)=1-e^{-\lambda T} \\]

Under simplified sliding-expiration assumptions:

\\[ h(T)\approx1-e^{-\lambda T} \\]

The expected relative prefix cost becomes:

\\[ c(T)=we^{-\lambda T} +r(1-e^{-\lambda T}) \\]

This model assumes:

- A single stable eligible prefix.
- Independent exponential interarrival times.
- Immediate cache availability.
- No model or scope changes.
- No invalidation beyond expiration.
- Successful reads refreshing the lifetime.

Real agent fleets often violate several of these assumptions.

### **19.3 Example — One request every ten minutes on average**

Let:

\\[ \lambda=0.1\text{ requests/minute} \\]

For five-minute retention:

\\[ h_5=1-e^{-0.5}\approx39.35\\% \\]

For one-hour retention:

\\[ h\_{60}=1-e^{-6}\approx99.75\\% \\]

Using the illustrative rates:

\\[ c_5\approx0.7975 \\]

\\[ c\_{60}\approx0.1047 \\]

In this idealized scenario, the longer retention period is considerably more economical, despite its larger write premium.

### **19.4 Interactive TTL selection simulator**

Idealized Poisson arrivals for one stable prefix

Mean interval between requests

**10 minutes**



Stable prefix size

**40,000 tokens**



| Strategy     | Hit probability | Cost/access |
| ------------ | --------------- | ----------- |
| No caching   | —               | $0.1200     |
| 5-minute TTL | 39.3%           | $0.0957     |
| 1-hour TTL   | 99.8%           | $0.0126     |

No cache

5 minutes

1 hour

Lowest expected prefix charge under this model

## **1-hour TTL**

89.5% modeled saving versus ordinary input.

### **19.5 When mathematical arrival models are insufficient**

Agent workflows frequently exhibit bursty or correlated execution.

For example:

- A CI incident triggers 50 coding agents simultaneously.
- A compliance team works during business hours.
- Human approval creates pauses of unpredictable length.
- A software deployment changes the prefix for all workers.
- Several workers access identical context before its first cache write is available.

Instead of relying only on an average arrival rate, collect the empirical distribution of time between accesses to each relevant prefix cohort.

Then replay the access sequence under alternative TTL configurations.

This is a more reliable engineering method than selecting a TTL based on fleet-wide request averages.

## **20. Cache economics across complete agent workflows**

Return to our six-invocation banking investigation from Section 2.

Assume:

- Stable prefix: 40,000 tokens per invocation.
- Aggregate dynamic input: 31,000 tokens.
- Aggregate output: 6,000 tokens.
- One five-minute cache write.
- Five successful cache reads.
- Identical output volume in both strategies.

### **20.1 Without caching**

Stable-prefix expenditure:

\\[ 240{,}000(3)/10^6=\\$0.72 \\]

Dynamic input expenditure:

\\[ 31{,}000(3)/10^6=\\$0.093 \\]

Output expenditure:

\\[ 6{,}000(15)/10^6=\\$0.09 \\]

Total:

\\[ C\_{\text{ordinary}}=\\$0.903 \\]

### **20.2 With caching**

Initial cache write:

\\[ 40{,}000(3.75)/10^6=\\$0.15 \\]

Subsequent cache reads:

\\[ 200{,}000(0.30)/10^6=\\$0.06 \\]

Dynamic and output costs remain $0.183.

Total:

\\[ C\_{\text{cached}}=\\$0.393 \\]

### **20.3 Monthly fleet impact**

| Cost component                | Without caching | With caching |
| ----------------------------- | --------------- | ------------ |
| Stable-prefix cost/workflow   | $0.720          | $0.210       |
| Dynamic input/workflow        | $0.093          | $0.093       |
| Output/workflow               | $0.090          | $0.090       |
| Total/workflow                | $0.903          | $0.393       |
| Monthly workflows             | 100,000         | 100,000      |
| **Monthly model expenditure** | **$90,300**     | **$39,300**  |

Illustrative monthly model expenditure

Without caching

**$90,300**



With caching

**$39,300**



Stable prefix

Dynamic input

Output

Monthly saving

# **$51,000**

Modeled reduction

# **56.5%**

This example assumes no cross-workflow reuse, no additional cache writes, and no change to quality or output length.

If identical eligible prefixes can also be reused across workflows, savings may increase. If cache misses occur within individual workflows, savings may decrease.

### **20.4 Budget forecasting implications**

In Lesson 6.1, we modeled expenditure using workload volume and average per-task cost.

Cache behavior adds several important forecasting dimensions.

| Forecast variable         | Effect                                    |
| ------------------------- | ----------------------------------------- |
| Prefix size               | Magnitude of potential savings            |
| Write frequency           | Frequency of premium-priced processing    |
| Cache-read coverage       | Reusable share of submitted context       |
| Workload arrival patterns | Likelihood of entries remaining available |
| Model routing             | Distribution across model-specific caches |
| Policy and tool releases  | Frequency of prefix changes               |
| Agent concurrency         | Potential simultaneous cold requests      |

A mature FinOps forecast should incorporate a cache-miss stress scenario.

Do not assume that yesterday's cache-read ratio will automatically hold after a model migration or prompt release.

## **21. Cache-aware model routing and cascades**

Lesson 6.2 established the need to select an eligible model based on quality, cost, risk and latency.

Prompt caching introduces another economic variable: cache locality.

### **21.1 Warm versus cold execution**

Suppose two hypothetical approved models have the following rates:

| Price component            | Model A | Model B |
| -------------------------- | ------- | ------- |
| Ordinary input per million | $1      | $3      |
| Cache read multiplier      | 0.10    | 0.10    |
| Output per million         | $5      | $15     |

Consider a request with 40,000 stable input tokens, 2,000 dynamic input tokens and 500 output tokens.

Assume Model A is cold and executes without caching. Model B has a fully reusable stable prefix.

| Component     | Model A, cold | Model B, warm |
| ------------- | ------------- | ------------- |
| Stable input  | $0.0400       | $0.0120       |
| Dynamic input | $0.0020       | $0.0060       |
| Output        | $0.0025       | $0.0075       |
| **Total**     | **$0.0445**   | **$0.0255**   |

Despite having higher ordinary rates, Model B is cheaper for this particular hypothetical request because it can reuse a large prefix.

### **21.2 The cache-locality trap**

Do not change model selection solely to obtain a cache hit.

The warm model may be:

- Unauthorized for the tenant.
- Incompatible with required capabilities.
- Less appropriate for the task.
- Outside the accepted latency envelope.
- Insufficiently validated for a regulated workload.

The correct ordering remains:

\#chatgpt-mermaid-\_r_3q3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3q3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3q3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3q3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3q3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3q3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3q3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3q3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3q3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3q3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3q3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3q3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3q3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3q3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3q3\_ p{margin:0;}#chatgpt-mermaid-\_r_3q3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3q3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3q3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3q3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3q3\_ .label text,#chatgpt-mermaid-\_r_3q3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3q3\_ .node rect,#chatgpt-mermaid-\_r_3q3\_ .node circle,#chatgpt-mermaid-\_r_3q3\_ .node ellipse,#chatgpt-mermaid-\_r_3q3\_ .node polygon,#chatgpt-mermaid-\_r_3q3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3q3\_ .rough-node .label text,#chatgpt-mermaid-\_r_3q3\_ .node .label text,#chatgpt-mermaid-\_r_3q3\_ .image-shape .label,#chatgpt-mermaid-\_r_3q3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3q3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3q3\_ .rough-node .label,#chatgpt-mermaid-\_r_3q3\_ .node .label,#chatgpt-mermaid-\_r_3q3\_ .image-shape .label,#chatgpt-mermaid-\_r_3q3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3q3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3q3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3q3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3q3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3q3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3q3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3q3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3q3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3q3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3q3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3q3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3q3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3q3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3q3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3q3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3q3\_ .icon-shape,#chatgpt-mermaid-\_r_3q3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3q3\_ .icon-shape p,#chatgpt-mermaid-\_r_3q3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3q3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3q3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3q3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3q3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3q3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3q3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3q3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3q3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3q3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3q3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3q3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3q3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3q3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3q3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3q3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3q3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3q3\_ .node rect,#chatgpt-mermaid-\_r_3q3\_ .node circle,#chatgpt-mermaid-\_r_3q3\_ .node ellipse,#chatgpt-mermaid-\_r_3q3\_ .node polygon,#chatgpt-mermaid-\_r_3q3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3q3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3q3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3q3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3q3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3q3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Task requirementsMandatory eligibilityconstraintsValidated candidate modelsEstimate complete executioncostInclude predicted cachelocalityCheck quality and latencyconstraintsReserve conservative budgetDispatch selected model

Cache locality is an optimization within the permissible execution space.

It does not expand that execution space.

### **21.3 Cache behavior during cascading**

When a Haiku-stage request escalates to Sonnet, the application should not assume that the cache created for Haiku is reusable by Sonnet.

Model-specific cache boundaries mean that escalation can introduce a new cold prefix cost.

A realistic cascade forecast therefore needs:

\\[ E[C\_{\text{cascade}}] = E[C_1\mid H_1] +eE[C_2\mid H_2,\text{escalation}] \\]

Here, \\(H_1\\) and \\(H_2\\) represent the respective cache states or their predicted distributions.

The second-stage request may also include first-stage evidence, failure diagnostics or additional context. Its input length can differ from direct execution.

### **21.4 Session affinity**

A cache-aware router may prefer to preserve the selected model and stable prompt profile throughout a conversation, provided the task remains eligible.

This reduces unnecessary model changes.

However, session affinity is not an obligation to continue using an unsuitable model during a legitimate recovery or quality escalation.

## **22. Prompt caching and asynchronous batch economics**

Prompt caching and batch processing optimize different aspects of inference expenditure.

Batch processing changes the applicable execution and pricing mode. Prompt caching reduces repeated prefix processing.

When the selected provider and model support both mechanisms together, the combined economic effect can be substantial.

### **22.1 Illustrative combined calculation**

Suppose an offline workload processes 100,000 requests.

Each includes:

- 20,000 stable prefix tokens.
- 1,000 ordinary dynamic input tokens.
- 500 output tokens.

Assume:

- Ordinary rates of $3 input and $15 output per million.
- Five-minute cache-write rate of $3.75 per million.
- Cache-read rate of $0.30 per million.
- Ninety percent of requests read the entire stable prefix.
- Ten percent write the prefix.
- A hypothetical 50% batch discount applied to all modeled model-token categories.

The last assumption must be verified against the actual combined pricing policy before deployment.

| Component     | Standard, no cache | Standard, cache-aware |
| ------------- | ------------------ | --------------------- |
| Stable input  | $6,000             | $1,290                |
| Dynamic input | $300               | $300                  |
| Output        | $750               | $750                  |
| **Total**     | **$7,050**         | **$2,340**            |

Applying the assumed batch pricing:

| Strategy             | Modeled expenditure |
| -------------------- | ------------------- |
| Standard, no caching | $7,050              |
| Batch, no caching    | $3,525              |
| Standard, caching    | $2,340              |
| Batch, caching       | $1,170              |

### **Combined optimization economics**

Standard

**$7,050**



Batch

**$3,525**



Cache-aware

**$2,340**



Batch + cache

**$1,170**



Combined modeled reduction relative to standard execution

# **83.4%**

Synthetic scenario. Actual batch scheduling, cache hit rates, supported features and billing rules may produce substantially different results.

### **22.2 Why batch cache-hit rates are difficult to predict**

Asynchronous execution introduces scheduling uncertainty.

Requests sharing a prefix might not be processed close enough together to achieve the expected reuse.

The order in which the application submits requests is not necessarily the order in which the provider processes them.

Grouping batch requests by identical authorized prefix may be a useful input preparation strategy, but it is not a guarantee that the provider will execute them consecutively or achieve a particular cache-hit rate.

Use actual batch usage data to measure the outcome.

# **Part IV — Production Cache Architecture**

## **23. Designing a cache-aware context assembly pipeline**

In earlier lessons, we separated model reasoning, runtime control and enterprise integration.

We need a similar separation for prompt caching.

A cache-aware application should not allow arbitrary components to concatenate instructions and documents into an uncontrolled system prompt.

Instead, introduce a context assembly pipeline.

\#chatgpt-mermaid-\_r_3qs\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3qs\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qs\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3qs\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3qs\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qs\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3qs\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3qs\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3qs\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3qs\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3qs\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3qs\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qs\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qs\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3qs\_ p{margin:0;}#chatgpt-mermaid-\_r_3qs\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qs\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qs\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qs\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3qs\_ .label text,#chatgpt-mermaid-\_r_3qs\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qs\_ .node rect,#chatgpt-mermaid-\_r_3qs\_ .node circle,#chatgpt-mermaid-\_r_3qs\_ .node ellipse,#chatgpt-mermaid-\_r_3qs\_ .node polygon,#chatgpt-mermaid-\_r_3qs\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3qs\_ .rough-node .label text,#chatgpt-mermaid-\_r_3qs\_ .node .label text,#chatgpt-mermaid-\_r_3qs\_ .image-shape .label,#chatgpt-mermaid-\_r_3qs\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3qs\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3qs\_ .rough-node .label,#chatgpt-mermaid-\_r_3qs\_ .node .label,#chatgpt-mermaid-\_r_3qs\_ .image-shape .label,#chatgpt-mermaid-\_r_3qs\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3qs\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3qs\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qs\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qs\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3qs\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3qs\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3qs\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3qs\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3qs\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3qs\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3qs\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qs\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qs\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3qs\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3qs\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3qs\_ .icon-shape,#chatgpt-mermaid-\_r_3qs\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3qs\_ .icon-shape p,#chatgpt-mermaid-\_r_3qs\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3qs\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3qs\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3qs\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3qs\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3qs\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3qs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3qs\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3qs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3qs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qs\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3qs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3qs\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3qs\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3qs\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3qs\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3qs\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3qs\_ .node rect,#chatgpt-mermaid-\_r_3qs\_ .node circle,#chatgpt-mermaid-\_r_3qs\_ .node ellipse,#chatgpt-mermaid-\_r_3qs\_ .node polygon,#chatgpt-mermaid-\_r_3qs\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3qs\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3qs\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3qs\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3qs\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3qs\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authenticated executioncontextContext assembly controllerVersioned instructionregistryAuthorized tool registryAuthorized knowledgeretrievalConversation historyCurrent business stateClassify context segmentsSelect cache strategyProvider-specific promptbuilderConservative costreservationClaude APIUsage and diagnosticcollectorCost settlement andtelemetry

### **23.1 Responsibility allocation**

| Component                   | Responsibility                                         |
| --------------------------- | ------------------------------------------------------ |
| Authentication layer        | Establish trusted principal and tenant identity        |
| Authorization layer         | Determine permitted resources and tools                |
| Instruction registry        | Supply approved and versioned operating instructions   |
| Tool registry               | Supply stable model-facing integration contracts       |
| Knowledge retrieval         | Retrieve current authorized evidence                   |
| Context assembly controller | Combine context according to deterministic rules       |
| Cache policy                | Select eligible caching configuration and boundaries   |
| Provider adapter            | Translate policy into provider-specific request fields |
| Execution controller        | Enforce deadlines and cost budgets                     |
| Diagnostic collector        | Record observable cache behavior                       |
| Evaluation infrastructure   | Verify that optimization preserves required behavior   |

These are logical architectural boundaries, not a requirement to implement ten separate services.

A lightweight agent harness can implement most of them using cohesive modules and typed interfaces.

### **23.2 Why the model should not control cache boundaries**

Consider a model that proposes:

```
{
  "cache_policy": {
    "tenant_scope": "global",
    "include_confidential_documents": true,
    "ttl": "1h"
  }
}
```

This is an untrusted model-generated proposal.

It cannot independently establish that confidential documents are eligible for caching, that cross-tenant reuse is permitted, or that one-hour retention complies with organizational policy.

Cache configuration is part of the application runtime's resource and data-handling policy.

**The model generates task output. The runtime determines how authorized context is prepared and processed.**

This follows the same trusted execution boundary established in Lesson 2.1.

## **24. Context classification and stability boundaries**

A professional prompt builder needs a more expressive classification system than simply `static` and `dynamic`.

A context segment may be stable but sensitive. It may be publicly available but frequently updated. It may be reusable within a single execution but inappropriate for reuse across executions.

### **24.1 Recommended context metadata**

```
from dataclasses import dataclassfrom enum import Enumclass Stability(Enum):    RELEASE = "release"    SESSION = "session"    TURN = "turn"    LIVE = "live"class DataScope(Enum):    ORGANIZATION = "organization"    TENANT = "tenant"    SESSION = "session"@dataclass(frozen=True)class ContextSegment:    segment_id: str    version: str    content: str    stability: Stability    scope: DataScope    cache_eligible: bool    owner_scope_id: str
```

This is an instructional application contract, not an Anthropic API schema.

### **24.2 Classification examples**

| Context                       | Stability                | Scope                  | Potential cache strategy     |
| ----------------------------- | ------------------------ | ---------------------- | ---------------------------- |
| Global operating instructions | Release                  | Organization           | Stable breakpoint            |
| Approved tool definitions     | Release                  | Tenant or organization | Stable breakpoint            |
| Banking policy snapshot       | Release                  | Tenant or organization | Versioned breakpoint         |
| Investigation conversation    | Session                  | Session                | Growing prefix               |
| Current employee question     | Turn                     | Session                | Dynamic suffix               |
| Live refund status            | Live                     | Tenant or session      | Refresh when required        |
| Approval decision             | Live                     | Session                | Validate at execution time   |
| Access token or credential    | Sensitive runtime secret | Restricted             | Do not include in the prompt |

The cache eligibility field does not replace provider capabilities, security controls or authorization.

It expresses the application's policy regarding whether a segment may participate in a cached prefix.

### **24.3 Prefix caching creates an ordering constraint**

Suppose the application has the following context segments:

```
A: Cache-eligible enterprise instructions
B: Non-cache-eligible confidential content
C: Cache-eligible product reference
```

Because caching applies cumulatively, a breakpoint after C would also include B.

The application cannot independently mark C as cacheable while excluding B from the preceding prefix.

The context builder must therefore stop the cached prefix before B, reorder segments where semantically appropriate, or disable caching for that request.

Do not reorder trusted instructions and untrusted content in ways that alter instruction authority merely to improve cacheability.

### **24.4 Cache eligibility and freshness are independent**

A policy document can be suitable for prompt caching while still requiring a fresh authoritative version check before each new workflow.

An employee's entitlement can remain unchanged for several hours while still requiring independent authorization at the time of a consequential operation.

Provider cache retention does not establish the validity period of a business policy.

## **25. Deterministic prompt construction**

A recurring cause of poor cache behavior is non-deterministic serialization.

Consider a Python application that constructs a system prompt using values from several asynchronous services.

### **25.1 Cache-unfriendly implementation**

```
import jsonimport uuidfrom datetime import datetime, timezonedef build_system_prompt(policy, tools):    return (        "Enterprise instructions\n"        + f"Request ID: {uuid.uuid4()}\n"        + f"Current time: "        + datetime.now(timezone.utc).isoformat()        + "\n"        + json.dumps(policy)        + "\n"        + json.dumps(tools)    )
```

The first dynamic fields change on each invocation.

Even if the policy and tools remain identical, the stable prefix may no longer match.

There are additional problems:

- The prompt includes a trace identifier that the model may not need.
- The tool descriptions are duplicated into a system string.
- The current time is regenerated during every invocation.
- The serialized structures may depend on insertion order.
- There is no explicit cache boundary.
- There is no versioned assembly contract.

### **25.2 Improved implementation**

```
import jsondef canonical_json(value):    return json.dumps(        value,        sort_keys=True,        separators=(",", ":"),        ensure_ascii=False,        allow_nan=False,    )def stable_policy_block(policy):    return {        "type": "text",        "text": canonical_json(policy),    }def build_system_prompt(instructions, policy):    return [        {            "type": "text",            "text": instructions,        },        {            **stable_policy_block(policy),            "cache_control": {                "type": "ephemeral",                "ttl": "5m",            },        },    ]
```

This separates stable context from dynamic task attributes.

### **25.3 Deterministic serialization does not mean sorting everything**

Sorting JSON object keys is useful for a controlled serialization convention.

Sorting arrays is a different operation.

Array order can carry semantic meaning, including:

- Priority order.
- Conversation chronology.
- Evidence ranking.
- Tool discovery order.
- Workflow execution order.

Do not sort arrays unless the application contract explicitly permits it.

Similarly, normalizing whitespace in source code, legal policy text or structured documents can alter meaning.

A professional prompt builder should distinguish permitted canonicalization from transformations that change content.

### **25.4 Preserve structured provider messages**

When reusing previous assistant turns, avoid converting provider message blocks into simplified strings.

For example, a tool-use message may contain:

```
[
  {
    "type": "text",
    "text": "I will inspect the refund record."
  },
  {
    "type": "tool_use",
    "id": "toolu_example",
    "name": "get_refund_status",
    "input": {
      "refund_id": "R-101"
    }
  }
]
```

Rebuilding this message using only the text would lose the tool-use content and alter the execution protocol.

The application should preserve structured assistant content according to the provider's message contract.

### **25.5 Version pinning**

A production execution should record the version of each stable context component.

```
context_profile:
  profile_id: banking-refund-assistant

  instructions_version: "3.4.0"
  tool_catalog_version: "2.1.0"
  policy_snapshot_version: "2026-11-29.1"
  prompt_builder_version: "1.2.0"

  cache_policy:
    strategy: explicit
    stable_prefix_ttl: 1h
    conversation_ttl: 5m
```

This configuration can support reproducibility and troubleshooting.

Version pinning does not mean an execution may continue using revoked permissions or a policy known to be invalid. Define when changes require rebuilding context or terminating a running workflow.

## **26. Tool catalog caching and the selective discovery trade-off**

Lesson 1.6 introduced cache-safe instructions and large tool catalogs. Lesson 2.1 then established model-facing tool contracts, versioning and independent runtime authorization.

Tool definitions are especially important for prompt caching because they precede the system and message portions of the prompt.

### **26.1 The large tool catalog problem**

Suppose an enterprise provides 100 model-facing tools.

Each definition contains approximately 250 tokens.

The entire tool catalog contributes roughly 25,000 input tokens.

The agent may only use three of those tools during a particular investigation.

Two reasonable optimization strategies are available.

| Strategy            | Approach                                                     |
| ------------------- | ------------------------------------------------------------ |
| Stable full catalog | Include the complete authorized catalog and cache its prefix |
| Selective discovery | Include or discover only relevant capabilities               |

The first strategy increases reusable context. The second reduces the amount of context submitted.

Neither is universally superior.

### **26.2 Comparing the economics**

Assume 10 consecutive model invocations and the following simplified tool-context costs.

| Variable                    | Stable catalog | Dynamic catalog |
| --------------------------- | -------------- | --------------- |
| Tool tokens per invocation  | 25,000         | 3,000           |
| Initial write multiplier    | 1.25           | None            |
| Later cache-read multiplier | 0.10           | None            |
| Number of invocations       | 10             | 10              |

For the stable full catalog:

\\[ 25{,}000(1.25+9(0.1))=53{,}750 \\]

For the uncached smaller catalog:

\\[ 3{,}000(10)=30{,}000 \\]

These are equivalent ordinary-input token charge units.

In this scenario, the smaller catalog remains cheaper in isolation.

Now increase the invocation count to 100.

Stable catalog:

\\[ 25{,}000(1.25+99(0.1))=278{,}750 \\]

Dynamic catalog:

\\[ 3{,}000(100)=300{,}000 \\]

The fully cached catalog becomes slightly cheaper in this simplified comparison.

### **26.3 Why the comparison is incomplete**

The dynamic catalog may also invalidate downstream system or message prefixes whenever its content changes.

Conversely, the larger stable catalog consumes more context-window capacity and may influence tool-selection quality.

A realistic comparison must include:

| Factor                     | Why it matters                                           |
| -------------------------- | -------------------------------------------------------- |
| Downstream cache loss      | Changing early tools can invalidate much larger prefixes |
| Context-window consumption | Cached tokens still occupy logical context               |
| Tool-selection accuracy    | Large catalogs may introduce irrelevant alternatives     |
| Authorization              | Only legitimate capabilities should be exposed           |
| Discovery overhead         | Searching for tools can introduce additional work        |
| Version stability          | Tool modifications can cause fleet-wide cold starts      |

### **26.4 Recommended hybrid strategy**

A useful enterprise design provides a stable set of commonly required tools, combined with controlled selective discovery for specialized capabilities.

The model-facing catalog should be versioned and deterministic.

If the application must add or remove tools during execution, treat the resulting cache change as an explicit architectural event rather than an unexplained regression.

### **26.5 The security boundary**

Never include unauthorized tools merely to preserve an otherwise reusable catalog.

If the user's permissions change, the runtime must enforce the current authorization state.

Cache efficiency cannot justify exposing additional capabilities.

## **27. Multi-turn conversations and agent execution loops**

Prompt caching can be particularly effective when messages are appended rather than rewritten.

### **27.1 Append-only conversation pattern**

```
history = [    {        "role": "user",        "content": "Investigate refund R-101.",    }]while should_continue(history):    response = client.messages.create(        model=model_id,        max_tokens=1024,        cache_control={"type": "ephemeral"},        system=STABLE_SYSTEM,        tools=AUTHORIZED_TOOLS,        messages=history,    )    history.append({        "role": "assistant",        "content": response.content,    })    if response.stop_reason == "end_turn":        break    if response.stop_reason != "tool_use":        handle_other_stop_reason(response)        break    tool_results = execute_authorized_tools(        response.content    )    history.append({        "role": "user",        "content": tool_results,
```

This is an integration pattern rather than a complete execution loop. The functions controlling continuation, authorization, budgets, deadlines, cancellation and stop reasons must be implemented independently.

### **27.2 Illustrative cache progression**

| Invocation | Shared stable context | Previous history | Newly appended input |
| ---------- | --------------------- | ---------------- | -------------------- |
| 1          | 20,000                | 0                | 1,000                |
| 2          | 20,000                | 1,000            | 2,000                |
| 3          | 20,000                | 3,000            | 3,000                |
| 4          | 20,000                | 6,000            | 4,000                |

An idealized incremental cache could produce the following usage accounting.

| Invocation | Cache read | Cache creation | Ordinary input |
| ---------- | ---------- | -------------- | -------------- |
| 1          | 0          | 21,000         | 0              |
| 2          | 21,000     | 2,000          | 0              |
| 3          | 23,000     | 3,000          | 0              |
| 4          | 26,000     | 4,000          | 0              |
| **Total**  | **70,000** | **30,000**     | **0**          |

This assumes automatic caching of the growing prompt, no expiry, no prefix changes, and eligible previous entries.

It is a synthetic illustration, not an actual Claude response trace.

### **Incremental conversation caching**

**Invocation 1**

21k input tokens

0k read · 21k newly written

**Invocation 2**

23k input tokens

21k read · 2k newly written

**Invocation 3**

26k input tokens

23k read · 3k newly written

**Invocation 4**

30k input tokens

26k read · 4k newly written

Reused prefix

New cached content

### **27.3 Append-only does not mean indefinitely growing**

An agent still requires context management.

The conversation may eventually exceed:

- The model's context capacity.
- A configured token budget.
- The acceptable latency envelope.
- An application-level memory retention policy.

Prompt caching makes repeated context cheaper, but it does not make unlimited context free or desirable.

We must therefore combine caching with context editing, compaction and durable memory.

## **28. Context compaction versus cache preservation**

An important production trade-off arises when an agent has accumulated a long conversation.

Compaction can reduce the number of tokens submitted. However, replacing earlier messages with a summary changes the prefix and may require creating new cache entries.

### **28.1 Example — Long-running engineering agent**

Suppose an agent has accumulated:

| Context                       | Tokens  |
| ----------------------------- | ------- |
| Stable instructions and tools | 20,000  |
| Existing conversation history | 100,000 |
| Current request               | 2,000   |
| Total input                   | 122,000 |

The runtime expects another ten invocations.

A compaction mechanism could replace the 100,000-token history with a 10,000-token summary.

There are two possible strategies.

### **28.2 Strategy A — Preserve the warm conversation**

Assume the stable instructions and full conversation remain cached, and ignore further context growth for this simplified comparison.

Each request has:

- 120,000 cache-read tokens.
- 2,000 ordinary input tokens.

Input cost:

\\[ 120{,}000(0.30)/10^6 + 2{,}000(3)/10^6 =\\$0.042 \\]

Ten future calls cost $0.42.

### **28.3 Strategy B — Compact while preserving the earlier anchor**

Assume:

- The 20,000-token stable prefix remains reusable.
- The new 10,000-token summary requires a five-minute cache write.
- The compaction process itself costs $0.10.
- Nine subsequent requests read the resulting 30,000-token prefix.
- Each call retains 2,000 ordinary input tokens.

Initial compacted request:

\\[ 0.006+0.0375+0.006=\\$0.0495 \\]

Subsequent request:

\\[ 30{,}000(0.30)/10^6+0.006 =\\$0.015 \\]

Total including compaction:

\\[ 0.10+0.0495+9(0.015) =\\$0.2845 \\]

Compaction is cheaper across the ten future calls under these assumptions.

### **28.4 Financial break-even horizon**

Let \\(n\\) be the number of future model calls.

Without compaction:

\\[ C_A(n)=0.042n \\]

With compaction:

\\[ C_B(n)=0.1495+0.015(n-1) \\]

Compaction becomes financially beneficial when:

\\[ 0.042n>0.1345+0.015n \\]

\\[ n>4.9815 \\]

At least five future calls are required under the illustrative model.

### **Compaction decision simulator**

Remaining model invocations

**10**



One-time compaction cost in USD

Preserve existing history

**$0.4200**



Compact history

**$0.2845**



Lower modeled input expenditure

## **Compact history**

Assumes the stable anchor survives, context size remains fixed, all subsequent reads succeed, and output charges are identical and excluded.

### **28.5 Quality constraints override financial break-even**

Compaction can lose important information:

- Unresolved business obligations.
- Relevant evidence and citations.
- Previous tool execution state.
- Approval dependencies.
- Negative constraints.
- Earlier architectural decisions.

Therefore, evaluate a compaction policy on outcome quality, not merely financial savings.

Durable state should preserve authoritative workflow information outside the model-generated summary.

For example, a summary that says a refund was approved must not substitute for the authoritative approval record.

### **28.6 Operational decision rule**

Compact when required by context limits or when expected future savings justify the transformation, provided critical state and required evaluation performance are preserved.

Do not delay necessary compaction merely to protect an existing cache.

## **29. Parallel workers, cache warming and fleet coordination**

Agent fleets frequently execute multiple requests concurrently.

The provider's cache availability lifecycle creates a practical coordination problem.

### **29.1 The cold-start amplification problem**

Suppose 50 coding agents begin processing related tasks using the same 40,000-token stable prefix.

If every request is dispatched before the first cache entry becomes available, multiple requests may incur premium-priced cache creation.

Anthropic documents that a new entry becomes usable after the response begins. Consequently, immediate concurrent fan-out does not guarantee reuse of a newly created prefix.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Consider two extreme illustrative cases.

| Scenario                                       | Writes | Reads |
| ---------------------------------------------- | ------ | ----- |
| All workers encounter cold prefix              | 50     | 0     |
| One initial write followed by successful reuse | 1      | 49    |

Using the illustrative rate card:

Cold case:

\\[ 50(40{,}000)(3.75)/10^6=\\$7.50 \\]

Warm case:

\\[ 0.15+49(0.012)=\\$0.738 \\]

The difference is $6.762 for one group of 50 requests.

### **29.2 Coordinated fan-out architecture**

Remaining workersClaude APIInitial workerSupervisorRemaining workersClaude APIInitial workerSupervisor#chatgpt-mermaid-\_r_3to\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3to\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3to\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3to\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3to\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3to\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3to\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3to\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3to\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3to\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3to\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3to\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3to\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3to\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3to\_ p{margin:0;}#chatgpt-mermaid-\_r_3to\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_3to\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3to\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3to\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3to\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3to\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_3to\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3to\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3to\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3to\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3to\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3to\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3to\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3to\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_3to\_ .labelText,#chatgpt-mermaid-\_r_3to\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3to\_ .loopText,#chatgpt-mermaid-\_r_3to\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3to\_ .sectionTitle,#chatgpt-mermaid-\_r_3to\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3to\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_3to\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3to\_ .noteText,#chatgpt-mermaid-\_r_3to\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_3to\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3to\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3to\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3to\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_3to\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_3to\_ .actor-man circle,#chatgpt-mermaid-\_r_3to\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_3to\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3to\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3to\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3to\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3to\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3to\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3to\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3to\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3to\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Start authorized initial taskRequest with stable-prefix breakpointResponse startsInitial request has started respondingRelease bounded parallel fan-outRequests with matching eligible prefixGenerate independent outputsWorker results and actual usage

This approach uses an existing legitimate task as the initial request.

It does not require a separate artificial warming request in every case.

### **29.3 Single-flight coordination**

A single-flight pattern prevents multiple application operations from independently initiating the same expensive setup action.

A cache-aware fleet may use an approximate coordination key containing:

```
provider
workspace
model version
authorized context scope
prefix fingerprint
cache policy version
```

Workers sharing that key may coordinate their initial dispatches.

However, the coordination service should not interpret its local readiness flag as proof that the provider cache exists.

A suitable readiness state is:

```
FIRST_RESPONSE_STARTED
```

Rather than:

```
CACHE_HIT_GUARANTEED
```

### **29.4 Availability and latency trade-offs**

Waiting for an initial worker can improve expected reuse but delay the remaining workers.

| Approach                   | Advantage                              | Drawback                                    |
| -------------------------- | -------------------------------------- | ------------------------------------------- |
| Immediate fan-out          | Lowest coordination delay              | Potential repeated cold writes              |
| Coordinated fan-out        | Better potential reuse                 | Workers wait for initial response           |
| Dedicated warm-up          | Can prepare before anticipated traffic | Additional paid request and uncertain reuse |
| Bounded staggered dispatch | Limits initial concurrency             | Additional scheduling complexity            |

Use bounded coordination timeouts. If the initial request fails or becomes slow, release or cancel other workers according to the overall run's deadline, availability and budget policy.

### **29.5 When warm-up becomes an anti-pattern**

An application should not continuously send unnecessary paid requests simply to keep every possible prefix active.

Warm-up is itself a billable operation and consumes provider capacity.

If the probability of future reuse is low, proactive warm-up may cost more than the cold-start expenditure it attempts to prevent.

Measure the incremental benefit of warm-up using real workload traces.

# **Part V — Cache Diagnostics and Observability**

## **30. Understanding Claude cache usage accounting**

A production cache strategy is incomplete unless the application can determine whether the intended reuse actually occurred.

Claude exposes cache-related token usage through the response's `usage` object.

### **30.1 Example usage response**

The following is a synthetic example of a partially cached invocation.

```
{
  "usage": {
    "input_tokens": 2000,
    "cache_creation_input_tokens": 10000,
    "cache_read_input_tokens": 30000,
    "cache_creation": {
      "ephemeral_5m_input_tokens": 10000,
      "ephemeral_1h_input_tokens": 0
    },
    "output_tokens": 1000
  }
}
```

### **30.2 Correct interpretation**

| Field                         | Meaning                                                        |
| ----------------------------- | -------------------------------------------------------------- |
| `input_tokens`                | Ordinary input not attributed to the reported cache categories |
| `cache_creation_input_tokens` | Aggregate input attributed to cache creation                   |
| `cache_read_input_tokens`     | Input attributed to cache reuse                                |
| `ephemeral_5m_input_tokens`   | Creation usage associated with the shorter TTL                 |
| `ephemeral_1h_input_tokens`   | Creation usage associated with the longer TTL                  |
| `output_tokens`               | Reported generated output usage                                |

Calculate total input using the three top-level input categories:

```
total_input = (    usage.input_tokens    + usage.cache_creation_input_tokens    + usage.cache_read_input_tokens)
```

Do not add the duration-specific creation breakdown again.

The creation breakdown provides additional classification of the aggregate cache creation quantity, rather than additional independent tokens.

### **30.3 A common accounting defect**

Consider this incorrect implementation:

```
total_input = (    usage.input_tokens    + usage.cache_creation_input_tokens    + usage.cache_read_input_tokens    + usage.cache_creation.ephemeral_5m_input_tokens    + usage.cache_creation.ephemeral_1h_input_tokens)
```

This can double-count cache creation tokens.

Using our synthetic example, it would report 52,000 input tokens instead of 42,000.

That error can propagate into:

- Fleet expenditure forecasts.
- Tenant chargeback reports.
- Token throughput dashboards.
- Context-length analysis.
- Optimization experiments.

### **30.4 Streaming usage accounting**

Streaming introduces another accounting concern.

Cache-related input usage can be available when the response begins. Output usage may be updated as generation progresses.

A runtime must understand the semantics of the provider's streaming usage events.

Do not blindly sum every usage snapshot received from the stream. Some counters represent cumulative values rather than independent increments.

A suitable design collects the provider-reported input categories once and reconciles output usage using the final message or applicable final cumulative usage event.

Usage collectorClaude APIRuntimeUsage collectorClaude APIRuntime#chatgpt-mermaid-\_r_3ut\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ut\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ut\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ut\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3ut\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3ut\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ut\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ut\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ut\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ut\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ut\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ut\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ut\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ut\_ p{margin:0;}#chatgpt-mermaid-\_r_3ut\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_3ut\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3ut\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3ut\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_3ut\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3ut\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3ut\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3ut\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3ut\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3ut\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_3ut\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3ut\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_3ut\_ .labelText,#chatgpt-mermaid-\_r_3ut\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3ut\_ .loopText,#chatgpt-mermaid-\_r_3ut\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3ut\_ .sectionTitle,#chatgpt-mermaid-\_r_3ut\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_3ut\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_3ut\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3ut\_ .noteText,#chatgpt-mermaid-\_r_3ut\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_3ut\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3ut\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3ut\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_3ut\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_3ut\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_3ut\_ .actor-man circle,#chatgpt-mermaid-\_r_3ut\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_3ut\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3ut\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ut\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ut\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Streaming Messages requestMessage startRecord reported input categoriesContent eventsUsage updatesUpdate cumulative usageMessage stopFinalize attempt accounting

If the stream terminates unexpectedly, retain the distinction between known usage, estimated usage and unknown charges.

This connects directly to the reconciliation design in Lesson 6.1.

## **31. Cache performance metrics**

There is no single cache-hit metric that fully describes production performance.

A request-level metric can indicate that reuse occurred. A token-level metric indicates how much context was reused. A financial metric determines whether caching produced economic value.

### **31.1 Request-level cache hit rate**

Let:

- \\(N\_{\text{read}}\\) be the number of invocations reporting positive cache-read usage.
- \\(N\_{\text{eligible}}\\) be the number of invocations for which the application intended eligible caching.

Then:

\\[ H\_{\text{request}} = \frac{N\_{\text{read}}}{N\_{\text{eligible}}} \\]

A request counts as a hit even if it reads only a small fraction of its input.

This metric is useful for detecting whether caching is broadly functioning, but it does not measure the magnitude of reuse.

### **31.2 Cache-read input coverage**

A more informative workload-level metric is:

\\[ H\_{\text{coverage}} = \frac{\sum R} {\sum(I+W+R)} \\]

Where:

- \\(I\\) is ordinary input.
- \\(W\\) is cache creation.
- \\(R\\) is cache read.

This measures the fraction of all submitted input tokens attributed to cache reuse.

### **31.3 Cache reuse among cache-attributed input**

Another useful metric is:

\\[ H\_{\text{cache-attributed}} = \frac{\sum R}{\sum(R+W)} \\]

This excludes ordinary input.

It answers a different question: among input attributed to caching, what fraction was reused rather than newly written?

The denominator should be reported as undefined when there are no cache-attributed tokens.

### **31.4 Why the metrics differ**

Consider this hypothetical trace.

| Invocation | Ordinary input | Cache creation | Cache read |
| ---------- | -------------- | -------------- | ---------- |
| A          | 1,000          | 20,000         | 0          |
| B          | 1,000          | 0              | 20,000     |
| C          | 1,000          | 0              | 20,000     |
| D          | 10,000         | 0              | 1,000      |
| E          | 10,000         | 0              | 1,000      |
| **Total**  | **23,000**     | **20,000**     | **42,000** |

Assume all five invocations were intended to participate in caching.

Request-level hit rate

# **80.0%**

4 of 5 requests

Cache-read input coverage

# **49.4%**

42,000 / 85,000 input tokens

Cache-attributed reuse

# **67.7%**

42,000 / 62,000 cache-attributed tokens

Input cost saving

# **38.6%**

Using the illustrative five-minute rate card

All four values describe the same synthetic workload.

An engineer presenting only the 80% request-hit rate would conceal the fact that roughly half of all input tokens were not read from cache.

### **31.5 Financial cache effectiveness**

Define a same-usage ordinary-input baseline:

\\[ C\_{\text{baseline}} = \sum_j T\_{\text{input},j}P\_{i,j} \\]

Then:

\\[ \text{Input savings} = 1-\frac{C\_{\text{actual input}}}{C\_{\text{baseline}}} \\]

When prices are expressed per million tokens, both terms must apply the same conversion.

Use the same model, provider, service tier, price version and usage quantities in the counterfactual comparison. Do not attribute savings caused by model routing or context compaction to caching alone.

The result can be negative if cache-write premiums exceed the read savings.

### **31.6 Cache metrics for an agent fleet**

A production dashboard should include:

| Metric                          | Diagnostic purpose                    |
| ------------------------------- | ------------------------------------- |
| Requests with cache reads       | Broad reuse health                    |
| Cache-read input coverage       | Fraction of total context reused      |
| Five-minute creation volume     | Short-lived write expenditure         |
| One-hour creation volume        | Long-lived write expenditure          |
| Cache-attributed reuse ratio    | Read-versus-write efficiency          |
| Input cost savings              | Direct financial effect               |
| Cost per accepted outcome       | Business efficiency                   |
| Cold versus warm TTFT           | Latency benefit                       |
| Cache creation by release       | Detect deployment-driven invalidation |
| Cache-read coverage by model    | Detect routing or migration changes   |
| Cache misses by workload cohort | Identify isolated regressions         |

The correct dashboard is multidimensional, rather than centered on a single hit-rate percentage.

## **32. Cache-miss classification**

A cache miss is an observation. It is not a complete diagnosis.

The application should distinguish several possible causes before deciding what to change.

### **32.1 Failure categories**

| Category              | Example                                         | Appropriate response                                |
| --------------------- | ----------------------------------------------- | --------------------------------------------------- |
| Configuration         | No eligible cache-control marker                | Correct provider request configuration              |
| Eligibility           | Prefix below model threshold                    | Adjust meaningful stable context or disable caching |
| Expiration            | Long gap between matching requests              | Evaluate TTL and workload scheduling                |
| Prefix mutation       | Timestamp inserted into system content          | Correct prompt construction                         |
| Tool mutation         | Tool order or description changed               | Stabilize versioned catalog                         |
| History mutation      | Earlier message rewritten                       | Preserve valid append-only history                  |
| Model change          | Router selects another model                    | Account for expected cold execution                 |
| Scope change          | Request uses a different workspace              | Verify intended provider isolation                  |
| Lookback limitation   | Previous boundary no longer examined            | Add suitable stable anchor                          |
| Concurrent cold start | Workers dispatch before initial response starts | Consider bounded coordination                       |
| Unknown               | Insufficient evidence                           | Run a controlled diagnostic comparison              |

These categories are application-level diagnostic classifications. They are not all official API error codes.

### **32.2 Diagnostic decision tree**

\#chatgpt-mermaid-\_r_3vc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3vc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3vc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3vc\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3vc\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3vc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3vc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3vc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3vc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3vc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3vc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vc\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3vc\_ p{margin:0;}#chatgpt-mermaid-\_r_3vc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vc\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vc\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3vc\_ .label text,#chatgpt-mermaid-\_r_3vc\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vc\_ .node rect,#chatgpt-mermaid-\_r_3vc\_ .node circle,#chatgpt-mermaid-\_r_3vc\_ .node ellipse,#chatgpt-mermaid-\_r_3vc\_ .node polygon,#chatgpt-mermaid-\_r_3vc\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3vc\_ .rough-node .label text,#chatgpt-mermaid-\_r_3vc\_ .node .label text,#chatgpt-mermaid-\_r_3vc\_ .image-shape .label,#chatgpt-mermaid-\_r_3vc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3vc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3vc\_ .rough-node .label,#chatgpt-mermaid-\_r_3vc\_ .node .label,#chatgpt-mermaid-\_r_3vc\_ .image-shape .label,#chatgpt-mermaid-\_r_3vc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3vc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3vc\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vc\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vc\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3vc\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3vc\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3vc\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3vc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3vc\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3vc\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3vc\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vc\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3vc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3vc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3vc\_ .icon-shape,#chatgpt-mermaid-\_r_3vc\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3vc\_ .icon-shape p,#chatgpt-mermaid-\_r_3vc\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3vc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3vc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3vc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3vc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3vc\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3vc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3vc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3vc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3vc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3vc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3vc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3vc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3vc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3vc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3vc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3vc\_ .node rect,#chatgpt-mermaid-\_r_3vc\_ .node circle,#chatgpt-mermaid-\_r_3vc\_ .node ellipse,#chatgpt-mermaid-\_r_3vc\_ .node polygon,#chatgpt-mermaid-\_r_3vc\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3vc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3vc\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3vc\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3vc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3vc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Expected cache reuse did notoccurAny cache-read tokens?Investigate partial coverageCache creation tokenspresent?Check markers and prefixeligibilityExpected first write?Normal cold-start eventSame model and providerscope?Expected scope or modelchangePrefix changed?Locate earliest divergenceTime gap or concurrencyissue?Investigate expiry or coldfan-outCheck breakpoint placementand run controlled testYesNoNoYesYesNoNoYesYesNoYesUnknown

Do not implement the decision tree as a set of absolute conclusions based only on token counts.

For example, zero cache-read tokens combined with positive creation tokens can mean initial creation, expiration, model migration, changed prefix or another reuse failure.

### **32.3 Usage-pattern interpretation**

| Ordinary input | Creation | Read     | Interpretation                                                |
| -------------- | -------- | -------- | ------------------------------------------------------------- |
| Positive       | Zero     | Zero     | Uncached processing; investigate only if caching was expected |
| Positive       | Positive | Zero     | New cache creation with ordinary suffix                       |
| Positive       | Zero     | Positive | Reused prefix with ordinary suffix                            |
| Positive       | Positive | Positive | Partial reuse plus newly cached input                         |
| Zero           | Positive | Positive | Entire input may be attributed to cache categories            |

The first invocation in a new context profile may legitimately produce a cache write.

The engineering question is whether the resulting sequence matches the intended reuse design.

## **33. Prefix fingerprints and privacy-aware diagnostics**

A common difficulty in cache troubleshooting is determining whether two application-generated prompts are genuinely identical.

Logging complete production prompts is often inappropriate, particularly in banking and other regulated environments.

Instead, maintain application-side fingerprints of controlled prompt components.

### **33.1 Recommended fingerprint hierarchy**

```
Prompt profile
├── Provider and model identity
├── Provider isolation scope
├── Tool catalog fingerprint
├── System instruction fingerprint
├── Authorized policy fingerprint
├── Stable-prefix fingerprint
└── Conversation-prefix fingerprint
```

A hierarchical fingerprint helps locate the first meaningful component that changed.

### **33.2 Basic deterministic fingerprint**

```
import hashlibimport jsondef canonical_json(value):    return json.dumps(        value,        sort_keys=True,        separators=(",", ":"),        ensure_ascii=False,        allow_nan=False,    ).encode("utf-8")def fingerprint(value):    return hashlib.sha256(        canonical_json(value)    ).hexdigest()
```

This can be appropriate for non-sensitive, high-entropy configuration artifacts.

However, an ordinary hash does not automatically protect low-entropy confidential values.

### **33.3 Why use a keyed fingerprint?**

Suppose a system fingerprints a small set of predictable customer attributes.

An observer who obtains the hash might attempt to infer the original value by hashing plausible candidates.

A keyed HMAC makes offline comparison more difficult for an observer who does not possess the key.

```
import hashlibimport hmacdef private_fingerprint(secret, value):    return hmac.new(        secret,        canonical_json(value),        hashlib.sha256,    ).hexdigest()
```

The secret should come from approved key-management infrastructure.

Do not embed production fingerprinting secrets in the source code.

### **33.4 Scope-aware fingerprints**

A more useful application fingerprint includes the authorized context scope and effective model.

```
def prefix_fingerprint(    secret,    scope_id,    model_id,    stable_blocks,):    return private_fingerprint(        secret,        {            "scope": scope_id,            "model": model_id,            "blocks": stable_blocks,        },    )
```

A local fingerprint is a diagnostic artifact.

It is not the provider's actual cache key, and equality of local fingerprints does not guarantee provider reuse.

The provider may include internal prompt transformations or additional configuration parameters that the local implementation does not capture.

### **33.5 Versioning the fingerprint contract**

When the application changes its canonicalization algorithm, the fingerprint itself may change even if the provider-effective prompt does not.

Record:

| Metadata                    | Example                 |
| --------------------------- | ----------------------- |
| Fingerprint algorithm       | HMAC-SHA256             |
| Canonicalization version    | v2                      |
| Key identifier              | telemetry-key-2026-04   |
| Prompt builder version      | 1.2.0                   |
| Tool registry version       | 2.1.0                   |
| Authorized scope identifier | Opaque tenant reference |

This makes diagnostic comparisons reproducible across software releases.

### **33.6 High-cardinality telemetry**

A complete prompt fingerprint is usually inappropriate as a conventional metrics label.

Every unique prefix could create a new time series, increasing monitoring infrastructure costs.

Use low-cardinality dimensions such as model family, workload class and cache-policy version in metrics. Retain individual fingerprints in appropriately governed diagnostic events or traces.

This connects to Lesson 3.4's sampling and aggregation principles.

## **34. Claude's native cache diagnostics**

Anthropic also provides a native cache diagnostics capability for supported Messages API deployments.

Unlike ordinary usage accounting, this feature can compare two opted-in requests and identify whether the effective request structure diverged.

It is important to distinguish this diagnostic feature from prompt caching itself. A deployment can support caching without supporting the native comparison capability.

### **34.1 Diagnostic comparison lifecycle**

The documented integration uses the previous response's message identifier.

On the initial request, opt in with:

```
diagnostics={    "previous_message_id": None,}
```

On the next request, supply the previous response identifier:

```
diagnostics={    "previous_message_id": previous_response.id,}
```

The native diagnostic feature is separate from the application-generated HMAC fingerprints described in Section 33. Its currently documented API availability and qualified data-handling conditions must be checked for the intended deployment.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **34.2 Python SDK integration**

The following example uses the beta Messages interface documented for the diagnostics capability.

```
import osfrom anthropic import Anthropicclient = Anthropic()model_id = os.environ["CLAUDE_MODEL_ID"]history = []previous_id = Nonedef send_turn(question, stable_system):    global previous_id    history.append({        "role": "user",        "content": question,    })    response = client.beta.messages.create(        model=model_id,        max_tokens=1024,        cache_control={"type": "ephemeral"},        system=stable_system,        messages=history,        diagnostics={            "previous_message_id": previous_id,        },    )    history.append({        "role": "assistant",        "content": response.content,    })
```

This is an illustrative single-session integration. It was not executed against Claude during this lesson.

For production, do not use a process-global `previous_id` or shared mutable history for unrelated conversations. Store diagnostic correlation within each authorized session and compare appropriate preceding requests.

### **34.3 Interpreting diagnostic reasons**

The documented diagnostic categories include the following.

| Diagnostic type              | Engineering interpretation                                 |
| ---------------------------- | ---------------------------------------------------------- |
| `model_changed`              | The previous and current request selected different models |
| `tools_changed`              | Model-facing tool definitions differ                       |
| `system_changed`             | System prompt content differs                              |
| `messages_changed`           | Earlier conversation content differs                       |
| `previous_message_not_found` | No usable earlier diagnostic record was found              |
| `unavailable`                | A precise comparison could not be provided                 |

The last two conditions do not establish that the prompt changed.

They indicate that the comparison is unavailable or inconclusive.

### **34.4 Combining diagnostics with usage**

A structural comparison and a cache hit are separate observations.

| Structural comparison  | Cache-read usage | Interpretation                                                       |
| ---------------------- | ---------------- | -------------------------------------------------------------------- |
| No divergence reported | High             | Consistent with successful reuse                                     |
| No divergence reported | Zero             | Investigate expiration, eligibility or other availability conditions |
| Prefix change reported | Zero             | Investigate the reported divergence                                  |
| Prefix change reported | Positive         | An earlier prefix may still have been reused                         |
| Inconclusive           | Any              | Do not infer a definitive cause                                      |

### **34.5 Native diagnostics adapter**

A production adapter should represent diagnostic availability explicitly.

```
from enum import Enumclass ComparisonStatus(Enum):    FIRST_REQUEST = "first_request"    MATCHING = "matching"    DIVERGED = "diverged"    INCONCLUSIVE = "inconclusive"    NOT_REQUESTED = "not_requested"
```

Avoid collapsing all missing diagnostic objects into `MATCHING`.

The distinction matters because an absent diagnostic result can represent the first request, a request that did not opt in, or a successfully completed comparison that found no divergence.

### **34.6 Data handling and deployment restrictions**

Native diagnostics stores limited-lived fingerprints rather than raw prompt text, according to Anthropic's documentation. Its eligibility conditions differ from the broader prompt caching feature, including the current documented lack of HIPAA eligibility for this diagnostics capability.

A banking or healthcare application must therefore evaluate diagnostics independently from caching.

Do not enable a beta diagnostic capability merely because the underlying inference endpoint has already been approved.

## **35. Production incident investigation — Cache regression after deployment**

We will now apply Lessons 3.1–3.4 and 4.1–4.3 to a cache-specific incident.

### **35.1 Incident scenario**

The banking assistant has been operating with relatively stable input expenditure.

A new deployment introduces changes to the context builder.

After the release:

- Request volume remains approximately unchanged.
- Average output length remains approximately unchanged.
- Cache-read input coverage falls sharply.
- Cache creation increases.
- Input expenditure and TTFT rise.
- HTTP error rates remain normal.

The system is functionally available, but its economic efficiency has regressed.

Synthetic incident telemetry — deployment on Day 5

0%25%50%75%100%D1D2D3D4D5D6D7D8D9

$0$350$700$1K$1.4KD1D2D3D4D5D6D7D8D9

Illustrative data showing a release-correlated regression and recovery after mitigation.

### **35.2 Establish the incident scope**

The engineer should first determine whether the regression affects:

| Dimension          | Investigation question                                      |
| ------------------ | ----------------------------------------------------------- |
| Tenant             | All tenants or specific authorization profiles?             |
| Model              | One model version or every model?                           |
| Release            | Only the latest context-builder release?                    |
| Workload           | Interactive assistant, batch processing or coding agents?   |
| Provider           | One deployment platform or all platforms?                   |
| Cache policy       | Automatic, explicit or mixed TTL configuration?             |
| Worker concurrency | Sequential traffic and concurrent traffic equally affected? |

Suppose the synthetic incident investigation produces this evidence.

| Cohort                  | Previous coverage | Current coverage |
| ----------------------- | ----------------- | ---------------- |
| Legacy context builder  | 84%               | 83%              |
| New context builder     | 85%               | 17%              |
| Offline batch workflow  | 76%               | 75%              |
| Unmodified coding agent | 81%               | 80%              |

The problem is strongly associated with the new context-builder deployment.

This narrows the investigation before changing provider parameters.

### **35.3 Inspect the earliest changed component**

The application traces show:

| Fingerprint         | Before             | After                   |
| ------------------- | ------------------ | ----------------------- |
| Model               | Unchanged          | Unchanged               |
| Tools               | Unchanged          | Unchanged               |
| System instructions | Stable             | Different every request |
| Policy version      | Unchanged          | Unchanged               |
| User question       | Expected variation | Expected variation      |

A synthetic reproduction of the defective builder reveals:

```
system_prompt = (    f"Request started at: {request.started_at}\n"    + BASE_SYSTEM_PROMPT    + POLICY_DOCUMENT)
```

The request timestamp was inserted before the stable system content.

Every invocation now has a different prefix.

### **35.4 Reproduce with controlled requests**

Use a synthetic policy fixture and two requests differing only in the timestamp.

| Experiment | Variable changed                  | Expected observation               |
| ---------- | --------------------------------- | ---------------------------------- |
| A          | Nothing before breakpoint         | Matching eligible prefix           |
| B          | Timestamp before breakpoint       | Earlier prefix no longer matches   |
| C          | Timestamp after stable breakpoint | Stable prefix potentially reusable |
| D          | Model version                     | Separate model-specific reuse      |

A live reproduction would inspect actual usage and, where approved, native cache diagnostics.

A local reproduction can verify that the application's serialized prefix differs and explain why the optimization is likely ineffective.

The two types of evidence must not be confused.

### **35.5 Apply a targeted mitigation**

Move dynamic request metadata outside the stable prefix or remove unnecessary metadata from the model-facing prompt.

```
system = [    {        "type": "text",        "text": BASE_SYSTEM_PROMPT,    },    {        "type": "text",        "text": POLICY_DOCUMENT,        "cache_control": {            "type": "ephemeral",        },    },]
```

Retain the timestamp in the trusted execution context.

If the model needs the business date or time, provide that information in an appropriate dynamic context segment without weakening instruction authority.

### **35.6 Verify the mitigation**

Required evidence includes:

| Verification          | Expected result                                  |
| --------------------- | ------------------------------------------------ |
| Prefix determinism    | Stable components produce identical fingerprints |
| Usage recovery        | Cache-read coverage returns toward baseline      |
| Financial recovery    | Input cost returns toward expected range         |
| Quality evaluation    | No unacceptable change to business outcomes      |
| Security verification | Trusted execution data remains authoritative     |
| Tenant isolation      | No unauthorized context reuse                    |
| Regression fixture    | Original defect is reproduced and prevented      |

### **35.7 Postmortem actions**

A useful postmortem identifies the engineering control that failed.

For this incident:

- The context builder lacked a stable-prefix contract.
- The release pipeline did not compare prefix fingerprints.
- Monitoring did not initially alert on cache-write amplification.
- The cost forecast assumed historical reuse without modeling release-driven changes.

Corrective actions should therefore include deterministic context-builder tests, canary cost gates, cache-regression alerts and revised forecast scenarios.

Increasing TTL would not fix this root cause because the prefix is changing before the breakpoint.

**Diagnose the mechanism of cache loss before applying a cache configuration change.**

# **Part VI — Practical Implementation and Verification**

## **36. Practical engineering objectives**

We will now construct a cache-aware implementation that can serve as the foundation for integrating prompt caching into a production agent runtime.

The implementation separates three responsibilities:

| Component                   | Responsibility                                               |
| --------------------------- | ------------------------------------------------------------ |
| Cache-aware prompt builder  | Construct deterministic, authorized prompt prefixes          |
| Cache simulator             | Model selected caching behaviors under controlled conditions |
| Usage and diagnostics layer | Account for token consumption and investigate reuse failures |

The objective is not to reproduce Anthropic's inference infrastructure.

We cannot independently implement or inspect the provider's internal KV-cache management through the public Messages API.

Instead, the practical implementation will verify the engineering assumptions under our control and provide a foundation for live provider integration.

### **36.1 Logical project structure**

```
cache_engineering/
│
├── context/
│   ├── contracts.py
│   ├── canonicalization.py
│   └── prompt_builder.py
│
├── caching/
│   ├── policy.py
│   ├── fingerprints.py
│   ├── simulator.py
│   └── coordination.py
│
├── providers/
│   └── anthropic_adapter.py
│
├── telemetry/
│   ├── usage.py
│   ├── pricing.py
│   └── diagnostics.py
│
└── tests/
    ├── test_prompt_builder.py
    ├── test_cache_simulator.py
    ├── test_usage.py
    └── test_fingerprints.py
```

This is the proposed production-oriented module layout.

For our locally executed demonstration, we consolidate the essential simulator, usage and fingerprinting functions into one Python module and a corresponding test module.

That keeps the practical implementation reproducible using Python's standard library.

### **36.2 Engineering invariants**

The implementation should preserve the following invariants.

| Invariant             | Meaning                                                              |
| --------------------- | -------------------------------------------------------------------- |
| Input accounting      | Ordinary, creation and read tokens account for all modeled input     |
| Scope isolation       | Entries from one simulated isolation scope are not reused by another |
| Model isolation       | Entries are not reused across different models                       |
| Prefix integrity      | A modified prefix does not match the previous entry                  |
| Expiration            | An expired simulated entry cannot be reused                          |
| Refresh               | Successful simulated reuse extends the entry lifetime                |
| Eligibility           | Undersized prefixes are processed without caching                    |
| Lookback              | Previously written entries must be within the modeled lookup window  |
| Financial correctness | Cache creation and read usage use the appropriate rate               |
| Input validation      | Negative token counts and invalid cache durations are rejected       |

These invariants are suitable for deterministic local testing.

Provider-specific performance, actual tokenization and operational cache availability require separate integration tests.

## **37. Implementation — Cache-aware prompt construction**

Before implementing the simulator, we need to define how a production application prepares the request.

### **37.1 Typed runtime context**

```
from dataclasses import dataclass@dataclass(frozen=True)class ExecutionContext:    tenant_id: str    principal_id: str    provider_scope: str    model_id: str    allowed_tools: frozenset[str]    allowed_documents: frozenset[str]    cache_allowed: bool
```

This follows the trusted execution-context design from Lesson 2.1.

The runtime receives these attributes from authentication, authorization and deployment configuration.

They are not model-generated claims.

### **37.2 Versioned context artifacts**

```
@dataclass(frozen=True)class VersionedDocument:    document_id: str    version: str    tenant_id: str    text: str    cache_allowed: bool@dataclass(frozen=True)class PromptProfile:    profile_id: str    version: str    instructions: str    ttl: str
```

The document contract separates content from its identity, version, ownership and caching policy.

In a real banking system, `VersionedDocument` should originate from a trusted document service that has established its integrity and current authorization status.

### **37.3 Provider-specific breakpoint construction**

```
def cache_marker(ttl: str) -> dict:    if ttl not in {"5m", "1h"}:        raise ValueError("Unsupported cache TTL")    return {        "type": "ephemeral",        "ttl": ttl,    }
```

A provider adapter translates application cache-policy values into the request fields supported by the selected provider.

Different provider integrations may require different configuration structures.

### **37.4 Authorized document construction**

```
def build_system_blocks(    ctx: ExecutionContext,    profile: PromptProfile,    documents: list[VersionedDocument],):    if profile.ttl not in {"5m", "1h"}:        raise ValueError("Invalid cache policy")    blocks = [        {            "type": "text",            "text": profile.instructions,        }    ]    cacheable_prefix = ctx.cache_allowed    last_eligible_index = (        0 if cacheable_prefix else None    )    for doc in documents:        if doc.tenant_id != ctx.tenant_id:            raise PermissionError(                "Document tenant mismatch"            )        if doc.document_id not in ctx.allowed_documents:            raise PermissionError(                "Document access denied"            )        blocks.append({            "type": "text",            "text": (                f"Document: {doc.document_id}\n"                f"Version: {doc.version}\n"
```

### **37.5 Understanding the prefix eligibility logic**

Consider the following input.

| Block               | Cache permitted? |
| ------------------- | ---------------- |
| System instructions | Yes              |
| Document A          | Yes              |
| Document B          | No               |
| Document C          | Yes              |

The resulting breakpoint is placed after Document A.

It is not placed after Document C because doing so would include Document B in the cumulative prefix.

System instructions

Eligible

Document A

Eligible

Last eligible boundary

Document B

Application policy prohibits caching

Document C

Individually eligible, but follows an ineligible block

This is a conservative application policy.

If the content's semantics permit it, the context planner could group authorized cacheable documents before non-cacheable content. That decision must be evaluated independently.

### **37.6 Architectural limitations of the prompt builder**

The example verifies simplified document ownership and permissions.

It does not establish that:

- The supplied execution context is genuinely authenticated.
- The document version remains authoritative.
- All tool definitions have been separately authorized.
- The provider deployment meets the required data-handling policy.
- The marked prefix satisfies the provider's token threshold.
- Untrusted document content cannot affect model behavior.

In addition, because Claude's effective prefix includes tools before system content, the production builder must also evaluate tool-definition eligibility before creating a system-level breakpoint.

This illustrative builder does not implement the complete authorization and instruction-integrity pipeline.

The simulator and accounting functions in the following sections are locally tested; this extended builder is an architectural example and was not included in the executed test suite.

## **38. Implementation — Deterministic fingerprints and usage accounting**

The following implementation contains the actual fingerprinting and cost-accounting logic used in our local tests.

### **38.1 Canonicalization module**

```
import hashlibimport hmacimport jsondef canonical(value):    return json.dumps(        value,        sort_keys=True,        separators=(",", ":"),        ensure_ascii=False,        allow_nan=False,    ).encode()
```

This provides deterministic JSON serialization for supported JSON-compatible values.

It preserves list order while sorting object keys.

### **38.2 Scope-aware fingerprinting**

```
def fingerprint(    secret,    scope,    model,    blocks,):    return hmac.new(        secret,        canonical([            scope,            model,            blocks,        ]),        hashlib.sha256,    ).hexdigest()
```

Two identical block sequences produce different application fingerprints when the authorized scope or model identity differs.

Again, this is an application diagnostic key, not an Anthropic cache key.

### **38.3 Usage data contract**

```
from dataclasses import dataclassfrom decimal import Decimal@dataclass(frozen=True)class Usage:    ordinary: int = 0    write5: int = 0    write60: int = 0    read: int = 0    output: int = 0    def __post_init__(self):        if any(            type(n) is not int or n < 0            for n in vars(self).values()        ):            raise ValueError(                "invalid usage"            )    @property    def total_input(self):        return (            self.ordinary            + self.write5            + self.write60            + self.read        )    def cost(self):        rates = (            "3",            "3.75",            "6",            ".30",
```

### **38.4 Why&#x20;**`Decimal`**&#x20;is used**

Binary floating-point arithmetic can introduce small representation differences when calculating financial amounts.

For example:

```
0.1 + 0.2
```

does not necessarily produce a binary floating-point representation exactly equal to decimal 0.3.

For financial accounting, use a consistent fixed-point or decimal arithmetic strategy.

Lesson 6.1 used integer micro-USD. This implementation uses `Decimal`, preserving fractional micro-dollar amounts until an explicit settlement or rounding boundary.

In a production ledger, define a single approved financial rounding policy rather than mixing arithmetic approaches unpredictably.

### **38.5 Pricing catalog hardening**

The local implementation deliberately fixes the illustrative lesson rates.

For production, replace the fixed tuple with a versioned rate card.

```
@dataclass(frozen=True)class RateCard:    provider: str    model_id: str    price_version: str    ordinary_input: Decimal    cache_write_5m: Decimal    cache_write_1h: Decimal    cache_read: Decimal    output: Decimal
```

The production cost calculator should access named fields explicitly, rather than relying on dataclass field order.

It should also account for applicable service-tier pricing, long-context rates, batch mode, negotiated discounts and any separately billable provider features.

### **38.6 Provider usage normalization**

A production adapter could normalize a reported usage object as follows.

```
def normalize_usage(    reported: dict,    configured_ttl: str | None = None,):    creation = reported.get(        "cache_creation_input_tokens", 0    )    breakdown = reported.get(        "cache_creation"    )    if breakdown is not None:        write5 = breakdown.get(            "ephemeral_5m_input_tokens", 0        )        write60 = breakdown.get(            "ephemeral_1h_input_tokens", 0        )        if write5 + write60 != creation:            raise ValueError(                "Inconsistent cache creation usage"            )    elif creation == 0:        write5 = 0        write60 = 0    elif configured_ttl == "5m":        write5 = creation        write60 = 0    elif configured_ttl == "1h":        write5 = 0
```

The fallback attribution using `configured_ttl` is appropriate only when the adapter can establish that one TTL applies to all creation usage.

For mixed-TTL requests with missing duration-specific usage, retain the ambiguity and reconcile using authoritative pricing and billing evidence.

The adapter should not silently treat unknown creation usage as five-minute writes.

## **39. Implementation — A deterministic local cache simulator**

We will now implement a deliberately simplified model of cache behavior.

The simulator models:

- Cumulative prefix identity.
- Explicit breakpoint placement.
- A 20-position lookup window.
- A configurable minimum token threshold.
- Five-minute and one-hour expiry.
- Sliding lifetime refresh.
- Scope and model isolation.
- Incremental cache creation.
- Cache-aware token accounting.

### **39.1 Block contract**

```
@dataclass(frozen=True)class Block:    text: str    tokens: int
```

Each block has a manually supplied token count.

This avoids confusing estimated or synthetic token quantities with actual Claude tokenization.

A production provider integration should use an appropriate token-counting interface and reported usage.

### **39.2 Cache simulator state**

```
class CacheSimulator:    def __init__(self, minimum=1024):        self.minimum = minimum        self.entries = {}        self.last_time = -1
```

The `entries` dictionary maps a simplified cache identity to its simulated expiration time.

The `last_time` field prevents the test clock from moving backward.

### **39.3 Complete request-processing implementation**

```
class CacheSimulator:    def __init__(self, minimum=1024):        self.minimum = minimum        self.entries = {}        self.last_time = -1    def request(        self,        scope,        model,        blocks,        breakpoint,        ttl,        now,    ):        if (            ttl not in (300, 3600)            or not 0 <= breakpoint <= len(blocks)            or now < self.last_time            or now < 0        ):            raise ValueError(                "invalid request"            )        if any(            type(b.tokens) is not int            or b.tokens < 0            for b in blocks        ):            raise ValueError(                "invalid block size"            )        self.last_time = now
```

### **39.4 Walkthrough — Request validation**

The simulator first checks:

| Validation                            | Purpose                              |
| ------------------------------------- | ------------------------------------ |
| TTL is 300 or 3,600 seconds           | Restrict to modeled lifetimes        |
| Breakpoint is within the sequence     | Prevent invalid prefix slicing       |
| Simulated time is nonnegative         | Maintain a valid test clock          |
| Time does not move backward           | Preserve expiration semantics        |
| Token counts are nonnegative integers | Prevent invalid financial accounting |

In the simulator, `breakpoint=0` represents a request without an explicit caching boundary.

### **39.5 Walkthrough — Expiration**

```
self.entries = {    k: v    for k, v in self.entries.items()    if v > now}
```

Entries whose expiration time is no later than the current simulated time are removed.

This is an idealized expiration model. The provider's actual retention and availability remain authoritative.

### **39.6 Walkthrough — Cache identity**

```
def key(position):    return (        scope,        model,        ttl,        tuple(blocks[:position]),    )
```

The simulator intentionally includes the isolation scope, model and TTL in its local identity.

It uses the actual sequence of modeled blocks for deterministic comparison.

These are design choices for the teaching simulator, not a claim about Anthropic's undisclosed key construction.

The inclusion of TTL means this simplified implementation does not attempt to emulate every possible mixed-duration provider lookup.

### **39.7 Walkthrough — Lookback**

The simulator begins at the requested breakpoint and searches backward through up to 20 positions.

It selects the longest matching prefix encountered within that window.

If the matching prefix is shorter than the requested caching boundary, only the additional portion is attributed to new cache creation.

### **39.8 Walkthrough — Usage preservation**

Suppose:

```
Total input:          10,000 tokens
Requested prefix:      8,000 tokens
Previously cached:     5,000 tokens
```

Then:

```
Ordinary input:        2,000
Cache creation:        3,000
Cache read:            5,000
Total input:          10,000
```

The invariant is preserved:

\\[ I+W+R=T\_{\text{input}} \\]

### **39.9 Local execution examples**

```
cache = CacheSimulator(    minimum=1024)policy = Block(    text="Banking policy version 1",    tokens=2000,)question_a = Block(    text="Investigate refund R-101",    tokens=100,)question_b = Block(    text="Investigate refund R-202",    tokens=120,)
```

First request:

```
first = cache.request(    scope="bank-a",    model="model-a",    blocks=[policy, question_a],    breakpoint=1,    ttl=300,    now=0,)
```

Expected modeled result:

```
Usage(    ordinary=100,    write5=2000,    write60=0,    read=0,    output=0,)
```

Second request:

```
second = cache.request(    scope="bank-a",    model="model-a",    blocks=[policy, question_b],    breakpoint=1,    ttl=300,    now=60,)
```

Expected modeled result:

```
Usage(    ordinary=120,    write5=0,    write60=0,    read=2000,    output=0,)
```

The dynamic question changes, but the policy prefix remains identical.

### **39.10 Simulator limitations**

The simulator does not implement:

- Actual Claude tokenization.
- Multiple simultaneous cache breakpoints.
- Mixed-TTL provider billing rules.
- Provider-specific transformation of tool definitions.
- Concurrent requests with delayed cache availability.
- Grouped tool-block position counting.
- Thinking-block handling.
- Real distributed cache storage.
- Actual inference or response generation.

It also retains full synthetic block content in memory, which would not be appropriate for a general-purpose production diagnostic cache containing confidential business data.

Its purpose is to demonstrate and test a specific subset of cache engineering invariants.

## **40. Practical lab — Claude API integration and diagnostic experiments**

The local simulator establishes application-level behavior.

The next stage is a controlled provider integration experiment.

### **40.1 Experimental design**

Prepare a sufficiently large synthetic policy document and pin:

| Controlled variable  | Requirement                                 |
| -------------------- | ------------------------------------------- |
| Model                | Same approved exact model ID                |
| Provider scope       | Same approved workspace or equivalent scope |
| System instructions  | Stable text                                 |
| Tool definitions     | Stable ordered catalog                      |
| Cache configuration  | Same explicit breakpoint and TTL            |
| Output configuration | Stable                                      |
| Request spacing      | Within intended reuse interval              |
| Data                 | Synthetic, non-sensitive fixtures           |

Use the appropriate model-specific minimum prefix length.

Do not assume that 1,024 tokens are sufficient for every model.

### **40.2 Explicit-prefix integration**

```
import osfrom pathlib import Pathfrom anthropic import Anthropicclient = Anthropic(    max_retries=0)MODEL = os.environ[    "CLAUDE_MODEL_ID"]POLICY = Path(    "synthetic_refund_policy.txt").read_text(    encoding="utf-8")def ask(question):    response = client.messages.create(        model=MODEL,        max_tokens=256,        system=[            {                "type": "text",                "text": (                    "Answer using the supplied "                    "synthetic refund policy. "                    "Distinguish policy evidence "                    "from assumptions."                ),            },            {
```

The source file must contain an authorized synthetic fixture of adequate length.

### **40.3 Execute two controlled requests**

```
first = ask(    "What are the refund approval stages?")second = ask(    "When is manual review required?")
```

Expected qualitative behavior:

| Request                 | Creation                          | Read                                      |
| ----------------------- | --------------------------------- | ----------------------------------------- |
| First cold request      | Positive if eligible              | Normally zero for a genuinely cold prefix |
| Second matching request | Potentially zero for fixed prefix | Positive if entry is available            |

These are expected observations, not results from a live experiment performed during this lesson.

### **40.4 Controlled negative experiment**

Modify the instructions before the stable policy document:

```
from datetime import datetime, timezoneunstable_instruction = (    datetime.now(timezone.utc).isoformat()    + "\n"    + BASE_INSTRUCTION)
```

Use the modified instruction in two requests with distinct timestamps.

If the earlier cached content changes, the intended cumulative prefix should no longer match.

### **40.5 Experiment matrix**

| Experiment            | Manipulation                           | Evidence to inspect                     |
| --------------------- | -------------------------------------- | --------------------------------------- |
| Baseline cold request | Initial eligible prefix                | Creation usage                          |
| Baseline warm request | Change only dynamic question           | Read usage                              |
| System mutation       | Modify early instruction               | Read reduction and diagnostic reason    |
| Tool mutation         | Change tool order or definition        | Prefix divergence                       |
| Model migration       | Select another approved model          | Separate cache behavior                 |
| Undersized prefix     | Use short synthetic fixture            | Ordinary input rather than cache usage  |
| Expiration            | Delayed matching request               | Possible new creation                   |
| Growing history       | Append new content                     | Incremental read/write usage            |
| Concurrent fan-out    | Dispatch before first response begins  | Distribution of creation and read usage |
| Coordinated fan-out   | Dispatch after initial response starts | Compare reuse with baseline             |

Each experiment should modify one primary variable where practical.

Otherwise, the resulting usage changes may not identify a specific cause.

### **40.6 Repeated measurements and latency**

For live TTFT comparisons, measure repeated cold and warm requests under comparable conditions.

Record model ID, input volume, output configuration, request timestamps, concurrency, streaming status and provider usage.

Do not compare a single warm request with a single cold request and conclude that the observed difference is a universal latency improvement.

Provider load, network conditions and model-generation behavior introduce variability.

### **40.7 Financial authorization for experiments**

Even negative tests can incur API charges.

A professional test harness must enforce:

- A fixed experiment budget.
- A maximum invocation count.
- Approved model access.
- Appropriate credentials.
- Non-sensitive test fixtures.
- Explicit limits on concurrent requests.

This lesson did not make live Claude API calls.

## **41. Automated tests and verification results**

The following test suite was executed locally against the simulator, fingerprint and usage-accounting implementation from Sections 38 and 39.

### **41.1 Test setup**

```
import unittestfrom decimal import Decimalfrom cache63 import (    Block,    Usage,    CacheSimulator,    fingerprint,)class Tests(unittest.TestCase):    def setUp(self):        self.c = CacheSimulator()        self.a = Block(            "policy",            2000,        )        self.b = Block(            "question",            100,        )    def req(        self,        blocks=None,        bp=1,        ttl=300,        t=0,        scope="A",        model="m",    ):        return self.c.request(
```

The helper constructs a controlled synthetic cache environment for each test.

### **41.2 Positive caching tests**

```
    def test_cold(self):        self.assertEqual(            self.req(),            Usage(                ordinary=100,                write5=2000,            ),        )    def test_warm_suffix(self):        self.req()        self.assertEqual(            self.req(                [                    self.a,                    Block("other", 120),                ],                t=1,            ),            Usage(                ordinary=120,                read=2000,            ),        )    def test_incremental(self):        self.req()        self.assertEqual(            self.req(bp=2, t=1),            Usage(                read=2000,                write5=100,            ),        )
```

These tests verify initial creation, reuse despite a changing suffix, incremental caching and one-hour creation accounting.

### **41.3 Expiration and refresh tests**

```
    def test_expiry(self):        self.req()        self.assertEqual(            self.req(                t=300            ).write5,            2000,        )    def test_refresh(self):        self.req()        self.req(t=299)        self.assertEqual(            self.req(                t=598            ).read,            2000,        )
```

The expiration test confirms that an entry cannot be reused at its exact nominal expiry in the simplified model.

The refresh test verifies that successful reuse extends that modeled lifetime.

### **41.4 Isolation and prefix integrity tests**

```
    def test_scope(self):        self.req()        self.assertEqual(            self.req(                scope="B",                t=1,            ).read,            0,        )    def test_model(self):        self.req()        self.assertEqual(            self.req(                model="n",                t=1,            ).read,            0,        )    def test_changed_prefix(self):        self.req()        self.assertEqual(            self.req(                [                    Block("revised", 2000),                    self.b,                ],                t=1,            ).read,            0,        )
```

These tests establish the simulator's local isolation and prefix-matching rules.

They do not verify provider security or prove actual tenant isolation in a deployed enterprise application.

### **41.5 Eligibility and lookback boundary tests**

```
    def test_short(self):        self.assertEqual(            self.req([                self.b,                self.a,            ]),            Usage(                ordinary=2100            ),        )    def test_lookback(self):        self.req()        self.assertEqual(            self.req(                [self.a]                + [self.b] * 20,                bp=21,                t=1,            ).read,            0,        )    def test_lookback_edge(self):        self.req()        self.assertEqual(            self.req(                [self.a]                + [self.b] * 19,                bp=20,                t=1,            ).read,            2000,        )
```

The lookback tests are particularly important because they verify the off-by-one boundary.

| Added individually counted blocks | Previous entry within modeled window? |
| --------------------------------- | ------------------------------------- |
| 18                                | Yes                                   |
| 19                                | Yes                                   |
| 20                                | No                                    |
| 21                                | No                                    |

### **41.6 Financial accounting and validation tests**

```
    def test_cost(self):        usage = Usage(            2000,            10000,            0,            30000,            1000,        )        self.assertEqual(            usage.cost(),            Decimal(".0675"),        )    def test_invalid(self):        with self.assertRaises(ValueError):            Usage(read=-1)        with self.assertRaises(ValueError):            self.req(ttl=1)
```

The accounting test reproduces the worked cost example from Section 16.3.

The validation test prevents negative usage and invalid modeled TTL values.

### **41.7 Fingerprint determinism test**

```
    def test_fingerprint(self):        self.assertEqual(            fingerprint(                b"k",                "A",                "m",                [{"a": 1, "b": 2}],            ),            fingerprint(                b"k",                "A",                "m",                [{"b": 2, "a": 1}],            ),        )        self.assertNotEqual(            fingerprint(                b"k",                "A",                "m",                ["x"],            ),            fingerprint(                b"k",                "B",                "m",                ["x"],            ),        )
```

The key `b"k"` is exclusively a synthetic test fixture.

A production system must obtain its secret from appropriate key-management infrastructure.

### **41.8 Actual local test execution**

The tests were executed using Python's standard-library `unittest` runner.

```
python -m unittest -v test_cache63
```

Observed execution output:

```
test_changed_prefix ... ok
test_cold ... ok
test_cost ... ok
test_expiry ... ok
test_fingerprint ... ok
test_incremental ... ok
test_invalid ... ok
test_long ... ok
test_lookback ... ok
test_lookback_edge ... ok
test_model ... ok
test_refresh ... ok
test_scope ... ok
test_short ... ok
test_warm_suffix ... ok

Ran 15 tests in 0.002s

OK
```

Actual local test execution

# **15 / 15 passed**

Passed

# **15**

Failed

# **0**

Creation and incremental reuse

4/4

Expiration and refresh

2/2

Isolation and prefix integrity

3/3

Eligibility and lookback

3/3

Financial accounting and input validation

2/2

Fingerprint determinism

1/1

Actual unit-test results for the local implementation. No provider calls, latency benchmarks or production security verification were performed.

### **41.9 What the tests prove**

| Claim                                                     | Verification status |
| --------------------------------------------------------- | ------------------- |
| Local cache prefix matching is deterministic              | Verified            |
| Local expiration logic behaves as modeled                 | Verified            |
| Local refresh logic behaves as modeled                    | Verified            |
| Local lookup boundary is correct                          | Verified            |
| Local model and scope keys remain separate                | Verified            |
| Illustrative financial calculation is correct             | Verified            |
| Local fingerprint canonicalization is deterministic       | Verified            |
| Claude produces the expected real cache usage             | Not tested          |
| Claude achieves a particular latency improvement          | Not tested          |
| Production tenant isolation is correctly implemented      | Not tested          |
| Native cache diagnostics works in our deployment          | Not tested          |
| Distributed worker coordination improves real cache reuse | Not tested          |

A professional engineering report explicitly distinguishes these evidence levels.

# **Part VII — Enterprise Architecture and Project Applications**

## **42. Enterprise banking reference architecture**

We now integrate prompt caching into the enterprise banking refund assistant.

Our earlier lessons established:

| Previous lesson | Established engineering capability                  |
| --------------- | --------------------------------------------------- |
| 1.6             | Cache-safe instructions and tool catalog management |
| 2.1             | Trusted integration contracts and authorization     |
| 2.2             | Deadlines, retries and resilience                   |
| 2.3–2.4         | Throughput management and tenant quotas             |
| 2.7             | Knowledge grounding and retrieval                   |
| Phase 3         | Observability and cost telemetry                    |
| Phase 4         | Incident investigation and recovery                 |
| Phase 5         | Automated quality evaluation                        |
| 6.1             | Fleet budgets and financial reservations            |
| 6.2             | Model routing and asynchronous execution            |

Prompt caching should integrate with these existing mechanisms rather than become an isolated optimization subsystem.

### **42.1 Enterprise scenario**

An employee submits:

> Investigate refund R-101 and explain whether the pending status is consistent with the current refund policy.

The application needs to establish:

- The employee's identity and tenant.
- The employee's access to R-101.
- The approved banking tool catalog.
- The current applicable refund policy.
- The authoritative refund status.
- The investigation's remaining budget and deadline.
- Whether the final explanation is supported by evidence.

Prompt caching should optimize repeated instructions and authorized reference material without substituting for any of those controls.

### **42.2 Reference architecture**

**Banking employee**

Authenticated investigation request

**Enterprise API gateway**

Identity · Tenant scope · Request authorization

**Agent execution controller**

Deadline · Execution policy · Run state

Instruction registry

Approved prompt version

Tool registry

Authorized stable catalog

Policy retrieval

Current authorized evidence

Business integrations

Live refund state

**Cache-aware context assembly**

Stability · Freshness · Classification · Prefix boundaries

Stable authorized prefix

Dynamic business context

**Tenant and fleet budget service**

Conservative reservation before dispatch

Claude provider adapter

**Claude inference service**

Provider-managed prompt cache

New response generation

**Independent validation and execution control**

Evidence · Tool authorization · Business correctness

Cost settlement

Cache diagnostics

Accepted outcome

### **42.3 Context architecture**

| Context segment         | Source                        | Lifecycle             | Strategy                      |
| ----------------------- | ----------------------------- | --------------------- | ----------------------------- |
| Enterprise instructions | Approved registry             | Release-scoped        | Stable                        |
| Tool contracts          | Authorized registry           | Version-scoped        | Stable                        |
| Refund policy           | Authoritative policy service  | Version-scoped        | Cache when authorized         |
| Employee request        | Current interaction           | Turn-scoped           | Dynamic                       |
| Refund status           | Banking backend               | Business-state-scoped | Refresh when needed           |
| Conversation history    | Execution runtime             | Session-scoped        | Incremental where appropriate |
| Approval decision       | Authoritative approval system | Business-state-scoped | Independently revalidate      |

The bank may have different policies for processing customer information and non-sensitive internal policy documents.

That distinction should be represented in the context builder, not left to the model.

### **42.4 Execution sequence**

Banking toolClaude APIBudget ledgerPolicy serviceRuntimeGatewayEmployeeBanking toolClaude APIBudget ledgerPolicy serviceRuntimeGatewayEmployee#chatgpt-mermaid-\_r_4bd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4bd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4bd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4bd\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4bd\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4bd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4bd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4bd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4bd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4bd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4bd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4bd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4bd\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4bd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4bd\_ p{margin:0;}#chatgpt-mermaid-\_r_4bd\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_4bd\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4bd\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4bd\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4bd\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4bd\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4bd\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4bd\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4bd\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4bd\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4bd\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4bd\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4bd\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4bd\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_4bd\_ .labelText,#chatgpt-mermaid-\_r_4bd\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4bd\_ .loopText,#chatgpt-mermaid-\_r_4bd\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4bd\_ .sectionTitle,#chatgpt-mermaid-\_r_4bd\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4bd\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_4bd\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4bd\_ .noteText,#chatgpt-mermaid-\_r_4bd\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4bd\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4bd\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4bd\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4bd\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4bd\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4bd\_ .actor-man circle,#chatgpt-mermaid-\_r_4bd\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_4bd\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4bd\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4bd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4bd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4bd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4bd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4bd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4bd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4bd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Investigate refund R-101Authorized request contextRetrieve current authorized policyVersioned policy snapshotBuild stable prefix and dynamic suffixReserve bounded execution costAuthorized reservationFirst model invocationTool request and usageSettle first attemptIndependently authorized retrievalCurrent refund stateAppend tool resultReserve next attemptFollow-up with cache configurationExplanation and usageSettle actual usageValidate evidence and outcomeSupported investigation result

### **42.5 Freshness scenario**

Suppose the model's conversation history contains:

```
Refund R-101 status: PENDING
Retrieved at 09:00
```

At 09:15, the employee asks whether the refund can be canceled.

The application cannot rely solely on the earlier cached record.

The current refund may now be completed, rejected or otherwise ineligible for cancellation.

The correct process is to retrieve authoritative state again and independently validate the proposed operation.

Cached history remains historical context. It does not become current business truth.

### **42.6 Policy migration scenario**

A new refund policy becomes effective at 12:00.

The policy service publishes version 4.

The cache-aware runtime must determine whether:

| Running investigation                    | Required handling                                    |
| ---------------------------------------- | ---------------------------------------------------- |
| Existing read-only explanation           | May finish under explicitly permitted snapshot rules |
| New investigation                        | Use current applicable policy                        |
| Pending consequential action             | Revalidate against current policy                    |
| Revoked permission                       | Enforce revocation independently                     |
| Obsolete policy with safety implications | Rebuild context or terminate according to policy     |

A cache miss after a legitimate policy change is expected.

The architecture must prioritize current authoritative policy over maintaining historical cache reuse.

## **43. Integrating caching with tenant budgets and security boundaries**

### **43.1 The hard-budget problem**

Lesson 6.1 introduced atomic cost reservation before billable execution.

Prompt caching makes expected cost lower but introduces uncertainty about whether reuse will occur.

Suppose an invocation has:

| Component                    | Estimated warm cost |
| ---------------------------- | ------------------- |
| 40,000 cached prefix tokens  | $0.012              |
| 2,000 ordinary input tokens  | $0.006              |
| Maximum 1,000 output tokens  | $0.015              |
| **Total expected warm cost** | **$0.033**          |

If the prefix must instead be written using the five-minute cache rate:

| Component                    | Conservative cold-write cost |
| ---------------------------- | ---------------------------- |
| 40,000 cache creation tokens | $0.150                       |
| 2,000 ordinary input tokens  | $0.006                       |
| Maximum output               | $0.015                       |
| **Total**                    | **$0.171**                   |

A reservation based on the expected $0.033 warm path may be insufficient.

### **43.2 Conservative reservation strategy**

Reserve against a bounded expensive eligible execution path.

For the simplified example:

\\[ C\_{\text{reserve}}= S\max(P_i,P_w) +DP_i +O\_{\max}P_o \\]

Prices in this expression are per token.

If the request uses multiple eligible cache regions, calculate the respective conservative charges separately.

Then settle using actual provider-reported usage.

### **Cache-aware budget reservation simulator**

Tenant available balance

**$0.180**



Reservation policy

Reserve cold-write bound — $0.171

Reserve expected warm cost — $0.033

Actual request achieves complete intended cache reuse

Reserved amount

# **$0.171**

Simulated admission

# **Admitted**

Actual modeled charge

## **$0.033**

Reservation shortfall

## **$0.000**

The modeled charge is covered by the reservation.

Illustrative costs and a single invocation. A real hard-budget guarantee also requires complete billing coverage and valid upper bounds.

### **43.3 Why cache warming should not grant additional spending authority**

A runtime may predict a high probability of a cache hit.

However, predictions do not constitute a financial reservation.

The cache may be unavailable because of:

- Expiration.
- Deployment changes.
- Scope migration.
- Provider behavior.
- Another execution configuration change.

A hard-budget controller should remain correct even if every predicted cache hit becomes a cache miss.

### **43.4 Provider isolation versus tenant isolation**

Provider-managed caching offers documented isolation boundaries. However, those boundaries may not correspond directly to application tenants.

Suppose the enterprise operates:

```
Organization
└── Provider workspace
    ├── Application tenant A
    ├── Application tenant B
    └── Application tenant C
```

The fact that the provider isolates workspaces does not independently enforce the application's tenant permissions.

Within the application, every context document, resource and tool must still be authorized.

### **43.5 Security responsibility matrix**

| Security concern                  | Required control                                    |
| --------------------------------- | --------------------------------------------------- |
| Unauthorized document access      | Permission-aware retrieval                          |
| Cross-tenant conversation leakage | Tenant-scoped session storage                       |
| Unauthorized tool availability    | Trusted tool registry and policy gate               |
| Sensitive context processing      | Approved data-handling policy                       |
| Sensitive diagnostic data         | Minimization and protected fingerprints             |
| Stale entitlement                 | Current authorization checks                        |
| Malicious cached instructions     | Prompt integrity and independent runtime guardrails |
| Excessive expenditure             | Atomic budget reservation                           |
| Data-retention requirements       | Provider and application policy verification        |

Prompt caching is not a security boundary.

It must operate within independently enforced security boundaries.

### **43.6 Application isolation strategies**

| Strategy                                         | Advantage                             | Trade-off                                                |
| ------------------------------------------------ | ------------------------------------- | -------------------------------------------------------- |
| Separate provider scope per tenant               | Stronger organizational separation    | More configuration and potentially less reuse            |
| Shared approved scope with application isolation | Operational efficiency                | Greater responsibility for tenant-aware runtime controls |
| Separate scope for regulated workloads           | Easier policy segregation             | Additional deployment complexity                         |
| Disable caching for restricted context           | Simplifies certain retention policies | Higher inference expenditure                             |

The appropriate option depends on contractual requirements, deployment capabilities, data classification and measured workload economics.

## **44. Comparing production cache architectures**

There is no single cache strategy suitable for every AI application.

### **44.1 Architectural alternatives**

| Architecture                    | Mechanism                              | Best suited to                   |
| ------------------------------- | -------------------------------------- | -------------------------------- |
| No explicit application caching | Ordinary inference                     | Small, one-off prompts           |
| Automatic caching               | Moving conversation boundary           | Append-only conversations        |
| Explicit stable prefix          | Fixed system or document breakpoint    | Repeated stateless queries       |
| Layered breakpoints             | Multiple cumulative boundaries         | Mixed-stability context          |
| Coordinated fleet reuse         | Bounded initial dispatch coordination  | Parallel agent fleets            |
| Cache-aware context management  | Compaction and selective context       | Long-running workflows           |
| Cache-aware routing             | Model eligibility plus reuse estimates | Multi-model production platforms |

### **44.2 Comparison matrix**

| Dimension                      | Automatic                               | Explicit stable               | Layered                         |
| ------------------------------ | --------------------------------------- | ----------------------------- | ------------------------------- |
| Initial implementation         | Simple                                  | Moderate                      | More complex                    |
| Growing conversation support   | Strong                                  | Limited to configured prefix  | Strong with appropriate anchors |
| Repeated independent questions | May be unsuitable without stable anchor | Strong                        | Strong                          |
| Mixed context lifetimes        | Limited control                         | Moderate                      | Strong                          |
| Operational diagnostics        | Moderate                                | Clear stable boundary         | Requires region-aware analysis  |
| Configuration complexity       | Low                                     | Moderate                      | Higher                          |
| Risk of unnecessary writes     | Workload-dependent                      | Lower for stable fixed prefix | Depends on placement            |

### **44.3 Recommended decision flow**

\#chatgpt-mermaid-\_r_4cb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4cb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4cb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4cb\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4cb\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4cb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4cb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4cb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4cb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4cb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4cb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4cb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4cb\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4cb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4cb\_ p{margin:0;}#chatgpt-mermaid-\_r_4cb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4cb\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4cb\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4cb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4cb\_ .label text,#chatgpt-mermaid-\_r_4cb\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4cb\_ .node rect,#chatgpt-mermaid-\_r_4cb\_ .node circle,#chatgpt-mermaid-\_r_4cb\_ .node ellipse,#chatgpt-mermaid-\_r_4cb\_ .node polygon,#chatgpt-mermaid-\_r_4cb\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4cb\_ .rough-node .label text,#chatgpt-mermaid-\_r_4cb\_ .node .label text,#chatgpt-mermaid-\_r_4cb\_ .image-shape .label,#chatgpt-mermaid-\_r_4cb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4cb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4cb\_ .rough-node .label,#chatgpt-mermaid-\_r_4cb\_ .node .label,#chatgpt-mermaid-\_r_4cb\_ .image-shape .label,#chatgpt-mermaid-\_r_4cb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4cb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4cb\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4cb\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4cb\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4cb\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4cb\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4cb\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4cb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4cb\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4cb\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4cb\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4cb\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4cb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4cb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4cb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4cb\_ .icon-shape,#chatgpt-mermaid-\_r_4cb\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4cb\_ .icon-shape p,#chatgpt-mermaid-\_r_4cb\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4cb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4cb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4cb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4cb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4cb\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4cb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4cb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4cb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4cb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4cb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4cb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4cb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4cb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4cb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4cb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4cb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4cb\_ .node rect,#chatgpt-mermaid-\_r_4cb\_ .node circle,#chatgpt-mermaid-\_r_4cb\_ .node ellipse,#chatgpt-mermaid-\_r_4cb\_ .node polygon,#chatgpt-mermaid-\_r_4cb\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4cb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4cb\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4cb\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4cb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4cb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Analyze workload contextRepeated eligible context?Ordinary inferenceAppend-only conversation?Evaluate automatic cachingEvaluate explicit stable prefixMultiple stability boundariesneeded?Layered breakpoint strategyRetain simpler strategyEvaluate actual usage andqualitySavings and constraintssatisfied?Progressive deploymentAdjust strategy or disableoptimizationNoYesYesNoYesNoYesNo

### **44.4 Architecture selection principle**

Prefer the simplest strategy that produces sufficient measurable reuse.

Do not introduce distributed coordination, multiple TTL layers and sophisticated cache registries if a single stable explicit breakpoint achieves the required results.

That follows the broader Universal Agent Harness design principle established in earlier lessons: reusable execution controls should not unnecessarily impose heavyweight distributed infrastructure.

## **45. Proposed production acceptance matrix**

Before introducing a new cache strategy into a production platform, the engineering team needs independently measurable evidence.

The following matrix is a proposed acceptance framework, not a set of official CCDV-P certification thresholds.

| Verification area          | Test scenario                            | Proposed acceptance criterion                   |
| -------------------------- | ---------------------------------------- | ----------------------------------------------- |
| Deterministic construction | Identical approved inputs                | Stable prefix fingerprints remain equal         |
| Dynamic suffix handling    | Change request-specific metadata         | Stable prefix unaffected                        |
| Tool contract integrity    | Reorder or change approved tools         | Detect intended prefix change                   |
| Model isolation            | Change model version                     | Do not assume prior cache reuse                 |
| Tenant isolation           | Attempt unauthorized document access     | Reject before provider dispatch                 |
| Cache eligibility          | Mark undersized fixture                  | Correctly identify lack of caching              |
| Cold creation              | First eligible controlled request        | Usage consistent with new creation              |
| Warm reuse                 | Repeat matching controlled requests      | Observe positive cache-read usage               |
| Incremental growth         | Append valid conversation content        | Account for read and newly written regions      |
| Lookback handling          | Exceed supported lookup distance         | Stable fallback anchor behaves as intended      |
| Mixed TTL                  | Use supported layered configuration      | Reconcile duration-specific creation usage      |
| Expiration                 | Introduce controlled inactivity          | Correctly classify possible recreation          |
| Budget enforcement         | Predicted hit becomes cold write         | Authorized reservation covers bounded charge    |
| Streaming interruption     | Interrupt response                       | Preserve known usage and reconciliation state   |
| Provider migration         | Change provider scope                    | Re-establish capabilities and cache assumptions |
| Quality evaluation         | Compare cached and uncached strategy     | Required quality metrics remain acceptable      |
| Security regression        | Inject unauthorized context              | No unauthorized dispatch                        |
| Policy update              | Publish revised authoritative policy     | New requests receive required policy version    |
| Latency evaluation         | Compare controlled cold and warm cohorts | Meet workload-specific latency SLO              |
| Financial evaluation       | Compare equivalent workloads             | Achieve approved positive net savings           |
| Incident observability     | Introduce dynamic prefix defect          | Detect and locate regression                    |
| Rollback                   | Revert cache-aware release               | Restore validated execution behavior            |

### **45.1 Acceptance criteria versus observations**

A production acceptance criterion may specify:

```
No unauthorized document inclusion
in any negative authorization test.
```

That is a deterministic control requirement.

A performance criterion may specify:

```
At least 70% cache-read input coverage
for the approved stable-document workload.
```

That is workload-specific and must be based on real measurements.

Do not impose the same target across unrelated workloads.

An intermittent investigation workload may have a legitimately lower reuse rate than a high-volume evaluation pipeline.

### **45.2 Evaluation experiment design**

A suitable production experiment compares a baseline and candidate strategy under comparable workload conditions.

| Baseline                            | Candidate                                 |
| ----------------------------------- | ----------------------------------------- |
| Existing validated context assembly | Cache-aware context assembly              |
| Existing cost accounting            | Duration-aware cache accounting           |
| Existing routing policy             | Same routing unless explicitly under test |
| Existing evaluation suite           | Same quality and safety suite             |
| Existing latency measurement        | Same measurement boundaries               |

The experiment should isolate cache optimization from other simultaneous changes wherever possible.

If the team changes the model, retrieval approach, prompt content and cache strategy together, attributing the resulting cost or quality difference to caching becomes difficult.

### **45.3 Release gate**

A candidate cache architecture should pass four independent gates.

**Quality gate**

Accepted outcomes and grounding remain within approved requirements.

**Security gate**

Authorization, isolation and data-handling requirements remain satisfied.

**Economic gate**

Actual net expenditure improves under the intended workload.

**Operational gate**

Latency, recovery behavior and diagnostic visibility satisfy operational requirements.

A failed mandatory gate blocks deployment even if the other measurements are favorable.

## **46. Universal Agent Harness — Cache-aware runtime design**

The earlier lessons described Universal Agent Harness as a reusable, model-agnostic execution foundation with a relatively lightweight kernel and provider-specific adapters.

Prompt caching should be introduced consistently with that architectural direction.

The following is a recommended design application, not a claim that the current Universal Agent Harness repository has been inspected or already implements these components.

### **46.1 Architectural objective**

The harness should provide sufficient abstractions for:

- Stable context assembly.
- Provider capability discovery.
- Provider-specific caching configuration.
- Cache-aware cost estimation.
- Actual usage settlement.
- Privacy-aware diagnostics.
- Optional fleet coordination.

It should not require every application to adopt the same TTL, provider or cache strategy.

### **46.2 Recommended responsibility allocation**

| Capability                           | Architectural boundary                  |
| ------------------------------------ | --------------------------------------- |
| Trusted execution identity           | Kernel or trusted runtime context       |
| Aggregate execution budget           | Kernel                                  |
| Mandatory authorization              | Kernel                                  |
| Context assembly contract            | Runtime context subsystem               |
| Stable context classification        | Application or context subsystem        |
| Cache policy selection               | Pinned execution configuration          |
| Claude-specific cache markers        | Anthropic provider adapter              |
| Provider token accounting            | Provider adapter                        |
| Provider-specific native diagnostics | Optional provider capability            |
| Cost settlement                      | Kernel ledger or authorized integration |
| Prefix fingerprinting                | Optional diagnostics subsystem          |
| Shared cache warm-up coordination    | Optional distributed infrastructure     |
| Workload quality validation          | Evaluation subsystem                    |

### **46.3 Proposed provider-neutral contracts**

```
from dataclasses import dataclassfrom enum import Enumclass CacheStrategy(Enum):    DISABLED = "disabled"    AUTOMATIC = "automatic"    EXPLICIT = "explicit"    LAYERED = "layered"@dataclass(frozen=True)class CacheCapabilities:    automatic: bool    explicit: bool    mixed_ttl: bool    supported_ttls: frozenset[str]    native_diagnostics: bool@dataclass(frozen=True)class CachePolicy:    strategy: CacheStrategy    stable_ttl: str | None    conversation_ttl: str | None    diagnostics_enabled: bool
```

These interfaces describe application intent and provider capabilities.

They do not expose Claude's `cache_control` structure directly as a universal runtime contract.

### **46.4 Context profile**

```
@dataclass(frozen=True)class ContextProfile:    profile_id: str    version: str    instructions_version: str    tool_catalog_version: str    context_builder_version: str    cache_policy: CachePolicy
```

The effective configuration can be pinned to an execution, subject to mandatory invalidation and current security policy.

### **46.5 Provider adapter contract**

```
from typing import Protocolclass ModelProvider(Protocol):    def cache_capabilities(        self,        model_id: str,    ) -> CacheCapabilities:        ...    def prepare_request(        self,        *,        execution_context,        context_profile,        messages,        tools,    ):        ...    async def invoke(        self,        prepared_request,        *,        deadline,    ):        ...    def normalize_usage(        self,        provider_response,    ):        ...
```

The adapter implementation owns provider-specific request construction.

The kernel should not need to understand the exact syntax used by Claude, OpenAI or another model provider to expose its caching capabilities.

### **46.6 Capability negotiation**

Suppose an application requests explicit layered caching with mixed TTLs.

The selected provider adapter reports:

```
Explicit caching: supported
Mixed TTL: unsupported
```

The harness should not silently claim that the requested strategy was applied.

It can:

| Policy               | Behavior                                     |
| -------------------- | -------------------------------------------- |
| Strict               | Reject unsupported configuration             |
| Approved degradation | Use a simpler validated strategy             |
| Disabled fallback    | Proceed uncached if budget and policy permit |

Which behavior is appropriate depends on the application configuration.

A provider fallback can also require a new cost reservation if its supported caching behavior differs.

### **46.7 Execution architecture**

\#chatgpt-mermaid-\_r_4dt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4dt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4dt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4dt\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4dt\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4dt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4dt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4dt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4dt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4dt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4dt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4dt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4dt\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4dt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4dt\_ p{margin:0;}#chatgpt-mermaid-\_r_4dt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4dt\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4dt\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4dt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4dt\_ .label text,#chatgpt-mermaid-\_r_4dt\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4dt\_ .node rect,#chatgpt-mermaid-\_r_4dt\_ .node circle,#chatgpt-mermaid-\_r_4dt\_ .node ellipse,#chatgpt-mermaid-\_r_4dt\_ .node polygon,#chatgpt-mermaid-\_r_4dt\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4dt\_ .rough-node .label text,#chatgpt-mermaid-\_r_4dt\_ .node .label text,#chatgpt-mermaid-\_r_4dt\_ .image-shape .label,#chatgpt-mermaid-\_r_4dt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4dt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4dt\_ .rough-node .label,#chatgpt-mermaid-\_r_4dt\_ .node .label,#chatgpt-mermaid-\_r_4dt\_ .image-shape .label,#chatgpt-mermaid-\_r_4dt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4dt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4dt\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4dt\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4dt\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4dt\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4dt\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4dt\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4dt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4dt\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4dt\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4dt\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4dt\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4dt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4dt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4dt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4dt\_ .icon-shape,#chatgpt-mermaid-\_r_4dt\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4dt\_ .icon-shape p,#chatgpt-mermaid-\_r_4dt\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4dt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4dt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4dt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4dt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4dt\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4dt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4dt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4dt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4dt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4dt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4dt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4dt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4dt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4dt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4dt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4dt\_ .node rect,#chatgpt-mermaid-\_r_4dt\_ .node circle,#chatgpt-mermaid-\_r_4dt\_ .node ellipse,#chatgpt-mermaid-\_r_4dt\_ .node polygon,#chatgpt-mermaid-\_r_4dt\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4dt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4dt\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4dt\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4dt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4dt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Agent objectiveExecution kernelTrusted runtime contextContext plannerApplication context providerVersioned tools andinstructionsProvider capabilitynegotiationCache-aware requestpreparationConservative cost estimateAtomic budget reservationProvider adapterUsage normalizationLedger settlementDiagnostic eventsAgent protocol handling

### **46.8 Why cache state should not become agent state**

The authoritative agent state may include:

- Current execution objective.
- Completed tool operations.
- Pending approvals.
- Durable conversation context.
- Remaining execution budget.
- Checkpoint metadata.

Provider cache availability is different.

It is an external optimization condition that can change without altering the logical agent state.

A recovered agent must remain capable of resuming correctly even if all provider cache entries have expired.

This connects directly to Lesson 1.4's durable execution and checkpoint recovery.

### **46.9 Proposed harness events**

```
event: model_attempt_completed

run_id: run-001
attempt_id: attempt-004

provider: anthropic
model: approved-model-version

context_profile: banking-refund
context_profile_version: "3.2"

cache:
  strategy: explicit
  policy_version: "1.1"
  intended_ttl: 5m
  read_tokens: 30000
  write_tokens_5m: 10000
  write_tokens_1h: 0

usage:
  ordinary_input_tokens: 2000
  output_tokens: 1000

accounting:
  price_version: illustrative-v1
  modeled_cost_usd: "0.0675"

diagnostics:
  comparison_status: inconclusive
```

This is a synthetic internal event schema, not an official provider event.

It supports cost and observability requirements without embedding complete prompts in the event payload.

### **46.10 Harness engineering anti-pattern**

Avoid the following dependency direction:

```
Universal Agent Harness kernel
    imports Claude cache-specific implementation
    assumes every provider supports cache_control
    requires a distributed cache coordinator
```

That couples the kernel to one provider and unnecessarily increases infrastructure requirements.

Prefer:

```
Universal Agent Harness kernel
    depends on provider-neutral execution contracts

Anthropic adapter
    implements Claude-specific cache behavior

Optional optimization services
    provide additional fleet coordination
```

The provider-managed prompt cache remains an external service capability.

## **47. CoreBase DevFlow — Cache-aware engineering workflows**

CoreBase DevFlow applies specification-driven engineering practices to software delivery.

Prompt caching is particularly relevant because coding agents frequently receive substantial repeated project context.

As with Universal Agent Harness, the following is a proposed architectural application based on our earlier teaching examples, not a verified description of the current repository.

### **47.1 Repeated context in coding agents**

A coding agent may repeatedly receive:

| Context component                    | Stability             |
| ------------------------------------ | --------------------- |
| Organizational engineering standards | Release-scoped        |
| Project architecture guidelines      | Version-scoped        |
| Repository instructions              | Revision-scoped       |
| Tool definitions                     | Configuration-scoped  |
| Feature specification                | Task-scoped           |
| Acceptance criteria                  | Task-scoped           |
| Current source code                  | Worktree-state-scoped |
| Test failures                        | Invocation-scoped     |
| Build output                         | Invocation-scoped     |

A significant portion of this context can remain stable during the implementation of a feature.

However, current source code and test evidence can change after every coding operation.

### **47.2 Specification-driven context architecture**

\#chatgpt-mermaid-\_r_4eb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4eb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4eb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4eb\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4eb\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4eb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4eb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4eb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4eb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4eb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4eb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4eb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4eb\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4eb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4eb\_ p{margin:0;}#chatgpt-mermaid-\_r_4eb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4eb\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4eb\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4eb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4eb\_ .label text,#chatgpt-mermaid-\_r_4eb\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4eb\_ .node rect,#chatgpt-mermaid-\_r_4eb\_ .node circle,#chatgpt-mermaid-\_r_4eb\_ .node ellipse,#chatgpt-mermaid-\_r_4eb\_ .node polygon,#chatgpt-mermaid-\_r_4eb\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4eb\_ .rough-node .label text,#chatgpt-mermaid-\_r_4eb\_ .node .label text,#chatgpt-mermaid-\_r_4eb\_ .image-shape .label,#chatgpt-mermaid-\_r_4eb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4eb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4eb\_ .rough-node .label,#chatgpt-mermaid-\_r_4eb\_ .node .label,#chatgpt-mermaid-\_r_4eb\_ .image-shape .label,#chatgpt-mermaid-\_r_4eb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4eb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4eb\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4eb\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4eb\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4eb\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4eb\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4eb\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4eb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4eb\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4eb\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4eb\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4eb\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4eb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4eb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4eb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4eb\_ .icon-shape,#chatgpt-mermaid-\_r_4eb\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4eb\_ .icon-shape p,#chatgpt-mermaid-\_r_4eb\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4eb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4eb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4eb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4eb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4eb\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4eb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4eb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4eb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4eb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4eb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4eb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4eb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4eb\_ .node rect,#chatgpt-mermaid-\_r_4eb\_ .node circle,#chatgpt-mermaid-\_r_4eb\_ .node ellipse,#chatgpt-mermaid-\_r_4eb\_ .node polygon,#chatgpt-mermaid-\_r_4eb\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4eb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4eb\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4eb\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4eb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4eb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Approved engineeringstandardsContext assemblyVersioned architecturedecisionsFeature specificationAcceptance criteriaCurrent worktree evidenceLatest test and build outputStable instruction andspecification prefixDynamic implementationevidenceCache-aware providerrequestCoding agentRepository changesIndependent verification

The coding agent can reuse stable context while the runtime continually refreshes current repository evidence.

### **47.3 Context identity for engineering artifacts**

A useful context manifest may include:

```
context_profile:
  project: corebase-devflow

  engineering_standards_version: "2.0"

  architecture:
    adr_revision: "verified-revision"

  specification:
    feature_id: FEATURE-123
    specification_version: "1.4"

  repository:
    base_commit: "verified-commit-id"
    worktree_id: "isolated-worker-07"

  cache:
    strategy: layered
    stable_ttl: 1h
    conversation_ttl: 5m

  dynamic_context:
    - current_file_contents
    - git_diff
    - latest_test_results
    - unresolved_build_errors
```

Actual commit identifiers and project versions must come from the authoritative repository and artifact registry.

The values shown are examples.

### **47.4 The stale repository-context failure**

Suppose a coding agent initially receives the following function:

```
def refund_limit():    return 500
```

The agent modifies it during implementation:

```
def refund_limit():    return 1000
```

If the next prompt still contains the earlier source snapshot, the model may reason about obsolete code.

The issue is not that Claude's prompt cache returned the wrong representation.

The application supplied an outdated repository state.

The context builder must distinguish:

- Immutable reference artifacts.
- Versioned repository instructions.
- Current worktree content.
- Historical implementation evidence.

Prompt caching cannot repair stale application data.

### **47.5 Parallel coding-agent fleet**

Assume CoreBase DevFlow assigns ten agents to separate implementation tasks.

They may share:

- Approved engineering standards.
- Base repository architecture.
- Standard verification instructions.
- Common authorized tool contracts.

They must not indiscriminately share:

- Private worktree modifications.
- Task-specific secrets.
- Another worker's unresolved state.
- Unauthorized repository content.
- Unverified implementation assumptions.

A stable shared prefix can be useful, but each worker still requires isolated dynamic context.

**Shared engineering context**

Approved standards · Base architecture · Stable tool catalog

Worker A

API implementation

Worker B

Database adapter

Worker C

Verification tests

Worktree A

Isolated state

Worktree B

Isolated state

Worktree C

Isolated state

**Independent verification and controlled merge**

Shared authorized static context does not imply shared mutable engineering state.

### **47.6 Context compaction during long coding sessions**

A coding session may accumulate:

- Several failed implementation attempts.
- Compiler messages.
- Large test logs.
- Tool responses.
- Architectural discussions.
- Partial code changes.

Retaining all of that context merely because it is cached is not necessarily efficient.

A controlled compaction operation should preserve:

| Required retained information | Reason                               |
| ----------------------------- | ------------------------------------ |
| Current feature objective     | Maintain task alignment              |
| Approved specification        | Preserve scope                       |
| Acceptance criteria           | Preserve definition of done          |
| Current repository revision   | Establish authoritative source state |
| Completed implementation work | Avoid duplicate effort               |
| Known defects                 | Preserve investigation progress      |
| Security constraints          | Prevent unsafe recovery              |
| Pending verification          | Avoid false completion               |

Detailed build logs can often remain in external engineering artifacts and be retrieved when required.

The summary should reference authoritative evidence rather than become a replacement for that evidence.

### **47.7 Cache-aware CI/CD verification**

CoreBase DevFlow could add prompt-context checks to its engineering pipeline.

| Verification step                 | Purpose                                           |
| --------------------------------- | ------------------------------------------------- |
| Serialize identical context twice | Establish determinism                             |
| Change dynamic request metadata   | Verify stable-prefix independence                 |
| Update project specification      | Verify deliberate version change                  |
| Change worktree files             | Verify dynamic evidence refresh                   |
| Change authorized tool catalog    | Verify corresponding context mutation             |
| Attempt cross-worktree access     | Verify isolation                                  |
| Compare historical cost profiles  | Detect cache-related regressions                  |
| Run quality regression suite      | Verify optimization preserves acceptance criteria |

These controls establish that cache optimization behaves consistently with specification-driven engineering.

### **47.8 Proposed engineering optimization report**

A completed DevFlow task could produce a report such as:

```
engineering_execution_report:
  feature_id: FEATURE-123

  context:
    profile_version: "1.4"
    compactions: 1
    stable_prefix_changes: 0

  execution:
    model_attempts: 18
    tool_invocations: 42

  cache:
    total_input_tokens: 720000
    cache_read_tokens: 560000
    cache_write_tokens: 50000
    ordinary_input_tokens: 110000

  quality:
    acceptance_tests_passed: true
    independent_review_required: true
```

These numbers are synthetic examples.

In a production report, the execution values should originate from actual model usage, tool telemetry and verified test artifacts.

### **47.9 Connection to Domain 8**

We will revisit these mechanisms during Domain 8 — Agent Fleet Operations for Software Delivery.

Prompt caching provides an economic optimization for shared context. Domain 8 will add the more comprehensive operational mechanisms governing isolated Git worktrees, parallel coding-agent execution, independent verification and controlled merge workflows.

# **Part VIII — Professional Engineering and Examination Insights**

## **48. Architecture Decision Record**

### **ADR-D6-003 — Adopt cache-aware context assembly and provider-specific prompt caching**

| Attribute       | Value                                                              |
| --------------- | ------------------------------------------------------------------ |
| Status          | Proposed                                                           |
| Domain          | Cost and Latency Optimization                                      |
| Scope           | Universal Agent Harness and enterprise agent applications          |
| Related lessons | 1.6, 2.1, 3.2, 6.1, 6.2, 6.3                                       |
| Decision owners | Platform engineering, application engineering, FinOps and security |

### **48.1 Context**

Production agent executions repeatedly submit substantial model-facing context, including instructions, tool definitions, reference documents and conversation history.

This creates repeated input expenditure and potentially increases prefill latency.

Provider-managed prompt caching offers a mechanism to reduce repeated processing.

However, caching introduces:

- Model-specific configuration and pricing.
- Prefix identity and versioning requirements.
- Expiration and uncertain availability.
- Additional cache creation charges.
- Potential data-handling restrictions.
- Diagnostic and accounting complexity.

The architecture must optimize expenditure without weakening existing execution controls.

### **48.2 Decision drivers**

| Driver              | Requirement                                       |
| ------------------- | ------------------------------------------------- |
| Cost efficiency     | Reduce expenditure per accepted outcome           |
| Runtime reliability | Remain correct on cache misses                    |
| Security            | Preserve current authorization and data isolation |
| Context integrity   | Maintain approved instructions and evidence       |
| Maintainability     | Avoid provider coupling in the kernel             |
| Observability       | Measure actual reuse and diagnose regressions     |
| Compatibility       | Support model and deployment differences          |
| Simplicity          | Avoid unnecessary distributed infrastructure      |

### **48.3 Alternative A — Do not introduce cache-aware architecture**

The application continues submitting ordinary model requests without explicitly optimizing prompt reuse.

Advantages include minimal implementation complexity and fewer provider-specific configuration requirements.

Disadvantages include potentially significant repeated input processing and the absence of structured cache diagnostics.

This may remain appropriate for workloads with small or highly variable prompts.

### **48.4 Alternative B — Enable automatic caching universally**

The application applies automatic caching to every supported request.

Advantages include straightforward integration and effective reuse for suitable growing conversations.

Disadvantages include limited control over changing suffixes, mixed context lifetimes and sensitive context boundaries.

This is insufficient as a universal enterprise policy.

### **48.5 Alternative C — Cache-aware context planning with provider adapters**

The runtime classifies context according to stability, scope, freshness and permitted caching behavior.

It then selects a suitable provider-specific strategy.

This architecture supports disabled, automatic, explicit and layered caching.

It also integrates conservative budget reservation, normalized usage and diagnostic telemetry.

### **48.6 Alternative D — Centralized distributed cache-coordination platform**

A dedicated service manages extensive prefix registries, warming schedules and fleet coordination.

This can improve efficiency for certain large, highly parallel fleets.

However, it introduces additional distributed state, operational dependencies and failure modes.

It also cannot guarantee the existence of provider-managed entries.

This alternative may be appropriate as an optional infrastructure capability after measurable need has been established.

### **48.7 Alternative comparison**

| Criterion                         | A: No optimization | B: Automatic only | C: Cache-aware planning | D: Central coordination |
| --------------------------------- | ------------------ | ----------------- | ----------------------- | ----------------------- |
| Implementation simplicity         | High               | High              | Moderate                | Low                     |
| Workload flexibility              | Low                | Moderate          | High                    | High                    |
| Provider abstraction              | High               | Moderate          | High                    | Depends on design       |
| Fine-grained context policy       | Limited            | Limited           | Strong                  | Strong                  |
| Diagnostic potential              | Limited            | Moderate          | Strong                  | Strong                  |
| Fleet coordination                | None               | None              | Optional                | Extensive               |
| Additional operational complexity | Low                | Low               | Moderate                | High                    |

### **48.8 Decision**

Adopt Alternative C as the proposed foundational architecture.

Use automatic caching for suitable append-only sessions and explicit stable-prefix caching for repeated fixed-context workloads.

Introduce layered caching only where multiple meaningful stability boundaries exist.

Keep fleet-wide warming and coordination optional, introducing them when actual measurements establish their value.

### **48.9 Architectural consequences**

Positive consequences:

- More predictable prompt construction.
- Better reuse of stable authorized context.
- Provider-specific capabilities remain behind adapters.
- More accurate token and financial accounting.
- Improved diagnostic visibility.

Negative consequences:

- Additional context metadata and configuration.
- More complicated testing requirements.
- Potential cold-start expenditure after releases.
- Need to maintain provider capability profiles.
- Increased responsibility for data-handling review.

### **48.10 Non-negotiable constraints**

Cache optimization must not:

- Bypass authorization.
- Retain obsolete mandatory policy.
- Remove required evidence.
- Weaken quality gates.
- Assume predicted cache hits are guaranteed.
- Make durable agent recovery dependent on external cache availability.

### **48.11 Verification requirements**

The decision should be promoted from proposed to accepted only after representative live experiments demonstrate the required quality, security, cost and latency outcomes.

The 15 local tests provide useful implementation evidence but are insufficient to approve the production architecture independently.

## **49. Common engineering anti-patterns**

### **49.1 Anti-pattern — Caching everything**

The application marks the entire request as cacheable without analyzing which portions change.

Consequences may include repeated creation charges and little reuse.

**Correction:** classify context and place boundaries where meaningful reuse can occur.

### **49.2 Anti-pattern — Dynamic metadata in a stable prefix**

```
system = (    f"Request ID: {request_id}\n"    + STABLE_INSTRUCTIONS)
```

The early request identifier changes on every invocation.

**Correction:** retain operational identifiers in tracing metadata and move necessary dynamic model context outside the intended stable prefix.

### **49.3 Anti-pattern — Assuming every marked prefix is cached**

The engineer enables `cache_control` and treats a successful API response as proof of caching.

**Correction:** inspect actual cache-related usage and applicable eligibility requirements.

### **49.4 Anti-pattern — Treating cache creation as failure**

The first request in a new context profile naturally requires creation if caching is eligible.

**Correction:** distinguish expected cold writes from unexpected repeated creation.

### **49.5 Anti-pattern — Measuring request hits alone**

A request that reads 1,000 cached tokens and processes 100,000 ordinary tokens may count as a request-level hit.

**Correction:** also measure token coverage and financial savings.

### **49.6 Anti-pattern — Reserving only expected warm cost**

The runtime predicts a cache hit and admits work that cannot afford a cold write.

**Correction:** use conservative bounded reservations and reconcile actual usage.

### **49.7 Anti-pattern — Selecting TTL from total fleet traffic**

The fleet processes many requests, so the developer assumes every prefix remains warm.

**Correction:** analyze interarrival patterns within the actual model, scope and prefix cohorts.

### **49.8 Anti-pattern — Keeping obsolete policies warm**

An application delays a mandatory policy update because changing the prompt would create new cache entries.

**Correction:** use authoritative current policy regardless of cache impact.

### **49.9 Anti-pattern — Forcing one model to preserve reuse**

A model remains selected even when the task exceeds its validated capabilities.

**Correction:** apply eligibility and quality constraints before cache-aware ranking.

### **49.10 Anti-pattern — Immediate retries after cache misses**

A developer repeats an otherwise successful request simply because the first invocation did not read from cache.

This creates additional paid work.

**Correction:** treat cache misses as an economic observation rather than an API failure requiring automatic retry.

### **49.11 Anti-pattern — Treating all cache reads as a fixed financial discount**

The cost calculator assumes every model uses the same cache-read multiplier.

**Correction:** maintain model-specific versioned pricing.

### **49.12 Anti-pattern — Confusing cached tokens with removed tokens**

The runtime believes that a 100,000-token cached prefix no longer occupies logical context capacity.

**Correction:** distinguish context volume from billed processing categories.

### **49.13 Anti-pattern — Simplifying structured assistant messages**

The application reconstructs prior history using only displayed text, dropping provider-specific content blocks.

**Correction:** preserve valid provider message structure throughout continuation.

### **49.14 Anti-pattern — Assuming local readiness proves provider availability**

A distributed coordinator records that one worker started responding and marks the cache as guaranteed warm.

**Correction:** treat readiness as a scheduling hint and inspect actual subsequent usage.

### **49.15 Anti-pattern — Unbounded warming**

The application continuously sends artificial requests to keep every prefix available.

**Correction:** evaluate warm-up expenditure against expected future reuse.

### **49.16 Anti-pattern — Logging raw prompts to investigate every miss**

The application captures confidential business records and employee conversations in ordinary operational logs.

**Correction:** use minimized diagnostics, protected fingerprints, controlled access and appropriate retention policies.

### **49.17 Anti-pattern — Treating application fingerprints as provider cache keys**

Identical local fingerprints are interpreted as proof that Claude must reuse an entry.

**Correction:** use fingerprints to locate application-level changes and use provider usage to establish actual reuse.

### **49.18 Anti-pattern — Optimizing cache coverage at the expense of useful context**

The application deliberately retains massive irrelevant context because it is already warm.

**Correction:** evaluate relevance, context limits, latency, cost and outcome quality together.

### **49.19 Anti-pattern — Claiming local simulation verifies real provider performance**

A deterministic simulator reports 100% expected reuse in a synthetic scenario, which is then presented as actual production performance.

**Correction:** distinguish unit tests, synthetic models, live integration experiments and production evidence.

### **49.20 Engineering anti-pattern summary**

| Failure of reasoning                         | Correct engineering principle            |
| -------------------------------------------- | ---------------------------------------- |
| Cache hit means correctness                  | Validate outcomes independently          |
| Cache retention means freshness              | Retrieve authoritative current evidence  |
| Cache locality means authorization           | Apply independent access controls        |
| Expected warm cost means maximum cost        | Reserve conservative bounded expenditure |
| High hit rate means good economics           | Measure token-weighted net savings       |
| Local simulation means provider verification | Run controlled live experiments          |

## **50. CCDV-P examination insights**

The following are original professional-level scenario explanations aligned with the lesson's skill area. They are not actual examination questions.

### **50.1 Scenario — A 100,000-token system prompt rarely achieves reuse**

An enterprise assistant sends a large reference document on every request. Prompt caching is enabled, but cache creation remains high.

The developer discovers that each system prompt begins with a unique request identifier.

The most appropriate action is to stabilize the prompt prefix and move request-specific metadata outside the cache boundary.

Increasing TTL does not address the root cause because the prefix itself differs.

### **50.2 Scenario — Automatic caching performs poorly for independent document queries**

A document-analysis service receives unrelated questions against a fixed document. Automatic caching places its boundary after the changing question.

The developer should evaluate an explicit breakpoint immediately after the stable authorized document.

This preserves the reusable prefix without requiring the changing question to match.

### **50.3 Scenario — Cache reads and writes appear in the same invocation**

An engineer assumes the cache is malfunctioning because the response contains both cache creation and cache-read usage.

This conclusion is incorrect.

The request may have reused an earlier prefix while creating a new extension.

The developer should inspect the usage proportions and intended breakpoint structure.

### **50.4 Scenario — Five-minute cache repeatedly expires**

A workflow spends approximately 15 minutes waiting for a human approval between eligible requests.

The developer should evaluate a longer supported TTL using the actual interarrival distribution and write/read economics.

Increasing TTL may be appropriate, but only if the expected subsequent reuse justifies the additional creation expenditure and the data-handling policy permits it.

### **50.5 Scenario — A new tool release increases cost**

A tool catalog update changes the descriptions of several tools.

After deployment, cache reads drop across many workflows.

Because tools precede system and message content in Claude's caching hierarchy, the change can invalidate downstream reuse.

The engineer should recognize this as an expected cold-start consequence of the release, while checking whether repeated creation persists beyond initial warming.

### **50.6 Scenario — Parallel agents produce repeated cache writes**

A supervisor dispatches 100 requests using the same stable prefix at the same moment.

Each request may begin before the initial cache entry is available.

A suitable engineering response is to evaluate bounded warm-up coordination or staggered fan-out.

The application must still respect overall latency and budget requirements.

### **50.7 Scenario — A shorter model context is more expensive**

A runtime repeatedly compacts long conversation history, even when the existing history remains warm.

Each compaction creates a new summary and changes part of the cached prefix.

The developer should compare compaction cost, recreation expenditure and future input savings over the expected remaining execution horizon.

Compaction must also preserve quality and authoritative state.

### **50.8 Scenario — Tenant budget is exceeded after cache expiration**

A model invocation was admitted based on its expected cache-read cost.

The entry expired and the provider created a new entry, causing a substantially higher charge.

The correct architectural change is to reserve against a conservative bounded cold path before dispatch and settle actual usage afterward.

### **50.9 Scenario — Cache hit rate is high but savings are low**

The dashboard reports an 85% request-level hit rate.

Most hits involve very small reusable prefixes, while large dynamic prompts and outputs dominate expenditure.

The developer should examine token-weighted cache coverage, actual input savings and cost per accepted outcome.

### **50.10 Scenario — Policy update invalidates a profitable cache**

A banking policy changes and must be immediately applied to new investigations.

The platform team suggests retaining the previous policy until the cache naturally expires.

This is inappropriate.

Use the authoritative policy version and accept the necessary cache invalidation.

### **50.11 Scenario — Model escalation loses cache locality**

A lower-cost model fails an independent acceptance check.

A stronger eligible model is available but has a cold cache.

The developer should perform the authorized escalation when required and affordable.

Preserving cache locality must not override the quality gate.

### **50.12 Scenario — Native diagnostics reports no divergence but no reads**

Two opted-in diagnostic requests appear structurally consistent, but the later invocation has no cache-read usage.

The engineer should investigate cache eligibility, expiry, timing and applicable provider availability.

Structural equality alone does not guarantee that a provider-side entry remains available.

### **50.13 Scenario — Missing cache diagnostic comparison**

The provider reports that the previous message fingerprint is unavailable.

The correct interpretation is that the comparison could not be established.

It is not proof that the prompt changed.

### **50.14 Scenario — Cached confidential context**

An application uses a shared provider workspace across multiple business tenants.

A developer assumes provider-managed caching enforces tenant-level access permissions.

The appropriate correction is to implement independent tenant-scoped authorization and context assembly, verifying the provider's actual isolation and data-handling capabilities.

### **50.15 Scenario — Cache-aware batch processing**

An enterprise groups thousands of batch requests around a fixed authorized document.

The developer expects every batch item after the first to achieve a cache hit.

Because batch scheduling can be asynchronous and unordered, that reuse is not guaranteed.

Measure actual usage and consider the supported TTL and pricing combination.

### **50.16 Examination reasoning matrix**

| Scenario clue                 | Preferred engineering action       | Avoid                                  |
| ----------------------------- | ---------------------------------- | -------------------------------------- |
| Changing timestamps           | Stabilize prefix                   | Increase TTL indiscriminately          |
| Growing conversation          | Preserve valid append-only history | Rebuild earlier messages unnecessarily |
| Independent dynamic questions | Explicit stable boundary           | Cache changing suffix blindly          |
| High creation expenditure     | Diagnose write frequency           | Assume all writes indicate failure     |
| Long inactivity               | Evaluate TTL economics             | Select longest TTL automatically       |
| Cache miss after model switch | Recognize separate cache locality  | Assume cross-model reuse               |
| Large tool catalog            | Compare total context economics    | Maximize cached tool volume            |
| Expensive compaction          | Evaluate future-call horizon       | Compact solely by arbitrary frequency  |
| Parallel cold starts          | Evaluate bounded coordination      | Guarantee cache warming                |
| Low financial savings         | Inspect token-weighted usage       | Rely on request hit rate               |
| Sensitive context             | Apply authorized caching policy    | Treat provider cache as access control |
| Budget exhaustion             | Enforce bounded admission          | Depend on expected warm pricing        |
| Changed policy                | Use authoritative content          | Preserve stale prefix                  |
| Inconclusive diagnostics      | Collect additional evidence        | Invent a root cause                    |

### **50.17 The CCDV-P developer mindset**

Professional examination scenarios frequently distinguish between a superficially attractive optimization and a production-correct engineering decision.

For this lesson, the appropriate reasoning sequence is:

\#chatgpt-mermaid-\_r_4g3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4g3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4g3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4g3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4g3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4g3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4g3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4g3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4g3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4g3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4g3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4g3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4g3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4g3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4g3\_ p{margin:0;}#chatgpt-mermaid-\_r_4g3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4g3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4g3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4g3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4g3\_ .label text,#chatgpt-mermaid-\_r_4g3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4g3\_ .node rect,#chatgpt-mermaid-\_r_4g3\_ .node circle,#chatgpt-mermaid-\_r_4g3\_ .node ellipse,#chatgpt-mermaid-\_r_4g3\_ .node polygon,#chatgpt-mermaid-\_r_4g3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4g3\_ .rough-node .label text,#chatgpt-mermaid-\_r_4g3\_ .node .label text,#chatgpt-mermaid-\_r_4g3\_ .image-shape .label,#chatgpt-mermaid-\_r_4g3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4g3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4g3\_ .rough-node .label,#chatgpt-mermaid-\_r_4g3\_ .node .label,#chatgpt-mermaid-\_r_4g3\_ .image-shape .label,#chatgpt-mermaid-\_r_4g3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4g3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4g3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4g3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4g3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4g3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4g3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4g3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4g3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4g3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4g3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4g3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4g3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4g3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4g3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4g3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4g3\_ .icon-shape,#chatgpt-mermaid-\_r_4g3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4g3\_ .icon-shape p,#chatgpt-mermaid-\_r_4g3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4g3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4g3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4g3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4g3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4g3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4g3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4g3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4g3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4g3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4g3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4g3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4g3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4g3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4g3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4g3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4g3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4g3\_ .node rect,#chatgpt-mermaid-\_r_4g3\_ .node circle,#chatgpt-mermaid-\_r_4g3\_ .node ellipse,#chatgpt-mermaid-\_r_4g3\_ .node polygon,#chatgpt-mermaid-\_r_4g3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4g3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4g3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4g3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4g3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4g3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Establish business andsecurity requirementsIdentify stable authorizedcontextSelect supported cachestrategyEstimate cold and warmeconomicsReserve bounded executioncostExecute and collect actualusageEvaluate quality and latencyDiagnose unexpected cachebehaviorOptimize using measuredevidence

The answer that maximizes cache hits is not necessarily the answer that produces the best production system.

## **51. Official technical references and comprehensive lesson summary**

### **51.1 Primary technical references**

| Resource                                                                                                                            | Relevance                                                                                     |
| ----------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------- |
| [Claude Prompt Caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching?utm_source=chatgpt.com)                | Cache mechanics, breakpoint placement, TTL, eligibility and invalidation                      |
| [Claude API Pricing](https://platform.claude.com/docs/en/about-claude/pricing?utm_source=chatgpt.com)                               | Model-specific ordinary input, output, cache creation and cache-read charges                  |
| [Claude Cache Diagnostics](https://platform.claude.com/docs/en/build-with-claude/cache-diagnostics?utm_source=chatgpt.com)          | Native request-comparison diagnostics                                                         |
| [Claude Token Counting](https://platform.claude.com/docs/en/build-with-claude/token-counting?utm_source=chatgpt.com)                | Provider-supported input token estimation                                                     |
| [Tool Use with Prompt Caching](https://platform.claude.com/docs/en/agents-and-tools/tool-use/prompt-caching?utm_source=chatgpt.com) | Tool-related cache behavior; consult the current documentation navigation if the path changes |
| [Claude Batch Processing](https://platform.claude.com/docs/en/build-with-claude/batch-processing?utm_source=chatgpt.com)            | Asynchronous workload optimization                                                            |
| [Claude Platform Documentation](https://platform.claude.com/docs?utm_source=chatgpt.com)                                            | Current model, provider and SDK capability references                                         |

The prompt caching, pricing and native cache diagnostics documentation were directly consulted for this lesson. The remaining links are related technical reading.

### **51.2 Important formulas**

| Formula                                               | Purpose                                 |
| ----------------------------------------------------- | --------------------------------------- |
| \\(T=I+W_5+W\_{60}+R\\)                               | Total submitted input accounting        |
| \\(C=IP_i+W_5P_5+W\_{60}P\_{60}+RP_r+OP_o\\)          | Model charge when prices are per token  |
| \\(n>(w-r)/(1-r)\\)                                   | Minimum profitable reuse horizon        |
| \\(h>(w-1)/(w-r)\\)                                   | Prefix hit-rate financial break-even    |
| \\(h(T)\approx1-e^{-\lambda T}\\)                     | Idealized sliding-TTL reuse probability |
| \\(\bar c=(1-h)w+hr\\)                                | Expected relative prefix cost           |
| \\(\sum R/\sum(I+W+R)\\)                              | Cache-read coverage                     |
| \\(\sum R/\sum(R+W)\\)                                | Cache-attributed reuse ratio            |
| \\(1-C\_{\text{actual input}}/C\_{\text{baseline}}\\) | Net input cost saving                   |

### **51.3 Cache economics at a glance**

Illustrative pricing assumptions used throughout the lesson

5-minute write

# **1.25×**

Ordinary input price

1-hour write

# **2.00×**

Ordinary input price

Cache read

# **0.10×**

Ordinary input price

5-minute break-even

# **2 accesses**

One write and one read

1-hour break-even

# **3 accesses**

One write and two reads

Six-call workflow saving

# **56.5%**

Under the synthetic Section 20 workload

These are teaching assumptions and derived results, not universal model prices or live performance guarantees.

### **51.4 The complete professional engineering mental model**

Prompt caching is one component of a continuous, governed inference optimization lifecycle.

### **51.5 Integration of Lessons 6.1–6.3**

The three lessons now form a coherent cost engineering framework.

Lesson 6.1

**Fleet Cost Modeling, Forecasts and Tenant Budgets**

Establish expenditure visibility, forecasting, attribution and spending authority.

Lesson 6.2

**Model Routing, Cascades and Batch Economics**

Avoid unnecessarily expensive execution and select economical recovery and scheduling paths.

Lesson 6.3

**Prompt Cache Strategy and Cache Diagnostics**

Avoid unnecessarily repeated input processing while preserving context correctness.

Lesson 6.4

**TTFT, End-to-End Latency and Parallel Execution**

Optimize elapsed execution time and resource utilization while satisfying service-level objectives.

### **51.6 Final engineering principles**

The essential lessons from this comprehensive chapter are:

1. Prompt caching reuses input processing, not final answers.
2. A reusable cache entry represents a cumulative prefix.
3. Stable instructions and authorized tool definitions should be constructed deterministically.
4. Dynamic context should remain outside stable boundaries where semantics permit.
5. Cache lifetimes and pricing must be selected using workload economics.
6. Cache reads do not remove logical context-window consumption.
7. A high request-hit rate does not necessarily imply significant financial savings.
8. Partial cache reuse and incremental cache creation are legitimate outcomes.
9. Cache locality can influence model routing but must not override mandatory eligibility.
10. Compaction must balance context quality, future execution cost and cache recreation.
11. Parallel worker coordination can reduce repeated cold writes but introduces scheduling trade-offs.
12. Provider cache availability is not durable agent state.
13. Tenant authorization and evidence freshness remain independently enforced.
14. Budget reservations must remain valid even when predicted cache hits fail.
15. Local simulation, provider integration experiments and production verification provide different levels of evidence.

### **51.7 Implementation evidence and limitations**

This lesson covers all eight planned thematic parts and 51 numbered sections, following the technical chapter structure of your uploaded Lessons 2.1 and 2.2.

The locally executed simulator, financial accounting and fingerprinting tests passed **15 out of 15 tests**.

The live Claude SDK examples, extended prompt builder, enterprise architectures and project-specific interfaces are instructional designs. They were not tested against a live Claude deployment or inspected project repositories.

All financial examples, incident data, latency illustrations and workload volumes are synthetic unless explicitly identified as local test results.

The offline reference documents were used as teaching and structural models. No Markdown download has been created, in accordance with your request. The chapter targets their substantive depth rather than padding the content to an exact 2,000-line count.

# **CCDV-P learning progress**

Overall curriculum position

# **37/54 · 68.5%**

Sequential roadmap position, assuming preceding curriculum units have been covered. This does not independently establish mastery of every previous unit.

### **Domain 6 — Cost and Latency Optimization at Scale**

**75%**

**6.1 — Fleet Cost Modeling, Forecasts and Tenant Budgets**

Cost architecture and financial governance

**6.2 — Model Routing, Cascades and Batch Economics**

Quality-aware execution optimization

**6.3 — Prompt Cache Strategy and Cache Diagnostics**

Comprehensive deep dive · 51 sections · 15 local tests passed

**6.4 — TTFT, End-to-End Latency and Parallel Execution**

Next professional deep dive

**L06 — Cost and Latency Benchmark**

Integrated engineering lab combining Lessons 6.1–6.4

## **Next: Lesson 6.4 — TTFT, End-to-End Latency and Parallel Execution**

The next comprehensive chapter will cover prefill and decoding latency, TTFT, time per output token, streaming semantics, latency percentiles, queueing theory, Little's Law, critical-path analysis, asynchronous Python, structured concurrency, bounded parallel execution, straggler management, speculative execution trade-offs, load testing, latency diagnostics and production SLO engineering.

It will continue the same eight-part deep-dive standard, including detailed implementation, automated verification, enterprise banking architecture, Universal Agent Harness, CoreBase DevFlow, an Architecture Decision Record and professional examination reasoning.

Continue to Lesson 6.4 — Comprehensive Deep Dive
