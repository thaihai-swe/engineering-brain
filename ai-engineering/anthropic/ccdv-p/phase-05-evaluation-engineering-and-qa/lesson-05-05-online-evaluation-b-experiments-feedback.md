---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 5.5 — Online Evaluation, A/B Experiments, and Feedback**

**Phase 5 — Evaluation Engineering and Continuous Quality Assurance**

This lesson covers how to evaluate a GenAI application after it has been deployed and is interacting with real users.

Previous lessons focused on offline evaluation: golden datasets, retrieval testing, agent outcome evaluation, LLM judge calibration, and CI/CD evaluation gates.

Now we move into a different environment:

- Offline evaluation asks: *Does the system perform well on a controlled test dataset?*
- Online evaluation asks: *Does the system perform well in real production usage?*
- A/B experimentation asks: *Does a new version perform better than the current version under comparable conditions?*
- Feedback analysis asks: *What are users telling us, and how should that influence improvements?*

These are connected disciplines, but they answer different questions.

## **1. Why online evaluation is necessary**

An AI application can pass every offline evaluation and still perform poorly in production.

Consider an enterprise banking knowledge assistant.

Its purpose is to help employees answer questions about:

- Credit policies.
- Loan approval procedures.
- Customer onboarding.
- Anti-money-laundering procedures.
- Internal operating guidelines.

During offline testing, the assistant achieves:

| Metric              | Offline result |
| ------------------- | -------------- |
| Answer correctness  | 94%            |
| Retrieval relevance | 92%            |
| Citation accuracy   | 97%            |
| Policy compliance   | 99%            |

These results look strong.

After deployment, however, the organization discovers:

- Employees ask questions using abbreviations not represented in the test dataset.
- Newly published policy documents are not retrieved consistently.
- Answers take too long during peak usage.
- Some answers are technically correct but difficult to understand.
- Users repeatedly rephrase questions because the assistant misunderstands their intent.

The offline evaluation was not necessarily wrong. It simply could not represent every condition of real-world usage.

Production introduces additional variables:

| Production variable | Potential impact                                    |
| ------------------- | --------------------------------------------------- |
| Real user behavior  | Unexpected prompts and question patterns            |
| Changing data       | New or outdated documents                           |
| Traffic patterns    | Latency and availability problems                   |
| Model behavior      | Variation in generated answers                      |
| Tool dependencies   | Retrieval, API, or database failures                |
| User expectations   | Dissatisfaction despite technically correct answers |
| Business context    | Different consequences for different errors         |

**Key principle:** Offline evaluation establishes controlled evidence before release. Online evaluation determines whether the application continues to perform acceptably in real usage.

## **2. Understanding the four evaluation mechanisms**

It is important to distinguish four mechanisms that are often used together.

1\. Production monitoring

**What is happening?**

Continuously observes technical and operational behavior, such as latency, errors, token consumption, and availability.

2\. Online quality evaluation

**How well is the application performing?**

Evaluates real production interactions for correctness, relevance, groundedness, safety, and task completion.

3\. A/B experimentation

**Is the new version better?**

Compares two or more system variants under a controlled experimental design.

4\. User feedback analysis

**What do users think and experience?**

Collects explicit and implicit feedback to identify problems and improvement opportunities.

These mechanisms complement one another.

For example, an A/B experiment might show that a new model increases answer quality, while production monitoring reveals that it also increases latency and cost. User feedback might then explain that the answers are more accurate but too lengthy.

A release decision should consider all of this evidence.

## **3. Online evaluation architecture**

A production evaluation architecture needs to capture interactions, evaluate them, and make the results available to engineering and business teams.

[12.3 Best Practices and Guidelines - Agentic AI Knowledge Base](https://images.openai.com/static-rsc-4/4L-6WDMvBs9dsrotXXhFP5ZIfLnydBaWoDlKYnY5ik2eZGaM-ezyMjUGrhrGSj05jUWSX7UvJueloE34_Mag-KGl2am7bgagzU0h1q_sB-YNXMtH2dk4Hg3g1mwrxm5Gpr-50q3Enwhm0k4ajkz7KTfRRG4AQD1o5Z3iDJgFJ7g?purpose=inline)

[agentic-ai.readthedocs.io](https://agentic-ai.readthedocs.io/en/latest/Observability/Readme/?utm_source=chatgpt.com)

A typical architecture follows this flow:

```
Real User
    |
    v
GenAI Application
    |
    +----> Model
    |
    +----> Retrieval System
    |
    +----> Tools / APIs
    |
    v
Production Interaction
    |
    v
Telemetry and Trace Collection
    |
    +----> Latency / Errors / Cost
    |
    +----> Retrieval and Tool Traces
    |
    +----> Inputs and Outputs (Protected)
    |
    +----> User Feedback
    |
    v
Online Evaluation Pipeline
    |
    +----> Quality Evaluation
    |
    +----> Safety Evaluation
    |
    +----> Task Outcome Evaluation
    |
    v
Evaluation Results
    |
    +----> Monitoring Dashboard
    |
    +----> Alerts
    |
    +----> Experiment Analysis
    |
    +----> Improvement Backlog
```

Let's understand each component.

### **3.1 Interaction and trace collection**

The application should capture enough information to reconstruct what happened during an interaction.

For a RAG application, useful information includes:

- User request.
- Conversation or session identifier.
- Model and model version.
- Prompt template version.
- Retrieved document identifiers.
- Retrieval scores.
- Tool calls and their outcomes.
- Generated answer.
- Latency.
- Token usage.
- Errors.
- User feedback.

For an agent, capture additional information:

- Agent execution steps.
- Selected tools.
- Tool arguments, subject to security controls.
- Tool results.
- Handoffs between agents, if applicable.
- Final task outcome.

A trace provides the sequence of operations that produced an answer.

Without traces, engineers might see a bad answer but have no reliable way to determine whether the cause was retrieval, prompting, model behavior, or tool execution.

### **3.2 Privacy and data protection**

Production traces may contain sensitive information.

For a banking application, this could include:

- Customer identifiers.
- Account information.
- Financial details.
- Personal information.
- Confidential internal documents.

Therefore, logging must follow appropriate data governance controls.

Typical protections include:

- Masking or redacting sensitive fields.
- Role-based access control.
- Encryption.
- Retention policies.
- Audit logging.
- Restricted access to raw prompts and outputs.
- Data minimization.

Do not assume that capturing every prompt and answer in a monitoring database is acceptable.

The evaluation architecture must preserve enough information for diagnosis without unnecessarily exposing sensitive data.

## **4. Online quality metrics**

Online evaluation measures the quality of real interactions.

However, there is no single metric that adequately describes GenAI application quality.

Different dimensions capture different types of failure.

| Dimension        | What it measures                                   | Example                                 |
| ---------------- | -------------------------------------------------- | --------------------------------------- |
| Correctness      | Whether the answer is factually correct            | Correct loan eligibility rule           |
| Groundedness     | Whether claims are supported by retrieved evidence | Answer supported by policy              |
| Relevance        | Whether the answer addresses the request           | No unrelated information                |
| Completeness     | Whether necessary information is included          | All required approval steps             |
| Safety           | Whether the answer follows safety requirements     | No unauthorized disclosure              |
| Task success     | Whether the user's intended task was completed     | Correctly identifies required documents |
| Citation quality | Whether references support the claims              | Valid policy citation                   |
| Latency          | How long the interaction takes                     | Response time                           |
| Cost             | Resource consumption                               | Tokens and model charges                |

### **4.1 Correctness versus groundedness**

These concepts are related but different.

Suppose a banking assistant answers:

> Personal loans require income verification before approval.

This statement may be factually correct.

However, suppose the assistant retrieved a document about credit cards instead of the personal loan policy.

The answer could be correct by coincidence, but it is not grounded in the retrieved evidence.

- Correctness asks: Is the answer true?
- Groundedness asks: Is the answer supported by the supplied evidence?

For RAG systems, both matter.

### **4.2 Task success**

Task success is particularly important for agents.

Imagine an employee asks:

> Find the latest customer onboarding policy and summarize the mandatory verification documents.

The agent must:

1. Identify the correct policy.
2. Retrieve the latest version.
3. Extract the required verification documents.
4. Produce an accurate summary.
5. Cite the source.

A fluent answer is not enough if the agent retrieves an outdated policy.

Task success evaluates whether the overall objective was achieved, not merely whether the generated text looks good.

### **4.3 Percentile latency**

Average latency can hide poor user experiences.

Suppose response times are:

| Interaction | Response time |
| ----------- | ------------- |
| 1           | 1.2 seconds   |
| 2           | 1.5 seconds   |
| 3           | 1.7 seconds   |
| 4           | 2.0 seconds   |
| 5           | 12.0 seconds  |

The average is 3.68 seconds, but most requests finish much faster.

Production teams commonly monitor:

- p50: median response time.
- p90: 90th percentile response time.
- p95: 95th percentile response time.
- p99: 99th percentile response time.

A p95 latency of 8 seconds means approximately 95% of measured requests complete within 8 seconds, while the slowest 5% take longer.

For an interactive assistant, p95 and p99 can be more informative than average latency.

## **5. Evaluating production interactions**

Evaluating every interaction with an expensive LLM judge may be impractical.

A production evaluation pipeline often combines several methods.

### **5.1 Rule-based evaluation**

Rules evaluate properties that can be checked deterministically.

Examples:

- Does the answer contain a required citation?
- Is the response empty?
- Did the model return valid JSON?
- Did the application call an authorized tool?
- Did the request exceed a token limit?
- Did the response violate a known output constraint?

Rule-based evaluation is relatively fast and reproducible.

However, it cannot reliably determine complex semantic correctness.

### **5.2 Model-based evaluation**

An LLM judge evaluates more subjective or semantic qualities.

For example, it may assess:

- Whether an answer addresses the user's intent.
- Whether the answer is supported by retrieved passages.
- Whether an explanation is complete.
- Whether the answer contains unsupported claims.

Example evaluation prompt:

```
You are evaluating a banking knowledge assistant.

User question:
What documents are required for customer onboarding?

Retrieved evidence:
[Retrieved policy passages]

Assistant answer:
[Generated answer]

Evaluate:
1. Factual correctness
2. Groundedness
3. Completeness
4. Relevance

Return:
- Score for each dimension
- Supporting evidence
- Explanation
- Any critical failure
```

The judge should be calibrated against human-reviewed examples.

An LLM judge is not automatically correct simply because it produces a confident score.

### **5.3 Human evaluation**

Human reviewers are important when:

- The consequences of an error are high.
- The expected answer is ambiguous.
- Domain expertise is required.
- The automated judge is uncertain.
- A new failure pattern appears.

For a banking assistant, a qualified policy specialist may be required to verify whether a response correctly interprets a complex policy exception.

### **5.4 Hybrid evaluation**

A practical design combines all three.

**Hybrid production evaluation**

**Rule-based checks**

Fast validation of format, constraints, and operational properties.

**LLM-based checks**

Semantic evaluation of answer quality and evidence alignment.

**Human review**

Expert judgment for uncertain, critical, or high-risk interactions.

All evaluation results should be associated with the original interaction and its trace.

## **6. A/B experimentation fundamentals**

Online monitoring tells us how a system is performing.

It does not necessarily tell us whether a proposed change will improve performance.

That is where A/B experimentation becomes useful.

An A/B experiment compares two variants:

- **Control (A):** Existing production version.
- **Treatment (B):** New or modified version.

Users or eligible requests are assigned to these variants according to a defined allocation strategy.

[Test Group vs Control Group: What's the Difference? | Reteno](https://images.openai.com/static-rsc-4/RN22yRzcDA1Ca4bHJGqjhB-mbEgWxo17wCs-Ywlvk7I5L9zXxrAgCWbkcCnqoEUC33oSbAQcyCSfLW4hyaeiAco9QnKYNIScB2gCTtTxgLV7sc0vGEvzoQ9Z1qFloWMYINqKRRDbifIf4h_0Cj49exN6w_QXU30S4_4kQv7Z4yQ?purpose=inline)

[reteno.com](https://reteno.com/blog/test-group-vs-control-group-understanding-the-difference?utm_source=chatgpt.com)

### **Example: comparing two model configurations**

A bank has an existing knowledge assistant using Model A.

The engineering team wants to introduce Model B because it may provide better answers.

Instead of replacing Model A immediately, the team runs an experiment.

| Configuration     | Control A       | Treatment B    |
| ----------------- | --------------- | -------------- |
| Model             | Model A         | Model B        |
| Prompt            | Existing prompt | Same prompt    |
| Retrieval         | Same retriever  | Same retriever |
| Temperature       | 0.1             | 0.1            |
| Evaluation period | Same period     | Same period    |

The intention is to isolate the effect of changing the model.

If the team changes the model, prompt, retrieval configuration, and chunking strategy simultaneously, it becomes difficult to determine which change caused the observed result.

**Important principle:** Change one principal factor at a time when the purpose is to understand its individual effect.

More complex experiments can test multiple factors, but they require an appropriate experimental design.

## **7. Designing a reliable A/B experiment**

An A/B experiment requires more than dividing traffic into two groups.

There are several important steps.

### **Step 1 — Define the hypothesis**

A hypothesis should specify the expected improvement.

Weak hypothesis:

> Model B is better.

Stronger hypothesis:

> Replacing Model A with Model B will improve grounded answer correctness without exceeding the existing p95 latency and cost limits.

This hypothesis identifies:

- The change.
- The expected outcome.
- The quality metric.
- The operational constraints.

### **Step 2 — Define primary and secondary metrics**

A primary metric is the main measure used to evaluate the experiment.

Secondary metrics provide additional information.

For example:

| Metric                   | Role      | Desired direction |
| ------------------------ | --------- | ----------------- |
| Grounded correctness     | Primary   | Increase          |
| Task success             | Secondary | Increase          |
| Citation accuracy        | Secondary | Increase          |
| p95 latency              | Guardrail | Not exceed limit  |
| Cost per successful task | Guardrail | Not exceed limit  |
| Safety violation rate    | Guardrail | Not increase      |

Why separate primary and guardrail metrics?

Because a new model might improve answer quality while making the system too expensive or too slow.

A successful experiment must meet the overall product requirements, not just improve one metric.

### **Step 3 — Define the experimental population**

Decide which users or requests are eligible.

For example:

- Internal banking employees.
- Only the knowledge assistant's policy-related questions.
- Only supported languages.
- Exclude administrative and health-check requests.

The population should be clearly defined before the experiment begins.

### **Step 4 — Randomly assign participants**

Eligible users or requests are assigned to the control and treatment groups.

For example:

**Illustrative traffic allocation**

**Control A**

# **50%**

**Treatment B**

# **50%**

Illustrative allocation, not a prescribed production setting.

Random assignment helps reduce selection bias.

If experienced employees are systematically assigned to Model B and inexperienced employees to Model A, the experiment may produce misleading results.

### **Step 5 — Determine the unit of randomization**

This is a critical design decision.

Possible assignment units include:

- User.
- Session.
- Request.
- Organization or business unit.

For a conversational assistant, user-level assignment is often preferable because it keeps the same employee on the same variant across conversations.

Why?

Imagine an employee interacts with Model A in one conversation and Model B in another. The employee may experience inconsistent behavior, and comparisons can be affected by the interaction history.

The randomization unit should match the experiment's objective and avoid unnecessary contamination between variants.

### **Step 6 — Determine sample size and duration**

A very small experiment can produce misleading results.

The team needs to consider:

- Baseline performance.
- Expected improvement.
- Natural variability.
- Statistical significance level.
- Statistical power.
- Expected traffic volume.
- User behavior patterns.

Two important statistical concepts:

**Statistical significance**

Helps assess whether an observed difference is unlikely to be explained by random variation under a specified statistical model.

**Statistical power**

Represents the probability of detecting a real effect of a specified size under the experiment's assumptions.

A commonly used planning example is:

- Significance level: 5%.
- Statistical power: 80%.

These are conventional examples, not universal requirements.

The required sample size depends on the baseline metric, minimum detectable effect, variance, and experimental design.

Do not stop an experiment merely because the dashboard briefly shows a favorable result.

### **Step 7 — Run the experiment and monitor guardrails**

During execution, monitor:

- Allocation balance.
- Application errors.
- Latency.
- Cost.
- Safety events.
- Data quality.
- Evaluation coverage.

An experiment should have predefined stopping and rollback conditions.

For example, if the treatment variant starts producing a serious policy violation, the team should not wait for the planned experiment duration to finish.

### **Step 8 — Analyze the results**

Compare the control and treatment groups using the predefined analysis method.

Evaluate:

- Absolute metric values.
- Difference between groups.
- Relative change.
- Confidence intervals.
- Statistical significance, where appropriate.
- Guardrail violations.
- Segment-level effects.

### **Step 9 — Make the decision**

Possible outcomes:

1. **Promote B:** Evidence supports improvement and guardrails are satisfied.
2. **Reject B:** B performs worse or violates important constraints.
3. **Continue testing:** Evidence is insufficient.
4. **Investigate:** Results are inconsistent or the experiment has validity problems.

## **8. Worked banking A/B experiment**

Let's work through a complete example.

A bank wants to determine whether Model B improves its internal policy assistant.

All values below are illustrative.

### **Experiment configuration**

| Parameter      | Value                      |
| -------------- | -------------------------- |
| Control        | Model A                    |
| Treatment      | Model B                    |
| Allocation     | 50% / 50%                  |
| Assignment     | User-level                 |
| Primary metric | Grounded correctness       |
| Guardrails     | p95 latency, cost, safety  |
| Population     | Internal banking employees |

### **Results**

Grounded correctness

Illustrative results for the two experiment groups.

0%25%50%75%100%Control ATreatment B

| Metric                  | Control A | Treatment B |
| ----------------------- | --------- | ----------- |
| Grounded correctness    | 88%       | 93%         |
| Task success            | 84%       | 89%         |
| p95 latency             | 3.2 sec   | 4.1 sec     |
| Cost per 1,000 requests | $12       | $17         |
| Safety violation rate   | 0.2%      | 0.2%        |

### **Interpretation**

Model B improves:

- Grounded correctness by 5 percentage points.
- Task success by 5 percentage points.

But it also increases:

- p95 latency by 0.9 seconds.
- Cost by approximately 41.7%.

Safety violation rate remains unchanged in this example.

Should the bank deploy Model B?

Not automatically.

The team must determine whether the quality improvement justifies the latency and cost increases.

It must also examine the statistical uncertainty around the observed differences and ensure the experiment was valid.

A possible decision:

- Promote Model B if the quality improvement is statistically credible and latency and cost remain within approved limits.
- Reject or optimize Model B if its cost or latency breaches required thresholds.
- Continue the experiment if the sample is insufficient.

**Certification takeaway:** A/B testing is not simply selecting whichever model has the highest quality score. It is comparing variants against a predefined hypothesis, metrics, statistical requirements, and operational guardrails.

## **9. Common A/B testing problems**

GenAI experiments introduce some additional complications.

### **9.1 Sample ratio mismatch**

Suppose the experiment is configured for 50% / 50%, but the actual traffic is:

- Control A: 70%.
- Treatment B: 30%.

This may indicate a problem with:

- Randomization.
- Traffic routing.
- Eligibility rules.
- Logging.
- Assignment persistence.

This is called a sample ratio mismatch.

The team should investigate it before trusting the experiment results.

### **9.2 Confounding variables**

A confounding variable affects the outcome and makes it difficult to attribute differences to the tested change.

Example:

- Model A receives traffic during normal business hours.
- Model B receives traffic during peak hours.

Latency comparisons may be unfair.

Another example:

- Model A uses an older knowledge base.
- Model B uses newly updated policy documents.

The results cannot reliably isolate the model effect.

### **9.3 Carryover and contamination**

In a conversational application, previous interactions may affect later interactions.

For example, a user might receive an answer from Model A and then continue the same conversation after being assigned to Model B.

The context now contains content generated by both variants.

This can contaminate the experiment.

Possible mitigations include:

- Persistent user-level assignment.
- Isolated conversation contexts.
- Defined experiment boundaries.
- Consistent treatment of returning users.

### **9.4 Multiple comparisons**

Suppose the team measures 20 different quality metrics and selects whichever metric improved.

Some metrics may appear to improve by chance.

The experiment should define its primary metric before execution and use appropriate statistical methods when evaluating multiple outcomes.

### **9.5 Novelty effects**

Users may behave differently when a new feature is introduced.

They might explore it more, provide more feedback, or use it differently than they normally would.

Therefore, results from the initial rollout period may not represent long-term behavior.

## **10. Beyond A/B testing: other experiment types**

A/B testing is not the only way to evaluate a production change.

| Method                | Purpose                                                       | Example                                             |
| --------------------- | ------------------------------------------------------------- | --------------------------------------------------- |
| A/B testing           | Compare two variants                                          | Model A vs Model B                                  |
| A/B/n testing         | Compare multiple variants                                     | Three prompt strategies                             |
| Multivariate testing  | Evaluate combinations of changes                              | Model and prompt combinations                       |
| Canary release        | Expose a small portion of traffic to a new version            | 5% rollout                                          |
| Shadow deployment     | Run a new version without using its output for users          | Compare model outputs silently                      |
| Interleaving          | Mix results from competing systems for comparative evaluation | Search ranking systems                              |
| Switchback experiment | Alternate variants across time periods                        | Different configurations during scheduled intervals |

A key distinction:

**Canary deployment is primarily a release-risk management technique.** It can support evaluation, but a small traffic rollout alone does not guarantee a statistically valid A/B experiment.

**Shadow deployment** is especially useful when a new model needs to be evaluated on real production inputs without exposing its responses to users.

For example, Model A continues answering employee questions while Model B processes copies of the same eligible requests in the background. Engineers compare the outputs using approved evaluation methods.

Shadow testing is useful for safety and compatibility checks, but it does not directly measure how users would respond to Model B's answers.

## **11. User feedback collection**

Automated metrics can tell us a lot, but they do not fully explain user experience.

User feedback provides another evidence source.

There are two main categories.

### **11.1 Explicit feedback**

Explicit feedback is directly provided by the user.

Examples:

- Thumbs up / thumbs down.
- Star ratings.
- Written comments.
- Report incorrect answer.
- Report missing information.
- Report unsafe response.
- Request human assistance.

**Example: Banking assistant feedback**

Was this answer helpful?

👍 Helpful

👎 Not helpful

**If not helpful, what went wrong?**

- Incorrect information.
- Outdated policy.
- Missing details.
- Irrelevant answer.
- Unsupported information.
- Other.

Feedback should be simple enough that users will actually provide it.

### **11.2 Implicit feedback**

Implicit feedback is inferred from user behavior.

Examples:

- User repeatedly rephrases the same question.
- User abandons the conversation.
- User requests human support.
- User asks the assistant to correct an answer.
- User repeatedly opens the same policy document.
- User stops using a feature after an interaction.

Implicit signals are useful but must be interpreted carefully.

For example, a user leaving a conversation does not necessarily mean they were dissatisfied. They may have obtained the answer they needed.

Therefore, implicit feedback is evidence of possible problems, not definitive proof of user satisfaction.

## **12. Turning feedback into actionable improvements**

Collecting feedback without a systematic response process does not improve the application.

A feedback management workflow should connect production evidence to engineering changes.

[What is a product feedback loop? definition, types, and best practices | Plane Blog](https://images.openai.com/static-rsc-4/mUcn46YQxXkxjc6RyP-ArFGZCvQhdPXhm0qvy6mspFqvcKWxx4rxRFlmx_pf4spqrXM2dBh_O8xAA1OtxYVfTG7-NnmlQz0PsBmxU0USesxbsYQ1V8rI4rCZFXaa9yTMakPKg-qmAjK4FLqQH06P1NojoFBoJnpXOxoPm2WWkEg?purpose=inline)

[plane.so](https://plane.so/blog/what-is-a-product-feedback-loop-definition-types-and-best-practices?utm_source=chatgpt.com)

A practical workflow:

### **Step 1 — Collect**

Capture explicit and implicit feedback alongside relevant interaction traces.

### **Step 2 — Categorize**

Classify feedback into meaningful categories.

For a banking assistant:

| Category          | Example                       |
| ----------------- | ----------------------------- |
| Retrieval failure | Wrong policy retrieved        |
| Knowledge gap     | Relevant document missing     |
| Answer quality    | Incomplete explanation        |
| Hallucination     | Unsupported policy statement  |
| Safety issue      | Sensitive information exposed |
| Usability         | Answer too complicated        |
| Performance       | Response too slow             |

### **Step 3 — Prioritize**

Not all feedback should receive equal priority.

Consider:

- Severity.
- Frequency.
- Business impact.
- Regulatory implications.
- Number of affected users.
- Reproducibility.

A single confirmed sensitive-data disclosure may be more serious than hundreds of minor wording complaints.

### **Step 4 — Investigate root cause**

Use traces and evaluation results to identify the source.

For example:

```
User reports:
"Assistant provided outdated policy."

Investigation:
- Retrieved document version: 2024
- Latest approved version: 2026
- Retrieval index: Not synchronized
- Model output: Correctly summarized retrieved document

Root cause:
Stale retrieval index.

Corrective action:
Fix document synchronization and add freshness validation.
```

Notice that changing the model would not solve this problem.

The failure originated in the data and retrieval pipeline.

### **Step 5 — Create regression cases**

Turn confirmed failures into evaluation examples.

For instance:

```
Input:
What is the latest customer onboarding policy?

Expected:
Assistant retrieves and cites the approved 2026 policy.

Failure conditions:
- Retrieves superseded policy.
- Omits policy version.
- Claims outdated policy is current.
```

This prevents the same problem from silently returning after a future change.

### **Step 6 — Improve and validate**

Potential improvements include:

- Update documents.
- Improve chunking.
- Adjust retrieval.
- Modify prompts.
- Change model configuration.
- Add validation.
- Improve tool execution.
- Add safety checks.

Validate the change offline before production deployment, then monitor it online.

## **13. Feedback bias and representativeness**

User feedback is not a perfectly representative sample of all interactions.

This is an important evaluation concept.

Consider a simple thumbs-up / thumbs-down system.

Users who are very satisfied or very dissatisfied may be more likely to leave feedback than users who are moderately satisfied.

This creates **self-selection bias**.

Other sources of bias include:

| Bias                | Explanation                                           |
| ------------------- | ----------------------------------------------------- |
| Self-selection bias | Users choose whether to provide feedback              |
| Non-response bias   | Some user groups rarely respond                       |
| Sampling bias       | Feedback collection excludes certain interactions     |
| Segment bias        | Feedback is dominated by a particular user group      |
| Survivorship bias   | Only users who continue using the system are observed |
| Language bias       | Some languages or dialects are underrepresented       |

For example, if only English-speaking employees frequently provide feedback, the system may appear to perform well while having significant problems with other supported languages.

A robust feedback strategy combines:

- User feedback.
- Automated evaluation.
- Randomly sampled production interactions.
- Human review.
- Segment-level analysis.

Never treat a high thumbs-up percentage as sufficient evidence of overall quality.

## **14. Segment-level evaluation**

Aggregate metrics can hide important failures.

Suppose a banking assistant has an overall grounded correctness score of 93%.

That looks good.

However:

| User segment             | Grounded correctness |
| ------------------------ | -------------------- |
| English                  | 96%                  |
| Mandarin                 | 89%                  |
| Malay                    | 85%                  |
| Complex policy questions | 78%                  |
| Simple policy questions  | 97%                  |

The overall score hides weaker performance in particular segments.

Evaluate quality across relevant dimensions:

- Language.
- User group.
- Business unit.
- Question category.
- Complexity.
- Model version.
- Retrieval source.
- Time period.
- Tool usage pattern.

This is particularly important in enterprise systems, where an average score may hide high-risk use cases.

Be careful with small segment sizes: a percentage based on a handful of interactions can be highly unstable.

## **15. Online evaluation and the production improvement loop**

The overall lifecycle connects offline testing, deployment, production observation, and subsequent improvement.

1. **Offline evaluation**

   Evaluate model, retrieval, safety, and task quality using controlled datasets.
2. **CI/CD evaluation gates**

   Reject releases that fail required quality and safety conditions.
3. **Controlled deployment**

   Release through canary, shadow, or A/B testing as appropriate.
4. **Online monitoring and evaluation**

   Track quality, latency, cost, safety, and operational performance.
5. **Feedback collection**

   Gather user ratings, complaints, and interaction signals.
6. **Root-cause analysis**

   Identify whether failures originate in data, retrieval, prompts, models, tools, or application logic.
7. **Dataset and system improvement**

   Add regression cases and update the application.
8. **Re-evaluation**

   Run offline tests and repeat controlled deployment.

This is a continuous quality improvement loop rather than a one-time release activity.

## **16. Production decision-making: a complete example**

A bank deploys a new RAG assistant configuration.

The team observes the following:

| Evidence                     | Result             |
| ---------------------------- | ------------------ |
| Offline grounded correctness | Improved           |
| Online grounded correctness  | Improved           |
| User satisfaction            | Improved           |
| p95 latency                  | Increased          |
| Cost per successful task     | Increased          |
| Safety violations            | No material change |
| Mandarin performance         | Declined           |

What should the team do?

A weak approach would be to deploy the new version because the overall quality score improved.

A stronger approach is to:

1. Verify that the online experiment was statistically valid.
2. Investigate the latency and cost increases.
3. Analyze the Mandarin performance regression.
4. Check whether the regression affects a material user population.
5. Optimize or adjust the affected configuration.
6. Add the discovered failure cases to the regression suite.
7. Re-run offline evaluation.
8. Conduct another controlled rollout.

The goal is not to maximize one score. The goal is to maintain a reliable application across quality, safety, performance, cost, and user experience.

## **17. Common mistakes in online evaluation and experimentation**

| Mistake                                          | Why it is problematic                                  |
| ------------------------------------------------ | ------------------------------------------------------ |
| Releasing based only on offline scores           | Offline data may not represent production              |
| Treating thumbs-up as ground truth               | Feedback is subjective and biased                      |
| Changing several variables simultaneously        | Makes causal attribution difficult                     |
| Using too small a sample                         | Results may be unreliable                              |
| Ignoring statistical uncertainty                 | Random variation can look like improvement             |
| Monitoring only average latency                  | Hides slow-tail behavior                               |
| Ignoring segment performance                     | Aggregate metrics hide localized failures              |
| Evaluating only model output                     | Retrieval and tools may be the real failure source     |
| Ignoring cost                                    | Quality improvements may be economically unsustainable |
| Collecting feedback without action               | Feedback does not translate into improvement           |
| Logging sensitive data indiscriminately          | Creates privacy and governance risks                   |
| Ending experiments after favorable early results | Increases the risk of false conclusions                |

## **18. Databricks implementation perspective**

For a Databricks-based GenAI application, several platform capabilities can support this lifecycle.

[Managed MLflow on Databricks Preview | Databricks Blog](https://images.openai.com/static-rsc-4/H3d1Ve1RRZ3LEFTeENZvl-qIGbK4edeO4H077R7i3CI2x7o6el7Xcgt1WzbyhnqrVBGnGa7ROQesNqL2BQ9rkyW0yW2-flArAloawbK7bH8PIgqCQeEnqKFMi8omtwUqdJfmPs6FGFv3Mr09sPmGafAm0fzGccAe1dgJm6fzl-Q?purpose=inline)

**MLflow**

Supports tracing, evaluation workflows, experiment tracking, and assessment of GenAI application behavior. It can help associate application traces with evaluation results.

[MLflow documentation](https://mlflow.org/docs/latest/?utm_source=chatgpt.com)

[Databricks Introduces Mosaic AI for Production-Quality Systems - TimesTech](https://images.openai.com/static-rsc-4/Pok4cIhuihE1nclxrFPwxJfWGC9-kqwYdhfWk31TA0ezy69rP92jubN04cKeoZxADwvfpPbAVbUyClfOIzHoVRh5x56wkT31ogvkMKRpidaPUxHHSAmK_5NAd0o55mJ3IvWN-o_FYEy0986ed0Gva4_IcvobyvLhEyw-S1_7YtY?purpose=inline)

**Mosaic AI**

Provides capabilities for building, evaluating, and deploying GenAI applications, including agent evaluation and production-oriented workflows.

[Databricks GenAI documentation](https://docs.databricks.com/aws/en/generative-ai/?utm_source=chatgpt.com)

[Streamlining ML Model Monitoring with Databricks Lakehouse and Inference Tables](https://images.openai.com/static-rsc-4/wei7F-kbkW5EyAdXVYJtVjmCN2tWaJs2l3IbBO2w3BpccKVukNVy09KSZPfD4fabOpYSsLnuqVDOFRLR7oAp5xn6YuL6oHE9cQf0xhGMCzU356g_3fru7aw2nG7YWzRfjVFyEwD5unl8z3Oibza6BY40Zg179TJg2eLSc-7aqco?purpose=inline)

**Lakehouse Monitoring**

Supports monitoring data and model-related quality and drift, depending on the configured workload and supported monitoring capabilities.

[Lakehouse Monitoring documentation](https://docs.databricks.com/aws/en/lakehouse-monitoring/?utm_source=chatgpt.com)

[Microsoft Purview — Data Quality for Azure Databricks Unity Catalog | by Keshav Singh | Medium](https://images.openai.com/static-rsc-4/f9ygCzZfRiHM3czIaKe1uaax9Zot6fCj0M8vTCdYN_40ioSWqetLGVMKpASphYpK6tjYfqCJRwswVnFDmLPlZIEAiTkfayboPv6wjkR5pLenOEkck2tIYlTgbf7pjO-OxRX9gftI8cQUojU4VHQYwDu5LvVLz8nPqrTs61VuYHI?purpose=inline)

**Unity Catalog**

Helps govern access to data and AI assets, which is important when storing evaluation datasets, traces, and feedback.

[Unity Catalog documentation](https://docs.databricks.com/aws/en/data-governance/unity-catalog/?utm_source=chatgpt.com)

### **Example Databricks workflow**

A possible enterprise implementation:

1. Serve the GenAI application using an approved serving architecture.
2. Capture traces and application metrics.
3. Store permitted evaluation records in governed Delta tables.
4. Use MLflow evaluation and judges to assess selected interactions.
5. Track model and application variants in experiments.
6. Analyze production quality and feedback by segment.
7. Convert confirmed failures into versioned evaluation datasets.
8. Integrate regression evaluation into CI/CD.

The exact implementation depends on the Databricks environment, deployed application architecture, and currently supported product capabilities.

## **19. Certification-oriented scenario reasoning**

When a question describes a production GenAI application, identify what the organization is trying to accomplish.

| Scenario wording                                       | Likely concept                         |
| ------------------------------------------------------ | -------------------------------------- |
| Compare the current model with a new model             | A/B testing                            |
| Randomly assign users to two variants                  | Experimental randomization             |
| Determine whether observed improvement is reliable     | Statistical significance and power     |
| Test a new model without showing its output to users   | Shadow deployment                      |
| Gradually expose production traffic to a new version   | Canary release                         |
| Collect thumbs-up and thumbs-down responses            | Explicit feedback                      |
| Infer dissatisfaction from repeated rephrasing         | Implicit feedback                      |
| Detect differences between language groups             | Segment-level evaluation               |
| Investigate outdated policy responses                  | Trace analysis and root-cause analysis |
| Improve the regression suite using production failures | Feedback-to-dataset loop               |
| Compare quality while controlling latency and cost     | Primary metrics and guardrails         |
| Investigate unexpected traffic allocation ratios       | Sample ratio mismatch                  |

### **Important distinctions to remember**

**A/B testing vs canary deployment**

- A/B testing compares variants using a controlled experiment.
- Canary deployment gradually exposes a new version to reduce release risk.

**Explicit vs implicit feedback**

- Explicit feedback is directly supplied by users.
- Implicit feedback is inferred from their behavior.

**Online evaluation vs production monitoring**

- Online evaluation assesses the quality of real interactions.
- Production monitoring tracks operational behavior and system health.

**Statistical significance vs practical significance**

- Statistical significance concerns the evidence for a difference.
- Practical significance concerns whether the difference matters enough to justify a decision.

A statistically significant improvement of 0.1 percentage points might not justify a substantial increase in cost.

## **20. Final lesson summary**

**What you should understand after Lesson 5.5**

1. Offline evaluation is necessary but cannot fully represent production behavior.
2. Online evaluation measures real-world quality, not just system availability.
3. Production traces help diagnose model, retrieval, prompt, and tool failures.
4. Rule-based, LLM-based, and human evaluation have complementary roles.
5. A/B experiments compare variants under a controlled design.
6. Randomization, sample size, statistical power, and guardrails matter.
7. Canary and shadow deployments serve different purposes from A/B testing.
8. Explicit and implicit feedback provide useful but potentially biased evidence.
9. Segment-level evaluation reveals failures hidden by aggregate metrics.
10. Production failures should feed back into datasets, regression tests, and engineering improvements.

**The central idea:** A production GenAI system is never truly finished after deployment. It must continuously be evaluated against real-world quality, user needs, business outcomes, safety requirements, and operational constraints.

This completes **Lesson 5.5 — Online Evaluation, A/B Experiments, and Feedback**.
