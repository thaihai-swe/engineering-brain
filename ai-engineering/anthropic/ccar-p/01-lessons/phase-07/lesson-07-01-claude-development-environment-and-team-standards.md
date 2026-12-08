---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lesson 7.1 — Claude Development Environment and Team Standards

Phase 7 · Week 14 · Developer Productivity & Operational Enablement · Deep Dive

## 1. Objectives and scope

Canonical source: `ccar-p-certification-coach-dec7-2026.zip`, `professional-roadmap.md`, Lesson 7.1. Objectives: 7.1.1 shared configurations, permission scopes and CLAUDE.md; 7.1.2 hooks, MCP configuration and team-wide policy; 7.1.3 reusable instructions, skills and naming conventions. Scenario: standardize Claude Code for 15 engineers. Decision: centrally enforced settings versus personal preferences. The optional build exercise supplies a real sample repository, forbidden-file rules, banned commands and a pytest hook. The optional teach-back concerns conflicting personal and project instructions. No quiz is required.

## 2. Business problem and first principles

A fictional banking team wants to use Claude Code across 15 developer workstations. Independent adoption leads to conflicting instructions, inconsistent testing, broad credentials and unapproved integrations. The goal is predictable, safe development, not identical personal workflows. Separate guidance (what Claude should do), runtime controls (what its tools may do), and independent enforcement (what the environment actually permits). A model instruction is not an authorization check. The developer environment is not the production agent runtime: neither should receive production credentials merely for convenience.

A useful architecture has five layers: organization-managed policies; shared repository settings and instructions; individual workspace preferences; Claude Code tools, hooks, skills and MCP; independent CI, branch protection, IAM and isolation. Security requirements remain effective even if a developer uses another client or the model ignores instructions. Protect secrets with actual filesystem and credential boundaries. Do not rely on a command denylist to recognize every possible shell equivalent.

## 3. Configuration scope

Current official documentation describes general JSON settings precedence, highest first: managed, command-line settings, project-local `.claude/settings.local.json`, shared project `.claude/settings.json`, user `~/.claude/settings.json`. Some keys merge or have exceptions. Permission decisions are not simple scalar overrides: matching deny rules take precedence over ask and allow. Inspect effective settings and verify behavior. Project local settings are personal and should not be committed. Start the session at the repository root when expecting root project settings. Cloud sessions may load different configuration sources; verify each supported environment.

The roadmap's user/project/subagent description is simplified. Subagent instructions and capability definitions are not a universal higher configuration tier. Subagents must remain subject to applicable policy. An organization should choose managed controls for mandatory restrictions and shared project configuration for conventions, testing commands and safe defaults. Personal model preferences may be permitted within the approved model list; editor theme and output style are normally personal. Managed controls do not govern unrelated tools outside Claude Code, so IAM, network and filesystem restrictions remain essential.

## 4. Instructions and inheritance

`CLAUDE.md` is persistent natural-language context. Keep the root file concise, accurate and actionable. Use scoped rules or nested instructions for component-specific requirements. Personal instructions may coexist with project instructions; conflicts have no guaranteed winner. The official memory documentation explicitly warns that Claude may select either conflicting instruction. Resolve conflicts and implement hooks or independent gates for mandatory behavior. Inspect `/memory` and effective settings via `/status`, and use `/doctor` where supported. Never claim the more specific instruction is a security guarantee.

The sample CLAUDE.md states coding style, architecture boundaries, forbidden paths, testing requirements and review workflow. The illustrative 80% coverage target must be enforced by a configured coverage tool in CI, not by prose. Coverage also does not establish correctness: negative authorization, boundary and integration tests are essential. Do not put credentials in instruction files or generated summaries.

## 5. Permission design and threat boundaries

Use explicit allow rules for known low-risk actions and deny rules for protected resources and dangerous operations. Unmatched actions may still prompt depending on permission mode. The sample denies file reads and edits for `.env` and `secrets/`, plus example shell patterns for recursive deletion and force-push. These patterns are not a comprehensive shell security policy. A script, indirect tool or alternate command could perform equivalent operations. Use sandbox restrictions, no production credentials, restricted network and filesystem access, repository protection, and administrator-managed policies. Review trust and config changes before executing hooks from an unfamiliar repository. Never test a destructive command against valuable files.

## 6. Hooks and test gates

PreToolUse runs before an applicable tool call; a command hook returning exit 2 can deny the operation. PostToolUse runs after the tool call. A nonzero test result can provide feedback to Claude, but cannot retroactively prevent the edit. The roadmap asks for a hook that blocks an edit that breaks tests: the practical design separates pre-execution protection, post-edit validation and independent merge prevention. To prevent broken changes entering shared branches, require CI test success and human approval through protected branch rules. To prevent changes entering a main working tree at all, stage candidate edits in an isolated worktree and promote only after checks. A Stop hook can request correction before Claude ends a turn but is not a security boundary or a substitute for CI.

Hooks run executable code and should be treated as trusted software. Pin reviewed scripts, limit privileges, bound timeouts, avoid printing raw customer data, and protect hook/config changes through review. Running tests after every edit increases latency and may interrupt multi-file changes. Use fast targeted checks after edits and comprehensive checks before merge when project scale warrants it. The sample intentionally uses a tiny suite for clarity.

## 7. MCP configuration

MCP connects Claude Code to approved capabilities. Project-shared servers can be described in `.mcp.json`; keep credentials outside source control. A server name is not authorization. The backend must validate identity, resource scope and operation on every request. For banking engineering, a read-only issue tracker and approved internal documentation server are useful; direct access to customer databases or payment tools is inappropriate by default. Review server provenance, transport, data flow, authentication, tool descriptions, updates and egress. Treat tool results as untrusted. Centrally restrict approved servers where supported and use network and backend enforcement. Example configuration (placeholder only):

```json
{"mcpServers":{"team-docs":{"type":"http","url":"https://docs-mcp.example.invalid/mcp"}}}
```

No MCP server is actually contacted. A real team substitutes an approved endpoint and configures authentication according to its platform and policy. Shared configuration simplifies adoption but increases supply-chain blast radius, so changes require review.

## 8. Reusable skills and naming

Use CLAUDE.md for durable project-wide conventions and skills for reusable task workflows. A skill is a directory containing SKILL.md, usually with a name, description and instructions. Keep names descriptive and consistent, such as `review-change`, `design-api`, `write-regression-tests`. A team may adopt a prefix-domain-action convention if useful. Skills can include reference material and scripts, but those scripts require review; skill instructions do not confer permission. Prefer loading task-specific context only when useful. A review skill should inspect the diff, identify contract changes, check security and test coverage, and report findings; it must not silently approve its own output. The sample uses `disable-model-invocation: true` for explicit invocation of the review skill.

## 9. Team configuration guide

For the 15-person team, recommend an approved Claude Code version, standard setup from the repository root, centrally delivered managed policy, shared repository configuration, separate untracked personal overrides, least-privilege developer identities, isolated test environments and protected main branch. Onboarding verifies configuration loading, approved MCP connections, permitted and prohibited operations, test execution and PR review. Designate proposed roles: platform engineering maintains environment policy, security approves restrictions and integrations, repository maintainers own instructions and tests, developers own their changes. These are illustrative roles, not assigned individuals.

Alternatives: (A) individual autonomy is quick to start but inconsistent; (B) shared repository defaults improve reproducibility but do not enforce organization-wide controls; (C) managed baseline plus repository conventions and independent CI balances flexibility and assurance. Recommend C for regulated engineering. A centrally locked setting may impose friction; use explicit exception review rather than untracked bypasses. Avoid blanket auto-approval of all shell operations.

## 10. Practical build — sample repository

The companion ZIP contains the following actual files. The code is an educational sample, not a certified security product. Python and pytest are required. Extract into a disposable directory. Review all scripts before running Claude Code. No real secrets or production credentials are needed.


### `CLAUDE.md`

```text
# Banking customer-service sample
Use Python 3.9+ and snake_case, type annotations on public functions, small changes and explicit domain boundaries. Preserve authorization outside model logic. Never access .env or secrets/, disclose credentials, bypass approvals, or force-push. Run python -m pytest -q; add positive and negative tests. Target 80% coverage in CI (illustrative). Review diffs before proposing merge. Never claim unrun tests passed.

```

### `.claude/settings.json`

```text
{
  "permissions": {
    "allow": ["Bash(python -m pytest -q)", "Bash(git status)", "Bash(git diff *)"],
    "deny": ["Read(.env)", "Read(secrets/**)", "Edit(.env)", "Edit(secrets/**)", "Bash(rm -rf *)", "Bash(git push --force*)", "Bash(git push -f *)"]
  },
  "hooks": {
    "PreToolUse": [{"matcher":"Read|Edit|Write", "hooks":[{"type":"command", "command":"python \"$CLAUDE_PROJECT_DIR/.claude/hooks/protect.py\""}]}],
    "PostToolUse": [{"matcher":"Edit|Write", "hooks":[{"type":"command", "command":"python \"$CLAUDE_PROJECT_DIR/.claude/hooks/test_gate.py\"", "timeout":120}]}]
  }
}

```

### `.claude/hooks/protect.py`

```text
import json
import sys
from pathlib import Path

def main():
    try:
        event = json.load(sys.stdin)
        path = Path(event['tool_input']['file_path']).resolve()
        if path.name == '.env' or 'secrets' in path.parts:
            print('Protected file: operation refused', file=sys.stderr)
            return 2
        return 0
    except (ValueError, KeyError, TypeError, OSError):
        print('Invalid hook input: refusing operation', file=sys.stderr)
        return 2

if __name__ == '__main__':
    sys.exit(main())

```

### `.claude/hooks/test_gate.py`

```text
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[2]
try:
    result = subprocess.run([sys.executable, '-m', 'pytest', '-q'], cwd=root, capture_output=True, text=True, timeout=90)
    if result.returncode:
        print('Tests failed: repair before merge. Edit has already occurred.', file=sys.stderr)
        sys.exit(2)
except (OSError, subprocess.TimeoutExpired):
    print('Tests unavailable: do not claim success.', file=sys.stderr)
    sys.exit(2)

```

### `.claude/skills/review-change/SKILL.md`

```text
---
name: review-change
description: Review a proposed code change for regressions, authorization and test gaps.
disable-model-invocation: true
---
Inspect the diff. Identify affected contracts, security boundaries and missing tests. Report findings with file references and severity. Do not modify code or approve the merge.

```

### `eligibility.py`

```text
def eligible(days: int) -> bool:
    return 0 <= days <= 30

```

### `tests/test_eligibility.py`

```text
from eligibility import eligible

def test_boundary():
    assert eligible(30)
    assert not eligible(31)
    assert not eligible(-1)

```

### `.gitignore`

```text
.env
secrets/
.claude/settings.local.json
__pycache__/
.pytest_cache/

```

## 11. Verification and limitations

Local execution: `python -m pytest -q` passed one boundary test. Synthetic PreToolUse input targeting `.env` produced exit 2; ordinary `eligibility.py` produced exit 0. Post-edit test script returned 0 for healthy code and 2 when a deliberate regression made every claim eligible. The source was restored and pytest passed again. The settings file parsed as JSON. Claude Code CLI was not available in this environment, so these are direct script tests, not end-to-end permission or hook execution tests. No forbidden shell command was actually executed. The sample coverage target is not independently measured or enforced by the supplied files. The sample hooks do not cover arbitrary shell, all file tools, or all environments. Before adoption, test actual effective permission matching, hook loading and failure behavior, sandbox restrictions, CI and branch protection. Use a dummy protected file and a disposable repository; confirm that a prohibited Read call is denied without revealing the dummy value. Validate that approved reads and tests remain possible. Test that local preferences cannot weaken centrally enforced policy. Rehearse a failed test and verify that the independent merge gate refuses the change. A successful local hook test does not prove that a particular CLI version invokes it correctly.

## 12. Acceptance criteria and operating cadence

Before rollout, demonstrate every engineer can initialize the approved environment; effective policy is visible; prohibited actions are denied under the relevant client and workspace; allowed tasks work; failed tests block merges; MCP servers are approved and use least privilege; shared configuration modifications require review; secrets never appear in commits or telemetry. Track test gate failures, PR rework, security exceptions, adoption and time to accepted change. Review configuration per material release and after incidents. Do not measure productivity solely by number of generated lines. Evaluate accepted changes and defect rates together. For exceptions, document scope, owner, expiry, justification and compensating safeguards; do not grant blanket permissions.

## 13. Exam insights and teach-back

If personal instructions conflict with project instructions, remove the conflict rather than treating natural language as a precedence-enforced policy. If a developer asks to skip tests, mandatory CI must still run. If Claude attempts forbidden file access, enforce permissions and environmental access restrictions. If a team adds a new MCP server, review its provenance, authorization and data flow. If a PostToolUse hook fails, the edit may already exist; fix it and block merge until verified. If stakeholders want consistent coding style, use shared instructions and linting rather than organization-wide restrictions on all preferences. If a task needs a specialized procedure, create a reusable skill; do not duplicate every workflow in CLAUDE.md. Final rule: Standardize guidance → enforce boundaries → reuse skills → validate locally → protect merges → monitor and improve.

## References

- Canonical coach roadmap, Lesson 7.1 (user-provided ZIP).
- https://code.claude.com/docs/en/settings — settings and precedence.
- https://code.claude.com/docs/en/memory — instruction loading and conflicting guidance.
- https://code.claude.com/docs/en/permissions — permission rule syntax.
- https://code.claude.com/docs/en/hooks — event timing and hook decisions.
- https://code.claude.com/docs/en/mcp — MCP configuration.
- https://code.claude.com/docs/en/skills — reusable skills.

Official documentation checked for this lesson; implementation details can vary by version and surface. All banking examples, targets and role assignments are educational. Next lesson: 7.2 — AI-Assisted Software Engineering.
