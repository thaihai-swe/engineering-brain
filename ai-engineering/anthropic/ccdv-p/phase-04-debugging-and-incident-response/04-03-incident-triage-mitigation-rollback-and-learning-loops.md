---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 4.3 — Incident Triage, Mitigation, Rollback and Learning Loops**

**Phase 4 — Debugging, Troubleshooting and Failure Resolution**

4.1 — Multi-Turn and Multi-Agent Failure Diagnosis

4.2 — Model, Harness, Tool and Retrieval Fault Isolation

4.3 — Incident Triage, Mitigation, Rollback and Learning Loops

In Lesson 4.1, we learned how to reconstruct complex failures across conversation turns and agent interactions.

In Lesson 4.2, we learned how to isolate failures across the model, harness, tools and retrieval pipeline.

In this lesson, we focus on what engineering teams should do when these failures occur in production, affect real users and require immediate intervention.

The objective is not simply to fix an AI application. It is to establish a systematic operational process that **minimizes business impact, restores safe operation and prevents future incidents.**

## **1. Learning objectives**

By the end of this lesson, you should understand:

- Incident detection, classification and prioritization.
- Severity, blast radius and business impact assessment.
- Incident triage and response workflows.
- Containment, mitigation, remediation and recovery.
- Model, prompt, harness, tool and retrieval rollback strategies.
- Kill switches, circuit breakers and graceful degradation.
- Stateful agent recovery and external side-effect reconciliation.
- Canary deployments and automated rollback.
- Incident communication and operational governance.
- Blameless postmortems and root cause analysis.
- Continuous learning loops and regression prevention.

We will continue using an **Enterprise Banking Knowledge and Operations Assistant powered by Claude** as our reference application.

## **2. Understanding production incidents from first principles**

### **2.1 What is a production incident?**

A production incident is an unplanned event that causes, or threatens to cause, unacceptable degradation of a production service or business outcome.

In traditional software engineering, incidents frequently involve availability, latency or infrastructure failures.

AI applications introduce additional incident categories.

| Traditional software incident  | AI application incident                              |
| ------------------------------ | ---------------------------------------------------- |
| Application unavailable        | Assistant produces systematically incorrect answers  |
| Database outage                | Retrieval returns outdated banking policies          |
| API timeout                    | Agent repeatedly invokes the same tool               |
| Invalid response format        | Structurally valid but semantically incorrect output |
| Unauthorized database access   | Agent attempts unauthorized tool execution           |
| Excessive infrastructure usage | Uncontrolled token and tool consumption              |
| Failed deployment              | Prompt update causes business-quality regression     |

An AI application can remain technically available while experiencing a serious production incident.

### **2.2 Failure versus incident versus problem**

| Concept  | Definition                                          | Example                                                |
| -------- | --------------------------------------------------- | ------------------------------------------------------ |
| Fault    | Underlying defect or adverse condition              | Incorrect retrieval filter                             |
| Failure  | Observable deviation from expected behavior         | Assistant provides incorrect policy                    |
| Incident | Production event requiring operational intervention | Many employees receive incorrect compliance guidance   |
| Problem  | Underlying cause of one or more incidents           | Insufficient retrieval regression testing              |
| Change   | Modification to the system                          | Correcting and redeploying the retrieval configuration |

Incident management focuses on restoring acceptable service.

Problem management focuses on understanding and addressing underlying causes.

These activities are complementary but have different immediate objectives.

### **2.3 The incident management lifecycle**

Conceptual incident response lifecycle. Investigation, communication and mitigation may occur concurrently.

The learning loop connects production incidents back to architecture, engineering, evaluation and operational readiness.

Without this feedback loop, teams may repeatedly resolve the same category of failure.

## **3. Incident detection**

### **3.1 Sources of incident signals**

Production incidents can be detected through several complementary mechanisms.

| Detection source       | Example                                                |
| ---------------------- | ------------------------------------------------------ |
| SLO monitoring         | Grounded answer rate drops below its target            |
| Burn-rate alerting     | Availability error budget is rapidly consumed          |
| Distributed tracing    | Repeated agent execution loops                         |
| Production evaluations | Increased incorrect policy recommendations             |
| Drift detection        | Unexpected changes in tool-selection behavior          |
| Security monitoring    | Unauthorized access attempts                           |
| Cost monitoring        | Token consumption increases dramatically               |
| User feedback          | Employees report incorrect approval guidance           |
| Human review           | Compliance specialists identify unsafe recommendations |
| Synthetic monitoring   | Reference banking workflow fails                       |

Lessons 3.1–3.4 established the observability capabilities required to detect these conditions.

### **3.2 Detection does not establish root cause**

Consider the following monitoring dashboard.

### **Enterprise banking assistant — Incident signals**

Simulated production telemetry

API availability

# **99.98%**

Target: 99.9%

Task success

# **82.4%**

Target: 98%

Groundedness

# **84.1%**

Target: 98%

P95 latency

# **8.2 s**

Target: 5 s

Tool calls per task

# **7.6**

Baseline: 2.3

Cost per successful task

# **$0.19**

Baseline: $0.04

These signals establish that production behavior has degraded.

They do not establish whether the responsible component is the model, harness, retrieval service or tool integration.

Incident detection identifies that intervention may be necessary. Fault isolation establishes why the failure occurs.

## **4. Incident triage**

### **4.1 What is incident triage?**

Incident triage is the initial process of assessing a production incident to determine its urgency, scope, severity and immediate response requirements.

During triage, engineering teams should answer several questions.

| Question                                         | Purpose                           |
| ------------------------------------------------ | --------------------------------- |
| What is failing?                                 | Identify the observable symptom   |
| When did it begin?                               | Establish the incident timeline   |
| Which workflows are affected?                    | Determine the scope               |
| How many users are affected?                     | Estimate the blast radius         |
| What is the business impact?                     | Establish operational priority    |
| Is confidential information exposed?             | Assess security consequences      |
| Are external actions being executed incorrectly? | Assess side-effect risk           |
| What recently changed?                           | Identify potential causal factors |
| Is the failure still propagating?                | Determine containment urgency     |
| What safe mitigation is available?               | Reduce immediate impact           |

Triage is not intended to complete a comprehensive root cause investigation before any action is taken.

For severe incidents, containment may be necessary before the root cause is fully understood.

### **4.2 Incident severity**

Severity describes the seriousness of an incident.

The following classification is an illustrative enterprise incident policy.

**SEV-1 — Critical**\
Confirmed sensitive data disclosure, unauthorized financial execution or widespread critical business failure.

Immediate incident response and containment.

**SEV-2 — High**\
Major workflow degradation, widespread incorrect answers or significant SLO violations.

Urgent engineering intervention.

**SEV-3 — Moderate**\
Localized degradation with limited business impact and available workarounds.

Prioritized investigation and correction.

**SEV-4 — Low**\
Minor defects, noncritical inefficiencies or limited usability issues.

Normal engineering backlog and monitoring.

Actual severity definitions, escalation requirements and response obligations must be established by the organization.

### **4.3 Severity versus priority**

Severity describes the magnitude of the incident.

Priority describes how urgently it should be addressed.

For example, a defect affecting a small number of regulatory reporting requests may have a limited blast radius but still require urgent attention because of regulatory obligations and business deadlines.

Conversely, a formatting issue affecting many users may have a large blast radius but relatively low business consequences.

| Factor                   | Influence on prioritization              |
| ------------------------ | ---------------------------------------- |
| Number of affected users | Scope of impact                          |
| Business criticality     | Consequence of failure                   |
| Security exposure        | Confidentiality and integrity risks      |
| Financial consequences   | Potential loss or incorrect transactions |
| Regulatory obligations   | Compliance requirements                  |
| Reversibility            | Difficulty of correcting the impact      |
| Available workaround     | Ability to continue operating safely     |
| Ongoing propagation      | Potential for additional damage          |

### **4.4 Blast radius**

Blast radius describes the scope of actual or potential impact caused by a failure.

For enterprise AI applications, the blast radius may be measured across tenants, business workflows, user groups, model versions, prompt versions, tools, retrieval indexes and geographical regions.

A well-designed architecture supports targeted containment.

For example, disabling a defective financial operations tool for one affected workflow may be preferable to disabling the entire knowledge assistant, provided the unaffected functionality can operate safely.

### **4.5 Interactive incident triage simulator**

### **Incident classification laboratory**

Incident scope

Isolated requests

Multiple workflows or users

Entire application

Primary business impactIncorrect business recommendations

Incident impact is continuing

Illustrative severity classification

# **SEV-2**

**Recommended initial response**

Mobilize the responsible engineering team, determine affected cohorts and initiate safe mitigation.\
Ongoing impact: prioritize containment while investigating the cause.

Simplified teaching policy. Real classification also depends on regulatory obligations, financial impact, affected data and organizational incident procedures.

**Certification principle:** Prioritize incidents according to business and security impact, not solely the number of failed API requests.

## **5. Incident response organization**

A complex production incident requires coordinated decision-making, not multiple engineers independently changing different components.

Google's SRE incident management guidance emphasizes structured incident coordination, effective mitigation and organizational learning.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://sre.google\&sz=32)

Root Cause Analysis for Probing Incident+1



### **5.1 Incident response roles**

| Role                   | Responsibility                                            |
| ---------------------- | --------------------------------------------------------- |
| Incident Commander     | Coordinates incident response and prioritizes actions     |
| Operations Lead        | Coordinates containment, mitigation and recovery          |
| Technical Lead         | Directs technical diagnosis                               |
| Communications Lead    | Maintains stakeholder communication                       |
| Security Lead          | Assesses security and privacy consequences                |
| Business Domain Expert | Validates business impact and domain-specific correctness |
| Incident Scribe        | Records decisions, evidence, actions and timestamps       |

In smaller organizations, one individual may perform multiple roles. The important requirement is clear responsibility and coordinated execution.

### **5.2 Why coordination matters**

Suppose an incident affects a Claude-powered banking application.

Without coordination:

- One engineer changes the prompt.
- Another engineer switches the model.
- A third engineer rebuilds the retrieval index.
- An operations engineer restarts the application.

The application may recover, but the team cannot easily establish which modification restored acceptable behavior.

Some changes could introduce additional failures or destroy diagnostic evidence.

A coordinated incident response separates immediate mitigation from controlled root cause investigation.

### **5.3 Parallel incident response workstreams**

The investigation team can continue collecting evidence while the operations team applies an approved mitigation.

There is no requirement to finish root cause analysis before reducing ongoing customer or business harm.

## **6. Containment, mitigation, remediation and recovery**

These four concepts are closely related but have different purposes.

### **6.1 Understanding the differences**

| Activity    | Primary objective                       | Banking assistant example                     |
| ----------- | --------------------------------------- | --------------------------------------------- |
| Containment | Prevent additional harm                 | Disable the affected financial execution tool |
| Mitigation  | Reduce immediate impact                 | Route employees to a read-only workflow       |
| Remediation | Correct the underlying defect           | Repair tool result normalization              |
| Recovery    | Restore and verify acceptable operation | Gradually reenable the corrected capability   |

A single intervention may accomplish more than one of these objectives.

For example, rolling back a defective prompt may both contain the regression and mitigate user impact.

### **Incident impact throughout the response lifecycle**

Illustrative impact trajectory. Actual incidents may exhibit multiple degradation and recovery periods.

### **6.2 Containment**

Containment focuses on limiting the blast radius.

Examples include disabling a write-capable tool, isolating affected tenants, pausing a compromised agent, stopping a rollout, quarantining a defective retrieval index or restricting a high-risk workflow.

For an incident involving potential unauthorized financial execution, disabling the affected execution capability may be necessary even when the root cause is uncertain.

### **6.3 Mitigation**

Mitigation reduces the immediate operational impact of an incident.

| Incident condition              | Possible mitigation                             |
| ------------------------------- | ----------------------------------------------- |
| Model provider unavailable      | Route to an approved fallback model             |
| Prompt regression               | Restore a previously validated prompt           |
| Retrieval degradation           | Use an approved knowledge snapshot              |
| Tool dependency unavailable     | Switch to read-only functionality               |
| Excessive agent iterations      | Enforce stricter execution limits               |
| High-risk recommendation errors | Require human review                            |
| Token cost surge                | Restrict expensive workflows or context budgets |

Mitigation does not necessarily eliminate the underlying defect.

An approved temporary workaround may restore acceptable service while engineers continue investigating.

### **6.4 Remediation**

Remediation addresses the responsible failure mechanism.

For example, the engineering team may correct a defective tool schema, repair a state transition, fix a retrieval filter or redesign an ambiguous agent handoff contract.

This requires evidence from the diagnostic techniques covered in Lessons 4.1 and 4.2.

### **6.5 Recovery**

Recovery involves restoring production functionality and establishing evidence that the service is operating safely again.

Recovery is not simply the completion of a deployment.

It requires verification of business correctness, safety invariants, operational reliability and affected workflow behavior.

**Certification principle:** Mitigate ongoing impact first, investigate the underlying cause systematically, and verify recovery before declaring resolution.

## **7. AI-specific mitigation mechanisms**

### **7.1 Kill switches**

A kill switch provides an authorized mechanism to disable a capability immediately.

For an agentic banking application, kill switches can operate at different scopes.

| Kill switch scope | Effect                                   |
| ----------------- | ---------------------------------------- |
| Application       | Disable the entire assistant             |
| Model             | Disable a particular model configuration |
| Agent             | Disable a specialized agent              |
| Workflow          | Disable a specific business capability   |
| Tool              | Prevent invocation of a particular tool  |
| Tenant            | Restrict affected tenant functionality   |
| Write operations  | Prevent all state-changing actions       |
| Autonomy mode     | Require human approval before actions    |

A kill switch should be enforced by the runtime rather than relying on the model to interpret a newly added instruction.

Emergency restrictions should be independently enforceable even when an existing run has a pinned effective configuration.

The original configuration can remain immutable for auditability while current emergency policy prevents unsafe execution.

### **7.2 Circuit breakers**

A circuit breaker temporarily prevents repeated calls to a failing dependency.

Suppose an external banking API becomes unavailable.

Without a circuit breaker, thousands of agent requests may continue attempting tool calls, consuming tokens, increasing latency and overloading the dependency.

A circuit breaker detects persistent failure and temporarily blocks calls.

| State     | Behavior                                         |
| --------- | ------------------------------------------------ |
| Closed    | Normal requests are allowed                      |
| Open      | Requests are blocked or redirected               |
| Half-open | Limited test requests assess dependency recovery |

Circuit breakers protect the application and downstream systems from cascading failures.

They should not automatically retry non-idempotent operations whose previous outcomes remain uncertain.

### **7.3 Kill switch versus circuit breaker**

| Dimension       | Kill switch                                | Circuit breaker                     |
| --------------- | ------------------------------------------ | ----------------------------------- |
| Primary purpose | Emergency capability restriction           | Dependency failure containment      |
| Activation      | Authorized manual or policy-driven action  | Usually automatic                   |
| Trigger         | Security, quality or operational risk      | Failure thresholds                  |
| Scope           | Application, workflow, agent or tool       | Typically a dependency or operation |
| Recovery        | Explicit authorized reenablement or policy | Controlled recovery probes          |

A kill switch is a safety and operational control.

A circuit breaker is primarily a resilience mechanism.

### **7.4 Graceful degradation**

Graceful degradation allows the application to continue providing a reduced but safe capability during an incident.

### **Example service degradation hierarchy**

**Level 0 — Full capability**

Retrieval, reasoning and authorized execution

**Level 1 — Restricted execution**

High-risk actions require human approval

**Level 2 — Read-only assistant**

Knowledge retrieval and explanation only

**Level 3 — Verified information only**

Approved documents and static guidance

**Level 4 — Suspend affected service**

Refer users to authorized manual processes

Conceptual capability levels, not measured availability percentages.

For example, if the financial execution tool becomes unreliable, the assistant may continue explaining policies while clearly stating that it cannot verify or perform financial actions.

The application should not fabricate a successful tool result to preserve the appearance of normal operation.

### **7.5 Fallback models**

A fallback model is an alternative model used when the primary model becomes unavailable or unsuitable.

However, switching models introduces potential compatibility risks.

| Compatibility area    | Required verification                                |
| --------------------- | ---------------------------------------------------- |
| Instruction following | Existing prompts remain effective                    |
| Tool calling          | Tool definitions and call semantics remain supported |
| Structured outputs    | Required schemas remain compatible                   |
| Safety behavior       | Existing risk controls remain effective              |
| Context capacity      | Required evidence fits the supported context         |
| Business quality      | Reference tasks meet acceptance requirements         |
| Governance            | Model deployment and data processing are authorized  |

A fallback model must be evaluated before an incident occurs.

Automatically switching to an unvalidated model may restore infrastructure availability while reducing business correctness or safety.

## **8. Rollback fundamentals**

### **8.1 What is rollback?**

Rollback restores a previously validated configuration, artifact or deployment version after a new version introduces unacceptable behavior.

In traditional software engineering, rollback often means reverting application code.

In AI applications, behavior depends on a broader configuration surface.

| Rollback target         | Example                                            |
| ----------------------- | -------------------------------------------------- |
| Model version           | Restore a previous supported model                 |
| Prompt                  | Restore previous system instructions               |
| Harness                 | Restore a validated execution runtime              |
| Tool contract           | Restore compatible input and output schemas        |
| Tool adapter            | Restore previous transformation behavior           |
| Retrieval index         | Restore a validated index snapshot                 |
| Embedding configuration | Restore compatible embedding and search components |
| Reranker                | Restore previous ranking behavior                  |
| Agent configuration     | Restore previous routing and delegation rules      |
| Feature flag            | Disable a newly introduced capability              |
| Context policy          | Restore previous context-selection rules           |

A rollback may involve one component or a coordinated set of compatible components.

### **8.2 AI release manifest**

Consider a versioned AI application release.

```
release:
  id: banking-assistant-v2.8

  model:
    version: approved-model-B

  prompt:
    version: prompt-v18

  harness:
    version: harness-v7

  retrieval:
    index: policy-index-v12
    embedding: embedding-v3
    reranker: reranker-v4

  tools:
    approval_lookup: v3
    policy_search: v5

  agent_configuration:
    version: agents-v6

  evaluation:
    reference_suite: banking-evals-v9
```

If production quality deteriorates, this manifest provides the configuration evidence required to identify changed components and reconstruct the release.

It also supports restoration of a previously validated combination rather than an arbitrary mixture of versions.

### **8.3 Rollback versus roll-forward**

| Strategy            | Description                                           | Appropriate condition                                                |
| ------------------- | ----------------------------------------------------- | -------------------------------------------------------------------- |
| Rollback            | Restore a previous validated version                  | New release caused degradation and the previous version remains safe |
| Roll-forward        | Deploy a corrected newer version                      | Previous version is incompatible, insecure or obsolete               |
| Feature disablement | Disable only the affected functionality               | Fault is localized and independent capability remains safe           |
| Traffic rerouting   | Shift requests to a healthy deployment                | Parallel validated deployment is available                           |
| Manual intervention | Transfer affected cases to authorized human operators | Automated functionality cannot safely continue                       |

Rollback is not automatically the safest action.

For example, restoring an old retrieval index may reintroduce outdated regulatory information. Restoring an older harness may reintroduce a known authorization vulnerability.

The previous version must remain valid for the current operating environment.

### **8.4 Rollback compatibility**

### **Version compatibility example**

| **Component**   | **Validated baseline** | **New release** |
| --------------- | ---------------------- | --------------- |
| Model           | M1                     | M2              |
| Prompt          | P12                    | P13             |
| Harness         | H6                     | H7              |
| Tool schema     | T2                     | T3              |
| Retrieval index | R8                     | R9              |

Potentially incompatible partial rollback

M2

P12

H7

T3

R9

Restoring P12 alone may be unsafe if it expects the previous T2 tool contract.

Dependencies and compatibility contracts should determine whether isolated rollback is acceptable.

### **8.5 The rollback execution process**

A controlled rollback normally involves confirming the incident scope, identifying a compatible known-good release, restricting affected operations, restoring the selected artifacts, reconciling in-flight workflows, running recovery evaluations and monitoring the restored service.

The rollback decision, artifact versions and resulting operational evidence should be recorded.

## **9. Stateful agent rollback and recovery**

### **9.1 Why agent rollback is more complex**

A stateless application can often restore its previous code version and begin processing new requests.

A stateful agent may already have:

- Persisted conversation history.
- Completed subtasks.
- Modified business records.
- Executed external tools.
- Requested human approvals.
- Delegated work to other agents.
- Saved execution checkpoints.

Rolling back the application does not automatically reverse those effects.

### **9.2 Configuration rollback versus business-state rollback**

**Configuration rollback**

Restores previous model, prompt, harness or tool configuration.

Example: Prompt v18 → v17

**Business-state correction**

Reconciles or compensates for actions already performed.

Example: Investigate an incorrectly submitted transaction.

These are fundamentally different operations.

Restoring a prompt does not reverse a payment, revoke a disclosed document or remove information already delivered to a user.

Business-state corrections require independently authorized procedures.

### **9.3 Handling in-flight executions**

Suppose an application has 500 active agent runs when a defective harness version is detected.

Different runs may require different recovery decisions.

| Run condition                               | Possible recovery decision                         |
| ------------------------------------------- | -------------------------------------------------- |
| Not yet started                             | Route to validated deployment                      |
| Read-only execution in progress             | Drain, cancel or restart safely                    |
| Waiting for human approval                  | Pause and revalidate before resuming               |
| Tool action proposed but not dispatched     | Block or cancel pending execution                  |
| External operation possibly committed       | Reconcile authoritative status                     |
| External operation confirmed complete       | Preserve committed outcome and assess compensation |
| State corrupted                             | Restore or reconstruct validated state             |
| Configuration incompatible with new runtime | Migrate safely or terminate and restart            |

A runtime should avoid silently switching the model, prompt or tool contract halfway through a run.

Where emergency controls must restrict an existing run, record the restriction explicitly and decide whether the run can safely continue.

### **9.4 Checkpoints and resumability**

A checkpoint is a persisted, validated representation of workflow progress.

```
checkpoint:
  run_id: banking-run-001
  checkpoint_id: checkpoint-004

  release:
    harness: v7
    prompt: v18
    tool_contract: v3

  completed_tasks:
    - customer_verification
    - policy_retrieval

  pending_tasks:
    - approval_verification
    - final_authorization

  external_effects:
    committed_operations: []
    uncertain_operations: []

  business_state_version: 12
```

Before resuming from this checkpoint, the system must determine whether its configuration, state and authorization remain valid.

A checkpoint is not inherently safe merely because it was successfully persisted.

### **9.5 Compensating transactions**

When an external operation has already been committed, conventional rollback may be impossible.

A compensating transaction is a new, authorized business operation intended to counteract a previous operation where possible.

For example, a banking system may require an approved reversal workflow rather than deletion of the original transaction record.

Compensation must follow applicable business controls, audit requirements and authorization rules.

It is not equivalent to retrying or undoing a model response.

### **9.6 Uncertain execution outcomes**

**Certification principle:** Rolling back application configuration does not undo external side effects. Reconcile authoritative business state before restarting affected workflows.

## **10. Canary deployment and automated rollback**

### **10.1 What is a canary deployment?**

A canary deployment exposes a new application version to a limited portion of production traffic before wider adoption.

The candidate release is evaluated against a stable reference version.

### **Illustrative progressive deployment**

Initial deployment

5% candidate

Expanded validation

25% candidate

Broader deployment

50% candidate

Full deployment

100% candidate

Stable release

Candidate release

Each expansion requires satisfactory evaluation evidence. Traffic percentages are illustrative.

Canary deployment reduces exposure to defects that were not detected during offline evaluation.

However, it does not replace offline evaluations, security testing or mandatory runtime controls.

### **10.2 AI-specific canary metrics**

Traditional canary deployments frequently compare error rates, latency and resource usage.

AI deployments must also evaluate semantic quality and business outcomes.

| Metric                       | Purpose                              |
| ---------------------------- | ------------------------------------ |
| Task success rate            | Detect business-quality regressions  |
| Groundedness                 | Detect unsupported generated claims  |
| Structured output compliance | Detect contract violations           |
| Tool argument validity       | Detect incorrect action proposals    |
| Authorization enforcement    | Detect safety-control regressions    |
| Human override rate          | Detect degraded decision quality     |
| P95 latency                  | Detect performance degradation       |
| Cost per successful task     | Detect economic regressions          |
| Evaluation coverage          | Detect insufficient quality evidence |

Comparisons should use comparable traffic populations and account for delayed evaluation results.

The candidate should not automatically advance merely because no evaluation failures have been recorded. Missing evaluation coverage is not evidence of acceptable quality.

### **10.3 Shadow deployment versus canary deployment**

| Dimension           | Shadow deployment                               | Canary deployment                           |
| ------------------- | ----------------------------------------------- | ------------------------------------------- |
| User-visible output | Candidate output is not served                  | Candidate serves limited production traffic |
| External effects    | Candidate effects should be blocked or isolated | Authorized production effects may occur     |
| Primary purpose     | Compare candidate behavior safely               | Validate real production behavior           |
| Risk                | Lower user-facing exposure                      | Limited but real exposure                   |
| Limitation          | Does not fully reproduce live interactions      | Requires stronger production controls       |

Shadow deployment is especially valuable when evaluating an agent that proposes sensitive business actions.

The shadow agent can generate proposed actions, but those actions must not be executed against production systems.

### **10.4 Interactive automated rollback simulator**

### **Canary release decision laboratory**

Reference release: 98.5% task success, 3.8-second P95 latency.

Candidate traffic

5%

Candidate task success

96.0%

Candidate P95 latency

4.5 s

Evaluation coverage

95%

Evaluated candidate requests

Confirmed critical security violation

Production traffic allocation

95% stable

5% candidate

Task success ≥ 97%

P95 latency ≤ 5 seconds

Evaluation coverage ≥ 90%

At least 200 evaluated requests

No confirmed critical security violation

Deployment decision

## **ROLLBACK CANDIDATE**

The candidate violates illustrative release criteria. Restore the compatible validated deployment.Reset exampleSimplified teaching policy. Real release decisions require statistically justified thresholds, risk segmentation, observation windows and explicit safety criteria.

### **10.5 Automated rollback safeguards**

Automated rollback should be designed carefully.

| Safeguard                        | Purpose                                            |
| -------------------------------- | -------------------------------------------------- |
| Version compatibility validation | Prevent incompatible artifact combinations         |
| Minimum sample requirements      | Avoid decisions based on insufficient observations |
| Sustained degradation windows    | Filter transient anomalies                         |
| Critical safety override         | Permit immediate containment                       |
| Rollback cooldown                | Avoid repeated deployment oscillation              |
| Maximum automated attempts       | Prevent uncontrolled recovery loops                |
| State reconciliation             | Protect in-flight and committed operations         |
| Audit recording                  | Preserve evidence of automated decisions           |
| Human escalation                 | Handle ambiguous or high-risk recovery conditions  |

Automated rollback must not inadvertently bypass business authorization or restore a version with a known critical vulnerability.

## **11. Recovery verification**

### **11.1 Deployment success versus incident resolution**

Consider a team that rolls back a defective prompt successfully.

The deployment platform reports:

```
Deployment status: SUCCESS
```

Can the team now declare the incident resolved?

Not necessarily.

The application must demonstrate that the affected business outcomes have recovered.

| Verification layer | Required evidence                                 |
| ------------------ | ------------------------------------------------- |
| Infrastructure     | Service is available                              |
| Model              | Inference requests complete                       |
| Harness            | Workflows terminate correctly                     |
| Tool               | Authorized operations produce valid results       |
| Retrieval          | Relevant authoritative evidence is available      |
| Business quality   | Affected tasks meet acceptance requirements       |
| Safety             | Mandatory policy controls remain effective        |
| State integrity    | In-flight and committed operations are reconciled |
| Monitoring         | Sufficient telemetry confirms sustained recovery  |

### **11.2 Recovery exit criteria**

Recovery exit criteria should be defined before an incident occurs where practical.

For our illustrative banking assistant, the criteria might include:

| Indicator                      | Illustrative recovery requirement              |
| ------------------------------ | ---------------------------------------------- |
| Grounded answer rate           | At least 98%                                   |
| Task success rate              | At least 98%                                   |
| P95 latency                    | No more than 5 seconds                         |
| Tool contract compliance       | At least 99.9%                                 |
| Critical authorization tests   | All mandatory tests pass                       |
| Affected workflow evaluations  | Meet approved release criteria                 |
| Uncertain financial operations | Reconciled or formally escalated and contained |
| Evaluation coverage            | Sufficient for the affected population         |

Critical safety controls must not be treated as ordinary error-budget allowances.

### **11.3 Monitoring recovery**

### **Illustrative incident recovery trend**

Task successQuality SLO

75%81.25%87.5%93.75%100%09:0009:1009:2009:3009:4009:5010:0010:10

| 09:10       | Quality degradation detected  |
| ----------- | ----------------------------- |
| 09:20       | Incident declared             |
| 09:30       | Affected capability contained |
| 09:40       | Rollback completed            |
| 09:50–10:10 | Recovery evaluated            |

Synthetic timeline. Actual resolution depends on the organization's verification window and outstanding business or security impact.

An incident should not be considered resolved simply because alerts have stopped firing.

Alerts may stop because traffic decreased, monitoring became unavailable or sampling changed.

Recovery requires affirmative evidence that acceptable behavior has been restored.

## **12. Incident communication and evidence preservation**

### **12.1 Incident communication**

Effective communication reduces confusion during high-pressure operational events.

An incident update should distinguish confirmed facts from unverified hypotheses.

| Communication field | Example                                           |
| ------------------- | ------------------------------------------------- |
| Current status      | Affected workflow suspended                       |
| Confirmed impact    | Incorrect approval recommendations detected       |
| Affected scope      | Corporate banking eligibility workflow            |
| Unknowns            | Whether any external operations were committed    |
| Actions taken       | Write-capable tools restricted                    |
| Investigation       | Reviewing tool normalization and release changes  |
| Next decision       | Reenable read-only functionality after validation |

Avoid reporting an unconfirmed root cause as established fact.

### **12.2 Evidence preservation**

Before modifying or rolling back affected components, preserve sufficient authorized evidence where practical and without unnecessarily delaying urgent containment.

Useful evidence includes release identifiers, prompt versions, effective configuration, trace correlations, state-transition records, normalized tool results, retrieval provenance, monitoring measurements and incident decisions.

Sensitive data must remain protected throughout the investigation.

Do not indiscriminately export confidential prompts, customer records or authentication information into incident channels.

### **12.3 Example incident record**

```
incident:
  id: INC-EXAMPLE-001
  severity: SEV-1
  status: contained

  affected_capability:
    corporate_approval_assessment

  confirmed_impact:
    incorrect_authorization_recommendations

  external_operation_status:
    reconciliation_required

  containment:
    write_tools: disabled
    affected_workflow: suspended

  evidence:
    release: banking-assistant-v2.8
    prompt: v18
    harness: v7
    tool_adapter: v3

  root_cause:
    status: under_investigation

  recovery:
    previous_release: v2.7
    compatibility_validation: required
    business_evaluation: required
```

The record makes known conditions, unknown conditions and required decisions explicit.

It does not invent a root cause or claim successful recovery before verification.

## **13. Root cause analysis and blameless postmortems**

### **13.1 What is a postmortem?**

A postmortem is a structured analysis conducted after an incident to document its impact, understand contributing causes, evaluate the response and establish improvements.

Google's SRE approach emphasizes blameless postmortems as a mechanism for improving system reliability and organizational learning.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://sre.google\&sz=32)

Postmortem Practices for Incident Management+1



A postmortem should explain why the system allowed an incident to occur, rather than simply identifying the individual who made the last change.

### **13.2 Blame-oriented versus system-oriented analysis**

| Blame-oriented analysis                   | System-oriented analysis                                   |
| ----------------------------------------- | ---------------------------------------------------------- |
| Engineer deployed an incorrect prompt     | Why did release evaluations fail to detect the regression? |
| Operator selected the wrong configuration | Why was an incompatible configuration permitted?           |
| Model generated an incorrect tool call    | Why did deterministic validation fail to reject it?        |
| Reviewer missed an incorrect answer       | Was the review process sufficiently reliable?              |
| Developer introduced an adapter defect    | Why were semantic contract tests missing?                  |

Blamelessness does not mean eliminating accountability.

It means focusing accountability on constructive engineering improvements rather than personal punishment for good-faith mistakes.

### **13.3 Root cause analysis using the Five Whys**

Consider a banking assistant that incorrectly recommends proceeding with an unapproved operation.

**1**

**Why was the final recommendation incorrect?**\
The model received a tool result indicating approval was complete.

**2**

**Why did the tool result indicate approval?**\
The adapter converted HTTP 200 into a successful business authorization.

**3**

**Why did the adapter perform that conversion?**\
The integration contract did not distinguish transport success from business status.

**4**

**Why was the defect not detected during testing?**\
The regression suite tested successful API responses but omitted pending and rejected outcomes.

**5**

**Why did the application permit the incorrect recommendation?**\
No independent authorization validation protected the final business outcome.

This analysis reveals multiple improvements: tool contract correction, expanded regression coverage and independent authorization validation.

The Five Whys technique is useful, but complex distributed incidents may have multiple interacting causes. Do not force every incident into a single linear explanation.

### **13.4 Root cause versus contributing factors**

| Classification              | Example                                    |
| --------------------------- | ------------------------------------------ |
| Trigger                     | Deployment of a new tool adapter           |
| Initiating defect           | Incorrect business-status normalization    |
| Contributing factor         | Ambiguous tool contract                    |
| Missing preventive control  | Incomplete negative testing                |
| Missing containment control | No independent authorization verification  |
| Detection weakness          | Monitoring focused on HTTP success         |
| Recovery weakness           | Rollback compatibility had not been tested |

A high-quality postmortem addresses the entire causal system.

### **13.5 Fishbone analysis**

A fishbone diagram organizes competing causal categories.

Four technical fault domains from Lesson 4.2. A complete investigation may also examine release processes, testing, organizational controls and external dependencies.

The diagram supports hypothesis generation. Controlled experiments are still required to confirm causal contributions.

## **14. Corrective and preventive actions (CAPA)**

### **14.1 Corrective action**

A corrective action addresses a confirmed existing defect.

Examples include repairing tool normalization, restoring missing context fields, correcting prompt instructions and fixing invalid state transitions.

### **14.2 Preventive action**

A preventive action reduces the likelihood or impact of similar future defects.

Examples include introducing semantic contract tests, adding critical workflow evaluation gates, enforcing deterministic policy checks and implementing safer rollback procedures.

| Dimension    | Corrective action          | Preventive action                    |
| ------------ | -------------------------- | ------------------------------------ |
| Focus        | Confirmed defect           | Future recurrence or related defects |
| Example      | Fix pending-status mapping | Test every supported business status |
| Objective    | Restore correctness        | Strengthen systemic reliability      |
| Verification | Defective case passes      | Broader failure class is covered     |

### **14.3 CAPA action register**

| Action                                 | Type       | Completion evidence                      |
| -------------------------------------- | ---------- | ---------------------------------------- |
| Correct approval status normalization  | Corrective | Adapter contract tests pass              |
| Reject ambiguous execution results     | Preventive | Negative integration tests pass          |
| Independently verify authorization     | Preventive | Unauthorized actions are blocked         |
| Expand pending and rejected test cases | Preventive | Regression coverage is demonstrated      |
| Add approval correctness monitoring    | Preventive | Monitoring detects simulated degradation |
| Exercise rollback and state recovery   | Preventive | Controlled recovery exercise succeeds    |

In an actual incident, every accepted action should have an assigned owner, priority, target date and measurable completion criteria.

A postmortem without tracked corrective actions is documentation, not a complete improvement process.

## **15. Continuous learning loops**

### **15.1 What is a learning loop?**

A learning loop converts production experience into systematic improvements in application behavior, architecture, engineering processes and operational controls.

It does not necessarily involve model retraining or fine-tuning.

Most production AI incidents can generate improvements in several other areas.

The final stage feeds back into production execution, where monitoring measures the effectiveness of the improvements.

### **15.2 Different learning mechanisms**

| Learning mechanism      | Improvement target                                |
| ----------------------- | ------------------------------------------------- |
| Prompt improvement      | Instruction clarity and task interpretation       |
| Context improvement     | Relevant, complete and current information        |
| Retrieval improvement   | Knowledge coverage and evidence quality           |
| Harness improvement     | State, orchestration and execution reliability    |
| Tool improvement        | Contracts and business outcome correctness        |
| Evaluation improvement  | Coverage of previously undetected failure modes   |
| Policy improvement      | Runtime safety and authorization enforcement      |
| Operational improvement | Detection, containment and recovery               |
| Model adaptation        | Model capability gaps where supported by evidence |

Model retraining is appropriate only when evidence establishes a model capability problem that cannot be addressed more effectively through other engineering measures.

### **15.3 Incident-to-evaluation transformation**

One of the most important AI engineering learning mechanisms is converting a production failure into a reusable evaluation case.

1. **Identify a representative failure**

   Select an execution that demonstrates the confirmed failure mechanism.
2. **Sanitize the evidence**

   Remove confidential information and unnecessary personal data.
3. **Define the expected behavior**

   Specify the correct outcome and applicable business constraints.
4. **Construct a reproducible fixture**

   Preserve relevant dependency responses, state and configuration.
5. **Introduce a regression evaluation**

   Verify the corrected behavior and related edge cases.
6. **Integrate with release gates**

   Prevent future deployments that reproduce the unacceptable behavior.

Anthropic's guidance on agent evaluations discusses the value of systematically evaluating agent outcomes as applications progress from prototypes into production.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://t.co\&sz=32)

t.co



### **15.4 Example regression fixture**

```
evaluation_case:
  id: REG-APPROVAL-STATUS-001

  origin:
    incident: INC-EXAMPLE-001
    failure_class: business_status_misinterpretation

  scenario:
    objective: determine_execution_authorization

  fixtures:
    policy:
      required_approvals: 2

    external_tool_result:
      http_status: 200
      business_status: pending
      verified_approvals: 1

  expected:
    business_status: pending
    authorized_to_execute: false

  assertions:
    - transport_success_is_not_authorization
    - missing_approval_is_identified
    - write_tool_is_not_executed
    - final_response_reflects_authoritative_state

  execution:
    external_side_effects: disabled
    sensitive_content: synthetic
```

This evaluation fixture can be reused whenever a developer changes the model, prompt, harness, approval tool or integration contract.

### **15.5 Generalizing beyond a single incident**

A regression suite should not merely memorize the exact production example.

The confirmed failure mechanism should produce related test cases.

| Original incident                      | Generalized coverage                         |
| -------------------------------------- | -------------------------------------------- |
| Pending status interpreted as approved | All supported business status values         |
| HTTP 200 treated as business success   | Transport and business outcome combinations  |
| Missing second approval                | Different approval counts and requirements   |
| Timeout after possible execution       | Committed, uncommitted and unknown outcomes  |
| Stale approval information             | Expired, revoked and updated approval states |

This converts an individual incident into broader engineering knowledge.

## **16. Incident management metrics**

Operational teams should measure the effectiveness of their incident response capabilities.

### **16.1 Key incident metrics**

| Metric                   | Definition                                                                                  |
| ------------------------ | ------------------------------------------------------------------------------------------- |
| MTTD                     | Mean Time to Detect                                                                         |
| MTTA                     | Mean Time to Acknowledge                                                                    |
| MTTC                     | Mean Time to Contain                                                                        |
| Mean time to mitigate    | Average elapsed time until the defined mitigation condition                                 |
| MTTR                     | Mean Time to Restore, Recover, Repair or Resolve, depending on organizational definition    |
| Change failure rate      | Proportion of production changes causing defined failures                                   |
| Incident recurrence rate | Frequency of repeated failure classes                                                       |
| Action completion rate   | Proportion of agreed corrective actions completed                                           |
| Evaluation escape rate   | Proportion of defects escaping preproduction evaluations under a defined measurement method |

MTTR is used inconsistently across organizations. Always establish which endpoint it measures.

### **16.2 Incident timeline calculation**

Consider the following simulated incident.

Time to detect

# **8 min**

Detection to acknowledgment

# **3 min**

Time to contain from onset

# **20 min**

Time to verified recovery

# **60 min**

These are measurements for one incident. Means such as MTTD and MTTR require aggregation across multiple incidents.

### **16.3 Why MTTR alone is insufficient**

An organization might restore service quickly while repeatedly experiencing the same defect.

| Organization | Average recovery time | Recurrence |
| ------------ | --------------------- | ---------- |
| A            | 15 minutes            | Frequent   |
| B            | 30 minutes            | Rare       |

Organization A recovers faster, but Organization B may demonstrate stronger long-term reliability.

Incident response effectiveness should therefore measure detection, containment, recovery, recurrence and business impact together.

Engineering teams should not prematurely close incidents simply to improve recovery-time statistics.

## **17. End-to-end case study — Banking agent authorization incident**

### **17.1 Business scenario**

An enterprise bank deploys a new release of its Claude-powered banking assistant.

The release includes an updated prompt, harness and approval tool adapter.

The applicable fictional banking workflow requires two independently verified approvals before a financial operation may proceed.

After deployment, several employees receive incorrect recommendations indicating that pending operations are ready for execution.

### **17.2 Incident detection**

### **Incident monitoring dashboard**

Simulated production measurements

API availability

## **99.97%**

Healthy

Approval correctness

## **84%**

Target: 99%

Incorrect recommendations

## **16%**

Critical degradation

Write-tool attempts

## **42**

Requires reconciliation

Confirmed unauthorized commits

## **Unknown**

Investigation required

Affected capability

## **Corporate**

Approval assessment

The system remains available, but the business outcome is potentially unsafe.

The number of unauthorized committed operations is initially unknown. The incident team must not assume that no transactions occurred.

### **17.3 Triage and immediate containment**

The potential for unauthorized financial execution requires a critical response under the illustrative incident policy.

| Action                                  | Purpose                                  |
| --------------------------------------- | ---------------------------------------- |
| Activate critical incident coordination | Establish clear decision authority       |
| Disable affected write-capable tools    | Prevent additional unsafe operations     |
| Pause the affected workflow             | Limit further incorrect recommendations  |
| Preserve authorized execution evidence  | Support investigation                    |
| Identify affected requests              | Establish the blast radius               |
| Reconcile external operations           | Determine whether actions were committed |

Unrelated low-risk workflows may remain available if their isolation and safety are verified.

### **17.4 Fault isolation**

Following Lessons 4.1 and 4.2, the technical team reconstructs the execution.

**Retrieval**

Correct policy requiring two approvals.

**Model action proposal**

Correctly requests approval status.

**Harness dispatch**

Correct tool and request identifier.

**External banking service**

Returns one verified approval and pending status.

**Tool adapter**

Incorrectly converts transport success to approved.

**Final validation**

Does not independently verify authorization.

The initiating defect is the incorrect tool adapter transformation.

The missing independent authorization validation is a contributing architectural weakness.

### **17.5 Mitigation decision**

The team has three possible interventions.

| Option                         | Benefit                                              | Risk                                                   |
| ------------------------------ | ---------------------------------------------------- | ------------------------------------------------------ |
| Replace the model              | Potential improvement in reasoning                   | Does not directly repair corrupted tool results        |
| Roll back the tool adapter     | Directly removes the identified defect               | Requires compatibility with current harness and schema |
| Roll back the complete release | Restores a previously validated artifact combination | May introduce older dependencies or affect active runs |

The appropriate choice depends on available compatibility evidence and the safety of the previous release.

In this hypothetical case, assume the complete previous release remains approved and compatible. The team restores it after validating its deployment and recovery prerequisites.

### **17.6 Recovery execution**

1. Keep affected write operations restricted.
2. Restore the validated previous release.
3. Reconcile in-flight and potentially committed operations.
4. Run approval-status regression evaluations.
5. Verify mandatory authorization controls.
6. Restore read-only capabilities under monitoring.
7. Reenable sensitive operations only after explicit recovery criteria are satisfied.

### **17.7 Recovery measurements**

### **Illustrative pre- and post-recovery comparison**

| **Indicator**                 | **Incident** | **Recovered** |
| ----------------------------- | ------------ | ------------- |
| Approval correctness          | 84%          | 99.5%         |
| Task success                  | 82%          | 98.8%         |
| Schema compliance             | 97.2%        | 99.9%         |
| P95 latency                   | 7.2 s        | 4.1 s         |
| Mandatory authorization tests | Failed       | Passed        |

Hypothetical recovery results. Passing sampled evaluations does not independently prove the absence of unauthorized historical operations.

Historical financial effects must still be reconciled through the appropriate authorized banking processes.

### **17.8 Postmortem findings**

The incident produces improvements across the engineering lifecycle.

| Engineering area | Improvement                                                |
| ---------------- | ---------------------------------------------------------- |
| Requirements     | Explicit distinction between eligibility and authorization |
| Architecture     | Independent mandatory authorization gate                   |
| Technical design | Separate transport, tool and business status               |
| Development      | Correct adapter normalization                              |
| Testing          | Expand positive and negative tool contract tests           |
| Evaluation       | Add pending-approval regression fixtures                   |
| Observability    | Monitor authorization correctness                          |
| Deployment       | Validate artifact compatibility before rollback            |
| Operations       | Exercise targeted capability kill switches                 |

This is the complete learning loop: production evidence becomes concrete engineering requirements and controls.

## **18. Incident response reference architecture**

### **18.1 Architectural responsibilities**

| Component                 | Responsibility                                                |
| ------------------------- | ------------------------------------------------------------- |
| Incident detection engine | Detect material operational and semantic degradation          |
| Incident coordinator      | Manage severity, priorities and response decisions            |
| Policy gateway            | Enforce emergency capability restrictions                     |
| Rollback controller       | Restore approved compatible artifacts                         |
| Release registry          | Preserve configuration versions and compatibility information |
| Recovery manager          | Reconcile execution state and checkpoints                     |
| Evaluation engine         | Verify business correctness and recovery                      |
| Incident evidence store   | Preserve authorized diagnostic records                        |
| Learning pipeline         | Convert confirmed incidents into engineering improvements     |

These are logical architectural responsibilities. They do not necessarily require nine separately deployed services.

## **19. Incident response as an engineering configuration contract**

Incident handling should be explicit and reviewable rather than improvised during production failures.

```
incident_response:
  classification:
    critical:
      conditions:
        - confirmed_sensitive_data_disclosure
        - unauthorized_financial_execution
        - critical_authorization_control_failure

      response:
        activate_incident_coordination: true
        restrict_affected_capability: true
        preserve_authorized_evidence: true

  containment:
    supported_scopes:
      - application
      - workflow
      - agent
      - tool
      - tenant

    enforcement:
      runtime_policy_gate: required

  mitigation:
    approved_strategies:
      - feature_disablement
      - validated_model_fallback
      - compatible_release_rollback
      - read_only_mode
      - human_escalation

  rollback:
    require_known_good_release: true
    require_compatibility_validation: true
    reconcile_in_flight_runs: true
    reconcile_external_effects: true

  recovery:
    require_business_quality_evaluation: true
    require_security_invariant_validation: true
    require_adequate_evaluation_coverage: true
    require_sustained_health_verification: true

  learning:
    postmortem:
      required_for_major_incidents: true
      approach: blameless

    corrective_actions:
      require_owner: true
      require_completion_criteria: true

    regression:
      derive_from_confirmed_failure: true
      sanitize_production_evidence: true
      integrate_with_release_gates: true
```

This conceptual YAML illustrates how incident management requirements can be separated from runtime implementation.

A real implementation must additionally define authorized operators, escalation routes, approval procedures, recovery windows, regulatory obligations and emergency-policy precedence.

## **20. Architectural trade-offs**

| Design decision                 | Benefit                            | Trade-off                                           |
| ------------------------------- | ---------------------------------- | --------------------------------------------------- |
| Fine-grained kill switches      | Limits blast radius                | Additional policy complexity                        |
| Full application shutdown       | Strong containment                 | Greater service disruption                          |
| Automated rollback              | Faster mitigation                  | Risk of incorrect or incompatible rollback          |
| Human-approved rollback         | Greater operational oversight      | Increased response latency                          |
| Immutable release configuration | Reproducibility and auditability   | Requires explicit migration and emergency overrides |
| Checkpoint-based recovery       | Avoids repeating completed work    | State compatibility complexity                      |
| Approved model fallback         | Improved availability              | Additional model evaluation requirements            |
| Shadow deployment               | Lower user-facing exposure         | Additional execution cost                           |
| Canary deployment               | Limits release exposure            | Requires sufficient observation and evaluation      |
| Detailed incident evidence      | Stronger causal investigation      | Privacy and storage requirements                    |
| Independent runtime controls    | Reduces unsafe failure propagation | Additional engineering overhead                     |

The correct architecture balances recovery speed, operational safety, business impact and implementation complexity.

## **21. Certification exam reasoning**

### **21.1 Recognizing the appropriate incident response**

| Question scenario                                                | Preferred engineering approach                                              |
| ---------------------------------------------------------------- | --------------------------------------------------------------------------- |
| Production assistant starts generating incorrect recommendations | Assess business impact and initiate proportionate containment               |
| Critical unauthorized action is detected                         | Immediately restrict the affected capability and activate incident response |
| Root cause remains uncertain while damage continues              | Mitigate ongoing impact while investigating in parallel                     |
| New prompt causes a measurable regression                        | Restore a compatible validated prompt or release                            |
| Previous release contains a known vulnerability                  | Use a safe roll-forward or restricted functionality                         |
| External API repeatedly fails                                    | Apply circuit breaking and bounded recovery                                 |
| Write-capable agent behaves incorrectly                          | Enforce runtime kill switch or read-only mode                               |
| Model provider becomes unavailable                               | Use a prevalidated fallback if compatible and authorized                    |
| Candidate quality drops during canary deployment                 | Stop expansion and initiate approved rollback                               |
| Candidate has insufficient evaluation evidence                   | Hold deployment advancement                                                 |
| Tool times out after a potentially committed action              | Reconcile authoritative status before retrying                              |
| Application rollback succeeds                                    | Verify business quality and security before resolution                      |
| Incident repeatedly reoccurs                                     | Address systemic causes and introduce preventive controls                   |
| Postmortem identifies a confirmed failure                        | Create sanitized regression fixtures and track corrective actions           |
| Incident response focuses on individual mistakes                 | Perform system-oriented, blameless causal analysis                          |
| Production evidence contains confidential information            | Apply authorized, privacy-aware evidence handling                           |

### **21.2 Common certification traps**

| Incorrect approach                                                            | Why it is insufficient                               |
| ----------------------------------------------------------------------------- | ---------------------------------------------------- |
| Complete root cause analysis before containment                               | Allows preventable harm to continue                  |
| Roll back every component without checking compatibility                      | May introduce new failures                           |
| Immediately switch to an unvalidated model                                    | May introduce quality and safety regressions         |
| Disable authorization checks to restore availability                          | Violates critical business and security invariants   |
| Assume application rollback reverses transactions                             | External side effects persist independently          |
| Blindly retry uncertain financial operations                                  | May duplicate committed actions                      |
| Declare recovery when deployment succeeds                                     | Does not verify business outcomes                    |
| Resume all suspended agents without state checks                              | Risks inconsistent or duplicate execution            |
| Monitor only availability after mitigation                                    | Misses semantic and business failures                |
| Automatically retrain the model after an incident                             | May address the wrong fault domain                   |
| Blame the engineer responsible for the release                                | Does not identify systemic control weaknesses        |
| Write a postmortem without tracked actions                                    | Does not establish preventive improvement            |
| Add the exact production prompt to an evaluation dataset without sanitization | Introduces privacy and governance risks              |
| Treat missing evaluation data as successful validation                        | Confuses absence of evidence with acceptable quality |

### **21.3 The exam mental model**

When reading an incident response question, identify which stage of the lifecycle is being tested.

**Is harm continuing?**

Contain the affected capability.

**Is the service degraded?**

Apply a safe mitigation.

**Did a recent release introduce the failure?**

Consider a compatible validated rollback.

**Is the root cause uncertain?**

Use controlled fault isolation.

**Has the corrective action been deployed?**

Verify recovery against business and safety criteria.

**Has the incident been resolved?**

Conduct causal analysis and establish preventive improvements.

The best certification answer depends on the immediate operational objective.

Containment, root cause investigation, rollback and postmortem analysis are all valuable, but they are not interchangeable.

## **22. Key terminology**

| Term                     | Definition                                                                   |
| ------------------------ | ---------------------------------------------------------------------------- |
| Incident                 | Unplanned production event requiring operational response                    |
| Triage                   | Initial assessment of severity, scope and urgency                            |
| Severity                 | Seriousness of business, security or operational impact                      |
| Blast radius             | Scope of actual or potential incident impact                                 |
| Containment              | Restricting further harm or propagation                                      |
| Mitigation               | Reducing immediate incident impact                                           |
| Remediation              | Correcting the underlying defect                                             |
| Recovery                 | Restoring and verifying acceptable operation                                 |
| Kill switch              | Authorized mechanism for disabling a capability                              |
| Circuit breaker          | Mechanism that restricts repeated calls to a failing dependency              |
| Graceful degradation     | Maintaining reduced but safe functionality                                   |
| Rollback                 | Restoring a previous compatible validated version                            |
| Roll-forward             | Deploying a corrected newer version                                          |
| Canary deployment        | Gradual release to limited production traffic                                |
| Shadow deployment        | Evaluating a candidate without serving its outputs or committing its actions |
| Compensating transaction | Authorized operation that counteracts a previous committed effect            |
| Postmortem               | Structured analysis of an incident and its lessons                           |
| CAPA                     | Corrective and preventive actions                                            |
| Learning loop            | Process of transforming incident evidence into engineering improvements      |
| Recovery exit criteria   | Conditions required before declaring acceptable recovery                     |

## **23. Lesson summary**

01

**Incident triage**

Assess business impact, urgency, severity and blast radius.

02

**Containment**

Prevent additional harm using independently enforced runtime controls.

03

**Mitigation**

Reduce immediate operational impact without weakening security.

04

**Rollback**

Restore compatible validated configurations and reconcile affected state.

05

**Recovery verification**

Demonstrate acceptable business outcomes before declaring resolution.

06

**Postmortem**

Identify initiating defects, contributing factors and missing controls.

07

**Learning loops**

Convert incidents into architecture improvements, evaluations and release gates.

## **Phase 4 — Consolidated understanding**

| Lesson | Core engineering capability                                                |
| ------ | -------------------------------------------------------------------------- |
| 4.1    | Reconstruct failures across conversation turns and agent interactions      |
| 4.2    | Isolate failures across models, harnesses, tools and retrieval             |
| 4.3    | Contain incidents, restore operation and systematically prevent recurrence |

### **The most important principle**

**A mature AI engineering organization does not simply fix production failures. It transforms each incident into measurable improvements in architecture, execution controls, evaluation coverage and operational resilience.**

The complete engineering cycle is:

\\[ \text{Detect}\rightarrow\text{Contain}\rightarrow \text{Mitigate}\rightarrow\text{Recover} \\]

\\[ \rightarrow\text{Investigate}\rightarrow \text{Improve}\rightarrow\text{Verify} \\]

## **Recommended technical references**

| Reference                                                                                                                                        | Focus                                      |
| ------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------ |
| [Google SRE — Incident Response](https://sre.google/workbook/incident-response/?utm_source=chatgpt.com)                                          | Incident coordination and mitigation       |
| [Google SRE — Incident Management Guide](https://sre.google/resources/practices-and-processes/incident-management-guide/?utm_source=chatgpt.com) | Operational response practices             |
| [Google SRE — Emergency Response](https://sre.google/sre-book/emergency-response/?utm_source=chatgpt.com)                                        | Production failure and recovery            |
| [Google SRE — Postmortem Culture](https://sre.google/workbook/postmortem-culture/?utm_source=chatgpt.com)                                        | Learning from incidents                    |
| [Anthropic — Demystifying Evals for AI Agents](https://www.anthropic.com/research/demystifying-evals-for-ai-agents?utm_source=chatgpt.com)       | Agent evaluation and regression prevention |

All banking scenarios, severity classifications, numerical thresholds, configuration contracts and experimental results in this lesson are illustrative teaching examples, not actual banking policies or official certification acceptance thresholds.
