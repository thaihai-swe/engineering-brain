---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 3 · MODULE 2

# MCP Architecture, Lifecycle & Transport

Deep Dive · Protocol Design · Python · Claude Integration

In Module 1, we built a secure tool registry and learned to distinguish Claude's model-facing tool contract from actual tool execution.

Now we'll examine the protocol that allows tools and context to be provided by independent services: the Model Context Protocol (MCP).

The central architecture question is:

How can an AI application discover and use external capabilities without implementing a unique integration protocol for every tool provider?

MCP addresses this by standardizing communication between an AI application and services that expose tools, resources, and prompts.

> [!IMPORTANT]
> **Core Principle:** MCP standardizes how capabilities are discovered and invoked. The AI application remains responsible for agent orchestration, security decisions, context management, and business-level correctness.

## An important MCP change in 2026

MCP has undergone a significant protocol evolution that changes how we should teach its lifecycle.

Two protocol generations

| Older revision                                | Current revision                                    |
| --------------------------------------------- | --------------------------------------------------- |
| 2025-11-25                                    | 2026-07-28                                          |
| Connection initialization handshake           | Stateless, self-contained requests                  |
| Capability negotiation at initialization      | Capabilities declared per request                   |
| `initialize` then `notifications/initialized` | `server/discover` and per-request protocol metadata |
| Transport-level session support               | No protocol-level session requirement               |

The July 2026 specification is the current published revision. Older handshake-based clients and servers remain relevant because compatibility support and existing deployments still use them. 

This distinction is important. Many MCP tutorials still teach initialization as a mandatory first step. That is accurate for the older handshake-era protocol, but not for the current revision.

We'll understand both generations, then use the current Python SDK to implement the integration.

## What we'll cover

1. Host, client, and server responsibilities.
2. JSON-RPC requests, responses, and notifications.
3. The older handshake lifecycle and modern stateless lifecycle.
4. Capability discovery and protocol-version compatibility.
5. Tools, resources, prompts, and server capability changes.
6. Local stdio and remote Streamable HTTP.
7. Authentication, authorization, and transport security.
8. Python MCP servers and clients.
9. Connecting MCP capabilities to Claude.
10. Reliability, session ownership, and architecture trade-offs.

# Part 1 — MCP as an architectural boundary

## 1.1 The integration problem

Imagine an AI assistant that needs access to four systems:

- A document repository.
- A relational database.
- A source-code repository.
- A ticket-management system.

Without a shared integration protocol, the application might need four separate client libraries and four distinct tool schemas, each with its own discovery and error-handling rules.

```mermaid
flowchart TD
    subgraph Direct ["Direct Integrations (Custom Adapters)"]
        direction TB
        App1["Agent Application"]
        App1 --> D1["Document API"]
        App1 --> D2["Database Client"]
        App1 --> D3["Git API"]
        App1 --> D4["Ticket API"]
    end

```

Each integration may require its own discovery, invocation, authentication, and error-handling adapter.

MCP creates a common protocol surface.

```mermaid
flowchart TD
    subgraph MCP ["MCP-Based Integrations (Standardized Protocol)"]
        direction TB
        Host["Agent Application / MCP Host\n(Model integration · policy · orchestration)"]
        Client["MCP Client Layer"]
        Host --> Client
        Client --> S1["Document MCP Server"]
        Client --> S2["Database MCP Server"]
        Client --> S3["Repository MCP Server"]
        Client --> S4["Ticket MCP Server"]
    end

```

Now each server exposes capabilities through a common protocol.

However, MCP does not eliminate every domain-specific integration concern. Your runtime still needs tool-level policy, credential management, and service-specific error handling.

## 1.2 Why MCP is not an agent framework

MCP does not decide:

- Whether an agent should call a tool.
- How many model iterations are permitted.
- Whether a model-generated plan is valid.
- Whether a user is authorized to modify a resource.
- How agent runs are checkpointed.
- Whether a business task is complete.

Those belong to the agent host and runtime.

MCP focuses on exposing and invoking capabilities through standardized communication.

# Part 2 — Hosts, clients, and servers

## 2.1 The three participants

MCP defines three fundamental roles.

| Participant | Owns                                                                    | Does not own                          |
| ----------- | ----------------------------------------------------------------------- | ------------------------------------- |
| Host        | User experience, model integration, orchestration, security decisions   | Every external service implementation |
| Client      | MCP protocol communication with a particular server                     | Overall agent decision-making         |
| Server      | Tool implementations, resource access, prompts, server-side enforcement | The host's agent execution lifecycle  |

A host may manage multiple MCP clients. Each client connects to a particular server.

The server generally does not talk to Claude directly. It exposes capabilities to the host, which decides how to use them. 

## 2.2 Concrete example: architecture review agent

Suppose the user asks:

> Analyze the database configuration and identify potential connection-pool risks.

The host may connect to:

- A repository MCP server exposing `read_file`.
- A database MCP server exposing `get_connection_limits`.
- A monitoring MCP server exposing `query_metrics`.

The host constructs model-facing tool definitions from the discovered capabilities.

Claude may request `read_file`.

The host checks the user's permissions and invokes the corresponding MCP client, which sends `tools/call` to the repository server.

The server returns the file content.

The host converts that response into a Claude-compatible `tool_result`.

The next model call incorporates the result.

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Host as Agent Host
    participant Claude as Claude
    participant Client as MCP Client
    participant Server as Repository MCP Server

    User->>Host: Investigate connection pooling
    Host->>Client: Discover available tools
    Client->>Server: tools/list
    Server-->>Client: Tool definitions
    Client-->>Host: Available capabilities
    Host->>Claude: Messages API with approved tool definitions
    Claude-->>Host: tool_use(read_file)
    Note over Host: Validate and authorize
    Host->>Client: Invoke approved tool
    Client->>Server: tools/call(read_file)
    Server-->>Client: File content
    Client-->>Host: MCP tool result
    Host->>Claude: tool_result
    Claude-->>Host: Findings
    Host-->>User: Verified result

```

Notice that this contains two distinct exchanges:

Claude Messages API exchange: Model-generated `tool_use` and application-supplied `tool_result`.

MCP exchange: JSON-RPC `tools/list` and `tools/call`.

The host bridges them.

# Part 3 — JSON-RPC from first principles

MCP uses JSON-RPC 2.0 to represent protocol messages.

JSON-RPC is a standardized way to express remote method calls as JSON objects.

It defines requests, responses, notifications, and errors.

## 3.1 Request

A request has a method name and an ID.

```json
{
  "jsonrpc": "2.0",
  "id": 41,
  "method": "tools/call",
  "params": {
    "name": "read_document",
    "arguments": {
      "document_id": "db-config"
    }
  }
}

```

Here:

- `jsonrpc` specifies the protocol envelope.
- `id` identifies the request.
- `method` identifies the operation.
- `params` contains its parameters.

This example shows the core JSON-RPC shape. The current MCP revision additionally requires protocol metadata, which we'll discuss shortly.

## 3.2 Response

A successful response uses the same ID.

```json
{
  "jsonrpc": "2.0",
  "id": 41,
  "result": {
    "resultType": "complete",
    "content": [
      {
        "type": "text",
        "text": "Connection pool maximum: 20."
      }
    ]
  }
}

```

The ID correlates the response to the originating request.

It is not the same as Claude's `tool_use.id`, nor is it an idempotency key for an external business operation.

## 3.3 Notification

A JSON-RPC notification has a method but no request ID and expects no ordinary correlated response.

For example, a tool catalog change may be communicated using:

```json
{
  "jsonrpc": "2.0",
  "method": "notifications/tools/list_changed"
}

```

The client must have an appropriate notification mechanism in use to receive such changes.

## 3.4 Protocol errors versus tool errors

This is an important distinction.

A JSON-RPC error indicates that the protocol request itself failed—for example, an unknown method, invalid request structure, or unsupported protocol version.

A tool execution error can be represented as a successful JSON-RPC response whose result contains `isError: true`.

For example:

```json
{
  "jsonrpc": "2.0",
  "id": 41,
  "result": {
    "resultType": "complete",
    "content": [
      {
        "type": "text",
        "text": "Document not found"
      }
    ],
    "isError": true
  }
}

```

The tool was invoked through the protocol, but the requested domain operation could not be completed.

Keeping these error types distinct makes retries and observability substantially clearer. 

# Part 4 — MCP lifecycle: the older handshake model

Let's first understand the lifecycle that many existing MCP tutorials describe.

Under protocol revision `2025-11-25`, MCP connections use an initialization handshake.

## 4.1 Three lifecycle phases

```mermaid
flowchart LR
    P1["1. Initialization<br/>Agree on version, capabilities,<br/>and implementation identity"] --> P2["2. Operation<br/>List tools, call tools,<br/>read resources, fetch prompts"] --> P3["3. Shutdown<br/>Close communication<br/>and release resources"]

```

## 4.2 Legacy initialization sequence

```mermaid
sequenceDiagram
    autonumber
    participant Client as MCP Client
    participant Server as MCP Server

    Client->>Server: initialize(version, capabilities, clientInfo)
    Server-->>Client: version, capabilities, serverInfo
    Client->)Server: notifications/initialized
    Client->>Server: tools/list
    Server-->>Client: Available tools
    Client->>Server: tools/call
    Server-->>Client: Tool result

```

The client begins with `initialize`.

The server responds with a compatible protocol revision and its capabilities.

The client then sends `notifications/initialized`.

Only after initialization does normal operation begin. 

## 4.3 Example legacy initialization message

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "method": "initialize",
  "params": {
    "protocolVersion": "2025-11-25",
    "capabilities": {},
    "clientInfo": {
      "name": "architecture-agent",
      "version": "1.0.0"
    }
  }
}

```

A server might respond:

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "result": {
    "protocolVersion": "2025-11-25",
    "capabilities": {
      "tools": {
        "listChanged": true
      },
      "resources": {}
    },
    "serverInfo": {
      "name": "architecture-tools",
      "version": "1.0.0"
    }
  }
}

```

Then the client sends:

```json
{
  "jsonrpc": "2.0",
  "method": "notifications/initialized"
}

```

## 4.4 Why initialization existed

It established shared assumptions:

- Which protocol revision was selected.
- Which capabilities each side offered.
- Which optional interactions were supported.
- Which implementation was connected.

This is useful when a connection is long-lived and capabilities are negotiated once.

However, it also creates connection-level state that must be maintained or reconstructed across failures and infrastructure scaling.

That is one of the motivations for the newer stateless design.

# Part 5 — The current stateless lifecycle

The `2026-07-28` revision removes the mandatory initialization handshake.

Instead, requests carry the information needed for interpretation.

## 5.1 Modern lifecycle

```mermaid
sequenceDiagram
    autonumber
    participant Client as MCP Client
    participant Server as MCP Server

    Note over Client,Server: Discovery Phase
    Client->>Server: server/discover
    Server-->>Client: Supported versions and capabilities
    
    Note over Client,Server: Operation Phase (Stateless / Per-Request)
    Client->>Server: tools/list + version and client metadata
    Server-->>Client: Available tools
    Client->>Server: tools/call + version and client metadata
    Server-->>Client: Result or explicit protocol error
    Client->>Server: resources/read + version and client metadata
    Server-->>Client: Resource content

```

The important change is:

The server can interpret a request without relying on a previously negotiated connection-scoped session.

The client may use `server/discover` first to learn the server's supported versions and capabilities, but that discovery call is not mandatory before every other request.

If the server rejects a requested version, the protocol provides `UnsupportedProtocolVersionError`, including supported versions that a client can consider. 

## 5.2 Per-request metadata

Modern MCP requests declare metadata including:

- The MCP protocol revision.
- Client identity information.
- Client capabilities.

Conceptually:

```json
{
  "jsonrpc": "2.0",
  "id": 41,
  "method": "tools/call",
  "params": {
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28",
      "io.modelcontextprotocol/clientInfo": {
        "name": "architecture-agent",
        "version": "1.0.0"
      },
      "io.modelcontextprotocol/clientCapabilities": {}
    },
    "name": "read_document",
    "arguments": {
      "document_id": "db-config"
    }
  }
}

```

This illustrates the current request-metadata model. A compliant SDK should produce the exact required metadata and transport headers; applications should avoid hand-coding the complete wire envelope unless implementing a protocol client.

## 5.3 Why statelessness matters for servers

Imagine an MCP server deployed behind a load balancer.

Request 1 goes to server instance A.

Request 2 goes to server instance B.

Under a session-dependent design, instance B may need access to the session state established with instance A.

Under the modern design, protocol metadata accompanies each request, so the server can process the request without that shared protocol session.

This simplifies horizontal scaling.

But remember the lesson from Week 1, Module 5:

Stateless protocol communication does not imply stateless business operations.

A database query can remain stateful at the business level.

An export job may need a durable job ID.

A long-running task may require a server-minted handle.

Those are application or capability-level states, not implicit MCP connection sessions.

## 5.4 Backward compatibility

Modern MCP deployments cannot simply assume every server supports the current revision.

A robust client may need to handle both eras.

Modern server

Use the modern per-request protocol. Discover capabilities when needed.

Legacy server

Use `initialize` and `notifications/initialized` through a compatible client implementation.

Dual-era server

Supports both modes and selects behavior according to the incoming protocol.

The official Python SDK supports automatic detection and fallback. That means most application developers don't need to implement both negotiation paths manually. 

# Part 6 — Capability discovery

Version compatibility answers whether the client and server can communicate.

Capability discovery answers which kinds of operations the server supports.

## 6.1 Capability families

The main MCP server primitives are:

| Capability | Core methods                       | Purpose                            |
| ---------- | ---------------------------------- | ---------------------------------- |
| Tools      | `tools/list`, `tools/call`         | Discover and execute operations    |
| Resources  | `resources/list`, `resources/read` | Retrieve contextual data           |
| Prompts    | `prompts/list`, `prompts/get`      | Retrieve reusable prompt templates |

A server may support multiple categories.

The host should not assume a tool exists merely because the server connection succeeded.

## 6.2 Capability discovery versus tool discovery

These are different layers.

First, the client learns that a server supports `tools`.

Next, the client calls `tools/list` to discover individual tool definitions.

```mermaid
flowchart TD
    SC["Server Capabilities"] --> TS["Tools Supported"]
    TS --> TL["tools/list"]
    TL --> T1["read_document"]
    TL --> T2["list_documents"]
    TL --> T3["search_references"]
    TL --> T4["get_metadata"]

```

The discovered list may include schemas, descriptions, annotations, and output schemas.

The host can then determine which tools should be exposed to the model.

## 6.3 Tool lists can change

A server may add, remove, or revise available capabilities.

In the modern protocol, change notifications can be delivered through a `subscriptions/listen` stream for subscribed clients.

For example:

```json
{
  "jsonrpc": "2.0",
  "method": "notifications/tools/list_changed"
}

```

The client can refresh `tools/list` when such a notification is received.

The current specification also allows tool-list caching and recommends stable ordering to improve efficiency and prompt-cache reuse. 

This creates an architectural consideration: a running agent should not silently acquire a new capability simply because an MCP server changes its catalog.

A robust runtime can pin the effective tool catalog for a run, or require revalidation before exposing new tools.

## 6.4 Tool name collisions

Suppose two servers both expose:

```python
search

```

The names are unique within each server, but not necessarily across your entire host.

A host should use a stable internal identity such as:

```python
repository.search
documents.search

```

Internally, retain the actual server ID and original tool name.

For example:

```json
{
  "internal_tool_id": "repository.search",
  "server_id": "repository",
  "mcp_tool_name": "search"
}

```

The prefix is an application-level disambiguation mechanism, not necessarily the name sent to the MCP server.

This prevents one server's `search` implementation from accidentally replacing another's.

# Part 7 — Transport architecture

MCP defines the meaning of requests, but the transport determines how messages travel between processes.

The two standard transports are:

- Stdio.
- Streamable HTTP.

## 7.1 Stdio transport

Stdio uses the operating system's standard input and standard output streams.

The host launches a local subprocess.

It writes protocol messages to the subprocess's standard input and reads responses from standard output.

```mermaid
flowchart TD
    Host["MCP Host / Client"]
    Sub["Local MCP Subprocess"]
    Caps["Underlying Capabilities<br/>(Local files and permitted APIs)"]

    Host <-->|"stdin → requests · stdout → responses"| Sub
    Sub <--> Caps

```

In practice, both processes can exchange messages over the established streams; the arrows above illustrate the primary request/response directions.

### Important properties

Stdio is useful for desktop tools, local development environments, and processes that should not expose a network service.

It also has specific requirements:

- Protocol messages must be correctly framed.
- Application debug output must not corrupt stdout.
- Logging should go to stderr.
- The client controls the child process lifecycle.
- The subprocess environment should be restricted.

For the modern protocol, messages are newline-delimited UTF-8 JSON-RPC over these streams. 

## 7.2 Streamable HTTP

Streamable HTTP uses an HTTP endpoint, commonly `/mcp`.

The client sends JSON-RPC requests using HTTP POST.

The server may respond with a JSON response or an SSE stream scoped to that request.

```mermaid
flowchart TD
    Host["MCP Host / Client"]
    GW["API Gateway / Load Balancer"]
    S1["MCP Server A"]
    S2["MCP Server B"]

    Host <-->|"HTTPS POST · JSON or SSE response"| GW
    GW <--> S1
    GW <--> S2

```

The current specification requires the client to support JSON and request-scoped SSE responses. It also removes the legacy GET stream and protocol-level sessions from the modern Streamable HTTP transport. 

## 7.3 SSE is not MCP itself

SSE is a delivery mechanism.

MCP messages are JSON-RPC payloads.

This difference matters because an SSE stream can carry protocol notifications and the final response; the events themselves do not define the meaning of the tool operation.

It is similar to our Week 1 lesson about Claude streaming: transport events and model execution semantics must be interpreted separately.

## 7.4 Stdio versus HTTP comparison

| Dimension            | Stdio                                      | Streamable HTTP                     |
| -------------------- | ------------------------------------------ | ----------------------------------- |
| Deployment           | Local subprocess                           | Network service                     |
| Process ownership    | Usually host-launched                      | Independently deployed              |
| Network endpoint     | Not required                               | Required                            |
| Authentication model | Local process identity and environment     | Commonly OAuth/bearer credentials   |
| Horizontal scaling   | Process-oriented                           | Natural with stateless endpoints    |
| Failure handling     | Child process exit, broken pipe            | HTTP errors, network timeouts       |
| Suitable for         | IDEs, local agents, developer tools        | Shared organizational integrations  |
| Key security concern | Untrusted local code and filesystem access | Network exposure and token security |

Use stdio for local tools that genuinely benefit from running near the host.

Use Streamable HTTP when capabilities should be served remotely to multiple clients.

# Part 8 — Authentication and authorization

MCP transport security and business authorization are related but distinct.

## 8.1 Authentication

Authentication establishes who or what is making a request.

For remote HTTP-based MCP connections, the current MCP authorization specification describes an OAuth-based model in which:

- The MCP client acts as an OAuth client.
- The MCP server acts as a protected resource server.
- An authorization server issues appropriate access tokens.

For stdio, credentials are commonly supplied through the process environment instead of the HTTP authorization flow. 

## 8.2 Authorization

Authorization answers whether the authenticated identity may perform the particular requested operation.

For example, a successful connection to an invoice MCP server does not imply that every invoice is readable.

Two layers of authorization

Agent proposes `read_invoice("INV-100")`

Host tool policy

Is this run allowed to invoke this capability?

MCP server authorization

May this authenticated caller access INV-100?

Authorized data or denial

Both layers matter.

The host limits what its agent can attempt.

The server protects its own data and business capabilities.

## 8.3 Security requirements for Streamable HTTP

The current specification explicitly requires validation of the `Origin` header when present, including protection against DNS rebinding.

For locally hosted HTTP servers, the specification recommends binding to loopback rather than all interfaces.

Remote deployments also need authentication, TLS, token validation, authorization, and appropriate operational controls. 

Do not expose a local MCP development server publicly just to make it accessible to a remote AI client.

## 8.4 Token handling

Avoid embedding long-lived secrets in:

- Model prompts.
- Tool descriptions.
- Tool results.
- Source documents.
- Verbose logs.

Store credentials in an appropriate secret-management system.

For local subprocesses, pass only required environment variables.

For HTTP connections, validate token audience and scopes at the protected MCP server.

Also avoid treating a token as permission for every resource within the server.

# Part 9 — Building an MCP server in Python

We'll create a small architecture-document MCP server.

It will expose:

- A tool to list available documents.
- A tool to read one document.
- A resource that provides architecture standards.
- A reusable review prompt.

The tools are read-only so we can focus on MCP protocol behavior rather than durable side-effect recovery.

## 9.1 Python SDK requirements

The current official MCP Python SDK v2 requires Python 3.11 or newer. This is distinct from the MCP wire protocol, which can be implemented in other languages or through other compatible libraries.

For a project that must support Python 3.9, you would need to isolate the MCP implementation in a compatible service, select an appropriate older SDK release after reviewing its support constraints, or implement a separately maintained protocol adapter. Do not assume the current SDK v2 installs on Python 3.9. 

Install the current SDK with:

```bash
python -m pip install "mcp[cli]"

```

## 9.2 Create `server.py`

```python
from mcp.server import MCPServer

mcp = MCPServer("ArchitectureDocs")

DOCUMENTS = {
    "database": (
        "The application uses PostgreSQL. "
        "Connection pool maximum: 20."
    ),
    "deployment": (
        "Four application replicas are deployed."
    ),
    "reliability": (
        "Database connections must have bounded "
        "acquisition timeouts."
    ),
}

@mcp.tool()
def list_documents() -> list[str]:
    """List available architecture document identifiers."""
    return sorted(DOCUMENTS)

@mcp.tool()
def read_document(document_id: str) -> dict:
    """Read an existing architecture document by exact ID.
    Use when source evidence is needed for a finding.
    This operation does not modify documents.
    """
    if document_id not in DOCUMENTS:
        raise ValueError(f"Document not found: {document_id}")
    return {
        "document_id": document_id,
        "content": DOCUMENTS[document_id],
    }

```

This uses the SDK v2 `MCPServer` interface.

The decorators register tools, resources, and prompts. The SDK derives schemas from Python type hints and tool descriptions from function metadata. 

## 9.3 What does registration create?

The server exposes capabilities corresponding to the registered operations.

For example, its tools can be discovered by `tools/list`.

The model-facing tool schema for `read_document` will include the `document_id` parameter and its string type.

The resource can be accessed through its URI.

The prompt can be retrieved by name.

You do not need to hand-write JSON-RPC request routing for these common operations.

## 9.4 Run the server

For local inspection:

```bash
mcp dev server.py

```

The development command opens the MCP Inspector, which lets you inspect tools, resources, prompts, and test requests.

For a local Streamable HTTP service:

```bash
mcp run server.py --transport streamable-http

```

The documented development setup exposes the server at a local endpoint such as:

```text
http://localhost:8000/mcp

```

The default local endpoint is for development. A production deployment must apply the network security and authentication requirements discussed earlier.

# Part 10 — Building an MCP client in Python

Now let's implement a client that connects to our server.

We'll show three connection methods:

1. In-process.
2. Stdio subprocess.
3. Streamable HTTP.

The main point is that the same logical client operations work across different transports.

## 10.1 In-process client

This is useful for learning and automated tests.

```python
import asyncio
from mcp import Client
from server import mcp

async def main():
    async with Client(mcp) as client:
        tools = await client.list_tools()
        print("Available tools:")
        for tool in tools.tools:
            print("-", tool.name)
        result = await client.call_tool(
            "read_document",
            {"document_id": "database"},
        )
        print("Result:", result.structured_content)

if __name__ == "__main__":
    asyncio.run(main())

```

The client and server exist inside one process.

No subprocess or network endpoint is required.

But the call still passes through the SDK's MCP client/server abstraction, making this especially useful for integration tests. 

## 10.2 Stdio client

A stdio client launches the server as a subprocess.

```python
import asyncio
import sys
from mcp import Client, StdioServerParameters

async def main():
    server = StdioServerParameters(
        command=sys.executable,
        args=["server.py"],
    )
    async with Client(server) as client:
        print("Protocol:", client.protocol_version)
        listed = await client.list_tools()
        print([tool.name for tool in listed.tools])
        result = await client.call_tool(
            "read_document",
            {"document_id": "deployment"},
        )
        print(result.structured_content)

if __name__ == "__main__":
    asyncio.run(main())

```

This demonstrates the process-launch configuration.

When creating a runnable stdio entrypoint, make sure the server starts its stdio transport when executed as a script. Depending on the SDK deployment command, that may be handled by the MCP CLI rather than an explicit line in `server.py`.

A convenient alternative is to configure the subprocess to run the CLI entrypoint, such as:

```python
server = StdioServerParameters(
    command="mcp",
    args=["run", "server.py", "--transport", "stdio"],
)

```

Use whichever startup form is supported by the installed SDK and the project's executable environment.

The official client transport documentation confirms that `StdioServerParameters` tells the client how to launch a server subprocess and that the SDK manages subprocess cleanup. 

## 10.3 Streamable HTTP client

For a running HTTP MCP server:

```python
import asyncio
from mcp import Client

async def main():
    async with Client("http://localhost:8000/mcp") as client:
        print("Protocol:", client.protocol_version)
        tools = await client.list_tools()
        print([tool.name for tool in tools.tools])
        result = await client.call_tool(
            "read_document",
            {"document_id": "reliability"},
        )
        print(result.structured_content)

if __name__ == "__main__":
    asyncio.run(main())

```

This is close to the current SDK's documented HTTP client pattern.

The client manages transport setup and protocol compatibility. 

## 10.4 Protocol selection with the SDK

The current SDK lets the client select a mode.

| Client configuration                | Behavior                                                                       |
| ----------------------------------- | ------------------------------------------------------------------------------ |
| `Client(target)`                    | Automatically probes modern support and can fall back to legacy initialization |
| `Client(target, mode="legacy")`     | Uses the older initialization handshake                                        |
| `Client(target, mode="2026-07-28")` | Pins the modern revision without discovery                                     |
| Modern pin plus `prior_discover`    | Reuses previously obtained discovery metadata                                  |

For most new integrations, `Client(target)` is a good default.

Pin the protocol version only when you have a deliberate interoperability requirement and understand the implications for discovery metadata. 

# Part 11 — Connecting MCP to Claude

Now we'll combine both protocols into one application.

The host performs these steps:

1. Connect to an MCP server.
2. Discover its tools.
3. Build Claude tool definitions.
4. Send the user's request to Claude.
5. Receive Claude's `tool_use` request.
6. Validate and authorize the requested operation.
7. Call the MCP server.
8. Convert the result into `tool_result`.
9. Continue Claude.

This is application-managed MCP integration.

## 11.1 Protocol bridge design

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Host as Agent Host
    participant Claude as Claude API
    participant Client as MCP Client
    participant Server as MCP Server

    Host->>Client: Open MCP connection
    Client->>Server: server/discover or initialize
    Server-->>Client: Capability information
    Client->>Server: tools/list
    Server-->>Client: Tool descriptions and schemas
    Client-->>Host: Tool descriptions and schemas
    
    User->>Host: Analyze DB configuration
    Note over Host: Adapt and filter permitted tools
    Host->>Claude: Messages API with permitted tools
    Claude-->>Host: tool_use(read_document)
    Note over Host: Policy gate
    Host->>Client: call_tool(read_document)
    Client->>Server: tools/call
    Server-->>Client: Structured result
    Client-->>Host: MCP result
    Host->>Claude: tool_result
    Claude-->>Host: Final answer
    Host-->>User: Validated answer

```

This is where your tool contract and lifecycle architecture come together.

## 11.2 Model-facing adapter

The MCP tool schema field is `inputSchema`.

Claude's custom tool definition uses `input_schema`.

A minimal conversion can look like:

```python
def to_claude_tool(mcp_tool) -> dict:
    """Map an MCP tool definition to Claude's Messages API tool format."""
    return {
        "name": mcp_tool.name,
        "description": mcp_tool.description or "",
        "input_schema": mcp_tool.inputSchema,
    }

```

For one trusted server whose tool names don't collide, this is a useful starting point.

For multiple servers, introduce a namespaced internal ID and a map back to the original server and tool names.

Also validate the discovered schema against what the selected model API supports before passing it through.

## 11.3 The execution bridge

The following is an illustrative read-only loop using the earlier server.

```python
import asyncio
import json
import os
import anthropic
from mcp import Client

def to_claude_tool(mcp_tool) -> dict:
    """Map an MCP tool definition to Claude's Messages API tool format."""
    return {
        "name": mcp_tool.name,
        "description": mcp_tool.description or "",
        "input_schema": mcp_tool.inputSchema,
    }

async def run_with_mcp(question: str) -> str:
    """Execute a query against Claude with access to MCP-backed tools."""
    claude = anthropic.AsyncAnthropic()
    async with Client("http://localhost:8000/mcp") as mcp_client:
        discovery = await mcp_client.list_tools()
        permitted_names = {
            "list_documents",
            "read_document",
        }
        permitted = {
            tool.name: tool
            for tool in discovery.tools
            if tool.name in permitted_names
        }
        claude_tools = [
            to_claude_tool(tool)
            for tool in permitted.values()
        ]
        messages = [
            {"role": "user", "content": question}
        ]

        # Initial turn: send user prompt and tools to Claude
        response = await claude.messages.create(
            model="claude-3-7-sonnet-20250219",
            max_tokens=1024,
            tools=claude_tools,
            messages=messages,
        )

        # Agent execution step: handle tool calls if model requested one
        while response.stop_reason == "tool_use":
            tool_use_blocks = [b for b in response.content if b.type == "tool_use"]
            messages.append({"role": "assistant", "content": response.content})

            tool_results = []
            for tool_call in tool_use_blocks:
                # Security policy gate: check authorization
                if tool_call.name not in permitted:
                    tool_results.append({
                        "type": "tool_result",
                        "tool_use_id": tool_call.id,
                        "content": f"Error: Tool '{tool_call.name}' is not permitted.",
                        "is_error": True,
                    })
                    continue

                try:
                    # Invoke MCP tool via client
                    result = await mcp_client.call_tool(
                        tool_call.name,
                        tool_call.input,
                    )
                    content = (
                        result.structured_content
                        if hasattr(result, "structured_content") and result.structured_content
                        else str(result.content)
                    )
                    tool_results.append({
                        "type": "tool_result",
                        "tool_use_id": tool_call.id,
                        "content": json.dumps(content) if isinstance(content, (dict, list)) else str(content),
                    })
                except Exception as err:
                    tool_results.append({
                        "type": "tool_result",
                        "tool_use_id": tool_call.id,
                        "content": f"MCP execution error: {str(err)}",
                        "is_error": True,
                    })

            messages.append({"role": "user", "content": tool_results})

            # Continue conversation with tool results
            response = await claude.messages.create(
                model="claude-3-7-sonnet-20250219",
                max_tokens=1024,
                tools=claude_tools,
                messages=messages,
            )

        # Extract final textual answer
        text_blocks = [b.text for b in response.content if hasattr(b, "text")]
        return "\n".join(text_blocks)

```

## 11.4 What this example demonstrates

The host controls the Claude model call and the MCP client.

The MCP server supplies tool definitions and executes the selected capability.

Claude does not directly invoke the HTTP endpoint.

The tool result passes through the host before being returned to the model.

The host remains the central trust and orchestration boundary.

## 11.5 What it does not guarantee

This example is not yet a production-safe MCP agent.

It assumes a local trusted server and uses a basic allowlist. It does not implement tenant-specific authorization, external credential policy, durable tool-operation tracking, approval gates, rate limiting, cancellation, protocol-level tool-list change handling, or comprehensive error classification.

It also exposes a model-generated `document_id` to the local MCP server after checking only the tool name. For private data, the host should authorize the resource and the server should independently enforce access.

For side-effecting tools, integrate the operation ledger and idempotency controls from Week 2, Module 6.

# Part 12 — MCP failures, reliability, and lifecycle ownership

MCP introduces a new integration boundary, but it does not replace the agent execution lifecycle we've studied.

## 12.1 Three separate lifecycles

| Lifecycle Layer | Sequence / Progression | Ownership & Boundary |
| :--- | :--- | :--- |
| **Agent run lifecycle** | `Created` → `Model invocation` → `Tool execution` → `Completed, failed, or suspended` | Owned by the agent runtime |
| **MCP communication lifecycle** | `Discover or initialize` → `Communicate` → `Close or reconnect` | Owned by the MCP client and transport |
| **Business operation lifecycle** | `Requested` → `Authorized` → `Submitted` → `Confirmed or uncertain` | Owned by the trusted execution and business systems |

These lifecycles can evolve independently.

For example, an MCP HTTP connection can fail after a remote server successfully creates a ticket.

Reconnecting the MCP client doesn't prove that the ticket creation failed.

The runtime needs the same idempotency and reconciliation controls we studied in Week 2.

## 12.2 Important MCP failure scenarios

| Failure                  | What it means                                         | Handling                                        |
| ------------------------ | ----------------------------------------------------- | ----------------------------------------------- |
| Unsupported version      | Client and server disagree on protocol revision       | Negotiate or report incompatibility             |
| Connection failure       | Transport unavailable                                 | Reconnect under bounded policy                  |
| Tool removed             | Previously discovered capability is no longer present | Refresh catalog and revalidate                  |
| Schema mismatch          | Tool contract differs from expectations               | Reject invalid invocation                       |
| Authentication expired   | Credentials no longer valid                           | Refresh through trusted authentication flow     |
| Authorization denied     | Caller lacks permission                               | Deny; don't bypass policy                       |
| Tool timeout             | Remote result not received                            | Classify possible side-effect uncertainty       |
| Oversized result         | Returned data exceeds context budget                  | Paginate, truncate safely, or store an artifact |
| Prompt injection         | Remote content contains malicious instructions        | Treat as untrusted data                         |
| Mid-run tool-list change | Effective capabilities change during execution        | Pin or revalidate run configuration             |

A key production decision is whether a run pins its effective tool schemas and permissions.

Without pinning, the same logical operation may resolve to a materially different tool definition after reconnection.

For reliable execution, preserve the effective capability configuration or verify compatibility before continuing.

## 12.3 MCP is not durable execution

Current MCP supports optional extensions for long-running tasks and related workflows, but those mechanisms should not be confused with your application's entire durable agent runtime.

Even if an MCP server provides a durable task handle, the agent host still needs to manage:

- Its own run identity.
- Parent session state.
- Model history.
- Tool authorization.
- Cost budgets.
- Recovery ownership.
- Final business acceptance.

MCP can participate in durable execution; it does not automatically supply all the surrounding guarantees.

# Part 13 — Architecture trade-offs

## 13.1 Direct tools versus MCP

| Concern                | Direct Python tools       | MCP server                            |
| ---------------------- | ------------------------- | ------------------------------------- |
| Initial implementation | Simpler                   | Additional protocol layer             |
| Reuse across hosts     | Requires adapters         | Standardized discovery and invocation |
| Local function access  | Direct                    | Through protocol abstraction          |
| Deployment             | In-process                | In-process, subprocess, or remote     |
| Network isolation      | Not needed for local call | Depends on transport                  |
| Version negotiation    | Application-specific      | MCP protocol mechanisms               |
| Authorization          | Application-defined       | Host and server enforcement           |
| Operational complexity | Lower                     | Higher, especially remote             |
| Portability            | Depends on your API       | Broader MCP ecosystem compatibility   |

MCP is valuable when a capability should be reusable across multiple hosts or independently deployed.

A direct Python function is often better for a tightly coupled internal operation that doesn't need protocol interoperability.

## 13.2 Application-managed MCP versus Anthropic's connector

Anthropic currently provides a beta MCP connector for the Messages API.

It can connect directly to supported remote MCP servers without requiring the application to run its own MCP client.

However, the connector currently exposes MCP tool calls rather than the complete resources/prompts feature set. It requires an accessible remote HTTP endpoint and is not a direct connector to a local stdio subprocess. 

Claude Platform Docs



| Dimension                             | Application-managed MCP       | Anthropic MCP connector              |
| ------------------------------------- | ----------------------------- | ------------------------------------ |
| Protocol client                       | Your application              | Anthropic                            |
| Local stdio support                   | Yes                           | Not directly                         |
| Direct control over per-call dispatch | High                          | Provider-mediated                    |
| Mandatory local tool-policy gate      | Can enforce before every call | Requires different control strategy  |
| Provider portability                  | Easier                        | Anthropic-specific                   |
| Integration effort                    | Higher                        | Lower for supported servers          |
| Full MCP primitives                   | Available through your client | Tool calls currently                 |
| Durable operation tracking            | Integrates with your runtime  | Needs separately designed boundaries |

For a custom, provider-independent agent runtime with a mandatory tool-policy gate, application-managed MCP is generally the clearer foundational architecture.

The provider connector can still be offered as an optional integration path when its controls, supported features, and data-handling requirements are acceptable.

# Part 14 — Putting the architecture together

```mermaid
flowchart TD
    Req["Authenticated User Request"] --> Host["Agent Host / Runtime"]
    
    subgraph HostComponents ["Agent Host / Runtime"]
        direction TB
        Host --> MA["Model Adapter<br/>(Claude Messages API)"]
        Host --> CM["Context Manager<br/>(Messages and token budgets)"]
        Host --> TC["Tool Catalog<br/>(Approved discovered capabilities)"]
        Host --> PG["Policy Gate<br/>(Authorization and approval)"]
        Host --> EL["Execution Ledger<br/>(Operations and recovery)"]
        Host --> MCM["MCP Client Manager<br/>(Transport and protocol)"]
    end

    MCM -->|"Stdio subprocess"| LocalS["Local MCP Server"]
    MCM -->|"Streamable HTTP"| RemoteS["Remote MCP Server"]
    
    LocalS --> Ext["Authorized External Data and Operations"]
    RemoteS --> Ext

```

## Integration with earlier learning

| Earlier module   | MCP architectural connection                                         |
| ---------------- | -------------------------------------------------------------------- |
| Week 1, Module 1 | Claude API provides model interaction                                |
| Week 1, Module 2 | Structured `tool_use` and `tool_result` messages                     |
| Week 1, Module 3 | Tool definitions and results consume context                         |
| Week 1, Module 4 | Stop reasons determine continuation                                  |
| Week 1, Module 5 | Application sessions are separate from protocol communication        |
| Week 1, Module 6 | Retrieved content is untrusted; permissions are enforced in code     |
| Week 2, Module 2 | The agent runtime controls the tool loop                             |
| Week 2, Module 3 | Result IDs and tool protocol invariants must be preserved            |
| Week 2, Module 5 | Different workers can have distinct MCP capability scopes            |
| Week 2, Module 6 | External tool effects need idempotency, recovery, and reconciliation |

This is the architecture-level reason MCP matters: it supplies a reusable integration boundary that works alongside, rather than replaces, the agent runtime.

# Module 2 — Knowledge consolidation

## Twelve principles to retain

1. MCP is an integration protocol, not an agent framework or model API.
2. The host owns orchestration. The MCP client communicates; the server exposes capabilities.
3. JSON-RPC provides message structure. Requests, responses, notifications, and errors have distinct semantics.
4. MCP has two protocol generations. Legacy versions initialize connections; the current revision supports stateless requests.
5. Capability discovery differs from tool discovery. Knowing a server supports tools is not the same as knowing which tools exist.
6. Tools, resources, and prompts are different primitives. Their control and use patterns differ.
7. Stdio and Streamable HTTP are transports. They carry MCP messages without changing tool semantics.
8. Authentication and authorization are separate. A valid connection does not grant unlimited resource access.
9. MCP and Claude tool use are distinct protocols. The host bridges them and preserves their respective IDs.
10. Tool catalogs can change. Stable run configuration and controlled refresh behavior protect consistency.
11. Transport failure is not business failure. Unknown side-effect outcomes require reconciliation.
12. The runtime retains execution ownership. MCP standardizes capability exchange while the host enforces policy, lifecycle, and completion.

## Official documentation

- [MCP current specification — 2026-07-28](https://modelcontextprotocol.io/specification/2026-07-28)
- [Modern protocol versioning and compatibility](https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning)
- [Legacy initialization lifecycle](https://modelcontextprotocol.io/specification/2025-11-25/basic/lifecycle)
- [Streamable HTTP transport](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http)
- [MCP authorization](https://modelcontextprotocol.io/specification/2026-07-28/basic/authorization)
- [Official MCP Python SDK v2](https://py.sdk.modelcontextprotocol.io/)
- [Anthropic MCP connector](https://platform.claude.com/docs/en/agents-and-tools/mcp-connector)