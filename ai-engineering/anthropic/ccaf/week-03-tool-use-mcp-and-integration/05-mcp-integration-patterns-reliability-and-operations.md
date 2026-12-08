---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 3 · MODULE 5

# MCP Integration Patterns, Reliability & Operations

Deep Dive · Connection Management · Retries · Circuit Breakers · Observability · Durable Execution

In Module 4, we learned how to secure MCP integrations using OAuth, resource authorization, tenant isolation, policy gates, and protection against malicious tool content.

We now move from security correctness to operational reliability.

Consider an agent investigating a production database incident. It uses an MCP server to retrieve configuration, logs, and metrics.

During the investigation:

- The MCP connection times out.
- The tool catalog changes.
- A monitoring API begins returning rate-limit errors.
- One tool returns a large result.
- A ticket-creation operation succeeds, but its response is lost.
- The host process crashes before recording the result.

How should the runtime behave?

The answer requires more than retrying the MCP request.

> Core architectural principle: A reliable MCP integration separates transport delivery, protocol correctness, tool execution, and authoritative business outcomes. Each layer has different retry, recovery, and observability requirements.

## Learning objectives

This module develops ten connected concepts:

1. MCP connection and operation lifecycles.
2. Transport errors versus tool failures.
3. Timeouts, retry policies, exponential backoff, and jitter.
4. Circuit breakers and dependency isolation.
5. Rate limits, concurrency, and backpressure.
6. Capability caching and tool-catalog versioning.
7. Observability, tracing, and operational metrics.
8. Durable tool execution, idempotency, and reconciliation.
9. Python implementation of a resilient MCP adapter.
10. Production failure scenarios and architectural trade-offs.

# Part 1 — Reliability starts with the correct abstraction

## 1.1 One tool call crosses several boundaries

A Claude agent's request to an MCP tool passes through multiple independently fallible components.

```mermaid
flowchart TD
    Claude["Claude<br/>(Generates a tool-use request)"] --> Runtime["Agent Runtime<br/>(Checks policy, budgets and operation identity)"]
    Runtime --> Client["MCP Client<br/>(Encodes and sends a protocol request)"]
    Client --> Transport["MCP Transport<br/>(Delivers over stdio or HTTP)"]
    Transport --> Server["MCP Server<br/>(Validates and executes a tool)"]
    Server --> Service["Downstream Service<br/>(Supplies data or commits a side effect)"]
    Service --> Adapter["Result Adapter<br/>(Validates, records and returns a tool result)"]
    Adapter --> Runtime

```

An error can occur at any stage.

For example, the TCP connection might fail before the server receives the request.

Or the server might execute the operation successfully, but the HTTP response might never reach the client.

Those two cases can look similar from the client's perspective, but they have different recovery consequences.

## 1.2 Four kinds of success

A useful production architecture distinguishes four properties.

| Success type      | What it establishes                                    |
| ----------------- | ------------------------------------------------------ |
| Transport success | The communication exchange completed                   |
| Protocol success  | MCP returned a valid response                          |
| Tool success      | The tool reports successful execution                  |
| Business success  | The authoritative system confirms the intended outcome |

These implications do not hold automatically:

$$\text{HTTP 200} \not\Rightarrow \text{Business success}$$

$$\text{MCP isError=false} \not\Rightarrow \text{Business goal achieved}$$

For example, a `search_documents` tool can execute successfully but find no relevant evidence.

A `create_ticket` tool can return an apparently successful result while a later verification discovers that the ticket was created with incorrect attributes.

The host must interpret tool results according to the application's acceptance criteria.

## 1.3 MCP's 2026 operational model

The current MCP protocol revision, `2026-07-28`, removed mandatory initialization handshakes and protocol-level sessions.

In modern Streamable HTTP:

- Each request is self-describing.
- Each JSON-RPC message is sent through its own HTTP POST.
- The response is JSON or an SSE stream scoped to that request.
- Request metadata identifies protocol version, client information, and capabilities.
- Tool and method headers help gateways route requests.
- Long-running subscriptions are separate from ordinary tool calls.

The change makes stateless MCP servers easier to deploy behind ordinary load balancers. It does not remove application-level state or durable business operations. 

Model Context Protocol Blog+1



# Part 2 — Connection lifecycle and ownership

## 2.1 A connection is not an agent run

Recall three different lifecycles:

| Lifecycle          | Owner                    | Example identity  |
| ------------------ | ------------------------ | ----------------- |
| Agent run          | Agent runtime            | `run-100`         |
| MCP connection     | MCP client / transport   | Connection object |
| Business operation | Tool and business system | `operation-500`   |

An MCP HTTP connection may be recreated without restarting the logical agent task.

Conversely, an agent run can finish while the host maintains a reusable MCP client for other requests.

A business operation may survive both the agent process and MCP connection.

These identities must remain separate.

## 2.2 Connection sequence

```mermaid
sequenceDiagram
    autonumber
    participant Runtime as Agent Runtime
    participant Client as MCP Client
    participant Server as MCP Server
    participant Biz as Business Service

    Runtime->>Client: Use configured connection
    Client->>Server: Discover protocol / connect
    Server-->>Client: Capabilities
    Client->>Server: tools/list
    Server-->>Client: Tool catalog
    Client-->>Runtime: Approved tool definitions
    Runtime->>Client: Invoke authorized tool
    Client->>Server: tools/call
    Server->>Biz: Execute domain operation
    Biz-->>Server: Outcome
    Server-->>Client: MCP result
    Client-->>Runtime: Normalized outcome
    Runtime->>Runtime: Persist result / continue agent
    Runtime->>Client: Release connection

```

This diagram is logical. Under the modern stateless protocol, `server/discover` is optional and does not establish a mandatory persistent server session.

## 2.3 Managing Python MCP clients

The current official Python SDK v2 uses an asynchronous context manager:

```python
from mcp import Client

async with Client("https://mcp.example.com/mcp") as client:
    tools = await client.list_tools()

```

Entering the context establishes the client connection and protocol compatibility. Leaving it closes the client.

A `Client` instance must not be reused after its context exits. The SDK supports Streamable HTTP, stdio subprocesses, and in-process testing through a common interface. 

### Two connection strategies

Short-lived connection per task: Simple ownership and cleanup. Suitable for occasional calls, background jobs, or isolated integrations.

Managed connection per worker or service scope: Reduces repeated connection setup and discovery. Useful for workloads with frequent calls, but requires lifecycle management, credential rotation, concurrency rules, and recovery from broken connections.

Do not automatically create one shared MCP client for every user and tenant. Authentication and cache isolation must be designed explicitly.

## 2.4 MCP availability is not business availability

Suppose the MCP server responds to `tools/list`.

That proves the server can answer at least one metadata request.

It does not establish that its database, ticketing API, or other downstream dependency is healthy.

A useful operational model tracks different health indicators:

- MCP endpoint reachable.
- Tool catalog retrievable.
- Required credentials valid.
- Downstream dependency available.
- Specific operation succeeding.
- End-to-end business acceptance passing.

Health checks should avoid creating business side effects simply to prove availability.

# Part 3 — Failure taxonomy: where did the operation fail?

A reliable adapter must distinguish faults that look similar to a user but have different consequences.

## 3.1 Five failure layers

| Layer         | Example                                           | Typical response                     |
| ------------- | ------------------------------------------------- | ------------------------------------ |
| Connection    | MCP server unreachable                            | Reconnect or report unavailable      |
| Protocol      | Invalid JSON-RPC response or incompatible version | Reject; investigate compatibility    |
| Authorization | Token expired or permission denied                | Refresh authorization or deny        |
| Tool          | `read_document` returns `isError: true`           | Handle according to tool semantics   |
| Business      | Ticket created with incorrect state               | Reconcile or compensate under policy |

A sixth category is runtime failure: the host crashes, loses its checkpoint, exceeds its context budget, or becomes unable to continue its agent loop.

## 3.2 Tool errors are not always exceptions

The current MCP Python SDK makes an important distinction:

```python
result = await client.call_tool(
    "get_document",
    {"document_id": "missing"},
)
if result.is_error:
    # Tool execution failed inside the service, but the JSON-RPC request succeeded
    print("Tool error occurred:", result.content)

```

An MCP tool handler may fail and still return a valid protocol-level result.

By contrast, transport or protocol errors may raise an exception.

The SDK documentation explicitly states that tool errors appear through `is_error`, while JSON-RPC errors and transport failures are separate. 

This means an adapter must not assume that an exception is the only indication of failure.

## 3.3 Failure classification diagram

```mermaid
flowchart TD
    Start["Tool call initiated"] --> Transport{"Transport / Network error?"}
    Transport -- "Yes" --> TransFail["Transport failure"]
    TransFail --> IdempCheck{"Read-only or proven idempotent?"}
    IdempCheck -- "Yes" --> RetrySafe["Bounded retry may be safe"]
    IdempCheck -- "No" --> Reconcile["Reconcile before retry"]
    Transport -- "No" --> ProtoErr{"JSON-RPC / Protocol error?"}
    ProtoErr -- "Yes" --> ProtoFail["Protocol error: inspect and fix envelope"]
    ProtoErr -- "No" --> ToolErr{"isError == true?"}
    ToolErr -- "Yes" --> DomainFail["Tool domain failure"]
    ToolErr -- "No" --> SchemaCheck{"Result schema acceptable?"}
    SchemaCheck -- "No" --> SemanticFail["Semantic or validation failure"]
    SchemaCheck -- "Yes" --> Success["Record successful tool result"]
    Success --> BizCheck["Verify business goal separately"]

```

The branch marked "read-only or proven idempotent" is still subject to operation-specific constraints. A read may consume a limited quota, and even a logically read-only API may trigger audits or other operational effects.

## 3.4 The crucial uncertain-outcome case

Consider a ticket-creation operation:

```mermaid
sequenceDiagram
    autonumber
    actor Host as Agent Host
    participant Server as MCP Server
    participant Ticket as Ticket Service

    Host->>Server: tools/call(create_ticket)
    Server->>Ticket: Create ticket
    Ticket-->>Server: Ticket T-100 committed
    Note over Host,Server: Host sees timeout, but ticket exists (MCP response lost)
    Host->>Server: Reconcile using operation ID
    Server->>Ticket: Check operation ID
    Ticket-->>Server: Ticket T-100 already exists
    Server-->>Host: Commit completed operation record

```

This is why a generic "retry all MCP errors three times" policy is dangerous.

The transport cannot always tell you whether the downstream operation committed.

# Part 4 — Timeouts and deadline management

## 4.1 Why a single timeout is insufficient

A tool call can involve several distinct waiting periods:

- Connection acquisition.
- Network connection establishment.
- Request transmission.
- Server execution.
- Response reading.
- The total agent-run deadline.

These should be modeled separately where your transport and SDK support them.

The MCP Python SDK's Streamable HTTP client documentation describes default connection/write/pool timeouts of 30 seconds and a longer response-read timeout for requests that may remain open. Its `call_tool` interface also accepts `read_timeout_seconds`. 

## 4.2 Nested deadline model

```mermaid
flowchart TD
    Run["Agent Run: 180s"] --> Tool["Tool Operation: 30s"]
    Tool --> Conn["Connection Attempt: 5s"]
    Tool --> Read["Tool Response Read: 20s"]

```

Example budget allocations, not MCP defaults or recommended universal thresholds.

The important rule is that a tool attempt should not be allowed to consume unlimited time when the agent has a finite overall deadline.

## 4.3 Deadline propagation

A useful runtime formula is:

$$T_{\text{allowed}} = \min(T_{\text{tool policy}}, T_{\text{run remaining}})$$

If the run has only 12 seconds remaining, the runtime should not begin a tool invocation with an unconstrained 60-second deadline.

In Python:

```python
import time

def remaining_timeout(
    run_deadline: float,
    per_tool_seconds: float,
) -> float:
    remaining = run_deadline - time.monotonic()
    if remaining <= 0:
        raise TimeoutError("Run deadline exceeded")
    return min(remaining, per_tool_seconds)

```

Using a monotonic clock avoids problems caused by adjustments to wall-clock time.

For durable runs, store an absolute expiration timestamp or the necessary scheduling policy; a process-local monotonic clock value cannot simply be restored after restart.

## 4.4 Timeout doesn't mean cancellation completed

A client timeout may close or abandon a request.

That does not prove that the server stopped executing the operation.

In the current Streamable HTTP design, an in-flight request may use an SSE response stream; aborting the request is a transport cancellation signal, not an automatic rollback of external effects. 

Model Context Protocol+1



For read-only operations, abandoning an attempt may be acceptable.

For operations with side effects, timeout handling must preserve the operation identity and perform reconciliation.

# Part 5 — Retries, exponential backoff, and jitter

Retries improve availability when failures are temporary.

They reduce reliability when they amplify overload or duplicate side effects.

## 5.1 Which failures should be retried?

| Failure                                      | Automatic retry?                                       | Reason                           |
| -------------------------------------------- | ------------------------------------------------------ | -------------------------------- |
| Temporary network error on a read-only query | Often, bounded                                         | No consequential write expected  |
| Rate limit on a read tool                    | Possibly after retry delay                             | Respect quota and deadline       |
| Invalid schema arguments                     | No                                                     | Same request remains invalid     |
| Authentication failure                       | Not blindly                                            | Requires valid credentials       |
| Authorization denied                         | No                                                     | Must not bypass policy           |
| Unsupported MCP version                      | Compatibility handling                                 | Need negotiation, not repetition |
| Server overload                              | Bounded with backoff                                   | Avoid retry storm                |
| Uncertain `create_ticket` result             | Only with enforced idempotency or after reconciliation | Prevent duplicate tickets        |

## 5.2 Exponential backoff

A basic backoff schedule doubles after each unsuccessful attempt.

$$d_n = \min(d_{\max}, d_0 \cdot 2^{n-1})$$

Without jitter, many workers can retry at exactly the same moments.

This can create a synchronized retry storm.

A common approach is full jitter:

$$d_n \sim U(0, \min(d_{\max}, d_0 \cdot 2^{n-1}))$$

For example, with a base delay of 0.5 seconds, an attempt might wait anywhere between zero and the capped exponential delay.

## 5.3 Python backoff helper

```python
import random

def retry_delay(
    failed_attempt: int,
    base_seconds: float = 0.5,
    cap_seconds: float = 8.0,
) -> float:
    upper = min(
        cap_seconds,
        base_seconds * (2 ** (failed_attempt - 1)),
    )
    return random.uniform(0.0, upper)

```

This is a general software retry strategy, not an MCP-defined algorithm.

A remote service may also provide a `Retry-After` value. Honor an applicable server-directed retry delay rather than ignoring it.

## 5.4 Retry amplification

Imagine the following nested retries:

- Agent runtime retries up to three times.
- MCP client transport retries up to three times.
- MCP server retries its downstream API up to three times.

A single logical operation might generate as many as:

$$3 \times 3 \times 3 = 27$$

downstream attempts.

That can worsen overload dramatically.

Instead, coordinate retry responsibility across layers.

The host should know whether the client or downstream adapter already retries, and the entire operation should have a bounded deadline and attempt budget.

# Part 6 — Circuit breakers and bulkheads

A circuit breaker protects a system from repeatedly invoking a dependency that is currently failing.

It is not an MCP protocol feature. It is an application resilience pattern.

## 6.1 Circuit-breaker states

```mermaid
flowchart TD
    CLOSED["CLOSED<br/>(Calls permitted; track failures)"] -->|Failure threshold exceeded| OPEN["OPEN<br/>(Reject calls quickly during cooldown)"]
    OPEN -->|Cooldown period elapsed| HALF_OPEN["HALF-OPEN<br/>(Permit limited test calls)"]
    HALF_OPEN -->|Probe calls succeed| CLOSED
    HALF_OPEN -->|Probe call fails| OPEN

```

After repeated eligible failures, CLOSED → OPEN. After a cooldown, OPEN → HALF-OPEN. A successful probe closes the breaker; another failure reopens it.

## 6.2 Why circuit breakers help agent systems

Without a circuit breaker, an agent may repeatedly invoke a failing dependency.

It might also spawn additional workers that independently make the same request.

A circuit breaker helps stop the repeated traffic before it consumes all tool-call, time, and rate-limit budgets.

## 6.3 Bulkhead isolation

A bulkhead places limits around one dependency so that its overload does not exhaust all resources in the application.

For example:

```text
Repository MCP: max 8 concurrent calls
Finance MCP:    max 2 concurrent calls
Monitoring MCP: max 4 concurrent calls

```

If the monitoring service becomes slow, it should not consume every execution slot available to the agent runtime.

Circuit breakers and bulkheads solve different problems:

- A circuit breaker stops repeated calls to a failing dependency.
- A bulkhead limits how much capacity a dependency may consume.

Both are useful when a host connects to several MCP servers.

# Part 7 — Rate limits, concurrency, and backpressure

Retries address temporary failures after they occur. Rate limiting and backpressure help prevent overload in the first place.

## 7.1 Three different limits

| Mechanism         | Controls                                 | Example                                      |
| ----------------- | ---------------------------------------- | -------------------------------------------- |
| Concurrency limit | Number of simultaneous operations        | At most four MCP calls in flight             |
| Rate limit        | Number of calls admitted over time       | At most 60 calls per minute                  |
| Queue bound       | Number of requests waiting for execution | Reject new work when 100 requests are queued |

These are not interchangeable.

A semaphore limiting concurrency to four does not necessarily prevent thousands of very fast calls per minute.

A rate limiter allowing 100 calls per minute does not necessarily prevent all 100 from executing simultaneously.

## 7.2 Backpressure

Backpressure tells an upstream component that downstream capacity is insufficient.

For an agent runtime, that can mean:

- Delay scheduling another tool call.
- Refuse additional delegated workers.
- Return a controlled dependency-unavailable result.
- Suspend the run if waiting would exceed its deadline.
- Reduce parallelism when rate limits are approached.

An agent shouldn't attempt to overcome throttling by repeatedly calling the same tool with slightly different arguments.

## 7.3 Admission control architecture

```mermaid
flowchart LR
    Req["Agent tool requests"] --> Gate["Policy gate"]
    Gate --> Deadlines["Deadline and budget checks"]
    Deadlines --> Limiter["Rate limiter"]
    Limiter -- "Delay or reject" --> Backpressure["Backpressure / Reject"]
    Limiter --> Bulkhead["Bounded concurrency (Bulkhead)"]
    Bulkhead -- "No capacity" --> Rej["Too many queued"]
    Bulkhead --> Breaker{"Circuit breaker"}
    Breaker -- "Open" --> FastFail["Fail fast"]
    Breaker -- "Closed / Half-Open" --> Client["MCP client"]
    Client --> Server["MCP server"]

```

The diagram shows a logical pipeline, not a mandatory ordering for all implementations. For example, a runtime may check the circuit breaker before waiting for a concurrency slot.

## 7.4 Python concurrency control

```python
import asyncio

class MCPConcurrencyGate:
    def __init__(self, max_parallel: int):
        if max_parallel < 1:
            raise ValueError("max_parallel must be positive")
        self._semaphore = asyncio.Semaphore(max_parallel)

    async def execute(self, operation):
        async with self._semaphore:
            return await operation()

```

This limits concurrent operations within one process and one gate instance.

It does not enforce a global limit across multiple workers or application replicas.

Distributed rate and concurrency limits require a shared authority or equivalent coordinated mechanism.

# Part 8 — Tool catalog caching and versioning

Tool discovery seems operationally simple:

```python
tools = await client.list_tools()

```

But production systems need to answer several questions:

- How often should the list be refreshed?
- Can different users see different tools?
- What happens when a tool schema changes?
- Should an active run observe a new tool definition?
- How do we safely invalidate cached entries?

## 8.1 Current MCP cache hints

The 2026-07-28 specification provides cache hints for discovery and resource reads.

Two key fields are:

| Field        | Meaning                                                                                      |
| ------------ | -------------------------------------------------------------------------------------------- |
| `ttlMs`      | How long the result may be considered fresh                                                  |
| `cacheScope` | Whether cached content is private to an authorization context or suitable for public sharing |

The official Python SDK v2 has a per-client response cache that can honor these hints. Its conservative default is `ttlMs: 0` and `cacheScope: "private"`, meaning the response is immediately stale and not shared across authorization contexts. 

## 8.2 Four distinct caching domains

| Cache                 | Contains                       | Primary risk                                      |
| --------------------- | ------------------------------ | ------------------------------------------------- |
| Capability cache      | Tool names and schemas         | Stale or changed operation contracts              |
| Resource cache        | MCP resource contents          | Stale or unauthorized evidence                    |
| Model prompt cache    | Repeated model input tokens    | Invalid assumptions about reuse or savings        |
| Execution-state store | Runs, tool outcomes, approvals | Incorrect recovery if treated as disposable cache |

A durable operation ledger is not an optimization cache.

It is part of the execution correctness model.

Do not let TTL expiration erase the authoritative record needed to determine whether a side-effecting operation already completed.

## 8.3 Tool-catalog version pinning

Suppose an agent starts with this schema:

```json
{
  "name": "create_ticket",
  "inputSchema": {
    "type": "object",
    "properties": {
      "title": {"type": "string"}
    },
    "required": ["title"]
  }
}

```

Later, the MCP server changes the tool to require `project_id`.

If the host continues with a cached definition, the old request may fail.

Worse, a server could change the semantics of an existing operation without visibly changing its name.

A robust runtime may compute a fingerprint of the approved effective tool contract:

```python
import hashlib
import json

def tool_catalog_fingerprint(contracts: list[dict]) -> str:
    canonical = json.dumps(
        sorted(contracts, key=lambda x: x["name"]),
        sort_keys=True,
        separators=(",", ":"),
        ensure_ascii=False,
    ).encode("utf-8")
    return hashlib.sha256(canonical).hexdigest()

```

A fingerprint detects changes to the fields included in the calculation.

It does not prove the server's implementation still behaves as advertised.

The effective configuration should also retain server identity, endpoint, authorization scope, relevant policy versions, and execution metadata.

## 8.4 Handling a tool-catalog change

```mermaid
sequenceDiagram
    autonumber
    participant Host as Agent Host
    participant Client as MCP Client
    participant Server as MCP Server

    Host->>Client: Acquire approved catalog
    Client->>Server: tools/list
    Server-->>Client: Catalog version A
    Client-->>Host: Contract fingerprint A
    Host->>Host: Pin run-effective tool definitions
    Server->)Client: tools/list_changed notification
    Client->>Server: tools/list
    Server-->>Client: Catalog version B
    Client-->>Host: New catalog
    Host->>Host: Validate changes and affected runs
    Host->>Host: Continue compatible runs or suspend

```

A newly discovered tool should not automatically become available to an ongoing run.

For long-running tasks, pinning the approved tool contract can improve reproducibility and prevent unexpected capability expansion.

The MCP Python client may automatically refresh a tool listing once after a modern `HEADER_MISMATCH` rejection. That improves protocol interoperability, but your host's own authorization and run-configuration rules must still govern whether the changed capability is acceptable. 

## 8.5 Cache invalidation is a correctness decision

A tool-list change notification is a signal to refresh discovery.

It is not proof that every active model context and workflow has been updated safely.

The host must choose whether to:

- Continue using a compatible pinned definition.
- Refresh and revalidate.
- Restart the affected read-only investigation.
- Suspend a consequential operation until the contract is reviewed.

The more consequential the tool, the more important explicit compatibility checks become.

# Part 9 — Observability: seeing what the agent actually did

An MCP call can cross the model adapter, host policy gate, transport, MCP server, and downstream business system.

Without correlated telemetry, diagnosing failures becomes difficult.

## 9.1 Logs, metrics, and traces

These three operational signals solve different problems.

Logs record discrete events and diagnostic details.

Metrics measure aggregate behavior over time.

Traces connect operations across service boundaries to show a request's execution path.

For example:

```mermaid
flowchart TD
    Run["Agent Run: R-100"] --> Call["Claude Model Call"]
    Call --> Tool["MCP tools/call"]
    Tool --> DB["Downstream Database Query"]
    DB --> Val["Result Validation & Checkpoint"]

```

Conceptual span nesting, not measured durations.

## 9.2 Important correlation identifiers

A production MCP integration may track:

| Identifier      | Meaning                                    |
| --------------- | ------------------------------------------ |
| `run_id`        | One logical agent execution                |
| `model_call_id` | One model invocation                       |
| `tool_use_id`   | Claude's requested tool-call identity      |
| `operation_id`  | Stable application tool-operation identity |
| MCP request ID  | JSON-RPC request/response correlation      |
| `trace_id`      | Distributed execution trace                |
| `attempt`       | Retry attempt number                       |

Do not confuse the MCP request ID with the business idempotency key.

A retry can create a new transport request while referring to the same logical business operation.

## 9.3 Current MCP tracing support

The 2026-07-28 MCP revision documents W3C Trace Context propagation through protocol metadata, making it possible to correlate host and server operations across the network.

The official Python SDK includes OpenTelemetry instrumentation, so MCP client/server interactions can participate in distributed traces when instrumentation is configured. 

## 9.4 Recommended metrics

| Metric                           | Why it matters                                                  |
| -------------------------------- | --------------------------------------------------------------- |
| Tool-call success rate           | Measures returned tool outcomes                                 |
| Tool-call error rate by category | Separates authorization, tool, protocol, and transport failures |
| p50/p95/p99 latency              | Reveals tail-latency problems                                   |
| Timeout rate                     | Identifies stalled dependencies                                 |
| Retry attempts per operation     | Detects retry amplification                                     |
| Circuit-breaker open time        | Measures dependency unavailability                              |
| Rate-limit rejection count       | Reveals pressure and quota problems                             |
| Queue waiting time               | Shows backpressure                                              |
| Catalog refresh failures         | Detects discovery instability                                   |
| Pending reconciliation count     | Reveals unresolved side effects                                 |
| Agent completion rate            | Measures end-to-end task outcomes                               |

Avoid counting every transport retry as a separate successful business operation.

## 9.5 Privacy and logging

Observability can accidentally create a data-exposure channel.

Tool arguments may include customer identifiers, document contents, or sensitive business records.

Authorization headers contain credentials.

Therefore, production logs should minimize or redact sensitive fields, avoid access tokens, and apply appropriate tenant isolation and retention policies.

A trace should allow you to understand which operation happened without indiscriminately recording every secret that passed through it.

# Part 10 — Python: a resilient MCP adapter

We'll implement a reusable adapter with these properties:

- Calls only an approved, read-only tool.
- Validates the arguments before invocation.
- Enforces a total deadline.
- Limits concurrent execution.
- Retries eligible transport failures with backoff.
- Stops retrying after repeated dependency failures.
- Distinguishes tool errors from transport errors.
- Checks tool-result size.
- Returns a structured outcome.

We'll keep the resilience logic transport-agnostic by injecting a callable that performs one MCP tool request.

This separation makes it possible to test the adapter without a live MCP server or Claude API.

## 10.1 Define result and policy contracts

The following code is compatible with Python 3.9+.

```python
from dataclasses import dataclass
from enum import Enum
from typing import Any, Awaitable, Callable, Dict

class OutcomeKind(str, Enum):
    SUCCESS = "success"
    TOOL_ERROR = "tool_error"
    TRANSPORT_UNAVAILABLE = "transport_unavailable"
    DEADLINE_EXCEEDED = "deadline_exceeded"
    CIRCUIT_OPEN = "circuit_open"
    INVALID_RESULT = "invalid_result"

@dataclass(frozen=True)
class ToolOutcome:
    kind: OutcomeKind
    data: Any = None
    attempts: int = 0
    reason: str = ""

@dataclass(frozen=True)
class ExecutionPolicy:
    max_attempts: int = 3
    operation_timeout_seconds: float = 15.0
    base_backoff_seconds: float = 0.25
    max_backoff_seconds: float = 2.0
    max_result_bytes: int = 16000
    max_concurrent: int = 4

```

The result contract lets the caller distinguish an error returned by the tool from a failure to communicate with the server.

In a larger runtime, the outcome taxonomy could also include authorization denied, protocol incompatibility, cancellation, approval pending, and unknown side-effect outcome.

For the current example, we permit only read-only operations and handle authorization before reaching this adapter.

## 10.2 Implement a circuit breaker

We'll use three states:

- Closed: calls are permitted.
- Open: calls are rejected until cooldown ends.
- Half-open: one probe is permitted.

```python
import asyncio
import time

class CircuitOpen(Exception):
    pass

class CircuitBreaker:
    def __init__(
        self,
        failure_threshold: int = 3,
        cooldown_seconds: float = 10.0,
    ):
        self.failure_threshold = failure_threshold
        self.cooldown_seconds = cooldown_seconds
        self.failures = 0
        self.open_until = 0.0
        self.probe_active = False
        self._lock = asyncio.Lock()

    async def acquire(self) -> None:
        async with self._lock:
            now = time.monotonic()
            if self.open_until > now:
                raise CircuitOpen("Circuit breaker is OPEN; request rejected fast")
            if self.open_until > 0:
                if self.probe_active:
                    raise CircuitOpen("Circuit breaker is HALF-OPEN with a probe in flight")
                self.probe_active = True

    async def record_success(self) -> None:
        async with self._lock:
            self.failures = 0
            self.open_until = 0.0
            self.probe_active = False

    async def record_failure(self) -> None:
        async with self._lock:
            self.failures += 1
            self.probe_active = False
            if self.failures >= self.failure_threshold:
                self.open_until = time.monotonic() + self.cooldown_seconds

```

This is a teaching implementation of a process-local circuit breaker.

It protects against multiple simultaneous half-open probes by using a lock.

A production circuit breaker may also use a rolling error window, request-volume threshold, differentiated failure categories, and distributed state if coordination across application instances is necessary.

Failures caused by bad user input or authorization denial should generally not count against dependency health.

## 10.3 Define what may be retried

We will retry only exceptions explicitly classified by the caller as transient transport failures.

```python
class TransientTransportError(Exception):
    pass

class PermanentProtocolError(Exception):
    pass

```

This is important because indiscriminately catching every exception can hide programming errors or retry invalid requests.

The concrete MCP adapter will translate selected SDK or network exceptions into these categories.

For a side-effecting operation, even `TransientTransportError` does not automatically imply retry safety. The operation must have verified idempotency or a reconciliation mechanism.

## 10.4 Implement the retrying adapter

```python
import asyncio
import json
import random
import time
from typing import Any, Awaitable, Callable, Dict

class ResilientReadAdapter:
    def __init__(
        self,
        invoke_once: Callable[
            [str, Dict[str, Any]],
            Awaitable[Any],
        ],
        allowed_tools: set,
        policy: ExecutionPolicy,
    ):
        self.invoke_once = invoke_once
        self.allowed_tools = frozenset(allowed_tools)
        self.policy = policy
        self.semaphore = asyncio.Semaphore(policy.max_concurrent)
        self.breaker = CircuitBreaker()

    async def call(
        self,
        name: str,
        arguments: dict,
    ) -> ToolOutcome:
        # Trusted application policy, not model advice
        if name not in self.allowed_tools:
            return ToolOutcome(
                kind=OutcomeKind.TOOL_ERROR,
                reason=f"Tool '{name}' is not in allowed read tools",
            )

        deadline = time.monotonic() + self.policy.operation_timeout_seconds
        attempts = 0

        while True:
            attempts += 1
            try:
                await self.breaker.acquire()
            except CircuitOpen:
                return ToolOutcome(
                    kind=OutcomeKind.CIRCUIT_OPEN,
                    attempts=attempts - 1,
                    reason="Circuit open; failing fast",
                )

            now = time.monotonic()
            remaining = deadline - now
            if remaining <= 0:
                return ToolOutcome(
                    kind=OutcomeKind.DEADLINE_EXCEEDED,
                    attempts=attempts,
                    reason="Deadline exceeded before tool invocation",
                )

            try:
                async with self.semaphore:
                    # Timeout-bounded execution
                    res = await asyncio.wait_for(
                        self.invoke_once(name, arguments),
                        timeout=remaining,
                    )

                if hasattr(res, "is_error") and res.is_error:
                    await self.breaker.record_success()
                    return ToolOutcome(
                        kind=OutcomeKind.TOOL_ERROR,
                        data=res,
                        attempts=attempts,
                        reason="Tool returned domain error",
                    )

                # Validate result size
                content_str = json.dumps(
                    res.structured_content
                    if hasattr(res, "structured_content") and res.structured_content
                    else getattr(res, "content", "")
                )
                if len(content_str) > self.policy.max_result_bytes:
                    await self.breaker.record_success()
                    return ToolOutcome(
                        kind=OutcomeKind.INVALID_RESULT,
                        attempts=attempts,
                        reason=f"Result exceeded size limit of {self.policy.max_result_bytes} bytes",
                    )

                await self.breaker.record_success()
                return ToolOutcome(
                    kind=OutcomeKind.SUCCESS,
                    data=res,
                    attempts=attempts,
                )

            except (TransientTransportError, TimeoutError) as exc:
                await self.breaker.record_failure()
                if attempts >= self.policy.max_attempts:
                    return ToolOutcome(
                        kind=OutcomeKind.TRANSPORT_UNAVAILABLE,
                        attempts=attempts,
                        reason=f"Exhausted retries: {str(exc)}",
                    )
                # Exponential backoff with full jitter
                cap = min(
                    self.policy.max_backoff_seconds,
                    self.policy.base_backoff_seconds * (2 ** (attempts - 1)),
                )
                delay = random.uniform(0.0, cap)
                await asyncio.sleep(delay)

            except Exception as exc:
                await self.breaker.record_failure()
                return ToolOutcome(
                    kind=OutcomeKind.TOOL_ERROR,
                    attempts=attempts,
                    reason=f"Unexpected failure: {str(exc)}",
                )

```

This example uses `asyncio.timeout`, which requires Python 3.11+. For Python 3.9–3.10, replace that block with `await asyncio.wait_for(self.invoke_once(name, arguments), timeout=remaining)` and retain the surrounding exception handling.

## 10.5 Examine the control boundaries

The adapter does not permit arbitrary tool names.

It does not retry tool-level `is_error` responses by default.

It does not treat transport failures as business success.

It enforces a cumulative per-operation deadline.

It also permits circuit-breaker recovery after its cooldown.

There are a few deliberate limitations.

First, the breaker is process-local; multiple host replicas would each have their own breaker.

Second, it doesn't implement a separate rate-per-minute limiter.

Third, the breaker treats all transient transport failures as dependency-health failures.

Fourth, the example assumes the supplied tool really is read-only. For arbitrary MCP servers, that property must be established through trusted review or a stronger execution boundary, not simply an untrusted tool annotation.

Fifth, the result-size check occurs after receiving the response. A production HTTP client should also apply transport-level response-size and stream limits to prevent resource exhaustion before parsing.

# Part 11 — Wiring the adapter to the MCP Python SDK

Now let's connect our resilience logic to a real MCP client.

The current SDK v2 uses:

```python
from mcp import Client

```

Its `call_tool` method returns `CallToolResult`, including `content`, `structured_content`, and `is_error`. It supports an explicit `read_timeout_seconds` argument. 

## 11.1 MCP invocation function

```python
import asyncio
from mcp import Client

async def run_document_lookup():
    async with Client("http://127.0.0.1:8000/mcp") as client:
        # Verify the expected tool exists before exposing it to this agent run
        listing = await client.list_tools()
        names = {tool.name for tool in listing.tools}
        if "read_document" not in names:
            raise RuntimeError("Required tool is not available")

        async def invoke_once(name: str, arguments: dict):
            try:
                return await client.call_tool(
                    name,
                    arguments,
                    read_timeout_seconds=10.0,
                )
            except asyncio.CancelledError:
                raise
            except TimeoutError as exc:
                raise TransientTransportError("MCP call timed out") from exc
            except Exception as exc:
                raise TransientTransportError(f"MCP transport failure: {exc}") from exc

        # Wire invoke_once into ResilientReadAdapter
        policy = ExecutionPolicy(max_attempts=3, operation_timeout_seconds=15.0)
        adapter = ResilientReadAdapter(
            invoke_once=invoke_once,
            allowed_tools={"read_document"},
            policy=policy,
        )

        outcome = await adapter.call("read_document", {"document_id": "database"})
        print("Adapter Outcome Kind:", outcome.kind)
        if outcome.kind == OutcomeKind.SUCCESS:
            print("Result:", outcome.data.structured_content)

if __name__ == "__main__":
    asyncio.run(run_document_lookup())

```

This is intended to run against a local server exposing `read_document` from the previous lesson.

The official Python SDK v2 requires Python 3.11 or later. Its networking and transport errors should be classified against the installed version rather than handled through one blanket `except Exception` clause.

## 11.2 Why not reconnect on every error?

A tool can return `is_error=True` because the document ID doesn't exist.

Reconnecting will not make that argument valid.

Similarly, a permission denial should not be solved by reconnecting with a more privileged token.

Reconnect only when there is evidence of a connection-level problem, and don't confuse restoring connectivity with safely retrying the operation.

## 11.3 A subtle SDK behavior

The current SDK can automatically handle certain protocol-level compatibility details, such as refreshing a cached tool listing after a `HEADER_MISMATCH` response.

It can also drive Multi Round-Trip Requests when the relevant callbacks are configured.

Those may result in additional exchanges inside one high-level SDK call.

That is why a production adapter should understand SDK behavior before adding another retry or continuation layer. 

# Part 12 — Testing the adapter without a live MCP server

A reliable runtime should be tested independently of both Claude and the network.

We'll create a fake MCP client that returns a predictable sequence of outcomes.

## 12.1 Fake response objects

```text
from dataclasses import dataclass@dataclassclass FakeMCPResult:    structured_content: object    content: list    is_error: bool = Falseclass FakeInvoker:    def __init__(self, outcomes):        self.outcomes = list(outcomes)        self.calls = 0    async def __call__(self, name, arguments):        self.calls += 1        if not self.outcomes:            raise AssertionError(                "Unexpected additional invocation"            )        outcome = self.outcomes.pop(0)        if isinstance(outcome, Exception):            raise outcome        return outcome

```

This lets us test retry behavior without waiting for actual service outages.

## 12.2 Test a transient failure followed by success

```text
import asyncioasync def test_transient_recovery():    fake = FakeInvoker([        TransientTransportError("connection dropped"),        FakeMCPResult(            structured_content={                "document_id": "database",                "content": "Pool limit: 20",            },            content=[],        ),    ])    adapter = ResilientReadAdapter(        invoke_once=fake,        allowed_tools={"read_document"},        policy=ExecutionPolicy(            max_attempts=3,            operation_timeout_seconds=5,            base_backoff_seconds=0.001,        ),    )    outcome = await adapter.call(        "read_document",        {"document_id": "database"},    )    assert outcome.kind == OutcomeKind.SUCCESS    assert outcome.attempts == 2    assert fake.calls == 2

```

The important invariant is that an eligible transient failure is retried within the defined attempt budget.

## 12.3 Test that tool errors are not blindly retried

```python
async def test_tool_error_not_retried():
    fake = FakeInvoker([
        FakeMCPResult(
            structured_content=None,
            content=[],
            is_error=True,
        ),
    ])
    adapter = ResilientReadAdapter(
        invoke_once=fake,
        allowed_tools={"read_document"},
        policy=ExecutionPolicy(),
    )
    outcome = await adapter.call(
        "read_document",
        {"document_id": "missing"},
    )
    assert outcome.kind == OutcomeKind.TOOL_ERROR
    assert fake.calls == 1

if __name__ == "__main__":
    asyncio.run(test_tool_error_not_retried())

```

This verifies an important distinction: a domain error is not automatically an invitation to repeat the request.

A more advanced tool contract can classify specific domain error codes as retryable where that is genuinely safe.

## 12.4 Test circuit-breaker behavior

```text
async def test_circuit_opens():    fake = FakeInvoker([        TransientTransportError("unavailable"),        TransientTransportError("unavailable"),        TransientTransportError("unavailable"),    ])    adapter = ResilientReadAdapter(        invoke_once=fake,        allowed_tools={"read_document"},        policy=ExecutionPolicy(            max_attempts=3,            operation_timeout_seconds=5,            base_backoff_seconds=0,        ),    )    first = await adapter.call(        "read_document",        {"document_id": "database"},    )    assert first.kind == OutcomeKind.TRANSPORT_UNAVAILABLE    second = await adapter.call(        "read_document",        {"document_id": "database"},    )    assert second.kind == OutcomeKind.CIRCUIT_OPEN    assert fake.calls == 3asyncio.run(test_circuit_opens())

```

This verifies that a dependency which has repeatedly failed can be rejected quickly rather than contacted again immediately.

## 12.5 What else should be tested?

A complete test suite should cover cancellation propagation, deadline exhaustion, oversized tool results, invalid arguments, half-open probe concurrency, circuit reset after recovery, catalog refresh, authentication failures, and separation of tenant-specific clients.

The adapter's unit tests should remain deterministic.

Integration tests can then exercise the real MCP transport and server behavior.

# Part 13 — Durable execution: MCP isn't a transaction coordinator

We now move to the most difficult operational problem.

Suppose a tool modifies external state.

For example:

```python
create_ticket
send_email
approve_invoice
deploy_release

```

If an MCP response is lost, the host may not know whether the operation completed.

Connection retries, circuit breakers, and schema validation do not solve that uncertainty.

## 13.1 The durability boundary

```mermaid
flowchart TD
    Step1["1. Persist operation identity"] --> Step2["2. Submit MCP tools/call"]
    Step2 --> Step3["3. Downstream business system commits"]
    Step3 --> Step4["4. Response lost or host crashes"]
    Step4 --> Gap["External Commit Gap:<br/>Business effect exists; host may not know"]
    Gap --> Reconcile["5. Reconcile by stable operation identity"]

```

The solution requires the tool and business system to support suitable recovery semantics.

## 13.2 A durable operation record

For example:

```json
{
  "operation_id": "run-100:create-ticket:1",
  "run_id": "run-100",
  "server_id": "ticket-mcp",
  "tool_name": "create_ticket",
  "status": "outcome_unknown",
  "attempt": 1,
  "idempotency_key": "run-100:create-ticket:1"
}

```

The fields are application-defined.

The critical properties are:

- A stable identity for one logical operation.
- The exact authorized arguments.
- A durable execution status.
- A known correlation to the external service.
- A safe reconciliation method.

## 13.3 Retry decision matrix

| Tool effect                           | Response lost | Safe response                                    |
| ------------------------------------- | ------------- | ------------------------------------------------ |
| Read-only lookup                      | Yes           | Bounded retry may be acceptable                  |
| Idempotent write with enforced key    | Yes           | Reconcile or retry with the same key             |
| Non-idempotent write                  | Yes           | Reconcile; don't blindly repeat                  |
| Payment or other consequential effect | Yes           | Reconcile authoritatively; suspend if unresolved |
| Long-running job creation             | Yes           | Look up job by stable operation ID               |
| Operation requiring approval          | Yes           | Preserve approval and action binding             |

A server-provided `idempotentHint` is not enough to establish safety when the server isn't fully trusted.

For consequential tools, require a verified tool capability contract and actual enforcement at the destination.

# Part 14 — Python: a durable operation wrapper

We can reuse the durable ledger concepts from Week 2, Module 6 and place them around an MCP tool call.

This is a schematic integration pattern rather than a full distributed transaction engine.

## 14.1 Define operation states

```python
from enum import Enum

class OperationState(str, Enum):
    PREPARED = "prepared"
    SUBMITTED = "submitted"
    COMPLETED = "completed"
    OUTCOME_UNKNOWN = "outcome_unknown"
    FAILED = "failed"

```

The important distinction is between a confirmed failure and an unknown outcome.

## 14.2 Durable submission pattern

```python
async def execute_durable_tool(
    *,
    ledger,
    client,
    operation_id: str,
    tool_name: str,
    arguments: dict,
    reconcile,
):
    # The ledger must durably store the operation
    # identity and exact arguments before submission.
    operation = await ledger.get_or_create(
        operation_id=operation_id,
        tool_name=tool_name,
        arguments=arguments,
    )
    if operation.status == "completed":
        return operation.result

    if operation.status in {
        "submitted",
        "outcome_unknown",
    }:
        found = await reconcile(operation_id)
        if found is not None:
            await ledger.complete(operation_id, found)
            return found
        # A negative lookup must not be assumed to
        # prove that an in-flight write cannot commit.
        raise RuntimeError(
            f"Operation {operation_id} is in status '{operation.status}' and reconciliation did not resolve it."
        )

    # Transition to submitted before calling external capability
    await ledger.mark_submitted(operation_id)
    try:
        result = await client.call_tool(tool_name, arguments)
        await ledger.complete(operation_id, result)
        return result
    except Exception as exc:
        await ledger.mark_unknown(operation_id, str(exc))
        raise

```

The `ledger` and `reconcile` interfaces are deliberately abstract. They require a real durable implementation.

This example illustrates the order of operations:

1. Record stable intent.
2. Confirm authorization.
3. Mark submission.
4. Invoke the external tool.
5. Persist an authoritative result.
6. Reconcile if the outcome becomes uncertain.

A production wrapper must also handle cancellation as an unknown-outcome case for side-effecting operations, use leases and fencing where multiple workers can execute, and preserve result serialization and checkpoint consistency.

In particular, `asyncio.CancelledError` is not reliably handled by a generic `except Exception` clause. The runtime must explicitly record uncertain in-flight operations during cancellation handling or recover them from durable `submitted` state.

## 14.3 Durable MCP Tasks extension

The 2026-07-28 protocol also introduced a dedicated Tasks extension for long-running work, including task polling through methods such as `tasks/get`.

This is useful when an MCP server needs to manage a long-running operation whose result isn't immediately available.

However, a server-side task handle does not replace the host's run ID, authorization records, or tool-operation ledger. 

A server-side task may continue after its original transport response ends.

The agent runtime still needs to determine when to poll, how to handle failure, and how to verify the final business outcome.

# Part 15 — Realistic production scenarios

Let's apply the design to three different workloads.

## 15.1 Scenario A — Repository research agent

User goal: Investigate how caching invalidation works across a codebase.

The agent uses a repository MCP server with `search_files` and `read_file`.

These tools are read-only.

A suitable operational design uses bounded retries for transient failures, a connection deadline, selective retrieval, and a circuit breaker if the repository service becomes unavailable.

If an operation times out, the runtime can generally retry the read safely, subject to the tool's actual behavior and remaining budget.

If the service continues failing, the agent should report incomplete investigation coverage rather than fabricate findings.

## 15.2 Scenario B — Monitoring and incident investigation

User goal: Identify why the service experienced increased database latency.

The agent uses monitoring, log, and configuration MCP servers.

A useful architecture applies separate concurrency budgets to each dependency.

```mermaid
flowchart TD
    Agent["Incident Agent"] --> Gate["Central Policy and Budget Gate"]
    Gate --> Mon["Monitoring MCP
(Rate & concurrency controls)"]
    Gate --> Logs["Logs MCP
(Rate & concurrency controls)"]
    Gate --> Config["Configuration MCP
(Rate & concurrency controls)"]
    Mon --> Val["Evidence Validation"]
    Logs --> Val
    Config --> Val
    Val --> Findings["Incident Findings"]

```

If the monitoring server is unavailable but the logs server is healthy, the runtime can continue collecting useful evidence from logs.

However, the final analysis must disclose that live metrics weren't available.

This is partial completion, not full verification.

## 15.3 Scenario C — Support-ticket creation

User goal: Create a ticket for a confirmed incident.

The agent invokes a ticket-management MCP server.

This is a persistent write.

A suitable architecture requires an approved, exact operation payload; a stable operation ID; a durable submission record; and server-enforced idempotency or a reconciliation API.

If the MCP response is lost after ticket creation, the runtime must not create a second ticket with a new key.

It should look up the existing operation and use its authoritative result.

This illustrates why the same retry adapter shouldn't be applied indiscriminately to both `read_file` and `create_ticket`.

# Part 16 — Production architecture and trade-offs

```mermaid
flowchart TD
    Runtime["Agent Runtime<br/>(Run ID · context · effective configuration · budgets)"] --> Kernel["MCP Integration Kernel"]

    subgraph KernelComponents ["MCP Integration Kernel"]
        direction TB
        Kernel --> Reg["Registry & Versioning<br/>(Approved contracts)"]
        Kernel --> Policy["Policy Gate<br/>(Identity and authorization)"]
        Kernel --> Admission["Admission Control<br/>(Rate, concurrency, budgets)"]
        Kernel --> Resil["Resilience Layer<br/>(Retry, breaker, deadlines)"]
        Kernel --> Ledger["Operation Ledger<br/>(Idempotency and recovery)"]
        Kernel --> Telemetry["Telemetry<br/>(Logs, metrics, and traces)"]
    end

    Kernel --> MCM["MCP Client & Transport Manager<br/>(Protocol compatibility · connections · discovery · cache)"]

    subgraph Servers ["MCP Servers"]
        MCM --> S1["Repository<br/>(Read tools)"]
        MCM --> S2["Monitoring<br/>(Query tools)"]
        MCM --> S3["Ticketing<br/>(Persistent writes)"]
    end

```

Logical architecture. Durable storage, identity services and observability infrastructure can be shared across components.

## 16.1 Architecture decisions

| Decision           | Simpler approach          | More advanced approach                         |
| ------------------ | ------------------------- | ---------------------------------------------- |
| Client lifecycle   | One client per task       | Managed clients with isolation and renewal     |
| Retries            | Bounded read-only retries | Operation-specific policies and reconciliation |
| Circuit breakers   | Process-local             | Coordinated across service replicas            |
| Concurrency        | Local semaphore           | Distributed admission control                  |
| Capability catalog | Refresh each run          | Cached and version-pinned contracts            |
| Observability      | Structured logs           | Distributed tracing and metrics                |
| Durable writes     | Manual resolution         | Operation ledger and idempotent adapters       |
| Long-running tasks | Synchronous response      | Durable job or Tasks extension                 |
| Failure handling   | Fail entire run           | Partial results, isolation and safe recovery   |

These choices should follow workload requirements.

A small read-only research assistant may need only timeouts, bounded retries, and good logging.

A financial or production-operations agent requires much stronger guarantees.

## 16.2 A reliability scorecard

A production evaluation can track dimensions such as:

| Objective / Metric | Scope / Definition | Target |
| :--- | :--- | :--- |
| **Availability** | Successful service operations during the measurement window | $\ge 99.9\%$ |
| **Tool latency** | For a defined low-latency read-tool class | p95 $\le 2\text{s}$ |
| **Unauthorized execution** | Disallowed operations reaching external handlers | $0$ |
| **Duplicate business effects** | Duplicate committed effects for one logical operation | $0$ |
| **Unresolved outcomes** | Pending side effects requiring reconciliation | Tracked |

These are example engineering targets, not measured results or official MCP compliance thresholds.

Different tool classes should have different objectives.

A simple metadata query and a long-running repository analysis should not necessarily share the same latency target.

# Part 17 — Module knowledge consolidation

## Twelve principles to retain

1. Transport success is not business success. Verify outcomes at the appropriate authority.
2. MCP connections and agent runs have separate lifecycles. Reconnection should not silently restart business operations.
3. Tool errors and transport errors require different handling. Inspect `is_error` as well as exceptions.
4. Retries must be operation-specific. Read-only work and side-effecting operations have different safety requirements.
5. Deadlines must be bounded. Track both per-attempt time and remaining run time.
6. Circuit breakers and bulkheads protect shared resources. They reduce cascading failures and overload amplification.
7. Rate limiting is not concurrency control. Both may be required.
8. Tool catalogs are versioned capabilities. Refreshing discovery must not silently expand a running agent's authority.
9. Caching requires freshness and authorization awareness. Metadata caches are not durable execution stores.
10. Observability needs correlation across layers. Preserve run, operation, protocol, and trace identities.
11. Unknown external outcomes require reconciliation. A timeout does not prove an operation failed.
12. A durable agent runtime owns recovery. MCP supports communication and integration, not automatic business-level exactly-once effects.

## Official reference materials

- [MCP specification — 2026-07-28](https://modelcontextprotocol.io/specification/2026-07-28)
- [Streamable HTTP transport and cancellation](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http)
- [MCP Python SDK v2 — Client](https://py.sdk.modelcontextprotocol.io/client/)
- [MCP Python SDK — Connection and transport configuration](https://py.sdk.modelcontextprotocol.io/client/transports/)
- [MCP Python SDK — Caching hints and client cache](https://py.sdk.modelcontextprotocol.io/client/caching/)
- [MCP Python SDK — OpenTelemetry](https://py.sdk.modelcontextprotocol.io/run/opentelemetry/)
- [MCP Python SDK — Troubleshooting](https://py.sdk.modelcontextprotocol.io/troubleshooting/)