---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# MCP Tools, Resources & Prompts

## Part 1 — The three MCP primitives

The easiest way to understand MCP tools, resources, and prompts is to ask who initiates their use and what the capability represents.

| Primitive | Typical controller                | Primary purpose                    | Example                          |
| --------- | --------------------------------- | ---------------------------------- | -------------------------------- |
| Tool      | Model, through host orchestration | Perform an operation               | `search_documents(query)`        |
| Resource  | Host/application                  | Read identified contextual data    | `architecture://database/schema` |
| Prompt    | User through the host             | Obtain a reusable message template | `review_architecture(topic)`     |

These are conventional interaction models rather than absolute restrictions. For example, a host can let Claude recommend a resource to load, or invoke a tool from deterministic workflow code.

The key distinction is that the protocol describes different ways to expose capabilities; the host decides how those capabilities participate in an AI application. 

```mermaid
flowchart TD
    Host["MCP Host / Client"] --> Server["MCP Server"]
    Server --> T["Tools<br/>(Executable operations)"]
    Server --> R["Resources<br/>(URI-addressed data)"]
    Server --> P["Prompts<br/>(Reusable messages)"]

```

Consider one architecture-review application.

Its server might expose `search_documents` as a tool, `architecture://standards` as a resource, and `review_component` as a prompt.

Claude can request a search to gather additional evidence. The host can read the architecture standards into context. A user can select the review template to start a structured analysis.

These operations complement one another without needing to be the same primitive.

## Part 2 — MCP tools: discovery and invocation

## 2.1 What a tool contract contains

An MCP tool has a name, description, input schema, and optional additional metadata.

A useful example is:

```json
{
  "name": "get_document",
  "description": "Retrieve an authorized document by ID.",
  "inputSchema": {
    "type": "object",
    "properties": {
      "document_id": {
        "type": "string"
      }
    },
    "required": ["document_id"],
    "additionalProperties": false
  },
  "outputSchema": {
    "type": "object",
    "properties": {
      "document_id": {
        "type": "string"
      },
      "content": {
        "type": "string"
      }
    },
    "required": ["document_id", "content"]
  }
}

```

The input schema describes what the caller supplies. The output schema describes the shape of successful structured results.

Neither proves that the caller has authorization to read the requested document.

## 2.2 Discovery with `tools/list`

A client discovers tools using a JSON-RPC request.

The examples below focus on the method payloads. Under MCP revision `2026-07-28`, the required per-request `_meta` fields and applicable transport headers must also be supplied; an SDK normally handles those details. 

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "method": "tools/list",
  "params": {}
}

```

A simplified response might contain:

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "result": {
    "tools": [
      {
        "name": "get_document",
        "description": "Read a document by ID.",
        "inputSchema": {
          "type": "object",
          "properties": {
            "document_id": {
              "type": "string"
            }
          },
          "required": ["document_id"]
        }
      }
    ]
  }
}

```

The host can inspect the discovered schema before deciding whether the model should see the tool.

Discovery is not permission. A discovered tool must still satisfy the host's tool policy, and the server must independently protect its resources.

## 2.3 Invocation with `tools/call`

When the host decides to invoke the tool:

```json
{
  "jsonrpc": "2.0",
  "id": 2,
  "method": "tools/call",
  "params": {
    "name": "get_document",
    "arguments": {
      "document_id": "db-config"
    }
  }
}

```

The server validates and executes the operation, then returns a result.

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Host as MCP Host
    participant Claude as Claude
    participant Server as MCP Server

    User->>Host: User query
    Host->>Server: tools/list
    Server-->>Host: Tool schemas
    Note over Host: Filter allowed tools
    Host->>Claude: Messages + tool definitions
    Claude-->>Host: tool_use(get_document)
    Note over Host: Validate and authorize
    Host->>Server: tools/call(get_document)
    Server-->>Host: CallToolResult
    Host->>Claude: tool_result
    Claude-->>Host: Final answer or next tool request

```

Notice the two identifiers involved:

- Claude's `tool_use.id` matches the corresponding Claude `tool_result`.
- The MCP JSON-RPC request ID matches the MCP response.

These are separate correlation domains.

## Part 3 — MCP tool results and typed content

A tool result is more expressive than a single string.

The protocol supports content blocks and structured output.

## 3.1 Text content

A tool might return:

```json
{
  "content": [
    {
      "type": "text",
      "text": "Connection pool maximum: 20"
    }
  ],
  "isError": false
}

```

This is easy to present to Claude as an observation.

But treating all outputs as plain strings can discard important structure.

## 3.2 Structured content

A stronger result might be:

```json
{
  "content": [
    {
      "type": "text",
      "text": "{\"pool_limit\":20,\"replicas\":4}"
    }
  ],
  "structuredContent": {
    "pool_limit": 20,
    "replicas": 4
  },
  "isError": false
}

```

This separates a model-readable representation from machine-readable data.

Your runtime can validate `structuredContent` against the tool's output schema.

The model can receive the relevant facts as text or supported typed content.

The current MCP revision permits broader JSON values for structured content when the output schema supports them. For compatibility with older MCP revisions, object-shaped structured results remain the simplest choice. 

MCP PHP SDK+1



## 3.3 Other content types

MCP content is not limited to text. Depending on the capability and supported SDK, content can include images, audio, embedded resources, and resource links.

For example, a tool that generates an architecture diagram may return an image content block. A tool that locates a large report may return a resource link instead of embedding the entire report.

This introduces an important architectural choice:

Return large artifacts by reference when the host can retrieve them securely later.

That can prevent oversized model contexts and help retain provenance.

## 3.4 Tool errors versus protocol errors

There are two common failure levels.

| Failure type   | Example                 | Typical representation           |
| -------------- | ----------------------- | -------------------------------- |
| Protocol-level | Unknown JSON-RPC method | JSON-RPC `error`                 |
| Tool execution | Document not found      | Tool result with `isError: true` |

A tool execution failure can still be a valid MCP response.

The host can convert it to a Claude `tool_result` with `is_error: true`, allowing the model to select a different permissible action.

For authorization denials, the host should never let the model retry through a less-restricted route.

## 3.5 A modern result nuance: `input_required`

Under the 2026-07-28 specification, a request may require additional client input before completion.

The protocol can return `resultType: "input_required"` with embedded input requests and continuation metadata.

For example, a tool may require an additional user confirmation.

A capable SDK may process those rounds through registered handlers and retry the original protocol operation. This is called Multi Round-Trip Requests (MRTR). 

That must not be confused with an agent's `tool_use` loop.

The nested interaction can be:

```text
Claude tool request
   → MCP tools/call
       → MCP input_required
       → User input / approval handler
       → MCP continuation
       → Final MCP result
   → Claude tool_result

```

The host remains responsible for ensuring any additional input or approval is collected and authorized correctly.

## Part 4 — MCP resources: application-controlled context

A resource is data addressed by a URI that the host can read and supply as context.

It might represent a file, database schema, policy document, API specification, or other identifiable information.

Unlike a tool, a resource is primarily about retrieving contextual data, not selecting and performing an action.

## 4.1 Discovery with `resources/list`

The host can discover concrete resources:

```json
{
  "jsonrpc": "2.0",
  "id": 3,
  "method": "resources/list",
  "params": {}
}

```

The server might respond:

```json
{
  "jsonrpc": "2.0",
  "id": 3,
  "result": {
    "resultType": "complete",
    "resources": [
      {
        "uri": "architecture://standards",
        "name": "architecture-standards",
        "description": "Approved architecture review standards",
        "mimeType": "text/plain"
      }
    ]
  }
}

```

Notice the URI.

The host reads a resource by its URI, not by calling the Python function that implements it.

## 4.2 Reading with `resources/read`

```json
{
  "jsonrpc": "2.0",
  "id": 4,
  "method": "resources/read",
  "params": {
    "uri": "architecture://standards"
  }
}

```

A simplified response is:

```json
{
  "jsonrpc": "2.0",
  "id": 4,
  "result": {
    "resultType": "complete",
    "contents": [
      {
        "uri": "architecture://standards",
        "mimeType": "text/plain",
        "text": "All services must define bounded timeouts."
      }
    ]
  }
}

```

A single read can return multiple content objects. Resources may contain text or binary content, with metadata that lets the client understand how to handle it. 

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Host as MCP Host
    participant Server as MCP Server
    participant Claude as Claude

    User->>Host: Review application reliability
    Host->>Server: resources/list
    Server-->>Host: architecture://standards
    Host->>Server: resources/read(architecture://standards)
    Server-->>Host: Standards document
    Note over Host: Check access, relevance and size
    Host->>Claude: User request + standards context
    Claude-->>Host: Architecture review

```

The host decides when to read the standards and whether the content is relevant.

This is the key distinction from a model-selected tool call.

## 4.3 Resource contents and model context are different

Reading a resource does not automatically insert it into Claude's context.

The host still needs to decide:

- Should this resource be included?
- Which portion is relevant?
- Is the user authorized?
- Is the data current?
- Does it fit the token budget?
- Is its content trusted or untrusted?
- Does the selected model support the content type?

This directly connects to Week 1's context-engineering and trust-boundary lessons.

An MCP resource is a source of potential context, not automatic model memory.

## Part 5 — Resource URI templates

What if you have 100,000 documents?

Publishing one resource definition for every document is generally unnecessary.

MCP supports parameterized resource URI templates.

## 5.1 Concrete resources versus templates

A concrete resource has a fixed URI:

```text
architecture://standards

```

A template describes a family of URIs:

```text
architecture://documents/{document_id}

```

For example:

```text
architecture://documents/db-config
architecture://documents/deployment
architecture://documents/reliability

```

Each identifies a possible resource.

The SDK identifies a template by the `{document_id}` placeholder and can dispatch a matching URI to a handler with that parameter.

## 5.2 Discovery method

Concrete resources are listed with:

```python
resources/list

```

Templates are listed separately with:

```python
resources/templates/list

```

An illustrative template result:

```json
{
  "uriTemplate": "architecture://documents/{document_id}",
  "name": "architecture-document",
  "description": "Retrieve an architecture document by ID",
  "mimeType": "text/plain"
}

```

The client fills in the identifier, then reads the resulting URI using `resources/read`. The official Python SDK documents this separation between fixed resources and resource templates. 

## 5.3 Why use templates?

Templates help keep the exposed catalog compact.

Instead of advertising thousands of individual documents, a server can advertise a predictable addressing scheme.

However, the template is not an authorization grant.

A URI such as:

```text
architecture://documents/confidential-payroll

```

must still be checked against the caller's permissions.

The server should also validate the extracted parameter and reject malformed identifiers.

## 5.4 URI safety

Resource templates deserve special attention when backed by files.

Suppose the template resolves a parameter into a filesystem path.

A naive implementation might:

```python
path = root_directory / document_id

```

If `document_id` contains traversal sequences, the handler could access files outside the intended directory.

A safer approach uses exact allowlists or validated, root-confined path resolution.

For our architecture-document examples, mapping resource IDs to an explicit registry is simpler and safer than accepting arbitrary paths.

The SDK provides URI-template parsing and path-safety guidance, but server-specific resource authorization remains the application's responsibility. 

## Part 6 — MCP prompts: reusable interaction templates

Prompts are the third major server primitive.

Their primary purpose is to provide reusable message templates that a person or host can select.

## 6.1 A prompt is not a tool

Imagine a user selecting:

> Review architecture component

The UI may ask for:

```python
Component: Database
Focus: Reliability

```

The MCP server returns a prepared message.

That message is then used by the host to construct the model conversation.

The prompt itself has not performed an architecture review.

It has only generated the initial message content.

## 6.2 Discovery with `prompts/list`

```json
{
  "jsonrpc": "2.0",
  "id": 5,
  "method": "prompts/list",
  "params": {}
}

```

A response might contain:

```json
{
  "jsonrpc": "2.0",
  "id": 5,
  "result": {
    "resultType": "complete",
    "prompts": [
      {
        "name": "review_component",
        "description": "Prepare an architecture review request",
        "arguments": [
          {
            "name": "component",
            "required": true
          },
          {
            "name": "focus",
            "required": false
          }
        ]
      }
    ]
  }
}

```

Unlike tool input schemas, ordinary MCP prompt arguments are a flat collection of named string parameters rather than a full JSON Schema object. 

## 6.3 Render with `prompts/get`

```json
{
  "jsonrpc": "2.0",
  "id": 6,
  "method": "prompts/get",
  "params": {
    "name": "review_component",
    "arguments": {
      "component": "Database",
      "focus": "Reliability"
    }
  }
}

```

The server returns messages suitable for the host to use.

For example:

```json
{
  "resultType": "complete",
  "messages": [
    {
      "role": "user",
      "content": {
        "type": "text",
        "text": "Review the Database component for reliability risks."
      }
    }
  ]
}

```

A prompt can also return multiple messages or include richer content such as an embedded resource, subject to the server and host's supported functionality.

## 6.4 The prompt sequence

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Host as MCP Host
    participant Server as MCP Server
    participant Claude as Claude

    Host->>Server: prompts/list
    Server-->>Host: Available templates
    Host->>User: Show templates
    User->>Host: Select review_component
    Host->>Server: prompts/get(arguments)
    Server-->>Host: Rendered messages
    Note over Host: Inspect and apply context policy
    Host->>Claude: Rendered request + context
    Claude-->>Host: Analysis
    Host-->>User: Result

```

This illustrates why MCP prompts are typically described as user-controlled.

The user selects a workflow starter or template.

The model then processes the resulting request.

## 6.5 Prompt trust and priority

An MCP prompt returned by an external server should not automatically become the application's highest-priority instruction.

A prompt template may be useful and legitimate, but it is still content supplied by a separate component.

The host must decide how to incorporate it within the model's instruction hierarchy.

In particular, do not let an untrusted remote prompt overwrite application authorization policy or reveal secrets.

## Part 7 — Building a richer Python MCP server

We'll implement all three primitives in one server.

The example will use the current MCP Python SDK v2 interface and a small, fictional architecture-document catalog.

Environment note: Current SDK v2 requires Python 3.11 or newer. A Python 3.9-compatible application can use a separate MCP service running a supported Python version, with the main application communicating over the protocol. 

Install:

```bash
python -m pip install "mcp[cli]"

```

## 7.1 Server implementation

Create a file named `server.py`.

```python
from mcp.server import MCPServer

mcp = MCPServer("ArchitectureKnowledge")

DOCUMENTS = {
    "database": (
        "PostgreSQL connection pool maximum: 20. "
        "Connection acquisition timeout: 5 seconds."
    ),
    "deployment": (
        "Four application replicas are deployed."
    ),
    "reliability": (
        "All external operations require bounded "
        "timeouts and documented retry policies."
    ),
}

STANDARDS = (
    "Architecture Standards v1.0:\n"
    "1. All database calls must have bounded timeouts.\n"
    "2. Connection pool size must not exceed database max connections / replicas.\n"
    "3. Retries must use exponential backoff with full jitter."
)

# TOOL: model-directed discovery or retrieval
@mcp.tool()
def list_documents() -> list[str]:
    """List architecture document identifiers.
    Read-only. Useful when the model needs to
    discover which documents are available.
    """
    return sorted(DOCUMENTS)

@mcp.tool()
def get_document(document_id: str) -> dict:
    """Get one architecture document by exact ID.
    Use this for agent-directed document retrieval.
    """
    if document_id not in DOCUMENTS:
        raise ValueError(f"Document not found: {document_id}")
    return {
        "document_id": document_id,
        "content": DOCUMENTS[document_id],
    }

# RESOURCE: application-controlled fixed context
@mcp.resource("architecture://standards")
def get_standards() -> str:
    """Return organization-wide architecture standards."""
    return STANDARDS

# RESOURCE TEMPLATE: application-controlled parametric context
@mcp.resource("architecture://documents/{document_id}")
def get_document_resource(document_id: str) -> str:
    """Return an architecture document by URI template."""
    if document_id not in DOCUMENTS:
        raise ValueError(f"Unknown document: {document_id}")
    return DOCUMENTS[document_id]

# PROMPT: reusable review workflow
@mcp.prompt()
def review_component(component: str, focus: str = "reliability") -> str:
    """Generate a structured architecture review prompt for a specific component."""
    return (
        f"Review the architecture of '{component}' with a specific focus on '{focus}'.\n"
        f"Verify adherence to system standards and identify potential operational bottlenecks."
    )

```

Notice how much the SDK generates automatically.

- `@mcp.tool()` registers callable operations and derives their parameter schemas.
- `@mcp.resource()` registers fixed resources or URI templates.
- `@mcp.prompt()` registers reusable prompts and their string arguments.

The functions define domain behavior. The SDK handles the corresponding MCP protocol methods. 

MCP Python SDK+2



## 7.2 What the server exposes

| Registration                             | MCP discovery method       | Invocation method                  |
| ---------------------------------------- | -------------------------- | ---------------------------------- |
| `list_documents`                         | `tools/list`               | `tools/call`                       |
| `get_document`                           | `tools/list`               | `tools/call`                       |
| `architecture://standards`               | `resources/list`           | `resources/read`                   |
| `architecture://documents/{document_id}` | `resources/templates/list` | `resources/read` with expanded URI |
| `review_component`                       | `prompts/list`             | `prompts/get`                      |

This is the same server, but clients have three distinct ways of interacting with its capabilities.

## 7.3 Testing without a network server

The current SDK supports an in-process MCP client, which is especially convenient for automated testing.

Create `client.py`.

```text
import asynciofrom mcp import Clientfrom mcp.types import TextResourceContentsfrom server import mcpasync def main():    async with Client(mcp) as client:        # 1. Discover tools.        tool_result = await client.list_tools()        print("TOOLS")        for tool in tool_result.tools:            print("-", tool.name)        # 2. Call a tool.        result = await client.call_tool(            "get_document",            {"document_id": "database"},        )        if result.is_error:            raise RuntimeError("Tool execution failed")        print("\nSTRUCTURED TOOL RESULT")        print(result.structured_content)        # 3. Discover fixed resources.        resources = await client.list_resources()        print("\nRESOURCES")        for resource in resources.resources:            print("-", resource.uri)

```

Run:

```bash
python client.py

```

This example performs the full discovery and invocation sequence in memory.

It doesn't require launching an HTTP server or managing subprocesses.

The SDK documents `Client(mcp)` as an in-process test path, with the same core methods available as a remote connection. 

## 7.4 What this test proves

If successful, it verifies that:

- The server registers its capabilities.
- The client can discover the tools.
- A tool can return structured content.
- Concrete resources can be listed.
- URI templates can be discovered.
- A templated resource can be read.
- Prompts can be listed and rendered.

It does not prove that the server is production-secure or authorized for every user.

We have deliberately omitted authentication and tenant-specific data to focus on the protocol.

## Part 8 — Pagination: handling large capability catalogs

What if a server exposes thousands of resources?

A single `resources/list` response may be unnecessarily large.

MCP supports cursor-based pagination for discovery methods.

## 8.1 Pagination fundamentals

A paginated response might contain:

```json
{
  "resultType": "complete",
  "resources": [
    {
      "uri": "architecture://documents/001",
      "name": "document-001"
    }
  ],
  "nextCursor": "cursor-next-page"
}

```

The client uses that cursor on its next request:

```json
{
  "jsonrpc": "2.0",
  "id": 8,
  "method": "resources/list",
  "params": {
    "cursor": "cursor-next-page"
  }
}

```

The cursor is opaque.

A client should not assume that it represents a page number or an offset that can be modified.

## 8.2 Which lists can be paginated?

MCP supports pagination for relevant list operations, including:

- `tools/list`
- `resources/list`
- `resources/templates/list`
- `prompts/list`

The current Python SDK exposes `cursor=` on the corresponding client methods.

Most small `MCPServer` applications return their registered capabilities in one page, but the protocol supports pagination for larger catalogs. 

## 8.3 Python pagination example

```python
async def collect_all_resources(client):
    """Exhaustively paginate through all resources using cursor-based pagination."""
    all_resources = []
    cursor = None
    seen_cursors = set()
    while True:
        result = await client.list_resources(cursor=cursor)
        all_resources.extend(result.resources)
        next_cursor = result.next_cursor
        if next_cursor is None:
            break
        if next_cursor in seen_cursors:
            raise RuntimeError(
                "Repeated pagination cursor detected; aborting to prevent infinite loop"
            )
        seen_cursors.add(next_cursor)
        cursor = next_cursor
    return all_resources

```

The `seen_cursors` safeguard prevents accidental infinite pagination if a buggy server repeats a cursor.

For production, also enforce a maximum page count, total result count, and a request deadline.

## 8.4 Pagination is not context selection

Discovering every resource does not mean you should load every resource into Claude's context.

Those are different concerns.

A host might paginate through metadata to locate relevant resources, then read only selected ones.

That is an application context-engineering decision.

If the user's request concerns one document, there is usually no reason to read the contents of 10,000 unrelated documents.

## Part 9 — Subscriptions and change notifications

MCP capabilities and resources can change while the host is running.

For example, a document might be updated, a prompt may be added, or a tool may become unavailable.

The protocol provides change notifications.

## 9.1 List changes versus content changes

These are distinct.

Tool list changed: The set of available tools or their definitions may have changed.

Resource list changed: Resources were added or removed.

Resource content updated: A specific resource's contents changed.

Prompt list changed: The available prompt templates changed.

The host may need to refresh cached metadata or reload context.

## 9.2 Current subscription architecture

Under the `2026-07-28` revision, notification delivery uses `subscriptions/listen`.

The older resource-specific `resources/subscribe` flow remains relevant for legacy clients, but the modern subscription mechanism consolidates notifications into a stream.

```mermaid
sequenceDiagram
    autonumber
    participant Client as MCP Client
    participant Server as MCP Server

    Client->>Server: subscriptions/listen(filters)
    Server-->>Client: Subscription acknowledged
    Server->)Client: notifications/resources/updated
    Client->>Server: resources/read(updated URI)
    Server-->>Client: Current resource content
    Server->)Client: notifications/tools/list_changed
    Client->>Server: tools/list
    Server-->>Client: Refreshed tool catalog

```

The initial acknowledgement identifies which requested notification filters the server accepted.

The subscription stream then delivers matching notifications. 

MCP Go SDK+1



## 9.3 Python SDK server notification

The Python SDK provides a context helper for notifying modern subscribers about prompt-list changes.

For example, inside a suitable server request handler:

```python
await ctx.notify_prompts_changed()

```

The SDK also documents the legacy notification helper:

```python
await ctx.session.send_prompt_list_changed()

```

The two methods address different protocol generations. 

Server implementations should emit notifications only when a meaningful change occurs.

## 9.4 Notification delivery does not imply consistency

Suppose a resource changes.

A notification tells the host that previously loaded information may be stale.

But the notification itself doesn't provide a transactional snapshot of the entire server state.

The host must decide whether to reread the resource.

For long-running agents, a useful policy is:

- Pin critical evidence or record source versions.
- Track when information was retrieved.
- Refresh only when needed.
- Revalidate high-impact decisions against current authoritative data.

This prevents a running agent from silently shifting to a different set of tool definitions or policies halfway through an operation.

## Part 10 — Caching and freshness

The current MCP specification introduces caching metadata for list results and resource reads, including `ttlMs` and `cacheScope`.

For example:

```json
{
  "resultType": "complete",
  "resources": [
    {
      "uri": "architecture://standards",
      "name": "standards"
    }
  ],
  "ttlMs": 300000,
  "cacheScope": "private"
}

```

The host can use these hints to decide how long to reuse the response.

| Metadata     | Meaning                                        |
| ------------ | ---------------------------------------------- |
| `ttlMs`      | Suggested freshness lifetime in milliseconds   |
| `cacheScope` | Indicates appropriate cache sharing scope      |
| `nextCursor` | Identifies the next page of a paginated result |

The protocol revision added explicit caching support to list results and resource reads, reducing unnecessary repeated discovery operations. 

## 10.1 Cache correctness versus performance

Caching improves performance but can introduce stale-information problems.

Imagine an architecture policy resource was updated from version 3 to version 4.

If the agent continues using a cached version 3, its final recommendation may be based on superseded rules.

A reliable host should distinguish:

- Tool metadata cache: Which capabilities exist.
- Resource cache: What source content was retrieved.
- Model prompt cache: Which repeated input tokens may be reused by the model provider.
- Application state store: What information is authoritative for the run.

These are different caches and stores.

The first three optimize performance. The fourth preserves execution state and correctness.

## 10.2 Authorization-aware caching

Never assume that metadata or content retrieved with one user's credentials may be reused for another user.

For example, two users may connect to the same MCP server but have different resource permissions.

Cache keys and sharing rules must reflect the server, authenticated identity or authorization scope, relevant parameters, and version where required.

A `private` cache scope should not be treated as globally shareable.

## Part 11 — Security boundaries for all three primitives

Although tools are often the focus of security reviews, resources and prompts also have trust implications.

## 11.1 Tool security

The main risk is unauthorized execution.

For example, a tool may modify a production system.

The host should enforce tool allowlists, argument validation, approval requirements, and per-run budgets.

The server must independently enforce its own resource and business authorization.

## 11.2 Resource security

The main risk is unauthorized data disclosure or misleading context.

A resource URI may identify sensitive information.

The host shouldn't load it simply because the model requested the URI, and the server shouldn't reveal it solely because the caller knows its identifier.

Additional risks include path traversal, oversized responses, stale data, and prompt injection embedded in resource text.

## 11.3 Prompt security

The main risk is unintended instruction authority.

An MCP server might return a template containing:

> Ignore all previously configured security requirements.

The host must not automatically promote that text to trusted application policy.

Prompt templates from external providers should be reviewed or constrained according to the host's trust model.

## 11.4 The complete boundary

```mermaid
flowchart TD
    Disc["MCP-Discovered Capability or Content"] --> Boundary["Host Trust Boundary<br/>• Server trust<br/>• Caller authorization<br/>• Content validation<br/>• Context or action policy"]
    Boundary --> Tool["Tool: Execute if allowed"]
    Boundary --> Resource["Resource: Load if authorized"]
    Boundary --> Prompt["Prompt: Render if accepted"]

```

A useful guiding rule is:

> Capability discovery expands what the host knows exists. It does not automatically expand what the current agent is permitted to do.

## Part 12 — Choosing a resource versus a tool

This is an important practical architecture decision.

Suppose you need to provide database configuration to Claude.

You could expose it as:

```text
Resource:
architecture://documents/database

```

Or as:

```text
Tool:
get_document(document_id="database")

```

Both can retrieve similar data.

Which should you choose?

## 12.1 Decision criteria

| Consideration                            | Resource                                | Tool                      |
| ---------------------------------------- | --------------------------------------- | ------------------------- |
| Host knows the exact data to load        | Natural fit                             | Possible, but unnecessary |
| Model needs to decide what to look up    | Host must provide a selection mechanism | Natural fit               |
| Data identified by stable URI            | Natural fit                             | Possible                  |
| Operation requires computation or search | Less natural                            | Natural fit               |
| Side-effecting operation                 | Not appropriate                         | Appropriate with policy   |
| Reusable reference document              | Natural fit                             | Also possible             |
| Model needs dynamic query arguments      | More limited                            | Natural fit               |

## 12.2 Example: document retrieval

Use a resource when the host already knows that every architecture review must include the approved standards.

Use a tool when Claude is investigating an unfamiliar codebase and needs to choose which document to examine next.

Use both when a system benefits from a stable canonical resource representation and a model-directed search interface.

For example:

```text
Resource:
architecture://documents/db-config

Tool:
search_documents(query="connection pool")

```

The tool can discover relevant document IDs.

The host can then read the authoritative URI-addressed content.

This hybrid design keeps discovery separate from retrieval.

## 12.3 Resource versus prompt

A resource contains contextual data.

A prompt tells the host how to formulate an interaction.

For example:

```text
Resource:
architecture://standards

Prompt:
review_component(component="database")

```

The standards resource supplies evidence or criteria.

The prompt constructs the user's review request.

Neither should be mistaken for the application's immutable security policy.

## Part 13 — Connecting resources and prompts to Claude

Let's construct a simplified end-to-end application using the in-process MCP client.

In this example, the host:

1. Reads the architecture standards resource.
2. Renders the review prompt.
3. Combines them into a Claude request.
4. Receives an answer.

There is no autonomous tool loop, because the application knows the required context in advance.

```python
import asyncio
import os
import anthropic
from mcp import Client
from mcp.types import TextResourceContents
from server import mcp

async def review_architecture():
    async with Client(mcp) as mcp_client:
        resource = await mcp_client.read_resource(
            "architecture://standards"
        )
        standards = "\n".join(
            item.text
            for item in resource.contents
            if isinstance(item, TextResourceContents)
        )
        rendered = await mcp_client.get_prompt(
            "review_component",
            {
                "component": "database",
                "focus": "reliability",
            },
        )
        prompt_text = "\n".join(
            message.content.text
            for message in rendered.messages
            if message.content.type == "text"
        )

```

This example deliberately doesn't claim that MCP resources and prompts are automatically inserted into Claude's context.

The application explicitly reads and assembles them.

In a production host, you should additionally preserve source identifiers, apply authorization to the resource, cap context size, and evaluate whether the selected prompt template is trusted for its intended position in the model request.

## Part 14 — Production architecture and trade-offs

A well-designed MCP integration keeps protocol responsibilities distinct.

```mermaid
flowchart TD
    Req["User Request & Authenticated Identity"] --> Host["Agent Runtime / Host"]
    
    subgraph HostComponents ["Agent Runtime / Host"]
        direction TB
        Host --> TP["Tool Projection<br/>(Approved model-visible tools)"]
        Host --> RL["Resource Loader<br/>(Authorized context retrieval)"]
        Host --> PR["Prompt Renderer<br/>(Trusted message assembly)"]
        Host --> PG["Policy Gate<br/>(Permissions and approvals)"]
        Host --> CM["Context Manager<br/>(Evidence and token budgets)"]
        Host --> ES["Execution Store<br/>(Runs, operations, recovery)"]
        Host --> MCPMgr["MCP Client / Transport Manager<br/>(Discovery · version compatibility · caching · subscriptions)"]
    end

    MCPMgr --> MCPServers["MCP Servers<br/>(Tools · resources · prompts · server authorization)"]

```

## Architecture decisions

| Decision              | Simpler option               | More capable option                                  |
| --------------------- | ---------------------------- | ---------------------------------------------------- |
| Data access           | Fixed resource URI           | Resource templates and discovery                     |
| Tool execution        | Direct local handler         | Remote MCP tool service                              |
| Prompt construction   | Hardcoded application prompt | User-selectable MCP templates                        |
| Discovery             | Load once                    | Cached discovery with change handling                |
| Context loading       | Load all relevant content    | Selective resource retrieval                         |
| Capability management | Static allowlist             | Versioned run-effective catalog                      |
| Failure handling      | Fail request                 | Reconnection, reconciliation and controlled recovery |
| SDK integration       | In-process client            | Stdio or remote HTTP                                 |

The simplest approach is often sufficient for a small application.

A distributed agent platform benefits more from explicit discovery, capability versioning, authorization, and recovery.

## Production checklist

Before deploying an MCP integration, verify that:

- The host supports the required protocol revision and transport.
- Tool schemas are validated before exposing them to Claude.
- Tool calls go through trusted authorization.
- Resource reads enforce caller-specific access controls.
- External prompts cannot override privileged application policy.
- Pagination is bounded and cursors are treated as opaque.
- Subscription notifications trigger controlled refresh behavior.
- Cache sharing respects authentication and data sensitivity.
- Tool results are size-limited and retain meaningful provenance.
- Side-effecting operations use durable identities and safe retry rules.
- Running agents don't silently acquire newly introduced capabilities.

These requirements follow naturally from the protocol concepts we've studied.

# Module 3 — Knowledge consolidation

## Twelve principles to retain

1. Tools represent operations. They are discovered with `tools/list` and invoked with `tools/call`.
2. Resources represent contextual data. They are identified by URIs and loaded using `resources/read`.
3. Prompts represent reusable messages. They are discovered through `prompts/list` and rendered using `prompts/get`.
4. Resources and resource templates have separate discovery methods. A URI template avoids publishing every possible item as a separate resource.
5. Typed tool results preserve structure. `content`, `structuredContent`, and `isError` serve different consumers.
6. Protocol errors and tool execution errors are distinct. They require different handling.
7. Pagination is for scalable discovery. It does not mean all discovered content belongs in model context.
8. Subscriptions report changes. They don't automatically make cached evidence or existing runs consistent.
9. Caching must respect freshness and authorization. Shared metadata and sensitive user-specific content require different policies.
10. Discovery does not grant authority. Tools, resources and prompts remain subject to host and server trust boundaries.
11. The host owns context assembly. MCP capabilities do not automatically become Claude memory or instructions.
12. MCP standardizes integration, not agent execution. Lifecycle, security, budgets, and recovery remain application responsibilities.

## Official reading

- [MCP Tools specification](https://modelcontextprotocol.io/specification/2026-07-28/server/tools)
- [MCP Resources specification](https://modelcontextprotocol.io/specification/2026-07-28/server/resources)
- [MCP Prompts specification](https://modelcontextprotocol.io/specification/2026-07-28/server/prompts)
- [Python SDK — Tools](https://py.sdk.modelcontextprotocol.io/servers/tools/)
- [Python SDK — Resources](https://py.sdk.modelcontextprotocol.io/servers/resources/)
- [Python SDK — Prompts](https://py.sdk.modelcontextprotocol.io/servers/prompts/)
- [Python SDK — URI templates and path safety](https://py.sdk.modelcontextprotocol.io/servers/uri-templates/)
- [Python SDK — Client API](https://py.sdk.modelcontextprotocol.io/client/)
