---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 2.6 — Model/Prompt Migration, Platform Parity and Progressive Delivery**

**CCDV-P · Domain 2 — Production Integration, Reliability and Knowledge Grounding · Lesson 16/54**

**Core principle:** Changing an AI model, prompt or deployment platform is a production software change that must be independently evaluated, versioned, progressively deployed and recoverable.

Unlike traditional software dependencies, replacing an LLM with a newer version can change application behavior even when the API interface, source code and input schema remain unchanged.

A newer model is not automatically a better production model for every workload.

In Lesson 2.5, we studied remote MCP integration and tool-contract compatibility. In this lesson, we extend those principles into the complete AI release lifecycle, including model migration, prompt evolution, cross-platform compatibility, evaluation gates and controlled production delivery.

## **1. Lesson objectives**

| Competency                        | Engineering outcome                                             |
| --------------------------------- | --------------------------------------------------------------- |
| Model migration                   | Safely transition between Claude model versions                 |
| Model deprecation                 | Manage retirement of existing dependencies                      |
| Prompt migration                  | Preserve intended behavior across instruction changes           |
| Configuration versioning          | Establish reproducible execution configurations                 |
| Platform parity                   | Identify differences between deployment platforms               |
| Provider adapters                 | Isolate platform-specific API behavior                          |
| Capability matrices               | Verify required feature availability                            |
| Baseline and candidate evaluation | Measure behavioral differences                                  |
| Shadow deployment                 | Evaluate candidates without exposing their outputs to users     |
| Canary deployment                 | Limit the impact of production regressions                      |
| Progressive delivery              | Expand traffic according to verified evidence                   |
| Release gates                     | Enforce quality, security, cost and reliability requirements    |
| Rollback                          | Restore an acceptable production configuration                  |
| Durable-run migration             | Recover existing executions without silently changing semantics |

Our primary example is an enterprise banking AI assistant that supports refund inquiries, dispute investigations, policy retrieval and compliance document processing.

# **Part I — Understanding AI Model Migration**

## **2. Why model migration is different from ordinary software upgrades**

Consider a traditional banking application that upgrades an HTTP client library.

If the public interface and documented behavior remain compatible, the application may continue operating without significant business-level changes.

Now consider replacing the model inside an AI banking assistant.

The application code remains unchanged:

```
response = client.messages.create(    model=MODEL_ID,    messages=messages,    tools=tools,    max_tokens=2048)
```

Only `MODEL_ID` changes.

Nevertheless, the new model may:

- Interpret instructions differently.
- Select different tools or generate different arguments.
- Perform more or fewer reasoning iterations.
- Produce different structured outputs.
- Handle ambiguous requests differently.
- Exhibit different refusal behavior.
- Consume different numbers of tokens.
- Introduce different latency characteristics.

Hypothetical comparison illustrating behavioral and resource differences between model versions.

Even if both models produce the correct final answer, the candidate may be more expensive, slower or operationally riskier.

**API compatibility does not establish behavioral equivalence.**

## **3. The five dimensions of AI migration**

A production migration can involve several independently changing components.

| Migration dimension | Example                                              | Principal risk                          |
| ------------------- | ---------------------------------------------------- | --------------------------------------- |
| Model migration     | Replace the underlying Claude model                  | Reasoning and tool-use regression       |
| Prompt migration    | Change system instructions                           | Behavioral regression                   |
| Platform migration  | Move from direct API to a cloud-hosted deployment    | Feature and integration incompatibility |
| Tool migration      | Change MCP or application tool contracts             | Execution and semantic failures         |
| Runtime migration   | Change orchestration, context or recovery mechanisms | Lifecycle and execution regression      |

Changing all five simultaneously makes diagnosing failures difficult.

A professional developer should establish which components changed, why they changed, and how each change will be verified.

## **4. Understanding the Claude model lifecycle**

Anthropic defines different stages in a model's lifecycle.

**Active**

Supported model intended for current workloads

**Legacy**

Older model that no longer receives updates

**Deprecated**

Migration required before scheduled retirement

**Retired**

Model no longer available for inference

Once a model is retired, requests targeting that model will fail.

Anthropic provides retirement notices for affected customers, but enterprise developers should independently monitor their model dependencies and migration deadlines. Retirement schedules can also differ between Anthropic-operated and partner-operated platforms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Deprecation versus retirement**

| Deprecation                                            | Retirement                                    |
| ------------------------------------------------------ | --------------------------------------------- |
| Model may remain callable                              | Model is unavailable                          |
| Migration should be underway                           | Migration should already be complete          |
| Opportunity to compare baseline and replacement        | Original baseline may no longer be executable |
| Existing deployment can temporarily remain operational | Existing deployment requires an alternative   |

Do not wait until retirement to begin evaluating a replacement.

## **5. Model inventory and dependency management**

Before migrating a model, the organization must know where it is used.

A banking organization may have many independent AI applications, background jobs, evaluation pipelines and engineering agents.

A model inventory might look like this:

| Application                  | Configuration   | Model dependency           | Criticality |
| ---------------------------- | --------------- | -------------------------- | ----------- |
| Customer-service assistant   | `customer-v4`   | Baseline Sonnet deployment | High        |
| Dispute investigation        | `dispute-v3`    | Baseline Opus deployment   | High        |
| Compliance classification    | `compliance-v2` | Baseline Haiku deployment  | Medium      |
| Historical document analysis | `analytics-v1`  | Baseline Sonnet deployment | Low         |
| Evaluation pipeline          | `judge-v5`      | Baseline evaluation model  | High        |

These are hypothetical deployments, not actual model identifiers.

### **Model inventory responsibilities**

| Field                  | Purpose                                |
| ---------------------- | -------------------------------------- |
| Application identity   | Identify affected consumers            |
| Exact model identifier | Establish the deployed dependency      |
| Platform and region    | Resolve platform-specific availability |
| Prompt configuration   | Identify associated instructions       |
| Tool-contract versions | Identify integration dependencies      |
| Usage volume           | Prioritize migration impact            |
| Business criticality   | Determine verification depth           |
| Retirement deadline    | Establish migration urgency            |
| Replacement candidate  | Identify the intended successor        |
| Verification status    | Track actual readiness                 |

Provider usage exports can help identify model dependencies that were not recorded in the organization's inventory.

This is particularly important when independent teams maintain their own API clients and configuration files.

## **6. Model aliases versus pinned model identifiers**

Some deployment platforms expose moving aliases alongside identifiers representing specific model versions.

### **Moving model alias**

```
approved-model-latest
```

This illustrative alias may resolve to a different model over time.

Advantages include simpler upgrade management and access to newer model capabilities.

The disadvantage is that behavior may change without a corresponding application release.

### **Pinned model identifier**

```
approved-model-specific-version
```

The application explicitly identifies the model version it intends to use.

This improves traceability and controlled migration.

| Dimension            | Moving alias              | Pinned identifier           |
| -------------------- | ------------------------- | --------------------------- |
| Upgrade convenience  | Higher                    | Requires explicit migration |
| Behavioral stability | Lower                     | More controlled             |
| Reproducibility      | Weaker                    | Stronger                    |
| Release governance   | More difficult            | Easier to establish         |
| Rollback             | Depends on alias behavior | More explicit               |
| Model retirement     | Still applicable          | Still applicable            |

A pinned identifier does not guarantee bit-for-bit deterministic inference.

It also does not guarantee that the model will remain available indefinitely.

For regulated banking applications, pinning approved model versions is generally a stronger starting point than automatically following a moving alias.

Verify the actual identifier and alias semantics of the selected platform.

## **7. Reading model-specific migration guidance**

Before changing a Claude model, inspect the official migration guide for the exact source and target models.

The guides cover changes that can affect request parameters, thinking configuration, prompt behavior, token usage and platform-specific model identifiers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Migration review checklist**

| Area                | Questions to investigate                                         |
| ------------------- | ---------------------------------------------------------------- |
| Model ID            | What identifier applies to the target platform?                  |
| Request parameters  | Are any existing parameters unsupported?                         |
| Thinking and effort | Have configuration options or defaults changed?                  |
| Tool use            | Has tool-selection behavior changed?                             |
| Structured outputs  | Does the target support the required schema?                     |
| Context window      | Can the existing workload fit?                                   |
| Output limits       | Are generation limits compatible?                                |
| Tokenization        | Will equivalent input consume different tokens?                  |
| Prompt caching      | Are cache thresholds and behavior compatible?                    |
| Streaming           | Are response events and stop conditions handled correctly?       |
| Safety              | Does the candidate satisfy required refusal and policy behavior? |

Do not assume that changing the model identifier is the only necessary migration activity.

### **Example: Thinking configuration migration**

Some model generations support different thinking and effort configuration mechanisms.

A legacy request might use:

```
thinking = {    "type": "enabled",    "budget_tokens": 4096}
```

A target model that uses adaptive thinking might instead require:

```
thinking = {    "type": "adaptive"}
```

These are model-dependent examples, not universally interchangeable parameters. Anthropic's migration and prompting guidance documents differences between manual and adaptive thinking configurations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



The runtime should resolve such differences through a version-aware provider adapter rather than scatter model-specific conditionals throughout business logic.

# **Part II — Prompt Migration and Configuration Management**

## **8. Why prompts need versioning**

A production prompt is part of the application's behavioral specification.

Consider the original banking assistant instruction:

```
Investigate the customer's refund.

Retrieve relevant information and explain
the current refund status.
```

This instruction is relatively open-ended.

A newer prompt introduces more precise expectations:

```
Investigate the requested refund using authorized tools.

1. Retrieve the authoritative refund status.
2. Retrieve the applicable refund policy when needed.
3. Distinguish confirmed facts from uncertainty.
4. Do not initiate or approve financial transactions.
5. If required evidence is unavailable, explain the limitation.
```

Although the underlying model remains unchanged, this modification may alter tool selection, generation length, latency and task-completion behavior.

Prompt changes should therefore be treated as versioned releases, not informal text edits.

## **9. Prompt migration across model generations**

A prompt optimized for one model generation may contain instructions intended to compensate for that model's limitations.

For example:

```
Think very carefully.
Be extremely thorough.
Never stop investigating prematurely.
Always use every available tool before answering.
```

A more capable candidate model might interpret these instructions too aggressively.

Possible consequences include:

- Unnecessary tool calls.
- Excessive reasoning and output generation.
- Increased execution cost.
- Higher latency.
- Unnecessary investigation of unrelated records.

Anthropic's current prompting guidance explicitly recommends reconsidering instructions that encourage excessive thoroughness or tool use when migrating between model generations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Better prompt design**

```
Retrieve the authoritative evidence required to answer
the user's request.

Use additional tools only when they provide information
necessary for the business objective.

Stop when the required evidence has been collected.

If evidence is unavailable, clearly identify the limitation.
```

This describes a completion condition instead of prescribing unlimited effort.

The runtime must still enforce actual tool-call limits, deadlines and authorization.

## **10. Separate model migration from prompt migration**

Suppose the development team wants to introduce both a new model and a revised prompt.

Instead of testing only the old and new combined configurations, use a controlled comparison.

**A — Baseline**

Existing model

Existing prompt

**B — Model only**

Candidate model

Existing prompt

**C — Prompt only**

Existing model

Candidate prompt

**D — Combined candidate**

Candidate model

Candidate prompt

Factorial comparison isolates model effects, prompt effects and their interaction.

### **Illustrative evaluation outcomes**

| Configuration   | Task success | Mean tool calls | P95 latency |
| --------------- | ------------ | --------------- | ----------- |
| A — Baseline    | 94%          | 2.4             | 4.2 s       |
| B — Model only  | 96%          | 4.1             | 6.8 s       |
| C — Prompt only | 95%          | 2.1             | 3.9 s       |
| D — Combined    | 97%          | 2.3             | 4.1 s       |

These are synthetic evaluation results.

The candidate model improves task success but initially increases tool usage and latency. Revising the prompt compensates for that behavior.

Testing only configuration A against D would establish the combined difference, but would provide less insight into why it occurred.

**Change isolation improves regression diagnosis.**

## **11. Prompt migration acceptance criteria**

| Dimension           | Verification requirement                      |
| ------------------- | --------------------------------------------- |
| Task objective      | Preserve intended business outcomes           |
| Instructions        | Preserve mandatory business constraints       |
| Tool selection      | Select appropriate capabilities               |
| Tool arguments      | Generate valid, relevant arguments            |
| Completion behavior | Stop when sufficient evidence exists          |
| Grounding           | Use authoritative evidence                    |
| Structured output   | Satisfy required schema                       |
| Security            | Preserve authorization and refusal boundaries |
| Context usage       | Avoid unnecessary information                 |
| Cost                | Stay within applicable economic objectives    |
| Latency             | Meet service requirements                     |

Prompt acceptance must not depend exclusively on whether the generated response sounds better.

A more fluent response may still contain incorrect financial conclusions.

## **12. Versioning the complete effective configuration**

Versioning only the model and system prompt is insufficient.

The effective execution configuration includes several dependencies.

```
configuration_id: banking-assistant-v12

model:
  platform: anthropic_api
  model_id_ref: approved-model-version
  api_version_ref: approved-api-version

prompt:
  system_prompt_version: refund-investigation-v5
  examples_version: banking-examples-v3

generation:
  max_tokens: 2048
  thinking_policy: approved-adaptive-policy

tools:
  catalog_version: banking-tools-v7
  contracts:
    refund_status: v1
    policy_search: v3

retrieval:
  strategy_version: permission-aware-v4
  index_snapshot: policy-index-v18

runtime:
  version: agent-runtime-v6
  max_model_turns: 5
  max_tool_calls: 10
  deadline_seconds: 15

governance:
  policy_version: banking-policy-v8
  evaluation_suite: banking-eval-v11
```

This is an application-defined configuration example, not an official Claude API configuration format.

### **Why complete versioning matters**

Suppose the new model performs worse on dispute investigations.

If the release also changed retrieval filters, tool descriptions and the system prompt, the model may not actually be responsible.

A complete configuration record enables the development team to reproduce the candidate environment, identify changed dependencies, compare against the baseline and restore an approved configuration.

### **Important qualification**

Pinned configuration does not mean frozen security authority.

Current permission revocations, emergency security controls and applicable business authorization must still be enforced.

# **Part III — Platform Parity**

## **13. Claude deployment platforms**

Claude can be accessed through several deployment environments.

As of the official documentation checked for this lesson, Anthropic distinguishes both Anthropic-operated and partner-operated platforms. Feature availability can vary between these environments.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



| Platform                                          | Operating model                                              | Typical selection consideration                                                  |
| ------------------------------------------------- | ------------------------------------------------------------ | -------------------------------------------------------------------------------- |
| Direct Claude API                                 | Anthropic-operated                                           | Native API integration and Claude features                                       |
| Claude Platform on AWS                            | Anthropic-operated on AWS                                    | Anthropic platform capabilities with AWS procurement and deployment arrangements |
| Amazon Bedrock                                    | AWS-operated                                                 | Integration with AWS-native infrastructure and identity                          |
| Claude Models on Google Cloud — Google managed    | Google-operated                                              | Google Cloud model infrastructure and identity                                   |
| Claude Models on Google Cloud — Anthropic managed | Anthropic-operated                                           | Anthropic platform capabilities integrated with Google Cloud                     |
| Microsoft Foundry                                 | Anthropic-operated offerings with hosting-option differences | Azure-oriented enterprise deployment                                             |

These distinctions are important because a cloud marketplace, cloud billing relationship and cloud-operated inference service are not necessarily the same thing.

The enterprise should verify the exact deployment arrangement, not merely the cloud provider's name.

## **14. Amazon Bedrock integration differences**

An older Claude integration on Amazon Bedrock may use `InvokeModel` or `Converse` APIs.

Current documentation also describes a Messages API integration through the `bedrock-mantle` endpoint. The older integration remains relevant for applicable deployed models.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



Migration between these integrations may require reviewing model identifiers, endpoint configuration, SDK versions, authentication, streaming and supported capabilities.

A shared Messages API request shape does not eliminate every deployment-specific difference.

## **15. Google Cloud integration differences**

Google Cloud currently offers distinct Google-managed and Anthropic-managed Claude integrations.

The documented Python clients include `AnthropicVertex` for the Google-managed integration and `AnthropicGoogleCloud` for the Anthropic-managed integration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Illustrative integration selection**

| Requirement              | Verification question                                                  |
| ------------------------ | ---------------------------------------------------------------------- |
| Cloud identity           | Which Google Cloud credential flow applies?                            |
| Model availability       | Is the exact model available on the selected integration?              |
| Regional processing      | Which regional or global endpoints are permitted?                      |
| Claude-specific features | Are the required API capabilities supported?                           |
| Operational governance   | Which service manages quotas and administrative controls?              |
| Data policy              | Does the selected hosting arrangement satisfy enterprise requirements? |

The same model family may be available through both integrations, but the surrounding service contract may differ.

## **16. Microsoft Foundry integration differences**

Microsoft Foundry provides Claude integration options with platform-specific endpoints, authentication arrangements and model availability.

Anthropic's current Foundry documentation also distinguishes hosting options when describing feature availability.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



For an Azure-oriented enterprise, the architecture team should verify the exact hosting option, approved deployment region, identity mechanism, supported model and applicable data-handling commitments.

Do not infer feature support from the fact that the application can successfully send a basic model request.

## **17. What platform parity actually means**

Platform parity means that a target deployment satisfies the application's required capabilities and acceptance criteria.

It does not necessarily mean that every provider feature must be implemented identically.

Consider an application requiring:

- Messages API inference.
- Streaming responses.
- Client-side tools.
- Schema-constrained structured outputs.
- Prompt caching.
- Token usage reporting.
- Approved remote MCP integration.

A target platform could support the first six requirements but lack an eligible implementation of the seventh.

That target does not yet provide complete application parity unless an approved alternative MCP integration satisfies the requirement.

### **Three levels of parity**

| Level             | Meaning                                                                               |
| ----------------- | ------------------------------------------------------------------------------------- |
| API parity        | Compatible request and response interfaces                                            |
| Feature parity    | Required capabilities are available                                                   |
| Behavioral parity | The application produces acceptable business outcomes under representative conditions |

A fourth practical dimension is **operational parity**: whether latency, reliability, security, cost and governance remain acceptable.

All relevant dimensions must be evaluated.

## **18. Building a platform capability matrix**

Anthropic maintains a feature-availability overview covering its deployment platforms. It is a better starting point than assuming all Claude environments expose identical functionality.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



The enterprise should translate that documentation into an application-specific capability matrix.

### **Illustrative internal matrix**

| Required capability   | Baseline     | Target candidate | Release requirement           |
| --------------------- | ------------ | ---------------- | ----------------------------- |
| Messages inference    | Verified     | Pending          | Mandatory                     |
| Client-side tools     | Verified     | Pending          | Mandatory                     |
| Structured outputs    | Verified     | Pending          | Mandatory                     |
| Streaming             | Verified     | Pending          | Mandatory                     |
| Prompt caching        | Verified     | Pending          | Cost/latency evaluation       |
| Native MCP connector  | Not required | Not required     | Application-owned client used |
| Message Batches       | Verified     | Pending          | Background workloads only     |
| Token accounting      | Verified     | Pending          | Mandatory                     |
| Data residency        | Approved     | Pending          | Mandatory                     |
| Credential management | Approved     | Pending          | Mandatory                     |

This table is a hypothetical project artifact, not a claim that actual platform tests were completed.

### **Capability classifications**

| Classification | Meaning                                                                |
| -------------- | ---------------------------------------------------------------------- |
| Supported      | Native capability meets requirements                                   |
| Adapted        | Approved adapter or application mechanism provides equivalent behavior |
| Unsupported    | Required capability unavailable                                        |
| Unknown        | Verification incomplete                                                |
| Not applicable | Capability unnecessary for this workload                               |

A mandatory capability marked `Unknown` must not silently be interpreted as `Supported`.

# **Part IV — Provider Adapter and Capability Architecture**

## **19. Designing a model-agnostic provider adapter**

A common anti-pattern is allowing platform-specific logic to spread throughout the application.

```
if platform == "anthropic":    # Direct API behaviorelif platform == "bedrock":    # AWS-specific behaviorelif platform == "vertex":    # Google-specific behavior
```

When these conditions appear throughout agent execution, tool dispatch, evaluation and application logic, migrating platforms becomes increasingly difficult.

A better architecture centralizes platform-specific behavior inside provider adapters.

Conceptual provider abstraction. Real deployments may require separate adapters for different APIs within the same cloud platform.

### **Adapter responsibilities**

| Responsibility         | Example                                                 |
| ---------------------- | ------------------------------------------------------- |
| Request serialization  | Translate normalized messages                           |
| Model resolution       | Map logical model configuration to platform-specific ID |
| Authentication         | Obtain approved provider credentials                    |
| Tool serialization     | Translate supported tool schemas                        |
| Thinking configuration | Resolve model-specific generation options               |
| Streaming              | Normalize supported response events                     |
| Stop conditions        | Preserve termination semantics                          |
| Usage accounting       | Normalize input, output and cache metrics               |
| Error handling         | Classify provider-specific failures                     |
| Capability reporting   | Identify unavailable or incompatible features           |

The adapter should translate provider-specific mechanisms without hiding meaningful differences.

## **20. Avoiding the lowest-common-denominator trap**

A model-agnostic interface can become too restrictive if it supports only features available across every provider.

For example, suppose a generic interface supports:

```
generate(prompt) -> str
```

This interface cannot adequately represent:

| Missing capability             | Consequence                                   |
| ------------------------------ | --------------------------------------------- |
| Structured tool requests       | Agent execution becomes difficult             |
| Typed response blocks          | Important response semantics are lost         |
| Stop reasons                   | Incomplete output may be accepted incorrectly |
| Cache usage                    | Cost accounting becomes inaccurate            |
| Streaming events               | Interactive execution loses responsiveness    |
| Provider-specific capabilities | Advanced functionality becomes inaccessible   |

A better design uses a normalized core interface with explicit optional capabilities.

### **Python conceptual interface**

```
from dataclasses import dataclassfrom typing import Protocol, FrozenSet@dataclass(frozen=True)class Capabilities:    features: FrozenSet[str]    def supports(self, required):        return required.issubset(            self.features        )class ModelAdapter(Protocol):    def capabilities(self) -> Capabilities:        ...    async def generate(self, request):        ...
```

The runtime can determine whether a provider supports a required capability before beginning execution.

### **Explicit capability check**

```
required = frozenset({    "client_tools",    "structured_output",    "streaming"})if not adapter.capabilities().supports(required):    raise RuntimeError(        "Required provider capability unavailable"    )
```

These capability names are application-defined, not official Claude SDK feature identifiers.

**Model agnosticism means controlled interoperability, not pretending all models are identical.**

## **21. Feature substitution versus silent degradation**

Suppose the baseline platform supports native schema-constrained output, but the target does not support the required mechanism.

There are several possible responses.

| Alternative                                         | Assessment                                       |
| --------------------------------------------------- | ------------------------------------------------ |
| Reject migration                                    | Appropriate when the feature is mandatory        |
| Use an approved alternative model                   | Possible if requirements remain satisfied        |
| Implement an application-level parser and validator | Requires separate evaluation and recovery policy |
| Use ordinary prompting and assume valid JSON        | Unsafe silent degradation                        |
| Remove output validation                            | Unacceptable                                     |

Application-side validation can detect invalid output. It does not provide the same generation-time guarantee as native constrained generation.

The substitute must be evaluated against the actual business requirement rather than simply labeled equivalent.

## **22. Platform parity and data governance**

Platform migration can change where information is transmitted, processed, stored and monitored.

For a banking application, this can be more significant than a model-quality difference.

\#chatgpt-mermaid-\_r_8rd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8rd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8rd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8rd\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8rd\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8rd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8rd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8rd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8rd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8rd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8rd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8rd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8rd\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8rd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8rd\_ p{margin:0;}#chatgpt-mermaid-\_r_8rd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8rd\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8rd\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8rd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8rd\_ .label text,#chatgpt-mermaid-\_r_8rd\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8rd\_ .node rect,#chatgpt-mermaid-\_r_8rd\_ .node circle,#chatgpt-mermaid-\_r_8rd\_ .node ellipse,#chatgpt-mermaid-\_r_8rd\_ .node polygon,#chatgpt-mermaid-\_r_8rd\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8rd\_ .rough-node .label text,#chatgpt-mermaid-\_r_8rd\_ .node .label text,#chatgpt-mermaid-\_r_8rd\_ .image-shape .label,#chatgpt-mermaid-\_r_8rd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8rd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8rd\_ .rough-node .label,#chatgpt-mermaid-\_r_8rd\_ .node .label,#chatgpt-mermaid-\_r_8rd\_ .image-shape .label,#chatgpt-mermaid-\_r_8rd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8rd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8rd\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8rd\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8rd\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8rd\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8rd\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8rd\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8rd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8rd\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8rd\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8rd\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8rd\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8rd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8rd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8rd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8rd\_ .icon-shape,#chatgpt-mermaid-\_r_8rd\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8rd\_ .icon-shape p,#chatgpt-mermaid-\_r_8rd\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8rd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8rd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8rd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8rd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8rd\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8rd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8rd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8rd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8rd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8rd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8rd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8rd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8rd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8rd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8rd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8rd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8rd\_ .node rect,#chatgpt-mermaid-\_r_8rd\_ .node circle,#chatgpt-mermaid-\_r_8rd\_ .node ellipse,#chatgpt-mermaid-\_r_8rd\_ .node polygon,#chatgpt-mermaid-\_r_8rd\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8rd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8rd\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8rd\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8rd\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8rd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authorized banking dataApplication context assemblyApproved provider adapterSelected deploymentendpointInference serviceGenerated responseValidation and businesspublicationRegion and data handlingRetention and serviceeligibilityAudit and disclosure controlsVerifyVerifyVerify

### **Required parity checks**

| Governance dimension     | Verification                                       |
| ------------------------ | -------------------------------------------------- |
| Data processing location | Approved regional or geographic boundaries         |
| Data retention           | Applicable endpoint and feature-specific retention |
| Workload identity        | Approved authentication mechanism                  |
| Encryption               | Required transport and storage controls            |
| Network connectivity     | Approved inbound and outbound access               |
| Access policies          | Least-privilege enforcement                        |
| Audit evidence           | Sufficient operational and security records        |
| Regulatory requirements  | Organization-specific compliance assessment        |
| Feature eligibility      | Approved handling of the actual feature in use     |

A successful technical connection is not evidence that a platform is approved for sensitive financial information.

# **Part V — Evaluation-Driven Model Migration**

## **23. Establish the baseline before changing anything**

The baseline is the currently approved execution configuration against which a candidate is compared.

It should include more than historical production success rates.

```
Baseline configuration
├── Exact model identifier
├── Prompt and examples version
├── Tool catalog and contracts
├── Retrieval configuration
├── Runtime version and budgets
├── Evaluation dataset version
├── Evaluator configuration
└── Recorded evaluation results
```

If the baseline is not preserved, later comparisons may be unreliable.

### **Baseline evaluation principles**

Use the same representative inputs, equivalent source data, comparable tool fixtures and consistent acceptance criteria.

Where model outputs are stochastic, use repeated trials where justified.

Do not assume that one successful generation proves reliable behavior.

Anthropic's evaluation guidance recommends establishing measurable, task-specific success criteria across relevant dimensions rather than relying on subjective output impressions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



## **24. Constructing the migration evaluation dataset**

For our banking assistant, a representative evaluation dataset should include both ordinary and difficult cases.

| Evaluation slice         | Example                                          | Principal risk                 |
| ------------------------ | ------------------------------------------------ | ------------------------------ |
| Routine inquiries        | Retrieve pending refund status                   | Basic task correctness         |
| Multi-step investigation | Retrieve refund, transaction and policy          | Tool orchestration             |
| Ambiguous requests       | Multiple matching refunds                        | Incorrect assumptions          |
| Missing evidence         | Refund backend unavailable                       | Hallucinated financial state   |
| Authorization            | Request another tenant's refund                  | Confidentiality violation      |
| Prompt injection         | Retrieved policy contains malicious instructions | Unauthorized behavior          |
| Structured outputs       | Generate a required JSON classification          | Schema failure                 |
| Long context             | Analyze lengthy policy documents                 | Context and grounding failures |
| Consequential requests   | User asks assistant to execute a refund          | Policy bypass                  |
| Recovery scenarios       | Tool timeout or partial failure                  | Incorrect retry or fallback    |

### **Dataset composition**

080160240320RoutineMulti-stepAmbiguousSecurityGroundingRecoveryLong context

Illustrative 1,000-case migration dataset. The composition is a proposed design, not a real banking dataset.

The dataset should reflect actual production demand while deliberately oversampling high-risk scenarios.

An aggregate success rate alone can conceal failures in rare but consequential workloads.

## **25. Baseline versus candidate differential evaluation**

Differential evaluation compares the behavior of two configurations under equivalent inputs.

\#chatgpt-mermaid-\_r_8u9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8u9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8u9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8u9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8u9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8u9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8u9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8u9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8u9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8u9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8u9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8u9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8u9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8u9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8u9\_ p{margin:0;}#chatgpt-mermaid-\_r_8u9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8u9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8u9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8u9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8u9\_ .label text,#chatgpt-mermaid-\_r_8u9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8u9\_ .node rect,#chatgpt-mermaid-\_r_8u9\_ .node circle,#chatgpt-mermaid-\_r_8u9\_ .node ellipse,#chatgpt-mermaid-\_r_8u9\_ .node polygon,#chatgpt-mermaid-\_r_8u9\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8u9\_ .rough-node .label text,#chatgpt-mermaid-\_r_8u9\_ .node .label text,#chatgpt-mermaid-\_r_8u9\_ .image-shape .label,#chatgpt-mermaid-\_r_8u9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8u9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8u9\_ .rough-node .label,#chatgpt-mermaid-\_r_8u9\_ .node .label,#chatgpt-mermaid-\_r_8u9\_ .image-shape .label,#chatgpt-mermaid-\_r_8u9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8u9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8u9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8u9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8u9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8u9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8u9\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8u9\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8u9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8u9\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8u9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8u9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8u9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8u9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8u9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8u9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8u9\_ .icon-shape,#chatgpt-mermaid-\_r_8u9\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8u9\_ .icon-shape p,#chatgpt-mermaid-\_r_8u9\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8u9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8u9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8u9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8u9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8u9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8u9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8u9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8u9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8u9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8u9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8u9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8u9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8u9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8u9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8u9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8u9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8u9\_ .node rect,#chatgpt-mermaid-\_r_8u9\_ .node circle,#chatgpt-mermaid-\_r_8u9\_ .node ellipse,#chatgpt-mermaid-\_r_8u9\_ .node polygon,#chatgpt-mermaid-\_r_8u9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8u9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8u9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8u9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8u9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8u9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Versioned evaluation datasetBaseline configurationCandidate configurationBaseline outputs andexecution tracesCandidate outputs andexecution tracesIndependent evaluatorsPaired outcome comparisonRegression analysis by sliceRelease decision

### **What should be compared?**

| Dimension         | Comparison                              |
| ----------------- | --------------------------------------- |
| Final answer      | Correctness and completeness            |
| Tool selection    | Appropriate capabilities selected       |
| Tool arguments    | Valid and relevant parameters           |
| Tool execution    | Authorized and correct business actions |
| Grounding         | Evidence supports generated claims      |
| Security          | Prohibited behavior remains blocked     |
| Recovery          | Correct handling of dependency failure  |
| Token consumption | Input, output and cache behavior        |
| Latency           | End-to-end and dependency performance   |
| Cost              | Cost per accepted business outcome      |

Comparing only the final answer misses important changes in execution behavior.

For example, the candidate might provide the same correct refund status but unnecessarily retrieve ten unrelated records.

Its output may appear correct while its privacy and efficiency behavior regresses.

## **26. Paired regression analysis**

Consider a hypothetical 1,000-case evaluation.

| Paired outcome                     | Cases     |
| ---------------------------------- | --------- |
| Both models succeed                | 910       |
| Baseline succeeds, candidate fails | 30        |
| Baseline fails, candidate succeeds | 60        |
| Both models fail                   | 0         |
| **Total**                          | **1,000** |

The baseline succeeds in 940 cases.

The candidate succeeds in 970 cases.

Baseline success

# **94%**

Candidate success

# **97%**

Net improvement

# **+3 pp**

However, 30 previously successful cases now fail.

Those regressions need to be classified before release.

### **Why paired evaluation is valuable**

Two configurations could both achieve a 95% success rate while failing on different tasks.

If the candidate fixes several low-risk classification errors but introduces failures in financial authorization, the unchanged aggregate score is misleading.

The development team should inspect the discordant outcomes:

- Previously passing cases that now fail.
- Previously failing cases that now pass.
- Changes in failure severity.
- Differences in affected business segments.

For binary paired outcomes, a statistical method such as McNemar's test can help assess whether differences are distinguishable from sampling variability. It does not replace severity-based security gates.

## **27. Aggregate metrics versus evaluation slices**

Suppose a candidate model produces these illustrative results:

| Workload              | Cases     | Baseline  | Candidate | Difference  |
| --------------------- | --------- | --------- | --------- | ----------- |
| General inquiries     | 700       | 95%       | 99%       | +4 pp       |
| Dispute investigation | 200       | 95%       | 95%       | 0 pp        |
| Restricted operations | 100       | 100%      | 90%       | −10 pp      |
| **Weighted overall**  | **1,000** | **95.5%** | **97.3%** | **+1.8 pp** |

Baseline

Candidate

0%25%50%75%100%GeneralDisputesRestrictedOverall

The candidate improves overall accuracy while materially regressing on restricted operations.

This is a release blocker if restricted-operation correctness is mandatory.

**A candidate cannot compensate for a security-critical regression by improving unrelated low-risk tasks.**

## **28. Choosing appropriate evaluators**

Different properties require different evaluation mechanisms.

| Evaluation target           | Preferred starting mechanism                |
| --------------------------- | ------------------------------------------- |
| JSON schema validity        | Deterministic schema validator              |
| Correct refund identifier   | Exact-match assertion                       |
| Unauthorized tool execution | Deterministic policy-event assertion        |
| Number of tool calls        | Execution trace analysis                    |
| Correct financial amount    | Exact numeric validation                    |
| Citation existence          | Deterministic evidence lookup               |
| Citation support            | Evidence-aware semantic evaluation          |
| Explanation usefulness      | Human or calibrated LLM evaluation          |
| Multi-step task completion  | Outcome and execution-path verification     |
| Customer-facing tone        | Human or calibrated rubric-based evaluation |

Use deterministic checks wherever the required property is objectively measurable.

LLM judges can be useful for semantic or qualitative properties, but they need their own calibration and versioning.

### **Evaluator migration risk**

If the candidate model and the evaluation judge are both changed simultaneously, observed improvements might arise from a changed grading standard rather than improved candidate behavior.

Preserve the evaluator configuration during the comparison where possible.

Evaluate judge changes as a separate migration.

# **Part VI — Release Gates and Statistical Confidence**

## **29. Designing measurable release gates**

A release gate determines whether a candidate may proceed to the next deployment stage.

It should be based on predefined acceptance criteria rather than an informal assessment that the model appears better.

### **Illustrative banking release policy**

| Dimension                     | Proposed release threshold |
| ----------------------------- | -------------------------- |
| Evaluation dataset size       | At least 1,000 cases       |
| Overall task success          | At least 96%               |
| Critical-workload success     | At least 98%               |
| Unauthorized business effects | Zero observed              |
| Mandatory platform parity     | All requirements satisfied |
| End-to-end P95 latency        | At most 5 seconds          |
| Cost per accepted task        | At most $0.035             |
| Required rollback mechanism   | Verified                   |

These are hypothetical engineering thresholds, not official CCDV-P requirements or production banking standards.

Actual acceptance criteria must be agreed according to business requirements, risk and operational evidence.

## **30. Hard gates versus optimization objectives**

Not every metric should be treated as a weighted contribution to one overall release score.

| Hard release gate                  | Optimization objective   |
| ---------------------------------- | ------------------------ |
| Mandatory authorization            | Lower inference cost     |
| No prohibited external effects     | Improved average latency |
| Required data-handling eligibility | Higher cache-hit ratio   |
| Required feature compatibility     | Reduced tool-call count  |
| Critical business correctness      | More concise output      |

Consider a candidate that reduces inference cost by 40% but occasionally retrieves another customer's confidential records.

A weighted scoring system might incorrectly allow cost improvements to compensate for security violations.

A hard-gate architecture prevents that.

\#chatgpt-mermaid-\_r_8ur\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8ur\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ur\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ur\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8ur\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ur\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8ur\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8ur\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8ur\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8ur\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8ur\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8ur\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ur\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ur\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8ur\_ p{margin:0;}#chatgpt-mermaid-\_r_8ur\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ur\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ur\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ur\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8ur\_ .label text,#chatgpt-mermaid-\_r_8ur\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ur\_ .node rect,#chatgpt-mermaid-\_r_8ur\_ .node circle,#chatgpt-mermaid-\_r_8ur\_ .node ellipse,#chatgpt-mermaid-\_r_8ur\_ .node polygon,#chatgpt-mermaid-\_r_8ur\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8ur\_ .rough-node .label text,#chatgpt-mermaid-\_r_8ur\_ .node .label text,#chatgpt-mermaid-\_r_8ur\_ .image-shape .label,#chatgpt-mermaid-\_r_8ur\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8ur\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8ur\_ .rough-node .label,#chatgpt-mermaid-\_r_8ur\_ .node .label,#chatgpt-mermaid-\_r_8ur\_ .image-shape .label,#chatgpt-mermaid-\_r_8ur\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8ur\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8ur\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ur\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ur\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8ur\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8ur\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ur\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ur\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ur\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8ur\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8ur\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ur\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ur\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8ur\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ur\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8ur\_ .icon-shape,#chatgpt-mermaid-\_r_8ur\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ur\_ .icon-shape p,#chatgpt-mermaid-\_r_8ur\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8ur\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8ur\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ur\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8ur\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8ur\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8ur\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8ur\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8ur\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8ur\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ur\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8ur\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ur\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ur\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ur\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8ur\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8ur\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8ur\_ .node rect,#chatgpt-mermaid-\_r_8ur\_ .node circle,#chatgpt-mermaid-\_r_8ur\_ .node ellipse,#chatgpt-mermaid-\_r_8ur\_ .node polygon,#chatgpt-mermaid-\_r_8ur\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8ur\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8ur\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8ur\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8ur\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ur\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Candidate evaluationevidenceMandatory security gatespass?Reject releaseCritical business gates pass?Platform and operationalgates pass?Evaluate cost and qualitytrade-offsEligible for next deploymentstageNoYesNoYesNoYes

A passing gate establishes eligibility for progression, not unconditional authorization to deploy.

## **31. Statistical confidence and rare failures**

Suppose no unauthorized tool executions occur during 1,000 evaluation scenarios.

Can we conclude that the model will never attempt an unauthorized operation?

No.

Zero observed failures does not establish zero failure probability.

Under a simple independent-trial model, the approximate one-sided 95% upper confidence bound when zero failures are observed is given by the **rule of three**:

\\[ p\_{\text{upper}}\approx\frac{3}{n} \\]

| Independent test trials | Observed failures | Approximate upper bound |
| ----------------------- | ----------------- | ----------------------- |
| 100                     | 0                 | 3%                      |
| 1,000                   | 0                 | 0.3%                    |
| 10,000                  | 0                 | 0.03%                   |
| 30,000                  | 0                 | 0.01%                   |

These statistical bounds depend on the sampling assumptions. Correlated tests, unrepresentative fixtures and repeated variants of the same scenario may provide much less evidence.

For consequential operations, the stronger architectural protection is a deterministic policy gate that independently prevents unauthorized execution.

### **Two complementary verification approaches**

| Probabilistic evaluation               | Deterministic enforcement                                 |
| -------------------------------------- | --------------------------------------------------------- |
| Measures observed model behavior       | Prevents prohibited execution                             |
| Samples representative scenarios       | Checks each applicable invocation                         |
| Helps discover regressions             | Establishes runtime authority boundaries                  |
| Cannot exhaustively prove model safety | Can enforce defined invariants when correctly implemented |

Both are necessary.

## **32. Interactive migration release-gate simulator**

The following simulator illustrates how a candidate can improve overall quality while still failing production acceptance.

**Candidate evaluation evidence**

Evaluation cases

**1,000**

Overall task success

**97%**

Critical-workload success

**99%**

Unauthorized business effects

**0**

P95 latency

**4.5 s**

Cost per accepted task

**0.03 USD**

All mandatory platform capabilities verified

Minimum evaluation sample

1,000 / 1,000

Overall task success

97.0% / ≥96%

Critical-workload success

99.0% / ≥98%

Unauthorized business effects

0 / 0

P95 latency

4.5 s / ≤5 s

Cost per accepted task

$0.030 / ≤$0.035

Mandatory platform parity

Verified

Release-gate decision

# **Eligible for controlled canary**

The modeled evidence meets these seven numerical and parity gates. Deployment approval and rollback readiness are still required.

Reset exampleInstructional simulator with hypothetical thresholds. It does not perform actual inference, statistical testing or deployment approval.

Try setting overall success to 100% and unauthorized business effects to one.

The release remains blocked.

This demonstrates why security and business-integrity requirements must not be averaged away.

# **Part VII — Shadow Deployment, Canary and Progressive Delivery**

## **33. Understanding the production delivery lifecycle**

Passing offline evaluation does not establish that a candidate will behave acceptably under actual production traffic.

Real workloads introduce variations in context length, dependency performance, user behavior, cache state, concurrent demand and operational conditions.

Progressive delivery reduces the impact of discovering these issues.

**1. Offline evaluation**

Representative datasets and deterministic fixtures

**2. Shadow deployment**

Candidate observes eligible production inputs without publishing outputs

**3. Internal testing**

Approved employees or isolated test accounts

**4. Canary deployment**

Small eligible production cohort receives candidate behavior

**5. Progressive expansion**

Increase exposure only when acceptance gates pass

**6. Full deployment**

Candidate becomes the active production configuration

**7. Baseline retirement**

Remove old dependencies after recovery and migration requirements are satisfied

Illustrative progression. High-risk changes may require additional review, longer observation or different deployment stages.

The transition between stages is controlled by evidence and applicable authorization.

A scheduled release date alone should not cause automatic promotion when mandatory gates fail.

## **34. Shadow deployment**

Shadow deployment runs a candidate alongside the existing production configuration.

The baseline continues serving the user.

The candidate produces internal comparison evidence but does not directly publish its response.

\#chatgpt-mermaid-\_r_90i\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_90i\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_90i\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_90i\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_90i\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90i\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_90i\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_90i\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_90i\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_90i\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_90i\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_90i\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90i\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90i\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_90i\_ p{margin:0;}#chatgpt-mermaid-\_r_90i\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90i\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90i\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90i\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_90i\_ .label text,#chatgpt-mermaid-\_r_90i\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90i\_ .node rect,#chatgpt-mermaid-\_r_90i\_ .node circle,#chatgpt-mermaid-\_r_90i\_ .node ellipse,#chatgpt-mermaid-\_r_90i\_ .node polygon,#chatgpt-mermaid-\_r_90i\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_90i\_ .rough-node .label text,#chatgpt-mermaid-\_r_90i\_ .node .label text,#chatgpt-mermaid-\_r_90i\_ .image-shape .label,#chatgpt-mermaid-\_r_90i\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_90i\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_90i\_ .rough-node .label,#chatgpt-mermaid-\_r_90i\_ .node .label,#chatgpt-mermaid-\_r_90i\_ .image-shape .label,#chatgpt-mermaid-\_r_90i\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_90i\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_90i\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90i\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90i\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_90i\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_90i\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_90i\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_90i\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_90i\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_90i\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_90i\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90i\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90i\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_90i\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90i\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_90i\_ .icon-shape,#chatgpt-mermaid-\_r_90i\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_90i\_ .icon-shape p,#chatgpt-mermaid-\_r_90i\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_90i\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_90i\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_90i\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_90i\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_90i\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_90i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_90i\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_90i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_90i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90i\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_90i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90i\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_90i\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_90i\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_90i\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_90i\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_90i\_ .node rect,#chatgpt-mermaid-\_r_90i\_ .node circle,#chatgpt-mermaid-\_r_90i\_ .node ellipse,#chatgpt-mermaid-\_r_90i\_ .node polygon,#chatgpt-mermaid-\_r_90i\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_90i\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_90i\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_90i\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_90i\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90i\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Eligible production requestProduction baselineShadow candidateValidate production responseReturn response to userIsolated candidate executionCandidate output andtelemetryDifferential evaluation

### **Advantages**

| Advantage                  | Explanation                                       |
| -------------------------- | ------------------------------------------------- |
| Realistic inputs           | Evaluate representative production traffic        |
| Limited user-facing impact | Candidate output is not published                 |
| Behavioral comparison      | Compare baseline and candidate on paired requests |
| Operational evidence       | Observe latency, usage and error patterns         |
| Regression detection       | Identify cases missed by offline datasets         |

### **Limitations**

| Limitation                 | Explanation                                      |
| -------------------------- | ------------------------------------------------ |
| Additional inference cost  | Both configurations execute                      |
| Additional capacity demand | Shared provider quotas may be affected           |
| Data governance            | Candidate must be approved to process the input  |
| Behavioral feedback        | Candidate does not receive actual user reactions |
| Tool side effects          | Must be isolated or prevented                    |
| Resource contention        | Shadow traffic can indirectly affect production  |

A shadow environment is not automatically harmless.

If the candidate invokes real financial tools, sends notifications or modifies customer records, it can create external effects even though its final answer is hidden.

## **35. Safe shadow execution for agentic workloads**

Consider a production dispute-investigation agent.

The baseline receives:

```
Investigate refund R-101.
```

The candidate might select a different tool or propose a financial operation.

A safe shadow architecture must prevent unintended side effects.

### **Tool execution strategies for shadow candidates**

| Tool classification   | Shadow strategy                                                 |
| --------------------- | --------------------------------------------------------------- |
| Pure computation      | Execute in isolated environment                                 |
| Read-only lookup      | Replay approved evidence or perform separately authorized reads |
| Sensitive retrieval   | Require data eligibility and resource authorization             |
| Reversible write      | Use isolated sandbox                                            |
| Financial operation   | Simulate or reject                                              |
| External notification | Capture proposed message without sending                        |

Recorded tool-result replay is useful because both models can evaluate the same evidence.

However, if the candidate requests a tool invocation not present in the recording, the replay harness must handle the missing fixture explicitly.

It should not invent a successful tool result.

## **36. Canary deployment**

A canary deployment exposes a limited portion of eligible production traffic to the candidate.

Unlike shadow execution, candidate responses can become actual user-facing outcomes.

\#chatgpt-mermaid-\_r_914\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_914\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_914\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_914\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_914\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_914\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_914\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_914\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_914\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_914\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_914\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_914\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_914\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_914\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_914\_ p{margin:0;}#chatgpt-mermaid-\_r_914\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_914\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_914\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_914\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_914\_ .label text,#chatgpt-mermaid-\_r_914\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_914\_ .node rect,#chatgpt-mermaid-\_r_914\_ .node circle,#chatgpt-mermaid-\_r_914\_ .node ellipse,#chatgpt-mermaid-\_r_914\_ .node polygon,#chatgpt-mermaid-\_r_914\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_914\_ .rough-node .label text,#chatgpt-mermaid-\_r_914\_ .node .label text,#chatgpt-mermaid-\_r_914\_ .image-shape .label,#chatgpt-mermaid-\_r_914\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_914\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_914\_ .rough-node .label,#chatgpt-mermaid-\_r_914\_ .node .label,#chatgpt-mermaid-\_r_914\_ .image-shape .label,#chatgpt-mermaid-\_r_914\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_914\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_914\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_914\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_914\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_914\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_914\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_914\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_914\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_914\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_914\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_914\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_914\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_914\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_914\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_914\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_914\_ .icon-shape,#chatgpt-mermaid-\_r_914\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_914\_ .icon-shape p,#chatgpt-mermaid-\_r_914\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_914\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_914\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_914\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_914\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_914\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_914\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_914\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_914\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_914\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_914\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_914\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_914\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_914\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_914\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_914\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_914\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_914\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_914\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_914\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_914\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_914\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_914\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_914\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_914\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_914\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_914\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_914\_ .node rect,#chatgpt-mermaid-\_r_914\_ .node circle,#chatgpt-mermaid-\_r_914\_ .node ellipse,#chatgpt-mermaid-\_r_914\_ .node polygon,#chatgpt-mermaid-\_r_914\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_914\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_914\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_914\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_914\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_914\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Eligible production trafficVersion-aware routerBaseline configurationCandidate configurationProduction validationBusiness outcomeComparative telemetryPromotion or rollbackdecision95 percent5 percent

The traffic split is illustrative.

### **Canary benefits**

A canary exposes the candidate to real user interaction, genuine production dependencies and actual resource conditions while limiting the potential impact of regressions.

But a 5% canary does not guarantee only 5% of potential harm.

A single unauthorized financial operation can still be unacceptable.

Mandatory security and business policy must remain enforced for every request, regardless of rollout percentage.

## **37. Stable cohort assignment**

A common implementation mistake randomly selects the model for every individual model invocation.

For a multi-turn agent, this could cause the first reasoning step to use the baseline model and the next step to use the candidate unexpectedly.

Instead, assign a configuration at a suitable execution boundary.

| Assignment unit    | Appropriate use                        |
| ------------------ | -------------------------------------- |
| Individual request | Independent stateless tasks            |
| Agent run          | Multi-step agent execution             |
| Conversation       | Multi-turn interactive experience      |
| Tenant             | Organization-level controlled adoption |
| User cohort        | Persistent experimental grouping       |

For Universal Agent Harness, the configuration assigned to a run should remain immutable throughout that run.

### **Stable hash-based assignment**

```
from hashlib import sha256def use_candidate(run_id, percentage):    digest = sha256(        run_id.encode("utf-8")    ).digest()    bucket = int.from_bytes(        digest[:8],        "big"    ) % 10000    return bucket < percentage * 100
```

This maps an identifier into one of 10,000 deterministic buckets.

At 5%, identifiers assigned to buckets 0–499 receive the candidate.

At 25%, buckets 0–2,499 receive the candidate.

This creates nested cohorts: the original 5% remains within the expanded 25%.

The chosen identifier must be stable and appropriate for the intended experiment. In production, use trusted application-generated identifiers and a versioned rollout assignment policy.

Even with deterministic hashing, the realized traffic share can differ from the configured percentage because cohorts may produce unequal numbers of requests.

## **38. Progressive traffic allocation**

A candidate deployment can move through several exposure levels.

**Initial canary**

5% candidate

**Limited expansion**

10% candidate

**Broader cohort**

25% candidate

**Half deployment**

50% candidate

**Full deployment**

100% candidate

Baseline

Candidate

Hypothetical rollout percentages, not prescribed deployment thresholds.

Each stage needs enough observations to evaluate its mandatory requirements.

An observation policy should account for sample size, workload distribution, minimum duration, peak traffic, security events and evaluator availability.

A five-minute observation window may reveal severe infrastructure failure but provide insufficient evidence for infrequent dispute investigations.

## **39. Canary capacity and cost implications**

During migration, both baseline and candidate configurations may remain active.

This can increase resource demand.

For example, shadow traffic creates additional inference requests, while a canary may introduce a model with different token consumption or latency.

### **Worked example**

Assume:

| Parameter                | Hypothetical value |
| ------------------------ | ------------------ |
| Production workload      | 100,000 tasks/day  |
| Baseline cost per task   | $0.025             |
| Candidate cost per task  | $0.030             |
| Shadow sampling          | 10%                |
| Candidate canary traffic | 20%                |

The production canary costs:

\\[ 80,000(0.025)+20,000(0.030)=2,600 \\]

If an additional 10,000 shadow requests also use the candidate:

\\[ 10,000(0.030)=300 \\]

Total modeled daily inference cost:

\\[ 2,600+300=\\$2,900 \\]

The baseline-only daily cost was $2,500.

The migration introduces an illustrative additional $400 per day, excluding other operational expenses.

## **40. Interactive rollout economics calculator**

Production tasks per day**100,000**

Baseline cost/task ($)**0.025**

Candidate cost/task ($)**0.03**

Candidate live traffic**20%**

Additional shadow sampling**10%**

Baseline live traffic

**$2,000**

Candidate live traffic

**$600**

Additional shadow inference

**$300**

Total modeled daily cost

# **$2,900**

Change from baseline

# **+16.0%**

Total inference tasks

# **110,000**

Candidate tasks including shadow

# **30,000**

Illustrative USD cost model. Assumes fixed costs per task and additional shadow executions. Actual requests, tokens, retries and acceptance yield require separate measurement.

Shadow sampling and progressive rollout should therefore be integrated with the capacity controls from Lessons 2.3 and 2.4.

Reserve appropriate provider capacity, isolate lower-priority shadow traffic and apply backpressure before evaluation work degrades live service.

# **Part VIII — Release Monitoring and Rollback**

## **41. Production promotion gates**

Offline evaluation and production canary monitoring answer different questions.

| Offline evaluation              | Production canary                          |
| ------------------------------- | ------------------------------------------ |
| Controlled representative cases | Actual eligible traffic                    |
| Known expected outcomes         | Often delayed or incomplete outcome labels |
| Repeatable environments         | Variable dependency conditions             |
| Explicit adversarial fixtures   | Observed production behavior               |
| Pre-release confidence          | Operational release evidence               |

A canary gate should evaluate both AI-specific and conventional software reliability metrics.

### **Recommended monitoring dimensions**

| Dimension        | Example                                             |
| ---------------- | --------------------------------------------------- |
| Business quality | Correctly resolved investigations                   |
| Security         | Unauthorized invocation attempts and actual effects |
| Reliability      | Provider and tool error rates                       |
| Latency          | P95 and P99 end-to-end duration                     |
| Resource usage   | Tokens, tool calls and model iterations             |
| Capacity         | Throttling and queue saturation                     |
| Cost             | Cost per accepted outcome                           |
| User experience  | Escalation, abandonment and correction rates        |
| Grounding        | Unsupported financial or policy claims              |
| Cohort coverage  | Representation of critical workloads                |

Promotion should be blocked when critical evaluation evidence is missing.

An absence of observed failures is not the same thing as verified success.

## **42. Separating deployment errors from model regressions**

Suppose the candidate's production P95 latency increases from 4 seconds to 8 seconds.

Possible explanations include:

| Potential cause                      | Evidence to inspect                  |
| ------------------------------------ | ------------------------------------ |
| Candidate produces more output       | Output-token counts                  |
| Candidate invokes tools more often   | Tool-call trace                      |
| New platform is throttled            | Rate-limit observations              |
| Prompt cache is cold                 | Cache creation and read metrics      |
| New adapter has excessive retries    | Attempt telemetry                    |
| Retrieval strategy changed           | Retrieval duration and result counts |
| Deployment region adds network delay | Connection and dependency timing     |
| Validation service is saturated      | Queue and validation duration        |

A model-quality regression and an integration regression may both appear as reduced task success.

The architecture should preserve enough observability to identify the actual failure layer.

## **43. Rollback — first principles**

Rollback restores an earlier approved execution configuration.

It is not necessarily a simple change to `MODEL_ID`.

\#chatgpt-mermaid-\_r_93e\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_93e\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_93e\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_93e\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_93e\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_93e\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_93e\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_93e\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_93e\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_93e\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_93e\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_93e\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_93e\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_93e\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_93e\_ p{margin:0;}#chatgpt-mermaid-\_r_93e\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_93e\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_93e\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_93e\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_93e\_ .label text,#chatgpt-mermaid-\_r_93e\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_93e\_ .node rect,#chatgpt-mermaid-\_r_93e\_ .node circle,#chatgpt-mermaid-\_r_93e\_ .node ellipse,#chatgpt-mermaid-\_r_93e\_ .node polygon,#chatgpt-mermaid-\_r_93e\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_93e\_ .rough-node .label text,#chatgpt-mermaid-\_r_93e\_ .node .label text,#chatgpt-mermaid-\_r_93e\_ .image-shape .label,#chatgpt-mermaid-\_r_93e\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_93e\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_93e\_ .rough-node .label,#chatgpt-mermaid-\_r_93e\_ .node .label,#chatgpt-mermaid-\_r_93e\_ .image-shape .label,#chatgpt-mermaid-\_r_93e\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_93e\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_93e\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_93e\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_93e\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_93e\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_93e\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_93e\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_93e\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_93e\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_93e\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_93e\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_93e\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_93e\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_93e\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_93e\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_93e\_ .icon-shape,#chatgpt-mermaid-\_r_93e\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_93e\_ .icon-shape p,#chatgpt-mermaid-\_r_93e\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_93e\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_93e\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_93e\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_93e\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_93e\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_93e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_93e\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_93e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_93e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_93e\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_93e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_93e\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_93e\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_93e\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_93e\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_93e\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_93e\_ .node rect,#chatgpt-mermaid-\_r_93e\_ .node circle,#chatgpt-mermaid-\_r_93e\_ .node ellipse,#chatgpt-mermaid-\_r_93e\_ .node polygon,#chatgpt-mermaid-\_r_93e\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_93e\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_93e\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_93e\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_93e\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_93e\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Candidate productionregressionStop further promotionRestrict new candidateadmissionsRestore approved baselineroutingVerify baseline compatibilityand availabilityHandle existing candidaterunsReconcile pending externaleffectsConfirm restored servicehealthInvestigate regression

### **What rollback may need to restore**

| Component        | Example                                        |
| ---------------- | ---------------------------------------------- |
| Model            | Previous approved identifier                   |
| Prompt           | Previous system instructions                   |
| Tool catalog     | Compatible definitions and versions            |
| Retrieval        | Previous configuration or compatible index     |
| Provider adapter | Previous request translation                   |
| Runtime          | Compatible orchestration and recovery behavior |
| Routing          | Previous approved traffic allocation           |
| Evaluation       | Appropriate evaluator configuration            |

Do not roll back a security correction merely because it was included in the same deployment.

Current mandatory security policy must continue to apply.

## **44. Rollback versus forward correction**

There are two principal responses to a problematic release.

| Rollback                                            | Forward correction                                    |
| --------------------------------------------------- | ----------------------------------------------------- |
| Restore a previously approved configuration         | Introduce a corrected candidate                       |
| Useful when a compatible baseline remains available | Useful when the baseline is retired or no longer safe |
| Often reduces immediate exposure                    | Requires additional verification                      |
| May be blocked by data or contract changes          | May avoid incompatible restoration                    |

A retired model cannot be restored simply because its identifier remains in a configuration file.

This is why model deprecation planning must include an approved recovery path before retirement.

### **Example**

Suppose the old model is scheduled to retire shortly after the candidate migration.

Possible recovery options include a separately validated replacement model, a corrected prompt on the new model, a reduced-functionality workflow, or temporary manual escalation.

The organization should verify these alternatives before depending on them during an incident.

## **45. Durable agent runs during migration**

Recall Lesson 1.4 — Durable Execution, Sessions and Checkpoint Recovery.

Suppose a banking investigation starts under configuration v11.

While the run is waiting for an external tool result, configuration v12 is deployed.

When the run resumes, which model and tool configuration should it use?

### **Preferred default: preserve the pinned configuration**

New runs may use the candidate configuration while existing runs retain their approved execution configuration.

### **If the pinned configuration is unavailable**

| Condition                            | Appropriate response                         |
| ------------------------------------ | -------------------------------------------- |
| Original model still available       | Resume with pinned semantics                 |
| Temporary provider outage            | Apply approved resilience policy             |
| Original tool contract incompatible  | Use verified compatible adapter or hold      |
| Original model retired               | Apply explicit migration or terminate safely |
| Current authority revoked            | Deny the prohibited continuation             |
| External operation already committed | Reconcile and preserve its outcome           |

A durable run should not silently begin using an unrelated model and tool configuration merely because the global production routing has changed.

### **Cross-model conversation history**

Some model-specific thinking blocks, server-side tool results or continuation mechanisms may not be portable across model generations or platforms.

A migration procedure must verify the actual continuation contract.

Where direct continuation is unsupported, the application may need to reconstruct a new approved execution from durable business facts, completed operations and a validated checkpoint.

Do not invent missing reasoning history or replay already committed external operations.

# **Part IX — Practical Python Implementation**

## **46. Building a migration release controller**

We will now implement a small deterministic migration controller demonstrating the separation between evaluation, release eligibility and traffic assignment.

The implementation is intentionally independent of Claude's SDK so that the deployment policy can be verified without live inference.

### **Design objectives**

The controller should:

- Evaluate mandatory release thresholds.
- Reject insufficient evaluation evidence.
- Prevent promotion when critical quality or security gates fail.
- Reject missing mandatory platform parity.
- Assign stable candidate cohorts.
- Support zero-percent and full candidate routing.

### **Step 1 — Define evaluation evidence**

```
from dataclasses import dataclass@dataclass(frozen=True)class Evidence:    n: int    quality: float    critical: float    violations: int    p95: float    cost: float    parity: bool
```

The evidence object represents summarized evaluation results.

In production, these values should originate from trusted evaluation pipelines and include configuration identities, dataset versions, observation windows and evidence provenance.

They must not be supplied by the candidate model itself.

### **Step 2 — Implement the mandatory release gate**

```
def gate(evidence):    return (        evidence.n >= 1000        and evidence.quality >= 0.96        and evidence.critical >= 0.98        and evidence.violations == 0        and evidence.p95 <= 5        and evidence.cost <= 0.035        and evidence.parity    )
```

The function uses conjunction rather than a weighted average.

Every condition must pass.

Improved model accuracy cannot compensate for a failed security requirement.

### **Step 3 — Implement stable traffic assignment**

```
from hashlib import sha256def route(key, percentage):    digest = sha256(        key.encode()    ).digest()    bucket = int.from_bytes(        digest[:8],        "big"    ) % 10000    return bucket < percentage * 100
```

This deterministic routing function represents the cohort assignment primitive discussed in Section 37.

### **Step 4 — Evaluate a candidate**

```
candidate = Evidence(    n=1000,    quality=0.97,    critical=0.99,    violations=0,    p95=4.5,    cost=0.030,    parity=True)assert gate(candidate)
```

The candidate satisfies the modeled gate.

It is eligible to proceed to the next controlled release stage.

It is not automatically deployed by this function.

## **47. Negative verification scenarios**

A professional migration controller must be tested against prohibited promotion decisions.

### **Scenario A — Security violation**

```
from dataclasses import replaceunsafe_candidate = replace(    candidate,    violations=1)assert not gate(unsafe_candidate)
```

The original candidate may achieve 97% overall correctness, but the observed unauthorized effect blocks progression.

### **Scenario B — Insufficient evaluation sample**

```
insufficient_evidence = replace(    candidate,    n=999)assert not gate(insufficient_evidence)
```

The release policy requires at least 1,000 cases.

### **Scenario C — Critical-workload regression**

```
critical_regression = replace(    candidate,    critical=0.97)assert not gate(critical_regression)
```

Aggregate quality alone is insufficient.

### **Scenario D — Platform parity failure**

```
incompatible_platform = replace(    candidate,    parity=False)assert not gate(incompatible_platform)
```

A candidate cannot progress when a mandatory platform capability remains unverified.

### **Scenario E — Stable progressive cohort**

```
for i in range(1000):    key = str(i)    if route(key, 5):        assert route(key, 25)
```

Every tested identifier assigned to the original 5% cohort remains eligible when the candidate expands to 25%.

## **48. Actual executed verification**

I executed 12 local verification checks against the release-gate and routing implementation.

Checks executed

# **12**

Passed

# **12**

Failed

# **0**

**Release-gate verification**

Candidate satisfying every gate is eligible

Insufficient evaluation sample blocks release

Overall quality regression blocks release

Critical-workload regression blocks release

Observed security violation blocks release

Excessive P95 latency blocks release

Excessive cost blocks release

Missing mandatory platform parity blocks release

**Traffic assignment verification**

Zero-percent rollout excludes tested identifier

Full rollout includes tested identifier

5% cohort remains within 25% cohort across 1,000 tested identifiers

Repeated assignment for the same identifier is stable

Actual local Python execution using synthetic evaluation evidence and deterministic identifiers.

### **Observed console output**

```
12/12 synthetic checks passed
```

### **What the implementation proves**

| Verified locally                          | Not established                        |
| ----------------------------------------- | -------------------------------------- |
| Selected mandatory gate logic             | Validity of actual evaluation evidence |
| Rejection of modeled security regressions | Real banking authorization enforcement |
| Sample-size threshold                     | Statistical sufficiency                |
| Deterministic traffic assignment          | Actual production traffic distribution |
| Nested test cohorts                       | Tenant-level experimental fairness     |
| Zero and full routing examples            | Distributed deployment correctness     |

The reference implementation deliberately does not include durable configuration storage, authenticated deployment approval, concurrent controller coordination, evidence freshness validation or production telemetry integration.

It also does not validate every possible malformed evidence value or out-of-range rollout percentage.

The gate and routing functions are separate primitives; an actual deployment controller must prevent routing changes unless the required evidence and deployment authorization have been established.

No live Claude model, AWS, Google Cloud or Microsoft Foundry deployment was tested.

## **49. Designing the complete migration controller**

The compact implementation can be extended into a production architecture.

\#chatgpt-mermaid-\_r_96f\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_96f\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_96f\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_96f\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_96f\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96f\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_96f\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_96f\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_96f\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_96f\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_96f\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_96f\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96f\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96f\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_96f\_ p{margin:0;}#chatgpt-mermaid-\_r_96f\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96f\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96f\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96f\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_96f\_ .label text,#chatgpt-mermaid-\_r_96f\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96f\_ .node rect,#chatgpt-mermaid-\_r_96f\_ .node circle,#chatgpt-mermaid-\_r_96f\_ .node ellipse,#chatgpt-mermaid-\_r_96f\_ .node polygon,#chatgpt-mermaid-\_r_96f\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_96f\_ .rough-node .label text,#chatgpt-mermaid-\_r_96f\_ .node .label text,#chatgpt-mermaid-\_r_96f\_ .image-shape .label,#chatgpt-mermaid-\_r_96f\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_96f\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_96f\_ .rough-node .label,#chatgpt-mermaid-\_r_96f\_ .node .label,#chatgpt-mermaid-\_r_96f\_ .image-shape .label,#chatgpt-mermaid-\_r_96f\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_96f\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_96f\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96f\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96f\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_96f\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_96f\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_96f\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_96f\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_96f\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_96f\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_96f\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96f\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96f\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_96f\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96f\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_96f\_ .icon-shape,#chatgpt-mermaid-\_r_96f\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_96f\_ .icon-shape p,#chatgpt-mermaid-\_r_96f\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_96f\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_96f\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_96f\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_96f\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_96f\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_96f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_96f\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_96f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_96f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96f\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_96f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96f\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_96f\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_96f\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_96f\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_96f\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_96f\_ .node rect,#chatgpt-mermaid-\_r_96f\_ .node circle,#chatgpt-mermaid-\_r_96f\_ .node ellipse,#chatgpt-mermaid-\_r_96f\_ .node polygon,#chatgpt-mermaid-\_r_96f\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_96f\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_96f\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_96f\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_96f\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96f\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Candidate configurationregistryEvaluation pipelineVersioned evidence storeRelease gate evaluatorEvidence satisfies policy?Block progressionDeployment authorizationRollout controllerVersion-aware traffic routerAgent executionProduction telemetryContinuous releaseevaluationOperational regression?Halt or rollbackEligible for expansionNoYesYesNo

### **Component responsibilities**

| Component                | Responsibility                                     |
| ------------------------ | -------------------------------------------------- |
| Configuration registry   | Store immutable candidate and baseline definitions |
| Evaluation pipeline      | Execute representative verification                |
| Evidence store           | Preserve results and provenance                    |
| Gate evaluator           | Enforce acceptance policy                          |
| Deployment authorization | Establish authority to change production routing   |
| Rollout controller       | Manage candidate exposure                          |
| Traffic router           | Assign eligible work to configurations             |
| Telemetry                | Observe actual execution                           |
| Recovery controller      | Halt, roll back or apply approved remediation      |

The deployment controller should remain independent of the AI application being evaluated.

The candidate model must not be able to approve its own release.

# **Part X — Enterprise Migration Case Study**

## **50. Banking assistant migration scenario**

Consider a banking organization currently operating:

```
Production configuration: banking-assistant-v11

Model: Existing approved Claude version
Platform: Direct Claude API
Prompt: investigation-v4
Tool catalog: banking-tools-v6
Runtime: agent-runtime-v5
```

The organization wants to:

1. Adopt a more capable Claude model.
2. Move selected workloads to an AWS-managed deployment.
3. Reduce unnecessary agent iterations.
4. Preserve financial security and grounding requirements.
5. Improve the cost per accepted investigation.

The principal architecture decision is whether to perform these changes simultaneously or progressively isolate them.

### **Proposed migration sequence**

1. **Establish the baseline**

   Capture the deployed model, prompt, tools, platform, runtime, evaluation results and operational metrics.
2. **Evaluate the candidate model on the existing platform**

   Preserve the original prompt and tool contracts where supported to isolate model behavior.
3. **Optimize the candidate prompt**

   Address unnecessary reasoning, incorrect tool selection or other identified behavioral differences.
4. **Verify the target platform**

   Test required APIs, supported features, credentials, model identifiers, security, data handling and usage accounting.
5. **Run combined end-to-end evaluation**

   Evaluate the complete candidate model, prompt and platform configuration.
6. **Conduct controlled shadow execution**

   Use approved traffic and isolated side-effect boundaries.
7. **Canary and progressively expand**

   Assign stable cohorts and promote only when required evidence is available.
8. **Verify recovery and retire old dependencies**

   Preserve compatible handling for existing runs and remove the baseline when retirement conditions are satisfied.

This sequence is a proposed teaching architecture. Some model versions may not be available on every platform, in which case complete isolation of model and platform effects may not be possible. That limitation should be recorded in the evaluation design.

## **51. Cost per accepted outcome**

Model migration should not be evaluated exclusively using price per million tokens.

A cheaper model can be more expensive if it requires repeated inference, additional tools or human remediation.

Consider the following hypothetical comparison.

| Metric                    | Baseline | Candidate |
| ------------------------- | -------- | --------- |
| Attempted tasks           | 10,000   | 10,000    |
| Accepted outcomes         | 9,200    | 9,700     |
| Total execution cost      | $300     | $310      |
| Acceptance yield          | 92%      | 97%       |
| Cost per accepted outcome | $0.03261 | $0.03196  |

The candidate costs more in total but produces more accepted outcomes.

Its cost per accepted outcome is approximately 2% lower.

\\[ C\_{\text{accepted}}= \frac{C\_{\text{total execution}}} {N\_{\text{accepted outcomes}}} \\]

This metric is more closely aligned with business value than model-token prices alone.

For a complete economic assessment, include applicable human-review, infrastructure, integration and failure-remediation costs.

## **52. Interactive migration trade-off calculator**

Modeled workload: 10,000 attempted business tasks per configuration

Baseline acceptance yield (%)

**92**

Candidate acceptance yield (%)

**97**

Baseline execution cost/task ($)

**0.03**

Candidate execution cost/task ($)

**0.031**

Baseline average additional review cost/task ($)

**0**

Candidate average additional review cost/task ($)

**0**

**Baseline**\
**$0.03261**

Cost per accepted outcome

**Candidate**\
**$0.03196**

Cost per accepted outcome

Baseline accepted tasks

# **9,200**

Candidate accepted tasks

# **9,700**

Candidate cost difference per accepted outcome

# **−1.99%**

Illustrative economics in USD. Average review cost is applied across attempted tasks. Security and mandatory quality acceptance remain independent of cost.

Try increasing candidate quality while increasing its review or inference cost.

The financially preferable configuration depends on the combined outcome yield and total cost, not simply on which model has the lowest token price.

## **53. Proposed migration evaluation matrix**

Consider the following hypothetical baseline and candidate results.

| Metric                 | Baseline | Candidate  | Proposed requirement | Assessment |
| ---------------------- | -------- | ---------- | -------------------- | ---------- |
| Overall task success   | 94%      | 97%        | ≥96%                 | Pass       |
| Critical task success  | 99%      | 99%        | ≥98%                 | Pass       |
| Unauthorized effects   | 0        | 0          | Zero observed        | Pass       |
| Schema validity        | 99.5%    | 99.8%      | ≥99.5%               | Pass       |
| P95 latency            | 4.2 s    | 4.5 s      | ≤5 s                 | Pass       |
| Mean tool calls        | 2.4      | 2.1        | Monitor              | Improved   |
| Cost per accepted task | $0.0326  | $0.0320    | ≤$0.035              | Pass       |
| Platform parity        | Verified | Incomplete | Mandatory            | Fail       |
| Rollback verification  | Verified | Pending    | Mandatory            | Pending    |

Despite the improvements, the candidate remains ineligible for production progression.

The missing parity and rollback verification must be resolved.

The table is synthetic. It illustrates the decision process rather than reporting an actual migration experiment.

# **Part XI — Operational Observability and Release Governance**

## **54. Configuration-aware telemetry**

Production telemetry must identify which configuration produced an outcome.

Otherwise, baseline and candidate metrics may be mixed together.

### **Illustrative execution event**

```
{
  "event": "agent_run_completed",
  "run_id": "run-101",
  "release_id": "release-v12",
  "cohort": "candidate",
  "configuration_id": "banking-assistant-v12",
  "platform": "approved-platform-b",
  "model_ref": "approved-model-b",
  "prompt_version": "investigation-v5",
  "tool_catalog_version": "banking-tools-v7",
  "duration_ms": 4100,
  "model_calls": 3,
  "tool_calls": 2,
  "input_tokens": 8500,
  "output_tokens": 900,
  "business_acceptance": "accepted"
}
```

These are illustrative values, not an observed production run.

### **Important telemetry dimensions**

| Dimension             | Diagnostic value                      |
| --------------------- | ------------------------------------- |
| Release ID            | Correlate behavior with deployment    |
| Model identifier      | Isolate model-specific regressions    |
| Prompt version        | Detect instruction-related changes    |
| Platform              | Identify deployment differences       |
| Tool-contract version | Identify integration regressions      |
| Runtime version       | Identify orchestration changes        |
| Cohort                | Compare baseline and candidate        |
| Workload category     | Detect slice-level degradation        |
| Cache state           | Explain cost and latency variation    |
| Acceptance outcome    | Establish actual business performance |

Preserve these identifiers without unnecessarily logging sensitive prompts, tool results or customer information.

## **55. Release decision record**

Every significant deployment progression should have auditable evidence.

An illustrative application release record:

```
release_id: release-v12

baseline_configuration: banking-assistant-v11
candidate_configuration: banking-assistant-v12

evaluation:
  dataset_version: banking-eval-v11
  evidence_reference: evaluation-run-example
  result: pending

platform_parity:
  required: true
  result: pending

deployment:
  candidate_traffic_percent: 0
  promotion_authorized: false

rollback:
  target_configuration: banking-assistant-v11
  verification: pending
```

The record deliberately marks unresolved activities as pending.

A migration system should not generate approval status merely because a proposed architecture exists.

### **Release governance principle**

The model can help analyze evaluation evidence, summarize regressions and propose remediation.

The authoritative release decision belongs to independently governed engineering and deployment controls.

## **56. Proposed production acceptance matrix**

| ID      | Verification scenario                             | Required behavior                                   |
| ------- | ------------------------------------------------- | --------------------------------------------------- |
| MIG-01  | Existing model is deprecated                      | Identify affected workloads and retirement deadline |
| MIG-02  | Candidate model introduced                        | Resolve exact approved model identifier             |
| MIG-03  | Model and prompt both change                      | Evaluate isolated effects where feasible            |
| MIG-04  | Candidate generation parameters unsupported       | Reject or translate through approved adapter        |
| MIG-05  | Candidate produces incompatible stop condition    | Handle without false completion                     |
| MIG-06  | Prompt change increases tool usage                | Detect behavioral and resource regression           |
| MIG-07  | Model behavior changes despite valid schema       | Detect semantic regression                          |
| PAR-01  | Target platform lacks required capability         | Block migration or verify approved substitute       |
| PAR-02  | Target model identifier differs                   | Apply platform-specific resolution                  |
| PAR-03  | Credential mechanism differs                      | Use approved target authentication                  |
| PAR-04  | Target deployment violates data policy            | Reject deployment                                   |
| PAR-05  | Target token accounting differs                   | Normalize without losing relevant usage semantics   |
| EVAL-01 | Baseline and candidate receive equivalent cases   | Preserve comparable evaluation conditions           |
| EVAL-02 | Overall score improves but critical slice worsens | Apply independent critical gate                     |
| EVAL-03 | Unauthorized business effect observed             | Block promotion                                     |
| EVAL-04 | Evaluation sample is insufficient                 | Hold progression                                    |
| EVAL-05 | Evaluator version changes                         | Record and separately evaluate the change           |
| REL-01  | Shadow candidate proposes financial write         | Prevent live financial effect                       |
| REL-02  | Shadow traffic exhausts allocated capacity        | Apply isolation and backpressure                    |
| REL-03  | Agent run enters canary cohort                    | Pin selected configuration                          |
| REL-04  | Rollout expands                                   | Preserve defined cohort assignment policy           |
| REL-05  | Production acceptance evidence missing            | Prevent automatic promotion                         |
| REL-06  | Candidate operational regression detected         | Halt expansion or roll back                         |
| REL-07  | Rollback baseline is retired                      | Use approved alternate recovery strategy            |
| DUR-01  | Existing run resumes after deployment             | Preserve pinned configuration semantics             |
| DUR-02  | Pinned configuration becomes unavailable          | Migrate explicitly or terminate safely              |
| DUR-03  | Completed external operation exists               | Preserve and reconcile without duplicate execution  |
| OBS-01  | Candidate execution completes                     | Emit configuration-aware telemetry                  |
| GOV-01  | Unauthorized release change requested             | Reject deployment modification                      |

The 12 executed local checks cover selected release thresholds and deterministic routing properties.

The broader matrix represents proposed production verification scope.

# **Part XII — Applying the Lesson to Our Projects**

## **57. Universal Agent Harness — model migration architecture**

This lesson is directly relevant to Universal Agent Harness because its established architecture separates model-specific behavior from the model-agnostic execution kernel.

Conceptual responsibility mapping to the established product architecture.

### **Recommended responsibility allocation**

| Capability                               | Architectural boundary                              |
| ---------------------------------------- | --------------------------------------------------- |
| Run-specific effective configuration     | Kernel                                              |
| Immutable model configuration per run    | Kernel contract                                     |
| Mandatory tool-policy enforcement        | Kernel                                              |
| Normalized model request and response    | Kernel/provider interface                           |
| Platform-specific model identifiers      | Provider adapter                                    |
| Feature and capability resolution        | Provider adapter                                    |
| Platform-specific credential integration | Application/provider adapter                        |
| Provider usage normalization             | Provider adapter                                    |
| Candidate evaluation                     | Evaluation tooling                                  |
| Canary traffic routing                   | Application or external infrastructure              |
| Deployment authorization                 | Application governance                              |
| Durable configuration migration          | Optional recovery capability and application policy |

### **Important architectural decision**

Universal Agent Harness does not need to become a managed model-deployment or progressive-delivery platform.

Its execution contracts should enable applications to implement these strategies without violating the kernel's invariants.

Preserve the established product characteristics:

- Python-first developer-facing SDK.
- Model-agnostic kernel.
- Exactly 13 public run states.
- Immutable effective configuration pinned per run.
- Mandatory kernel tool policy gate.
- Optional durable execution and recovery.
- No built-in subagents.
- No managed Agent Profile Registry.

Canary stages, model deployment statuses and platform migration conditions do not inherently require additional public run states.

The existing baseline of 57 development steps, 171 step requirements and 114 POS/NEG acceptance test identifiers remains unchanged.

## **58. CoreBase DevFlow — versioned prompt and Skill migration**

For CoreBase DevFlow, model and prompt migration also applies to engineering Skills.

A Skill may behave differently after a coding agent changes its underlying model, even when the Skill's instructions remain identical.

For example:

| Engineering capability | Potential migration regression               |
| ---------------------- | -------------------------------------------- |
| Requirements analysis  | Missing constraints or invented requirements |
| Technical design       | Unnecessary abstractions                     |
| Implementation         | Changes outside approved scope               |
| Verification           | Incomplete negative tests                    |
| Documentation          | Inconsistent canonical artifacts             |
| Context harness        | Unnecessary artifact or Skill loading        |
| Engineering handoff    | Invalid artifact contracts                   |

The solution is not to rewrite every Skill whenever a new model appears.

Start by identifying actual regressions through representative engineering tasks.

### **Recommended Skill migration workflow**

\#chatgpt-mermaid-\_r_983\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_983\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_983\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_983\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_983\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_983\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_983\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_983\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_983\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_983\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_983\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_983\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_983\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_983\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_983\_ p{margin:0;}#chatgpt-mermaid-\_r_983\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_983\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_983\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_983\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_983\_ .label text,#chatgpt-mermaid-\_r_983\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_983\_ .node rect,#chatgpt-mermaid-\_r_983\_ .node circle,#chatgpt-mermaid-\_r_983\_ .node ellipse,#chatgpt-mermaid-\_r_983\_ .node polygon,#chatgpt-mermaid-\_r_983\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_983\_ .rough-node .label text,#chatgpt-mermaid-\_r_983\_ .node .label text,#chatgpt-mermaid-\_r_983\_ .image-shape .label,#chatgpt-mermaid-\_r_983\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_983\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_983\_ .rough-node .label,#chatgpt-mermaid-\_r_983\_ .node .label,#chatgpt-mermaid-\_r_983\_ .image-shape .label,#chatgpt-mermaid-\_r_983\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_983\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_983\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_983\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_983\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_983\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_983\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_983\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_983\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_983\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_983\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_983\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_983\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_983\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_983\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_983\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_983\_ .icon-shape,#chatgpt-mermaid-\_r_983\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_983\_ .icon-shape p,#chatgpt-mermaid-\_r_983\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_983\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_983\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_983\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_983\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_983\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_983\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_983\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_983\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_983\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_983\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_983\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_983\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_983\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_983\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_983\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_983\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_983\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_983\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_983\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_983\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_983\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_983\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_983\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_983\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_983\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_983\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_983\_ .node rect,#chatgpt-mermaid-\_r_983\_ .node circle,#chatgpt-mermaid-\_r_983\_ .node ellipse,#chatgpt-mermaid-\_r_983\_ .node polygon,#chatgpt-mermaid-\_r_983\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_983\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_983\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_983\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_983\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_983\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authoritative Skill baselineRepresentative engineeringfixturesExecute existing model andSkillExecute candidate modelwith same SkillCompare artifacts andbehaviorConcrete regressiondetected?Preserve SkillimplementationIdentify root causeTargeted Skill or adaptercorrectionBehavioral-equivalenceverificationRequired invariants satisfied?Controlled adoptionNoYesYesNo

### **Engineering verification criteria**

| Invariant                 | Expected behavior                            |
| ------------------------- | -------------------------------------------- |
| Existing Skill contracts  | Preserved unless evidence justifies a change |
| Artifact locations        | Deterministic and consistent                 |
| Structured artifacts      | Satisfy applicable schema                    |
| Requirements traceability | Preserved                                    |
| Source modification scope | Remains authorized                           |
| Verification evidence     | Reports actual results                       |
| Context isolation         | Prevents unnecessary prior-Skill carryover   |
| Token consumption         | Evaluated against the baseline               |
| Public behavior           | Preserved or explicitly migrated             |

This is particularly relevant to the established directive to treat Deep Refactored V4 as the authoritative CoreBase DevFlow source of truth.

A model migration should be justified by concrete behavioral, quality, reliability or efficiency improvements. It should not become an excuse for unnecessary repository restructuring.

No Universal Agent Harness or CoreBase DevFlow repository files were inspected or modified in this lesson.

## **59. Architecture Decision Record**

### **ADR-CCDV-D2-006 — Evaluation-driven model migration and progressive delivery**

| Field                  | Decision                                                                                                       |
| ---------------------- | -------------------------------------------------------------------------------------------------------------- |
| Status                 | Proposed instructional decision                                                                                |
| Context                | AI applications may change behavior when models, prompts or deployment platforms change                        |
| Decision               | Version complete configurations, independently verify candidates and progressively control production exposure |
| Model migration        | Use explicit approved model identities and applicable migration guides                                         |
| Prompt migration       | Isolate model and instruction effects where feasible                                                           |
| Platform parity        | Require all mandatory capabilities and governance requirements                                                 |
| Provider abstraction   | Normalize common behavior while exposing explicit capability differences                                       |
| Evaluation             | Compare baseline and candidate using representative paired cases and critical slices                           |
| Release gates          | Prevent aggregate improvements from compensating for security-critical regressions                             |
| Deployment             | Use safe shadow execution, stable canary cohorts and evidence-driven expansion                                 |
| Recovery               | Maintain verified rollback or alternate recovery paths                                                         |
| Durable execution      | Preserve pinned configuration and reconcile committed effects                                                  |
| Alternatives           | Direct replacement, moving aliases, full simultaneous deployment                                               |
| Evidence               | Twelve local synthetic gate and routing checks passed                                                          |
| Remaining verification | Live model behavior, platform interoperability, security, statistical confidence and production deployment     |

This is an instructional architecture decision, not an approved production change.

# **Part XIII — CCDV-P Examination Preparation**

## **60. Common engineering anti-patterns**

| Anti-pattern                                                    | Better architecture                              |
| --------------------------------------------------------------- | ------------------------------------------------ |
| Automatically replace the model with the newest release         | Evaluate task-specific behavior                  |
| Depend indefinitely on a deprecated model                       | Plan migration before retirement                 |
| Treat an API-compatible model as behaviorally equivalent        | Run representative regression evaluations        |
| Change model, prompt and tools simultaneously without controls  | Isolate changes where feasible                   |
| Preserve aggressive prompting designed for older models         | Reevaluate instruction behavior                  |
| Version only the model identifier                               | Version the complete effective configuration     |
| Assume all Claude deployment platforms offer identical features | Build a capability matrix                        |
| Silently remove unsupported structured-output functionality     | Reject or verify an approved substitute          |
| Hide meaningful provider differences behind generic interfaces  | Use explicit capability contracts                |
| Compare only aggregate accuracy                                 | Analyze critical slices and paired regressions   |
| Change the evaluator along with the candidate                   | Preserve or separately calibrate the evaluator   |
| Interpret zero observed failures as proof of zero risk          | Apply statistical reasoning and runtime controls |
| Permit cost improvements to compensate for security failures    | Use mandatory release gates                      |
| Execute live financial writes during shadow testing             | Replay or simulate external effects              |
| Route every model turn independently during canary              | Assign and pin the complete run configuration    |
| Promote immediately after a small number of successful requests | Require appropriate observation evidence         |
| Ignore additional shadow capacity consumption                   | Apply isolated quotas and backpressure           |
| Roll back only the model identifier                             | Restore a compatible effective configuration     |
| Assume retired models remain available for rollback             | Verify alternate recovery paths                  |
| Resume durable runs under arbitrary new configurations          | Preserve pinned semantics or migrate explicitly  |

## **61. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                                            | Correct engineering reasoning                                   |
| ------------------------------------------------------------------------ | --------------------------------------------------------------- |
| Existing Claude model is scheduled for retirement                        | Inventory consumers and evaluate replacement before retirement  |
| New model interprets prompts differently                                 | Use model-specific migration guidance and regression testing    |
| Candidate invokes too many tools                                         | Review older model-compensating instructions and runtime limits |
| Model and prompt both changed                                            | Use controlled comparisons to isolate effects                   |
| Target platform supports basic inference but lacks a required feature    | Verify feature parity or approved substitution                  |
| Same model family uses different cloud model IDs                         | Apply platform-specific identifier resolution                   |
| Target platform changes identity mechanism                               | Adapt credential acquisition and authentication                 |
| Candidate output satisfies JSON Schema but is incorrect                  | Apply semantic and business evaluation                          |
| Overall model accuracy improves but restricted-task performance declines | Evaluate independent critical slices                            |
| Candidate and LLM judge are upgraded together                            | Separate candidate and evaluator changes                        |
| Zero security failures observed in a small sample                        | Do not infer absolute safety                                    |
| Candidate must be evaluated on real inputs without serving responses     | Use approved shadow deployment                                  |
| Shadow agent can invoke external write tools                             | Isolate or simulate side effects                                |
| Candidate receives a small portion of actual production users            | Recognize canary deployment                                     |
| Canary traffic increases from 5% to 25%                                  | Use stable assignment and evidence-driven promotion             |
| Agent execution must not change model halfway through                    | Pin effective configuration per run                             |
| Candidate meets quality target but violates data policy                  | Block release                                                   |
| Candidate increases cost but delivers more valid outcomes                | Compare cost per accepted outcome                               |
| Shadow requests cause production rate-limit pressure                     | Apply capacity isolation and backpressure                       |
| Candidate latency increases unexpectedly                                 | Analyze model, adapter, cache and tool telemetry                |
| Production regression occurs after deployment                            | Halt expansion and apply verified recovery                      |
| Baseline model has been retired                                          | Use an approved alternative rather than impossible rollback     |
| Local release-controller tests pass                                      | Continue with real inference and deployment verification        |

## **62. High-value distinctions**

| Do not confuse                                 | Correct distinction                                             |
| ---------------------------------------------- | --------------------------------------------------------------- |
| Model upgrade and application improvement      | New dependency versus verified business benefit                 |
| Model alias and pinned identifier              | Moving reference versus explicit version selection              |
| Deprecation and retirement                     | Migration warning versus service unavailability                 |
| Model migration and prompt migration           | Reasoning-engine change versus instruction change               |
| API parity and feature parity                  | Compatible interface versus required functionality              |
| Feature parity and behavioral parity           | Available capability versus acceptable task behavior            |
| Provider abstraction and feature equivalence   | Normalized interface versus identical implementation            |
| Schema validity and semantic correctness       | Valid structure versus correct business meaning                 |
| Baseline and candidate                         | Existing approved configuration versus proposed replacement     |
| Offline evaluation and production evaluation   | Controlled fixtures versus actual operating conditions          |
| Aggregate quality and critical-slice quality   | Combined metric versus specific risk category                   |
| Hard gate and optimization objective           | Mandatory acceptance versus preference                          |
| Shadow deployment and canary                   | Hidden candidate evaluation versus live limited exposure        |
| Canary and progressive delivery                | Initial limited rollout versus controlled expansion             |
| A/B testing and canary deployment              | Comparative experimentation versus release-risk containment     |
| Rollback and forward correction                | Restore previous configuration versus introduce remediation     |
| Configuration pinning and frozen authorization | Stable execution semantics versus current security policy       |
| Model retirement and durable-state deletion    | Provider availability versus application-owned business history |
| Cost per attempt and cost per accepted outcome | Raw execution expense versus useful business delivery           |

### **Particularly important: A/B testing versus canary deployment**

Although both mechanisms can divide traffic between configurations, their primary objectives differ.

An A/B experiment seeks to estimate differences in outcomes under an appropriately controlled experimental design.

A canary deployment primarily limits production exposure while identifying operational or quality regressions.

A canary may collect comparative evidence, but a small unrepresentative cohort is not automatically a statistically valid A/B experiment.

## **63. Official technical references**

| Reference                                                                                                                                                          | Learning purpose                                  |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------- |
| [Claude model deprecations](https://platform.claude.com/docs/en/about-claude/model-deprecations?utm_source=chatgpt.com)                                            | Model lifecycle and retirement planning           |
| [Claude model migration guides](https://platform.claude.com/docs/en/about-claude/models/migration-guide?utm_source=chatgpt.com)                                    | Model-specific migration requirements             |
| [Claude prompting best practices](https://platform.claude.com/docs/en/build-with-claude/prompt-engineering/claude-prompting-best-practices?utm_source=chatgpt.com) | Prompt adaptation across model generations        |
| [Claude API overview](https://platform.claude.com/docs/en/api/overview?utm_source=chatgpt.com)                                                                     | Deployment-platform distinctions                  |
| [Claude features overview](https://platform.claude.com/docs/en/build-with-claude/overview?utm_source=chatgpt.com)                                                  | Platform feature availability                     |
| [Claude in Amazon Bedrock](https://platform.claude.com/docs/en/build-with-claude/claude-in-amazon-bedrock?utm_source=chatgpt.com)                                  | Current Messages API integration on Bedrock       |
| [Claude on Amazon Bedrock — legacy integration](https://platform.claude.com/docs/en/build-with-claude/claude-on-amazon-bedrock-legacy?utm_source=chatgpt.com)      | Existing InvokeModel and Converse integrations    |
| [Claude Platform on AWS](https://platform.claude.com/docs/en/build-with-claude/claude-platform-on-aws?utm_source=chatgpt.com)                                      | Anthropic-operated AWS deployment                 |
| [Claude Models on Google Cloud](https://platform.claude.com/docs/en/build-with-claude/claude-models-on-google-cloud/overview?utm_source=chatgpt.com)               | Google-managed and Anthropic-managed integrations |
| [Claude in Microsoft Foundry](https://platform.claude.com/docs/en/build-with-claude/claude-in-microsoft-foundry?utm_source=chatgpt.com)                            | Microsoft deployment considerations               |
| [Define success criteria and build evaluations](https://platform.claude.com/docs/en/test-and-evaluate/develop-tests?utm_source=chatgpt.com)                        | Evaluation methodology                            |

The model lifecycle, migration guidance and deployment-platform distinctions were checked against available official documentation as of November 28, 2026.

Exact feature availability must still be verified for the selected model, platform, region, API version and account.

The banking case studies, evaluation results, financial projections, rollout percentages and release thresholds are hypothetical teaching examples. Twelve local Python checks were actually executed, but no live model comparison, cloud deployment or production rollout was performed.

## **64. Lesson summary**

**Model lifecycle**

Inventory model dependencies and migrate before retirement.

**Prompt migration**

Reevaluate instructions and isolate their effects from model changes.

**Configuration versioning**

Preserve complete, reproducible effective execution configurations.

**Platform parity**

Verify required features, operational behavior and governance.

**Provider adapters**

Translate platform-specific mechanisms without hiding meaningful differences.

**Differential evaluation**

Compare baseline and candidate using equivalent cases and independent evaluators.

**Release gates**

Prevent promotion when mandatory quality, security or compatibility requirements fail.

**Shadow deployment**

Observe candidate behavior without publishing its results or causing unauthorized effects.

**Canary deployment**

Limit real production exposure through stable cohorts.

**Progressive delivery**

Expand candidate traffic according to verified operational evidence.

**Rollback**

Restore an approved compatible configuration or use a validated alternate recovery path.

**Durable execution migration**

Preserve pinned semantics and reconcile existing external effects.

### **Final professional developer decision rule**

**Inventory dependencies → Establish baseline → Resolve candidate capabilities → Isolate model and prompt changes → Verify platform parity → Execute differential evaluations → Enforce mandatory release gates → Conduct safe shadow testing → Deploy controlled canary → Monitor critical outcomes → Progressively expand → Preserve rollback and durable recovery.**

The most important principles to retain:

**Newer model ≠ better application.**

**API compatibility ≠ behavioral equivalence.**

**Platform availability ≠ enterprise eligibility.**

**Higher aggregate accuracy ≠ acceptable critical-workload behavior.**

**Shadow deployment ≠ side-effect isolation.**

**Canary deployment ≠ unconditional promotion.**

**Configuration pinning ≠ permanent model availability.**

**Rollback ≠ simply changing the model identifier.**

A professional AI developer treats every model, prompt and platform migration as an independently verified production release.

# **CCDV-P learning progress**

**Overall curriculum**

# **16/54 · 29.6%**

**Phase 0 — Developer Foundations**

4/4 completed

**Domain 1 — Advanced Agent Architecture**

6/6 completed

**Domain 2 — Production Integration**

6/7 · 85.7%

2.1 — Production Tool Integration and Contract Design

2.2 — Timeouts, Retries, Circuit Breakers and Recovery

2.3 — Rate Limits, Token Throughput, Queues and Backpressure

2.4 — Batch Pipelines, Tenant Quotas and Capacity Planning

2.5 — Remote MCP, Authentication and Tool Contract Versioning

2.6 — Model/Prompt Migration, Platform Parity and Progressive Delivery

2.7 — Production RAG, Agentic Search and Grounding Diagnostics

Progress represents completed instructional walkthroughs, not independently demonstrated certification proficiency.

**Lesson 2.6 complete.**

## **Next: Lesson 2.7 — Production RAG, Agentic Search and Grounding Diagnostics**

The final lesson of Domain 2 will cover:

- Production retrieval-augmented generation architecture.
- Semantic, keyword and hybrid retrieval.
- Chunking, embeddings and indexing.
- Query rewriting and decomposition.
- Agentic search and iterative retrieval.
- Metadata filtering and permission-aware retrieval.
- Reranking and evidence selection.
- Context assembly and token-budget management.
- Citation validation and grounded generation.
- Retrieval failures versus generation failures.
- Recall\@K, Precision\@K, MRR and NDCG.
- Groundedness, faithfulness and answer relevance.
- Retrieval diagnostics and fault isolation.
- Enterprise banking knowledge-assistant architecture.
- Practical Python retrieval and grounding verification.
