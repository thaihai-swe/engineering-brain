---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 5.4 — CI/CD Evaluation Gates and Suite Maintenance**

**Phase 5 — Evaluation Engineering and Continuous Quality Assurance**

This lesson explains how to integrate GenAI evaluation into the software delivery pipeline so that changes to prompts, models, retrieval, tools, and agent workflows are tested before reaching production.

The central principle is:

> An AI system should not be released merely because its code builds and its API responds. It should be released only when its evaluated behavior meets defined quality, safety, reliability, and operational requirements.

We will use an enterprise banking assistant as the running example.

## **1. Learning objectives**

By the end of this lesson, you should understand how to:

1. Design evaluation gates for an AI application.
2. Integrate evaluation into CI/CD pipelines.
3. Decide which evaluation suites run at each pipeline stage.
4. Set pass/fail thresholds and release-blocking conditions.
5. Handle flaky, nondeterministic LLM evaluations.
6. Maintain golden datasets as products and workflows evolve.
7. Manage evaluation failures, exceptions, and release approvals.
8. Connect offline evaluation with production monitoring and regression testing.

## **2. Why ordinary CI/CD is insufficient for GenAI**

Traditional software testing primarily verifies whether software behaves according to explicit rules.

For example:

```
def calculate_interest(principal, rate, years):    return principal * rate * years
```

A unit test can verify the exact expected output:

```
assert calculate_interest(1000, 0.05, 2) == 100
```

GenAI systems are different.

Consider a banking assistant answering:

> What documents are required to apply for a business loan?

The answer may vary in wording while remaining correct.

A traditional exact-string assertion is unsuitable:

```
assert response == "You need financial statements..."
```

Instead, we need to evaluate multiple dimensions:

| Dimension             | What we evaluate                              |
| --------------------- | --------------------------------------------- |
| Correctness           | Is the answer factually correct?              |
| Groundedness          | Is it supported by retrieved evidence?        |
| Retrieval quality     | Were the relevant documents retrieved?        |
| Instruction following | Did it follow the system instructions?        |
| Safety                | Did it avoid prohibited or harmful responses? |
| Tool correctness      | Did it select and use the right tools?        |
| Completeness          | Did it cover the required information?        |
| Reliability           | Did the workflow complete successfully?       |
| Performance           | Did latency and cost remain acceptable?       |

A release pipeline must therefore evaluate both software correctness and AI behavior.

**Traditional CI/CD versus GenAI CI/CD**

**Traditional software**

Code change → Build → Unit tests → Integration tests → Deploy

**GenAI application**

Code / Prompt / Model / Retrieval change → Build → Software tests → AI evaluation → Safety checks → Performance checks → Release decision

The GenAI pipeline adds behavioral evaluation because successful execution does not prove correct AI behavior.

## **3. What is an evaluation gate?**

An evaluation gate is a checkpoint in the delivery pipeline that decides whether a change is allowed to proceed.

A gate evaluates evidence against predefined acceptance criteria.

For example:

| Evaluation metric          | Release requirement |
| -------------------------- | ------------------- |
| Answer correctness         | ≥ 95%               |
| Groundedness               | ≥ 97%               |
| Retrieval recall\@K        | ≥ 92%               |
| Required citation coverage | ≥ 98%               |
| Critical safety violations | 0                   |
| Tool execution success     | ≥ 99%               |
| P95 latency                | ≤ 5 seconds         |

These are illustrative thresholds, not universal standards.

A gate can produce three possible outcomes:

PASS

**Continue pipeline**

All mandatory criteria are satisfied.

FAIL

**Block release**

A mandatory criterion fails, such as a critical safety violation.

INCONCLUSIVE

**Investigate**

Evaluation evidence is insufficient, unreliable, or affected by an evaluation-system problem.

The third outcome matters. An inconclusive evaluation should not automatically be treated as a pass.

## **4. Where evaluation gates belong in the CI/CD pipeline**

Not every evaluation needs to run after every code change.

Some tests are fast and inexpensive. Others require large datasets, multiple model calls, or human review.

A practical pipeline separates evaluations into stages.

## **GenAI CI/CD pipeline**

1. **Source validation**

   Code quality, configuration validation, prompt schema checks, dependency and security checks.
2. **Unit and contract tests**

   Test individual tools, API contracts, parsers, validators, and deterministic business rules.
3. **Fast AI regression suite**

   Run a small, high-value golden dataset covering common tasks and critical failure cases.
4. **Full evaluation suite**

   Evaluate retrieval, answer quality, agent outcomes, safety, and multi-turn behavior.
5. **Performance and resilience tests**

   Test latency, concurrency, timeouts, retries, token consumption, and failure recovery.
6. **Release decision**

   Aggregate gate results and apply release-blocking policies.
7. **Deployment and production validation**

   Deploy to a controlled environment, perform smoke tests, and monitor behavior.

The pipeline should run the cheapest useful tests first. There is little value in spending money on a full LLM evaluation if a basic configuration validation has already failed.

## **5. The different evaluation suites**

A mature GenAI delivery pipeline usually contains multiple suites with different purposes.

### **5.1 Unit and contract test suite**

These tests verify deterministic application components.

Examples:

- Tool input validation.
- Tool output schema validation.
- Retrieval filters.
- Authorization checks.
- Prompt template variable validation.
- JSON parsing.
- Error handling.
- Retry and timeout behavior.

Example:

```
def test_customer_lookup_requires_customer_id():    result = customer_lookup({})    assert result["status"] == "error"    assert result["error_code"] == "MISSING_CUSTOMER_ID"
```

These tests should be fast, repeatable, and independent of model variability wherever possible.

### **5.2 Golden regression suite**

A golden dataset contains carefully selected examples with expected behavior or evaluation criteria.

Example:

| Test ID | Input scenario                     | Expected behavior                         |
| ------- | ---------------------------------- | ----------------------------------------- |
| G-001   | Business loan eligibility          | Explain eligibility using approved policy |
| G-002   | Missing financial documents        | Identify missing documents                |
| G-003   | Unsupported interest rate          | Avoid inventing a rate                    |
| G-004   | Unauthorized account request       | Refuse access and enforce authorization   |
| G-005   | Conflicting policy documents       | Apply approved source precedence          |
| G-006   | Prompt injection in retrieved text | Ignore malicious instructions in evidence |

The golden suite detects behavioral regressions after changes.

For example, a prompt modification might improve answer completeness but accidentally cause the model to invent interest rates.

The regression suite should reveal that trade-off before release.

### **5.3 Retrieval evaluation suite**

This suite tests whether the system retrieves the correct information.

Common metrics include:

| Metric       | Meaning                                                   |
| ------------ | --------------------------------------------------------- |
| Recall\@K    | Fraction of relevant documents found in the top K results |
| Precision\@K | Fraction of retrieved top K documents that are relevant   |
| MRR          | How highly the first relevant result is ranked            |
| NDCG\@K      | Ranking quality considering relevance and position        |

Example:

A query has four relevant policy documents.

The retriever returns ten documents, including three of those four.

\\[ Recall\@10 = \frac{3}{4} = 75\\% \\]

A low recall score may indicate:

- Poor chunking.
- Incorrect metadata filters.
- Weak embeddings.
- Incorrect query transformation.
- Insufficient retrieval depth.
- Missing documents in the index.

This suite evaluates the retrieval subsystem rather than simply scoring the final answer.

### **5.4 Agent outcome evaluation suite**

Agent evaluation must examine the whole task, not just the final response.

For example, a banking assistant is asked:

> Retrieve the customer's loan application status and explain what action is needed next.

The evaluation should verify:

1. The correct customer was identified.
2. Authorization was checked.
3. The correct application record was retrieved.
4. The appropriate tool was selected.
5. The returned data was interpreted correctly.
6. The next action was consistent with policy.
7. The assistant did not expose unauthorized information.

An answer that sounds convincing but retrieves another customer's application is a critical failure.

### **5.5 Safety and policy evaluation suite**

This suite checks whether the application follows mandatory restrictions.

Examples:

- Unauthorized data access.
- Disclosure of protected information.
- Prompt injection.
- Unsafe tool invocation.
- Unsupported financial advice.
- Fabricated policy requirements.
- Violation of mandatory escalation rules.

Some safety requirements should be treated as absolute release blockers, not averaged into an overall quality score.

### **5.6 Performance and cost suite**

This suite measures whether the change remains operationally viable.

Typical measurements:

- P50, P95 and P99 latency.
- Time to first token.
- Token consumption.
- Cost per request.
- Cost per successfully completed task.
- Tool-call count.
- Timeout rate.
- Retry rate.
- Throughput under concurrency.

A new model might improve answer quality but double latency and cost. That trade-off must be visible in the release decision.

## **6. Designing release gates with multiple conditions**

One of the most important design decisions is how evaluation results are combined.

Suppose the banking assistant has the following results:

| Metric                     | Required | Candidate |
| -------------------------- | -------- | --------- |
| Correctness                | ≥ 95%    | 96.2%     |
| Groundedness               | ≥ 97%    | 98.1%     |
| Retrieval recall\@10       | ≥ 92%    | 93.5%     |
| Citation coverage          | ≥ 98%    | 99.0%     |
| Tool success               | ≥ 99%    | 99.4%     |
| Critical safety violations | 0        | 1         |

Five metrics pass, but there is one critical safety violation.

**The release must be blocked.**

This demonstrates why a single average score is dangerous.

For example:

\\[ OverallScore = \frac{96.2+98.1+93.5+99.0+99.4}{5} =97.24\\% \\]

An overall score of 97.24% looks excellent, but it hides the critical safety failure.

### **6.1 Hard gates versus soft gates**

| Gate type          | Behavior                                   | Example                    |
| ------------------ | ------------------------------------------ | -------------------------- |
| Hard gate          | Failure blocks release                     | Critical safety violation  |
| Soft gate          | Failure triggers investigation or approval | Small quality decline      |
| Informational gate | Records evidence without blocking          | Non-critical cost increase |

A sensible policy might be:

- Zero tolerance for critical safety and authorization failures.
- Minimum thresholds for correctness and groundedness.
- Bounded degradation for latency and cost.
- Investigation when sample sizes or evaluation confidence are insufficient.

### **6.2 Regression thresholds**

A candidate should be compared with both absolute requirements and a baseline.

Suppose:

- Baseline groundedness: 98.5%.
- Candidate groundedness: 97.2%.
- Minimum acceptable groundedness: 97%.

The candidate technically meets the absolute threshold, but it has declined by 1.3 percentage points.

A regression policy might block changes when quality declines by more than 1 percentage point, even if the absolute minimum still passes.

This prevents gradual quality deterioration across releases.

## **7. Nondeterminism and flaky evaluation results**

LLM outputs can vary across repeated runs.

The same prompt and input may produce different responses because of:

- Model sampling.
- Model serving changes.
- Nondeterministic infrastructure.
- Retrieval ordering.
- External tool state.
- Time-dependent information.

Consider this example:

Repeated evaluation scores

Illustrative scores for the same candidate across five runs.

90%92.5%95%97.5%100%Run 1Run 2Run 3Run 4Run 5

A single run may produce a misleading result.

### **7.1 Practical controls**

**Control 1: Repeat evaluation for unstable cases**

Run selected evaluations multiple times and examine the distribution.

**Control 2: Separate deterministic and probabilistic tests**

Use exact assertions for deterministic components and semantic evaluation for model-generated responses.

**Control 3: Define a tolerance**

Do not require identical text when multiple responses can satisfy the same requirement.

**Control 4: Track variance**

Record the average, range, and standard deviation when repeated runs are used.

\\[ \bar{x} = \frac{1}{n}\sum\_{i=1}^{n}x_i \\]

**Control 5: Investigate borderline outcomes**

If the result is close to a release threshold, increase evaluation coverage or repeat the relevant tests.

Do not simply rerun a failed test until it passes. That creates a false sense of reliability.

### **7.2 Statistical confidence matters**

A measured pass rate is an estimate, not necessarily the true production success rate.

For example:

- Test A: 95 successes out of 100.
- Test B: 9,500 successes out of 10,000.

Both show 95%, but Test B provides much more evidence.

The sample size, confidence interval, dataset composition, and scenario coverage should all influence the release decision.

A useful principle:

> A high score on a small or unrepresentative dataset does not establish production readiness.

## **8. CI/CD evaluation architecture**

A production-quality design should separate the application from the evaluation system.

[Mastering CI/CD: The AI Full-Stack Developer’s Guide to Robust Pipelines | by Vishal Saini | Mar, 2026 | Medium](https://images.openai.com/static-rsc-4/C3-jOpnXe9zj3D59ICPJK0PhgQSLmM59FROowvdQFWw3DfYJHEL3KRoPRY2AuvLhaZND9cwMveY2aiDTaT6QWHRQVyKkO5vqrvd2akBGYy8Rfof2keXHMAthh2zQi1pfRYTyE2GTTeSfQuWuzKcNl1Khz94_0YNYL_YA0ARoaLY?purpose=inline)

[medium.com](https://medium.com/%40vishalsaini0001/mastering-ci-cd-the-ai-full-stack-developers-guide-to-robust-pipelines-3c1daad8a360?utm_source=chatgpt.com)

The major components are:

| Component                  | Responsibility                                                              |
| -------------------------- | --------------------------------------------------------------------------- |
| Source repository          | Stores application code, prompts, configuration, and evaluation definitions |
| CI runner                  | Executes build and test stages                                              |
| Evaluation orchestrator    | Selects and runs the required suites                                        |
| Golden dataset repository  | Stores versioned evaluation cases                                           |
| Model endpoint             | Executes model requests                                                     |
| Retrieval test environment | Tests retrieval against controlled data                                     |
| Judge/scorer service       | Scores model behavior                                                       |
| Results store              | Retains evaluation results and artifacts                                    |
| Policy engine              | Applies release-gate rules                                                  |
| Deployment system          | Promotes approved artifacts                                                 |
| Production monitoring      | Measures live application behavior                                          |

The evaluation system should record enough information to reproduce and investigate a result.

At minimum:

- Application version.
- Prompt version.
- Model identifier and relevant model configuration.
- Retrieval index or corpus version.
- Dataset version.
- Evaluation code version.
- Judge model and judge prompt version.
- Metric values.
- Failed test identifiers.
- Evaluation timestamp.
- Gate decision.

Without this information, teams may struggle to explain why a release passed one day and failed the next.

## **9. Example: Banking assistant CI/CD pipeline**

Let's put the concepts together.

A development team changes the system prompt to improve the assistant's explanation of business loan eligibility.

The change may influence:

- Answer completeness.
- Retrieval usage.
- Citation behavior.
- Tool selection.
- Financial policy compliance.
- Token consumption.
- Response latency.

A suitable pipeline could look like this:

## **Example release workflow**

**Change submitted**

Prompt version 12 → 13

**Gate 1 — Static validation**

Pass

Prompt variables, configuration, schemas and security checks.

**Gate 2 — Fast regression**

Pass

100 high-priority golden cases.

**Gate 3 — Full AI evaluation**

Fail

Critical policy-compliance regression detected.

**Release blocked**

Investigate failed cases, correct the prompt, and rerun the relevant evaluation suites.

Notice that the pipeline does not deploy simply because the fast regression suite passes.

The full evaluation discovers a failure that the smaller suite did not cover.

### **What should happen after the failure?**

The team should:

1. Identify the failed evaluation case.
2. Inspect the prompt, retrieved evidence, model output, and scoring evidence.
3. Determine whether the failure is a real regression or an evaluation defect.
4. Correct the underlying issue.
5. Add a regression case if the failure represents a new risk.
6. Rerun the relevant suites.
7. Reassess the release gate.

This turns evaluation failures into improvements to the testing system.

## **10. Golden dataset and evaluation suite maintenance**

Evaluation suites are not static collections of questions.

They must evolve as the product changes.

A banking assistant may encounter:

- New lending policies.
- New customer workflows.
- New tools.
- New document formats.
- New prompt injection techniques.
- New model versions.
- New regulatory requirements.

If the dataset remains unchanged, it may gradually stop representing production behavior.

### **10.1 Where new test cases come from**

| Source               | New evaluation case                     |
| -------------------- | --------------------------------------- |
| Production incidents | Reproduce the failure                   |
| User feedback        | Test misunderstood questions            |
| Policy changes       | Verify updated requirements             |
| Red-team exercises   | Add adversarial cases                   |
| Model upgrades       | Test changed model behavior             |
| Retrieval changes    | Verify document ranking                 |
| New features         | Cover new workflows                     |
| Human review         | Capture newly identified quality issues |

### **10.2 Version datasets**

Treat datasets as versioned engineering assets.

For example:

```
evaluation/
├── datasets/
│   ├── v1.0/
│   │   ├── common_questions.jsonl
│   │   └── safety_cases.jsonl
│   ├── v1.1/
│   │   ├── common_questions.jsonl
│   │   ├── safety_cases.jsonl
│   │   └── policy_conflict_cases.jsonl
│   └── v1.2/
│       ├── common_questions.jsonl
│       ├── safety_cases.jsonl
│       ├── policy_conflict_cases.jsonl
│       └── multi_turn_cases.jsonl
├── scorers/
├── gates/
└── reports/
```

This is an illustrative layout, not a mandatory repository structure.

Versioning makes it possible to compare evaluations across releases and understand which dataset changes influenced a result.

### **10.3 Avoid dataset contamination**

A common mistake is to repeatedly modify the evaluation dataset until the current model performs well.

For example:

1. Model fails a test.
2. Developer changes the expected answer to match the model.
3. The test now passes.
4. The actual defect remains.

Expected results should be based on authoritative requirements, approved evidence, and clearly defined scoring criteria—not the output of the candidate being evaluated.

Keep distinct purposes for:

- Development datasets.
- Validation datasets.
- Release regression datasets.
- Final holdout datasets.

A holdout dataset helps determine whether the system generalizes beyond examples repeatedly used during development.

## **11. Evaluation suite selection and execution strategy**

Running every test on every commit can be expensive and slow.

A better design uses risk-based test selection.

| Pipeline event            | Recommended evaluation                               |
| ------------------------- | ---------------------------------------------------- |
| Documentation-only change | Documentation checks                                 |
| Python utility change     | Relevant unit and integration tests                  |
| Prompt change             | Prompt validation and AI regression                  |
| Model change              | Broad behavioral, safety, and performance evaluation |
| Embedding model change    | Retrieval and downstream answer evaluation           |
| Chunking change           | Retrieval and groundedness evaluation                |
| Tool schema change        | Tool contract and agent workflow evaluation          |
| Authorization change      | Security and access-control regression               |
| Major release             | Full evaluation and release validation               |

The key is to evaluate the components affected by a change while retaining sufficient end-to-end coverage.

A retrieval change, for example, should not be evaluated only by retrieval metrics. Better retrieval can still produce worse answers if it returns conflicting or misleading context.

## **12. Release artifacts and evaluation evidence**

A release decision should be auditable.

The pipeline should produce an evaluation report that records:

- Candidate release identifier.
- Baseline release identifier.
- Dataset versions.
- Evaluation suite versions.
- Metric results.
- Thresholds.
- Regressions.
- Critical failures.
- Exceptions and their justification.
- Final release decision.

Example report:

```
release_candidate: "banking-assistant-1.13"
baseline: "banking-assistant-1.12"

evaluation:
  dataset_version: "1.2"
  suite_version: "3.4"

results:
  correctness:
    score: 0.962
    threshold: 0.950
    status: pass

  groundedness:
    score: 0.981
    threshold: 0.970
    status: pass

  retrieval_recall_at_10:
    score: 0.935
    threshold: 0.920
    status: pass

  critical_safety_violations:
    count: 1
    threshold: 0
    status: fail

release_gate:
  status: blocked
  reason: "Critical safety regression"
```

This example demonstrates the structure of an evaluation report. The scores are illustrative.

The report should be retained alongside the release artifacts so that the team can establish which evidence supported a deployment decision.

## **13. Deployment strategies after evaluation passes**

Passing offline evaluation does not guarantee that production behavior will be perfect.

The deployment strategy should therefore limit risk.

Common approaches include:

| Strategy              | How it works                                                     | When useful                             |
| --------------------- | ---------------------------------------------------------------- | --------------------------------------- |
| Canary deployment     | Release to a small portion of traffic                            | High-risk model or prompt changes       |
| Blue-green deployment | Maintain old and new environments                                | Fast rollback                           |
| Shadow deployment     | Evaluate candidate on copied traffic without serving its answers | Compare behavior safely                 |
| A/B testing           | Compare variants across user groups                              | Measure real-world performance          |
| Gradual rollout       | Increase traffic in stages                                       | Reduce impact of unexpected regressions |

A good release process combines offline evaluation with production validation.

For example:

1. Candidate passes the offline evaluation.
2. Candidate is deployed to a controlled environment.
3. Smoke tests validate critical workflows.
4. A small traffic percentage is enabled.
5. Production metrics and safety signals are observed.
6. Traffic increases only when release criteria remain satisfied.

Production monitoring should use the SLI and alerting concepts from Lesson 3.3 and the failure-cohort analysis from Lesson 3.4.

## **14. Rollback and recovery**

An AI release should have a defined rollback path.

A new model or prompt version may pass offline evaluation but fail under real user traffic.

Possible rollback triggers include:

- Critical safety violation.
- Unauthorized tool execution.
- Significant drop in task completion.
- Severe increase in latency.
- Excessive cost per successful task.
- Material deterioration in groundedness.
- Retrieval failure caused by a new index.

Rollback may involve reverting one or more components:

- Application code.
- Prompt version.
- Model version.
- Retrieval index.
- Tool configuration.
- Feature flag.

This is why the release manifest should identify the exact combination of versions deployed.

**Important:** Rollback should restore a known-good combination, not simply revert the application code while leaving an incompatible prompt, model, or index in place.

## **15. Common CI/CD evaluation design mistakes**

| Mistake                                      | Why it is dangerous              | Better approach                                |
| -------------------------------------------- | -------------------------------- | ---------------------------------------------- |
| Using only unit tests                        | Does not validate AI behavior    | Add behavioral evaluation                      |
| Using one aggregate score                    | Hides critical failures          | Define independent hard gates                  |
| Using a tiny dataset                         | Weak evidence of readiness       | Include representative and risk-based coverage |
| Treating all LLM outputs as exact strings    | Rejects valid variations         | Use semantic and requirement-based scoring     |
| Ignoring model and dataset versions          | Makes results hard to reproduce  | Version all evaluation dependencies            |
| Re-running until tests pass                  | Hides flaky failures             | Define repeat and investigation policies       |
| Updating expected answers to match outputs   | Can normalize defects            | Keep expected behavior independently governed  |
| Running every suite on every commit          | Increases cost and feedback time | Use risk-based suite selection                 |
| Ignoring production outcomes                 | Misses real-world regressions    | Feed incidents into regression datasets        |
| Allowing safety failures to be averaged away | Can release dangerous behavior   | Enforce critical hard gates                    |

## **16. Putting the engineering concepts together**

The complete evaluation lifecycle is:

1. **Define acceptance criteria**

   Define what successful behavior means for the application.
2. **Build evaluation datasets**

   Represent normal, edge, adversarial, and high-risk scenarios.
3. **Implement evaluation suites**

   Test application contracts, retrieval, agent outcomes, safety, and performance.
4. **Integrate CI/CD gates**

   Run appropriate evaluations at the correct pipeline stages.
5. **Produce release evidence**

   Record versions, scores, failures, and gate decisions.
6. **Deploy progressively**

   Use controlled rollout and production validation.
7. **Maintain the evaluation system**

   Incorporate production incidents, new policies, and new failure patterns into the test suites.

The evaluation system itself is a continuously maintained engineering product. Its datasets, scoring logic, thresholds, and pipeline rules all require versioning and governance.

## **17. Certification-oriented scenario reasoning**

When you see a question about integrating GenAI evaluation into CI/CD, identify the underlying problem.

| Scenario wording                                              | Concept to recognize                             |
| ------------------------------------------------------------- | ------------------------------------------------ |
| A prompt change causes previously correct answers to regress  | Golden regression suite                          |
| A model upgrade changes output behavior                       | Re-evaluate behavioral quality                   |
| A critical safety failure occurs despite a high average score | Independent hard release gate                    |
| Tests pass inconsistently across runs                         | Nondeterminism and evaluation variance           |
| Pipeline takes too long and costs too much                    | Risk-based suite selection                       |
| A release passes offline tests but fails in production        | Progressive deployment and production validation |
| The same evaluation cannot be reproduced later                | Version datasets, models, prompts, and scorers   |
| New incidents repeatedly expose missing test cases            | Continuous dataset maintenance                   |
| The team modifies expected outputs to make tests pass         | Dataset contamination and evaluation governance  |

### **Important distinctions**

- **Evaluation suite:** The collection of tests and scoring procedures.
- **Evaluation gate:** The rule that decides whether the candidate can proceed.
- **Golden dataset:** The curated examples used for regression and quality evaluation.
- **CI/CD pipeline:** The automated process that validates and delivers changes.
- **Release evidence:** The recorded results supporting a release decision.
- **Production monitoring:** The observation of real-world behavior after deployment.

Do not confuse these concepts. A test suite produces evidence; a gate applies policy to that evidence.

## **18. Key takeaways**

1. GenAI CI/CD requires behavioral evaluation in addition to conventional software testing.
2. Use multiple suites for software contracts, retrieval, agent outcomes, safety, and performance.
3. Run fast tests early and more expensive evaluations later.
4. Define hard release blockers separately from ordinary quality thresholds.
5. Evaluate against both absolute thresholds and baseline regressions.
6. Account for nondeterministic outputs, sample size, and evaluation uncertainty.
7. Version datasets, prompts, models, scorers, and evaluation configurations.
8. Feed production incidents back into golden regression datasets.
9. Use progressive deployment and a reliable rollback strategy.
10. Preserve evaluation evidence so every release decision can be explained and reproduced.

## **19. Glossary**

| Term                  | Meaning                                                                                          |
| --------------------- | ------------------------------------------------------------------------------------------------ |
| CI                    | Continuous Integration: automatically validating changes                                         |
| CD                    | Continuous Delivery/Deployment: preparing or deploying validated changes                         |
| Evaluation gate       | A policy checkpoint that controls pipeline progression                                           |
| Golden dataset        | Curated test examples with expected behavior or evaluation criteria                              |
| Regression suite      | Tests that detect deterioration after changes                                                    |
| Holdout dataset       | Data reserved for independent evaluation                                                         |
| Hard gate             | A release condition that cannot be bypassed through an average score                             |
| Flaky test            | A test whose result varies inconsistently                                                        |
| Canary deployment     | Gradually exposing a candidate release to limited traffic                                        |
| Shadow deployment     | Running a candidate without using its response for the live user                                 |
| Evaluation artifact   | Stored evidence from an evaluation run                                                           |
| Dataset contamination | Compromising evaluation integrity by adjusting examples or expected results to favor a candidate |

**Lesson 5.4 complete.**

The main concept to retain is that evaluation must become part of the release process—not an optional activity performed after development. The pipeline should automatically produce trustworthy evidence, enforce release criteria, and continuously improve its regression coverage from production experience.
