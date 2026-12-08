---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Certification Coach — Lesson 3.8: Integration Observability & Capability Discovery

**Phase:** 3 — Enterprise Integration | **Week:** 7 | **Domain:** 3 — Integration (21%; December 7, 2026 roadmap) | **Mode:** Deep Dive  
**Status:** Self-contained teaching material; no real Claude, Jaeger, or production deployment is claimed.  
**Curriculum authority:** `professional-roadmap.md`, Lesson 3.8, in the updated CCAR-P coach package.

> **Architecture principle:** Trace the *actual* sequence of model, retrieval, tool, validation, and human decisions, but never confuse observability with authorization. Discover tools progressively without granting them new privileges.

## Objectives and exam alignment

- **3.8.1:** Distributed traces across model, retrieval, tool, and human steps.
- **3.8.2:** Tool failure diagnosis and data-quality alerting.
- **3.8.3:** Progressive tool discovery and operational dashboards.

**Roadmap scenario:** Debug a Claude agent that has **20+ connected tools** and gives an incorrect answer.  
**Design decision:** Decide what to log versus mask under PII, operational, and audit requirements.  
**Roadmap practical:** Instrument a service with OpenTelemetry. A Claude request is the root span, and `retrieve_chunks`, `call_tool`, and `validate_output` are children. Capture model and token usage, tool name, and cache-hit data. Prevent email/card values from entering exported span attributes. Inspect in a local Jaeger instance, if available.

**Professional-exam connection:** Domain 3 integration reliability and operations, with cross-domain ties to evaluation and governance. This lesson does not claim to reproduce official exam items.

---

## 1. Start with the business problem

A banking service agent answers employee questions about refund policy. It connects to a policy-search service, CRM, ticketing, payment history, and more than 20 tool capabilities. An employee asks: “Why is customer C-314's refund still pending?” The assistant responds: “It was paid yesterday.” In fact, the ERP shows a pending reversal. The answer is fluent, wrong, and potentially damaging.

The architect must determine *where the deviation first occurred* rather than only collect Claude's final answer. Did the wrong customer pass authorization? Did retrieval return an old policy? Did the CRM tool return stale cached status? Was an ERP timeout silently treated as success? Did Claude misinterpret accurate evidence? Did output validation fail to flag missing citations?

A trace ties together the cross-service execution. A metric indicates whether such failures are increasing. A structured log records operational events when further diagnosis is needed. An audit record establishes authorized action and accountable review. These data types are related but not interchangeable.

**Acceptance criteria (illustrative, to be negotiated):** 99% of completed investigated requests have an end-to-end trace linking required child operations; zero known raw customer identifiers or payment credentials in exported span attributes; every tool invocation records allowed/denied status and elapsed time; all consequential write operations have independently verifiable audit records. Do not present these targets as measured results or certification thresholds.

## 2. First principles: traces, spans, metrics, logs, and audit

| Signal | Answers | Example |
|---|---|---|
| Trace | What happened across the complete request? | One customer's support inquiry across orchestration, retrieval, model, tool, approval |
| Span | How long did one operation take; did it error? | `retrieve_chunks` returned 5 candidates in 270 ms |
| Metric | Is a measurable condition changing over time? | Tool error rate, P95 Claude call duration, retrieval zero-hit rate |
| Structured log | What discrete operational event occurred? | ERP connector returned `DEPENDENCY_TIMEOUT` |
| Audit record | Who authorized and performed an accountable action? | Reviewer approved refund operation with authoritative state reference |

A **trace ID** joins the timeline, while a **span ID** identifies a particular operation and a **parent span ID** preserves causal nesting. Propagate trace context through HTTP, queues, workers, MCP gateways, and any agent delegation. A trace that ends at the tool adapter loses visibility into backend latency and can misidentify the cause of errors.

**Important nuance:** The roadmap calls the Claude API call the root span. In a larger production application, the inbound user request or `invoke_agent` often makes a better end-to-end root, with the Claude model call as a child. The example below honors the roadmap at the lesson's scoped boundary; the complete production variant illustrates the broader root.

### Logical trace tree

```text
trace: customer-support-request
└── invoke_agent (application root; recommended in production)
    ├── authenticate_request
    ├── resolve_tool_capabilities
    ├── retrieve_chunks
    │   ├── authorize_document_scope
    │   └── search_knowledge_index
    ├── claude.generate_response
    │   ├── call_tool: get_refund_status
    │   │   └── erp.lookup_refund
    │   └── validate_output
    ├── human_review (when required)
    └── safe_response
```

Do not instrument every token or expose raw chain-of-thought content. Record operational inputs *by type and count*, execution outcomes, sanitized evidence references, and decision states. A provider-supplied token count is more reliable than estimating tokens from message length.

OpenTelemetry provides standards for traces and semantic attributes. Its GenAI conventions continue to evolve, so instrumentations should pin a compatible version and document custom fields instead of asserting that all example attributes are stable universal keys.

## 3. Design A versus Design B: where observability lives

### Design A — Application-only event logging

Every service prints a timestamped JSON event. This can be sufficient for a small single-service prototype with a small, fixed tool inventory. It is cheap to introduce, but correlating a cross-service investigation becomes difficult, especially when an asynchronous worker processes an event minutes later.

### Design B — Distributed OpenTelemetry with centralized telemetry pipeline

Application gateway, orchestrator, Claude API adapter, retrieval engine, MCP tools, and human-review workflow create correlated spans. A collector receives traces and metrics, applies filtering, and exports to a secure observability backend such as Jaeger for local diagnosis. This has higher setup and governance costs but provides cross-service causal evidence and latency breakdowns.

**Selection:** For a regulated multi-service agent with 20+ tools and asynchronous operations, choose Design B, with structured logs and audit events retained separately. Trace collection must not become a reason to collect unrestricted prompts, PII, or secret tokens.

### Reference architecture

```mermaid
flowchart TB
  U[Authenticated Employee] --> GW[Application Gateway]
  GW --> ORCH[Agent Orchestrator]
  ORCH --> RET[Authorized Retrieval]
  ORCH --> CLAUDE[Claude API]
  ORCH --> TOOL[Tool Authorization Gateway]
  TOOL --> MCP[MCP / API Adapters]
  MCP --> ERP[CRM / ERP / Ticketing]
  ORCH --> REV[Human Review]
  GW & ORCH & RET & CLAUDE & TOOL & MCP & REV --> SDK[OpenTelemetry Instrumentation]
  SDK --> COL[Telemetry Collector with Allowlist / Redaction]
  COL --> J[Trace Backend / Jaeger]
  COL --> M[Metrics & Alerts]
  TOOL --> AUDIT[(Restricted Audit Store)]
```

**Trust boundaries:** model-generated tool arguments are untrusted; tool gateway checks authenticated user identity, tenant, resource ownership, action authorization, and approval. Tool descriptions and retrieved text are also untrusted. Telemetry viewers are a separate audience and should not gain access to the raw bank records that operational services process.

## 4. Diagnose the incorrect answer, step by step

Suppose the trace reveals these hypothetical events:

| Step | Observation | Interpretation |
|---|---|---|
| `authorize_document_scope` | Correct tenant and role | No immediate cross-tenant leak evidence |
| `retrieve_chunks` | Policy v4 indexed, v5 effective | Retrieval freshness defect |
| `call_tool.get_refund_status` | ERP timeout, adapter returned `status=unknown` | Correct representation of uncertain backend status |
| `claude.generate_response` | Final text says refund paid | Unsupported conclusion |
| `validate_output` | Schema valid but no evidence check | Validation design defect |

The right intervention is not automatically to use a larger model. Restore current policy indexing, preserve unknown ERP status through the model's input contract, prevent completed-status claims without authoritative ERP evidence, and evaluate the same case as a regression fixture.

**Observability versus evaluation:** Observability shows what actually happened on a request. Evaluation judges whether the behavior satisfied explicit quality/safety criteria. A span status of `OK` means the operation completed as defined by instrumentation, not that the answer was correct.

### Data-quality alerts

- Increasing zero-result retrieval after a policy update.
- Evidence source version differs from the current approved policy catalog.
- Tool response fields missing or unexpectedly null.
- Contradictory CRM and ERP transaction states.
- Answer claims a completed write without authoritative confirmation.
- Citation validator cannot map an answer claim to a permitted evidence reference.

These alerts should be designed with measured baselines, severity and alert ownership. Avoid paging on every harmless retrieval miss; alert on rates, sustained symptoms, and consequential failures.

## 5. Progressive capability discovery with 20+ tools

Dumping every lengthy tool schema into every model request consumes context and may increase selection ambiguity. Progressive discovery exposes a bounded search or capability directory and loads detailed definitions only for tools likely to be needed.

```text
Authenticated request
  -> determine role and tenant
  -> compute permitted capability catalog
  -> discover relevant tools (metadata only)
  -> load selected tool schemas
  -> model proposes tool invocation
  -> authorization gateway rechecks action + resource
  -> execute and trace outcome
```

For an employee's refund question, the system might initially find `search_refund_policy`, `get_refund_status`, and `open_support_ticket` from a catalog with 25 tools. It should *not* surface unrelated administration or payout-write capabilities. Importantly, **hiding a tool from a prompt is not an access-control mechanism**. Discovery filtering improves relevance and token usage; independent execution authorization remains mandatory.

Compare two choices:

| Eager tool loading | Progressive tool discovery |
|---|---|
| Simpler for a small tool set | Better fit for large tool inventories |
| More schema tokens upfront | Additional discovery round trip |
| Easy to audit visible tools | Must trace search terms, selected tool IDs, catalog version |
| Can increase selection confusion | Needs relevance tests, fallback and stale-catalog handling |

Instrument discovery events with *catalog version*, *eligible tools count*, *selected stable tool names*, *latency*, and *selection outcome*. Never expose secret internal tools to a user merely because their name matches a query. Verify the chosen Claude deployment's tool-search support before assuming a particular server-side capability exists.

## 6. What to log, what to mask, and what not to collect

The safer default is **structured allowlisting before export**. A sanitizer that merely searches for card numbers is not sufficient: identifiers can appear in JSON, nested objects, URLs, error details, or unexpected formats. Keep only approved metadata values in spans.

| Data | Telemetry policy | Rationale |
|---|---|---|
| Trace/span ID, span name, duration | Allow | Correlation and timing |
| Claude model identifier | Allow (approved deployment only) | Diagnose model differences |
| Input/output token counts, cache-read token count | Allow | Cost/throughput monitoring |
| Tool's stable name, status code category | Allow | Reliability analysis |
| Sanitized tenant surrogate, case correlation ID | Restricted and pseudonymized | Tenant support without direct identity |
| Raw prompt and completion | Do not export by default | May contain confidential content |
| Email, full account number, card number, credentials | Prohibit | Sensitive personal/financial data |
| Raw tool arguments/results, document excerpts | Prohibit by default | High risk of accidental data disclosure |
| Detailed financial authorization audit | Separate restricted audit store | Compliance and accountability |

A regex-based masker can be defense-in-depth for accidental strings, but a production collector should drop unknown attributes, cap lengths, limit cardinality, redact exceptions, and restrict exporters and observability UI access. Prefer a controlled sampling plan (head sampling for normal requests and secured, policy-based tail sampling for errors) rather than raw trace capture for every customer request.

### Observability ownership and retention

Platform engineering owns instrumentation libraries and collector deployment; security/privacy owns the export allowlist, retention and access approvals; application teams own trace correctness and business-level diagnostics; incident operations own dashboards and alert response. Retention periods and compliance obligations must be established by the organization, not assumed from a certification blueprint.

## 7. Useful dashboards and alerts

A production dashboard should answer three independent questions:

**Health:** request throughput, P50/P95/P99 end-to-end latency, error and timeout rates, queue depth, circuit-breaker state, incomplete human handoffs.

**Quality:** retrieval empty-result rate, stale-document rate, grounded-answer failure rate, citations missing, failed schema validations, escalation rate (with human adjudication for consequential results).

**Capacity and cost:** model-specific token usage, cache-read/creation counts, rate-limit/overload events, total cost per accepted outcome, discovery latency, tool-selection retries.

Avoid comparing latency across very different workloads without segmenting by route and model. Metrics should have carefully controlled labels; high-cardinality user IDs, prompts, or document IDs should not become metric dimensions.

### Illustrative SLO and alert

**SLO proposal:** 99% of read-only policy requests finish with a validated answer or explicit safe abstention within the agreed service deadline. **Alert proposal:** Page when the 30-minute error-budget burn is anomalously high, and separately alert on any confirmed cross-tenant retrieval or unauthorized financial write. These are examples to be negotiated, not actual achieved results.

## 8. Reference code — OpenTelemetry plus PII-safe attributes

Install in a local Python 3.9+ environment:

```bash
python -m pip install opentelemetry-api opentelemetry-sdk \
  opentelemetry-exporter-otlp-proto-grpc
```

The following *self-contained teaching example* demonstrates the roadmap's three child spans. The in-memory exporter avoids collecting any real user data or requiring Jaeger. A separate snippet below describes using the OTLP exporter when a local collector exists.

```python
import re
from opentelemetry import trace
from opentelemetry.sdk.trace import TracerProvider
from opentelemetry.sdk.trace.export import SimpleSpanProcessor
from opentelemetry.sdk.trace.export.in_memory_span_exporter import InMemorySpanExporter

EMAIL = re.compile(r"[A-Z0-9._%+-]+@[A-Z0-9.-]+\.[A-Z]{2,}", re.I)
CARD = re.compile(r"(?<!\d)(?:\d[ -]?){13,19}(?!\d)")

ALLOWED = {"model", "input_tokens", "output_tokens",
           "tool_name", "cache_hit", "operation.status"}

def safe_attributes(raw):
    clean = {}
    for key, value in raw.items():
        if key not in ALLOWED:
            continue
        if isinstance(value, bool):
            clean[key] = value
        elif isinstance(value, int) and value >= 0:
            clean[key] = value
        elif isinstance(value, str) and len(value) <= 80:
            if not EMAIL.search(value) and not CARD.search(value):
                clean[key] = value
    return clean

exporter = InMemorySpanExporter()
provider = TracerProvider()
provider.add_span_processor(SimpleSpanProcessor(exporter))
tracer = provider.get_tracer("ccar-p.integration.lesson-3.8")

with tracer.start_as_current_span("claude_request") as root:
    root.set_attributes(safe_attributes({
        "model": "example-model", "input_tokens": 1200,
        "output_tokens": 220, "cache_hit": False,
        "customer_email": "private@example.com"  # dropped
    }))
    with tracer.start_as_current_span("retrieve_chunks") as s:
        s.set_attributes(safe_attributes({"operation.status": "ok"}))
    with tracer.start_as_current_span("call_tool") as s:
        s.set_attributes(safe_attributes({
            "tool_name": "get_refund_status", "operation.status": "unknown"
        }))
    with tracer.start_as_current_span("validate_output") as s:
        s.set_attributes(safe_attributes({"operation.status": "needs_review"}))

spans = exporter.get_finished_spans()
assert len(spans) == 4
assert all("private@example.com" not in str(s.attributes) for s in spans)
assert safe_attributes({"tool_name": "4111 1111 1111 1111"}) == {}
assert safe_attributes({"tool_name": "person@example.com"}) == {}
print("Four spans recorded; sample PII excluded from attributes")
```

**Production caveat:** This example uses custom convenience names; map fields to the appropriate pinned OpenTelemetry GenAI semantic-convention version when instrumenting a production application (e.g., `gen_ai.usage.input_tokens` where applicable). `cache_hit` must be derived from actual supported API usage indicators, not guessed from a configured cache breakpoint. Full production sanitization requires an allowlist at each data-producer *and* collector/export boundary, including events and exception messages. An in-memory exporter only verifies what this example records; it does not prove a production system contains no PII.

**Run a local Jaeger instance (optional, not performed here):** Deploy Jaeger with an OTLP-capable collector, replace `InMemorySpanExporter` with an OTLP gRPC exporter targeting the local receiver, and inspect the span tree by trace ID. Ensure that ports and receiver settings match the Jaeger distribution you installed. Do not connect real banking production data to an unsecured local Jaeger instance.

## 9. Testing and incident drills

Minimum offline tests:

1. Spans preserve one trace ID and correct parent-child relationship.
2. Model and token counts are present when returned by the provider.
3. Unknown tool attributes are dropped by the allowlist.
4. Email and credit-card-like strings do not appear in exported attributes.
5. Raw prompts, tool arguments and exceptions are absent by default.
6. The dashboard surfaces tool timeouts and `unknown` transactional outcomes separately from confirmed failures.
7. A policy-version mismatch is visible in the evidence validation path (using sanitized stable versions).
8. Unauthorized tool invocation is denied even if the discovery layer returns it.
9. One trace follows an asynchronous continuation across queue and worker boundaries.
10. On telemetry collector failure, the business authorization path still executes; telemetry exporter failure must not permit unsafe actions.

**Required security follow-up:** Use synthetic or approved de-identified fixtures for local debugging; independently test exporters, collectors, logs, metrics, retention, and exception handling. Test the tracing implementation with the exact OpenTelemetry SDK version pinned for the project.

## 10. Exam reasoning and architectural trade-offs

The CCAR-P scenario might say: “Agent outcomes are inconsistent, but service logs show every API request succeeded.” The key is distinguishing *technical completion* from *business correctness*. Add cross-service traces and validation evidence, not just more log statements in the model adapter.

A second scenario might say: “A company connected 35 tools, making prompts slow and tool choices unreliable.” Progressive discovery can reduce upfront schemas, but a gateway must still enforce permissions before execution. Tool discovery is not authorization.

A third scenario might say: “Operators want to export every user conversation to debug errors.” The best design uses purpose-limited metadata, secure correlation IDs, restricted audit records, and controlled evidence access; indiscriminate full-content collection is not necessary or proportionate.

**Decision heuristic:** When diagnosing incorrect output, inspect the trace from the earliest untrusted input or stale evidence through model calls, tool results, validation, and human approval. Fix the first broken contract. Treat logs as evidence, not as proof that an unauthorized operation was safe.

## 11. Final architecture decision rule

**Correlate → Instrument → Minimize sensitive data → Discover permitted capabilities → Trace execution → Validate outcomes → Alert → Recover.**

Production readiness requires measurable diagnostic coverage, secure telemetry export, tool authorization, and an on-call process for handling failed business outcomes. Never trade away customer confidentiality to make debugging easier.

---

## Source and provenance notes

**Curriculum-specific facts:** Objectives 3.8.1–3.8.3, 20+ tool scenario, PII-vs-audit design, OpenTelemetry child-span exercise, and local Jaeger exercise come from `professional-roadmap.md`, Lesson 3.8 of the CCAR-P Certification Coach ZIP. The extension to a full application-root trace and explicit data minimization are architectural elaborations.

**Official technical references (checked November 24, 2026):**

- [OpenTelemetry observability primer](https://opentelemetry.io/docs/concepts/observability-primer/) — traces, spans, metrics and logs.
- [OpenTelemetry semantic conventions](https://opentelemetry.io/docs/specs/semconv/) — current attribute conventions and versioning.
- [OpenTelemetry GenAI attribute registry](https://opentelemetry.io/docs/specs/semconv/registry/attributes/gen-ai/) — GenAI-related telemetry vocabulary.
- [OpenTelemetry: Inside the LLM Call](https://opentelemetry.io/blog/2026/genai-observability/) — model/tool span relationship.
- [Claude prompt caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching) — provider usage and cache fields.
- [Claude API skill](https://platform.claude.com/docs/en/agents-and-tools/agent-skills/claude-api-skill) — progressive documentation disclosure as an adjacent concept; not a substitute for tool authorization.

**Limitations:** The code and dashboard targets are instructional, not evidence of a live production system. Actual GenAI semantic convention support, Jaeger deployment details, provider usage fields, and tool search availability must be verified against pinned software versions and the chosen Claude deployment.
