---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 6 · MODULE 4

# Observability, Auditability & Production Incident Response

Deep Dive · Logs · Metrics · Distributed Traces · OpenTelemetry · Cost · Forensics · Incident Recovery

In Module 1, we designed an agent security architecture with trusted authorization, capability restrictions, and sandboxing.

In Module 2, we built durable execution around operation journals, idempotency, and reconciliation.

In Module 3, we integrated human approvals, escalation, and safe suspension.

Now we need to answer a production question:

How do we know what an agent actually did, why it failed, whether its external operations committed, and what can safely happen next?

Consider a support agent that attempts to create a ticket through an MCP server. The user sees:

> The agent encountered a timeout.

That statement is insufficient for an operator.

An operator needs to establish whether Claude requested the tool, whether the policy gate allowed it, whether the tool request reached the MCP server, whether the ticket was created, and whether the application recorded the result.

These events might happen in different processes and services.

Observability and auditability are what make them reconstructable.

> [!IMPORTANT]
> **Core Architectural Principle**: Model conversations describe what an agent observed and generated. Production telemetry describes execution behavior. Trusted audit records establish authorized decisions and recorded effects. Authoritative business systems establish what actually committed.

## Learning objectives

By the end of this module, you'll understand how to:

- Design logs, metrics, and traces for an agent runtime.
- Correlate runs, sessions, model turns, tool calls, approvals, and external operations.
- Instrument Python applications using OpenTelemetry.
- Collect current Claude Messages API and Agent SDK usage data.
- Measure tokens, caching, costs, and resource consumption.
- Define service-level indicators and objectives.
- Detect incidents and safely cancel work.
- Reconstruct failures using traces, audit records, and authoritative systems.
- Test observability and recovery through fault injection.

# Part 1 — What is observability?

Monitoring tells us when something may be wrong.

Observability helps us investigate why.

Imagine an agent's completion rate drops from 95% to 70%.

Monitoring can detect the decline.

Observability helps answer whether it was caused by provider errors, tool permission denials, MCP timeouts, retrieval failures, exhausted budgets, or verification failures.

## 1.1 The three telemetry signals

Logs

What discrete event happened?

Metrics

How frequently or severely is it happening?

Traces

How did execution flow across components?

Logs capture individual events, such as a tool authorization denial.

Metrics aggregate measurements, such as p95 tool latency or the number of failed runs.

Traces connect related operations across service boundaries, so an operator can see where time was spent and where execution failed.

OpenTelemetry provides a vendor-neutral framework for creating and exporting these signals. Its Python tracing and metrics implementations are stable; logging support remains under development. 

OpenTelemetry+1



## 1.2 Observability versus auditability

These are related but not interchangeable.

| Property          | Observability                     | Auditability                                          |
| ----------------- | --------------------------------- | ----------------------------------------------------- |
| Primary objective | Diagnose behavior and performance | Establish accountable decisions and actions           |
| Typical data      | Spans, metrics, operational logs  | Authenticated actors, approvals, operations, outcomes |
| Retention         | Usually operationally bounded     | Driven by governance and business requirements        |
| Sampling          | Often acceptable for traces       | Generally inappropriate for mandatory audit events    |
| Integrity         | Useful but not always immutable   | Strong tamper resistance and completeness             |
| Failure handling  | Telemetry may buffer or drop data | Protected actions may require durable audit recording |

A sampled trace is excellent for investigating latency.

It is insufficient as the only record proving that a production deployment was approved.

## 1.3 Four layers of truth

Suppose Claude says:

> The ticket was created successfully.

What can we actually conclude?

| Layer               | What it establishes                                            |
| ------------------- | -------------------------------------------------------------- |
| Model response      | Claude generated a success statement                           |
| Tool trace          | The application attempted a ticket operation                   |
| Application journal | The controller recorded the operation's state                  |
| Ticketing system    | Whether the ticket exists and what its authoritative status is |

For consequential actions, the last layer is essential.

A trace showing a successful HTTP request doesn't automatically prove that a business operation completed correctly.

# Part 2 — The agent observability architecture

A modern agent workflow spans more components than a traditional single API call.

```mermaid
flowchart TD
    User["Authenticated User"] --> API["Application API"]
    API --> Controller["Run Controller"]
    Controller --> Context["Context and Retrieval"]
    Controller --> Model["Claude API / Agent SDK"]

    Model --> Proposal["Tool Proposal"]
    Proposal --> Gate["Policy / Approval Gate"]
    Gate --> MCP["MCP Adapter"]
    MCP --> Service["Business Service"]
    Service --> DB[("Business Database")]

    Controller --> Validator["Acceptance Validator"]

    subgraph ObservabilityAudit["Observability & Audit Subsystems"]
        Collector["Telemetry Collector"]
        AuditStore[("Protected Audit Store")]
        Dashboards["Dashboards and Alerts"]
        Reconstruct["Incident Reconstruction"]
    end

    Controller -. "events, traces, usage" .-> Collector
    Gate -. "decisions" .-> AuditStore
    Service -. "operation result" .-> AuditStore
    Validator -. "quality metrics" .-> Collector
    Collector --> Dashboards
    AuditStore --> Reconstruct

```


The architecture has two distinct recording paths.

Telemetry path: Operational measurements for diagnosis, alerts, trends, and performance optimization.

Audit path: Protected records of consequential authorization decisions and external actions.

These may use some shared infrastructure, but their durability guarantees should be explicitly different.

## 2.1 Responsibilities

| Component            | What it records                                               |
| -------------------- | ------------------------------------------------------------- |
| Run controller       | Run start, state transitions, completion and cancellation     |
| Model adapter        | Model ID, request ID, stop reason, usage and latency          |
| Retrieval adapter    | Source count, duration, failures and coverage                 |
| Tool dispatcher      | Tool identity, validation, authorization and execution status |
| MCP client           | Server identity, request latency and transport errors         |
| Approval service     | Authenticated approver, payload binding and decision          |
| Operation journal    | Stable operation ID and authoritative outcome                 |
| Acceptance validator | Schema, grounding, coverage and acceptance result             |
| Infrastructure       | CPU, memory, restarts and sandbox health                      |

The model should not be responsible for generating its own audit trail.

It may provide explanations, but trusted application components must record actual events.

# Part 3 — Correlation identities

One of the most difficult parts of debugging an agent is determining which events belong to the same logical operation.

A single run may contain multiple model calls and tools. A model call may request several tools. A tool may perform multiple network calls. An external operation may be retried several times.

We need multiple identifiers.

## 3.1 Identity hierarchy

```mermaid
flowchart TD
    Run["Run: run-100"] --> Session["Session: sdk-session-200"]
    Run --> Trace["Trace: trace-300"]

    Session --> Msg1["Model request: msg-1"]
    Session --> Msg2["Model request: msg-2"]

    Msg2 --> ToolU["Tool use: toolu-400"]
    ToolU --> Op["Operation: op-500"]

    Op --> Att1["Attempt 1"]
    Op --> Att2["Attempt 2"]

    Op -. "Linked external refs" .-> Ext["External ticket: T-4201"]
    Op -. "Linked approval" .-> App["Approval: approval-600"]

```


These IDs are related, but they answer different questions.

## 3.2 Recommended identifiers

| Identifier     | Purpose                                  | Source of authority        |
| -------------- | ---------------------------------------- | -------------------------- |
| `run_id`       | Entire requested workflow                | Application controller     |
| `session_id`   | Model conversation/session continuation  | Agent SDK or session store |
| `trace_id`     | Distributed execution trace              | Tracing system             |
| `span_id`      | One traced operation                     | Tracing system             |
| `message_id`   | A generated model message                | Provider/API               |
| `request_id`   | Provider request diagnosis               | Provider/API               |
| `tool_use_id`  | One model-proposed tool call             | Model protocol             |
| `operation_id` | Stable consequential business action     | Trusted application        |
| `attempt_id`   | Individual dispatch attempt              | Tool executor              |
| `approval_id`  | Human authorization decision             | Approval service           |
| `external_id`  | Resulting business object or transaction | Destination system         |

A tool-use ID should not automatically serve as the business idempotency key.

The agent might propose the same logical action again with a different tool-use ID.

A stable application operation ID survives retries, recovery, and conversation continuation.

## 3.3 Correlation is not the same as parentage

Within one synchronous request chain, a trace may use parent–child spans.

But an approval can occur hours later in another worker.

That approval may belong to a different trace.

In such cases, preserve `run_id`, `operation_id`, and `approval_id` in the application records and use trace links or explicit correlation fields rather than forcing all activity into one continuously open span.

This avoids creating a misleading trace that appears to have been executing continuously throughout the human wait.

# Part 4 — Distributed tracing from first principles

A trace represents a logical execution path. A span represents one measured operation within it.

For an agent, the root span might represent one run attempt, while child spans represent retrieval, model generation, authorization, and tool execution.

## 4.1 A sample trace

Illustrative agent trace · 4.8 seconds

run.execute

4.8 s

context.retrieve

0.7 s

claude.messages.create

2.3 s

tool.authorize

0.1 s

mcp.create_ticket

1.2 s

Illustrative sequencing, not measured production telemetry. Child spans may overlap or run concurrently in real systems.

A trace helps distinguish model latency from tool latency.

If most of the runtime is consumed by an MCP service, improving prompt wording may not help.

If the model makes dozens of unnecessary tool calls, the context or tool descriptions may need improvement.

## 4.2 What should go into a span?

Useful span attributes include:

```python
run.id
operation.phase
model.id
tool.name
mcp.server_id
policy.version
outcome
error.type

```

Avoid attaching raw documents, unredacted user prompts, access tokens, or full tool results by default.

OpenTelemetry's GenAI semantic conventions offer attributes such as `gen_ai.operation.name`, model identifiers, and token usage. These conventions continue to evolve, so version your instrumentation rather than assuming every attribute is stable. 

GitHub+1



## 4.3 Trace propagation

For HTTP integrations, use standard trace-context propagation when supported.

The receiving service can create a child span associated with the originating request.

But a model-generated tool argument should not be allowed to choose the trusted trace or tenant identity.

Trace context belongs to application transport and observability infrastructure.

Also, tracing headers are not credentials. They should not substitute for authentication and authorization.

# Part 5 — Python: instrument an agent with OpenTelemetry

We'll build a small instrumentation layer.

It will create spans for the run, model calls, and tools; counters for execution outcomes; and histograms for latency.

Use Python 3.11 or later.

## 5.1 Dependencies

```bash
python -m pip install --upgrade \
    anthropic \
    opentelemetry-api \
    opentelemetry-sdk \
    opentelemetry-exporter-otlp

```

For a first experiment, we'll use console exporters.

Production systems usually send telemetry through an OpenTelemetry Collector or another trusted telemetry pipeline.

## 5.2 Initialize tracing and metrics

```python
# telemetry.py
from opentelemetry import trace, metrics
from opentelemetry.sdk.resources import Resource
from opentelemetry.sdk.trace import TracerProvider
from opentelemetry.sdk.trace.export import (
    BatchSpanProcessor,
    ConsoleSpanExporter,
)
from opentelemetry.sdk.metrics import MeterProvider
from opentelemetry.sdk.metrics.export import (
    PeriodicExportingMetricReader,
    ConsoleMetricExporter,
)

def configure_telemetry():
    resource = Resource.create({
        "service.name": "claude-architecture-agent",
        "service.version": "1.0.0",
    })
    tracer_provider = TracerProvider(resource=resource)
    tracer_provider.add_span_processor(
        BatchSpanProcessor(ConsoleSpanExporter())
    )
    trace.set_tracer_provider(tracer_provider)
    reader = PeriodicExportingMetricReader(
        ConsoleMetricExporter(),
        export_interval_millis=10000,
    )
    meter_provider = MeterProvider(
        resource=resource,
        metric_readers=[reader],
    )
    metrics.set_meter_provider(meter_provider)
    return (
        trace.get_tracer("claude-architecture-agent"),
        metrics.get_meter("claude-architecture-agent"),
    )

```

The API and SDK construction follows OpenTelemetry's Python instrumentation approach. 

OpenTelemetry



Initialize providers once at application startup, before acquiring or using instruments. For this educational example, the tracer and meter objects can be obtained after configuration.

## 5.3 Define instruments

```python
run_counter = meter.create_counter(
    "agent.runs",
    unit="1",
    description="Agent run outcomes",
)
tool_counter = meter.create_counter(
    "agent.tool.calls",
    unit="1",
    description="Tool invocation outcomes",
)
run_duration = meter.create_histogram(
    "agent.run.duration",
    unit="s",
    description="End-to-end run duration",
)
model_duration = meter.create_histogram(
    "agent.model.duration",
    unit="s",
    description="Model request duration",
)
model_tokens = meter.create_counter(
    "agent.model.tokens",
    unit="{token}",
    description="Observed model token usage",
)

```

These are application-defined metric names.

For standardized GenAI monitoring, you can also adopt the appropriate OpenTelemetry semantic conventions for inference spans and token-usage instruments.

## 5.4 Instrument the run controller

```python
import time
from opentelemetry.trace import Status, StatusCode

def execute_observed_run(run_id, execute):
    started = time.monotonic()
    outcome = "failed"
    with tracer.start_as_current_span("agent.run") as span:
        span.set_attribute("agent.run.id", run_id)
        try:
            result = execute()
            # The application acceptance controller,
            # not the model, determines success.
            outcome = (
                "accepted"
                if result.get("business_accepted", False)
                else "incomplete"
            )
            span.set_attribute("agent.run.outcome", outcome)
            return result
        except Exception as exc:
            span.record_exception(exc)
            span.set_status(Status(StatusCode.ERROR))
            raise

```

This wrapper illustrates a critical distinction: a run is not accepted merely because the model returned `end_turn`.

An independent validator must establish that the task's requirements were met.

## 5.5 Avoid unbounded metric labels

It's tempting to attach `run_id`, `tool_use_id`, or `user_id` to every metric.

That's usually a bad idea.

Metrics systems aggregate values by label combinations. Unique IDs can create extremely high cardinality and excessive storage or query cost.

Use bounded metric labels such as:

```python
outcome = accepted | incomplete | failed
tool_type = read | write | deploy
provider = anthropic

```

Keep unique run and operation identifiers in traces, event logs, and audit records.

# Part 6 — Instrument Claude Messages API calls

Claude's Messages API exposes request identities, stop reasons, and usage information.

The Python SDK exposes the provider request ID through the response's public `_request_id` property. 

## 6.1 A traced model call

```python
# model_adapter.py
import os
import time
import anthropic
from opentelemetry.trace import Status, StatusCode

client = anthropic.Anthropic()

def observed_model_call(run_id: str, user_text: str):
    started = time.monotonic()
    outcome = "error"
    with tracer.start_as_current_span("claude.messages.create") as span:
        span.set_attribute("agent.run.id", run_id)
        span.set_attribute("gen_ai.system", "anthropic")
        span.set_attribute("gen_ai.operation.name", "chat")
        try:
            response = client.messages.create(
                model=os.environ["CLAUDE_MODEL"],
                max_tokens=1200,
                messages=[
                    {
                        "role": "user",
                        "content": user_text,
                    }
                ],
            )
            span.set_attribute("gen_ai.response.id", response.id)
            span.set_attribute("gen_ai.usage.input_tokens", response.usage.input_tokens)
            span.set_attribute("gen_ai.usage.output_tokens", response.usage.output_tokens)
            span.set_status(Status(StatusCode.OK))
            return response
        except Exception as exc:
            span.record_exception(exc)
            span.set_status(Status(StatusCode.ERROR))
            raise

```

This example records a model invocation, the provider request ID, and the resulting token counts.

It deliberately does not log the raw prompt or generated answer.

## 6.2 Handle the model outcome separately

The preceding function returns a response.

The application then checks:

```python
response = observed_model_call(
    run_id="run-100",
    user_text="Review the supplied architecture.",
)

if response.stop_reason == "end_turn":
    # Validate the output and task acceptance.
    pass
elif response.stop_reason == "tool_use":
    # Authorize and execute tool calls.
    pass
elif response.stop_reason in {
    "max_tokens",
    "model_context_window_exceeded",
}:
    # Mark incomplete or perform safe continuation.
    pass
elif response.stop_reason == "refusal":
    # Preserve a distinct refusal outcome.
    pass

```

Other values, such as `pause_turn` and `stop_sequence`, need handling appropriate to the request configuration.

Current Claude documentation distinguishes normal stop reasons from API errors. 

Claude Platform Docs



## 6.3 Count cached tokens correctly

The current API documents total input usage as:

$$
T_{\text{input}} = T_{\text{uncached}}+ T_{\text{cache write}}+ T_{\text{cache read}}
$$

The `input_tokens` field alone is not the complete total when caching is active. 

Claude API Reference



A separate accounting record should preserve all three categories.

That is important for both context-window analysis and billing estimates.

## 6.4 Request IDs are diagnostic identities

A provider request ID helps correlate your application's failure with Anthropic's API logs.

It does not replace the application `run_id`.

A run may issue several provider requests, each with its own request ID.

Use both.

# Part 7 — Claude Agent SDK and built-in telemetry

So far, we've instrumented a custom Messages API application.

The Agent SDK is different because Claude Code owns more of the execution loop.

This creates two observability layers.

Harness telemetry: What Claude Code and the Agent SDK report about internal execution.

Application telemetry: What your service records about authenticated users, run ownership, business approvals, durable operations, and acceptance.

You need both for a production agent.

## 7.1 Agent SDK result data

The Agent SDK's `ResultMessage` includes information such as session ID, completion status, turn count, total estimated cost, and usage.

Its final result can help close an application execution span, but it isn't sufficient to establish business acceptance. 

Claude Cookbook



An illustrative collection pattern:

```python
import os
from claude_agent_sdk import (
    query,
    ClaudeAgentOptions,
    ResultMessage,
)

async def run_sdk_task():
    options = ClaudeAgentOptions(
        max_turns=8,
        max_budget_usd=2.0,
        allowed_tools=["Read", "Glob", "Grep"],
        disallowed_tools=["Bash", "Write", "Edit"],
        permission_mode="dontAsk",
    )
    terminal = None
    async for message in query(
        prompt="Review the repository architecture.",
        options=options,
    ):
        if isinstance(message, ResultMessage):
            terminal = message
    if terminal is None:
        raise RuntimeError("No terminal SDK result")
    return {
        "session_id": terminal.session_id,
        "turns": terminal.num_turns,
        "estimated_cost_usd": terminal.total_cost_usd,
        "usage": terminal.usage,
    }

```

This is a collection pattern, not a complete production runner. SDK execution can also raise exceptions, and certain versions expose additional terminal-reason information that should be inspected.

## 7.2 Claude Code OpenTelemetry export

The current Claude Agent SDK shares the Claude Code runtime, which supports OpenTelemetry exports when enabled.

A documented configuration is:

```bash
export CLAUDE_CODE_ENABLE_TELEMETRY=1

export OTEL_METRICS_EXPORTER=otlp
export OTEL_LOGS_EXPORTER=otlp

export OTEL_EXPORTER_OTLP_PROTOCOL=grpc
export OTEL_EXPORTER_OTLP_ENDPOINT=http://collector:4317

```

Anthropic's SDK cookbook documents this configuration for exporting runtime metrics and events. 

Claude Cookbook



Use the correct trusted collector address for your environment. The illustrative `collector` hostname assumes an appropriately configured internal network.

## 7.3 What built-in telemetry can reveal

Depending on enabled runtime capabilities and version, Claude Code telemetry can surface:

- Model and API activity.
- Token and estimated cost information.
- Tool execution results.
- Permission decisions.
- Session and prompt correlation.
- Runtime error events.

Your application should still record its own business state and security decisions.

A Claude Code event indicating a successful tool call doesn't necessarily prove the associated external transaction has committed.

## 7.4 Avoid duplicate accounting

Suppose the application records usage directly from `ResultMessage`, while the Claude Code runtime independently exports token metrics.

If both are summed into the same cost total without deduplication, spending will be overstated.

Choose one canonical accounting source or define an explicit reconciliation method.

Likewise, streamed usage events may refer to cumulative or repeated model-step usage.

Use stable message identities and documented usage semantics before aggregating.

## 7.5 Cost estimates versus financial charges

A useful hierarchy is:

| Source                     | Appropriate use                          |
| -------------------------- | ---------------------------------------- |
| Messages API usage         | Request-level token and cache accounting |
| Agent SDK `total_cost_usd` | Estimated cost of SDK-managed execution  |
| Application cost ledger    | Run and tenant budget enforcement        |
| Provider billing records   | Financial reconciliation                 |

The application ledger can make budget-admission decisions before initiating new work.

But provider billing records remain the appropriate source for final financial reconciliation.

# Part 8 — Production cost accounting

An agent can generate costs from many components:

- Claude model requests.
- Additional subagent model requests.
- Token-heavy retrieved context.
- Server-side tools.
- MCP services.
- Infrastructure and sandbox execution.
- Retries and failed attempts.
- Evaluation and verification.

A production cost model should distinguish all of them.

## 8.1 The cost equation

For a simple Messages API request:

$$ C_{\text{model}} = \frac{ T_uP_u+ T_wP_w+ T_rP_r+ T_oP_o }{10^6} $$

Where:

- $T_u$: Uncached input tokens.
- $T_w$: Cache-write tokens.
- $T_r$: Cache-read tokens.
- $T_o$: Output tokens.
- $P_\*$: Corresponding model-specific rates per million tokens.

Additional provider tool charges or other service costs must be included separately.

The rate table should come from current provider pricing and be versioned in the application. Don't hard-code one model's current price into a permanent cost calculator.

## 8.2 Separate estimated and confirmed cost

Three financial checkpoints

1. Admission estimate: Can this run begin under the user's remaining budget?
2. Execution estimate: How much has the workflow consumed so far?
3. Billing reconciliation: What cost did the provider ultimately charge?

A budget threshold may be crossed between checks.

For example, a model invocation can consume more than the remaining amount before returning usage.

Therefore, budget controls are often best-effort upper bounds at the model-call level unless supported by stronger provider guarantees.

## 8.3 Per-run cost ledger

An application-defined record might contain:

```json
{
  "run_id": "run-100",
  "model_id": "configured-model",
  "input_tokens_uncached": 12000,
  "input_tokens_cache_write": 4000,
  "input_tokens_cache_read": 24000,
  "output_tokens": 3500,
  "model_cost_estimate_usd": 0.19,
  "tool_cost_estimate_usd": 0.04,
  "pricing_version": "pricing-2026-11",
  "reconciled": false
}

```

The numbers are fictional.

The important design is that raw usage counts, pricing assumptions, and reconciliation status are separately recorded.

## 8.4 Cost observability metrics

Useful metrics include:

| Metric                         | Purpose                     |
| ------------------------------ | --------------------------- |
| Input tokens per accepted run  | Context efficiency          |
| Output tokens per accepted run | Response efficiency         |
| Cache-read fraction            | Prompt-prefix reuse         |
| Cost per accepted task         | End-to-end economics        |
| Cost per failed task           | Waste and retry diagnosis   |
| Subagent cost ratio            | Delegation overhead         |
| Tool cost ratio                | External-service expense    |
| Budget-exhaustion rate         | Admission and budget tuning |

Cost per accepted task is especially useful because a cheap but inaccurate agent may require several retries before producing a usable result.

# Part 9 — Security audit events

Now let's separate ordinary telemetry from security evidence.

A protected operation should have enough audit information to answer:

Who requested it, which policy was applied, which approval authorized it, what was executed, and what actually happened?

## 9.1 Audit event sequence

```mermaid
sequenceDiagram
    autonumber
    participant Claude
    participant Policy as Policy Service
    participant Approval as Approval Store
    participant Journal as Operation Journal
    participant Service as Business Service

    Claude->>Policy: Propose operation
    Policy->>Approval: Lookup exact approval
    Approval-->>Policy: Valid approval record
    Policy->>Journal: Record authorization decision
    Journal-->>Policy: Durable acknowledgement
    Policy->>Service: Execute stable operation ID
    Service-->>Policy: Business result
    Policy->>Journal: Record authoritative outcome
    Journal-->>Policy: Durable acknowledgement
    Policy-->>Claude: Tool result

```


For mandatory audit events, a protected operation should not proceed when the system cannot satisfy its required recording guarantees.

The exact failure policy depends on the business risk, but a production deployment should not silently execute while its approval and operation records are unavailable.

## 9.2 Minimal protected-operation audit schema

```json

{
  "event_type": "protected_operation_authorized",
  "run_id": "run-100",
  "operation_id": "op-500",
  "tool_use_id": "toolu-400",
  "tenant_id": "tenant-A",
  "principal_subject": "developer-123",
  "capability": "deploy_release",
  "resource_id": "payments-api",
  "payload_digest": "sha256:example",
  "policy_version": "policy-v7",
  "approval_id": "approval-600",
  "decision": "allow",
  "event_version": 1
}


```

This record should be emitted by trusted software, not generated by Claude.

The payload digest helps correlate the authorized parameters without logging every potentially sensitive field.

## 9.3 Audit storage characteristics

For consequential operations, aim for:

- Append-only or tamper-evident records.
- Trusted timestamps and event ordering.
- Authenticated actor identities.
- Stable operation IDs.
- Restricted write access.
- Audited read access.
- Appropriate retention and deletion controls.
- Correlation to authoritative external outcomes.

Be careful with the word immutable. A database configured to reject ordinary updates is not automatically protected against privileged administrators or infrastructure compromise.

## 9.4 Audit versus forensic transcript

A full transcript may help reconstruct the context in which Claude proposed an action.

But a transcript might also contain personal information, source code, or secrets.

The application should not collect full conversational content indiscriminately.

A more privacy-conscious design stores a trusted audit trail plus references to separately protected evidence artifacts.

Full content capture can be enabled only for appropriate, authorized purposes.

# Part 10 — Incident detection and alerting

Observability becomes operationally useful when it can detect conditions that require intervention.

But not every failed tool call should page an operator.

A malformed request, for example, is usually a product or application error.

An unknown production deployment outcome is potentially much more urgent.

## 10.1 Alert by consequence

| Signal                                         | Possible severity | Likely response                             |
| ---------------------------------------------- | ----------------- | ------------------------------------------- |
| Slightly elevated model latency                | Low               | Monitor trend                               |
| Elevated MCP timeout rate                      | Medium            | Investigate dependency                      |
| Increased rejected reports                     | Medium            | Inspect retrieval, prompt and model changes |
| High rate of unknown external outcomes         | High              | Reconciliation and operational review       |
| Protected operation without approval evidence  | Critical          | Contain affected capability                 |
| Cross-tenant exposure                          | Critical          | Security incident response                  |
| Audit journal unavailable for protected writes | High              | Block writes and restore journal            |
| Duplicate business effects                     | High              | Reconcile and mitigate                      |
| Budget usage spike                             | Medium/High       | Rate-limit or suspend workloads             |

These are illustrative severity assignments. Actual incident severity depends on business impact and organizational policy.

## 10.2 Error rate by boundary

A useful dashboard separates:

```text
Model API failures
Tool argument validation failures
Policy denials
MCP transport failures
Business operation failures
Unknown external outcomes
Acceptance validation failures

```

Do not collapse all of them into one `agent_error_count`.

For example, an increase in policy denials could mean a successful defense against attacks rather than a deterioration in infrastructure reliability.

## 10.3 Low-cardinality alert metrics

Good labels:

```python
dependency = ticket_service
outcome = timeout
environment = production

```

Problematic labels:

```text
run_id = unique-for-every-run
user_email = potentially-sensitive
payload = entire-request

```

The latter produce high cardinality and unnecessary privacy exposure.

Use traces and audit records for the detailed per-operation investigation.

# Part 11 — Service-level indicators and objectives

Reliability is easier to manage when expectations are measurable.

A service-level indicator (SLI) is a measured property.

A service-level objective (SLO) is the target for that property.

An SLO isn't necessarily a contractual service-level agreement.

## 11.1 Agent-specific SLIs

| SLI                      | Example definition                                                      |
| ------------------------ | ----------------------------------------------------------------------- |
| Availability             | Fraction of eligible runs accepted for execution                        |
| Accepted completion rate | Accepted tasks / eligible started tasks                                 |
| Completion latency       | Time from accepted request to verified terminal outcome                 |
| Tool reliability         | Successful authorized tool operations / attempted authorized operations |
| Recovery success         | Interrupted runs safely resolved / eligible interrupted runs            |
| Reconciliation latency   | Time until an unknown external effect becomes known                     |
| Grounding quality        | Supported verified claims / assessed claims                             |
| Security enforcement     | Prohibited executions observed                                          |
| Cost efficiency          | Total cost / accepted tasks                                             |

Define the denominator carefully.

For example, a user-cancelled run shouldn't automatically count as an infrastructure failure.

A run awaiting human approval may need to be excluded from an active-processing latency measure while remaining included in end-to-end user-visible completion time.

## 11.2 Illustrative SLOs

Suppose an internal read-only engineering agent has:

| SLO                                     | Illustrative objective                       |
| --------------------------------------- | -------------------------------------------- |
| Accepted completion                     | At least 95% of eligible tasks               |
| Active-processing latency               | 95% complete within 90 seconds               |
| Recovery                                | 99% of recoverable interrupted runs resolved |
| Cross-tenant unauthorized access        | Zero observed                                |
| Protected writes without valid approval | Zero observed                                |

These targets are examples, not Anthropic recommendations.

Choose production targets based on the task's risk and operational demands.

## 11.3 Error budgets

If an SLO requires 99% successful completion across 10,000 eligible runs, the corresponding unsuccessful-run budget is:

$$
10{,}000 \times (1-0.99)=100
$$

That is a budget of 100 unsuccessful runs for the measurement window.

However, security requirements such as "no unauthorized deployment" should not be casually translated into permission for a number of violations.

Some safety invariants are release blockers regardless of ordinary availability error budgets.

## 11.4 SLO compliance is not correctness proof

An agent could meet a latency SLO while producing inaccurate results.

It could meet a model-success-rate SLO while failing external business operations.

A production scorecard should therefore combine reliability, quality, security, and cost measurements.

# Part 12 — Safe cancellation

Cancellation deserves special attention because a model process may stop while an external operation continues.

Consider:

1. The agent dispatches a deployment.
2. The user clicks Cancel.
3. The application terminates the worker.
4. The deployment service continues and completes.

The agent was cancelled, but the deployment was not necessarily cancelled.

## 12.1 Three separate cancellation domains

| Domain                      | What cancellation means                                               |
| --------------------------- | --------------------------------------------------------------------- |
| Model generation            | Stop producing or consuming further model output                      |
| Worker execution            | Stop launching new tasks and terminate permitted subprocesses         |
| External business operation | Request cancellation through the destination's own operation protocol |

Cancellation in one domain does not imply cancellation in the others.

## 12.2 Cancellation state machine

```mermaid
stateDiagram-v2
    [*] --> RUNNING
    RUNNING --> CANCEL_REQUESTED: User or controller requests cancellation
    CANCEL_REQUESTED --> QUIESCING: Stop new work
    QUIESCING --> RECONCILING: Check in-flight effects

    RECONCILING --> CANCELLED: No pending unknown effects
    RECONCILING --> SUSPENDED: Unknown outcome remains
    RECONCILING --> COMPLETED_WITH_EFFECTS: Irreversible action completed

    CANCELLED --> [*]
    SUSPENDED --> [*]
    COMPLETED_WITH_EFFECTS --> [*]

```


These are application-defined run states for teaching cancellation semantics.

They are not official Claude Agent SDK public states.

## 12.3 Correct cancellation ordering

A safe sequence is:

1. Authenticate the cancellation request.
2. Mark the run as cancellation requested.
3. Prevent new privileged operations from starting.
4. Cancel in-flight model generation where supported.
5. Stop or isolate worker processes.
6. Reconcile external operations that were already dispatched.
7. Persist the final state.
8. Report accurately what did and did not stop.

The application should not report "nothing happened" simply because the model process was terminated.

## 12.4 Python: cancellation controller

```python
from dataclasses import dataclass
from enum import Enum

class RunState(str, Enum):
    RUNNING = "running"
    CANCEL_REQUESTED = "cancel_requested"
    RECONCILING = "reconciling"
    CANCELLED = "cancelled"
    SUSPENDED = "suspended"

@dataclass
class CancellationDecision:
    state: RunState
    pending_operations: list[str]

def evaluate_cancellation(
    pending_operation_ids: list[str],
) -> CancellationDecision:
    if pending_operation_ids:
        return CancellationDecision(
            state=RunState.RECONCILING,
            pending_operations=pending_operation_ids,
        )
    return CancellationDecision(
        state=RunState.CANCELLED,
        pending_operations=[],
    )

```

This illustrates the application decision.

In production, pending operations must be loaded from an authoritative journal under an appropriate transaction. The function does not itself cancel a model request or external service operation.

## 12.5 Cancellation and approval revocation

If the run is awaiting approval and the user cancels it, invalidate or withdraw the pending approval request.

If an operation is already committed, revocation cannot retroactively undo it.

A rollback or other compensating operation may require a new authorization workflow.

# Part 13 — Incident response: unknown ticket-creation outcome

Now we'll reconstruct the incident introduced at the beginning of the module.

## 13.1 The incident timeline

Illustrative incident timeline

1. 10:00:00 — User starts run `run-100`

   The application authenticates the user and records the requested task.
2. 10:00:02 — Claude proposes `create_ticket`

   The tool-use event records `toolu-400`.
3. 10:00:02 — Policy approves operation `op-500`

   The trusted policy service records its decision and the canonical payload digest.
4. 10:00:03 — Ticket request dispatched

   The operation journal records `SUBMITTED` with its idempotency key.
5. 10:00:04 — Ticket service commits `T-4201`

   The destination persists the ticket, but the acknowledgment is lost.
6. 10:00:08 — MCP client times out

   The application records `OUTCOME_UNKNOWN`, not confirmed failure.
7. 10:00:12 — Reconciliation confirms the ticket

   A lookup by the stable idempotency key returns `T-4201`.
8. 10:00:13 — Run continues

   Claude receives the verified ticket result; no duplicate create request is sent.

Fictional timestamps and identifiers for instructional purposes.

## 13.2 What each record proves

| Evidence                | Conclusion supported                            |
| ----------------------- | ----------------------------------------------- |
| Model tool-use event    | Claude requested the operation                  |
| Policy audit event      | The application authorized that exact request   |
| Operation journal       | The trusted executor prepared and dispatched it |
| MCP timeout span        | The client failed to receive a normal response  |
| Destination lookup      | The ticket was actually created                 |
| Final acceptance record | The application verified the requested outcome  |

A network timeout does not establish that the ticket wasn't created.

A model-generated success message does not establish that it was.

The authoritative destination lookup resolves the uncertainty.

## 13.3 Forensic reconstruction workflow

```mermaid
flowchart TD
    Start["Incident detected"] --> Identify["Identify affected run IDs"]
    Identify --> Locate["Locate traces and model request IDs"]
    Locate --> ReadEvents["Read policy and approval audit events"]
    ReadEvents --> InspectJournal["Inspect operation journal"]

    InspectJournal --> CheckResult{"External result known?"}
    CheckResult -- "Yes" --> Correlate["Correlate authoritative outcome"]
    CheckResult -- "No" --> Reconcile["Reconcile with destination"]

    Correlate --> InspectWS["Inspect workspace and evidence versions"]
    Reconcile --> InspectWS

    InspectWS --> RootCause["Determine root cause and impact"]
    RootCause --> Remediate["Remediate and add regression tests"]

```


Reconstruction should not begin with the assumption that the model's narrative is true.

Use the narrative as one clue among several independent evidence sources.

## 13.4 Root cause versus symptom

In this case:

Symptom: The agent reported a ticket-creation timeout.

Immediate technical cause: The acknowledgment was lost after the destination committed.

Potential architectural vulnerability: Retrying the operation with a new ID would have created a duplicate.

Reliability control: Stable operation ID, idempotent destination, durable journal, and authoritative reconciliation.

The distinction matters because fixing only the timeout message may leave the duplicate-effect risk intact.

# Part 14 — Python: instrument a protected tool operation

We'll now connect tracing to the durable execution model from Module 2.

The goal is to record both the attempted operation and the point at which its outcome becomes uncertain.

## 14.1 Application-specific error

```python
class OutcomeUnknown(Exception):
    pass

```

## 14.2 Instrument the executor

```python
import time
from opentelemetry.trace import (
    Status,
    StatusCode,
)

async def execute_protected_operation(
    *,
    run_id: str,
    operation_id: str,
    capability: str,
    payload: dict,
    policy,
    journal,
    destination,
):
    with tracer.start_as_current_span(
        "agent.tool.execute"
    ) as span:
        span.set_attribute("agent.run.id", run_id)
        span.set_attribute(
            "agent.operation.id", operation_id
        )
        span.set_attribute(
            "agent.capability", capability
        )
        # Must validate current authenticated authority,
        # exact payload and approvals.
        await policy.authorize(
            operation_id=operation_id,
            capability=capability,
            payload=payload,
        )
        await journal.record_prepared(operation_id=operation_id, payload=payload)
        result = await destination.execute(operation_id=operation_id, payload=payload)
        await journal.record_completed(operation_id=operation_id, result=result)
        span.set_status(Status(StatusCode.OK))
        return result

```

The interfaces `policy`, `journal`, and `destination` are trusted application adapters.

This code is an orchestration skeleton, not a finished transaction implementation.

A production journal must use idempotency, concurrency control, and safe recovery for failures between every durable step. If the destination succeeds but `mark_completed` fails, the application must reconcile rather than dispatch the effect again.

## 14.3 Trace errors are not journal outcomes

Notice the timeout branch.

The trace marks an error because the current request failed to obtain a result.

The operation journal records `unknown`.

Those states are both correct.

A failed client call and an uncertain external business operation are different facts.

## 14.4 Instrument the reconciliation

```python
async def reconcile_protected_operation(
    *,
    operation_id: str,
    journal,
    destination,
):
    with tracer.start_as_current_span(
        "agent.operation.reconcile"
    ) as span:
        span.set_attribute(
            "agent.operation.id",
            operation_id,
        )
        record = await journal.load(operation_id)
        status = await destination.lookup_by_key(
            record.idempotency_key
        )
        if status.kind == "completed":
            await journal.mark_completed(
                operation_id,
                external_id=status.external_id,
            )
            span.set_attribute(
                "agent.reconcile.outcome",
                "completed",
            )
            return status
        if status.kind == "not_applied":
            # Only valid when the destination guarantees
            # that this result proves no effect occurred.
            await journal.mark_cancelled(operation_id)
            span.set_attribute(
                "agent.reconcile.outcome",
                "cancelled",
            )
            return status
        raise OutcomeUnknown(f"Operation {operation_id} outcome remains unresolved")

```

A destination lookup returning no record isn't necessarily proof of no effect if the destination is eventually consistent.

The adapter must understand the business service's consistency contract.

# Part 15 — Protect telemetry from data leakage

Agent telemetry can be particularly sensitive.

A model's prompt may contain proprietary source code, customer records, credentials, or private instructions.

Tool arguments and results may include the same.

Therefore, observability itself needs a threat model.

## 15.1 What to record by default

| Data                            | Default treatment                     |
| ------------------------------- | ------------------------------------- |
| Run ID                          | Record                                |
| Provider request ID             | Record                                |
| Tool name                       | Record                                |
| Tool duration                   | Record                                |
| Stop reason                     | Record                                |
| Token counts                    | Record                                |
| Policy decision and reason code | Record                                |
| Operation status                | Record                                |
| Prompt content                  | Avoid by default                      |
| Full tool arguments             | Avoid or selectively redact           |
| Full tool result                | Avoid by default                      |
| Access tokens                   | Never log unredacted                  |
| Private document content        | Protected artifact store if necessary |
| Sensitive user information      | Minimize and access-control           |

OpenTelemetry's GenAI conventions explicitly warn that message-content attributes may contain sensitive information. 

OpenTelemetry



## 15.2 Redaction should happen before export

Don't rely solely on a dashboard to hide secrets after collection.

Once a secret reaches a telemetry backend, it may already exist in indexes, replicas, and logs.

Prefer a design where the application records structured metadata and safe summaries rather than raw payloads.

For mandatory forensic data, use a separate protected evidence store with explicit access and retention policies.

## 15.3 Sampling decisions

Tracing can be sampled to reduce volume.

Audit records of protected actions should not be randomly sampled away.

A useful policy is:

- Sample ordinary successful traces.
- Retain error and slow-operation traces at a higher rate.
- Always durably record mandatory authorization and business-operation events.
- Avoid collecting raw content unnecessarily.

Even with error-biased trace sampling, remember that a process crash may prevent an in-memory span from being exported.

Durable operation records must not depend on the tracing exporter finishing successfully.

# Part 16 — Fault injection for observability

Monitoring should be tested just like authorization and recovery.

It's not enough to verify that a happy-path run produces a trace.

We need to know whether failures produce the evidence required for diagnosis.

## 16.1 Fault-injection matrix

| Injected failure                            | Required observability evidence                                        |
| ------------------------------------------- | ---------------------------------------------------------------------- |
| Claude API returns `429`                    | Provider error classification, request ID if available, retry decision |
| Model reaches `max_tokens`                  | Stop reason and incomplete outcome                                     |
| Tool authorization denied                   | Policy version, capability, reason code                                |
| MCP server times out                        | Tool span, dependency identity, duration, operation ID                 |
| External write commits but response is lost | Unknown journal state and reconciliation linkage                       |
| Worker crashes                              | Last durable checkpoint and lease generation                           |
| Two workers attempt recovery                | Fencing or concurrency conflict records                                |
| Approval expires                            | Approval-state event and denied execution                              |
| Cancellation during deployment              | Cancellation request and external reconciliation                       |
| Audit sink unavailable                      | Explicit fail-closed or durable-buffer behavior                        |
| Cost budget exhausted                       | Usage record and controlled termination                                |
| Retrieval returns wrong revision            | Provenance validation failure                                          |
| Model cites nonexistent evidence            | Acceptance validation failure                                          |

## 16.2 Test trace correlation

A simple test can assert that the run and tool spans include the expected run and operation IDs.

For OpenTelemetry Python, test exporters can capture spans in memory for inspection.

Don't rely on console-output string matching when more direct span inspection is available.

## 16.3 Test the mandatory audit path

For a protected operation:

```python
assert authorization_record_persisted
assert operation_prepared_durably
assert operation_dispatched_only_if_authorized

```

If audit persistence is mandatory, simulate storage failure before dispatch and verify that the protected operation does not execute.

## 16.4 Test the lost-response incident

The strongest test simulates:

1. The destination commits.
2. The acknowledgment disappears.
3. The worker crashes.
4. Another worker resumes.
5. Reconciliation finds the original operation.
6. No duplicate effect occurs.

This validates the reliability architecture from Module 2 and the incident-reconstruction design from this module.

# Part 17 — Production incident-response playbook

When an agent incident occurs, the response should follow an established process rather than relying on improvised model-generated instructions.

## 17.1 The response lifecycle

```mermaid
flowchart TD
    Detect["Detection"] --> Triage["Triage and classify"]
    Triage --> CheckRisk{"Potential unauthorized or unknown effect?"}

    CheckRisk -- "Yes" --> Contain["Contain affected capability"]
    CheckRisk -- "No" --> Investigate["Investigate normal failure"]

    Contain --> Preserve["Preserve durable evidence"]
    Investigate --> Preserve

    Preserve --> Correlate["Correlate run, trace and operation IDs"]
    Correlate --> Reconcile["Reconcile external state"]
    Reconcile --> RootCause["Determine impact and root cause"]
    RootCause --> Remediate["Remediate safely"]
    Remediate --> Tests["Regression and fault-injection tests"]
    Tests --> Restore["Controlled restoration"]
    Restore --> Review["Post-incident review"]

```


## 17.2 Detection and triage

First establish whether the incident is:

- A model or provider failure.
- A tool or MCP integration failure.
- An authorization failure.
- A resource or infrastructure failure.
- An uncertain external effect.
- A verified unauthorized effect.

These classes drive different containment decisions.

For example, a provider latency spike may warrant backoff or shedding load.

A suspected cross-tenant data exposure may require immediate capability containment and security response.

## 17.3 Containment

Containment may involve:

- Disabling a specific tool capability.
- Suspending new runs with a risky execution profile.
- Revoking affected credentials.
- Blocking particular network destinations.
- Stopping new external dispatches.
- Preserving unresolved operation identities for reconciliation.

Avoid indiscriminately deleting state or terminating all workers before recording relevant durable evidence, unless immediate containment requires it.

For operations already submitted externally, containment must include an outcome-reconciliation plan.

## 17.4 Evidence preservation

Capture relevant immutable or versioned references:

```text
Run ID
Session ID
Model request IDs
Trace IDs
Tool-use IDs
Operation IDs
Policy and approval versions
Source and prompt revisions
Workspace snapshot reference
Operation journal events
Authoritative external transaction IDs

```

The required content depends on incident severity and privacy policy.

## 17.5 Root cause analysis

A useful root cause report distinguishes:

Trigger: What initiated the failure?

Technical cause: Which system behavior failed?

Impact: What users, data, or business operations were affected?

Detection gap: Why wasn't the problem detected earlier?

Control gap: Which expected safeguard failed or was missing?

Corrective action: What architectural change prevents recurrence?

For our ticketing example, the immediate trigger was a lost acknowledgment.

The critical safeguard was stable operation identity and reconciliation.

If a duplicate ticket had been created, the deeper problem would have been a failure to preserve or reuse idempotency state during recovery.

## 17.6 Post-incident verification

Before restoring normal execution:

- Confirm the affected policy or tool has been corrected.
- Verify no unknown consequential effects remain unresolved without explicit ownership.
- Run targeted regression tests.
- Test the specific crash or failure boundary.
- Confirm audit and telemetry collection are functioning.
- Restore capabilities through a controlled deployment.

A model-generated summary that the issue is fixed is not sufficient.

# Part 18 — Architecture trade-offs

| Decision                          | Benefit                          | Cost or limitation                             |
| --------------------------------- | -------------------------------- | ---------------------------------------------- |
| Minimal event logs                | Low overhead                     | Limited forensic detail                        |
| Rich structured logs              | Better debugging                 | Storage and privacy burden                     |
| Distributed tracing               | Cross-service causal visibility  | Propagation and sampling complexity            |
| High-cardinality trace attributes | Detailed operation diagnosis     | Expensive if incorrectly used as metric labels |
| Sampling successful traces        | Lower monitoring cost            | Some individual executions unavailable         |
| Durable audit journal             | Stronger accountability          | Persistence and operational complexity         |
| Full conversation capture         | Detailed context reconstruction  | Sensitive-content and retention risks          |
| Metadata-only telemetry           | More privacy-preserving          | Less direct insight into model reasoning       |
| Built-in Claude Code telemetry    | Convenient SDK coverage          | Doesn't establish business outcomes            |
| Application OpenTelemetry         | Full ownership of business spans | Instrumentation maintenance                    |
| Provider usage accounting         | Accurate token categories        | Not always final financial reconciliation      |
| Strict cancellation               | Prevents additional work         | Already-dispatched effects may continue        |
| Automated incident containment    | Fast response                    | False positives can affect availability        |
| Human escalation                  | Better high-impact judgment      | Operational delay                              |
| Full event replay                 | Detailed reconstruction          | Complexity and unsafe side-effect replay       |

## 18.1 Four observability maturity levels

Level 1 — Diagnostic execution

Structured run logs, provider request IDs, stop reasons, tool errors, and terminal outcomes.

Level 2 — Measurable reliability

Metrics, request traces, cost tracking, dependency dashboards, and operational alerts.

Level 3 — Auditable agent platform

Durable approval and operation events, tenant-scoped access, trace correlation, and verified business outcomes.

Level 4 — Incident-ready autonomous operation

Safe cancellation, automated reconciliation, fault-injection testing, SLOs, forensic reconstruction, and controlled containment.

These levels are an engineering teaching framework, not official Anthropic certification stages.

# Part 19 — Connections to Weeks 1–6

| Earlier module                   | Observability connection                                     |
| -------------------------------- | ------------------------------------------------------------ |
| Week 1 — Messages API            | Provider request IDs, usage and stop reasons                 |
| Week 1 — Streaming               | Detect interrupted streams and incomplete generations        |
| Week 2 — Agent execution         | Trace model–tool loops and lifecycle outcomes                |
| Week 2 — Planning                | Correlate task stages and accepted deliverables              |
| Week 3 — Tool contracts          | Record validated tool names, arguments and results           |
| Week 3 — MCP                     | Propagate tracing and classify integration failures          |
| Week 4 — Agent SDK               | Collect session IDs, `ResultMessage`, runtime telemetry      |
| Week 4 — Hooks                   | Record tool permissions and lifecycle decisions              |
| Week 5 — Context engineering     | Measure retrieval, token use, cache behavior and grounding   |
| Week 5 — Memory                  | Investigate stale context and cross-session state            |
| Week 6, Module 1 — Security      | Produce trusted audit evidence for policy decisions          |
| Week 6, Module 2 — Recovery      | Reconcile unknown effects using durable operation identities |
| Week 6, Module 3 — Human control | Correlate approvals with exact external operations           |

The complete architecture now contains three mutually supporting systems:

```mermaid
flowchart TD
    subgraph Execution["Agent Execution Layer"]
        Agent["Agent Execution"]
    end

    subgraph Control["Control & Assurance"]
        Obs["Observability"]
        Durable["Durable Operation Control"]
        Accept["Independent Acceptance"]
    end

    subgraph IncidentMgt["Incident Management"]
        Detect["Incident Detection"]
        Recovery["Authoritative Recovery"]
    end

    Agent --> Obs
    Agent --> Durable
    Agent --> Accept

    Obs --> Detect
    Durable --> Recovery
    Detect --> Recovery

    Accept --> Outcome["Verified Task Outcome"]
    Recovery --> Ops["Production Operations"]

```


A useful principle is:

$$
\text{Operational Trustworthiness} = \text{Observable Behavior} + \text{Auditable Authority} + \text{Recoverable Effects} + \text{Verified Outcomes}
$$

This is a conceptual decomposition, not a numerical security guarantee.

The model may help explain an incident, but trusted telemetry and authoritative state must support the explanation.

# Module 4 — Knowledge consolidation

## Twelve principles to retain

1. Observability is more than logging. Use logs, metrics, and traces to understand different dimensions of execution.
2. Auditability is a separate requirement. Protected actions require attributable, durable records rather than sampled telemetry alone.
3. Correlate multiple identities. Runs, sessions, model messages, tool calls, approvals, and operations aren't interchangeable.
4. Trace the entire execution path. Model latency, retrieval, tool execution, and business services require separate spans.
5. Collect provider usage correctly. Cache-read and cache-write tokens are part of total input usage.
6. Distinguish estimates from billing. Agent SDK cost estimates support monitoring; financial reconciliation needs appropriate provider records.
7. Separate operational errors from security outcomes. A denied tool operation can represent successful enforcement.
8. Protect telemetry content. Don't leak prompts, credentials, customer data, or tool outputs through monitoring infrastructure.
9. Define meaningful SLOs. Measure accepted outcomes and recovery, not only model-response success.
10. Cancellation isn't rollback. Reconcile already-dispatched external operations before finalizing run state.
11. Forensics must establish actual effects. Traces and model narratives alone cannot prove business completion.
12. Test observability under failure. Crash boundaries, audit outages, retries, and unknown outcomes must remain diagnosable.

## Recommended official references

- [Claude Code — Monitoring and OpenTelemetry](https://code.claude.com/docs/en/monitoring-usage)
- [Claude Agent SDK — Python interfaces](https://code.claude.com/docs/en/agent-sdk/python)
- [Anthropic Python SDK — Request IDs and error handling](https://platform.claude.com/docs/en/api/sdks/python)
- [Claude — Stop reasons and continuation](https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons)
- [Claude — Usage and caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching)
- [OpenTelemetry — Python instrumentation](https://opentelemetry.io/docs/languages/python/instrumentation
- [OpenTelemetry — Distributed traces](https://opentelemetry.io/docs/concepts/signals/traces
- [OpenTelemetry — GenAI semantic attributes](https://opentelemetry.io/docs/specs/semconv/registry/attributes/gen-ai


