---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# F0.1 — Python SDK and Messages API

CCDV-P · Phase 0 — Developer Foundations Bridge · Lesson 1/54

**Core principle:** A model response is not simply a string. It is a typed execution result containing generated content, completion status, usage and diagnostic information. Production applications must interpret that result before accepting it.

## 1. Lesson objectives

Our CCDV-P roadmap defines F0.1 as the foundation for message lifecycle, structured output, streaming, usage and stop reasons. This is a bridge lesson, not a separate official exam domain.

| Competency | Engineering outcome |
|---|---|
| SDK setup | Configure an authenticated client without embedding secrets |
| Messages lifecycle | Construct requests and interpret content blocks |
| Conversation state | Maintain the necessary history explicitly |
| Stop reasons | Separate completion, truncation, refusal and continuation |
| Structured output | Enforce a machine-readable response contract |
| Streaming | Consume incremental events without treating partial output as final |
| Usage | Capture token consumption and estimate inference cost |
| Failure handling | Distinguish API exceptions from model outcomes |

Our practical example is a banking inquiry classifier. It categorizes synthetic employee requests and routes disputes for review. It has no authority to execute payments or access real customer data.

## 2. First principles — SDK, API, model and application

| Component | Responsibility |
|---|---|
| Python SDK (`anthropic`) | Serialize requests, authenticate, manage transport and expose typed responses |
| Messages API | Accept a model request and return generated content and metadata |
| Claude model | Interpret context and generate a response |
| Application | Manage business state, authorization, validation and user experience |

```mermaid
flowchart TD
    A[Business request] --> B[Python application]
    B --> C[Anthropic SDK]
    C --> D[Messages API]
    D --> E[Claude model]
    E --> F[Message with content and metadata]
    F --> G[Application validation and routing]
    G --> H[Accepted result or safe failure]
```

The SDK is a client library, not an agent runtime or an authorization service. The basic Messages API supports stateless conversational requests: your application supplies the relevant conversation history. A successful request does not establish that the business task succeeded.

The [Messages API guide](https://platform.claude.com/docs/en/build-with-claude/working-with-messages) and [Python SDK reference](https://platform.claude.com/docs/en/cli-sdks-libraries/sdks/python) provide the underlying API contracts.

## 3. Configure the Python client

Create an isolated environment and install the SDK and Pydantic:

```bash
python -m venv .venv
source .venv/bin/activate
python -m pip install anthropic pydantic
python -m pip show anthropic
```

The activation command is for macOS/Linux. On Windows PowerShell, use `.venv\Scripts\Activate.ps1`.

Supply `ANTHROPIC_API_KEY` through a secure environment or secret manager. Supply `CLAUDE_MODEL` as the approved, available model identifier for your account. Do not paste actual keys into source code, prompts or logs.

```python
import os
from anthropic import Anthropic

MODEL = os.environ["CLAUDE_MODEL"]

client = Anthropic(
    timeout=20.0,
    max_retries=0,
)
```

The SDK normally reads `ANTHROPIC_API_KEY` automatically. Here we explicitly disable automatic retries to make retry ownership visible in the teaching example. The 20-second transport timeout is illustrative; it is not a complete end-to-end deadline.

Use a tested, pinned SDK version and model configuration in production. These examples target the first-party Claude API; cloud-platform availability and authentication can differ. The SDK is not installed in this execution environment, so the live API examples in this lesson are reference code, not executed integrations.

## 4. Your first Messages API request

```python
message = client.messages.create(
    model=MODEL,
    max_tokens=256,
    system="You are a banking inquiry assistant. Do not approve payments.",
    messages=[
        {
            "role": "user",
            "content": "Explain the difference between a refund and a dispute.",
        }
    ],
)

for block in message.content:
    if block.type == "text":
        print(block.text)

print(message.stop_reason)
print(message.usage)
print(message._request_id)
```

| Request field | Meaning |
|---|---|
| `model` | Selects the configured model |
| `max_tokens` | Upper bound on generated tokens, not the input context limit |
| `system` | Application-level instructions |
| `messages` | Conversation input, including user and prior assistant turns |

Use the top-level `system` parameter for the initial system instructions in this basic request. A user message cannot establish trusted identity or grant payment permissions, regardless of its wording.

Illustrative response (not a real API result):

```json
{
  "id": "msg_example",
  "type": "message",
  "role": "assistant",
  "model": "configured-model",
  "content": [
    {"type": "text", "text": "A refund returns funds; a dispute challenges a transaction."}
  ],
  "stop_reason": "end_turn",
  "stop_sequence": null,
  "usage": {"input_tokens": 120, "output_tokens": 30}
}
```

Do not assume `message.content[0].text` always exists. Messages may contain multiple blocks, including text, tool requests and thinking-related blocks where supported. Process blocks according to their type and preserve the complete required content when continuing a turn. `message.id` identifies the message; `_request_id` is a separate request correlation identifier useful for support.

## 5. Conversation state and context

The ordinary stateless Messages API does not automatically replay earlier turns merely because the same SDK client is used.

```python
history = [
    {"role": "user", "content": "Our fictional refund policy is 30 days."}
]

first = client.messages.create(
    model=MODEL,
    max_tokens=256,
    messages=history,
)

# Only continue when the expected turn completed successfully.
if first.stop_reason != "end_turn":
    raise RuntimeError("First turn requires separate handling")

history.append({"role": "assistant", "content": first.content})
history.append({"role": "user", "content": "What was that period?"})

second = client.messages.create(
    model=MODEL,
    max_tokens=256,
    messages=history,
)
```

```mermaid
sequenceDiagram
    participant App as Application
    participant API as Messages API
    App->>API: User turn 1
    API-->>App: Assistant turn 1
    Note over App: Preserve required conversation blocks
    App->>API: User turn 1 + Assistant turn 1 + User turn 2
    API-->>App: Assistant turn 2
```

Conversation history is context, not an authoritative business record. For production banking, retrieve the current policy version from an approved repository rather than trusting a prior conversational statement. Keep histories scoped to the authenticated user and tenant, and apply retention rules. Growing history increases input size; context compaction and caching are addressed later in the roadmap.

## 6. Stop reasons — the response state contract

A successful HTTP response can still require additional work. The [official stop-reason guide](https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons) describes the following outcomes.

| `stop_reason` | Interpretation | Application action |
|---|---|---|
| `end_turn` | Natural generation completion | Validate the expected content and business outcome |
| `max_tokens` | Generation budget exhausted | Treat as incomplete; retry within budget or safely continue where supported |
| `stop_sequence` | Configured delimiter reached | Verify that the delimiter is expected and the result is complete |
| `tool_use` | Further tool interaction required | Authorize client-side tool calls or handle pending server-side work according to protocol |
| `pause_turn` | Server-side tool processing paused | Continue according to the documented protocol within a bounded budget |
| `refusal` | Model declined the request | Respect the refusal; apply the approved safe handling path |
| `model_context_window_exceeded` | Context capacity exhausted | Treat as incomplete; rebuild context without removing required evidence |
| Unknown or absent value | Unsupported or incomplete outcome | Do not accept as success |

```mermaid
flowchart TD
    A[Message received] --> B{Stop reason}
    B -->|end_turn| C[Validate output]
    B -->|max_tokens or context limit| D[Incomplete handling]
    B -->|tool_use or pause_turn| E[Bounded continuation protocol]
    B -->|refusal| F[Safe refusal handling]
    B -->|stop_sequence| G[Check expected delimiter]
    B -->|Unknown| H[Reject or escalate]
    C --> I{Business checks pass?}
    I -->|Yes| J[Accept result]
    I -->|No| H
```

Never handle refusals by repeatedly changing prompts or models to circumvent safety protections. A valid-looking JSON object received with `max_tokens` is still an incomplete result under our classification contract.

## 7. Structured outputs — from text to contracts

Suppose a downstream service needs two fields: a category and a review flag. Asking Claude to return JSON in prose is weaker than supplying a structured response schema. Schema-constrained generation reduces formatting failures, but does not establish factual correctness or authorization.

The [structured outputs documentation](https://platform.claude.com/docs/en/build-with-claude/structured-outputs) describes `output_config.format` for JSON Schema and the Python `messages.parse()` helper, which accepts a Pydantic model as `output_format` and exposes `parsed_output`.

```python
from typing import Literal
from pydantic import BaseModel, ConfigDict

class Inquiry(BaseModel):
    model_config = ConfigDict(extra="forbid", strict=True)
    category: Literal["refund", "dispute", "other"]
    needs_review: bool

request = {
    "model": MODEL,
    "max_tokens": 256,
    "system": "Classify the inquiry. Never authorize financial operations.",
    "messages": [
        {"role": "user", "content": "I want to challenge an unfamiliar charge."}
    ],
}

result = client.messages.parse(
    **request,
    output_format=Inquiry,
)

if result.stop_reason != "end_turn" or result.parsed_output is None:
    raise RuntimeError("Classification not accepted")

inquiry = result.parsed_output
review_required = inquiry.category == "dispute" or inquiry.needs_review
```

Parsing can also raise validation or API exceptions; the caller must handle them. Refusals and truncation can override or interrupt structured output. Check model support and SDK version before using this interface.

| Validation layer | Example |
|---|---|
| Syntax | Is the content valid JSON? |
| Schema | Does it contain the correct fields and types? |
| Semantic correctness | Is the inquiry actually a dispute? |
| Business policy | Must disputes be reviewed? |
| Authorization | Is the caller permitted to perform the proposed action? |

The model may incorrectly label a dispute as a refund. The example's deterministic routing rule only applies to the returned label, so it is not a complete dispute detector. Real safety requires independent business evidence and representative evaluation. No category or review flag grants financial authority.

## 8. Streaming versus non-streaming

Streaming uses server-sent events to deliver content incrementally. It can reduce perceived waiting time and improve long-response handling, but does not necessarily reduce total generation time or token cost.

```python
with client.messages.stream(
    model=MODEL,
    max_tokens=256,
    messages=[{"role": "user", "content": "Summarize a fictional refund workflow."}],
) as stream:
    for fragment in stream.text_stream:
        print(fragment, end="", flush=True)

    final = stream.get_final_message()

print("\nCompletion:", final.stop_reason)
print("Usage:", final.usage)
```

| Streaming event | Purpose |
|---|---|
| `message_start` | Initial message metadata |
| `content_block_start` | Beginning of a content block |
| `content_block_delta` | Incremental block data |
| `content_block_stop` | End of the block |
| `message_delta` | Updated message metadata, including completion information |
| `message_stop` | End of the message stream |
| `ping` / `error` | Connection keepalive or reported error |

The [streaming guide](https://platform.claude.com/docs/en/build-with-claude/streaming) describes the event protocol. SDK helpers accumulate a final message for convenience.

The console example prints provisional text. For sensitive or consequential financial guidance, buffer the output until required validation succeeds; printing or delivering raw fragments can disclose information before a final check. If the stream disconnects, do not mark the partial output as accepted. Tool execution must not be triggered by incomplete argument fragments.

| Approach | Best use | Trade-off |
|---|---|---|
| Non-streaming | Short classification and structured extraction | Waits for full response |
| Streaming | Long interactive explanations | Requires partial-output and interruption handling |
| Async SDK | Concurrent I/O workloads | Requires explicit concurrency and cancellation management |

`AsyncAnthropic` provides an asynchronous interface to the same API. Async programming increases concurrency; streaming delivers partial responses. Neither implies unlimited parallelism. We will implement bounded concurrency in later lessons.

## 9. Token usage and cost accounting

Count tokens before inference when planning a request, and record reported usage afterward.

```python
estimate = client.messages.count_tokens(
    model=MODEL,
    system=request["system"],
    messages=request["messages"],
)
print(estimate.input_tokens)

usage = message.usage
uncached = usage.input_tokens
written = getattr(usage, "cache_creation_input_tokens", 0) or 0
read = getattr(usage, "cache_read_input_tokens", 0) or 0
output = usage.output_tokens
print(uncached + written + read, output)
```

The count endpoint returns an input estimate, not a guarantee of final billing. Include the same applicable schema, tools and context when estimating real requests. In the example, the estimate refers to the classification request and `message.usage` refers to the earlier plain-text request; they are intentionally separate demonstrations, not a paired comparison.

According to the [prompt caching guide](https://platform.claude.com/docs/en/build-with-claude/prompt-caching), the three input usage categories are separate. Total processed input equals uncached input plus cache writes plus cache reads. The [token-counting guide](https://platform.claude.com/docs/en/build-with-claude/token-counting) covers pre-inference estimates.

### Worked cost example (hypothetical rates)

| Usage category | Tokens | Rate per million | Cost |
|---|---:|---:|---:|
| Uncached input | 1,000 | $3.00 | $0.0030 |
| Cache writes | 0 | $3.75 | $0.0000 |
| Cache reads | 4,000 | $0.30 | $0.0012 |
| Output | 300 | $15.00 | $0.0045 |
| Total | 5,300 | — | $0.0087 |

Total input is 5,000 tokens. At 10,000 identical requests the modeled inference charge is $87. This excludes additional tool charges, retries, regional multipliers, taxes and other infrastructure. The rates are teaching assumptions, not current model prices or actual API charges.

## 10. Production exception handling

An API error is different from a stop reason. A transport failure can prevent a valid Message from being returned at all.

```python
import anthropic

try:
    response = client.messages.create(**request)
except anthropic.APITimeoutError:
    outcome = "timeout"
except anthropic.APIConnectionError:
    outcome = "connection_error"
except anthropic.APIStatusError as exc:
    outcome = f"http_{exc.status_code}"
else:
    outcome = response.stop_reason
```

This snippet classifies outcomes; it does not implement automatic retries or structured-output validation.

| Failure | Recommended first response |
|---|---|
| 400 / 422 invalid request | Correct the request or schema |
| 401 authentication | Investigate credential configuration |
| 403 permission denied | Investigate authorization; do not bypass it |
| 404 model/resource unavailable | Check configured identifier and availability |
| 429 rate limit | Classify limit, respect retry guidance and apply admission control |
| 5xx / 529 overload | Consider bounded retry or approved fallback |
| Network timeout | Evaluate remaining deadline and retry safety |
| Successful refusal | Apply refusal handling, not generic transport retry |

The [Python SDK reference](https://platform.claude.com/docs/en/cli-sdks-libraries/sdks/python) documents two automatic retries by default for selected connection errors, timeouts and retryable status codes (three attempts in total). Configure retry ownership deliberately; stacking application retries on SDK retries can amplify load and costs. A transport timeout is not a guarantee of an end-to-end workflow deadline. Detailed recovery policies belong to Phase 2.

## 11. Practical implementation — offline response handler

The downloadable Python kit implements a narrow, pure response handler and its test suite. It accepts a JSON-compatible message dictionary, as could be obtained from an SDK message with `model_dump(mode="json")`.

```python
def classify_response(message):
    reason = message.get("stop_reason")
    if reason != "end_turn":
        return {"status": {
            "max_tokens": "incomplete",
            "model_context_window_exceeded": "incomplete",
            "refusal": "refused",
            "tool_use": "tool_required",
            "pause_turn": "paused",
            "stop_sequence": "unexpected_stop",
        }.get(reason, "unknown_stop")}
    # Validate exactly one text block, then its JSON schema.
    # Apply deterministic review routing after validation.
```

This excerpt shows stop-reason handling; the complete implementation additionally validates JSON fields, category and boolean types, and rejects unexpected output fields. It deliberately rejects multi-block messages under this narrow text-only contract. A general-purpose agent must instead support the full required block protocol.

I executed the standard-library test suite locally.

| Test scenario | Observed result |
|---|---|
| Valid refund classification | Pass |
| Dispute requires review | Pass |
| Explicit review flag | Pass |
| Truncated response with valid JSON | Pass |
| Context-window exhaustion | Pass |
| Refusal | Pass |
| Tool use | Pass |
| Paused turn | Pass |
| Unknown stop reason | Pass |
| Malformed JSON | Pass |
| Wrong boolean type | Pass |
| Unexpected approval field | Pass |
| Non-text content | Pass |

**Result: 13/13 tests passed.** These are deterministic tests of synthetic response fixtures, not Claude inference or SDK integration tests.

Run the suite from the extracted ZIP directory:

```bash
python -m unittest -v
```

The kit contains `response_handler.py`, `test_response_handler.py`, and `TestResults.txt`. It requires no API key or third-party package. Its input envelope assumes an SDK-shaped dictionary; arbitrary malformed envelopes, real model classification accuracy, live streaming, actual token charges, network behavior and production IAM were not tested.

## 12. Professional engineering and examination insights

| Scenario | Correct engineering response |
|---|---|
| Prior conversation is missing | Supply the required history explicitly |
| `max_tokens` is reached | Treat output as incomplete, not automatically valid |
| HTTP 200 contains a refusal | Handle refusal separately from transport errors |
| Tool use is returned | Follow the tool protocol with independent authorization |
| JSON parses but violates business policy | Apply independent business validation |
| Partial stream looks correct | Wait for completion and required validation |
| Cached usage makes `input_tokens` appear small | Include cache read and creation usage |
| Every retry is billed or consumes capacity | Track retry ownership and budget |
| SDK call times out | Classify the failure; do not assume a downstream financial outcome |
| API returns an unknown response type | Fail safely rather than treating it as normal completion |

**Developer decision rule:** Configure → construct authorized context → invoke → inspect completion → validate content → enforce business policy → record usage and outcome → recover safely.

The transition from CCAR-P to CCDV-P is moving from knowing why these controls are necessary to implementing and testing them at the actual response boundary.

## 13. Progress and next lesson

Phase 0: 1/4 bridge lessons covered. Overall roadmap: 1/54 planned learning units covered. Progress represents this worked lesson, not independently demonstrated proficiency.

Next: **F0.2 — Tool Use and Agent Execution.** We will implement the client-side tool loop, typed tool results, mandatory authorization, bounded iterations and the distinction between the Messages API, Agent SDK and Managed Agents.
