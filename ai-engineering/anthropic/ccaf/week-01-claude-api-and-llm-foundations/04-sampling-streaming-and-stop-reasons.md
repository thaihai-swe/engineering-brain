---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Sampling, Streaming & Stop Reasons

**CLAUDE ARCHITECT · WEEK 1 · MODULE 4**  
*Model Generation · Event Protocols · Execution Lifecycle*

---

In Module 3, we learned how tokens consume context, how the API reports usage, and how applications manage token budgets.

Now we'll examine what happens when Claude generates output. We will trace the generation path from next-token prediction through sampling, and dive into the practical mechanics of streaming, Server-Sent Events (SSE), stop reasons, tool dispatching, and failure recovery.

> [!IMPORTANT]
> **Central Architectural Principle:**  
> Generating output, delivering output, and completing an application task are three distinct events. A reliable Claude application must manage and separate all three.

> [!NOTE]
> **Current API Detail (API version `2024-10-22` and later):**  
> Anthropic documentation specifies that requests specifying non-default sampling controls (`temperature`, `top_p`, `top_k`) on current models like Claude Sonnet 5.5 are rejected or deprecated. We explore the mathematics of sampling for conceptual foundations, but rely on supported controls (prompts, `max_tokens`, and reasoning effort) in application code.

## Learning Objectives

By the end of this module, you should understand:

1. Autoregressive generation and next-token probability distributions.
2. The mathematics of greedy decoding, temperature, top-k, and nucleus (top-p) sampling.
3. Why sampling cannot guarantee determinism or correctness.
4. Non-streaming versus streaming API mechanics.
5. The Server-Sent Events (SSE) lifecycle and protocol schema.
6. How text, tool arguments, and reasoning tokens are streamed.
7. How `stop_reason` dictates downstream application control flow.
8. Handling mid-stream disconnections, timeouts, and idempotent retries.
9. Designing a production-grade streaming application architecture.

---

# Part 1 — How Claude Generates Output

## 1.1 Generation is Sequential and Autoregressive

A language model does not construct an entire response as a single atomic entity. Text generation is an iterative, step-by-step token prediction process.

Suppose the input context ends with:
> A reliable software system must handle...

The model evaluates its vocabulary and assigns probabilities to candidate next tokens:

| Candidate Continuation | Probability |
| :--- | :---: |
| `failures` | 46% |
| `errors` | 28% |
| `requests` | 16% |
| `changes` | 7% |
| Other tokens | 3% |

Mathematically, for a generated sequence $x_1, \ldots, x_n$ conditioned on context $C$:

$$P(x_1,\ldots,x_n \mid C) = \prod_{t=1}^{n} P(x_t \mid C, x_1,\ldots,x_{t-1})$$

The selected token is appended to the context, and the augmented context is fed into the next step.

## 1.2 The Generation Cycle

```mermaid
flowchart TD
    Prompt["1. Context & Prompt ($C, x_1, \ldots, x_{t-1}$)"] --> Compute["2. Transformer Computes Logits ($z_i$)"]
    Compute --> Dist["3. Softmax Computes Token Probabilities ($P_i$)"]
    Dist --> Decode["4. Decoding Policy Selects Next Token ($x_t$)"]
    Decode --> Append["5. Append $x_t$ to Context"]
    Append --> Check{"Stopping Condition Reached?<br/>(EOS, stop_sequence, or max_tokens)"}
    Check -- No --> Compute
    Check -- Yes --> Stop["6. Finish Generation & Emit stop_reason"]

```

---

# Part 2 — Decoding and Sampling Mechanics

A language model produces raw scores (logits). The decoding policy determines how a token is chosen from the resulting probability distribution.

## 2.1 Greedy Decoding

Greedy decoding deterministically selects the token with the highest probability at each step:

$$x_t = \arg\max_x P(x \mid C, x_{<t})$$

While conceptually straightforward, greedy decoding can lead to repetitive phrasing or suboptimal global generations.

## 2.2 Temperature

Temperature transforms the logits before applying the softmax function:

$$P_i(T) = \frac{\exp(z_i / T)}{\sum_j \exp(z_j / T)}$$

- **Lower $T$ ($T \to 0$):** Concentrates probability mass on the top token (approaches greedy decoding).
- **Higher $T$ ($T > 1$):** Flattens the distribution, giving lower-ranked tokens higher selection chances.

| Candidate | Logit ($z_i$) | Greedy ($T \to 0$) | Low Temp ($T=0.5$) | Neutral ($T=1.0$) | High Temp ($T=1.5$) |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Token A** | 2.5 | 100% | 76.5% | 48.2% | 34.6% |
| **Token B** | 2.0 | 0% | 19.3% | 29.2% | 26.8% |
| **Token C** | 1.4 | 0% | 3.8% | 16.0% | 20.4% |
| **Token D** | 0.5 | 0% | 0.4% | 6.5% | 18.2% |

> [!WARNING]
> **Temperature Cannot Manufacture Facts:**  
> Lowering temperature does not make a model factually correct or secure. If the model lacks ground truth or permission checks, sampling adjustments cannot resolve the deficiency.

## 2.3 Nucleus Sampling (Top-p) & Top-k

- **Top-k:** Truncates candidates to the top $k$ highest-scoring tokens, setting all other probabilities to zero.
- **Top-p (Nucleus):** Selects the smallest set of tokens whose cumulative probability exceeds threshold $p$ (e.g. $p=0.90$).

## 2.4 Determinism is an Illusion

Even with greedy decoding, identical outputs cannot be guaranteed indefinitely due to:
- Distributed inference kernel optimizations (e.g. non-deterministic floating-point summation order).
- Hardware architecture differences across data center nodes.
- Model snapshot versions and server-side system prompt updates.

> [!TIP]
> Never build critical business systems that depend on receiving identical strings across invocations. Validate the semantic content of the response.

---

# Part 3 — Non-Streaming versus Streaming

```mermaid
flowchart TD
    subgraph NonStreaming["Non-Streaming Mode"]
        direction TB
        NS1["1. Client sends POST /v1/messages"] --> NS2["2. Server processes entire generation (e.g. 6s)"]
        NS2 --> NS3["3. Single HTTP 200 JSON Response delivered"]
    end

    subgraph Streaming["Streaming Mode (Server-Sent Events)"]
        direction TB
        S1["1. Client sends POST with stream=true"] --> S2["2. Server sends message_start & block_start"]
        S2 --> S3["3. Incremental text_delta chunks emitted in real-time"]
        S3 --> S4["4. Terminal message_delta with stop_reason & usage"]
    end

```

## 3.1 Python Non-Streaming Example

```python
import anthropic

client = anthropic.Anthropic()

response = client.messages.create(
    model="claude-sonnet-5-5",
    max_tokens=2048,
    messages=[
        {"role": "user", "content": "Explain event-driven architecture."}
    ],
)

print("Stop reason:", response.stop_reason)
print("Content:", response.content[0].text)

```

## 3.2 Python Streaming Example

```python
import anthropic

client = anthropic.Anthropic()

with client.messages.stream(
    model="claude-sonnet-5-5",
    max_tokens=2048,
    messages=[
        {"role": "user", "content": "Explain event-driven architecture."}
    ],
) as stream:
    for text in stream.text_stream:
        print(text, end="", flush=True)

    final_message = stream.get_final_message()

print("\n" + "=" * 40)
print("Stop reason:", final_message.stop_reason)
print("Output tokens:", final_message.usage.output_tokens)

```

> [!NOTE]
> Streaming improves **Time to First Token (TTFT)** and user-perceived responsiveness, but it does not decrease the total inference time required to produce all tokens.

---

# Part 4 — Server-Sent Events (SSE) Protocol

Under the hood, streaming responses use Server-Sent Events (`text/event-stream`).

## 4.1 The Complete SSE Lifecycle

```mermaid
sequenceDiagram
    autonumber
    participant App as Application Client
    participant SSE as Claude Messages API

    App->>SSE: POST /v1/messages (stream: true)
    SSE-->>App: event: message_start (id, role, model)
    SSE-->>App: event: content_block_start (index: 0, type: "text")
    loop Incremental Token Delivery
        SSE-->>App: event: content_block_delta (index: 0, text_delta: "...")
    end
    SSE-->>App: event: content_block_stop (index: 0)
    SSE-->>App: event: message_delta (stop_reason: "end_turn", usage)
    SSE-->>App: event: message_stop

```

## 4.2 Raw Wire Format

```http
event: message_start
data: {"type":"message_start","message":{"id":"msg_123","role":"assistant","model":"claude-sonnet-5-5","content":[],"stop_reason":null}}

event: content_block_start
data: {"type":"content_block_start","index":0,"content_block":{"type":"text","text":""}}

event: content_block_delta
data: {"type":"content_block_delta","index":0,"delta":{"type":"text_delta","text":"An event"}}

event: content_block_delta
data: {"type":"content_block_delta","index":0,"delta":{"type":"text_delta","text":"-driven system..."}}

event: content_block_stop
data: {"type":"content_block_stop","index":0}

event: message_delta
data: {"type":"message_delta","delta":{"stop_reason":"end_turn"},"usage":{"output_tokens":42}}

event: message_stop
data: {"type":"message_stop"}

```

## 4.3 Delta Types and Tool Input Streaming

| Delta Type | Payload Purpose |
| :--- | :--- |
| `text_delta` | Appends text fragments to an active text content block |
| `input_json_delta` | Appends raw JSON chunks to an active `tool_use` argument payload |
| `thinking_delta` | Emits internal reasoning tokens |
| `signature_delta` | Delivers cryptographic signature verifying thinking blocks |

> [!CAUTION]
> **Never Execute Incomplete Tool Chunks:**  
> When Claude calls a tool during a stream, you receive partial JSON fragments (`input_json_delta`). Never attempt to parse or execute tools until `content_block_stop` has arrived and the complete JSON string has been validated.

---

# Part 5 — Low-Level Event Inspection in Python

```python
import anthropic

client = anthropic.Anthropic()

with client.messages.stream(
    model="claude-sonnet-5-5",
    max_tokens=1024,
    messages=[
        {"role": "user", "content": "Explain a database deadlock."}
    ],
) as stream:
    for event in stream:
        if event.type == "content_block_delta":
            if event.delta.type == "text_delta":
                print(event.delta.text, end="", flush=True)
        elif event.type == "message_delta":
            if event.delta.stop_reason is not None:
                print(f"\n[Terminated with reason: {event.delta.stop_reason}]")

    final_response = stream.get_final_message()

print(f"Message ID: {final_response.id}")

```

---

# Part 6 — Stop Reasons as Execution Control Signals

Every successful API response contains a `stop_reason` indicating why the model halted generation:

```mermaid
flowchart TD
    Resp["Claude Response Received"] --> Check{"Inspect stop_reason"}

    Check -->|"end_turn"| ET["Process Completed Output & Display"]
    Check -->|"tool_use"| TU["Validate Args, Check Auth, Execute Tool"]
    Check -->|"max_tokens"| MT["Handle Truncation (Alert / Extend Budget)"]
    Check -->|"model_context_window_exceeded"| CX["Compact Context & Evict History"]
    Check -->|"pause_turn"| PT["Resume Server-Side Tool Turn"]
    Check -->|"refusal"| RF["Execute Application Refusal Policy"]
    Check -->|"stop_sequence"| SS["Handle Custom Delimiter Boundary"]

```

## 6.1 Complete Stop Reason Reference

| Stop Reason | Meaning | Application Responsibility |
| :--- | :--- | :--- |
| `end_turn` | Completed turn naturally | Deliver response to caller or persist turn |
| `tool_use` | Model requested tool execution | Parse parameters, enforce permissions, run tool, return result |
| `max_tokens` | Reached configured token limit | Output is truncated; do not accept partial JSON as valid |
| `model_context_window_exceeded` | Context capacity exhausted | Apply context compaction, summarize, or gracefully fail |
| `pause_turn` | Server-side execution paused | Re-submit conversation with paused content |
| `refusal` | Request declined | Handle policy rejection gracefully |
| `stop_sequence` | Custom sequence reached | Strip or handle delimiter according to protocol |

## 6.2 Python Response Classifier

```python
from dataclasses import dataclass
from typing import Literal, Any

Outcome = Literal[
    "completed",
    "tool_required",
    "truncated",
    "server_paused",
    "refused",
    "custom_stop",
    "unknown",
]

@dataclass(frozen=True)
class GenerationOutcome:
    kind: Outcome
    stop_reason: str
    raw_response: Any

def classify_response(response: Any) -> GenerationOutcome:
    reason = response.stop_reason
    mapping: dict[str, Outcome] = {
        "end_turn": "completed",
        "tool_use": "tool_required",
        "max_tokens": "truncated",
        "model_context_window_exceeded": "truncated",
        "pause_turn": "server_paused",
        "refusal": "refused",
        "stop_sequence": "custom_stop",
    }
    outcome_kind = mapping.get(reason, "unknown")
    return GenerationOutcome(kind=outcome_kind, stop_reason=reason, raw_response=response)

```

---

# Part 7 — Streaming Failures, Timeouts & Recovery

## 7.1 Lifecycle State Machine

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Generating: Send API Request
    Generating --> ToolExecuting: stop_reason = 'tool_use'
    ToolExecuting --> Generating: Resend with tool_result
    Generating --> Completed: stop_reason = 'end_turn'
    Generating --> Truncated: stop_reason = 'max_tokens'
    Generating --> Failed: Network Error / 529 Overload
    Truncated --> [*]
    Completed --> [*]
    Failed --> [*]

```

## 7.2 The Four Streaming Failure Scenarios

1. **Failure before generation begins:** Network connection dropped before headers received. Safe to retry if idempotent.
2. **Failure during text generation:** User has seen partial text. The application must mark the response as interrupted, not completed.
3. **Failure during tool argument streaming:** Partial JSON was received. **Never execute the tool.**
4. **Duplicated tool execution on naive retry:** If a tool call was already dispatched to an external payment system, blindly retrying the model prompt will double-charge the user!

> [!CAUTION]
> **Idempotency Rule:**  
> Retrying a model call is not the same as retrying a business operation. Business actions with external side effects require durable idempotency keys and state tracking.

---

# Part 8 — Resilient Python Streaming Client

```python
from dataclasses import dataclass
from typing import Optional
import anthropic

MODEL = "claude-sonnet-5-5"

@dataclass
class StreamResult:
    text: str
    completed: bool
    stop_reason: Optional[str]
    output_tokens: Optional[int]
    error: Optional[str] = None

def generate_streamed_text(
    client: anthropic.Anthropic,
    prompt: str,
) -> StreamResult:
    chunks = []
    try:
        with client.messages.stream(
            model=MODEL,
            max_tokens=2048,
            messages=[{"role": "user", "content": prompt}],
        ) as stream:
            for text in stream.text_stream:
                chunks.append(text)
                print(text, end="", flush=True)

            final_message = stream.get_final_message()
            return StreamResult(
                text="".join(chunks),
                completed=(final_message.stop_reason == "end_turn"),
                stop_reason=final_message.stop_reason,
                output_tokens=final_message.usage.output_tokens,
            )
    except anthropic.APIConnectionError as e:
        return StreamResult(
            text="".join(chunks),
            completed=False,
            stop_reason=None,
            output_tokens=None,
            error=f"Connection dropped: {str(e)}",
        )
    except anthropic.APIStatusError as e:
        return StreamResult(
            text="".join(chunks),
            completed=False,
            stop_reason=None,
            output_tokens=None,
            error=f"API error HTTP {e.status_code}: {e.message}",
        )

```

---

# Part 9 — Production Streaming Architecture

```mermaid
flowchart LR
    Frontend["Frontend Client<br/>(React / Web / Mobile)"] -->|"App SSE Events<br/>(text_delta, status, error)"| Backend["Application Backend<br/>(FastAPI / Django)"]
    Backend -->|"Messages API (SSE)<br/>Upstream Protocol"| Claude["Claude API<br/>(Anthropic Edge)"]

    Backend --> SessionDB[("Session Store<br/>(Durable Checkpoints)")]

```

## 9.1 Decouple Upstream and Downstream SSE

Do not expose raw Anthropic SSE event frames directly to frontends. Instead, create a clean internal event schema:

```python
from dataclasses import dataclass
from typing import Literal

@dataclass
class AppStreamEvent:
    kind: Literal["started", "text_delta", "completed", "failed"]
    request_id: str
    text: str = ""
    reason: str = ""

```

---

# Module 4 — Knowledge Consolidation

## Eight Principles to Retain

1. **Generation is autoregressive:** Tokens are generated one by one conditioned on previous tokens.
2. **Sampling modifies selection probabilities:** It does not enforce correctness, authorization, or business truth.
3. **Avoid deprecated sampling controls:** Rely on prompting, output constraints, and reasoning effort.
4. **SSE events ≠ Model tokens:** Event boundaries carry arbitrary delta chunks.
5. **Tool inputs arrive in fragments:** Accumulate and validate complete JSON before execution.
6. **Stop reasons determine control flow:** Check `stop_reason` before treating any turn as finished.
7. **Partial output is provisional:** Never execute external side effects from uncompleted turns.
8. **Completion has three levels:** Model completion, transport completion, and business completion.

## Official Documentation References

- [Streaming Messages & SSE Protocols](https://platform.claude.com/docs/en/build-with-claude/streaming)
- [Handling Stop Reasons & Truncation](https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons)
- [Extended Thinking & Reasoning Controls](https://platform.claude.com/docs/en/build-with-claude/thinking)
- [Messages API Reference](https://platform.claude.com/docs/en/api/messages/create)
- [Official Anthropic Python SDK](https://github.com/anthropics/anthropic-sdk-python)
