---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Agents, MCP, and AI Governance

## 1. AI Agent

### 1.1. Single Agents

An **AI agent** is an intelligent software system that can perceive its environment, make decisions, and take actions to achieve specific goals. Unlike traditional AI systems that require continuous inputs from users, AI agents are autonomous systems that can:

- Reason about complex problems and situations
- Plan sequences of actions to achieve objectives
- Adapt their behavior based on new information
- Interact with external systems and data sources
- Learn from experience to improve future performance

![Single-agent architecture](assets/01-agents-mcp-and-ai-governance/image.png)

### 1.2. Multiple Agents

An example of a common **multi-agent architecture** is the supervisor-worker (also called router-delegate) pattern:

![Supervisor-worker multi-agent architecture](assets/01-agents-mcp-and-ai-governance/image-1.png)

**How it works:**

- The supervisor receives the user's request and analyzes intent
- It delegates to the appropriate worker agent (or handles simple requests itself)
- The worker executes with its specialized tools and returns a result
- The supervisor synthesizes the response and returns it to the user

```python
supervisor = Agent(
    name="Supervisor",
    instructions="Route requests to the appropriate specialist.",
    handoffs=[data_agent, business_agent],
)
```

### 1.3. Single-Agent vs. Multi-Agent

| Factor | Single Agent | Multi-Agent |
|---|---|---|
| **Number of tools** | Works best when total tools is modest (≈ up to 8–10); beyond that, tool selection and prompt management start to degrade (heuristic, not a hard limit). | Better when you have many tools spanning distinct capabilities (often >10) and need clear separation between them. |
| **Domain complexity** | One focused or tightly related domain. | Multiple distinct domains or verticals. |
| **Instruction length** | Shorter, coherent system prompt that a single agent can reliably follow. | Would require a very long, fragmented, or conflicting prompt if kept in one agent. |
| **Failure isolation** | Failures are acceptable as one unit; easier to reason about as a whole. | Need to isolate, debug, and replace individual agent capabilities without changing the whole system. |
| **Team ownership** | Single team owns most or all behaviors. | Different teams own different domains, tools, or behaviors and need independent evolution. |
| **Latency** | Minimal overhead; typically fewer model calls and simpler orchestration. | Extra routing/orchestration calls add latency and token cost. |
| **Scalability / parallelism** | Scales fine while domain and tools remain bounded; limited parallelism within one agent's context window. | Better for parallelizing work across domains, distributing context, and scaling capabilities, at the cost of more coordination complexity. |

## 2. Tools and Common Patterns

### 2.1. Model Context Protocol (MCP)

**Model Context Protocol (MCP)** is an open standard for connecting AI agents to tools and context such as data, functions, and external services.

The main benefit of MCP is **standardization**. You can create a tool once and use it with different agent frameworks or clients that support MCP.

![Model Context Protocol overview](assets/01-agents-mcp-and-ai-governance/image-2.png)

#### Databricks MCP Tools with databricks_openai.agents.McpServer

For production agents, Databricks provides McpServer (source) which connects agents to Unity Catalog functions, AI Search Indexes, and other Databricks services through the Model Context Protocol.




### 2.2. AI Search

**Databricks AI Search** (formerly Databricks Vector Search) is a vector search solution that is built into the Databricks Data Intelligence Platform and integrated with its governance and productivity tools. **Vector search** is a type of search optimized for retrieving embeddings.

## 3. Governance and AI Management with Unity AI Gateway

![Unity AI Gateway governance overview](assets/01-agents-mcp-and-ai-governance/image-3.png)

**Unity AI Gateway** is the Databricks central AI governance layer for `LLM` endpoints, `MCP` servers, and coding agents. Use Unity AI Gateway to analyze usage, configure permissions, enforce guardrails, and manage capacity across providers.

- **Governance:** Track which users, agents, and applications are making `LLM` calls, how agents use `MCP` servers and APIs, and apply consistent policies across models and tools.
- **MCP Governance:** On-behalf-of execution so agents act with the request user's exact permissions instead of a shared service account.
- **Rate limiting:** Protect endpoints from overload with per-endpoint and per-identity (user or group) `QPM`/`TPM` limits (`AWS` | `Azure` | `GCP`).
- **Guardrails:** Apply input/output safety filters and data-protection policies to block or mask harmful or sensitive content.
- **Usage tracking:** Monitor token consumption and costs across Unity AI Gateway endpoints and coding agents using system tables.
- **Payload logging:** Log request/response payloads to Unity Catalog Delta tables via inference tables for audit, debugging, and model improvement.
