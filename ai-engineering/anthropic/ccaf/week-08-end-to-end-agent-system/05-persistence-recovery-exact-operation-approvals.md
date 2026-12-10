---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 8 · MODULE 5

# Persistence, Recovery, Exact-Operation Approvals & Protected Execution

Deep Dive · SQLite Transactions · Durable Checkpoints · Human Approval · Fencing · Idempotency · Reconciliation · Python

In Modules 2–4, we developed an engineering agent that can investigate repositories, enforce tool permissions, prepare changes in an isolated workspace, and generate patch and test artifacts.

Now we address a fundamental production problem:

What happens when the agent crashes, a human takes time to approve an operation, or an external service commits an action but its acknowledgment never reaches us?

These failures cannot be solved simply by asking Claude to retry.

We need authoritative, durable application state that survives the model process, worker process, and individual API calls.

> Core principle: The agent's conversation describes its work. The durable control plane establishes what work is authorized, what has actually happened, and what can safely happen next.

## Updated runnable project

Engineering Investigation Agent — Module 5

Complete cumulative project · Modules 2–5 · Python 3.11+

93 of 93 automated tests passed

Download the complete Module 5 Python project

Includes the original kernel, Claude adapter, secure repository tools, isolated change workflow, SQLite durability layer, approval and operation protocols, offline demonstration, architecture documentation, and tests.

I ran the complete test suite and the new end-to-end durability demonstration. The ZIP integrity check also passed.

The demonstration uses a fake idempotent external service, not an actual deployment system. This is intentional: we can inject failures without changing any real business infrastructure.

# Part 1 — Why durable execution is different from conversation persistence

A common approach to recovering an agent is:

1. Save its conversation messages.
2. Restore those messages after a crash.
3. Ask Claude to continue.

That can work for some read-only tasks.

But it does not establish the state of external operations.

Consider:

Durable StoreDeployment ServiceAgentDurable StoreDeployment ServiceAgent#chatgpt-mermaid-\_r_2qj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2qj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qj\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2qj\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2qj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2qj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2qj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2qj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2qj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2qj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qj\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2qj\_ p{margin:0;}#chatgpt-mermaid-\_r_2qj\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_2qj\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qj\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qj\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2qj\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qj\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_2qj\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qj\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qj\_ [id$="-arrowhead"] path{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qj\_ .sequenceNumber{fill:#707070;}#chatgpt-mermaid-\_r_2qj\_ [id$="-sequencenumber"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qj\_ [id$="-crosshead"] path{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qj\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2qj\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_2qj\_ .labelText,#chatgpt-mermaid-\_r_2qj\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2qj\_ .loopText,#chatgpt-mermaid-\_r_2qj\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2qj\_ .sectionTitle,#chatgpt-mermaid-\_r_2qj\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2qj\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_2qj\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2qj\_ .noteText,#chatgpt-mermaid-\_r_2qj\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_2qj\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2qj\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2qj\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2qj\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_2qj\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_2qj\_ .actor-man circle,#chatgpt-mermaid-\_r_2qj\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_2qj\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2qj\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2qj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2qj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2qj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2qj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2qj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Network acknowledgment lostProcess crashesConversation says deployment timed outDeploy release abc123Commit deploymentNo successful result recordedRestore conversation

What is the correct next action?

Not necessarily another deployment.

The first deployment might already have succeeded.

The system must ask the destination what happened to the original operation.

## 1.1 Four distinct state domains

| State                    | Examples                                        | Authoritative owner               |
| ------------------------ | ----------------------------------------------- | --------------------------------- |
| Conversation state       | Messages, model responses, tool observations    | Session store                     |
| Workflow state           | Run progress, checkpoint, pending tasks         | Durable run controller            |
| Approval state           | Requested operation, approver, expiry, decision | Approval service                  |
| External-operation state | Dispatch, idempotency key, commit status        | Operation journal and destination |

We must not collapse these into one `status` field.

For example:

```text
Model finished responding
    ≠ Task accepted

Task accepted
    ≠ Deployment approved

Deployment approved
    ≠ Deployment committed

```

## 1.2 Module 5 architecture

\#chatgpt-mermaid-\_r_2qu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2qu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2qu\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2qu\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2qu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2qu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2qu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2qu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2qu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2qu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qu\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2qu\_ p{margin:0;}#chatgpt-mermaid-\_r_2qu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qu\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qu\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2qu\_ .label text,#chatgpt-mermaid-\_r_2qu\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qu\_ .node rect,#chatgpt-mermaid-\_r_2qu\_ .node circle,#chatgpt-mermaid-\_r_2qu\_ .node ellipse,#chatgpt-mermaid-\_r_2qu\_ .node polygon,#chatgpt-mermaid-\_r_2qu\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2qu\_ .rough-node .label text,#chatgpt-mermaid-\_r_2qu\_ .node .label text,#chatgpt-mermaid-\_r_2qu\_ .image-shape .label,#chatgpt-mermaid-\_r_2qu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2qu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2qu\_ .rough-node .label,#chatgpt-mermaid-\_r_2qu\_ .node .label,#chatgpt-mermaid-\_r_2qu\_ .image-shape .label,#chatgpt-mermaid-\_r_2qu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2qu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2qu\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qu\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qu\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2qu\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2qu\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2qu\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2qu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2qu\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2qu\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2qu\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qu\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2qu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2qu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2qu\_ .icon-shape,#chatgpt-mermaid-\_r_2qu\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2qu\_ .icon-shape p,#chatgpt-mermaid-\_r_2qu\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2qu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2qu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2qu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2qu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2qu\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2qu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2qu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2qu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2qu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2qu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2qu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2qu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2qu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2qu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2qu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2qu\_ .node rect,#chatgpt-mermaid-\_r_2qu\_ .node circle,#chatgpt-mermaid-\_r_2qu\_ .node ellipse,#chatgpt-mermaid-\_r_2qu\_ .node polygon,#chatgpt-mermaid-\_r_2qu\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2qu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2qu\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2qu\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2qu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2qu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authenticated EngineeringRequestDurable Run ControllerSQLite Run / CheckpointStoreExisting Module 4 AgentVerified Patch ManifestContent-Addressed ArtifactsApproval ServiceAtomic OperationPreparationOperation JournalProtected DispatcherIdempotent DestinationOutcome Reconciliation

The existing model execution kernel remains intact.

Module 5 adds a trusted control layer around the longer-lived workflow.

# Part 2 — What we implemented

The project adds the following components.

| Component                   | File                              | Responsibility                                      |
| --------------------------- | --------------------------------- | --------------------------------------------------- |
| Durable store               | `src/eia/durable.py`              | Runs, leases, checkpoints, approvals and operations |
| Protected dispatcher        | `src/eia/durable.py`              | First dispatch and recovery decisions               |
| Fake idempotent destination | `src/eia/durable.py`              | Simulate remote commits and lost acknowledgments    |
| Durable workflow bridge     | `src/eia/durable_workflow.py`     | Connect patch artifacts to workflow checkpoints     |
| Artifact store              | `src/eia/durable_workflow.py`     | Preserve digest-verified manifests                  |
| Integration demonstration   | `examples/durable_demo.py`        | Complete approval and recovery scenario             |
| Automated tests             | `tests/test_durable.py`           | Fault injection and security invariants             |
| Architecture documentation  | `docs/DURABILITY_ARCHITECTURE.md` | State and transaction contracts                     |
| Security documentation      | `docs/DURABILITY_SECURITY.md`     | Threat model and limitations                        |

The new code uses Python's standard-library `sqlite3`, `hashlib`, `json`, and asynchronous interfaces.

No additional database server is required for the reference.

# Part 3 — SQLite as the authoritative local state store

Why use a transactional database instead of storing independent JSON files?

Because some transitions must be atomic.

For example, consuming approval and preparing a business operation must happen together.

If we update two separate JSON files and crash between them, the records can disagree.

A database transaction gives us a clear commit boundary.

## 3.1 Five persistent records

\#chatgpt-mermaid-\_r_2r5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2r5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2r5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2r5\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2r5\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2r5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2r5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2r5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2r5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2r5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2r5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2r5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2r5\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2r5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2r5\_ p{margin:0;}#chatgpt-mermaid-\_r_2r5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2r5\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2r5\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2r5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2r5\_ .label text,#chatgpt-mermaid-\_r_2r5\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2r5\_ .node rect,#chatgpt-mermaid-\_r_2r5\_ .node circle,#chatgpt-mermaid-\_r_2r5\_ .node ellipse,#chatgpt-mermaid-\_r_2r5\_ .node polygon,#chatgpt-mermaid-\_r_2r5\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2r5\_ .rough-node .label text,#chatgpt-mermaid-\_r_2r5\_ .node .label text,#chatgpt-mermaid-\_r_2r5\_ .image-shape .label,#chatgpt-mermaid-\_r_2r5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2r5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2r5\_ .rough-node .label,#chatgpt-mermaid-\_r_2r5\_ .node .label,#chatgpt-mermaid-\_r_2r5\_ .image-shape .label,#chatgpt-mermaid-\_r_2r5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2r5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2r5\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2r5\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2r5\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2r5\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2r5\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2r5\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2r5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2r5\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2r5\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2r5\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2r5\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2r5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2r5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2r5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2r5\_ .icon-shape,#chatgpt-mermaid-\_r_2r5\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2r5\_ .icon-shape p,#chatgpt-mermaid-\_r_2r5\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2r5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2r5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2r5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2r5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2r5\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2r5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2r5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2r5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2r5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2r5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2r5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2r5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2r5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2r5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2r5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2r5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2r5\_ .node rect,#chatgpt-mermaid-\_r_2r5\_ .node circle,#chatgpt-mermaid-\_r_2r5\_ .node ellipse,#chatgpt-mermaid-\_r_2r5\_ .node polygon,#chatgpt-mermaid-\_r_2r5\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2r5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2r5\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2r5\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2r5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2r5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}runsVersioned CheckpointapprovalsoperationsauditContent-Addressed Artifacts

| Table        | Important fields                                                                      |
| ------------ | ------------------------------------------------------------------------------------- |
| `runs`       | Run ID, tenant, contract digest, state, checkpoint, generation, lease, cancellation   |
| `approvals`  | Approval ID, requester, approver, exact payload digest, expiry, decision, consumption |
| `operations` | Operation ID, approval ID, payload digest, idempotency key, state, external reference |
| `audit`      | Sequence, run ID, event kind, detail, timestamp                                       |

Artifact bytes are stored separately in content-addressed local files.

## 3.2 Why a contract digest matters

Once a run is created, it must not silently gain new authority.

The implementation stores a canonical JSON representation of the effective contract and its SHA-256 digest.

```python
def canonical(value):    return json.dumps(        value,        sort_keys=True,        separators=(",", ":"),        ensure_ascii=False,        allow_nan=False,    ).encode("utf-8")
def digest(value):    return hashlib.sha256(        canonical(value)    ).hexdigest()
```

For an example contract:

```json

{
  "repository_id": "payments",
  "source_revision": "abc123",
  "allowed_effects": [
    "fake_release"
  ],
  "allowed_resources": [
    "staging-demo"
  ]
}


```

Its digest identifies the exact canonical content.

The trust in that contract still comes from authenticated application admission, not from the hash itself.

## 3.3 Atomic transactions

The implementation uses `BEGIN IMMEDIATE` for authoritative writes.

This lets SQLite acquire the appropriate writer reservation before updating shared state.

For example:

```sql
BEGIN IMMEDIATE;

UPDATE runs
SET checkpoint_json = ?,
    checkpoint_version = checkpoint_version + 1
WHERE run_id = ?;

COMMIT;

```

In the actual implementation, additional conditions enforce current ownership, lease validity, generation, and expected checkpoint version.

## 3.4 Important limitation

SQLite is appropriate for a local reference implementation or certain modest single-site workloads.

It does not automatically provide highly available cross-region scheduling, multi-writer distributed coordination, or a production credential and audit infrastructure.

For a distributed deployment, the database choice and transaction protocol must be reviewed again.

# Part 4 — Durable run checkpoints

A checkpoint records the last trusted workflow state from which the application can resume.

It should preserve accepted work rather than requiring the model to reproduce it.

## 4.1 Lifecycle

\#chatgpt-mermaid-\_r_2rs\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2rs\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2rs\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2rs\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2rs\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rs\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2rs\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2rs\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2rs\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2rs\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2rs\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2rs\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rs\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rs\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2rs\_ p{margin:0;}#chatgpt-mermaid-\_r_2rs\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rs\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2rs\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2rs\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rs\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2rs\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2rs\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_2rs\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_2rs\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_2rs\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2rs\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2rs\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2rs\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2rs\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2rs\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rs\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2rs\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rs\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rs\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_2rs\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rs\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rs\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2rs\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2rs\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2rs\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2rs\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2rs\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2rs\_ .cluster-label,#chatgpt-mermaid-\_r_2rs\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rs\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2rs\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2rs\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2rs\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_2rs\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2rs\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_2rs\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2rs\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2rs\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_2rs\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2rs\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2rs\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rs\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rs\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_2rs\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_2rs\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2rs\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_2rs\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rs\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2rs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2rs\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2rs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2rs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rs\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2rs\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2rs\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}READYRUNNINGSUSPENDEDCOMPLETEDFAILEDCANCELLEDWorker claims runPersist checkpointNew worker resumesFinal acceptanceTerminal errorAuthorized cancellationAuthorized cancellation

The state machine describes the new durable workflow layer.

It does not replace the internal model-loop states from Module 2.

## 4.2 Checkpoint example

```json

{
  "kind": "prepared_patch",
  "patch_artifact": {
    "artifact_id": "sha256:<artifact digest>",
    "digest": "<artifact digest>"
  },
  "patch_digest": "<manifest digest>",
  "verification_artifact": {
    "artifact_id": "sha256:<verification digest>",
    "digest": "<verification digest>"
  }
}


```

The checkpoint contains references, not a giant copied conversation transcript.

That keeps durable control state compact.

## 4.3 Optimistic checkpoint versions

Suppose the current checkpoint version is 4.

Worker A tries to write version 5 based on version 4.

Worker B has already committed another version 5.

Worker A's update must fail.

The application uses an `expected_version` condition to reject stale state updates.

This protects against lost updates even when different code paths attempt to persist progress.

# Part 5 — Worker leases and fencing

A worker can crash, become slow, or temporarily lose network connectivity.

A lease allows another worker to take over after a bounded period.

But lease expiry does not guarantee that the old worker has stopped.

That is why we need fencing.

## 5.1 A lease record

A run has fields such as:

```python
run_id: run-100
owner_id: worker-A
lease_generation: 7
lease_until: ...

```

When a new worker claims an expired run, the generation increases.

## 5.2 The stale-worker problem

Worker BSQLite StoreWorker AWorker BSQLite StoreWorker A#chatgpt-mermaid-\_r_2sd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2sd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2sd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2sd\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2sd\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2sd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2sd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2sd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2sd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2sd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2sd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2sd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sd\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2sd\_ p{margin:0;}#chatgpt-mermaid-\_r_2sd\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_2sd\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sd\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sd\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2sd\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sd\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_2sd\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sd\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sd\_ [id$="-arrowhead"] path{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sd\_ .sequenceNumber{fill:#707070;}#chatgpt-mermaid-\_r_2sd\_ [id$="-sequencenumber"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sd\_ [id$="-crosshead"] path{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2sd\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2sd\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_2sd\_ .labelText,#chatgpt-mermaid-\_r_2sd\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2sd\_ .loopText,#chatgpt-mermaid-\_r_2sd\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2sd\_ .sectionTitle,#chatgpt-mermaid-\_r_2sd\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2sd\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_2sd\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2sd\_ .noteText,#chatgpt-mermaid-\_r_2sd\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_2sd\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2sd\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2sd\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2sd\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_2sd\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_2sd\_ .actor-man circle,#chatgpt-mermaid-\_r_2sd\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_2sd\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2sd\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2sd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2sd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2sd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2sd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2sd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2sd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Paused too longLease expiresClaim run, generation 7Claim run, generation 8Commit checkpointAcceptedCommit checkpoint with generation 7Rejected: stale worker

The application checks:

\\[ \text{Valid Commit} = \text{Current Owner} \land \text{Matching Generation} \land \text{Unexpired Lease} \land \text{Expected Checkpoint Version} \\]

## 5.3 Python claim

```python
generation = store.claim_run(    "run-100",    worker_id="worker-A",    lease_seconds=30,)

```

## 5.4 Python checkpoint

```python
new_version = store.checkpoint(    "run-100",    worker_id="worker-A",    generation=generation,    expected_version=0,    checkpoint={        "stage": "awaiting_approval"    },    state=RunState.SUSPENDED,)

```

The checkpoint transaction releases active ownership when the run becomes suspended.

A later worker can resume the workflow using a new generation.

## 5.5 The key limitation of fencing

Fencing prevents stale writes to the authoritative database.

It does not necessarily prevent an old worker from finishing a remote request it already sent.

For consequential effects, we need an additional operation protocol.

# Part 6 — Exact-operation human approval

We now introduce approval as a durable security contract.

A conversation message such as:

> Yes, go ahead.

is not sufficient evidence of an authenticated, operation-specific approval.

The platform needs to know who approved, what exact operation was approved, whether it expired, and whether it has already been consumed.

## 6.1 Approval binding

Our `EffectRequest` includes:

```python
@dataclass(frozen=True)
class EffectRequest:
    run_id: str
    tenant_id: str
    capability: str
    resource_id: str
    parameters: Mapping[str, Any]
    patch_digest: str
```

These fields are incorporated into a canonical payload digest.

That means approval for:

```text
Capability: fake_release
Resource: staging-demo
Revision: abc123
Patch: manifest A

```

does not authorize:

```text
Capability: fake_release
Resource: production-service
Revision: abc123
Patch: manifest B

```

The payload is different, so its digest is different.

## 6.2 Approval lifecycle

\#chatgpt-mermaid-\_r_2te\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2te\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2te\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2te\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2te\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2te\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2te\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2te\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2te\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2te\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2te\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2te\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2te\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2te\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2te\_ p{margin:0;}#chatgpt-mermaid-\_r_2te\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2te\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2te\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2te\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2te\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2te\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2te\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_2te\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_2te\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_2te\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2te\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2te\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2te\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2te\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2te\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2te\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2te\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2te\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2te\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_2te\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2te\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2te\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2te\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2te\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2te\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2te\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2te\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2te\_ .cluster-label,#chatgpt-mermaid-\_r_2te\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2te\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2te\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2te\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2te\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_2te\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2te\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_2te\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2te\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2te\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_2te\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2te\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2te\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2te\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2te\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_2te\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_2te\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2te\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_2te\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2te\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2te\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2te\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2te\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2te\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2te\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2te\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2te\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PENDINGAPPROVEDDENIEDEXPIREDCONSUMEDAuthenticated decisionAuthenticated denialDeadline passesExact operation preparedDeadline passes

The implementation stores expiry timestamps and enforces them at decision and consumption. Expiry is evaluated when an operation is attempted rather than requiring a background job to change every expired row immediately.

## 6.3 Role separation

The project introduces authenticated actor contracts:

```python
@dataclass(frozen=True)
class Actor:
    subject: str
    tenant_id: str
    scopes: frozenset[str]
```

For the demonstration:

| Actor           | Scope             |
| --------------- | ----------------- |
| Engineer        | `effects:request` |
| Team lead       | `effects:approve` |
| Trusted gateway | `effects:execute` |
| Operator        | `runs:cancel`     |

The approver must belong to the correct tenant and must be a different subject from the requester.

This demonstrates separation of duties.

Production organizations may require richer approval hierarchies and role rules.

## 6.4 Request approval

```python
approval_id = store.request_approval(    effect,    requester=engineer,    expires_at=store.clock() + 300,)

```

The store checks the requester's scope, tenant, run eligibility, allowed effect capability, and allowed resource restrictions.

## 6.5 Approve

```python
store.decide_approval(    approval_id,    actor=team_lead,    approve=True,)

```

This does not execute the operation.

It only records the authenticated decision.

## 6.6 Consume approval

The trusted gateway later calls:

```python
operation_id = store.prepare_operation(    effect,    approval_id=approval_id,    actor=gateway_actor,)

```

The application rechecks the exact payload digest, approval state, expiry, actor scope, tenant, and run eligibility.

Only then does it create the prepared operation.

# Part 7 — Atomic one-use approval consumption

This is one of Module 5's strongest architectural guarantees.

A naive implementation might:

1. Mark approval consumed.
2. Create an operation record.

What happens if the process crashes between those two steps?

The approval is consumed, but the operation doesn't exist.

Reversing the order has another problem: an operation could exist before approval consumption is recorded, potentially permitting duplicate preparation.

## 7.1 Atomic transaction

Our implementation performs both changes inside one SQLite transaction.

\#chatgpt-mermaid-\_r_2ud\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ud\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ud\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ud\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ud\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ud\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ud\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ud\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ud\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ud\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ud\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ud\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ud\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ud\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ud\_ p{margin:0;}#chatgpt-mermaid-\_r_2ud\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ud\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ud\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ud\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2ud\_ .label text,#chatgpt-mermaid-\_r_2ud\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ud\_ .node rect,#chatgpt-mermaid-\_r_2ud\_ .node circle,#chatgpt-mermaid-\_r_2ud\_ .node ellipse,#chatgpt-mermaid-\_r_2ud\_ .node polygon,#chatgpt-mermaid-\_r_2ud\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ud\_ .rough-node .label text,#chatgpt-mermaid-\_r_2ud\_ .node .label text,#chatgpt-mermaid-\_r_2ud\_ .image-shape .label,#chatgpt-mermaid-\_r_2ud\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2ud\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2ud\_ .rough-node .label,#chatgpt-mermaid-\_r_2ud\_ .node .label,#chatgpt-mermaid-\_r_2ud\_ .image-shape .label,#chatgpt-mermaid-\_r_2ud\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2ud\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2ud\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ud\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ud\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2ud\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2ud\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ud\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ud\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ud\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2ud\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ud\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ud\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ud\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2ud\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ud\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2ud\_ .icon-shape,#chatgpt-mermaid-\_r_2ud\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ud\_ .icon-shape p,#chatgpt-mermaid-\_r_2ud\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2ud\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2ud\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ud\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2ud\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2ud\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ud\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ud\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ud\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ud\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ud\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ud\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ud\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ud\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2ud\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2ud\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2ud\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2ud\_ .node rect,#chatgpt-mermaid-\_r_2ud\_ .node circle,#chatgpt-mermaid-\_r_2ud\_ .node ellipse,#chatgpt-mermaid-\_r_2ud\_ .node polygon,#chatgpt-mermaid-\_r_2ud\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2ud\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2ud\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2ud\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2ud\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ud\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Trusted Executor RequestsPreparationBEGIN IMMEDIATERevalidate Actor and RunVerify Exact Approval DigestVerify Expiry and UnusedStateInsert PREPARED OperationConsume ApprovalCommit TransactionStable Operation ID

Conceptually:

```sql

BEGIN IMMEDIATE;

INSERT INTO operations (
    op_id,
    approval_id,
    payload_digest,
    idempotency_key,
    state
)
VALUES (
    :operation_id,
    :approval_id,
    :payload_digest,
    :idempotency_key,
    'prepared'
);

UPDATE approvals
SET state = 'consumed',
    consumed_at = :now
WHERE approval_id = :approval_id
  AND state = 'approved';

COMMIT;


```

The actual implementation validates all conditions first and uses a unique relationship between approval and operation.

## 7.2 Why the stable operation ID matters

Every business operation needs a stable identity.

Claude's tool-use ID isn't necessarily the correct business-operation identity because the model may generate a new tool call during a retry.

The durable operation ID survives worker crashes and changes of model session.

For this reference:

```text
operation_id = stable UUID
idempotency_key = operation_id

```

The destination must honor the same idempotency key and reject conflicting payloads.

## 7.3 One-use invariant

\\[ \text{One Approval} \Rightarrow \text{At Most One Prepared Logical Operation} \\]

The automated suite tests that a second preparation with the same consumed approval cannot create another operation.

This is enforced by database state and uniqueness constraints, not by a prompt instruction.

# Part 8 — External-operation journal and reconciliation

The operation journal tracks the state of consequential actions.

It is separate from both the model conversation and run lifecycle.

## 8.1 Operation state machine

\#chatgpt-mermaid-\_r_2ut\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2ut\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ut\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2ut\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ut\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ut\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2ut\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2ut\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2ut\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2ut\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2ut\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2ut\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ut\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ut\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2ut\_ p{margin:0;}#chatgpt-mermaid-\_r_2ut\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ut\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2ut\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2ut\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ut\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ut\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2ut\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_2ut\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_2ut\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_2ut\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ut\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_2ut\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2ut\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_2ut\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2ut\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ut\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2ut\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ut\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ut\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_2ut\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ut\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ut\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2ut\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_2ut\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ut\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ut\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2ut\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2ut\_ .cluster-label,#chatgpt-mermaid-\_r_2ut\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ut\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2ut\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ut\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2ut\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_2ut\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ut\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_2ut\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_2ut\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2ut\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_2ut\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2ut\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_2ut\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ut\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ut\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_2ut\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_2ut\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_2ut\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_2ut\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ut\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2ut\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ut\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2ut\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2ut\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PREPAREDSUBMITTEDCOMPLETEDUNKNOWNRECONCILINGREJECTEDClaim first dispatchConfirmed resultAcknowledgment lostWorker crash / takeoverRecoveryAuthoritative lookupStill uncertainDefinitive rejectionDefinitive no-effect result

The current reference dispatcher implements successful completion and unknown outcomes, plus reconciliation through lookup. It does not yet provide a complete destination-specific definitive-rejection protocol.

## 8.2 Why mark `SUBMITTED` before sending?

Consider this dangerous sequence:

```text
Send external request
    ↓
External service commits
    ↓
Process crashes
    ↓
Local database still says PREPARED

```

A recovery worker might incorrectly dispatch again.

Instead, the reference:

1. Atomically claims the `PREPARED` operation.
2. Persists `SUBMITTED`.
3. Performs the first remote call.

If the process crashes after step 2, recovery treats the effect as potentially submitted.

That is conservative, but safe.

It may create an uncertain state even if the request never reached the destination.

Correct recovery sometimes means preserving uncertainty rather than guessing.

## 8.3 The lost-acknowledgment scenario

Recovery WorkerFake Idempotent ServiceOperation JournalWorker ARecovery WorkerFake Idempotent ServiceOperation JournalWorker A#chatgpt-mermaid-\_r_2v8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2v8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2v8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2v8\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2v8\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2v8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2v8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2v8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2v8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2v8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2v8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2v8\_ p{margin:0;}#chatgpt-mermaid-\_r_2v8\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_2v8\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2v8\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_2v8\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ [id$="-arrowhead"] path{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ .sequenceNumber{fill:#707070;}#chatgpt-mermaid-\_r_2v8\_ [id$="-sequencenumber"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ [id$="-crosshead"] path{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2v8\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2v8\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_2v8\_ .labelText,#chatgpt-mermaid-\_r_2v8\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2v8\_ .loopText,#chatgpt-mermaid-\_r_2v8\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2v8\_ .sectionTitle,#chatgpt-mermaid-\_r_2v8\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_2v8\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_2v8\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2v8\_ .noteText,#chatgpt-mermaid-\_r_2v8\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_2v8\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2v8\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2v8\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_2v8\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_2v8\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_2v8\_ .actor-man circle,#chatgpt-mermaid-\_r_2v8\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_2v8\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2v8\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2v8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2v8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Drop acknowledgmentClaim PREPARED operationSUBMITTED, generation 1Execute key op-100Commit effectRecord UNKNOWNClaim unknown operationRECONCILING, generation 2Lookup key op-100Existing remote referenceRecord COMPLETED

No second external execution is necessary.

## 8.4 An important distinction

A timeout means:

> We did not receive a trustworthy completion acknowledgment.

It does not mean:

> The action did not happen.

That difference drives the entire reconciliation design.

## 8.5 What if lookup returns nothing?

If the destination's lookup is eventually consistent, a temporary "not found" result might occur even after a successful commit.

Therefore, this reference treats a missing lookup result as still unknown.

It does not automatically dispatch again.

A production adapter may implement a more advanced retry protocol, but only when the destination's guarantees justify it.

# Part 9 — Cancellation semantics

Cancellation is surprisingly difficult in distributed systems.

A user may cancel while a model is thinking, while the workflow is suspended, or while an external operation is already in flight.

These cases require different responses.

## 9.1 Cancellation before dispatch

If a run is cancelled while its operation remains `PREPARED`, the system must block new dispatch.

\#chatgpt-mermaid-\_r_2vg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2vg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2vg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2vg\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2vg\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2vg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2vg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2vg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2vg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2vg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2vg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vg\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2vg\_ p{margin:0;}#chatgpt-mermaid-\_r_2vg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vg\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vg\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2vg\_ .label text,#chatgpt-mermaid-\_r_2vg\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vg\_ .node rect,#chatgpt-mermaid-\_r_2vg\_ .node circle,#chatgpt-mermaid-\_r_2vg\_ .node ellipse,#chatgpt-mermaid-\_r_2vg\_ .node polygon,#chatgpt-mermaid-\_r_2vg\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2vg\_ .rough-node .label text,#chatgpt-mermaid-\_r_2vg\_ .node .label text,#chatgpt-mermaid-\_r_2vg\_ .image-shape .label,#chatgpt-mermaid-\_r_2vg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2vg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2vg\_ .rough-node .label,#chatgpt-mermaid-\_r_2vg\_ .node .label,#chatgpt-mermaid-\_r_2vg\_ .image-shape .label,#chatgpt-mermaid-\_r_2vg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2vg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2vg\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vg\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vg\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2vg\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2vg\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2vg\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vg\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2vg\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2vg\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vg\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2vg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2vg\_ .icon-shape,#chatgpt-mermaid-\_r_2vg\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2vg\_ .icon-shape p,#chatgpt-mermaid-\_r_2vg\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2vg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2vg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2vg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2vg\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2vg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2vg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2vg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2vg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2vg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2vg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2vg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2vg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2vg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2vg\_ .node rect,#chatgpt-mermaid-\_r_2vg\_ .node circle,#chatgpt-mermaid-\_r_2vg\_ .node ellipse,#chatgpt-mermaid-\_r_2vg\_ .node polygon,#chatgpt-mermaid-\_r_2vg\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2vg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2vg\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2vg\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2vg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Operation PREPAREDUser Cancels RunPersist CANCELLEDInvalidate Run OwnershipBlock New External Dispatch

Module 5 tests this behavior.

## 9.2 Cancellation after submission

Suppose the external action already reached the destination.

Cancellation cannot guarantee that the external action will be undone.

The correct workflow is:

```text
Cancellation requested
    ↓
Stop new work
    ↓
Preserve submitted operation identity
    ↓
Reconcile already in-flight operation
    ↓
Record actual outcome

```

## 9.3 Why reconciliation must continue after cancellation

Imagine a deployment commits just before cancellation.

If the cancellation mechanism prevents all recovery operations, the platform might never record the deployment's actual outcome.

That creates an operational blind spot.

Therefore, the reference permits reconciliation of previously submitted operations even when the run is cancelled.

It blocks new first-time dispatches.

## 9.4 A residual race

There is still a small interval between the final local cancellation check and sending the remote request.

A cancellation arriving during that interval may not prevent the remote action.

This is a general distributed-systems limitation.

The real destination must implement strong idempotency, authorization and, where supported, cancellation or status-query semantics.

The current design handles this by retaining operation identity and allowing reconciliation.

# Part 10 — Connecting persistence to Module 4 patches

Module 4 produced a patch manifest and test-verification record, but its writable workspace was temporary.

Module 5 connects those trusted artifacts to the durable workflow.

## 10.1 The handoff

\#chatgpt-mermaid-\_r_2vr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2vr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2vr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2vr\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2vr\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2vr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2vr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2vr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2vr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2vr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2vr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vr\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2vr\_ p{margin:0;}#chatgpt-mermaid-\_r_2vr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vr\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vr\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2vr\_ .label text,#chatgpt-mermaid-\_r_2vr\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vr\_ .node rect,#chatgpt-mermaid-\_r_2vr\_ .node circle,#chatgpt-mermaid-\_r_2vr\_ .node ellipse,#chatgpt-mermaid-\_r_2vr\_ .node polygon,#chatgpt-mermaid-\_r_2vr\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2vr\_ .rough-node .label text,#chatgpt-mermaid-\_r_2vr\_ .node .label text,#chatgpt-mermaid-\_r_2vr\_ .image-shape .label,#chatgpt-mermaid-\_r_2vr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2vr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2vr\_ .rough-node .label,#chatgpt-mermaid-\_r_2vr\_ .node .label,#chatgpt-mermaid-\_r_2vr\_ .image-shape .label,#chatgpt-mermaid-\_r_2vr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2vr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2vr\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vr\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vr\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2vr\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2vr\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2vr\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vr\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2vr\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2vr\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vr\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2vr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2vr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2vr\_ .icon-shape,#chatgpt-mermaid-\_r_2vr\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2vr\_ .icon-shape p,#chatgpt-mermaid-\_r_2vr\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2vr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2vr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2vr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2vr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2vr\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2vr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2vr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2vr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2vr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2vr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2vr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2vr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2vr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2vr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2vr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2vr\_ .node rect,#chatgpt-mermaid-\_r_2vr\_ .node circle,#chatgpt-mermaid-\_r_2vr\_ .node ellipse,#chatgpt-mermaid-\_r_2vr\_ .node polygon,#chatgpt-mermaid-\_r_2vr\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2vr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2vr\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2vr\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2vr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2vr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Module 4 Change WorkspaceTrusted Patch ManifestTest Verification RecordContent-Addressed ArtifactStoreDurable Run CheckpointRelease WorkspaceAwait ApprovalPrepare Effect Bound toPatch Digest

The artifact store computes content hashes and verifies them when loading.

That allows the control plane to retain a durable record after the private workspace is cleaned up.

## 10.2 Example checkpoint

The `DurableChangeWorkflow` receives the actual Module 4 manifest:

```text
manifest = app.patch_artifact()verification = app.verification_status()workflow.checkpoint_patch(    run_id="run-100",    worker_id="agent-worker",    generation=generation,    expected_version=0,    patch_manifest=manifest,    verification=verification,)

```

The bridge checks the run ID, repository, source revision, and manifest digest before saving the checkpoint.

## 10.3 Create an effect bound to the patch

Later:

```python
effect = workflow.effect_for_patch(    run_id="run-100",    capability="fake_release",    resource_id="staging-demo",    parameters={        "revision": "abc123"    },)

```

The effect includes the previously persisted patch-manifest digest.

If the patch identity changes, the earlier approval no longer matches.

## 10.4 An important limitation

The reference persists patch manifests and verification metadata.

It does not yet persist a complete reconstructable writable workspace or transparently resume Claude halfway through a model–tool exchange.

Thus Module 5 demonstrates durable workflow-stage recovery, not full restoration of every intermediate agent computation.

This is intentional and documented.

A future production design could add a signed patch bundle, source snapshot references, and a versioned conversation checkpoint protocol.

# Part 11 — End-to-end executed demonstration

The new `examples/durable_demo.py` combines real Module 4 patch handling with the new SQLite control plane.

It runs completely offline.

## 11.1 Scenario

1. Create a trusted source snapshot with an illustrative authorization defect.
2. Create an explicitly authorized change grant.
3. Run the existing fake-model change workflow.
4. Apply a bounded patch to a private workspace.
5. Confirm the original repository remains unchanged.
6. Store the actual patch manifest and verification record.
7. Checkpoint and suspend the durable run.
8. Close the private workspace.
9. Reopen the SQLite database.
10. Request approval for a fake staging operation.
11. Approve as a separate authenticated actor.
12. Consume approval and create a durable operation.
13. Simulate a remote commit followed by lost acknowledgment.
14. Reconcile by the original idempotency key.
15. Resume the suspended workflow and mark it completed.

## 11.2 Actual execution output

```text

Original protected: True
Persisted state: suspended
Acknowledgment loss: unknown
Recovered: completed
Remote dispatches: 1
Remote effects: 1
Resumed run state: completed
Audit events: 12


```

This is the result of executing the bundled demonstration.

What the demonstration proves

The original repository was not modified

Workflow state survived database reopening

Approval was bound to the exact patch-related effect

A lost acknowledgment did not cause another remote dispatch

The run resumed and reached a terminal state

The operation is simulated by a fake service. These results do not prove the behavior of an actual cloud deployment destination.

# Part 12 — Fault injection and adversarial tests

The cumulative project now passes 93 tests.

## 93 tests passed

64 inherited tests from Modules 2–4, plus 29 Module 5 tests.

## 12.1 Module 5 verification matrix

| Scenario                                | Expected result                  | Test result |
| --------------------------------------- | -------------------------------- | ----------- |
| Checkpoint survives database reopening  | Restore persisted record         | Pass        |
| Worker lease expires                    | New generation can claim         | Pass        |
| Stale worker commits checkpoint         | Reject                           | Pass        |
| Stale checkpoint version                | Reject                           | Pass        |
| Cross-tenant approval                   | Reject                           | Pass        |
| Requester approves own operation        | Reject                           | Pass        |
| Expired pending approval                | Reject                           | Pass        |
| Approved but expired before preparation | Reject                           | Pass        |
| Denied approval                         | No operation prepared            | Pass        |
| Operation payload changed               | Approval mismatch                | Pass        |
| Patch digest changed                    | Approval mismatch                | Pass        |
| Approval consumed twice                 | Reject second use                | Pass        |
| Unallowlisted capability                | Reject                           | Pass        |
| Unallowlisted resource                  | Reject                           | Pass        |
| Unauthorized requester/executor         | Reject                           | Pass        |
| Cancellation before dispatch            | No remote execution              | Pass        |
| Cancellation after submission           | Reconciliation remains possible  | Pass        |
| Remote success                          | Record completion                | Pass        |
| Remote commits, acknowledgment lost     | Mark unknown                     | Pass        |
| Recovery after acknowledgment loss      | Lookup, no duplicate dispatch    | Pass        |
| Crash after `SUBMITTED`                 | Lookup instead of blind resend   | Pass        |
| Stale operation worker                  | Reject stale outcome             | Pass        |
| Idempotency key with changed payload    | Reject conflict                  | Pass        |
| Artifact bytes tampered                 | Detect digest mismatch           | Pass        |
| Suspended run resumed                   | New generation, final checkpoint | Pass        |

The tests establish the stated behaviors under the reference's defined failure model.

They do not prove correctness under every possible database failure, host compromise, or external-service consistency condition.

# Part 13 — Run the complete project

Extract the archive:

Download eia-week8-module5.zip

## Install

```bash

cd eia-week8-module5

python3 -m venv .venv
source .venv/bin/activate

pip install -e '.[test]'


```

## Run all tests

```bash

pytest -q


```

Verified output:

```text

93 passed


```

## Run the durable recovery demonstration

```bash

PYTHONPATH=src python examples/durable_demo.py


```

## Run previous demonstrations

```bash

PYTHONPATH=src python examples/fake_demo.py

PYTHONPATH=src python examples/repository_demo.py

PYTHONPATH=src python examples/change_demo.py


```

This preserves the complete learning progression, rather than creating an unrelated standalone durability example.

# Part 14 — Production security and reliability review

The reference implementation now demonstrates several strong local guarantees.

But it is important to distinguish them from full production readiness.

| Design area                       | Status          | Remaining limitation                                         |
| --------------------------------- | --------------- | ------------------------------------------------------------ |
| Durable run contracts             | Implemented     | Local SQLite store                                           |
| Versioned checkpoints             | Implemented     | No automatic per-model-turn checkpointing                    |
| Worker fencing                    | Implemented     | Local DB-clock assumptions                                   |
| Durable suspension/resume         | Implemented     | Workflow-stage recovery                                      |
| Authenticated approval contracts  | Implemented     | Trusted actors supplied by embedding application             |
| Separation of requester/approver  | Implemented     | Basic roles only                                             |
| Expiry and one-use approval       | Implemented     | No separate enterprise IAM integration                       |
| Exact payload and patch binding   | Implemented     | Requires trusted artifact ingestion                          |
| Atomic operation preparation      | Implemented     | SQLite transaction                                           |
| Stable idempotency key            | Implemented     | Actual destination must honor it                             |
| Unknown-outcome reconciliation    | Implemented     | Fake destination lookup                                      |
| Cancellation                      | Implemented     | Cannot undo in-flight effects                                |
| Local artifact integrity          | Implemented     | No hardened multi-tenant object store                        |
| Audit events                      | Implemented     | Not cryptographically tamper-evident                         |
| Real protected deployment gateway | Not implemented | Requires credentials, final policy and destination contracts |
| Distributed queue/outbox          | Not implemented | Later production extension                                   |

## 14.1 Four risks to retain

First: real destinations need independent authorization. The fake service demonstrates idempotency but is not a production deployment gateway. Current policy, credentials, resource ownership, and emergency restrictions must be enforced by trusted services at actual dispatch.

Second: reconciliation depends on destination semantics. A destination that cannot reliably look up an operation by stable key may require a different recovery protocol, including manual reconciliation.

Third: SQLite is a local reference. A horizontally scaled platform must establish database-backed leases, clock consistency, replication, backups, and reliable scheduling notifications.

Fourth: workflow recovery is not transcript replay. Our checkpoints preserve trusted stages and artifacts. Recovering an interrupted Claude tool round still needs a separately defined, protocol-correct session checkpoint mechanism.

These are implementation boundaries, not minor configuration changes.

# Part 15 — Connections to Weeks 1–8

| Earlier learning                    | Applied in Module 5                                   |
| ----------------------------------- | ----------------------------------------------------- |
| Week 1 — Claude API                 | Model responses remain separate from business effects |
| Week 2 — Agent lifecycle            | Durable run state and termination                     |
| Week 3 — Tool security              | Protected external operation contracts                |
| Week 4 — Agent SDK                  | Session recovery distinguished from workflow recovery |
| Week 5 — Context and memory         | Artifacts and checkpoints persist trusted knowledge   |
| Week 6 — Human control              | Authenticated exact-operation approvals               |
| Week 6 — Reliability                | Idempotency and reconciliation                        |
| Week 6 — Security                   | Tenant authorization and separated actor roles        |
| Week 7 — Distributed infrastructure | Leases, generations and transactional state           |
| Week 7 — Evaluation                 | Crash and adversarial fault injection                 |
| Week 8, Module 2                    | Preserved the model execution kernel                  |
| Week 8, Module 3                    | Preserved secure repository access                    |
| Week 8, Module 4                    | Persisted change manifests and verification evidence  |
| Week 8, Module 5                    | Durable workflow and protected-operation control      |

# Module 5 — Knowledge consolidation

## Twelve principles to retain

1. Conversation persistence is not workflow durability. Trusted business progress must be recorded independently.
2. Use transactions for authoritative state changes. Partial approval consumption or operation preparation is unacceptable.
3. Pin run contracts. Recovery must not silently change the original execution authority.
4. Version checkpoints. Prevent concurrent workers from overwriting newer progress.
5. Fence stale workers. Lease expiry alone doesn't stop an old process.
6. Bind approval to an exact operation. Resource, parameters, run, and patch identity all matter.
7. Authenticate and separate approval roles. A model's conversational response isn't authorization.
8. Consume approvals atomically and once. Durable uniqueness belongs in the trusted store.
9. Record operation identity before dispatch. Recovery must know which logical effect may already exist.
10. Treat lost acknowledgment as uncertainty. A timeout does not prove failure.
11. Reconcile instead of blindly replaying. Use the destination's authoritative outcome and idempotency contract.
12. Cancellation stops new work but may not undo previous effects. Reconciliation must remain possible.
