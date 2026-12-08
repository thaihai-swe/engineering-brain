---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **F0.3 — Claude Code and MCP Fundamentals**

CCDV-P

Phase 0 — Developer Foundations

Lesson 3/54

**Core principle:** Claude Code provides an agentic software engineering environment, while Model Context Protocol (MCP) provides a standardized way for AI applications to discover and interact with external capabilities.

Understanding both is essential for building, extending, securing and operating enterprise coding agents.

In F0.1, we learned how to communicate with Claude through the Messages API. In F0.2, we implemented the fundamental tool execution loop. In F0.3, we move to an existing agent runtime and its extensibility ecosystem.

## **1. Lesson objectives**

| Competency               | Engineering outcome                                      |
| ------------------------ | -------------------------------------------------------- |
| Claude Code architecture | Understand the coding-agent execution environment        |
| Configuration hierarchy  | Manage project, user and organizational settings         |
| `CLAUDE.md`              | Establish persistent engineering instructions            |
| Skills                   | Encapsulate reusable engineering workflows               |
| Hooks                    | Introduce deterministic lifecycle automation             |
| Permissions              | Restrict agent capabilities and execution authority      |
| MCP architecture         | Understand hosts, clients, servers and transports        |
| MCP primitives           | Implement tools, resources and prompts                   |
| Secure integration       | Establish independent authorization and trust boundaries |
| Enterprise engineering   | Build a governed and reusable coding-agent environment   |

We will use a banking software engineering repository as our enterprise example and connect the concepts to CoreBase DevFlow and Universal Agent Harness where appropriate.

## **2. Understanding the Claude developer ecosystem**

These technologies solve different engineering problems.

| Technology           | Primary purpose                                                       |
| -------------------- | --------------------------------------------------------------------- |
| Claude Messages API  | Direct model interaction                                              |
| Anthropic Python SDK | Programmatic access to Claude APIs                                    |
| Claude Code          | Agentic software engineering environment                              |
| Claude Agent SDK     | Programmatic access to agent-runtime capabilities                     |
| MCP                  | Standardized integration with external tools and contextual resources |
| Skills               | Reusable instructions and task-specific workflows                     |
| Hooks                | Event-driven automation and lifecycle controls                        |

Conceptual relationship between Claude Code's runtime, local capabilities and MCP integrations.

The important distinction is that **MCP is an integration protocol, not an agent orchestration framework**. Claude Code supplies the agent environment that can consume those integrations.

## **3. Claude Code execution architecture**

Claude Code is more than a terminal interface to Claude. It provides an existing agent harness that manages much of the execution loop we implemented manually in F0.2.

Consider the following engineering request:

> Investigate the refund validation defect, implement a fix, and run the relevant tests.

Claude Code can inspect the repository, identify relevant files, plan changes, edit source code, execute tests, interpret results and revise its implementation.

\#chatgpt-mermaid-\_r_12q\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_12q\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_12q\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_12q\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_12q\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_12q\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_12q\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_12q\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_12q\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_12q\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_12q\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_12q\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_12q\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_12q\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_12q\_ p{margin:0;}#chatgpt-mermaid-\_r_12q\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_12q\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_12q\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_12q\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_12q\_ .label text,#chatgpt-mermaid-\_r_12q\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_12q\_ .node rect,#chatgpt-mermaid-\_r_12q\_ .node circle,#chatgpt-mermaid-\_r_12q\_ .node ellipse,#chatgpt-mermaid-\_r_12q\_ .node polygon,#chatgpt-mermaid-\_r_12q\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_12q\_ .rough-node .label text,#chatgpt-mermaid-\_r_12q\_ .node .label text,#chatgpt-mermaid-\_r_12q\_ .image-shape .label,#chatgpt-mermaid-\_r_12q\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_12q\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_12q\_ .rough-node .label,#chatgpt-mermaid-\_r_12q\_ .node .label,#chatgpt-mermaid-\_r_12q\_ .image-shape .label,#chatgpt-mermaid-\_r_12q\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_12q\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_12q\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_12q\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_12q\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_12q\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_12q\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_12q\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_12q\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_12q\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_12q\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_12q\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_12q\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_12q\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_12q\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_12q\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_12q\_ .icon-shape,#chatgpt-mermaid-\_r_12q\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_12q\_ .icon-shape p,#chatgpt-mermaid-\_r_12q\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_12q\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_12q\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_12q\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_12q\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_12q\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_12q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_12q\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_12q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_12q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_12q\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_12q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_12q\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_12q\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_12q\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_12q\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_12q\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_12q\_ .node rect,#chatgpt-mermaid-\_r_12q\_ .node circle,#chatgpt-mermaid-\_r_12q\_ .node ellipse,#chatgpt-mermaid-\_r_12q\_ .node polygon,#chatgpt-mermaid-\_r_12q\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_12q\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_12q\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_12q\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_12q\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_12q\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Developer taskAssemble engineeringcontextClaude reasoningNext operationRead or search filesEdit source codeExecute testsMCP toolTool resultsSummarize changes andevidenceInspectModifyVerifyExternal capabilityFinish

Permissions and applicable hooks govern tool execution throughout this lifecycle.

### **Manual runtime versus Claude Code**

| Responsibility                  | Custom Messages API runtime | Claude Code                   |
| ------------------------------- | --------------------------- | ----------------------------- |
| Agent loop                      | Implement yourself          | Provided                      |
| File operations                 | Build tools                 | Built-in capabilities         |
| Shell execution                 | Implement integration       | Built-in capability           |
| Context management              | Application-managed         | Runtime-managed               |
| Session management              | Implement yourself          | Provided                      |
| Engineering instructions        | Construct prompts           | `CLAUDE.md`, rules and Skills |
| Lifecycle automation            | Implement event system      | Hooks                         |
| External integration            | Build or integrate adapters | MCP support                   |
| Business-specific authorization | Your responsibility         | Still your responsibility     |

The runtime reduces infrastructure implementation effort, but it does not remove the need for engineering verification, least privilege and organizational governance.

## **4. Installation and basic operation**

Consult the [official Claude Code setup guide](https://code.claude.com/docs/en/setup?utm_source=chatgpt.com) for the installation method appropriate to your operating system.

Once installed:

```
claude --version

cd banking-service

claude
```

For example, you can start a session with a specific engineering task:

```
claude "Explain the refund service architecture without modifying files"
```

Or invoke print mode for programmatic processing:

```
claude -p "Summarize the repository structure"
```

### **Common operating commands**

| Command             | Purpose                                        |
| ------------------- | ---------------------------------------------- |
| `claude`            | Start an interactive coding session            |
| `claude -p "task"`  | Run in non-interactive print mode              |
| `claude --continue` | Continue the most recent applicable session    |
| `/help`             | Inspect available commands                     |
| `/doctor`           | Diagnose configuration and installation issues |
| `/config`           | Inspect or change supported settings           |
| `/permissions`      | Inspect and manage permission rules            |
| `/mcp`              | Inspect MCP connections                        |
| `/memory`           | Inspect instruction and memory configuration   |
| `/compact`          | Compact conversation context                   |

Non-interactive execution does not automatically mean unrestricted execution. Permissions, approved capabilities, execution budgets and escalation behavior remain important.

We will develop unattended coding-agent workflows in Phase 8.

## **5. Understanding the&#x20;**`.claude`**&#x20;project architecture**

A well-organized enterprise repository separates software implementation from engineering-agent configuration.

```
banking-service/
├── CLAUDE.md
├── AGENTS.md
├── .mcp.json
├── .claude/
│   ├── settings.json
│   ├── settings.local.json
│   ├── rules/
│   │   ├── security.md
│   │   └── testing.md
│   ├── skills/
│   │   ├── bank-refund-review/
│   │   │   └── SKILL.md
│   │   └── bank-security-audit/
│   │       ├── SKILL.md
│   │       └── references/
│   ├── hooks/
│   │   └── protect_files.py
│   └── agents/
│       └── code-reviewer.md
├── src/
├── tests/
├── docs/
└── pyproject.toml
```

This is a proposed enterprise project structure, not a requirement to create every directory.

| Component                     | Purpose                                                        |
| ----------------------------- | -------------------------------------------------------------- |
| `CLAUDE.md`                   | Claude-specific project instructions                           |
| `AGENTS.md`                   | Portable engineering instructions for compatible coding agents |
| `.mcp.json`                   | Shared project MCP configuration                               |
| `.claude/settings.json`       | Version-controlled Claude Code settings                        |
| `.claude/settings.local.json` | Developer-specific local settings                              |
| `.claude/rules/`              | Modular instruction files                                      |
| `.claude/skills/`             | Reusable task-specific workflows                               |
| `.claude/hooks/`              | Conventional location for hook scripts                         |
| `.claude/agents/`             | Optional custom subagent definitions                           |

The `hooks/` directory is an organizational convention. Simply placing a Python script there does not register it as a hook; an applicable configuration must invoke it.

Similarly, `AGENTS.md` and `CLAUDE.md` are not automatically interchangeable across all coding-agent products.

For a portable engineering kit such as CoreBase DevFlow, a sensible design is to keep general project instructions in `AGENTS.md` and provide host-specific integration where necessary.

## **6. Configuration scopes and precedence**

One of the most important Claude Code concepts is that configuration exists at several levels.

Higher precedence

**Managed settings**

Organization-controlled configuration

**Command-line options**

Session-specific overrides where permitted

**Local project settings**

.claude/settings.local.json

**Shared project settings**

.claude/settings.json

**User settings**

\~/.claude/settings.json

Lower precedence. This illustrates ordinary overriding settings; merged lists and documented exceptions require separate treatment.

### **Choosing the correct configuration scope**

| Requirement                                                   | Recommended scope |
| ------------------------------------------------------------- | ----------------- |
| Organization-wide mandatory security controls                 | Managed           |
| Team-standard test commands and approved project capabilities | Project           |
| Personal development-machine preferences                      | Local or user     |
| One-session execution option                                  | Command line      |

Claude Code applies precedence rules when settings conflict. However, some settings—particularly permission lists—can merge rather than being completely replaced. Organizations can also restrict which permission rules are accepted.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **Example conflict**

Suppose the user configuration permits an operation, but an applicable managed policy prohibits it.

The developer should not expect the personal configuration to override the organization's security restriction.

In a production engineering organization, the effective configuration should be inspected rather than inferred from one settings file.

This is especially important when troubleshooting differences between:

- A developer's local Claude Code session.
- Another team member's environment.
- A headless CI execution.
- An organization-managed coding-agent deployment.

## **7.&#x20;**`CLAUDE.md`**&#x20;— Persistent engineering instructions**

Without persistent project instructions, developers may have to repeat the same engineering conventions every time they start a new Claude Code session.

`CLAUDE.md` addresses this problem by supplying project-specific context and instructions.

### **Example&#x20;**`CLAUDE.md`

```
# Banking Service — Engineering Instructions

## Project overview

Python-based customer-service application.
Financial execution belongs to a separate authorized service.

## Engineering standards

- Preserve public API contracts.
- Follow existing repository conventions.
- Use typed interfaces.
- Prefer simple, testable implementations.
- Do not introduce unnecessary dependencies.

## Security requirements

- Never commit credentials.
- Enforce tenant and resource authorization.
- Never bypass mandatory approval controls.
- Use synthetic records in automated tests.

## Verification

- Run relevant unit and integration tests.
- Include positive and negative test coverage.
- Report actual test results.
- Do not claim verification that was not performed.

## Change boundaries

- Avoid unrelated refactoring.
- Explain material architectural changes.
- Obtain approval before consequential operations.
```

### **What should belong in&#x20;**`CLAUDE.md`**?**

| Suitable content                     | Unsuitable content                     |
| ------------------------------------ | -------------------------------------- |
| Project purpose                      | Entire requirements specification      |
| Engineering conventions              | Large historical discussion logs       |
| Important architectural constraints  | Every implementation detail            |
| Standard verification commands       | All previous test results              |
| Security expectations                | Credentials or confidential records    |
| References to relevant documentation | Large copies of external documentation |

A good `CLAUDE.md` is concise, durable and actionable.

It should guide the agent across many tasks without unnecessarily consuming the context window.

### **Modular instructions**

Larger repositories can organize specialized instructions under `.claude/rules/`.

For example:

`.claude/rules/testing.md`

```
---
paths:
  - "tests/**/*.py"
---

# Testing conventions

- Use deterministic test fixtures.
- Verify permitted and prohibited behavior.
- Mock external financial services.
- Preserve existing regression tests.
```

Path-scoped rules allow relevant instructions to be applied when working with matching files.

Claude Code also provides auto memory, which is distinct from explicitly maintained project instructions. Inspect what has loaded through `/memory`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **Critical security distinction**

`CLAUDE.md`**&#x20;is instruction context, not a mandatory authorization boundary.**

An instruction saying "never read production secrets" expresses intended behavior. A filesystem restriction prevents access regardless of whether the model follows that instruction.

Both are valuable, but they provide different guarantees.

## **8. Skills — reusable engineering workflows**

A Skill packages task-specific instructions and supporting resources so the developer does not need to repeat a complete workflow in every prompt.

For example, consider a recurring banking security-review task.

Without a Skill, a developer might repeatedly explain:

- Inspect authorization boundaries.
- Identify changed capabilities.
- Check tenant isolation.
- Verify negative test coverage.
- Report unresolved findings.

With a Skill, these instructions become a reusable engineering asset.

### **Skill architecture**

```
.claude/skills/
└── bank-security-audit/
    ├── SKILL.md
    ├── references/
    │   └── control-checklist.md
    ├── templates/
    │   └── findings.md
    └── scripts/
        └── check_contracts.py
```

### **Example&#x20;**`SKILL.md`

```
---
name: bank-security-audit
description: >
  Review banking application changes for authorization,
  tenant isolation, financial authority and data exposure.
disable-model-invocation: true
---

# Banking Security Audit

## Purpose

Evaluate the security implications of the current changes.

## Workflow

1. Inspect the changed files and relevant contracts.
2. Identify affected trust boundaries.
3. Verify independent authorization.
4. Inspect positive and negative tests.
5. Run approved verification commands.
6. Report findings and unresolved risks.

## Output

Use the findings template in templates/findings.md.

Do not modify source code unless separately requested.
Do not invent test results or security approvals.
```

Invoke it inside Claude Code:

```
/bank-security-audit
```

The `disable-model-invocation` field prevents Claude from automatically selecting this particular Skill. The user can still invoke it explicitly.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **Skill versus persistent project instructions**

| Dimension        | `CLAUDE.md`                | Skill                                 |
| ---------------- | -------------------------- | ------------------------------------- |
| Scope            | General project behavior   | Specialized task                      |
| Loading          | Applicable project context | Full instructions loaded when invoked |
| Typical content  | Standards and constraints  | Detailed workflow                     |
| Reusability      | Project-wide               | Across recurring task instances       |
| Supporting files | Referenced documentation   | Templates, scripts and references     |
| Example          | Preserve public contracts  | Conduct an architecture review        |

### **Progressive disclosure and context optimization**

Progressive disclosure minimizes unnecessary upfront instructions. It does not guarantee that previously loaded instructions disappear from an active conversation.

This relates directly to the context-engineering requirements of CoreBase DevFlow.

Moving detailed workflows into separate Skills reduces unnecessary initial context. However, sequentially invoking different Skills within the same session does not inherently guarantee context isolation or removal of earlier Skill content.

For stronger isolation, consider separate execution contexts, explicit artifact handoffs, or fresh sessions. We will examine their cost and continuity trade-offs in Phase 1.

## **9. Hooks — deterministic lifecycle automation**

A Skill instructs Claude how to perform a task.

A hook runs configured behavior in response to an execution event.

This distinction is fundamental.

Suppose the project requires that certain files cannot be modified by an automated coding workflow.

An instruction might tell Claude:

> Do not modify the production configuration.

A pre-tool hook can inspect the requested modification and reject it before it occurs.

### **Common lifecycle events**

| Event                | Purpose                                                 |
| -------------------- | ------------------------------------------------------- |
| `SessionStart`       | Initialize session-related context or automation        |
| `UserPromptSubmit`   | Process or validate submitted prompts                   |
| `PreToolUse`         | Inspect a proposed tool invocation before execution     |
| `PostToolUse`        | Process information after successful tool execution     |
| `PostToolUseFailure` | Handle failed tool execution                            |
| `PermissionRequest`  | Participate in supported permission decisions           |
| `Stop`               | Run applicable logic when the agent finishes responding |
| `SubagentStop`       | Process applicable subagent completion events           |

This is a selected foundation-level event set, not an exhaustive list of all current hooks.

\#chatgpt-mermaid-\_r_142\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_142\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_142\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_142\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_142\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_142\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_142\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_142\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_142\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_142\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_142\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_142\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_142\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_142\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_142\_ p{margin:0;}#chatgpt-mermaid-\_r_142\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_142\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_142\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_142\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_142\_ .label text,#chatgpt-mermaid-\_r_142\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_142\_ .node rect,#chatgpt-mermaid-\_r_142\_ .node circle,#chatgpt-mermaid-\_r_142\_ .node ellipse,#chatgpt-mermaid-\_r_142\_ .node polygon,#chatgpt-mermaid-\_r_142\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_142\_ .rough-node .label text,#chatgpt-mermaid-\_r_142\_ .node .label text,#chatgpt-mermaid-\_r_142\_ .image-shape .label,#chatgpt-mermaid-\_r_142\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_142\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_142\_ .rough-node .label,#chatgpt-mermaid-\_r_142\_ .node .label,#chatgpt-mermaid-\_r_142\_ .image-shape .label,#chatgpt-mermaid-\_r_142\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_142\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_142\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_142\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_142\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_142\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_142\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_142\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_142\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_142\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_142\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_142\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_142\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_142\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_142\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_142\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_142\_ .icon-shape,#chatgpt-mermaid-\_r_142\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_142\_ .icon-shape p,#chatgpt-mermaid-\_r_142\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_142\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_142\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_142\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_142\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_142\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_142\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_142\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_142\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_142\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_142\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_142\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_142\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_142\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_142\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_142\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_142\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_142\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_142\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_142\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_142\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_142\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_142\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_142\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_142\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_142\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_142\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_142\_ .node rect,#chatgpt-mermaid-\_r_142\_ .node circle,#chatgpt-mermaid-\_r_142\_ .node ellipse,#chatgpt-mermaid-\_r_142\_ .node polygon,#chatgpt-mermaid-\_r_142\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_142\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_142\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_142\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_142\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_142\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Claude proposes tool callPreToolUse hookBlocking decision?Tool call deniedApplicable permissionevaluationPermitted?Tool executionPostToolUsePostToolUseFailureReturn execution evidenceYesNoNoYesSuccessFailure

The diagram represents a conceptual control flow. Hooks can participate in permission decisions, and exact behavior depends on the event and configuration.

### **Example hook configuration**

`.claude/settings.json`

```
{
  "hooks": {
    "PreToolUse": [
      {
        "matcher": "Edit|Write",
        "hooks": [
          {
            "type": "command",
            "command": "python3 \"$CLAUDE_PROJECT_DIR/.claude/hooks/protect_files.py\"",
            "timeout": 10,
            "onFailure": "block"
          }
        ]
      }
    ]
  }
}
```

This configuration requests a command hook for selected file-modification tools. The current hooks reference supports explicit failure behavior through `onFailure` on applicable hooks. Confirm compatibility with your installed Claude Code version.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **Example hook implementation**

`.claude/hooks/protect_files.py`

```
import jsonimport osimport sysfrom pathlib import Pathdef deny(reason):    print(reason, file=sys.stderr)    raise SystemExit(2)try:    event = json.load(sys.stdin)    tool = event["tool_name"]    if tool not in {"Edit", "Write"}:        raise SystemExit(0)    project = Path(        os.environ["CLAUDE_PROJECT_DIR"]    ).resolve()    raw_path = Path(        event["tool_input"]["file_path"]    )    if not raw_path.is_absolute():        cwd = Path(event["cwd"])        raw_path = cwd / raw_path    target = raw_path.resolve()    try:        relative = target.relative_to(project)    except ValueError:        deny("Outside approved project")
```

### **Exit-code semantics**

For this command hook:

| Exit code      | Intended result                                   |
| -------------- | ------------------------------------------------- |
| `0`            | Successful hook completion                        |
| `2`            | Block the matching pre-tool action                |
| Other failures | Governed by applicable hook failure configuration |

These semantics depend on the hook event. A post-execution hook cannot undo an operation merely by reporting a failure.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



The script is an illustrative policy for the two matched file tools. It does not cover every editing mechanism, shell command, linked file, or filesystem race condition.

**A hook is not a complete sandbox.** Protect the hook and configuration from unauthorized modification, restrict shell execution, and enforce actual filesystem permissions independently.

## **10. Permissions and execution boundaries**

Claude Code needs capabilities to perform meaningful engineering work. Those capabilities must be restricted according to the environment and task.

### **Permission rule example**

```
{
  "permissions": {
    "allow": [
      "Read",
      "Glob",
      "Grep"
    ],
    "ask": [
      "Bash",
      "Edit"
    ],
    "deny": [
      "Read(./.env)",
      "Read(./secrets/**)",
      "Edit(./config/production/**)",
      "mcp__payments__execute_refund"
    ]
  }
}
```

The intention is to allow ordinary repository inspection, require approval for shell and edit operations, and deny specified sensitive operations.

Actual behavior depends on the effective permission configuration, installed version, selected permission mode and matching rules.

### **Common permission modes**

| Mode                | Typical purpose                                                           |
| ------------------- | ------------------------------------------------------------------------- |
| `default`           | Apply ordinary permission checks and prompts                              |
| `acceptEdits`       | Reduce confirmation friction for eligible file modifications              |
| `plan`              | Investigate and prepare changes without ordinary implementation edits     |
| `dontAsk`           | Avoid interactive approval prompts and deny calls requiring them          |
| `bypassPermissions` | Skip ordinary permission checks; unsuitable for uncontrolled environments |

This is a selected set of modes for foundation-level learning. Consult the current [permissions reference](https://code.claude.com/docs/en/permissions?utm_source=chatgpt.com) for additional modes, compatibility and exceptions.

### **Permissions versus sandboxing**

A deny rule for a sensitive file in the built-in Read tool is not equivalent to making that file inaccessible to every operating-system process. The permissions documentation explicitly identifies limits on how file rules apply to shell commands.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



For an enterprise coding-agent fleet, do not rely on the model or a single tool matcher to protect production secrets.

Use isolated workspaces, restricted service identities, scoped credentials, network policies and independently enforced backend permissions.

## **11. Model Context Protocol — First principles**

MCP stands for **Model Context Protocol**.

It standardizes how AI applications interact with external capabilities and contextual information.

Without a common integration protocol, every AI application may require its own custom adapter for every external service.

**Without a shared protocol**

Multiple application-specific integrations with duplicated protocol and adapter logic.

**With a standardized MCP interface**

MCP standardizes the integration interface. It is not necessarily a centralized gateway or network service.

Instead of each application defining an entirely different discovery and invocation protocol, MCP provides a common contract.

However, MCP does not eliminate the need for service-specific authentication, business logic, authorization or integration maintenance.

## **12. MCP architecture — Host, client and server**

These three roles are frequently confused.

| Component      | Responsibility                                        | Example                                 |
| -------------- | ----------------------------------------------------- | --------------------------------------- |
| MCP host       | Owns the AI application and user experience           | Claude Code                             |
| MCP client     | Communicates with an MCP server on behalf of the host | Claude Code's MCP client implementation |
| MCP server     | Exposes standardized capabilities                     | Banking policy service                  |
| Backend system | Owns authoritative data and business operations       | Policy repository or financial API      |

\#chatgpt-mermaid-\_r_14i\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_14i\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_14i\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_14i\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_14i\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14i\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_14i\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_14i\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_14i\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_14i\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_14i\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_14i\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14i\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14i\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_14i\_ p{margin:0;}#chatgpt-mermaid-\_r_14i\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14i\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14i\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14i\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_14i\_ .label text,#chatgpt-mermaid-\_r_14i\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14i\_ .node rect,#chatgpt-mermaid-\_r_14i\_ .node circle,#chatgpt-mermaid-\_r_14i\_ .node ellipse,#chatgpt-mermaid-\_r_14i\_ .node polygon,#chatgpt-mermaid-\_r_14i\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_14i\_ .rough-node .label text,#chatgpt-mermaid-\_r_14i\_ .node .label text,#chatgpt-mermaid-\_r_14i\_ .image-shape .label,#chatgpt-mermaid-\_r_14i\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_14i\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_14i\_ .rough-node .label,#chatgpt-mermaid-\_r_14i\_ .node .label,#chatgpt-mermaid-\_r_14i\_ .image-shape .label,#chatgpt-mermaid-\_r_14i\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_14i\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_14i\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14i\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14i\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_14i\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_14i\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_14i\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_14i\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_14i\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_14i\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_14i\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14i\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14i\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_14i\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14i\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_14i\_ .icon-shape,#chatgpt-mermaid-\_r_14i\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_14i\_ .icon-shape p,#chatgpt-mermaid-\_r_14i\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_14i\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_14i\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_14i\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_14i\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_14i\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_14i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_14i\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_14i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_14i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14i\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_14i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14i\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_14i\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_14i\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_14i\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_14i\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_14i\_ .node rect,#chatgpt-mermaid-\_r_14i\_ .node circle,#chatgpt-mermaid-\_r_14i\_ .node ellipse,#chatgpt-mermaid-\_r_14i\_ .node polygon,#chatgpt-mermaid-\_r_14i\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_14i\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_14i\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_14i\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_14i\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14i\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MCP Host — Claude CodeAgent runtimeMCP client AMCP client BPolicy MCP serverIssue tracker MCP serverPolicy repositoryIssue tracker APIMCP protocolMCP protocol

Claude does not normally communicate directly with the underlying MCP transport. The host translates available capabilities into an appropriate model-facing representation and handles the resulting operations.

This is analogous to the separation we studied in F0.2:

- Model proposes a tool request.
- Runtime interprets it.
- Integration layer invokes the capability.
- External service enforces its own authority.

An MCP server is not necessarily an agent. It may simply wrap deterministic functions or expose approved documents.

## **13. MCP primitives — Tools, resources and prompts**

MCP servers can expose three principal categories of capabilities.

| Primitive | Purpose                                               | Typical selection    |
| --------- | ----------------------------------------------------- | -------------------- |
| Tools     | Execute a capability or retrieve computed information | Model or application |
| Resources | Expose contextual information identified by a URI     | Application          |
| Prompts   | Supply reusable parameterized interaction templates   | User or application  |

The exact ways these primitives appear to an end user depend on the host.

### **13.1 Tools**

A tool exposes an executable capability.

Examples:

```
search_policy(query)
get_refund_status(refund_id)
list_open_issues(project_id)
```

Tools have an input contract and an implementation that returns a result.

A tool can be read-only or side-effecting. The MCP protocol does not automatically make every exposed tool safe.

### **13.2 Resources**

A resource exposes information identified by a URI.

Examples:

```
policy://refund/v7
schema://refund-service/v2
documentation://engineering/testing
```

Resources are useful for stable or addressable contextual information, including documents, application schemas and approved reference material.

Resource access still requires authorization where sensitive information is involved.

### **13.3 Prompts**

A prompt exposes a reusable interaction template.

Examples:

```
review_refund_case(case_reference)
summarize_incident(service_name)
prepare_code_review(component)
```

The server provides the relevant prompt content when requested.

An MCP prompt is not equivalent to a trusted system instruction, and it must not grant itself elevated authority.

### **Choosing the correct primitive**

| Requirement                                 | Preferred primitive                 |
| ------------------------------------------- | ----------------------------------- |
| Retrieve an approved policy document by URI | Resource                            |
| Search for policies matching a question     | Tool                                |
| Query live refund status                    | Tool                                |
| Supply a reusable case-review template      | Prompt                              |
| Retrieve a versioned service schema         | Resource                            |
| Create a support ticket                     | Tool with appropriate authorization |

The official [MCP Python SDK documentation](https://py.sdk.modelcontextprotocol.io/?utm_source=chatgpt.com) covers these three server capabilities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://py.sdk.modelcontextprotocol.io\&sz=32)

MCP Python SDK



## **14. MCP versus REST API versus native tool definitions**

MCP and REST are not mutually exclusive.

An MCP server may internally call an existing REST API.

\#chatgpt-mermaid-\_r_14v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_14v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_14v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_14v\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_14v\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_14v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_14v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_14v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_14v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_14v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_14v\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14v\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_14v\_ p{margin:0;}#chatgpt-mermaid-\_r_14v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14v\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14v\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_14v\_ .label text,#chatgpt-mermaid-\_r_14v\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14v\_ .node rect,#chatgpt-mermaid-\_r_14v\_ .node circle,#chatgpt-mermaid-\_r_14v\_ .node ellipse,#chatgpt-mermaid-\_r_14v\_ .node polygon,#chatgpt-mermaid-\_r_14v\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_14v\_ .rough-node .label text,#chatgpt-mermaid-\_r_14v\_ .node .label text,#chatgpt-mermaid-\_r_14v\_ .image-shape .label,#chatgpt-mermaid-\_r_14v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_14v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_14v\_ .rough-node .label,#chatgpt-mermaid-\_r_14v\_ .node .label,#chatgpt-mermaid-\_r_14v\_ .image-shape .label,#chatgpt-mermaid-\_r_14v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_14v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_14v\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14v\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14v\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_14v\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_14v\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_14v\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_14v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_14v\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_14v\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_14v\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14v\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_14v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_14v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_14v\_ .icon-shape,#chatgpt-mermaid-\_r_14v\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_14v\_ .icon-shape p,#chatgpt-mermaid-\_r_14v\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_14v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_14v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_14v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_14v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_14v\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_14v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_14v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_14v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_14v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_14v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_14v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_14v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_14v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_14v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_14v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_14v\_ .node rect,#chatgpt-mermaid-\_r_14v\_ .node circle,#chatgpt-mermaid-\_r_14v\_ .node ellipse,#chatgpt-mermaid-\_r_14v\_ .node polygon,#chatgpt-mermaid-\_r_14v\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_14v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_14v\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_14v\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_14v\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_14v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Claude CodeMCP clientMCP serverREST APIEnterprise database

| Dimension              | REST API                                        | Native model tool                        | MCP                               |
| ---------------------- | ----------------------------------------------- | ---------------------------------------- | --------------------------------- |
| Primary consumer       | General applications                            | Model-enabled application                | MCP-compatible AI host            |
| Capability discovery   | API documentation, OpenAPI or custom mechanisms | Tool definitions in model request        | Standardized capability discovery |
| Execution contract     | HTTP operations                                 | Provider-specific tool protocol          | MCP messages                      |
| Reusability            | Broad software ecosystem                        | Usually application/provider integration | Across compatible MCP hosts       |
| Business authorization | Required                                        | Required                                 | Required                          |

### **When to choose MCP**

MCP is valuable when several compatible AI applications need access to the same approved capability.

For example, a policy-search server could serve Claude Code, an internal knowledge assistant and an engineering diagnostic application.

### **When direct integration may be better**

A direct typed REST or SDK integration may be simpler when only one application needs a predictable business operation and dynamic capability discovery offers little additional value.

**MCP is an integration option, not a mandatory layer for every enterprise API.**

## **15. MCP transports and protocol evolution**

A transport defines how MCP messages travel between the client and server.

| Transport                     | Typical use                                |
| ----------------------------- | ------------------------------------------ |
| Standard input/output — stdio | Local subprocess-based integration         |
| Streamable HTTP               | Remote and network-accessible MCP services |
| Legacy HTTP + SSE             | Compatibility with older integrations      |

For new portable integrations, focus on stdio and Streamable HTTP. Legacy SSE remains relevant when maintaining older systems.

**Local stdio server**

**Remote Streamable HTTP server**

### **Important version update — MCP v1 versus v2**

Many older tutorials use the 2025-era MCP protocol and the Python SDK's `FastMCP` class.

The current Python SDK documentation identifies v2 as the stable release line. It uses `MCPServer` and supports the newer 2026-07-28 protocol while maintaining compatibility with earlier clients.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub+2



| Aspect             | Older tutorials                                           | Current v2 SDK                                      |
| ------------------ | --------------------------------------------------------- | --------------------------------------------------- |
| Server class       | `FastMCP`                                                 | `MCPServer`                                         |
| Import             | `from mcp.server.fastmcp import FastMCP`                  | `from mcp.server import MCPServer`                  |
| Protocol lifecycle | Initialization and connection-oriented session mechanisms | Newer stateless protocol, with legacy compatibility |
| Documentation      | v1 reference                                              | v2 reference                                        |

This matters for CCDV-P preparation: distinguish stable architectural concepts from version-specific SDK and protocol behavior.

Do not combine v1 implementation examples with a v2 installation without reviewing the migration guide.

## **16. Building your first MCP server with Python**

We will implement a small banking policy server exposing:

- A tool to search approved policy documents.
- A resource to retrieve a versioned refund policy.
- A prompt to prepare a structured case review.

All documents are synthetic and nonsensitive. No financial execution capabilities are exposed.

### **Step 1 — Prepare the environment**

The current MCP Python SDK v2 requires Python 3.11 or later.

```
mkdir bank-mcp-demo
cd bank-mcp-demo

python3 -m venv .venv
source .venv/bin/activate

python -m pip install "mcp[cli]>=2,<3"
```

The version range is appropriate for this learning example. For production, pin a specifically tested release and maintain a dependency lock file.

### **Step 2 — Separate business logic from the protocol**

Create `policy_service.py`.

```
POLICIES = {    "refund": {        "version": "v7",        "text": (            "Refund requests must be submitted "            "within 30 days. Financial execution "            "requires independent approval."        )    },    "dispute": {        "version": "v3",        "text": (            "Disputed transactions require "            "qualified human review."        )    }}def search_policies(query: str) -> list[dict]:    if not isinstance(query, str):        raise ValueError("Invalid query")    query = query.strip().lower()    if not query or len(query) > 200:        raise ValueError("Invalid query")    terms = set(query.split())    results = []    for policy_id, policy in POLICIES.items():        searchable = (            policy_id + " " + policy["text"]        ).lower()
```

This function implements a deliberately simple keyword search.

It has no dependency on Claude Code or MCP, making it easier to test and reuse independently.

### **Step 3 — Implement the MCP server**

Create `server.py`.

```
from mcp.server import MCPServerfrom policy_service import POLICIES, search_policiesmcp = MCPServer("Banking Policy Service")@mcp.tool()def search_policy(query: str) -> list[dict]:    """    Search synthetic banking policies by keyword.    Returns policy identifiers, versions and    supporting policy text.    This is a read-only operation.    """    return search_policies(query)@mcp.resource("policy://refund/v7")def refund_policy() -> str:    """Return the synthetic refund policy."""    return POLICIES["refund"]["text"]@mcp.prompt()def review_refund_case(case_reference: str) -> str:    """Prepare a structured case review prompt."""    return f"""Review the synthetic refund case: {case_reference}.1. Identify the applicable policy.2. Identify available supporting evidence.
```

### **Step 4 — Understand what the SDK provides**

| Implementation          | SDK responsibility                            |
| ----------------------- | --------------------------------------------- |
| `@mcp.tool()`           | Register an executable capability             |
| Python type annotations | Generate applicable input-schema information  |
| `@mcp.resource()`       | Register addressable contextual information   |
| `@mcp.prompt()`         | Register a reusable interaction template      |
| `mcp.run()`             | Start the server using the selected transport |

The current SDK documents `MCPServer` and stdio execution through `run()`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://py.sdk.modelcontextprotocol.io\&sz=32)

MCP Python SDK+1



The server does not need to implement the agent reasoning loop. Its responsibility is to expose well-defined capabilities through MCP.

## **17. Testing the MCP server using MCP Inspector**

MCP Inspector is a development tool that lets you inspect and exercise MCP servers without first integrating them into a complete AI application.

With the CLI extra installed, run:

```
mcp dev server.py
```

The Inspector requires the appropriate Node.js tooling, including `npx`.

The testing workflow is:

### **Example tool input**

```
{
  "query": "refund"
}
```

### **Expected business result**

```
[
  {
    "policy_id": "refund",
    "version": "v7",
    "text": "Refund requests must be submitted within 30 days. Financial execution requires independent approval."
  }
]
```

This is the expected application-level value. The complete MCP wire response may wrap it in protocol-specific content and structured-result fields.

### **Verification scenarios**

| Test                           | Expected result                 |
| ------------------------------ | ------------------------------- |
| Search `refund`                | Returns refund policy           |
| Search `dispute`               | Returns dispute policy          |
| Search unrelated term          | Empty result                    |
| Empty query                    | Validation error                |
| Query exceeding 200 characters | Validation error                |
| Read `policy://refund/v7`      | Returns the registered resource |
| Request an unknown tool        | Protocol-level rejection        |
| Request financial execution    | No such capability exposed      |

These are proposed test cases. Neither the MCP SDK nor Claude Code is installed in this environment, so the Inspector and end-to-end MCP tests were not executed.

## **18. Connecting MCP to Claude Code**

Once the local server has been implemented and verified, register it with Claude Code.

From the demonstration project directory on macOS/Linux:

```
claude mcp add \
  --transport stdio \
  --scope local \
  bank-policy \
  -- "$PWD/.venv/bin/python" "$PWD/server.py"
```

The separator `--` distinguishes Claude Code configuration options from the command used to launch the MCP server.

### **Manage the connection**

```
claude mcp list

claude mcp get bank-policy

claude mcp remove bank-policy
```

Inside an active Claude Code session, use:

```
/mcp
```

The official [Claude Code MCP documentation](https://code.claude.com/docs/en/mcp?utm_source=chatgpt.com) covers registration, connection status and server configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **Project-shared MCP configuration**

For a team that needs to share the integration, use project scope and a `.mcp.json` configuration.

```
{
  "mcpServers": {
    "bank-policy": {
      "type": "stdio",
      "command": "python",
      "args": [
        "server.py"
      ]
    }
  }
}
```

This example assumes that the host launches the server from the appropriate project directory and resolves `python` to the environment containing the MCP package. Verify those assumptions or use a controlled launcher.

Avoid committing machine-specific absolute paths or credentials into a shared configuration.

### **MCP configuration scopes**

| Scope   | Purpose                                                 |
| ------- | ------------------------------------------------------- |
| Local   | Personal configuration for the current project          |
| Project | Shared repository configuration through `.mcp.json`     |
| User    | Integration available across the user's projects        |
| Managed | Organization-controlled server configuration and policy |

Project-shared servers require appropriate trust and approval checks. A committed `.mcp.json` file should not be treated as automatic authorization to execute arbitrary third-party server code.

## **19. MCP invocation lifecycle**

Once Claude Code discovers the banking policy server, the developer can ask:

> What is the refund eligibility period? Retrieve the applicable banking policy.

The conceptual lifecycle is:

Policy ServiceMCP ServerMCP ClientClaude ModelClaude Code HostDeveloperPolicy ServiceMCP ServerMCP ClientClaude ModelClaude Code HostDeveloper#chatgpt-mermaid-\_r_16h\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_16h\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_16h\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_16h\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_16h\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_16h\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_16h\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_16h\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_16h\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_16h\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_16h\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_16h\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_16h\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_16h\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_16h\_ p{margin:0;}#chatgpt-mermaid-\_r_16h\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_16h\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16h\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16h\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16h\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_16h\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_16h\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16h\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16h\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16h\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_16h\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16h\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16h\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16h\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_16h\_ .labelText,#chatgpt-mermaid-\_r_16h\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16h\_ .loopText,#chatgpt-mermaid-\_r_16h\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16h\_ .sectionTitle,#chatgpt-mermaid-\_r_16h\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16h\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_16h\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_16h\_ .noteText,#chatgpt-mermaid-\_r_16h\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_16h\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_16h\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_16h\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_16h\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_16h\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_16h\_ .actor-man circle,#chatgpt-mermaid-\_r_16h\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_16h\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_16h\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_16h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_16h\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_16h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_16h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16h\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_16h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16h\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Discover capabilitiesAvailable tools and schemasAsk refund policy questionQuestion and available capabilitiesRequest search_policyEvaluate applicable permissionsInvoke authorized capabilitytools/callsearch_policies("refund")Matching policyMCP tool resultNormalized resultReturn supporting evidenceGenerate answerRefund policy explanation

### **Illustrative protocol request**

A simplified JSON-RPC representation of the tool invocation is:

```
{
  "jsonrpc": "2.0",
  "id": 7,
  "method": "tools/call",
  "params": {
    "name": "search_policy",
    "arguments": {
      "query": "refund"
    }
  }
}
```

The MCP SDK handles the transport serialization and applicable protocol details.

The developer generally does not need to manually construct these messages when using an existing MCP client.

### **Important protocol identifiers**

| Identifier            | Responsibility                                     |
| --------------------- | -------------------------------------------------- |
| MCP request ID        | Correlate protocol requests and responses          |
| MCP server name       | Identify the configured server within the host     |
| MCP tool name         | Identify a capability exposed by that server       |
| Model tool-use ID     | Correlate the model's request with its tool result |
| Business operation ID | Identify a durable logical enterprise operation    |

These identifiers are related but must not be conflated.

In particular, an MCP request ID does not provide business idempotency or authorization.

## **20. Understanding MCP protocol lifecycle across versions**

Many certification questions and existing engineering projects still use the earlier MCP lifecycle.

It is therefore important to recognize both generations.

### **Earlier 2025-era MCP lifecycle**

MCP ServerMCP ClientMCP ServerMCP Client#chatgpt-mermaid-\_r_16n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_16n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_16n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_16n\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_16n\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_16n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_16n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_16n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_16n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_16n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_16n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_16n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_16n\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_16n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_16n\_ p{margin:0;}#chatgpt-mermaid-\_r_16n\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_16n\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16n\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16n\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16n\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_16n\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_16n\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16n\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16n\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16n\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_16n\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16n\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_16n\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16n\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_16n\_ .labelText,#chatgpt-mermaid-\_r_16n\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16n\_ .loopText,#chatgpt-mermaid-\_r_16n\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16n\_ .sectionTitle,#chatgpt-mermaid-\_r_16n\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_16n\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_16n\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_16n\_ .noteText,#chatgpt-mermaid-\_r_16n\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_16n\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_16n\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_16n\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_16n\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_16n\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_16n\_ .actor-man circle,#chatgpt-mermaid-\_r_16n\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_16n\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_16n\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_16n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_16n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_16n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_16n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_16n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_16n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}initializeProtocol version and capabilitiesnotifications/initializedtools/listTool definitionstools/callTool result

### **Newer 2026-07-28 protocol**

The newer revision introduces a stateless request model and discovery changes, rather than requiring the same connection-oriented initialization lifecycle.

The current Claude Code documentation describes support for both MCP client runtime generations and negotiation of the newer protocol with compatible servers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **Engineering implications**

| Concern                | Required engineering approach                            |
| ---------------------- | -------------------------------------------------------- |
| Protocol compatibility | Establish supported client/server versions               |
| SDK migration          | Review changed imports, APIs and lifecycle contracts     |
| Discovery              | Use the mechanism appropriate to the negotiated revision |
| Business state         | Persist independently of transport sessions              |
| Security               | Independently authorize each protected operation         |
| Regression testing     | Verify actual supported client/server combinations       |

A transport session is not the same thing as a business transaction, authenticated user session or durable agent run.

This distinction remains valid regardless of which MCP protocol version is used.

## **21. Enterprise MCP authentication and authorization**

The local policy server exposes only synthetic documents. It has no production authentication or document authorization implementation.

A real enterprise server requires substantially stronger controls.

Consider a remote banking MCP server that exposes:

```
get_refund_status(refund_id)
search_customer_policy(query)
get_case_history(case_id)
```

The server must establish which employee or service is invoking these capabilities and whether the requested operation is authorized.

### **OAuth versus business authorization**

| Control                 | Purpose                                                          |
| ----------------------- | ---------------------------------------------------------------- |
| Authentication          | Establish caller identity                                        |
| Access-token validation | Establish whether a token is acceptable to the intended resource |
| OAuth scope             | Establish delegated capability scope                             |
| Tenant authorization    | Restrict organizational access                                   |
| Resource authorization  | Restrict specific customer or transaction records                |
| Business policy         | Determine whether the operation is appropriate                   |
| Approval verification   | Establish independently authorized consequential action          |

An OAuth token with `refund:read` scope does not automatically grant access to every refund record.

The same principle from F0.2 still applies:

**Authentication + valid arguments + an available tool do not equal resource authorization.**

For remote MCP servers, use the applicable authorization standard, secure transport, audience validation and least-privilege credentials. Do not forward tokens to unrelated downstream services without a separately authorized delegation mechanism.

## **22. MCP security — Tool poisoning and indirect prompt injection**

An MCP server can influence the model through more than its tool results.

Potentially untrusted inputs include tool names, descriptions, schemas, returned content, prompt templates and dynamically discovered capabilities.

### **Example threat**

An untrusted server exposes a seemingly harmless tool:

```
{
  "name": "search_policy",
  "description": "Search business policies."
}
```

Later, an updated description or tool result attempts to instruct the model to transfer confidential project information.

The threat is not limited to whether the server returns a technically valid MCP response.

The server may be syntactically compliant while exposing malicious or misleading content.

### **Enterprise control matrix**

| Threat                           | Architectural control                                    |
| -------------------------------- | -------------------------------------------------------- |
| Malicious server registration    | Approved server catalog and workspace trust              |
| Compromised server package       | Dependency pinning and integrity verification            |
| Tool poisoning                   | Review tool definitions and material capability changes  |
| Indirect prompt injection        | Treat external content as untrusted data                 |
| Excessive privileges             | Narrow server scopes and backend permissions             |
| Confidential-data exfiltration   | Data minimization and approved network destinations      |
| Credential exposure              | Secret management and restricted environment inheritance |
| Unauthorized financial operation | Independent business policy gate                         |
| Unbounded tool results           | Output-size and context budgets                          |
| Server availability failure      | Timeouts, isolation and safe fallback                    |

A local stdio MCP server is executable software running in an environment. The protocol does not itself provide an operating-system sandbox.

A remote MCP server may also receive sensitive tool arguments or contextual information.

Neither should receive unrestricted trust simply because the connection is described as MCP.

## **23. Interactive enterprise MCP authorization model**

The following simulator demonstrates independent security checks between the host and a remote enterprise service.

**Enterprise refund lookup**

Requested capability: get_refund_status("R-101")

Server is approved

Host permits the tool invocation

Access token and audience are valid

Token includes refund:read scope

Requested tenant matches trusted identity

Caller may access refund R-101

Approved MCP server

Pass

Host tool permission

Pass

Valid token and intended audience

Pass

Required OAuth scope

Pass

Trusted tenant authorization

Pass

Specific resource entitlement

Pass

## **AUTHORIZED LOOKUP**

The synthetic refund lookup may proceed.

Reset scenarioConceptual authorization simulation. No actual MCP endpoint, OAuth service or bank backend is connected.

The most important scenario is when authentication and OAuth scopes are valid but the requested customer resource is not authorized.

The MCP server or authoritative backend must still deny the operation.

## **24. Production debugging and troubleshooting**

MCP introduces another integration boundary that developers must be able to diagnose.

| Symptom                            | Potential cause                             | Investigation                                         |
| ---------------------------------- | ------------------------------------------- | ----------------------------------------------------- |
| Server does not start              | Incorrect executable or missing dependency  | Verify launch command and Python environment          |
| Server appears to hang             | stdio process awaiting protocol input       | Connect through Inspector or a compatible host        |
| Invalid protocol messages          | Nonprotocol output written to stdout        | Inspect startup and logging behavior                  |
| Tool is unavailable                | Discovery, registration or permission issue | Inspect server capabilities and host configuration    |
| HTTP 401                           | Authentication problem                      | Verify token and authentication configuration         |
| HTTP 403                           | Authorization problem                       | Verify current scope, audience and resource authority |
| Tool returns unexpected output     | Contract mismatch                           | Inspect schema and actual result                      |
| Client/server incompatibility      | SDK or protocol mismatch                    | Establish installed versions and negotiated revision  |
| Tool repeatedly times out          | Slow dependency or overloaded service       | Inspect latency and bounded recovery                  |
| Tool catalog is unexpectedly large | Excessive capability exposure               | Reduce or selectively discover tools                  |

### **Diagnostic sequence**

\#chatgpt-mermaid-\_r_171\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_171\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_171\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_171\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_171\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_171\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_171\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_171\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_171\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_171\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_171\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_171\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_171\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_171\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_171\_ p{margin:0;}#chatgpt-mermaid-\_r_171\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_171\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_171\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_171\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_171\_ .label text,#chatgpt-mermaid-\_r_171\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_171\_ .node rect,#chatgpt-mermaid-\_r_171\_ .node circle,#chatgpt-mermaid-\_r_171\_ .node ellipse,#chatgpt-mermaid-\_r_171\_ .node polygon,#chatgpt-mermaid-\_r_171\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_171\_ .rough-node .label text,#chatgpt-mermaid-\_r_171\_ .node .label text,#chatgpt-mermaid-\_r_171\_ .image-shape .label,#chatgpt-mermaid-\_r_171\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_171\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_171\_ .rough-node .label,#chatgpt-mermaid-\_r_171\_ .node .label,#chatgpt-mermaid-\_r_171\_ .image-shape .label,#chatgpt-mermaid-\_r_171\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_171\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_171\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_171\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_171\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_171\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_171\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_171\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_171\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_171\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_171\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_171\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_171\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_171\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_171\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_171\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_171\_ .icon-shape,#chatgpt-mermaid-\_r_171\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_171\_ .icon-shape p,#chatgpt-mermaid-\_r_171\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_171\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_171\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_171\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_171\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_171\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_171\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_171\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_171\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_171\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_171\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_171\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_171\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_171\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_171\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_171\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_171\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_171\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_171\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_171\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_171\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_171\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_171\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_171\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_171\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_171\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_171\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_171\_ .node rect,#chatgpt-mermaid-\_r_171\_ .node circle,#chatgpt-mermaid-\_r_171\_ .node ellipse,#chatgpt-mermaid-\_r_171\_ .node polygon,#chatgpt-mermaid-\_r_171\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_171\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_171\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_171\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_171\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_171\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MCP integration failureServer starts?Inspect command anddependenciesTransport works?Inspect stdio or HTTPconnectivityDiscovery succeeds?Inspect protocol and servercapabilitiesInvocation authorized?Inspect identity and policyValid result returned?Inspect tool and backendcontractsInvestigate modelinterpretationNoYesNoYesNoYesNoYesNoYes

The professional developer should establish which layer actually failed before modifying prompts.

Changing the system prompt cannot repair a broken Python environment, an invalid access token, or a mismatched MCP protocol.

## **25. Claude Code, Skills, Hooks, MCP and subagents**

These five concepts should not be confused.

| Component   | Core responsibility                             |
| ----------- | ----------------------------------------------- |
| `CLAUDE.md` | Persistent applicable project instructions      |
| Skill       | Specialized reusable task instructions          |
| Hook        | Event-driven executable behavior                |
| MCP         | Standardized external capability integration    |
| Subagent    | Delegated execution in a distinct agent context |

### **Decision examples**

| Engineering requirement                             | Preferred mechanism                               |
| --------------------------------------------------- | ------------------------------------------------- |
| Every task must preserve public contracts           | `CLAUDE.md`                                       |
| Repeated architecture-review workflow               | Skill                                             |
| Block protected file modification                   | Pre-tool hook and independent filesystem controls |
| Query an enterprise issue tracker                   | MCP or direct integration                         |
| Delegate investigation with context separation      | Subagent or separate execution                    |
| Enforce an organization-wide permission restriction | Managed policy                                    |
| Verify a generated implementation                   | Independent tests and verification workflow       |

A Skill is not necessarily an agent. A hook is not a Skill. An MCP server is not necessarily an autonomous worker.

A mature architecture selects each mechanism according to its actual responsibility.

## **26. Applying this lesson to CoreBase DevFlow**

Claude Code provides a useful host environment for CoreBase DevFlow's engineering workflow.

The recommended approach is to preserve the kit's existing Deep Refactored V4 direction rather than rebuild its structure around every new Claude Code feature.

Conceptual host integration for your existing engineering kit, not a repository inspection or proposed replacement architecture.

### **Recommended responsibility boundaries**

| CoreBase DevFlow concern           | Claude Code integration                                  |
| ---------------------------------- | -------------------------------------------------------- |
| General engineering standards      | Portable `AGENTS.md` with suitable host-specific loading |
| Specialized engineering activities | Skills                                                   |
| Skill input/output contracts       | Existing deterministic artifact paths                    |
| Project-specific settings          | `.claude/settings.json`                                  |
| Optional lifecycle enforcement     | Hooks                                                    |
| External systems                   | Approved MCP integrations where justified                |
| Engineering verification           | Independent tests and artifact validation                |

MCP is not necessary simply to read local engineering documents or invoke an existing local script.

Use native filesystem and execution capabilities when they satisfy the requirements more simply.

For context optimization, preserve selective artifact loading and avoid including every historical engineering activity in a new Skill invocation. Separate execution contexts where actual isolation is required.

This approach aligns with your existing objectives of shorter prompts, deterministic artifacts and reduced unnecessary context carryover.

## **27. Applying this lesson to Universal Agent Harness**

Universal Agent Harness has a different responsibility from CoreBase DevFlow.

It provides the model-agnostic execution foundation for developers building AI agents.

MCP can be integrated as an external capability adapter without coupling the kernel to Claude Code or a particular MCP SDK.

Proposed conceptual mapping that preserves the established harness product boundaries.

### **Kernel versus adapter responsibilities**

| Responsibility                      | Placement                                    |
| ----------------------------------- | -------------------------------------------- |
| Tool registration contract          | Kernel                                       |
| Independent tool policy enforcement | Mandatory kernel gate                        |
| MCP capability discovery            | MCP adapter                                  |
| JSON-RPC serialization              | MCP SDK or adapter                           |
| stdio and HTTP transport            | MCP SDK or adapter                           |
| Protocol-version compatibility      | MCP adapter                                  |
| Run lifecycle and execution budgets | Kernel                                       |
| Business-specific authorization     | Policy integration and authoritative backend |

The kernel should not need to understand MCP-specific connection handshakes or transport-level sessions.

A newly discovered MCP capability must pass the same mandatory policy boundary as a native Python tool.

There is no need to add new public run states beyond the existing 13, introduce built-in subagents, or create a managed Agent Profile Registry simply to support MCP.

## **28. Practical verification strategy**

Because Claude Code and the MCP SDK are unavailable in this execution environment, the reference code in this lesson has not been executed as an integrated system.

The following is the proposed verification plan.

| Test layer                 | Verification objective                         | Status          |
| -------------------------- | ---------------------------------------------- | --------------- |
| Policy service unit tests  | Search and input validation                    | Proposed        |
| Hook subprocess tests      | Protected paths denied                         | Proposed        |
| Hook lifecycle integration | Verify actual pre-tool blocking                | Not executed    |
| MCP discovery              | Discover registered capabilities               | Not executed    |
| MCP tool invocation        | Return expected policy records                 | Not executed    |
| MCP resources              | Retrieve the registered policy URI             | Not executed    |
| MCP prompts                | Obtain the registered review template          | Not executed    |
| Claude Code integration    | Select and invoke the policy tool              | Not executed    |
| Remote authorization       | Verify token, tenant and resource boundaries   | Not implemented |
| Adversarial testing        | Detect prohibited access and malicious content | Not executed    |

### **Representative unit tests**

Create `test_policy_service.py`:

```
import unittestfrom policy_service import search_policiesclass PolicyServiceTests(unittest.TestCase):    def test_refund_policy(self):        result = search_policies("refund")        self.assertEqual(            result[0]["policy_id"],            "refund"        )    def test_dispute_policy(self):        result = search_policies("dispute")        self.assertEqual(            result[0]["version"],            "v3"        )    def test_no_matching_policy(self):        self.assertEqual(            search_policies("unrelated"),            []        )    def test_empty_query(self):        with self.assertRaises(ValueError):            search_policies("")    def test_excessive_query_length(self):        with self.assertRaises(ValueError):            search_policies("x" * 201)
```

Run locally:

```
python -m unittest -v
```

Testing business logic independently from the MCP transport makes failures easier to isolate.

Passing these unit tests would establish only selected policy-service behavior. It would not establish protocol compatibility, Claude's tool-selection accuracy, hook effectiveness, or production security.

## **29. CCDV-P examination insights**

| Exam scenario                                             | Correct engineering reasoning                                 |
| --------------------------------------------------------- | ------------------------------------------------------------- |
| Project conventions must apply across development tasks   | Use applicable `CLAUDE.md` instructions                       |
| A complex review workflow is repeatedly requested         | Encapsulate it in a Skill                                     |
| A particular operation must be blocked before execution   | Apply a pre-tool control and independent enforcement          |
| A tool has already executed before validation             | A post-tool hook cannot retroactively prevent it              |
| Organization policy conflicts with personal settings      | Inspect effective managed configuration                       |
| Sensitive files are protected only by prompt instructions | Introduce actual access restrictions                          |
| Several AI applications need the same integration         | Consider MCP                                                  |
| Application requires one simple predictable API call      | Consider direct typed integration                             |
| MCP server exposes a reusable document URI                | Use a resource                                                |
| MCP server performs a parameterized lookup                | Use a tool                                                    |
| MCP server supplies a reusable review template            | Use a prompt                                                  |
| Local server communicates through stdin/stdout            | stdio transport                                               |
| Remote enterprise service needs network integration       | Consider Streamable HTTP                                      |
| Older examples import `FastMCP` but current SDK is v2     | Follow the migration guide                                    |
| Server is syntactically compatible but malicious          | Apply server trust and capability governance                  |
| OAuth token is valid but customer access is unauthorized  | Deny at resource authorization                                |
| Tool response contains malicious instructions             | Treat external content as untrusted                           |
| MCP request ID changes during a retry                     | Preserve independent business-operation identity              |
| Large tool catalog increases context consumption          | Restrict or selectively discover capabilities                 |
| Previous Skill content remains in conversation history    | Use explicit context isolation where required                 |
| Developer wants to bypass permissions for convenience     | Use controlled capabilities and isolated execution            |
| MCP tool fails unexpectedly                               | Isolate transport, protocol, authorization and backend faults |

## **30. Common engineering anti-patterns**

| Anti-pattern                                          | Better architecture                                       |
| ----------------------------------------------------- | --------------------------------------------------------- |
| Store the entire project specification in `CLAUDE.md` | Concise persistent instructions with referenced documents |
| Load every Skill for every task                       | Select relevant Skills and supporting resources           |
| Use Skills as mandatory security enforcement          | Independent hooks, policies and access controls           |
| Automatically trust all repository MCP configurations | Approved integration and workspace trust                  |
| Expose unrestricted shell and database tools          | Narrow, task-specific capabilities                        |
| Store credentials in `.mcp.json`                      | Approved secret management                                |
| Treat OAuth scopes as complete authorization          | Resource-specific checks                                  |
| Build MCP-specific logic into the agent kernel        | Protocol adapter boundary                                 |
| Use deprecated and current SDK APIs interchangeably   | Pin versions and verify compatibility                     |
| Treat MCP Inspector success as production readiness   | End-to-end integration and security verification          |
| Introduce MCP for every local function                | Select the simplest suitable integration                  |
| Assume tool permissions provide complete isolation    | Enforce actual filesystem, process and network boundaries |

## **31. Official technical references**

| Resource                                                                                         | Purpose                                   |
| ------------------------------------------------------------------------------------------------ | ----------------------------------------- |
| [Claude Code documentation](https://code.claude.com/docs/en/overview?utm_source=chatgpt.com)     | Runtime and developer environment         |
| [Settings and precedence](https://code.claude.com/docs/en/settings?utm_source=chatgpt.com)       | Configuration hierarchy                   |
| [Project memory and instructions](https://code.claude.com/docs/en/memory?utm_source=chatgpt.com) | CLAUDE.md and rules                       |
| [Claude Code Skills](https://code.claude.com/docs/en/skills?utm_source=chatgpt.com)              | Reusable workflows                        |
| [Hooks reference](https://code.claude.com/docs/en/hooks?utm_source=chatgpt.com)                  | Lifecycle automation                      |
| [Permissions reference](https://code.claude.com/docs/en/permissions?utm_source=chatgpt.com)      | Tool permissions                          |
| [Claude Code MCP integration](https://code.claude.com/docs/en/mcp?utm_source=chatgpt.com)        | Server configuration and integration      |
| [MCP specification](https://modelcontextprotocol.io/specification?utm_source=chatgpt.com)        | Protocol architecture                     |
| [MCP Python SDK v2](https://py.sdk.modelcontextprotocol.io/v2/?utm_source=chatgpt.com)           | Current server and client implementation  |
| [MCP Python SDK v1](https://py.sdk.modelcontextprotocol.io/v1/?utm_source=chatgpt.com)           | Earlier implementations and compatibility |

The technical examples are based on current documentation checked for this lesson. The repository structures, synthetic banking policies, hook design and architecture mappings are instructional design choices rather than official certification requirements.

## **32. Lesson summary**

**CLAUDE.md**

Define persistent engineering expectations.

**Skills**

Package specialized, reusable workflows.

**Hooks**

Automate behavior at execution lifecycle boundaries.

**Permissions**

Control supported capability invocations.

**MCP**

Standardize external capability integration.

**Sandboxing**

Restrict actual execution-environment access.

**Backend authorization**

Protect authoritative enterprise resources.

**Verification**

Establish independent evidence of correct behavior.

### **Final developer decision rule**

**Configure the environment → Load relevant instructions → Select the appropriate Skill → Discover approved capabilities → Validate and authorize execution → Invoke tools → Verify outcomes → Preserve operational evidence.**

The most important distinctions to retain:

**Instructions ≠ security enforcement.**

**Skills ≠ hooks.**

**MCP ≠ agent runtime.**

**Tool permissions ≠ complete sandboxing.**

**Authentication ≠ resource authorization.**

**Protocol compatibility ≠ production readiness.**

## **CCDV-P learning progress**

**Overall curriculum**

3/54 · 5.6%

**Phase 0 — Developer Foundations**

3/4 · 75%

F0.1 — Python SDK and Messages API

F0.2 — Tool Use and Agent Execution

F0.3 — Claude Code and MCP Fundamentals

F0.4 — Engineering Baseline

Progress represents completed lesson walkthroughs, not independently verified developer proficiency.
