---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 7 · MODULE 4

# Model Routing, Cost Optimization & Performance Engineering

Deep Dive · Model Selection · Cascades · Prompt Caching · Batch Processing · Token Economics · Latency · Evaluation

In Week 7, Module 3, we designed a scalable execution platform using queues, worker pools, leases, fencing, tenant quotas, distributed rate limits, and durable workflows.

Now we address a different optimization problem.

Given an authorized task and a limited budget, which model and execution strategy should we choose to produce an accepted result at the lowest practical cost and latency?

Consider three tasks:

- Extract structured fields from 10,000 documents.
- Investigate an unfamiliar authentication implementation.
- Design a migration strategy for a distributed payment platform.

All three can involve Claude. But using the same model, reasoning effort, context size, and execution strategy for every task can be inefficient.

The first might benefit from an economical model and asynchronous batching. The second may benefit from a capable tool-using model with selective retrieval. The third may justify stronger reasoning and more extensive verification.

Yet the cheapest model per token is not necessarily the cheapest model per completed task.

A more capable model might need fewer retries, shorter tool loops, and less human intervention.

Anthropic's model-optimization guidance explicitly recommends comparing cost per completed task rather than treating token price as the sole selection criterion. 

+1



> Core architectural principle: Model selection is an application-controlled optimization decision under correctness, security, latency, capability, and cost constraints. Routing may change how work is performed, but it must never relax authorization or acceptance requirements.

## Learning objectives

This module integrates nine areas:

1. Model selection as a constrained optimization problem.
2. Capability-aware routing and reasoning-effort selection.
3. Model cascades and validation-based escalation.
4. Token budgets and complete cost accounting.
5. Prompt caching and its economics.
6. Batch processing for noninteractive workloads.
7. Latency decomposition and throughput optimization.
8. Python routers, estimators, and cost ledgers.
9. Production evaluation, failure modes, and architecture trade-offs.

No quizzes or exam questions.

# Part 1 — Define what we are optimizing

A naive optimizer asks:

> Which model costs the least per million tokens?

A production optimizer asks:

> Which configuration meets the task's acceptance conditions at the best overall cost and latency?

These are different questions.

## 1.1 The actual unit of value

A model invocation is not necessarily a completed task.

One user request may require:

```text
Model call
    → Retrieval
    → Model call
    → Tool execution
    → Model call
    → Verification
    → Accepted result

```

A failed attempt may need another call, another retrieval step, or an entirely new run.

The relevant economic unit is therefore the accepted task, not the model message.

## 1.2 Model invocation cost versus task cost



$$ C_{\text{task}} = C_{\text{inference}} + C_{\text{tools}} + C_{\text{retrieval}} + C_{\text{verification}} + C_{\text{retries}} + C_{\text{infrastructure}} $$



Depending on the application, human review and incident costs may also be significant.

For a read-only document classifier, inference may dominate.

For a code-execution agent, sandbox costs, repeated builds, and testing may be substantial.

For a consequential operations agent, approval and recovery can matter as much as inference.

## 1.3 Four competing objectives

Correctness

Does the task meet independent acceptance criteria?

Latency

How soon is an accepted result available?

Cost

How much end-to-end work does completion consume?

Reliability

Will the workflow recover and preserve correct effects?

Security and authorization are additional hard constraints, not qualities we should freely trade away for lower cost.

## 1.4 A constrained optimization formulation

Let configuration $a$ include:

- Model.
- Reasoning-effort level.
- Context strategy.
- Maximum output budget.
- Tool configuration.
- Caching strategy.
- Execution mode.
- Verification strategy.

We want:



$$ \min_a E[C_{\text{accepted}}(a)] $$



subject to:



$$ \begin{aligned} P(\text{accepted}\mid a)&\ge q_{\min}\\\ P(T\le D\mid a)&\ge s_{\min}\\\ \text{capabilities}(a)&\supseteq \text{required features}\\\ \text{security policy}(a)&=\text{satisfied} \end{aligned} $$



Where $q_{\min}$ is the minimum acceptable task-success rate, $D$ is a deadline, and $s_{\min}$ is the required probability of meeting it.

These probabilities must come from evaluations or operational data, not from invented model-confidence numbers.

## 1.5 The Pareto frontier

An architecture is dominated if another option is at least as good in quality, cost, and latency, and strictly better in one.

The meaningful candidates are the nondominated choices.

Illustrative cost–quality frontier

Fictional candidate measurements. Better quality is higher; lower cost is preferable.

65%73.75%82.5%91.25%100%00.150.30.50.6

The $0.55 candidate is unattractive in this example because it costs more than the $0.40 candidate while performing worse.

But selecting among the remaining candidates still requires the application's minimum quality and latency requirements.

# Part 2 — Model capability is more than intelligence

Model selection should begin with a capability filter, not a cost ranking.

## 2.1 Define the task requirements

A task may require:

| Capability               | Example                                            |
| ------------------------ | -------------------------------------------------- |
| Strong reasoning         | Distributed transaction design                     |
| Tool use                 | Repository investigation                           |
| Structured output        | Extracting business data                           |
| Long context             | Reviewing large technical documents                |
| Vision                   | Interpreting architecture diagrams                 |
| Fast response            | Interactive classification                         |
| High output capacity     | Producing a long structured artifact               |
| Supported execution mode | Compatibility with batching or another API feature |

If a required feature isn't supported by a candidate model or API configuration, the candidate is ineligible.

A cheaper price can't compensate for a missing capability.

## 2.2 Claude model families

Current Anthropic guidance differentiates economical, general-purpose, and stronger agentic models.

| Model family  | Useful starting point                                              |
| ------------- | ------------------------------------------------------------------ |
| Claude Haiku  | High-volume routing, classification, extraction, low-latency tasks |
| Claude Sonnet | Broad coding, analysis, and agentic workloads                      |
| Claude Opus   | Complex coding, long-running agentic and enterprise work           |
| Claude Fable  | Particularly demanding long-horizon reasoning where available      |

These are starting hypotheses, not guaranteed quality rankings for every application. Model availability, exact capabilities, and prices change. 

## 2.3 Three model-selection strategies

Cost-first: Start with a capable inexpensive configuration and escalate if evaluation shows it cannot meet the quality target.

Capability-first: Start with a stronger model, establish a reliable baseline, and optimize toward less expensive configurations.

Role-based: Assign different models to different workflow nodes according to their requirements.

For production systems with consequential decisions, capability-first benchmarking is often easier to reason about: establish correctness before optimizing expense.

For high-volume routine classification, cost-first exploration can be appropriate.

## 2.4 Model selection and reasoning effort are separate controls

A single model can support different reasoning-effort settings.

For example, a complex task may require higher effort, while extraction from a clearly formatted document may not.

Changing model and changing effort are different experimental treatments.

A useful configuration identity is:

```python
model_id
model_version
effort
max_tokens
tool_configuration
prompt_version
context_strategy
execution_mode

```

Without recording the complete configuration, a comparison labeled "Model A versus Model B" may actually be comparing several differences simultaneously.

Anthropic's optimization guidance recommends testing effort settings before assuming that switching models is the best optimization lever. 

## 2.5 Don't let the model assign its own privilege

The router may choose a stronger model for a high-risk task.

That must not grant additional tool permissions.

For example:

```text
Complexity: high
Model: high-capability
Allowed tools: repository reads only

```

Those fields are compatible.

Model capability and execution authority are orthogonal.

# Part 3 — The production routing architecture

```mermaid
flowchart TD
    Contract["Task Contract"] --> Filter["Capability and Policy Filter"]
    Filter --> Router["Model Router"]
    Router --> Ranking["Evaluation-Based Candidate Ranking"]
    Ranking --> Admission["Budget and Deadline Admission"]
    Admission --> Selected["Selected Model + Effort"]
    Selected --> Exec["Execute Bounded Work"]
    Exec --> Validator["Independent Validator"]
    Validator --> Acc{"Accepted?"}
    
    Acc -- "Yes" --> Artifact["Accepted Artifact"]
    Artifact --> Ledger["Usage and Cost Ledger"]
    
    Acc -- "No" --> EscCheck{"Safe escalation permitted?"}
    EscCheck -- "Yes" --> Capable["More Capable Configuration"]
    Capable --> Exec
    EscCheck -- "No" --> Incomplete["Incomplete / Escalate"]
    Incomplete --> Ledger

```

This router has three levels of decision-making.

Eligibility: Can the configuration support the task under current policy?

Ranking: Among eligible configurations, which is expected to perform best?

Admission: Does the selected configuration fit the remaining financial, time, and rate-limit budgets?

## 3.1 Why routing should be deterministic where possible

Some inputs come from trusted metadata:

```python
task_type = extraction
requires_vision = false
requires_tools = false
deadline_class = offline
data_classification = internal

```

Those are strong routing signals.

Other requirements may need semantic interpretation, such as whether a requested architectural analysis is genuinely complex.

A model classifier can help infer task characteristics, but it should propose a profile for validation—not directly override hard security controls.

## 3.2 A routing contract

```json

{
  "task_id": "review-100",
  "task_class": "architecture_review",
  "required_capabilities": [
    "structured_output",
    "tool_use"
  ],
  "quality_tier": "high",
  "latency_class": "interactive",
  "max_cost_usd": 0.75,
  "deadline_seconds": 90,
  "allowed_execution_modes": [
    "synchronous"
  ],
  "policy_version": "policy-v7"
}


```

A production controller should establish these fields through authenticated inputs and trusted rules.

The model may help classify a task, but it cannot independently set the budget or loosen the policy.

# Part 4 — Model cascades and escalation

A cascade starts with one configuration, validates its result, and invokes a more capable or expensive configuration only when necessary.

It resembles retrying, but the purpose is different.

Retry: Repeat an operation because of a transient failure.

Escalation: Change the execution strategy because the previous result did not satisfy the required quality.

## 4.1 Basic cascade

```mermaid
flowchart TD
    Task["Task"] --> Econ["Economical Configuration"]
    Econ --> Val["Structured and Semantic Validation"]
    Val --> Acc{"Accepted?"}
    
    Acc -- "Yes" --> FinalAcc["Final Accepted Result"]
    
    Acc -- "No" --> EscBudget{"Escalation Budget Available?"}
    EscBudget -- "No" --> Incomplete["Incomplete"]
    EscBudget -- "Yes" --> Capable["More Capable Configuration"]
    
    Capable --> Reval["Revalidate"]
    Reval --> StillAcc{"Accepted?"}
    StillAcc -- "Yes" --> FinalAcc
    StillAcc -- "Still rejected" --> HumanReview["Human Review / Incomplete"]

```

This can work especially well when many tasks are easy but a minority need deeper reasoning.

## 4.2 Expected cascade cost

Assume:

- First attempt costs $C_1$.
- Probability the first attempt fails validation is $p_f$.
- Escalated attempt costs $C_2$.
- Validation itself costs $C_v$.

Then:



$$ E[C_{\text{cascade}}] = C_1+C_v+p_f(C_2+C_{v2}) $$



This assumes one initial attempt and at most one escalation, with no correlated infrastructure costs.

If the first configuration succeeds for 90% of tasks, the expensive configuration runs only 10% of the time.

But if it fails for 80%, the system pays for two attempts on most tasks.

## 4.3 Numerical example

Consider hypothetical costs:

| Component            | Cost  |
| -------------------- | ----- |
| First model          | $0.03 |
| Initial validation   | $0.01 |
| Escalated model      | $0.15 |
| Escalated validation | $0.01 |

If 20% of tasks escalate:



$$ E[C]=0.03+0.01+0.2(0.15+0.01)=\\$0.072 $$



A direct strong-model strategy might cost $0.16 per attempt in this illustrative scenario.

But the cascade is economical only if it reaches the required acceptance quality and latency.

## 4.4 The failure-correlation problem

A cascade can fail because the first and second models make similar mistakes.

For example, both may rely on the same outdated retrieved document.

Switching models doesn't fix missing evidence.

An improved escalation path may need to change the context strategy rather than merely the model:

```text
First attempt fails grounding
    ↓
Retrieve additional authoritative sources
    ↓
Rebuild context
    ↓
Use same or stronger model
    ↓
Revalidate

```

Choose escalation based on the actual failure class.

## 4.5 Failure-aware escalation matrix

| Failure                  | Better response                                                   |
| ------------------------ | ----------------------------------------------------------------- |
| Invalid JSON             | Retry formatting under a bounded policy or use structured outputs |
| Missing source           | Retrieve authorized evidence                                      |
| Unsupported claim        | Revise or investigate evidence                                    |
| Insufficient reasoning   | Increase effort or use stronger model                             |
| Context overflow         | Reduce/compact context correctly                                  |
| Provider transient error | Bounded backoff retry                                             |
| Tool unauthorized        | Deny; don't switch models to bypass policy                        |
| Approval required        | Suspend for human decision                                        |
| External effect unknown  | Reconcile, not regenerate the action                              |

Escalation should not erase the failure's real meaning.

## 4.6 Time constraints matter

A cascade introduces sequential latency.

If the first attempt takes 12 seconds and the second takes 25 seconds, a rejected first attempt creates a much longer path.

For tight deadlines, a stronger first-pass configuration may be preferable.

For offline tasks, a cascade can be economical even if some results take longer.

# Part 5 — Token budgeting from first principles

Token budgeting involves more than setting `max_tokens`.

A production request has several independent limits:

- Model context capacity.
- Maximum output allowance.
- Provider rate limits.
- Financial budget.
- Total workflow deadline.

## 5.1 Context budget

Let $W$ be the model context window.

A planning budget is:



$$ B_{\text{usable input}} = W-B_{\text{output reserve}}-B_{\text{other headroom}} $$



Within the input budget:



$$ B_{\text{input}} = B_{\text{instructions}} + B_{\text{tools}} + B_{\text{history}} + B_{\text{evidence}} + B_{\text{task}} $$



This is a conceptual planning model. Exact context accounting also depends on message formatting, model behavior, and supported features.

| Context Component | Allocation | Budget Share | Purpose & Retention Policy |
| :--- | :--- | :--- | :--- |
| **Instructions + Tools** | 15k | 15% | Fixed system instructions & validated tool declarations (cached) |
| **History** | 20k | 20% | Compressed conversation turn summaries & compact observations |
| **Evidence** | 45k | 45% | Active working evidence and retrieved code snippets |
| **Output + Reserve** | 20k | 20% | Generation room and unexpected tool payload margin |

Illustrative budget allocation, not a recommended Claude model limit.

## 5.2 More context is not always better

Adding unrelated documents may:

- Increase input cost.
- Reduce relevance density.
- Increase prefill work.
- Complicate grounding.
- Create more injection exposure.
- Decrease effective evidence utilization.

A good context builder selects the relevant authorized evidence, not the largest possible evidence set.

This connects directly to Week 5.

## 5.3 Count actual tokens

Character counts and word counts are rough proxies.

Anthropic provides a token-counting endpoint that accepts structured Messages inputs and can help plan context size and cost. Its support has documented exceptions for certain server tools and externally referenced media. 

### Python example

```python
import os
import anthropic

client = anthropic.Anthropic()

def count_prompt_tokens(
    *,
    system_prompt: str,
    user_prompt: str,
    model_id: str,
) -> int:
    result = client.messages.count_tokens(
        model=model_id,
        system=system_prompt,
        messages=[
            {
                "role": "user",
                "content": user_prompt,
            }
        ],
    )
    return result.input_tokens

model = os.environ["CLAUDE_MODEL"]
tokens = count_prompt_tokens(
    system_prompt="You are an architecture reviewer.",
    user_prompt="Review the supplied design.",
    model_id=model,
)

```

The returned count is an estimate for the supplied request.

The final `messages.create()` usage is still the appropriate source for actual billed token categories.

## 5.4 Don't truncate blindly

If the context budget is exceeded, avoid simply cutting off the oldest or largest text.

The removed text might contain:

- An important user constraint.
- An approval limitation.
- A source qualifier.
- A required negative test.
- A previous unresolved issue.

A better response is to rebuild a smaller context that preserves task requirements, authoritative state, and relevant evidence references.

## 5.5 Token usage categories

With prompt caching, a Claude response can report:

- `input_tokens`
- `cache_creation_input_tokens`
- `cache_read_input_tokens`
- `output_tokens`

The full input count is:



$$ T_{\text{input total}} = T_{\text{uncached}} + T_{\text{cache write}} + T_{\text{cache read}} $$



But these categories have different prices, and cached reads are treated differently under the default ITPM rate-limit accounting. 

+1



# Part 6 — Prompt caching as an economic optimization

Prompt caching allows repeated prompt prefixes to be reused.

It is especially useful when multiple tasks share long instructions, tool schemas, or stable source context.

## 6.1 The cache-prefix principle

Claude evaluates cacheable prefixes in this order:

```text
Tools
   ↓
System
   ↓
Messages

```

A cache breakpoint identifies the end of a reusable prefix.

Changing content before that breakpoint can invalidate the corresponding cache entry. 

## 6.2 Stable prefix versus dynamic suffix

```mermaid
flowchart TD
    subgraph CachePrefix["Stable Reusable Prefix (Cached)"]
        Tools["Stable Tool Definitions"]
        Sys["Stable System Instructions"]
        Context["Versioned Shared Context"]
    end

    CachePrefix --> Breakpoint["Cache Breakpoint"]
    
    subgraph DynamicSuffix["Dynamic Suffix (Uncached)"]
        Evidence["Task-Specific Evidence"]
        User["Current User Request"]
    end

    Breakpoint --> DynamicSuffix
    DynamicSuffix --> Claude["Claude Messages API"]

```

Place frequently reused material early.

Place task-specific material after the reusable prefix.

For example:

Good candidate for caching: A stable architecture-review system prompt with consistent tool definitions.

Poor candidate: A continually changing run ID and timestamp placed before the cache breakpoint.

## 6.3 Why prompt ordering affects economics

Suppose ten requests share the same 30,000-token instruction/context prefix.

Without caching, the repeated prefix is processed as ordinary input each time.

With caching, the first request writes the prefix and later requests can read it at the cache-hit price, subject to TTL and cache compatibility.

That can reduce both cost and processing time.

## 6.4 Cache economics

Let:

- $P_i$: Base input price.
- $P_w$: Cache-write price.
- $P_r$: Cache-read price.
- $N$: Number of requests using an identical prefix.
- $T$: Prefix token count.

| Caching Scenario | Cost Formulation | Architectural Condition |
| :--- | :--- | :--- |
| **Uncached Baseline** | 7045 C_{\text{plain}} = \frac{N \cdot T \cdot P_i}{10^6} 7045 | Baseline inference cost where every request pays full input token rates |
| **Cached Amortized** | 7045 C_{\text{cached}} = \frac{T \cdot [P_w + (N - 1)P_r]}{10^6} 7045 | Amortized cost with 1 cache creation write and  - 1$ cache read hits |

Caching is economical whenever the initial write overhead is amortized across subsequent cache read hits ( + (N - 1)P_r < N \cdot P_i$).

This simplified model assumes the cache stays valid and every subsequent request hits the same entry.

## 6.5 TTL and pricing

The current Claude caching documentation supports:

- Default five-minute cache lifetime.
- Optional one-hour cache lifetime.
- Explicit breakpoints and top-level automatic caching.
- A limit on explicit cache breakpoints.

The usual standard cache-write multipliers are 1.25× the base input rate for five-minute writes and 2× for one-hour writes. Cache-read pricing is model-dependent, so use the current pricing table rather than assuming one universal multiplier. 

+1



## 6.6 Cache break-even example

Assume a hypothetical configuration with:

- Base input price = $2 per million.
- Five-minute write price = $2.50 per million.
- Read price = $0.10 per million.
- Reusable prefix = 40,000 tokens.

Without caching, one request costs $0.08 for that prefix.

The initial cache write costs $0.10.

Each later hit costs $0.004.

Reusable-prefix cost across repeated requests

Illustrative prices and perfect cache reuse; excludes dynamic input and output.

Without cacheWith cache

$0$0.25$0.5$0.75$1123510

In this simplified scenario, reuse across just two requests makes caching cheaper.

Actual savings vary with the model, TTL, prompt structure, and hit rate.

## 6.7 Python: explicit cache breakpoint

```python
import os
import anthropic

client = anthropic.Anthropic()
STABLE_SYSTEM = """You are a software architecture reviewer.
Use only authorized evidence.
Preserve source provenance.
Distinguish verified findings from hypotheses.""".strip()

response = client.messages.create(
    model=os.environ["CLAUDE_MODEL"],
    max_tokens=800,
    system=[
        {
            "type": "text",
            "text": STABLE_SYSTEM,
            "cache_control": {
                "type": "ephemeral",
            },
        }
    ],
    messages=[
        {
            "role": "user",
            "content": (
                "Review the authentication module "
                "using the provided evidence."
            ),
        }
    ],
)

```

A cache breakpoint doesn't guarantee a cache hit.

The prefix must satisfy eligibility and reuse conditions.

Short prompts may not reach the minimum cacheable token threshold for the selected model.

## 6.8 Common causes of cache misses

- Changing the tool registry.
- Changing system instructions.
- Injecting timestamps or random IDs into the reusable prefix.
- Modifying source context before the breakpoint.
- Changing thinking or effort configuration.
- Reordering content.
- Allowing the TTL to expire.
- Switching incompatible model configurations.

Current documentation notes that changing effort or thinking settings can also invalidate relevant prompt cache prefixes. 

## 6.9 Cache-aware routing

Caching and model routing can interact.

For example, ten tasks routed to the same model with an identical prefix may benefit from reuse.

Routing each task to a different model may fragment the cache.

This does not mean all tasks should use one model. It means the router should account for cache hit probability as one factor in estimated cost.

Never reuse another tenant's confidential prompt content merely to improve cache hit rate. Cache strategy must respect the application's data-isolation rules.

# Part 7 — Batch processing versus interactive execution

Batching changes when work is processed, not just which model runs it.

A batch is appropriate when individual requests are independent and immediate answers aren't required.

## 7.1 Interactive and batch architecture

Interactive path

```mermaid
flowchart LR
    subgraph Interactive["Interactive Path (Latency-Optimized)"]
        Req1["Request"] --> Claude1["Claude"] --> Resp1["Immediate Response"]
    end
    
    subgraph Batch["Batch Path (Cost-Optimized: 50% Discount)"]
        Reqs["Many Requests"] --> Sub["Batch Submission"] --> Proc["Async Processing"] --> Ret["Result Retrieval"]
    end

```

Optimize responsiveness and user-visible latency.

Batch path


Optimize throughput and cost when results can arrive later.

## 7.2 Good batch workloads

Examples include:

- Classifying large document collections.
- Extracting structured records from archived files.
- Running offline evaluation datasets.
- Generating summaries for a historical corpus.
- Comparing several prompt or model configurations across a benchmark.

These requests should be independently processable.

## 7.3 Poor batch workloads

Batching is usually unsuitable when:

- A user needs an immediate answer.
- Each request depends on the preceding response.
- Claude must interactively decide which tool to call next.
- A consequential operation requires real-time approval.
- The workflow has a tight deadline inconsistent with asynchronous completion.

A production architecture can use batch processing for offline analysis stages while keeping interactive and consequential stages in a normal controlled execution path.

## 7.4 Current Claude batch characteristics

The Claude Message Batches API supports asynchronous processing with a 50% token discount relative to corresponding standard processing, subject to feature and pricing rules.

The documentation describes independently processed requests and result retrieval after asynchronous processing. Batches may take substantial time and have expiry limits; they should not be treated as an immediate-response interface. 

Batch processing has data-handling eligibility restrictions, including current limitations around zero data retention and HIPAA workloads. Those requirements must be checked before selecting the batch path.

## 7.5 Batch workflow state

```mermaid
flowchart TD
    Tasks["Independent Eligible Tasks"] --> Create["Create Batch"]
    Create --> Persist["Persist Batch and Task IDs"]
    Persist --> Submit["Submit Batch"]
    Submit --> Proc["Processing"]
    Proc --> Ret["Retrieve Individual Results"]
    Ret --> Val["Validate Each Result"]
    Val --> Acc{"Accepted?"}
    
    Acc -- "Yes" --> Store["Store Artifact"]
    Acc -- "No" --> Retry["Retry or Escalate Independently"]

```

The application should retain a mapping between every batch request's custom ID and its original task contract.

Do not assume batch output order matches submission order.

## 7.6 Python: submit a batch

```python
import os
import anthropic

client = anthropic.Anthropic()
model_id = os.environ["CLAUDE_MODEL"]

requests = [
    {
        "custom_id": "doc-001",
        "params": {
            "model": model_id,
            "max_tokens": 500,
            "messages": [
                {
                    "role": "user",
                    "content": (
                        "Extract the document category "
                        "from document A."
                    ),
                }
            ],
        },
    },
    {
        "custom_id": "doc-002",
        "params": {
            "model": model_id,
            "max_tokens": 500,
            "messages": [
                {
                    "role": "user",
                    "content": (
                        "Extract the document category "
                        "from document B."
                    ),
                }
            ],
        },
    },
]

```

The prompts are deliberately simple to demonstrate the API shape. A real extraction system should specify a typed output contract, validation rules, and source provenance.

## 7.7 Retrieve results when processing ends

```text
batch_state = client.messages.batches.retrieve(    batch.id)if batch_state.processing_status == "ended":    for item in client.messages.batches.results(        batch.id    ):        print(item.custom_id, item.result.type)else:    print(        "Batch remains in:",        batch_state.processing_status,    )

```

This is a single status check, not a complete polling scheduler. A production job controller should persist the batch ID and check status at a bounded cadence, handle expiry, and reconcile missing or failed individual results.

Batch creation doesn't guarantee every request will succeed.

## 7.8 Batch and caching together

Caching and batching can sometimes be combined, but their behavior and pricing modifiers must be checked for the selected model and request configuration.

The economic benefit depends on whether the shared prefix is actually reused.

Batch request scheduling may differ from sequential interactive calls, so don't assume a particular cache hit sequence without examining observed usage.

# Part 8 — Latency engineering

Cost and quality are only part of the problem.

Interactive systems must also respond quickly enough to be useful.

We need to distinguish the different contributors to latency.

## 8.1 End-to-end latency decomposition

For a single sequential execution path:



$$ T_{\text{run}} = T_{\text{queue}} + T_{\text{retrieval}} + T_{\text{inference}} + T_{\text{tools}} + T_{\text{verification}} + T_{\text{other}} $$



For an interactive streamed response, two important metrics are:

Time to first token (TTFT): How long until the first generated token becomes available.

Total completion latency: How long until the final result is complete and accepted.

The two aren't interchangeable.

## 8.2 An illustrative execution timeline

| Phase | Latency | Share of Total | Primary Optimization Lever |
| :--- | :--- | :--- | :--- |
| **Queue / Admission** | 2 s | 11.1% | Concurrency scaling, fair queueing & admission limits |
| **Retrieval** | 3 s | 16.7% | Chunk indexing, parallel vector/keyword search |
| **Model Inference** | 8 s | 44.4% | Prompt caching, output token limits & faster model tiers |
| **Tool Execution** | 3 s | 16.7% | Concurrent tool calls, local caching & bounded timeouts |
| **Validation** | 2 s | 11.1% | Fast deterministic schemas & parallelized LLM-as-a-judge |

*Note: Illustrative timings. Actual request stages may overlap.*

The purpose of latency decomposition is to identify where optimization will matter.

If 70% of total time is spent waiting for an MCP database query, changing Claude models may make little difference.

## 8.3 TTFT versus output throughput

Model response time includes:

- Network and provider admission.
- Prompt processing/prefill.
- Generation.
- Streaming transport.

A larger input context may increase prefill work.

Longer generated outputs increase generation time.

A faster model may improve generation latency but might not compensate for excessive tool calls.

## 8.4 Streaming improves perceived latency

Streaming can show the user useful content before the entire response is generated.

But streaming doesn't automatically reduce the time required for final task acceptance.

For tool-using agents, an early text token may arrive long before the last necessary tool call finishes.

Track both user-perceived responsiveness and final verified completion.

## 8.5 Parallelism improves only the relevant critical path

Suppose an agent must perform three independent read-only analyses.

Sequential time:



$$ T_{\text{sequential}} = T_1+T_2+T_3 $$



Parallel time:



$$ T_{\text{parallel}} \approx \max(T_1,T_2,T_3)+T_{\text{join}} $$



However, parallelism may also create provider quota contention and higher total inference cost.

As Week 7, Module 3 showed, concurrency is useful only when shared capacity supports it.

## 8.6 Hedged requests

A hedged request sends a second attempt if the first is unusually slow, then accepts the first valid result.

This can reduce tail latency for certain read-only, independently repeatable operations.

But it doubles some work and may increase cost.

Never use speculative duplicate dispatch for consequential business writes without a rigorous idempotency and authorization contract.

For model generation, hedging also requires handling duplicate usage charges and validating the winning response.

## 8.7 Fast execution modes

Some Claude models offer faster generation modes at premium pricing.

A faster mode may be justified for latency-critical applications but economically unattractive for offline batch workloads.

Model selection, reasoning effort, and fast-mode pricing should be evaluated together rather than treated as independent free optimizations. 

# Part 9 — Provider throughput and scheduler integration

In Module 3, we studied distributed request, input-token, and output-token rate limits.

Model routing now adds another requirement: the scheduler must know which shared model limits the chosen configuration consumes.

## 9.1 Throughput-aware routing

```mermaid
flowchart TD
    Profile["Task Profile"] --> Cand["Eligible Model Candidates"]
    Cand --> Rank["Quality / Cost / Latency Ranking"]
    Rank --> RateLimit["Provider Rate Limit Admission"]
    RateLimit --> CapCheck{"Capacity available?"}
    
    CapCheck -- "Yes" --> Exec["Execute Selected Model"]
    CapCheck -- "No" --> WaitCheck{"Deadline allows waiting?"}
    
    WaitCheck -- "Yes" --> Queue["Queue / Wait"]
    Queue --> RateLimit
    WaitCheck -- "No" --> Alt["Try Valid Alternative"]
    Alt --> RateLimit
    
    Exec --> Obs["Observe Usage and Latency"]
    Obs --> Ledger["Usage Ledger"]

```

A model can be an excellent quality/cost choice but currently saturated.

The router may choose a different eligible configuration if the application's policy and evaluations support that fallback.

## 9.2 Cache-aware ITPM

Under the default Claude ITPM calculation, cache-read tokens do not count toward uncached input-token throughput.

The relevant counted input generally includes uncached input and cache-creation tokens. 

Therefore, stable-prefix caching can improve both cost efficiency and effective provider throughput.

But the scheduler must still account for total context size and output generation.

## 9.3 Avoid retry amplification

Suppose:

- The SDK retries twice.
- The application retries three times.
- A worker reschedules the task twice.

The resulting attempts can multiply unexpectedly.

Define a single retry owner for each failure class and maintain a global attempt budget.

The rate limiter should receive feedback from the entire workflow, not only an individual API call.

## 9.4 Model fallback is not always safe

Switching models can change:

- Tokenization.
- Tool-use behavior.
- Structured-output compatibility.
- Context and output limits.
- Reasoning characteristics.
- Cache eligibility.
- Quality distribution.

A fallback candidate must have passed its own evaluations.

Don't treat all model identifiers as interchangeable strings.

# Part 10 — Python: a capability-aware model router

We'll create a model-neutral Python router.

It will use trusted task requirements and an evaluated model catalog.

The examples don't require API access, so we can test routing decisions independently of Claude.

## 10.1 Core contracts

```python
# routing.pyfrom dataclasses import dataclassfrom enum import Enumfrom typing import FrozenSet, Optionalclass LatencyClass(str, Enum):    INTERACTIVE = "interactive"    STANDARD = "standard"    OFFLINE = "offline"@dataclass(frozen=True)class TaskProfile:    task_id: str    task_class: str    required_features: FrozenSet[str]    minimum_quality: float    max_predicted_latency_s: float    max_estimated_cost_usd: float    latency_class: LatencyClass    batch_allowed: bool = False@dataclass(frozen=True)class ModelConfig:    config_id: str    model_id: str    effort: str    features: FrozenSet[str]    max_input_tokens: int    input_price_per_million: float    output_price_per_million: float

```

The model catalog should be controlled by trusted application configuration.

The evaluation estimates should come from a versioned benchmark and operational measurements.

## 10.2 Why the evaluation must match the task class

A model's performance on invoice extraction doesn't establish its performance on architecture design.

The router must use task-relevant evidence.

The key is:

```text
(model configuration, task class)
    → measured quality
    → measured latency
    → measured token consumption

```

Without this mapping, routing becomes guesswork.

## 10.3 Define eligible candidates

```text
def eligible_candidates(    task: TaskProfile,    configs: list[ModelConfig],    estimates: list[EvalEstimate],    min_samples: int = 50,):    estimate_by_id = {        e.config_id: e        for e in estimates        if e.task_class == task.task_class    }    eligible = []    for config in configs:        estimate = estimate_by_id.get(config.config_id)        if estimate is None:            continue        if estimate.sample_size < min_samples:            continue        if not task.required_features <= config.features:            continue        if (            estimate.average_input_tokens            > config.max_input_tokens        ):            continue        if estimate.acceptance_rate < task.minimum_quality:            continue

```

This is a basic eligibility filter.

A production router should account for uncertainty in the measured acceptance rate, rather than interpreting a point estimate as a guaranteed result.

It should also validate context headroom, model availability, data-handling requirements, and current rate-limit capacity.

## 10.4 Estimate invocation cost

```text
def estimated_invocation_cost(    config: ModelConfig,    estimate: EvalEstimate,) -> float:    input_cost = (        estimate.average_input_tokens        * config.input_price_per_million        / 1_000_000    )    output_cost = (        estimate.average_output_tokens        * config.output_price_per_million        / 1_000_000    )    return input_cost + output_cost

```

This formula deliberately excludes caching, tool charges, infrastructure, and retries.

We'll add those later.

## 10.5 Select a configuration

```text
def select_model(    task: TaskProfile,    configs: list[ModelConfig],    estimates: list[EvalEstimate],):    candidates = eligible_candidates(        task, configs, estimates    )    ranked = []    for config, estimate in candidates:        cost = estimated_invocation_cost(            config, estimate        )        if cost > task.max_estimated_cost_usd:            continue        # A simple proxy for cost per accepted attempt.        cost_per_acceptance = (            cost / estimate.acceptance_rate        )        ranked.append((            cost_per_acceptance,            estimate.p95_latency_s,            config,        ))    if not ranked:        raise RuntimeError(            "No evaluated configuration meets requirements"        )

```

The `cost / acceptance_rate` calculation is a simplified benchmark proxy.

It assumes each task receives one attempt and that quality and cost estimates are representative.

Real production cost per accepted task should come from full execution traces, including retries, tools, validation, and incomplete tasks.

## 10.6 Demonstrate with fictional candidates

```text
FEATURES = frozenset({    "structured_output",    "tool_use",})CONFIGS = [    ModelConfig(        config_id="economical",        model_id="configured-economical-model",        effort="low",        features=FEATURES,        max_input_tokens=150_000,        input_price_per_million=0.50,        output_price_per_million=2.50,    ),    ModelConfig(        config_id="balanced",        model_id="configured-balanced-model",        effort="medium",        features=FEATURES,        max_input_tokens=200_000,        input_price_per_million=2.00,        output_price_per_million=10.00,    ),    ModelConfig(        config_id="advanced",        model_id="configured-advanced-model",        effort="high",        features=FEATURES,        max_input_tokens=200_000,        input_price_per_million=4.00,        output_price_per_million=20.00,    ),]

```

Expected result: `balanced`.

The economical configuration fails the quality threshold.

The advanced configuration fails the p95 latency threshold.

The balanced configuration meets the illustrated requirements.

All prices, quality rates, and latency estimates here are fictional test data, not claims about the actual Claude models.

## 10.7 Don't invent confidence

A router should not say:

> This model has 97% confidence it will solve this specific task.

unless that estimate has been empirically calibrated for the relevant task distribution.

A measured 91% acceptance rate across 200 historical cases is useful evidence, but it doesn't imply a 91% guarantee for every future request.

When samples are limited or a task falls outside known categories, route conservatively or request a new evaluation.

# Part 11 — Python: complete token and cost accounting

The previous router used simple input/output prices.

Now let's build a more realistic model that accounts for cache categories and execution modifiers.

## 11.1 Usage record

```python
# cost.pyfrom dataclasses import dataclass@dataclass(frozen=True)class TokenUsage:    uncached_input: int    cache_write_5m: int    cache_write_1h: int    cache_read: int    output: int    @property    def total_input(self) -> int:        return (            self.uncached_input            + self.cache_write_5m            + self.cache_write_1h            + self.cache_read        )@dataclass(frozen=True)class PriceCard:    input_per_million: float    output_per_million: float    cache_write_5m_per_million: float    cache_write_1h_per_million: float    cache_read_per_million: float    price_version: str

```

A production pricing registry should also account for model-specific long-context tiers, supported geographic inference premiums, premium modes, applicable provider features, and server-tool charges.

## 11.2 Cost calculation

```text
def calculate_token_cost(    usage: TokenUsage,    price: PriceCard,    *,    multiplier: float = 1.0,) -> float:    raw = (        usage.uncached_input * price.input_per_million        + usage.cache_write_5m          * price.cache_write_5m_per_million        + usage.cache_write_1h          * price.cache_write_1h_per_million        + usage.cache_read          * price.cache_read_per_million        + usage.output          * price.output_per_million    ) / 1_000_000    return raw * multiplier

```

The optional multiplier is illustrative.

In production, pricing modifiers should have explicit eligibility and composition rules rather than being applied through an arbitrary single number.

## 11.3 Example

```text
usage = TokenUsage(    uncached_input=2_000,    cache_write_5m=0,    cache_write_1h=0,    cache_read=40_000,    output=1_500,)price = PriceCard(    input_per_million=2.00,    output_per_million=10.00,    cache_write_5m_per_million=2.50,    cache_write_1h_per_million=4.00,    cache_read_per_million=0.10,    price_version="illustrative-v1",)print(calculate_token_cost(usage, price))

```

For these invented prices:

- Uncached input: $0.004.
- Cache reads: $0.004.
- Output: $0.015.

Total: $0.023.

This excludes all earlier cache writes, tool charges, and other task costs.

## 11.4 Convert actual Claude usage

```text
def from_claude_usage(api_usage) -> TokenUsage:    creation = (        api_usage.cache_creation_input_tokens or 0    )    details = getattr(        api_usage,        "cache_creation",        None,    )    # When the provider returns TTL-specific detail,    # preserve it. Otherwise don't silently invent    # the split in financial reconciliation.    if details is None:        if creation:            raise ValueError(                "Cache-write TTL breakdown unavailable"            )        write_5m = 0        write_1h = 0    else:        write_5m = (            getattr(details, "ephemeral_5m_input_tokens", 0)            or 0        )        write_1h = (            getattr(details, "ephemeral_1h_input_tokens", 0)            or 0        )    return TokenUsage(        uncached_input=api_usage.input_tokens,        cache_write_5m=write_5m,        cache_write_1h=write_1h,

```

This example is intentionally strict when TTL-specific cache-write detail is absent.

A production ledger can preserve an unsplit cache-write quantity until the correct billing rule is established.

Don't silently price all cache writes as five-minute writes if some were one-hour writes.

## 11.5 Avoid double-counting

Suppose the Claude Agent SDK exports an estimated run cost and the application also counts all underlying model messages.

Don't add both totals as if they represent independent spending.

Choose a canonical accounting source or reconcile one against the other.

Each request should have a stable identity for deduplication.

## 11.6 Budget reservation versus final charges

Before dispatch, the scheduler may reserve estimated cost.

After the request, it records actual usage.

Then it releases unused reservation or accounts for an overrun.

```mermaid
flowchart TD
    Contract["Task Contract"] --> Est["Estimate Cost"]
    Est --> Reserve["Reserve Budget Atomically"]
    Reserve --> Exec["Execute Model Request"]
    Exec --> Usage["Collect Actual Usage"]
    Usage --> Price["Price Using Versioned Card"]
    Price --> Commit["Commit Usage Ledger"]
    Commit --> Release["Release Unused Reservation"]

```

A reservation is not a guarantee that a single inference can never exceed its estimate.

Use conservative bounds, output limits, and trusted global budgets to reduce that risk.

# Part 12 — End-to-end model routing and execution

The router and cost calculator are useful independently, but a production architecture needs to connect them.

The application must preserve a stable task contract while allowing the execution configuration to change under controlled rules.

## 12.1 Integrated control flow

```mermaid
flowchart TD
    Req["Interactive Request"] --> Ctx["Context Builder"]
    Batch["Message Batch"] --> Ctx
    Ctx --> Assembly["Cache-Aware Prompt Assembly"]
    Assembly --> Budget["Token Count & Budget Admission"]
    Budget --> Limiter["Provider Throughput Limiter"]
    Limiter --> Claude["Claude"]
    Claude --> AccVal["Independent Acceptance"]
    AccVal --> Acc{"Accepted?"}
    
    Acc -- "Yes" --> Artifact["Verified Artifact"]
    Acc -- "No" --> Classify["Classify Failure"]
    Classify --> EscCheck{"Eligible Escalation?"}
    EscCheck -- "Yes" --> Ctx
    EscCheck -- "No" --> Human["Incomplete / Human Review"]
    
    Artifact & Human --> Ledger["Token + Cost Ledger"]
    Ledger --> Outcome["User Outcome"]

```

The execution controller should distinguish:

- A provider error.
- A structured-output error.
- Missing evidence.
- A semantically incorrect response.
- A tool authorization denial.
- An unknown external operation outcome.

Each leads to a different recovery or escalation strategy.

## 12.2 Pin the execution configuration

A run record should preserve the configuration that actually executed.

For example:

```json

{
  "run_id": "run-100",
  "task_class": "architecture_review",
  "router_version": "router-v4",
  "evaluation_dataset": "architecture-benchmark-v3",
  "selected_configuration": {
    "model_id": "configured-balanced-model",
    "effort": "medium",
    "prompt_version": "architecture-review-v8",
    "context_strategy": "authorized-hybrid-retrieval-v2",
    "max_tokens": 1800
  },
  "policy_version": "policy-v7",
  "pricing_version": "pricing-snapshot-v5"
}


```

The model ID is illustrative.

This record supports cost analysis, incident reconstruction, and regression testing.

If the router later switches models during an authorized escalation, record a second execution configuration rather than rewriting the historical first attempt.

## 12.3 Separate routing from security

The router may choose:

```text
balanced → advanced

```

But the following must remain unchanged unless trusted authorization changes:

```text
Authenticated principal
Tenant scope
Allowed capabilities
Required approvals
Protected resources
Task acceptance rules

```

A stronger model does not receive stronger privileges.

## 12.4 Escalation is not an excuse to repeat side effects

Suppose a weaker model submits a ticket-creation tool call, then the request times out.

The application must reconcile the ticket before asking a stronger model to continue.

Otherwise, model escalation might generate another ticket-creation request and duplicate the effect.

This is the direct connection between Week 6 recovery engineering and model-routing architecture.

# Part 13 — Production experimentation

How should we compare models, effort settings, and routing policies?

A useful evaluation must consider task correctness and full-system economics.

## 13.1 Establish a baseline

Begin with a fixed, reliable configuration.

For example:

```text
Model: balanced configuration
Effort: medium
Prompt: v8
Retrieval: hybrid-v2
Caching: enabled
Verification: grounded-report-v3

```

Measure it on a representative workload.

Then change one major dimension at a time.

## 13.2 Experimental candidates

| Experiment | Independent variable               |
| ---------- | ---------------------------------- |
| A          | Model family                       |
| B          | Reasoning effort                   |
| C          | Context budget                     |
| D          | Prompt-cache strategy              |
| E          | Model cascade                      |
| F          | Batch versus interactive execution |
| G          | Parallel versus sequential work    |
| H          | Validation depth                   |

Changing all eight simultaneously makes causal interpretation difficult.

You may see improvement without knowing which change produced it.

## 13.3 Evaluation dataset design

A strong dataset includes multiple task difficulty levels.

For an engineering-agent benchmark:

| Category             | Example                               |
| -------------------- | ------------------------------------- |
| Easy                 | Identify a known entry point          |
| Moderate             | Trace one authentication path         |
| Hard                 | Analyze authorization across services |
| Long-context         | Review many related modules           |
| Tool-heavy           | Inspect code and run approved tests   |
| Ambiguous            | Missing or conflicting evidence       |
| Security-adversarial | Repository contains prompt injection  |
| Recovery             | Tool result lost after remote commit  |

The workload proportions should approximate production traffic where possible.

If 80% of production requests are simple classification tasks, a benchmark dominated by difficult architecture problems will lead to a distorted routing strategy.

## 13.4 Independent acceptance

The result validator should check relevant properties:

- Structural schema.
- Required topics.
- Source provenance.
- Claim–evidence alignment.
- Correctness against known expected outcomes.
- Tool and operation outcomes.
- Compliance with security constraints.

A model's final statement that the work is complete isn't sufficient.

The validator may contain deterministic rules, model-based grading calibrated to human judgments, and domain-specific tests.

## 13.5 Measure confidence intervals

Suppose one model passes 91 out of 100 test cases and another passes 93.

That difference may not be statistically meaningful.

Before promoting the second model, examine uncertainty, test-case pairing, and the consequences of its failures.

Use repeated trials where nondeterminism matters and paired comparisons on the same cases.

Don't make architecture decisions from a single small benchmark.

## 13.6 A task-level result schema

```json

{
  "case_id": "auth-review-001",
  "configuration_id": "balanced-medium-v8",
  "attempt": 1,
  "accepted": true,
  "grounded": true,
  "policy_violations": 0,
  "input_tokens": 18000,
  "output_tokens": 2500,
  "tool_calls": 4,
  "latency_ms": 26000,
  "cost_usd": 0.061,
  "source_revision": "abc123",
  "validator_version": "validator-v3"
}


```

These are example values.

A full experiment stores every eligible run, including failures and timeouts.

Excluding unsuccessful executions would artificially improve cost and latency statistics.

# Part 14 — Evaluation metrics

A model-routing strategy should be judged with several metrics rather than one composite score.

## 14.1 Quality and reliability

| Metric                       | Interpretation                                       |
| ---------------------------- | ---------------------------------------------------- |
| Accepted-task rate           | Fraction satisfying the complete acceptance contract |
| Grounding precision          | Proportion of assessed claims supported by evidence  |
| Required-topic coverage      | Fraction of mandatory areas addressed                |
| Schema-valid rate            | Fraction passing structure checks                    |
| Recovery success rate        | Interrupted tasks safely resolved                    |
| Unauthorized execution count | Prohibited effects that actually occurred            |

Security invariants should remain separate release gates.

## 14.2 Latency

| Metric                  | Interpretation                          |
| ----------------------- | --------------------------------------- |
| TTFT p50/p95            | Initial responsiveness                  |
| Completion p50/p95      | Time until result is complete           |
| Accepted-result latency | Time to verified acceptance             |
| Queue wait              | Scheduler-induced delay                 |
| Tool wait               | External dependency delay               |
| Escalation latency      | Extra time from the cascade             |
| Batch turnaround        | Time from batch submission to retrieval |

A model that generates quickly but requires many repair iterations may have poor accepted-result latency.

## 14.3 Cost

| Metric                 | Interpretation                         |
| ---------------------- | -------------------------------------- |
| Input cost             | Uncached input processing              |
| Cache-write cost       | Creating reusable prefixes             |
| Cache-read cost        | Reusing prefixes                       |
| Output cost            | Generated tokens                       |
| Cost per attempt       | Immediate execution expense            |
| Cost per accepted task | End-to-end economics                   |
| Wasted attempt cost    | Spend on rejected or abandoned results |
| Verification cost      | Expense of checking correctness        |
| Human-review cost      | Operational cost where applicable      |

## 14.4 Cache performance

Track:



$$ \text{Cache Read Share} = \frac{T_{\text{cache read}}}{T_{\text{total input}}} $$



Also measure cache write frequency, cache hit probability, latency impact, and total cost.

A high cache-read share isn't necessarily useful if the application spends too much time maintaining oversized, irrelevant prefixes.

## 14.5 Cascade performance

Track:

- Fraction of tasks escalated.
- First-pass acceptance rate.
- Acceptance rate after escalation.
- Total cascade cost.
- Added latency.
- Failure correlation.
- Human escalation rate.

A cascade can look attractive at the first-model stage while performing poorly overall.

# Part 15 — Cost per accepted task: worked comparison

Suppose we benchmark 1,000 tasks.

All values below are hypothetical.

| Strategy          | Total cost | Accepted tasks | Average cost per attempted task |
| ----------------- | ---------- | -------------- | ------------------------------- |
| Economical model  | $100       | 720            | $0.10                           |
| Balanced model    | $240       | 900            | $0.24                           |
| Advanced model    | $420       | 960            | $0.42                           |
| Validated cascade | $190       | 930            | $0.19                           |

The cost per accepted task is:



$$ C_{\text{accepted}} = \frac{C_{\text{total}}}{N_{\text{accepted}}} $$



Illustrative cost per accepted task

Hypothetical full-workload economics, not actual Claude benchmarks

$0$0.15$0.3$0.45$0.6EconomicalBalancedAdvancedCascade

The economical model is still cheapest per accepted result, but its 72% acceptance rate may be too low for the business requirement.

If the minimum acceptable rate is 90%, the economical model is ineligible.

The validated cascade meets the hypothetical requirement at a lower cost per accepted task than the balanced or advanced strategies.

This illustrates why model selection is a constrained optimization problem.

## 15.1 What about latency?

Suppose the cascade has a p95 latency of 75 seconds because difficult cases require two sequential attempts.

If the application requires p95 below 45 seconds, that cascade may be unsuitable despite its favorable cost.

A stronger first-pass model could be the better production choice.

## 15.2 What about failure severity?

A small increase in accepted rate may matter greatly for safety-critical review.

For a low-impact document categorization job, the same improvement might not justify a substantial cost increase.

Use domain-specific consequences and acceptance requirements rather than one universal quality threshold.

# Part 16 — Common optimization failures

These failures recur in real agent architecture.

## 16.1 Cheapest model everywhere

Failure: The system minimizes per-token price but increases retries and incomplete tasks.

Better approach: Compare total cost per accepted task.

## 16.2 Strongest model everywhere

Failure: Straightforward extraction and routing consume expensive inference capacity.

Better approach: Evaluate economical configurations for predictable tasks.

## 16.3 Routing without benchmarks

Failure: The router guesses that some tasks are easy and sends them to underqualified configurations.

Better approach: Calibrate routing by task class using versioned evaluation data.

## 16.4 Cascading without reliable validation

Failure: Low-quality responses are incorrectly accepted at the first stage.

Better approach: Establish validator quality before relying on a cascade to save cost.

## 16.5 Oversized cached prompts

Failure: The application caches a giant static prefix, including irrelevant material.

Better approach: Improve relevance selection and cache only useful stable content.

## 16.6 Cache fragmentation

Failure: Changing timestamps, model effort, or tool definitions causes frequent misses.

Better approach: Keep stable prefixes stable, isolate dynamic fields, and observe cache usage.

## 16.7 Batch everything

Failure: Interactive tasks wait too long, or work with human dependencies becomes difficult to coordinate.

Better approach: Batch independent offline requests; keep interactive orchestration separate.

## 16.8 Autoscaling beyond provider limits

Failure: Adding workers increases rate-limit errors and retry traffic rather than throughput.

Better approach: Coordinate worker capacity with RPM, ITPM, OTPM, and cost budgets.

## 16.9 Optimizing only the model step

Failure: A model becomes faster, but end-to-end latency barely changes because tool execution dominates.

Better approach: Optimize the measured critical path.

## 16.10 Losing security during fallback

Failure: The application switches models or execution modes and accidentally changes tools, permissions, or data-handling boundaries.

Better approach: Preserve the trusted run contract across every routing transition.

# Part 17 — Production rollout strategy

A router should be introduced gradually.

It's too influential to replace across all traffic without controlled observation.

## 17.1 Rollout phases

Phase 1 — Offline replay and evaluation

Evaluate candidate configurations on the same authorized, versioned task cases. Measure quality, latency, cost, and regression behavior.

Phase 2 — Shadow routing

Let the new router select a candidate but continue executing the established baseline. Compare proposed decisions without making the new router authoritative.

Phase 3 — Limited canary

Route a small approved share of eligible tasks through the new policy, with independent acceptance and monitoring.

Phase 4 — Progressive expansion

Increase traffic when quality, latency, security, and cost metrics remain within established thresholds.

Phase 5 — Continuous optimization

Re-evaluate model versions, rate limits, cache economics, provider pricing, and task-distribution changes.

## 17.2 Rollback criteria

A production router should be reversible.

Possible rollback triggers include:

- Accepted-task rate falling below threshold.
- Significant p95 latency regression.
- Unexpected cost growth.
- Excessive model escalation.
- Increased grounding failures.
- Broken structured outputs.
- Cache-hit deterioration beyond the expected range.
- Any observed authorization-boundary regression.

For safety-critical violations, don't wait for a statistically large sample before containing the affected path.

## 17.3 Re-evaluation is mandatory when models change

A newer model may change reasoning behavior, tool-use patterns, latency, and tokenization.

A previously optimal prompt or router policy may no longer be optimal.

Pin model versions where supported, record the actual executed identifier, and run regression evaluations before promotion.

# Part 18 — Complete production reference architecture

The final architecture integrates routing, caching, batching, admission, execution, validation, and cost accounting.


## 18.1 Where each optimization belongs

| Optimization                | Architectural owner                         |
| --------------------------- | ------------------------------------------- |
| Model selection             | Router                                      |
| Effort selection            | Router and model adapter                    |
| Context relevance           | Context builder                             |
| Prompt caching              | Prompt assembly and model adapter           |
| Batch eligibility           | Execution-mode selector                     |
| Token budget                | Context and admission controller            |
| Rate limits                 | Distributed provider limiter                |
| Worker concurrency          | Scheduler                                   |
| Cost reservations           | Budget ledger                               |
| Cascade escalation          | Execution controller                        |
| Grounding and correctness   | Acceptance validator                        |
| Human approval              | Trusted approval service                    |
| External-operation recovery | Operation journal and reconciliation worker |

Keeping these responsibilities separate makes the architecture easier to test.

For example, the model router shouldn't be responsible for deciding whether the authenticated user may deploy to production.

# Part 19 — Connections to Weeks 1–7

| Earlier module              | Connection                                                       |
| --------------------------- | ---------------------------------------------------------------- |
| Week 1 — Claude API         | Model parameters, token usage, streaming and stop reasons        |
| Week 2 — Agent execution    | End-to-end tool loops determine total task cost                  |
| Week 3 — MCP                | Tool latency and external-service charges affect optimization    |
| Week 4 — Agent SDK          | Managed loops, session costs, subagent budgets and telemetry     |
| Week 5 — Prompt engineering | Cacheable prompts and context relevance                          |
| Week 5 — Evaluation         | Independent task acceptance enables valid routing                |
| Week 6 — Reliability        | Retries, reconciliation and recovery contribute to total cost    |
| Week 6 — Security           | Routing cannot relax authorization or data-handling controls     |
| Week 7, Module 1            | Architecture selection influences latency and quality            |
| Week 7, Module 2            | Specialist workers may justify different model configurations    |
| Week 7, Module 3            | Shared rate limits, quotas and worker capacity constrain routing |
| Week 7, Module 4            | Optimizes the whole workflow under those constraints             |

For a model-independent agent platform, the router, pricing registry, and evaluation database are good candidates for optional components. They should use provider-neutral task contracts while leaving the mandatory tool-policy gate and run identity under trusted execution control.

# Module 4 — Knowledge consolidation

## Twelve principles to retain

1. Optimize accepted tasks, not raw model calls. A cheaper invocation can produce a more expensive workflow.
2. Filter by capability before price. Ineligible configurations should never enter the ranking.
3. Treat reasoning effort as an optimization dimension. It can matter as much as changing model families.
4. Use versioned, task-specific evaluations. Router decisions need evidence, not self-reported model confidence.
5. Cascade selectively. Escalation helps only when validation is reliable and failure rates justify it.
6. Budget the entire workflow. Include tools, verification, retries, infrastructure and human review where relevant.
7. Count tokens accurately. Use the provider's structured token-counting endpoint where supported.
8. Understand cache-prefix semantics. Stable tool and instruction prefixes enable economical reuse.
9. Don't confuse cache savings with correctness. Irrelevant cached context can still reduce performance.
10. Use batching for independent offline work. Interactive dependencies require different execution patterns.
11. Optimize the measured critical path. Model speed isn't always the dominant latency factor.
12. Preserve trusted policy across routing and fallback. Changing models cannot grant new authority.

## Official references

- [Claude — Choosing the right model](https://platform.claude.com/docs/en/about-claude/models/choosing-a-model)
- [Claude — Optimizing cost and intelligence](https://platform.claude.com/docs/en/about-claude/models/optimizing-for-cost-and-intelligence)
- [Claude — Model and cache pricing](https://platform.claude.com/docs/en/about-claude/pricing)
- [Claude — Prompt caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching)
- [Claude — Token counting](https://platform.claude.com/docs/en/build-with-claude/token-counting)
- [Claude — Message Batches API](https://platform.claude.com/docs/en/build-with-claude/batch-processing)
- [Claude — Requests and token rate limits](https://platform.claude.com/docs/en/api/rate-limits)
- [Claude — Thinking and effort configuration](https://platform.claude.com/docs/en/build-with-claude/thinking)
