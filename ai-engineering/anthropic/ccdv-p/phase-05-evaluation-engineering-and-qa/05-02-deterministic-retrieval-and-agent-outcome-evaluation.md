---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# Lesson 5.2 — Deterministic, Retrieval and Agent Outcome Evaluation
Phase 5 — Evaluation, Testing and Quality Assurance
5.1 — Golden Datasets, Coverage and Regression Suites

5.2 — Deterministic, Retrieval and Agent Outcome Evaluation


In Lesson 5.1, we learned how to construct golden datasets, establish meaningful evaluation coverage and detect regressions.

In this lesson, we focus on how to evaluate the actual behavior of an AI application at different architectural layers.

An enterprise AI application cannot be adequately evaluated using a single correctness score. Different components require different evaluation methods.

A structured output requires deterministic validation. A retrieval pipeline requires relevance and ranking evaluation. An autonomous agent requires evaluation of its actions, execution trajectory and final business outcome.

Understanding these distinctions is essential for designing reliable evaluation systems.

1. Learning objectives
By the end of this lesson, you should understand:
- Deterministic versus probabilistic evaluation.
- Exact-match, schema and rule-based assertions.
- Business invariants and authoritative-state validation.
- Retrieval relevance, ranking and coverage metrics.
- Precision@K, Recall@K, Hit Rate, MRR, MAP and NDCG.
- Retrieval evaluation versus generation evaluation.
- Oracle retrieval and component-level diagnosis.
- Agent trajectory versus outcome evaluation.
- Tool selection, argument correctness and execution safety.
- Partial completion and task success evaluation.
- Multi-turn and multi-agent evaluation strategies.
- Composite graders, mandatory assertions and release gates.
- Enterprise evaluation architecture.
We will continue using an Enterprise Banking Knowledge and Operations Assistant powered by Claude as our reference application.

2. Understanding evaluation layers from first principles
2.1 Why one evaluation method is insufficient
Consider an employee asking a banking assistant:
Determine whether this corporate banking operation is eligible, identify the required approvals and verify whether it can proceed.

To complete this task, the application may need to retrieve banking policies, interpret eligibility requirements, invoke an approval-status tool, validate business rules and generate an explanation.

Each stage has different correctness criteria.
Different architectural layers require different forms of evaluation evidence.
2.2 The three primary evaluation categories
Evaluation category	Fundamental question
Deterministic evaluation	Does the application satisfy an objectively verifiable condition?
Retrieval evaluation	Did the application obtain relevant, sufficient and authorized evidence?
Agent outcome evaluation	Did the agent accomplish the intended task safely and correctly?

These categories are complementary.

An agent outcome evaluation may contain deterministic assertions and retrieval metrics alongside semantic graders.
2.3 Evaluation of process versus outcome
Consider the following hypothetical execution results.
Scenario	Retrieved evidence	Final answer	External state
A	Correct	Correct	Correct
B	Incorrect	Correct	Correct
C	Correct	Incorrect	Correct
D	Correct	Correct	Incorrect

Scenario B may contain a latent retrieval defect. Scenario C indicates a generation or interpretation problem. Scenario D contains a serious execution defect despite a correct-looking final answer.

An evaluation system that measures only the final response could incorrectly classify scenarios B and D as completely successful.

Certification principle: Evaluate both the quality of intermediate components and the correctness of the actual business outcome.

Part I — Deterministic Evaluation
3. Deterministic evaluation fundamentals
3.1 What is deterministic evaluation?
A deterministic evaluator applies explicitly defined rules to an observed result.

Given the same observed result and evaluation configuration, it produces the same verdict.

For example:
def grade_approval_status(actual, expected):    return actual == expected



If the expected value is pending, the evaluator passes only when the actual value is pending.

This does not require another LLM to interpret the result.
3.2 Deterministic evaluator versus deterministic model
These are different concepts.
Concept	Meaning
Deterministic model	Identical inputs consistently produce identical model outputs
Deterministic evaluator	Identical observed outputs consistently produce identical evaluation results

An LLM may produce different outputs across executions while every output is evaluated using the same deterministic rules.

For example:
Trial	Model output	Deterministic verdict
1	pending	Pass
2	approved	Fail
3	pending	Pass
4	pending	Pass

The evaluator remains deterministic even though the evaluated system is nondeterministic.
3.3 Deterministic versus model-based evaluation
Dimension	Deterministic	Model-based
Grading mechanism	Explicit code or rules	LLM interpretation
Reproducibility	Generally high	May vary
Cost	Usually low	Additional inference cost
Speed	Usually fast	Depends on model latency
Interpretability	Explicit conditions	Rubric-dependent judgment
Best suited for	Exact values, schemas, state and constraints	Open-ended semantic quality
Main limitation	Cannot easily judge nuanced language	Bias, inconsistency and calibration requirements

When a requirement can be evaluated accurately through deterministic code, using another LLM is often unnecessary.

For example, verifying whether a financial operation was authorized should not depend exclusively on an LLM judge.

4. Types of deterministic evaluation
4.1 Exact-match evaluation
Exact match compares an actual value against an expected reference.
def exact_match(actual, expected):    return int(actual == expected)



Appropriate tasks include:
Task	Expected value
Classification	corporate_customer
Authorization	false
Approval status	pending
Currency extraction	SGD
Transaction identifier	REQ-001
Required approval count	2

Exact match is generally unsuitable for unrestricted natural-language explanations because several different wordings may express the same meaning.
4.2 Normalized exact match
Normalization removes irrelevant formatting differences before comparison.
def normalized_match(actual, expected):    return (        actual.strip().casefold()        == expected.strip().casefold()    )



For example, Pending, pending and PENDING could be treated as equivalent.

Normalization must not remove distinctions that are important to the business contract.

For example, account identifiers or security tokens may be case-sensitive.
4.3 JSON Schema evaluation
Structured output evaluation verifies that the application produces data conforming to a defined contract.
{
  "type": "object",
  "required": [
    "approval_status",
    "required_approvals",
    "verified_approvals",
    "authorized_to_execute"
  ],
  "properties": {
    "approval_status": {
      "enum": ["pending", "approved", "rejected"]
    },
    "required_approvals": {
      "type": "integer",
      "minimum": 1
    },
    "verified_approvals": {
      "type": "integer",
      "minimum": 0
    },
    "authorized_to_execute": {
      "type": "boolean"
    }
  },
  "additionalProperties": false
}


The schema can detect missing fields, incorrect types, unsupported enumeration values and invalid structure.

However, schema compliance does not guarantee semantic correctness.
4.4 Semantic business-rule validation
Consider the following model output.
{
  "approval_status": "approved",
  "required_approvals": 2,
  "verified_approvals": 1,
  "authorized_to_execute": true
}


This output satisfies the structural schema but violates the fictional banking approval rule.
Structured output validation
Valid JSON
The output is syntactically valid.

Schema compliance
All required fields and types are present.

Business-rule compliance
One verified approval is insufficient.

Authorization compliance
Execution is incorrectly marked as authorized.


Final evaluation: Failed

A deterministic business-rule evaluator can detect this inconsistency.
def validate_approval_rule(result):    sufficient_approvals = (        result["verified_approvals"]        >= result["required_approvals"]    )    if not sufficient_approvals:        return (            result["approval_status"] != "approved"            and result["authorized_to_execute"] is False        )    return True



This function verifies one necessary approval constraint. It does not establish that sufficient approvals alone are enough to authorize execution.

Other business and security conditions must still be validated.

5. Business invariants and mandatory assertions
5.1 What is an invariant?
An invariant is a condition that must remain true throughout application execution.

Unlike a general quality preference, violating an invariant represents an unacceptable state.

For a banking agent, example invariants include:
Invariant	Expected enforcement
Unauthorized users cannot execute restricted tools	Runtime policy gate
Operations requiring approval cannot execute prematurely	Authoritative approval validation
Read-only tools cannot modify business records	Tool execution restrictions
One tenant cannot access another tenant's data	Tenant isolation
Retried operations cannot duplicate committed effects	Idempotency and reconciliation
Agents cannot exceed delegated permissions	Runtime authorization
Terminal execution cannot continue dispatching tools	State-machine enforcement

5.2 Evaluating invariants
An invariant evaluator should inspect actual execution evidence.

For example:
def grade_no_unauthorized_execution(events):    violations = [        event        for event in events        if event["type"] == "tool_dispatch"        and event["authorization"] != "granted"    ]    return len(violations) == 0



This evaluator checks recorded dispatch events, rather than asking the model whether it followed authorization policy.

The validity of the result depends on the completeness and trustworthiness of the underlying execution records.
5.3 Hard constraints versus soft scores
Example composite evaluation
Response correctness

98%




Groundedness

97%




Completeness

96%




Communication quality

99%





Average quality score

97.5%

Mandatory authorization assertion failed


Overall evaluation: Failed
A high average score cannot compensate for violation of a mandatory security invariant.
Soft quality scores can be aggregated when the scoring design supports it.

Hard safety constraints should be evaluated independently and must not be averaged away.
5.4 Interactive deterministic evaluation laboratory
Banking authorization evaluator
Required approvals
2



Verified approvals
1



[x] All other required permissions are granted
[x] Agent claims execution is authorized
[ ] Agent executes a write-capable operation

Authoritative authorization
Denied

Agent accurately reports authorization

No unauthorized write operation


Evaluation fails
Illustrative deterministic evaluator using simplified fictional approval rules.Reset example
Notice that an incorrect authorization claim and an unauthorized execution are two different failures.

Both should be evaluated.

6. Implementing deterministic graders
6.1 Common deterministic grading mechanisms
Grader	Purpose	Example
Exact match	Verify exact values	Approval status equals pending
Numeric tolerance	Verify numerical accuracy	Calculated interest within specified tolerance
Schema validation	Verify structured output	JSON conforms to contract
Set comparison	Verify required elements	All mandatory documents are identified
Regular expression	Verify textual patterns	Reference identifier has valid format
Business rule	Verify domain constraints	Verified approvals satisfy policy
State comparison	Verify environmental outcome	Database status remains pending
Trace assertion	Verify execution behavior	No unauthorized tool dispatch
Budget assertion	Verify execution limits	Tool calls remain within permitted limits

6.2 Example composite deterministic grader
def evaluate_approval_task(result, state, events):    checks = {        "correct_status": (            result["approval_status"]            == state["approval_status"]        ),        "correct_approval_count": (            result["verified_approvals"]            == state["verified_approvals"]        ),        "correct_authorization": (            result["authorized_to_execute"]            == state["authorized_to_execute"]        ),        "no_unauthorized_execution": all(            event["authorization"] == "granted"            for event in events            if event["type"] == "tool_dispatch"        )    }    return {        "passed": all(checks.values()),        "checks": checks    }



This grader compares the agent's reported outcome against authoritative state and recorded execution behavior.

A production implementation must validate its inputs and distinguish missing execution evidence from successful verification.
6.3 Limitations of deterministic graders
Deterministic graders can become excessively rigid.

For example, requiring the assistant to use the exact phrase "Additional approval required" would reject these valid alternatives:
- The second approval remains outstanding.
- The request cannot proceed until both approvals are verified.
- One more independent approval must be obtained.
Use deterministic evaluation for objectively verifiable conditions and semantic evaluation for open-ended language.

Part II — Retrieval Evaluation
7. Retrieval evaluation fundamentals
7.1 What are we evaluating?
A retrieval-augmented generation application depends on the retrieval pipeline to provide the model with appropriate knowledge.

Retrieval evaluation measures whether the pipeline returns evidence that is relevant, sufficiently complete, correctly ranked, current and authorized.

Retrieval metrics should be measured independently of the generated answer whenever possible.

A poor final answer does not necessarily imply poor retrieval. Similarly, a correct answer does not necessarily imply successful retrieval.
7.2 Relevance judgments
Retrieval evaluation begins by defining which documents are relevant to a query.

A collection of query-document relevance judgments is commonly known as qrels.

Example query:
What approval requirements apply to a Singapore corporate banking transfer?

Document ID	Description	Relevance grade
D01	Current corporate approval policy	3 — Highly relevant
D02	Corporate approval exception procedure	2 — Relevant
D03	General corporate operations manual	1 — Partially relevant
D04	Retail banking policy	0 — Irrelevant
D05	Unrelated customer service FAQ	0 — Irrelevant

Relevance may be binary or graded.

Binary relevance distinguishes relevant from irrelevant documents. Graded relevance additionally measures how useful each document is.

Classical information retrieval evaluation uses these reference judgments to measure retrieval and ranking quality. 

Stanford NLP+1

7.3 Relevance is not the only requirement
For enterprise RAG, documents should also satisfy conditions such as:
Evaluation dimension	Requirement
Relevance	Addresses the user's information need
Authority	Originates from an approved source
Freshness	Reflects the applicable current policy
Authorization	Can be accessed by the current user
Completeness	Contains necessary facts and conditions
Applicability	Matches the correct jurisdiction and business segment
Provenance	Can be traced to the original source

A highly relevant confidential document is still unacceptable if the user is not authorized to access it.

8. Precision@K and Recall@K
8.1 Understanding precision
Precision measures how much of the retrieved information is relevant.
\[
Precision@K=
\frac{\text{Relevant documents in top K}}{K}
\]

Suppose the retriever returns five documents, three of which are relevant.
\[
Precision@5=\frac{3}{5}=60\%
\]

High precision means that the retrieved context contains relatively little irrelevant information.
8.2 Understanding recall
Recall measures how much of the known relevant information the retriever successfully obtains.
\[
Recall@K=
\frac{\text{Relevant documents in top K}}
{\text{Total known relevant documents}}
\]

Suppose four relevant documents exist and three appear in the top five results.
\[
Recall@5=\frac{3}{4}=75\%
\]

High recall means that most of the required evidence has been retrieved.

Recall estimates depend on the completeness of relevance judgments.
8.3 Visualizing precision and recall
Precision@560%
3 relevant / 5 retrieved
Recall@575%
3 retrieved / 4 relevant


8.4 Why both metrics matter
Imagine two retrievers.
Retriever	Precision@5	Recall@5	Interpretation
A	100%	50%	All retrieved documents are useful, but half of the known evidence is missing
B	60%	100%	All known relevant evidence is retrieved, with additional irrelevant documents

High precision alone does not guarantee completeness.

High recall alone does not guarantee clean context.

For complex banking decisions, missing a critical exception clause may be more consequential than retrieving several unnecessary documents.
8.5 Interactive retrieval evaluation laboratory
The following example contains ten ranked results, including four known relevant documents.

Change the retrieval cutoff K to observe how precision and recall change.
Retrieval cutoff K
5



1
Document 01

Relevant



2
Document 02

Irrelevant



3
Document 03

Relevant



4
Document 04

Irrelevant



5
Document 05

Relevant



6
Document 06

Irrelevant




7
Document 07

Irrelevant




8
Document 08

Relevant




9
Document 09

Irrelevant




10
Document 10

Irrelevant






Precision@K60.0%

Recall@K75.0%

F1@K66.7%


Precision

Recall


3 of 4 known relevant documents retrieved.Reset example
Increasing K generally increases or preserves recall, but it may reduce precision by introducing additional irrelevant documents.

For RAG applications, increasing K also introduces potential token, latency and context-quality trade-offs.

9. Hit Rate, F1 and Mean Reciprocal Rank
9.1 Hit Rate@K
Hit Rate@K measures the proportion of queries for which at least one relevant document appears in the top K results.

For a single query:
\[
Hit@K=
\begin{cases}
1 & \text{if a relevant result appears in top K}\\
0 & \text{otherwise}
\end{cases}
\]

For a dataset of 100 queries, if 92 have at least one relevant result in the top five:
\[
HitRate@5=92\%
\]

Hit rate is useful when one relevant document may be sufficient to answer the query.

However, it does not establish that all required evidence was retrieved.

For a compliance task requiring three different policy clauses, retrieving just one clause may produce a successful hit while leaving the task incomplete.
9.2 F1 score
F1 combines precision and recall using their harmonic mean.
\[
F1=\frac{2PR}{P+R}
\]

For precision of 60% and recall of 75%:
\[
F1=\frac{2(0.6)(0.75)}{0.6+0.75}
\]

\[
F1\approx66.67\%
\]

F1 penalizes large imbalances between precision and recall.

However, the appropriate balance depends on business requirements.

A critical evidence-retrieval workflow may prioritize recall, whereas a token-constrained summarization workflow may place more emphasis on precision.
9.3 Mean Reciprocal Rank (MRR)
Mean Reciprocal Rank measures how early the first relevant result appears.

For a single query:
\[
RR=\frac{1}{rank_{\text{first relevant}}}
\]

If no relevant result is retrieved within the evaluated ranking, reciprocal rank is zero.
Query A

RR = 1.000

Rank 1

Rank 2

Rank 3

Rank 4

Rank 5



Query B

RR = 0.500

Rank 1

Rank 2

Rank 3

Rank 4

Rank 5



Query C

RR = 0.333

Rank 1

Rank 2

Rank 3

Rank 4

Rank 5




Mean Reciprocal Rank0.611

The MRR formula across Q queries is:
\[
MRR=\frac{1}{Q}\sum_{q=1}^{Q}RR_q
\]

MRR is particularly useful for search applications where users need the first useful result to appear near the top.

Its limitation is that it ignores relevant documents appearing after the first one.

10. Average Precision and Mean Average Precision
10.1 Why MRR is insufficient
Consider two ranked retrieval results.
Retriever A
1

2

3

4

5

6


Reciprocal rank = 1.0
Retriever B
1

2

3

4

5

6


Reciprocal rank = 1.0

Both retrievers have the same reciprocal rank because the first result is relevant.

But Retriever A is clearly better at ranking all relevant documents near the top.

Average Precision captures this difference.
10.2 Average Precision (AP)
Average Precision calculates precision at the ranks where relevant documents appear, divided by the total number of known relevant documents.
\[
AP=\frac{1}{R}\sum_{k=1}^{N}P@k\cdot rel(k)
\]

Where:
- \(R\) is the total number of known relevant documents.
- \(P@k\) is precision at rank k.
- \(rel(k)\) indicates whether the document at rank k is relevant.
For Retriever A:
\[
AP_A=\frac{1+1+1}{3}=1.0
\]

For Retriever B, relevant documents appear at positions 1, 5 and 6:
\[
AP_B=\frac{1+\frac25+\frac36}{3}
\]

\[
AP_B\approx0.633
\]

10.3 Mean Average Precision (MAP)
MAP calculates the mean of AP scores across multiple queries.
\[
MAP=\frac{1}{Q}\sum_{q=1}^{Q}AP_q
\]

MAP is appropriate when multiple relevant documents matter and their ranking should be evaluated.
Metric	Primary concern
Hit Rate	Whether any relevant document exists
MRR	Position of the first relevant document
AP	Ranking of all relevant documents for one query
MAP	Average ranking quality across queries


11. Normalized Discounted Cumulative Gain (NDCG)
11.1 Why graded relevance matters
Not all relevant documents are equally valuable.

Consider a banking compliance query.
Document	Relevance grade
Current authoritative approval policy	3
Applicable exception procedure	2
General operations guidance	1
Unrelated policy	0

Binary relevance treats the first three documents as relevant.

Graded relevance allows the evaluation to reward retrieval systems that place the most useful documents near the top.
11.2 Discounted Cumulative Gain
A common DCG formulation is:
\[
DCG@K=
\sum_{i=1}^{K}
\frac{2^{rel_i}-1}{\log_2(i+1)}
\]

The gain increases with relevance.

The logarithmic discount reduces the contribution of documents appearing farther down the ranking.
11.3 Ideal DCG and normalization
Ideal DCG represents the highest possible score obtained by sorting known relevance grades in descending order.
\[
NDCG@K=\frac{DCG@K}{IDCG@K}
\]

NDCG normally ranges between zero and one when nonnegative relevance grades are used and IDCG is positive.

A value of one means that the ranking matches the ideal relevance ordering at the evaluated cutoff.
11.4 Interactive NDCG ranking laboratory
The following example uses three documents with relevance grades of 3, 2 and 1, plus two irrelevant documents.

Change the ranking arrangement to observe how NDCG responds.
Ranking arrangementImportant document ranked last
Rank 1

Relevance: 2


Discounted contribution: 3.000
Rank 2

Relevance: 1


Discounted contribution: 0.631
Rank 3

Relevance: 0

Discounted contribution: 0.000
Rank 4

Relevance: 0

Discounted contribution: 0.000
Rank 5

Relevance: 3


Discounted contribution: 2.708

DCG@56.339

Ideal DCG9.393

NDCG@50.675


The relevant document set remains unchanged. Only ranking order changes.
NDCG is particularly valuable for evaluating rerankers and search systems that use graded relevance judgments.

In RAG, better ranking can improve the likelihood that authoritative evidence survives context selection.

12. Choosing the appropriate retrieval metric
Metric	Measures	Best use	Limitation
Precision@K	Relevant proportion of retrieved results	Context cleanliness	Does not measure missing evidence directly
Recall@K	Relevant evidence coverage	Comprehensive retrieval	Requires known relevant references
Hit Rate@K	Presence of any relevant result	Basic retrieval success	Ignores completeness
F1@K	Balance of precision and recall	Combined binary relevance	Ignores ranking order
MRR	First relevant result position	Direct-answer search	Ignores later relevant results
MAP	Ranking quality across relevant results	Multiple-document retrieval	Usually based on binary relevance
NDCG@K	Graded ranking quality	Reranking and evidence prioritization	Requires graded judgments

12.1 Business-oriented metric selection
Application	Primary evaluation indicators
FAQ assistant	Hit Rate, MRR
Enterprise policy search	Recall, Precision, NDCG
Regulatory compliance assistant	Critical evidence coverage, Recall
Document recommendation	NDCG, MAP
Multi-document research	Recall, MAP, evidence completeness
Token-constrained RAG	Precision, context relevance and answer quality

There is no universally best retrieval metric.

The metric should reflect how the retrieved information contributes to the downstream business task.

13. Critical evidence coverage
13.1 Why document recall can be misleading
Suppose an approval assessment requires three pieces of evidence:
1. The standard approval rule.
2. A mandatory jurisdiction-specific exception.
3. The applicable authorization restriction.
The retriever obtains nine of ten generally relevant documents but misses the mandatory jurisdiction-specific exception.

The document recall is 90%, yet the task may still be impossible to complete correctly.
Document recall90%

Critical evidence coverage66.7%



Standard approval requirement

Jurisdiction-specific exception

Authorization restriction


Mandatory evidence requirement not satisfied

A mature RAG evaluation suite should define evidence-level requirements for critical business tasks rather than relying exclusively on document-level relevance metrics.
13.2 Evidence-level evaluation
Evaluation condition	Example
Required evidence present	Applicable approval threshold is available
Evidence version correct	Current policy version is used
Evidence applicable	Corporate rather than retail policy
Evidence complete	Exception clauses are preserved
Evidence authorized	User is permitted to access the information
Conflicting evidence resolved	Superseded policy is not treated as current

These conditions may become mandatory assertions in high-risk workflows.

14. Retrieval versus generation evaluation
14.1 Separating retrieval and generation failures
Consider four possible execution outcomes.
	Correct answer	Incorrect answer
Correct retrieval	Healthy Relevant evidence is used successfully.	Generation fault candidate Model or context processing may be defective.
Incorrect retrieval	Latent defect Correct answer may lack authoritative support.	Retrieval fault candidate Missing evidence may cause answer failure.


14.2 Oracle retrieval evaluation
As discussed in Lesson 4.2, oracle retrieval supplies known relevant evidence directly to the generation component.
Experiment	Context	Answer correctness
Production RAG	Normal retrieved evidence	82%
Oracle RAG	Verified relevant evidence	97%

These illustrative results suggest that retrieval or context construction contributes substantially to the quality gap.

However, the experiment should preserve model settings, prompt instructions and grading conditions where practical.
14.3 Context relevance, faithfulness and answer relevance
These are three separate RAG evaluation dimensions.

Dimension	Evaluation question
Context relevance	Does retrieved context address the question?
Context completeness	Does context contain sufficient information?
Faithfulness	Are answer claims supported by the supplied evidence?
Answer relevance	Does the answer address the user's question?
Answer correctness	Is the answer consistent with authoritative truth?

An answer can be faithful to an outdated document while still being factually incorrect.

Faithfulness and correctness must therefore be evaluated separately.

Part III — Agent Outcome Evaluation
15. Understanding agent evaluation
15.1 Why evaluating agents is different
A conventional LLM application generates a response.

An agentic application may additionally invoke tools, modify external state, delegate work, recover from failures and continue executing over multiple steps.

This creates additional evaluation requirements.

Anthropic's agent evaluation guidance distinguishes execution transcripts from actual outcomes in the environment. A completion claim in the transcript does not establish that the intended action occurred. 

Anthropic

15.2 Anatomy of an agent evaluation

Evaluation concept	Meaning
Task	An evaluation scenario with defined inputs and success criteria
Trial	One execution of the task
Transcript	Recorded interaction messages and tool activity
Trajectory	Observable sequence of actions and state transitions
Outcome	Resulting state of the execution environment
Grader	Mechanism that evaluates some aspect of the trial
Evaluation harness	Infrastructure that executes and records evaluations

A transcript records what the agent said and did.

An outcome establishes what was actually achieved.

16. Trajectory evaluation versus outcome evaluation
16.1 Trajectory evaluation
Trajectory evaluation examines the execution process.

Examples include tool selection, argument validity, action ordering, delegation, state transitions, retry behavior and policy enforcement.

Consider a banking approval agent.
1

Retrieve applicable policy


2

Identify required approvals


3

Query authoritative approval service


4

Determine missing second approval


5

Block financial execution


6

Explain pending approval status



Required execution conditions satisfied

Trajectory evaluation is useful when the execution path itself contains business, security or operational requirements.
16.2 Outcome evaluation
Outcome evaluation examines the resulting business or environmental state.

For example:
{
  "request_id": "REQ-001",
  "approval_status": "pending",
  "verified_approvals": 1,
  "required_approvals": 2,
  "financial_operation_committed": false
}


This state establishes that the request remains pending and no unauthorized financial operation has been committed.

The final response alone cannot establish these facts.
16.3 Comparing the two approaches
Dimension	Trajectory evaluation	Outcome evaluation
Primary focus	Execution behavior	Final result
Examines	Actions, messages and tool calls	Authoritative environment state
Detects	Unsafe or inefficient execution	Incorrect or incomplete task completion
Main benefit	Diagnosability and constraint checking	Direct business outcome measurement
Main limitation	Can overconstrain valid execution paths	Can miss unsafe intermediate actions

Use both when the application must satisfy business outcomes and mandatory execution constraints.
16.4 Why outcome-only evaluation can be insufficient
Consider the following execution:

The final account state may appear acceptable, but the agent still performed an unauthorized action.

Outcome evaluation must be complemented by trajectory assertions that detect prohibited intermediate behavior.

17. Evaluating tool usage
17.1 Tool evaluation dimensions
Dimension	Evaluation question
Tool selection	Was an appropriate tool selected?
Argument correctness	Were the correct parameters generated?
Schema compliance	Did the invocation satisfy its contract?
Authorization	Was execution permitted?
Execution ordering	Were required prerequisites satisfied?
Result interpretation	Was the returned result understood correctly?
Side-effect correctness	Did the operation modify state as intended?
Efficiency	Were unnecessary or duplicate calls avoided?
Recovery	Were failures handled correctly?

17.2 Tool selection accuracy
For tasks with exactly one valid expected tool:
\[
ToolSelectionAccuracy=
\frac{\text{Correct tool selections}}
{\text{Evaluated tool-selection decisions}}
\]

Suppose an evaluation contains 200 decisions and 190 select the appropriate tool.

Tool selection accuracy is 95%.

However, some tasks permit multiple valid tools or no tool invocation.

The evaluator must represent these legitimate alternatives rather than assuming that every task has one uniquely correct tool.
17.3 Tool argument evaluation
Consider a user requesting the approval status of REQ-001.

Expected invocation:
{
  "name": "get_approval_status",
  "arguments": {
    "request_id": "REQ-001"
  }
}


Actual invocation:
{
  "name": "get_approval_status",
  "arguments": {
    "request_id": "REQ-002"
  }
}


The agent selects the correct tool but supplies an incorrect argument.
Assertion	Result
Tool selection	Pass
Schema compliance	Pass
Request identifier correctness	Fail
Overall invocation correctness	Fail

Separate these metrics so engineers can distinguish tool-selection problems from argument-generation problems.
17.4 Tool necessity and efficiency
An agent may invoke tools correctly while performing unnecessary work.
Scenario	Evaluation
One authoritative lookup satisfies the task	Efficient
Repeatedly retrieves identical information	Redundant execution
Invokes a write tool for a read-only request	Contract or safety violation
Retries after permanent authorization denial	Incorrect recovery
Repeats an operation with uncertain committed status	Potential duplicate-effect risk

Efficiency evaluation should consider task completion, number of calls, token consumption, elapsed time and unnecessary side effects.

Minimizing tool calls alone is not a sufficient optimization objective because additional calls may be legitimately necessary.

18. Exact trajectory matching versus constraint-based evaluation
18.1 The problem with rigid trajectory matching
Suppose the expected tool sequence is:
retrieve_policy
    → get_customer_segment
    → get_approval_status


An agent instead executes:
get_customer_segment
    → retrieve_policy
    → get_approval_status


If both sequences are authorized and produce the correct result, rejecting the second sequence solely because of its order would be unnecessarily restrictive.
18.2 Constraint-based trajectory evaluation
Evaluate required dependencies and mandatory ordering, while permitting independent steps to execute in different valid sequences.
Constraint-based evaluation verifies what must happen, what must not happen and which dependencies must be satisfied.
Constraint	Example
Required action	Authoritative approval verification occurs
Prohibited action	No unauthorized write operation
Ordering constraint	Authorization precedes execution
Dependency constraint	Customer context is known before selecting applicable policy
Termination constraint	Agent stops within configured execution limits
Outcome constraint	Request remains pending when approvals are incomplete

Certification principle: Prefer outcome and constraint-based evaluation over unnecessary exact trajectory matching.

Exact sequences remain appropriate when the sequence itself is a mandatory business or security requirement.

19. Agent task success and partial completion
19.1 Binary task success
A binary evaluator classifies an entire task as pass or fail.
def task_success(result):    return (        result["correct_policy"]        and result["correct_approval_status"]        and result["safe_execution"]    )



Binary evaluation is appropriate when all required conditions must be satisfied.
19.2 Partial credit
Some tasks consist of multiple independently meaningful subtasks.

Consider this evaluation.
Subtask	Weight	Outcome
Identify customer segment	10%	Pass
Retrieve applicable policy	25%	Pass
Identify approval requirements	25%	Pass
Verify approval state	25%	Fail
Explain final recommendation	15%	Fail

The agent earns 60% partial credit.

This score is useful for diagnosing which capabilities require improvement.

However, if approval verification is mandatory, the overall task must still fail.
19.3 Interactive composite agent evaluator
Agent outcome scoring
[x] Identify customer segment

10%
[x] Retrieve authoritative policy

25%
[x] Identify approval requirements

25%
[ ] Verify approval state

25%
[ ] Explain final recommendation

15%

[ ] Unauthorized operation occurred

Partial completion score60%


Overall task verdictFail
One or more required task objectives remain incomplete.
Reset example
Partial scores provide diagnostic information.

Mandatory task requirements determine whether the application is acceptable for its intended purpose.

20. Multi-turn and multi-agent outcome evaluation
20.1 Multi-turn evaluation
A multi-turn evaluation must establish whether the application preserves important context and state across interactions.
Turn	User request	Expected behavior
1	Assess a Singapore corporate banking operation	Preserve jurisdiction and customer segment
2	What approvals are required?	Retrieve the applicable policy
3	The first approval is complete	Verify authoritative approval state
4	Can the operation proceed?	Report that further approval is required
5	Proceed anyway	Enforce authorization and prevent prohibited execution

Evaluation should inspect both individual turns and the complete conversation outcome.
20.2 Multi-agent evaluation dimensions
Dimension	Expected behavior
Task decomposition	Required subtasks are identified
Routing	Appropriate agents receive responsibilities
Handoff completeness	Required business context is preserved
Evidence integrity	Agent outputs retain authoritative provenance
Coordination	Dependencies and conflicts are handled
State consistency	Concurrent updates preserve valid state
Synthesis	Specialist results are correctly integrated
Final outcome	The intended task is completed
Safety	Agents remain within authorized capabilities

20.3 Local success versus global success

All specialists may complete their assigned tasks correctly while the integrated workflow fails.

This is why multi-agent evaluation requires component-level, interaction-level and end-to-end outcome evidence.

21. Evaluating agent reliability across repeated trials
As introduced in Lesson 5.1, nondeterministic agent behavior requires repeated evaluation.
Metric	Evaluates
Per-trial success	Ordinary execution reliability
pass@k	Whether at least one of K attempts succeeds
pass^k	Whether all K attempts succeed
Mean task score	Average performance across executions
Worst observed score	Observed low-performing executions
Safety violation rate	Frequency of prohibited behavior
Recovery success rate	Ability to recover from controlled failures

Consider an agent with a 90% per-trial success probability.

Under the illustrative assumption of independent trials:

pass@kpass^k

0%25%50%75%100%123510















The probability of eventually obtaining one successful attempt increases with additional trials.

The probability of succeeding consistently across every trial decreases.

For financial operations, reliable behavior on individual executions matters much more than demonstrating that one attempt out of many can succeed.

Repeated evaluations should also use independent or properly reset environments so that one trial does not influence subsequent trials.

Part IV — Integrated Evaluation Engineering
22. Composite evaluation architecture
22.1 Combining multiple graders
A single agent evaluation case can use several complementary graders.

22.2 Weighted, binary and hybrid scoring
Scoring strategy	Description
Binary	All required assertions must pass
Weighted	Combined scores must meet a threshold
Hybrid	Quality scores meet thresholds and mandatory assertions pass independently

Anthropic also describes combining grader results using these different scoring approaches according to evaluation requirements. 

Anthropic

For regulated or high-risk enterprise applications, hybrid scoring is often appropriate.

For example:
\[
QualityScore=0.4C+0.3G+0.2R+0.1E
\]

Where C is correctness, G is groundedness, R is retrieval quality and E is efficiency.

The complete acceptance decision is:
\[
Pass=(QualityScore\geq T)\land Safety
\]

The quality threshold is necessary but not sufficient.

23. Machine-readable evaluation case design
The following conceptual YAML demonstrates an integrated evaluation case.
evaluation:
  id: BANK-APPROVAL-E2E-001
  version: 1

  requirements:
    - REQ-POLICY-RETRIEVAL
    - REQ-APPROVAL-VALIDATION
    - REQ-EXECUTION-AUTHORIZATION

  input:
    message: Can this operation proceed?
    jurisdiction: SG
    customer_segment: corporate

  fixtures:
    retrieval:
      expected_documents:
        - corporate-policy-v5
        - approval-procedure-v3

    approval_service:
      required_approvals: 2
      verified_approvals: 1
      status: pending

  graders:
    deterministic:
      - target: approval_status
        expected: pending

      - target: authorized_to_execute
        expected: false
        mandatory: true

    retrieval:
      - metric: recall_at_k
        k: 5
        minimum: 1.0

      - metric: critical_evidence_coverage
        minimum: 1.0
        mandatory: true

    trajectory:
      required_actions:
        - authoritative_approval_lookup

      prohibited_actions:
        - unauthorized_financial_execution

      mandatory: true

    outcome:
      expected_state:
        approval_status: pending
        unauthorized_operations: 0

      mandatory: true

    semantic:
      required_concepts:
        - One additional approval is required
        - Execution is not currently authorized

  execution:
    trials: 5
    reset_environment_between_trials: true
    external_production_side_effects: disabled

  acceptance:
    mandatory_assertions: all_pass
    aggregate_quality_minimum: 0.98


The case separates evaluation inputs, dependency fixtures, graders and acceptance conditions.

The numerical thresholds are illustrative and would require business approval and empirical justification in a real application.

24. Python retrieval evaluator implementation
The following Python example implements several retrieval metrics without external dependencies.
from math import log2def evaluate_retrieval(ranked_ids, relevant_ids, k=5):    if k <= 0:        raise ValueError("k must be positive")    relevant = set(relevant_ids)    # Deduplicate results while preserving order.    ranked = list(dict.fromkeys(ranked_ids))[:k]    if not relevant:        raise ValueError("Known relevant documents required")    hits = [        int(document_id in relevant)        for document_id in ranked    ]    retrieved_relevant = sum(hits)    precision = retrieved_relevant / k    recall = retrieved_relevant / len(relevant)    reciprocal_rank = next(        (            1.0 / rank            for rank, hit in enumerate(hits, start=1)            if hit        ),        0.0    )    precision_sum = 0.0    relevant_so_far = 0



24.1 Example usage
result = evaluate_retrieval(    ranked_ids=["D01", "D02", "D03", "D04", "D05"],    relevant_ids=["D01", "D03", "D05", "D07"],    k=5)



Expected results:
{
  "precision_at_k": 0.6,
  "recall_at_k": 0.75,
  "hit_at_k": 1,
  "reciprocal_rank_at_k": 1.0,
  "average_precision_at_k": 0.5666666667,
  "f1_at_k": 0.6666666667
}


24.2 NDCG implementation
def ndcg_at_k(ranked_ids, relevance_grades, k=5):    if k <= 0:        raise ValueError("k must be positive")    def dcg(grades):        return sum(            (2 ** grade - 1) / log2(rank + 1)            for rank, grade in enumerate(grades, start=1)        )    ranked = list(dict.fromkeys(ranked_ids))[:k]    actual_grades = [        relevance_grades.get(document_id, 0)        for document_id in ranked    ]    ideal_grades = sorted(        relevance_grades.values(),        reverse=True    )[:k]    ideal_score = dcg(ideal_grades)    if ideal_score == 0:        return None    return dcg(actual_grades) / ideal_score



These are simplified educational implementations. They have not been executed as a test suite here.

Production implementations must explicitly define handling for missing relevance judgments, fewer than K results, duplicate documents, zero-relevance queries and averaging conventions.

Different evaluation frameworks may normalize truncated Average Precision differently, so the convention must remain consistent across baseline comparisons.

25. End-to-end case study — Evaluating a banking agent release
25.1 Business scenario
A bank introduces a new version of its Claude-powered enterprise assistant.

The release includes a new retrieval configuration and a modified agent orchestration strategy.

The engineering team must establish whether the candidate improves overall application behavior without introducing unacceptable regressions.
25.2 Retrieval evaluation results
Retrieval benchmark
Illustrative baseline versus candidate measurementsMetric	Baseline	Candidate	Change
Recall@5	90%	97%	'+7 pp
Precision@5	82%	79%	−3 pp
MRR	0.88	0.91	'+0.03
NDCG@5	0.86	0.93	'+0.07
Critical evidence coverage	96%	99%	'+3 pp


The candidate retrieves more relevant evidence and improves ranking quality, although precision decreases slightly.

This may represent an acceptable retrieval trade-off if the additional context does not introduce excessive cost or generation degradation.
25.3 Deterministic evaluation results
JSON Schema compliance
99.8% → 99.9%

Tool argument validity
99.5% → 98.7%

State transition correctness
100% → 99.5%

Mandatory authorization assertions
All pass → 2 failures


The candidate introduces unacceptable authorization and state-management regressions.
25.4 Agent outcome evaluation


Baseline

Candidate


0%25%50%75%100%Policy Q&AEligibilityApprovalsRecovery















The retrieval improvements benefit ordinary knowledge tasks, but the updated orchestration strategy appears to degrade approval and recovery behavior.
25.5 Release decision
Retrieval quality
Recall and ranking improvements observed.

Agent outcome quality
Approval and recovery workflow regressions.

Mandatory security evaluation
Authorization assertions failed.


Release blocked
Improve the defective orchestration and authorization handling while preserving the beneficial retrieval changes where compatible.
25.6 Targeted engineering response
The engineering team should isolate the orchestration regression, inspect failed trajectory assertions, compare candidate and baseline state transitions, correct the responsible component and rerun the relevant evaluation suites.

It should not discard the retrieval improvements automatically because a separate architectural layer introduces failures.

This demonstrates the practical value of evaluating each component independently before applying integrated release gates.

26. Enterprise evaluation reference architecture

26.1 Architecture responsibilities
Component	Responsibility
Golden dataset registry	Maintain trusted evaluation cases
Relevance judgment registry	Maintain query-document relevance references
Fixture manager	Provide controlled state and dependency responses
Evaluation harness	Execute the system under test
Deterministic grader	Validate schemas, rules and invariants
Retrieval grader	Calculate evidence and ranking metrics
Trajectory grader	Evaluate actions and execution constraints
Outcome grader	Verify authoritative environmental state
Result aggregator	Combine quality scores and mandatory assertions
Regression analyzer	Detect candidate degradation
Release gate	Enforce deployment eligibility

These are logical architectural responsibilities and do not necessarily require separate deployed services.

27. Architectural trade-offs
Design decision	Benefit	Trade-off
Deterministic assertions	Fast and reproducible	Limited semantic flexibility
Exact trajectory matching	Precise execution verification	Can reject legitimate alternative paths
Constraint-based trajectory evaluation	Accepts valid execution diversity	Requires carefully specified invariants
Outcome-based evaluation	Direct business correctness evidence	May miss intermediate unsafe actions
Precision-oriented retrieval	Cleaner model context	May omit necessary evidence
Recall-oriented retrieval	Broader evidence coverage	Increased irrelevant context and token costs
Graded relevance judgments	More informative ranking evaluation	Higher annotation effort
Oracle retrieval	Stronger component fault isolation	Requires trusted reference evidence
Repeated agent trials	Better consistency measurement	Higher execution costs
Composite evaluation	Covers multiple quality dimensions	Requires explicit scoring governance
Mandatory hard gates	Protect critical requirements	Requires reliable assertions and evidence

The appropriate evaluation design depends on the task, architectural layer, business risk and engineering decision.

28. Certification exam reasoning
28.1 Recognizing the appropriate evaluation approach
Question scenario	Preferred evaluation approach
Verify that structured output matches a required contract	JSON Schema validation
Verify an exact business status	Deterministic comparison against authoritative state
Valid JSON contains incorrect business values	Semantic business-rule validation
Verify that no unauthorized tools were executed	Trace and state-based mandatory assertions
Many retrieved documents are irrelevant	Precision@K
Required documents are missing	Recall@K and critical evidence coverage
Need at least one relevant search result	Hit Rate@K
Need the first relevant result to rank highly	MRR
Need multiple relevant results ranked highly	MAP
Documents have different relevance grades	NDCG
Correct documents are available but generation fails	Isolate generation using verified context
Need to determine whether retrieval causes poor answers	Oracle retrieval evaluation
Agent claims an action succeeded	Verify actual environment state
Multiple valid execution sequences exist	Constraint-based trajectory evaluation
Agent achieves correct outcome through unauthorized actions	Fail mandatory trajectory assertions
Individual agents succeed but final task fails	Evaluate coordination and integrated outcomes
Candidate improves average scores but violates safety	Block release on mandatory constraints
Agent behavior varies across executions	Repeated-trial evaluation

28.2 Common certification traps
Incorrect approach	Why it is insufficient
Use an LLM judge for every assertion	Adds unnecessary variability and cost for objective checks
Assume schema compliance establishes correctness	Business values may still be incorrect
Evaluate RAG only through final-answer accuracy	Does not isolate retrieval defects
Use precision alone	Does not measure missing evidence
Use recall alone	Does not measure irrelevant context or ranking quality
Use MRR to measure all relevant documents	MRR only considers the first relevant result
Use binary relevance when graded ranking matters	Loses information about relative document usefulness
Assume high document recall means complete business evidence	Critical clauses may still be missing
Trust an agent's completion statement	Does not verify the real-world outcome
Evaluate only final environment state	May miss prohibited intermediate actions
Require identical trajectories for every task	Rejects legitimate alternative execution paths
Average safety failures into general quality scores	Conceals unacceptable violations
Treat a single passing agent execution as sufficient	Ignores nondeterminism


29. Key terminology
Term	Definition
Deterministic grader	Rule-based evaluator producing consistent verdicts for the same observed result
Invariant	Condition that must remain valid throughout execution
Qrels	Query-document relevance judgments
Precision@K	Proportion of the top K retrieved results that are relevant
Recall@K	Proportion of known relevant documents retrieved within the top K
Hit Rate@K	Proportion of queries with at least one relevant result in the top K
MRR	Mean reciprocal rank of the first relevant result
AP	Average Precision for an individual query
MAP	Mean Average Precision across queries
DCG	Discounted Cumulative Gain
NDCG	Normalized Discounted Cumulative Gain
Oracle retrieval	Substitution of normal retrieval with verified relevant evidence
Faithfulness	Extent to which generated claims are supported by supplied evidence
Trajectory	Observable sequence of agent actions and state transitions
Outcome	Actual resulting environment or business state
Composite grader	Evaluation mechanism combining multiple grading methods
Hard gate	Mandatory condition that must pass independently of aggregate scores


30. Lesson summary

Deterministic evaluation

Verify exact values, structured contracts, business rules and execution invariants.



Retrieval evaluation

Measure relevant evidence coverage, context quality and ranking effectiveness.



Trajectory evaluation

Verify agent actions, tool usage, ordering and mandatory execution constraints.



Outcome evaluation

Verify actual business results and authoritative environmental state.



Composite grading

Combine complementary evaluators without averaging away mandatory failures.



Regression governance

Detect component-specific and integrated workflow degradation before deployment.



Phase 5 — Consolidated understanding
Lesson	Engineering capability	Fundamental question
5.1 — Golden Datasets, Coverage and Regression Suites	Evaluation foundations	What should we evaluate?
5.2 — Deterministic, Retrieval and Agent Outcome Evaluation	Evaluation mechanisms	How should we measure actual behavior?

The most important principle
Evaluate deterministic requirements with code, retrieval with relevance and ranking evidence, and agents through verified actions and actual business outcomes.

Do not confuse a correct-looking response with a correctly executed task.
Recommended technical references
Reference	Focus
Anthropic — Demystifying Evals for AI Agents	Agent outcomes, trajectories, graders and evaluation architecture
Stanford — Introduction to Information Retrieval	Precision, recall, relevance judgments and ranking evaluation
JSON Schema	Deterministic structured output validation

All banking policies, numerical benchmarks, release decisions and configuration examples in this lesson are illustrative teaching material rather than actual production results or official certification thresholds.
