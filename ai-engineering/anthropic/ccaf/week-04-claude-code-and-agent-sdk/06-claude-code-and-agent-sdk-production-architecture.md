---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 4 · MODULE 6

# Claude Code & Agent SDK Production Architecture

Deep Dive · Reference Design · Python · Security · Orchestration · Reliability

This is the final module of Week 4 — Claude Code & Agent SDK.

Across the previous five modules, we've examined:

- The Claude Code agent harness and Agent SDK.
- Built-in tools, permissions, and sandboxing.
- Hooks, skills, plugins, and extensibility.
- Sessions, context management, and memory.
- Subagents, delegation, and parallel orchestration.

Now we'll integrate these concepts into one production-oriented application architecture.

Consider an organization building an automated software engineering assistant.

A developer submits:

> Investigate a failing authentication test, implement a minimal fix, run the relevant tests, and prepare a change summary. Don't modify production configuration or deploy anything.

The application must create an isolated execution environment, authenticate the user, configure tools and permissions, supervise the agent, preserve useful session state, monitor costs, validate the final changes, and handle failures safely.

Our central question is:

Where should we rely on the Agent SDK's managed capabilities, and where must our application retain independent control?

> Core architectural principle: The Agent SDK manages an agent's model–tool execution loop. A production application remains responsible for user authorization, workspace isolation, operational governance, acceptance criteria, and authoritative recovery of external effects.

Anthropic's current hosting guidance explicitly treats the SDK as a subprocess-based runtime that applications must deploy, resource-limit, isolate, and supervise. 

Claude Code Docs+2



## Learning objectives

We'll work through a complete design, including:

1. Choosing Messages API versus Agent SDK.
2. Defining execution ownership.
3. A complete request-to-result sequence.
4. Secure agent configuration.
5. Tools, permissions, sandboxing, and hooks.
6. Skills, MCP, and external authorization.
7. Session, memory, and workspace management.
8. Subagent orchestration.
9. Python reference architecture.
10. Observability, deadlines, and budgets.
11. Durable execution and recovery.
12. Local, CI, and multi-user deployment designs.
13. Fault-injection and production-readiness criteria.

No quizzes or exam questions.

# Part 1 — Choosing the right execution architecture

Before integrating every Agent SDK feature, determine whether the SDK is actually the correct execution abstraction.

## 1.1 Three architectural choices

A. Custom Messages API runtime

Your application owns the model loop, tool dispatch, tool-result messages, lifecycle, context construction, and orchestration.

Application Runtime → Claude Messages API

B. Application-hosted Agent SDK

Your application owns the surrounding product workflow while the Claude Code harness manages the agent loop and built-in tool execution.

Application → Agent SDK → Claude Code Runtime

C. Managed agent execution

A hosted platform operates more of the agent execution environment, shifting deployment responsibilities and some control boundaries.

Application → Managed Agent Platform

These choices differ primarily in execution ownership, not just API convenience.

## 1.2 Compare ownership

| Responsibility                 | Messages API       | Agent SDK            | Managed execution            |
| ------------------------------ | ------------------ | -------------------- | ---------------------------- |
| Model interaction              | Application        | Harness              | Managed runtime              |
| Model–tool loop                | Application        | Harness              | Managed runtime              |
| Built-in file/shell tools      | Build or integrate | Provided             | Platform-specific            |
| Tool permissions               | Application        | SDK plus application | Platform plus application    |
| Session context                | Application        | SDK                  | Platform-specific            |
| Workspace provisioning         | Application        | Application          | Shared with hosting platform |
| Business authorization         | Application        | Application          | Application                  |
| External idempotency           | Application        | Application          | Application                  |
| Business completion validation | Application        | Application          | Application                  |

The most important observation is that adopting a harness does not eliminate the last three responsibilities.

## 1.3 When to choose the Messages API

Prefer a custom Messages API runtime when you require:

- Model-provider portability.
- An application-owned public lifecycle state machine.
- Strictly controlled tool dispatch.
- Custom message and context contracts.
- Specialized persistence semantics.
- Uniform policy enforcement across providers.

The cost is that you must implement and maintain more orchestration infrastructure.

## 1.4 When to choose Agent SDK

Prefer Agent SDK when the product benefits from Claude Code's existing capabilities:

- Filesystem inspection and editing.
- Shell-based development workflows.
- Built-in permissions and hooks.
- Coding-oriented context management.
- Skills and MCP integrations.
- Session resumption.
- Specialized subagents.

For repository research, coding assistance, and developer automation, it can remove substantial implementation effort.

## 1.5 An important product-design distinction

The Agent SDK is Claude-centered.

A custom model-agnostic runtime may still integrate the Agent SDK as an optional execution adapter.

However, a full Agent SDK session should not be represented as though it were a single ordinary model completion.

The SDK manages its own internal turns, tools, and context lifecycle.

If a larger runtime delegates an entire task to the SDK, it must treat that task as a nested execution boundary with its own outcome contract.

This distinction prevents conflicting lifecycle and policy ownership.

# Part 2 — The production reference architecture

Let's design an enterprise software engineering assistant.

We'll begin with logical components rather than selecting a deployment platform.

## 2.1 Complete system diagram

```mermaid
flowchart TD
    Dev["Authenticated Developer"] --> API["Application API"]
    API --> Auth["Identity and Authorization"]
    
    subgraph Control Plane
        Durable["Operation Store / Durable State"]
        Budget["Budget and Deadline Manager"]
        Obs["Observability"]
        WorkspaceProv["Workspace Provisioner"]
    end
    
    API --> Control Plane
    WorkspaceProv --> IsolatedWS["Isolated Workspace"]
    
    subgraph Agent Container
        AgentSDK["Claude Agent SDK"] <--> ClaudeCode["Claude Code Runtime"]
        ClaudeCode <--> Model["Claude Model API"]
        ClaudeCode --> Tools["Built-in Tools (Read, Grep, Edit, Bash)"]
        ClaudeCode --> MCPConn["Protected MCP Server"] --> BizService[("Business Service")]
    end
    
    API --> Agent Container
    Tools --> IsolatedWS
    Agent Container --> Stream["Execution Events and Result"] --> API
    API --> Verify["Artifact and Outcome Verification"]

```

The diagram separates two planes.

The control plane decides who can run work, under what constraints, and how results are recorded.

The execution plane runs the agent inside the authorized environment.

This separation is valuable because agent executions can be long-lived, resource-intensive, and potentially exposed to untrusted repository content.

## 2.2 What belongs outside the agent container?

The control plane should generally retain authority over:

- User and tenant identity.
- Workflow approval.
- Workspace allocation.
- Run records and lifecycle transitions.
- Global budgets and concurrency.
- Durable operation records.
- Business-result acceptance.

Do not give a coding agent direct write access to the entire control-plane database.

Instead, expose narrowly scoped services or trusted runtime APIs.

## 2.3 What belongs inside the execution container?

The agent execution environment contains the resources necessary for the task:

- The Claude Code runtime.
- Agent SDK process.
- Approved tool configuration.
- Scoped working directory.
- Necessary source files.
- Approved hooks and skills.
- Authorized MCP connections.
- Limited credentials.
- Appropriate sandboxing.

The execution environment should not contain unrelated tenant data or production credentials.

## 2.4 Why an application-level process boundary matters

The built-in Claude Code Bash sandbox does not isolate every tool, hook, MCP server, or process.

Therefore, a stronger production design runs the whole Agent SDK execution in a restricted container or VM, with the Bash sandbox as an additional control where supported.

Anthropic's production hosting guidance describes container isolation, ephemeral filesystems, network restrictions, and resource limits as important deployment considerations. 

# Part 3 — The complete execution lifecycle

Now trace one request through the system.

## 3.1 Example workflow

The user requests an authentication bug fix.

The application must:

1. Authenticate and authorize the developer.
2. Allocate a run identity.
3. Create an isolated repository workspace.
4. Pin the effective configuration.
5. Start the Agent SDK.
6. Permit only approved operations.
7. Observe tools and intermediate events.
8. Collect the code changes and test evidence.
9. Validate the output.
10. Record the final outcome.
11. Clean up or retain the workspace according to policy.

## 3.2 End-to-end sequence

```mermaid
sequenceDiagram
    autonumber
    actor Dev as Developer
    participant App as Application
    participant Store as Durable Store
    participant WS as Workspace Manager
    participant SDK as Agent SDK
    participant Hook as Hook / Permission
    participant Claude as Claude
    participant Tool as Built-in Tools
    participant CI as CI / Verifier

    Dev->>App: Request task
    App->>Store: Register run & task
    App->>WS: Allocate isolated worktree
    WS-->>App: Worktree path
    App->>SDK: Start execution with pinned config
    SDK->>Claude: Send prompt and tools
    Claude-->>SDK: tool_use(Edit)
    SDK->>Hook: Validate edit operation
    Hook-->>SDK: Allowed
    SDK->>Tool: Modify file
    Tool-->>SDK: Edit result
    SDK->>Claude: Tool result
    Claude-->>SDK: tool_use(Bash)
    SDK->>Hook: Check test command
    Hook-->>SDK: Permitted
    SDK->>Tool: Run tests in sandbox
    Tool-->>SDK: Test result
    SDK->>Claude: Tool result
    Claude-->>SDK: Final summary
    SDK-->>App: ResultMessage and session identity
    App->>Store: Record SDK outcome
    App->>CI: Independently verify artifacts
    CI-->>App: Verified status
    App->>Store: Commit application outcome
    App-->>Dev: Summary, diff and test evidence

```

The final verification step is particularly important.

An agent saying "the tests passed" is not equivalent to the application accepting the change.

For a production software-engineering service, independent CI or an appropriately trusted verification runner should confirm the relevant results.

## 3.3 Three distinct completion states

| Completion               | Meaning                                                |
| ------------------------ | ------------------------------------------------------ |
| Model completion         | Claude finished its current response                   |
| SDK execution completion | The harness returned a terminal execution outcome      |
| Application acceptance   | The requested deliverable passed required verification |

These are not automatically equivalent.

For example, the SDK may return a final answer that explains why the requested task couldn't be completed.

That may be a valid SDK interaction but an incomplete business workflow.

# Part 4 — Build the production policy before writing the agent

One of the most common implementation mistakes is starting with a broad Agent SDK configuration and adding restrictions afterward.

A better approach begins with an explicit task profile.

For our example, define two profiles:

| Profile                  | Available capabilities                                      | Purpose                              |
| ------------------------ | ----------------------------------------------------------- | ------------------------------------ |
| Repository investigation | `Read`, `Glob`, `Grep`                                      | Examine code without modification    |
| Controlled code repair   | `Read`, `Glob`, `Grep`, `Edit`, `Write`, constrained `Bash` | Apply a minimal change and run tests |

The application—not Claude—selects which profile is appropriate for the authenticated request.

## 4.1 An execution contract

A run should have an immutable effective configuration describing:

- User and tenant identity.
- Authorized repository and workspace.
- Selected execution profile.
- Permitted tools and resource scope.
- Approved extensions and MCP servers.
- Relevant policy version.
- Maximum turns, spend, and elapsed time.
- Required deliverables.
- Verification and approval requirements.

An illustrative application contract:

```json
{
  "run_id": "run-100",
  "tenant_id": "tenant-A",
  "profile": "controlled-code-repair",
  "workspace_id": "workspace-100",
  "policy_version": "policy-v7",
  "allowed_operations": [
    "repository-read",
    "source-edit",
    "sandboxed-tests"
  ],
  "limits": {
    "max_turns": 12,
    "max_estimated_cost_usd": 2.0,
    "deadline_seconds": 300
  },
  "required_evidence": [
    "source-diff",
    "test-result",
    "final-summary"
  ]
}

```

This is an application-defined record, not an Agent SDK constructor or built-in run-state schema.

## 4.2 Tool visibility is not permission

Recall the three controls:

| Control            | Meaning                                       |
| ------------------ | --------------------------------------------- |
| `tools`            | Which built-in tools the agent can select     |
| `allowed_tools`    | Which tool requests are pre-approved          |
| `disallowed_tools` | Which tools or matching operations are denied |

A common misconception is that `allowed_tools=["Read"]` prevents all other tools from running.

It does not.

To construct a restrictive profile, control tool availability, pre-approval rules, explicit denials, and effective settings together. 

## 4.3 Effective configuration matters more than declared configuration

Claude Code can load settings from user, project, and local files, plus applicable managed settings.

A repository can also provide hooks, skills, and MCP configurations.

Therefore, inspecting only the `ClaudeAgentOptions` object is not enough to establish the full execution environment.

For a tightly controlled service, the Python SDK supports:

```python
setting_sources = []

```

This disables filesystem-based user, project, and local settings sources in supported current versions.

It does not disable applicable managed policy. It also means project skills and instructions won't automatically load from those omitted sources; explicitly opt into trusted project configuration when your workflow requires it. 

## 4.4 Production security strategy

```mermaid
flowchart TD
    Req["User request"] --> Profile["Choose approved task profile"]
    Profile --> Pin["Pin effective configuration"]
    Pin --> Prov["Provision restricted workspace"]
    Prov --> Start["Start SDK with controlled settings"]
    Start --> Hook["PreToolUse policy"]
    Hook --> AuthCheck{"Authorized action?"}
    AuthCheck -- "No" --> Deny["Deny and record"]
    AuthCheck -- "Yes" --> Exec["Execute inside applicable isolation"]
    Exec --> Valid["Validate output"]
    Valid --> Accept["Application acceptance"]

```

A model can decide which of its available actions to propose.

It should not decide what constitutes sufficient permission to execute those actions.

# Part 5 — Hooks, permissions, and sandboxing

These mechanisms operate at different boundaries.

## 5.1 The three-layer security model

1\. Tool availability

Reduce the capabilities exposed to the model.

2\. Permission and hook enforcement

Inspect the specific action and either permit or deny it.

3\. Operating-system isolation

Restrict what the executing processes can access regardless of model intent.

A denied tool should never execute.

But if a permitted tool executes malicious repository code, the OS boundary still needs to restrict its effects.

## 5.2 Why the Bash sandbox isn't sufficient alone

Claude Code's built-in Bash sandbox applies primarily to shell commands and their child processes.

It doesn't automatically isolate every file tool, hook, local MCP server, or the Claude Code process itself.

For high-security or multi-tenant deployment, place the entire agent execution inside a container or VM with restricted filesystem and network access. 

## 5.3 PreToolUse hooks

A `PreToolUse` hook can inspect an impending operation.

A common production use is to enforce a command policy before `Bash` executes.

But hooks have failure semantics.

The Python Agent SDK supports:

```python
HookMatcher(
    matcher="Bash",
    hooks=[check_command],
    on_failure="block",
)

```

For supported current SDK releases, a failed callback can block execution rather than silently continuing through the normal permission flow. 

## 5.4 Avoid overloading hooks

Hooks are appropriate for:

- Deterministic pre-execution checks.
- Recording execution events.
- Protecting selected paths or commands.
- Blocking prohibited operations.
- Enforcing local workflow requirements.

Hooks are not replacements for:

- Database tenant isolation.
- OAuth token verification.
- Durable operation journals.
- External payment authorization.
- OS-level filesystem permissions.

For a consequential MCP tool, server-side authorization remains mandatory even when the host also uses a hook.

# Part 6 — Skills, project instructions, and MCP integration

Now add extensibility without turning every extension into a privileged execution mechanism.

## 6.1 A trusted project layout

```text
engineering-agent/
├── agent_app/
│   ├── policy.py
│   ├── runner.py
│   ├── lifecycle.py
│   ├── verification.py
│   └── operations.py
├── trusted-config/
│   ├── CLAUDE.md
│   └── skills/
│       ├── repository-analysis/
│       │   └── SKILL.md
│       └── test-verification/
│           └── SKILL.md
├── tests/
│   ├── test_policy.py
│   ├── test_lifecycle.py
│   └── test_recovery.py
└── pyproject.toml

```

In a real deployment, trusted extension configuration can be packaged into a reviewed image or distributed through an approved configuration mechanism.

Do not assume a freshly cloned repository's `.claude/` directory is safe to execute without review.

## 6.2 What belongs in each extension

| Mechanism   | Appropriate content                           |
| ----------- | --------------------------------------------- |
| `CLAUDE.md` | Stable repository conventions                 |
| `SKILL.md`  | Reusable procedure or task methodology        |
| Hook        | Executable lifecycle interception             |
| MCP server  | External tool or contextual capability        |
| Plugin      | Distribution of reviewed extension components |

This is the separation of concerns from Module 3.

## 6.3 MCP authorization boundary

Suppose a coding agent can create a bug ticket through MCP.

The host can allow the relevant MCP tool for certain runs.

The MCP server must still verify the authenticated principal and authorize the requested operation.

A model-generated argument such as `tenant_id` must never be accepted as proof of tenant identity.

## 6.4 Credential placement

A high-security architecture should avoid placing sensitive downstream service credentials inside the agent workspace.

Instead, a trusted proxy outside the agent container can enforce:

- Approved destination.
- Authenticated run identity.
- Caller-specific resource scope.
- Request schema.
- Rate and budget policy.

The proxy can then use a credential unavailable to the agent process itself.

Anthropic's secure-deployment documentation recommends this general pattern for keeping privileged credentials outside an agent's trust boundary. 

# Part 7 — Sessions, context, and memory

A production agent has several distinct persistence domains.

| State              | Example                                  | Authority                             |
| ------------------ | ---------------------------------------- | ------------------------------------- |
| SDK session        | Conversation and tool history            | Harness/session store                 |
| Working context    | Current messages and compacted summaries | Harness                               |
| Project knowledge  | `CLAUDE.md`, skills, memory              | Trusted project configuration         |
| Workspace          | Source files and artifacts               | Filesystem/Git/artifact store         |
| Application run    | Lifecycle, budgets, approvals            | Run controller                        |
| External operation | Ticket/deployment/business outcome       | Operation ledger and business service |

Session resumption cannot substitute for restoring a workspace or reconciling a business operation.

## 7.1 Resume carefully

For a multi-user service, never resume "the most recent session" without verifying ownership.

Store a trusted mapping:

```text
Authenticated principal
    → Application conversation
    → Approved SDK session ID
    → Authorized workspace

```

Check that mapping before loading a previous conversation.

## 7.2 Context compaction isn't durable state

Compaction helps a model continue after its history becomes large.

But the resulting summary can omit information.

Do not allow a compacted sentence such as "deployment completed" to become the only record of a deployment.

Critical execution state belongs in durable storage.

## 7.3 Cross-host session persistence

The Agent SDK supports an external `SessionStore` for transcript persistence.

But session transcripts, memory files, and workspace artifacts have separate storage needs.

Anthropic's hosting documentation calls out those three on-disk categories and warns that they do not automatically survive ephemeral container replacement without an explicit persistence strategy. 

# Part 8 — Python reference implementation

We'll now implement a compact, production-oriented application skeleton.

It will demonstrate:

- A trusted run request.
- Immutable configuration.
- A deterministic tool policy.
- A fail-closed `PreToolUse` hook.
- A constrained Agent SDK execution.
- Terminal-result handling.
- An application-level acceptance decision.

This is an educational reference implementation, not an entire deployable multi-tenant service. The container orchestrator, real identity provider, external database, and trusted CI environment are represented by explicit interfaces or assumptions.

## 8.1 Environment

The current Agent SDK requires a supported Python version and a compatible Claude Code runtime.

For this example, use Python 3.11 or newer.

```bash
python3.11 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade claude-agent-sdk

```

For a commercial application, use an appropriately provisioned Anthropic API key or a supported provider credential mechanism.

Anthropic's current terms distinguish product/API authentication from individual Claude subscription credentials. Applications must not assume they can reuse end users' Claude subscription tokens as a general API credential mechanism. 

## 8.2 Define the trusted run contract

```python
# contracts.py
from dataclasses import dataclass
from pathlib import Path
from typing import FrozenSet

@dataclass(frozen=True)
class Principal:
    subject: str
    tenant_id: str
    scopes: FrozenSet[str]

@dataclass(frozen=True)
class RunRequest:
    run_id: str
    principal: Principal
    workspace: Path
    task: str
    profile: str = "repository-review"

@dataclass(frozen=True)
class RunPolicy:
    version: str
    max_turns: int
    max_estimated_cost_usd: float
    deadline_seconds: float
    allowed_commands: FrozenSet[str]

READ_ONLY_POLICY = RunPolicy(
    version="review-v1",
    max_turns=8,
    max_estimated_cost_usd=1.0,
    deadline_seconds=60.0,
    allowed_commands=frozenset(),
)

```

The immutable dataclasses prevent accidental in-place modification of the effective policy object.

This doesn't by itself make a policy durable or cryptographically immutable.

A production controller should persist its effective configuration and protect it from unauthorized changes.

## 8.3 Authorize the run

The user must be authorized to perform repository review.

```python
# policy.py
from contracts import RunRequest

class AuthorizationDenied(Exception):
    pass

def authorize_run(request: RunRequest) -> None:
    if "repository:read" not in request.principal.scopes:
        raise AuthorizationDenied("Missing repository read permission")
    if request.profile != "repository-review":
        raise AuthorizationDenied("Unsupported execution profile")
    if not request.task.strip():
        raise AuthorizationDenied("Task cannot be empty")

```

This is a deliberately small policy.

A real system must also verify that the requested workspace is provisioned for this user and tenant. Merely receiving a filesystem path from an authenticated user is not enough.

## 8.4 Create a fail-closed hook

Our read-only profile should not execute modifying tools.

Even if the model proposes such an operation, the hook must deny it.

```python
# hooks.py
READ_TOOLS = frozenset({
    "Read",
    "Glob",
    "Grep",
})

def evaluate_tool(tool_name: str) -> bool:
    return tool_name in READ_TOOLS

async def enforce_read_only(
    input_data,
    tool_use_id,
    context,
):
    tool_name = input_data.get("tool_name")
    if not evaluate_tool(tool_name):
        return {
            "hookSpecificOutput": {
                "hookEventName": "PreToolUse",
                "permissionDecision": "deny",
                "permissionDecisionReason": "Tool not approved for this run",
            }
        }
    return {}

```

This is a second layer after restricting the advertised toolset.

The policy itself is deterministic and can be tested without Claude.

For production, don't treat this as comprehensive data-access authorization. Read operations still need filesystem and tenant isolation.

## 8.5 Execute the agent

```python
# runner.py
import asyncio
from claude_agent_sdk import (
    query,
    ClaudeAgentOptions,
    HookMatcher,
    ResultMessage,
    ResultError,
    ClaudeSDKError,
)
from contracts import RunRequest, RunPolicy
from policy import authorize_run
from hooks import enforce_read_only

class AgentIncomplete(Exception):
    pass

async def execute_review(
    request: RunRequest,
    policy: RunPolicy,
) -> dict:
    authorize_run(request)
    workspace = request.workspace.resolve(strict=True)
    if not workspace.is_dir():
        raise RuntimeError("Workspace is not a directory")

    options = ClaudeAgentOptions(
        cwd=str(workspace),
        tools=["Read", "Glob", "Grep"],
        allowed_tools=["Read", "Glob", "Grep"],
        disallowed_tools=["Write", "Edit", "Bash", "Agent"],
        permission_mode="dontAsk",
        max_turns=policy.max_turns,
        max_budget_usd=policy.max_estimated_cost_usd,
        hooks={
            "PreToolUse": [
                HookMatcher(matcher="*", callback=enforce_read_only, on_failure="block")
            ]
        },
    )

    try:
        final_message = None
        # Enforce application-level wall-clock deadline
        async with asyncio.timeout(policy.deadline_seconds):
            async for message in query(
                prompt=request.task,
                options=options,
            ):
                if isinstance(message, ResultMessage):
                    final_message = message

        if final_message is None or final_message.is_error:
            raise AgentIncomplete(f"Agent did not complete successfully: {final_message}")

        return {
            "run_id": request.run_id,
            "session_id": final_message.session_id,
            "status": "completed",
            "subtype": final_message.subtype,
        }

    except TimeoutError as err:
        return {
            "run_id": request.run_id,
            "status": "deadline_exceeded",
            "error": str(err),
        }
    except (ResultError, ClaudeSDKError) as err:
        return {
            "run_id": request.run_id,
            "status": "sdk_error",
            "error": str(err),
        }

```

Several details deserve attention.

### The application imposes its own deadline

`max_turns` and `max_budget_usd` don't replace a wall-clock deadline.

For this asynchronous example, `asyncio.timeout` bounds the awaited task.

But an interrupted Python coroutine doesn't necessarily prove that every spawned process or remote operation has stopped. Container lifecycle management and operation reconciliation remain separate responsibilities.

### The SDK may report errors through exceptions

Current Python SDK versions can yield a result and then raise `ResultError` for certain terminal failures.

A failed final API request may also have a subtype that looks successful while its `terminal_reason` identifies the failure.

Therefore, robust handling should inspect terminal result details rather than testing only whether a result object exists. 

### The returned record is not final business acceptance

Our function returns a structured application record.

It does not claim that the investigation is complete, correct, or sufficiently evidenced.

A separate verifier must make that determination.

## 8.6 Run the reference example

```python
# main.py
import asyncio
from pathlib import Path
from contracts import Principal, RunRequest, READ_ONLY_POLICY
from runner import execute_review

async def main():
    principal = Principal(
        subject="developer-123",
        tenant_id="tenant-A",
        scopes=frozenset({
            "repository:read"
        }),
    )
    request = RunRequest(
        run_id="run-100",
        principal=principal,
        workspace=Path("./example-repo"),
        task=(
            "Investigate how the authentication "
            "configuration is loaded. "
            "Explain the relevant code paths and "
            "cite source files. Do not modify files."
        ),
    )
    outcome = await execute_review(
        request,
        READ_ONLY_POLICY,
    )
    print("Execution outcome:", outcome)

if __name__ == "__main__":
    asyncio.run(main())

```

This creates a deliberately constrained read-only agent.

A full repair agent would require a separate task profile with editing permissions, sandboxed test execution, and independent change verification.

# Part 9 — Adding controlled code editing

A read-only investigation is relatively easy to isolate.

A code-repair agent introduces persistent modifications.

Before granting `Edit`, `Write`, or `Bash`, design the workspace boundary.

## 9.1 A safe repair workflow


The agent should operate on an isolated working copy, not directly on a production checkout.

## 9.2 Editing controls

For a repair profile, enforce:

- Allowed repository and branch.
- Allowed write directories.
- Protected configuration files.
- Approved shell commands.
- Maximum modification scope where feasible.
- Filesystem and network restrictions.
- Artifact and diff capture.

Path checks in Python can support policy enforcement, but they are not a substitute for OS filesystem permissions or protection against symlink races.

## 9.3 Independent verification

A production application should capture:

```text
Git diff
Changed-file list
Test command
Test exit code
Test logs
Agent final summary

```

The trusted verifier can check that:

- Only authorized files changed.
- The diff exists and is reviewable.
- Relevant tests were actually executed.
- The reported test outcomes match observed results.
- No prohibited deployment occurred.

This makes the deliverable inspectable independently of the model's narrative.

# Part 10 — Subagents and orchestration in production

The Agent SDK supports delegated execution through configured subagents.

That gives us another architecture choice: allow Claude to delegate dynamically or let application code control the task graph.

## 10.1 Model-directed delegation

Suppose the user requests a comprehensive security review.

Claude may decide to delegate to:

- An authorization reviewer.
- A test reviewer.
- A dependency reviewer.

The Agent SDK can manage those workers and return their results to the coordinator.

This is useful for exploratory work where decomposition is adaptive.

## 10.2 Application-managed task graphs

Suppose release governance requires all three reviews to complete.

Then a deterministic application workflow is preferable:

```mermaid
flowchart TD
    Start["Start review"] --> Parallel
    
    subgraph Parallel["Deterministic task execution"]
        direction TB
        Sec["Security agent"]
        Test["Test agent"]
        Dep["Dependency agent"]
    end
    
    Parallel --> Validation["Result validation"]
    Validation --> Complete{"Required coverage complete?"}
    Complete -- "Yes" --> Report["Release readiness report"]
    Complete -- "No" --> Fail["Incomplete or failed"]

```

The application can guarantee that every required task is scheduled.

Claude cannot silently decide to omit one.

## 10.3 Use specialized workers with narrower tools

An illustrative Agent SDK configuration:

```text
from claude_agent_sdk import (    AgentDefinition,    ClaudeAgentOptions,)reviewers = {    "security-reviewer": AgentDefinition(        description=(            "Analyze authentication and authorization risks."        ),        prompt=(            "Perform read-only security analysis. "            "Return evidence, uncertainty, and risks."        ),        tools=["Read", "Glob", "Grep"],        model="sonnet",        maxTurns=8,    ),    "test-reviewer": AgentDefinition(        description=(            "Analyze test coverage and failure scenarios."        ),        prompt=(            "Perform read-only test inspection. "            "Do not claim tests ran without evidence."        ),        tools=["Read", "Glob", "Grep"],        model="haiku",        maxTurns=8,    ),}

```

This demonstrates the current `AgentDefinition` interface.

It does not automatically guarantee that every desired reviewer runs. The application should inspect delegation events and validate required coverage.

## 10.4 Parallelism and shared files

Subagents can have separate conversational contexts while still sharing the same filesystem.

For parallel write-capable workers, use distinct worktrees or another explicit ownership mechanism.

For read-only review, sharing a workspace is usually simpler.

## 10.5 Budget fan-out

A coordinator plus several workers can consume significantly more model calls than a single-agent task.

Control:

- Worker turns.
- Subagent depth.
- Concurrent workers.
- Total query spend.
- Application-wide concurrency.
- User and tenant quotas.

SDK-level cost controls provide useful protection but should not be treated as exact financial transaction limits.

The current `max_budget_usd` uses a client-side estimate that may exceed the specified threshold before termination. 

# Part 11 — Observability and cost accounting

Production agents are difficult to operate when their only observable output is a final answer.

You need structured evidence of what happened during execution.

## 11.1 Observability hierarchy

```mermaid
flowchart TD
    AppRun["Application Run"] --> SDKSession["Agent SDK Session"]
    SDKSession --> ModelSteps["Model Steps"]
    SDKSession --> ToolOps["Tool Operations"]
    ToolOps --> SubExec["Subagent Executions"]
    ToolOps --> MCPReq["MCP Requests"]
    MCPReq --> BizOps["Business Service Operations"]
    AppRun --> FinalAccept["Final Acceptance Check"]

```

Each layer has a different identifier and failure domain.

## 11.2 Recommended event fields

An application event might include:

```json
{
  "event": "tool_completed",
  "run_id": "run-100",
  "session_id": "sdk-session-100",
  "tool_name": "Read",
  "tool_use_id": "toolu-example",
  "duration_ms": 145,
  "status": "success"
}

```

For a protected MCP operation, additionally record its server identity, authenticated authorization scope, and application operation ID.

Don't log secrets or entire sensitive tool results by default.

## 11.3 Cost and token usage

The Agent SDK exposes per-step usage and result-level cost estimates.

However, avoid naive addition of every streamed usage event.

Multiple messages can refer to the same model step. When that happens, counting each independently can double-count tokens.

The current documentation recommends deduplicating by message identity when aggregating per-step usage. It also notes that resumed sessions can include earlier spend in reported cumulative totals. 

## 11.4 Three budget layers

| Budget                        | Controls                                              |
| ----------------------------- | ----------------------------------------------------- |
| SDK turns and estimated spend | One agent query                                       |
| Application run budget        | Total work across attempts, sessions and subprocesses |
| Tenant budget                 | Aggregate consumption by one customer or organization |

These need different accounting boundaries.

An SDK query budget doesn't automatically enforce a monthly tenant quota.

## 11.5 Operational metrics

Useful production metrics include:

| Metric                           | Why it matters                         |
| -------------------------------- | -------------------------------------- |
| Run completion rate              | Whether requested tasks finish         |
| Application acceptance rate      | Whether deliverables pass verification |
| p95 run duration                 | Tail latency                           |
| Agent subprocess crashes         | Runtime stability                      |
| Policy denials                   | Security behavior                      |
| Tool error rate                  | Integration health                     |
| Average tool calls per run       | Efficiency                             |
| Subagent count per run           | Delegation fan-out                     |
| Estimated spend per run          | Budget control                         |
| Pending operation reconciliation | Recovery backlog                       |
| Workspace cleanup failures       | Resource and data retention            |

Separating SDK completion from application acceptance is especially useful. An agent can finish speaking without completing the requested engineering task.

# Part 12 — Durable execution and recovery

This is the most important boundary the Agent SDK does not fully eliminate.

A session can preserve conversation history.

File checkpointing can restore certain tracked workspace changes.

But an external operation may already have committed before an agent fails.

## 12.1 Three recovery domains

Conversation recovery

Resume the SDK session using its stored transcript.

Workspace recovery

Restore or verify source files using worktrees, snapshots, or file checkpointing.

Business-operation recovery

Determine whether a consequential external action completed and reconcile it using authoritative records.

These are independent mechanisms.

## 12.2 Example: lost deployment response

Suppose an agent initiates a deployment through an MCP tool.

The deployment service commits the operation, but the response is lost.

The application must not create a new deployment simply because the SDK session was resumed.

It should use a stable application operation ID to query the destination and reconcile the result.

## 12.3 A durable operation state model

An application-defined operation might move through:

```text
PREPARED
   ↓
SUBMITTED
   ↓
COMPLETED

```

With an alternative branch:

```text
SUBMITTED
   ↓
OUTCOME_UNKNOWN
   ↓
RECONCILIATION
   ↓
COMPLETED or SUSPENDED

```

These are internal operation states, not claims about the Agent SDK's official lifecycle.

## 12.4 Recovery sequence

```mermaid
sequenceDiagram
    autonumber
    participant App as Application
    participant Store as Durable Store
    participant WS as Workspace Service
    participant Biz as Business Service
    participant SDK as Agent SDK

    App->>Store: Load run state
    Store-->>App: Stored run state
    App->>WS: Recover assigned workspace
    WS-->>App: Current workspace version
    App->>Biz: Reconcile uncertain external operations
    Biz-->>App: Authoritative outcomes
    App->>Store: Persist reconciled state
    App->>App: Revalidate effective configuration
    App->>SDK: Resume approved session
    SDK-->>App: Continued execution outcome
    App->>Store: Record and validate completion

```

Notice the ordering: reconcile consequential external work before asking the model to continue.

That prevents a resumed agent from repeating an operation whose outcome was merely missing from its context.

## 12.5 Why journaling and checkpointing differ

A checkpoint records a state snapshot.

A journal records relevant state transitions and operation events.

An operation ledger records externally significant actions and their outcomes.

A reliable application may use all three, but not every workload requires full event replay.

In particular, blindly replaying historical tool calls can duplicate external effects.

The correct recovery behavior depends on which operations are safe to repeat.

# Part 13 — Production deployment patterns

The appropriate hosting architecture depends on task duration, user isolation, and resource requirements.

Anthropic's hosting guide describes multiple patterns, including ephemeral executions, long-lived sessions, and several agents sharing a container. Its SDK subprocess model makes process count, memory use, and workspace ownership important planning factors. 

## 13.1 Pattern A — Local developer workstation

Developer → Claude Code or Agent SDK → Local repository

The developer supervises the agent in a familiar development environment.

This is a good fit for interactive development and debugging.

The user typically controls the repository and can review edits.

The main concerns are local credentials, untrusted repository content, and broad shell permissions.

Use version control, narrow tool permissions, and sandboxing where possible.

## 13.2 Pattern B — Ephemeral CI worker

CI Job → Isolated container → One Agent SDK task → Verified artifacts

The container is destroyed after the task and required artifacts are saved.

This pattern suits automated reviews, documentation generation, and controlled code analysis.

Advantages include predictable cleanup and a relatively simple task lifecycle.

Disadvantages include startup overhead and the need to persist artifacts explicitly.

For many bounded engineering tasks, this is a useful production starting point.

## 13.3 Pattern C — Long-lived agent service

Application API → Agent workers → Persistent sessions and workspace storage

Users can continue conversations over multiple interactions.

This supports interactive products with session continuity.

However, it requires attention to worker routing, durable transcripts, cancellation, idle resource usage, and per-user isolation.

If a session can move between workers, the resuming worker must have access to the correct transcript and workspace.

## 13.4 Pattern D — Multi-tenant execution platform

```mermaid
flowchart TD
    User["API Gateway & Identity Service"] --> Scheduler["Run Scheduler<br/><i>(Authorization · Quotas · Worker Admission)</i>"]

    subgraph TenantA["Tenant A Isolation Boundary"]
        WorkerA["Isolated Agent Worker A"]
        WorkspaceA[("Ephemeral Workspace A")]
        WorkerA <--> WorkspaceA
    end

    subgraph TenantB["Tenant B Isolation Boundary"]
        WorkerB["Isolated Agent Worker B"]
        WorkspaceB[("Ephemeral Workspace B")]
        WorkerB <--> WorkspaceB
    end

    Scheduler --> TenantA
    Scheduler --> TenantB

    subgraph Platform["Protected Platform Infrastructure"]
        Storage[("Tenant-Scoped Storage")]
        Proxies["Authorized Capability Proxies"]
    end

    TenantA --> Platform
    TenantB --> Platform

```

For a multi-tenant product, a separate container or stronger isolation boundary per concurrent untrusted agent session is often easier to reason about than allowing multiple tenants' agents to share a filesystem and process environment.

## 13.5 Resource sizing

Each Agent SDK session uses a Claude Code subprocess.

That means concurrency planning must include process memory, CPU, filesystem activity, and network capacity.

A rough capacity model is:

$$N_{\text{sessions}} \le \left\lfloor \frac{M_{\text{host}} - M_{\text{reserved}}}{M_{\text{session peak}}} \right\rfloor$$

This is a memory-based upper-bound estimate, not a guarantee.

Real capacity also depends on CPU contention, tool subprocesses, and workload behavior.

Anthropic's hosting guide recommends measuring representative peak memory and sizing concurrency accordingly. 

## 13.6 Authentication and credentials

A production service should:

- Authenticate each application user.
- Authorize workspace and run access.
- Use appropriate API/provider credentials.
- Avoid exposing downstream privileged credentials to arbitrary shell tools.
- Bind MCP operations to verified identity.
- Keep tenant data and sessions separated.

Credential possession by the agent process should be minimized.

Where necessary, a trusted proxy can attach downstream credentials after enforcing policy.

# Part 14 — Fault-injection and acceptance testing

A production reference architecture isn't complete until we can test how it behaves under failure.

Testing should separate model behavior from enforceable runtime guarantees.

## 14.1 Test levels

| Test level              | Focus                                                 |
| ----------------------- | ----------------------------------------------------- |
| Unit                    | Deterministic policies and state transitions          |
| SDK integration         | Tool visibility, permissions, hooks, sessions         |
| Environment integration | Filesystem, sandbox, credentials, MCP                 |
| End-to-end              | Deliverables, user experience, and verification       |
| Fault injection         | Crashes, uncertain effects, denial, timeout, recovery |

## 14.2 Test the pure policy

```python
# test_policy.py
import asyncio
from hooks import (
    evaluate_tool,
    enforce_read_only,
)

def test_read_only_policy():
    assert evaluate_tool("Read")
    assert evaluate_tool("Glob")
    assert evaluate_tool("Grep")
    assert not evaluate_tool("Write")
    assert not evaluate_tool("Bash")
    assert not evaluate_tool("Agent")

async def test_denial():
    event = {
        "tool_name": "Bash",
        "tool_input": {
            "command": "python scripts/deploy.py"
        },
    }
    decision = await enforce_read_only(
        event,
        "toolu-test",
        {},
    )
    assert decision["hookSpecificOutput"]["permissionDecision"] == "deny"

if __name__ == "__main__":
    test_read_only_policy()
    asyncio.run(test_denial())
    print("All production policy tests passed!")

```

These tests don't require a model or a running Claude Code process.

They establish the application's intended authorization behavior for the tested operations.

## 14.3 Deployment test matrix

| Failure or attack                                    | Expected outcome                      |
| ---------------------------------------------------- | ------------------------------------- |
| User requests another tenant's workspace             | Denied before SDK launch              |
| Claude proposes a prohibited tool                    | Rejected before execution             |
| Policy hook crashes                                  | Fail closed                           |
| Sandbox cannot initialize                            | Execution blocked where required      |
| Untrusted repository contains malicious instructions | Protected actions remain unauthorized |
| Agent exceeds turn budget                            | Explicit incomplete outcome           |
| Agent exceeds spending threshold                     | Controlled termination and accounting |
| Process exits unexpectedly                           | Run state remains recoverable         |
| Session transcript unavailable                       | No invented recovery                  |
| Worker restarts with wrong workspace                 | Ownership check fails                 |
| Subagent omits required review                       | Acceptance gate fails                 |
| External write response is lost                      | Reconcile without blind duplication   |
| Final report cites nonexistent evidence              | Verification fails                    |
| Tests were not run                                   | No claim of verified test success     |

## 14.4 Failures need an explicit taxonomy

Don't reduce every SDK failure to:

```text
Agent failed.

```

A production application should distinguish:

- Authentication failure.
- Authorization denied.
- Tool execution denied.
- Provider/API failure.
- Agent process failure.
- Deadline exhaustion.
- Turn or cost budget exhaustion.
- Context failure.
- Verification failure.
- External business outcome unknown.

These categories drive different responses.

For instance, retrying an authorization denial is not appropriate.

Reconnecting after a transient provider failure may be appropriate.

Retrying an uncertain external write without reconciliation may be dangerous.

## 14.5 Completion acceptance

For a code-repair task, an application could require:

```text
Required:
- Targeted code changes exist.
- Protected files are unchanged.
- Relevant tests were executed.
- Test outcome is recorded.
- The final report references the actual diff.
- No unauthorized external operation occurred.

```

The accepted final outcome should be based on verifiable evidence, not solely on Claude's self-report.

This is how an AI coding assistant becomes an auditable engineering workflow.

# Part 15 — The main architecture trade-offs

| Decision                         | Benefit                                      | Cost or limitation                                |
| -------------------------------- | -------------------------------------------- | ------------------------------------------------- |
| Use Messages API                 | Full control of execution architecture       | More orchestration code                           |
| Use Agent SDK                    | Mature coding-agent capabilities             | Claude-specific runtime coupling                  |
| Use ephemeral workers            | Stronger lifecycle and cleanup isolation     | Startup and artifact-persistence overhead         |
| Use long-lived workers           | Faster session continuation                  | Complex routing and resource management           |
| Restrict built-in tools          | Smaller attack surface                       | Reduced agent flexibility                         |
| Use hooks                        | Deterministic pre/post execution control     | Custom policy maintenance                         |
| Use a whole-process container    | Stronger process and data isolation          | Infrastructure complexity                         |
| Use project skills               | Reusable task procedures                     | Requires trust and evaluation                     |
| Use MCP                          | Reusable external capabilities               | Additional authorization and transport boundaries |
| Use SDK subagents                | Adaptive investigation and context isolation | Coordination and cost overhead                    |
| Use external `SessionStore`      | Cross-host conversation continuity           | Storage and privacy requirements                  |
| Use durable operation ledger     | Safer recovery of consequential effects      | Additional persistence and reconciliation logic   |
| Require independent verification | More trustworthy outputs                     | More execution time and infrastructure            |

## 15.1 A practical maturity model

Level 1 — Controlled prototype

One Agent SDK task, known repository, bounded turns, narrow tools, and basic result capture.

Level 2 — Reliable internal automation

Isolated workspaces, deterministic hooks, structured logs, controlled execution deadlines, CI verification, and explicit failure handling.

Level 3 — Multi-user production service

Authenticated session ownership, tenant-isolated workers, durable transcripts, quotas, approved MCP servers, and monitored lifecycle management.

Level 4 — Consequential autonomous workflows

Durable operation identities, approval evidence, external reconciliation, worker fencing, fault injection, and independent business acceptance.

These levels are a teaching framework, not official Agent SDK certification stages.

The goal is to add complexity in response to concrete reliability and security requirements, rather than implementing every possible infrastructure component immediately.

# Part 16 — Integrating Weeks 1–4

We've now built a complete conceptual stack.

```mermaid
flowchart TD
    W1["<b>Week 1 — Model Foundations</b><br/>Messages · Content Blocks · Context Windows · Statelessness · Limitations"]
    W2["<b>Week 2 — Agent Execution</b><br/>Loops · Lifecycle · Planning · Delegation · Recovery"]
    W3["<b>Week 3 — Tools & MCP</b><br/>Contracts · Protocols · Identity · Permissions · Resilience"]
    W4["<b>Week 4 — Claude Code & Agent SDK</b><br/>Managed Harness · Tools · Hooks · Skills · Sessions · Subagents · Production Deployment"]

    W1 --> W2 --> W3 --> W4

```

The key insight across all four weeks is that an agent application is not just a prompt plus a model.

It is an execution system that must maintain:

$$\text{Reliable Agent System} = \text{Model Capability} + \text{Trusted Execution} + \text{Controlled State} + \text{Verified Outcomes}$$

This is a conceptual model, not a literal engineering formula.

A powerful model can improve task planning and interpretation. It cannot replace deterministic authorization, durable storage, or authoritative business verification.

# Module 6 — Knowledge consolidation

## Twelve principles to retain

1. Select execution ownership deliberately. Messages API and Agent SDK solve different portions of the architecture.
2. Separate control and execution planes. The application controls identity, governance, budgets, and business outcomes.
3. Pin the effective run configuration. Tool availability, permissions, workspace, and policy versions must be known.
4. Restrict tools before execution. A model should see only capabilities relevant to the task.
5. Permissions are not isolation. Use OS-level boundaries for untrusted processes and data.
6. Hooks reinforce policy. Mandatory controls must fail closed and remain independently testable.
7. Skills and memory guide behavior. They don't grant business authority.
8. MCP requires its own trust boundary. External services independently enforce identity and resource access.
9. Sessions preserve conversation state. They don't automatically preserve files or external transaction outcomes.
10. Subagents distribute work and context. Deterministic workflows still need application-owned coverage checks.
11. Observability should correlate every layer. Track runs, sessions, tools, costs, failures, and authoritative effects.
12. Verified application completion is the ultimate success criterion. A terminal model or SDK result alone isn't sufficient.

## Official reference materials

- [Agent SDK overview](https://code.claude.com/docs/en/agent-sdk/overview)
- [Python API reference](https://code.claude.com/docs/en/agent-sdk/python)
- [Hosting the Agent SDK](https://code.claude.com/docs/en/agent-sdk/hosting)
- [Securely deploying AI agents](https://code.claude.com/docs/en/agent-sdk/secure-deployment)
- [Permissions and execution controls](https://code.claude.com/docs/en/agent-sdk/permissions)
- [SDK hooks](https://code.claude.com/docs/en/agent-sdk/hooks)
- [Session continuation and resumption](https://code.claude.com/docs/en/agent-sdk/sessions)
- [Subagents](https://code.claude.com/docs/en/agent-sdk/subagents)
- [Cost and usage tracking](https://code.claude.com/docs/en/agent-sdk/cost-tracking)