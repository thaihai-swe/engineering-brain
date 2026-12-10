---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Finding Success with Generative AI

## Objectives

- Explain why a **data-centric platform** matters for generative AI success and why customized solutions outperform off-the-shelf models alone.
- Apply generative AI to data with **AI Functions** directly from SQL or a notebook.
- Describe how **compound AI applications** combine retrieval, tools, and governance, and how the Databricks Data Intelligence Platform supports them.
- Outline a practical roadmap for adopting AI across an organization.
- Describe how governance, cost controls, and evaluation keep a deployed solution affordable and trustworthy.
- Identify the security risks specific to LLM applications and the Databricks controls that address them.

## 1. Why Success Runs on Your Data

Success with generative AI is a **data problem, not a model problem**. This section establishes why your governed data is the durable advantage, why generic off-the-shelf models hit a ceiling, and why the winning architecture keeps the model where your data already lives.

## The Model Is a Commodity, Your Data Is the Advantage

Frontier models keep getting better and cheaper, and every competitor can call the same one. What they cannot call is your data: your customers, contracts, catalog, and policies. That is why success with generative AI is a data-centric problem, not a model-selection problem.

![The model is a commodity, while governed data is the advantage](assets/02-finding-success-with-generative-ai/image.png)

## Data-Native Architecture: Bring the Model to Your Data

The winning pattern is **data-native**: run the model and agent inside the platform where your governed data lives, rather than exporting data to a separate AI stack. Exporting data adds data-transfer (egress) cost, latency, fragmented governance, and observability gaps. Governance is enforced before the query runs, not filtered afterward.

![Data-native architecture brings the model to governed data](assets/02-finding-success-with-generative-ai/image-1.png)


## 2. The Databricks Platform for Generative AI

This section shows what running AI on your governed data looks like in practice: starting with the simplest thing you can do (a single SQL call), building to the compound applications that production requires, and mapping the full platform that supports them.

## The Lowest-Code Entry Point: AI Functions

Not every generative AI task needs an application or an agent. **AI Functions** let you apply a model to your data with a single SQL call or notebook line, with no endpoint wiring and no app to deploy. They are the fastest way to put your governed data to work with a model.

![AI Functions apply a model to data from SQL or a notebook](assets/02-finding-success-with-generative-ai/image-2.png)


## Real Applications Are Compound, Not a Single Call

AI Functions show what one model call can do. Real applications go further: they are **compound AI systems** that coordinate a model with retrieval, tools, classical ML, and guardrails, all grounded in your data and evaluated in production. The model is the engine; your data and the surrounding system are the rest of the car. The most capable version of this pattern is an agent that reasons, acts, and loops, but the architectural principle applies to any production GenAI application.


![Compound AI application components](assets/02-finding-success-with-generative-ai/image-3.png)

## One Platform Across the GenAI Workflow

Databricks AI is the set of AI capabilities built into the Data Intelligence Platform, governed by the same Unity Catalog as the rest of your data. It spans five workflow stages: access a model, build, prepare and serve data, deploy, and govern and monitor.

![Databricks GenAI workflow stages](assets/02-finding-success-with-generative-ai/image-4.png)

## From Model to Governed Application

The components map to the five workflow stages: Foundation Model APIs to access models, Agent Bricks and the Agent Framework to build, AI Search and Model Serving to retrieve and serve, and Unity Catalog, Unity Gateway, and MLflow to govern and monitor.

### Stage 1 of 5: Access

**Foundation Model APIs**

Access hosted models (Llama 4, Claude, Gemini 3, and more) pay-per-token or with provisioned throughput, without managing infrastructure.
> **Start here:** Pick a model and make your first API call.

### Stage 2 of 5: Build

**AI Playground**

Interactively prompt, compare, and iterate on models before writing code.
**Agent Bricks**

No-code agent builders including Knowledge Assistant and Supervisor Agent.
**Agent Framework**

Code-first SDK for building custom agents with tools, memory, and multi-step logic.
> Build quickly with pre-built patterns, or code a custom agent from scratch.

### Stage 3 of 5: Serve Data

**AI Search (formerly Vector Search)**

Managed vector index for retrieval-augmented generation and semantic search.
**Model Serving**

Deploy and scale any model (custom or foundation) as a REST endpoint, governed and routed through Unity Gateway.
**Model Training**

Fine-tune open-weight models on your own data to improve domain accuracy.
**Structured outputs and tool calling**

Serving returns schema-valid JSON (response_format) and calls your tools (tools), so model output plugs straight into software.
> Ground your AI in your data; deploy it where it runs.

### Stage 4 of 5: Deploy

**Agent Serving**

Publish your agent as a production REST endpoint with autoscaling, so any application or integration can call it.
**Databricks Apps**

Host a custom web UI (chat, dashboard, form) inside Databricks with built-in authentication and Unity Catalog access.
**Genie**

Pre-built conversational analytics interface for business users. No custom app needed; users ask questions of their data in natural language.
> Multiple paths to users: a governed endpoint, a custom app, or a ready-made interface.

### Stage 5 of 5: Govern

**Unity Catalog**

Central permissions, lineage, and access control for all data and AI assets.
**Unity Gateway**

Policy enforcement at the model endpoint: guardrails, rate limits, spend budgets, and prompt caching. You pay per token; Unity Gateway controls who spends how much, and caching cuts repeated-context cost significantly.
**MLflow 3**

End-to-end tracing and evaluation so you can see exactly what your application did and why.
> Govern the full lifecycle: who accessed what, what it cost, and how it performed.

## 3. Preparing Your Organization for AI

## The Shifts That Adoption Requires

Adopting AI is primarily an operating-model and behavior change, not a purchase. It calls for acting with urgency, building AI literacy, setting a clear strategy, funding a culture of experimentation, and investing in reskilling. The hardest part is trust and change, not tooling.

![Organizational shifts required for AI adoption](assets/02-finding-success-with-generative-ai/image-5.png)


## 4. A Roadmap for AI Adoption

### A Foundation-First Adoption Roadmap

The pattern that works is **foundation-first, not pilot-first**. Tie initiatives to named business outcomes, pick the highest-value use cases, get your governed data foundation ready, build and deploy on a governed platform, set the operating model, and invest in roles and upskilling.

![Foundation-first roadmap for AI adoption](assets/02-finding-success-with-generative-ai/image-6.png)

## 5. Security Considerations

You saw guardrails listed as one component of a compound AI system earlier. This section explains the threats those guardrails defend against: the security risks specific to language models, framed by the industry-standard **OWASP Top 10 for LLM Applications**, and the concrete controls that address them. OWASP (the Open Worldwide Application Security Project) is a nonprofit that publishes widely adopted security standards; its Top 10 for LLM Applications is the community-standard list of the most critical risks in language-model systems.

## Data Leakage, Prompt Injection, and Misuse

The OWASP Top 10 for LLM Applications names the security risks specific to language models. **Data leakage (LLM02)**, **prompt injection (LLM01, direct and indirect)**, and **excessive agency (LLM06)** lead the list. Data and model poisoning (LLM04) attacks the training data itself, the supply-side twin of the bias problem covered later. The 2025 revision added two more risks that surface once you build on retrieval: vector and embedding weaknesses (LLM08) and system prompt leakage (LLM07).


![LLM security risks](assets/02-finding-success-with-generative-ai/image-7.png)

![Prompt injection and data leakage risks](assets/02-finding-success-with-generative-ai/image-8.png)

![LLM application security risks](assets/02-finding-success-with-generative-ai/image-9.png)

![Security controls for LLM applications](assets/02-finding-success-with-generative-ai/image-10.png)

## Managing Security Risk on Databricks

**Security is defense in depth, not a single lock.** The same governed platform you have seen throughout this lecture supplies the layers: Unity Catalog for access control and lineage, the Unity Gateway guardrails introduced earlier now doing double duty as a runtime safety filter and PII detector, inference tables for audit, and the Databricks AI Security Framework (DASF) for a structured way to catalog risks and controls.

![Databricks security controls](assets/02-finding-success-with-generative-ai/image-11.png)

![Governance and security layers](assets/02-finding-success-with-generative-ai/image-12.png)

![AI security framework](assets/02-finding-success-with-generative-ai/image-13.png)

![Security risk and control mapping](assets/02-finding-success-with-generative-ai/image-14.png)


## Governing AI Traffic with Unity Gateway

The controls in F2 answer who can reach an asset. But once requests are flowing to models and tools, you also need to govern the traffic itself: where it routes, what it costs, what content is allowed, and what gets logged. That runtime control plane is Unity Gateway. Where Unity Catalog governs AI assets as securable objects, Unity Gateway governs the live requests to them. Click each control to see what it does.

![Unity Gateway runtime controls](assets/02-finding-success-with-generative-ai/image-15.png)

![Unity Gateway traffic governance](assets/02-finding-success-with-generative-ai/image-16.png)

![Unity Gateway routing and cost controls](assets/02-finding-success-with-generative-ai/image-17.png)

![Unity Gateway content and logging controls](assets/02-finding-success-with-generative-ai/image-18.png)

## Knowing It Works: Evaluation and Monitoring

Governance and security decide what an application is allowed to do. This last section answers the question that outlives every launch: once it is live, how do you know its answers are any good? This is where the govern-and-monitor loop closes, with evaluation.

**Evaluation and LLM-as-Judge**
MLflow is the govern-and-monitor layer, and here it gets concrete. Reading every response by hand does not scale, so the standard practice is LLM-as-judge: a model scores another model's output against a defined quality dimension, run through mlflow.genai.evaluate().

![MLflow evaluation workflow](assets/02-finding-success-with-generative-ai/image-19.png)

Lflow Tracing — What happened inside the agent?
When tracing is enabled and the relevant operations are instrumented, MLflow can record:
- User input and generated output.
- Model calls and responses.
- Retrieval operations and returned context.
- Tool calls and execution details.
- Latency and other execution metadata.
- 
## 6. Conclusion

Finding success with generative AI is less about picking the perfect model and more about everything around it. This lecture made the case that your governed data is the durable advantage and that customized, data-native solutions beat generic services, walked the Databricks platform from a single SQL call through compound production applications, laid out a foundation-first roadmap for adopting AI across an organization, and closed on the evaluation practices that keep a deployed solution trustworthy.

### Key Takeaways

- **Your data is the moat, not the model:** Frontier models commoditize and every competitor can call the same one; grounding a model in your governed proprietary data is what produces differentiated, defensible results.
- **One governed platform across the workflow:** Databricks AI spans access, build, serve, deploy, and govern on the Data Intelligence Platform, so governance and data context are shared rather than stitched across tools.
- **Customized and data-native beats off-the-shelf:** Keep the model and application where your data lives to cut data-transfer (egress) cost, latency, and governance gaps, and enforce policy before the query runs, not by filtering the response after.
- **Adoption is an operating-model change:** The hardest part is strategy, culture, and trust, not tooling; joint business-and-technology sponsorship keeps AI tied to real outcomes.
- **Go foundation-first, not pilot-first:** A governed data foundation is what makes every use case worth building; Rivian and Mondelez scaled because the foundation came first.
- **Measure cost and quality, do not assume them:** Unity Gateway enforces budgets and rate limits while prompt caching keeps repeated-context costs low, and evaluation with `mlflow.genai.evaluate()` LLM-as-judge scorers proves quality continuously rather than by spot check.
- **Secure it with defense in depth:** The LLM-specific risks (data leakage, prompt injection, misuse) are real, and the same governed platform addresses them through Unity Catalog for assets and Unity Gateway for traffic, routing, budgets, guardrails, and inference-table audit, backed by the Databricks AI Security Framework.
- You now have the full picture: what generative AI is, how large language models work, and how to find success with it on your governed data, including the security risks to manage along the way. The natural next step is to put it into practice on the Databricks Data Intelligence Platform.

# Exam Tip

Unity Catalog = Access and Governance

AI Gateway = Runtime Guardrails

Inference Tables = Logging and Audit

DASF = Security Risks and Controls




Direct prompt injection: Malicious instructions are included directly in a user's prompt.



Indirect prompt injection: Malicious instructions arrive through external content, such as retrieved documents, websites, or tool outputs.


How do Unity Catalog and Unity Gateway divide responsibilities for governing AI assets versus managing live AI requests? => Unity Catalog governs AI assets as securable objects (who can use them); Unity Gateway governs the traffic to them, including routing, rate limits, budgets, and guardrails.

Unity Catalog controls who is authorized to access governed assets, including registered models and other supported AI resources. WHO can access AI assets

AI Gateway provides operational controls over requests to model-serving endpoints, including monitoring, traffic management, and supported guardrails. HOW requests to AI models are managed and protected

