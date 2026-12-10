---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 5 · MODULE 3

# Prompt Caching, Compaction & Long-Running Context Strategy

Deep Dive · Cache Economics · Context Editing · Memory · Durable Evidence · Python

In Module 1, we designed prompts as structured contracts. In Module 2, we learned how to retrieve relevant, authorized, versioned evidence rather than placing entire repositories into Claude's context.

Now we face a different problem:

How do we keep an agent effective after dozens or hundreds of model calls, tool executions, document reads, and intermediate decisions?

Imagine an agent investigating a large authentication system. It has already read 30 files, inspected database queries, analyzed logs, and accumulated several tentative conclusions. The investigation is unfinished, and the conversation is growing.

We have four different mechanisms available:

- Prompt caching: Avoid paying full input-processing cost for repeated prompt prefixes.
- Context editing: Remove obsolete tool results or other selected historical content.
- Compaction: Replace extensive earlier conversation with a smaller summary.
- Persistent memory and artifacts: Store reusable information outside the model's context window.

They solve different problems and have different correctness and cost trade-offs.

> [!IMPORTANT]
> **Core Architectural Principle**: Optimize repeated context with caching, reduce unnecessary context with editing or compaction, and preserve authoritative knowledge in external storage. Never confuse cheaper context with smaller context—or a conversation summary with durable execution state.

A significant current API detail: Anthropic now offers both on-demand compaction, controlled by the application, and threshold-triggered compaction, controlled by the API. On-demand compaction is the recommended starting point for many supported workloads. 



Claude Platform Docs+1



## What this module covers

We'll work through cache-prefix architecture, cache breakpoints and economics, actual context-window accounting, both compaction modes, tool-result clearing, persistent memory, artifact references, Python examples, failure scenarios, evaluation metrics, and production trade-offs.

# Part 1 — Four mechanisms, four responsibilities

Consider an agent with a 90,000-token working history.

Of those tokens, suppose:

- 10,000 are stable instructions and schemas.
- 20,000 are prior conversation.
- 50,000 are historical tool results.
- 10,000 are current evidence.

What should we do?

The answer depends on what we're optimizing.

| Mechanism            | Main objective                                       | What changes?                                | What doesn't change?                      |
| -------------------- | ---------------------------------------------------- | -------------------------------------------- | ----------------------------------------- |
| Prompt caching       | Reduce repeated input cost and latency               | How repeated tokens are processed and billed | The token count in the context window     |
| Tool-result clearing | Remove expendable historical observations            | Effective model-visible context              | Authoritative data at its source          |
| Compaction           | Condense historical conversation                     | Representation of earlier context            | External files and business outcomes      |
| Persistent memory    | Preserve useful information across turns or sessions | Where information lives                      | Whether information is current or correct |

## 1.1 A layered architecture

```mermaid
flowchart TD
    Sources["Authoritative Sources<br/>(Repository · business systems · documents · test evidence)"] --> CM["Context Manager"]
    State["Persistent State & Artifacts<br/>(Evidence references · decision records · run journal · memory)"] --> CM

    subgraph Strategies ["Context Manager Operations"]
        direction TB
        CM --> S1["Select: Relevant evidence"]
        CM --> S2["Cache: Stable prefixes"]
        CM --> S3["Clear: Obsolete tool results"]
        CM --> S4["Compact: Historical conversation"]
    end

    Strategies --> Context["Claude Working Context"]

```

The context manager owns how information moves into and out of the model's working set.

The persistent store owns the records that must survive context replacement.

## 1.2 Why using only prompt caching fails

Suppose 80,000 input tokens are cached.

You might pay substantially less to reuse them, but Claude still receives an 80,000-token effective prefix.

The model's context window is still occupied.

Anthropic explicitly states that cached input tokens count toward the context window; caching changes their processing cost, not their presence. 



Claude Platform Docs



## 1.3 Why using only compaction fails

Suppose the agent compacted its conversation into:

> The database migration succeeded and all tests passed.

But the underlying deployment system reports that the migration failed.

The summary may have retained an outdated or incorrect observation.

Compaction doesn't replace checking authoritative systems.

## 1.4 Why using only memory fails

A memory store can retain every discovery and decision, but placing the entire memory into each prompt recreates context overload.

Good memory is selectively retrieved.

The memory store provides persistence; the context manager decides what is relevant now.

# Part 2 — Prompt caching from first principles

## 2.1 Why repeated prompts are expensive

Recall that the Messages API is stateless at the ordinary request level.

A multi-turn application commonly resends prior messages with each new model invocation.

For example:

```text
Call 1:
System + User question

Call 2:
System + User question + Assistant answer + Follow-up

Call 3:
System + User question + Assistant answer
       + Follow-up + Assistant answer + New question

```

Without caching, substantial earlier content is repeatedly processed.

Prompt caching allows supported identical prefixes to be reused efficiently.

## 2.2 The cache-prefix model

Claude's cache hierarchy follows:

```mermaid
flowchart LR
    T["Tools<br/><i>(Static definitions)</i>"] --> S["System Instructions<br/><i>(Stable policy)</i>"] --> M["Messages<br/><i>(Dynamic turns)</i>"]

```

A cache breakpoint identifies the end of a reusable prefix.

```mermaid
flowchart TD
    subgraph Stable ["Stable Prefix (Cached)"]
        direction TB
        P1["Approved tool schemas"]
        P2["System instructions and policies for model behavior"]
        P3["Stable reference documents or examples"]
    end

    Stable --> Breakpoint["Cache Breakpoint (cache_control: ephemeral)"]

    subgraph Dynamic ["Dynamic Suffix (Uncached)"]
        direction TB
        Breakpoint --> D1["Current user request"]
        Breakpoint --> D2["New tool observations & conversation turns"]
    end

```

For a cache hit, the content and applicable configuration leading up to the breakpoint must match the cached prefix.

The dynamic suffix can change without changing that prefix.

## 2.3 Two caching approaches

The current Claude API supports:

| Approach             | How it's configured                        | Best fit                                                  |
| -------------------- | ------------------------------------------ | --------------------------------------------------------- |
| Automatic caching    | Top-level `cache_control`                  | Multi-turn conversations and most initial implementations |
| Explicit breakpoints | `cache_control` on selected content blocks | Fine control over stable instructions and documents       |

Automatic caching can move the breakpoint as the conversation grows.

Explicit breakpoints let you define exactly which stable material should be cached. 



Claude Platform Docs



## 2.4 Cache lifetime

The supported cache TTLs are:

- 5 minutes: Default; refreshed when reused.
- 1 hour: Higher initial write cost; useful when follow-ups are more widely spaced.

The TTL is measured from the beginning of a request that writes or reads the cache entry, not the end of generation.

An application that takes several minutes to generate a response may have less reuse time remaining after that response finishes. 



Claude Platform Docs



# Part 3 — Cache-breakpoint architecture

## 3.1 Automatic caching

The simplest modern form uses top-level cache control:

```python
import anthropic

client = anthropic.Anthropic()
response = client.messages.create(
    model="claude-sonnet-5-5",
    max_tokens=800,
    cache_control={"type": "ephemeral"},
    system="You are a repository architecture reviewer.",
    messages=[
        {
            "role": "user",
            "content": "Explain the authentication middleware.",
        }
    ],
)

```

This demonstrates the currently documented automatic-caching interface.

In a production application, the model and prompt content should come from controlled configuration.

A very short request may be below the model's minimum cacheable length, so a configured breakpoint does not guarantee a cache write or hit.

## 3.2 Explicit breakpoint

For a large, stable document:

```python
import os
import anthropic

client = anthropic.Anthropic()
stable_reference = """Repository architecture guide:
- API handlers delegate to service methods.
- Service methods enforce domain rules.
- Repository methods own persistence.""" * 200  # Demo only: use a real reviewed reference.

response = client.messages.create(
    model=os.environ["CLAUDE_MODEL"],
    max_tokens=800,
    system=[
        {
            "type": "text",
            "text": (
                "You are an evidence-based architecture "
                "reviewer. Identify unknowns explicitly."
            ),
        },
        {
            "type": "text",
            "text": stable_reference,
            "cache_control": {
                "type": "ephemeral",
                "ttl": "5m",
            },
        },
    ],
    messages=[
        {
            "role": "user",
            "content": "Verify tenant isolation in persistence methods.",
        }
    ],
)

```

The repeated reference text is only used to demonstrate a large prefix. It should not be interpreted as good production context engineering.

Normally, stable reference material should be genuine, relevant, and versioned.

## 3.3 Maximum breakpoints

The API currently allows up to four cache breakpoints per request.

That does not mean four are always better.

Most applications can begin with one breakpoint at the end of stable content. Additional breakpoints are useful only when several distinct prefix segments have different update or reuse patterns. 



Claude Platform Docs



## 3.4 Mixed TTLs

You may combine one-hour and five-minute breakpoints.

But longer-TTL entries must appear before shorter-TTL entries.

For example:

```text
Tools
System and long-lived architecture guide
   → 1-hour breakpoint

Stable conversation material
   → 5-minute breakpoint

New user question

```

The goal is to avoid writing the entire long-lived prefix repeatedly while allowing a more dynamic portion of the conversation to be reused over shorter intervals.

# Part 4 — What breaks the cache?

Caching works best when the reusable prefix is stable.

An application can accidentally destroy its cache hit rate by making tiny changes early in every request.

## 4.1 Cache invalidation by prefix position


```mermaid
flowchart TD
    subgraph PrefixHierarchy["Prompt Prefix Order (Static to Dynamic)"]
        direction LR
        T["1. Tools"] --> S["2. System Instructions"] --> D["3. Stable Documents"] --> H["4. Conversation History"] --> R["5. Latest Request"]
    end

    subgraph Invalidation["Invalidation Consequences"]
        direction TB
        C1["Change Tool Schemas"] -->|Invalidates prefix downstream| I1["Invalidates System, Docs, History & Request"]
        C2["Change System Instructions"] -->|Invalidates prefix downstream| I2["Invalidates Docs, History & Request"]
        C3["Change Earlier Message"] -->|Invalidates prefix downstream| I3["Invalidates History & Request"]
    end

    C1 -.-> T
    C2 -.-> S
    C3 -.-> H

```

Changing the latest request generally preserves the preceding identical prefix.

Changing a tool schema at the beginning can invalidate everything after it.

## 4.2 Common invalidation causes

| Change                                         | Typical effect                          |
| ---------------------------------------------- | --------------------------------------- |
| Modify a tool name, description, or schema     | Changes cached tool prefix              |
| Change system prompt text                      | Invalidates matching from that point    |
| Insert a timestamp before a breakpoint         | Creates a different prefix              |
| Reorder documents before a breakpoint          | Changes prefix identity                 |
| Edit earlier conversation history              | Invalidates affected message prefix     |
| Change thinking or effort configuration        | Can invalidate cached prefixes          |
| Clear old tool results                         | Invalidates cache from affected content |
| Change retrieved evidence after the breakpoint | Stable earlier prefix can still hit     |

The current tool-use and thinking documentation also describes special interactions with deferred tools and thinking settings. 



Claude Platform Docs+1



## 4.3 A common design mistake

```python
system = (
    "You are an architecture assistant.\n"
    "Current request timestamp: " + now
)

```

If `now` changes every call, the system prompt changes every call.

The cache will likely be much less effective.

Place dynamic timestamps or request metadata after the stable cache breakpoint when they don't need to be part of the system instructions.

But don't relocate security-critical instructions merely to improve hit rate.

Correct instruction authority takes precedence over cache optimization.

## 4.4 Cache-aware tool design

A model-agnostic runtime might expose 100 tools but use only five for most tasks.

Repeatedly changing the tool list based on small task differences can cause cache invalidation.

Possible approaches include:

- A stable set of common tools.
- Deferred tool discovery for less-common capabilities.
- Versioned tool catalogs.
- Stable, deterministic tool ordering.
- Separate agent profiles with internally consistent schemas.

However, cache stability must not silently expand capability authority.

A stable catalog is useful only if its tools are approved for the run.

# Part 5 — Prompt-cache economics

Caching is an optimization with an upfront write cost.

The business question is:

> Will the prefix be reused enough times before expiry to recover that extra cost?

## 5.1 Pricing model

For current Claude API pricing, the relevant multipliers are:

| Operation                                  | Relative to ordinary input tokens |
| ------------------------------------------ | --------------------------------- |
| Uncached input                             | 1.00×                             |
| Five-minute cache write                    | 1.25×                             |
| One-hour cache write                       | 2.00×                             |
| Cache hit on many models                   | 0.10×                             |
| Cache hit on Claude Sonnet 5.5 or Opus 5.5 | 0.05×                             |

The per-model exceptions and actual USD prices are listed in Anthropic's current pricing documentation. 



These multipliers apply to the input tokens involved, not to the model's generated output.

## 5.2 Break-even mathematics

Let:

- $P$ = ordinary input cost per million tokens.
- $N$ = stable prefix tokens.
- $w$ = cache-write multiplier.
- $r$ = cache-read multiplier.
- $h$ = number of cache hits after the initial write.

- **Normal cost without caching** (1 initial request + $h$ subsequent runs):
  $$ C_{\text{normal}}=\frac{N}{10^6}(h+1)P $$

- **Cached cost** (1 cache write + $h$ cache hits):
  $$ C_{\text{cached}}=\frac{N}{10^6}(w+hr)P $$

- **Break-even condition** ($C_{\text{cached}} < C_{\text{normal}}$):
  $$ w+hr < 1+h \implies h > \frac{w-1}{1-r} $$

- **Application to standard TTL multipliers**:
  - For a 5-minute TTL ($w=1.25, r=0.05$):
    $$ h > \frac{1.25 - 1}{1 - 0.05} = \frac{0.25}{0.95} \approx 0.263 $$
    One cache hit ($h \ge 1$) makes caching cheaper overall.
  - For a 1-hour TTL ($w=2.00, r=0.05$):
    $$ h > \frac{2.00 - 1}{1 - 0.05} = \frac{1.00}{0.95} \approx 1.053 $$
    Two cache hits ($h \ge 2$) are needed to achieve cost savings.

This assumes the same prefix length, no extra tool/model costs, and that the hits actually occur before expiry.

## 5.3 Example: 40,000-token stable prefix

Using Claude Sonnet 5.5's current illustrative input price of $2 per million tokens:

| Strategy | Calculation Basis | Cost (4 Reads, 5 Requests Total) | Savings vs No Cache |
| :--- | :--- | :--- | :--- |
| **No Cache** | $5 \times 40\text{k tokens} \times \$2.00/\text{M}$ | **\$0.400** | Baseline (0%) |
| **5-Minute TTL** | $(1.25 + 4 \times 0.05) \times 40\text{k tokens} \times \$2.00/\text{M}$ | **\$0.116** | **71.0%** |
| **1-Hour TTL** | $(2.00 + 4 \times 0.05) \times 40\text{k tokens} \times \$2.00/\text{M}$ | **\$0.176** | **56.0%** |

Illustrative prefix-input charges only. Assumes perfect cache hits, no expiry, no varying suffix, no output tokens, and no additional pricing modifiers.

At four cache hits, the no-cache prefix cost is $0.400, while the five-minute cached prefix cost is $0.116.

But the actual agent's total bill also includes uncached suffix tokens, model output, tool usage, and any applicable additional charges.

## 5.4 Python cost calculator

```python
def prefix_cost(
    *,
    prefix_tokens: int,
    base_usd_per_million: float,
    hits: int,
    write_multiplier: float,
    read_multiplier: float,
) -> dict:
    unit = (
        prefix_tokens / 1_000_000
        * base_usd_per_million
    )
    without_cache = unit * (hits + 1)
    with_cache = unit * (
        write_multiplier + hits * read_multiplier
    )
    return {
        "without_cache_usd": without_cache,
        "with_cache_usd": with_cache,
        "savings_usd": without_cache - with_cache,
    }


print(
    prefix_cost(
        prefix_tokens=40_000,
        base_usd_per_million=2.0,
        hits=4,
        write_multiplier=1.25,
        read_multiplier=0.05,
    )
)

```

This is deliberately independent of the model API.

It helps estimate whether caching is economically attractive for a known reuse pattern.

## 5.5 What actually determines cache effectiveness?

Important factors include cache hit rate, TTL expiry, prefix stability, model changes, and the distribution of request intervals.

If most sessions have only one model call, caching may not provide meaningful savings.

If an agent executes many short model–tool loops against a stable prefix, the economics can be substantially better.

# Part 6 — Measure actual cache usage

The API reports cache usage in structured fields.

The three most important are:

| Field                         | Meaning                                           |
| ----------------------------- | ------------------------------------------------- |
| `input_tokens`                | Input not counted as cache read or cache creation |
| `cache_creation_input_tokens` | Input written into cache                          |
| `cache_read_input_tokens`     | Input read from cache                             |

A common mistake is interpreting `input_tokens` as the entire input when caching is active.

In reality:

$$ T_{\text{input,total}} = T_{\text{ordinary}} + T_{\text{cache-write}} + T_{\text{cache-read}} $$

All of these count toward context-window usage. 

## 6.1 Python usage accounting

```python
def summarize_usage(usage):
    uncached = usage.input_tokens
    written = usage.cache_creation_input_tokens or 0
    read = usage.cache_read_input_tokens or 0
    total = uncached + written + read
    return {
        "total_input_tokens": total,
        "uncached_input_tokens": uncached,
        "cache_write_tokens": written,
        "cache_read_tokens": read,
        "output_tokens": usage.output_tokens,
        "cache_read_fraction": (read / total if total else 0.0),
    }

```

This works as a basic calculator for an ordinary Messages API response's usage fields.

For server-side compaction, usage also has separate iteration accounting, which we'll cover below.

## 6.2 Cache hit ratio is not the only metric

A 95% cache-read fraction can look excellent.

But if an application repeatedly sends an enormous, mostly irrelevant conversation, its context quality can still be poor.

You should monitor both:

Economic efficiency: How much repeated input cost was saved?

Context efficiency: How much model-visible information contributed to the task?

A high cache hit rate does not establish good context engineering.

# Part 7 — Context compaction from first principles

Caching changes how repeated input is processed.

Compaction changes the representation of historical input.

Instead of continually appending the entire conversation, a compaction operation summarizes earlier turns.

## 7.1 Before and after compaction

```mermaid
flowchart LR
    subgraph Before ["Before Compaction (Unbounded Context)"]
        direction TB
        B1["User goal"] --> B2["File-search results"]
        B2 --> B3["Source-code reads"]
        B3 --> B4["Intermediate findings"]
        B4 --> B5["Test output"]
        B5 --> B6["More investigation turns..."]
    end

    subgraph After ["After Compaction (Bounded Context)"]
        direction TB
        A1["Compaction Summary<br/>(Goal, verified findings, decisions,<br/>unresolved work, evidence references)"]
        A1 --> A2["New Conversation Continues..."]
    end

    Before ==>|Compaction Process| After

```

The summary should preserve the information necessary to continue.

It does not necessarily retain exact phrasing or every source detail.

## 7.2 Why compaction is lossy

Imagine a conversation contains three separate findings:

- A tenant filter is applied in the repository.
- An administrative endpoint bypasses one authorization helper.
- Two tests were skipped because a fixture was unavailable.

A poor summary might say:

> Tenant isolation was reviewed and appears correct.

That loses two important qualifications.

The problem isn't only that text was removed.

The problem is that the meaning required for later decisions was lost.

## 7.3 Current compaction choices

As of November 2026, Anthropic documents three choices:

| Choice                       | Trigger                                | Control                        |
| ---------------------------- | -------------------------------------- | ------------------------------ |
| On-demand server compaction  | Application explicitly requests it     | High                           |
| Threshold server compaction  | API detects configured token threshold | Moderate                       |
| Client-managed summarization | Application runs its own summarizer    | Highest implementation control |

Current official guidance generally favors on-demand compaction where supported, especially when the application needs precise timing or wishes to preserve recent turns. 



Claude Platform Docs



## 7.4 Two server-side modes are not identical

This matters for API design.

On-demand compaction uses:

```text
Beta: compact-2026-09-04
Parameter: compaction

```

Threshold compaction uses the older beta configuration:

```text
Beta: compact-2026-01-12
Strategy: compact_20260112

```

They have different continuation semantics.

Don't construct an abstraction that assumes their returned compaction blocks have identical placement rules.

# Part 8 — On-demand compaction

On-demand compaction allows the application to choose a safe point to summarize the conversation.

For example, a coding agent might compact after completing its repository investigation and before beginning implementation.

## 8.1 Execution sequence


```mermaid
sequenceDiagram
    autonumber
    participant App as Application Host
    participant Store as Durable Artifact Store
    participant Claude as Claude Messages API

    App->>Store: Save critical evidence & decisions
    App->>Claude: Request on-demand compaction (completed history)
    Note over Claude: Summarize completed history & generate cryptographic signature
    Claude-->>App: Signed compaction block
    App->>Store: Persist signed block & provenance metadata
    Note over App: Replace summarized history in working context
    App->>Claude: Next turn with signed compaction block first
    Claude-->>App: Continued response based on compacted context

```

The on-demand endpoint produces a signed compaction block rather than an ordinary user-facing answer.

That block replaces the messages it summarizes.

Its signature must be preserved exactly. 



Claude Platform Docs



## 8.2 Python: request an on-demand summary

```python
import os
import anthropic

client = anthropic.Anthropic()
MODEL = os.environ["CLAUDE_MODEL"]
SYSTEM = (
    "You are an architecture assistant. "
    "Preserve verified decisions and unresolved work."
)
history = [
    {
        "role": "user",
        "content": (
            "We are reviewing the authentication module. "
            "Our priority is tenant isolation."
        ),
    },
    {
        "role": "assistant",
        "content": (
            "The investigation will trace identity, "
            "authorization services, database filters, "
            "and negative tests."
        ),
    },
    {
        "role": "user",
        "content": (
            "Preserve the need to inspect negative "
            "cross-tenant tests."
        ),
    },
]

```

This uses the documented beta API shape.

Check model support before enabling it in a production system; support varies by model and platform.

## 8.3 Continue the conversation

```python
history.append({
    "role": "user",
    "content": (
        "Continue by identifying the negative "
        "tenant-isolation test coverage."
    ),
})
response = client.beta.messages.create(
    model=MODEL,
    max_tokens=1200,
    system=SYSTEM,
    betas=["compact-2026-09-04"],
    messages=history,
)
if response.stop_reason == "end_turn":
    history.append({
        "role": "assistant",
        "content": response.content,
    })

```

The critical detail is that the compaction block remains at the beginning of the replacement history.

You must send the same required beta header on subsequent requests carrying that block.

## 8.4 Important on-demand compaction rules

The current API requires:

- The compaction block must be first among the relevant messages.
- Summarized messages must be removed.
- Exactly one current compaction block should be sent.
- The signature and content must remain unchanged.
- A completed tool cycle is required before compaction.
- The input must still fit the model's context window when you request summarization.

If the API doesn't return `stop_reason="compaction"`, don't replace your original history. 



Claude Platform Docs



## 8.5 A subtle security detail

On-demand compaction may summarize mid-conversation system instructions that occur in the summarized range.

If those instructions must continue to apply, the application must reissue them through the appropriate trusted mechanism after compaction.

Don't assume a model-generated summary is a safe replacement for a live authorization rule or an application-owned instruction.

## 8.6 Preserve the original transcript separately

For auditing, consider keeping the original transcript in your durable session store even after replacing the model-visible history with a compaction block.

That allows later investigation of why the summary omitted or altered information.

The model doesn't need the entire transcript on every call, but the application may need it for debugging, retention, or compliance purposes.

# Part 9 — Threshold-based compaction

The older threshold-based mechanism works differently.

You configure a token threshold, and the API compacts automatically when the request crosses it.

## 9.1 Conceptual behavior


```mermaid
flowchart TD
    REQ["Assemble Current Request"] --> DEC{"Input exceeds trigger threshold?"}
    
    DEC -- No --> NORM["Normal Model Execution"] --> RESP["Model Response"]

    DEC -- Yes --> SUMM["Server Creates Summary"]
    SUMM --> COMP["Historical Messages Compacted into Summary Block"]
    COMP --> CONT["Continue Model Execution with Compacted Context"]
    CONT --> RESP_COMP["Response with Compaction Metadata"]

```

The key difference is that threshold compaction happens inside a normal request.

With on-demand compaction, you ask for the summary separately and decide when to replace the conversation history.

## 9.2 When to choose threshold compaction

It can be useful when:

- The agent executes a continuous loop.
- You want the API to trigger compaction.
- You don't need fine-grained control over the exact compaction moment.
- A threshold-based policy is sufficient.

However, you should still test what the summary preserves, what it discards, and how the continuation behaves.

## 9.3 Threshold compaction versus on-demand

| Dimension                                | On-demand                            | Threshold                                          |
| ---------------------------------------- | ------------------------------------ | -------------------------------------------------- |
| Trigger                                  | Application                          | API threshold                                      |
| Separate summarization request           | Yes                                  | No                                                 |
| Summary block placement                  | Replaces summarized history at front | Different continuation and block positioning       |
| Preserve recent exact turns              | Supported, application-controlled    | Requires the documented pause/reinsertion approach |
| Background compaction                    | Supported                            | Not the same mechanism                             |
| Recommended for precise phase boundaries | Yes                                  | Less control                                       |
| Implementation effort                    | More orchestration                   | Simpler setup                                      |

Both mechanisms are beta features, and their platform/model support should be verified before deployment.

# Part 10 — Context editing and tool-result clearing

A large amount of agent context may consist of tool results rather than meaningful conversation.

For example, a software agent might read a 1,000-line log file to locate one error.

Once it has found the error and recorded the relevant evidence, it may not need that log content in every subsequent model call.

Tool-result clearing addresses this problem.

## 10.1 What gets cleared?

By default, the server can replace older tool-result content with placeholders.

The original tool invocation remains visible unless you explicitly configure clearing of tool inputs as well.

Tool-result clearing

Before

`tool_use`: Read large test log

`tool_result`: Thousands of lines of output, stack traces, warnings, and diagnostic details

After

`tool_use`: Read large test log

`tool_result`: Previous result removed from working context; retrieve original artifact if needed

The API performs this editing before the prompt reaches Claude.

Your application's own conversation history remains unchanged when server-side context editing is used. 



Claude Platform Docs



## 10.2 Current configuration options

| Parameter           | Meaning                                      | Documented default   |
| ------------------- | -------------------------------------------- | -------------------- |
| `trigger`           | Input threshold at which clearing activates  | 100,000 input tokens |
| `keep`              | Recent tool-use/result pairs to retain       | 3                    |
| `clear_at_least`    | Minimum reduction needed to justify clearing | None                 |
| `exclude_tools`     | Tools whose outputs should remain            | None                 |
| `clear_tool_inputs` | Also remove older tool arguments             | `false`              |

The behavior is server-side, meaning the client doesn't need to rewrite its original transcript. 

## 10.3 Python: configure tool-result clearing

```python
import os
import anthropic

client = anthropic.Anthropic()
response = client.beta.messages.create(
    model=os.environ["CLAUDE_MODEL"],
    max_tokens=1500,
    betas=["context-management-2025-06-27"],
    messages=[
        {
            "role": "user",
            "content": (
                "Review the relevant repository evidence "
                "and identify incomplete investigation areas."
            ),
        }
    ],
    context_management={
        "edits": [
            {
                "type": "clear_tool_uses_20250919",
                "trigger": {
                    "type": "input_tokens",
                    "value": 30000,
                },
                "keep": {
                    "type": "tool_uses",
                    "value": 4,
                },
                "clear_at_least": {
                    "type": "input_tokens",
                    "value": 5000,
                },
            }
        ]
    },
)

```

The sample request contains no historical tool results, so it won't demonstrate clearing by itself.

The strategy becomes useful when the application's real message history includes enough tool interactions to cross its configured threshold.

The API uses the `context_management.applied_edits` response field to report which edits occurred and how many tokens were removed.

## 10.4 When clearing is appropriate

Good candidates include:

- Large historical search results.
- Previously processed logs.
- Old file-read results.
- Repeated metadata responses.
- Superseded diagnostic output.

Poor candidates include:

- The only copy of an important decision.
- A result that cannot be retrieved again.
- The exact evidence needed for a pending verification.
- An unresolved consequential operation outcome.

## 10.5 Cache invalidation trade-off

Clearing old content can break a previously cached prompt prefix.

The next request may need to write a new cached prefix.

That creates an economic trade-off:

Context saved versus cache write cost incurred.

The `clear_at_least` parameter helps ensure the edit removes enough content to justify the disruption. 

## 10.6 Tool-result clearing is not data deletion

This is especially important for privacy and retention.

Clearing a tool result from the model's effective context does not necessarily delete:

- The application's stored transcript.
- The original file or document.
- Logs that recorded the operation.
- Durable artifacts.
- Copies held in another authorized store.

Context management and data-retention management are separate responsibilities.

# Part 11 — Thinking-block clearing

Some Claude configurations include extended-thinking content in earlier conversation turns.

The effective history may retain those blocks depending on the model and configuration.

Context editing supports `clear_thinking_20251015` to manage them.

## 11.1 The trade-off

Retaining previous thinking can preserve certain continuity and prompt-cache behavior, but it consumes context.

Clearing old thinking may reduce context usage while invalidating cache prefixes at affected positions.

The default behavior differs among model families, so a cross-model application should configure and test the intended behavior rather than assuming a universal default. 



Claude Platform Docs



## 11.2 Python example

```python
thinking_edit = {
    "type": "clear_thinking_20251015",
    "keep": {
        "type": "thinking_turns",
        "value": 2,
    },
}
response = client.beta.messages.create(
    model=os.environ["CLAUDE_MODEL"],
    max_tokens=1500,
    betas=["context-management-2025-06-27"],
    messages=[
        {
            "role": "user",
            "content": "Summarize the current investigation.",
        }
    ],
    context_management={
        "edits": [thinking_edit]
    },
)

```

This illustrates the API's configuration.

The effect becomes meaningful when earlier turns contain supported thinking blocks.

Don't manually reconstruct, fabricate, or edit opaque thinking-related protocol blocks.

Use the SDK's supported continuation semantics.

## 11.3 When not to optimize thinking history

For most applications, start by measuring actual context usage.

If tool results dominate, tackle those first.

If the conversation itself dominates, consider compaction.

Optimize thinking retention only when measurements show it materially affects cost, cache performance, or context pressure.

# Part 12 — Persistent memory and artifact references

Compaction and clearing reduce what Claude sees.

Persistent storage ensures important information remains available when it is no longer in context.

But not every persistent record should be called "memory."

## 12.1 Four storage domains

```mermaid
flowchart TD
    subgraph Storage ["Long-Running Agent Storage Architecture"]
        direction TB
        S1["Working Memory<br/>(Goal, current plan, important findings)"]
        S2["Evidence Store<br/>(Source snapshots and provenance)"]
        S3["Artifact Store<br/>(Reports, logs, diffs, test outputs)"]
        S4["Operation Store<br/>(Approvals, side effects and recovery state)"]
    end

```

These stores can share infrastructure, but they have different semantics.

## 12.2 What belongs in persistent memory?

Useful records include:

- Verified architectural decisions.
- Known project conventions.
- Open investigation questions.
- Important user-approved constraints.
- A map of relevant source references.
- A compact summary of completed work.

For example:

```json
{
  "run_id": "review-100",
  "revision": "abc123",
  "verified_findings": [
    {
      "claim": "Principal construction occurs in auth middleware",
      "source_id": "src/auth.py:L30-L70"
    }
  ],
  "unresolved": [
    "Confirm database-level tenant enforcement"
  ]
}

```

This is an application-defined memory record.

It should preserve source identity and avoid promoting hypotheses to verified findings.

## 12.3 What shouldn't exist only in memory?

For consequential workflows, don't rely on model-maintained notes as the only record of:

- Approval state.
- User identity.
- Tool authorization.
- External idempotency keys.
- Transaction outcomes.
- Durable workflow checkpoints.
- Financial or deployment status.

These belong in trusted storage with explicit state transitions.

## 12.4 Artifact references

Imagine an agent executes a test suite producing 8,000 lines of output.

Instead of retaining the entire log in the model context, the application can store:

```text
artifact://run-100/pytest-output.txt

```

And present a compact record:

```json
{
  "artifact_id": "run-100/pytest-output.txt",
  "status": "failed",
  "failure_count": 3,
  "representative_error": "ConnectionPoolTimeout",
  "retrieval_hint": "Reload relevant log ranges if needed"
}

```

This lets the agent work from a small summary while preserving access to the original evidence.

An artifact reference should resolve through an authorized storage interface.

A model-generated path alone is not proof that the artifact exists or is accessible.

## 12.5 Evidence versioning

If source content can change, preserve:

- Source URI.
- Revision or timestamp.
- Content digest when appropriate.
- Retrieval identity.
- Access scope.

After compaction, the agent can re-fetch the specific version it previously analyzed instead of accidentally mixing it with new content.

For an investigation of the current system, the application may instead deliberately refresh the evidence and label the new revision.

# Part 13 — Python: a durable memory and evidence store

Let's build a minimal external store to illustrate how an agent can preserve source-backed findings across compactions.

This example uses SQLite, available in the Python standard library.

It is deliberately limited to trusted, application-created records.

## 13.1 Define the storage contract

```python
import sqlite3
import json
from pathlib import Path

DB_PATH = Path("agent_context.db")


def initialize_store():
    with sqlite3.connect(DB_PATH) as conn:
        conn.execute("""
            CREATE TABLE IF NOT EXISTS evidence (
                tenant_id TEXT NOT NULL,
                run_id TEXT NOT NULL,
                source_id TEXT NOT NULL,
                revision TEXT NOT NULL,
                content TEXT NOT NULL,
                PRIMARY KEY (
                    tenant_id, run_id, source_id, revision
                )
            )
        """)
        conn.execute("""
            CREATE TABLE IF NOT EXISTS findings (
                tenant_id TEXT NOT NULL,
                run_id TEXT NOT NULL,
                finding_id TEXT NOT NULL,
                claim TEXT NOT NULL,
                source_id TEXT NOT NULL,
                status TEXT NOT NULL,
                PRIMARY KEY (
                    tenant_id, run_id, finding_id
                )
            )
        """)

```

The schema separates evidence from claims about evidence.

That's useful because the same evidence may support more than one finding, and a finding may later be corrected.

## 13.2 Preserve source content

```python
def save_evidence(
    *,
    tenant_id: str,
    run_id: str,
    source_id: str,
    revision: str,
    content: str,
):
    with sqlite3.connect(DB_PATH) as conn:
        conn.execute("""
            INSERT OR IGNORE INTO evidence (
                tenant_id,
                run_id,
                source_id,
                revision,
                content
            )
            VALUES (?, ?, ?, ?, ?)
        """, (
            tenant_id,
            run_id,
            source_id,
            revision,
            content,
        ))

```

A production evidence store should also check content hashes, retention rules, and storage permissions.

`INSERT OR IGNORE` here intentionally avoids silently replacing a previously stored source snapshot. A stronger implementation should detect and report inconsistent content for an existing identity rather than quietly ignoring the difference.

## 13.3 Preserve findings with an explicit status

```python
def save_finding(
    *,
    tenant_id: str,
    run_id: str,
    finding_id: str,
    claim: str,
    source_id: str,
    status: str,
):
    if status not in {
        "verified",
        "hypothesis",
        "superseded",
    }:
        raise ValueError("Unsupported finding status")
    with sqlite3.connect(DB_PATH) as conn:
        conn.execute("""
            INSERT OR REPLACE INTO findings (
                tenant_id,
                run_id,
                finding_id,
                claim,
                source_id,
                status
            )
            VALUES (?, ?, ?, ?, ?, ?)
        """, (
            tenant_id,
            run_id,
            finding_id,
            claim,
            source_id,
            status,
        ))

```

This is an educational storage layer, not a verification engine.

A model declaring a claim "verified" must not be enough to grant that status in production.

The application should use trusted evidence checks or an appropriate review workflow.

## 13.4 Recover relevant findings

```python
def load_findings(
    *,
    tenant_id: str,
    run_id: str,
):
    with sqlite3.connect(DB_PATH) as conn:
        rows = conn.execute("""
            SELECT finding_id, claim, source_id, status
            FROM findings
            WHERE tenant_id = ?
              AND run_id = ?
            ORDER BY finding_id
        """, (tenant_id, run_id)).fetchall()
    return [
        {
            "finding_id": row[0],
            "claim": row[1],
            "source_id": row[2],
            "status": row[3],
        }
        for row in rows
    ]

```

This shows how a future session can retrieve relevant findings without loading the full previous conversation.

In production, `tenant_id` and `run_id` must be derived from authenticated authorization context, not blindly trusted from model-generated arguments.

## 13.5 Why this helps compaction

The compaction summary can retain:

> Three findings were recorded under run-100. The original source evidence is available in the evidence store.

The model can retrieve a relevant finding when needed.

The complete evidence and its revision remain outside the compacted history.

This reduces dependence on the summary as the sole record of prior observations.

# Part 14 — Python: a context-management controller

Now we'll design the component that decides when to compact and when to clear tool results.

The controller shouldn't merely compare token count to the model's hard maximum.

It should also consider task phase, evidence durability, and expected next actions.

## 14.1 Decision inputs

A context-management policy may consider:

| Signal                  | Why it matters                                |
| ----------------------- | --------------------------------------------- |
| Total input tokens      | Detect growing context pressure               |
| Tool-result share       | Determine whether clearing is useful          |
| Age of tool results     | Identify obsolete observations                |
| Current task phase      | Avoid compacting during a critical transition |
| Evidence durability     | Ensure source data can be recovered           |
| Open tool calls         | Avoid invalid protocol histories              |
| Cache hit rate          | Estimate invalidation cost                    |
| Next expected operation | Reserve space for future retrieval            |

## 14.2 A simple deterministic planner

```python
from dataclasses import dataclass
from enum import Enum


class ContextAction(str, Enum):
    KEEP = "keep"
    CLEAR_TOOL_RESULTS = "clear_tool_results"
    COMPACT = "compact"
    STOP_AND_RECOVER = "stop_and_recover"


@dataclass(frozen=True)
class ContextSnapshot:
    total_input_tokens: int
    tool_result_tokens: int
    model_window: int
    output_reserve: int
    pending_tool_call: bool
    evidence_durable: bool


def choose_context_action(
    state: ContextSnapshot,
) -> ContextAction:
    usable = state.model_window - state.output_reserve
    if usable <= 0:
        return ContextAction.STOP_AND_RECOVER
    pressure = state.total_input_tokens / usable
    if pressure < 0.65:
        return ContextAction.KEEP
    if pressure < 0.80:
        if state.tool_result_tokens > 5000:
            return ContextAction.CLEAR_TOOL_RESULTS
        return ContextAction.KEEP
    if state.pending_tool_call:
        return ContextAction.STOP_AND_RECOVER
    return ContextAction.COMPACT

```

This is a policy example, not an Anthropic-recommended algorithm.

The 65% and 80% thresholds are chosen for illustration.

A real controller should select them through evaluation and accommodate the model's actual context window and tool behavior.

## 14.3 Why this algorithm is conservative

It avoids requesting compaction in the middle of an unresolved tool call.

It requires evidence to be durably preserved before destructive context reduction.

It prefers clearing when old tool results dominate.

It uses compaction when general conversation growth dominates.

But it also has limitations.

It doesn't consider every tool-result type, cache invalidation cost, or the semantic importance of an individual message. Those would require richer classification and evaluation.

## 14.4 Decisions must be enacted through the correct API

The planner only returns a policy decision.

The execution layer then maps that decision to the corresponding mechanism:

```python
if action == ContextAction.KEEP:
    pass
elif action == ContextAction.CLEAR_TOOL_RESULTS:
    # Enable server-side context editing for the
    # next supported Messages API request.
    pass
elif action == ContextAction.COMPACT:
    # After completing outstanding tool cycles,
    # request a signed on-demand compaction block.
    pass
elif action == ContextAction.STOP_AND_RECOVER:
    # Suspend context growth and persist required
    # evidence before further model execution.
    pass

```

The exact orchestration depends on whether you own a Messages API loop or use the Agent SDK's managed context lifecycle.

The distinction is important.

You should not assume that a Claude Agent SDK session exposes the same low-level context-editing controls as a custom Messages API application.

# Part 15 — Avoiding context rot

Context rot is the deterioration of model performance as context grows, particularly when important information becomes harder to locate amid large quantities of irrelevant material.

A million-token window doesn't imply that supplying one million tokens is always productive.

## 15.1 Four causes of context degradation

Irrelevance: The model sees information unrelated to the current task.

Redundancy: Repeated tool outputs crowd out novel evidence.

Staleness: Old state is treated as though it describes the current system.

Ambiguity: Critical findings, hypotheses, and instructions are mixed without clear provenance.

## 15.2 A practical anti-rot strategy


```mermaid
flowchart TD
    NEW["New Information Arrives"] --> REL{"Relevant to active task?"}
    
    REL -- No --> OMIT["Omit from Working Context"]
    REL -- Yes --> VERB{"Needed verbatim?"}

    VERB -- Yes --> RETAIN["Retain Bounded Source Excerpt"]
    VERB -- No --> SUMM["Preserve Source Reference & Summary"]

    RETAIN --> LATER{"Still needed later?"}
    SUMM --> LATER

    LATER -- Yes --> STORE["Store as External Evidence / Memory"]
    LATER -- No --> CLEAR["Allow Context Clearing"]

    STORE --> RELOAD["Selective Reload when needed"]

```

This is a deliberate information-lifecycle policy.

Not every retrieved byte needs to survive forever in the prompt.

## 15.3 Current task state should remain explicit

For a long coding investigation, keep a concise working record of:

- Current objective.
- Active constraints.
- Verified findings.
- Pending questions.
- Required next operations.
- Evidence references.
- Known limitations.

This provides continuity without requiring all previous tool outputs.

## 15.4 Preserve negative evidence carefully

Suppose the agent searched three directories for an authorization test and found none.

A good memory record is:

> No matching negative tenant tests were found in these three searched directories using the recorded search patterns.

A bad memory record is:

> No tenant isolation tests exist.

The first preserves the actual investigation coverage.

The second overstates what was established.

This is an example of how context compression can introduce factual distortion if not designed carefully.

# Part 16 — Production failure modes

Let's examine how these mechanisms interact during real execution.

## 16.1 Scenario A — High cache hit rate, poor answer quality

An agent repeatedly resends a 120,000-token conversation and obtains excellent cache hits.

Its operating cost is relatively low, but the model struggles to identify the important evidence.

Cause: Caching preserved too much irrelevant context.

Response: Measure context relevance and coverage. Clear or compact obsolete material even if doing so requires rebuilding the cache.

The cheapest cached prefix isn't necessarily the best prompt.

## 16.2 Scenario B — Compaction loses a critical approval

The application lets Claude compact a conversation that included:

> User approved deployment to staging, but not production.

The summary becomes:

> Deployment was approved.

Cause: Loss of a precise authorization boundary through summarization.

Response: Keep approval records in trusted application storage and enforce the exact approved action, target environment, payload, and validity period independently of the model's memory.

Compaction must never become an approval database.

## 16.3 Scenario C — Tool clearing removes the only available evidence

An agent retrieves a temporary log result that cannot later be reproduced.

The server clears the result, and the agent needs it during final reporting.

Cause: Clearing before durable evidence preservation.

Response: Store the important log excerpt or artifact first, then clear model-visible history.

For a volatile source, preserve enough source identity and content to support later verification.

## 16.4 Scenario D — Cache invalidation thrashing

An application changes an early system prompt field on every model call and clears old tool results after almost every step.

It continually pays cache-write costs.

Cause: Unstable prefixes and overly aggressive context editing.

Response: Keep reusable content stable, move noncritical dynamic metadata after cache breakpoints, and use measured clearing thresholds.

## 16.5 Scenario E — Repeated compaction of already small context

An agent compacts after almost every turn.

Each summary loses additional detail, and the application spends more on summarization.

Cause: Excessive compaction frequency.

Response: Compact only when the context pressure or task-phase benefit justifies it, and retain durable evidence references.

Repeated summarization is not free, and each iteration can introduce additional distortion.

## 16.6 Scenario F — Conversation resumed with stale code context

An agent compacts a repository investigation and resumes the next day.

The repository has changed since the original analysis.

Cause: Historical context is being used for a current-state decision.

Response: Revalidate source revisions and re-fetch affected evidence before making current claims.

## 16.7 Failure matrix

| Failure                                | Detection                     | Correct response                       |
| -------------------------------------- | ----------------------------- | -------------------------------------- |
| Low cache hit rate                     | Cache usage fields            | Diagnose prefix instability            |
| Excessive input tokens                 | Token counting                | Select, clear, or compact              |
| Invalid compaction block               | API validation error          | Preserve and resend exact signed block |
| Compaction omitted evidence            | Reference/coverage validation | Reload from durable source             |
| Clearing breaks cache too frequently   | Cache-write and edit metrics  | Adjust thresholds                      |
| Model cites cleared source incorrectly | Evidence validation           | Re-fetch source or reject claim        |
| Stale memory                           | Revision/freshness checks     | Revalidate                             |
| Cross-tenant memory access             | Authorization test            | Deny before exposure                   |
| Pending tool call during compaction    | Protocol-state check          | Complete tool cycle first              |
| External write outcome unknown         | Operation ledger              | Reconcile, don't infer from summary    |

# Part 17 — Evaluation strategy

We now need to evaluate not just how much context is saved, but whether the agent still performs its task correctly.

## 17.1 Five metric families

| Family             | Metrics                                                  |
| ------------------ | -------------------------------------------------------- |
| Cache efficiency   | Hit rate, cache read/write tokens, estimated savings     |
| Context efficiency | Active tokens, cleared tokens, compaction frequency      |
| Answer quality     | Factual accuracy, source grounding, task coverage        |
| Reliability        | Resume success, missing-evidence rate, state consistency |
| Operations         | Latency, cost per accepted task, error rate              |

A context strategy that cuts input costs by 70% but doubles factual errors is not an improvement.

## 17.2 Context strategy comparison

Build a representative benchmark with multiple long-running tasks.

Compare:

| Configuration | Description                                               |
| ------------- | --------------------------------------------------------- |
| Baseline      | Full history, no caching or compaction                    |
| Cache only    | Stable-prefix caching                                     |
| Clearing      | Cache plus bounded tool-result clearing                   |
| Compaction    | Cache plus on-demand compaction                           |
| Hybrid        | Cache, clearing, compaction, and external evidence memory |

Measure complete task quality and total cost.

For example, use a known repository with expected architectural findings, source references, and required negative-test coverage.

## 17.3 A context-retention regression test

Suppose three findings are required to survive compaction:

```python
REQUIRED_FACTS = {
    "principal_from_verified_token",
    "repository_uses_tenant_filter",
    "negative_tests_incomplete",
}

```

The application can inspect the structured state recovered after compaction.

```python
def check_retained_facts(
    retained_ids: set,
    required_ids: set,
) -> dict:
    missing = required_ids - retained_ids
    return {
        "complete": not missing,
        "retained_fraction": (
            len(required_ids & retained_ids)
            / len(required_ids)
            if required_ids
            else 1.0
        ),
        "missing": sorted(missing),
    }


result = check_retained_facts(
    retained_ids={
        "principal_from_verified_token",
        "repository_uses_tenant_filter",
    },
    required_ids=REQUIRED_FACTS,
)
print(result)

```

This validates coverage of required fact identifiers.

It doesn't verify the correctness of the underlying claims; that remains an evidence-validation task.

## 17.4 Evaluate cache behavior with real usage

Calculate cache-read fraction:

$$ \text{Cache Read Fraction} = \frac{\text{Cache Read Tokens}} {\text{Total Input Tokens}} $$

Calculate approximate token savings or cost savings using the actual model's current pricing.

Then evaluate factual and task outcomes separately.

A useful final operational metric is:

$$ \text{Cost per Accepted Task} = \frac{\text{Total Execution Cost}} {\text{Accepted Completions}} $$

This is often more meaningful than cost per model call.

A cheaper but unreliable context strategy may produce more retries and failed runs.

# Part 18 — Designing the production context manager

Let's integrate the mechanisms into one architecture.

```mermaid
flowchart TD
    Req["Agent Run · Authenticated Identity · Pinned Configuration"] --> Ctrl["Context Controller"]

    subgraph ControllerComponents ["Context Controller Responsibilities"]
        direction TB
        Ctrl --> CB["Context Budget<br/>(Token accounting)"]
        Ctrl --> CP["Cache Planner<br/>(Stable-prefix strategy)"]
        Ctrl --> RP["Retrieval Planner<br/>(Relevant evidence)"]
        Ctrl --> EC["Edit Controller<br/>(Tool-result clearing)"]
        Ctrl --> CC["Compaction Controller<br/>(Summary lifecycle)"]
        Ctrl --> MA["Memory Adapter<br/>(Durable references)"]
        Ctrl --> PV["Provenance Validator<br/>(Source integrity)"]
        Ctrl --> PG["Policy Guard<br/>(Data and instruction trust)"]
    end

    Ctrl --> API["Claude Messages API / Agent SDK Context"]
    Ctrl --> Store1["Evidence & Artifact Store"]
    Ctrl --> Store2["Run & Operation Store"]

```

## 18.1 End-to-end lifecycle


```mermaid
sequenceDiagram
    autonumber
    actor Runtime as Agent Runtime
    participant Ctrl as Context Controller
    participant Store as Durable Store
    participant Claude as Claude Messages API

    Runtime->>Ctrl: Prepare next turn
    Ctrl->>Store: Load task state and source references
    Store-->>Ctrl: Return verified state and evidence
    Ctrl->>Ctrl: Select relevant context & count tokens
    
    alt Stable prefix reusable
        Ctrl->>Ctrl: Preserve cache breakpoints
    end

    alt Old tool results dominate
        Ctrl->>Ctrl: Configure server-side tool result clearing
    end

    alt Historical conversation dominates
        Ctrl->>Store: Ensure critical evidence persisted
        Ctrl->>Claude: Request compaction at safe boundary
        Claude-->>Ctrl: Signed summary block
        Ctrl->>Store: Persist compaction record
    end

    Ctrl->>Claude: Send assembled request (system, tools, messages)
    Claude-->>Runtime: Response & token usage telemetry
    Runtime->>Store: Record findings, outcomes & updated state

```

## 18.2 Why the context controller shouldn't own everything

The controller can decide which evidence to include.

It must not be permitted to change a user's authorization, mark unverified operations successful, or invent a missing business result.

Those belong to trusted application services.

Similarly, the evidence store must enforce tenant access rather than relying on the model to ignore unauthorized documents.

## 18.3 Messages API versus Agent SDK

| Concern                    | Custom Messages API runtime   | Claude Agent SDK                                     |
| -------------------------- | ----------------------------- | ---------------------------------------------------- |
| Prompt assembly            | Application-controlled        | More harness-managed                                 |
| Cache breakpoints          | Direct API control            | Harness-managed behavior and supported configuration |
| Tool-result clearing       | Direct context-management API | Depends on harness support                           |
| Compaction                 | Direct API beta features      | Built-in session/context management                  |
| Long-term memory           | Application tool/store        | Harness memory plus application stores               |
| Session persistence        | Application-defined           | SDK sessions and storage options                     |
| Durable operation recovery | Application-owned             | Still application-owned                              |
| Evidence provenance        | Application-owned             | Still needs application validation                   |

This is why context-management behavior should be treated as an explicit adapter capability.

A model-agnostic runtime shouldn't assume every provider or managed harness exposes equivalent cache and compaction primitives.

# Part 19 — Architectural decisions and trade-offs

| Decision                     | Benefits                                | Costs and risks                                     |
| ---------------------------- | --------------------------------------- | --------------------------------------------------- |
| Automatic caching            | Simple setup and growing-prefix reuse   | Less precise breakpoint control                     |
| Explicit breakpoints         | Precise stable-prefix design            | More configuration and invalidation complexity      |
| Five-minute TTL              | Lower write premium                     | Shorter reuse window                                |
| One-hour TTL                 | Better for spaced interactions          | Higher cache-write cost                             |
| Tool-result clearing         | Frees context occupied by old results   | Can invalidate cached prefixes                      |
| On-demand compaction         | Precise timing and continuation control | Additional API call and orchestration               |
| Threshold compaction         | Simpler automated management            | Less precise control of timing                      |
| Custom summarization         | Full control of retained state          | More code, evaluation, and maintenance              |
| External memory              | Cross-session continuity                | Freshness, security, and retrieval responsibilities |
| Artifact references          | Large evidence stays outside context    | Requires authorized artifact retrieval              |
| Full transcript retention    | Strong audit and debugging evidence     | Privacy, storage, and retention costs               |
| Aggressive context reduction | Lower input pressure                    | Greater risk of losing useful information           |

## 19.1 Recommended engineering sequence

For a new agent application, a sensible progression is:

1. Measure actual context and token usage.
2. Establish stable prompt components and enable automatic caching.
3. Keep large tool results outside the context when possible.
4. Add source-backed external evidence references.
5. Enable supported tool-result clearing when historical results dominate.
6. Add on-demand compaction at safe task boundaries.
7. Validate retained facts and unresolved work after compaction.
8. Tune thresholds using cost-per-accepted-task and factual accuracy.

The order matters.

There is little benefit in adding a sophisticated compaction subsystem if the real problem is that your agent repeatedly loads irrelevant documents.

# Part 20 — Connecting Weeks 1–5

| Previous learning                      | Connection to this module                                   |
| -------------------------------------- | ----------------------------------------------------------- |
| Week 1 — Tokens and context windows    | Establish actual input/output limits                        |
| Week 1 — Stateless Messages API        | Repeated history creates caching opportunities              |
| Week 2 — Agent loop                    | Context grows across model–tool iterations                  |
| Week 2 — Durable execution             | Business state must survive context reduction               |
| Week 3 — Tool contracts and MCP        | Tool results can dominate working context                   |
| Week 3 — Reliability                   | Uncertain outcomes cannot be resolved through summaries     |
| Week 4 — Agent SDK sessions            | Managed harnesses provide their own context lifecycle       |
| Week 4 — Auto-memory                   | Reusable project knowledge lives outside one conversation   |
| Week 5, Module 1 — Prompt architecture | Stable components support caching and clear authority       |
| Week 5, Module 2 — Retrieval           | Selective evidence reduces context growth before compaction |
| Week 5, Module 3 — Context strategy    | Coordinates cost, size, continuity, and correctness         |

The combined design can be expressed conceptually as:

$$ \text{Effective Context Strategy} = \text{Selection} + \text{Caching} + \text{Editing} + \text{Compaction} + \text{Durable References} $$

Each component addresses a different constraint.

The objective is not to minimize tokens at any cost.

The objective is to preserve the information required for reliable decisions while controlling execution cost and context pressure.

# Module 3 — Knowledge consolidation

## Twelve principles to retain

1. Caching is an economic optimization. Cached tokens still occupy context capacity.
2. Cache prefixes must remain stable. Changes early in the prompt can invalidate downstream reuse.
3. Five-minute and one-hour TTLs have different economics. Choose based on measured reuse patterns.
4. Count all input categories. Ordinary input, cache writes, and cache reads contribute to total context usage.
5. Compaction is lossy context reduction. It must preserve enough task state to continue correctly.
6. On-demand compaction provides explicit control. Handle signed blocks and continuation rules exactly.
7. Threshold compaction has different semantics. Do not treat all compaction modes as interchangeable.
8. Tool-result clearing removes obsolete observations. It does not delete authoritative evidence or external state.
9. Context editing can invalidate prompt caches. Measure the trade-off between clearing and cache rebuilding.
10. Persistent memory and artifacts enable selective recovery. Preserve source IDs, versions, and access controls.
11. Compaction cannot authorize actions or confirm external effects. Keep those in trusted persistent systems.
12. Evaluate context quality, not just token savings. Factual accuracy, coverage, and accepted-task cost are essential metrics.

## Recommended official reading

- [Anthropic — Prompt caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching)
- [Compaction overview](https://platform.claude.com/docs/en/build-with-claude/compaction)
- [On-demand compaction and signed summary blocks](https://platform.claude.com/docs/en/build-with-claude/compaction-on-demand)
- [Threshold-triggered compaction](https://platform.claude.com/docs/en/build-with-claude/compaction-threshold)
- [Tool-result and thinking-block clearing](https://platform.claude.com/docs/en/build-with-claude/context-editing)
- [Token counting](https://platform.claude.com/docs/en/build-with-claude/token-counting)
- [Context windows and context rot](https://platform.claude.com/docs/en/build-with-claude/context-windows)
- [Current model and prompt-cache pricing](https://platform.claude.com/docs/en/about-claude/pricing)
- [Cookbook — Memory, compaction and tool clearing](https://platform.claude.com/cookbook/tool-use-context-engineering-context-engineering-tools)

