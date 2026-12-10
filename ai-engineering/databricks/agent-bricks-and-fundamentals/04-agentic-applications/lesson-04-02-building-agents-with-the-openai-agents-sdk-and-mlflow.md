---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Building Agents with the OpenAI Agents SDK and MLflow

## 1. OpenAI Agent Orchestration Patterns

The OpenAI Agents SDK supports multiple patterns for coordinating agents. These fall into two categories: LLM-driven (the model decides what happens next) and code-driven (your code controls the flow deterministically).

![](assets/02-building-agents-with-the-openai-agents-sdk-and-mlflow/image.png)

### 1.1 Handoffs

Pattern: A triage/supervisor agent routes the conversation to a specialist, which then becomes the active agent and responds directly to the user.

Key behavior: Conversation ownership transfers. The specialist takes over; the supervisor does not post-process.

When to use: The specialist should respond directly, prompts need to stay focused, or you want to swap instructions and tool sets per route.

SDK pattern: Agent(handoffs=[agent_a, agent_b])

![](assets/02-building-agents-with-the-openai-agents-sdk-and-mlflow/image-1.png)

### 1.2  Agents as Tools

Pattern: A manager agent maintains conversation control and invokes specialist agents as tools via Agent.as_tool(). The manager synthesizes the results from multiple specialists into a final answer.

Key behavior: The manager always owns the conversation. Specialists are called and their outputs are combined.

When to use: You want one agent to own the final answer, combine outputs from multiple specialists, or maintain a single conversational thread.

SDK pattern: Agent(tools=[specialist.as_tool()])

![alt text](assets/02-building-agents-with-the-openai-agents-sdk-and-mlflow/image-2.png)

### 1.3 Sequential Chaining

Pattern: Your code pipes the output of one agent as the input to the next. Each agent handles one step in a multi-step pipeline.

Key behavior: Deterministic order. Each agent runs exactly once in sequence.

When to use: Tasks decompose naturally into discrete steps, each requiring different instructions or tools. You want full control over the order of execution.

Code pattern: result1 = await Runner.run(agent1, input); result2 = await Runner.run(agent2, result1.to_input_list())

Use result1.to_input_list() rather than result1.final_output to carry the full conversation history forward, not just the final text string.

![](assets/02-building-agents-with-the-openai-agents-sdk-and-mlflow/image-3.png)


### 1.4 Parallel Execution

Pattern: Run multiple independent agents simultaneously using asyncio.gather. Results are collected and combined after all agents finish.

Key behavior: Concurrent execution. Faster than sequential when tasks are independent.

When to use: Multiple independent analyses of the same input, or different perspectives that can run concurrently without depending on each other.

Code pattern: results = await asyncio.gather(Runner.run(a1, q), Runner.run(a2, q), Runner.run(a3, q))

![alt text](assets/02-building-agents-with-the-openai-agents-sdk-and-mlflow/image-4.png)

### 1.5 Feedback Loops

Pattern: An agent runs in a loop, paired with an evaluator agent that provides feedback. The evaluator's feedback is passed back to the generator each iteration. The loop continues until the evaluator approves the output or a max iteration count is reached.

Key behavior: Iterative refinement. Quality improves with each pass because the generator receives explicit feedback, not just a retry signal.

When to use: Tasks where quality can be measured programmatically or by an LLM judge, and iterative improvement is worth the extra cost (e.g., code generation, writing).

Code pattern:
approved = False; feedback = ""
while not approved and iterations < max_iter:
  out = await Runner.run(gen, original_input + feedback)
  eval_result = await Runner.run(eval, out.final_output)
  approved = eval_result.final_output.approved
  feedback = eval_result.final_output.feedback

Runner.run() returns a RunResult object — always extract .final_output before passing output between agents. The evaluator agent requires an output_type (e.g. a Pydantic model with approved: bool and feedback: str) so its result can be parsed as structured data.

![alt text](assets/02-building-agents-with-the-openai-agents-sdk-and-mlflow/image-5.png)

## 2. Databricks MCP Tools with databricks_openai.agents.McpServer

For production agents, Databricks provides McpServer (source) which connects agents to Unity Catalog functions, AI Search Indexes, and other Databricks services through the Model Context Protocol.

![alt text](assets/02-building-agents-with-the-openai-agents-sdk-and-mlflow/image-6.png)

### 2.1 Agent Layer

What it does: The agent receives mcp_servers=[mcp_server] and treats each MCP server as a source of tools. At runtime, the agent calls tools/list to discover available tools, then calls tools/call when the LLM decides to invoke one.

Key point: The agent does not need to know what tools exist in advance. MCP provides runtime discovery.

```python
# Agent with MCP tools
from agents import Agent, Runner
from databricks_openai.agents import McpServer

async with McpServer(url=mcp_url) as server:
    agent = Agent(
        name="my-agent",
        mcp_servers=[server],
    )
    result = await Runner.run(agent, messages)
```

### 2.2 McpServer Class

What it does: McpServer extends the OpenAI Agents SDK MCPServerStreamableHttp. It adds Databricks authentication (DatabricksOAuthClientProvider), automatic URL construction, and MLflow tracing on every call_tool.

Built-in tracing: Every tool call is wrapped with @mlflow.trace(span_type=SpanType.TOOL), so MLflow automatically captures tool invocations as spans.


```python
# Factory method for UC functions
server = McpServer.from_uc_function(
    catalog="main",
    schema="tools",
    function_name="get_top_products",
    timeout=30.0,
)
```

## 3. The @function_tool Decorator

For quick prototyping or agent-specific logic, the OpenAI Agents SDK provides the @function_tool decorator. This turns any Python function into a tool the agent can call:

```python
from agents import function_tool

@function_tool
def get_weather(city: str) -> str:
    """Get the current weather for a city."""
    return f"The weather in {city} is sunny, 72F."
```
