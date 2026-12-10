---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 3.1 — Distributed Agent and Tool Tracing**

**CCDV-P · Domain 3 — Observability and Production Monitoring · Lesson 18/54**

**Core principle:** A production AI agent must be observable as a complete execution system, not merely as a collection of model API requests.

When a conventional application fails, developers can often inspect an exception, application log or database transaction. When an AI agent fails, the cause may involve model reasoning behavior, context assembly, tool selection, retrieval, authorization, external dependencies, retries or orchestration.

Distributed tracing connects these activities into a coherent execution record so that engineers can understand what happened, where it happened and which component contributed to the final outcome.

This lesson establishes the observability foundation for the remaining lessons in Domain 3.

## **1. Lesson objectives**

| Competency                    | Engineering outcome                                |
| ----------------------------- | -------------------------------------------------- |
| Observability fundamentals    | Understand system behavior from execution evidence |
| Logs, metrics and traces      | Select appropriate instrumentation mechanisms      |
| OpenTelemetry                 | Establish vendor-neutral instrumentation           |
| Trace and span architecture   | Represent distributed agent execution              |
| Context propagation           | Correlate execution across service boundaries      |
| Model invocation tracing      | Observe Claude requests and responses              |
| Tool execution tracing        | Diagnose authorization and dependency behavior     |
| Parallel execution            | Represent concurrent agent activities              |
| Streaming instrumentation     | Measure time to first token and completion         |
| MCP tracing                   | Correlate remote tool invocations                  |
| Retry and recovery tracing    | Preserve logical operations and physical attempts  |
| Durable execution             | Observe resumed and asynchronous workflows         |
| Privacy-aware instrumentation | Prevent sensitive information leakage              |
| Production diagnostics        | Identify latency, reliability and quality failures |

Our main scenario is an enterprise banking investigation assistant that uses Claude, remote MCP tools, authoritative transaction APIs and permission-aware RAG.

# **Part I — Observability Fundamentals**

## **2. Why AI agents need observability**

Consider an employee submitting the following request:

> Investigate refund R-101 and explain why it has not been completed.

The agent may need to perform several operations:

1. Resolve the employee's authorization.
2. Retrieve the refund record.
3. Retrieve the associated transaction.
4. Search the applicable refund policy.
5. Analyze the retrieved evidence.
6. Validate the answer.
7. Return the investigation result.

Suppose the entire request takes 18 seconds and returns an incomplete answer.

Without execution-level observability, the development team cannot readily determine whether the problem originated from Claude, an MCP server, a banking API, knowledge retrieval or the agent runtime.

**Without distributed tracing**

**With distributed tracing**

Authorization

**0.3 s**

First Claude invocation

**2.1 s**

Refund API

**1.2 s**

Transaction API and retries

**10.4 s**

Policy retrieval

**0.8 s**

Final Claude invocation

**2.9 s**

Output validation

**0.3 s**

Hypothetical sequential execution totaling 18 seconds. The transaction dependency is the largest observed latency contributor.

The solution may be improving the transaction API integration rather than replacing Claude with a faster model.

**Observability enables evidence-based engineering decisions.**

## **3. Monitoring versus observability**

These terms are related but not identical.

| Monitoring                                | Observability                                           |
| ----------------------------------------- | ------------------------------------------------------- |
| Detects predefined conditions             | Helps investigate internal system behavior              |
| Answers whether a known problem exists    | Helps determine why a problem occurred                  |
| Uses dashboards and alerts                | Uses correlated execution evidence                      |
| Example: P95 latency exceeds five seconds | Example: identify which tool retries caused the latency |

Monitoring tells the team that something is wrong.

Observability provides the evidence needed to investigate the problem.

A mature production AI platform needs both.

## **4. The principal observability signals**

**Logs**

Detailed records of individual occurrences, errors and decisions.

What happened?

**Metrics**

Aggregated numerical measurements over time.

How often, how much or how long?

**Traces**

Correlated operations representing execution across components.

Where did the request travel?

**Events**

Discrete occurrences such as authorization decisions and retries.

What significant transition occurred?

Events can be represented within traces or structured logs rather than requiring a separate telemetry infrastructure.

### **Banking example**

| Signal     | Example                                              |
| ---------- | ---------------------------------------------------- |
| Log        | Refund dependency timed out                          |
| Metric     | Refund API timeout rate is 4%                        |
| Trace      | Refund lookup consumed 8 seconds of an investigation |
| Span event | Retry attempt scheduled after transient failure      |

These signals should complement each other.

A trace can identify an affected request, a log can provide failure details, and a metric can establish whether the failure is isolated or widespread.

# **Part II — Distributed Tracing Fundamentals**

## **5. What is a trace?**

A trace represents a correlated set of operations that contribute to a distributed execution.

For an AI agent, a trace might contain the original application request, context assembly, model invocations, tool calls, retrieval operations and final validation.

Each individual operation is represented by a **span**.

Illustrative span hierarchy. The trace describes actual instrumented execution, not the model's private reasoning.

A trace is not simply a sequential list of log messages.

It preserves relationships between operations, including nested execution, concurrent activity and cross-service calls.

## **6. Anatomy of a span**

A span represents one named operation with timing information, execution context and associated evidence.

### **Illustrative span record**

```
{
  "name": "execute_tool get_refund_status",
  "trace_id": "4bf92f3577b34da6a3ce929d0e0e4736",
  "span_id": "00f067aa0ba902b7",
  "parent_span_id": "b7ad6b7169203331",
  "kind": "INTERNAL",
  "duration_ms": 420,
  "status": "UNSET",
  "attributes": {
    "gen_ai.tool.name": "get_refund_status",
    "app.tool.contract_version": "1.0.0",
    "app.authorization.outcome": "allowed"
  }
}
```

This is a simplified representation, not the complete OTLP serialization format.

| Span property            | Purpose                                                 |
| ------------------------ | ------------------------------------------------------- |
| Name                     | Identify the operation                                  |
| Trace ID                 | Identify the associated distributed trace               |
| Span ID                  | Identify this particular operation                      |
| Parent span ID           | Establish the hierarchical relationship                 |
| Start and end timestamps | Measure operation timing                                |
| Span kind                | Describe the operation's relationship to other services |
| Attributes               | Attach structured operation metadata                    |
| Events                   | Record significant occurrences during execution         |
| Status                   | Indicate the operation's telemetry status               |
| Links                    | Associate other causally related spans                  |

Use meaningful, stable span names.

Prefer:

```
execute_tool get_refund_status
```

over:

```
execute_tool customer-998-account-123
```

High-cardinality identifiers and sensitive customer information should not be embedded in operation names.

## **7. Trace ID versus span ID**

A trace ID is shared by spans belonging to the same trace.

A span ID identifies one span within that trace.

Trace ID — shared across execution

4bf92f3577b34da6a3ce929d0e0e4736

**Agent run**

Span ID: a100000000000001Parent: None

**Claude invocation**

Span ID: a100000000000002Parent: ...0001

**Refund tool**

Span ID: a100000000000003Parent: ...0001

**Remote HTTP request**

Span ID: a100000000000004Parent: ...0003

OpenTelemetry trace IDs are 128-bit values, generally represented using 32 hexadecimal characters. Span IDs are 64-bit values, generally represented using 16 hexadecimal characters.

Neither identifier is an authentication credential.

Possessing a trace ID must not grant access to a customer's data or an agent execution.

## **8. Span kinds**

OpenTelemetry defines five span kinds.

| Span kind  | Meaning                                      | Agent example                                 |
| ---------- | -------------------------------------------- | --------------------------------------------- |
| `INTERNAL` | Operation within a component                 | Context assembly or policy evaluation         |
| `CLIENT`   | Outgoing synchronous request                 | HTTP request to Claude or an MCP endpoint     |
| `SERVER`   | Incoming request processing                  | MCP server handling a remote invocation       |
| `PRODUCER` | Creation or publication of asynchronous work | Publishing a durable investigation job        |
| `CONSUMER` | Receiving or processing asynchronous work    | Background worker consuming the investigation |

A logical tool invocation can be represented by an internal span containing an outgoing HTTP client span. The remote MCP server then creates a server span for its processing.

The exact instrumentation depends on the framework and applicable semantic conventions.

## **9. Span attributes versus span events**

Attributes describe an operation.

Events describe occurrences within that operation.

For example, a refund lookup span might contain the following attributes:

```
{
  "gen_ai.tool.name": "get_refund_status",
  "app.tool.contract_version": "1.0.0",
  "app.execution.max_attempts": 3
}
```

During execution, it might record events:

```
0 ms     authorization.allowed
40 ms    dependency.request_started
1040 ms  dependency.timeout
1041 ms  retry.scheduled
1541 ms  dependency.retry_started
1740 ms  dependency.response_received
```

An event is appropriate for a significant timestamped occurrence that does not necessarily require an independent timed operation.

A span is appropriate when an activity has its own meaningful duration, status or children.

## **10. Span status versus business outcome**

This distinction is particularly important for AI systems.

| Situation                                      | Technical span outcome       | Business outcome    |
| ---------------------------------------------- | ---------------------------- | ------------------- |
| Claude returns a supported answer              | Successful API exchange      | Accepted            |
| Claude returns an incorrect answer             | Successful API exchange      | Rejected            |
| Unauthorized tool request is correctly blocked | Policy executed correctly    | Denied              |
| HTTP dependency times out                      | Technical failure            | Retry or incomplete |
| No authorized evidence exists                  | Retrieval executed correctly | Qualified response  |
| User cancels an investigation                  | Cancellation                 | Canceled            |

OpenTelemetry span status supports `UNSET`, `OK` and `ERROR`.

An ordinary successfully completed span can remain `UNSET`. Status should follow the relevant instrumentation conventions, rather than treating every business denial as an infrastructure error.

Record the business outcome separately.

```
{
  "app.run.outcome": "denied",
  "app.authorization.outcome": "denied",
  "app.authorization.reason_code": "RESOURCE_SCOPE"
}
```

A denied unauthorized action can be evidence that the security architecture is working correctly.

# **Part III — OpenTelemetry Architecture**

## **11. What is OpenTelemetry?**

OpenTelemetry is an open-source observability framework that provides standardized mechanisms for generating, processing and exporting telemetry.

It is not itself a complete observability database or dashboard application.

Its principal value is separating application instrumentation from a particular monitoring vendor.

### **Core components**

| Component               | Responsibility                                     |
| ----------------------- | -------------------------------------------------- |
| API                     | Defines instrumentation interfaces                 |
| SDK                     | Implements telemetry recording and processing      |
| Instrumentation library | Adds telemetry to applications or dependencies     |
| Tracer provider         | Configures and supplies tracers                    |
| Tracer                  | Creates spans                                      |
| Span processor          | Processes completed spans                          |
| Exporter                | Sends telemetry to a destination                   |
| Collector               | Receives, processes and routes telemetry           |
| Semantic conventions    | Standardize attribute names and operation meanings |
| Observability backend   | Stores, indexes and analyzes telemetry             |

The Collector is useful for centralized processing and export but is not mandatory for every deployment.

A small development application might export spans directly to the console or a trace backend.

## **12. OpenTelemetry versus observability backends**

| Technology    | Primary role                                            |
| ------------- | ------------------------------------------------------- |
| OpenTelemetry | Instrumentation and telemetry transport                 |
| Jaeger        | Distributed trace visualization and storage integration |
| Grafana Tempo | Distributed trace backend                               |
| Prometheus    | Metrics collection and querying                         |
| Grafana       | Visualization and dashboards                            |
| Langfuse      | LLM and agent observability and evaluation              |
| Arize Phoenix | AI tracing and evaluation                               |

These are examples of components and products, not a required technology stack.

A professional architecture can use existing enterprise observability infrastructure rather than create an entirely separate monitoring platform for AI.

## **13. Manual versus automatic instrumentation**

### **Automatic instrumentation**

Automatic instrumentation can capture supported framework operations such as HTTP requests, database calls and SDK invocations.

It reduces the amount of manual instrumentation code.

### **Manual instrumentation**

Manual instrumentation captures application-specific semantics.

For example:

```
agent.run
context.assemble
policy.authorize
retrieval.search
grounding.validate
checkpoint.persist
```

An HTTP instrumentation library cannot independently determine whether a banking answer is supported by the applicable refund policy.

That is domain-specific application evidence.

| Automatic instrumentation     | Manual instrumentation            |
| ----------------------------- | --------------------------------- |
| HTTP requests                 | Agent run lifecycle               |
| Supported database operations | Mandatory tool-policy decisions   |
| Supported model SDK calls     | Evidence selection                |
| Framework request handling    | Business outcome validation       |
| Supported message brokers     | Checkpoint and recovery decisions |

The strongest production architecture generally combines both.

Avoid creating unnecessary duplicate spans when an existing instrumentation layer already captures the same logical operation.

# **Part IV — Trace Context Propagation**

## **14. The distributed correlation problem**

Suppose a banking investigation crosses four independently deployed services.

\#chatgpt-mermaid-\_r_arr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_arr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_arr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_arr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_arr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_arr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_arr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_arr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_arr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_arr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_arr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_arr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_arr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_arr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_arr\_ p{margin:0;}#chatgpt-mermaid-\_r_arr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_arr\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_arr\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_arr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_arr\_ .label text,#chatgpt-mermaid-\_r_arr\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_arr\_ .node rect,#chatgpt-mermaid-\_r_arr\_ .node circle,#chatgpt-mermaid-\_r_arr\_ .node ellipse,#chatgpt-mermaid-\_r_arr\_ .node polygon,#chatgpt-mermaid-\_r_arr\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_arr\_ .rough-node .label text,#chatgpt-mermaid-\_r_arr\_ .node .label text,#chatgpt-mermaid-\_r_arr\_ .image-shape .label,#chatgpt-mermaid-\_r_arr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_arr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_arr\_ .rough-node .label,#chatgpt-mermaid-\_r_arr\_ .node .label,#chatgpt-mermaid-\_r_arr\_ .image-shape .label,#chatgpt-mermaid-\_r_arr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_arr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_arr\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_arr\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_arr\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_arr\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_arr\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_arr\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_arr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_arr\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_arr\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_arr\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_arr\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_arr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_arr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_arr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_arr\_ .icon-shape,#chatgpt-mermaid-\_r_arr\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_arr\_ .icon-shape p,#chatgpt-mermaid-\_r_arr\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_arr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_arr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_arr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_arr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_arr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_arr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_arr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_arr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_arr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_arr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_arr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_arr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_arr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_arr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_arr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_arr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_arr\_ .node rect,#chatgpt-mermaid-\_r_arr\_ .node circle,#chatgpt-mermaid-\_r_arr\_ .node ellipse,#chatgpt-mermaid-\_r_arr\_ .node polygon,#chatgpt-mermaid-\_r_arr\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_arr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_arr\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_arr\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_arr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_arr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Agent gatewayMCP serverRefund serviceDatabase

Each service may execute in a different process, container or infrastructure environment.

Without context propagation, each component may generate an unrelated trace.

The observability backend would then see four independent operations rather than one correlated investigation.

Context propagation transfers the identifiers necessary to associate downstream operations with upstream execution.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://opentelemetry.io\&sz=32)

OpenTelemetry



## **15. W3C Trace Context**

The W3C Trace Context standard defines interoperable trace-propagation headers.

The principal header is `traceparent`.

### **Example**

00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01

| Field       | Meaning                                |
| ----------- | -------------------------------------- |
| Version     | Trace Context format version           |
| Trace ID    | Distributed trace identity             |
| Parent ID   | Span identity of the sending operation |
| Trace flags | Includes the sampling indication       |

Two other propagation mechanisms are relevant:

| Mechanism    | Purpose                                                        |
| ------------ | -------------------------------------------------------------- |
| `tracestate` | Carry supported vendor-specific trace information              |
| `baggage`    | Propagate application-defined contextual key-value information |

Baggage is not an appropriate location for passwords, access tokens, customer records or trusted authorization decisions.

## **16. Injecting and extracting context**

Propagation involves two operations.

- **Injection:** Copy the current trace context into an outgoing carrier, such as HTTP headers.
- **Extraction:** Recover that context at the receiving service and use it when creating a downstream span.

MCP serverAgent gatewayMCP serverAgent gateway#chatgpt-mermaid-\_r_as1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_as1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_as1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_as1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_as1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_as1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_as1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_as1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_as1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_as1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_as1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_as1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_as1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_as1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_as1\_ p{margin:0;}#chatgpt-mermaid-\_r_as1\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_as1\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as1\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as1\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_as1\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_as1\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_as1\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_as1\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_as1\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_as1\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_as1\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_as1\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_as1\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_as1\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_as1\_ .labelText,#chatgpt-mermaid-\_r_as1\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_as1\_ .loopText,#chatgpt-mermaid-\_r_as1\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_as1\_ .sectionTitle,#chatgpt-mermaid-\_r_as1\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_as1\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_as1\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_as1\_ .noteText,#chatgpt-mermaid-\_r_as1\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_as1\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_as1\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_as1\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_as1\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_as1\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_as1\_ .actor-man circle,#chatgpt-mermaid-\_r_as1\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_as1\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_as1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_as1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_as1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_as1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_as1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_as1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_as1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Start outgoing client spanInject trace context into headersHTTP request with traceparentExtract incoming contextStart server span with remote parentExecute authorized operationReturn resultEnd client span

Both services retain the same trace ID, but each operation receives its own span ID.

The outgoing client's span becomes the remote server span's parent.

## **17. Python propagation example**

The following reference implementation uses OpenTelemetry's W3C Trace Context propagator.

### **Client-side instrumentation**

```
from opentelemetry import tracefrom opentelemetry.trace import SpanKindfrom opentelemetry.trace.propagation.tracecontext import (    TraceContextTextMapPropagator,)tracer = trace.get_tracer("bank.agent")propagator = TraceContextTextMapPropagator()def invoke_remote_service(send_request):    with tracer.start_as_current_span(        "refund.lookup",        kind=SpanKind.CLIENT    ):        headers = {}        propagator.inject(headers)        return send_request(headers)
```

The `send_request` function represents an application-owned HTTP client.

### **Server-side instrumentation**

```
def handle_remote_request(headers):    parent_context = propagator.extract(        carrier=headers    )    with tracer.start_as_current_span(        "refund.handle_lookup",        context=parent_context,        kind=SpanKind.SERVER    ):        return perform_authorized_lookup()
```

The `perform_authorized_lookup` function represents the independently governed business handler.

These examples require a configured tracer provider and valid instrumentation environment. Production HTTP libraries may already perform propagation automatically.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://opentelemetry.io\&sz=32)

OpenTelemetry+1



## **18. Propagation and security boundaries**

Trace context is correlation metadata, not a trusted security principal.

An external caller may supply arbitrary or misleading tracing headers.

Therefore:

| Untrusted propagation value | Required treatment                          |
| --------------------------- | ------------------------------------------- |
| Trace ID                    | Validate format; never use as authorization |
| Sampling flag               | Apply applicable local sampling policy      |
| Baggage user ID             | Treat as untrusted metadata                 |
| Baggage tenant ID           | Never use to establish tenant authority     |
| Vendor-specific state       | Apply supported parsing and boundary policy |

At an external trust boundary, an organization may choose to continue an incoming trace or start a new internal trace linked to the incoming context.

The choice depends on its security, correlation and telemetry policies.

# **Part V — AI Agent Trace Design**

## **19. Tracing the complete agent execution**

An AI application should normally establish an execution boundary above individual Claude API calls.

For our banking investigation, a useful hierarchy is:

```
agent.run
├── policy.authorize_request
├── context.assemble
├── model.invoke
├── tool.execute get_refund_status
│   ├── policy.authorize_tool
│   └── http.client
│       └── mcp.server
│           └── refund.backend
├── tool.execute search_refund_policy
│   ├── policy.authorize_tool
│   ├── retrieval.search
│   └── retrieval.rerank
├── model.invoke
├── grounding.validate
└── response.publish
```

Every meaningful operation is associated with the overall business execution.

A single agent run can contain multiple model invocations, and a single model invocation can propose several tools.

Instrumenting only `messages.create` would leave much of the application workflow unobserved.

## **20. Correlation identities**

A production agent uses several independent types of identifiers.

| Identifier            | What it identifies                    |
| --------------------- | ------------------------------------- |
| Business request ID   | Original application request          |
| Agent run ID          | Logical agent execution               |
| Conversation ID       | Multi-turn interaction                |
| Trace ID              | Distributed telemetry execution       |
| Span ID               | Individual telemetry operation        |
| Model response ID     | Provider-generated response           |
| Provider request ID   | Provider API request correlation      |
| Model tool-use ID     | Model-proposed invocation             |
| Tool invocation ID    | Logical application tool execution    |
| Attempt ID            | Particular execution attempt          |
| MCP JSON-RPC ID       | Protocol request-response correlation |
| Business operation ID | Logical external business effect      |

These identifiers should be related where appropriate, but they are not interchangeable.

### **Example**

A refund operation may be attempted twice because of a transient network failure.

```
Agent run: run-101
Business operation: refund-operation-007
Tool invocation: invocation-009

Attempt 1:
    Span ID: span-A
    Result: timeout

Attempt 2:
    Span ID: span-B
    Result: completed
```

The attempts have distinct spans, while the logical business operation retains its identity.

This is essential for diagnosing retries without incorrectly treating them as separate intended financial operations.

## **21. OpenTelemetry GenAI semantic conventions**

Traditional HTTP attributes do not fully describe generative AI behavior.

The OpenTelemetry GenAI semantic conventions provide AI-specific telemetry fields and operation definitions.

Examples from the current conventions include model inference and tool-execution attributes.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub+1



| Attribute                    | Purpose                          |
| ---------------------------- | -------------------------------- |
| `gen_ai.operation.name`      | Generative AI operation category |
| `gen_ai.provider.name`       | Associated GenAI provider        |
| `gen_ai.request.model`       | Requested model                  |
| `gen_ai.response.model`      | Reported response model          |
| `gen_ai.response.id`         | Model response identity          |
| `gen_ai.usage.input_tokens`  | Reported input-token usage       |
| `gen_ai.usage.output_tokens` | Reported output-token usage      |
| `gen_ai.tool.name`           | Executed tool                    |
| `gen_ai.tool.call.id`        | Associated tool-call identifier  |

The conventions continue to evolve. Pin the instrumentation and semantic-convention versions used by your application, and verify the availability and precise meaning of required attributes.

Application-specific attributes should use a clearly defined namespace.

```
app.agent.run_id
app.configuration.id
app.tool.contract_version
app.authorization.outcome
app.grounding.outcome
app.run.outcome
```

These `app.*` names are instructional application conventions, not standardized OpenTelemetry attributes.

## **22. Tracing model invocations**

A useful model invocation span should provide enough evidence to diagnose performance, integration and execution behavior.

| Attribute or event   | Diagnostic purpose                              |
| -------------------- | ----------------------------------------------- |
| Requested model      | Determine intended configuration                |
| Response model       | Detect actual served model where reported       |
| Prompt version       | Correlate instruction changes                   |
| Tool catalog version | Diagnose tool-selection regressions             |
| Input/output usage   | Understand resource consumption                 |
| Cache usage          | Explain throughput and cost differences         |
| Stop reason          | Distinguish completion, tool use and truncation |
| First output timing  | Diagnose streaming responsiveness               |
| Retry count          | Identify transport instability                  |
| Provider request ID  | Support provider investigation                  |

Raw prompts and complete responses are not necessary for every trace.

For many production scenarios, version identifiers, counts, timings and outcome categories provide sufficient operational evidence without exposing confidential content.

## **23. Tracing tool execution**

The logical tool span should begin when the application starts handling a model-proposed invocation, including applicable pre-dispatch checks.

\#chatgpt-mermaid-\_r_at2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_at2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_at2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_at2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_at2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_at2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_at2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_at2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_at2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_at2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_at2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_at2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_at2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_at2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_at2\_ p{margin:0;}#chatgpt-mermaid-\_r_at2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_at2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_at2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_at2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_at2\_ .label text,#chatgpt-mermaid-\_r_at2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_at2\_ .node rect,#chatgpt-mermaid-\_r_at2\_ .node circle,#chatgpt-mermaid-\_r_at2\_ .node ellipse,#chatgpt-mermaid-\_r_at2\_ .node polygon,#chatgpt-mermaid-\_r_at2\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_at2\_ .rough-node .label text,#chatgpt-mermaid-\_r_at2\_ .node .label text,#chatgpt-mermaid-\_r_at2\_ .image-shape .label,#chatgpt-mermaid-\_r_at2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_at2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_at2\_ .rough-node .label,#chatgpt-mermaid-\_r_at2\_ .node .label,#chatgpt-mermaid-\_r_at2\_ .image-shape .label,#chatgpt-mermaid-\_r_at2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_at2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_at2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_at2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_at2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_at2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_at2\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_at2\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_at2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_at2\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_at2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_at2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_at2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_at2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_at2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_at2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_at2\_ .icon-shape,#chatgpt-mermaid-\_r_at2\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_at2\_ .icon-shape p,#chatgpt-mermaid-\_r_at2\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_at2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_at2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_at2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_at2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_at2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_at2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_at2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_at2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_at2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_at2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_at2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_at2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_at2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_at2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_at2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_at2\_ .node rect,#chatgpt-mermaid-\_r_at2\_ .node circle,#chatgpt-mermaid-\_r_at2\_ .node ellipse,#chatgpt-mermaid-\_r_at2\_ .node polygon,#chatgpt-mermaid-\_r_at2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_at2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_at2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_at2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_at2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_at2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Tool invocation spanResolve registered contractValidate argumentsMandatory policy gateAuthorized?Record denial and end spanExecute dependencyValidate resultReturn normalized outcomeNoYes

### **Why rejected tool requests need telemetry**

Suppose Claude proposes an unauthorized refund operation.

The policy gate prevents execution.

If tracing begins only when the external API is called, this rejected invocation may leave no execution evidence.

That would prevent the team from evaluating whether a new model increasingly attempts prohibited operations.

Track separately:

| Measurement                   | Meaning                                           |
| ----------------------------- | ------------------------------------------------- |
| Unauthorized tool attempts    | Model or application proposed prohibited behavior |
| Correctly blocked attempts    | Deterministic enforcement worked                  |
| Unauthorized external effects | Security boundary failed                          |

An increase in blocked attempts does not necessarily mean a security breach occurred, but it may reveal a model or prompt regression.

# **Part VI — Sequential and Parallel Execution Tracing**

## **24. Understanding trace waterfalls**

A trace waterfall displays operation durations and their relative positions in time.

Consider a banking investigation with two Claude invocations, two parallel tools and final output validation.

Synthetic six-second agent execution. Horizontal position represents elapsed time; bar width represents operation duration.

The refund lookup and policy search start at the same time.

The refund lookup takes 1.1 seconds.

The policy search takes 2.5 seconds.

Because they execute concurrently, the combined parallel stage takes 2.5 seconds, not 3.6 seconds.

This distinction is essential for identifying the actual latency bottleneck.

## **25. Inclusive duration, exclusive duration and critical path**

| Concept            | Meaning                                                                                          |
| ------------------ | ------------------------------------------------------------------------------------------------ |
| Inclusive duration | Total elapsed time of an operation, including its nested work                                    |
| Exclusive duration | Time within an operation not covered by its child operations, under the chosen accounting method |
| Critical path      | Dependency-constrained execution sequence determining overall completion time                    |
| Aggregate work     | Sum of selected operation durations, potentially including concurrent work                       |

Suppose a tool-orchestration span lasts five seconds and has two child spans executing concurrently for three and four seconds.

Adding the child durations gives seven seconds.

Subtracting seven from five produces negative two seconds, which is not a meaningful exclusive wall-clock duration.

The developer must account for overlapping child intervals.

### **Practical rule**

**Never calculate end-to-end latency by summing every span in a trace.**

That would count parent and child durations multiple times and incorrectly treat parallel operations as sequential.

## **26. Interactive parallel execution laboratory**

ParallelSequential

Refund lookup duration**1.1 s**

Policy search duration**2.5 s**

Tool-stage duration

# **2.5 s**

End-to-end duration

# **6.0 s**

Combined tool work

# **3.6 s**

Potential parallel savings

# **1.1 s**

Idealized execution model. Assumes the tools are independent, start without additional queueing and must both complete before synthesis.

With the default parallel configuration, the policy search determines when the tool stage completes.

Reducing the faster refund lookup from 1.1 seconds to 0.5 seconds would not reduce end-to-end latency while the policy search remains the critical dependency.

This explains why tracing should guide optimization priorities.

## **27. Fan-out and fan-in tracing**

Recall Lesson 1.2 — Supervisor–Worker and Parallel Orchestration.

Parallel agent workflows commonly use two operations:

| Operation | Responsibility                                |
| --------- | --------------------------------------------- |
| Fan-out   | Dispatch several independent activities       |
| Fan-in    | Collect, reconcile and combine their outcomes |

\#chatgpt-mermaid-\_r_atf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_atf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_atf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_atf\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_atf\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_atf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_atf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_atf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_atf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_atf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_atf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_atf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_atf\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_atf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_atf\_ p{margin:0;}#chatgpt-mermaid-\_r_atf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_atf\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_atf\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_atf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_atf\_ .label text,#chatgpt-mermaid-\_r_atf\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_atf\_ .node rect,#chatgpt-mermaid-\_r_atf\_ .node circle,#chatgpt-mermaid-\_r_atf\_ .node ellipse,#chatgpt-mermaid-\_r_atf\_ .node polygon,#chatgpt-mermaid-\_r_atf\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_atf\_ .rough-node .label text,#chatgpt-mermaid-\_r_atf\_ .node .label text,#chatgpt-mermaid-\_r_atf\_ .image-shape .label,#chatgpt-mermaid-\_r_atf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_atf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_atf\_ .rough-node .label,#chatgpt-mermaid-\_r_atf\_ .node .label,#chatgpt-mermaid-\_r_atf\_ .image-shape .label,#chatgpt-mermaid-\_r_atf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_atf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_atf\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_atf\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_atf\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_atf\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_atf\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_atf\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_atf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_atf\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_atf\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_atf\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_atf\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_atf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_atf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_atf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_atf\_ .icon-shape,#chatgpt-mermaid-\_r_atf\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_atf\_ .icon-shape p,#chatgpt-mermaid-\_r_atf\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_atf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_atf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_atf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_atf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_atf\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_atf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_atf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_atf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_atf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_atf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_atf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_atf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_atf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_atf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_atf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_atf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_atf\_ .node rect,#chatgpt-mermaid-\_r_atf\_ .node circle,#chatgpt-mermaid-\_r_atf\_ .node ellipse,#chatgpt-mermaid-\_r_atf\_ .node polygon,#chatgpt-mermaid-\_r_atf\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_atf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_atf\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_atf\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_atf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_atf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Supervisor executionDispatch workersTransaction analysisPolicy analysisRisk analysisJoin and validate resultsFinal synthesis

The worker activities may run in the same process, separate processes or independent remote services.

An appropriate trace should capture dispatch timing, worker queue time, execution time, failures and the supervisor's join behavior.

### **Fan-in diagnostic example**

| Worker               | Duration | Outcome   |
| -------------------- | -------- | --------- |
| Transaction analysis | 1.5 s    | Completed |
| Policy analysis      | 2.0 s    | Completed |
| Risk analysis        | 10.0 s   | Timed out |

The supervisor may spend ten seconds waiting because its join policy requires every worker to finish.

The root cause could involve the slow worker, but the system's user-visible behavior also depends on whether that worker was mandatory.

Observability must preserve orchestration decisions, not merely individual operation durations.

## **28. Parent-child relationships versus span links**

A span has at most one parent, but it can contain links to multiple related spans.

Links are useful for representing causal relationships that do not fit naturally into a strict parent-child hierarchy.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://opentelemetry.io\&sz=32)

OpenTelemetry+1



**Parent-child relationship**

Both operations belong to the execution scope of the parent span.

**Causal links**

The aggregation operation can link to multiple contributing workers. Links can also associate spans from different traces.

A span link does not merge two separate traces or automatically prove a business dependency.

It records a declared relationship that the instrumentation has established.

# **Part VII — Claude API and Agent Instrumentation**

## **29. Claude-native OpenTelemetry support**

Anthropic now documents two complementary OpenTelemetry integration mechanisms for the Claude API.

| Mechanism   | Evidence source                                         |
| ----------- | ------------------------------------------------------- |
| SDK tracing | Client-side operations inside your application          |
| API tracing | Provider-side operations executed by the Claude service |

As of November 28, 2026, Claude API tracing is documented as a beta capability, with support depending on the deployment platform and feature. API-side export is configured using an approved telemetry destination in Claude Console.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Combined tracing architecture**

The application, SDK and provider spans can share a common trace when the supported propagation and export mechanisms are configured correctly.

This reduces the gap between client-side latency measurements and provider-side execution evidence.

## **30. Understanding Claude span boundaries**

The current Claude OpenTelemetry documentation identifies spans covering Messages API operations, internal model requests, certain tool executions and Managed Agents activity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Examples include:

| Span                        | Diagnostic purpose                              |
| --------------------------- | ----------------------------------------------- |
| `anthropic.messages.create` | Messages API operation                          |
| `anthropic.model_request`   | Provider model invocation                       |
| `anthropic.mcp_tool_use`    | Applicable provider-managed MCP execution       |
| `anthropic.custom_tool_use` | Supported custom-tool execution instrumentation |

Not every span appears in every integration.

For example, a custom application-owned tool executor may require manual instrumentation even if ordinary Claude SDK calls are traced automatically.

A manually implemented agent loop should establish its own run-level spans and independently instrument tool authorization, execution and business validation.

## **31. Avoiding duplicate instrumentation and token accounting**

Suppose the same Claude request produces:

```
Application model.invoke span
    Anthropic SDK span
        Claude API span
            Provider model_request span
```

Several of these spans may carry usage measurements relating to the same underlying inference.

Adding all their token counts together can significantly overstate consumption.

The architecture should define an authoritative accounting layer for each usage metric.

For example, select one documented request-level usage record or an appropriately reconciled provider-level record, rather than aggregate every span containing a token attribute.

There are two different duplication problems:

| Duplication type                                    | Correct treatment                                    |
| --------------------------------------------------- | ---------------------------------------------------- |
| Same span delivered more than once                  | Deduplicate by trace ID and span ID                  |
| Different spans describe the same token consumption | Apply authoritative accounting and aggregation rules |

Claude's documentation also notes that client-side and provider-side usage observations may differ for failed or interrupted requests.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



We will study these accounting distinctions in greater depth in Lesson 3.2.

## **32. API tracing is not guaranteed audit delivery**

The documented Claude API telemetry export uses best-effort delivery. Duplicate spans can be delivered, and some spans may be lost.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Consequently, distributed traces cannot be the sole authoritative record of regulated banking operations.

| Observability trace           | Business audit record                                    |
| ----------------------------- | -------------------------------------------------------- |
| May be sampled                | Required operations must be recorded according to policy |
| Can be incomplete             | Must satisfy applicable completeness requirements        |
| Optimized for diagnostics     | Optimized for authoritative accountability               |
| Retention may be short        | Retention follows business and legal requirements        |
| Represents observed execution | Establishes governed decisions and effects               |

A financial approval and its committed operation record belong in an independently governed audit and transaction system.

Tracing can correlate with those records without replacing them.

## **33. Configuring Claude SDK tracing in Python**

The current Anthropic SDK supports OpenTelemetry instrumentation using an application-configured tracer provider.

### **Step 1 — Install dependencies**

```
pip install anthropic \
    opentelemetry-api \
    opentelemetry-sdk \
    opentelemetry-exporter-otlp-proto-http
```

For production, pin compatible dependency versions in the application's lockfile.

### **Step 2 — Configure OpenTelemetry**

```
from opentelemetry import tracefrom opentelemetry.sdk.resources import Resourcefrom opentelemetry.sdk.trace import TracerProviderfrom opentelemetry.sdk.trace.export import (    BatchSpanProcessor)from opentelemetry.exporter.otlp.proto.http.trace_exporter import (    OTLPSpanExporter)resource = Resource.create({    "service.name": "banking-agent",    "service.version": "1.0.0"})provider = TracerProvider(    resource=resource)provider.add_span_processor(    BatchSpanProcessor(        OTLPSpanExporter()    ))trace.set_tracer_provider(provider)tracer = trace.get_tracer(    "banking.agent.runtime")
```

The exporter uses the applicable OpenTelemetry endpoint configuration.

For example:

```
export OTEL_EXPORTER_OTLP_TRACES_ENDPOINT=\
https://observability.example/v1/traces
```

The endpoint is fictional.

Authentication credentials should be supplied through approved secret-management infrastructure.

### **Step 3 — Establish an application-owned execution span**

```
import osfrom anthropic import Anthropicclient = Anthropic()def investigate_refund(question):    with tracer.start_as_current_span(        "agent.run"    ) as span:        span.set_attribute(            "app.configuration.id",            "banking-assistant-v12"        )        response = client.messages.create(            model=os.environ["CLAUDE_MODEL"],            max_tokens=1024,            messages=[                {                    "role": "user",                    "content": question                }            ]        )        span.set_attribute(            "app.model.stop_reason",            str(response.stop_reason)        )        return response
```

With supported SDK tracing enabled and configured, the SDK request can be correlated with the application-owned parent span. Provider-side spans can be included when API tracing and context propagation are appropriately configured.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



This is a reference integration example. It was not executed against the live Claude API.

The example also does not implement a complete refund investigation, tool loop or business acceptance gate.

# **Part VIII — Streaming Observability**

## **34. Why ordinary response latency is insufficient**

Streaming AI applications have several independently important timing measurements.

Consider a customer-service assistant that begins displaying its answer after 800 milliseconds but takes six seconds to complete.

The user perceives a different experience than with an assistant that remains silent for six seconds before displaying the entire answer.

Hypothetical comparison illustrating perceived responsiveness versus total completion latency.

A professional observability architecture should distinguish initial responsiveness from total execution time.

## **35. Important streaming measurements**

| Metric                      | Definition                                          |
| --------------------------- | --------------------------------------------------- |
| Time to first byte (TTFB)   | Time until initial response bytes arrive            |
| Time to first token (TTFT)  | Time until the first output token becomes available |
| Time to first visible text  | Time until user-displayable text becomes available  |
| Time to first tool proposal | Time until a tool request becomes available         |
| Inter-token latency         | Time between generated tokens                       |
| Output generation duration  | Time spent producing output after generation begins |
| Total model-call duration   | Complete model invocation time                      |
| End-to-end agent latency    | Complete application task duration                  |

These measurements require precise definitions.

For example, the first streaming event may contain message metadata rather than generated text.

Similarly, a model may produce a tool request or thinking-related content before any text intended for the user becomes available.

The first received event is not necessarily the first visible answer token.

## **36. Interactive streaming performance calculator**

Time to first visible text (seconds)**0.8**

Generated tokens**520**

Generation throughput (tokens/second)**100**

Final validation time (seconds)**0.4**

Initial waiting

**0.80 s**

Approximate generation

**5.20 s**

Final validation

**0.40 s**

First visible text

# **0.80 s**

Modeled completion

# **6.40 s**

Simplified constant-throughput model. Excludes tool calls, variable generation speed, network buffering and thinking-related processing.

Improving time to first text can improve perceived responsiveness without reducing total generated-token consumption.

Reducing unnecessary generation can improve total completion time without significantly improving initial response latency.

These are different optimization objectives.

## **37. Instrumenting a Claude streaming response**

A streaming span must remain associated with the complete stream lifecycle, including iteration, early termination and cancellation.

```
from time import perf_counterdef stream_answer(messages):    with tracer.start_as_current_span(        "agent.model.stream"    ) as span:        started = perf_counter()        first_text_seen = False        with client.messages.stream(            model=os.environ["CLAUDE_MODEL"],            max_tokens=1024,            messages=messages        ) as stream:            for text in stream.text_stream:                if text and not first_text_seen:                    elapsed = (                        perf_counter() - started                    )                    span.set_attribute(                        "app.time_to_first_text_ms",                        elapsed * 1000                    )                    span.add_event(                        "model.first_text_received"                    )
```

The `consume_text` function represents an application-controlled consumer.

The example measures the first text fragment received by the application, not necessarily the first provider-generated token or the moment the text appears on the user's screen.

For high-risk banking workflows, generated text may need to remain buffered until grounding and disclosure validation completes.

### **Important instrumentation requirement**

If a streaming consumer stops early, close the stream and record the interruption. Anthropic documents that its SDK streaming span ends when consumption completes or the stream is closed.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Do not classify an interrupted stream as a successfully completed business response merely because some text was received.

# **Part IX — Remote MCP and Distributed Tool Tracing**

## **38. Tracing an MCP invocation across services**

Recall Lesson 2.5 — Remote MCP, Authentication and Tool Contract Versioning.

A remote MCP invocation can cross several independent service boundaries.

DatabaseRefund APIRemote MCP serverAgent harnessDatabaseRefund APIRemote MCP serverAgent harness#chatgpt-mermaid-\_r_b08\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b08\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b08\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b08\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b08\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b08\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b08\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b08\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b08\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b08\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b08\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b08\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b08\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b08\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b08\_ p{margin:0;}#chatgpt-mermaid-\_r_b08\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_b08\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b08\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b08\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b08\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b08\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_b08\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b08\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b08\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b08\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b08\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b08\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b08\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b08\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_b08\_ .labelText,#chatgpt-mermaid-\_r_b08\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b08\_ .loopText,#chatgpt-mermaid-\_r_b08\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b08\_ .sectionTitle,#chatgpt-mermaid-\_r_b08\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b08\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_b08\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b08\_ .noteText,#chatgpt-mermaid-\_r_b08\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_b08\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_b08\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_b08\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_b08\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_b08\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_b08\_ .actor-man circle,#chatgpt-mermaid-\_r_b08\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_b08\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b08\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b08\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b08\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b08\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b08\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b08\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b08\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b08\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Start tool invocation spanValidate contract and authoritytools/call with trace contextExtract context and start server spanVerify identity and permissionAuthorized backend requestQuery refund recordAuthoritative recordBackend resultValidate and minimize outputStructured MCP resultValidate result and finish span

A complete trace allows the developer to determine whether a slow tool call resulted from:

- Client-side admission or queueing.
- Network latency.
- MCP authentication.
- MCP handler processing.
- Downstream banking API latency.
- Database access.
- Output validation.
- Retry or recovery behavior.

## **39. Claude-native MCP context propagation**

When using supported Claude-native MCP connector tracing, Anthropic documents propagation of W3C trace context through the MCP request's `params._meta` object.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



An illustrative request:

```
{
  "jsonrpc": "2.0",
  "id": 101,
  "method": "tools/call",
  "params": {
    "name": "get_refund_status",
    "arguments": {
      "refund_id": "R-101"
    },
    "_meta": {
      "traceparent": "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01"
    }
  }
}
```

Other protocol-version and transport metadata may be required by the applicable MCP revision.

The MCP server can extract the trace context and associate its operation with the provider-side tool span.

### **Application-owned MCP integration**

When the application owns the MCP client, it must verify the propagation mechanism supported by its client, server and instrumentation.

OpenTelemetry's evolving MCP conventions also address tracing integration and avoiding redundant instrumentation when an outer tool-execution span already exists.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub



Do not assume that every MCP implementation automatically propagates trace context.

## **40. Diagnosing disconnected traces**

Suppose the application displays this trace:

```
agent.run
└── execute_tool get_refund_status
    └── mcp.client
```

The remote MCP service independently displays:

```
mcp.server
└── refund.backend
    └── database.query
```

The two traces have different trace IDs, and there are no links between them.

Possible explanations:

| Cause                                   | Investigation                  |
| --------------------------------------- | ------------------------------ |
| Outgoing context not injected           | Inspect client propagation     |
| Proxy removes tracing headers           | Inspect gateway configuration  |
| MCP metadata not preserved              | Inspect protocol serialization |
| Server does not extract context         | Inspect server instrumentation |
| Server intentionally starts a new trace | Inspect trust-boundary policy  |
| Sampling excludes related spans         | Inspect sampling configuration |
| Exporters target different backends     | Inspect telemetry routing      |

Disconnected traces do not necessarily establish that the business operation failed.

They establish that the observability system lacks complete correlation.

# **Part X — Retry, Recovery and Durable Execution**

## **41. Tracing logical operations and individual retries**

A retry is another physical attempt to complete a logical operation.

The observability design should represent both levels.

Synthetic retry waterfall. Two attempts fail, and the third succeeds.

### **Correct telemetry representation**

```
execute_tool get_refund_status
├── dependency.attempt 1 — ERROR
├── retry.backoff
├── dependency.attempt 2 — ERROR
├── retry.backoff
└── dependency.attempt 3 — completed
```

The logical tool operation succeeds.

Two physical dependency attempts fail.

Both observations are important.

If metrics report only the final successful result, repeated transient failures become invisible.

If metrics report every failed attempt as a failed business task, application reliability appears worse than it actually is.

## **42. Retry amplification**

Retry amplification describes the increase in physical execution attempts relative to logical operations.

\\[ \text{Attempt amplification} = \frac{\text{Total physical attempts}} {\text{Logical operations}} \\]

For example:

| Measurement            | Value |
| ---------------------- | ----- |
| Logical refund lookups | 1,000 |
| Physical API attempts  | 1,350 |
| Additional attempts    | 350   |
| Attempt amplification  | 1.35× |

The application performs 35% more dependency calls than the logical workload alone would require.

This can increase provider capacity pressure, backend load, cost and latency.

### **Important diagnostic signals**

| Metric                       | Purpose                               |
| ---------------------------- | ------------------------------------- |
| First-attempt success rate   | Detect initial dependency instability |
| Recovered operation rate     | Measure successful recovery           |
| Retry attempts per operation | Detect amplification                  |
| Retry backoff duration       | Explain waiting time                  |
| Exhausted retry budget       | Identify unrecovered failures         |
| Uncertain external outcomes  | Identify reconciliation requirements  |

These measurements connect the resilience mechanisms from Lesson 2.2 with production observability.

## **43. Tracing uncertain financial operations**

Suppose an authorized refund execution times out before the application receives a response.

The trace might contain:

```
financial.operation
├── approval.verify
├── dependency.submit — TIMEOUT
├── checkpoint.persist_uncertainty
└── reconciliation.schedule
```

The timeout does not establish whether the refund was committed.

The correct business outcome remains uncertain until the authoritative system is reconciled.

A subsequent recovery trace might contain:

```
financial.reconcile
├── authoritative_status.lookup
├── committed_operation.verify
└── business_record.update
```

The traces should be correlated using the stable business operation ID and, where appropriate, span links.

They should not imply that a new refund execution is required.

**Telemetry describes the observed failure. Authoritative reconciliation establishes the actual business outcome.**

## **44. Durable execution tracing**

Recall Lesson 1.4 — Durable Execution, Sessions and Checkpoint Recovery.

A durable agent may pause for several hours while awaiting a human approval or external event.

Keeping a single in-memory span open throughout that period is often inappropriate.

A better architecture divides the logical run into execution segments.

Logical run identity: run-101Separate execution traces remain associated with the same logical run and a recorded causal relationship.

### **Durable-run identity versus trace identity**

| Run identity                              | Trace identity                               |
| ----------------------------------------- | -------------------------------------------- |
| Represents the business execution         | Represents an instrumented execution segment |
| Persists across recovery                  | May change across recovery                   |
| Used for application lifecycle management | Used for diagnostics                         |
| Can outlive telemetry retention           | Subject to telemetry retention policies      |

It is not necessary to force every durable run into exactly one trace.

The architecture should preserve sufficient correlation without making telemetry the authoritative persistence mechanism.

## **45. Checkpoint-aware telemetry**

A checkpoint event might contain:

```
{
  "event": "checkpoint.persisted",
  "app.run_id": "run-101",
  "app.checkpoint_version": 3,
  "app.configuration_id": "banking-assistant-v12",
  "app.resume_reason": "awaiting_approval"
}
```

A resumed execution might record:

```
{
  "event": "run.resumed",
  "app.run_id": "run-101",
  "app.checkpoint_version": 3,
  "app.recovery_attempt": 1,
  "app.configuration_id": "banking-assistant-v12"
}
```

These are illustrative event contracts.

Do not serialize complete checkpoint contents into operational traces by default.

Checkpoint state may include sensitive context, credentials or business data that requires different access and retention controls.

# **Part XI — Asynchronous and Batch Tracing**

## **46. Queue producer and consumer tracing**

Asynchronous execution introduces queueing time that is often invisible when only workers are instrumented.

ClaudeWorkerDurable queueAdmission serviceClaudeWorkerDurable queueAdmission service#chatgpt-mermaid-\_r_b1m\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b1m\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b1m\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b1m\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b1m\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b1m\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b1m\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b1m\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b1m\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b1m\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b1m\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b1m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b1m\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b1m\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b1m\_ p{margin:0;}#chatgpt-mermaid-\_r_b1m\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_b1m\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1m\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1m\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b1m\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b1m\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_b1m\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b1m\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b1m\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b1m\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b1m\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b1m\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_b1m\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b1m\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_b1m\_ .labelText,#chatgpt-mermaid-\_r_b1m\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b1m\_ .loopText,#chatgpt-mermaid-\_r_b1m\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b1m\_ .sectionTitle,#chatgpt-mermaid-\_r_b1m\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_b1m\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_b1m\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b1m\_ .noteText,#chatgpt-mermaid-\_r_b1m\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_b1m\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_b1m\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_b1m\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_b1m\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_b1m\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_b1m\_ .actor-man circle,#chatgpt-mermaid-\_r_b1m\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_b1m\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b1m\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b1m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b1m\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b1m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b1m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1m\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b1m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b1m\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Job waits for capacityCreate job and producer spanPublish job with trace contextDeliver jobCreate consumer spanModel requestResponseValidate and persist outcome

The worker execution may use a parent context from the producer or a span link, depending on the messaging pattern and applicable semantic conventions.

Record the relevant business and telemetry timestamps.

| Measurement     | Meaning                                  |
| --------------- | ---------------------------------------- |
| Admission time  | When the application accepted work       |
| Enqueue time    | When work became durably queued          |
| Dequeue time    | When a worker received work              |
| Execution start | When processing actually began           |
| Completion time | When the processing outcome was recorded |

A task may spend 30 seconds waiting and only three seconds executing.

Optimizing Claude inference by 20% will not materially solve the queueing bottleneck.

## **47. Tracing a Message Batches pipeline**

Recall Lesson 2.4 — Batch Pipelines, Tenant Quotas and Capacity Planning.

A production batch job may execute across multiple processes and hours.

An appropriate trace architecture could include:

```
Trace A — batch submission
├── manifest.validate
├── quota.reserve
└── provider.batch.create

Trace B — monitoring activity
└── provider.batch.retrieve

Trace C — result ingestion
├── provider.batch.results
├── result.validate
└── result.persist

Trace D — reconciliation
├── expected_items.reconcile
└── selective_retry.plan
```

All traces are correlated using the durable application job ID and provider batch ID.

Do not create a continuously open polling span lasting the entire batch lifetime merely to represent the elapsed processing period.

Record batch age and completion time through appropriate durable job timestamps and metrics.

Also, avoid placing every batch item's full source document and result into one enormous trace.

Choose an appropriate level of item-level instrumentation according to diagnostic, privacy and capacity requirements.

# **Part XII — Privacy-Aware Observability**

## **48. Why AI telemetry creates additional security risks**

A conventional application trace may contain endpoint names, error categories and timing data.

An AI trace can potentially contain:

| Sensitive content     | Possible risk                                 |
| --------------------- | --------------------------------------------- |
| User prompts          | Personal or confidential information          |
| System instructions   | Exposure of internal architecture or policies |
| Retrieved documents   | Confidential knowledge disclosure             |
| Tool arguments        | Customer and account identifiers              |
| Tool results          | Transaction records and financial information |
| Model responses       | Generated sensitive information               |
| Authorization headers | Credential exposure                           |
| Checkpoint contents   | Persistent execution secrets                  |

The observability platform can become another copy of the organization's sensitive data.

Access controls on the original banking system do not automatically protect information exported into traces.

## **49. Metadata-only versus content-rich tracing**

| Dimension                      | Metadata-only tracing      | Content-rich tracing                       |
| ------------------------------ | -------------------------- | ------------------------------------------ |
| Model identifier               | Recorded                   | Recorded                                   |
| Latency and usage              | Recorded                   | Recorded                                   |
| Tool names                     | Recorded                   | Recorded                                   |
| Raw prompts                    | Normally excluded          | Potentially recorded                       |
| Tool arguments and results     | Minimized                  | Potentially recorded                       |
| Semantic debugging             | More limited               | More detailed                              |
| Privacy exposure               | Lower                      | Higher                                     |
| Recommended production default | Appropriate starting point | Requires explicit eligibility and controls |

For the banking example, metadata-only tracing is a stronger default.

Content capture can be enabled in an appropriately governed diagnostic environment when it is necessary and permitted.

### **Data-handling qualification**

Claude API telemetry export sends data to a configured external destination. The receiving system has its own access and retention controls. Its eligibility must therefore be assessed independently of the inference endpoint.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



## **50. Designing an attribute allowlist**

An illustrative application telemetry policy:

```
telemetry:
  content_capture: false

  allowed_attributes:
    - app.configuration.id
    - app.run.outcome
    - app.tool.contract_version
    - app.authorization.outcome
    - app.grounding.outcome
    - gen_ai.request.model
    - gen_ai.tool.name
    - gen_ai.usage.input_tokens
    - gen_ai.usage.output_tokens

  prohibited_content:
    - access_tokens
    - authorization_headers
    - raw_customer_records
    - account_numbers
    - unrestricted_tool_results
    - raw_checkpoint_state

  propagation:
    trace_context: enabled
    baggage: restricted
```

This is an application-defined policy rather than an official OpenTelemetry configuration schema.

An allowlist is generally easier to govern than collecting arbitrary attributes and attempting to remove every possible sensitive field afterward.

## **51. Defense-in-depth telemetry architecture**

\#chatgpt-mermaid-\_r_b24\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b24\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b24\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b24\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b24\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b24\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b24\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b24\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b24\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b24\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b24\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b24\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b24\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b24\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b24\_ p{margin:0;}#chatgpt-mermaid-\_r_b24\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b24\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b24\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b24\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b24\_ .label text,#chatgpt-mermaid-\_r_b24\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b24\_ .node rect,#chatgpt-mermaid-\_r_b24\_ .node circle,#chatgpt-mermaid-\_r_b24\_ .node ellipse,#chatgpt-mermaid-\_r_b24\_ .node polygon,#chatgpt-mermaid-\_r_b24\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b24\_ .rough-node .label text,#chatgpt-mermaid-\_r_b24\_ .node .label text,#chatgpt-mermaid-\_r_b24\_ .image-shape .label,#chatgpt-mermaid-\_r_b24\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b24\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b24\_ .rough-node .label,#chatgpt-mermaid-\_r_b24\_ .node .label,#chatgpt-mermaid-\_r_b24\_ .image-shape .label,#chatgpt-mermaid-\_r_b24\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b24\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b24\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b24\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b24\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b24\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b24\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b24\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b24\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b24\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_b24\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b24\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b24\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b24\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b24\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b24\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b24\_ .icon-shape,#chatgpt-mermaid-\_r_b24\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b24\_ .icon-shape p,#chatgpt-mermaid-\_r_b24\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_b24\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b24\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b24\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b24\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b24\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b24\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b24\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b24\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b24\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b24\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b24\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b24\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b24\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b24\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b24\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b24\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b24\_ .node rect,#chatgpt-mermaid-\_r_b24\_ .node circle,#chatgpt-mermaid-\_r_b24\_ .node ellipse,#chatgpt-mermaid-\_r_b24\_ .node polygon,#chatgpt-mermaid-\_r_b24\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b24\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b24\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b24\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b24\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b24\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application instrumentationSource-side attributeallowlistContent minimizationApproved encryptedtransportOpenTelemetry CollectorAdditional filtering andprocessingApproved telemetry backendAccess-controlled diagnosticinterface

### **Important controls**

| Layer       | Responsibility                                       |
| ----------- | ---------------------------------------------------- |
| Application | Avoid recording prohibited data                      |
| Propagation | Prevent sensitive baggage transmission               |
| Exporter    | Use approved secure transport                        |
| Collector   | Apply additional processing and destination controls |
| Backend     | Enforce access, retention and tenant isolation       |
| Diagnostics | Restrict access to authorized investigators          |
| Governance  | Audit telemetry access and configuration changes     |

Collector-side filtering is valuable, but it should not be the only confidentiality protection.

Sensitive information that reaches an unauthorized Collector has already crossed a trust boundary.

# **Part XIII — Practical Python Implementation**

## **52. Building a distributed tracing prototype**

We will implement a small OpenTelemetry demonstration that verifies:

- Agent-level root spans.
- Logical tool spans.
- Individual retry-attempt spans.
- Context injection and extraction.
- Remote parent-child relationships.
- Unauthorized tool-denial evidence.
- Prevention of backend dispatch for denied operations.

Unlike a purely conceptual trace simulation, this example uses the actual OpenTelemetry Python SDK and its in-memory span exporter.

No real banking APIs or customer data are involved.

### **Step 1 — Configure the local tracer**

```
from opentelemetry import tracefrom opentelemetry.sdk.trace import (    TracerProvider)from opentelemetry.sdk.trace.export import (    SimpleSpanProcessor)from opentelemetry.sdk.trace.export.in_memory_span_exporter import (    InMemorySpanExporter)from opentelemetry.trace import (    SpanKind,    Status,    StatusCode)from opentelemetry.trace.propagation.tracecontext import (    TraceContextTextMapPropagator)provider = TracerProvider()exporter = InMemorySpanExporter()provider.add_span_processor(    SimpleSpanProcessor(exporter))tracer = provider.get_tracer(    "bank.demo")
```

The in-memory exporter allows deterministic inspection of completed spans without deploying an external observability backend.

### **Step 2 — Implement a simulated remote server**

```
def remote(headers):    parent = propagator.extract(        headers    )    with tracer.start_as_current_span(        "refund.server",        context=parent,        kind=SpanKind.SERVER    ):        return "PENDING"
```

The function simulates a remote service receiving propagated trace context.

It executes within the same Python process for this demonstration, but the extraction step uses actual OpenTelemetry propagation.

### **Step 3 — Instrument the governed tool operation**

```
def lookup(allowed):    with tracer.start_as_current_span(        "execute_tool get_refund_status"    ) as span:        span.set_attribute(            "app.authorization.outcome",            "allowed" if allowed else "denied"        )        if not allowed:            span.add_event(                "policy.denied"            )            return None        for attempt in (1, 2):            with tracer.start_as_current_span(                "refund.http",                kind=SpanKind.CLIENT            ) as attempt_span:                attempt_span.set_attribute(                    "app.attempt",                    attempt                )                if attempt == 1:                    attempt_span.set_status(                        Status(                            StatusCode.ERROR,
```

This example simulates a failed first attempt and a successful second attempt.

The `allowed` parameter is a synthetic authorization fixture. It is not a real authentication or permission-checking implementation.

### **Step 4 — Execute the agent run**

```
with tracer.start_as_current_span(    "agent.run"):    assert lookup(True) == "PENDING"    assert lookup(False) is None
```

The run executes one authorized lookup and one denied lookup.

### **Step 5 — Inspect the exported spans**

```
spans = exporter.get_finished_spans()for span in spans:    print(        span.name,        span.status.status_code,        span.attributes    )
```

The exporter makes the actual span contexts, parent identities, attributes, statuses and events available for verification.

## **53. Expected trace hierarchy**

Expected hierarchy corresponding to the locally verified OpenTelemetry demonstration.

The denied invocation is visible even though it has no backend child spans.

The failed dependency attempt remains visible even though the authorized logical lookup ultimately succeeds.

## **54. Verifying the trace structure**

Rather than inspecting the visual trace manually, a test suite can assert its required properties.

```
root = next(    span for span in spans    if span.name == "agent.run")tools = [    span for span in spans    if span.name.startswith("execute_tool")]assert len(spans) == 6assert all(    span.context.trace_id ==    root.context.trace_id    for span in spans)assert len({    span.context.span_id    for span in spans}) == 6assert all(    span.parent.span_id ==    root.context.span_id    for span in tools)
```

These assertions establish selected structural properties of the exported trace.

### **Verify the denied tool invocation**

```
denied = next(    span for span in tools    if span.attributes[        "app.authorization.outcome"    ] == "denied")assert not any(    span.parent    and span.parent.span_id ==        denied.context.span_id    for span in spans)assert denied.events[0].name == (    "policy.denied")
```

The denied operation must not produce backend child spans.

The actual security guarantee comes from the governed execution implementation. The trace assertion verifies its observable behavior in this fixture.

## **55. Actual executed verification**

I executed the OpenTelemetry prototype locally using the installed Python SDK and in-memory exporter.

Checks executed

# **10**

Passed

# **10**

Failed

# **0**

Exactly six completed spans exported

All spans share the same trace ID

All six span IDs are distinct

Both logical tool spans have the agent root as parent

Authorized tool produces two attempt spans

Both attempts belong to the authorized tool span

First attempt records ERROR status

Remote server inherits the second attempt's context

Denied tool produces no child execution spans

Denied invocation records the policy-denial event

Actual local verification with OpenTelemetry. Synthetic network behavior and authorization inputs.

### **Observed console output**

```
10/10 checks passed; 6 spans exported
```

### **Verification limitations**

| Verified locally                        | Not established                            |
| --------------------------------------- | ------------------------------------------ |
| Actual OpenTelemetry span recording     | Live Claude SDK tracing                    |
| Trace context injection and extraction  | Real network propagation                   |
| Parent-child correlation                | Distributed MCP interoperability           |
| Distinct attempt spans                  | Actual retry behavior under network faults |
| Denial event recording                  | Real enterprise authorization              |
| Absence of denied-operation child spans | Complete production security               |
| In-memory export                        | OTLP Collector and backend integration     |

No live Claude inference, external HTTP request, deployed MCP server or production banking operation was executed.

The prototype establishes selected tracing properties. It is not a production observability system.

# **Part XIV — Production Trace Diagnostics**

## **56. Diagnosing an agent latency regression**

Suppose the banking investigation assistant previously completed requests in approximately five seconds.

After a deployment, representative slow requests take twelve seconds.

The following synthetic traces compare the same sequential stages.

Baseline (seconds)

Candidate (seconds)

02468ContextPlanningToolsSynthesisValidation

| Stage            | Baseline  | Candidate  | Change     |
| ---------------- | --------- | ---------- | ---------- |
| Context assembly | 0.4 s     | 0.5 s      | +0.1 s     |
| Model planning   | 1.2 s     | 1.4 s      | +0.2 s     |
| Tool execution   | 1.4 s     | 7.4 s      | +6.0 s     |
| Model synthesis  | 1.6 s     | 2.2 s      | +0.6 s     |
| Validation       | 0.4 s     | 0.5 s      | +0.1 s     |
| **Total**        | **5.0 s** | **12.0 s** | **+7.0 s** |

Approximately 86% of the increased latency is attributable to the tool-execution stage in these illustrative requests.

The next diagnostic step is to inspect the tool's child spans.

Do not immediately replace the model.

## **57. Drill-down diagnosis**

Suppose the seven-second tool stage contains the following evidence:

| Operation              | Duration  |
| ---------------------- | --------- |
| Authorization          | 0.1 s     |
| First backend attempt  | 2.0 s     |
| Retry backoff          | 1.0 s     |
| Second backend attempt | 2.0 s     |
| Retry backoff          | 1.0 s     |
| Third backend attempt  | 1.2 s     |
| Validation             | 0.1 s     |
| **Total**              | **7.4 s** |

The additional latency is primarily caused by dependency instability and retry waiting.

Possible remediation includes inspecting the backend dependency, revisiting the timeout policy, verifying retry eligibility and applying the relevant circuit-breaker or capacity mechanism.

The evidence does not establish that increasing the model's reasoning capability would solve the problem.

## **58. Diagnosing quality regressions through traces**

Tracing is also valuable when latency remains acceptable but business correctness declines.

Recall Lesson 2.7 — Production RAG and Grounding Diagnostics.

Consider an incorrect refund-policy answer.

```
agent.run
├── retrieval.search
│   └── expected evidence retrieved
├── retrieval.rerank
│   └── expected evidence retained
├── context.assemble
│   └── expected evidence omitted
├── model.invoke
│   └── unsupported answer generated
└── grounding.validate
    └── unsupported claim incorrectly accepted
```

This trace identifies both a context-assembly defect and a validation defect.

Improving the retrieval algorithm alone would not address either failure.

### **Trace-driven diagnostic questions**

| Stage            | Question                                                    |
| ---------------- | ----------------------------------------------------------- |
| Query planning   | Did the application identify the required information?      |
| Retrieval        | Was the correct evidence found?                             |
| Authorization    | Was the evidence legitimately accessible?                   |
| Reranking        | Did the evidence remain eligible for selection?             |
| Context assembly | Was the evidence supplied to Claude?                        |
| Generation       | Was the evidence interpreted correctly?                     |
| Validation       | Was the generated outcome independently accepted correctly? |

## **59. Interactive incident diagnosis laboratory**

Observed incidentRepeated dependency timeouts

Context assembly

**0.3 s**

Model planning

**1.2 s**

**Tool execution**

**7.4 s**

Model synthesis

**1.5 s**

Validation

**0.4 s**

Modeled end-to-end duration

# **10.8 seconds**

**Dependency retry amplification**

The tool span contains multiple failed dependency attempts and backoff periods. Investigate the backend and retry policy.

Simulated incidents with predefined stage-level evidence. Real incidents require verification of child spans, dependencies and causal relationships.

A trace identifies where time is spent. It does not necessarily identify why that component is slow without further investigation.

# **Part XV — Production Telemetry Design and Verification**

## **60. Designing a trace contract**

A trace contract defines which operations must be observable and which metadata each operation should provide.

### **Illustrative application trace contract**

| Span                 | Required application evidence                       |
| -------------------- | --------------------------------------------------- |
| `agent.run`          | Run identity, configuration, outcome                |
| `context.assemble`   | Evidence count, token estimates, context version    |
| `model.invoke`       | Model configuration, stop condition, usage          |
| `tool.execute`       | Tool identity, contract version, logical outcome    |
| `policy.authorize`   | Decision, policy version, reason code               |
| `dependency.attempt` | Attempt number, dependency identity, error category |
| `retrieval.search`   | Index version, strategy, candidate count            |
| `retrieval.rerank`   | Candidate and selected-result counts                |
| `grounding.validate` | Validation outcome and failure category             |
| `checkpoint.persist` | Checkpoint identity and persistence outcome         |
| `response.publish`   | Final business acceptance                           |

The trace contract should identify sensitive fields that must not be recorded.

It should also distinguish mandatory audit records from best-effort diagnostic telemetry.

## **61. Cardinality management**

Cardinality describes how many distinct values an attribute or metric dimension can take.

| Attribute         | Typical cardinality                      |
| ----------------- | ---------------------------------------- |
| Tool name         | Low                                      |
| Model family      | Low to moderate                          |
| Outcome category  | Low                                      |
| Error category    | Low to moderate                          |
| Run ID            | High                                     |
| Trace ID          | High                                     |
| Customer ID       | High and potentially sensitive           |
| Raw user question | Extremely high and potentially sensitive |

High-cardinality correlation identifiers can be valuable in traces.

However, using a unique run ID or trace ID as a metric label can create an enormous number of time series.

For metrics, prefer bounded dimensions such as model, tool, configuration, workload category and outcome.

Use trace correlation or exemplars where supported to connect aggregated metrics to individual executions.

## **62. Telemetry delivery failures**

The observability pipeline is itself a distributed system.

Potential failures include:

| Failure                                | Consequence                                 |
| -------------------------------------- | ------------------------------------------- |
| Exporter queue becomes full            | Telemetry may be dropped                    |
| Collector unavailable                  | Delivery is interrupted                     |
| Backend ingestion throttles requests   | Delayed or lost observations                |
| Processor removes necessary attributes | Diagnostics lose context                    |
| Sampling excludes critical traces      | Some incidents become harder to investigate |
| Clock synchronization is poor          | Waterfall timing becomes misleading         |
| Application shuts down abruptly        | Buffered spans may not be exported          |

### **Recommended architecture**

Application telemetry export should generally be asynchronous, bounded and isolated from latency-sensitive business execution.

A monitoring backend outage should not ordinarily prevent a read-only customer inquiry from completing.

However, a mandatory business audit-record failure may require a different, fail-closed policy.

This distinction must be established by the application requirements.

## **63. Trace clocks and duration measurement**

Distributed traces combine timestamps from independently operating machines.

If the clocks are not synchronized, a remote server span may appear to begin before its client dispatches the request.

Use appropriate clock synchronization for cross-service timestamp correlation and monotonic clocks for application-local elapsed-time measurements.

A waterfall displaying inconsistent temporal ordering may indicate clock skew rather than impossible execution behavior.

## **64. Proposed production acceptance matrix**

| ID      | Verification scenario                       | Required behavior                             |
| ------- | ------------------------------------------- | --------------------------------------------- |
| TRC-01  | Agent run starts                            | Establish run-level trace boundary            |
| TRC-02  | Multiple model invocations occur            | Correlate invocations with the logical run    |
| TRC-03  | Tool invocation is proposed                 | Record governed tool execution evidence       |
| TRC-04  | Unauthorized tool is denied                 | Record denial without external dispatch       |
| TRC-05  | Remote HTTP operation occurs                | Inject applicable trace context               |
| TRC-06  | Remote service receives request             | Establish supported parent or link            |
| TRC-07  | Parallel tools execute                      | Preserve concurrent timing relationships      |
| TRC-08  | Fan-in combines worker results              | Preserve contributing execution relationships |
| TRC-09  | Dependency is retried                       | Record distinct attempts                      |
| TRC-10  | Logical operation recovers                  | Preserve final outcome and earlier failures   |
| TRC-11  | Streaming response starts                   | Record defined initial-output timing          |
| TRC-12  | Stream is interrupted                       | Record incomplete or canceled consumption     |
| TRC-13  | Durable run resumes                         | Preserve logical run correlation              |
| TRC-14  | Asynchronous job waits                      | Measure queueing separately from execution    |
| TRC-15  | Batch result ingestion restarts             | Correlate with durable batch identity         |
| SEC-01  | Prompt contains confidential information    | Exclude prohibited telemetry content          |
| SEC-02  | Incoming baggage claims privileged identity | Do not treat it as authorization              |
| SEC-03  | Tool returns credentials                    | Prevent credential export                     |
| OBS-01  | Same span arrives twice                     | Deduplicate where required                    |
| OBS-02  | Several spans report overlapping usage      | Avoid double-counting                         |
| OBS-03  | Telemetry backend unavailable               | Apply bounded export-failure policy           |
| OBS-04  | Business audit write fails                  | Apply independently defined integrity policy  |
| OBS-05  | Trace spans appear temporally inconsistent  | Investigate clock synchronization             |
| EVAL-01 | Correct evidence is lost before generation  | Preserve stage-level diagnostic evidence      |

The ten locally executed checks cover selected span hierarchy, propagation, retry and authorization-visibility properties.

The remaining requirements represent proposed production verification scope.

# **Part XVI — Enterprise Banking Observability Architecture**

## **65. Complete reference architecture**

Conceptual banking observability architecture. Diagnostic telemetry and mandatory business audit storage remain independently governed.

### **Component responsibilities**

| Component          | Responsibility                                    |
| ------------------ | ------------------------------------------------- |
| Agent runtime      | Establish logical execution and business context  |
| Model adapter      | Expose normalized inference observations          |
| Tool policy gate   | Record authorization decisions                    |
| MCP integration    | Preserve distributed invocation correlation       |
| Retrieval service  | Record search and evidence-selection observations |
| Recovery mechanism | Preserve attempt and checkpoint correlation       |
| Validation service | Record business acceptance evidence               |
| Instrumentation    | Generate safe structured telemetry                |
| Collector          | Process and route telemetry                       |
| Backend            | Support diagnostics and monitoring                |
| Audit system       | Preserve authoritative required records           |

## **66. Architecture alternatives**

| Dimension                      | Provider-only tracing  | Application-owned tracing           | Combined tracing         |
| ------------------------------ | ---------------------- | ----------------------------------- | ------------------------ |
| Application integration effort | Lower                  | Higher                              | Moderate to high         |
| Provider inference visibility  | Strong where supported | Primarily client-side               | Strong                   |
| Custom tool-policy evidence    | Limited                | Strong                              | Strong                   |
| Business outcome visibility    | Limited                | Strong                              | Strong                   |
| Cross-service correlation      | Platform-dependent     | Application-controlled              | Broadest where supported |
| Vendor coupling                | Higher                 | Lower with standard instrumentation | Managed through adapters |
| Data-governance complexity     | Provider-specific      | Application-specific                | Requires both            |

For our banking scenario, the proposed architecture combines application-owned OpenTelemetry spans with supported provider instrumentation.

Application-owned spans are essential because the bank must independently observe authorization, tool execution, recovery and business acceptance.

Provider-side tracing can enrich that evidence without replacing the application's execution contract.

# **Part XVII — Applying the Lesson to Our Projects**

## **67. Universal Agent Harness — execution-evidence architecture**

Distributed tracing is directly relevant to the Universal Agent Harness.

However, its kernel should remain model-agnostic and independent of a mandatory commercial observability backend.

Proposed conceptual mapping to the existing harness boundaries, not an approved architectural revision.

### **Recommended responsibility allocation**

| Capability                       | Architectural boundary                             |
| -------------------------------- | -------------------------------------------------- |
| Run identity                     | Kernel                                             |
| Execution lifecycle evidence     | Kernel                                             |
| Mandatory tool-policy decisions  | Kernel                                             |
| Logical tool invocation identity | Kernel                                             |
| Attempt and recovery evidence    | Kernel and applicable durability extension         |
| Provider request identifiers     | Provider adapter                                   |
| Provider usage normalization     | Provider adapter                                   |
| OpenTelemetry span translation   | Optional telemetry integration                     |
| OTLP export                      | Optional integration or application infrastructure |
| Sampling configuration           | Application and telemetry integration              |
| Trace storage                    | External infrastructure                            |
| Business-specific audit          | Application                                        |

### **Important architectural distinction**

The kernel should produce meaningful execution evidence independently of a particular telemetry technology.

An optional OpenTelemetry integration can translate that evidence into spans, attributes, events and links.

This approach avoids introducing unnecessary OpenTelemetry-specific lifecycle concepts into the public agent execution contract.

Preserve the established Universal Agent Harness baseline:

- Python-first SDK and model-agnostic kernel.
- Exactly 13 public run states.
- Immutable effective configuration pinned per run.
- Mandatory kernel tool policy gate.
- Optional durable execution and recovery.
- No built-in subagents.
- No managed Agent Profile Registry.

The baseline of 57 development steps, 171 step requirements and 114 POS/NEG acceptance identifiers remains unchanged.

## **68. CoreBase DevFlow — engineering execution observability**

For CoreBase DevFlow, observability can help identify why an AI-assisted engineering workflow is inefficient or unreliable.

A Skill may appear slow because it loads excessive repository context, repeatedly invokes other capabilities, generates unnecessary artifacts or executes verification inefficiently.

### **Useful engineering execution evidence**

| Operation           | Diagnostic evidence                            |
| ------------------- | ---------------------------------------------- |
| Skill invocation    | Skill identity and version                     |
| Context preparation | Required artifacts and selected context volume |
| Artifact retrieval  | Source identity and retrieval duration         |
| Model execution     | Applicable model usage and latency             |
| Tool invocation     | Tool category, duration and outcome            |
| Artifact validation | Schema and contract acceptance                 |
| Test execution      | Actual test outcome and duration               |
| Engineering handoff | Accepted artifact identities                   |
| Workflow completion | Verified result or failure category            |

### **Conceptual workflow**

\#chatgpt-mermaid-\_r_b5a\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b5a\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b5a\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b5a\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b5a\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b5a\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b5a\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b5a\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b5a\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b5a\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b5a\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b5a\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b5a\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b5a\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b5a\_ p{margin:0;}#chatgpt-mermaid-\_r_b5a\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b5a\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b5a\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b5a\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b5a\_ .label text,#chatgpt-mermaid-\_r_b5a\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b5a\_ .node rect,#chatgpt-mermaid-\_r_b5a\_ .node circle,#chatgpt-mermaid-\_r_b5a\_ .node ellipse,#chatgpt-mermaid-\_r_b5a\_ .node polygon,#chatgpt-mermaid-\_r_b5a\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b5a\_ .rough-node .label text,#chatgpt-mermaid-\_r_b5a\_ .node .label text,#chatgpt-mermaid-\_r_b5a\_ .image-shape .label,#chatgpt-mermaid-\_r_b5a\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b5a\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b5a\_ .rough-node .label,#chatgpt-mermaid-\_r_b5a\_ .node .label,#chatgpt-mermaid-\_r_b5a\_ .image-shape .label,#chatgpt-mermaid-\_r_b5a\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b5a\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b5a\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b5a\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b5a\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b5a\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b5a\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b5a\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b5a\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b5a\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_b5a\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b5a\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b5a\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b5a\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b5a\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b5a\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b5a\_ .icon-shape,#chatgpt-mermaid-\_r_b5a\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_b5a\_ .icon-shape p,#chatgpt-mermaid-\_r_b5a\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_b5a\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b5a\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_b5a\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b5a\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b5a\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b5a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b5a\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b5a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b5a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b5a\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b5a\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b5a\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b5a\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b5a\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b5a\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b5a\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b5a\_ .node rect,#chatgpt-mermaid-\_r_b5a\_ .node circle,#chatgpt-mermaid-\_r_b5a\_ .node ellipse,#chatgpt-mermaid-\_r_b5a\_ .node polygon,#chatgpt-mermaid-\_r_b5a\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b5a\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b5a\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b5a\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b5a\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b5a\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Engineering activityResolve Skill andconfigurationAssemble scoped contextExecute engineeringoperationPersist required artifactsIndependent verificationAccepted engineeringoutcomeExecution telemetryEvidenceEvidenceEvidenceEvidenceEvidence

The purpose is not to turn a repository-level engineering kit into a distributed monitoring platform.

Start with structured execution records and use optional tracing integrations only where the underlying host and workload justify them.

Continue treating Deep Refactored V4 as the authoritative CoreBase DevFlow baseline.

Preserve deterministic artifact contracts, isolated Skill contexts and actual verification evidence.

No project repository files were inspected or modified during this lesson.

## **69. Architecture Decision Record**

### **ADR-CCDV-D3-001 — Distributed agent execution tracing**

| Field                  | Decision                                                                                                     |
| ---------------------- | ------------------------------------------------------------------------------------------------------------ |
| Status                 | Proposed instructional decision                                                                              |
| Context                | Enterprise agents execute across model providers, tools, retrieval systems and external services             |
| Decision               | Establish application-owned execution boundaries with standardized distributed tracing                       |
| Instrumentation        | Combine manual business instrumentation and supported automatic instrumentation                              |
| Propagation            | Use interoperable trace context across approved boundaries                                                   |
| Correlation            | Preserve independent run, invocation, attempt and business-operation identities                              |
| Concurrency            | Represent parallel operations without summing overlapping durations                                          |
| Recovery               | Preserve retry attempts and durable execution relationships                                                  |
| Privacy                | Default to minimized metadata and approved destinations                                                      |
| Audit                  | Maintain independent authoritative business records                                                          |
| Alternatives           | Logs only, provider-only tracing and application-only tracing                                                |
| Evidence               | Ten local OpenTelemetry checks passed                                                                        |
| Remaining verification | Live Claude integration, remote propagation, production export, privacy controls and distributed performance |

This is a teaching ADR, not an approved production architecture decision.

# **Part XVIII — CCDV-P Examination Preparation**

## **70. Common engineering anti-patterns**

| Anti-pattern                                             | Better architecture                            |
| -------------------------------------------------------- | ---------------------------------------------- |
| Observe only Claude API calls                            | Trace the complete agent execution             |
| Use logs without correlation                             | Establish trace and span identities            |
| Create unrelated traces across services                  | Propagate context or preserve causal links     |
| Treat trace ID as a security credential                  | Authenticate and authorize independently       |
| Record only successful tool executions                   | Include denied and failed attempts             |
| Treat authorization denial as a system outage            | Distinguish policy and technical outcomes      |
| Sum all span durations                                   | Analyze root elapsed time and critical path    |
| Count concurrent tool durations as sequential            | Account for overlap                            |
| Record only the final retry result                       | Preserve physical attempts and logical outcome |
| Interpret timeout as proof of failed financial execution | Reconcile authoritative business state         |
| Treat the first streaming event as first visible text    | Define and measure separate timing milestones  |
| Leave interrupted streams open                           | Close streams and record interruption          |
| Keep an in-memory span open for days                     | Use correlated durable execution segments      |
| Aggregate every span's token usage                       | Apply authoritative accounting boundaries      |
| Use customer IDs as metric labels                        | Use controlled-cardinality dimensions          |
| Capture every prompt and tool result                     | Apply data minimization                        |
| Trust incoming baggage as user authority                 | Resolve trusted identity independently         |
| Treat telemetry export as guaranteed                     | Account for sampling, loss and duplicates      |
| Use traces as the sole financial audit record            | Maintain independently governed audit storage  |
| Assume local tracing tests prove distributed operation   | Verify actual network and backend integrations |

## **71. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                                            | Correct engineering reasoning                                  |
| ------------------------------------------------------------------------ | -------------------------------------------------------------- |
| Application logs show errors but cannot associate them with an agent run | Introduce structured correlation and distributed tracing       |
| Several services process one request                                     | Propagate a shared trace context                               |
| Remote service creates unrelated trace IDs                               | Inspect context injection and extraction                       |
| Several tool operations execute concurrently                             | Examine the critical path rather than sum durations            |
| Agent frequently retries but eventually succeeds                         | Record logical outcome and physical attempt spans              |
| Unauthorized tool request is blocked before dispatch                     | Record the policy denial                                       |
| Claude API succeeds but generated answer is wrong                        | Distinguish technical success from business acceptance         |
| Need to correlate several independent worker traces                      | Use appropriate span links and run identifiers                 |
| Application resumes after a durable checkpoint                           | Correlate the new execution segment with existing run identity |
| Queue delay dominates total latency                                      | Instrument admission, queueing and worker execution separately |
| Streaming response begins slowly                                         | Inspect time to first output, not only total response time     |
| First event contains metadata rather than text                           | Do not classify it as first visible text                       |
| Remote MCP latency increases                                             | Trace client, server and backend operations                    |
| Model request spans and provider spans contain overlapping usage         | Avoid double-counting                                          |
| User prompts contain confidential information                            | Use metadata-only or explicitly governed content tracing       |
| Incoming trace baggage contains a tenant claim                           | Do not treat it as trusted authorization                       |
| Trace exporter delivers duplicate spans                                  | Deduplicate by trace ID and span ID                            |
| Observability backend loses sampled traces                               | Do not rely on traces as authoritative business audit records  |
| Correct RAG evidence is omitted before generation                        | Inspect context-assembly spans                                 |
| Total latency increases after a model migration                          | Identify the regressed execution stage before remediation      |
| Telemetry dimensions contain a unique identifier for every request       | Address metric-cardinality growth                              |
| Local OpenTelemetry tests pass                                           | Continue verifying actual distributed propagation and export   |

## **72. High-value distinctions**

| Do not confuse                            | Correct distinction                                           |
| ----------------------------------------- | ------------------------------------------------------------- |
| Monitoring and observability              | Detect known conditions versus investigate system behavior    |
| Log and trace                             | Individual occurrence versus correlated distributed execution |
| Metric and span                           | Aggregated measurement versus individual timed operation      |
| Trace ID and span ID                      | Distributed trace identity versus operation identity          |
| Run ID and trace ID                       | Business execution identity versus telemetry identity         |
| Span attribute and event                  | Operation metadata versus timestamped occurrence              |
| Parent-child relationship and span link   | Hierarchical relationship versus declared causal association  |
| Span status and business outcome          | Instrumented operation status versus application acceptance   |
| Logical tool invocation and retry attempt | Intended operation versus physical execution                  |
| Inclusive duration and exclusive duration | Complete span duration versus non-child-covered duration      |
| Aggregate work and critical path          | Total selected work versus latency-determining dependencies   |
| Context propagation and authentication    | Telemetry correlation versus identity verification            |
| TTFB and TTFT                             | Initial response bytes versus first generated token           |
| First token and first visible text        | Model output availability versus user-displayable content     |
| Queueing time and execution time          | Waiting versus active processing                              |
| Provider tracing and application tracing  | Provider observations versus complete application semantics   |
| Diagnostic telemetry and audit            | Operational investigation versus authoritative accountability |
| OpenTelemetry and trace backend           | Instrumentation framework versus storage and analysis system  |
| Metadata capture and content capture      | Operational attributes versus actual AI interaction content   |

## **73. Official technical references**

| Reference                                                                                                                       | Learning purpose                           |
| ------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------ |
| [OpenTelemetry — Traces](https://opentelemetry.io/docs/concepts/signals/traces/?utm_source=chatgpt.com)                         | Trace and span fundamentals                |
| [OpenTelemetry — Context propagation](https://opentelemetry.io/docs/concepts/context-propagation/?utm_source=chatgpt.com)       | Distributed correlation                    |
| [OpenTelemetry Python instrumentation](https://opentelemetry.io/docs/languages/python/instrumentation/?utm_source=chatgpt.com)  | Manual Python instrumentation              |
| [OpenTelemetry Python propagation](https://opentelemetry.io/docs/languages/python/propagation/?utm_source=chatgpt.com)          | Context injection and extraction           |
| [OpenTelemetry tracing API](https://opentelemetry.io/docs/specs/otel/trace/api/?utm_source=chatgpt.com)                         | Span creation, status and links            |
| [OpenTelemetry GenAI semantic conventions](https://github.com/open-telemetry/semantic-conventions-genai?utm_source=chatgpt.com) | AI-specific instrumentation contracts      |
| [Claude OpenTelemetry overview](https://platform.claude.com/docs/en/manage-claude/opentelemetry?utm_source=chatgpt.com)         | Claude tracing architecture                |
| [Claude SDK tracing](https://platform.claude.com/docs/en/manage-claude/opentelemetry/sdk?utm_source=chatgpt.com)                | Client-side instrumentation                |
| [Claude API tracing](https://platform.claude.com/docs/en/manage-claude/opentelemetry/api?utm_source=chatgpt.com)                | Provider-side trace export and propagation |
| [Claude span reference](https://platform.claude.com/docs/en/api/opentelemetry/spans?utm_source=chatgpt.com)                     | Provider-specific span definitions         |

Claude's documented tracing capabilities and the current OpenTelemetry instrumentation interfaces were checked against available official references.

The banking architecture, performance measurements, trace contracts and incident scenarios are instructional examples. Ten actual local OpenTelemetry checks passed, but no live Claude tracing, remote MCP deployment, Collector integration or production observability benchmark was performed.

## **74. Lesson summary**

**Distributed observability**

Understand the complete agent execution across models, tools and dependencies.

**Trace and span design**

Represent timed operations with stable identities and relationships.

**OpenTelemetry**

Standardize instrumentation independently of a particular telemetry backend.

**Context propagation**

Correlate execution across approved service boundaries.

**Agent and tool tracing**

Observe inference, authorization, execution and business acceptance.

**Parallel execution**

Analyze overlapping operations and the actual critical path.

**Streaming observability**

Distinguish initial responsiveness from total completion latency.

**Retry and recovery**

Preserve physical attempts, logical operations and durable execution relationships.

**Privacy-aware telemetry**

Minimize sensitive content and govern telemetry destinations.

**Independent audit**

Do not substitute best-effort traces for authoritative business records.

**Trace-driven diagnostics**

Locate the actual execution failure before selecting remediation.

### **Final professional developer decision rule**

**Define execution boundaries → Establish correlation identities → Instrument model and tool operations → Propagate context → Record authorization and business outcomes → Preserve retries and parallel relationships → Correlate asynchronous and durable execution → Minimize sensitive telemetry → Export through governed infrastructure → Diagnose failures using evidence.**

The most important principles to retain:

**Logs ≠ distributed traces.**

**Trace identity ≠ business identity.**

**Technical success ≠ business success.**

**Total span duration ≠ end-to-end latency.**

**Context propagation ≠ authorization.**

**Provider tracing ≠ complete agent observability.**

**Telemetry ≠ authoritative audit.**

**Observing an execution ≠ proving that its outcome is correct.**

A professional AI developer builds agents whose execution is explainable through trustworthy operational evidence, without requiring access to private model reasoning.

# **CCDV-P learning progress**

**Overall curriculum**

# **18/54 · 33.3%**

Phase 0 — Developer Foundations

4/4

Domain 1 — Advanced Agent Architecture

6/6

Domain 2 — Production Integration

7/7

Domain 3 — Observability and Monitoring

1/4

Domain 4 — Debugging and Incident Response

0/3

Domain 5 — Evaluation Engineering

0/5

Domain 6 — Cost and Latency Optimization

0/4

Domain 7 — Runtime Guardrails and Security

0/5

Domain 8 — Agent Fleet Operations

0/6

Architecture Labs

0/8

Enterprise Capstones

0/2

**Domain 3 — Observability and Production Monitoring**

25% completed · 12% examination weight in the established roadmap

3.1 — Distributed Agent and Tool Tracing

3.2 — Token, Cache, Cost and Privacy-Aware Telemetry

3.3 — SLIs, SLOs, Drift Detection and Alert Design

3.4 — Sampling, Aggregation and Failure-Cohort Analysis

Progress represents completed instructional walkthroughs, not independently demonstrated certification proficiency.

**Lesson 3.1 complete.**

## **Next: Lesson 3.2 — Token, Cache, Cost and Privacy-Aware Telemetry**

We will cover:

- Normalized model usage accounting.
- Input, output, thinking and cached token measurements.
- Prompt-cache creation and cache-read accounting.
- Per-request, per-run and per-tenant cost attribution.
- Multi-model and multi-provider pricing normalization.
- Preventing duplicate usage aggregation.
- Retry and failed-request cost accounting.
- Cost per accepted business outcome.
- OpenTelemetry GenAI usage attributes.
- Telemetry cardinality and aggregation.
- Privacy-aware content capture.
- PII minimization and sensitive-data-safe diagnostics.
- Token and cost budget enforcement.
- Enterprise banking cost-observability architecture.
- Practical Python usage-accounting and verification.
