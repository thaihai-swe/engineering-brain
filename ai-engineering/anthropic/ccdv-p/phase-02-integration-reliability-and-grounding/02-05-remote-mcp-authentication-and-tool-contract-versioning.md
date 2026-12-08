---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 2.5 — Remote MCP, Authentication and Tool Contract Versioning**

**CCDV-P · Domain 2 — Production Integration, Reliability and Knowledge Grounding · Lesson 15/54**

**Core principle:** Remote MCP provides a standardized way for AI applications to discover and invoke external capabilities, but production reliability requires independently enforced identity, authorization, trust, compatibility and execution controls.

In Lesson F0.3, we introduced MCP fundamentals. In Lesson 2.1, we established governed tool integration contracts. In this lesson, we extend those foundations into securely deployed, remotely accessible enterprise MCP services.

Our objective is to understand not only how Claude connects to a remote MCP server, but also how to design, secure, maintain and verify that integration throughout its production lifecycle.

## **1. Lesson objectives**

| Competency                 | Engineering outcome                                                    |
| -------------------------- | ---------------------------------------------------------------------- |
| Remote MCP architecture    | Separate agent hosts, protocol clients, servers and enterprise systems |
| Streamable HTTP            | Implement remote protocol communication                                |
| Protocol negotiation       | Establish compatible versions and capabilities                         |
| OAuth authorization        | Obtain scoped access to protected MCP services                         |
| Workload identity          | Authenticate non-interactive enterprise applications                   |
| Token audience validation  | Prevent tokens from being used by unintended services                  |
| Delegated authority        | Preserve end-user permissions across service boundaries                |
| Confused-deputy prevention | Prevent misuse of privileged integration services                      |
| Tool discovery and trust   | Safely expose approved capabilities                                    |
| Input/output contracts     | Validate requests and structured results                               |
| Contract versioning        | Support compatible evolution of MCP tools                              |
| Production reliability     | Handle transport failures and uncertain outcomes                       |
| Secure deployment          | Protect remote services and their dependencies                         |
| Compatibility testing      | Verify protocol, schema and business semantics                         |

Our primary scenario is a banking organization exposing refund, transaction, policy and compliance capabilities to multiple enterprise AI applications.

# **Part I — Remote MCP Architecture**

## **2. Why enterprises need remote MCP**

Imagine an organization operating four AI applications:

- Customer-service assistant.
- Dispute investigation agent.
- Compliance knowledge assistant.
- Internal software engineering assistant.

Each application requires access to some of the same enterprise systems.

Without shared integration contracts, each application may independently implement authentication, API clients, tool definitions, validation and error handling.

This creates duplicated engineering effort and inconsistent security behavior.

**Application-specific integrations**

Repeated application-specific integration implementations.

**Shared remote MCP architecture**

Reusable capability contracts across compatible AI applications, with independently enforced security.

Remote MCP can reduce integration duplication and enable interoperability across agent hosts.

However, it also introduces network communication, remote authentication, service availability and contract-evolution responsibilities.

**MCP standardizes integration. It does not eliminate integration engineering.**

## **3. MCP host, client and server**

These three responsibilities must remain distinct.

| Component            | Responsibility                                                |
| -------------------- | ------------------------------------------------------------- |
| MCP host             | Own the AI application, model interaction and user experience |
| MCP client           | Communicate with an MCP server using the supported protocol   |
| MCP server           | Expose capabilities and implement protocol operations         |
| Backend service      | Perform authoritative business operations                     |
| Authorization server | Establish credentials and issue appropriate access tokens     |

Claude is the reasoning component. The MCP client handles protocol communication. The MCP server implements integration capabilities.

None of these components should acquire unrestricted authority merely because another component trusts it.

## **4. Tools, resources and prompts**

MCP defines several capability categories.

| Capability | Purpose                                | Banking example                   |
| ---------- | -------------------------------------- | --------------------------------- |
| Tools      | Perform defined operations             | Retrieve refund status            |
| Resources  | Expose contextual information          | Read a versioned policy document  |
| Prompts    | Provide reusable interaction templates | Prepare a dispute-review workflow |

Typical protocol methods include:

```
tools/list
tools/call

resources/list
resources/read

prompts/list
prompts/get
```

A tool is generally appropriate when an operation requires arguments or computation.

A resource is useful when the server exposes identifiable information that can be retrieved by URI.

A prompt provides reusable instructions or interaction content; it does not confer permission to execute operations.

For example:

```
Tool:
    get_refund_status(refund_id)

Resource:
    policy://refund/v7

Prompt:
    prepare_refund_review
```

The MCP server may implement all three, but individual hosts and integrations may support only a subset.

## **5. Local MCP versus remote MCP**

| Dimension         | Local MCP                             | Remote MCP                               |
| ----------------- | ------------------------------------- | ---------------------------------------- |
| Deployment        | Usually launched locally              | Independently deployed service           |
| Common transport  | Standard input/output                 | Streamable HTTP                          |
| Process ownership | Often host-managed                    | Service-managed                          |
| Authentication    | Local process and OS trust boundaries | Network authentication                   |
| Scaling           | Per host or local environment         | Shared service capacity                  |
| Availability      | Local process lifecycle               | Network and service availability         |
| Security concerns | Executable trust, filesystem access   | Tokens, network access, tenant isolation |
| Observability     | Local logs and host events            | Distributed telemetry                    |

A local MCP server is not automatically secure because it runs on the same machine.

A remote MCP server is not automatically insecure because it communicates over the network.

Both require an explicit trust model.

# **Part II — Transport and Protocol Lifecycle**

## **6. MCP protocol version evolution**

There is an important distinction for developers studying MCP in late 2026.

Much of the existing MCP training material describes the handshake-based 2025 protocol. The official **2026-07-28 specification** introduced a stateless protocol core and significant lifecycle changes.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://blog.modelcontextprotocol.io\&sz=32)

Model Context Protocol Blog+1



Both architectures are relevant because deployed clients and servers may implement different revisions.

| Feature                     | 2025-11-25 and earlier                  | 2026-07-28                            |
| --------------------------- | --------------------------------------- | ------------------------------------- |
| Initial lifecycle           | `initialize` handshake                  | `server/discover`                     |
| Initialization notification | `notifications/initialized`             | Not required by modern lifecycle      |
| Protocol version            | Established during handshake            | Carried with requests                 |
| Protocol session            | May be maintained                       | Stateless core                        |
| Session identifier          | Available for applicable HTTP sessions  | Removed from modern protocol          |
| Application state           | May coexist with protocol session state | Explicit application state or handles |

The important qualification is that a current MCP specification does not imply every Claude integration, SDK or enterprise server already supports it.

**Protocol compatibility must be verified against the actual deployed client and server.**

## **7. Streamable HTTP transport**

Streamable HTTP allows an MCP client to communicate with a remote server through an HTTP endpoint.

An illustrative endpoint is:

```
https://mcp.bank.example/mcp
```

The application sends JSON-RPC messages over HTTP.

### **Example request using the 2025 protocol family**

```
POST /mcp HTTP/1.1
Host: mcp.bank.example
Authorization: Bearer ACCESS_TOKEN
Content-Type: application/json
Accept: application/json, text/event-stream
MCP-Protocol-Version: 2025-11-25
```

```
{
  "jsonrpc": "2.0",
  "id": 101,
  "method": "tools/list",
  "params": {}
}
```

For a sessionful 2025 implementation, the applicable session identifier must also be included when required by the server.

### **Transport comparison**

| Transport       | Appropriate use                          |
| --------------- | ---------------------------------------- |
| stdio           | Local process integration                |
| Streamable HTTP | Remote network-accessible integration    |
| Legacy HTTP+SSE | Compatibility with older implementations |

Do not confuse Server-Sent Events used within supported HTTP transport behavior with the older dedicated HTTP+SSE transport.

They are related technologies but represent different protocol integration patterns.

## **8. The legacy MCP initialization lifecycle**

For clients and servers using the 2025 protocol family, initialization establishes protocol compatibility and applicable capabilities.

MCP serverMCP clientMCP serverMCP client#chatgpt-mermaid-\_r_86v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_86v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_86v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_86v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_86v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_86v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_86v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_86v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_86v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_86v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_86v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_86v\_ p{margin:0;}#chatgpt-mermaid-\_r_86v\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_86v\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86v\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86v\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_86v\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86v\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_86v\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_86v\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_86v\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_86v\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_86v\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_86v\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_86v\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_86v\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_86v\_ .labelText,#chatgpt-mermaid-\_r_86v\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_86v\_ .loopText,#chatgpt-mermaid-\_r_86v\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_86v\_ .sectionTitle,#chatgpt-mermaid-\_r_86v\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_86v\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_86v\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_86v\_ .noteText,#chatgpt-mermaid-\_r_86v\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_86v\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_86v\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_86v\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_86v\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_86v\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_86v\_ .actor-man circle,#chatgpt-mermaid-\_r_86v\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_86v\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_86v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_86v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_86v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_86v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_86v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_86v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}initializeProtocol version and server capabilitiesnotifications/initializedtools/listTool descriptorstools/callTool result

### **Illustrative initialization request**

```
{
  "jsonrpc": "2.0",
  "id": 1,
  "method": "initialize",
  "params": {
    "protocolVersion": "2025-11-25",
    "capabilities": {},
    "clientInfo": {
      "name": "banking-agent",
      "version": "1.0.0"
    }
  }
}
```

### **Illustrative server response**

```
{
  "jsonrpc": "2.0",
  "id": 1,
  "result": {
    "protocolVersion": "2025-11-25",
    "capabilities": {
      "tools": {
        "listChanged": true
      }
    },
    "serverInfo": {
      "name": "banking-mcp",
      "version": "2.0.0"
    }
  }
}
```

Notice that the protocol version and server software version are different.

Successful initialization establishes protocol interoperability. It does not establish that every advertised capability is authorized or trustworthy.

## **9. The modern stateless MCP lifecycle**

With MCP 2026-07-28, every request carries its applicable protocol metadata. A client can optionally discover supported versions before invoking capabilities.

MCP serverMCP clientMCP serverMCP client#chatgpt-mermaid-\_r_87g\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_87g\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_87g\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_87g\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_87g\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_87g\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_87g\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_87g\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_87g\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_87g\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_87g\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_87g\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_87g\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_87g\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_87g\_ p{margin:0;}#chatgpt-mermaid-\_r_87g\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_87g\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_87g\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_87g\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_87g\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_87g\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_87g\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_87g\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_87g\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_87g\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_87g\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_87g\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_87g\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_87g\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_87g\_ .labelText,#chatgpt-mermaid-\_r_87g\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_87g\_ .loopText,#chatgpt-mermaid-\_r_87g\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_87g\_ .sectionTitle,#chatgpt-mermaid-\_r_87g\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_87g\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_87g\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_87g\_ .noteText,#chatgpt-mermaid-\_r_87g\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_87g\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_87g\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_87g\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_87g\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_87g\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_87g\_ .actor-man circle,#chatgpt-mermaid-\_r_87g\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_87g\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_87g\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_87g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_87g\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_87g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_87g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_87g\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_87g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_87g\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}server/discoverSupported versions and capabilitiestools/list with protocol metadataTool descriptorstools/call with protocol metadataTool result

The modern protocol does not require the previous initialization handshake.

A client may also directly invoke a method and handle an unsupported-version error if necessary.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



### **Illustrative modern tool request**

```
{
  "jsonrpc": "2.0",
  "id": 102,
  "method": "tools/call",
  "params": {
    "_meta": {
      "io.modelcontextprotocol/protocolVersion": "2026-07-28"
    },
    "name": "get_refund_status",
    "arguments": {
      "refund_id": "R-101"
    }
  }
}
```

The appropriate HTTP metadata headers must also be supplied according to the transport contract.

### **Why stateless operation matters**

A stateless protocol can simplify:

| Concern            | Architectural benefit                                     |
| ------------------ | --------------------------------------------------------- |
| Horizontal scaling | Requests can reach different compatible replicas          |
| Load balancing     | Less dependence on transport-session affinity             |
| Server replacement | Reduced dependency on connection-local protocol state     |
| Recovery           | Individual requests carry their protocol information      |
| Infrastructure     | Integration can resemble ordinary HTTP service deployment |

However, stateless MCP does not mean stateless business operations.

A refund approval, investigation record or long-running computation can still require persistent application state.

## **10. Modern MCP and Streamable HTTP**

The 2026-07-28 transport binds requests to HTTP POST operations. Responses may be JSON objects or request-scoped event streams. Protocol metadata in the message body remains authoritative, with applicable values mirrored into HTTP headers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



**Handshake-era architecture**

**Stateless protocol architecture**

### **Migration considerations**

An enterprise may need a dual-era implementation supporting both older handshake clients and modern stateless clients.

Do not silently change the transport lifecycle during a deployment without checking client compatibility.

# **Part III — Authentication and Authorization**

## **11. Authentication versus authorization**

These concepts are fundamental to secure MCP integration.

| Authentication                     | Authorization                                   |
| ---------------------------------- | ----------------------------------------------- |
| Establishes who or what is calling | Determines what the caller may access           |
| Verifies credentials               | Evaluates permissions and resource restrictions |
| Answers “Who are you?”             | Answers “Are you permitted to do this?”         |
| Example: authenticated employee    | Example: employee may access refund R-101       |

A valid access token is not proof that every tool invocation is permitted.

Suppose an employee has a valid token with access to the refund service.

The employee may still be prohibited from retrieving another customer's refund or performing financial writes.

## **12. OAuth architecture for remote MCP**

The MCP authorization specification uses an OAuth-based architecture for protected HTTP services.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



The primary roles are:

The authorization server issues credentials. The MCP resource server validates them and enforces applicable access restrictions.

Claude does not need to see the underlying access token as natural-language context.

## **13. Important OAuth terminology**

| Term               | Meaning                                                                      |
| ------------------ | ---------------------------------------------------------------------------- |
| Access token       | Credential presented to a protected resource                                 |
| Refresh token      | Credential used to obtain another access token where supported               |
| Authorization code | Temporary credential exchanged during an authorization flow                  |
| Scope              | Defined class of permitted access                                            |
| Resource indicator | Identifies the intended protected resource                                   |
| Audience           | Identifies the intended recipient of a token                                 |
| Issuer             | Authority that issued the credential                                         |
| Subject            | Identity represented by the credential                                       |
| Client ID          | Identifies the OAuth application                                             |
| PKCE               | Protects authorization-code exchange against interception and related misuse |

OAuth is primarily an authorization framework. OpenID Connect adds an identity layer commonly used for user authentication.

An ID token intended for an application is not interchangeable with an access token intended for an MCP server.

## **14. OAuth authorization-code flow with PKCE**

For an employee-facing AI application, a delegated authorization flow is often appropriate.

Authorization serverMCP serverMCP clientEmployeeAuthorization serverMCP serverMCP clientEmployee#chatgpt-mermaid-\_r_88b\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_88b\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_88b\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_88b\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_88b\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88b\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_88b\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_88b\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_88b\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_88b\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_88b\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_88b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88b\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88b\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_88b\_ p{margin:0;}#chatgpt-mermaid-\_r_88b\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_88b\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88b\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88b\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88b\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88b\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_88b\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_88b\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_88b\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_88b\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_88b\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_88b\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_88b\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88b\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_88b\_ .labelText,#chatgpt-mermaid-\_r_88b\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88b\_ .loopText,#chatgpt-mermaid-\_r_88b\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88b\_ .sectionTitle,#chatgpt-mermaid-\_r_88b\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88b\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_88b\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_88b\_ .noteText,#chatgpt-mermaid-\_r_88b\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_88b\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_88b\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_88b\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_88b\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_88b\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_88b\_ .actor-man circle,#chatgpt-mermaid-\_r_88b\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_88b\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_88b\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_88b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_88b\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_88b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_88b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88b\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_88b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88b\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request protected capability401 with authorization discovery informationRetrieve protected resource metadataDiscover authorization configurationOpen authorization flowAuthenticate and authorize accessAuthorization codeExchange code with PKCE verifierResource-specific access tokenAuthorized MCP requestValidate token and resource permissionsPermitted result

### **Purpose of PKCE**

PKCE stands for Proof Key for Code Exchange.

The client generates a random code verifier and derives a code challenge. The challenge is included in the authorization request, while the verifier is supplied during code exchange.

This helps prevent an intercepted authorization code from being redeemed by a party that does not possess the corresponding verifier.

A production OAuth client should use a maintained OAuth library rather than implement cryptographic and redirect-validation logic from scratch.

### **Authorization discovery**

Three important metadata mechanisms are:

| Metadata mechanism                             | Responsibility                                                       |
| ---------------------------------------------- | -------------------------------------------------------------------- |
| OAuth Protected Resource Metadata — RFC 9728   | Identify the protected resource and applicable authorization servers |
| OAuth Authorization Server Metadata — RFC 8414 | Discover authorization and token endpoints                           |
| OAuth Resource Indicators — RFC 8707           | Request a token for the intended resource                            |

The modern MCP specification also incorporates issuer-validation and client-registration improvements.

## **15. Resource indicators and audience validation**

Suppose our enterprise has two protected services:

```
https://mcp.bank.example/refunds
https://mcp.bank.example/transactions
```

The authorization server should issue access tokens appropriate for the intended service.

An illustrative resource parameter is:

```
resource=https://mcp.bank.example/refunds
```

The MCP authorization specification requires the client to identify the intended resource in both authorization and token requests.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



### **Illustrative decoded access-token claims**

```
{
  "iss": "https://identity.bank.example",
  "sub": "employee-101",
  "aud": "https://mcp.bank.example/refunds",
  "scope": "refund:read"
}
```

These are conceptual JWT claims, not a complete signed token.

A token issued for the refund MCP service should not automatically be accepted by the transaction MCP service.

**Correct token audience**

**Incorrect token audience**

Audience matching is necessary, but other token and operation authorization checks must also succeed.

This prevents a credential legitimately issued for one resource from acquiring unintended authority over another.

## **16. Token validation responsibilities**

For a JWT-based access-token deployment, the MCP server typically needs to establish:

| Validation              | Purpose                                            |
| ----------------------- | -------------------------------------------------- |
| Cryptographic signature | Verify token authenticity                          |
| Trusted issuer          | Establish the issuing authority                    |
| Intended audience       | Ensure the token targets this service              |
| Expiration              | Reject expired credentials                         |
| Not-before time         | Reject credentials not yet valid, where applicable |
| Token type              | Distinguish access tokens from other credentials   |
| Required scope          | Establish capability-level permission              |
| Principal mapping       | Resolve trusted application identity               |
| Resource authorization  | Establish access to the requested business record  |

An access token does not have to be a JWT. An opaque token may require validation through a trusted introspection mechanism.

### **JWT versus opaque access tokens**

| JWT access token                               | Opaque access token                               |
| ---------------------------------------------- | ------------------------------------------------- |
| Contains encoded claims                        | Usually contains no locally interpretable claims  |
| Can support local signature validation         | Often requires authorization-server introspection |
| Requires key and issuer management             | Requires reliable introspection integration       |
| Revocation may depend on additional mechanisms | Can support centralized active-state checks       |

The correct validation method depends on the issuer's token contract.

Simply decoding a JWT payload is not authentication.

```
# Unsafe conceptual pattern:claims = decode_without_verification(token)if claims["scope"] == "refund:read":    allow_request()
```

An attacker could supply arbitrary claims if authenticity is not independently established.

Use maintained token-validation libraries and a trusted issuer configuration.

## **17. Authentication errors versus business authorization errors**

A protected MCP endpoint needs to distinguish invalid credentials from insufficient authority.

| Situation                                                     | Typical disposition                              |
| ------------------------------------------------------------- | ------------------------------------------------ |
| No required access token supplied                             | HTTP 401                                         |
| Expired or invalid token                                      | HTTP 401                                         |
| Token intended for another resource                           | HTTP 401                                         |
| Valid token lacks required OAuth scope                        | HTTP 403 with appropriate authorization guidance |
| Valid token has scope but lacks access to a particular refund | Controlled resource-level denial                 |
| Valid authorized call violates a business precondition        | Structured tool execution error                  |

Exact resource-denial responses should follow the server's security contract, including protections against revealing whether confidential records exist.

### **Example token challenge**

```
HTTP/1.1 401 Unauthorized
WWW-Authenticate: Bearer resource_metadata="https://mcp.bank.example/.well-known/oauth-protected-resource"
```

The client can use the challenge and discovered metadata to initiate the applicable authorization flow.

It should not enter an unlimited authentication-retry loop.

## **18. Workload identity and machine-to-machine access**

Not every MCP client represents a human currently using a browser.

Consider a scheduled banking reconciliation job or an enterprise evaluation pipeline.

These workloads may require their own non-interactive identity.

| Identity pattern     | Appropriate use                                  |
| -------------------- | ------------------------------------------------ |
| User-delegated OAuth | Employee-specific operations                     |
| Service account      | Defined application operations                   |
| Workload federation  | Short-lived service credentials                  |
| Managed identity     | Infrastructure-managed service authentication    |
| Client credentials   | Machine-to-machine authorization where supported |

Machine-to-machine authorization must be supported by the selected authorization server and client/server integration. Do not assume every MCP host implements the same grant types or enterprise identity extensions.

### **Human delegation versus workload identity**

A background document-classification service may legitimately operate using its own service identity.

A banking customer-service assistant retrieving an employee-specific record may instead require delegated user authority.

Replacing user delegation with a privileged service account changes the authorization model.

The server must not confuse these identities.

### **Recommended authority model**

```
Effective authority =
    authenticated principal
    AND permitted capability
    AND authorized tenant
    AND authorized resource
    AND applicable business policy
```

For consequential operations, independently verified approval may be another mandatory condition.

# **Part IV — Trust Boundaries and Confused-Deputy Prevention**

## **19. Understanding the confused-deputy problem**

A confused deputy is a trusted component that possesses authority and is manipulated into using that authority on behalf of a less-privileged caller.

Consider a refund MCP server using a service credential that can technically retrieve every refund in the organization.

An employee is permitted to access only refund R-101.

Claude proposes:

```
{
  "refund_id": "R-202"
}
```

If the MCP server blindly uses its privileged backend credential, the employee may indirectly obtain another customer's confidential data.

The server's technical authority exceeds the employee's legitimate business authority.

### **Correct architecture**

The MCP server must establish whether the requesting principal is authorized for R-202 before performing the backend lookup.

The backend should also enforce applicable access restrictions independently.

The official MCP security guidance discusses confused-deputy risks in OAuth proxy architectures as well. In those scenarios, client-specific consent and secure authorization-flow binding are particularly important.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



## **20. Why token passthrough is unsafe**

Token passthrough occurs when an MCP server accepts a client-supplied token and forwards it to another service without establishing that the token was issued for the MCP server and that downstream use is legitimate.

### **Unsafe architecture**

\#chatgpt-mermaid-\_r_89s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_89s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_89s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_89s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_89s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_89s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_89s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_89s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_89s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_89s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_89s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_89s\_ p{margin:0;}#chatgpt-mermaid-\_r_89s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89s\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89s\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_89s\_ .label text,#chatgpt-mermaid-\_r_89s\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89s\_ .node rect,#chatgpt-mermaid-\_r_89s\_ .node circle,#chatgpt-mermaid-\_r_89s\_ .node ellipse,#chatgpt-mermaid-\_r_89s\_ .node polygon,#chatgpt-mermaid-\_r_89s\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_89s\_ .rough-node .label text,#chatgpt-mermaid-\_r_89s\_ .node .label text,#chatgpt-mermaid-\_r_89s\_ .image-shape .label,#chatgpt-mermaid-\_r_89s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_89s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_89s\_ .rough-node .label,#chatgpt-mermaid-\_r_89s\_ .node .label,#chatgpt-mermaid-\_r_89s\_ .image-shape .label,#chatgpt-mermaid-\_r_89s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_89s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_89s\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89s\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89s\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_89s\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_89s\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_89s\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_89s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_89s\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_89s\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_89s\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89s\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_89s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_89s\_ .icon-shape,#chatgpt-mermaid-\_r_89s\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_89s\_ .icon-shape p,#chatgpt-mermaid-\_r_89s\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_89s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_89s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_89s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_89s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_89s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_89s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_89s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_89s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_89s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_89s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_89s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_89s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_89s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_89s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_89s\_ .node rect,#chatgpt-mermaid-\_r_89s\_ .node circle,#chatgpt-mermaid-\_r_89s\_ .node ellipse,#chatgpt-mermaid-\_r_89s\_ .node polygon,#chatgpt-mermaid-\_r_89s\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_89s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_89s\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_89s\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_89s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MCP clientMCP serverBackend APIToken for backendSame token blindly forwarded

### **Safer architecture**

\#chatgpt-mermaid-\_r_89t\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_89t\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_89t\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_89t\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_89t\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89t\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_89t\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_89t\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_89t\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_89t\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_89t\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_89t\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89t\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89t\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_89t\_ p{margin:0;}#chatgpt-mermaid-\_r_89t\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89t\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89t\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89t\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_89t\_ .label text,#chatgpt-mermaid-\_r_89t\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89t\_ .node rect,#chatgpt-mermaid-\_r_89t\_ .node circle,#chatgpt-mermaid-\_r_89t\_ .node ellipse,#chatgpt-mermaid-\_r_89t\_ .node polygon,#chatgpt-mermaid-\_r_89t\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_89t\_ .rough-node .label text,#chatgpt-mermaid-\_r_89t\_ .node .label text,#chatgpt-mermaid-\_r_89t\_ .image-shape .label,#chatgpt-mermaid-\_r_89t\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_89t\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_89t\_ .rough-node .label,#chatgpt-mermaid-\_r_89t\_ .node .label,#chatgpt-mermaid-\_r_89t\_ .image-shape .label,#chatgpt-mermaid-\_r_89t\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_89t\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_89t\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89t\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89t\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_89t\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_89t\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_89t\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_89t\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_89t\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_89t\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_89t\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89t\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89t\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_89t\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_89t\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_89t\_ .icon-shape,#chatgpt-mermaid-\_r_89t\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_89t\_ .icon-shape p,#chatgpt-mermaid-\_r_89t\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_89t\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_89t\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_89t\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_89t\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_89t\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_89t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_89t\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_89t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_89t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89t\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_89t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_89t\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_89t\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_89t\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_89t\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_89t\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_89t\_ .node rect,#chatgpt-mermaid-\_r_89t\_ .node circle,#chatgpt-mermaid-\_r_89t\_ .node ellipse,#chatgpt-mermaid-\_r_89t\_ .node polygon,#chatgpt-mermaid-\_r_89t\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_89t\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_89t\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_89t\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_89t\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_89t\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MCP clientMCP resource serverValidate token and requestedauthorityObtain appropriatedownstream credentialBackend resource serverIndependent backendauthorizationMCP-specific token

The downstream credential may be obtained using an approved token-exchange flow, delegated authorization mechanism or appropriately scoped workload identity.

The essential distinction is that downstream credentials must be valid for their intended resource and preserve the required authority constraints.

The MCP security model prohibits accepting unrelated resource tokens as a token-passthrough shortcut.

## **21. Additional remote MCP security threats**

| Threat                                  | Recommended control                                                  |
| --------------------------------------- | -------------------------------------------------------------------- |
| Token theft                             | TLS, secure credential storage, short-lived credentials and rotation |
| Wrong audience                          | Validate intended resource                                           |
| Issuer mix-up                           | Bind OAuth discovery and responses to the trusted issuer             |
| Authorization-code interception         | PKCE and secure redirect handling                                    |
| Session hijacking in legacy deployments | Bind session use to authenticated identity                           |
| DNS rebinding                           | Validate origins and use appropriate network restrictions            |
| Server-side request forgery             | Restrict discovered URLs, redirects and outbound network access      |
| Unauthorized tool changes               | Pin approved contracts and review changes                            |
| Prompt injection through tool metadata  | Treat descriptions and results as untrusted input                    |
| Cross-tenant data access                | Enforce resource-level authorization                                 |
| Excessive tool invocation               | Rate limits, deadlines and aggregate budgets                         |
| Unsafe downstream execution             | Mandatory business policy and independent approval                   |

OAuth protects access to the integration service. It does not make arbitrary server-produced content trustworthy.

Similarly, a trusted TLS certificate proves properties about the network endpoint, not the business correctness of its tools.

## **22. Interactive MCP authorization simulator**

**Protected refund MCP server**

Credential state

Authentic, unexpired access token

Expired access token

No access token

Invalid signature or untrusted issuer

Token audience matches the MCP server

Token contains the required capability scope

Tool is registered and approved

Principal may access refund R-101

Authorization disposition

## **Eligible for execution**

Proceed through the mandatory tool policy and business checks.

Reset scenarioConceptual policy simulation, not an actual OAuth or cryptographic verification system.

Try disabling resource authorization while leaving every token-related check enabled.

The request is still denied.

This demonstrates why authentication, token validation, capability authorization and resource authorization must remain separate controls.

# **Part V — Claude Remote MCP Integration**

## **23. Three ways to integrate MCP with Claude**

A Claude-based application can connect to MCP through several architectural approaches.

| Integration approach              | Responsibility                                                                     |
| --------------------------------- | ---------------------------------------------------------------------------------- |
| Application-owned MCP client      | Your application controls discovery, authorization, dispatch and result validation |
| Claude Messages API MCP connector | Anthropic manages the remote MCP connection and model-directed tool interaction    |
| Claude Code or Agent SDK          | Host-managed MCP integration within the applicable agent environment               |

These are not identical execution paths.

### **Option A — Application-owned MCP client**

\#chatgpt-mermaid-\_r_8ao\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8ao\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ao\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ao\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8ao\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ao\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8ao\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8ao\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8ao\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8ao\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8ao\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8ao\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ao\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ao\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8ao\_ p{margin:0;}#chatgpt-mermaid-\_r_8ao\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ao\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ao\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ao\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8ao\_ .label text,#chatgpt-mermaid-\_r_8ao\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ao\_ .node rect,#chatgpt-mermaid-\_r_8ao\_ .node circle,#chatgpt-mermaid-\_r_8ao\_ .node ellipse,#chatgpt-mermaid-\_r_8ao\_ .node polygon,#chatgpt-mermaid-\_r_8ao\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8ao\_ .rough-node .label text,#chatgpt-mermaid-\_r_8ao\_ .node .label text,#chatgpt-mermaid-\_r_8ao\_ .image-shape .label,#chatgpt-mermaid-\_r_8ao\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8ao\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8ao\_ .rough-node .label,#chatgpt-mermaid-\_r_8ao\_ .node .label,#chatgpt-mermaid-\_r_8ao\_ .image-shape .label,#chatgpt-mermaid-\_r_8ao\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8ao\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8ao\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ao\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ao\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8ao\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8ao\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ao\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ao\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ao\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8ao\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8ao\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ao\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ao\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8ao\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ao\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8ao\_ .icon-shape,#chatgpt-mermaid-\_r_8ao\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ao\_ .icon-shape p,#chatgpt-mermaid-\_r_8ao\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8ao\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8ao\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ao\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8ao\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8ao\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8ao\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8ao\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8ao\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8ao\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ao\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8ao\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ao\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ao\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ao\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8ao\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8ao\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8ao\_ .node rect,#chatgpt-mermaid-\_r_8ao\_ .node circle,#chatgpt-mermaid-\_r_8ao\_ .node ellipse,#chatgpt-mermaid-\_r_8ao\_ .node polygon,#chatgpt-mermaid-\_r_8ao\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8ao\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8ao\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8ao\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8ao\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ao\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Claude Messages APIApplication runtimeMandatory tool policy gateApplication-owned MCPclientRemote MCP serverEnterprise backendValidated resultProposed tool invocation

This provides the application with direct control over each client-side invocation.

It is particularly attractive when the enterprise requires a mandatory application-owned policy gate, custom auditing or precise control over data sent to the model.

### **Option B — Claude-native MCP connector**

\#chatgpt-mermaid-\_r_8av\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8av\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8av\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8av\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8av\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8av\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8av\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8av\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8av\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8av\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8av\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8av\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8av\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8av\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8av\_ p{margin:0;}#chatgpt-mermaid-\_r_8av\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8av\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8av\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8av\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8av\_ .label text,#chatgpt-mermaid-\_r_8av\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8av\_ .node rect,#chatgpt-mermaid-\_r_8av\_ .node circle,#chatgpt-mermaid-\_r_8av\_ .node ellipse,#chatgpt-mermaid-\_r_8av\_ .node polygon,#chatgpt-mermaid-\_r_8av\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8av\_ .rough-node .label text,#chatgpt-mermaid-\_r_8av\_ .node .label text,#chatgpt-mermaid-\_r_8av\_ .image-shape .label,#chatgpt-mermaid-\_r_8av\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8av\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8av\_ .rough-node .label,#chatgpt-mermaid-\_r_8av\_ .node .label,#chatgpt-mermaid-\_r_8av\_ .image-shape .label,#chatgpt-mermaid-\_r_8av\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8av\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8av\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8av\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8av\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8av\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8av\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8av\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8av\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8av\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8av\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8av\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8av\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8av\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8av\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8av\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8av\_ .icon-shape,#chatgpt-mermaid-\_r_8av\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8av\_ .icon-shape p,#chatgpt-mermaid-\_r_8av\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8av\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8av\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8av\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8av\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8av\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8av\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8av\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8av\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8av\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8av\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8av\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8av\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8av\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8av\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8av\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8av\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8av\_ .node rect,#chatgpt-mermaid-\_r_8av\_ .node circle,#chatgpt-mermaid-\_r_8av\_ .node ellipse,#chatgpt-mermaid-\_r_8av\_ .node polygon,#chatgpt-mermaid-\_r_8av\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8av\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8av\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8av\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8av\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8av\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationClaude API and MCPconnectorRemote MCP serverServer authorization andbusiness policyEnterprise backend

This reduces the amount of MCP client code that the application needs to implement.

However, because the provider can directly invoke the server, the application must carefully determine where mandatory execution controls are enforced.

A native connector should not be used to bypass an existing mandatory application policy gate.

## **24. Claude Messages API MCP connector**

The current Claude connector supports remote MCP toolsets with per-tool configuration.

The following example deliberately uses the documented `mcp-client-2025-11-20` beta interface and an explicit allowlist. A newer `mcp-client-2026-09-15` beta adds tool-list pinning on supported platforms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Python reference implementation**

```
import osfrom anthropic import Anthropicclient = Anthropic(    max_retries=0,    timeout=30.0)response = client.beta.messages.create(    model=os.environ["CLAUDE_MODEL"],    max_tokens=1024,    betas=[        "mcp-client-2025-11-20"    ],    mcp_servers=[        {            "type": "url",            "url": "https://mcp.bank.example/mcp",            "name": "bank-refunds",            "authorization_token":                os.environ["BANK_MCP_ACCESS_TOKEN"]        }    ],    tools=[        {            "type": "mcp_toolset",            "mcp_server_name": "bank-refunds",
```

The endpoint is fictional, and the access token is assumed to have been obtained through approved credential infrastructure.

This is reference integration code, not a live API execution.

### **Why the allowlist matters**

If the server also exposes:

```
execute_refund
delete_refund_record
modify_customer_permissions
```

Those tools are not enabled by this configuration.

The server must still independently enforce authorization.

The provider-side allowlist controls tool availability; it is not a complete substitute for server-side access control.

## **25. Allowlisting versus denylisting**

Suppose an MCP server initially provides five read-only tools.

A developer configures all tools as enabled except one prohibited operation.

Later, the server introduces a new administrative tool.

Under a default-allow configuration, the newly introduced capability may become available without a corresponding application review.

| Strategy                    | Newly introduced tool                     |
| --------------------------- | ----------------------------------------- |
| Default allow with denylist | May become available automatically        |
| Default deny with allowlist | Remains disabled until explicitly enabled |

For a regulated banking integration, default deny with an approved allowlist is the preferable starting point.

### **Dynamic tool-list changes**

Current Claude documentation describes a newer beta capability for pinning a connector's tool list, helping keep definitions stable during a conversation.

However, pinning the discovery result does not freeze backend behavior. An MCP server could retain an identical schema while changing the handler's implementation.

Tool-list stability and semantic compatibility must be verified separately.

## **26. Data-handling and architectural eligibility**

The current Messages API MCP connector is documented as ineligible for Zero Data Retention and HIPAA eligibility.

This has important implications for regulated workloads.

Before selecting a native connector, verify:

| Concern               | Architectural question                                       |
| --------------------- | ------------------------------------------------------------ |
| Data retention        | May the selected endpoint retain exchanged tool data?        |
| Network accessibility | Can the approved integration reach the remote server?        |
| Credential handling   | Is the provider-mediated token handling permitted?           |
| Feature availability  | Does the deployment platform support the required connector? |
| Execution control     | Can mandatory authorization be enforced for every operation? |
| Observability         | Can the application obtain sufficient execution evidence?    |

An application-owned MCP client offers a different dataflow and control boundary.

That does not automatically make it eligible for every regulated use case either. The complete model, storage, transport and backend architecture still requires approval.

# **Part VI — Tool Discovery, Contracts and Validation**

## **27. Understanding&#x20;**`tools/list`

An MCP client discovers available tools by requesting the server's catalog.

An illustrative response:

```
{
  "jsonrpc": "2.0",
  "id": 101,
  "result": {
    "tools": [
      {
        "name": "get_refund_status",
        "description": "Retrieve an authorized refund record.",
        "inputSchema": {
          "type": "object",
          "properties": {
            "refund_id": {
              "type": "string"
            }
          },
          "required": ["refund_id"],
          "additionalProperties": false
        }
      }
    ]
  }
}
```

This is a simplified response with one tool. Production clients must also handle pagination and any applicable protocol metadata.

### **Discovery responsibilities**

\#chatgpt-mermaid-\_r_8bp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8bp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8bp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8bp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8bp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8bp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8bp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8bp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8bp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8bp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8bp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8bp\_ p{margin:0;}#chatgpt-mermaid-\_r_8bp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8bp\_ .label text,#chatgpt-mermaid-\_r_8bp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bp\_ .node rect,#chatgpt-mermaid-\_r_8bp\_ .node circle,#chatgpt-mermaid-\_r_8bp\_ .node ellipse,#chatgpt-mermaid-\_r_8bp\_ .node polygon,#chatgpt-mermaid-\_r_8bp\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8bp\_ .rough-node .label text,#chatgpt-mermaid-\_r_8bp\_ .node .label text,#chatgpt-mermaid-\_r_8bp\_ .image-shape .label,#chatgpt-mermaid-\_r_8bp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8bp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8bp\_ .rough-node .label,#chatgpt-mermaid-\_r_8bp\_ .node .label,#chatgpt-mermaid-\_r_8bp\_ .image-shape .label,#chatgpt-mermaid-\_r_8bp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8bp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8bp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8bp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8bp\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8bp\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8bp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8bp\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8bp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8bp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8bp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8bp\_ .icon-shape,#chatgpt-mermaid-\_r_8bp\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8bp\_ .icon-shape p,#chatgpt-mermaid-\_r_8bp\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8bp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8bp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8bp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8bp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8bp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8bp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8bp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8bp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8bp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8bp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8bp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8bp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8bp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8bp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8bp\_ .node rect,#chatgpt-mermaid-\_r_8bp\_ .node circle,#chatgpt-mermaid-\_r_8bp\_ .node ellipse,#chatgpt-mermaid-\_r_8bp\_ .node polygon,#chatgpt-mermaid-\_r_8bp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8bp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8bp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8bp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8bp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Discover remote catalogVerify server identityValidate descriptors andschemasApply approved capabilityallowlistCheck contract compatibilityFilter according to principalscopeExpose applicable tools toClaudeModel proposes invocationIndependent execution policygate

Discovery determines what capabilities are available for consideration.

Authorization determines what may actually execute.

## **28. Tool identity and namespace collisions**

Different MCP servers can expose tools with identical names.

For example:

```
Refund server:
    get_status

Transaction server:
    get_status

Dispute server:
    get_status
```

The application must preserve the server identity as part of its internal capability identity.

A useful internal representation might be:

```
bank-refunds/get_status@v1
bank-transactions/get_status@v2
bank-disputes/get_status@v1
```

This is an application-level convention, not a required MCP naming format.

### **Why server identity matters**

If a model proposes `get_status`, the runtime should not arbitrarily dispatch to the first server containing a matching name.

It should resolve the exact registered server and approved tool contract associated with that model-facing capability.

Namespacing is particularly important for large catalogs and multi-server integrations.

## **29. MCP tool annotations**

Tool metadata may contain annotations such as:

| Annotation        | Intended information                                            |
| ----------------- | --------------------------------------------------------------- |
| `readOnlyHint`    | Whether the tool is intended to be read-only                    |
| `destructiveHint` | Whether an operation may have destructive effects               |
| `idempotentHint`  | Whether repeated calls are intended to have equivalent effects  |
| `openWorldHint`   | Whether the tool interacts with an external or open environment |

These are hints supplied by the server.

For example:

```
{
  "name": "get_refund_status",
  "annotations": {
    "readOnlyHint": true,
    "openWorldHint": false
  }
}
```

A malicious or incorrectly implemented server could supply misleading annotations.

Therefore, an enterprise runtime should establish its own trusted risk classification during tool registration.

**A tool marked read-only is not necessarily implemented as read-only.**

## **30. Input and output schemas**

A professional MCP tool contract should describe both the accepted input and the expected structured output.

### **Example refund tool contract**

```
{
  "name": "get_refund_status",

  "description": "Retrieve the authoritative status of an authorized refund.",

  "inputSchema": {
    "type": "object",
    "properties": {
      "refund_id": {
        "type": "string",
        "pattern": "^R-[0-9]{3}$"
      }
    },
    "required": ["refund_id"],
    "additionalProperties": false
  },

  "outputSchema": {
    "type": "object",
    "properties": {
      "refund_id": {
        "type": "string"
      },
      "status": {
        "type": "string",
        "enum": [
          "PENDING",
          "COMPLETED",
          "FAILED"
        ]
      },
      "amount_minor": {
        "type": "integer",
        "minimum": 0
      },
      "currency": {
        "type": "string"
      }
    },
    "required": [
      "refund_id",
      "status",
      "amount_minor",
      "currency"
    ],
    "additionalProperties": false
  }
}
```

The refund identifier pattern is fictional. Real identifiers must follow the authoritative banking contract.

### **Modern schema support**

The 2026-07-28 MCP revision expands support for JSON Schema 2020-12. Tool inputs retain an object-root requirement, while output schemas can represent a wider variety of JSON values.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://blog.modelcontextprotocol.io\&sz=32)

Model Context Protocol Blog+1



A provider's model-facing constrained-generation interface may support a narrower schema subset.

An adapter must account for this difference instead of assuming every valid MCP schema can be passed unchanged to every LLM provider.

## **31. Structured tool results**

A successful refund lookup might return:

```
{
  "jsonrpc": "2.0",
  "id": 102,
  "result": {
    "structuredContent": {
      "refund_id": "R-101",
      "status": "PENDING",
      "amount_minor": 12500,
      "currency": "SGD"
    },
    "content": [
      {
        "type": "text",
        "text": "Refund R-101 is pending."
      }
    ],
    "isError": false
  }
}
```

The structured result enables deterministic validation and application processing.

Text content remains potentially useful for human or model interpretation.

If the structured and textual representations disagree, the application should apply an explicit conflict policy rather than arbitrarily trusting one representation.

### **Required validation layers**

| Layer               | Example                                         |
| ------------------- | ----------------------------------------------- |
| Protocol validation | Valid JSON-RPC response and correlation ID      |
| Schema validation   | Required output properties exist                |
| Semantic validation | Refund status and amount are legitimate         |
| Resource identity   | Returned refund matches requested refund        |
| Tenant isolation    | Record belongs to the authorized tenant         |
| Provenance          | Result originated from the approved integration |
| Freshness           | Evidence remains applicable                     |
| Data minimization   | Only necessary information reaches the model    |

An output schema is not a complete business-validation specification.

## **32. MCP error handling**

Consider three different failure layers.

| Failure layer     | Example                                 | Recovery                                 |
| ----------------- | --------------------------------------- | ---------------------------------------- |
| HTTP transport    | Authentication failure or timeout       | Apply transport and authorization policy |
| JSON-RPC protocol | Unsupported method or malformed request | Correct protocol behavior                |
| Tool execution    | Backend business operation fails        | Interpret structured tool error          |

### **Illustrative protocol error**

```
{
  "jsonrpc": "2.0",
  "id": 102,
  "error": {
    "code": -32602,
    "message": "Invalid params"
  }
}
```

### **Illustrative tool execution error**

```
{
  "jsonrpc": "2.0",
  "id": 102,
  "result": {
    "content": [
      {
        "type": "text",
        "text": "Refund status is temporarily unavailable."
      }
    ],
    "isError": true
  }
}
```

A tool execution failure may be a successful transport and protocol exchange.

Therefore, HTTP 200 alone is not a sufficient success criterion.

# **Part VII — Tool Contract Versioning**

## **33. Why protocol versioning and tool versioning are different**

MCP defines the communication protocol between clients and servers.

However, an individual banking tool has its own business contract, which can evolve independently.

| Version dimension            | Example            | Responsibility                       |
| ---------------------------- | ------------------ | ------------------------------------ |
| MCP protocol version         | `2026-07-28`       | Communication semantics              |
| MCP SDK version              | Python SDK v2      | Implementation library compatibility |
| Server software version      | `2.3.0`            | Deployed service implementation      |
| Tool contract version        | `refund-status-v1` | Input, output and business semantics |
| Backend API version          | `/api/v3/refunds`  | Underlying service interface         |
| Authorization policy version | `refund-policy-v7` | Applicable execution authority       |
| Model configuration version  | `investigation-v4` | Model-facing execution behavior      |

Upgrading the MCP SDK does not necessarily require changing the refund business contract.

Similarly, a refund contract can introduce a breaking change without changing the MCP protocol version.

A professional integration manages these version dimensions independently.

## **34. Understanding backward compatibility**

Backward compatibility means that an existing consumer can continue operating correctly with a newer implementation.

Consider the original refund contract.

### **Version 1**

```
{
  "refund_id": "R-101",
  "status": "PENDING",
  "amount_minor": 12500,
  "currency": "SGD"
}
```

### **Version 2 candidate — additional information**

```
{
  "refund_id": "R-101",
  "status": "PENDING",
  "amount_minor": 12500,
  "currency": "SGD",
  "updated_at": "2026-11-28T10:00:00Z"
}
```

Adding an optional response field is often compatible with tolerant consumers.

However, our earlier output schema specifies:

```
{
  "additionalProperties": false
}
```

An existing consumer validating against that closed schema would reject the new field.

Consequently, even an additive change can be breaking under a strict contract.

### **Version 3 candidate — renamed properties**

```
{
  "reference": "R-101",
  "state": "PROCESSING",
  "amount": 125.00
}
```

This introduces several breaking changes:

- Renames the refund identifier.
- Changes the status field.
- Introduces different status semantics.
- Changes monetary representation.
- Removes explicit currency.

An existing client cannot safely interpret this response without a compatible translation.

## **35. Tool-contract compatibility matrix**

| Change                                        | Compatibility assessment                     |
| --------------------------------------------- | -------------------------------------------- |
| Correct a spelling mistake in description     | Usually structurally compatible              |
| Change description to suggest different usage | Potential model-behavior regression          |
| Add optional input                            | Usually compatible                           |
| Add required input                            | Generally breaking                           |
| Remove accepted input property                | Potentially breaking                         |
| Narrow accepted input values                  | Breaking for previously valid requests       |
| Widen accepted input values                   | May require security and semantic review     |
| Add optional output property                  | Depends on consumer tolerance                |
| Remove required output property               | Breaking                                     |
| Change property type                          | Breaking                                     |
| Introduce new status enum                     | Potentially breaking                         |
| Change currency or measurement units          | Semantically breaking                        |
| Change read operation into write              | Security-critical breaking change            |
| Change resource authorization requirements    | Requires explicit policy review              |
| Replace authoritative data source             | Requires provenance and quality verification |

### **Three kinds of compatibility**

**Structural compatibility**\
Can the existing client parse and validate the new request or response?

**Semantic compatibility**\
Does the operation still have the same business meaning and produce equivalent outcomes?

**Behavioral compatibility**\
Does Claude still discover, select and invoke the tool correctly under representative scenarios?

Traditional API integrations primarily emphasize structural and semantic compatibility.

AI tool integrations must also evaluate model behavior.

For example, changing a tool description may preserve JSON Schema compatibility but significantly reduce Claude's ability to select the correct capability.

## **36. The semantic breaking-change problem**

Suppose the refund service originally defines:

```
COMPLETED = Funds successfully settled to the customer.
```

A new backend version changes the definition:

```
COMPLETED = Refund instruction accepted for processing.
```

The returned JSON remains identical:

```
{
  "refund_id": "R-101",
  "status": "COMPLETED"
}
```

Every structural schema test may pass.

However, the business meaning has changed significantly.

Claude might tell the customer that the funds have been returned when the payment is actually still being processed.

### **Required engineering controls**

| Control             | Responsibility                                     |
| ------------------- | -------------------------------------------------- |
| Domain glossary     | Establish authoritative terminology                |
| Semantic contract   | Define the meaning of business states              |
| Backend adapter     | Translate backend states into stable domain states |
| Acceptance fixtures | Verify expected interpretation                     |
| Integration testing | Confirm actual backend behavior                    |
| Agent evaluation    | Verify user-facing explanations                    |

Schema compatibility is necessary, but semantic compatibility is equally important.

## **37. Tool-contract versioning strategies**

There are several valid approaches to managing tool evolution.

### **Strategy A — In-place compatible evolution**

Keep the same tool name and evolve its implementation within the established compatibility contract.

```
get_refund_status
```

This is appropriate when the changes are demonstrably compatible.

### **Strategy B — Explicitly versioned tools**

Expose distinct tool names for incompatible contracts.

```
get_refund_status_v1
get_refund_status_v2
```

Existing consumers continue using version 1 while newer consumers migrate to version 2.

### **Strategy C — Versioned service endpoints**

Expose different approved MCP endpoints.

```
https://mcp.bank.example/v1/mcp
https://mcp.bank.example/v2/mcp
```

This can be useful when multiple tool contracts change together.

### **Strategy D — Stable facade with versioned backend adapters**

Keep the model-facing contract unchanged while adapting different backend versions internally.

\#chatgpt-mermaid-\_r_8f9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8f9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8f9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8f9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8f9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8f9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8f9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8f9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8f9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8f9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8f9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8f9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8f9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8f9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8f9\_ p{margin:0;}#chatgpt-mermaid-\_r_8f9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8f9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8f9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8f9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8f9\_ .label text,#chatgpt-mermaid-\_r_8f9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8f9\_ .node rect,#chatgpt-mermaid-\_r_8f9\_ .node circle,#chatgpt-mermaid-\_r_8f9\_ .node ellipse,#chatgpt-mermaid-\_r_8f9\_ .node polygon,#chatgpt-mermaid-\_r_8f9\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8f9\_ .rough-node .label text,#chatgpt-mermaid-\_r_8f9\_ .node .label text,#chatgpt-mermaid-\_r_8f9\_ .image-shape .label,#chatgpt-mermaid-\_r_8f9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8f9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8f9\_ .rough-node .label,#chatgpt-mermaid-\_r_8f9\_ .node .label,#chatgpt-mermaid-\_r_8f9\_ .image-shape .label,#chatgpt-mermaid-\_r_8f9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8f9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8f9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8f9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8f9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8f9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8f9\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8f9\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8f9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8f9\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8f9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8f9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8f9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8f9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8f9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8f9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8f9\_ .icon-shape,#chatgpt-mermaid-\_r_8f9\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8f9\_ .icon-shape p,#chatgpt-mermaid-\_r_8f9\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8f9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8f9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8f9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8f9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8f9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8f9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8f9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8f9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8f9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8f9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8f9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8f9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8f9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8f9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8f9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8f9\_ .node rect,#chatgpt-mermaid-\_r_8f9\_ .node circle,#chatgpt-mermaid-\_r_8f9\_ .node ellipse,#chatgpt-mermaid-\_r_8f9\_ .node polygon,#chatgpt-mermaid-\_r_8f9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8f9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8f9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8f9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8f9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8f9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Stable get_refund_statuscontractApproved toolimplementationConfigured backend versionLegacy adapterModern adapterNormalized domain resultStable output contractv1v2

### **Architecture comparison**

| Strategy             | Advantage                       | Limitation                               |
| -------------------- | ------------------------------- | ---------------------------------------- |
| In-place evolution   | Simple discovery                | Requires strong compatibility discipline |
| Versioned tool names | Explicit consumer choice        | Enlarges tool catalogs                   |
| Versioned endpoints  | Strong service-level separation | Additional deployment overhead           |
| Stable facade        | Reduces model-facing changes    | Requires reliable semantic translation   |

For the banking refund scenario, a stable domain facade is a useful starting point.

Introduce a new model-facing tool version when the business capability genuinely changes in an incompatible way.

## **38. Contract pinning and fingerprinting**

An enterprise agent runtime should avoid silently changing its effective tool contracts halfway through a durable execution.

A proposed internal registry record might contain:

```
{
  "server_identity": "bank-refunds",
  "server_endpoint": "https://mcp.bank.example/mcp",
  "tool_name": "get_refund_status",
  "contract_version": "1.0.0",
  "descriptor_fingerprint": "sha256:example",
  "required_scope": "refund:read",
  "side_effect": "read_only",
  "approval_status": "approved"
}
```

This is an illustrative application registry record, not an official MCP descriptor schema.

### **Application-level fingerprint**

```
import jsonfrom hashlib import sha256def fingerprint(descriptor):    canonical = json.dumps(        descriptor,        sort_keys=True,        separators=(",", ":"),        ensure_ascii=False    )    return sha256(        canonical.encode("utf-8")    ).hexdigest()
```

The fingerprint detects differences in the selected serialized descriptor representation.

It does not prove:

- Backend implementation equivalence.
- Semantic compatibility.
- Correct authorization enforcement.
- Server identity.
- Absence of malicious behavior.

A signed or otherwise trusted registration process is still required.

### **Mid-run contract change**

\#chatgpt-mermaid-\_r_8fr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8fr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8fr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8fr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8fr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8fr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8fr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8fr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8fr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8fr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8fr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8fr\_ p{margin:0;}#chatgpt-mermaid-\_r_8fr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fr\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fr\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8fr\_ .label text,#chatgpt-mermaid-\_r_8fr\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fr\_ .node rect,#chatgpt-mermaid-\_r_8fr\_ .node circle,#chatgpt-mermaid-\_r_8fr\_ .node ellipse,#chatgpt-mermaid-\_r_8fr\_ .node polygon,#chatgpt-mermaid-\_r_8fr\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8fr\_ .rough-node .label text,#chatgpt-mermaid-\_r_8fr\_ .node .label text,#chatgpt-mermaid-\_r_8fr\_ .image-shape .label,#chatgpt-mermaid-\_r_8fr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8fr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8fr\_ .rough-node .label,#chatgpt-mermaid-\_r_8fr\_ .node .label,#chatgpt-mermaid-\_r_8fr\_ .image-shape .label,#chatgpt-mermaid-\_r_8fr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8fr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8fr\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fr\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fr\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8fr\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8fr\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8fr\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8fr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8fr\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8fr\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8fr\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fr\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8fr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8fr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8fr\_ .icon-shape,#chatgpt-mermaid-\_r_8fr\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8fr\_ .icon-shape p,#chatgpt-mermaid-\_r_8fr\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8fr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8fr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8fr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8fr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8fr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8fr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8fr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8fr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8fr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8fr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8fr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8fr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8fr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8fr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8fr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8fr\_ .node rect,#chatgpt-mermaid-\_r_8fr\_ .node circle,#chatgpt-mermaid-\_r_8fr\_ .node ellipse,#chatgpt-mermaid-\_r_8fr\_ .node polygon,#chatgpt-mermaid-\_r_8fr\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8fr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8fr\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8fr\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8fr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8fr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Resume existing agent runLoad pinned tool contractInspect current approvedserver descriptorCompatible contractavailable?Continue within pinnedsemanticsApproved migration exists?Validate migration and recordevidenceBlock execution or escalateYesNoYesNo

An incompatible discovery result should not automatically replace an approved pinned contract.

Equally, a pinned configuration must not override current authorization revocation or emergency security policy.

## **39. Tool catalog changes and cache implications**

Recall Lesson 1.6: changing eagerly loaded tool definitions can affect model prompt-cache reuse.

Frequent remote MCP catalog changes introduce several potential problems.

| Impact                     | Explanation                                                    |
| -------------------------- | -------------------------------------------------------------- |
| Cache instability          | Changed tool descriptions or schemas may alter cached prefixes |
| Model-selection regression | New or modified tools compete for selection                    |
| Security exposure          | Newly discovered capabilities may exceed approved scope        |
| Durable recovery failure   | Existing runs may no longer find compatible tools              |
| Evaluation drift           | Historical test results may refer to outdated contracts        |

A professional catalog-management architecture combines stable naming, selective discovery, version pinning, controlled refresh and independent compatibility verification.

Caching should never take precedence over security revocation or mandatory contract corrections.

# **Part VIII — Practical Implementation**

## **40. Building a governed MCP tool-handler core**

We will now implement the deterministic business-authorization and validation layer that a remote MCP server could use.

The demonstration is deliberately independent of a particular MCP SDK so that the core security and domain behavior can be tested separately from transport and OAuth infrastructure.

### **Step 1 — Define the trusted principal**

```
from dataclasses import dataclass@dataclass(frozen=True)class Principal:    tenant: str    scopes: frozenset    resources: frozensetclass Denied(Exception):    pass
```

The principal must originate from independently validated identity and authorization middleware.

It must never be constructed directly from Claude-generated arguments.

### **Step 2 — Validate input and resource authority**

```
def lookup(principal, args, backend):    if (        type(args) is not dict        or set(args) != {"refund_id"}        or type(args["refund_id"]) is not str    ):        raise ValueError("input")    refund_id = args["refund_id"]    if (        "refund:read" not in principal.scopes        or refund_id not in principal.resources    ):        raise Denied()
```

This establishes two independent requirements:

- The request must satisfy the application input contract.
- The principal must possess capability and resource authority.

The backend is not contacted before these checks succeed.

### **Step 3 — Execute and validate the backend result**

Continue the `lookup` function:

```
    record = backend(        principal.tenant,        refund_id    )    if (        record.get("tenant") != principal.tenant        or record.get("refund_id") != refund_id        or record.get("status") not in {            "PENDING",            "COMPLETED",            "FAILED"        }        or type(            record.get("amount_minor")        ) is not int        or record["amount_minor"] < 0        or record.get("currency") != "SGD"    ):        raise ValueError("output")
```

The validator verifies that the returned resource corresponds to the authorized request.

It also checks selected financial and business-state constraints.

### **Step 4 — Minimize the returned data**

Complete the function:

```
    return {        key: record[key]        for key in (            "refund_id",            "status",            "amount_minor",            "currency"        )    }
```

The tool handler does not automatically expose every backend property.

### **Complete execution boundary**

\#chatgpt-mermaid-\_r_8gq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8gq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8gq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8gq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8gq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8gq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8gq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8gq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8gq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8gq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8gq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8gq\_ p{margin:0;}#chatgpt-mermaid-\_r_8gq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8gq\_ .label text,#chatgpt-mermaid-\_r_8gq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gq\_ .node rect,#chatgpt-mermaid-\_r_8gq\_ .node circle,#chatgpt-mermaid-\_r_8gq\_ .node ellipse,#chatgpt-mermaid-\_r_8gq\_ .node polygon,#chatgpt-mermaid-\_r_8gq\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8gq\_ .rough-node .label text,#chatgpt-mermaid-\_r_8gq\_ .node .label text,#chatgpt-mermaid-\_r_8gq\_ .image-shape .label,#chatgpt-mermaid-\_r_8gq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8gq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8gq\_ .rough-node .label,#chatgpt-mermaid-\_r_8gq\_ .node .label,#chatgpt-mermaid-\_r_8gq\_ .image-shape .label,#chatgpt-mermaid-\_r_8gq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8gq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8gq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8gq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8gq\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8gq\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8gq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8gq\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8gq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8gq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8gq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8gq\_ .icon-shape,#chatgpt-mermaid-\_r_8gq\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8gq\_ .icon-shape p,#chatgpt-mermaid-\_r_8gq\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8gq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8gq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8gq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8gq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8gq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8gq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8gq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8gq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8gq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8gq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8gq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8gq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8gq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8gq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8gq\_ .node rect,#chatgpt-mermaid-\_r_8gq\_ .node circle,#chatgpt-mermaid-\_r_8gq\_ .node ellipse,#chatgpt-mermaid-\_r_8gq\_ .node polygon,#chatgpt-mermaid-\_r_8gq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8gq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8gq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8gq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8gq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MCP HTTP requestOAuth token verificationmiddlewareTrusted principalProtocol and schemavalidationGoverned refund handlerCapability and resourceauthorizationBackend lookupResponse validationOutput minimizationMCP result serialization

Only the governed refund-handler core is implemented in the example above.

The HTTP middleware, real token verification, MCP protocol serialization and deployment infrastructure remain separate implementation responsibilities.

## **41. Synthetic banking backend**

```
principal = Principal(    tenant="A",    scopes=frozenset({        "refund:read"    }),    resources=frozenset({        "R-101"    }))record = {    "tenant": "A",    "refund_id": "R-101",    "status": "PENDING",    "amount_minor": 12500,    "currency": "SGD",    "private": "restricted information"}def backend(tenant, refund_id):    return record.copy()
```

Execute an authorized request:

```
result = lookup(    principal,    {"refund_id": "R-101"},    backend)print(result)
```

Expected result:

```
{
  "refund_id": "R-101",
  "status": "PENDING",
  "amount_minor": 12500,
  "currency": "SGD"
}
```

The internal confidential field is excluded from the model-facing result.

The synthetic backend deliberately does not implement its own resource authorization. In a production banking service, independent backend enforcement remains necessary.

## **42. Positive and negative verification**

### **Positive test — permitted refund lookup**

```
result = lookup(    principal,    {"refund_id": "R-101"},    backend)assert result["refund_id"] == "R-101"assert result["status"] == "PENDING"assert "private" not in result
```

### **Negative test — unauthorized refund**

```
try:    lookup(        principal,        {"refund_id": "R-202"},        backend    )except Denied:    passelse:    raise AssertionError(        "Unauthorized refund accepted"    )
```

### **Negative test — model-supplied tenant identity**

```
try:    lookup(        principal,        {            "refund_id": "R-101",            "tenant": "B"        },        backend    )except ValueError:    passelse:    raise AssertionError(        "Untrusted identity accepted"    )
```

### **Negative test — incorrect backend response**

```
def incorrect_backend(tenant, refund_id):    return {        **record,        "tenant": "B"    }try:    lookup(        principal,        {"refund_id": "R-101"},        incorrect_backend    )except ValueError:    passelse:    raise AssertionError(        "Cross-tenant result accepted"    )
```

These tests establish selected deterministic security properties independently of the model and MCP transport.

## **43. Actual executed verification**

I executed 11 local scenarios against an equivalent implementation of the displayed refund handler.

Scenarios executed

# **11**

Passed

# **11**

Failed

# **0**

**Authorized execution**

Valid lookup returns approved output without confidential internal field

**Pre-dispatch validation and authorization**

Unassigned refund resource denied

Missing read scope denied

Unexpected tenant argument rejected

Incorrect refund identifier type rejected

**Backend response validation**

Mismatched tenant rejected

Mismatched refund identity rejected

Unsupported refund status rejected

Boolean amount rejected

Negative monetary amount rejected

Unexpected currency rejected

Actual local Python verification using synthetic principal information and backend records.

### **Observed console output**

```
11 scenarios passed
```

The verification also confirmed that the four invalid-input and unauthorized-request scenarios did not reach the backend.

### **Verification limitations**

| Verified locally                       | Not established                             |
| -------------------------------------- | ------------------------------------------- |
| Trusted-principal contract consumption | Real authentication                         |
| Capability-scope checks                | Cryptographic token validation              |
| Resource authorization                 | Distributed enterprise IAM                  |
| Pre-dispatch rejection                 | Actual MCP HTTP middleware                  |
| Response identity validation           | Real banking API compatibility              |
| Output minimization                    | Comprehensive sensitive-data classification |

The implementation does not validate JWT signatures, issuer metadata, expiration or audience. It assumes that a trusted principal has already been established.

It also lacks complete malformed-response handling, timeout normalization, concurrent execution protection and actual MCP serialization.

No live remote MCP server, OAuth flow or Claude API connection was executed.

# **Part IX — Production Deployment and Reliability**

## **44. Secure remote MCP deployment architecture**

A production remote MCP server should be treated as a governed enterprise API service.

Conceptual deployment architecture. Logical security controls may be implemented in different service layers, but their enforcement must not disappear.

### **Deployment responsibilities**

| Component            | Responsibility                                 |
| -------------------- | ---------------------------------------------- |
| Network ingress      | TLS termination and approved endpoint exposure |
| Identity middleware  | Verify access credentials                      |
| MCP protocol handler | Validate protocol messages and version         |
| Tool registry        | Resolve approved capability contracts          |
| Policy service       | Establish current operation authority          |
| Backend adapter      | Communicate with authoritative systems         |
| Secret manager       | Protect credentials and support rotation       |
| Telemetry            | Record security and operational evidence       |
| Deployment pipeline  | Verify compatibility and controlled rollout    |

## **45. Applying resilience patterns to remote MCP**

The mechanisms from Lessons 2.2 and 2.3 apply directly to MCP.

| Failure or constraint                | Appropriate mechanism                          |
| ------------------------------------ | ---------------------------------------------- |
| Remote server becomes slow           | Timeout and deadline propagation               |
| Temporary transport failure          | Bounded retry where safe                       |
| Repeated service failures            | Dependency-scoped circuit breaker              |
| One MCP server exhausts connections  | Bulkhead isolation                             |
| Excessive tool-call demand           | Rate limiting and admission control            |
| Catalog retrieval repeatedly fails   | Controlled cache or approved degraded behavior |
| Authorization service unavailable    | Fail closed for protected operations           |
| Consequential tool outcome uncertain | Authoritative reconciliation                   |
| Incompatible contract detected       | Reject or approved migration                   |

### **Important retry distinction**

A JSON-RPC request ID correlates the request with its response.

It does not automatically make the operation idempotent.

Likewise, reconnecting to a remote MCP server after a timeout does not establish whether an earlier financial operation completed.

Consequential operations still need stable business-operation identities and authoritative recovery contracts.

## **46. MCP discovery caching and authorization freshness**

Caching the results of `tools/list` can reduce repeated network calls and unnecessary discovery work.

However, cached discovery information may become stale.

### **Example application policy**

```
discovery_cache:
  ttl_seconds: 300

  scope:
    - server_identity
    - protocol_version
    - authorization_context
    - catalog_version

  invalidate_on:
    - approved_catalog_change
    - authorization_scope_change
    - server_identity_change
    - incompatible_descriptor
```

This is an illustrative application policy rather than an MCP standard configuration.

Do not share a privileged tool catalog with a less-privileged caller merely because both callers use the same MCP endpoint.

Where discovery results vary according to caller authority, the cache boundary must preserve that distinction.

### **What can and cannot be cached**

| Information                         | Caching consideration                            |
| ----------------------------------- | ------------------------------------------------ |
| Stable approved tool descriptors    | Suitable with version and invalidation controls  |
| Protocol compatibility observations | Suitable with deployment-aware invalidation      |
| Public capability metadata          | Suitable under applicable trust policy           |
| Principal-specific tool eligibility | Requires authorization-scoped caching            |
| Resource authorization decision     | Requires defined freshness and revocation policy |
| Current financial status            | Requires explicit business freshness contract    |
| Approval for financial execution    | Must remain operation-specific and valid         |

A cached authorization decision cannot automatically override a newly revoked permission.

## **47. Production observability**

Remote MCP introduces distributed execution boundaries.

A useful telemetry architecture should correlate application runs, model tool requests, MCP calls and backend operations.

### **Illustrative event**

```
{
  "event": "mcp_tool_invocation_completed",
  "run_id": "run-101",
  "invocation_id": "invocation-001",
  "server": "bank-refunds",
  "protocol_version": "2026-07-28",
  "tool_name": "get_refund_status",
  "contract_version": "1.0.0",
  "authorization": "allowed",
  "input_validation": "passed",
  "output_validation": "passed",
  "duration_ms": 420,
  "attempt": 1,
  "outcome": "success"
}
```

This is illustrative telemetry, not an actual remote invocation.

### **Correlation identities**

| Identity                  | Responsibility                 |
| ------------------------- | ------------------------------ |
| Agent run ID              | Complete AI task               |
| Model tool-use ID         | Provider tool-call correlation |
| Application invocation ID | Internal execution attempt     |
| JSON-RPC request ID       | MCP protocol correlation       |
| Distributed trace ID      | Cross-service observability    |
| Backend request ID        | Dependency diagnostics         |
| Business operation ID     | Logical external effect        |

These identities should be correlated where appropriate, but they should not be conflated.

### **Recommended metrics**

| Metric                          | Operational insight                 |
| ------------------------------- | ----------------------------------- |
| MCP connection failure rate     | Network and endpoint health         |
| Authentication failure rate     | Credential and configuration issues |
| Invalid-audience rejection rate | Token-routing errors or misuse      |
| Authorization denial rate       | Policy enforcement behavior         |
| Tool discovery latency          | Catalog availability                |
| Contract mismatch rate          | Deployment compatibility issues     |
| Input-validation failure rate   | Model tool-use quality              |
| Output-validation failure rate  | Backend or contract regressions     |
| Tool execution P95 latency      | Integration performance             |
| Retry amplification             | Recovery efficiency                 |
| Unauthorized tool attempts      | Security monitoring                 |
| Catalog change frequency        | Compatibility and cache stability   |
| Unresolved operation outcomes   | Business-integrity risk             |

Never record bearer tokens, refresh tokens or raw authorization headers in ordinary logs.

Sensitive tool arguments and results should also be minimized or protected according to the enterprise logging policy.

# **Part X — Contract Testing and Progressive Migration**

## **48. Multi-layer MCP verification**

| Test layer          | Verification responsibility                     |
| ------------------- | ----------------------------------------------- |
| Unit tests          | Deterministic handler behavior                  |
| Authorization tests | Principal, scope and resource restrictions      |
| Schema tests        | Accepted inputs and expected outputs            |
| Contract tests      | Structural and semantic compatibility           |
| Protocol tests      | Correct behavior across supported MCP revisions |
| Transport tests     | HTTP framing, errors and interruptions          |
| OAuth tests         | Credential issuance, validation and revocation  |
| End-to-end tests    | Host-to-server-to-backend execution             |
| Agent evaluation    | Model tool selection and resulting task quality |
| Security testing    | Injection, token misuse and cross-tenant denial |
| Resilience testing  | Timeout, retry and recovery behavior            |

The MCP Inspector can assist with interactive discovery and invocation troubleshooting.

However, Inspector success does not replace automated authorization tests, contract regression suites or real deployment verification.

## **49. Compatibility testing across protocol and tool versions**

Suppose the organization maintains two client implementations and two refund contracts.

| Client                      | MCP protocol | Supported refund contract |
| --------------------------- | ------------ | ------------------------- |
| Existing banking assistant  | 2025-11-25   | v1                        |
| New investigation assistant | 2026-07-28   | v2                        |

A proposed compatibility matrix could look like this.

| Scenario                      | Legacy client                 | Modern client                         |
| ----------------------------- | ----------------------------- | ------------------------------------- |
| Handshake-era server          | Supported if compatible       | Requires legacy fallback support      |
| Modern-only server            | Not compatible                | Supported                             |
| Dual-era server               | Potentially compatible        | Potentially compatible                |
| Refund contract v1            | Supported                     | Requires v1 implementation            |
| Refund contract v2            | Requires migration or adapter | Supported                             |
| Removed required output field | Reject                        | Reject unless new contract permits it |
| Changed financial semantics   | Requires verification         | Requires verification                 |

This matrix describes expected architectural compatibility, not completed integration tests.

The actual SDK versions, supported transport modes and deployed server behavior must be tested together.

## **50. Progressive contract deployment**

Do not replace every existing MCP client and server simultaneously without a compatibility strategy.

A controlled migration might proceed as follows.

1. **Establish baseline**

   Preserve the existing tool descriptors, semantic contracts, authorization behavior and evaluation results.
2. **Introduce compatible implementation**

   Deploy the new server or adapter alongside the existing contract.
3. **Execute compatibility verification**

   Test supported protocol revisions, schemas, business semantics and security boundaries.
4. **Perform controlled shadow evaluation**

   Compare read-only behavior or use isolated synthetic data. Do not duplicate consequential operations.
5. **Canary selected consumers**

   Route an approved subset of compatible traffic to the new implementation.
6. **Observe acceptance metrics**

   Evaluate tool selection, authorization, errors, latency and business correctness.
7. **Expand or roll back**

   Promote only when the agreed acceptance requirements are satisfied.
8. **Deprecate old contract**

   Retire the previous version only after applicable consumers and durable executions have migrated.

Proposed migration process. Actual rollout percentages, owners and deadlines require project-specific approval.

### **Rollback considerations**

A rollback must account for more than the deployed server binary.

It may also need to restore compatible schemas, tool descriptors, backend adapters, model-facing descriptions and applicable configuration.

Security corrections should not be silently reverted during rollback.

Model and prompt migration strategies will be covered in greater detail in Lesson 2.6.

## **51. Proposed production acceptance matrix**

| ID          | Scenario                                             | Required behavior                                |
| ----------- | ---------------------------------------------------- | ------------------------------------------------ |
| MCP-01      | Supported legacy client connects                     | Complete compatible initialization               |
| MCP-02      | Supported modern request arrives                     | Process per-request protocol metadata            |
| MCP-03      | Unsupported protocol version                         | Return appropriate compatibility error           |
| MCP-04      | Discovery returns paginated results                  | Resolve applicable catalog completely            |
| MCP-05      | Two servers expose the same tool name                | Preserve server-specific identity                |
| AUTH-01     | Valid resource-specific access token                 | Establish trusted principal                      |
| AUTH-02     | Missing or invalid access token                      | Reject protected request                         |
| AUTH-03     | Token signature invalid                              | Reject                                           |
| AUTH-04     | Token issuer untrusted                               | Reject                                           |
| AUTH-05     | Token audience targets another service               | Reject                                           |
| AUTH-06     | Token expired                                        | Reject or initiate approved refresh              |
| AUTH-07     | Required capability scope missing                    | Deny                                             |
| AUTH-08     | Principal lacks resource access                      | Deny before backend lookup                       |
| AUTH-09     | Model supplies privileged identity fields            | Reject untrusted authority                       |
| AUTH-10     | Authorization revoked during delayed execution       | Apply current policy                             |
| SEC-01      | Unapproved tool discovered                           | Do not expose or execute                         |
| SEC-02      | Tool annotations misrepresent side effects           | Apply independent classification                 |
| SEC-03      | OAuth discovery attempts unauthorized network access | Block according to egress policy                 |
| SEC-04      | Untrusted tool content contains instructions         | Preserve instruction trust boundary              |
| SEC-05      | Client supplies token intended for downstream API    | Reject token passthrough                         |
| CONTRACT-01 | Valid input and output                               | Accept according to contract                     |
| CONTRACT-02 | Backend returns another resource                     | Reject response                                  |
| CONTRACT-03 | Backend returns another tenant's data                | Reject response                                  |
| CONTRACT-04 | Output violates declared schema                      | Reject                                           |
| CONTRACT-05 | Required input changes incompatibly                  | Require migration                                |
| CONTRACT-06 | Business status meaning changes                      | Detect semantic incompatibility                  |
| CONTRACT-07 | Pinned descriptor changes                            | Block or approve compatible transition           |
| RES-01      | Remote read operation times out                      | Apply bounded eligible recovery                  |
| RES-02      | Consequential operation outcome uncertain            | Reconcile authoritative state                    |
| RES-03      | Authorization dependency unavailable                 | Fail closed for protected operations             |
| OBS-01      | MCP invocation executes                              | Preserve safe correlation and execution evidence |

The 11 executed Python scenarios cover selected resource-authorization, input-validation and output-validation properties.

The remaining protocol, OAuth, deployment, compatibility and distributed resilience requirements are proposed verification scope, not completed tests.

# **Part XI — Enterprise Architecture Case Study**

## **52. Banking MCP integration platform**

Consider a bank that wants multiple AI applications to access customer-service, refund and compliance capabilities through shared integrations.

A proposed architecture consists of three main layers.

Conceptual banking reference architecture with independent application, MCP server and backend trust boundaries.

### **Architectural choices**

| Concern                       | Proposed decision                                                       |
| ----------------------------- | ----------------------------------------------------------------------- |
| Model integration             | Application-owned MCP clients                                           |
| Remote transport              | Streamable HTTP with verified compatibility                             |
| User-specific operations      | Delegated resource-specific authority                                   |
| Background service operations | Scoped workload identity                                                |
| Tool exposure                 | Default-deny allowlist                                                  |
| Tool registration             | Versioned approved contracts                                            |
| Financial execution           | Separate independently governed service                                 |
| Recovery                      | Bounded retries for eligible reads; reconciliation for uncertain writes |
| Output handling               | Structured validation and data minimization                             |
| Deployment                    | Compatibility tests and controlled migration                            |

The selection of an application-owned MCP client is motivated by the mandatory runtime policy requirement and the need for direct invocation control.

It is not a universal recommendation for every Claude application.

## **53. Architecture trade-off analysis**

| Dimension                  | Application-owned client      | Claude-native connector         | Shared enterprise MCP gateway    |
| -------------------------- | ----------------------------- | ------------------------------- | -------------------------------- |
| Application control        | High                          | More provider-mediated          | Depends on gateway contract      |
| Integration code           | More                          | Less                            | Shared across consumers          |
| Tool policy interception   | Directly controllable         | Must be carefully designed      | Can be centralized               |
| Provider coupling          | Lower with adapters           | Higher                          | Depends on consumers             |
| Operational infrastructure | Application responsibility    | Partially provider-managed      | Additional shared infrastructure |
| Data governance            | Architecture-dependent        | Connector-specific restrictions | Gateway and provider dependent   |
| Reuse across applications  | Requires reusable libraries   | Claude-specific                 | High                             |
| Failure domains            | Application and remote server | Provider connector and server   | Gateway plus downstream services |

For smaller applications, a native connector may be entirely appropriate when its capabilities and data-handling characteristics satisfy the requirements.

For highly governed applications, application-owned invocation control may justify the additional implementation complexity.

A centralized MCP gateway becomes attractive when multiple applications genuinely need shared identity enforcement, capacity coordination, server registration and operational evidence.

Do not introduce a gateway solely because MCP supports remote services.

# **Part XII — Applying the Lesson to Our Projects**

## **54. Universal Agent Harness — MCP integration architecture**

Universal Agent Harness should treat MCP as an optional integration protocol, not as the foundation of its entire execution kernel.

Conceptual responsibility mapping that preserves the established product boundaries. Not a repository inspection or approved architecture revision.

### **Responsibility allocation**

| Capability                           | Architectural boundary                |
| ------------------------------------ | ------------------------------------- |
| Normalized tool descriptor           | Kernel contract                       |
| Tool registration                    | Kernel                                |
| Mandatory execution authorization    | Kernel policy gate                    |
| Effective run configuration          | Kernel                                |
| Execution budgets                    | Kernel                                |
| MCP discovery and invocation         | Optional MCP integration              |
| MCP protocol negotiation             | MCP adapter                           |
| Streamable HTTP implementation       | MCP client integration                |
| Credential acquisition               | Application or credential integration |
| Token verification                   | Protected MCP server                  |
| Domain-specific authorization        | Application and authoritative service |
| Provider-specific tool serialization | Model adapter                         |
| Contract compatibility evaluation    | Engineering and evaluation tooling    |

### **Critical design rule**

Every MCP tool invocation that is part of a Universal Agent Harness run must preserve the established mandatory tool-policy boundary.

A provider-native mechanism that directly invokes MCP tools without the kernel's required mediation is not automatically compatible with that product contract.

### **Preserve the established baseline**

Universal Agent Harness retains:

- Python-first developer-facing SDK.
- Model-agnostic kernel.
- Exactly 13 public run states.
- Immutable effective configuration pinned per run.
- Mandatory kernel tool policy gate.
- Optional durable execution and recovery.
- No built-in subagents.
- No managed Agent Profile Registry.

MCP protocol errors, transport-session conditions and tool-contract versions do not inherently require additional public run states.

The baseline of 57 development steps, 171 step requirements and 114 POS/NEG acceptance identifiers remains unchanged.

## **55. CoreBase DevFlow — contract-driven MCP engineering**

For CoreBase DevFlow, remote MCP can provide additional engineering capabilities where they are genuinely needed.

Examples might include approved repository services, documentation retrieval, issue tracking or controlled CI/CD integrations.

However, adding MCP integrations is not an objective by itself.

### **Specification-driven workflow**

\#chatgpt-mermaid-\_r_8jd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8jd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8jd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8jd\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8jd\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8jd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8jd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8jd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8jd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8jd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8jd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jd\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8jd\_ p{margin:0;}#chatgpt-mermaid-\_r_8jd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jd\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jd\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8jd\_ .label text,#chatgpt-mermaid-\_r_8jd\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jd\_ .node rect,#chatgpt-mermaid-\_r_8jd\_ .node circle,#chatgpt-mermaid-\_r_8jd\_ .node ellipse,#chatgpt-mermaid-\_r_8jd\_ .node polygon,#chatgpt-mermaid-\_r_8jd\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8jd\_ .rough-node .label text,#chatgpt-mermaid-\_r_8jd\_ .node .label text,#chatgpt-mermaid-\_r_8jd\_ .image-shape .label,#chatgpt-mermaid-\_r_8jd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8jd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8jd\_ .rough-node .label,#chatgpt-mermaid-\_r_8jd\_ .node .label,#chatgpt-mermaid-\_r_8jd\_ .image-shape .label,#chatgpt-mermaid-\_r_8jd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8jd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8jd\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jd\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jd\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8jd\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8jd\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8jd\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8jd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8jd\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8jd\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8jd\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jd\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8jd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8jd\_ .icon-shape,#chatgpt-mermaid-\_r_8jd\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8jd\_ .icon-shape p,#chatgpt-mermaid-\_r_8jd\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8jd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8jd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8jd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8jd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8jd\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8jd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8jd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8jd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8jd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8jd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8jd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8jd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8jd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8jd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8jd\_ .node rect,#chatgpt-mermaid-\_r_8jd\_ .node circle,#chatgpt-mermaid-\_r_8jd\_ .node ellipse,#chatgpt-mermaid-\_r_8jd\_ .node polygon,#chatgpt-mermaid-\_r_8jd\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8jd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8jd\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8jd\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8jd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Engineering capabilityrequirementDefine tool and securitycontractEvaluate existing integrationalternativesDesign approved MCPintegrationDefine positive and negativeacceptance fixturesImplement adapter orintegrationVerify protocol andauthorizationVerify behavioral equivalenceAcceptance satisfied?Publish approvedengineering evidenceRecord defect and remediateYesNo

### **Illustrative engineering artifacts**

| Artifact                 | Responsibility                                    |
| ------------------------ | ------------------------------------------------- |
| Integration requirements | Define why an MCP capability is needed            |
| Tool contract            | Establish input, output and semantic expectations |
| Security contract        | Establish identity, scope and resource controls   |
| Compatibility matrix     | Define supported clients and protocol revisions   |
| Acceptance fixtures      | Specify permitted and prohibited scenarios        |
| Verification evidence    | Record actual execution results                   |

Keep artifacts focused on canonical engineering requirements, design and verification evidence rather than creating permanent files containing informal review discussions.

Continue treating Deep Refactored V4 as the authoritative CoreBase DevFlow baseline.

Additional MCP integration infrastructure should be introduced only where requirements, dependency analysis and behavioral-equivalence verification demonstrate concrete value.

No project repository files were inspected or modified during this lesson.

## **56. Architecture Decision Record**

### **ADR-CCDV-D2-005 — Governed remote MCP integration and versioned tool contracts**

| Field                  | Decision                                                                                                          |
| ---------------------- | ----------------------------------------------------------------------------------------------------------------- |
| Status                 | Proposed instructional decision                                                                                   |
| Context                | Enterprise agents require reusable remote integrations without weakening identity, authorization or compatibility |
| Decision               | Use approved MCP clients, secure remote services and independently enforced tool contracts                        |
| Authentication         | Resource-specific delegated access or approved workload identity                                                  |
| Authorization          | Verify token validity, scope, tenant, resource and business policy                                                |
| Tool exposure          | Default-deny approved capability selection                                                                        |
| Versioning             | Manage protocol, SDK, server and tool-contract versions independently                                             |
| Recovery               | Apply bounded resilience and business-operation reconciliation                                                    |
| Alternatives           | Direct integration adapters, provider-native MCP connector and shared MCP gateway                                 |
| Rationale              | Improve interoperability while preserving deterministic execution controls                                        |
| Evidence               | Eleven local synthetic handler scenarios passed                                                                   |
| Remaining verification | Live OAuth, protocol interoperability, distributed execution, contract migration and production security          |

This ADR is a teaching example, not an approved enterprise architecture decision.

# **Part XIII — CCDV-P Examination Preparation**

## **57. Common engineering anti-patterns**

| Anti-pattern                                                 | Better architecture                                      |
| ------------------------------------------------------------ | -------------------------------------------------------- |
| Assume MCP provides complete application security            | Enforce independent identity and business authorization  |
| Treat every MCP protocol revision as identical               | Verify actual protocol compatibility                     |
| Require an initialization handshake for every modern request | Apply the lifecycle appropriate to the protocol revision |
| Treat stateless protocol as stateless business execution     | Persist required application state independently         |
| Accept a decoded JWT without signature verification          | Use trusted token validation                             |
| Accept tokens intended for other APIs                        | Validate resource audience                               |
| Use ID tokens as MCP access tokens                           | Respect token type and intended purpose                  |
| Forward client tokens blindly to downstream services         | Obtain appropriate downstream credentials                |
| Use privileged service identity for every user operation     | Preserve delegated resource authority                    |
| Assume OAuth scope grants access to every record             | Apply resource-level authorization                       |
| Enable every remotely discovered tool                        | Use approved capability filtering                        |
| Trust `readOnlyHint` as enforcement                          | Independently establish side-effect classification       |
| Route tools using names alone                                | Preserve server and contract identity                    |
| Treat schema validity as semantic correctness                | Verify business meaning                                  |
| Add output fields without checking closed schemas            | Test consumer compatibility                              |
| Silently replace pinned tool contracts                       | Apply explicit compatibility or migration policy         |
| Treat descriptor hashes as implementation proof              | Verify actual behavior                                   |
| Treat MCP session IDs as authentication                      | Validate credentials independently                       |
| Retry every timed-out remote operation                       | Assess operation safety and reconcile ambiguous effects  |
| Assume native connectors satisfy all governance requirements | Verify data handling and mandatory policy boundaries     |

## **58. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                                          | Correct engineering reasoning                                  |
| ---------------------------------------------------------------------- | -------------------------------------------------------------- |
| Multiple AI applications need reusable enterprise integrations         | Consider standardized remote MCP services                      |
| Local MCP process uses standard input/output                           | Recognize stdio transport                                      |
| Remote MCP service communicates over HTTP                              | Consider Streamable HTTP                                       |
| Handshake-era client connects for the first time                       | Perform applicable initialization and capability negotiation   |
| Modern 2026-07-28 client invokes a tool                                | Include required per-request protocol metadata                 |
| Client and server have incompatible protocol versions                  | Select a mutually supported version or reject                  |
| API token has valid signature but wrong audience                       | Reject it                                                      |
| Token contains correct scope but customer record is unauthorized       | Deny resource access                                           |
| Server uses its privileged identity for an unauthorized user's request | Recognize the confused-deputy problem                          |
| Client forwards an unrelated backend access token through MCP          | Reject token passthrough                                       |
| OAuth authorization code may be intercepted                            | Use the appropriate PKCE protection                            |
| Background service requires non-interactive access                     | Evaluate approved workload identity                            |
| New administrative tool appears in remote catalog                      | Default-deny allowlisting prevents automatic exposure          |
| Tool is annotated read-only                                            | Verify actual trusted behavior                                 |
| Two MCP servers expose identical tool names                            | Resolve using server-specific identity                         |
| Backend returns valid JSON for another tenant                          | Reject response                                                |
| Schema remains unchanged but financial status meaning changes          | Detect semantic breaking change                                |
| Tool description changes and Claude selects it incorrectly             | Run behavioral regression evaluation                           |
| Existing durable run encounters an incompatible new tool version       | Preserve pinned semantics or apply approved migration          |
| HTTP request succeeds but tool result indicates error                  | Distinguish transport and tool execution outcomes              |
| MCP server times out during a consequential operation                  | Reconcile authoritative external state                         |
| Native MCP connector reduces application code                          | Still evaluate policy mediation and data eligibility           |
| Local handler tests pass                                               | Continue with real OAuth and protocol integration verification |

## **59. High-value distinctions**

| Do not confuse                                    | Correct distinction                                                |
| ------------------------------------------------- | ------------------------------------------------------------------ |
| MCP host and MCP client                           | Application ownership versus protocol communication                |
| MCP server and backend API                        | Integration interface versus authoritative business system         |
| Protocol version and tool version                 | Communication semantics versus business contract                   |
| Authentication and authorization                  | Identity versus permission                                         |
| OAuth scope and resource permission               | Capability class versus access to a specific record                |
| Access token and ID token                         | Resource access credential versus identity assertion               |
| Audience and issuer                               | Intended recipient versus issuing authority                        |
| JWT decoding and verification                     | Reading claims versus establishing authenticity                    |
| Delegated identity and workload identity          | User authority versus service authority                            |
| Token exchange and token passthrough              | Approved downstream credential acquisition versus blind forwarding |
| Tool discovery and authorization                  | Capability availability versus execution authority                 |
| Tool annotation and enforcement                   | Descriptive metadata versus deterministic policy                   |
| Structured result and structured generation       | Server-produced data versus model-generated output                 |
| Schema compatibility and semantic compatibility   | Data structure versus business meaning                             |
| Descriptor fingerprint and security proof         | Change detection versus trusted behavioral assurance               |
| Stateless protocol and stateless application      | Communication lifecycle versus business persistence                |
| JSON-RPC ID and business operation ID             | Protocol correlation versus logical external effect                |
| Tool-list pinning and implementation immutability | Stable definitions versus actual server behavior                   |

## **60. Official technical references**

| Reference                                                                                                                                        | Learning purpose                                       |
| ------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------ |
| [MCP 2026-07-28 specification announcement](https://blog.modelcontextprotocol.io/posts/2026-07-28/?utm_source=chatgpt.com)                       | Modern stateless architecture and protocol changes     |
| [MCP versioning and compatibility](https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning?utm_source=chatgpt.com)             | Modern and legacy protocol interoperability            |
| [MCP transports](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports?utm_source=chatgpt.com)                               | Transport contracts                                    |
| [MCP authorization](https://modelcontextprotocol.io/specification/2026-07-28/basic/authorization?utm_source=chatgpt.com)                         | OAuth-based remote authorization                       |
| [MCP tools specification](https://modelcontextprotocol.io/specification/2026-07-28/server/tools?utm_source=chatgpt.com)                          | Tool discovery, invocation and schemas                 |
| [MCP security best practices](https://modelcontextprotocol.io/docs/2025-11-25/tutorials/security/security_best_practices?utm_source=chatgpt.com) | Confused-deputy, token passthrough and network threats |
| [Claude MCP connector](https://platform.claude.com/docs/en/agents-and-tools/mcp-connector?utm_source=chatgpt.com)                                | Claude-native remote MCP integration                   |
| [MCP Python SDK](https://py.sdk.modelcontextprotocol.io/?utm_source=chatgpt.com)                                                                 | Python client and server implementations               |
| [RFC 8707 — Resource Indicators](https://www.rfc-editor.org/rfc/rfc8707?utm_source=chatgpt.com)                                                  | Resource-specific OAuth tokens                         |
| [RFC 9728 — Protected Resource Metadata](https://www.rfc-editor.org/rfc/rfc9728?utm_source=chatgpt.com)                                          | Authorization discovery                                |
| [RFC 7636 — PKCE](https://www.rfc-editor.org/rfc/rfc7636?utm_source=chatgpt.com)                                                                 | Authorization-code exchange protection                 |

The protocol-version distinctions, OAuth requirements, MCP tool contracts and Claude connector features were checked against available official documentation as of November 28, 2026.

The banking architecture, registry conventions, migration strategy and project mappings are instructional designs. Eleven deterministic Python scenarios were executed locally, but live Claude integration, OAuth authentication, MCP transport interoperability and production deployment remain unverified.

## **61. Lesson summary**

**Remote MCP architecture**

Separate agent hosts, protocol clients, integration servers and authoritative business services.

**Protocol compatibility**

Support the correct legacy or modern lifecycle for the deployed client and server.

**Streamable HTTP**

Communicate through standardized remote transport contracts.

**OAuth authorization**

Obtain and validate resource-specific access credentials.

**Trusted identity**

Establish user or workload authority independently of model-generated arguments.

**Audience validation**

Reject tokens issued for unintended resources.

**Confused-deputy prevention**

Prevent privileged integrations from exceeding the caller's legitimate authority.

**Tool trust**

Apply approved discovery, registration and independent side-effect classification.

**Versioned contracts**

Preserve structural, semantic and behavioral compatibility.

**Controlled migration**

Introduce changes using compatibility tests and progressive deployment.

**Production verification**

Test protocol behavior, security, resilience and actual business outcomes.

### **Final professional developer decision rule**

**Establish server trust → Select compatible protocol → Obtain resource-specific credentials → Validate identity → Discover approved capabilities → Resolve pinned tool contracts → Validate arguments → Enforce resource authorization → Execute through controlled adapters → Validate and minimize results → Record execution evidence → Verify compatibility before evolution.**

The most important principles to retain:

**MCP interoperability ≠ security.**

**Authentication ≠ authorization.**

**OAuth scope ≠ resource permission.**

**Tool discovery ≠ execution authority.**

**Protocol compatibility ≠ business-contract compatibility.**

**Schema validity ≠ semantic correctness.**

**Stateless MCP ≠ stateless business execution.**

The purpose of a professional remote MCP architecture is to provide reusable capabilities without transferring unrestricted authority to the model or weakening enterprise integration boundaries.

# **CCDV-P learning progress**

**Overall curriculum**

# **15/54 · 27.8%**

**Phase 0 — Developer Foundations**

4/4 completed

**Domain 1 — Advanced Agent Architecture**

6/6 completed

**Domain 2 — Production Integration**

5/7 · 71.4%

2.1 — Production Tool Integration and Contract Design

2.2 — Timeouts, Retries, Circuit Breakers and Recovery

2.3 — Rate Limits, Token Throughput, Queues and Backpressure

2.4 — Batch Pipelines, Tenant Quotas and Capacity Planning

2.5 — Remote MCP, Authentication and Tool Contract Versioning

2.6 — Model/Prompt Migration, Platform Parity and Progressive Delivery

2.7 — Production RAG, Agentic Search and Grounding Diagnostics

Progress represents completed instructional walkthroughs, not independently demonstrated certification proficiency.

**Lesson 2.5 complete.**

## **Next: Lesson 2.6 — Model/Prompt Migration, Platform Parity and Progressive Delivery**

We will cover:

- Model version migration and deprecation.
- Prompt compatibility across Claude models.
- Claude API, Amazon Bedrock, Google Cloud Vertex AI and other deployment-platform differences.
- Provider adapter and capability-matrix design.
- Model and prompt configuration versioning.
- Baseline and candidate evaluation.
- Shadow execution and differential testing.
- Canary deployments and progressive traffic allocation.
- Quality, security, cost and latency release gates.
- Rollback and migration of durable agent executions.
- Enterprise model-release governance.
- Practical migration-controller design.
