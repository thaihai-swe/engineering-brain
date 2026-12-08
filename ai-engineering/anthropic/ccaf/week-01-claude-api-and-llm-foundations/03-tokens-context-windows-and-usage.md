---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Tokens, Context Windows & Usage

**CLAUDE ARCHITECT · WEEK 1 · MODULE 3**  
*Tokenization · Context Engineering · API Economics*

---

In Module 1, we studied how applications interact with Claude through the Messages API. In Module 2, we examined roles, structured messages, content blocks, and tool-use sequences.

Now we will explore the resource that constrains virtually every model interaction: **tokens**.

Tokens determine how much information Claude can process, how much output it can generate, how usage is measured, and how costs and latency accumulate across an AI application.

> [!IMPORTANT]
> **Core Architectural Principle:**  
> The context window is a limited computational resource. A reliable application must explicitly manage what goes into it, what comes out of it, and how much capacity remains.

## Learning Objectives

This module covers eight connected areas:

1. How tokens and tokenization work.
2. How the context window operates and is shared.
3. Input, output, thinking-token, and caching accounting.
4. Token accumulation across multi-turn conversations.
5. Token counting and usage monitoring in Python.
6. Context budgeting, admission control, and compaction.
7. Prompt caching mechanics, economics, and prefix stability.
8. Architecture patterns for efficient, long-running Claude applications.

---

# Part 1 — What is a Token?

## 1.1 Why Language Models Need Tokens

Humans perceive language as words, sentences, and concepts. A language model operates on numerical representations.

Before text can be processed, a tokenizer transforms the character stream into discrete units called **tokens**. A token can represent a whole word, part of a word, punctuation, whitespace patterns, or subwords.

```mermaid
flowchart LR
    Text["Text Input<br/>'Architecture matters.'"]
    Tokenizer["Byte-Pair Tokenizer (BPE)"]
    Tokens["Tokens<br/>['Arch', 'itecture', ' matters', '.']"]
    IDs["Token IDs<br/>[14821, 2394, 9812, 13]"]

    Text --> Tokenizer
    Tokenizer --> Tokens
    Tokens --> IDs

```

The fundamental transformation is:

$$\text{Text} \longrightarrow \text{Tokens} \longrightarrow \text{Token IDs}$$

The model processes these token IDs through high-dimensional embedding spaces, predicts a probability distribution over vocabulary tokens for the next step, and decodes the next token autoregressively.

## 1.2 Why Tokens Are Not Words

| Input | Why Token Count Differs from Word Count |
| :--- | :--- |
| `Hello world` | Common short words (typically 1 token each) |
| `internationalization` | Long subwords (`inter` + `national` + `ization`) |
| `calculate_total()` | Identifiers, underscores, and brackets create multiple tokens |
| `你好世界` | Non-Latin scripts require multi-token representations |
| `🚀` | Unicode emojis tokenize into multiple subword/byte tokens |
| JSON objects | Formatting, brackets, quotes, and whitespace add tokens |

> [!WARNING]
> **Avoid Heuristics for Hard Budgets:**  
> Character-based approximations (e.g. 1 token ≈ 4 characters) are rough rules of thumb. For hard architectural enforcement and admission control, always use Anthropic's token-counting API.

## 1.3 The LLM Inference Pipeline

```mermaid
flowchart TD
    A["1. Input Text (Prompt + History + Tools)"] --> B["2. Tokenizer → Sequence of Token IDs"]
    B --> C["3. Embedding Lookup & Positional Encodings"]
    C --> D["4. Transformer Computation (Multi-Head Self-Attention)"]
    D --> E["5. Output Logits (Distribution over Vocabulary)"]
    E --> F["6. Decoding / Sampling (Next Token ID)"]
    F --> G["7. Detokenization → Text & Structured Content Blocks"]

```

---

# Part 2 — Understanding the Context Window

## 2.1 What is a Context Window?

The context window defines how much tokenized information a model can work with during a single request, including input and generated output.

| Training Knowledge | Context Window |
| :--- | :--- |
| Learned during pre-training and alignment | Supplied dynamically at inference time |
| Static; not modified by API calls | Ephemeral; changes with every request |
| Encoded in learned model weights | Active working memory for the immediate task |
| Broad, generalized knowledge | Specific instructions, private data, conversation state |

## 2.2 Claude Sonnet 5.5 Limits

Anthropic publishes the following baseline capacity for Claude Sonnet 5.5:

- **Context Window:** **1,000,000 tokens** (1M)
- **Maximum Output:** **128,000 tokens** (128K per request)

> [!NOTE]
> Having a 1-million-token context window does **not** mean Claude can generate 1 million tokens in one response. Output capacity is bounded by `max_tokens` up to the model's 128K output limit.

## 2.3 Context is Shared Between Input and Output

In mathematical terms:

$$I + O \leq W$$

Where:
- $I$ = Total input tokens.
- $O$ = Tokens generated during the request (including thinking tokens).
- $W$ = Maximum context window capacity ($1,000,000$).

The input context $I$ is composed of:

$$I = S + H + U + T + D + M$$

| Variable | Component |
| :---: | :--- |
| $S$ | System instructions and persona constraints |
| $H$ | Historical conversation turns |
| $U$ | Current user query |
| $T$ | Tool definitions and schemas |
| $D$ | Retrieved documents, search passages, or database records |
| $M$ | Multimodal inputs (images, PDFs) and protocol JSON overhead |

### Context Allocation Model

```mermaid
flowchart TD
    subgraph TotalContext["Context Window Capacity (100K Budget Allocation)"]
        direction TB
        S["System Instructions: 10K"]
        H["Conversation History: 25K"]
        D["Retrieved Documents & Evidence: 30K"]
        T["Tool Definitions & Current User Prompt: 10K"]
        O["Reserved Output Capacity: 15K"]
        HR["Operational Headroom (Buffer): 10K"]

        S --- H --- D --- T --- O --- HR
    end

```

## 2.4 What Happens When Context is Exhausted?

- **Situation A (Input exceeds context):** The API immediately rejects the request with an HTTP 400 validation error (`prompt_too_long`).
- **Situation B (Generation reaches context limit):** The request executes, but generation terminates early with `stop_reason: "model_context_window_exceeded"`.

---

# Part 3 — Context Accumulation in Multi-Turn Interactions

## 3.1 The Accumulation Problem

In the stateless Messages API pattern, historical context must be resent on every turn:

```mermaid
flowchart TD
    subgraph Turn1["Turn 1"]
        U1["User 1: 2,000 tokens"] --> A1["Claude: 500 tokens"]
    end

    subgraph Turn2["Turn 2 (2,600 input tokens)"]
        T2_In["User 1 (2,000) + Assistant 1 (500) + User 2 (100)"] --> A2["Claude: 500 tokens"]
    end

    subgraph Turn3["Turn 3 (3,200 input tokens)"]
        T3_In["Earlier Context (2,600) + Assistant 2 (500) + User 3 (100)"] --> A3["Claude: 500 tokens"]
    end

```

## 3.2 Cumulative Billed Usage vs Current Context Size

| API Call | Current Context Tokens | Newly Generated Tokens | Cumulative Processed Input Tokens |
| :---: | :---: | :---: | :---: |
| **1** | 2,000 | 500 | 2,000 |
| **2** | 2,600 | 500 | 4,600 |
| **3** | 3,200 | 500 | 7,800 |
| **4** | 3,800 | 500 | 11,600 |
| **5** | 4,400 | 500 | **16,000** |

Even though Call 5 has a context length of only 4,400 tokens, the application has paid to process **16,000 input tokens** across the session because earlier messages were resent repeatedly.

> [!TIP]
> **Prompt Caching** lowers the financial cost of this repeated prefix, while **Context Compaction** bounds the total token growth.

---

# Part 4 — Token Accounting in the Messages API

The Messages API returns detailed usage accounting with every response.

## 4.1 Standard vs Cached Usage Fields

```json
{
  "usage": {
    "input_tokens": 500,
    "cache_creation_input_tokens": 0,
    "cache_read_input_tokens": 10000,
    "output_tokens": 800
  }
}

```

The total input context occupies:

$$I_{\text{total}} = I_{\text{ordinary}} + I_{\text{cache\_read}} + I_{\text{cache\_write}}$$

In this example: $500 + 10,000 + 0 = 10,500$ tokens of context capacity.

## 4.2 Thinking Tokens

Models utilizing reasoning compute tokens that count toward output usage:

$$O_{\text{total}} = O_{\text{thinking}} + O_{\text{visible}}$$

```json
{
  "usage": {
    "output_tokens": 1200,
    "output_tokens_details": {
      "thinking_tokens": 850
    }
  }
}

```

> [!NOTE]
> `output_tokens` is the authoritative billable number; do not add `thinking_tokens` on top of it. Two responses with identical visible answer lengths can have dramatically different costs if one engaged in extensive internal reasoning.

---

# Part 5 — Token Counting in Python

Anthropic provides an endpoint to measure prospective input tokens without generating a response:

```http
POST /v1/messages/count_tokens

```

## 5.1 Basic Token Counting

```python
import anthropic

client = anthropic.Anthropic()
MODEL = "claude-sonnet-5-5"

system_prompt = (
    "You are a software architecture instructor. "
    "Explain concepts from first principles."
)

messages = [
    {
        "role": "user",
        "content": "Explain the difference between an LLM and an autonomous agent."
    }
]

# Count tokens before calling Claude
count = client.messages.count_tokens(
    model=MODEL,
    system=system_prompt,
    messages=messages
)

print(f"Estimated input tokens: {count.input_tokens}")

```

## 5.2 Measuring Tool Definition Overhead

```python
tools = [
    {
        "name": "search_architecture_docs",
        "description": "Search internal architecture repositories and return relevant passages.",
        "input_schema": {
            "type": "object",
            "properties": {
                "query": {"type": "string", "description": "Search phrase"}
            },
            "required": ["query"]
        }
    }
]

count_with_tools = client.messages.count_tokens(
    model=MODEL,
    system=system_prompt,
    messages=messages,
    tools=tools
)

print(f"Input tokens with tool definitions: {count_with_tools.input_tokens}")
print(f"Tool schema overhead: {count_with_tools.input_tokens - count.input_tokens} tokens")

```

---

# Part 6 — Context Budgeting & Admission Control

## 6.1 Admission Control Formula

Before dispatching an inference call, the application computes available token buffer:

$$B_{\text{available}} = W - I - O_{\text{reserved}} - H$$

Where:
- $W$ = Total context capacity ($1,000,000$).
- $I$ = Estimated input tokens (from `count_tokens`).
- $O_{\text{reserved}}$ = Output capacity reserved for response (e.g. $16,000$).
- $H$ = Safety headroom buffer (e.g. $10,000$).

```mermaid
flowchart TD
    Start["Construct Candidate Request"] --> Count["count_tokens Endpoint"]
    Count --> Calc["Calculate Buffer:<br/>Available = W - I - O_reserved - H"]
    Calc --> Check{"Available >= 0?"}
    Check -- Yes --> Call["Invoke Claude Messages API"]
    Check -- No --> Action{"Admission Control Action"}
    Action --> Comp["Context Compaction / Summarization"]
    Action --> Prune["Prune Old Messages & Verbose Tool Results"]
    Action --> Rej["Graceful Rejection / Escalation"]

```

## 6.2 Python Budget Validator

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class TokenBudget:
    context_limit: int
    output_reserve: int
    headroom: int

def check_budget(input_tokens: int, budget: TokenBudget) -> dict:
    remaining = (
        budget.context_limit
        - input_tokens
        - budget.output_reserve
        - budget.headroom
    )
    return {
        "fits": remaining >= 0,
        "remaining": remaining,
        "input_tokens": input_tokens
    }

budget = TokenBudget(
    context_limit=1_000_000,
    output_reserve=16_000,
    headroom=10_000
)

result = check_budget(input_tokens=45_000, budget=budget)
print("Budget Evaluation:", result)

```

---

# Part 7 — Prompt Caching Mechanics & Economics

## 7.1 How Prompt Caching Works

Prompt caching allows the API to store and reuse previously processed prompt prefixes, dramatically lowering input latency and cost.

```mermaid
sequenceDiagram
    autonumber
    participant App as Application Backend
    participant API as Claude API (with Cache Engine)

    Note over App,API: Request 1: Cache Write (New Session)
    App->>API: [Static Documentation (25k tokens)] + [User Query 1]
    API->>API: Writes 25k token prefix to ephemeral cache (TTL 5m or 1h)
    API-->>App: usage: {input_tokens: 200, cache_creation_input_tokens: 25000}

    Note over App,API: Request 2: Cache Hit (Follow-up Turn)
    App->>API: [Identical Prefix (25k tokens)] + [User Query 2]
    API->>API: Cache Hit: Reuses cached prefix at 90% discount
    API-->>App: usage: {input_tokens: 300, cache_read_input_tokens: 25000}

```

## 7.2 Prefix Stability Matters

Prompt caching matches exact prefixes from the start of the prompt. If dynamic content is inserted before cached content, the cache is invalidated:

```mermaid
flowchart TD
    subgraph Good["Cache-Friendly Layout (Prefix Stable)"]
        direction TB
        G1["1. System Prompt (Static)"] --> G2["2. Large Architecture Specs (Static)"]
        G2 --> G3["3. Variable History & Current Question (Dynamic)"]
        style G1 fill:#dcfce7,stroke:#16a34a
        style G2 fill:#dcfce7,stroke:#16a34a
        style G3 fill:#fee2e2,stroke:#ef4444
    end

    subgraph Bad["Cache-Busting Layout (Prefix Unstable)"]
        direction TB
        B1["1. Dynamic Timestamp / Session ID"] --> B2["2. System Prompt (Static)"]
        B2 --> B3["3. Large Architecture Specs (Static)"]
        style B1 fill:#fee2e2,stroke:#ef4444
        style B2 fill:#f1f5f9,stroke:#64748b
        style B3 fill:#f1f5f9,stroke:#64748b
    end

```

## 7.3 Python Implementation of Prompt Caching

```python
import anthropic

client = anthropic.Anthropic()

architecture_guide = """[Replace with extensive stable technical documentation >2048 tokens]"""

response = client.messages.create(
    model="claude-sonnet-5-5",
    max_tokens=2048,
    system=[
        {
            "type": "text",
            "text": architecture_guide,
            "cache_control": {"type": "ephemeral"}  # Explicit cache breakpoint
        }
    ],
    messages=[
        {
            "role": "user",
            "content": "What are the rules for database connection pooling?"
        }
    ]
)

print("Usage details:", response.usage)

```

---

# Part 8 — Cost Engineering

## 8.1 Cost Formulas

For an uncached request:

$$C = \frac{I \cdot P_i + O \cdot P_o}{10^6}$$

With prompt caching:

$$C = \frac{I_n P_i + I_w P_w + I_r P_r + O P_o}{10^6}$$

Where:
- $I_n$: Ordinary input tokens.
- $I_w$: Cache write tokens ($P_w$: write price).
- $I_r$: Cache read tokens ($P_r$: read price).
- $O$: Generated output tokens ($P_o$: output price).

## 8.2 Sonnet 5.5 Pricing Reference

| Category | Price per 1M Tokens (USD) |
| :--- | :--- |
| Ordinary Input ($P_i$) | $2.00 |
| Generated Output ($P_o$) | $10.00 |
| 5-minute Cache Write ($P_w$) | $2.50 |
| 1-hour Cache Write | $4.00 |
| Cache Read / Hit ($P_r$) | **$0.10** (95% discount) |

### Cost Comparison Example (20k Token Document + 2k Input + 1k Output)

| Scenario | Input Cost | Cache Write/Read Cost | Output Cost | Total Cost |
| :--- | :---: | :---: | :---: | :---: |
| **No Caching** | $0.0440 | $0.0000 | $0.0100 | **$0.0540** |
| **Cache Write (First call)** | $0.0040 | $0.0500 | $0.0100 | **$0.0640** |
| **Cache Hit (Subsequent calls)** | $0.0040 | **$0.0020** | $0.0100 | **$0.0160** (70% savings) |

---

# Part 9 — Context Engineering for Long-Running Agents

## 9.1 Context-Aware Agent Architecture

```mermaid
flowchart LR
    Docs[("Document Store<br/>50+ Full Specs")] --> Retrieval["Retrieval / Filter<br/>BM25 / Semantic"]
    Retrieval --> Builder["Context Builder<br/>System + Excerpts + History"]
    Builder --> Gate["Token Budget Gate<br/>count_tokens() check"]
    Gate -->|"Fits Budget"| Claude["Claude Messages API<br/>claude-sonnet-5-5"]
    Claude --> Store[("Results & Provenance Store<br/>Structured Findings")]

```

## 9.2 Hierarchy of Information Importance

When reducing context, preserve critical constraints first:

```mermaid
flowchart TD
    L1["1. Critical Constraints & Security Policies (Never discard)"]
    L2["2. Current Task & Active State (Preserve accurately)"]
    L3["3. Verified Decisions & Durable Facts (Keep in compact form)"]
    L4["4. Supporting Evidence Passages (Retrieve on demand)"]
    L5["5. Verbose Historical Tool Outputs (Prune or summarize)"]
    L6["6. Conversational Filler / Greetings (Discard freely)"]

    L1 --- L2 --- L3 --- L4 --- L5 --- L6

```

---

# Part 10 — Building a Token-Aware Claude Client

Here is a production-grade Python client that performs preflight token counting, admission control, execution, and cost tracking:

```python
from dataclasses import dataclass
from decimal import Decimal
from typing import Any, Dict, List, Optional
import anthropic

MODEL = "claude-sonnet-5-5"
CONTEXT_LIMIT = 1_000_000
OUTPUT_LIMIT = 4096
HEADROOM = 10_000

INPUT_PRICE = Decimal("2.00")
OUTPUT_PRICE = Decimal("10.00")
CACHE_WRITE_PRICE = Decimal("2.50")
CACHE_READ_PRICE = Decimal("0.10")
MILLION = Decimal("1000000")

@dataclass
class UsageRecord:
    estimated_input: int
    actual_input: int
    output: int
    cache_write: int
    cache_read: int
    estimated_cost_usd: Decimal
    stop_reason: str

def calculate_cost(
    ordinary_input: int,
    cache_write: int,
    cache_read: int,
    output: int
) -> Decimal:
    cost = (
        (Decimal(ordinary_input) * INPUT_PRICE)
        + (Decimal(cache_write) * CACHE_WRITE_PRICE)
        + (Decimal(cache_read) * CACHE_READ_PRICE)
        + (Decimal(output) * OUTPUT_PRICE)
    ) / MILLION
    return cost.quantize(Decimal("0.000001"))

class TokenAwareClient:
    def __init__(self, client: Optional[anthropic.Anthropic] = None):
        self.client = client or anthropic.Anthropic()

    def execute_request(
        self,
        system_prompt: str,
        messages: List[Dict[str, Any]],
        tools: Optional[List[Dict[str, Any]]] = None
    ) -> tuple[Any, UsageRecord]:
        # 1. Preflight estimation
        count_kwargs = {
            "model": MODEL,
            "system": system_prompt,
            "messages": messages,
        }
        if tools:
            count_kwargs["tools"] = tools

        estimated = self.client.messages.count_tokens(**count_kwargs)
        estimated_tokens = estimated.input_tokens

        # 2. Admission control
        remaining_buffer = CONTEXT_LIMIT - estimated_tokens - OUTPUT_LIMIT - HEADROOM
        if remaining_buffer < 0:
            raise ValueError(
                f"Request exceeds context budget: estimated {estimated_tokens} tokens, "
                f"remaining buffer {remaining_buffer}"
            )

        # 3. Model execution
        req_kwargs = {
            "model": MODEL,
            "max_tokens": OUTPUT_LIMIT,
            "system": system_prompt,
            "messages": messages,
        }
        if tools:
            req_kwargs["tools"] = tools

        response = self.client.messages.create(**req_kwargs)

        # 4. Usage accounting
        u = response.usage
        c_write = getattr(u, "cache_creation_input_tokens", 0) or 0
        c_read = getattr(u, "cache_read_input_tokens", 0) or 0
        ord_input = u.input_tokens

        cost = calculate_cost(ord_input, c_write, c_read, u.output_tokens)

        record = UsageRecord(
            estimated_input=estimated_tokens,
            actual_input=ord_input,
            output=u.output_tokens,
            cache_write=c_write,
            cache_read=c_read,
            estimated_cost_usd=cost,
            stop_reason=response.stop_reason
        )

        return response, record

# Demonstration
if __name__ == "__main__":
    client = TokenAwareClient()
    sys = "You are a software architecture instructor."
    msgs = [{"role": "user", "content": "Explain context windows in 2 sentences."}]
    
    resp, usage = client.execute_request(sys, msgs)
    print("Answer:", resp.content[0].text)
    print("Usage Record:", usage)

```

---

# Module 3 — Knowledge Consolidation

## Eight Principles to Retain

1. **Tokens are computational units, not characters.** Hard budget calculations must use token counts.
2. **Context capacity is shared between input and output.** Input must leave headroom for output generation.
3. **Stateless conversations accumulate cost.** Billed tokens grow superlinearly unless managed.
4. **Usage accounting includes cache and thinking.** Track cache write, cache read, and reasoning overhead.
5. **Admission control prevents runtime failure.** Run preflight checks before sending costly prompts.
6. **Prompt caching optimizes repeated prefixes.** Keep static documentation at the start of your prompt.
7. **Compaction preserves relevance, not just tokens.** Prioritize core constraints over conversational filler.
8. **Distinguish context budget from cost and throughput budgets.**

## Recommended Official Documentation

- [Context Windows and Management](https://platform.claude.com/docs/en/build-with-claude/context-windows)
- [Token Counting](https://platform.claude.com/docs/en/build-with-claude/token-counting)
- [Prompt Caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching)
- [Claude Sonnet 5.5 Capabilities & Pricing](https://platform.claude.com/docs/en/models/sonnet-5-5/overview)
