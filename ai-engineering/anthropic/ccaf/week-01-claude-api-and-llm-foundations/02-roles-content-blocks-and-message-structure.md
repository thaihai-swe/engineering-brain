---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Roles, Content Blocks & Message Structure

**CLAUDE ARCHITECT · WEEK 1 · MODULE 2**  
*Protocol Design · Python · Architecture*

---

In Module 1, we learned how an application calls the Claude Messages API, receives model output, and maintains conversation history.

Now we'll look inside the protocol itself.

> [!IMPORTANT]
> **The Central Architectural Concept:**  
> A Claude message is not simply a piece of text. It is a **structured conversational object** containing a role and one or more typed content blocks.

This distinction is foundational for implementing tool execution, multimodal inputs, session persistence, context management, and reliable agent systems.

## Learning Objectives

By the end of Module 2, you should be able to:

1. Explain the difference between requests, messages, turns, roles, and content blocks.
2. Understand the semantics of `system`, `user`, and `assistant`.
3. Read and construct structured Claude messages.
4. Explain why message content is an array of typed blocks.
5. Understand how tool calls and tool results fit into the conversation.
6. Work with image, document, and reasoning-related content blocks.
7. Design a reliable internal message representation in Python.
8. Understand common protocol mistakes and architecture trade-offs.

---

# Part 1 — Building the Mental Model

## 1.1 Five Concepts That Must Remain Separate

Before examining JSON schemas, distinguish these five concepts:

| Concept | What It Represents |
| :--- | :--- |
| **API Request** | One HTTP invocation of the Messages API (`POST /v1/messages`) |
| **Conversation** | The logical history of interaction between user and assistant |
| **Turn** | A contribution or phase of conversation by a participant |
| **Message** | A structured object containing a `role` and an array of `content` |
| **Content Block** | A typed piece of content (`text`, `image`, `tool_use`, etc.) inside a message |

These concepts form a hierarchy, but they are not identical.

### Conceptual Structure of a Messages API Request

```mermaid
flowchart TD
    Req["Messages API Request Envelope"]
    Config["Configuration<br/><code>model: 'claude-sonnet-5-5'</code><br/><code>max_tokens: 2048</code>"]
    Sys["System Prompt (Top-level)<br/><code>system: 'You are a senior software architect.'</code>"]
    Msgs["messages: Ordered Array"]

    Req --> Config
    Req --> Sys
    Req --> Msgs

    M1["Message 1 (role: 'user')"]
    M2["Message 2 (role: 'assistant')"]
    M3["Message 3 (role: 'user')"]

    Msgs --> M1
    Msgs --> M2
    Msgs --> M3

    B1["TextBlock: 'Explain REST APIs.'"]
    B2["TextBlock: 'REST is an architectural style...'"]
    B3["TextBlock: 'How does it compare with GraphQL?'"]

    M1 --> B1
    M2 --> B2
    M3 --> B3

    classDef env fill:#eef2ff,stroke:#6366f1,stroke-width:2px;
    classDef msg fill:#f0fdf4,stroke:#22c55e,stroke-width:1.5px;
    classDef blk fill:#fff,stroke:#64748b,stroke-width:1px;
    class Req,Config,Sys,Msgs env;
    class M1,M2,M3 msg;
    class B1,B2,B3 blk;

```

*A request carries historical messages. Each message can carry multiple content blocks.*

- An API request is not necessarily a new conversation. In a stateless integration, each request may repeat the history of an existing conversation.
- A message is not necessarily an entire turn in the application's user interface. One assistant message may contain several content blocks, and a logical task may involve multiple assistant messages and API requests (e.g., during tool use).

## 1.2 The Complete Request Envelope

Let's examine a concrete JSON payload:

```json
{
  "model": "claude-sonnet-5-5",
  "max_tokens": 2048,
  "system": "You are a senior software architect.",
  "messages": [
    {
      "role": "user",
      "content": [
        {
          "type": "text",
          "text": "Explain REST APIs."
        }
      ]
    },
    {
      "role": "assistant",
      "content": [
        {
          "type": "text",
          "text": "REST is an architectural style for networked systems."
        }
      ]
    },
    {
      "role": "user",
      "content": [
        {
          "type": "text",
          "text": "How does it compare with GraphQL?"
        }
      ]
    }
  ]
}

```

There are three structural layers here:

1. **Layer 1 — Request Configuration:** `model` and `max_tokens` control model selection and output limits.
2. **Layer 2 — System Instruction:** `system` provides high-level behavioral direction and persona constraints.
3. **Layer 3 — Conversation Messages:** `messages` provides the actual sequence of user and assistant interactions.

---

# Part 2 — Understanding Message Roles

## 2.1 What is a Role?

A role indicates the conversational position of a message. In the standard Messages API, the primary message roles are:

- `user`: Represents input provided to the assistant. This includes human questions, context, and **tool results** provided back to the model.
- `assistant`: Represents the model's generated messages, including conversational answers and **tool execution requests** (`tool_use`).
- `system`: Provides top-level behavioral instructions outside the message sequence.

> [!IMPORTANT]
> **Protocol Role ≠ Real-World Author:**  
> A message's role describes how the protocol presents content, not necessarily who wrote it. For example, the output from a database query is returned in a `user`-role message as a `tool_result` block, even though it was produced by a backend system, not the human user.

## 2.2 Roles Are Not Permission Controls

Consider this system instruction:

```json
{
  "system": "Never transfer funds without authorization."
}

```

This provides behavioral guidance to Claude. It does **not** stop code from transferring funds. Robust architecture enforces authorization in trusted application logic:

```mermaid
flowchart LR
    subgraph ModelGuidance["Model Layer (Guidance Only)"]
        direction TB
        M_Inst["System Prompt:<br/>'Never transfer funds without authorization'"]
        M_Out["Model Behavior:<br/>Proposes transfer or asks for confirmation"]
    end

    subgraph AppEnforcement["Application Layer (Enforceable Boundary)"]
        direction TB
        A_Gate["Policy & Authorization Gate:<br/>Checks caller permissions & limits"]
        A_Exec["Trusted Function Execution:<br/>Transfers funds only if approved"]
    end

    M_Inst -.-> M_Out
    M_Out -->|"Proposed action"| A_Gate
    A_Gate -->|"Authorized"| A_Exec

```

## 2.3 Consecutive Messages with the Same Role

The Messages API permits multiple consecutive messages with the same role:

```json
[
  {
    "role": "user",
    "content": "Explain REST."
  },
  {
    "role": "user",
    "content": "Use Python examples."
  }
]

```

Consecutive messages with the same role are combined by the API into a single conversational turn. Do not assume each element of the `messages` array becomes an isolated model step.

## 2.4 Assistant Prefilling

On models that support assistant prefilling, a request may end with an unfinished assistant message:

```json
{
  "role": "assistant",
  "content": "{\n  \"status\":"
}

```

The model will then continue generation directly from that prefix.

> [!WARNING]
> Prefilling support is model-dependent; some newer Claude models reject assistant prefilling. For reliable schema compliance, prefer supported structured-output features (`output_config.format`).

---

# Part 3 — Understanding Content Blocks

## 3.1 Why Use Typed Content Blocks?

A traditional text-only application might represent a message as a raw string:
`message = "Hello Claude"`

However, Claude interactions frequently combine heterogeneous payloads within a single message:
- Text + Images
- Text + Tool Invocations
- Documents (PDFs) + Analytical instructions

Content blocks behave like a **discriminated union** (or tagged union):

```mermaid
flowchart TD
    UserMsg["User Message (role: 'user')"]
    T1["TextBlock<br/><code>type: 'text'</code><br/><i>'Analyze this architecture'</i>"]
    I1["ImageBlock<br/><code>type: 'image'</code><br/><i>source: image.png</i>"]
    T2["TextBlock<br/><code>type: 'text'</code><br/><i>'Identify reliability risks'</i>"]

    UserMsg --> T1
    UserMsg --> I1
    UserMsg --> T2

```

In Python typing notation:

```python
ContentBlock = (
    TextBlock
    | ImageBlock
    | DocumentBlock
    | ToolUseBlock
    | ToolResultBlock
    | ThinkingBlock
)

```

## 3.2 Common Content Block Types

| Block Type | Typical Purpose | Role Allowed |
| :--- | :--- | :--- |
| `text` | Human-readable text input or generated output | `user`, `assistant` |
| `image` | Multimodal image input (base64 or URL) | `user` |
| `document` | Document input (such as PDF files) | `user` |
| `tool_use` | Assistant request to invoke a client-side tool | `assistant` |
| `tool_result` | Result of client-side tool execution | `user` |
| `thinking` | Model reasoning tokens (extended thinking feature) | `assistant` |
| `redacted_thinking` | Opaque encrypted thinking tokens | `assistant` |

> [!NOTE]
> Blocks are strictly scoped by role: a `tool_use` block belongs in an `assistant` message, while its matching `tool_result` block belongs in a subsequent `user` message.

---

# Part 4 — Multimodal Message Structure

## 4.1 Supplying Images

Images can be passed via base64 encoded strings, URLs, or Files API references:

```python
import anthropic

client = anthropic.Anthropic()

response = client.messages.create(
    model="claude-sonnet-5-5",
    max_tokens=1024,
    messages=[
        {
            "role": "user",
            "content": [
                {
                    "type": "text",
                    "text": "Describe this system diagram."
                },
                {
                    "type": "image",
                    "source": {
                        "type": "url",
                        "url": "https://example.com/architecture.png"
                    }
                }
            ]
        }
    ]
)

for block in response.content:
    if block.type == "text":
        print(block.text)

```

## 4.2 Why Block Ordering Matters

The ordering of blocks establishes the exact context seen by the model:

```mermaid
flowchart LR
    subgraph SeqA["Sequence A: Interleaved Analysis"]
        direction TB
        A1["Text: 'Diagram A'"] --> A2["Image: Architecture A"] --> A3["Text: 'Analyze A'"]
    end

    subgraph SeqB["Sequence B: Comparative Context"]
        direction TB
        B1["Image: Architecture A"] --> B2["Image: Architecture B"] --> B3["Text: 'Compare their reliability'"]
    end

```

When supplying multiple images or documents, associate labels with each item clearly:

```python
content = [
    {"type": "text", "text": "Architecture A:"},
    {"type": "image", "source": image_source_a},
    {"type": "text", "text": "Architecture B:"},
    {"type": "image", "source": image_source_b},
    {
        "type": "text",
        "text": "Compare their reliability and disaster recovery characteristics."
    }
]

```

## 4.3 Documents (PDFs)

```json
{
  "type": "document",
  "source": {
    "type": "url",
    "url": "https://example.com/design.pdf"
  }
}

```

Distinguish between:
1. **Document Source:** Where the file originates.
2. **Content Block:** How the API references the input payload.
3. **Model Interpretation:** What Claude extracts or infers.
4. **Application Validation:** How your system verifies claims against source records.

---

# Part 5 — Tool Use is a Structured Protocol

Tool use in the Messages API is not achieved by free-form text prompting (e.g. asking the model to write `CALL get_balance()`). It is a machine-readable protocol using typed content blocks.

## 5.1 Tool Definition

```json
{
  "name": "get_account_balance",
  "description": "Retrieve the balance of an authorized bank account.",
  "input_schema": {
    "type": "object",
    "properties": {
      "account_id": {
        "type": "string",
        "description": "Unique account ID"
      }
    },
    "required": ["account_id"]
  }
}

```

## 5.2 The Full Two-Turn Tool Cycle

```mermaid
sequenceDiagram
    autonumber
    actor User as User
    participant App as Application Backend
    participant Claude as Claude Messages API
    participant DB as Banking Service / DB

    User->>App: "What is the balance of account ACC-001?"
    App->>Claude: POST /v1/messages (messages + tool definition)
    Claude-->>App: stop_reason: "tool_use"<br/>content: [tool_use(id="toolu_01", name="get_account_balance", input={"account_id":"ACC-001"})]
    
    App->>App: 1. Validate arguments against schema<br/>2. Verify user authorization for ACC-001
    App->>DB: Execute get_account_balance("ACC-001")
    DB-->>App: Balance: SGD 1,250.00
    
    App->>Claude: POST /v1/messages (includes tool_result in user message)
    Claude-->>App: stop_reason: "end_turn"<br/>content: [text("The balance of account ACC-001 is SGD 1,250.00.")]
    App-->>User: "The balance of account ACC-001 is SGD 1,250.00."

```

### Trace of the Exchange

**Step 1 — Assistant emits `tool_use`:**
```json
{
  "role": "assistant",
  "content": [
    {
      "type": "tool_use",
      "id": "toolu_example_001",
      "name": "get_account_balance",
      "input": {
        "account_id": "ACC-001"
      }
    }
  ],
  "stop_reason": "tool_use"
}

```

**Step 2 — Application executes tool and returns `tool_result`:**
```json
{
  "role": "user",
  "content": [
    {
      "type": "tool_result",
      "tool_use_id": "toolu_example_001",
      "content": "Balance: SGD 1,250.00"
    }
  ]
}

```

Notice the correlation: `tool_use_id` links the result directly to the request ID.

---

# Part 6 — Thinking Blocks and Message Persistence

Some Claude configurations return reasoning blocks (`thinking` and `redacted_thinking`).

```json
{
  "type": "thinking",
  "thinking": "We need to calculate the database replication lag...",
  "signature": "EqABCAEY...opaque-signature..."
}

```

> [!CAUTION]
> **Preserve Thinking Blocks Intact:**  
> When extended thinking is enabled, Anthropic's protocol requires preserving thinking blocks and signatures unmodified when sending history back to continue multi-turn tool conversations. Modifying or stripping them will cause API validation errors.

### Protocol State vs Presentation Transcript

| Artifact | Purpose | Storage Recommendation |
| :--- | :--- | :--- |
| **Protocol Message History** | Complete execution state for subsequent API calls | Retain all blocks (`tool_use`, `tool_result`, `thinking`, signatures) |
| **UI Presentation Transcript** | Human-readable chat log for user display | Extract text blocks and summarize tool status for display |

---

# Part 7 — Designing a Python Message Model

To avoid loosely typed dictionaries throughout your application, define clean, typed data structures.

## 7.1 Internal Message Schema

```python
from dataclasses import dataclass, asdict
from typing import Any, Dict, List, Literal, Union

@dataclass
class TextBlock:
    text: str
    type: Literal["text"] = "text"

@dataclass
class ToolUseBlock:
    id: str
    name: str
    input: Dict[str, Any]
    type: Literal["tool_use"] = "tool_use"

@dataclass
class ToolResultBlock:
    tool_use_id: str
    content: str
    is_error: bool = False
    type: Literal["tool_result"] = "tool_result"

Block = Union[TextBlock, ToolUseBlock, ToolResultBlock]

@dataclass
class Message:
    role: Literal["user", "assistant"]
    content: List[Block]

def serialize_message(message: Message) -> dict:
    """Serializes domain Message object to Claude API compatible dict."""
    return {
        "role": message.role,
        "content": [asdict(block) for block in message.content],
    }

# Example instantiation
msg = Message(
    role="user",
    content=[TextBlock(text="Explain the purpose of API gateways.")],
)
print(serialize_message(msg))

```

## 7.2 Complete Python Example: Client-Side Tool Cycle

```python
import json
import os
import anthropic

client = anthropic.Anthropic()
MODEL = "claude-sonnet-5-5"

# 1. Define tools
tools = [
    {
        "name": "get_order_status",
        "description": "Look up the fulfillment status of an order.",
        "input_schema": {
            "type": "object",
            "properties": {
                "order_id": {"type": "string"}
            },
            "required": ["order_id"]
        }
    }
]

# Simulated business database
orders = {
    "ORD-100": "Shipped via Express Delivery",
    "ORD-200": "Processing in warehouse"
}

def get_order_status(order_id: str) -> str:
    return orders.get(order_id, "Order not found")

# 2. Initial request
messages = [
    {"role": "user", "content": "What is the status of ORD-100?"}
]

response = client.messages.create(
    model=MODEL,
    max_tokens=1024,
    tools=tools,
    messages=messages
)

# 3. Handle tool request
if response.stop_reason == "tool_use":
    # Append assistant's message with tool_use block
    messages.append({"role": "assistant", "content": response.content})

    tool_results = []
    for block in response.content:
        if block.type == "tool_use":
            if block.name == "get_order_status":
                order_id = block.input.get("order_id", "")
                result_str = get_order_status(order_id)
                tool_results.append({
                    "type": "tool_result",
                    "tool_use_id": block.id,
                    "content": result_str
                })

    # Append user's message containing tool_result blocks
    messages.append({"role": "user", "content": tool_results})

    # 4. Final call to obtain conversational answer
    final_response = client.messages.create(
        model=MODEL,
        max_tokens=1024,
        tools=tools,
        messages=messages
    )

    for block in final_response.content:
        if block.type == "text":
            print("Claude:", block.text)

```

---

# Part 8 — Processing Pipeline & Architecture Trade-offs

## 8.1 The End-to-End Pipeline

```mermaid
flowchart TD
    AppObj["1. Application Message Objects<br/><i>Python typed data structures</i>"]
    APIReq["2. API JSON Request<br/><i>Serialized public protocol envelope</i>"]
    InputProc["3. Anthropic Service Input Processing<br/><i>Validation & tokenization into internal representation</i>"]
    ModelInf["4. Claude Model Inference<br/><i>Autoregressive next-token prediction</i>"]
    OutputProc["5. API Response Processing<br/><i>Token decoding into structured JSON blocks & metadata</i>"]
    AppResp["6. Application Response Objects<br/><i>Deserialized content blocks, stop_reason & usage</i>"]

    AppObj --> APIReq
    APIReq --> InputProc
    InputProc --> ModelInf
    ModelInf --> OutputProc
    OutputProc --> AppResp

```

## 8.2 Design Choices

| Dimension | Option A: Provider Native | Option B: Normalized Internal Model |
| :--- | :--- | :--- |
| **Schema** | Store exact Anthropic JSON payloads | Domain types mapped via adapters |
| **Strengths** | Zero translation overhead; perfect multi-turn fidelity | Easy multi-provider switching; stable domain logic |
| **Weaknesses** | Tightly coupled to one provider API | Potential loss of proprietary features (signatures, etc.) |
| **Recommendation** | Prototypes and dedicated Claude apps | Large multi-model enterprise platforms (maintain lossless raw metadata) |

---

# Module 2 — Knowledge Consolidation

## Key Rules for Protocol Architecture

1. **Preserve message ordering strictly.**
2. **Preserve content block types and metadata fields.**
3. **Always match `tool_result` blocks to their corresponding `tool_use_id`.**
4. **Preserve thinking blocks and signatures when continuing extended reasoning turns.**
5. **Separate execution state (lossless protocol history) from presentation transcripts.**
6. **Treat all tool arguments as untrusted inputs requiring application validation.**

## Official Documentation References

- [Messages API — Create a Message](https://platform.claude.com/docs/en/api/messages/create)
- [Image and Vision Input](https://platform.claude.com/docs/en/build-with-claude/vision)
- [How Tool Use Works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Tool-Use Overview & Best Practices](https://platform.claude.com/docs/en/agents-and-tools/tool-use/overview)
