---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 4 · MODULE 1

# Claude Code & Agent SDK Foundations

Deep Dive · Agent Harnesses · Tools · Permissions · Hooks · Sessions · Python

In Week 1, we learned to call Claude through the Messages API. In Week 2, we built the conceptual architecture of an agent runtime. In Week 3, we designed secure tool and MCP integrations.

Now we'll examine Claude Code and the Claude Agent SDK, where much of the agent infrastructure we've been designing is already implemented.

This creates an important architectural choice:

Should we build and operate our own agent execution loop, or use an existing agent harness that manages tool execution, context, permissions, and sessions?

The answer depends on how much execution control, portability, isolation, and operational responsibility your application requires.

> Core architectural principle: Claude is the model. Claude Code is an agent application and harness. The Claude Agent SDK allows developers to use that harness programmatically. The Messages API gives developers lower-level model access without automatically providing the same execution environment.

As of November 2026, Anthropic describes the Agent SDK as a way to use the same agent loop, built-in tools, and context-management capabilities that power Claude Code, through Python and TypeScript applications. 

## What we'll learn

1. What an agent harness is and why it exists.
2. The architectural differences between Claude, Claude Code, the Messages API, and Agent SDK.
3. How the Agent SDK executes its model–tool loop.
4. Built-in tools and their execution environment.
5. Permission modes, declarative rules, and callbacks.
6. Hooks and deterministic interception.
7. Session management, continuation, and resumption.
8. SDK output, usage, and result semantics.
9. Python examples for one-shot and interactive agents.
10. Security, deployment, and architectural trade-offs.
11. How this connects with the custom runtimes designed in Weeks 1–3.

# Part 1 — What is an agent harness?

## 1.1 Start with an ordinary model call

A language model receives context and generates a response.

Conceptually:

```text
Input messages → Claude → Response

```

The model may request tools, but tool requests alone don't implement an entire autonomous execution system.

Your application still needs to decide how tool calls are dispatched, which resources can be accessed, and whether another model invocation should follow.

For example, Claude might request:

```json
{
  "name": "read_file",
  "input": {
    "path": "src/database.py"
  }
}

```

Without a tool executor, nothing reads that file.

The request is structured model output, not a filesystem operation.

## 1.2 Add the agent harness

An agent harness surrounds the model with execution infrastructure.

```mermaid
flowchart TD
    Goal["User Goal"] --> Harness

    subgraph Harness["Agent Harness (Execution Infrastructure)"]
        direction TB
        Context["Context Preparation"]
        Loop["Execution Loop"]
        Dispatch["Tool Dispatch"]
        Perm["Permission Control"]
        Session["Session State"]
        Obs["Limits and Observability"]

        Context --> Loop
        Loop <--> Perm
        Perm --> Dispatch
        Loop <--> Session
        Loop -.-> Obs
    end

    subgraph Model["Claude Model"]
        Claude["Reasoning · Planning · Action Proposals"]
    end

    subgraph Environment["External Environment"]
        Services["Files · Shell · MCP · External Services"]
    end

    Loop <-->|"Prompts & Action Proposals"| Claude
    Dispatch -->|"Execute Actions"| Services
    Services -->|"Observation Results"| Loop

```

The harness makes iterative work possible.

Claude can request a file read, interpret the result, request another file, edit code, run tests, inspect the test output, and repeat.

The harness executes and supervises those steps.

## 1.3 Why the harness matters

Consider this task:

> Find the cause of a failing unit test and fix it.

A single model call might suggest possible fixes.

An agent harness can support an iterative process:

1. Find the relevant source and test files.
2. Read the test and implementation.
3. Identify a likely cause.
4. Make a permitted change.
5. Run the test suite.
6. Inspect failures.
7. Revise the change if necessary.
8. Return the result and evidence.

The harness supplies the machinery behind this loop.

This is precisely what we modeled in Week 2.

# Part 2 — Four related products that must not be confused

There are four important ways to work with Claude.

Claude Messages API

Low-level model access. Your application supplies context and tools, then decides what to do with model responses.

Claude Code

An interactive agentic development tool that can inspect code, modify files, run commands, and use integrations.

Claude Agent SDK

Programmatic access to the Claude Code agent harness in an application you operate.

Claude Managed Agents

An alternative in which Anthropic hosts the agent harness and manages or connects the execution environment.

Anthropic's current documentation explicitly distinguishes these products by who operates the agent loop and where tools execute. 

Claude Platform Docs+1



## 2.1 Architecture comparison

| Dimension                  | Messages API        | Claude Code                  | Agent SDK                | Managed Agents                          |
| -------------------------- | ------------------- | ---------------------------- | ------------------------ | --------------------------------------- |
| Main interface             | HTTP/client SDK     | CLI/editor UI                | Python/TypeScript        | Hosted API                              |
| Agent loop                 | Your code           | Claude Code harness          | Claude Code harness      | Managed service                         |
| Built-in development tools | Not automatically   | Yes                          | Yes                      | Supported managed toolset               |
| Context handling           | Your application    | Harness-managed              | Harness-managed          | Managed runtime                         |
| Runtime location           | Your application    | User/development environment | Your environment         | Managed or supported hosted environment |
| Session semantics          | Application-defined | Built-in                     | Built-in                 | Managed sessions                        |
| Extensibility              | Custom client tools | MCP, hooks, skills           | MCP, hooks, custom tools | Hosted integration mechanisms           |

The Agent SDK is especially interesting because it gives developers much of Claude Code's existing execution machinery without requiring them to drive the interactive CLI manually.

## 2.2 Claude Code CLI versus Agent SDK

They share the same underlying family of agent capabilities, but their main interfaces differ.

```mermaid
flowchart LR
    subgraph CLI["Claude Code CLI (Interactive Terminal)"]
        direction TB
        C1["Developer Workflow"] --> C2["Prompt / Interactive Session"]
        C2 --> C3["Direct File Changes & Terminal Output"]
    end

    subgraph SDK["Claude Agent SDK (Programmatic Runtime)"]
        direction TB
        S1["Python / TypeScript Application"] --> S2["Programmatic Agent Session"]
        S2 --> S3["Structured Messages & Typed Results"]
    end

```

The CLI is useful when a person wants to work interactively in a repository.

The Agent SDK is useful when software needs to programmatically create, supervise, and consume agent executions.

The distinction is about the integration surface—not a completely unrelated agent engine.

# Part 3 — The Agent SDK execution architecture

## 3.1 The SDK is more than an HTTP wrapper

This is an important implementation detail.

The Python Agent SDK is not simply another name for the `anthropic` Python package.

The Agent SDK uses Claude Code's execution machinery and, in its documented local architecture, runs the Claude Code binary as part of the agent process integration.

That provides access to built-in agent tools, permissions, sessions, and hooks. 

## 3.2 Runtime architecture

```mermaid
flowchart TD
    User["User / Developer"] --> PyApp["Python Application"]
    PyApp --> SDK["Claude Agent SDK"]
    
    subgraph Claude Code Runtime
        Loop["Execution Loop"]
        Tools["Built-in Tools"]
        Perms["Permissions Engine"]
        Hooks["Hooks System"]
        Session["Session & Context Management"]
        
        Loop --> Perms
        Perms --> Hooks
        Hooks --> Tools
        Loop --> Session
    end
    
    SDK <--> Loop
    Loop <--> API["Claude Model API"]
    Tools --> FS["Filesystem"]
    Tools --> Shell["Shell / Subprocess"]
    Tools --> MCP["MCP Connections"]
    Loop --> Stream["Structured Message Stream"] --> PyApp

```

Your Python application configures the harness and consumes its execution stream.

The harness handles much of the repeated model–tool interaction.

## 3.3 Full execution sequence

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant App as Python Application
    participant SDK as Agent SDK / Harness
    participant Claude as Claude
    participant Perm as Permission Layer
    participant Tool as Built-in Tool

    User->>App: High-level task
    App->>SDK: Run query with permission & hook config
    SDK->>Claude: Messages API with built-in tools
    Claude-->>SDK: tool_use(Edit)
    SDK->>Perm: Check file permission
    Perm-->>SDK: Allowed or approval required
    SDK->>Tool: Modify source file
    Tool-->>SDK: Edit outcome
    SDK->>Claude: Tool result
    Claude-->>SDK: tool_use(Bash)
    SDK->>Perm: Check command execution
    Perm-->>SDK: Authorized
    SDK->>Tool: Run tests
    Tool-->>SDK: Test output
    SDK->>Claude: Tool result
    Claude-->>SDK: Final response
    SDK-->>App: ResultMessage and session ID
    App-->>User: Verified task outcome

```

You no longer need to write every `tool_use` / `tool_result` continuation yourself for built-in tools.

But your application still owns surrounding business requirements and must decide whether the overall result is acceptable.

## 3.4 Managed loop does not mean unlimited authority

Even though the SDK manages the loop, it doesn't imply that every tool should be allowed.

The runtime has permissions, tool restrictions, sandbox controls, and hooks.

Your application needs to configure those deliberately.

Autonomy over action selection and authority to execute an action remain separate.

This is the same principle we've used throughout Weeks 2 and 3.

# Part 4 — Python quickstart: your first Agent SDK execution

Let's implement a small read-only code investigation.

We'll use a constrained working directory and only file-discovery/read tools.

## 4.1 Prerequisites

The current official Agent SDK quickstart requires Python 3.10 or later and an Anthropic account with supported API credentials. 

Install:

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install claude-agent-sdk

```

Configure the API key:

```bash
export ANTHROPIC_API_KEY="your-api-key"

```

The Agent SDK is a separate package from the lower-level Messages API client.

## 4.2 One-shot `query()`

```python
import asyncio
from claude_agent_sdk import (
    query,
    ClaudeAgentOptions,
    AssistantMessage,
    ResultMessage,
    TextBlock,
)

async def main():
    options = ClaudeAgentOptions(
        tools=["Read", "Glob", "Grep"],
        allowed_tools=["Read", "Glob", "Grep"],
        disallowed_tools=["Write", "Edit", "Bash"],
        max_turns=6,
    )
    async for message in query(
        prompt=(
            "Inspect the Python files in this project. "
            "Explain how configuration is loaded. "
            "Do not modify any files."
        ),
        options=options,
    ):
        if isinstance(message, AssistantMessage):
            for block in message.content:
                if isinstance(block, TextBlock):
                    print(block.text)
        elif isinstance(message, ResultMessage):
            print("Result type:", message.subtype)
            print("Error:", message.is_error)
            print("Session:", message.session_id)

if __name__ == "__main__":
    asyncio.run(main())

```

This example explicitly limits the available built-in tools to file reads and searches and denies editing or command execution.

The distinction between `tools`, `allowed_tools`, and `disallowed_tools` matters. `tools` controls which built-in tools are available; `allowed_tools` pre-approves matching tools; and `disallowed_tools` blocks them. `allowed_tools` alone is not a complete tool allowlist. 

## 4.3 What happens internally?

Your application calls:

```python
query(prompt=..., options=...)

```

The SDK:

1. Starts the agent execution.
2. Provides Claude with the permitted tool environment.
3. Runs the iterative model–tool loop.
4. Emits execution messages as it proceeds.
5. Returns a final result or error outcome.

Your `async for` loop receives those messages.

It does not itself drive every internal tool continuation.

## 4.4 The `ResultMessage` matters

A terminal `ResultMessage` includes fields such as:

| Field            | Meaning                                           |
| ---------------- | ------------------------------------------------- |
| `subtype`        | SDK result classification                         |
| `is_error`       | Whether the SDK classified the result as an error |
| `session_id`     | Session identity                                  |
| `num_turns`      | Agent turn count                                  |
| `result`         | Final textual result, when available              |
| `total_cost_usd` | Reported cost, when available                     |
| `usage`          | Usage details, when available                     |
| `stop_reason`    | Model/runtime stop information, when provided     |

These fields are part of the current Python SDK reference. 

Do not assume that receiving any `ResultMessage` means the business task succeeded.

A production application should inspect `is_error`, the result subtype, and its own task acceptance criteria.

## 4.5 `query()` versus `ClaudeSDKClient`

The SDK offers two main interaction patterns.

| Interface         | Best suited for                                                      |
| ----------------- | -------------------------------------------------------------------- |
| `query()`         | One-shot tasks and simple streaming workflows                        |
| `ClaudeSDKClient` | Stateful, interactive, multi-turn sessions with programmatic control |

For a one-off repository investigation, `query()` is straightforward.

For a long-running conversation that needs follow-up instructions, interrupts, or interactive control, `ClaudeSDKClient` is generally the better fit.

# Part 5 — Built-in tools and execution ownership

Claude Code provides built-in tools for working with a development environment.

The exact list and behavior can change by runtime version, permission mode, and configuration.

The important tool families include:

| Tool                               | Main purpose                     | Typical risk                    |
| ---------------------------------- | -------------------------------- | ------------------------------- |
| `Read`                             | Read file contents               | Sensitive-data exposure         |
| `Glob`                             | Discover file paths              | Information disclosure          |
| `Grep`                             | Search file contents             | Information disclosure          |
| `Edit`                             | Make targeted file changes       | Persistent modification         |
| `Write`                            | Create or replace files          | Persistent modification         |
| `Bash`                             | Run shell commands               | Potentially broad system access |
| MCP tools                          | Invoke external integrations     | Varies by remote capability     |
| `Skill`                            | Invoke a reusable skill workflow | Depends on resulting operations |
| `Task`/agent delegation facilities | Delegate specialized work        | Delegated authority and cost    |

Claude Code documents the built-in tool catalog and how tool permissions relate to individual operations. 

## 5.1 Tool availability versus permission

Suppose an agent has access to `Bash`.

This may let it propose:

```bash
python -m pytest

```

But it could also propose:

```bash
rm -rf some-directory

```

The existence of the tool doesn't mean every possible shell command is appropriate.

The runtime must apply permissions and sandbox restrictions to the actual requested command.

## 5.2 The shell is an unusually powerful capability

A tool named `Bash` appears simple: execute a command.

But shell execution can indirectly access:

- Files outside the intended project.
- Environment variables and secrets.
- Network endpoints.
- Package installers.
- Operating-system processes.
- Other executable programs.

An allowlist of executable names alone may not capture the full effects of a shell command.

For production deployments, use filesystem and network isolation in addition to tool-level permission checks.

Anthropic documents sandbox controls and warns that allowing unsandboxed commands alongside permissive permission modes can expose the underlying system. 

## 5.3 A permission check is not a sandbox

These protect different boundaries.

| Security Boundary | Core Question | Architectural Role | Impact of Failure |
| :--- | :--- | :--- | :--- |
| **Permission Control** (Authorization) | *Should this requested action be allowed?* | PreToolUse hooks, declarative rules, approval gates | Unsafe or unauthorized operations dispatched |
| **Sandbox Isolation** (Execution Boundary) | *What can the executing process actually access?* | OS containers, seccomp filters, bubblewrap filesystem jails | Host system or network compromised |

A permission system might deny an unsafe command.

A sandbox limits the damage if an unsafe command reaches execution.

For consequential workloads, use both.

## 5.4 MCP tools in the Agent SDK

The Agent SDK can connect to external tools through MCP, just as Claude Code can.

This is where Week 3 becomes directly applicable.

MCP provides the external capability interface.

The Agent SDK manages the model–tool loop and integrates the MCP connection.

Your application still needs to ensure that server trust, credentials, and resource permissions are handled correctly.

A malicious MCP server or prompt-injected tool result should not be permitted to expand the agent's authority.

# Part 6 — Permissions are a layered decision system

This is one of the most important Agent SDK concepts.

It is tempting to configure:

```python
allowed_tools=["Read", "Bash"]

```

and assume this means the agent can use only those tools.

That assumption is incorrect.

`allowed_tools` identifies tools that are pre-approved under applicable rules; it is not by itself an exhaustive list of available tools.

The SDK also supports `tools`, `disallowed_tools`, permission modes, policy rules, and runtime callbacks. 

## 6.1 Permission architecture

```mermaid
flowchart TD
    Propose["Model Proposes Tool Call<br/><code>(name, arguments)</code>"] --> Hook["PreToolUse Hooks<br/><i>(Inspect, modify, or deny)</i>"]
    Hook --> DenyAsk{"Evaluate Rules"}
    DenyAsk -- "Deny Rule" --> Denied["Tool Blocked / Denied"]
    DenyAsk -- "Ask Rule / Default" --> Mode{"Active Permission Mode"}
    Mode -- "Interactive Prompt" --> UserDecision{"User / Host Decision"}
    UserDecision -- "Approved" --> Exec["Execution Environment<br/><i>(Sandboxed execution)</i>"]
    UserDecision -- "Rejected" --> Denied
    Mode -- "dontAsk / bypass" --> Exec

```

The model may propose any tool call, but execution requires passing through multiple defense-in-depth gates.

The complete SDK permission flow contains additional special cases and ordering rules. Deny rules remain significant even when another mechanism would otherwise approve a call.

## 6.2 Permission modes

The available modes have different purposes.

| Mode                | General behavior                                            | Appropriate usage                         |
| ------------------- | ----------------------------------------------------------- | ----------------------------------------- |
| `default`           | Normal permission evaluation                                | Interactive or supervised work            |
| `acceptEdits`       | Pre-approves supported file editing operations              | Controlled development tasks              |
| `plan`              | Emphasizes planning without ordinary unrestricted execution | Review before implementation              |
| `dontAsk`           | Denies operations that would require asking                 | Unattended tasks with defined permissions |
| `bypassPermissions` | Bypasses many approval prompts                              | High-trust environments only              |
| `auto`              | Uses supported automatic safety decisions                   | Where available and permitted             |

The exact interaction between a mode, hooks, managed policy, and tool-specific safeguards matters. In particular, `bypassPermissions` is not equivalent to a secure sandbox and should not be used as a shortcut for designing authorization. 

## 6.3 The distinction between allow, deny and ask

Suppose a developer wants Claude to inspect repository files but not modify them.

A restrictive configuration is:

```python
ClaudeAgentOptions(
    tools=["Read", "Glob", "Grep"],
    allowed_tools=["Read", "Glob", "Grep"],
    disallowed_tools=["Write", "Edit", "Bash"],
)

```

`tools` constrains the available built-in toolset.

`allowed_tools` pre-approves the selected reads.

`disallowed_tools` provides an explicit denial layer for the named write/command tools.

For a multi-user or enterprise application, review inherited settings, plugin tools, and MCP configuration too. A production policy should be tested against the full effective tool environment, not just the list in one Python constructor.

## 6.4 `can_use_tool` is not always invoked

The SDK exposes a `can_use_tool` callback for programmatic decisions.

But it is not guaranteed to run for every tool call. Operations automatically approved or denied by earlier permission rules may never reach that callback.

Therefore, if your system requires a mandatory check before every sensitive operation, do not rely on `can_use_tool` alone.

A properly configured `PreToolUse` hook can enforce an additional boundary, and the underlying service must also validate resource permissions. 

This connects directly to our Week 3 design:

Provider permission prompts are helpful controls, but consequential business authorization must remain enforceable at the trusted execution boundary.

# Part 7 — Hooks: deterministic controls inside an agent harness

A hook is application code executed when a particular agent event occurs.

Unlike a prompt instruction, a hook is a programmatic interception point.

## 7.1 Important hook events

| Event                            | Typical use                                    |
| -------------------------------- | ---------------------------------------------- |
| `SessionStart`                   | Initialize session context                     |
| `UserPromptSubmit`               | Validate or enrich user input                  |
| `PreToolUse`                     | Inspect and potentially deny a tool invocation |
| `PostToolUse`                    | Record tool outcomes or run validations        |
| `PostToolUseFailure`             | Handle failed tool executions                  |
| `PreCompact`                     | Preserve important context before compaction   |
| `PostCompact`                    | Reintroduce relevant context after compaction  |
| `Stop`                           | Check final execution conditions               |
| `SubagentStart` / `SubagentStop` | Observe delegated work                         |

Specific event availability and callback behavior can differ between SDK versions and languages, so check the installed SDK reference when implementing hooks.

Anthropic documents hooks as programmatic mechanisms for blocking operations, logging activity, modifying selected inputs, and controlling execution. 

## 7.2 Hook sequence

```mermaid
sequenceDiagram
    autonumber
    participant Claude as Claude
    participant Runtime as Agent Runtime
    participant Hook as PreToolUse Hook
    participant Perm as Permission Engine
    participant Tool as Tool

    Claude-->>Runtime: tool_use(Bash)
    Runtime->>Hook: Tool name and input
    Note over Hook: Evaluate deterministic policy
    alt Hook denies
        Hook-->>Runtime: Deny with reason
        Runtime->>Claude: Tool denied
    else Hook passes
        Hook-->>Runtime: Continue
        Runtime->>Perm: Evaluate permission rules
        Perm-->>Runtime: Permitted
        Runtime->>Tool: Execute tool
        Tool-->>Runtime: Tool result
        Runtime->>Claude: Tool observation
    end

```

The hook can enforce conditions that should not be left to Claude's interpretation.

## 7.3 Python: block protected file modifications

Let's create a `PreToolUse` hook that rejects writes to protected file names.

```python
import asyncio
from pathlib import PurePath
from claude_agent_sdk import (
    ClaudeAgentOptions,
    ClaudeSDKClient,
    HookMatcher,
    ResultMessage,
)

PROTECTED_NAMES = {
    ".env",
    ".env.production",
    "secrets.json",
}

async def protect_sensitive_files(
    input_data,
    tool_use_id,
    context,
):
    tool_args = input_data.get("tool_input", {})
    raw_path = tool_args.get("file_path", "")
    file_name = PurePath(raw_path).name.lower()
    if file_name in PROTECTED_NAMES:
        return {
            "hookSpecificOutput": {
                "hookEventName": "PreToolUse",
                "permissionDecision": "deny",
                "permissionDecisionReason": f"Protected configuration file: {file_name}",
            }
        }
    return {}

```

This follows the documented `HookMatcher` and `PreToolUse` callback pattern. 

### Important security limitation

Checking a filename against a short list is useful as a teaching example, but it is not sufficient for production filesystem security.

An attacker may use path traversal, symlinks, alternate paths, case differences, or other filesystem mechanisms.

A secure implementation needs canonical path validation, appropriate filesystem permissions, and sandbox isolation.

A hook should reinforce security rather than serve as the only barrier.

## 7.4 Hooks are not merely logging

Hooks can be used to enforce meaningful controls:

- Prevent editing protected files.
- Reject commands outside an approved sandbox.
- Block MCP operations targeting prohibited resources.
- Route protected operations to human approval.
- Enforce additional checks before allowing a tool.
- Record execution events for auditing.

However, every hook is itself executable code.

A malicious or incorrectly implemented hook can damage the environment.

Hook configuration must be trusted and reviewed, especially when the hook can execute shell commands. 

Claude by Anthropic



# Part 8 — Sessions, continuation and resumption

In Week 1, we learned that the Messages API is stateless at the model-request level.

The application must provide relevant conversation history on subsequent calls.

The Agent SDK provides a higher-level session abstraction.

## 8.1 What is an Agent SDK session?

A session preserves the conversation history accumulated as the agent works.

That includes:

- User prompts.
- Model responses.
- Tool calls.
- Tool results.
- Intermediate agent context.
- Session identifiers.

The current SDK stores session history automatically and supports continued or resumed conversations. 

## 8.2 Session versus process

A session is not the same as a Python process.

```mermaid
sequenceDiagram
    autonumber
    participant ProcA as Python Process A
    participant Storage as Session History / Transcript
    participant ProcB as Python Process B

    ProcA->>ProcA: Initial agent execution
    ProcA->>Storage: Persist session history with stable Session ID
    Note over ProcA,Storage: Process A terminates or exits
    ProcB->>Storage: Lookup Session ID
    Storage-->>ProcB: Restore session context & history
    ProcB->>ProcB: Resume agent execution seamlessly

```

A process may stop while the session history remains available.

A new process can resume a specific session when the necessary transcript and environment are accessible.

## 8.3 Python: multi-turn session

```python
import asyncio
from claude_agent_sdk import (
    ClaudeSDKClient,
    ClaudeAgentOptions,
    AssistantMessage,
    ResultMessage,
    TextBlock,
)

async def print_response(client):
    async for message in client.receive_response():
        if isinstance(message, AssistantMessage):
            for block in message.content:
                if isinstance(block, TextBlock):
                    print(block.text)
        elif isinstance(message, ResultMessage):
            print("Session:", message.session_id)
            print("Outcome:", message.subtype)

async def main():
    options = ClaudeAgentOptions(
        tools=["Read", "Glob", "Grep"],
        allowed_tools=["Read", "Glob", "Grep"],
        max_turns=6,
    )
    async with ClaudeSDKClient(options=options) as client:
        # Turn 1
        await client.query(
            "Explain how the configuration module works."
        )
        await print_response(client)

        # Turn 2: Follow-up question maintaining conversational context
        await client.query(
            "Where are default settings overridden?"
        )
        await print_response(client)

if __name__ == "__main__":
    asyncio.run(main())

```

The second query continues the context established during the first.

You don't need to construct the entire message history manually.

## 8.4 Resume a particular session

For a new process, retain the session ID returned by the SDK.

Then use the `resume` option:

```python
options = ClaudeAgentOptions(
    resume="previous-session-uuid",
    tools=["Read", "Glob", "Grep"],
)

```

The SDK also supports continuing the most recent conversation and forking a session into a separate history branch.

These have different semantics:

| Operation | Meaning                                                  |
| --------- | -------------------------------------------------------- |
| Continue  | Add another exchange to a current or most recent session |
| Resume    | Reopen a specific existing session ID                    |
| Fork      | Create a new conversation branch from earlier history    |

For a multi-user application, explicit session IDs are safer than relying on the most recent session in a directory.

Otherwise, unrelated conversations might be mixed together.

## 8.5 Session persistence is not filesystem persistence

This is a critical distinction.

Anthropic's documentation explicitly notes that sessions preserve conversation history, not filesystem state. 

Suppose an agent edits `src/config.py`, then the process stops.

The session history may remember the edit.

But that does not mean resuming the session will restore the filesystem to its previous state.

The file may have changed again, been deleted, or been modified by another process.

Similarly, resuming an agent session does not automatically reconcile an uncertain payment or ticket-creation operation.

## 8.6 Three forms of state

| State              | Example                              | Recovery ownership                                 |
| ------------------ | ------------------------------------ | -------------------------------------------------- |
| Conversation state | Messages and tool observations       | Agent SDK session                                  |
| Workspace state    | Source files and generated artifacts | Filesystem, checkpointing, version control         |
| Business state     | Tickets, deployments, payments       | Authoritative external system and operation ledger |

A robust production application may need all three.

Agent SDK session resumption is not automatically durable business execution.

# Part 9 — Context management and compaction

Even with a managed agent harness, the model's context window remains finite.

Long sessions may accumulate:

- File contents.
- Search results.
- Tool outputs.
- Logs and test failures.
- Previous model responses.
- User instructions.

Eventually, retaining all of that verbatim becomes inefficient or impossible.

## 9.1 Context compaction

Compaction reduces the working context while retaining information considered important for continuing the task.

```mermaid
flowchart LR
    subgraph Before["Before Compaction (High Token Usage)"]
        direction TB
        B1["Original Task Goal"]
        B2["Multiple File Reads & Code Diffs"]
        B3["Search & Grep Outputs"]
        B4["Raw Test & Execution Logs"]
        B5["Intermediate Reasoning Steps"]
    end

    Before -->|"Compaction Controller"| After

    subgraph After["After Compaction (Condensed Context)"]
        direction TB
        A1["Standing Goal & Active Constraints"]
        A2["Synthesized Key Findings"]
        A3["Essential Evidence References"]
        A4["Next Action & Open Questions"]
    end

```

Compaction is useful, but it is not lossless.

An important detail can be omitted or summarized inaccurately.

## 9.2 Context state versus authoritative state

An agent summary may say:

> The deployment finished successfully.

But the runtime should not interpret that sentence as evidence that the deployment actually committed.

A production system must still consult the authoritative operation ledger or deployment service.

This is why context management and durable execution should remain separate concepts.

## 9.3 Compaction hooks

The Agent SDK exposes events associated with compaction.

Hooks can help preserve important constraints or add necessary context after compaction.

For example, a system might reinforce the rule that production deployments require approval.

However, a hook-supplied reminder is not a replacement for enforcing that approval in code.

The security policy must remain valid even if compaction removes every previous reminder.

# Part 10 — Agent SDK tools, MCP and extensibility

The Agent SDK's built-in tools are only one way to provide capabilities.

Developers can also extend an agent with custom tools and MCP servers.

## 10.1 Capability architecture

```mermaid
flowchart TD
    Claude["Claude"] <--> Harness["Agent SDK Harness"]
    
    subgraph Capability Providers
        Harness --> BuiltIn["Built-in Tools"] --> Sys["Filesystem and Shell"]
        Harness --> Custom["Custom SDK Tools"] --> AppFunc["Application Functions"]
        Harness --> MCP["MCP Servers"] --> Ext["External Services"]
    end
    
    subgraph Safeguards
        Controls["Permissions and Hooks"] -.-> BuiltIn
        Controls -.-> Custom
        Controls -.-> MCP
    end

```

The model selects among exposed capabilities.

The harness provides the execution loop.

Each capability must still operate within its own security boundary.

## 10.2 Custom SDK tools

The Python Agent SDK exposes helpers such as `@tool` and `create_sdk_mcp_server()` for defining in-process custom capabilities.

These tools can be incorporated into the harness without deploying a separate network MCP service.

That can be useful for internal application functions, testing, or narrowly scoped business adapters.

The SDK reference documents these functions and their tool schemas. 

## 10.3 When to use in-process tools versus external MCP

| Dimension               | In-process SDK tool                              | External MCP server                         |
| ----------------------- | ------------------------------------------------ | ------------------------------------------- |
| Deployment              | Same application environment                     | Separate process or service                 |
| Implementation overhead | Lower                                            | Additional connection and server management |
| Reuse across hosts      | More coupled to SDK                              | Standard MCP interface                      |
| Isolation               | Shares application environment unless restricted | Depends on server deployment                |
| Credential handling     | Application-owned                                | Host/server integration                     |
| Independent scaling     | Limited                                          | Easier                                      |
| Failure modes           | Function/process failure                         | Transport, protocol and server failure      |

For a simple internal function, an in-process tool may be appropriate.

For a capability shared by several applications, MCP is often a better abstraction.

## 10.4 Optional subagents

The Agent SDK supports subagents and delegation mechanisms.

This allows specialized agent execution contexts to work on focused subtasks.

But you should not interpret subagent support as a requirement to use them.

From Week 2, Module 5, we know that multi-agent architectures introduce coordination cost.

For a short repository investigation, one agent may be more efficient.

For a large investigation with independent security, database, and reliability workstreams, delegation can provide value.

A custom agent platform can also choose to keep subagent orchestration outside its core kernel and offer it as an optional layer.

# Part 11 — Python: a supervised SDK agent

Now we'll combine tools, permissions, hooks, session identity, and execution limits into one Python example.

The task is deliberately read-only:

> Inspect a repository and produce a technical explanation of its configuration-loading behavior.

The goal is to demonstrate a safe execution boundary before introducing file modifications or shell commands.

## 11.1 Configuration

```python
import asyncio
from pathlib import Path
from claude_agent_sdk import (
    ClaudeAgentOptions,
    ClaudeSDKClient,
    HookMatcher,
    AssistantMessage,
    ResultMessage,
    TextBlock,
)

WORKSPACE = Path("./example-repo").resolve()

async def audit_tool_call(input_data, tool_use_id, context):
    tool_name = input_data.get("tool_name", "unknown")
    # In production, send this to structured telemetry
    print("AUDIT tool:", tool_name)
    print("AUDIT tool_use_id:", tool_use_id)
    return {}

async def run_supervised_agent():
    if not WORKSPACE.is_dir():
        WORKSPACE.mkdir(parents=True, exist_ok=True)
    options = ClaudeAgentOptions(
        cwd=str(WORKSPACE),
        tools=["Read", "Glob", "Grep"],
        disallowed_tools=["Write", "Edit", "Bash"],
        max_turns=6,
        hooks={
            "PreToolUse": [
                HookMatcher(matcher="*", callback=audit_tool_call)
            ]
        },
    )
    async with ClaudeSDKClient(options=options) as client:
        await client.query("List all project documentation files.")
        async for message in client.receive_response():
            if isinstance(message, AssistantMessage):
                for block in message.content:
                    if isinstance(block, TextBlock):
                        print(block.text)
            elif isinstance(message, ResultMessage):
                print("Session completed:", message.session_id)

if __name__ == "__main__":
    asyncio.run(run_supervised_agent())

```

## 11.2 What this example controls

The `cwd` option selects the working directory.

The `tools` option restricts the built-in tool selection.

The `disallowed_tools` option blocks three commonly consequential tool families.

The `dontAsk` mode denies actions that require interactive approval rather than silently approving them.

`max_turns` and `max_budget_usd` provide SDK-level execution constraints.

The hook records pre-tool events.

These are useful controls, but they don't establish strong filesystem isolation by themselves. For an untrusted repository or multi-tenant environment, run the harness within an appropriately isolated workspace or container, review inherited configuration, and restrict the operating-system identity.

## 11.3 Do not confuse SDK limits with business guarantees

`max_turns=8` prevents an unbounded number of SDK agent turns.

It does not prove that all required files were inspected.

`max_budget_usd=1.0` imposes a cost constraint, but the business workflow must still decide what to do if the budget is exhausted.

A `ResultMessage` with `is_error=False` does not automatically establish that the report satisfies the user's completeness or evidence requirements.

The surrounding application should validate the deliverable.

# Part 12 — Production ownership: SDK versus your application

This section connects most directly to the architecture we studied in Weeks 2 and 3.

## 12.1 What the Agent SDK already provides

The Agent SDK can handle substantial agent-execution machinery:

- Model–tool iteration.
- Built-in tool dispatch.
- Context and session management.
- Tool permission evaluation.
- Hook execution.
- MCP integration.
- Subagent capabilities.
- Usage and execution messages.
- Session continuation and resumption.

These are important development accelerators.

## 12.2 What the application still owns

A production enterprise application still needs to manage:

- User authentication.
- Tenant isolation.
- Business-specific authorization.
- Approval records.
- Business operation identities.
- External idempotency.
- Data retention.
- Application-level acceptance criteria.
- Cross-run consistency.
- Deployment and infrastructure isolation.

The SDK's built-in tool lifecycle is not a substitute for these domain-specific requirements.

## 12.3 The most important boundary

Suppose an Agent SDK application can invoke an MCP tool named `approve_invoice`.

The SDK may determine that this tool is permitted by its configured tool rules.

But your financial service must still check:

- Who is the authenticated user?
- Does the user have invoice-approval authority?
- Does the invoice belong to an authorized tenant?
- Does the amount require additional approval?
- Has this operation already been submitted?
- Has the invoice already been approved?

These are business-system responsibilities.

The agent harness cannot infer them safely from natural-language instructions.

## 12.4 Agent SDK plus a protected MCP service

```mermaid
sequenceDiagram
    autonumber
    participant Claude as Claude
    participant SDK as Agent SDK
    participant Gate as Host Permission / Hook
    participant Server as Protected MCP Server
    participant Biz as Business System

    Claude-->>SDK: tool_use(approve_invoice)
    SDK->>Gate: Check tool and arguments
    Gate-->>SDK: Permitted to attempt
    SDK->>Server: MCP invocation with authorized credential
    Server->>Server: Validate identity and resource permission
    Server->>Biz: Check invoice state and approval rules
    Biz-->>Server: Authoritative approval outcome
    Server-->>SDK: Tool result
    SDK->>Claude: Observation

```

Notice the wording: permitted to attempt.

Host permission doesn't replace server authorization.

This is the defense-in-depth model we designed in Week 3.

# Part 13 — Agent SDK versus building your own runtime

The key decision isn't whether the SDK is capable.

It's whether its abstractions align with your product requirements.

## 13.1 Architecture trade-offs

| Criterion                     | Custom Messages API runtime         | Claude Agent SDK                                           |
| ----------------------------- | ----------------------------------- | ---------------------------------------------------------- |
| Model provider flexibility    | Can be designed model-agnostic      | Claude-centered                                            |
| Execution loop ownership      | Full application control            | SDK/harness-managed                                        |
| Time to first working agent   | More implementation                 | Usually faster                                             |
| Built-in file and shell tools | Must integrate                      | Available                                                  |
| Tool protocol details         | Explicitly controlled               | Abstracted                                                 |
| Permission system             | Entirely custom                     | Built-in with extensibility                                |
| Hooks                         | Must implement                      | Provided                                                   |
| Session management            | Must implement                      | Provided                                                   |
| Custom lifecycle states       | Fully controlled                    | Adapt around SDK semantics                                 |
| Recovery design               | Fully application-owned             | Session support; business recovery still application-owned |
| Provider-specific dependency  | Lower if adapters are well-designed | Higher                                                     |
| Architecture complexity       | More code to own                    | Less agent-loop code, more framework coupling              |

## 13.2 When Agent SDK is a strong choice

It is attractive when your goal is to build an agent that operates in a development environment, reads and edits files, runs commands, connects to MCP services, and benefits from Claude Code's established execution behavior.

Examples include coding assistants, repository analysts, CI automation, documentation agents, and controlled internal developer tools.

## 13.3 When a custom runtime is a strong choice

A custom runtime is more appropriate when your product requires precise control over the lifecycle, strict provider neutrality, custom persistence contracts, a mandatory execution gate across every supported adapter, or specialized recovery guarantees.

It can also be appropriate when the existing tool environment is intentionally much smaller than Claude Code's general-purpose computer-oriented harness.

## 13.4 A hybrid architecture

You do not necessarily have to choose one approach for every part of your product.

Hybrid architecture

Application-owned orchestration

```mermaid
flowchart TD
    UserLayer["Application Core: User Identity · Business Workflow · Durable Operations · Governance"] --> Runtime["Custom Agent Runtime"]
    Runtime --> Policy["Portable Model Execution & Tool Policy"]
    Runtime --> Adapter["Agent SDK Adapter (Claude Code Harness for Selected Tasks)"]
    Runtime --> Services["Approved Integrations & Business Services"]

```

For a model-agnostic Python-first product such as the Universal Agent Harness we've discussed, I would treat the Claude Agent SDK as an optional provider-specific execution adapter or comparison baseline, not automatically as the core kernel.

That preserves the ability to maintain its own lifecycle and tool-policy guarantees, while still taking advantage of SDK-managed execution where appropriate. 

# Part 14 — Reliability and recovery boundaries

We previously established that durable execution is about more than saving a conversation.

Let's apply that principle to the Agent SDK.

## 14.1 Three kinds of recovery

| Recovery type         | Example                                | Mechanism                                   |
| --------------------- | -------------------------------------- | ------------------------------------------- |
| Conversation recovery | Continue an earlier investigation      | Resume SDK session                          |
| Workspace recovery    | Restore source files before an edit    | File checkpointing/version control          |
| Business recovery     | Determine whether a ticket was created | Durable operation ledger and reconciliation |

The Agent SDK provides useful support for the first category and optional capabilities related to file checkpointing.

But the third category remains domain-specific.

## 14.2 Unknown side effects

Imagine an agent calls a ticket-creation MCP tool.

The external ticketing system creates the ticket.

Before the result reaches the application, the process crashes.

Resuming the agent session does not automatically prove whether the ticket exists.

If the tool is called again without a stable idempotency key, the system may create a duplicate.

The correct architecture needs an operation identity that survives session changes and a way to verify the external outcome.

## 14.3 Durable operation sequence

```mermaid
sequenceDiagram
    autonumber
    participant App as Application
    participant Ledger as Durable Ledger
    participant SDK as Agent SDK
    participant Ticket as Ticket Service

    App->>Ledger: Register stable operation identity
    App->>SDK: Start authorized agent task
    SDK->>Ticket: Create ticket with idempotency key
    Ticket->>Ticket: Commit ticket
    Note over SDK,Ticket: Agent process may fail / Response lost
    App->>Ledger: Load submitted operation
    App->>Ticket: Reconcile by operation identity
    Ticket-->>App: Existing ticket
    App->>Ledger: Mark completed

```

For production systems, the application and business service must agree on how the operation identity is transmitted and enforced.

That is outside the general guarantee of merely having a resumable SDK session.

# Part 15 — Testing an Agent SDK integration

A production application should verify both SDK behavior and the application-specific guarantees built around it.

## 15.1 Three levels of testing

| Level             | What to verify                                                           |
| ----------------- | ------------------------------------------------------------------------ |
| Unit tests        | Tool policy, path restrictions, authorization and output validation      |
| Integration tests | SDK configuration, hooks, tool visibility, MCP connectivity and sessions |
| End-to-end tests  | Task completion, budget handling, recovery and external business effects |

## 15.2 Important failure scenarios

| Scenario                                          | Required behavior                                   |
| ------------------------------------------------- | --------------------------------------------------- |
| Claude proposes a forbidden tool                  | Tool must not execute                               |
| A hook denies an operation                        | Denial is enforced and observable                   |
| Context grows too large                           | Compaction or controlled failure                    |
| Model turn budget exhausted                       | Explicit incomplete/error outcome                   |
| User cancels the agent                            | Stop future work and reconcile in-flight operations |
| Session resumes after process restart             | Correct session recovered without cross-user mixing |
| MCP returns `isError`                             | Error is not mistaken for success                   |
| Shell command attempts protected access           | Permission and sandbox restrictions apply           |
| External write response is lost                   | No blind duplicate submission                       |
| Retrieved content contains malicious instructions | Protected operations remain denied                  |

The central lesson from Week 3 still applies:

Test security and execution invariants independently of the model's willingness to follow instructions.

## 15.3 Example: unit-test a hook

We can test the protected-file hook without starting an agent.

```python
import asyncio

async def test_protected_file_hook():
    input_data = {
        "hook_event_name": "PreToolUse",
        "tool_name": "Write",
        "tool_input": {
            "file_path": "/workspace/.env",
            "content": "EXAMPLE=value",
        },
    }
    result = await protect_sensitive_files(
        input_data,
        "toolu-test",
        {},
    )
    decision = result["hookSpecificOutput"]
    assert decision["permissionDecision"] == "deny"

if __name__ == "__main__":
    asyncio.run(test_protected_file_hook())
    print("Hook test passed!")

```

This verifies the callback's intended behavior for one path.

A production implementation should add tests for symlinks, nested paths, alternate path encodings, case handling, and isolation boundaries.

# Part 16 — Connecting Weeks 1–4

We can now see how the Agent SDK relates to the foundational concepts we've already learned.

| Earlier learning           | Agent SDK connection                                      |
| -------------------------- | --------------------------------------------------------- |
| Week 1: Messages API       | The harness builds on Claude model interactions           |
| Week 1: Content blocks     | Tool requests and results remain structured internally    |
| Week 1: Context windows    | The harness manages context and compaction                |
| Week 1: Statelessness      | Sessions supply a stateful application abstraction        |
| Week 2: Agent loop         | SDK runs the iterative model–tool cycle                   |
| Week 2: Planning           | Claude can plan and revise its actions                    |
| Week 2: Tool protocol      | Harness handles the native continuation                   |
| Week 2: Multi-agent design | SDK supports subagent delegation                          |
| Week 2: Recovery           | SDK sessions help; business recovery remains separate     |
| Week 3: Tool contracts     | Built-in, custom, and MCP tools expose capabilities       |
| Week 3: Authorization      | Permissions and hooks enforce parts of the trust boundary |
| Week 3: MCP                | SDK integrates external tools through MCP                 |

This is why learning the lower-level architecture first was valuable.

You can now distinguish what the SDK provides from what your application still needs to implement.

Without those foundations, it's easy to confuse a permission prompt with a security guarantee, a stored session with durable execution, or a successful tool call with a verified business outcome.

# Module 1 — Knowledge consolidation

## Twelve architectural principles to retain

1. Claude is a model; Claude Code is an agent harness and application. They are different architectural layers.
2. The Agent SDK exposes Claude Code's execution machinery programmatically. It is more than a thin Messages API wrapper.
3. The SDK manages the model–tool loop. Your application doesn't need to reconstruct every built-in tool continuation.
4. Built-in tools are capabilities, not unrestricted authority. Tool availability, permission approval, and sandbox isolation are distinct.
5. `allowed_tools` is not an exhaustive allowlist. Use the proper tool-selection and denial controls.
6. Hooks provide deterministic interception. They complement permission policy and external authorization.
7. `can_use_tool` does not run for every call. A mandatory policy must not depend solely on that callback.
8. Sessions preserve conversation context. They don't guarantee restoration of filesystem or external business state.
9. Compaction optimizes context, not execution correctness. Authoritative operation state belongs outside model summaries.
10. MCP extends the agent's capabilities. The host and remote services must still enforce trust boundaries.
11. SDK completion isn't business completion. Validate outcomes against application requirements.
12. Use the right abstraction. Adopt an existing harness when its control model fits; build a custom runtime when product requirements demand different ownership.

## Recommended official documentation

- [Agent SDK overview](https://code.claude.com/docs/en/agent-sdk/overview)
- [Agent SDK quickstart](https://code.claude.com/docs/en/agent-sdk/quickstart)
- [Python Agent SDK reference](https://code.claude.com/docs/en/agent-sdk/python)
- [Configure permissions](https://code.claude.com/docs/en/agent-sdk/permissions)
- [Intercept and control execution with hooks](https://code.claude.com/docs/en/agent-sdk/hooks)
- [Session management and resumption](https://code.claude.com/docs/en/agent-sdk/sessions)
- [MCP integration in the Agent SDK](https://code.claude.com/docs/en/agent-sdk/mcp)
- [Agent usage and cost tracking](https://code.claude.com/docs/en/agent-sdk/cost-tracking)