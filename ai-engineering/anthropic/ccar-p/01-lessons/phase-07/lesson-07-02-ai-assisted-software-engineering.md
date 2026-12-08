---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lesson 7.2 — AI-Assisted Software Engineering

Phase 7 · Developer Productivity & Operational Enablement · Deep Dive

## 1. Objectives and decision

The canonical professional-roadmap.md in ccar-p-certification-coach-dec7-2026.zip defines 7.2.1 repository onboarding, codebase understanding and task delegation; 7.2.2 code generation, test generation and AI-assisted review; 7.2.3 CI integration, quality gates and productivity measurement. Its scenario is a staged change to an existing application, and its central decision is where human review is non-negotiable. Its optional lab calls for exploration, plan-mode feature design, human plan approval, implementation, tests and a security review of secrets, SQL injection and input validation. The examples below elaborate those objectives, not additional official exam requirements.

The business objective is faster delivery of accepted, maintainable software, not maximum generated code. An AI contributor can investigate and edit a repository, but cannot acquire decision authority by generating a plausible plan. The team retains accountability for requirements, security, merge approval and production releases.

## 2. First principles

An agentic coding tool combines model reasoning with tool execution. It observes files and tool results, proposes changes, executes permitted operations and uses feedback to revise its work. Unlike ordinary autocomplete, it may modify several components and run commands. A wrong assumption can therefore propagate through implementation, tests and documentation. Instructions guide behavior; permissions constrain actions; independent verification establishes evidence; authorized humans own consequential decisions. These are different guarantees.

A generated test is also code: it can encode the same misunderstanding as the implementation. A passing suite is evidence only for the cases and assertions exercised. An AI reviewer provides findings, not independent business authority. Source code, issue descriptions and tool output can contain untrusted instructions. Restrict access to secrets, customer records, production services and privileged CI credentials.

## 3. Repository onboarding

Start with read-only exploration: identify entry points, package responsibilities, domain rules, dependency boundaries, external systems, configuration sources, build commands, test structure, and deployment process. Ask for file references and distinguish observations from hypotheses. Avoid sending an entire repository to unrelated services. Use existing architecture records and tests as evidence but check that they remain current. Run baseline tests in an approved isolated environment before editing; record existing failures rather than attributing them to the candidate change.

Example prompt: Analyze this repository without changing files. Map its architecture and business flows. Identify public interfaces, authorization boundaries, tests and relevant conventions with file references. List assumptions and unresolved questions. Do not inspect credentials or customer data.

Delegate bounded tasks with explicit inputs, outputs, permitted paths, prohibited operations and acceptance criteria. Parallel work on isolated branches or worktrees reduces collisions but does not solve semantic conflicts. Integrate changes through review and shared contract tests. Avoid unrelated refactoring in a feature task.

## 4. Plan before execution

Start the CLI in plan mode with `claude --permission-mode plan` in the approved repository. Anthropic documents planning workflows and permission modes. Plan mode ordinarily permits exploration before normal source edits; it is not a substitute for sandboxing or organization policy. Do not assume every hook, tool or environment interaction is harmless.

A useful plan names the business outcome, affected interfaces, exact change boundaries, alternatives, dependencies, risks, tests and rollback implications. Review whether it preserves architectural contracts and addresses negative cases. Approve or revise the plan before implementation. A material scope change requires reconsideration. A plan approval is not merge approval.

For a trivial well-understood spelling fix, immediate bounded editing may be appropriate. For a financial authorization change, plan-first is more valuable because correcting assumptions before edits reduces expensive rework and security exposure. Planning itself costs time and tokens; tailor depth to impact.

## 5. Worked banking scenario

A fictional customer-service platform already records refund status. Employees need a read-only lookup feature. It must never modify a refund, reveal another tenant's record, or claim a refund completed without authoritative status. The sample uses SQLite, but production authorization belongs at the service boundary. Tenant identity must be derived from authenticated server-side context, not a user-controlled request parameter. Within a tenant, additional case-level authorization may be required.

Acceptance criteria: retrieve the correct status for an authorized case; return no record for an absent or out-of-scope case; reject empty or oversized reference inputs; use parameterized SQL; contain no hardcoded credentials; preserve existing public behavior; no payment or write permissions. The sample illustrates the data-access portion only and assumes caller authorization. It is not an authentication service.

```mermaid
flowchart TD
 A[Authenticated request] --> B[Server-side identity and case authorization]
 B --> C[Validate reference]
 C --> D[Parameterized tenant-scoped lookup]
 D --> E[Return minimal status]
 B -->|Denied| F[Block and audit]
```

Plan prompt: Add a read-only refund status lookup. First inspect existing data models and tests. Propose the smallest change preserving public interfaces. Explain tenant and case authorization, query parameterization, input validation and tests. Do not edit until the plan is reviewed. No new dependencies, schema changes or payment capabilities without explicit approval.

Implementation prompt after actual approval: Implement only the reviewed plan. Add positive and negative tests. Run baseline and candidate checks, report exact commands and failures, and identify any deviations from the plan. Do not push, merge, deploy, access secrets or broaden permissions.

## 6. Reference implementation

The locally authored reference implementation follows. It represents a simulated candidate change rather than a real Claude Code session.

```python
import sqlite3


def lookup_refund(db: sqlite3.Connection, tenant: str, reference: str):
    """Caller supplies tenant from verified server-side identity."""
    if not isinstance(reference, str) or not 1 <= len(reference) <= 64:
        raise ValueError('invalid reference')
    if not isinstance(tenant, str) or not tenant:
        raise ValueError('missing tenant')
    return db.execute(
        'SELECT status FROM refunds WHERE tenant = ? AND reference = ?',
        (tenant, reference),
    ).fetchone()
```

The placeholders in the SQL statement bind values separately from SQL syntax. The tenant condition limits the lookup to the supplied tenant. Input validation bounds the reference length; it is not itself the SQL injection defense. A production implementation must validate authenticated tenant and resource permissions before calling this function. It should define allowed reference formats according to the domain and avoid disclosing existence to unauthorized callers. Use a read-only database identity for this capability where feasible. The educational fixture stores no real customer data.

## 7. Test generation and verification

Tests should derive from requirements independently of the candidate implementation. Positive tests demonstrate intended behavior. Negative tests demonstrate rejected behavior. Boundary tests cover input constraints; regression tests preserve existing behavior; integration tests validate real component contracts. Security tests should include legitimate operations as well as denied operations, so a system that blocks everything does not pass as useful.

```python
import sqlite3
import unittest
from refunds import lookup_refund

class RefundTests(unittest.TestCase):
    def setUp(self):
        self.db = sqlite3.connect(':memory:')
        self.db.execute('CREATE TABLE refunds (tenant TEXT, reference TEXT, status TEXT, PRIMARY KEY(tenant, reference))')
        self.db.executemany('INSERT INTO refunds VALUES (?, ?, ?)', [('A','R1','pending'), ('B','R1','completed')])
        self.addCleanup(self.db.close)
    def test_lookup(self):
        self.assertEqual(lookup_refund(self.db, 'A', 'R1'), ('pending',))
    def test_other_tenant(self):
        self.assertIsNone(lookup_refund(self.db, 'C', 'R1'))
    def test_same_reference(self):
        self.assertEqual(lookup_refund(self.db, 'B', 'R1'), ('completed',))
    def test_injection_literal(self):
        self.assertIsNone(lookup_refund(self.db, 'A', "' OR 1=1 --"))
    def test_invalid(self):
        for value in ('', 'x'*65, None):
            with self.subTest(value=value), self.assertRaises(ValueError):
                lookup_refund(self.db, 'A', value)
    def test_missing_identity(self):
        with self.assertRaises(ValueError):
            lookup_refund(self.db, '', 'R1')
```

Run `python -m unittest discover -s tests -v` from the sample directory. Six local tests passed: lookup, absent tenant, identical reference in separate tenants, injection-like literal, invalid reference, missing tenant. These establish only sample behavior. There is no real authentication, case-level policy, pre-existing application baseline, live Claude execution or deployed database test. Before adopting a candidate in an existing application, run the original suite before and after the change. Do not delete assertions simply to obtain green tests. Test coverage is useful for locating untested code but does not establish semantic correctness.

## 8. Security review

Review the complete diff against the approved requirements and trust boundaries. For hardcoded secrets, inspect configuration and source changes, use an approved secret scanner, and avoid printing secret values. If a real credential was committed, follow the credential incident process, including revocation or rotation, rather than only deleting the line. For SQL injection, examine all query construction and verify bound values; dynamic identifiers require separate allowlisting. For input validation, examine types, lengths, domain constraints, authorization and error behavior. The sample has no credential literals, uses parameterized value queries, and checks reference type and length. That is a manual source inspection, not proof of a comprehensive security audit.

Review prompt: Review the diff without changing files. Report evidence-backed findings for hardcoded credentials, SQL injection, missing input validation, access-control regressions and changes outside approved scope. Include file and line references, impact, confidence, proposed remediation and missing tests. Separate confirmed findings from hypotheses. Do not approve the merge.

A separate reviewer session can reduce anchoring to the author's reasoning, but two model calls may share weaknesses. Use deterministic scanners, independent tests and qualified human review for critical changes. Treat AI-generated findings as proposals requiring verification, not proof of vulnerabilities or absence of vulnerabilities.

## 9. Pull request and independent CI

```mermaid
flowchart TD
 A[Approved task and plan] --> B[Restricted feature branch]
 B --> C[AI-assisted edits and local tests]
 C --> D[Pull request]
 D --> E[Independent CI checks]
 E -->|Fail| F[Repair and retest]
 F --> E
 E -->|Pass| G[Human review of exact revision]
 G -->|Reject| F
 G -->|Approve| H[Protected merge]
 H --> I[Controlled release]
```

PR description: explain business purpose, changed interfaces, scope, tests actually executed, security implications, migration needs, limitations and rollback. Attach relevant evidence without sensitive data. The reviewer checks whether the implementation satisfies the business intent, not just whether the generated summary sounds plausible. A changed commit may invalidate prior approval; require review of the current revision according to policy.

Example CI workflow for the sample (not executed on GitHub):

```yaml
name: verify
on: [pull_request]
permissions:
  contents: read
jobs:
  tests:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - uses: actions/setup-python@v5
        with:
          python-version: '3.11'
      - run: python -m unittest discover -s tests -v
```

Use approved action versions pinned to reviewed commit SHAs in a real regulated pipeline. Add lint, type checks, secret scanning, static analysis, dependency checks and required integration tests as appropriate. Configure branch protection independently: required checks, review rules, restricted bypass and code-owner review for sensitive files. The sample workflow alone does not enforce protected merges. Run untrusted PR code with minimal privileges and no production secrets; avoid combining untrusted checkouts with privileged event contexts. AI-assisted CI diagnosis can propose patches but must not weaken the gates it is subject to.

## 10. Where human review is non-negotiable

For the fictional bank, human decision authority is required for changes to financial rules, authorization, sensitive data handling, high-impact architecture, irreversible migrations and production release decisions. Routine formatting or low-risk maintenance may be automated within approved policies. Human review should be targeted to consequences, not a ritual approval of every small edit. A developer approving a plan is confirming scope; a security reviewer is checking control behavior; a business owner validates policy meaning; a release authority decides deployment readiness. These roles may overlap only where policy permits. An AI tool must not grant itself permissions, approve its own exception, alter test thresholds to pass, or bypass independent release controls.

## 11. Compare alternatives

| Approach | Benefit | Failure mode | Appropriate use |
|---|---|---|---|
| Direct AI edits | Fast feedback | Scope creep and hidden assumptions | Small reversible changes |
| Plan-first supervised coding | Visibility and early correction | Planning overhead | Complex or consequential changes |
| Bounded autonomous CI remediation | Faster repetitive fixes | Gate manipulation, loops, untrusted input | Well-understood tasks with restricted permissions |

A hybrid approach is recommended for the scenario: routine low-risk changes receive lightweight controls; complex changes receive explicit planning and human review; all changes pass independent verification according to approved policy. More agent calls consume tokens and time, and parallel agents increase coordination overhead. Do not add agent orchestration unless independent tasks and measurable value justify it.

## 12. Productivity measurement

Measure lead time from accepted requirement to merged change, reviewer effort, rework, change failure rate, escaped defects, successful task completion and cost per accepted change. Compare similar change types and account for experience, complexity and selection bias. Lines generated, commits or AI tool calls are activity measures, not value. A fictional example: manual work takes 4 hours per accepted change; assisted work takes 2 hours implementation plus 1 hour review and 0.5 hour rework. Net effort saved is 0.5 hour, not 2 hours. Additional inference and infrastructure costs must be included. Compare quality and security outcomes before interpreting effort savings. Track distributions, not only means. Avoid using individual developer metrics as simplistic performance rankings.

## 13. Intervention record and optional lab

The roadmap asks the learner to record every human intervention and why. In an actual session, record timestamp, stage, observed evidence, requested correction, decision authority and resulting change. Example simulated interventions: onboarding excludes credentials; plan review adds tenant scoping; test review adds same-reference cross-tenant cases; security review rejects string interpolation; PR review confirms no financial writes. These are authored design choices, not observations of Claude. The CLI is unavailable in this environment, so no real Claude session, actual human approvals, PR, live CI run or measured productivity study was performed. The local sample was executed and all six tests passed. To complete the optional roadmap lab, use an approved local Claude Code installation and repeat the exploration, planning, approval, implementation, testing and security-review steps. Preserve actual evidence rather than substituting this demonstration for the lab.

## 14. Exam insights and decision rule

Unfamiliar repository: explore before editing. High-impact change: plan and review before implementation. Passing generated tests: independently verify requirements and negative cases. AI review finds no issues: still apply security controls and human review. CI failure: repair the defect, not the gate. Increased generated code: measure accepted delivery and quality. Human review required: preserve independent approval and scope-specific authority. Production secrets: keep them outside the coding environment. Parallel changes: isolate work and verify combined behavior.

Decision rule: Understand → Plan → Review scope → Implement bounded changes → Test independently → Review security → Approve exact revision → Merge and release under governance → Measure outcomes.

## Sources and scope

- Canonical coach ZIP: professional-roadmap.md, Lesson 7.2; SKILL.md (December 7, 2026 v1.1 study baseline, not a claim about a current exam sitting).
- Anthropic Claude Code overview: https://code.claude.com/docs/en/overview
- Anthropic common workflows: https://code.claude.com/docs/en/common-workflows
- Anthropic permissions: https://code.claude.com/docs/en/permissions
- All scenario details and thresholds are educational design choices, not official certification questions or production results.
