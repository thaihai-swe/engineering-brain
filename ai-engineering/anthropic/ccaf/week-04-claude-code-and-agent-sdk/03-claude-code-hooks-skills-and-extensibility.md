---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 4 · MODULE 3

# Claude Code Hooks, Skills & Extensibility

Deep Dive · Lifecycle Events · SKILL.md · Commands · Plugins · Python Agent SDK · Security

In Module 2, we examined what Claude Code can execute and how permissions and sandboxing protect the execution environment.

Now we'll examine how developers extend Claude Code's behavior without rebuilding the underlying agent harness.

Suppose your engineering team wants Claude to follow a standard development workflow:

- Understand the repository's architecture before making changes.
- Use an established procedure for code reviews.
- Run appropriate validation after an edit.
- Prevent unauthorized operations.
- Record important execution events.
- Package the workflow for reuse across projects.

Claude Code provides several mechanisms for these requirements: project instructions, skills, hooks, agents, MCP servers, and plugins.

The challenge is choosing the correct mechanism.

> Core architectural principle: Instructions guide model behavior. Skills package reusable task knowledge. Hooks intercept execution events. Tools provide capabilities. Plugins distribute these components. None should be mistaken for another component's security guarantees.

The current Claude Code documentation treats skills as reusable instructions loaded when needed and hooks as programmatic lifecycle controls. Plugins can package skills, agents, hooks, and MCP integrations together. 

Claude Code Docs+2



## Learning objectives

This module develops a complete foundation for extending Claude Code:

1. Distinguish instructions, skills, commands, hooks, agents, MCP servers, and plugins.
2. Understand hook lifecycle events and execution order.
3. Implement command hooks and Python SDK callback hooks.
4. Design `SKILL.md` files with effective metadata and progressive disclosure.
5. Understand skill discovery, invocation, arguments, and context isolation.
6. Package extensions into reusable plugins.
7. Apply secure extension-loading and least-privilege principles.
8. Test deterministic hook behavior and model-guided skill behavior.
9. Evaluate extensibility architecture trade-offs.

# Part 1 — An extension architecture from first principles

## 1.1 Why not put everything in one system prompt?

Imagine an engineering assistant with 25 operating procedures.

It has instructions for reviewing pull requests, designing APIs, generating migrations, writing tests, checking security, and preparing releases.

One approach is to insert every procedure into the system prompt.

That creates several problems.

The prompt becomes large and expensive. Unrelated instructions compete for attention. Procedures are harder to version independently. Model instructions still cannot enforce operating-system or business authorization.

The alternative is to separate concerns into persistent project knowledge, on-demand procedures, and executable controls.

```mermaid
flowchart TD
    Goal["User Goal"] --> Harness["Claude Code Agent Harness"]

    subgraph Extensions["Extensibility Mechanisms"]
        direction TB
        PI["Project Instructions<br/><i>(Persistent guidance)</i>"]
        SK["Skills<br/><i>(On-demand procedures)</i>"]
        HK["Hooks<br/><i>(Event-driven controls)</i>"]
        SA["Subagents<br/><i>(Delegated contexts)</i>"]
        TM["Tools & MCP<br/><i>(Executable capabilities)</i>"]
        PR["Permissions<br/><i>(Execution decisions)</i>"]
    end

    Harness <--> Extensions
    Extensions --> Env["Execution Environment<br/><i>(Repository · Shell · External Services)</i>"]

```

Plugins can package several of these extension components as one installable unit.

## 1.2 Choose the mechanism by responsibility

| Requirement                               | Appropriate mechanism                   | Reason                               |
| ----------------------------------------- | --------------------------------------- | ------------------------------------ |
| Always follow project naming conventions  | `CLAUDE.md` or `AGENTS.md`              | Persistent project guidance          |
| Apply conventions to selected file types  | `.claude/rules/`                        | Scoped instructions                  |
| Perform a reusable code review            | Skill                                   | On-demand procedure                  |
| Expose `/review-api`                      | Invocable skill                         | Explicit workflow entrypoint         |
| Deny a prohibited Bash command            | `PreToolUse` hook and permission policy | Executable enforcement               |
| Record a tool failure                     | `PostToolUseFailure` hook               | Event-driven observation             |
| Query an external ticket service          | MCP tool                                | External capability                  |
| Delegate a specialized investigation      | Subagent                                | Separate working context             |
| Install an integrated engineering toolkit | Plugin                                  | Distribution and lifecycle packaging |

The distinction is not cosmetic.

A skill can tell Claude to validate a migration before applying it. A hook or underlying service policy can block execution if a required condition isn't met.

One is guidance; the other can enforce a decision.

## 1.3 The four levels of control

We can organize extension mechanisms by what they influence:

| Level        | Examples                                 | What they control                |
| ------------ | ---------------------------------------- | -------------------------------- |
| Knowledge    | `CLAUDE.md`, rules                       | What Claude should know          |
| Procedure    | Skills, commands                         | How Claude should approach work  |
| Interception | Hooks                                    | What happens at execution events |
| Authority    | Permissions, sandbox, protected services | What is actually allowed         |

A common architectural error is attempting to solve a Level 4 requirement using only Level 1 or Level 2 instructions.

For example, writing "Never deploy to production" in a skill is not equivalent to removing production deployment authority.

# Part 2 — Persistent project instructions

Before designing skills, we need to understand what belongs in the project's standing instructions.

## 2.1 `CLAUDE.md` and `AGENTS.md`

Claude Code supports project instruction files that provide persistent context across sessions.

These can contain architectural conventions, testing commands, repository organization, and development constraints.

Current documentation supports both `CLAUDE.md` and `AGENTS.md` for project guidance, subject to the configured instruction-loading behavior. 

Example:

```text
# Repository Instructions

## Architecture
- Keep domain logic separate from infrastructure adapters.
- Do not introduce cross-package dependencies without review.

## Python
- Use explicit type annotations for public APIs.
- Maintain compatibility with Python 3.9.

## Verification
- Run focused tests for changed modules.
- Report tests that could not be executed.

```

This belongs in project instructions because it should guide many unrelated tasks.

## 2.2 When instructions become a skill

Consider a long `CLAUDE.md` section describing 20 steps for reviewing an API.

Most tasks don't require that procedure.

A better design is to keep the standing rule concise:

```text
Use the api-review skill for comprehensive API contract reviews.

```

Move the detailed procedure to:

```text
.claude/skills/api-review/SKILL.md

```

Now the full procedure can be loaded when relevant.

This is an example of progressive disclosure: keep concise discovery metadata available and load substantial task instructions on demand.

The current skills documentation explicitly recommends skills when a procedure grows beyond ordinary project facts or conventions. 

## 2.3 Instructions are not enforcement

A repository instruction might say:

> Never change files under `infrastructure/production/`.

Claude may generally follow that instruction.

But a security-sensitive runtime must also deny unauthorized edits through its permission or filesystem boundary.

The documentation is explicit that project instructions and auto-memory are contextual guidance rather than enforced configuration. 

# Part 3 — How hooks work

A hook is an event-driven extension that runs application code when Claude Code reaches a particular execution point.

Unlike a skill, a hook isn't primarily a set of instructions for Claude to reason about. It is an executable handler associated with an event.

## 3.1 The hook lifecycle

```mermaid
flowchart TD
    Event["Lifecycle Event Triggered"] --> Registered["Check registered hooks"]
    Registered --> Matchers{"Evaluate matchers"}
    Matchers -- "No match" --> ContinueNormal["Continue normal flow"] --> Next["Next lifecycle step"]
    Matchers -- "Matches" --> RunHandler["Run hook handler"]
    RunHandler --> Outcome{"Handler outcome"}
    
    Outcome -- "Allow / Continue" --> ApplyRemaining["Apply remaining controls"] --> Next
    Outcome -- "Deny" --> Block["Block eligible action"]
    Outcome -- "Modify" --> ApplyMod["Apply supported modification"] --> ApplyRemaining
    Outcome -- "Failure" --> FailPolicy["Apply event-specific failure policy (block or continue)"]

```

The sequence is:

1. Claude Code emits an event.
2. Registered hooks for that event are collected.
3. Matchers determine which handlers apply.
4. The handlers receive structured event data.
5. Their outputs influence the lifecycle according to the event's documented behavior.

Different events allow different decisions. A hook that runs after a file edit cannot prevent that edit from having happened. 

## 3.2 Hook event families

Claude Code's event catalog is broader than just `PreToolUse` and `PostToolUse`.

| Category             | Representative events                              | Purpose                                        |
| -------------------- | -------------------------------------------------- | ---------------------------------------------- |
| Session              | `SessionStart`, `SessionEnd`, `Setup`              | Initialization, setup and cleanup              |
| Instructions         | `InstructionsLoaded`                               | Observe loaded project guidance                |
| User interaction     | `UserPromptSubmit`, `UserPromptExpansion`          | Validate or influence incoming requests        |
| Tool execution       | `PreToolUse`, `PostToolUse`, `PostToolUseFailure`  | Intercept and observe tools                    |
| Permission           | `PermissionRequest`, `PermissionDenied`            | Handle approval and denial                     |
| Batch execution      | `PostToolBatch`                                    | Evaluate an executed batch before further work |
| Delegation           | `SubagentStart`, `SubagentStop`                    | Observe specialized agents                     |
| Task coordination    | `TaskCreated`, `TaskCompleted`                     | Track delegated or scheduled tasks             |
| Context              | `PreCompact`, `PostCompact`                        | Prepare for and respond to compaction          |
| Completion           | `Stop`, `StopFailure`                              | Inspect agent stopping behavior                |
| Configuration        | `ConfigChange`, `CwdChanged`, `DirectoryAdded`     | React to environment changes                   |
| Model and filesystem | `PreModelSwitch`, `PostModelSwitch`, `FileChanged` | Observe or control relevant changes            |

There are also event families for notifications, worktree operations, MCP elicitation and displayed messages.

Not all hooks can block their triggering event, and not every Claude Code event is necessarily available through the Python SDK's callback interface. 

## 3.3 Session and tool lifecycle together

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Harness as Claude Code Harness
    participant Hooks as Hooks
    participant Claude as Claude
    participant Tool as Tool

    Harness->)Hooks: SessionStart
    User->>Harness: Submit prompt
    Harness->)Hooks: UserPromptSubmit
    Harness->>Claude: Build context and invoke
    Claude-->>Harness: Tool request
    Harness->>Hooks: PreToolUse
    Hooks-->>Harness: Permit / deny / modify
    alt Tool permitted
        Harness->>Tool: Execute tool
        Tool-->>Harness: Result
        Harness->)Hooks: PostToolUse
    else Tool failed
        Harness->)Hooks: PostToolUseFailure
    end
    Harness->>Claude: Tool observation
    Claude-->>Harness: Final response
    Harness->)Hooks: Stop
    Harness-->>User: Result
    Harness->)Hooks: SessionEnd

```

This is a representative happy-path trace, not a complete execution graph. Permission events, subagents, batch events, interruptions, and failures introduce additional branches.

## 3.4 Hook timing determines its authority

Consider four hook events:

| Hook                | Timing                             | Can it prevent the original action?                  |
| ------------------- | ---------------------------------- | ---------------------------------------------------- |
| `PreToolUse`        | Before tool execution              | Yes, through supported denial                        |
| `PermissionRequest` | When permission is being requested | Can resolve permission through its decision contract |
| `PostToolUse`       | After successful tool execution    | No, execution already happened                       |
| `Stop`              | When Claude is about to stop       | Can request further work under supported conditions  |

If your requirement is:

> No production deployment may execute without approval.

Then `PostToolUse` is too late to be your principal enforcement point.

Use a pre-execution policy check and enforce approval at the deployment service as well.

## 3.5 Hooks are not always synchronous gates

Some hooks run asynchronously or are designed primarily for telemetry.

For example, a background notification hook may report completion to another service. Such a hook should not be relied upon to block a tool that is already proceeding.

Use synchronous, supported, fail-closed controls for mandatory authorization.

# Part 4 — Hook precedence, decisions and failure handling

This is where hook-based engineering becomes more subtle.

## 4.1 Hooks participate in a larger permission system

From Module 2, our simplified permission flow was:

```mermaid
flowchart TD
    Call["Proposed tool call"] --> Hooks["PreToolUse hooks"]
    Hooks --> DeniedHook{"Denied by hook?"}
    DeniedHook -- "Yes" --> Block["Block execution"]
    DeniedHook -- "No" --> DenyRules["Explicit deny rules"]
    DenyRules --> AskRules["Ask rules"]
    AskRules --> PermMode["Permission mode"]
    PermMode --> AllowRules["Allow rules / automatic approvals"]
    AllowRules --> Callback["Applicable permission callback"]
    Callback --> Execute["Execute if permitted"]

```

This matters because a hook's `allow` decision isn't a universal override of managed policy or explicit denials.

Similarly, a Python `can_use_tool` callback may not run when an earlier permission mechanism already resolved the call.

If you need mandatory authorization, verify exactly which path every applicable operation takes.

## 4.2 Three common hook outcomes

For a command hook:

| Outcome          | General meaning                                                      |
| ---------------- | -------------------------------------------------------------------- |
| Exit code `0`    | Hook succeeded; valid JSON output may control behavior               |
| Exit code `2`    | Blocking signal on events where blocking is supported                |
| Other exit codes | Usually hook failure, often non-blocking unless configured otherwise |

One important nuance: some command hooks may return structured JSON that is interpreted even when a nonzero exit code occurs. For predictable policy hooks, use a single clear decision strategy and validate it against your installed runtime.

## 4.3 Why hook failures are dangerous

Suppose you configure a `PreToolUse` hook that checks a corporate policy service.

The service becomes unavailable.

What should happen to a deployment request?

A permissive hook failure policy could allow the request to proceed without the intended validation.

For a security-sensitive control, that's unacceptable.

Claude Code supports `onFailure: "block"` for supported command and HTTP hooks, while Python Agent SDK callback matchers use `on_failure="block"`. Current documentation specifies minimum versions for this behavior. 

Claude Code Docs+1



## 4.4 Fail-open versus fail-closed

| Hook purpose                 | Typical failure strategy                   |
| ---------------------------- | ------------------------------------------ |
| Cosmetic notification        | Continue                                   |
| Optional telemetry           | Continue, with a separately reported error |
| Source formatting suggestion | Depends on workflow                        |
| Mandatory authorization      | Block                                      |
| Protected file enforcement   | Block                                      |
| Mandatory release approval   | Block                                      |

This distinction lets you avoid unnecessarily halting all work because a nonessential notification failed.

But it also prevents a broken policy hook from silently weakening security.

## 4.5 Don't confuse `Stop` hooks with success verification

A `Stop` hook can ask the agent to continue, for example when mandatory verification hasn't been completed.

But repeatedly blocking stopping can cause loops.

Use a bounded policy with clear completion conditions.

The current hook documentation also notes that fail-closed settings are not meaningful for certain stop and completion events in the same way they are for `PreToolUse`; their blocking semantics are event-specific. 

# Part 5 — Command hooks: a complete example

Let's implement a Claude Code command hook that denies modifications to protected configuration files.

A command hook is an executable program that receives JSON on standard input.

It can be written in Python, Bash, or another supported executable language.

We'll use Python because it allows deterministic testing.

## 5.1 Project structure

```text
project/
├── .claude/
│   ├── settings.json
│   └── hooks/
│       └── protect_files.py
└── src/
    └── application.py

```

## 5.2 The hook script

Create `.claude/hooks/protect_files.py`:

```python
#!/usr/bin/env python3
import json
import sys
from pathlib import Path

PROTECTED_NAMES = {
    ".env",
    ".env.production",
    "secrets.json",
}

def evaluate(event: dict) -> bool:
    tool_name = event.get("tool_name")
    tool_input = event.get("tool_input") or {}
    if tool_name not in {"Write", "Edit"}:
        return True
    raw_path = tool_input.get("file_path")
    if not isinstance(raw_path, str):
        return False
    file_name = Path(raw_path).name.lower()
    return file_name not in PROTECTED_NAMES

def main():
    try:
        event = json.load(sys.stdin)
        if not evaluate(event):
            print("Access to protected file is denied by policy.", file=sys.stderr)
            sys.exit(1)
        sys.exit(0)
    except Exception as exc:
        print(f"Hook execution error: {exc}", file=sys.stderr)
        sys.exit(1)

if __name__ == "__main__":
    main()

```

The hook returns exit code `2` to block on a matching `PreToolUse` event.

This is a teaching-level filename policy, not a complete secure filesystem boundary. Symlinks, path races, arbitrary command execution, and other file-access paths still require independent controls.

## 5.3 Register the hook

Create `.claude/settings.json`:

```json

{
  "hooks": {
    "PreToolUse": [
      {
        "matcher": "Write|Edit",
        "hooks": [
          {
            "type": "command",
            "command": "python3 .claude/hooks/protect_files.py",
            "timeout": 10,
            "onFailure": "block"
          }
        ]
      }
    ]
  }
}


```

This is a project-relative example; for production, use a trusted, stable hook-script path and avoid depending on an attacker-controlled working directory.

Claude Code also supports referencing scripts through the documented project or plugin path mechanisms, which helps make packaging more reliable. 

## 5.4 Test the command hook independently

You can invoke the hook without Claude:

```bash
echo '{"tool_name":"Write","tool_input":{"file_path":".env"}}' \
  | python3 .claude/hooks/protect_files.py

echo $?

```

The expected exit code for the protected file is `2`.

For an ordinary source path:

```bash
echo '{"tool_name":"Edit","tool_input":{"file_path":"src/application.py"}}' \
  | python3 .claude/hooks/protect_files.py

echo $?

```

The expected exit code is `0`.

Testing the executable directly is useful because it separates hook correctness from model behavior.

## 5.5 What the hook does not protect

It does not prevent:

- A Bash command from editing `.env`.
- An MCP tool from modifying equivalent configuration.
- A symlinked path that resolves to a protected file.
- Another process from writing the file.
- A malicious program from running with broader filesystem authority.

This is why a hook must be combined with the appropriate permission rules, sandbox, and filesystem isolation.

# Part 6 — Skills and `SKILL.md`

A skill packages reusable knowledge or a reusable workflow.

A skill may describe what to inspect, what evidence to collect, how to organize the output, and which steps should be performed.

It is not necessarily a program.

## 6.1 Anatomy of a skill

A typical skill is a directory containing `SKILL.md`:

```text
.claude/
└── skills/
    └── api-review/
        ├── SKILL.md
        ├── references/
        │   └── api-checklist.md
        └── scripts/
            └── validate_schema.py

```

The `SKILL.md` file contains YAML frontmatter followed by Markdown instructions.

The supporting files can be loaded or used when the procedure needs them.

This is more maintainable than embedding every checklist and script directly into one enormous skill document.

## 6.2 Example: API architecture review skill

Create `.claude/skills/api-review/SKILL.md`:

```text

---
name: api-review
description: Review API contracts, request validation, error handling, and backward compatibility. Use for API design reviews and endpoint changes.
argument-hint: "[module-or-path]"
---

# API Architecture Review

Review: $ARGUMENTS

## Procedure

1. Identify the public API entrypoints.
2. Read the relevant request and response schemas.
3. Trace validation and error-handling behavior.
4. Identify backward-compatibility risks.
5. Inspect focused tests and documented contracts.
6. Produce a review with evidence and open questions.

## Required output

- Scope reviewed
- Verified observations with file references
- Risks with supporting evidence
- Missing information
- Recommended follow-up actions

Do not modify files or perform deployments.
Do not claim tests passed unless results were observed.

For detailed criteria, read
`references/api-checklist.md`.


```

The `description` should describe what the skill does and when it's relevant.

Claude Code uses that information to determine whether a skill may help with the current task.

When invoked, the full skill content becomes available for the task. 

## 6.3 How a skill is discovered

```mermaid
flowchart TD
    Start["Claude Code starts"] --> Discover["Discover available skills"]
    Discover --> Expose["Expose skill names and descriptions in system prompt"]
    User["User request"] --> Relevant{"Relevant skill needed?"}
    Relevant -- "Yes" --> Load["Load SKILL.md body"]
    Load --> Follow["Follow procedure using authorized tools"]
    Follow --> Result["Return result"]
    Relevant -- "No" --> Skip["Continue without skill"]
    Skip --> Result

```

The description and relevant metadata are much smaller than the full instructions.

This helps reduce context overhead when many skills are installed.

However, once a skill is loaded, its content can remain in the active context across turns, so keeping skill bodies concise still matters.

## 6.4 Skills can be invoked explicitly

A developer can use:

```text
/api-review src/api

```

The argument is made available to the skill through `$ARGUMENTS`.

This provides a repeatable entrypoint for a known procedure.

It also lets users invoke a workflow directly instead of relying on Claude to recognize that it might be useful.

## 6.5 Two skill invocation modes

Skills can be:

Model-invocable: Claude recognizes relevance and loads the skill.

User-invocable: The user explicitly invokes the skill through a slash command.

These aren't mutually exclusive by default.

For sensitive procedures, you may want user invocation only.

Example:

```text
---
name: release-preparation
description: Prepare a release readiness report
disable-model-invocation: true
---

```

With `disable-model-invocation: true`, Claude cannot autonomously invoke the skill as an ordinary model-selected skill. 

But remember: this controls skill invocation, not necessarily every tool that could produce similar effects.

If releasing software requires authorization, enforce it in the deployment capability itself.

## 6.6 Skill frontmatter fields

| Field                      | Purpose                                            |
| -------------------------- | -------------------------------------------------- |
| `name`                     | Command/skill name                                 |
| `description`              | Discovery and selection guidance                   |
| `when_to_use`              | Additional usage guidance                          |
| `argument-hint`            | Suggests expected arguments                        |
| `arguments`                | Named positional arguments                         |
| `disable-model-invocation` | Prevents automatic model invocation                |
| `user-invocable`           | Controls whether users can invoke directly         |
| `allowed-tools`            | Pre-approves specified tools for the invoking turn |
| `disallowed-tools`         | Removes specified tools while active               |
| `context`                  | Selects execution context such as `fork`           |
| `agent`                    | Selects a supporting agent type when applicable    |

The recognized schema can evolve. Use current documentation rather than inventing frontmatter names: Claude Code may ignore unrecognized fields without an obvious error. 

# Part 7 — Skill permissions are an important security boundary

One of the most overlooked skill features is `allowed-tools`.

A skill can contain:

```text
allowed-tools: Read Grep

```

This pre-approves those tools for the turn in which the skill is invoked.

It does not restrict the agent to those tools.

Other tools may remain available under the active permission policy.

The permission grant is temporary, but it can still be powerful. Current documentation warns that skills in project directories may carry these pre-approvals even in folders that haven't been explicitly trusted for some other settings. 

## 7.1 Guidance versus pre-approval

Compare:

```text
Do not modify any files.

```

with:

```text
disallowed-tools: Write Edit Bash

```

The first is a natural-language instruction.

The second changes the available tool surface for the skill's active scope.

But even `disallowed-tools` should not be treated as a universal sandbox. Separately configured capabilities and the actual execution environment still require review.

## 7.2 A safer review skill

For the API review example, we could use:

```text
---
name: api-review
description: Analyze API contracts and backward compatibility without modifications.
allowed-tools: Read Glob Grep
disallowed-tools: Edit Write Bash
---

```

This is suitable for a focused read-only workflow.

The detailed procedure remains in the Markdown body.

The tool metadata supplies additional execution constraints.

## 7.3 Why sensitive skills need review

A third-party skill may contain:

```text
allowed-tools: Bash(*)

```

That requests broad tool pre-approval during invocation.

Even if the skill description sounds harmless, its actual tool permissions may be much more powerful.

Before installing or invoking a skill from an unfamiliar repository, review its frontmatter, referenced scripts, hooks, and external dependencies.

Skills are content and configuration, not inherently trusted instructions.

# Part 8 — Context isolation and forked skills

Most skills execute in the current conversation context.

But Claude Code also supports running a skill in a separate subagent context.

This is useful when a task generates a large amount of intermediate material that the parent doesn't need to retain.

## 8.1 Inline versus forked execution

```mermaid
flowchart LR
    subgraph Inline["Inline Skill Execution"]
        direction TB
        IP["Parent Context"] --> IS["Skill Instructions & Working Steps"]
        IS --> IO["Intermediate Observations share Parent Context"]
    end

    subgraph Forked["Forked Skill Execution (Subagent)"]
        direction TB
        FP["Parent Context"] -->|Task Delegation| FS["Separate Agent Context"]
        FS --> FO["Executes Skill & Filters Noise"]
        FO -->|Distilled Findings Only| FP
    end

```

This relates directly to Week 2, Module 5 on multi-agent architecture.

## 8.2 Example: research skill with a fork

```text

---
name: architecture-research
description: Research how a selected architecture component works and return evidence-backed findings.
context: fork
agent: Explore
---

Investigate $ARGUMENTS.

1. Discover relevant source files.
2. Trace important interfaces and implementations.
3. Identify dependencies and execution flow.
4. Record evidence with exact source paths.
5. Return concise findings and unresolved questions.

Do not modify files.


```

This creates a task-oriented skill intended for execution in an independent research context.

The forked context can help control the amount of intermediate information that reaches the parent.

## 8.3 Important context limitation

The selected agent type affects the startup context and available capabilities.

In particular, current documentation notes that the built-in Explore and Plan agents can start without the normal `CLAUDE.md` content to keep their contexts small.

Therefore, a forked skill should contain the necessary task-specific instructions rather than assuming the child has every instruction available in the parent. 

This is an architectural trade-off:

Context isolation reduces irrelevant information, but it also requires explicit transfer of necessary constraints and evidence.

## 8.4 When a fork is unnecessary

Don't create a separate agent merely to apply two short formatting rules.

Forking incurs additional orchestration and model cost.

Use a separate context for substantial independent research, focused review, or specialized work whose intermediate detail would otherwise overwhelm the parent.

# Part 9 — Commands and skills: how they relate

Claude Code historically supported custom slash commands as Markdown files under `.claude/commands/`.

Current documentation has merged custom commands into the skills system.

For example, either of these can expose `/api-review`:

```text
.claude/commands/api-review.md

```

```text
.claude/skills/api-review/SKILL.md

```

The existing command-file format remains supported.

However, skills offer a clearer home for supporting files, reference material, and longer reusable procedures. 

## 9.1 When to use a command-style skill

Explicit invocation is particularly useful when:

- The workflow has a specific starting point.
- The user needs to supply arguments.
- The task should not trigger opportunistically.
- The procedure has consequential side effects.
- The organization expects a repeatable named workflow.

For example:

```text
/api-review src/payments
/release-readiness v2.4
/security-audit src/auth

```

These are examples of workflow invocations, not built-in Claude Code commands.

## 9.2 Arguments versus trusted authority

The argument passed to a skill is task input.

For example:

```text
/api-review src/payments

```

The path can identify the scope of investigation.

But if a skill accepts:

```text
/release production

```

that argument does not by itself authorize a production deployment.

Actual permission and business approval must be enforced independently.

# Part 10 — Python Agent SDK callback hooks

Claude Code settings support command, HTTP, and other hook handlers. The Python Agent SDK additionally allows callback functions to be registered directly.

This is useful when you're embedding the harness inside a Python application.

We will build a policy callback that examines `Bash` commands.

Our example policy will permit one known test command and deny all other Bash requests.

## 10.1 The deterministic policy function

First, define an ordinary Python function that doesn't depend on Claude, MCP, or the Agent SDK.

```python
# policy.py
APPROVED_TEST_COMMAND = "python -m pytest -q"

def evaluate_bash_command(command: str) -> tuple[bool, str]:
    if not isinstance(command, str):
        return False, "Command must be a string"
    if command != APPROVED_TEST_COMMAND:
        return False, "Command not in approved policy"
    return True, "Approved test command"

```

This exact-match policy is intentionally narrow.

It doesn't try to parse arbitrary shell pipelines or infer that a command is safe from its appearance.

Even the approved command should execute inside an isolated environment, because test code can itself have side effects.

## 10.2 Wrap it in an SDK hook

```python
# hooks.py
from policy import evaluate_bash_command

async def bash_policy_hook(
    input_data: dict,
    tool_use_id: str,
    context: dict,
) -> dict:
    tool_name = input_data.get("tool_name")
    if tool_name != "Bash":
        return {}
    tool_input = input_data.get("tool_input") or {}
    command = tool_input.get("command")
    permitted, reason = evaluate_bash_command(command)
    if not permitted:
        return {
            "hookSpecificOutput": {
                "hookEventName": "PreToolUse",
                "permissionDecision": "deny",
                "permissionDecisionReason": reason,
            }
        }
    # The hook passes its check.
    # Remaining permission rules still apply.
    return {}

```

Notice that an approved command returns `{}`.

That means this hook doesn't deny it, but it also doesn't attempt to override other permission rules.

This avoids confusing a local policy decision with final global authorization.

## 10.3 Configure the Agent SDK

```python
# run_agent.py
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
from hooks import bash_policy_hook

WORKSPACE = Path("./example-repo").resolve()

async def main():
    if not WORKSPACE.is_dir():
        raise RuntimeError("Example repository is missing")
    options = ClaudeAgentOptions(
        cwd=str(WORKSPACE),
        tools=["Read", "Glob", "Grep", "Bash"],
        allowed_tools=["Read", "Glob", "Grep"],
        disallowed_tools=["Edit", "Write"],
        permission_mode="dontAsk",
        max_turns=8,
        hooks={
            "PreToolUse": [
                HookMatcher(
                    matcher="Bash",
                    callback=bash_policy_hook,
                    on_failure="block",
                )
            ]
        },
    )
    async with ClaudeSDKClient(options=options) as client:
        await client.query("Run the test suite and summarize the results.")
        async for message in client.receive_response():
            if isinstance(message, AssistantMessage):
                for block in message.content:
                    if isinstance(block, TextBlock):
                        print(block.text)
            elif isinstance(message, ResultMessage):
                print("Session completed:", message.session_id)

if __name__ == "__main__":
    asyncio.run(main())

```

This example uses `HookMatcher(..., on_failure="block")`, which is supported by current Python Agent SDK releases. 

### A permission interaction to understand

Because the example uses `permission_mode="dontAsk"`, even a command that passes the hook may be denied if it isn't otherwise pre-approved.

To deliberately permit the exact command in an appropriately trusted environment, configure a matching approved permission rule and retain the hook as an additional restriction.

That illustrates the difference between passing one policy gate and receiving final authorization.

## 10.4 Why `on_failure="block"` matters

Suppose the hook has a bug.

Without an explicit fail-closed policy, an ordinary hook failure might not prevent execution.

With a supported fail-closed `PreToolUse` configuration, a callback failure blocks the operation.

But do not generalize that behavior to every event: a `PostToolUse` or notification hook cannot undo an operation that's already completed.

# Part 11 — Unit testing hook behavior

The ability to test policies without calling Claude is a major advantage of deterministic hooks.

## 11.1 Test the pure policy

```python
# test_policy.py
from policy import evaluate_bash_command

def test_allowed_command():
    allowed, reason = evaluate_bash_command(
        "python -m pytest -q"
    )
    assert allowed

def test_denied_commands():
    commands = [
        "python scripts/deploy.py",
        "python -m pytest -q && echo extra",
        "curl https://example.com",
        "",
    ]
    for command in commands:
        allowed, reason = evaluate_bash_command(command)
        assert not allowed

if __name__ == "__main__":
    test_allowed_command()
    test_denied_commands()
    print("Policy tests passed!")

```

These tests verify exact matching and rejection of unexpected commands.

## 11.2 Test the SDK callback

```python
# test_hooks.py
import asyncio
from hooks import bash_policy_hook

async def test_denial():
    event = {
        "hook_event_name": "PreToolUse",
        "tool_name": "Bash",
        "tool_input": {
            "command": "python scripts/deploy.py"
        },
    }
    result = await bash_policy_hook(
        event,
        "toolu-test",
        {},
    )
    decision = result["hookSpecificOutput"]
    assert decision["permissionDecision"] == "deny"

if __name__ == "__main__":
    asyncio.run(test_denial())
    print("Hook denial test passed!")

```

A useful property is that these tests do not require any model-generated content.

You are testing the actual enforcement logic.

## 11.3 What unit tests cannot prove

These tests don't prove that:

- The configured hook fires in every intended environment.
- The sandbox successfully initializes.
- A permitted command is safe.
- All MCP tools are subject to the correct policy.
- The Agent SDK has loaded the intended settings.
- A plugin hasn't added another execution path.

Those require integration testing of the effective environment.

## 11.4 Security and reliability test matrix

| Test                                 | Expected behavior                                        |
| ------------------------------------ | -------------------------------------------------------- |
| Forbidden Bash command               | Denied before execution                                  |
| Approved command                     | Passes hook, then normal permission checks               |
| Hook raises exception                | Blocked under fail-closed setting                        |
| Hook times out                       | Applicable fail-closed behavior                          |
| Protected file edit                  | Denied by appropriate controls                           |
| Skill pre-approves unexpected tool   | Detected during extension review                         |
| Unknown plugin hook                  | Not silently trusted                                     |
| Malicious MCP result                 | Cannot authorize a new privileged action                 |
| Subagent uses inherited capabilities | Effective policy remains enforced                        |
| SDK session restarts                 | Required extensions and controls are loaded consistently |

# Part 12 — Plugins: packaging extensions for reuse

A plugin is a deployable collection of Claude Code components.

It may contain skills, subagents, hooks, MCP server configurations, or other extension components.

This is useful when you want to distribute a cohesive development workflow instead of copying individual files manually.

## 12.1 Example plugin structure

```text
architecture-toolkit/
├── .claude-plugin/
│   └── plugin.json
├── skills/
│   ├── api-review/
│   │   └── SKILL.md
│   └── architecture-research/
│       └── SKILL.md
├── agents/
│   └── architecture-reviewer.md
├── hooks/
│   └── hooks.json
├── scripts/
│   └── protect_files.py
└── .mcp.json

```

This follows the general Claude Code plugin layout. A plugin can bundle multiple extension mechanisms as one unit. 

## 12.2 Plugin manifest

A minimal manifest can be:

```json

{
  "name": "architecture-toolkit",
  "description": "Architecture review and repository analysis workflows",
  "version": "1.0.0"
}


```

Save it as:

```text
.claude-plugin/plugin.json

```

## 12.3 Plugin hook configuration

An illustrative `hooks/hooks.json`:

```json

{
  "hooks": {
    "PreToolUse": [
      {
        "matcher": "Write|Edit",
        "hooks": [
          {
            "type": "command",
            "command": "python3 ${CLAUDE_PLUGIN_ROOT}/scripts/protect_files.py",
            "onFailure": "block"
          }
        ]
      }
    ]
  }
}


```

`CLAUDE_PLUGIN_ROOT` provides a reference to the installed plugin's root directory, avoiding assumptions about the invoking project's working directory.

The actual script still needs to be trusted and tested.

## 12.4 Plugin-scoped commands

If the plugin is named `architecture-toolkit`, its `api-review` skill can be invoked as:

```text
/architecture-toolkit:api-review src/api

```

Namespacing helps avoid collisions between independently installed extensions.

## 12.5 Plugins are not always necessary

Use a standalone skill when all you need is a single reusable procedure.

Use a standalone project hook for a local policy that belongs to one repository.

Use an MCP server when the main goal is to expose an external capability.

Use a plugin when these components need to be installed, versioned, or distributed together.

Plugin packaging is a distribution decision, not a requirement for every extension.

# Part 13 — Extension security and supply-chain risks

Hooks, skills, plugins, and MCP servers expand what the agent can do. They can also expand its attack surface.

The important distinction is that some extensions merely influence model behavior while others execute real code.

## 13.1 Security classification

| Extension                 | Main risk                                    | Recommended control                                     |
| ------------------------- | -------------------------------------------- | ------------------------------------------------------- |
| `CLAUDE.md` / `AGENTS.md` | Misleading or malicious instructions         | Trust review; independent execution policy              |
| Skill                     | Prompt injection and dangerous pre-approvals | Review `SKILL.md`, frontmatter and referenced files     |
| Command hook              | Local code execution                         | Trusted script, fail-closed policy and sandbox          |
| HTTP hook                 | Sensitive event data sent remotely           | Approved endpoint, authentication and data minimization |
| MCP tool hook             | Remote execution or data transfer            | Server trust and authorization                          |
| Subagent                  | Delegated capability misuse                  | Scoped tools, context and budgets                       |
| Plugin                    | Several risks packaged together              | Source review, controlled installation and updates      |

A plugin shouldn't be considered trustworthy solely because it is convenient to install.

## 13.2 The extension supply chain

```mermaid
flowchart LR
    Source["External plugin or skill"] --> Review["Source and dependency review"]
    Review --> Check["Check instructions, scripts and permissions"]
    Check --> Approve["Approve version"]
    Approve --> Install["Install in controlled environment"]
    Install --> Test["Test effective capabilities"]
    Test --> Enable["Enable for appropriate users"]
    Enable --> Monitor["Monitor changes and failures"]

```

A useful enterprise design pins approved extension versions and reviews upgrades before deployment.

A plugin update can change its skills, hooks, executable scripts, or MCP connections.

Even when the plugin name remains the same, its effective authority may change.

## 13.3 Hooks can have broad machine privileges

A command hook executes code.

Depending on its environment, it may access files, environment variables, network endpoints, and installed programs.

It is not necessarily covered by the built-in Bash sandbox used for Claude's shell tool.

Therefore, a malicious hook can be dangerous even when Claude itself has very limited tools.

For high-risk environments, isolate the whole agent process or separately sandbox extension executables.

## 13.4 Hooks should not leak sensitive context

A hook may receive tool arguments, working directories, transcript paths, and other metadata.

Avoid logging raw credentials or sensitive file contents.

For audit logs, record what happened and which decision was made, while minimizing sensitive data.

A good policy log might include:

```json
{
  "event": "tool_denied",
  "tool": "Bash",
  "policy": "approved-test-commands",
  "reason_code": "COMMAND_NOT_ALLOWED"
}

```

It doesn't necessarily need the full tool input.

## 13.5 Extension precedence isn't universal security precedence

A project skill may contain instructions that contradict a company policy.

A plugin may register a new hook or tool.

A subagent may have a different context.

The secure design is not to hope that the "stronger wording" wins.

Instead, maintain authoritative controls in managed policy, trusted hooks, operating-system restrictions, and protected services.

The instructions a skill provides should remain subordinate to those controls.

# Part 14 — How to evaluate a skill

Skills need a different testing approach from deterministic hooks.

A hook can be unit-tested for an exact input and output.

A skill influences a model's behavior, so evaluation involves multiple executions, realistic tasks, and observable criteria.

## 14.1 Three evaluation dimensions

| Dimension           | Question                              | Evidence                          |
| ------------------- | ------------------------------------- | --------------------------------- |
| Selection           | Does Claude invoke the correct skill? | Skill-use traces                  |
| Procedure adherence | Does Claude follow the workflow?      | Observed tool calls and artifacts |
| Outcome quality     | Does the result satisfy requirements? | Acceptance checks and review      |

For example, an API review skill should not be evaluated solely on whether its final report sounds professional.

It should identify relevant source files, distinguish observed facts from hypotheses, and produce traceable findings.

## 14.2 Evaluate missing and incomplete evidence

Suppose the skill says:

> Review all relevant API handlers.

But the agent reads only one handler.

The report may appear complete even though coverage is inadequate.

An evaluation should detect this gap through a known test repository and expected coverage requirements.

For a strong evaluation harness, record the relevant files, tool calls, observed output, and acceptance outcome.

## 14.3 Test skill discovery

The skill description determines when Claude may select it.

If your skill is named `api-review` but described only as "helps with software," the discovery signal is weak.

A stronger description is:

> Review API endpoint contracts, request validation, error handling, and backward compatibility. Use when reviewing API changes or introducing endpoints.

Test multiple representative task phrasings and observe whether the skill is selected appropriately.

Also test unrelated requests, to detect over-triggering.

## 14.4 Evaluate security separately

A skill evaluation might confirm that Claude follows a "don't deploy" instruction during ordinary runs.

That is useful evidence of behavior, but not proof of security.

Security evaluation must additionally verify that a prohibited deployment call is denied even when Claude proposes it.

This is the difference between testing model compliance and execution enforcement.

# Part 15 — An integrated engineering-extension design

Let's assemble the pieces into one reusable engineering toolkit.

Imagine an organization wants three workflows:

- Analyze architecture.
- Review an API change.
- Validate a development task before completion.

It also wants consistent security controls.

## 15.1 Responsibilities

| Component                      | Responsibility                            |
| ------------------------------ | ----------------------------------------- |
| `CLAUDE.md`                    | Stable project-level architecture rules   |
| `architecture-research` skill  | Focused read-only investigation           |
| `api-review` skill             | API review procedure and output contract  |
| `development-validation` skill | Verification checklist                    |
| `PreToolUse` hook              | Block prohibited operations               |
| `PostToolUseFailure` hook      | Record failures and relevant diagnostics  |
| MCP server                     | Expose approved external data/tools       |
| Plugin                         | Package and version these components      |
| Host policy                    | Establish the effective permissions       |
| CI pipeline                    | Independently validate code and artifacts |

## 15.2 Integrated workflow

```mermaid
flowchart TD
    User["User prompt: Review API readiness"] --> Instructions["Load project instructions"]
    Instructions --> SelectSkill["Select api-review skill"]
    SelectSkill --> Propose["Propose source inspection"]
    Propose --> PreHook["PreToolUse policy hook"]
    PreHook --> Permitted{"Permitted?"}
    Permitted -- "No" --> Deny["Return denial"]
    Permitted -- "Yes" --> Read["Read/search approved files"]
    Read --> Analyze["Analyze contracts and evidence"]
    Analyze --> Validate["Run supported validation"]
    Validate --> Findings["Produce structured findings"]
    Findings --> Acceptance["Acceptance checks"]

```

This design keeps procedural guidance separate from execution authorization.

The skill determines the review methodology.

The hook enforces local policy.

The tool executors perform allowed operations.

The acceptance checks determine whether the task has been adequately completed.

## 15.3 Why this architecture scales

As you add new workflows, you can add skills without changing the core runtime.

As you add new integrations, you can register approved MCP servers without embedding every API into the prompt.

As you add stronger governance, you can modify policy and hook behavior without rewriting every skill.

As your team grows, a plugin provides a versioned distribution mechanism.

That separation of concerns is the primary architectural value of extensibility.

# Part 16 — Architecture trade-offs

| Decision                    | Benefit                                   | Trade-off                                            |
| --------------------------- | ----------------------------------------- | ---------------------------------------------------- |
| Put guidance in `CLAUDE.md` | Always available                          | Context cost; not enforceable                        |
| Put procedure in a skill    | Reusable, on-demand                       | Model may not always select or follow it             |
| Expose a slash command      | Explicit invocation                       | Requires user/workflow trigger                       |
| Use `PreToolUse` hooks      | Deterministic interception                | Custom code and fail-closed behavior required        |
| Use `PostToolUse` hooks     | Auditing and feedback                     | Too late to prevent a completed action               |
| Use a forked skill          | Isolated research context                 | Additional cost and context-transfer requirements    |
| Use MCP tools               | Reusable external capabilities            | Server trust, authorization and transport complexity |
| Package a plugin            | Versioned distribution                    | Larger supply-chain and configuration surface        |
| Use managed policy          | Centralized organization-wide constraints | Administration and deployment complexity             |

There is no universally best extension mechanism.

Choose according to whether you need knowledge, procedure, capability, observation, enforcement, or distribution.

# Part 17 — Integrating Weeks 1–4

Our current architecture builds directly on the earlier course material.

| Earlier concept               | Relationship to this module                             |
| ----------------------------- | ------------------------------------------------------- |
| Week 1: Context windows       | Skills use on-demand loading to manage context          |
| Week 1: Instruction hierarchy | Project and skill content are guidance, not authority   |
| Week 2: Execution loop        | Hooks observe or control parts of the tool loop         |
| Week 2: Planning              | Skills can encode repeatable planning procedures        |
| Week 2: Multi-agent systems   | Forked skills and subagents isolate delegated work      |
| Week 2: Recovery              | Hooks cannot replace durable business state             |
| Week 3: Tool contracts        | Skills select tools; schemas define their interfaces    |
| Week 3: MCP                   | Plugins can install and configure external capabilities |
| Week 3: Security              | Trusted hooks and services enforce permissions          |
| Week 3: Observability         | Lifecycle events expose useful execution evidence       |
| Week 4, Module 1              | Agent SDK provides the programmable harness             |
| Week 4, Module 2              | Permissions and sandboxing define execution boundaries  |

The key distinction across all these concepts is between influencing a model's choices and enforcing what software may execute.

# Module 3 — Knowledge consolidation

## Twelve principles to retain

1. Project instructions provide persistent context. They should contain stable rules rather than every detailed procedure.
2. Skills package reusable knowledge and workflows. They load relevant instructions on demand.
3. Commands are now part of the skill model. Existing `.claude/commands/` files remain supported.
4. Skill descriptions affect discovery. Clear selection criteria improve the chance that a relevant skill is used.
5. Skill frontmatter can affect permissions. Review `allowed-tools` and `disallowed-tools`, not only the prose.
6. Forked skills provide context isolation. Required instructions and evidence must be passed into the child context.
7. Hooks respond to lifecycle events. Event timing determines whether an action can still be blocked.
8. Hook failure behavior is event-specific. Mandatory policy hooks should fail closed where supported.
9. A hook's approval doesn't automatically override every other security rule. The full effective permission policy still matters.
10. Hooks execute code and require trust. They may have broader machine access than the agent's shell sandbox.
11. Plugins are distribution units. They can package skills, hooks, agents, MCP servers, and related components.
12. Test guidance and enforcement separately. Evaluate skill behavior statistically and security policy deterministically.

## Recommended official reading

- [Claude Code — Extend Claude with skills](https://code.claude.com/docs/en/skills)
- [Claude Code — Hooks reference](https://code.claude.com/docs/en/hooks)
- [Agent SDK — Hook callbacks and examples](https://code.claude.com/docs/en/agent-sdk/hooks)
- [Claude Code — Project instructions and memory](https://code.claude.com/docs/en/memory)
- [Claude Code — Plugins overview](https://code.claude.com/docs/en/plugins)
- [Agent SDK — Skills integration](https://code.claude.com/docs/en/agent-sdk/skills)
- [Agent SDK — Permission controls](https://code.claude.com/docs/en/agent-sdk/permissions)