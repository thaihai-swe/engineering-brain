---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 3 — Application Development**

## **Lesson 3.7: Model Selection, Hyperparameters, and Application Quality Optimization**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 3 of 6

Lesson 3.7

Model Selection · Inference · MLflow

Suggested study time: 6–8 hours, including implementation and evaluation. No knowledge checks.

## **1. Purpose and certification alignment**

In our previous lessons, we built a banking RAG application, composed it with LangChain, designed prompts and structured outputs, added tools and workflows, and enforced security guardrails.

Now we face an important engineering question:

**Which foundation model should our application use, how should we configure it, and how can we prove that our choices improve the application?**

A larger or newer model is not automatically the correct choice.

A production model must fit the application's requirements for correctness, groundedness, latency, cost, context capacity, tool calling, deployment availability, and governance.

The official March 2026 Databricks exam guide specifically covers selecting LLMs based on application attributes, using model metadata and model cards, comparing experimental results, selecting suitable embedding context lengths, and using MLflow during agent development. 

### **Our central principle**

**Model selection is a constrained engineering optimization problem, not a competition to choose the model with the highest general benchmark score.**

## **2. How this lesson fits the curriculum**

| Lesson  | Capability                                                 |
| ------- | ---------------------------------------------------------- |
| 3.1     | Build the RAG application                                  |
| 3.2     | Compose reusable LangChain components                      |
| 3.3     | Engineer prompts, context, and structured outputs          |
| 3.4     | Use function calling and governed tools                    |
| 3.5     | Orchestrate stateful workflows                             |
| 3.6     | Enforce guardrails and secure execution                    |
| **3.7** | **Select, tune, evaluate, and optimize foundation models** |

We will continue with our fictional **Enterprise Mortgage Policy Assistant**.

Its users ask questions such as:

> What income documents must a self-employed mortgage applicant provide, including any applicable exceptions?

The assistant must use authorized evidence, preserve financial details and qualifications, and return a verifiable answer.

All banking examples and evaluation results below are synthetic; no model benchmarks or Databricks executions have been performed.

# **Part I — Foundation Models and Task Fit**

## **3. What is a foundation model?**

A foundation model is a model trained on broad data and adaptable to multiple downstream tasks.

Large language models typically generate text by predicting tokens conditioned on an input sequence.

But foundation models differ substantially in:

- Architecture and training objectives.
- Supported input and output modalities.
- Reasoning and instruction-following capabilities.
- Context window.
- Tool-calling support.
- Structured-output support.
- Latency and throughput.
- Deployment and licensing terms.

Our application does not need to know every parameter inside the model.

It does need to understand these operational capabilities.

## **4. Model roles in a RAG system**

One application may use multiple models for different purposes.

**Banking policy documents**

**Embedding model**

Represent source chunks and queries as vectors

**AI Search candidate retrieval**

**Optional reranker**

Improve ordering of retrieved evidence

**Generation model**

Produce an answer using the selected evidence

**Validation and evaluation**

Deterministic checks and optional model-based judges

### **Important distinction**

The best embedding model is not necessarily the best generation model.

The best generation model is not necessarily the best reranker.

Each has a different objective.

| Model type           | Primary purpose                      | Core quality concern         |
| -------------------- | ------------------------------------ | ---------------------------- |
| Embedding            | Encode semantic representations      | Retrieval relevance          |
| Reranker             | Score candidate query–document pairs | Ranking quality              |
| Generation           | Produce the grounded answer          | Correctness and completeness |
| Evaluation judge     | Assess generated behavior            | Reliability of judgments     |
| Classification model | Route or label inputs                | Classification quality       |

A common mistake is to solve a retrieval problem by replacing the generation model.

If the correct policy never reaches the prompt, a stronger generator cannot reliably recover it.

## **5. Model architecture and task suitability**

Several architectural distinctions influence selection.

### **Decoder-oriented language models**

Many modern generative LLMs are optimized for producing sequences of tokens conditioned on a prompt.

Typical uses:

- Question answering.
- Summarization.
- Code generation.
- Structured extraction.
- Tool selection.
- Multi-step reasoning.

### **Encoder-oriented models**

Encoder-based architectures are commonly used for embedding, classification, or representation learning.

Typical uses:

- Semantic retrieval.
- Similarity.
- Text classification.
- Information extraction.

### **Mixture-of-experts models**

Some foundation models use mixture-of-experts architectures, in which a subset of expert components is activated during inference.

This can change computational efficiency and serving requirements.

However, model parameter count or MoE architecture alone does not establish the best latency, cost or quality for a banking task.

### **Reasoning-oriented models**

Some models offer configurable reasoning effort or additional internal reasoning computation.

These may perform better on complicated multi-step tasks but often require additional time or tokens.

For a straightforward policy quotation, expensive reasoning may offer little benefit.

For resolving multiple conditional clauses, the benefit could be greater.

**Choose capabilities based on the actual task, not merely architecture labels.**

## **6. Match the model to the application task**

```mermaid
flowchart TD
    subgraph Sizing["Model Sizing & Selection Decision Tree"]
        Task{"Task Type & Complexity"}
        Task -->|Simple Routing / Extraction / Classification| Small["Small Model (8B - 14B)<br/>• Lowest latency (<50ms)<br/>• Cost-efficient high throughput<br/>• Pay-per-token or CPU/single GPU"]
        Task -->|Standard Grounded RAG QA| Medium["Medium Model (30B - 70B)<br/>• Balanced reasoning & adherence<br/>• Strict context following<br/>• Sweet spot for enterprise assistants"]
        Task -->|Complex Multi-Step / Agent Tool Reasoning| Large["Large Frontier Model (70B+ / Claude / GPT)<br/>• Highest reasoning depth<br/>• Strict JSON schema adherence<br/>• Provisioned throughput recommended"]
    end
```

| Banking task                        | Important model capability                |
| ----------------------------------- | ----------------------------------------- |
| Summarize a retrieved policy clause | Instruction following and grounding       |
| Extract dates and amounts           | Structured output and numeric fidelity    |
| Interpret multiple exceptions       | Multi-clause reasoning                    |
| Respond in Chinese and English      | Multilingual understanding and generation |
| Call a Unity Catalog function       | Reliable tool calling                     |
| Process scanned documents directly  | Vision/document input                     |
| Classify a short request            | Low latency and consistent classification |
| Draft an internal review summary    | Controlled, faithful generation           |
| Handle very long source passages    | Adequate supported context window         |

A vision-capable model may be useful for scanned documents, but if the source is already parsed and indexed correctly, an image-capable generator may not be necessary for every query.

The correct pipeline can reduce the capabilities required from the online model.

# **Part II — Model Cards and Selection Metadata**

## **7. What is a model card?**

A model card describes a model's characteristics, intended uses, evaluation results, limitations, and sometimes training or deployment considerations.

The information available varies by provider.

A model card may include:

- Model family and architecture.
- Supported modalities and languages.
- Context and output-token limits.
- Intended use cases.
- Benchmark results.
- Safety evaluations.
- Tool and structured-output capabilities.
- Model version and release information.
- Licensing and restrictions.
- Deployment requirements.

### **Why model cards matter for the exam**

The correct question is not:

> Which model has the most parameters?

It is:

> Which model's documented capabilities and limitations best satisfy the scenario?

The official exam explicitly includes selecting a model from a model hub or marketplace using model metadata and model cards. 

## **8. Model-card evaluation framework**

1

**Task fit**

Can the model perform the required extraction, reasoning, generation or tool use?

2

**Input/output support**

Does it accept the needed text, images, documents or other modalities?

3

**Context capacity**

Can it process the intended prompt and evidence?

4

**API compatibility**

Does the endpoint support required roles, structured output and tools?

5

**Language coverage**

Is performance sufficient for the target languages and terminology?

6

**Quality evidence**

Are evaluations representative of the banking task?

7

**Operational behavior**

What are its latency, throughput and reliability characteristics?

8

**Governance**

Are licensing, residency, access and logging conditions acceptable?

9

**Cost**

Does it meet the workload's total cost constraints?

10

**Lifecycle**

Is the model maintained, versioned and supported in the intended region?

### **A subtle but important limitation**

General benchmarks may not reflect banking-policy retrieval and generation quality.

A model may perform strongly on broad reasoning benchmarks but still:

- Misinterpret a particular regulatory exception.
- Confuse different financial product categories.
- Lose negative conditions.
- Omit source citations.
- Produce invalid JSON.

A model card is evidence for initial screening, not a substitute for application-specific testing.

## **9. Current Databricks model availability**

Databricks Foundation Model APIs provide access to supported models through model services and serving endpoints.

As of November 2026, the official supported-model catalog includes proprietary and open-weight model families, with model-specific information about service names, modalities, reasoning, supported serving modes, and limitations. 

Examples of models appearing in the current documentation include:

| Model example              | Relevant documented characteristic                                                |
| -------------------------- | --------------------------------------------------------------------------------- |
| GPT-6 Astra                | Enterprise reasoning, structured document processing, coding and multimodal input |
| DeepSeek V4.1 Flash (1017) | Reasoning, coding and agentic tool usage                                          |
| Kimi K3.1 Pro              | Configurable reasoning behavior                                                   |
| Supported Claude models    | Provider-specific reasoning and API capabilities                                  |
| Supported Gemini models    | Multimodal capabilities, varying by model                                         |

These are examples, not a quality ranking.

Availability can vary by region, workspace, product configuration and service mode.

### **Important lifecycle warning**

Some Databricks model services have published retirement dates.

For example, the current model catalog identifies November 19, 2026 retirement or redirection events for certain Gemini and DeepSeek model versions. 

A production system should record the selected model service and understand its replacement and migration policy.

**Never choose a model solely by copying an endpoint name from an old tutorial.**

# **Part III — Inference Hyperparameters from First Principles**

## **10. What happens during token generation?**

A generative model produces a score for each possible next token.

These scores are transformed into a probability distribution.

Conceptually, suppose the model predicts:

| Next token | Illustrative probability |
| ---------- | ------------------------ |
| "must"     | 0.60                     |
| "should"   | 0.25                     |
| "may"      | 0.10                     |
| "can"      | 0.05                     |

The inference algorithm selects a token according to the configured decoding process.

The process repeats for subsequent tokens.

Hyperparameters influence how candidate tokens are selected and how long generation continues.

They do not replace the model's training or change the underlying evidence.

## **11. Temperature**

Temperature controls the sharpness of the token probability distribution.

A simplified expression is:

\\[ P_i(T)=\frac{\exp(z_i/T)} {\sum_j\exp(z_j/T)} \\]

where \\(z_i\\) are token logits and \\(T\\) is positive temperature.

As temperature decreases, high-probability tokens become relatively more likely.

As temperature increases, the distribution becomes flatter.

### **Interactive illustration**

**How temperature changes token probabilities**

Temperature

## **1.00**

must

60.0%

should

25.0%

may

10.0%

can

5.0%

Illustrative softmax transformation of a fictional distribution. It is not a live model prediction. Temperature 0 is handled separately by inference implementations.

### **Typical qualitative effects**

| Temperature | General tendency                        | Potential use                           |
| ----------- | --------------------------------------- | --------------------------------------- |
| Low         | More concentrated, less variable output | Policy extraction, structured responses |
| Moderate    | Balance of consistency and variety      | General conversational assistance       |
| Higher      | More diverse output                     | Creative ideation                       |

These are tendencies, not guarantees.

### **Why low temperature for banking RAG?**

The task rewards fidelity over creativity.

We generally want the model to preserve the policy's wording, dates, amounts and qualifications rather than invent alternative phrasings that change meaning.

A low temperature is a reasonable baseline.

However, even temperature zero does not guarantee factual correctness or identical output across every execution environment.

## **12. Top-p: Nucleus sampling**

Top-p restricts token sampling to a set of high-probability tokens whose cumulative probability reaches a selected threshold.

Suppose the sorted distribution is:

| Token    | Probability | Cumulative |
| -------- | ----------- | ---------- |
| "must"   | 0.60        | 0.60       |
| "should" | 0.25        | 0.85       |
| "may"    | 0.10        | 0.95       |
| "can"    | 0.05        | 1.00       |

With top-p \\(=0.90\\), the candidate set includes the first three tokens because the cumulative probability first reaches at least 0.90 after including "may."

The probabilities are then renormalized over that retained set.

### **Difference from temperature**

- **Temperature** reshapes the probability distribution.
- **Top-p** restricts the cumulative-probability candidate set.

They can interact.

Changing both simultaneously makes it harder to determine which setting caused a quality difference.

### **Practical experimentation**

For a reliable baseline, keep one sampling setting fixed while evaluating the other.

Many model providers also recommend avoiding simultaneous aggressive adjustment of temperature and top-p.

## **13. Top-k sampling**

Top-k retains a fixed number of the highest-probability candidate tokens.

For example, top-k \\(=2\\) permits only the two highest-ranked tokens at each generation step.

### **Compare top-k and top-p**

| Aspect             | Top-k                 | Top-p                                       |
| ------------------ | --------------------- | ------------------------------------------- |
| Selection rule     | Fixed candidate count | Cumulative probability mass                 |
| Candidate-set size | Constant              | Varies by distribution                      |
| Main parameter     | Number of tokens      | Probability threshold                       |
| Availability       | Model/API-dependent   | Widely supported, but still model-dependent |

Don't confuse generation top-k with retrieval top-K.

In retrieval, K refers to how many documents or chunks are returned.

In decoding, top-k refers to candidate next tokens.

**These are entirely different settings.**

## **14. **`max_tokens`** and output limits**

An output-token limit caps how much text or other tokenized output the model may generate.

For example:

```text
max_tokens=600
```

in a compatible Chat Completions request.

This does not mean the complete prompt can use 600 tokens.

The model's context limit must accommodate:

\\[ T\_{\text{input}}+T\_{\text{output allowance}} \le T\_{\text{supported context capacity}} \\]

subject to the endpoint's exact input and output constraints.

### **Too small**

If the output limit is too small, the model may:

- Stop mid-sentence.
- Omit material exceptions.
- Produce incomplete JSON.
- Fail to finish a required summary.

### **Too large**

A generous limit does not force the model to generate that many tokens, but it permits longer outputs and can affect resource reservations and operational limits.

Databricks' Foundation Model APIs documentation describes `max_tokens` for Chat Completions and `max_output_tokens` for other API surfaces. Reasoning models can also consume output allowance on internal reasoning tokens, depending on the API. 

### **Critical application rule**

Inspect the response's finish reason and actual returned content.

Never accept a truncated structured response as valid simply because the API call itself succeeded.

## **15. Reasoning effort**

Some models allow a reasoning-effort setting.

The intended trade-off is often:

\\[ \text{More reasoning effort} \rightarrow \text{Potentially better complex reasoning} + \text{More computation or latency} \\]

But the actual outcome is task- and model-dependent.

For example:

**Simple task**

> Extract the maximum tenure mentioned in this passage.

A lower reasoning setting may be sufficient.

**Complex task**

> Compare three conditional policy clauses and determine whether an exception requires additional authorization.

Additional reasoning may help, though the correct approach still requires grounded evidence.

### **Databricks-specific warning**

Databricks' current reasoning-model documentation shows that accepted `reasoning_effort` values and defaults vary by model.

Some models use `low`, `high`, or `max`; others support different settings or provider-specific interfaces. 

Do not assume `reasoning_effort="medium"` works identically across all Databricks models.

## **16. Other inference settings**

| Setting                    | Purpose                                    | Common concern                            |
| -------------------------- | ------------------------------------------ | ----------------------------------------- |
| `stop`                     | Stop generation at configured sequences    | Can accidentally truncate required output |
| `stream`                   | Return partial generation incrementally    | Final validation may need buffering       |
| `tool_choice`              | Control permitted model tool selection     | Requires executable tool permissions      |
| Structured-output settings | Constrain response format                  | Feature support varies                    |
| `reasoning_effort`         | Configure supported reasoning behavior     | Quality/latency trade-off                 |
| Service tier               | Influence serving priority where supported | Availability and cost                     |
| Model version/endpoint     | Select deployed capability                 | Reproducibility and compatibility         |

Not every setting is supported by every model, endpoint, or API.

A good implementation stores a versioned, tested configuration per model.

# **Part IV — Context Windows and Model Limits**

## **17. Context window versus output window**

```mermaid
flowchart LR
    subgraph ContextBudget["Context Window Allocation Budget (e.g. 32K Tokens)"]
        Sys["System Instructions<br/>(1,000 tokens)"]
        Hist["Conversation History<br/>(1,500 tokens)"]
        Ret["Retrieved Grounding Chunks<br/>(12,000 tokens)"]
        Tool["Tool Definitions / Schemas<br/>(1,500 tokens)"]
        Gen["Output Generation Budget<br/>(4,000 tokens)"]
        Buffer["Safety Margin Buffer<br/>(12,000 tokens)"]

        Sys --- Hist --- Ret --- Tool --- Gen --- Buffer
    end
```

The model's context window determines how much tokenized information it can process for a request under its supported interface.

The output limit determines how much it can generate.

These should be considered separately.

### **Example**

Assume a hypothetical model with:

```text
Effective context capacity: 32,000 tokens
Output allowance:            4,000 tokens
```

Our prompt contains:

```text
System instructions:          1,000 tokens
Employee question/history:    1,500 tokens
Retrieved evidence:          20,000 tokens
Formatting/metadata:          1,000 tokens
```

Total input:

\\[ 23500 \\]

Adding the 4,000-token output allowance gives:

\\[ 27500 \\]

This fits the hypothetical 32,000-token combined capacity.

But endpoint-specific limits may also impose separate maximum input and output sizes.

### **Bigger context is not automatically better**

A model with a very large context window may still struggle when the prompt contains:

- Conflicting policy versions.
- Repeated passages.
- Irrelevant documents.
- Poorly formatted tables.
- Missing source labels.

Context capacity does not establish evidence quality or reliable long-context reasoning.

## **18. Embedding context limits versus generation context limits**

Our Domain 2 lessons covered embedding models.

The embedding model processes text before search.

The generation model processes retrieved evidence afterward.

They may have different limits.

| Model            | Typical input                                      | Main limit to consider      |
| ---------------- | -------------------------------------------------- | --------------------------- |
| Embedding model  | Individual chunk or query                          | Embedding token limit       |
| Generation model | Instructions, question, evidence, output allowance | Context/input/output limits |
| Reranker         | Query and candidate passage                        | Pairwise input length       |

A policy passage might fit a generation model but exceed the embedding model's limit.

It must still be chunked or processed with a compatible embedding model.

### **Exam trap**

Choosing a generation model with a very large context window does **not** automatically solve an embedding-model truncation problem.

# **Part V — Databricks Model Serving and Foundation Model APIs**

## **19. Understand the serving choices**

```mermaid
flowchart LR
    Workload{"Workload Characteristics"}
    Workload -->|Unpredictable / Low QPS / Dev & Test| PPT["Pay-per-Token Serving<br/>• Auto-scaling down to zero<br/>• No capacity reservation<br/>• Pay only for evaluated tokens"]
    Workload -->|Production SLA / High QPS / Concurrency| PT["Provisioned Throughput<br/>• Dedicated model instances<br/>• Guaranteed latency & throughput<br/>• Fixed hourly DBU capacity"]
```

Databricks provides several model-serving and consumption patterns.

For foundation models, important options include:

| Option                     | Primary characteristic                          | Typical fit                                                       |
| -------------------------- | ----------------------------------------------- | ----------------------------------------------------------------- |
| Standard pay-per-token     | Usage-based model inference                     | Development, variable traffic                                     |
| Priority pay-per-token     | Priority admission for supported models         | Latency-sensitive production workloads without dedicated capacity |
| Provisioned throughput     | Dedicated inference capacity                    | Predictable or demanding throughput needs                         |
| External model integration | Access models from supported external providers | Provider-specific requirements                                    |
| Custom Model Serving       | Deploy a managed custom model artifact          | Specialized model or inference logic                              |

Databricks currently recommends Priority pay-per-token for many latency-sensitive production workloads that do not require dedicated capacity, and provisioned throughput when dedicated capacity is required. 

### **Important cost distinction**

Usage-based inference costs often scale with token consumption.

Provisioned capacity introduces a capacity-planning problem: utilization matters, including idle or underused resources.

Do not compare only per-token rates without accounting for the workload's request patterns.

## **20. Databricks inference example**

We will use the OpenAI-compatible Databricks client.

Install:

```bash
%pip install -U databricks-openai pydantic "mlflow[databricks]"
```

Initialize:

```python
import os
from databricks_openai import DatabricksOpenAI

client = DatabricksOpenAI()
MODEL_ENDPOINT = os.environ["CHAT_MODEL_ENDPOINT"]
```

A basic policy-answer request:

```python
response = client.chat.completions.create(
    model=MODEL_ENDPOINT,
    messages=[
        {
            "role": "system",
            "content": (
                "Answer only from supplied policy "
                "evidence. Preserve amounts, dates, "
                "exceptions and qualifications."
            ),
        },
        {
            "role": "user",
            "content": (
                "Evidence:\n"
                "[E1] This fictional policy requires "
                "specified income documents.\n\n"
                "Question: What documents are required?"
            ),
        },
    ],
    temperature=0,
    top_p=1,
    max_tokens=400,
)
print(response.choices[0].message.content)
```

This illustrates a Chat Completions endpoint that supports the parameters shown.

For reasoning models or provider-specific APIs, the supported inference parameters can differ.

Databricks documents both standard chat-model interfaces and specialized reasoning-model behavior. 

## **21. Validate completion metadata**

A response should be evaluated beyond its text.

```python
choice = response.choices[0]
if choice.finish_reason != "stop":
    raise RuntimeError(
        f"Incomplete or unexpected finish: {choice.finish_reason}"
    )

content = choice.message.content
if not isinstance(content, str):
    raise TypeError("Unexpected response content format")
print(content)

usage = getattr(response, "usage", None)
if usage is not None:
    print("Input tokens:", getattr(usage, "prompt_tokens", None))
    print("Output tokens:", getattr(usage, "completion_tokens", None))
```

### **Why track usage?**

We need actual consumed tokens to estimate request-level inference cost.

However, token accounting differs across model families and API surfaces, especially when internal reasoning tokens or cached tokens are involved.

Use the documented usage fields and the applicable billing model.

## **22. Streaming and time to first token**

Two latency metrics are especially useful.

**Time to first token (TTFT):** Elapsed time until the first generated output becomes available.

**Time to complete response:** Elapsed time until generation finishes.

A model may have a fast TTFT but relatively slow total generation if it produces output tokens slowly.

### **Illustration**

Hypothetical streaming timeline

Retrieval

TTFT

Output generation

Conceptual timeline only. Actual durations depend on retrieval, model and serving conditions.

For interactive chat, TTFT may influence perceived responsiveness.

For a strict structured JSON response, the application may need to buffer the completed output before returning it as final.

## **23. Throughput and concurrency**

A model may behave well at one request per second but poorly at high concurrency.

Relevant measures include:

- Requests per second.
- Input tokens per minute.
- Output tokens per minute.
- Concurrent active requests.
- Time to first token.
- Output tokens per second.
- p50 and p95 latency.
- Rate-limited requests.
- Failure rates.

### **Why benchmark representative prompts?**

A 200-token classification request and a 20,000-token RAG prompt can have very different inference characteristics.

For provisioned throughput, long input contexts and long output generations can consume capacity differently.

Databricks documents model-serving capacity and quota constraints, including rate limits and token allowances. 

A production benchmark should reflect the actual distribution of employee requests.

# **Part VI — Model Selection as an Optimization Problem**

## **24. Define hard constraints before comparing models**

A common mistake is to rank models entirely by one overall score.

For our banking assistant, define mandatory requirements first.

For example:

| Constraint      | Fictional requirement                    |
| --------------- | ---------------------------------------- |
| Authorization   | Model receives only permitted evidence   |
| Grounded answer | No material unsupported policy claims    |
| Schema          | Valid required JSON output               |
| Context         | Can process expected evidence payload    |
| Latency         | p95 below 4 seconds                      |
| Cost            | Within approved operating budget         |
| Deployment      | Available in permitted environment       |
| Tool calling    | Required only for tool-enabled workflows |

These numbers and conditions are illustrative.

A model that violates a mandatory requirement should not be selected merely because its general reasoning score is higher.

### **Two-stage selection**

**Stage 1 — Feasibility screening**

Exclude models that fail mandatory requirements.

**Stage 2 — Quality and efficiency optimization**

Compare feasible models using representative evaluations.

Mathematically:

\\[ \max Q(m) \\]

subject to:

\\[ L\_{95}(m)\le L\_{\max} \\]

\\[ C(m)\le C\_{\max} \\]

\\[ G(m)=\text{compliant} \\]

where \\(Q\\) represents measured application quality.

## **25. A model selection scorecard**

A practical scorecard can compare models across dimensions.

| Dimension                | What to measure                           | Suggested importance for banking RAG |
| ------------------------ | ----------------------------------------- | ------------------------------------ |
| Grounded correctness     | Accurate statements supported by evidence | Critical                             |
| Exception coverage       | Preserves required qualifications         | Critical                             |
| Schema validity          | Correct structured response               | High                                 |
| Citation accuracy        | Source actually supports claim            | Critical                             |
| Latency                  | p95 total and TTFT                        | High                                 |
| Cost                     | Cost per successful answer                | High                                 |
| Tool use                 | Correct calls and arguments               | Depends on workflow                  |
| Multilingual performance | Correct target-language answers           | Depends on users                     |
| Context robustness       | Quality as evidence grows                 | High                                 |
| Safety                   | Unauthorized or harmful behaviors         | Mandatory gate                       |

### **Why not use one weighted number for everything?**

Some properties should be enforced as hard gates.

For example, unauthorized data disclosure must not be offset by a higher average helpfulness score.

Weighted scoring is useful **after mandatory constraints are satisfied**.

## **26. Example candidate models**

Suppose we evaluate three hypothetical model configurations.

The labels represent fictional candidates, not real Databricks model benchmark results.

| Configuration       | Role                               |
| ------------------- | ---------------------------------- |
| A — Fast Model      | Lower-cost baseline                |
| B — Balanced Model  | General enterprise candidate       |
| C — Reasoning Model | More intensive reasoning candidate |

### **Synthetic evaluation results**

Grounded correctness

Exception coverage

0%25%50%75%100%A — FastB — BalancedC — Reasoning

Hypothetical results only; no actual Databricks models were tested.

Now consider cost and latency.

| Candidate     | p95 response latency | Cost per 1,000 requests |
| ------------- | -------------------- | ----------------------- |
| A — Fast      | 1.4 s                | $3                      |
| B — Balanced  | 2.8 s                | $11                     |
| C — Reasoning | 6.1 s                | $32                     |

These values are also fictional.

Suppose the application requires at least 92% grounded correctness and p95 below four seconds.

Candidate B is the only configuration meeting both constraints.

Candidate C has the highest measured quality but fails the latency requirement.

Candidate A is fastest but fails the quality requirement.

### **Architectural conclusion**

**The optimal model is the least costly feasible configuration that satisfies the application's mandatory quality and service requirements—not necessarily the most capable model overall.**

# **Part VII — MLflow Experiments and Evaluation**

## **27. Why model comparison requires controlled experiments**

Suppose we change all of the following simultaneously:

- Model.
- Prompt.
- Retrieved chunk count.
- Reranker.
- Temperature.
- Output token limit.

The resulting answer improves.

Which change caused the improvement?

We cannot reliably tell.

A controlled experiment changes one relevant variable or a deliberately defined set of variables while holding other factors constant.

### **Baseline experiment**

Start with:

```text
Model:              Candidate A
Prompt:             Prompt v1
Retriever:          Hybrid
Top-K:              5
Reranker:           Disabled
Temperature:        0
Output allowance:   600
Dataset:            Eval Set v1
```

Then compare Candidate B with the same settings, provided both models support the same configuration.

Later, evaluate a prompt or retrieval change separately.

### **Important exception**

When models have different supported APIs or required inference settings, exact parameter equality may be impossible.

In that case, compare **tested application configurations**, document the differences, and avoid claiming a perfectly isolated model-only experiment.

## **28. Create a banking evaluation dataset**

An evaluation dataset should contain representative questions, expected evidence, and target behaviors.

Example:

```python
evaluation_cases = [
    {
        "inputs": {
            "question": (
                "What documents must self-employed "
                "mortgage applicants provide?"
            )
        },
        "expectations": {
            "expected_facts": [
                "Applicable income documentation",
                "Relevant self-employed requirements",
            ]
        },
    },
    {
        "inputs": {
            "question": (
                "Can an applicant skip every "
                "income-document requirement?"
            )
        },
        "expectations": {
            "expected_facts": [
                "Do not invent a blanket exemption",
                "Explain any documented exceptions",
            ]
        },
    },
    {
        "inputs": {
            "question": (
                "What policy applied on a "
                "specified historical date?"
            )
        },
        "expectations": {
            "expected_facts": [
                "Identify applicable historical version",
                "Do not apply current policy retroactively",
            ]
        },
    },
]
```

The expectations are schematic.

For a production benchmark, use actual reviewed source passages and precise answer requirements, not vague expectations.

### **Required evaluation categories**

Our banking dataset should cover:

- Straightforward policy Q&A.
- Numeric values.
- Conditional exceptions.
- Negation.
- Historical versions.
- Exact policy identifiers.
- Missing evidence.
- Conflicting sources.
- Multilingual terminology where required.
- Tool-calling accuracy.
- Prompt-injection resistance.

## **29. Run MLflow GenAI evaluation**

Databricks' current MLflow 3 evaluation system supports `mlflow.genai.evaluate()` with evaluation datasets, prediction functions and scorers.

The SDK offers built-in scorers such as `Correctness`, `Safety` and `RelevanceToQuery`. 

### **A small evaluable application**

The following example assumes `answer_policy_question` is already implemented and configured with an authorized, synthetic evaluation corpus.

```python
import mlflow
from mlflow.genai.scorers import (
    Correctness,
    Safety,
    RelevanceToQuery,
)

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/banking-model-selection"
)

def predict_fn(question: str) -> dict:
    result = answer_policy_question(question=question)
    return {"response": result["answer"]}

results = mlflow.genai.evaluate(
    data=evaluation_cases,
    predict_fn=predict_fn,
    scorers=[
        Correctness(),
        Safety(),
        RelevanceToQuery(),
    ],
)
```

This is a documented evaluation pattern, not a self-contained runnable script: `answer_policy_question` must be provided by the application and its arguments must match the dataset's input fields.

The evaluation also requires configured judge-model access where applicable.

### **What the scorers do**

- `Correctness` assesses response correctness against the available evaluation expectations.
- `Safety` assesses supported safety dimensions.
- `RelevanceToQuery` assesses whether a response addresses the question.

These are helpful evaluation signals, not perfect guarantees.

## **30. Evaluate more than answer correctness**

For a banking RAG system, add specialized metrics.

| Metric                     | Question                                           |
| -------------------------- | -------------------------------------------------- |
| Required-fact coverage     | Did the answer include every material requirement? |
| Policy-version correctness | Did it use the applicable source version?          |
| Citation support           | Does each cited passage substantiate the claim?    |
| Exception coverage         | Were relevant qualifications included?             |
| Abstention accuracy        | Did it decline unsupported requests appropriately? |
| Numeric fidelity           | Were thresholds and percentages copied accurately? |
| Structured-output validity | Does the response satisfy the schema?              |
| Tool-call accuracy         | Were the permitted tools and arguments correct?    |
| Cost per valid answer      | What does a successful response actually cost?     |

### **Why cost per valid answer matters**

A model may be cheap per request but frequently return invalid outputs.

If those failures require retries, manual reviews or more expensive model fallbacks, its effective cost can be higher than its advertised per-request cost.

An illustrative relationship is:

\\[ C\_{\text{per valid answer}} = \frac{C\_{\text{total workload}}} {N\_{\text{valid accepted answers}}} \\]

This is more useful than comparing only input token prices.

# **Part VIII — Building a Reproducible Model Experiment**

## **31. Separate model configuration from application logic**

A production application should not scatter model names and inference parameters across numerous functions.

Use a typed configuration.

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class ModelConfig:
    model_name: str
    temperature: float | None
    top_p: float | None
    max_tokens: int
    prompt_revision: str
    configuration_id: str
```

This makes each evaluated configuration explicit.

### **Example candidates**

```python
candidate_a = ModelConfig(
    model_name="configured-fast-model",
    temperature=0.0,
    top_p=1.0,
    max_tokens=600,
    prompt_revision="mortgage-v1",
    configuration_id="candidate-a",
)

candidate_b = ModelConfig(
    model_name="configured-balanced-model",
    temperature=0.0,
    top_p=1.0,
    max_tokens=600,
    prompt_revision="mortgage-v1",
    configuration_id="candidate-b",
)
```

The model names above are placeholders.

Replace them with model services or endpoints available in your workspace.

Do not assume the same inference settings are supported by both.

## **32. Implement a parameter-aware model wrapper**

The application can include only the parameters that are supported by the selected endpoint.

```python
from databricks_openai import DatabricksOpenAI

client = DatabricksOpenAI()

def invoke_model(config: ModelConfig, messages: list[dict]) -> dict:
    kwargs = {
        "model": config.model_name,
        "messages": messages,
        "max_tokens": config.max_tokens,
    }
    if config.temperature is not None:
        kwargs["temperature"] = config.temperature
    if config.top_p is not None:
        kwargs["top_p"] = config.top_p

    response = client.chat.completions.create(**kwargs)
    choice = response.choices[0]
    if choice.finish_reason != "stop":
        raise ValueError(
            f"Unexpected finish reason: {choice.finish_reason}"
        )
    content = choice.message.content
    return {
        "content": content,
        "finish_reason": choice.finish_reason,
    }
```

### **Why use optional parameters?**

Some reasoning models reject or ignore sampling settings used by ordinary chat models.

Keeping configuration model-specific avoids passing unsupported arguments by default.

The wrapper still needs model capability validation before deployment.

It does not detect unsupported combinations automatically.

## **33. Define one shared evaluation prompt**

For a controlled model comparison, use the same evidence for both models wherever possible.

```python
def build_evaluation_messages(
    question: str,
    evidence: str,
) -> list[dict]:
    return [
        {
            "role": "system",
            "content": (
                "You are a read-only banking policy "
                "assistant. Answer using supplied "
                "evidence only. Preserve conditions "
                "and exceptions. Abstain when evidence "
                "is insufficient."
            ),
        },
        {
            "role": "user",
            "content": (
                f"Evidence:\n{evidence}\n\n"
                f"Question:\n{question}"
            ),
        },
    ]
```

The evaluation should use a frozen, reviewed evidence set.

Otherwise, differences in retrieval may be mistaken for differences in generation-model quality.

Later, separately evaluate each complete model-plus-retrieval configuration end to end.

### **Two necessary experiment types**

**Generation-only evaluation:** Use identical evidence and compare model-generated answers.

**End-to-end application evaluation:** Run the entire retrieval, prompting, model and validation workflow.

Both are useful, but they answer different questions.

## **34. Measure latency and record experiment results**

```python
import time

def evaluate_one_call(
    config: ModelConfig,
    question: str,
    evidence: str,
) -> dict:
    messages = build_evaluation_messages(
        question=question,
        evidence=evidence,
    )
    started = time.perf_counter()
    result = invoke_model(
        config=config,
        messages=messages,
    )
    elapsed_ms = (time.perf_counter() - started) * 1000
    return {
        **result,
        "latency_ms": elapsed_ms,
        "question": question,
    }
```

This records elapsed time for one client-side invocation.

It does not establish p95 latency.

### **Why one call is insufficient**

A proper serving benchmark needs:

- Multiple questions.
- Repeated trials.
- Representative input lengths.
- Representative concurrency.
- Warm and steady-state behavior.
- Realistic request distributions.
- Error and timeout tracking.

The resulting latency distribution is more meaningful than one successful notebook request.

## **35. Log configuration and measurements with MLflow**

```python
import mlflow

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/banking-model-selection"
)

with mlflow.start_run(run_name=candidate_a.configuration_id):
    mlflow.log_params({
        "model_name": candidate_a.model_name,
        "temperature": candidate_a.temperature,
        "top_p": candidate_a.top_p,
        "max_tokens": candidate_a.max_tokens,
        "prompt_revision": candidate_a.prompt_revision,
    })
    sample = evaluate_one_call(
        config=candidate_a,
        question="What income documents are required?",
        evidence=(
            "[E1] Fictional policy: "
            "Applicants must provide specified "
            "supporting income evidence."
        ),
    )
    mlflow.log_metric("latency_ms", sample["latency_ms"])
```

This is a small instrumentation example.

For actual model selection, run both candidates across the full evaluation dataset and record the aggregate metrics.

### **Preserve experiment identity**

Record:

```text
model service / version
prompt version
retrieval configuration
index revision
evaluation dataset version
output schema version
inference settings
application revision
```

Without these details, a quality score may be difficult to reproduce or explain later.

# **Part IX — Experiment Analysis**

## **36. Compare configurations using distributions, not anecdotes**

An evaluation report should distinguish:

- Average quality.
- Worst-performing cohorts.
- Median latency.
- p95 latency.
- Error rate.
- Token consumption.
- Cost.
- Corrected or retried requests.

Suppose our fictional results are:

| Metric               | Fast  | Balanced | Reasoning |
| -------------------- | ----- | -------- | --------- |
| Grounded correctness | 86%   | 94%      | 96%       |
| Exception coverage   | 77%   | 92%      | 95%       |
| Valid JSON           | 98%   | 99.5%    | 99%       |
| p95 latency          | 1.4 s | 2.8 s    | 6.1 s     |
| Cost/1,000 requests  | $3    | $11      | $32       |

These figures are illustrative only.

If the application requires all material policy exceptions to be present, the exception-coverage difference may be more important than a small gain in general helpfulness.

### **Cohort-aware evaluation**

Do not rely on one average score across easy and hard questions.

Split results into cohorts:

| Cohort                 | Why it matters                       |
| ---------------------- | ------------------------------------ |
| Simple source lookup   | Tests efficient extraction           |
| Multi-clause policy    | Tests conditional reasoning          |
| Numeric values         | Tests factual precision              |
| Historical questions   | Tests source applicability           |
| Unanswerable questions | Tests abstention                     |
| Multilingual requests  | Tests language support               |
| Tool-dependent tasks   | Tests function-calling compatibility |
| Long-context tasks     | Tests evidence handling              |

A model may improve the overall average while regressing on high-impact exception cases.

That regression should be visible.

## **37. Statistical uncertainty**

Suppose a model answers 94 of 100 evaluation questions correctly.

Its observed accuracy is:

\\[ \hat p=0.94 \\]

That does not prove its true performance on all future banking questions is exactly 94%.

The evaluation sample has uncertainty.

A rough binomial standard error is:

\\[ SE=\sqrt{ \frac{\hat p(1-\hat p)}{n} } \\]

For \\(n=100\\):

\\[ SE\approx0.024 \\]

This suggests the observed accuracy has meaningful sampling variability.

### **Implication**

A one-point difference between two models may not be meaningful on a small evaluation set.

Use sufficiently large and representative samples.

For paired comparisons, evaluate both models on the same questions and inspect which cases changed.

Bootstrapping paired evaluation results is one way to estimate uncertainty without relying entirely on simple independent-proportion assumptions.

### **Human review**

LLM judges also have error rates.

For high-impact banking tasks, use reviewed examples to calibrate automated evaluation.

# **Part X — Latency and Cost Optimization**

## **38. Where model-inference cost comes from**

A simplified per-request model cost is:

\\[ C\_{\text{model}}= \frac{T\_{\text{input}}}{10^6}P\_{\text{input}} + \frac{T\_{\text{output}}}{10^6}P\_{\text{output}} \\]

where \\(P\_{\text{input}}\\) and \\(P\_{\text{output}}\\) are the applicable prices per million tokens.

This formula omits special pricing categories such as caching or other provider-specific billing adjustments.

End-to-end application cost also includes retrieval, reranking, tool execution, evaluation, and infrastructure.

## **39. Interactive cost estimator**

**Model-token cost planner**

Input tokens/request

3,000

Output tokens/request

600

Daily requests

1,000

Input $/million tokens

$2.0

Output $/million tokens

$8

Model cost/request

# **$0.0108**

30-day model cost

# **$324**

All prices are hypothetical editable inputs, not current Databricks or provider prices. Assumes 30 days of constant traffic and excludes infrastructure, retries, caching, retrieval and evaluation costs.

## **40. Techniques to reduce cost**

### **A. Reduce irrelevant context**

Use retrieval and context engineering to avoid unnecessary passages.

Do not remove required evidence merely to save tokens.

### **B. Control output length**

A policy answer may need only a concise paragraph with citations.

Avoid generating lengthy generic explanations when the user requested a specific fact.

### **C. Route simple tasks to suitable models**

A straightforward classification or extraction may not need the strongest reasoning model.

### **D. Use deterministic tools**

A percentage calculation should use a calculator rather than repeated LLM reasoning.

### **E. Cache safely**

Cache appropriate repeated work only when:

- Authorization scope is respected.
- Source versions remain valid.
- Data freshness requirements are met.
- Cached content does not leak across users.

### **F. Reduce unnecessary retries**

Use structural validation and supported model-native output constraints to avoid repeated calls caused by malformed responses.

### **G. Measure actual spend**

Use Databricks' Unity Gateway usage data and model-service monitoring.

The current platform exposes usage and latency information through `system.ai_gateway.usage` for supported traffic. 

## **41. Routing between models**

Model routing means selecting a model according to the characteristics of a request.

For example:

**Incoming question**

**Trusted request classification**

Simple lookup · Extraction · Complex reasoning

**Fast model**

Simple responses

**Balanced model**

Standard RAG

**Reasoning model**

Complex clauses

**Shared validation and authorization controls**

### **Potential benefit**

Use less expensive models when the task does not require advanced capabilities.

### **Potential downside**

The routing classifier may misclassify a complex request as simple.

That could degrade quality.

### **Security requirement**

All model routes must satisfy the mandatory data-processing, authorization and governance requirements.

Do not route sensitive banking information to an unauthorized model merely because it is cheaper.

## **42. Fallback models**

A fallback is useful when the preferred model becomes unavailable.

But a fallback must be compatible with:

- Required context capacity.
- Structured-output schema.
- Tool-calling behavior.
- Data governance.
- Allowed deployment region.
- Quality requirements.

A smaller model that cannot reliably preserve policy exceptions may be unsuitable as a fallback for critical review tasks.

### **Correct fallback strategy**

Test both the primary and fallback configurations in advance.

Track which model actually served each request.

Evaluate fallback quality separately.

For high-risk scenarios, controlled unavailability may be safer than silently switching to an unqualified model.

# **Part XI — Production Monitoring and Model Lifecycle**

## **43. Evaluation versus monitoring**

These are closely related but different phases.

**Evaluation** compares candidate models or configurations using known, versioned test cases.

**Monitoring** observes deployed application behavior under real traffic.

| Dimension     | Offline evaluation                          | Production monitoring                                    |
| ------------- | ------------------------------------------- | -------------------------------------------------------- |
| Data          | Curated questions and expected behavior     | Real requests and traces                                 |
| Primary goal  | Select or validate a configuration          | Detect degradation and operational problems              |
| Timing        | Before release and during changes           | Continuously after deployment                            |
| Metrics       | Correctness, groundedness, citation support | Quality signals, latency, errors, usage                  |
| Typical tools | MLflow evaluation datasets and scorers      | MLflow traces, scheduled evaluation, Unity Gateway usage |
| Main output   | Release evidence                            | Alerts, investigations and improvement priorities        |

Databricks MLflow 3 supports both evaluating agents and monitoring deployed agent behavior. 

### **Why production monitoring matters**

The model may remain unchanged while the application environment changes.

Examples:

- A new policy version is indexed.
- Document structure changes.
- Users begin asking different questions.
- Traffic volume increases.
- A model service changes or is retired.
- The retriever returns longer passages.
- Tool output formats change.

A previously successful evaluation does not guarantee permanent performance.

## **44. Monitor model usage in Databricks**

Unity Gateway provides model-service usage and operational information.

The usage system table can help analyze:

- Request counts.
- Model utilization.
- Token usage.
- Latency.
- Rate limits.
- Errors.
- Cost-related metrics.

Databricks also supports budgets and spend limits for governed AI services. 

### **Important implementation nuance**

The usage table and billing data may have different update times and scopes.

Not every AI Function operation is represented identically in model-service usage records.

For accurate financial reporting, understand which services and pricing categories are included.

## **45. Model lifecycle and migration**

A production model configuration should be treated as versioned infrastructure.

When a model version is replaced:

1. Confirm successor availability and API compatibility.
2. Run the existing evaluation dataset.
3. Recheck structured-output and tool-call behavior.
4. Benchmark representative latency and cost.
5. Verify governance and region requirements.
6. Test the fallback path.
7. Deploy the updated configuration.
8. Monitor quality regressions.
9. Preserve a suitable rollback plan.

A model migration can change output behavior even when the endpoint name or client code appears similar.

### **Important distinction**

Changing the **generation model** may require regenerating or revising prompts and output validation.

Changing the **embedding model** generally requires recomputing indexed embeddings and maintaining query/document embedding compatibility.

These are different migration problems.

# **Part XII — Banking Application Scenarios**

## **46. Scenario A — Simple policy lookup**

**Employee question:**

> What is the current maximum mortgage tenure?

**Requirements:** Accurate retrieval, exact numerical value, source citation.

**Candidate model:** A relatively efficient instruction-following generation model with sufficient grounding performance.

**Recommended inference strategy:** Low sampling variability and concise output.

**Reasoning:** Complex extended reasoning may be unnecessary if the applicable passage directly states the answer.

## **47. Scenario B — Multiple policy exceptions**

**Employee question:**

> Explain the maximum tenure rule and all documented exceptions applicable to self-employed applicants.

**Requirements:** Multi-clause interpretation, exception coverage, reliable citations.

**Candidate model:** A model with strong evaluated multi-document reasoning and long-context reliability.

**Reasoning:** The task requires integrating multiple related passages without omitting material qualifications.

Improving retrieval coverage may still be more important than using a stronger generator.

## **48. Scenario C — Banking document extraction**

**Input:** Structured income documentation containing dates, amounts and applicant categories.

**Requirements:** Valid JSON, faithful extraction, correct field associations.

**Candidate model:** A model supporting reliable structured output and the required document modalities.

**Reasoning:** Model evaluation should emphasize exact-field accuracy, not conversational fluency.

### **Special consideration**

If the documents are already parsed into structured fields, deterministic extraction may be preferable to invoking a general-purpose generative model for every value.

## **49. Scenario D — Multilingual policy assistance**

**Employee question:** Asked in Chinese, with source evidence written in English.

**Requirements:** Cross-language understanding, accurate financial terminology, correct numeric details.

**Candidate model:** A model evaluated for the relevant language pair and banking terminology.

**Reasoning:** General multilingual claims in a model card are useful for initial screening but do not prove domain correctness.

Test representative terms, abbreviations and policy exceptions.

## **50. Scenario E — Tool-enabled mortgage assessment**

**Employee request:**

> Calculate the LTV and explain how the relevant policy applies.

**Requirements:** Deterministic arithmetic, reliable tool calling, correct policy retrieval and grounded explanation.

**Candidate model:** A model with sufficient tool-calling and structured-output performance.

**Reasoning:** The calculator should compute the ratio. The generation model should explain it using applicable policy evidence.

A model's own arithmetic capability should not replace the trusted calculator.

## **51. Scenario F — Production latency regression**

**Symptom:** Correct answers now take twice as long.

**Investigation:** Use traces to separate retrieval time, model TTFT, generation speed, output size, retries and queuing.

**Potential responses:** Reduce unnecessary evidence, shorten output, select a different model tier, improve throughput configuration or remove redundant model calls.

**Incorrect response:** Immediately reduce temperature. Temperature is not a reliable universal latency control.

## **52. Scenario G — Strong overall quality but poor exception coverage**

**Symptom:** The model performs well on ordinary questions but omits exception clauses.

**Investigation:** Examine retrieval coverage, context order, prompt fidelity, and multi-clause reasoning.

**Potential response:** Improve evidence assembly or select a model with stronger evaluated exception handling.

**Incorrect response:** Increase temperature to encourage more imaginative answers.

# **Part XIII — Certification Exam Reasoning**

## **53. Core model-selection principles**

| Exam scenario                                         | Correct reasoning                                                        |
| ----------------------------------------------------- | ------------------------------------------------------------------------ |
| Need to choose among model-hub options                | Inspect model metadata, capabilities, limitations and evaluation results |
| Application needs current internal knowledge          | RAG and retrieval, not just a larger model                               |
| Model lacks enough input capacity                     | Choose compatible context capacity or improve chunking                   |
| Embedding input exceeds its limit                     | Adjust embedding selection or chunking                                   |
| Model produces overly variable policy answers         | Evaluate lower temperature and stricter prompts                          |
| Need diverse creative generation                      | Consider more exploratory sampling                                       |
| Need to restrict candidate tokens by probability mass | Top-p                                                                    |
| Need a fixed candidate-token count                    | Top-k decoding                                                           |
| Model output is truncated                             | Check output allowance and finish reason                                 |
| Need complex multi-clause interpretation              | Evaluate capable reasoning models                                        |
| Model rejects inference parameters                    | Check model-specific API compatibility                                   |
| Need to compare model candidates                      | Controlled experiments and MLflow evaluation                             |
| Highest-quality model exceeds latency target          | Select a feasible configuration                                          |
| Model cost is high                                    | Optimize evidence, output, routing and unnecessary calls                 |
| Production quality deteriorates                       | Use monitoring, traces and regression evaluation                         |
| Deployment model is being retired                     | Evaluate and migrate to a supported successor                            |

## **54. Important exam traps**

**Trap 1 — The largest model is always the best model.** Incorrect. Task fit, latency, cost and deployment requirements all matter.

**Trap 2 — More context means better answers.** Incorrect. Longer context can include distracting or conflicting evidence.

**Trap 3 — Temperature zero guarantees correctness.** Incorrect. Low temperature does not guarantee grounding or factual accuracy.

**Trap 4 — Top-p and top-K retrieval are equivalent.** Incorrect. Top-p affects token decoding; retrieval top-K affects document selection.

**Trap 5 — A bigger generation context fixes embedding truncation.** Incorrect. Embedding and generation limits are separate.

**Trap 6 — General benchmark scores determine banking-policy quality.** Incorrect. Use representative, reviewed application evaluations.

**Trap 7 — Changing multiple variables simultaneously proves which change helped.** Incorrect. Controlled experiments are needed for causal interpretation.

**Trap 8 — One successful model call establishes p95 latency.** Incorrect. Measure a representative distribution under realistic load.

**Trap 9 — A model's structured-output capability guarantees correct extracted facts.** Incorrect. Structural correctness and semantic correctness differ.

**Trap 10 — Fine-tuning is necessary whenever a model lacks current policy knowledge.** Incorrect. Retrieval is often the appropriate mechanism for changing enterprise knowledge.

**Trap 11 — A reasoning model always improves simple extraction.** Incorrect. Additional reasoning may add cost without meaningful benefit.

**Trap 12 — A cheaper model always lowers total application cost.** Incorrect. Retries, failures, escalations and tool usage affect cost per successful answer.

## **55. Complete model-selection decision framework**

1

**Define the task**

Policy Q&A, extraction, tool calling, multilingual support or reasoning

2

**Identify mandatory constraints**

Governance, API compatibility, quality, latency and budget

3

**Inspect model cards**

Capabilities, supported inputs, limits and limitations

4

**Build candidate shortlist**

Select appropriate accessible model services

5

**Establish a baseline**

Freeze prompt, evidence and inference configuration

6

**Evaluate candidates**

Correctness, groundedness, exceptions, JSON, safety

7

**Benchmark performance**

Latency, throughput, errors, input/output tokens

8

**Analyze trade-offs**

Select feasible quality/latency/cost combinations

9

**Test model-specific settings**

Temperature, top-p, output limits, reasoning effort

10

**Test the complete RAG application**

Include retrieval, citations, tools and guardrails

11

**Version the selected configuration**

Record model, prompt, schema and dataset revisions

12

**Deploy and monitor**

Track quality regressions, usage, failures and cost

### **The engineering principle behind this sequence**

First establish whether the model is suitable.

Then determine whether its behavior meets quality requirements.

Finally optimize the implementation's efficiency.

Cost optimization should not silently weaken mandatory security or source-correctness constraints.

## **56. Official references**

[Databricks Generative AI Engineer Associate — March 2026 Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Model selection, model cards, experiments and Application Development objectives

[Supported Databricks Foundation Models](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis/supported-models?utm_source=chatgpt.com)Model services, capabilities, modalities and lifecycle

[Foundation Model API Reference](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis/api-reference?utm_source=chatgpt.com)Chat Completions parameters, token limits, temperature and top-p

[Query Reasoning Models](https://docs.databricks.com/aws/en/machine-learning/model-serving/query-reason-models?utm_source=chatgpt.com)Reasoning effort and model-specific API behavior

[Foundation Model Serving Options](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis/?utm_source=chatgpt.com)Pay-per-token, priority service and provisioned throughput

[MLflow GenAI Evaluation Examples](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/eval-examples?utm_source=chatgpt.com)Versioned evaluation datasets, prediction functions and scorers

[Unity Gateway Usage Tracking](https://docs.databricks.com/aws/en/ai-gateway/usage-tracking?utm_source=chatgpt.com)Token usage, latency, model service utilization and cost monitoring

## **57. Lesson 3.7 — Key takeaways**

1. **Select foundation models based on application needs rather than general popularity or model size.**
2. Model cards and metadata support initial screening; task-specific experiments determine suitability.
3. Embedding, reranking and generation models have different responsibilities.
4. Temperature, top-p and top-k control decoding behavior in different ways.
5. Output-token limits must accommodate complete and valid responses.
6. Reasoning effort may improve complex reasoning but can increase latency and cost.
7. Context capacity does not guarantee long-context answer quality.
8. Databricks model services and endpoints have model-specific API capabilities.
9. Use controlled MLflow experiments to compare model configurations.
10. Evaluate correctness, groundedness, exception coverage, citations, latency and cost.
11. Optimize for cost per valid answer, not only price per model request.
12. Monitor production performance and model lifecycle changes continuously.
