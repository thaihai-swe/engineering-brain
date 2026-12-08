---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 4 · MODULE 4

# Claude Code Sessions, Context & Memory Management

Deep Dive · Session Lifecycle · Resume & Fork · Compaction · Project Knowledge · Durable State

In Module 3, we explored how project instructions, skills, hooks, and plugins extend Claude Code.

Now we'll examine a foundational question for any long-running agent:

How does an agent preserve continuity when its conversation grows, its process restarts, its working files change, or a previous task needs to be resumed?

Imagine a development agent that has spent an hour investigating a repository. It has read 20 files, identified an architectural problem, proposed a solution, and modified several modules.

Then the terminal closes.

When the agent resumes, what does it remember? Are the edited files restored? Does it still have the same permissions? Can it trust its earlier conclusions? Can another user accidentally resume its session?

These questions involve several different kinds of state.

> Core architectural principle: Conversation history, working context, project knowledge, filesystem state, and authoritative execution state are separate concerns. Reliable agent systems must manage each through an appropriate lifecycle and storage boundary.

The current Claude Agent SDK persists conversation sessions and supports continuation, explicit resumption, and forking. But Anthropic explicitly distinguishes conversation recovery from restoring filesystem changes. 

## Learning objectives

We'll cover session identity and lifecycle, `query()` versus `ClaudeSDKClient`, resuming and branching histories, context compaction, `CLAUDE.md` and `AGENTS.md`, auto-memory, SDK examples, session isolation, durable recovery, and production trade-offs.

# Part 1 — Five different kinds of state

The most important first-principles distinction in this module is that not all state belongs in a conversation.

## 1.1 The five-state model

```mermaid
flowchart TD
    subgraph AppState["State Inside a Claude-Powered Application"]
        direction TB
        S1["Conversation State<br/><i>User messages, model responses, tool calls & results</i>"]
        S2["Working Context<br/><i>Subset of information currently supplied to the model</i>"]
        S3["Project Knowledge<br/><i>Standing instructions, conventions, auto-memory & skills</i>"]
        S4["Workspace State<br/><i>Source files, diffs, generated artifacts & tests</i>"]
        S5["Execution State<br/><i>Operation outcomes, approvals, checkpoints & business effects</i>"]
    end

```

These states have different persistence and correctness requirements.

| State             | Typical storage                        | Primary owner            |
| ----------------- | -------------------------------------- | ------------------------ |
| Conversation      | Agent SDK session transcript           | Agent harness            |
| Working context   | Model request context                  | Harness/context manager  |
| Project knowledge | `CLAUDE.md`, `AGENTS.md`, memory files | Project and Claude Code  |
| Workspace         | Filesystem, Git, artifacts             | Workspace/infrastructure |
| Execution         | Run store, ledger, business service    | Application runtime      |

A previous assistant message might say that tests passed. That's conversation state.

The test report on disk is workspace evidence.

The CI system's verified result is an authoritative execution outcome.

Those records should not be confused.

## 1.2 Session history isn't the current context window

The SDK may retain a long conversation history on disk while Claude receives a condensed representation of earlier work in its current context window.

Therefore:

$$\text{Stored Conversation History} \ne \text{Active Model Context}$$

A long session might contain thousands of historical messages, but the working context may include only recent exchanges and a compacted summary.

This explains why a session can be resumable without having perfect verbatim recall of every earlier observation.

## 1.3 State ownership diagram

```mermaid
flowchart TD
    User["User Task"] --> Runtime["Agent Runtime"]
    
    subgraph Agent Runtime State
        SessionMgr["Session Manager"] --> Transcript[("Conversation Transcript")]
        ContextMgr["Context Manager"] --> Model["Claude Model"]
        Knowledge["Knowledge Loader"] --> MemoryDocs["CLAUDE.md / AGENTS.md / Memory"]
        WorkspaceMgr["Workspace Manager"] --> GitFS["Filesystem / Git"]
        Ledger["Operation Ledger"] --> BizState[("Authoritative Business State")]
    end

```

The context manager can reference other state sources, but that does not make it their source of truth.

# Part 2 — Claude Code session lifecycle

## 2.1 What is a session?

An Agent SDK session is a persisted conversation history accumulated while an agent works.

It can include prompts, tool requests, tool results, and responses. The SDK can use that history to continue an earlier conversation without requiring your application to reconstruct every message manually. 

## 2.2 Conceptual lifecycle

```mermaid
flowchart TD
    Create["Create session"] --> Prompt["Send prompt"]
    Prompt --> Loop["Agent model-tool loop"]
    Loop --> Store["Store conversation events"]
    Store --> MoreCheck{"More interaction?"}
    MoreCheck -- "Yes" --> Prompt
    MoreCheck -- "No" --> End["End current interaction"]
    End --> Retained["Session history retained"]
    Retained --> NextOp{"Next operation"}
    NextOp -- "Resume" --> Load["Load prior session"]
    NextOp -- "Fork" --> Copy["Copy history into new branch"]
    NextOp -- "New" --> Create

```

These are conceptual session phases, not official public run-state values.

One logical session can contain multiple model turns and multiple application requests.

## 2.3 A session has an identity

The SDK exposes a `session_id`, which identifies the conversation that can later be resumed.

The application should store this identity explicitly when multiple users or jobs may operate concurrently.

For example:

```text
Application conversation: conversation-100
SDK session:            sdk-session-A
Authenticated owner:    user-123
Workspace:              repo-worktree-100

```

Do not assume the SDK session ID alone proves authorization to access its history.

The application must bind the session to the correct user, tenant, and workspace.

## 2.4 Session boundaries versus task boundaries

One session can contain several related tasks.

For example:

```text
Session S-100
  Task 1: Understand the configuration loader
  Task 2: Identify its callers
  Task 3: Propose a refactoring

```

Alternatively, an application may create a separate session for every task.

Neither model is universally best.

The choice depends on whether the tasks need shared context and whether their permissions and working environments are compatible.

For independent or sensitive tasks, separate sessions are often preferable.

# Part 3 — `query()` versus `ClaudeSDKClient`

The Python Agent SDK offers two primary interfaces.

They use the same underlying agent capabilities but have different session-management ergonomics.

## 3.1 Which interface should you choose?

| Requirement                        | `query()`                                       | `ClaudeSDKClient`                 |
| ---------------------------------- | ----------------------------------------------- | --------------------------------- |
| One independent task               | Excellent fit                                   | Possible                          |
| Stream messages from a task        | Yes                                             | Yes                               |
| Multiple turns in one live process | Requires explicit session options between calls | Automatic continuation            |
| Resume a known session             | `resume=session_id`                             | `resume=session_id` in options    |
| Fork an existing session           | `fork_session=True`                             | Session options / management APIs |
| Interrupt an interactive agent     | Less convenient                                 | Dedicated client methods          |
| Long-lived interactive application | Possible                                        | Natural fit                       |

The official Python guide recommends `query()` for one-shot work and `ClaudeSDKClient` for multiple turns that should share one live conversation. 

## 3.2 Python: one-shot task

This example performs a read-only repository investigation.

```bash
python -m pip install claude-agent-sdk

```

```python
import asyncio
from pathlib import Path
from claude_agent_sdk import (
    query,
    ClaudeAgentOptions,
    ResultMessage,
)

WORKSPACE = Path("./example-repo").resolve()

async def investigate():
    if not WORKSPACE.is_dir():
        raise RuntimeError("Workspace does not exist")
    session_id = None
    final_result = None
    options = ClaudeAgentOptions(
        cwd=str(WORKSPACE),
        tools=["Read", "Glob", "Grep"],
        allowed_tools=["Read", "Glob", "Grep"],
        disallowed_tools=["Edit", "Write", "Bash"],
        permission_mode="dontAsk",
        max_turns=6,
    )
    try:
        async for message in query(
            prompt=(
                "Investigate how application configuration "
                "is loaded. Cite relevant source files. "
                "Do not modify the repository."
            ),
            options=options,
        ):
            if isinstance(message, ResultMessage):
                session_id = message.session_id
                final_result = message
                print("Session ID:", session_id)
                print("Outcome:", message.subtype)
        return session_id, final_result
    except Exception as exc:
        print(f"Investigation failed: {exc}")
        return session_id, None

if __name__ == "__main__":
    asyncio.run(investigate())

```

The session ID is meaningful even if the run reaches a handled error result.

However, severe process or connection failures may occur before the SDK emits a terminal result message. The application should account for that possibility.

## 3.3 Python: multi-turn `ClaudeSDKClient`

Now let's reuse context across two user requests.

```python
import asyncio
from claude_agent_sdk import (
    ClaudeSDKClient,
    ClaudeAgentOptions,
    AssistantMessage,
    ResultMessage,
    TextBlock,
)

async def display_response(client):
    final = None
    async for message in client.receive_response():
        if isinstance(message, AssistantMessage):
            for block in message.content:
                if isinstance(block, TextBlock):
                    print(block.text)
        elif isinstance(message, ResultMessage):
            final = message
            print("Session:", message.session_id)
            print("Outcome:", message.subtype)
    if final is None or final.is_error:
        raise RuntimeError("Interaction incomplete")

async def main():
    options = ClaudeAgentOptions(
        tools=["Read", "Glob", "Grep"],
        allowed_tools=["Read", "Glob", "Grep"],
        disallowed_tools=["Edit", "Write", "Bash"],
        permission_mode="dontAsk",
        max_turns=6,
    )
    async with ClaudeSDKClient(options=options) as client:
        # Turn 1: Investigate configuration
        await client.query("Investigate how application configuration is loaded.")
        await display_response(client)

        # Turn 2: Follow-up query reusing conversation context
        await client.query("Which environment variables take highest precedence?")
        await display_response(client)

if __name__ == "__main__":
    asyncio.run(main())

```

The second query uses the first query's accumulated conversation context.

You don't manually pass the earlier messages.

The client keeps track of the session while the connection is active.

## 3.4 Why this matters architecturally

With the lower-level Messages API, an application normally needs to build the full message array for each model call.

With the Agent SDK, the harness manages session continuity.

That reduces application code.

But it also means the application must understand where session data is stored and how session ownership is enforced.

# Part 4 — Continue, resume, and fork

These are three distinct operations.

## 4.1 Continue

Continue means:

> Add another exchange to the current or most recently selected conversation.

Within one `ClaudeSDKClient` instance, subsequent calls automatically continue that session.

For a new Python invocation, `continue_conversation=True` tells the SDK to find the most recent session associated with the working directory.

This is convenient for a single-user local workflow.

It is generally inappropriate as the primary mechanism for a multi-user service because "most recent" doesn't establish which conversation belongs to the requesting user.

## 4.2 Resume

Resume means:

> Load a specific previously saved session ID.

For example:

```python
options = ClaudeAgentOptions(
    resume="known-session-id",
)

```

The application is responsible for selecting the correct ID.

For a multi-user service, that selection should pass through an authenticated ownership check.

## 4.3 Fork

Fork means:

> Start a new conversation branch from an existing session history without changing the original history.

```mermaid
flowchart TD
    Init["Session A: Initial Auth Investigation"] --> BranchJWT["Session A (Branch 1): Continue JWT-Based Design"]
    Init --> BranchOAuth["Session B (Forked Branch): Explore OAuth-Based Design"]
    BranchJWT -. Shared Filesystem .-> Repo[("Repository Files")]
    BranchOAuth -. Shared Filesystem .-> Repo

```

Forking is useful for alternative solutions, experimentation, and comparing strategies.

But it does not create an independent filesystem.

Two forked conversations pointing to the same working directory may modify the same files. 

## 4.4 A comparison

| Action      | Conversation history           | Session ID           | Filesystem                          |
| ----------- | ------------------------------ | -------------------- | ----------------------------------- |
| Continue    | Adds to current/latest history | Same logical session | Shared working environment          |
| Resume      | Loads selected history         | Selected existing ID | Whatever workspace currently exists |
| Fork        | Creates a branch of history    | New ID               | Not automatically branched          |
| New session | Starts independent history     | New ID               | May still share workspace           |

Conversation branching and workspace branching are separate operations.

# Part 5 — Python: explicitly resume a saved session

We'll make the resumption path precise.

## 5.1 Persist the session ID

A simple local application can save the session ID after the first interaction.

```python
from pathlib import Path

SESSION_ID_FILE = Path(".agent-session-id")

def save_session_id(session_id: str) -> None:
    if not session_id:
        raise ValueError("Empty session ID")
    SESSION_ID_FILE.write_text(
        session_id,
        encoding="utf-8",
    )

def load_session_id() -> str:
    return SESSION_ID_FILE.read_text(
        encoding="utf-8"
    ).strip()

```

This is suitable only as a local demonstration.

For a multi-user system, store the session ID in an authenticated application database. A shared plaintext file does not establish ownership or tenant isolation.

## 5.2 Resume with the SDK

```python
import asyncio
from claude_agent_sdk import (
    query,
    ClaudeAgentOptions,
    ResultMessage,
)

async def resume_investigation(session_id: str):
    options = ClaudeAgentOptions(
        resume=session_id,
        tools=["Read", "Glob", "Grep"],
        allowed_tools=["Read", "Glob", "Grep"],
        disallowed_tools=["Edit", "Write", "Bash"],
        permission_mode="dontAsk",
        max_turns=6,
    )
    async for message in query(
        prompt=(
            "Continue the previous investigation. "
            "Check whether the source files have changed "
            "before relying on earlier observations."
        ),
        options=options,
    ):
        if isinstance(message, ResultMessage):
            print("Session:", message.session_id)
            print("Outcome:", message.subtype)

if __name__ == "__main__":
    asyncio.run(resume_investigation(load_session_id()))

```

The new process requests the selected previous session.

It doesn't reconstruct the conversation manually.

But it should not assume the repository is unchanged.

## 5.3 Where transcripts are stored

Claude Code normally stores session transcripts as JSONL files under a project-specific directory:

```text
~/.claude/projects/<encoded-working-directory>/

```

The configuration root can be changed with `CLAUDE_CONFIG_DIR`.

Modern versions can locate known session IDs across project directories, but local resumption still requires the relevant transcript to exist or be restored. 

Don't construct session storage paths manually unless you are implementing a specific transcript-management operation. The SDK offers session-management and storage interfaces.

# Part 6 — Python: fork without changing the original conversation

Let's implement a fork for comparing alternative architecture approaches.

```python
import asyncio
from claude_agent_sdk import (
    query,
    ClaudeAgentOptions,
    ResultMessage,
)

async def fork_architecture_session(original_id: str) -> str:
    forked_id = None
    options = ClaudeAgentOptions(
        resume=original_id,
        fork_session=True,
        tools=["Read", "Glob", "Grep"],
        allowed_tools=["Read", "Glob", "Grep"],
        disallowed_tools=["Edit", "Write", "Bash"],
        permission_mode="dontAsk",
        max_turns=5,
    )
    try:
        async for message in query(
            prompt=(
                "Explore an alternative design based on "
                "explicit dependency injection. "
                "Compare trade-offs without modifying files."
            ),
            options=options,
        ):
            if isinstance(message, ResultMessage):
                forked_id = message.session_id
                print("Fork outcome:", message.subtype)
        return forked_id
    except Exception as exc:
        print(f"Fork failed: {exc}")
        return None

if __name__ == "__main__":
    original = load_session_id()
    new_id = asyncio.run(fork_architecture_session(original))
    print("Forked Session ID:", new_id)

```

The returned ID identifies a new session when the fork is successfully established.

The original history remains available for further work.

The current SDK documentation uses the same combination of `resume` and `fork_session=True`. 

## 6.1 Why use separate worktrees?

Suppose two forked sessions will implement different refactoring approaches.

If both modify the same working directory, the changes can interfere.

A better engineering design is:

```mermaid
flowchart TD
    Orig["Original Session"] --> ForkA["Forked Session A"]
    Orig --> ForkB["Forked Session B"]
    ForkA --> WorktreeA["Git Worktree A"] --> TestsA["Tests A"]
    ForkB --> WorktreeB["Git Worktree B"] --> TestsB["Tests B"]
    TestsA --> Compare["Compare Results"]
    TestsB --> Compare

```

The session fork gives you separate conversational reasoning histories.

Git worktrees give you separate filesystem working copies.

Together, they support safer parallel experimentation.

## 6.2 Forking does not duplicate external effects

If the original conversation created an incident ticket, forking its history doesn't create another ticket.

But if the forked agent later repeats the same ticket-creation action, it may create a duplicate unless your business operation layer enforces idempotency.

Conversation history can describe an earlier effect; it does not confer the right to repeat it.

# Part 7 — Context windows and compaction

Now we move from persistent session history to the model's working context.

## 7.1 Why context grows

During a long agent run, the model may encounter:

- User requests.
- System and project instructions.
- Tool definitions.
- File contents.
- Search results.
- Test logs.
- Previous model outputs.
- Tool errors.
- Revisions and plans.

These consume context capacity.

Even if the session transcript is durably stored, the model can't necessarily process all historical tokens on every subsequent call.

## 7.2 What is compaction?

Compaction creates a smaller representation of prior conversation information, usually retaining the active goal, key findings, decisions, and unresolved work.

```mermaid
flowchart LR
    subgraph Before["Before Compaction (Context Exhaustion)"]
        direction TB
        B1["Standing Instructions (~10%)"]
        B2["Verbose File Reads (~35%)"]
        B3["Large Tool Outputs & Search Logs (~40%)"]
        B4["Extended Conversation History (~15%)"]
    end

    Before -->|"Compaction Trigger"| After

    subgraph After["After Compaction (Restored Capacity)"]
        direction TB
        A1["Standing Instructions (~10%)"]
        A2["Condensed Semantic History (~20%)"]
        A3["Essential Evidence References (~10%)"]
        A4["Reclaimed Available Capacity (~60%)"]
    end

```

Conceptual visualization only. The exact compaction algorithm and token allocation depend on the harness and task.

Compaction helps the agent continue when the history becomes too large.

But compaction is lossy.

The summarized context may omit a detail that existed in the original transcript.

## 7.3 Compaction is not a database transaction

Suppose a conversation summary says:

> The migration was applied successfully.

That sentence isn't sufficient proof of database state.

Even if the summary faithfully reflects an earlier tool response, the database might have changed since then.

The authoritative migration system must be checked when correctness matters.

This is why a model-generated summary should never replace the durable operation ledger.

## 7.4 When compaction is useful

Compaction is useful when earlier details are no longer needed verbatim and the agent needs working capacity for new steps.

It is less useful when a single huge tool result immediately refills the context.

The current Claude Code troubleshooting guide explicitly describes auto-compaction thrashing: a session repeatedly compacts but then immediately reloads oversized data. It recommends reading files in smaller chunks, narrowing the material retained, or using separate subagent contexts. 

## 7.5 Explicit versus automatic compaction

Claude Code can compact automatically when needed.

A developer can also use:

```text
/compact

```

or a focused instruction such as:

```text
/compact preserve the architecture decisions, verified evidence, and remaining work

```

The exact trigger and format of automatic compaction are harness-controlled.

When designing an SDK application, avoid relying on a particular undocumented summary structure.

## 7.6 Compaction hooks

Claude Code and the Agent SDK provide context-related lifecycle hooks, including `PreCompact` and, where supported, `PostCompact`.

These can support workflows such as recording important context metadata before compaction or reintroducing essential instructions afterward.

But a hook that adds a reminder like "production deployments require approval" still isn't an authorization mechanism.

The policy gate must enforce that rule independently.

# Part 8 — Designing a reliable context summary

If we were building our own agent runtime, what should survive compaction?

A useful structured summary could contain:

```json

{
  "goal": "Investigate database connection timeouts",
  "verified_findings": [
    {
      "claim": "Pool maximum is 20 per replica",
      "source": "src/database/config.py"
    }
  ],
  "hypotheses": [
    "Aggregate pool demand may exceed the database limit"
  ],
  "completed_steps": [
    "Read database configuration"
  ],
  "pending_steps": [
    "Inspect connection acquisition behavior"
  ],
  "constraints": [
    "Do not modify production configuration"
  ],
  "unknowns": [
    "Current database connection limit"
  ]
}


```

This is an illustrative application schema, not an Agent SDK compaction output contract.

## 8.1 Preserve evidence, not just conclusions

Compare:

Weak summary: Database pooling is broken.

Stronger summary: The configuration sets a maximum pool size of 20 per replica, but current connection usage has not been verified. Inspect the monitoring data before concluding that pooling caused the incident.

The second summary preserves the distinction between evidence and inference.

## 8.2 Carry references to large artifacts

Instead of embedding a 10,000-line test log in a compacted summary, retain a stable artifact reference and the important findings.

For example:

```text
Test report: artifacts/run-100/pytest-report.txt
Result: 3 failed tests
Primary failure: test_pool_recovery

```

A future tool call can reopen the original artifact when more detail is needed.

This is better than requiring the model to remember every line.

## 8.3 The compaction invariant

A useful design invariant is:

> No durable operation identity, approval record, or authoritative business outcome may exist only in context text.

Critical execution facts should reside in trusted persistent storage.

The context may summarize or reference them, but should not be their only copy.

# Part 9 — `CLAUDE.md`: persistent project instructions

A session captures what happened in a conversation.

`CLAUDE.md` tells Claude how to work in a project across conversations.

These solve different problems.

## 9.1 What belongs in `CLAUDE.md`?

A well-designed project instruction file contains stable information such as:

- Project structure.
- Important architecture constraints.
- Supported languages and versions.
- Standard test commands.
- Coding conventions.
- Required verification practices.

For example:

```text

# Project Engineering Instructions

## Architecture
- Domain logic must remain separate from adapters.
- Preserve public API compatibility unless approved.
- Do not introduce dependencies across forbidden layers.

## Python
- Support Python 3.9 or later.
- Use explicit type annotations for public interfaces.

## Testing
- Run focused tests for modified modules.
- Report tests that could not be executed.
- Do not claim success without observing test results.

## Evidence
- Distinguish verified findings from hypotheses.
- Cite source paths when discussing implementation.


```

This is persistent guidance.

It shouldn't need to be repeated in every user prompt.

## 9.2 Scope hierarchy

Claude Code supports instructions at several scopes.

| Scope         | Typical location                       | Purpose                                |
| ------------- | -------------------------------------- | -------------------------------------- |
| Organization  | Managed Claude instructions            | Organization-wide guidance             |
| User          | `~/.claude/CLAUDE.md`                  | Personal development preferences       |
| Project       | `./CLAUDE.md` or `./.claude/CLAUDE.md` | Shared repository instructions         |
| Local project | `./CLAUDE.local.md`                    | Personal project-specific instructions |
| Subdirectory  | Nested `CLAUDE.md`                     | Scoped guidance for a directory        |

Ancestor instructions are generally loaded at session startup; subdirectory instructions can load when Claude accesses relevant files.

For larger projects, `.claude/rules/` allows topic-oriented and path-scoped guidance. 

## 9.3 Instruction loading is not universal precedence

A subtle point: different instruction files can conflict.

For example:

```text
User instructions: Prefer unittest.
Project instructions: Prefer pytest.

```

Claude may not resolve these conflicts deterministically.

They are still model-facing guidance, not an enforceable conflict-resolution algorithm.

For required security or tool restrictions, use managed settings, permissions, hooks, and service-side controls.

Anthropic explicitly distinguishes `CLAUDE.md` guidance from enforceable settings. 

## 9.4 Keep project instructions concise

A 2,000-line `CLAUDE.md` can create context overhead and reduce clarity.

A better architecture separates:

`CLAUDE.md`

Stable project-wide conventions

`.claude/rules/`

Topic/path-specific rules

`.claude/skills/`

On-demand procedures

This connects to Module 3's progressive-disclosure model.

# Part 10 — `AGENTS.md`: shared instructions across coding agents

Claude Code now supports `AGENTS.md` as a source of project instructions.

That is useful for repositories accessed by multiple coding-agent tools.

However, its loading behavior has important nuances.

## 10.1 Current default behavior

According to the current documentation:

- If project `AGENTS.md` exists and no applicable project `CLAUDE.md` or `CLAUDE.local.md` takes precedence, Claude Code can load `AGENTS.md`.
- If both project-level instruction formats exist, the default generally loads `CLAUDE.md` rather than both.
- The Project instructions setting can be configured to load both.

Direct `AGENTS.md` support requires recent Claude Code versions; older installations may need a `CLAUDE.md` import workaround. 

This is an important refinement to the simple statement that "Claude Code supports both files." It doesn't always read both automatically.

## 10.2 Recommended cross-tool structure

For a repository used with several coding agents, one useful arrangement is:

```text
repository/
├── AGENTS.md
├── CLAUDE.md
├── .claude/
│   ├── settings.json
│   ├── rules/
│   └── skills/
└── src/

```

`AGENTS.md` contains the shared engineering instructions.

`CLAUDE.md` imports them and adds Claude-specific guidance.

```text

@AGENTS.md

# Claude Code Specific Guidance

Use the repository's approved skills for detailed
architecture reviews.

Keep tool execution within the configured permissions.


```

This prevents two copies of the same engineering rules from drifting apart.

The current documentation confirms that an `@AGENTS.md` import is supported and does not cause duplicate loading when properly configured. 

## 10.3 When instructions change

Suppose a development session starts with one version of `AGENTS.md`.

Later, the repository's instructions change.

The application should not simply assume that every active session has the same effective guidance as a newly started one.

For consequential workflows, record or pin the relevant instruction and policy versions at run creation, and review compatibility when resuming.

This is an application reliability recommendation, not a promise that Claude Code automatically freezes all project instructions for a session.

# Part 11 — Auto-memory: learning across sessions

Claude Code's auto-memory is separate from conversation transcripts and manually authored project instructions.

It enables Claude to retain useful observations from previous work.

## 11.1 What auto-memory is for

Examples of potentially useful auto-memory content include:

- A user's recurring preference for a particular testing workflow.
- Corrections that should affect future work.
- Important project conventions that aren't already documented.
- Reusable procedural knowledge discovered through repeated interactions.

Auto-memory is not an authoritative copy of the entire repository.

Claude can rediscover source-code facts by reading the code.

## 11.2 Manual instructions versus automatic memory

| Dimension          | `CLAUDE.md`                    | Auto-memory                     |
| ------------------ | ------------------------------ | ------------------------------- |
| Main author        | User/team                      | Claude                          |
| Purpose            | Deliberate instructions        | Accumulated useful learnings    |
| Review model       | Explicit file review           | Inspect and edit memory files   |
| Scope              | User/project/organization      | Usually repository-scoped       |
| Load behavior      | Applicable instructions loaded | Index loaded; details on demand |
| Security authority | Guidance only                  | Guidance only                   |

Both influence model behavior.

Neither should be treated as a mandatory authorization gate. 

## 11.3 Current auto-memory storage

Auto-memory is normally stored in a repository-associated directory:

```text
~/.claude/projects/<project>/memory/

```

For example:

```text
memory/
├── MEMORY.md
├── testing_preferences.md
├── workflow_notes.md
└── feedback.md

```

`MEMORY.md` acts as an index.

The current documented loading limit is the first 200 lines or 25 KB, whichever comes first.

Other topic files can be read on demand. The auto-memory directory is shared across worktrees and subdirectories of the same repository in the default local configuration. 

## 11.4 Memory loading architecture

```mermaid
flowchart TD
    Start["New Claude Code session"] --> LoadInst["Load applicable project instructions"]
    LoadInst --> LoadMem["Load auto-memory index
(MEMORY.md summary)"]
    LoadMem --> NeedDetail{"Detail needed?"}
    NeedDetail -- "Yes" --> ReadTopic["Read topic memory file"] --> Build["Build model context"]
    NeedDetail -- "No" --> Continue["Continue"] --> Build

```

This is a form of progressive disclosure.

The agent doesn't need to load every stored memory note into every session.

## 11.5 Auto-memory has deployment-specific behavior

The current documentation says auto-memory is enabled by default in ordinary local Claude Code sessions, but may be disabled by default in some hosted or self-hosted contexts.

It can be configured through settings such as `autoMemoryEnabled`, and disabled through `CLAUDE_CODE_DISABLE_AUTO_MEMORY=1`. 

A production host should therefore explicitly choose its memory behavior instead of assuming every environment uses the same default.

## 11.6 Memory can be stale or misleading

A previous memory note might say:

> The test suite uses pytest.

The repository could later migrate to another test runner.

The agent should verify important facts against current source code and configuration.

Auto-memory is a convenience layer for continuity, not an authoritative configuration database.

For critical settings, the repository and application runtime remain the sources of truth.

# Part 12 — Session isolation in multi-user applications

Session isolation is one of the most consequential architectural differences between a local developer tool and an enterprise agent service.

In a local CLI, selecting the most recent session may be convenient.

In a multi-user service, it can cause data leakage.

## 12.1 The isolation problem

Imagine a service with two users:

```text
User A → Session S-A → Tenant A repository
User B → Session S-B → Tenant B repository

```

If the application accidentally resumes S-A for User B, the model may receive information from Tenant A's previous conversation.

This can happen before any new tool is invoked.

A tool-policy gate cannot undo information that has already been loaded into the wrong session context.

## 12.2 Trust boundary

```mermaid
sequenceDiagram
    autonumber
    actor User as Authenticated User
    participant App as Application
    participant Store as Session Ownership Store
    participant SDK as Agent SDK

    User->>App: Resume conversation 100
    App->>Store: Lookup conversation owner
    Store-->>App: Owner, tenant, SDK session, workspace
    App->>App: Verify ownership and policy
    alt Authorized
        App->>SDK: Resume approved SDK session ID
        SDK-->>App: Prior conversation context
        App-->>User: Continued interaction
    else Unauthorized
        App-->>User: Access denied
    end

```

The ownership lookup happens before SDK session loading.

That ordering is important.

## 12.3 Application session record

A useful application-level schema might look like:

```json
{
  "conversation_id": "conversation-100",
  "sdk_session_id": "sdk-session-A",
  "owner_subject": "user-123",
  "tenant_id": "tenant-A",
  "workspace_id": "worktree-A",
  "status": "active",
  "policy_version": "policy-v7"
}

```

This is an application-defined record.

It lets the service correlate a user-facing conversation with the SDK's internal session and the correct execution environment.

## 12.4 Python: enforce ownership before resumption

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Principal:
    subject: str
    tenant_id: str

@dataclass(frozen=True)
class OwnedSession:
    sdk_session_id: str
    owner_subject: str
    tenant_id: str
    workspace_id: str

class SessionAccessDenied(Exception):
    pass

def authorize_session_resume(
    principal: Principal,
    session: OwnedSession,
) -> str:
    if principal.subject != session.owner_subject:
        raise SessionAccessDenied(
            "Session owner mismatch: principal does not own this session"
        )
    if principal.tenant_id != session.tenant_id:
        raise SessionAccessDenied(
            "Session tenant mismatch: principal belongs to a different tenant"
        )
    return session.sdk_session_id

```

This function is intentionally independent of the Agent SDK.

It can be unit-tested with known principals and session records.

A production application would retrieve session ownership from an authenticated database and enforce workspace access as well.

## 12.5 Why `continue_conversation=True` is risky in a shared workspace

It selects the most recent matching session rather than one explicitly associated with the requesting user.

For an unattended multi-tenant service, use explicit session IDs selected through trusted ownership records.

Also avoid sharing a writable Claude configuration directory across unrelated tenants unless the storage and operating-system access model provides strong separation.

# Part 13 — Session persistence across machines

Local transcripts work well on one developer machine.

But production agents may run inside short-lived containers or across several workers.

What happens when Worker A creates a session and Worker B must resume it?

## 13.1 The storage problem

```mermaid
flowchart TD
    WorkerA["Worker A"] --> LocalTrans["Local transcript"]
    WorkerA --> TermA["Worker A terminates"]
    TermA --> WorkerB["Worker B"]
    WorkerB --> CanLoad{"Can it load transcript?"}
    CanLoad -- "No" --> Cannot["Cannot resume original history"]
    CanLoad -- "Shared store" --> Store[("Durable SessionStore")] --> Resume["Resume SDK session"]

```

A session ID is only useful if the associated transcript is available to the resuming process.

## 13.2 The Agent SDK `SessionStore` interface

The current SDK supports a `SessionStore` adapter for mirroring session transcripts into an external database, object store, or key-value store.

The required operations are `append` and `load`. Optional operations support listing, summaries, deletion, and subagent transcript discovery. 

Conceptually:

```python
class SessionStore:
    async def append(self, key: str, entries: list) -> None:
        """Durably append transcript entries."""
        raise NotImplementedError

    async def load(self, key: str) -> list | None:
        """Return stored entries or None."""
        raise NotImplementedError

```

This illustrates the interface's responsibilities rather than a complete storage adapter.

The real SDK provides its own `SessionStore` types and entry contracts. Implement against those types when building the adapter.

## 13.3 Storage keys

The storage key includes:

- Project key.
- Session ID.
- Optional subpath for related transcripts.

The project key is tied to the working-directory identity.

Therefore, a cross-host deployment must preserve compatible project identity as well as the session transcript. 

## 13.4 What an external store solves

It can provide:

- Cross-worker transcript availability.
- Persistence across ephemeral containers.
- Organization-controlled transcript storage.
- Explicit retention and access-control policy.
- Audit integration.

It does not automatically preserve:

- The original filesystem contents.
- Running subprocesses.
- Open network connections.
- Uncommitted database transactions.
- In-flight external business operations.

Those require separate state and recovery mechanisms.

## 13.5 A production storage boundary

A complete design might separate:

```mermaid
flowchart TD
    subgraph Storage["Durable Storage Domains"]
        direction TB
        SS["Session Store<br/><i>Transcripts & conversation continuity</i>"]
        AS["Artifact Store<br/><i>Reports, test logs, generated files</i>"]
        WS["Workspace Store<br/><i>Git state, snapshots & worktrees</i>"]
        OS["Operation Store<br/><i>Runs, approvals, idempotency & effects</i>"]
    end

```

These can share physical infrastructure, but they should remain logically distinct.

# Part 14 — File checkpointing versus session recovery

Claude Agent SDK also supports file checkpointing.

This adds another important recovery dimension.

## 14.1 What file checkpointing does

With checkpointing enabled, the SDK can track file changes made through supported file-editing tools and restore earlier versions.

The documented tracked tools include `Write`, `Edit`, and `NotebookEdit`.

However, it does not generally track arbitrary filesystem modifications made by Bash commands, and some subagent edits are outside the checkpoint scope. 

## 14.2 Three different recovery operations

| Operation                    | Restores                       |
| ---------------------------- | ------------------------------ |
| Resume session               | Conversation history           |
| Rewind files                 | Tracked filesystem changes     |
| Reconcile business operation | External authoritative outcome |

Consider an agent that edited source files and created a support ticket.

Rewinding the source files doesn't delete the ticket.

Resuming the conversation doesn't restore the earlier file versions.

These actions must be designed independently.

## 14.3 File checkpointing configuration

A simplified Agent SDK option is:

```python
options = ClaudeAgentOptions(
    enable_file_checkpointing=True,
)

```

Checkpoint IDs can be captured from the SDK stream, and the Python client exposes `rewind_files()` for restoring tracked changes.

The current reference also notes that receiving checkpoint UUIDs through the response stream requires enabling the relevant user-message replay option. 

## 14.4 Why Git remains valuable

File checkpointing is useful for returning to earlier working states.

But Git provides separate version-control capabilities:

- Commit history.
- Branch comparison.
- Diff review.
- Collaborative change tracking.
- Repository-level provenance.

For development agents, file checkpointing and Git can complement each other.

Neither should be mistaken for a general transaction rollback across external services.

# Part 15 — Restart and recovery: a production scenario

Let's combine everything in a realistic long-running agent workflow.

## 15.1 Scenario

A user requests:

> Investigate the caching layer, implement a safe invalidation change, run tests, and prepare a review summary.

The agent:

1. Creates session S-100.
2. Reads caching modules.
3. Develops an implementation plan.
4. Edits two files.
5. Runs tests.
6. Begins generating a report.
7. Experiences a process crash.

The application must decide which state can be recovered and which state must be verified again.

## 15.2 Recovery sequence


The important ordering is:

Authenticate → restore workspace identity → reconcile critical operations → revalidate policy → resume model work.

This prevents the application from blindly continuing a conversation in the wrong environment.

## 15.3 What can safely be reused?

| Prior information              | Reuse policy                                          |
| ------------------------------ | ----------------------------------------------------- |
| User's original goal           | Reuse if still current                                |
| Architectural explanation      | Reuse as context; verify changed assumptions          |
| Previously read source content | Refresh if files changed                              |
| Model-generated plan           | Revalidate against current constraints                |
| Test results                   | Preserve as historical evidence; rerun when necessary |
| Approved action                | Check exact operation, expiry and policy              |
| Completed business operation   | Reuse authoritative ledger result                     |
| Pending external write         | Reconcile before resubmission                         |

This creates a principled recovery strategy rather than simply asking Claude to "continue where you left off."

# Part 16 — Testing sessions and memory management

We should test session correctness independently of model quality.

## 16.1 Session isolation tests

```python
def test_session_ownership():
    session = OwnedSession(
        sdk_session_id="sdk-A",
        owner_subject="user-A",
        tenant_id="tenant-A",
        workspace_id="worktree-A",
    )
    allowed = Principal(
        subject="user-A",
        tenant_id="tenant-A",
    )
    denied = Principal(
        subject="user-B",
        tenant_id="tenant-B",
    )
    assert authorize_session_resume(
        allowed, session
    ) == "sdk-A"
    try:
        authorize_session_resume(denied, session)
    except SessionAccessDenied:
        pass
    else:
        raise AssertionError(
            "Cross-user session access permitted"
        )

if __name__ == "__main__":
    test_session_ownership()
    print("Session ownership tests passed!")

```

This verifies one important security property.

A real multi-user service must also test database authorization, concurrent access, transcript storage, and workspace isolation.

## 16.2 Context and compaction tests

A useful test matrix includes:

| Test                                        | Expected behavior                              |
| ------------------------------------------- | ---------------------------------------------- |
| Long conversation reaches context threshold | Compaction or controlled termination           |
| Compaction removes earlier tool output      | Important source references remain recoverable |
| Original file changed after compaction      | Agent refreshes relevant evidence              |
| Summary contains unsupported assertion      | Final validation detects insufficient evidence |
| Tool result is excessively large            | Context manager limits or externalizes it      |
| Project instructions change                 | Effective guidance is checked on continuation  |

Don't evaluate compaction solely by whether the agent can produce a fluent next response.

Evaluate whether it preserves facts and constraints necessary to complete the task.

## 16.3 Session recovery tests

| Failure injection                     | Expected outcome                                |
| ------------------------------------- | ----------------------------------------------- |
| Process exits after terminal result   | Resume by session ID                            |
| Process exits before result message   | Find session or recover application state       |
| Transcript unavailable                | Explicit recovery failure, not invented history |
| Shared store temporarily unavailable  | Bounded retry or suspension                     |
| Session belongs to another tenant     | Deny before transcript load                     |
| Workspace changed since previous turn | Detect and revalidate                           |
| Pending external operation            | Reconcile before another attempt                |
| File checkpoint missing               | Report limitations; don't assume rollback       |

## 16.4 Conversation fork tests

A useful integration test forks a session into A and B, then confirms:

- A and B have different session IDs.
- Their conversation histories diverge.
- A remains resumable.
- B remains resumable.
- Changes to the shared filesystem aren't mistakenly treated as isolated.

For write-capable forks, use separate worktrees to prevent interference.

## 16.5 Memory tests

Memory should be evaluated for relevance, freshness, and isolation.

For example:

- Does `MEMORY.md` load under the intended project?
- Are notes from another repository excluded?
- Does a stale memory entry incorrectly override current source code?
- Do subagents receive only their intended memory context?
- Does disabling auto-memory behave correctly in the deployment environment?

Because auto-memory is model-written, its behavioral usefulness is probabilistic. Its storage isolation and configuration behavior can be tested deterministically.

# Part 17 — Architecture trade-offs

| Decision                          | Advantage                        | Cost or risk                                      |
| --------------------------------- | -------------------------------- | ------------------------------------------------- |
| One session per user conversation | Natural continuity               | Growing context and long-lived storage            |
| One session per task              | Clear isolation                  | Less context reuse                                |
| `continue_conversation=True`      | Convenient local workflow        | Ambiguous selection in shared environments        |
| Explicit `resume`                 | Precise session selection        | Must track ownership and IDs                      |
| Fork history                      | Explore alternative solutions    | Shared filesystem unless separately isolated      |
| Automatic compaction              | Sustains long interactions       | Possible information loss                         |
| Project instructions              | Consistent repository guidance   | Context overhead and conflicts                    |
| Auto-memory                       | Reuses recurring learnings       | Staleness and incorrect assumptions               |
| Local transcript storage          | Simple setup                     | Difficult cross-host recovery                     |
| External `SessionStore`           | Durable shared transcripts       | Storage, privacy and operational complexity       |
| File checkpointing                | Restore tracked edits            | Doesn't cover every filesystem or external effect |
| Durable execution ledger          | Recover consequential operations | Additional persistence and coordination           |

## 17.1 Choosing a session strategy

Local interactive developer assistant

Use `ClaudeSDKClient` for natural multi-turn continuity. Store or resume session IDs when needed. Keep the workspace under version control.

One-shot CI analysis

Use `query()` with a bounded task, narrow tool permissions, and a clearly stored output artifact. Full cross-run conversation persistence may be unnecessary.

Enterprise multi-user agent

Use explicit session ownership, isolated workspaces, authenticated transcript storage, policy revalidation, and durable operation tracking.

Long-running consequential workflow

Treat session history as supporting context. Keep business state, approvals, external effects, and recovery checkpoints in authoritative application storage.

# Part 18 — Integrating Weeks 1–4

This module connects several of our earlier architectural principles.

| Previous concept               | Connection to sessions and memory                                       |
| ------------------------------ | ----------------------------------------------------------------------- |
| Week 1: Stateless model calls  | Agent SDK sessions provide application-level conversation continuity    |
| Week 1: Context windows        | Active context remains limited even when transcripts are long           |
| Week 1: Prompt caching         | Reusing model input is not the same as persistent conversation storage  |
| Week 2: Agent execution loop   | One session can contain multiple model–tool iterations                  |
| Week 2: Lifecycle and recovery | Session resumption is separate from business-operation reconciliation   |
| Week 2: Multi-agent execution  | Delegated agents may need isolated contexts and working environments    |
| Week 3: Tool contracts         | Tool observations become part of session history                        |
| Week 3: MCP security           | Session ownership must not rely on untrusted model output               |
| Week 3: Durable operations     | External effects require stable identities and authoritative records    |
| Week 4, Module 1               | Agent SDK provides managed session capabilities                         |
| Week 4, Module 2               | Permissions and sandboxing must be revalidated across sessions          |
| Week 4, Module 3               | Project instructions, skills, and auto-memory supply reusable knowledge |

The unifying principle is:

$$\text{Reliable Continuity} = \text{Conversation Recovery} + \text{Context Reconstruction} + \text{Workspace Verification} + \text{Execution Reconciliation}$$

This is a conceptual decomposition rather than a literal implementation formula.

An agent is not reliably recoverable simply because a previous chat transcript exists.

# Module 4 — Knowledge consolidation

## Twelve architectural principles to retain

1. Session history and active context are different. A transcript may retain more information than the model currently receives.
2. `query()` suits one-shot work. `ClaudeSDKClient` simplifies multi-turn interactions in one live process.
3. Continue, resume, and fork have distinct semantics. Use explicit session IDs for multi-user applications.
4. A fork branches conversation history, not the filesystem. Use separate workspaces for independent write-capable branches.
5. Compaction reduces context pressure but loses detail. Preserve critical facts and references outside summaries.
6. `CLAUDE.md` supplies durable project guidance. It does not enforce security policy.
7. `AGENTS.md` supports cross-agent instructions. Its loading depends on project configuration and Claude Code version.
8. Auto-memory captures reusable learnings. It isn't a source of authoritative business or repository state.
9. Session ownership must be enforced before loading transcripts. Session IDs aren't authorization credentials.
10. External session storage supports cross-host continuity. It doesn't preserve running processes or external transactions.
11. File checkpointing and session recovery are independent. Neither guarantees reversal of external side effects.
12. Reliable recovery requires revalidation. Restore the right context, workspace, policy, and authoritative execution state.

## Official reference materials

- [Agent SDK — Work with sessions](https://code.claude.com/docs/en/agent-sdk/sessions)
- [Agent SDK — Python reference](https://code.claude.com/docs/en/agent-sdk/python)
- [Agent SDK — Persist sessions to external storage](https://code.claude.com/docs/en/agent-sdk/session-storage)
- [Agent SDK — Rewind file changes with checkpointing](https://code.claude.com/docs/en/agent-sdk/file-checkpointing)
- [Claude Code — Project instructions and auto-memory](https://code.claude.com/docs/en/memory)
- [Claude Code — Settings and precedence](https://code.claude.com/docs/en/settings)
- [Claude Code — Context compaction and troubleshooting](https://code.claude.com/docs/en/troubleshooting)