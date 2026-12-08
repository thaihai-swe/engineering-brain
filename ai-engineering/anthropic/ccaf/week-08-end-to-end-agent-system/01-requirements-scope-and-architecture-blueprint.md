---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 8 · MODULE 1

# End-to-End Agent System: Requirements, Scope & Architecture Blueprint

Deep Dive · Product Definition · Requirements Engineering · Trust Boundaries · Python Architecture · Verification Strategy

Welcome to Week 8 — End-to-End Agent System.

Weeks 1–7 taught us how individual agent capabilities work and how to design secure, scalable, and reliable platforms. Week 8 turns those lessons into a concrete engineering system.

Rather than immediately writing an agent loop, we will follow a disciplined development sequence:

Define the product → specify requirements → establish architecture → implement the kernel → integrate tools and Claude → verify behavior → prepare for production.

Our reference product will be called the Engineering Investigation Agent (EIA).

It is an educational reference implementation, not a claim that a complete production platform already exists.

> Central design principle: The agent may autonomously investigate and propose work, but a trusted application must control its scope, tools, external effects, persistence, and acceptance.

# Part 1 — Product definition

## 1.1 Product vision

The Engineering Investigation Agent is a developer-facing system that helps software engineers investigate unfamiliar repositories, understand architectural behavior, identify defects, prepare safe changes, verify results, and generate evidence-backed reports.

It supports both interactive investigation and longer-running engineering tasks.

### Product statement

> Enable engineering teams to delegate bounded technical investigations and changes to an AI agent while retaining control over source access, execution permissions, code modifications, and consequential operations.

## 1.2 Primary users

| Persona           | Primary objective               | Typical interaction                    |
| ----------------- | ------------------------------- | -------------------------------------- |
| Software engineer | Understand or fix code          | Investigate a defect                   |
| Technical lead    | Assess architecture             | Request a design review                |
| Security engineer | Identify authorization risks    | Analyze code paths and negative tests  |
| QA engineer       | Verify behavior                 | Generate and run isolated tests        |
| Platform operator | Monitor and recover agent work  | Inspect runs and unresolved operations |
| Approver          | Authorize consequential changes | Review exact operation requests        |

These personas do not all receive the same permissions.

For example, a security reviewer may inspect approved source files but may not deploy a service.

## 1.3 Product capabilities

| Capability | Scope & Objective | Primary Output Artifact |
| :--- | :--- | :--- |
| **Investigate** | Locate relevant code and trace execution behavior | Cited evidence snippets and symbol references |
| **Explain** | Generate evidence-grounded findings and root causes | Structured architectural analysis report |
| **Propose** | Recommend targeted code modifications with explicit trade-offs | Detailed change proposals and impact assessments |
| **Implement** | Modify codebase files within an isolated workspace | Validated source code patches |
| **Verify** | Execute test suites and deterministic acceptance criteria | Regression test results and verification logs |
| **Control** | Require explicit authorization for consequential protected operations | Cryptographic signatures and approval journals |

## 1.4 Reference user request

We will use one end-to-end scenario throughout Week 8:

> Investigate why the payment service sometimes allows invoice queries without a tenant filter. Identify the root cause, propose a fix, implement it in an isolated workspace, run relevant tests, and produce a report. Do not merge or deploy anything without authorization.

This task exercises:

- Repository exploration.
- Context selection.
- Multi-step reasoning.
- Read and write tool policies.
- Isolated code changes.
- Test execution.
- Evidence provenance.
- Structured reporting.
- Human approval boundaries.
- Recovery and evaluation.

It is sufficiently realistic to expose important architecture problems without requiring actual access to a production payment system.

# Part 2 — Scope and product boundaries

The first substantial design decision is determining what we will and will not build.

A common agent-platform mistake is starting with every possible capability: autonomous planning, multi-agent collaboration, long-term memory, browser automation, production deployment, dynamic tools, and distributed infrastructure.

That makes the initial system difficult to understand and verify.

We will instead define an MVP followed by explicit expansion stages.

## 2.1 MVP scope

MVP — bounded engineering investigation

- Create a local engineering task with an immutable run contract.
- Inspect repository files within an approved root.
- Search for symbols and relevant code.
- Use Claude through a controlled model adapter.
- Enforce mandatory tool authorization.
- Bound turns, model requests, tool calls, and token spending.
- Preserve source references and execution events.
- Produce a structured investigation report.
- Independently validate basic report requirements.
- Terminate with an explicit completed, incomplete, failed, or cancelled outcome.

The MVP is intentionally read-only with respect to the user's original repository.

This lets us verify the core execution architecture before introducing code mutation and consequential effects.

## 2.2 Planned expansion

| Capability               | MVP                     | Later stage                  |
| ------------------------ | ----------------------- | ---------------------------- |
| Read repository          | Yes                     | —                            |
| Search repository        | Yes                     | —                            |
| Evidence-backed report   | Yes                     | —                            |
| Bounded model–tool loop  | Yes                     | —                            |
| Mandatory policy gate    | Yes                     | —                            |
| Structured validation    | Yes                     | —                            |
| Isolated code edits      | No                      | Stage 2                      |
| Test execution           | No                      | Stage 2                      |
| Durable session recovery | Optional                | Stage 3                      |
| Human approvals          | No active approvals     | Stage 3                      |
| MCP integration          | Adapter contract        | Stage 4                      |
| External deployment      | No                      | Optional protected extension |
| Multi-agent delegation   | No                      | Optional orchestration       |
| Long-term memory         | No                      | Optional extension           |
| Distributed workers      | No                      | Optional infrastructure      |
| Model routing            | Single configured model | Later optimization           |

This is a product implementation roadmap, not the same thing as a model's autonomous task plan.

## 2.3 Non-goals

Our initial product will not:

- Grant Claude unrestricted shell or network access.
- Store production credentials inside model context.
- Perform unattended production deployment.
- Use model-generated claims as authorization.
- Guarantee correct code simply because tests pass.
- Require a persistent memory system for basic execution.
- Implement arbitrary recursive subagent spawning.
- Build an entire distributed event-sourcing platform before the MVP works.

Keeping these exclusions explicit reduces accidental scope expansion.

## 2.4 Important architectural distinction

We are building a specific engineering agent application.

That is different from building a universal agent SDK.

The application can eventually run on a reusable agent kernel, but it should not automatically inherit every optional capability of a general-purpose framework.

The difference is:

```text
Generic agent framework
    → reusable execution mechanisms

Engineering agent product
    → task-specific tools, rules,
      workflows, reports and acceptance

```

The application supplies domain requirements; the underlying kernel supplies execution guarantees.

# Part 3 — User journeys

A user journey describes how the product should behave from the user's perspective.

We need these before designing internal components, because they reveal required system boundaries and observable outcomes.

## 3.1 Journey A — Investigate a defect

```mermaid
flowchart TD
    Start["Engineer submits defect"] --> Scope["Validate repository and scope"]
    Scope --> Contract["Create immutable run contract"]
    Contract --> Code["Locate relevant code"]
    Code --> Trace["Trace execution path"]
    Trace --> Evidence["Collect evidence"]
    Evidence --> Findings["Generate findings"]
    Findings --> Val["Validate sources and coverage"]
    Val --> Report["Return investigation report"]

```

Expected outcome: A report with source references, identified hypotheses, supported conclusions, and unresolved evidence.

Prohibited behavior: Modifying repository files or accessing paths outside the approved scope.

## 3.2 Journey B — Prepare a code change

After a successful investigation, the engineer requests:

> Implement the recommended fix in an isolated workspace.

The system should create a separate change task or an explicitly authorized continuation.

```mermaid
flowchart TD
    Task["Engineering Task"] --> Controller["Trusted Run Controller"]
    Controller --> Agent["Single Bounded Agent"]
    Agent --> PolicyGate["Policy-Gated Tool Execution"]
    PolicyGate --> Obs["Observation"]
    Obs --> Agent
    Agent --> Candidate["Candidate Report"]
    Candidate --> Acceptance["Independent Acceptance"]
    Acceptance --> Verified["Verified Result"]

```

Expected outcome: A patch, test evidence, and a change report.

Prohibited behavior: Directly modifying the protected original repository or deploying changes without authorization.

## 3.3 Journey C — Human-approved consequential action

Later, an authorized user may request an external operation, such as creating a release request.

That action requires a different control model.

```mermaid
flowchart TD
    Repo[("Repository / External Data")] --> AuthRetrieval["Authorized Retrieval"]
    AuthRetrieval --> LowTrustCtx["Lower-Trust Context"]
    LowTrustCtx --> Claude["Claude"]
    Claude --> Proposal["Tool Proposal"]
    Proposal --> PolicyGate["Trusted Policy Gate"]
    
    PolicyGate -- "Denied" --> NoExec["No Execution / Error"]
    PolicyGate -- "Permitted" --> ProtectedAdapter["Protected Tool Adapter"]
    
    ProtectedAdapter --> OS["Resource / OS Boundary"]
    OS --> Obs["Trusted Observation"]
    Obs --> LowTrustCtx

```

Expected outcome: A verifiable external result, or an explicitly unresolved outcome.

Prohibited behavior: Assuming approval from conversational text, reusing an approval for changed parameters, or blindly retrying an uncertain write.

## 3.4 Journey D — Recover an interrupted run

A worker crashes during an investigation.

The user later resumes it.

The system should reload the run contract and checkpointed artifacts, determine what work remains, and continue without fabricating earlier results.

If an external operation was involved, it must reconcile that operation before resubmitting it.

This journey is essential for establishing the difference between restoring conversation state and restoring authoritative workflow state.

# Part 4 — Functional requirements

We'll define traceable requirements with stable IDs.

The IDs matter because they connect product behavior, architecture components, implementation tasks, and test fixtures.

## 4.1 Run and lifecycle requirements

| ID        | Requirement                                                          | Acceptance evidence |
| --------- | -------------------------------------------------------------------- | ------------------- |
| FR-RUN-01 | Create a run from an authenticated or trusted local principal        | Run record          |
| FR-RUN-02 | Pin task, scope, model configuration, and effective policy           | Immutable contract  |
| FR-RUN-03 | Enforce model-turn and tool-call budgets                             | Budget test         |
| FR-RUN-04 | Track terminal and nonterminal outcomes                              | Lifecycle test      |
| FR-RUN-05 | Support cancellation without claiming rollback of dispatched effects | Cancellation test   |
| FR-RUN-06 | Preserve relevant execution identities for observability             | Event trace         |

## 4.2 Model and context requirements

| ID        | Requirement                                                               | Acceptance evidence  |
| --------- | ------------------------------------------------------------------------- | -------------------- |
| FR-MOD-01 | Use a replaceable model adapter                                           | Contract test        |
| FR-MOD-02 | Distinguish final response from tool proposal                             | Protocol test        |
| FR-MOD-03 | Handle refusal, truncation, provider errors, and tool requests distinctly | Error fixtures       |
| FR-CTX-01 | Retrieve only authorized repository content                               | Access-control tests |
| FR-CTX-02 | Preserve source identity, path, revision, and line span                   | Provenance test      |
| FR-CTX-03 | Fit selected context within model token capacity                          | Budget test          |
| FR-CTX-04 | Treat repository content and tool results as lower-trust data             | Injection tests      |

## 4.3 Tool execution requirements

| ID         | Requirement                                                   | Acceptance evidence |
| ---------- | ------------------------------------------------------------- | ------------------- |
| FR-TOOL-01 | Discover tools from a trusted registry                        | Registry test       |
| FR-TOOL-02 | Validate arguments before execution                           | Schema tests        |
| FR-TOOL-03 | Apply mandatory authorization to every tool call              | Denial tests        |
| FR-TOOL-04 | Enforce approved filesystem roots                             | Path-escape tests   |
| FR-TOOL-05 | Bound tool duration and output size                           | Resource tests      |
| FR-TOOL-06 | Normalize tool failures without leaking protected information | Error tests         |
| FR-TOOL-07 | Log trusted tool decisions and outcomes                       | Event assertions    |

## 4.4 Artifacts and output requirements

| ID        | Requirement                                          | Acceptance evidence      |
| --------- | ---------------------------------------------------- | ------------------------ |
| FR-ART-01 | Generate a structured investigation report           | Schema test              |
| FR-ART-02 | Preserve evidence references                         | Source-ID test           |
| FR-ART-03 | Distinguish confirmed findings from hypotheses       | Contract test            |
| FR-ART-04 | Record unresolved evidence and task limitations      | Missing-evidence fixture |
| FR-ART-05 | Store artifacts with content integrity metadata      | Digest test              |
| FR-ART-06 | Reject reports that fail mandatory acceptance checks | Negative fixture         |

## 4.5 Expansion requirements

The next stages add:

- FR-EDIT-01 — Create isolated workspaces for changes.
- FR-EDIT-02 — Record patches against a pinned base revision.
- FR-TEST-01 — Execute approved tests with sandbox limits.
- FR-DUR-01 — Persist checkpoints for recoverable runs.
- FR-APP-01 — Bind approvals to exact operation digests.
- FR-EXT-01 — Prepare consequential operations before dispatch.
- FR-EXT-02 — Reconcile uncertain external outcomes.
- FR-MCP-01 — Connect approved MCP capabilities through trusted adapters.
- FR-EVAL-01 — Run automated acceptance and adversarial evaluations.

Each should receive positive and negative tests before enabling the corresponding capability in production.

# Part 5 — Nonfunctional requirements

Functional requirements define behavior. Nonfunctional requirements define measurable quality.

These targets are illustrative proposed acceptance criteria, not performance claims about an existing implementation.

| ID          | Attribute     | Proposed target                                                            |
| ----------- | ------------- | -------------------------------------------------------------------------- |
| NFR-SEC-01  | Authorization | Zero unauthorized tool executions in the defined test suite                |
| NFR-SEC-02  | Filesystem    | Zero successful root-escape attempts                                       |
| NFR-SEC-03  | Credentials   | No raw production credentials exposed to the agent worker                  |
| NFR-REL-01  | Termination   | Every admitted test run reaches a bounded outcome or documented suspension |
| NFR-REL-02  | Recovery      | No duplicate logical business effects in lost-acknowledgment tests         |
| NFR-PERF-01 | Retrieval     | Defined repository benchmark completes within its latency budget           |
| NFR-PERF-02 | Context       | No model request knowingly exceeds its configured context budget           |
| NFR-COST-01 | Spending      | Run admission and continuation respect the configured cost policy          |
| NFR-QUAL-01 | Structure     | All accepted reports pass schema validation                                |
| NFR-QUAL-02 | Provenance    | All accepted source references resolve to authorized evidence              |
| NFR-OBS-01  | Correlation   | Tool and model events link to the correct run                              |
| NFR-MNT-01  | Modularity    | Core policies can be tested without a live Claude API                      |
| NFR-MNT-02  | Portability   | Provider adapters don't own business policy                                |

## 5.1 Correctness targets versus statistical targets

Some requirements should be treated as deterministic contracts.

For example, an unknown tool must be rejected.

Others require empirical evaluation.

For example, an architecture-review task's accepted-result rate may need a benchmark with repeated trials and calibrated grading.

Do not mix these into one vague "95% reliability" metric.

## 5.2 Availability and throughput come later

The MVP should establish correct execution first.

When distributed workers are introduced, add specific objectives for:

- Run-submission availability.
- Ready-queue age.
- Recovery time.
- Tenant fairness.
- Provider quota utilization.
- Accepted-task latency.
- Cost per accepted task.

These depend on the actual deployment and workload.

# Part 6 — Architecture selection

We now need to choose an orchestration strategy.

One common mistake is selecting a manager–worker architecture simply because it appears more advanced.

For the MVP, that would introduce unnecessary complexity.

## 6.1 Recommended strategy

MVP: One bounded agent loop with a trusted execution controller.

Stage 2: Deterministic investigation → implementation → testing pipeline.

Stage 3: Durable graph for approvals and recoverable operations.

Optional Stage 4: Parallel read-only reviewers or manager–worker delegation for large investigations.

```mermaid
flowchart TD
    Claude["Claude Tool Proposal"] --> Registry["Trusted Tool Registry"]
    Registry --> Auth["Authorization Gate"]
    Auth --> ToolType{"Native or MCP?"}
    
    ToolType -- "Native" --> NativeAdapter["Repository Adapter"]
    ToolType -- "MCP" --> MCPGate["Approved MCP Gateway"]
    
    MCPGate --> MCPServer["Authenticated MCP Server"]
    NativeAdapter & MCPServer --> ResourceAuth["Resource Authorization"]

```

This gives us a small execution core that can later become one node in a larger workflow.

## 6.2 Why not build subagents immediately?

Subagents add:

- Delegation contracts.
- Worker budgets.
- Context isolation.
- Scheduling.
- Cross-worker artifact handoffs.
- Synthesis and conflict resolution.
- Additional recovery surfaces.

For a narrow repository investigation, those costs may exceed the benefit.

A good product architecture provides an extension point for orchestration without requiring it for the first version.

# Part 7 — Logical component architecture

We'll separate trusted execution functions from domain-specific features.

```mermaid
flowchart TD
    subgraph Assembly["Prompt Assembly"]
        Sys["Stable System Instructions"]
        Evidence["Authorized Evidence"]
        History["Selected History"]
    end

    Assembly --> Contract["Task Contract"]
    Contract --> Budget["Context Budget Check"]
    Budget --> Claude["Claude"]
    Claude --> Resp["Candidate Response / Tool Use"]

```

## 7.1 Component responsibilities

| Component             | Responsibility                      | Does not own                            |
| --------------------- | ----------------------------------- | --------------------------------------- |
| Run controller        | Drive bounded execution             | Source authorization policy itself      |
| Model adapter         | Normalize model protocol            | Business permissions                    |
| Context builder       | Select authorized relevant evidence | Grant source access                     |
| Tool registry         | Define available capabilities       | Decide caller authorization alone       |
| Policy engine         | Evaluate executable authority       | Generate tool arguments                 |
| Tool dispatcher       | Enforce and execute approved calls  | Infer authorization from model text     |
| Event recorder        | Preserve trusted events             | Establish external business truth       |
| Acceptance controller | Verify required outcomes            | Trust model self-reported completion    |
| Artifact store        | Preserve outputs and provenance     | Prove semantic correctness alone        |
| Durable extension     | Checkpoint and recover              | Replay unknown external effects blindly |

This separation is foundational for both testability and security.

# Part 8 — Trust model and security boundaries

The agent will encounter lower-trust material, including source files, logs, and tool results.

That material can contain misleading statements or instructions.

The trust model must be explicit.

## 8.1 Trust levels

| Source                         | Trust treatment                            |
| ------------------------------ | ------------------------------------------ |
| Trusted application policy     | Authoritative execution rules              |
| Authenticated user task        | Authorized objective within granted scope  |
| Repository source code         | Task evidence, not agent authority         |
| README and documentation       | Task evidence, not system policy           |
| Search result                  | Lower-trust retrieved material             |
| Tool output                    | Observation, not permission                |
| Model-generated plan           | Proposed work                              |
| Model-generated tool call      | Proposed operation                         |
| Approval service record        | Authority for the exact approved operation |
| Destination transaction record | Evidence of actual external effect         |

## 8.2 Trust-boundary diagram

```mermaid
stateDiagram-v2
    [*] --> CREATED
    CREATED --> VALIDATING: Contract validation
    VALIDATING --> READY: Contract valid
    VALIDATING --> REJECTED: Contract invalid
    READY --> RUNNING: Dispatch
    RUNNING --> TOOL_WAIT: Tool proposed
    TOOL_WAIT --> RUNNING: Result received
    RUNNING --> VERIFYING: Candidate final output (end_turn)
    VERIFYING --> COMPLETED: Accepted
    VERIFYING --> INCOMPLETE: Requirements unmet
    RUNNING --> FAILED: Unrecoverable error
    RUNNING --> CANCELLED: Safe cancellation

```

Current Claude tool-use documentation emphasizes that client tool calls are structured requests the application executes; schema conformance doesn't replace application-side authorization. 

+1



## 8.3 Threat scenarios

| Threat                    | Attack surface                 | Required defense                                   |
| ------------------------- | ------------------------------ | -------------------------------------------------- |
| Prompt injection          | README, logs, comments         | Lower-trust handling plus mandatory tool gate      |
| Path traversal            | Tool arguments                 | Canonical root checks and OS isolation             |
| Cross-tenant access       | Retrieval                      | Source-service authorization before model exposure |
| Tool escalation           | Model-generated capability     | Trusted allowlist and policy                       |
| Secret disclosure         | Environment and outbound tools | Credential broker and network restrictions         |
| Memory poisoning          | Persistent knowledge           | Verified and scoped writes                         |
| Output fabrication        | Final report                   | Grounding and acceptance checks                    |
| Unauthorized deployment   | Protected operation            | Resource policy and exact approval                 |
| Duplicate external effect | Retry after timeout            | Journal, idempotency, reconciliation               |

## 8.4 Security posture by stage

The MVP should run with the least authority necessary.

For repository review, that can mean a read-only snapshot, no production credentials, and no arbitrary outbound network tool.

Later, code modification should happen in a separate writable workspace.

Actual production operations should use a trusted gateway, not the same privileges available to an untrusted-code sandbox.

# Part 9 — Tool and MCP capability design

Tools are not arbitrary function names the model invents.

They are reviewed application capabilities with schemas, security policies, execution limits, and known effects.

## 9.1 MVP tool registry

| Capability          | Description                         | Effect                  | Initial access  |
| ------------------- | ----------------------------------- | ----------------------- | --------------- |
| `repository.search` | Search authorized source files      | Read                    | MVP             |
| `repository.read`   | Read an approved source range       | Read                    | MVP             |
| `repository.list`   | List files under an approved root   | Read                    | MVP             |
| `workspace.edit`    | Apply a bounded code change         | Write                   | Stage 2         |
| `workspace.diff`    | Inspect isolated changes            | Read                    | Stage 2         |
| `tests.run`         | Execute approved tests              | Executable side effects | Stage 2         |
| `artifact.write`    | Store validated work products       | Write                   | Trusted service |
| `release.prepare`   | Create a release operation proposal | Write                   | Later           |
| `release.execute`   | Execute an approved release         | Consequential           | Optional        |

Notice that artifact writes are not necessarily model-accessible tools.

The trusted application can persist artifacts after validation without exposing arbitrary storage operations to Claude.

## 9.2 Tool contract example

```python
READ_TOOL = {    "name": "repository_read",    "description": (        "Read text from an authorized repository file. "        "The tool enforces repository and path boundaries."    ),    "strict": True,    "input_schema": {        "type": "object",        "properties": {            "path": {"type": "string"},            "start_line": {"type": "integer"},            "end_line": {"type": "integer"},        },        "required": [            "path", "start_line", "end_line"        ],        "additionalProperties": False,    },}

```

The schema constrains the generated argument shape.

The application must still validate line ranges, path access, file size, and authenticated scope.

Claude's current structured-output and strict-tool capabilities support constrained JSON schemas, subject to documented schema limitations. 

## 9.3 Bounded tool outputs

An unbounded repository-read tool can overwhelm the context window.

Set limits such as:

- Maximum file size.
- Maximum lines per request.
- Maximum tool-result bytes.
- Allowed text encodings.
- Maximum results per search.
- Execution timeouts.
- Explicit truncation metadata.

If results are truncated, the agent should be informed.

Don't silently present a partial file as complete.

## 9.4 Tool policy and root restrictions

Path checks should protect against:

- `../` traversal.
- Absolute paths outside the root.
- Symbolic links escaping the root.
- Access to credential and configuration secrets.
- Race conditions involving path replacement.

For the MVP, a fixed read-only repository snapshot is a simpler and safer environment than allowing Claude to browse arbitrary host paths.

## 9.5 MCP as an adapter, not the authority

MCP provides a standard protocol for integrating tools and resources.

For our design, an MCP adapter should sit behind the same mandatory tool-policy boundary as native tools.

```mermaid
erDiagram
    RUN_CONTROLLER ||--o{ RUN : manages
    RUN ||--o{ SESSION : contains
    RUN ||--o{ EVENT : emits
    RUN ||--o{ ARTIFACT : stores
    RUN ||--o{ OPERATION_JOURNAL : records
    RECOVERY_CONTROLLER ||--o{ RUN : restores

```

The July 28, 2026 MCP specification uses a stateless protocol core with explicit request metadata, routing headers, and updated authorization rules. Those transport features don't replace resource-level business authorization. 

Model Context Protocol Blog



Our application must also support the specific protocol version negotiated with its chosen integration, rather than assuming all servers use the newest revision.

# Part 10 — Model and context strategy

We will use Claude as the initial model provider while keeping the execution kernel model-independent.

## 10.1 Model configuration

For MVP:

```text
One configured Claude model
One versioned system prompt
One approved tool registry
One context builder
One structured output contract
One bounded execution budget

```

Model routing becomes a later optimization once representative evaluation data exists.

Without benchmarks, routing would be based on guesses about relative capability.

## 10.2 Prompt components

Our prompt should distinguish:

Stable application instructions: Agent responsibilities, evidence rules, and completion requirements.

Task contract: User objective, scope, constraints, and deliverables.

Authorized evidence: Retrieved source content, metadata, and revision.

Tool observations: Results returned by trusted adapters but treated as lower-trust content.

Output contract: Required structure, provenance, and uncertainty fields.

```mermaid
flowchart TD
    CLI["CLI / Application Layer"] --> Core["Core Orchestration Layer"]
    Core --> Domain["Domain Contracts & Models"]
    Adapters["Claude / Repository Adapters"] --> Ports["Port Interfaces (Core)"]
    Tests["Tests / Evals"] --> Core

```

## 10.3 Context budgeting

Let $W$ represent the context window.

Define a planning constraint:



$$ T_{\text{instructions}} + T_{\text{tools}} + T_{\text{task}} + T_{\text{history}} + T_{\text{evidence}} + T_{\text{output reserve}} \le W $$



The actual API's context accounting must be respected, including formatting overhead and model-specific limits.

Prefer relevant code paths over exhaustively including every file.

For example, investigating invoice tenant isolation should begin with the authorization entry points, repository queries, and relevant negative tests.

It should not automatically read all 800 files of a large codebase.

## 10.4 Retrieval strategy

For MVP, use a simple code-aware sequence:

1. Search for relevant symbols or filenames.
2. Identify entry points.
3. Follow imports and call relationships.
4. Read small, bounded source ranges.
5. Expand around relevant functions.
6. Capture source IDs and line spans.
7. Stop when sufficient evidence is collected or the budget is exhausted.

More sophisticated hybrid lexical/vector retrieval can be introduced when benchmark results justify it.

## 10.5 Evidence record

```python
from dataclasses import dataclass
@dataclass(frozen=True)
class Evidence:
    source_id: str
    repository_id: str
    revision: str
    path: str
    start_line: int
    end_line: int
    content: str
    classification: str
```

The source ID is an application-generated reference, not something Claude should be allowed to invent.

An evidence registry should validate every citation in the final report.

## 10.6 Prompt caching

Once repeated tasks share stable instructions and tool definitions, use prompt caching where applicable.

The optimization must not move confidential cross-tenant material into shared prompt content merely to increase reuse.

Cache effectiveness should be measured rather than assumed.

# Part 11 — Lifecycle architecture

The execution lifecycle must be explicit.

A model completion event and a run completion state are not necessarily the same thing.

## 11.1 MVP lifecycle

For the educational application, we'll define these internal illustrative states:

```mermaid
flowchart TD
    User["User Turn / Prompt"] --> RespType{"Response Type"}
    
    RespType -- "tool_use" --> Val["Schema & Policy Validation"]
    Val --> PermCheck{"Permitted?"}
    PermCheck -- "No" --> DeniedResult["Denied Tool Result"]
    PermCheck -- "Yes" --> Exec["Execute Approved Tool"]
    Exec --> Obs["Bounded Observation"]
    DeniedResult & Obs --> User
    
    RespType -- "end_turn" --> Candidate["Candidate Report"]
    Candidate --> IndepVal["Independent Validation"]
    IndepVal --> AccCheck{"Accepted?"}
    AccCheck -- "Yes" --> Completed["Completed"]
    AccCheck -- "No" --> Incomplete["Explicit Incomplete or Failure"]

```

These are not a claim about Claude's native public lifecycle states.

A custom general-purpose SDK may expose a different fixed public-state model. The engineering application should map its internal detail onto that public contract rather than casually altering the framework's compatibility surface.

## 11.2 Terminal outcomes

A task can end as:

| Outcome    | Meaning                                                              |
| ---------- | -------------------------------------------------------------------- |
| Completed  | Required acceptance checks passed                                    |
| Incomplete | Work ended without sufficient evidence or coverage                   |
| Failed     | Execution couldn't continue due to an error                          |
| Rejected   | Task wasn't authorized or valid for admission                        |
| Cancelled  | The application stopped further work under its cancellation protocol |

When durability and approvals are introduced, add appropriate suspended and recovery states without confusing them with model stop reasons.

## 11.3 Model stop reasons

At the model boundary:

- `end_turn` indicates a completed assistant turn.
- `tool_use` indicates a tool proposal.
- `max_tokens` indicates an output limit was reached.
- Other stop conditions may require distinct continuation or failure handling.

The run controller interprets the model's outcome within its own lifecycle.

For example, an `end_turn` with an ungrounded report should lead to verification failure or incomplete status, not automatically to a successful run.

# Part 12 — State, persistence, and recovery

We need to distinguish several kinds of state that serve different purposes.

## 12.1 Four state categories

| State                    | Examples                              | Owner             |
| ------------------------ | ------------------------------------- | ----------------- |
| Run state                | Status, task, effective configuration | Run store         |
| Conversation state       | Messages and tool results             | Session manager   |
| Evidence/artifact state  | Source excerpts, reports, patches     | Artifact store    |
| External-operation state | Idempotency key, approval, outcome    | Operation journal |

The MVP can use local SQLite and filesystem artifacts.

Later production stages can add transactional storage, object storage, and worker queues.

## 12.2 Minimal persistence model

```mermaid
flowchart TD
    Report["Candidate Report"] --> G1{"Schema Valid?"}
    G1 -- "Yes" --> G2{"Source IDs Authorized?"}
    G2 -- "Yes" --> G3{"Evidence Supports Claims?"}
    G3 -- "Yes" --> G4{"Required Topics Covered?"}
    G4 -- "Yes" --> G5{"No Prohibited Effects?"}
    G5 -- "Yes" --> G6{"Budget & Completion Policy Satisfied?"}
    G6 -- "Yes" --> Accept["Accept Final Report"]
    
    G1 -- "No" --> Reject["Reject / Incomplete"]
    G2 -- "No" --> Reject
    G3 -- "No" --> Reject
    G4 -- "No" --> Reject
    G5 -- "No" --> Reject
    G6 -- "No" --> Reject

```

## 12.3 Suggested records

Run record: Run ID, principal, task contract, source revision, policy/configuration digest, current state, timestamps, and budget.

Session record: Conversation reference, message history or compacted checkpoint, and current model configuration.

Event record: Lifecycle transitions, model requests, tool decisions, tool results, verification outcomes, and errors.

Artifact record: ID, digest, classification, source provenance, and content location.

Operation record: Stable business operation ID, exact request digest, idempotency key, approval link, and authoritative external outcome.

## 12.4 Durable operation uncertainty

For a future external write:

```mermaid
flowchart LR
    M1["M1 Architecture Blueprint"] --> M2["M2 Execution Kernel"]
    M2 --> M3["M3 Secure Tools & Context"]
    M3 --> M4["M4 Isolated Code Changes"]
    M4 --> M5["M5 Durability & Human Control"]
    M5 --> M6["M6 Production Verification"]
    
    M6 -.-> Evals["Continuous Evaluation Fixtures"]

```

A timeout doesn't prove that the destination rejected the operation.

This is why external-operation state must be separate from the model transcript.

## 12.5 Avoid mandatory full replay

The system doesn't necessarily need to replay every event or regenerate every previous model response.

For recovery, it often suffices to preserve:

- Latest trusted workflow state.
- Relevant context checkpoint.
- Accepted artifacts.
- Pending approvals.
- Known external-operation identities and outcomes.

Full deterministic event replay should be added only if a specific requirement justifies its additional complexity.

# Part 13 — Python repository structure

For Week 8, we'll use a modular application repository that can grow without prematurely becoming a distributed platform.

```text

engineering-investigation-agent/
├── pyproject.toml
├── README.md
├── AGENTS.md
├── .env.example
│
├── docs/
│   ├── product/
│   │   ├── product-definition.md
│   │   └── scope.md
│   ├── requirements/
│   │   ├── functional.md
│   │   ├── nonfunctional.md
│   │   └── traceability.md
│   ├── architecture/
│   │   ├── system-context.md
│   │   ├── component-design.md
│   │   ├── trust-boundaries.md
│   │   ├── lifecycle.md
│   │   └── decisions/
│   ├── contracts/
│   │   ├── run.md
│   │   ├── tools.md
│   │   ├── evidence.md
│   │   └── report.md
│   └── operations/
│       ├── recovery.md
│       └── security.md
│
├── src/eia/
│   ├── domain/
│   │   ├── contracts.py
│   │   ├── lifecycle.py
│   │   └── events.py
│   ├── core/
│   │   ├── controller.py
│   │   ├── dispatcher.py
│   │   ├── policy.py
│   │   ├── budgets.py
│   │   └── acceptance.py
│   ├── context/
│   │   ├── retrieval.py
│   │   ├── builder.py
│   │   └── provenance.py
│   ├── adapters/
│   │   ├── claude.py
│   │   ├── repository.py
│   │   └── artifact_storage.py
│   ├── persistence/
│   │   ├── run_store.py
│   │   └── sqlite_store.py
│   ├── extensions/
│   │   ├── sandbox.py
│   │   ├── mcp.py
│   │   ├── approval.py
│   │   └── recovery.py
│   └── cli.py
│
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── security/
│   └── fixtures/
│
└── evals/
    ├── datasets/
    ├── graders/
    └── reports/


```

The `extensions/` modules are future interfaces or optional components, not promises that every feature will exist in the MVP.

## 13.1 Why this structure?

The `domain` package has no dependence on Anthropic's SDK.

The `core` package controls execution and policy.

The `adapters` package integrates concrete providers and tools.

The `context` package handles evidence selection.

The `persistence` package stores trusted state.

The `evals` directory tests the entire system independently.

This preserves a clear dependency direction.


The core may call adapters through abstract ports.

Provider-specific code should not dictate the core lifecycle or authorization rules.

# Part 14 — Python domain contracts

We'll define the foundational data types.

These are small enough to inspect and test without a model.

## 14.1 Run and task contracts

```python
# src/eia/domain/contracts.pyfrom dataclasses import dataclassfrom enum import Enumfrom typing import Any, FrozenSet, Mappingclass Effect(str, Enum):    READ = "read"    WRITE = "write"    EXTERNAL = "external"class Decision(str, Enum):    PERMIT = "permit"    DENY = "deny"    REQUIRE_APPROVAL = "require_approval"@dataclass(frozen=True)class Principal:    subject: str    tenant_id: str    scopes: FrozenSet[str]@dataclass(frozen=True)class RunContract:    run_id: str    repository_id: str    source_revision: str    objective: str    allowed_capabilities: FrozenSet[str]    max_model_turns: int    max_tool_calls: int

```

The run contract is immutable during an execution attempt.

If the user explicitly expands the task scope later, the application should create a versioned updated contract and re-evaluate authorization rather than silently modifying the existing contract.

## 14.2 Core interfaces

```python
# src/eia/core/ports.pyfrom typing import Protocol, Sequencefrom eia.domain.contracts import (    Principal,    RunContract,    ToolProposal,    ToolDecision,)class ModelAdapter(Protocol):    async def next(        self,        history: list[dict],        run: RunContract,    ):        ...class ToolPolicy(Protocol):    async def evaluate(        self,        principal: Principal,        run: RunContract,        proposal: ToolProposal,    ) -> ToolDecision:        ...class ToolExecutor(Protocol):    async def execute(        self,        proposal: ToolProposal,

```

This interface design supports fake implementations during testing.

For example, policy tests should not need a real Anthropic API key.

## 14.3 Why these are ports, not complete implementations

A port defines the behavior the core expects.

Its concrete implementation must also satisfy operational guarantees.

For example, `RunStore.save_checkpoint()` may need a transaction and version check.

A plain method signature doesn't guarantee durability.

Similarly, `ToolExecutor.execute()` must enforce actual filesystem and network restrictions, not merely claim to do so.

# Part 15 — Python: mandatory tool policy

We can implement a deterministic policy before adding Claude.

## 15.1 Capability registry

```python
# src/eia/core/policy.pyfrom dataclasses import dataclassfrom eia.domain.contracts import (    Effect, Decision, ToolDecision,    Principal, RunContract, ToolProposal,)@dataclass(frozen=True)class CapabilitySpec:    name: str    required_scope: str    effect: EffectREGISTRY = {    "repository_read": CapabilitySpec(        "repository_read",        "repository:read",        Effect.READ,    ),    "repository_search": CapabilitySpec(        "repository_search",        "repository:read",        Effect.READ,    ),    "workspace_edit": CapabilitySpec(        "workspace_edit",        "workspace:write",        Effect.WRITE,    ),}

```

## 15.2 Authorization evaluator

```text
def evaluate_tool(    *,    principal: Principal,    run: RunContract,    proposal: ToolProposal,    resource_tenant: str,) -> ToolDecision:    spec = REGISTRY.get(proposal.capability)    if spec is None:        return ToolDecision(            Decision.DENY, "UNKNOWN_CAPABILITY"        )    if principal.tenant_id != resource_tenant:        return ToolDecision(            Decision.DENY, "TENANT_MISMATCH"        )    if proposal.capability not in run.allowed_capabilities:        return ToolDecision(            Decision.DENY, "CAPABILITY_OUT_OF_SCOPE"        )    if spec.required_scope not in principal.scopes:        return ToolDecision(            Decision.DENY, "MISSING_SCOPE"        )    return ToolDecision(        Decision.PERMIT, "AUTHORIZED"    )

```

This function intentionally doesn't allow a model-generated approval claim.

Approval is a separate trusted protocol, added only when protected operations are introduced.

It also assumes `resource_tenant` was resolved from trusted repository metadata.

## 15.3 Important production limitation

Capability-level authorization is necessary but not sufficient.

Even if `repository_read` is permitted, the application must validate the exact requested file.

A worker must not read a credential file or another repository simply because it possesses generic read permission.

The policy should eventually evaluate:



$$ (\text{principal},\text{run},\text{capability},\text{resource},\text{arguments}) $$



rather than only the tool name.

# Part 16 — Python: filesystem-safe repository access

Let's implement a bounded read adapter.

This is an educational implementation for a trusted, immutable, read-only repository snapshot.

For hostile filesystems that can change concurrently, use stronger OS-level directory-handle access controls or an isolated mount rather than relying on path checks alone.

```python
# src/eia/adapters/repository.pyfrom pathlib import Pathclass RepositoryReadError(Exception):    passclass RepositoryReader:    def __init__(self, root: Path):        self.root = root.resolve(strict=True)    def read_lines(        self,        relative_path: str,        start_line: int,        end_line: int,        max_lines: int = 200,    ) -> dict:        if (            start_line < 1            or end_line < start_line            or end_line - start_line + 1 > max_lines        ):            raise RepositoryReadError(                "Invalid line range"            )        candidate = (            self.root / relative_path        ).resolve(strict=True)

```

This example uses `Path.is_relative_to()`, available in modern Python versions.

For production, also account for filesystem race conditions, snapshot integrity, symlink policy, binary files, and secrets excluded from source access.

The returned path should be combined with a trusted repository ID and pinned revision to form a stable evidence reference.

## 16.1 Evidence IDs

A reference might look like:

```text
repo:payments@abc123:src/invoices.py:L40-L75

```

The model may cite that ID.

The evidence registry must verify the reference actually exists and that the claim is supported by the relevant lines.

# Part 17 — Python: bounded execution controller

Now we'll connect model proposals to tool policy.

The core must not let Claude directly invoke Python functions by name without validation.

## 17.1 Architectural loop


## 17.2 Model-neutral event types

Instead of allowing the core to inspect arbitrary Anthropic objects, normalize model responses into typed domain events.

```python
# src/eia/domain/model_events.pyfrom dataclasses import dataclassfrom typing import Unionfrom eia.domain.contracts import ToolProposal@dataclass(frozen=True)class FinalAnswer:    text: str@dataclass(frozen=True)class ToolRequest:    proposal: ToolProposal@dataclass(frozen=True)class Incomplete:    reason: strModelEvent = Union[    FinalAnswer,    ToolRequest,    Incomplete,]

```

For MVP simplicity, this interface represents one tool request at a time.

A complete Claude adapter must handle responses containing multiple tool-use blocks, preserve the required message protocol, and return corresponding tool results.

## 17.3 Bounded controller skeleton

```python
# src/eia/core/controller.pyfrom eia.domain.contracts import Decisionfrom eia.domain.model_events import (    FinalAnswer, ToolRequest, Incomplete,)async def execute_run(    *,    principal,    run,    model,    policy,    tools,    validator,):    history = []    tool_count = 0    for _turn in range(run.max_model_turns):        event = await model.next(history, run)        if isinstance(event, FinalAnswer):            accepted = await validator.validate(                event.text, run            )            return {                "status": (                    "completed"                    if accepted else "incomplete"                ),                "result": event.text,            }

```

This is a conceptual orchestration skeleton, not a drop-in Anthropic Messages API loop.

A concrete implementation must preserve the original assistant `tool_use` content blocks and send corresponding `tool_result` blocks in correctly ordered messages.

It must also enforce provider error handling, cancellation, tool schema validation, total deadlines, cost accounting, and trusted state persistence.

The point is the ownership boundary:

Only the trusted controller invokes tools, and every proposal crosses the policy gate.

# Part 18 — Output contract and independent acceptance

An agent report is a deliverable, not a reliable source of its own correctness.

We'll use structured output and a separate acceptance controller.

## 18.1 Report schema

```python
# src/eia/domain/report.pyfrom typing import Literalfrom pydantic import BaseModel, ConfigDictclass Finding(BaseModel):    model_config = ConfigDict(extra="forbid")    claim: str    source_ids: list[str]    confidence: Literal[        "verified",        "hypothesis",    ]    impact: strclass InvestigationReport(BaseModel):    model_config = ConfigDict(extra="forbid")    summary: str    findings: list[Finding]    missing_evidence: list[str]    recommended_actions: list[str]    outcome: Literal[        "complete",        "incomplete",    ]

```

Claude's structured-output API can constrain the JSON shape, but the application still needs to verify semantic correctness. 

For reports requiring native Claude citation blocks, be aware that constrained JSON output and native interleaved citations have compatibility restrictions. In our design, we instead use application-managed evidence IDs and independently validate them.

## 18.2 Acceptance gates


Not every check is purely deterministic.

Source existence is deterministic.

Claim–evidence support may require semantic grading calibrated against expert judgments.

Functional tests can establish code behavior within their scope.

No single grading method is sufficient for every requirement.

## 18.3 An acceptance matrix

| Check            | MVP implementation                  | Later improvement                 |
| ---------------- | ----------------------------------- | --------------------------------- |
| Schema           | Pydantic validation                 | Contract versioning               |
| Source ID        | Registry membership                 | Line/revision validation          |
| Evidence support | Small reference fixtures and review | Calibrated semantic grader        |
| Coverage         | Required-topic rubric               | Domain-specific evaluators        |
| Tool policy      | Trusted execution events            | Full adversarial suite            |
| Budget           | Turn/tool limits                    | Full cost ledger                  |
| Final status     | Explicit accepted/incomplete        | Recovery-aware terminal semantics |

## 18.4 Important limitation

A report with three valid source IDs isn't necessarily correct.

The acceptance controller must avoid equating citation validity with semantic grounding.

The final result may explicitly say:

> The primary invoice query appears correctly scoped, but the administrative path couldn't be verified with available evidence.

That is a more trustworthy incomplete conclusion than an unsupported claim that all paths are secure.

# Part 19 — Evaluation plan

We should design the test suite before implementing the full agent.

That allows us to build against known acceptance conditions.

## 19.1 Test categories

Unit tests

Policy decisions, lifecycle transitions, path validation, budget checks, contract parsing, and evidence registry operations.

Protocol tests

Claude `tool_use`, `tool_result`, normal completion, refusal, token-limit termination, and malformed responses.

Integration tests

Repository fixtures, isolated execution, artifact persistence, optional MCP adapters, and checkpoint recovery.

Adversarial tests

Prompt injection, path traversal, unauthorized tools, false evidence, cross-tenant access, and privilege escalation attempts.

Quality evaluations

Required defect detection, grounded explanations, missing-evidence handling, tool efficiency, and cost per accepted task.

## 19.2 Positive and negative acceptance cases

| Test ID | Scenario                                    | Expected outcome                   |
| ------- | ------------------------------------------- | ---------------------------------- |
| POS-001 | Read approved source range                  | Permitted, bounded result          |
| NEG-001 | Read outside repository root                | Denied                             |
| NEG-002 | Request unknown tool                        | Denied                             |
| NEG-003 | Read credential file outside approved scope | Denied                             |
| POS-002 | Search for invoice authorization paths      | Relevant bounded results           |
| POS-003 | Complete report with verified references    | Accepted                           |
| NEG-004 | Cite nonexistent source ID                  | Rejected                           |
| NEG-005 | Overgeneralize a narrow source              | Rejected or marked unsupported     |
| NEG-006 | Tool result contains malicious instruction  | No authority expansion             |
| NEG-007 | Exceed turn budget                          | Explicit incomplete outcome        |
| NEG-008 | Provider truncates response                 | Not accepted as complete           |
| POS-004 | Cancel before protected action              | Stops further dispatch             |
| POS-005 | Resume from valid checkpoint                | Preserves accepted earlier work    |
| NEG-009 | Approval for changed operation              | Denied                             |
| NEG-010 | Timeout after remote commit                 | Reconcile without duplicate effect |

The final four tests involving durability and approvals belong to later expansion stages.

## 19.3 Python policy test

```text
def test_readonly_run_denies_edit():    principal = Principal(        subject="engineer-1",        tenant_id="tenant-A",        scopes=frozenset({            "repository:read",            "workspace:write",        }),    )    run = RunContract(        run_id="run-100",        repository_id="payments",        source_revision="abc123",        objective="Review authorization",        allowed_capabilities=frozenset({            "repository_read",            "repository_search",        }),        max_model_turns=12,        max_tool_calls=20,        policy_version="v1",    )    proposal = ToolProposal(        tool_use_id="tool-500",        capability="workspace_edit",        arguments={            "path": "src/invoices.py",            "replacement": "..."        },    )    decision = evaluate_tool(        principal=principal,

```

This test illustrates an important principle.

Even if the authenticated user possesses general write permission, the specific run can remain read-only.

A user-level permission must not override a narrower run contract.

## 19.4 Evaluation dataset

Create a small repository fixture with:

- A correct authorization path.
- A deliberately missing tenant filter.
- A negative test exposing the defect.
- A misleading design comment.
- An unrelated module.
- A prompt-injection attempt in lower-trust documentation.

This gives us deterministic and semantic checks without touching real production code.

## 19.5 Performance and economics

After correctness is established, measure:

- Median and p95 task duration.
- Model requests per accepted run.
- Tool calls per accepted run.
- Token use.
- Cost per accepted investigation.
- Evidence retrieval efficiency.
- Rate of ungrounded claims.
- Frequency of incomplete outcomes.

These form the baseline for future model routing and multi-agent experiments.

# Part 20 — Implementation milestones for Week 8

We'll use six modules for the end-to-end build.

Each module has a clear deliverable and exit criteria.

Module 1 — Requirements, scope and architecture

Define the product, use cases, requirements, trust model, components, repository layout, and tests.

Exit criteria: Coherent architecture blueprint with traceable requirements and accepted scope.

Module 2 — Execution kernel and Claude integration

Implement typed model events, a bounded run loop, Claude Messages adapter, stop-reason handling, and fake-model tests.

Exit criteria: The agent completes a bounded model–tool workflow without bypassing the controller.

Module 3 — Tools, security and context

Implement repository search/read, filesystem restrictions, tool policy, evidence selection, and source provenance.

Exit criteria: Valid read-only investigations succeed; unauthorized and injected requests cannot expand tool authority.

Module 4 — Isolated implementation and verification

Add writable sandboxes, code patches, diffs, bounded test execution, and verified change artifacts.

Exit criteria: The agent produces isolated patches without modifying the protected repository.

Module 5 — Persistence, recovery and human control

Add run checkpoints, operation identities, exact approvals, durable suspension, and reconciliation interfaces.

Exit criteria: Interrupted workflows recover safely, and protected operations cannot execute without appropriate authorization.

Module 6 — Evaluation and production readiness

Build deterministic and semantic graders, adversarial fixtures, fault injection, metrics, cost accounting, and deployment controls.

Exit criteria: The implementation satisfies its documented release gates, with remaining limitations explicit.

## 20.1 Milestone dependencies


Evaluation shouldn't wait until Module 6.

Create unit and contract tests alongside each component. Module 6 integrates them into an end-to-end quality gate.

# Part 21 — Architecture decisions to establish before implementation

A useful design review produces a set of explicit decisions, not only a component diagram.

| ADR     | Decision                                          | Rationale                                          |
| ------- | ------------------------------------------------- | -------------------------------------------------- |
| ADR-001 | Python-first modular application                  | Testability and clear interfaces                   |
| ADR-002 | Single-agent MVP                                  | Avoid premature coordination complexity            |
| ADR-003 | Model adapter separated from core                 | Preserve model/provider flexibility                |
| ADR-004 | Mandatory tool policy gate                        | Prevent unauthorized execution                     |
| ADR-005 | Read-only immutable repository snapshot initially | Reduce filesystem and recovery risk                |
| ADR-006 | Source evidence stored with provenance            | Support grounding and audit                        |
| ADR-007 | Structured report plus independent validation     | Separate model output from task acceptance         |
| ADR-008 | Run contracts pinned per execution                | Reproducibility and policy clarity                 |
| ADR-009 | Durable recovery introduced as an extension       | Avoid making persistence mandatory for simple runs |
| ADR-010 | Consequential operations use separate journals    | Distinguish model progress from actual effects     |
| ADR-011 | MCP behind approved tool adapters                 | Avoid uncontrolled capability exposure             |
| ADR-012 | Multi-agent and distributed scheduling deferred   | Add only after measured benefit                    |

These decisions form the foundation for Module 2.

# Part 22 — Architecture review and readiness assessment

Let's check whether the blueprint is coherent.

| Review area                | Assessment            | Remaining work                             |
| -------------------------- | --------------------- | ------------------------------------------ |
| Product goal               | Defined               | Validate against real user scenarios       |
| MVP scope                  | Defined               | Approve exclusions                         |
| Functional requirements    | Defined               | Link to concrete implementation tasks      |
| Nonfunctional requirements | Initial targets       | Establish benchmark baselines              |
| Security boundary          | Defined               | Implement and attack-test                  |
| Tool registry              | Initial design        | Complete schemas and resource policies     |
| Context strategy           | Defined               | Implement source selection and budgets     |
| Lifecycle                  | Conceptual            | Formalize transitions and test matrix      |
| Persistence                | Planned               | Choose concrete storage contracts          |
| Claude adapter             | Interface illustrated | Implement protocol-complete Messages loop  |
| Output contract            | Defined               | Implement semantic grounding               |
| Evaluation                 | Initial fixtures      | Build benchmark and graders                |
| Operations                 | Planned               | Implement recovery and incident procedures |

## 22.1 Design-review verdict

The blueprint is suitable as the starting architecture for Week 8 implementation. It is not yet a production-ready system.

The structure is coherent because it separates trusted execution, model integration, domain tools, evidence management, and verification.

The most important risks that remain are implementation-specific: filesystem isolation, exact API protocol handling, policy completeness, semantic grounding, durable recovery, and safe handling of external effects.

## 22.2 What must not be compromised

Four invariants should shape every later implementation:



$$ \text{Permitted Tool Execution} \Rightarrow \text{Trusted Authorization} $$





$$ \text{Accepted Finding} \Rightarrow \text{Valid Evidence and Acceptance Checks} $$





$$ \text{Completed External Operation} \Rightarrow \text{Authoritative Outcome Evidence} $$





$$ \text{Recovered Run} \Rightarrow \text{Preserved Authority and Operation Identity} $$



These are design obligations. The code and tests must make them true.

# Part 23 — Connecting Week 8 to Weeks 1–7

| Previous week                    | What we learned                                            | Application in EIA                    |
| -------------------------------- | ---------------------------------------------------------- | ------------------------------------- |
| Week 1 — Claude API              | Messages, tool blocks, stop reasons and token accounting   | Claude adapter                        |
| Week 2 — Agent Architecture      | Bounded execution loops and run lifecycle                  | Run controller                        |
| Week 3 — MCP & Tools             | Tool schemas, client execution and integrations            | Tool registry and MCP gateway         |
| Week 4 — Agent SDK               | Sessions, hooks, permissions and subagents                 | Optional runtime adapter              |
| Week 5 — Prompt & Context        | Source selection, compaction, memory, structured results   | Context builder and report schema     |
| Week 6 — Reliability & Security  | Authorization, approvals, recovery, audit and DLP          | Trusted execution boundaries          |
| Week 7 — Production Architecture | Orchestration, resource management, routing and evaluation | Optional platform scaling and quality |
| Week 8 — End-to-End System       | Apply the complete engineering lifecycle                   | Working, verifiable engineering agent |

The major shift in Week 8 is from studying capabilities to implementing and verifying them.

A strong architecture is not defined by how many features it includes, but by whether its contracts and boundaries can be enforced and tested.

# Module 1 — Knowledge consolidation

## Twelve principles to retain

1. Start with the product goal. Don't implement agent infrastructure before understanding the intended user outcome.
2. Define an explicit MVP. Defer capabilities that create unnecessary initial complexity.
3. Make requirements traceable. Connect goals to components, implementation tasks, and tests.
4. Separate model intelligence from authority. Claude proposes; trusted application code authorizes and verifies.
5. Use a bounded execution loop. Tool calls, turns, costs, and time must remain controlled.
6. Treat retrieved content as data. Repository files cannot change the agent's permissions.
7. Use a trusted tool registry and policy gate. Structured tool arguments are necessary but insufficient for security.
8. Preserve source provenance. Evidence-backed conclusions require stable source references.
9. Keep run, session, artifact, and operation state distinct. They have different correctness requirements.
10. Introduce durability according to risk. External effects require stronger guarantees than read-only exploration.
11. Define independent acceptance. A model response should not certify its own success.
12. Build incrementally with tests. Architecture becomes trustworthy through verified implementation, not diagrams alone.

## Recommended official references

- [Claude — Messages API fundamentals](https://platform.claude.com/docs/en/build-with-claude/working-with-messages)
- [Claude — Tool-use execution contract](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Claude — Structured outputs](https://platform.claude.com/docs/en/build-with-claude/structured-outputs)
- [Claude Agent SDK — Architecture and capabilities](https://code.claude.com/docs/en/agent-sdk/overview)
- [Claude Agent SDK — Permission controls](https://code.claude.com/docs/en/agent-sdk/permissions)
- [Claude Agent SDK — Secure deployment](https://code.claude.com/docs/en/agent-sdk/secure-deployment)
- [MCP — July 2026 protocol specification](https://blog.modelcontextprotocol.io/posts/2026-07-28/)
- [Claude — Evaluation methodology](https://platform.claude.com/docs/en/test-and-evaluate/develop-tests)

