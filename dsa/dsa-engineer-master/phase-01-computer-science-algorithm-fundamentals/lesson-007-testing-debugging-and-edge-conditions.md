# **Lesson 007 — Testing, Debugging & Edge Conditions**

## **01 — Learning objectives and prerequisites**

In Lesson 006, we established a fundamental algorithm engineering methodology: define the problem, derive the search space, construct a correct reference implementation, prove correctness, develop an optimized algorithm and compare their behavior.

Lesson 007 extends that methodology into systematic software validation.

A mathematically correct algorithm can still become an incorrect software implementation because of integer overflow, incorrect loop boundaries, unintended mutation, invalid assumptions, runtime behavior or defects introduced during optimization.

Testing, debugging and correctness verification are therefore essential components of data structures and algorithms engineering, rather than separate activities performed after implementation.

### **1.1 Learning objectives**

By the end of this lesson, you should understand the following engineering disciplines.

| Discipline              | Technical objectives                                        |
| ----------------------- | ----------------------------------------------------------- |
| Software testing        | Test design, test levels, fixtures and reproducibility      |
| Algorithm validation    | Reference oracles, differential and exhaustive testing      |
| Mathematical validation | Properties, invariants and metamorphic relations            |
| Input-domain analysis   | Equivalence partitioning and boundary-value analysis        |
| Randomized testing      | Deterministic seeds, counterexamples and shrinking          |
| Mutation testing        | Fault injection into algorithm implementations              |
| Debugging               | Execution tracing, state inspection and root-cause analysis |
| Numerical correctness   | Overflow, underflow, precision and NaN                      |
| Memory semantics        | Aliasing, shallow copies and unintended mutation            |
| Runtime safety          | Invalid indices, recursion limits and termination defects   |
| C# engineering          | xUnit, checked arithmetic and typed contracts               |
| Python engineering      | unittest, pytest, Hypothesis and runtime assertions         |
| Enterprise engineering  | Financial correctness, regression suites and auditability   |

### **1.2 Prerequisites**

This lesson builds on the preceding foundational topics:

- Formal problem specifications and computational models.
- Mathematical reasoning, complexity analysis and algorithm correctness.
- Loop invariants, preconditions and postconditions.
- Problem decomposition, exhaustive enumeration and reference algorithms.
- Standalone C# and Python programming.

No source code or project from a previous lesson is required.

### **1.3 The engineering lifecycle**

**Formal specification**

Define valid inputs, outputs and constraints.

**Algorithm design**

Select a computational strategy.

**Correctness proof**

Establish mathematical guarantees.

**Software implementation**

Translate the algorithm into executable code.

**Systematic validation**

Exercise normal, boundary and adversarial inputs.

**Debugging and remediation**

Identify and correct implementation defects.

**Regression verification**

Prevent previously discovered defects from returning.

**Performance validation**

Verify resource consumption without sacrificing correctness.

Testing provides empirical evidence about an implementation. A proof establishes a mathematical proposition under explicitly stated assumptions.

A reliable engineering process uses both.

## **02 — Fundamental concepts and terminology**

### **2.1 Error, defect and failure**

These terms describe different stages of a software correctness problem.

| Term       | Definition                                    | Example                                      |
| ---------- | --------------------------------------------- | -------------------------------------------- |
| Error      | Incorrect reasoning or human decision         | Assuming array indices begin at one          |
| Defect     | Incorrect implementation or specification     | Writing `i <= length`                        |
| Failure    | Observable incorrect behavior                 | Array index exception                        |
| Root cause | Underlying reason for the defect              | Misunderstanding exclusive upper bounds      |
| Regression | Previously correct behavior becomes incorrect | Optimization reintroduces an overflow defect |

A defect can exist without producing an observable failure on ordinary inputs.

For example:

```csharp
public static int Add(int a, int b)
{
    return a + b;
}
```

This function behaves as expected for many small integers.

However, if the intended contract is mathematical integer addition, unchecked overflow violates that contract for some inputs.

The defect is present even before a test exposes it.

### **2.2 Verification versus validation**

**Verification:** Does the implementation satisfy its specification?

**Validation:** Does the specification describe the behavior actually required?

Consider a banking reconciliation algorithm that correctly matches transactions having identical monetary amounts.

It may satisfy its technical specification perfectly while violating business requirements because transactions also need matching currencies, settlement references and eligibility conditions.

Verification alone cannot repair an incomplete specification.

### **2.3 Test anatomy**

A test case generally consists of:

\\[ Test=(Input,PreState,Expected,PostCondition) \\]

For a deterministic function:

\\[ f:X\rightarrow Y \\]

a conventional test checks:

\\[ f(x)=y\_{expected} \\]

Example:

```python
def absolute(value):
    return value if value >= 0 else -value


def test_absolute_negative():
    actual = absolute(-5)
    assert actual == 5
```

The test follows the Arrange–Act–Assert pattern.

**Arrange**

Prepare inputs and expected state.

`value = -5`

**Act**

Execute the implementation.

`actual = absolute(value)`

**Assert**

Compare against the contract.

`actual == 5`

### **2.4 Test oracle**

A test oracle determines whether observed behavior is correct.

An oracle can be an independently calculated expected result, a mathematical property, a reference implementation or another authoritative source of expected behavior.

| Oracle type                | Example                                        |
| -------------------------- | ---------------------------------------------- |
| Explicit expected value    | `sum([1,2,3]) == 6`                            |
| Mathematical formula       | Pair count equals \\(n(n-1)/2\\)               |
| Reference implementation   | Exhaustive search                              |
| Independent implementation | Compare two algorithm strategies               |
| Property oracle            | Sorted output is nondecreasing                 |
| Metamorphic oracle         | Sorting a permutation produces the same result |
| Historical oracle          | Replay a previously verified failure case      |
| Domain oracle              | Total ledger debits equal total credits        |

The oracle itself must be trustworthy.

If the expected result is incorrect, a passing test can provide false confidence.

### **2.5 Test levels**

| Level               | Scope                            | DSA example                         |
| ------------------- | -------------------------------- | ----------------------------------- |
| Unit testing        | Individual function or component | Binary search                       |
| Component testing   | Complete data structure          | Heap insertion and removal          |
| Integration testing | Interacting components           | Hash index with transaction storage |
| System testing      | End-to-end application           | Reconciliation workflow             |
| Acceptance testing  | Business requirements            | Settlement eligibility rules        |
| Regression testing  | Previously established behavior  | Duplicate transaction handling      |
| Performance testing | Resource consumption             | Sorting throughput                  |
| Stress testing      | Extreme workloads                | Large or adversarial input arrays   |

### **2.6 Testing techniques**

| Technique                | Primary purpose                                     |
| ------------------------ | --------------------------------------------------- |
| Example-based testing    | Verify explicitly selected cases                    |
| Boundary-value testing   | Exercise transition points                          |
| Equivalence partitioning | Divide inputs into meaningful behavioral classes    |
| Exhaustive testing       | Enumerate every input in a finite domain            |
| Randomized testing       | Explore many generated inputs                       |
| Property-based testing   | Validate general mathematical properties            |
| Differential testing     | Compare multiple implementations                    |
| Metamorphic testing      | Verify relationships between executions             |
| Mutation testing         | Evaluate whether tests detect injected defects      |
| Fuzz testing             | Discover failures using generated or mutated inputs |

These techniques complement one another.

Randomized testing does not eliminate the need for boundary testing, and high coverage does not eliminate the need for a reliable oracle.

### **2.7 Black-box, white-box and gray-box testing**

**Black-box testing** derives tests from the externally visible specification without requiring knowledge of the implementation.

**White-box testing** derives tests from internal control flow, branches, data structures and implementation details.

**Gray-box testing** combines externally visible behavior with selected knowledge of internal architecture.

For binary search:

| Perspective | Test design                                        |
| ----------- | -------------------------------------------------- |
| Black-box   | Existing value must be found                       |
| White-box   | Exercise both left and right boundary updates      |
| Gray-box    | Exercise duplicates around the calculated midpoint |

### **2.8 The central algorithm for this lesson**

We will use **lower-bound binary search** as our principal testing and debugging example.

Given a sorted sequence \\(A\\) and target \\(x\\), return the first index whose value is greater than or equal to \\(x\\).

If no such element exists, return the sequence length.

For example:

```plaintext
A = [10, 20, 20, 20, 40, 60]
x = 20

lower_bound(A, x) = 1
```

Unlike ordinary membership search, lower-bound search has a unique result even when duplicates exist.

This makes it particularly useful for studying:

- Off-by-one errors.
- Empty inputs.
- Duplicate values.
- Search invariants.
- Boundary conditions.
- Differential validation.
- Mutation testing.
- Financial threshold lookup.

We will implement both a linear reference oracle and an optimized binary-search candidate.

## **03 — Mathematical foundations**

### **3.1 Formal problem specification**

Let:

\\[ A=(a_0,a_1,\ldots,a\_{n-1}) \\]

be a finite sequence of integers satisfying:

\\[ \forall i\in[0,n-2],\quad a_i\le a\_{i+1} \\]

The required result is:

\\[ p=\min\left( \\{i:0\le i\<n\land a_i\ge x\\} \cup\\{n\\} \right) \\]

The inclusion of \\(n\\) guarantees that a result exists even when no element satisfies the predicate.

The complete postcondition is:

\\[ 0\le p\le n \\]

\\[ \forall i\<p,\quad a_i\<x \\]

\\[ \forall i\ge p,\ i\<n,\quad a_i\ge x \\]

Together, these properties uniquely identify the correct result.

### **3.2 Partition property**

The returned index divides the sequence into two regions.

For \\(x=20\\), every element before index 1 is strictly smaller than the target.

Every element from index 1 onward is greater than or equal to the target.

This partition property is stronger than simply checking that the returned element equals the target.

### **3.3 Preconditions and postconditions**

Using Hoare logic:

\\[ \\{P\\}\ C\ \\{Q\\} \\]

where:

- \\(P\\) is the precondition.
- \\(C\\) is the implementation.
- \\(Q\\) is the postcondition.

For lower-bound search:

\\[ \\{Sorted(A)\\} \\]

\\[ p:=LowerBound(A,x) \\]

\\[ \\{Partition(A,x,p)\\} \\]

A test generator must respect the precondition unless it is deliberately testing invalid-input handling.

Generating unsorted arrays and expecting ordinary binary search to return correct results would be testing outside its specified domain.

### **3.4 Equivalence partitioning**

Let \\(D\\) denote the input domain.

We divide it into meaningful behavioral classes:

\\[ D=D_1\cup D_2\cup\cdots\cup D_k \\]

Ideally, for a disjoint partition:

\\[ D_i\cap D_j=\emptyset \quad\text{for }i\ne j \\]

For a fixed nonempty sorted array, target values can be classified into the following disjoint groups.

| Partition | Target relationship                           |
| --------- | --------------------------------------------- |
| \\(D_1\\) | Smaller than the minimum                      |
| \\(D_2\\) | Equal to a value occurring once               |
| \\(D_3\\) | Equal to a duplicated value                   |
| \\(D_4\\) | Strictly between two distinct adjacent values |
| \\(D_5\\) | Greater than the maximum                      |

The empty-array case is handled separately.

Testing one representative from each partition can improve coverage, but does not prove that every input in that partition behaves correctly.

### **3.5 Boundary-value analysis**

Defects frequently occur where a predicate changes truth value.

For the predicate:

\\[ P(x)\equiv x\ge b \\]

important integer test values are:

\\[ b-1,\quad b,\quad b+1 \\]

For a sequence of length \\(n\\), important positions include:

\\[ 0,\quad 1,\quad n-1,\quad n \\]

The value \\(n\\) is a valid lower-bound result but is not a valid array index.

This distinction is critical.

For fixed-width integers, boundary generation must itself avoid overflow. Computing `int.MaxValue + 1` as an `int` does not generate the intended mathematical boundary.

### **3.6 Combinatorial test-space explosion**

Suppose a function accepts arrays of length \\(n\\), where each element belongs to a domain containing \\(m\\) possible values.

The number of unrestricted arrays is:

\\[ m^n \\]

If lengths range from zero through \\(N\\):

\\[ C=\sum\_{n=0}^{N}m^n \\]

For \\(m>1\\):

\\[ C=\frac{m^{N+1}-1}{m-1} \\]

However, lower-bound search requires sorted arrays.

The number of nondecreasing sequences of length \\(n\\) drawn from \\(m\\) distinct values is:

\\[ \binom{m+n-1}{n} \\]

This follows from the stars-and-bars counting method.

Instead of generating every permutation and sorting it, we can directly generate combinations with replacement.

For:

\\[ m=5,\quad N=6 \\]

the total number of sorted sequences is:

\\[ \sum\_{n=0}^{6}\binom{4+n}{n} =\binom{11}{6} =462 \\]

If we test nine different targets:

\\[ 462\times9=4158 \\]

This is a complete exhaustive test over the chosen finite domain.

### **3.7 Interactive exhaustive test-space calculator**

### **Exhaustive testing domain explorer**

Distinct input values: 5Maximum array length: 6Target values: 9

Unrestricted test cases

# **175,779**

Sorted-domain test cases

# **4,158**

Reduction from respecting the sorted-input precondition

# **97.63%**

The lesson is not merely to generate more tests. It is to model the valid input domain mathematically.

### **3.8 Randomized testing probability**

Suppose an independently generated test exposes a particular defect with probability \\(p\\).

The probability that one test misses the defect is:

\\[ 1-p \\]

After \\(N\\) independent tests:

\\[ P(\text{miss all})=(1-p)^N \\]

Therefore:

\\[ P(\text{detect})=1-(1-p)^N \\]

To achieve a detection probability of at least \\(c\\):

\\[ N\ge \frac{\ln(1-c)}{\ln(1-p)} \\]

For a defect triggered by one in every thousand independently sampled inputs:

\\[ p=0.001 \\]

To achieve a 99% detection probability:

\\[ N\ge4603 \\]

### **Randomized defect-detection probability**

Assumed defect-trigger frequency1 in 1,000Independent trials: 1,000

# **63.230%**

Assumes independent samples and a fixed trigger probability. Real test generators may violate these assumptions.

A million random tests are not necessarily useful if the generator never produces the input pattern that triggers a defect.

### **3.9 Metamorphic relations**

A metamorphic relation describes how outputs should relate when inputs undergo a valid transformation.

Let:

\\[ y=f(x) \\]

and:

\\[ x'=T(x) \\]

A metamorphic relation specifies:

\\[ R(x,y,x',f(x')) \\]

For lower-bound search, several useful relations exist.

**Translation invariance**

For any integer \\(c\\), provided the arithmetic remains representable:

\\[ LB(A+c,x+c)=LB(A,x) \\]

**Positive scaling invariance**

For any positive integer \\(c\\):

\\[ LB(cA,cx)=LB(A,x) \\]

**Target monotonicity**

\\[ x_1\le x_2 \Rightarrow LB(A,x_1)\le LB(A,x_2) \\]

**Permutation followed by sorting**

For any permutation \\(\pi\\):

\\[ LB(sort(\pi(A)),x)=LB(A,x) \\]

Arbitrary permutation alone is not valid because it can violate the sorted-input precondition.

**Uniform duplication**

If every element is repeated \\(r\\) times:

\\[ LB(RepeatEach(A,r),x)=r\cdot LB(A,x) \\]

These relations allow us to validate executions without manually calculating every expected result.

### **3.10 Mutation score**

Mutation testing deliberately introduces small defects into an implementation.

Let:

- \\(M\\): total generated mutants.
- \\(E\\): equivalent mutants.
- \\(K\\): mutants detected by the test suite.

The mutation score is:

\\[ MutationScore= \frac{K}{M-E}\times100\\% \\]

Equivalent mutants are implementations whose observable behavior is identical to the original over the specified domain.

Identifying equivalence is generally difficult.

A surviving mutant is evidence that the current test suite did not distinguish that mutant from the original. It is not automatically proof of a missing test because the mutant may be equivalent.

### **3.11 False-positive and false-negative outcomes**

Define a positive test outcome as reporting a defect.

| Actual implementation | Test passes    | Test reports failure |
| --------------------- | -------------- | -------------------- |
| Correct               | True negative  | False positive       |
| Defective             | False negative | True positive        |

False positives can arise from incorrect expected values, flaky timing assertions or invalid test inputs.

False negatives can arise from weak assertions, insufficient coverage or correlated defects between the implementation and oracle.

## **04 — Internal architecture and memory layout**

### **4.1 Anatomy of an algorithm testing system**

A comprehensive algorithm validation system separates test generation, execution, correctness evaluation and failure preservation.

\#chatgpt-mermaid-\_r_apj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_apj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_apj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_apj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_apj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_apj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_apj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_apj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_apj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_apj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_apj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_apj\_ p{margin:0;}#chatgpt-mermaid-\_r_apj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_apj\_ .label text,#chatgpt-mermaid-\_r_apj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apj\_ .node rect,#chatgpt-mermaid-\_r_apj\_ .node circle,#chatgpt-mermaid-\_r_apj\_ .node ellipse,#chatgpt-mermaid-\_r_apj\_ .node polygon,#chatgpt-mermaid-\_r_apj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_apj\_ .rough-node .label text,#chatgpt-mermaid-\_r_apj\_ .node .label text,#chatgpt-mermaid-\_r_apj\_ .image-shape .label,#chatgpt-mermaid-\_r_apj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_apj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_apj\_ .rough-node .label,#chatgpt-mermaid-\_r_apj\_ .node .label,#chatgpt-mermaid-\_r_apj\_ .image-shape .label,#chatgpt-mermaid-\_r_apj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_apj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_apj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_apj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_apj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_apj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_apj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_apj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_apj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_apj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_apj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_apj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_apj\_ .icon-shape,#chatgpt-mermaid-\_r_apj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_apj\_ .icon-shape p,#chatgpt-mermaid-\_r_apj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_apj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_apj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_apj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_apj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_apj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_apj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_apj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_apj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_apj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_apj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_apj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_apj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_apj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_apj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_apj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_apj\_ .node rect,#chatgpt-mermaid-\_r_apj\_ .node circle,#chatgpt-mermaid-\_r_apj\_ .node ellipse,#chatgpt-mermaid-\_r_apj\_ .node polygon,#chatgpt-mermaid-\_r_apj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_apj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_apj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_apj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_apj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_apj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Formal specificationTest-domain modelDeterministic fixturesExhaustive generatorRandomized generatorAdversarial generatorTest runnerReference implementationCandidate implementationOracle and propertyvalidationCorrect behavior?Record successCapture counterexampleShrink failing inputPersistent regression corpusYesNo

The important architectural principle is separation of responsibilities.

The test generator should not determine correctness. The implementation under test should not generate its own expected result. The oracle should be sufficiently independent of the candidate implementation.

### **4.2 Test-case representation**

A structured test case can contain:

```plaintext
TestCase
├── case_id
├── algorithm
├── input
│   ├── values
│   └── target
├── expected
│   ├── result
│   └── expected_exception
├── properties
├── random_seed
└── provenance
```

For production failure reproduction, additional information may include runtime version, operating system, application version, configuration, execution trace and input-generation parameters.

A seed alone is not always sufficient for long-term reproduction because generators and their implementations can change.

### **4.3 C# array memory representation**

Consider:

```csharp
int[] values = { 10, 20, 20, 40 };
int[] alias = values;
```

Both variables reference the same array object.

The array contains contiguous 32-bit integer elements, along with runtime-managed object metadata.

The exact header size and alignment depend on runtime implementation and architecture.

Executing:

```csharp
alias[0] = 999;
```

also changes `values[0]`.

This is aliasing.

To create an independent array:

```csharp
int[] copy = (int[])values.Clone();
```

For an array of primitive integers, this copies the elements into independent storage.

For an array of reference types, cloning the array copies references rather than recursively cloning referenced objects.

### **4.4 Python list memory representation**

```python
values = [10, 20, 20, 40]
alias = values
```

Conceptually, a CPython list contains references to Python objects.

The diagram illustrates possible sharing of immutable integer objects; object identity and integer caching should not be treated as portable language guarantees.

A shallow copy:

```python
copy = values.copy()
```

creates a separate list containing references to the same elements.

For immutable integers, this is sufficient to isolate ordinary element replacement.

For nested mutable objects, it is not.

```python
original = [[1, 2], [3, 4]]

copy = original.copy()

copy[0].append(999)

print(original)
```

Output:

```plaintext
[[1, 2, 999], [3, 4]]
```

### **4.5 Testing unintended mutation**

An algorithm with a read-only input contract must preserve the original input.

Python:

```python
before = values.copy()

result = lower_bound(values, target)

assert values == before
```

C#:

```csharp
int[] before = (int[])values.Clone();

int result = LowerBound(values, target);

Assert.Equal(before, values);
```

For nested mutable structures, use an appropriate deep snapshot or structural serialization.

An equality check against a second alias is insufficient:

```python
before = values

algorithm(values)

assert before == values
```

Both names may refer to the same modified object.

The test can pass even when the algorithm violates its contract.

### **4.6 Debugging execution state**

For iterative algorithms, the debugger primarily observes:

| State component | Lower-bound example               |
| --------------- | --------------------------------- |
| Input           | Sorted sequence and target        |
| Local variables | `lo`, `hi`, `mid`                 |
| Control state   | Current branch or instruction     |
| Loop invariant  | Valid candidate interval          |
| Output          | Returned partition index          |
| Side effects    | Input mutation or external writes |

For recursive algorithms, debugging also requires examining stack frames, parameters, return addresses, local state and recursion depth.

### **4.7 Recursion stack failure**

Consider a defective recursive binary search:

```python
def broken_search(values, target, lo, hi):
    if lo >= hi:
        return lo

    mid = (lo + hi) // 2

    if values[mid] < target:
        return broken_search(
            values, target, mid, hi
        )

    return broken_search(
        values, target, lo, mid
    )
```

The first recursive branch passes `mid` instead of `mid + 1`.

When:

\\[ hi-lo=1 \\]

we have:

\\[ mid=lo \\]

The recursive call receives the same interval.

Python will ordinarily raise `RecursionError` when its recursion limit is exceeded.

In .NET, stack overflow can terminate the process. It should not be treated as an ordinary recoverable exception.

Increasing the recursion limit does not correct a missing progress guarantee.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Linear reference oracle**

The simplest lower-bound algorithm scans the sequence from left to right.

```plaintext
LOWER-BOUND-LINEAR(A, x)

    FOR i FROM 0 TO LENGTH(A) - 1:

        IF A[i] >= x:

            RETURN i

    RETURN LENGTH(A)
```

This implementation is intentionally simple.

Its purpose is to provide an independently understandable reference against which the optimized implementation can be tested.

### **5.2 Optimized binary-search candidate**

```plaintext
LOWER-BOUND(A, x)

    lo ← 0
    hi ← LENGTH(A)

    WHILE lo < hi:

        mid ← lo + FLOOR((hi - lo) / 2)

        IF A[mid] < x:

            lo ← mid + 1

        ELSE:

            hi ← mid

    RETURN lo
```

The active element interval is half-open:

\\[ [lo,hi) \\]

The possible result index lies in the closed interval:

\\[ [lo,hi] \\]

These are related but distinct concepts.

The returned index can equal the original sequence length.

### **5.3 Control-flow diagram**

Invalid or unsupported diagram

```
flowchart TD
    A[lo = 0, hi = n] --> B{lo below hi?}
    B -->|No| H[Return lo]
    B -->|Yes| C[Calculate midpoint]
    C --> D{A[mid] below target?}
    D -->|Yes| E[lo = mid + 1]
    D -->|No| F[hi = mid]
    E --> G[Verify interval shrank]
    F --> G
    G --> B
```

### **5.4 Interactive execution debugger**

The following simulator exposes every search state. It also allows you to introduce common binary-search defects and observe their consequences.

### **Binary-search debugger and defect simulator**

Target value20 — duplicated valueImplementationCorrect implementation

lo

# **0**

hi

# **6**

mid

# **3**

20 compared with 20

Update hi to 3.

PreviousStep forwardReset

### **5.5 Mutation operators**

Mutation testing introduces controlled changes to the implementation.

| Mutant | Original       | Mutated behavior |
| ------ | -------------- | ---------------- |
| M1     | `A[mid] < x`   | `A[mid] <= x`    |
| M2     | `hi = n`       | `hi = n - 1`     |
| M3     | `lo = mid + 1` | `lo = mid`       |
| M4     | `hi = mid`     | `hi = mid - 1`   |

Each mutant represents a different defect class.

M1 changes the lower-bound contract into an upper-bound-like search. M2 incorrectly removes a possible result boundary. M3 can violate termination. M4 can discard the correct result.

### **5.6 Debugging methodology**

A systematic debugging workflow is:

\#chatgpt-mermaid-\_r_asr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_asr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_asr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_asr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_asr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_asr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_asr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_asr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_asr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_asr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_asr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_asr\_ p{margin:0;}#chatgpt-mermaid-\_r_asr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asr\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asr\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_asr\_ .label text,#chatgpt-mermaid-\_r_asr\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asr\_ .node rect,#chatgpt-mermaid-\_r_asr\_ .node circle,#chatgpt-mermaid-\_r_asr\_ .node ellipse,#chatgpt-mermaid-\_r_asr\_ .node polygon,#chatgpt-mermaid-\_r_asr\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_asr\_ .rough-node .label text,#chatgpt-mermaid-\_r_asr\_ .node .label text,#chatgpt-mermaid-\_r_asr\_ .image-shape .label,#chatgpt-mermaid-\_r_asr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_asr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_asr\_ .rough-node .label,#chatgpt-mermaid-\_r_asr\_ .node .label,#chatgpt-mermaid-\_r_asr\_ .image-shape .label,#chatgpt-mermaid-\_r_asr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_asr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_asr\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asr\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asr\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_asr\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_asr\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_asr\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_asr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_asr\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_asr\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_asr\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asr\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_asr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_asr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_asr\_ .icon-shape,#chatgpt-mermaid-\_r_asr\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_asr\_ .icon-shape p,#chatgpt-mermaid-\_r_asr\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_asr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_asr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_asr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_asr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_asr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_asr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_asr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_asr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_asr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_asr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_asr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_asr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_asr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_asr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_asr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_asr\_ .node rect,#chatgpt-mermaid-\_r_asr\_ .node circle,#chatgpt-mermaid-\_r_asr\_ .node ellipse,#chatgpt-mermaid-\_r_asr\_ .node polygon,#chatgpt-mermaid-\_r_asr\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_asr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_asr\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_asr\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_asr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_asr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Observe failureCapture exact input andenvironmentReproduce deterministicallyMinimize failing inputIdentify first invariantviolationLocate root causeCorrect implementationAdd regression caseRun complete validation suiteRecheck performance

The most useful debugging question is often not:

> Why is the final result incorrect?

It is:

> At which state transition did the implementation first stop satisfying its invariant?

## **06 — Step-by-step worked examples**

### **6.1 Correct execution with duplicates**

Input:

\\[ A=[10,20,20,20,40,60],\quad x=20 \\]

| Step | lo | hi | mid | A[mid] | Transition |
| ---- | -- | -- | --- | ------ | ---------- |
| 1    | 0  | 6  | 3   | 20     | `hi = 3`   |
| 2    | 0  | 3  | 1   | 20     | `hi = 1`   |
| 3    | 0  | 1  | 0   | 10     | `lo = 1`   |
| Exit | 1  | 1  | —   | —      | Return 1   |

The algorithm continues searching leftward when it encounters a value equal to the target.

This is necessary to find the first occurrence.

### **6.2 Target greater than every element**

Input:

```plaintext
A = [10, 20, 40]
x = 100
```

| Step | lo | hi | mid | Value | Transition |
| ---- | -- | -- | --- | ----- | ---------- |
| 1    | 0  | 3  | 1   | 20    | `lo = 2`   |
| 2    | 2  | 3  | 2   | 40    | `lo = 3`   |
| Exit | 3  | 3  | —   | —     | Return 3   |

The result is a valid insertion position.

It must not be dereferenced without checking:

```python
if index < len(values):
    value = values[index]
```

### **6.3 Empty input**

```plaintext
A = []
x = 20
```

Initial state:

\\[ lo=0,\quad hi=0 \\]

The loop condition is false.

The algorithm returns zero without reading any element.

No special-case branch is necessary.

### **6.4 Comparison mutation**

Incorrect predicate:

```python
if values[mid] <= target:
```

Input:

```plaintext
A = [20]
x = 20
```

| Variable | Value |
| -------- | ----- |
| lo       | 0     |
| hi       | 1     |
| mid      | 0     |
| A[mid]   | 20    |

The mutated predicate is true, so:

\\[ lo=1 \\]

The implementation returns 1 instead of 0.

This one-element counterexample is sufficient to distinguish lower-bound from upper-bound semantics.

### **6.5 Nontermination mutation**

Incorrect update:

```python
lo = mid
```

Input:

```plaintext
A = [10]
x = 20
```

| Iteration | lo | hi | mid | New lo |
| --------- | -- | -- | --- | ------ |
| 1         | 0  | 1  | 0   | 0      |
| 2         | 0  | 1  | 0   | 0      |
| 3         | 0  | 1  | 0   | 0      |

The state never changes.

A useful debugging assertion is:

```python
old_width = hi - lo

# Execute one search iteration.

assert hi - lo < old_width
```

This detects the violated progress property immediately rather than waiting for an external timeout.

### **6.6 Counterexample shrinking**

Suppose a randomized test discovers that the comparison mutant fails for:

```plaintext
[-20, -5, 0, 7, 7, 7, 10, 15, 30]
target = 7
```

The input can be reduced while preserving the failure.

[-20, -5, 0, 7, 7, 7, 10, 15, 30]

Original failing input

[0, 7, 7, 7, 10]

Remove irrelevant outer values

[7, 7]

Remove unrelated values

[7]

Minimal one-element failure

[0], target = 0

Normalize values while preserving equality

Shrinking reduces debugging complexity.

It does not necessarily find a globally minimal counterexample. Most practical shrinkers use heuristics or structured reduction strategies.

### **6.7 Edge-condition catalogue**

| Input                | Target | Expected |
| -------------------- | ------ | -------- |
| `[]`                 | 0      | 0        |
| `[5]`                | 4      | 0        |
| `[5]`                | 5      | 0        |
| `[5]`                | 6      | 1        |
| `[5,5,5]`            | 5      | 0        |
| `[-10,-5,0]`         | −5     | 1        |
| `[1,3,5]`            | 4      | 2        |
| `[1,3,5]`            | 6      | 3        |
| `[INT_MIN, INT_MAX]` | 0      | 1        |

The important principle is to test transitions rather than only representative ordinary values.

### **6.8 Floating-point precision**

Consider:

```python
print(0.1 + 0.2 == 0.3)
```

Output:

```plaintext
False
```

Binary floating-point cannot exactly represent many finite decimal fractions.

For floating-point algorithm validation, a tolerance-based comparison may be appropriate:

\\[ |a-b| \le \max( \epsilon\_{abs}, \epsilon\_{rel}\max(|a|,|b|) ) \\]

Python:

```python
import math

assert math.isclose(
    0.1 + 0.2,
    0.3,
    rel_tol=1e-9,
    abs_tol=1e-12
)
```

Tolerance values must be derived from the numerical error budget and problem specification.

They should not be chosen merely to make failing tests pass.

### **6.9 NaN and ordering defects**

IEEE floating-point NaN does not behave like an ordinary ordered number.

```python
x = float("nan")

print(x == x)
print(x < 10)
print(x >= 10)
```

Output:

```plaintext
False
False
False
```

The lower-bound algorithm depends on a monotonic comparison predicate.

NaN can invalidate that assumption.

A floating-point search contract must either reject NaN or define a consistent total-order comparator and use it throughout sorting and searching.

### **6.10 Integer overflow and underflow**

For signed 32-bit integers:

\\[ -2^{31}\le x\le2^{31}-1 \\]

| Expression    | Mathematical result | Unchecked Int32 result |
| ------------- | ------------------- | ---------------------- |
| `INT_MAX + 1` | 2,147,483,648       | −2,147,483,648         |
| `INT_MIN - 1` | −2,147,483,649      | 2,147,483,647          |

In C#:

```csharp
int maximum = int.MaxValue;

int wrapped = unchecked(maximum + 1);

int validated = checked(maximum + 1);
```

The final statement throws `OverflowException`.

Another important defect:

```csharp
int result = Math.Abs(int.MinValue);
```

The mathematical result is not representable as `int`, so `Math.Abs` throws.

A safe widened calculation is:

```csharp
long result = Math.Abs((long)int.MinValue);
```

### **6.11 Midpoint overflow**

Incorrect fixed-width calculation:

```csharp
int mid = (lo + hi) / 2;
```

Suppose:

\\[ lo=2,000,000,000 \\]

\\[ hi=2,100,000,000 \\]

The sum exceeds the signed 32-bit maximum.

Use:

```csharp
int mid = lo + (hi - lo) / 2;
```

Under the binary-search invariant:

\\[ 0\le lo\le hi\le INT\_{MAX} \\]

both the subtraction and final addition remain representable.

This is a useful example of deriving arithmetic safety from a loop invariant.

## **07 — Correctness proofs and invariants**

### **7.1 Linear oracle correctness**

Define:

\\[ P(i)\equiv A[i]\ge x \\]

The linear oracle examines indices in increasing order.

Its loop invariant before examining index \\(i\\) is:

\\[ \forall j\<i,\quad A[j]\<x \\]

If \\(A[i]\ge x\\), then \\(i\\) is the smallest qualifying index.

If the loop completes without finding a qualifying element:

\\[ \forall j\<n,\quad A[j]\<x \\]

Returning \\(n\\) satisfies the specification.

This establishes correctness of the reference oracle.

### **7.2 Binary-search invariant**

At the beginning of every iteration:

\\[ 0\le lo\le hi\le n \\]

\\[ \forall i\<lo,\quad A[i]\<x \\]

\\[ \forall i\ge hi,\ i\<n,\quad A[i]\ge x \\]

Equivalently, if \\(p^\*\\) denotes the true lower bound:

\\[ p^\*\in[lo,hi] \\]

### **7.3 Initialization**

Initially:

\\[ lo=0,\quad hi=n \\]

Both classified regions are empty.

The invariant therefore holds vacuously.

### **7.4 Maintenance: rightward movement**

Suppose:

\\[ A[mid]\<x \\]

Because the array is sorted:

\\[ \forall i\le mid,\quad A[i]\le A[mid]\<x \\]

Consequently, no index at or before `mid` can be the lower bound.

The update:

\\[ lo'=mid+1 \\]

preserves the invariant.

### **7.5 Maintenance: leftward movement**

Suppose:

\\[ A[mid]\ge x \\]

Sortedness implies:

\\[ \forall i\ge mid,\quad A[i]\ge A[mid]\ge x \\]

The lower bound cannot be greater than `mid`.

Therefore:

\\[ hi'=mid \\]

preserves the invariant.

### **7.6 Termination proof**

Define the ranking function:

\\[ V=hi-lo \\]

During an active iteration:

\\[ V>0 \\]

The midpoint satisfies:

\\[ lo\le mid\<hi \\]

For the right branch:

\\[ V'=hi-(mid+1)\<V \\]

For the left branch:

\\[ V'=mid-lo\<V \\]

Thus:

\\[ 0\le V'\<V \\]

The ranking function is a nonnegative integer that strictly decreases.

The algorithm must terminate.

### **7.7 Exit correctness**

At termination:

\\[ lo=hi=p \\]

The invariant establishes:

\\[ \forall i\<p,\quad A[i]\<x \\]

and:

\\[ \forall i\ge p,\ i\<n,\quad A[i]\ge x \\]

These are precisely the required postconditions.

Therefore:

\\[ \boxed{LowerBound(A,x)=p^\*} \\]

### **7.8 Proving the metamorphic properties**

For translation by \\(c\\):

\\[ a_i\<x \iff a_i+c\<x+c \\]

The partition boundary remains unchanged.

For multiplication by positive \\(c\\):

\\[ a_i\<x \iff ca_i\<cx \\]

The boundary again remains unchanged.

Negative scaling reverses ordering and therefore does not satisfy the same relation.

For uniform duplication by factor \\(r\\), each original element smaller than the target contributes exactly \\(r\\) smaller elements.

Therefore:

\\[ LB(RepeatEach(A,r),x)=rLB(A,x) \\]

These are mathematically justified test properties, not arbitrary patterns observed from examples.

### **7.9 Runtime invariant verification**

The full invariant can be checked directly:

```python
def verify_invariant(values, target, lo, hi):

    assert 0 <= lo <= hi <= len(values)

    assert all(
        value < target
        for value in values[:lo]
    )

    assert all(
        value >= target
        for value in values[hi:]
    )
```

However, this validation scans parts of the array.

Adding it to every binary-search iteration changes the execution cost.

Under a trusted sortedness precondition, boundary checks are sufficient to verify the classified regions:

```python
assert 0 <= lo <= hi <= len(values)

assert lo == 0 or values[lo - 1] < target

assert hi == len(values) or values[hi] >= target
```

These checks require constant time per iteration.

### **7.10 Proof versus empirical validation**

| Mathematical proof                                    | Software testing                                  |
| ----------------------------------------------------- | ------------------------------------------------- |
| Covers all inputs satisfying assumptions              | Covers executed inputs                            |
| Reasons about abstract semantics                      | Exercises actual implementation                   |
| Can establish termination                             | Can detect observed termination failures          |
| Depends on a correct formal model                     | Depends on correct oracles and test generation    |
| Does not automatically detect implementation mistakes | Can expose overflow, aliasing and runtime defects |

A proof of the abstract binary-search algorithm does not automatically prove that every C# or Python implementation faithfully realizes it.

## **08 — Time and space complexity**

### **8.1 Linear oracle**

The reference implementation performs at most \\(n\\) element comparisons.

\\[ T\_{worst}(n)=\Theta(n) \\]

\\[ T\_{best}(n)=\Theta(1) \\]

Auxiliary space:

\\[ S(n)=\Theta(1) \\]

### **8.2 Binary-search complexity**

At each iteration:

\\[ V'\le\left\lfloor\frac V2\right\rfloor \\]

After \\(k\\) iterations:

\\[ V_k\le\left\lfloor\frac n{2^k}\right\rfloor \\]

The exact worst-case number of iterations for this implementation is:

\\[ \boxed{\lceil\log_2(n+1)\rceil} \\]

Therefore:

\\[ T(n)=\Theta(\log(n+1)) \\]

Auxiliary space:

\\[ S(n)=\Theta(1) \\]

| Array length | Worst-case linear comparisons | Worst-case binary comparisons |
| ------------ | ----------------------------- | ----------------------------- |
| 10           | 10                            | 4                             |
| 100          | 100                           | 7                             |
| 1,000        | 1,000                         | 10                            |
| 10,000       | 10,000                        | 14                            |
| 100,000      | 100,000                       | 17                            |
| 1,000,000    | 1,000,000                     | 20                            |

Linear searchBinary search

03006009001.2K10501002505001,000

### **8.3 Testing complexity**

Suppose a differential test suite contains \\(N\\) cases, each with an array of length at most \\(n\\).

Each case executes:

- Linear oracle: \\(O(n)\\).
- Binary candidate: \\(O(\log n)\\).
- Full postcondition validation: \\(O(n)\\).

Total:

\\[ T\_{suite}(N,n)=O(Nn) \\]

The oracle can dominate the test-suite runtime even though the production algorithm is logarithmic.

This is acceptable for bounded validation domains.

### **8.4 Exhaustive sorted-domain testing**

For \\(m\\) distinct possible element values, maximum array length \\(N\\) and \\(t\\) targets:

\\[ C=t\binom{m+N}{N} \\]

Using a linear oracle:

\\[ T=O\left( tN\binom{m+N}{N} \right) \\]

This demonstrates that exhaustive testing itself is an algorithmic search problem.

Its feasibility must be analyzed.

### **8.5 Mutation testing complexity**

If there are \\(M\\) mutants and the complete suite costs \\(T\_{suite}\\):

\\[ T\_{mutation}=O(MT\_{suite}) \\]

Early termination after the first detected failure can reduce actual work.

Parallel mutant execution can reduce wall-clock duration but does not eliminate the total computational cost.

### **8.6 Instrumentation overhead**

| Validation mechanism                       | Search cost                          |
| ------------------------------------------ | ------------------------------------ |
| Uninstrumented binary search               | \\(O(\log n)\\)                      |
| Constant-time invariant checks             | \\(O(\log n)\\)                      |
| Full-array invariant checks each iteration | \\(O(n\log n)\\)                     |
| Input snapshot before search               | \\(O(n)\\)                           |
| Sortedness validation before search        | \\(O(n)\\)                           |
| Store every search state                   | \\(O(\log n)\\) time and trace space |

An important API design decision is whether sortedness is a caller-guaranteed precondition or a property validated by the search function.

A function that verifies the entire input on every invocation cannot provide logarithmic end-to-end runtime.

## **09 — Implementation from scratch in C#**

### **9.1 Implementation architecture**

We will create a standalone .NET example containing:

- Linear reference oracle.
- Optimized lower-bound search.
- Instrumented search with invariant verification.
- Explicit null and sortedness validation.
- Deterministic and randomized xUnit tests.
- Metamorphic properties.
- Controlled mutation demonstrations.

The core search accepts a stable, sorted `int[]`. It does not modify the input.

### **9.2 Create the standalone laboratory**

```bash
dotnet new sln -n LowerBoundLab

dotnet new classlib -n SearchAlgorithms

dotnet new xunit -n SearchAlgorithms.Tests

dotnet sln add SearchAlgorithms
dotnet sln add SearchAlgorithms.Tests

dotnet add SearchAlgorithms.Tests reference SearchAlgorithms
```

Directory structure:

```plaintext
LowerBoundLab/
├── SearchAlgorithms/
│   ├── SearchAlgorithms.csproj
│   └── LowerBound.cs
└── SearchAlgorithms.Tests/
    ├── SearchAlgorithms.Tests.csproj
    └── LowerBoundTests.cs
```

This is a lesson-local laboratory, not a cumulative project.

### **9.3 Complete search implementation**

`SearchAlgorithms/LowerBound.cs`

```csharp
using System;
using System.Collections.Generic;

namespace SearchAlgorithms;

public readonly record struct SearchStep(
    int Lo,
    int Hi,
    int Mid,
    int Value,
    bool MoveRight
);

public sealed record SearchResult(
    int Index,
    int Comparisons,
    IReadOnlyList<SearchStep> Steps
);

public static class LowerBound
{
    public static int Linear(
        int[] values,
        int target)
    {
        ArgumentNullException.ThrowIfNull(values);

        for (int i = 0; i < values.Length; i++)
        {
            if (values[i] >= target)
            {
                return i;
            }
        }

        return values.Length;
    }

    public static int Binary(
        int[] values,
        int target)
    {
        ArgumentNullException.ThrowIfNull(values);

        int lo = 0;
        int hi = values.Length;

        while (lo < hi)
        {
            int mid = lo + (hi - lo) / 2;

            if (values[mid] < target)
            {
                lo = mid + 1;
            }
            else
            {
                hi = mid;
            }
        }

        return lo;
    }

    public static void ValidateSorted(
        int[] values)
    {
        ArgumentNullException.ThrowIfNull(values);

        for (int i = 1; i < values.Length; i++)
        {
            if (values[i - 1] > values[i])
            {
                throw new ArgumentException(
                    "Input must be sorted.",
                    nameof(values));
            }
        }
    }

    public static int BinaryValidated(
        int[] values,
        int target)
    {
        ValidateSorted(values);

        return Binary(values, target);
    }

    private static void VerifyInvariant(
        int[] values,
        int target,
        int lo,
        int hi)
    {
        if (lo < 0 ||
            lo > hi ||
            hi > values.Length)
        {
            throw new InvalidOperationException(
                "Invalid search interval.");
        }

        if (lo > 0 &&
            values[lo - 1] >= target)
        {
            throw new InvalidOperationException(
                "Left partition invariant failed.");
        }

        if (hi < values.Length &&
            values[hi] < target)
        {
            throw new InvalidOperationException(
                "Right partition invariant failed.");
        }
    }

    public static SearchResult BinaryTraced(
        int[] values,
        int target)
    {
        ValidateSorted(values);

        var steps = new List<SearchStep>();

        int lo = 0;
        int hi = values.Length;

        int comparisons = 0;

        while (lo < hi)
        {
            VerifyInvariant(
                values, target, lo, hi);

            int previousWidth = hi - lo;

            int mid = lo + previousWidth / 2;

            int value = values[mid];

            bool moveRight = value < target;

            comparisons++;

            steps.Add(new SearchStep(
                lo,
                hi,
                mid,
                value,
                moveRight));

            if (moveRight)
            {
                lo = mid + 1;
            }
            else
            {
                hi = mid;
            }

            if (hi - lo >= previousWidth)
            {
                throw new InvalidOperationException(
                    "Search failed to make progress.");
            }
        }

        VerifyInvariant(
            values, target, lo, hi);

        return new SearchResult(
            lo,
            comparisons,
            steps.AsReadOnly());
    }
}
```

### **9.4 Design decisions**

| API               | Purpose                                   | End-to-end complexity                       |
| ----------------- | ----------------------------------------- | ------------------------------------------- |
| `Linear`          | Reference oracle                          | \\(O(n)\\)                                  |
| `Binary`          | Fast search on trusted sorted input       | \\(O(\log n)\\)                             |
| `BinaryValidated` | Validate untrusted input before searching | \\(O(n)\\)                                  |
| `BinaryTraced`    | Debugging and invariant verification      | \\(O(n)\\), including sortedness validation |

The traced implementation records only search comparisons. Comparisons performed during sortedness and invariant validation are not included in its `Comparisons` counter.

### **9.5 Example-based xUnit tests**

`SearchAlgorithms.Tests/LowerBoundTests.cs`

```csharp
using System;
using System.Linq;
using SearchAlgorithms;
using Xunit;

namespace SearchAlgorithms.Tests;

public sealed class LowerBoundTests
{
    public static TheoryData<int[], int, int>
        BoundaryCases => new()
    {
        { Array.Empty<int>(), 0, 0 },

        { new[] { 5 }, 4, 0 },
        { new[] { 5 }, 5, 0 },
        { new[] { 5 }, 6, 1 },

        { new[] { 5, 5, 5 }, 5, 0 },

        { new[] { -10, -5, 0 }, -5, 1 },

        { new[] { 1, 3, 5 }, 4, 2 },
        { new[] { 1, 3, 5 }, 6, 3 },

        {
            new[] { int.MinValue, int.MaxValue },
            0,
            1
        },

        {
            new[] { int.MinValue, int.MaxValue },
            int.MaxValue,
            1
        }
    };

    [Theory]
    [MemberData(nameof(BoundaryCases))]
    public void ReturnsExpectedPartition(
        int[] values,
        int target,
        int expected)
    {
        int actual = LowerBound.Binary(
            values,
            target);

        Assert.Equal(expected, actual);
    }

    [Fact]
    public void RejectsNull()
    {
        Assert.Throws<ArgumentNullException>(
            () => LowerBound.Binary(null!, 0));
    }

    [Fact]
    public void ValidatedSearchRejectsUnsortedInput()
    {
        int[] values = { 3, 1, 2 };

        Assert.Throws<ArgumentException>(
            () => LowerBound.BinaryValidated(
                values,
                2));
    }

    [Fact]
    public void DoesNotModifyInput()
    {
        int[] values = { 1, 2, 2, 4 };

        int[] snapshot =
            (int[])values.Clone();

        LowerBound.Binary(values, 2);

        Assert.Equal(snapshot, values);
    }

    [Fact]
    public void TracedSearchReturnsCorrectResult()
    {
        int[] values = { 10, 20, 20, 20, 40, 60 };

        SearchResult result =
            LowerBound.BinaryTraced(
                values,
                20);

        Assert.Equal(1, result.Index);

        Assert.Equal(3, result.Comparisons);

        Assert.Equal(
            result.Comparisons,
            result.Steps.Count);
    }
}
```

### **9.6 Property verification**

Add the following helper inside the test class:

```csharp
private static void AssertPartition(
    int[] values,
    int target,
    int index)
{
    Assert.InRange(
        index,
        0,
        values.Length);

    for (int i = 0; i < index; i++)
    {
        Assert.True(
            values[i] < target,
            $"Invalid left element at {i}");
    }

    for (int i = index; i < values.Length; i++)
    {
        Assert.True(
            values[i] >= target,
            $"Invalid right element at {i}");
    }
}
```

This verifies the complete mathematical postcondition rather than merely checking that the returned value exists.

### **9.7 Randomized differential testing**

```csharp
[Fact]
public void RandomizedDifferentialValidation()
{
    const int seed = 42;

    var random = new Random(seed);

    for (int trial = 0; trial < 2000; trial++)
    {
        int n = random.Next(0, 101);

        int[] values = Enumerable
            .Range(0, n)
            .Select(_ => random.Next(-100, 101))
            .ToArray();

        Array.Sort(values);

        int target = random.Next(-120, 121);

        int expected =
            LowerBound.Linear(values, target);

        int actual =
            LowerBound.Binary(values, target);

        Assert.True(
            expected == actual,
            $"Seed={seed}; Trial={trial}; " +
            $"Target={target}; " +
            $"Values=[{string.Join(",", values)}]; " +
            $"Expected={expected}; Actual={actual}");

        AssertPartition(
            values,
            target,
            actual);
    }
}
```

Recording the actual generated input is important.

If the runtime's pseudorandom implementation changes, the seed may no longer reproduce precisely the same sequence.

### **9.8 Metamorphic testing**

```csharp
[Fact]
public void MetamorphicProperties()
{
    var random = new Random(42);

    for (int trial = 0; trial < 1000; trial++)
    {
        int[] values = Enumerable
            .Range(0, random.Next(0, 101))
            .Select(_ => random.Next(-100, 101))
            .OrderBy(v => v)
            .ToArray();

        int target = random.Next(-120, 121);

        int original =
            LowerBound.Binary(values, target);

        // Translation invariance.
        int[] translated = values
            .Select(v => checked(v + 7))
            .ToArray();

        Assert.Equal(
            original,
            LowerBound.Binary(
                translated,
                checked(target + 7)));

        // Positive scaling invariance.
        int[] scaled = values
            .Select(v => checked(v * 3))
            .ToArray();

        Assert.Equal(
            original,
            LowerBound.Binary(
                scaled,
                checked(target * 3)));

        // Uniform duplication.
        int[] duplicated = values
            .SelectMany(v => new[] { v, v })
            .ToArray();

        Assert.Equal(
            original * 2,
            LowerBound.Binary(
                duplicated,
                target));

        // Target monotonicity.
        Assert.True(
            LowerBound.Binary(values, target + 1)
            >= original);
    }
}
```

The generator intentionally uses bounded integer values so that the transformations remain representable.

### **9.9 Testing overflow behavior**

```csharp
[Fact]
public void CheckedArithmeticDetectsOverflow()
{
    int maximum = int.MaxValue;

    Assert.Throws<OverflowException>(() =>
    {
        _ = checked(maximum + 1);
    });
}

[Fact]
public void WidenedArithmeticPreservesValue()
{
    int minimum = int.MinValue;

    long actual = Math.Abs((long)minimum);

    Assert.Equal(2147483648L, actual);
}
```

### **9.10 Running the C# tests**

```bash
dotnet test -c Release
```

For more detailed test reporting:

```bash
dotnet test -c Release \
  --logger "console;verbosity=detailed"
```

Optional coverage collection, if the project has the appropriate coverage collector installed:

```bash
dotnet test --collect:"XPlat Code Coverage"
```

### **9.11 C# execution status**

The .NET SDK is not installed in the available execution environment.

The C# implementation and xUnit tests are supplied for local execution. They have not been compiled or executed here, and no C# test-pass counts or benchmark measurements are claimed.

## **10 — Implementation from scratch in Python**

### **10.1 Core standalone implementations**

The following two functions are the algorithms used in the actual Python validation and benchmarking experiment.

```python
from collections.abc import Sequence


def linear_lower_bound(
    values: Sequence[int],
    target: int
) -> int:

    return next(
        (
            i
            for i, value in enumerate(values)
            if value >= target
        ),
        len(values)
    )


def lower_bound(
    values: Sequence[int],
    target: int
) -> int:

    lo = 0
    hi = len(values)

    while lo < hi:

        mid = lo + (hi - lo) // 2

        if values[mid] < target:

            lo = mid + 1

        else:

            hi = mid

    return lo
```

The complexity analysis assumes constant-time indexing and comparison of bounded-size integers.

Python's `Sequence` abstraction does not universally guarantee constant-time indexing, so a list or tuple is the intended practical representation.

### **10.2 Validated and instrumented implementation**

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class SearchStep:

    lo: int
    hi: int
    mid: int
    value: int
    move_right: bool


@dataclass(frozen=True)
class SearchResult:

    index: int
    comparisons: int
    steps: tuple[SearchStep, ...]


def validate_sorted(values):

    if values is None:
        raise TypeError("values must not be None")

    for i in range(1, len(values)):

        if values[i - 1] > values[i]:

            raise ValueError(
                "Input must be sorted"
            )


def verify_invariant(
    values,
    target,
    lo,
    hi
):

    if not 0 <= lo <= hi <= len(values):

        raise RuntimeError(
            "Invalid search interval"
        )

    if lo > 0 and values[lo - 1] >= target:

        raise RuntimeError(
            "Left partition invariant failed"
        )

    if hi < len(values) and values[hi] < target:

        raise RuntimeError(
            "Right partition invariant failed"
        )


def lower_bound_traced(
    values,
    target
):

    validate_sorted(values)

    lo = 0
    hi = len(values)

    steps = []

    while lo < hi:

        verify_invariant(
            values, target, lo, hi
        )

        old_width = hi - lo

        mid = lo + old_width // 2

        value = values[mid]

        move_right = value < target

        steps.append(
            SearchStep(
                lo,
                hi,
                mid,
                value,
                move_right
            )
        )

        if move_right:

            lo = mid + 1

        else:

            hi = mid

        if hi - lo >= old_width:

            raise RuntimeError(
                "Search failed to make progress"
            )

    verify_invariant(
        values, target, lo, hi
    )

    return SearchResult(
        index=lo,
        comparisons=len(steps),
        steps=tuple(steps)
    )
```

The explicit exceptions remain active even if Python is executed with optimization enabled.

Ordinary `assert` statements can be removed when Python runs with the `-O` option, so they should not be the sole mechanism enforcing essential production input validation.

### **10.3 Standard-library unittest suite**

Save the core implementations as `lower_bound.py`.

Create `test_lower_bound.py`:

```python
import unittest

from lower_bound import (
    lower_bound,
    linear_lower_bound,
    lower_bound_traced,
    validate_sorted
)


class LowerBoundTests(unittest.TestCase):

    def assert_partition(
        self,
        values,
        target,
        index
    ):

        self.assertGreaterEqual(index, 0)

        self.assertLessEqual(
            index,
            len(values)
        )

        self.assertTrue(
            all(v < target for v in values[:index])
        )

        self.assertTrue(
            all(v >= target for v in values[index:])
        )

    def test_boundary_cases(self):

        cases = [
            ([], 0, 0),
            ([5], 4, 0),
            ([5], 5, 0),
            ([5], 6, 1),
            ([5, 5, 5], 5, 0),
            ([-10, -5, 0], -5, 1),
            ([1, 3, 5], 4, 2),
            ([1, 3, 5], 6, 3),
            ([-10**100, 10**100], 0, 1)
        ]

        for values, target, expected in cases:

            with self.subTest(
                values=values,
                target=target
            ):

                actual = lower_bound(
                    values,
                    target
                )

                self.assertEqual(
                    expected,
                    actual
                )

                self.assert_partition(
                    values,
                    target,
                    actual
                )

    def test_input_preserved(self):

        values = [1, 2, 2, 4]

        snapshot = values.copy()

        lower_bound(values, 2)

        self.assertEqual(
            values,
            snapshot
        )

    def test_invalid_input(self):

        with self.assertRaises(TypeError):

            validate_sorted(None)

        with self.assertRaises(ValueError):

            validate_sorted([3, 1, 2])

    def test_execution_trace(self):

        result = lower_bound_traced(
            [10, 20, 20, 20, 40, 60],
            20
        )

        self.assertEqual(result.index, 1)

        self.assertEqual(
            result.comparisons,
            3
        )


if __name__ == "__main__":

    unittest.main()
```

Run:

```bash
python -m unittest -v
```

### **10.4 Exhaustive finite-domain testing**

Instead of generating arbitrary arrays and sorting them, generate each sorted array exactly once.

```python
from itertools import combinations_with_replacement
from bisect import bisect_left


def exhaustive_validation():

    checked = 0

    for n in range(7):

        for values in combinations_with_replacement(
            range(-2, 3),
            n
        ):

            for target in range(-4, 5):

                reference = linear_lower_bound(
                    values,
                    target
                )

                candidate = lower_bound(
                    values,
                    target
                )

                library = bisect_left(
                    values,
                    target
                )

                assert reference == candidate == library

                checked += 1

    return checked
```

The exact number of input-target combinations is:

\\[ 9\binom{11}{6}=4158 \\]

Three implementations are compared:

1. Linear reference oracle.
2. Standalone binary-search implementation.
3. Python standard-library `bisect_left`.

### **10.5 Reproducible randomized and metamorphic testing**

```python
import random
from bisect import bisect_left


def randomized_validation(
    trials=2000,
    seed=42
):

    rng = random.Random(seed)

    for trial in range(trials):

        n = rng.randrange(101)

        values = sorted(
            rng.randrange(-100, 101)
            for _ in range(n)
        )

        target = rng.randrange(-120, 121)

        p = lower_bound(values, target)

        context = {
            "seed": seed,
            "trial": trial,
            "values": values,
            "target": target
        }

        assert (
            p
            == linear_lower_bound(values, target)
            == bisect_left(values, target)
        ), context

        # Translation.
        assert lower_bound(
            [v + 7 for v in values],
            target + 7
        ) == p, context

        # Positive scaling.
        assert lower_bound(
            [v * 3 for v in values],
            target * 3
        ) == p, context

        # Uniform duplication.
        assert lower_bound(
            [
                v
                for v in values
                for _ in range(2)
            ],
            target
        ) == 2 * p, context

        # Target monotonicity.
        assert lower_bound(
            values,
            target + 1
        ) >= p, context
```

This combines differential validation with mathematical relations.

### **10.6 Actual execution results**

I executed the two core Python implementations against the exhaustive and randomized domains.

Exhaustive input-target cases

# **4,158**

All agreed across three implementations

Randomized input-target cases

# **2,000**

No differential failures

Metamorphic relation checks

# **8,000**

All passed

Controlled mutants detected

# **4 / 4**

All selected defects exposed

| Execution parameter       | Actual configuration |
| ------------------------- | -------------------- |
| Python runtime            | CPython 3.13.5       |
| Architecture              | x86-64               |
| Exhaustive array lengths  | 0–6                  |
| Exhaustive element values | −2 through 2         |
| Exhaustive targets        | −4 through 4         |
| Randomized array lengths  | 0–100                |
| Random seed               | 42                   |
| Differential failures     | 0                    |
| Metamorphic failures      | 0                    |

The actual experiment used equivalent standalone versions of the two core functions and the four metamorphic checks.

The separate `unittest` listing and traced implementation are provided for reproduction and were not independently executed.

### **10.7 Property-based testing with Hypothesis**

Property-based testing tools automate input generation and counterexample shrinking.

Install the optional dependencies:

```bash
python -m pip install pytest hypothesis
```

Example:

```python
from hypothesis import given, settings
from hypothesis import strategies as st

from lower_bound import lower_bound


@given(
    values=st.lists(
        st.integers(
            min_value=-10**9,
            max_value=10**9
        ),
        max_size=200
    ),
    target=st.integers(
        min_value=-10**9,
        max_value=10**9
    )
)
@settings(max_examples=1000)
def test_partition_property(
    values,
    target
):

    values = sorted(values)

    p = lower_bound(values, target)

    assert 0 <= p <= len(values)

    assert all(
        v < target
        for v in values[:p]
    )

    assert all(
        v >= target
        for v in values[p:]
    )
```

Run:

```bash
pytest -q
```

Unlike a simple uniform random generator, Hypothesis uses structured generation and shrinking strategies to explore the input domain and simplify discovered failures.

This optional Hypothesis example was not executed in the current environment.

### **10.8 Controlled mutation implementation**

```python
def mutated_lower_bound(
    values,
    target,
    mutation
):

    lo = 0

    hi = len(values) - (
        mutation == "wrong_boundary"
    )

    # Safety guard for deliberately broken code.
    for _ in range(100):

        if lo >= hi:
            return lo

        mid = (lo + hi) // 2

        move_right = (
            values[mid] < target
            or (
                mutation == "wrong_comparison"
                and values[mid] == target
            )
        )

        if move_right:

            lo = mid + (
                mutation != "no_progress"
            )

        else:

            hi = mid - (
                mutation == "discard_midpoint"
            )

    raise RuntimeError(
        "Iteration budget exhausted"
    )
```

The iteration budget prevents a deliberately nonterminating mutant from hanging the test process.

It is appropriate for this bounded laboratory, not a general proof of termination.

### **10.9 Actual mutation-testing results**

The following counterexamples were discovered by executing the four mutants against the exhaustive domain.

| Mutant               | Failing input | Target | Expected | Actual                    |
| -------------------- | ------------- | ------ | -------- | ------------------------- |
| M1: wrong comparison | `[-2]`        | −2     | 0        | 1                         |
| M2: wrong boundary   | `[-2]`        | −1     | 1        | 0                         |
| M3: no progress      | `[-2]`        | −1     | 1        | Iteration guard triggered |
| M4: discard midpoint | `[-2,-1]`     | −1     | 1        | 0                         |

### **Selected mutation results**

**Comparison operator defect**

Detected

**Initial boundary defect**

Detected

**Termination defect**

Detected

**Midpoint exclusion defect**

Detected

Mutation score for the four selected non-equivalent mutants

# **100%**

This is not a claim that the test suite detects every possible defect.

It demonstrates that all four deliberately selected, non-equivalent defects were detected.

### **10.10 Implementing a simple counterexample shrinker**

A basic shrinker repeatedly removes elements while preserving a failure.

```python
def shrink_counterexample(
    values,
    target,
    fails
):

    current = list(values)

    if not fails(current, target):

        raise ValueError(
            "Initial input does not fail"
        )

    changed = True

    while changed:

        changed = False

        for i in range(len(current)):

            candidate = (
                current[:i]
                + current[i + 1:]
            )

            if fails(candidate, target):

                current = candidate

                changed = True

                break

    return current, target
```

Example:

```python
def comparison_mutant_fails(values, target):

    expected = linear_lower_bound(
        values,
        target
    )

    actual = mutated_lower_bound(
        values,
        target,
        "wrong_comparison"
    )

    return expected != actual


values, target = shrink_counterexample(
    [-20, -5, 0, 7, 7, 7, 10, 15, 30],
    7,
    comparison_mutant_fails
)

print(values, target)
```

Expected output:

```plaintext
[7] 7
```

The shrinker terminates because every accepted transformation strictly decreases the input length.

It preserves sortedness because removing elements from a sorted sequence leaves a sorted subsequence.

The result is locally minimal with respect to single-element deletion, not necessarily globally minimal under every possible transformation.

### **10.11 Persistent failure corpus**

A discovered counterexample should become a permanent regression fixture.

Example JSON:

```json
{
  "algorithm": "lower_bound",
  "cases": [
    {
      "id": "duplicate-boundary-001",
      "values": [7],
      "target": 7,
      "expected": 0,
      "defect": "incorrect comparison operator"
    },
    {
      "id": "termination-001",
      "values": [10],
      "target": 20,
      "expected": 1,
      "defect": "non-decreasing search interval"
    }
  ]
}
```

Replay implementation:

```python
import json


def replay_failure_corpus(path):

    with open(path, encoding="utf-8") as file:

        corpus = json.load(file)

    for case in corpus["cases"]:

        actual = lower_bound(
            case["values"],
            case["target"]
        )

        if actual != case["expected"]:

            raise AssertionError(
                f"Regression: {case['id']}"
            )
```

The corpus should preserve the actual failing input, expected result and defect identity.

For banking applications, failure fixtures must be sanitized so that sensitive customer or transaction data is not copied into ordinary development repositories.

## **11 — Standard library and source-code investigation**

### **11.1 Python&#x20;**`bisect_left`

Python provides a standard lower-bound implementation:

```python
from bisect import bisect_left

values = [10, 20, 20, 20, 40, 60]

index = bisect_left(values, 20)

print(index)
```

Output:

```plaintext
1
```

Its contract is consistent with the mathematical partition property studied in this lesson.

Compare:

```python
from bisect import bisect_left, bisect_right

values = [10, 20, 20, 20, 40, 60]

print(bisect_left(values, 20))
print(bisect_right(values, 20))
```

Output:

```plaintext
1
4
```

The difference gives the number of occurrences:

\\[ count(x)=upper\\\_bound(x)-lower\\\_bound(x) \\]

For the example:

\\[ 4-1=3 \\]

### **11.2 CPython implementation architecture**

The CPython source tree contains both Python-level and C-level bisect implementations.

Relevant source files:

| Source                    | Responsibility                              |
| ------------------------- | ------------------------------------------- |
| `Lib/bisect.py`           | Python-level algorithm and public interface |
| `Modules/_bisectmodule.c` | C accelerator                               |
| `Objects/listobject.c`    | List representation and element access      |
| `Objects/longobject.c`    | Python integer operations                   |

The conceptual lower-bound logic is:

```python
while lo < hi:

    mid = (lo + hi) // 2

    if a[mid] < x:

        lo = mid + 1

    else:

        hi = mid
```

The accelerated implementation avoids much of the Python-level loop execution overhead.

This is why a standard-library implementation may significantly outperform an algorithmically equivalent Python function.

Pinned investigation targets:

- [CPython 3.13.5 — bisect.py](https://github.com/python/cpython/blob/v3.13.5/Lib/bisect.py?utm_source=chatgpt.com)
- [CPython 3.13.5 — \_bisectmodule.c](https://github.com/python/cpython/blob/v3.13.5/Modules/_bisectmodule.c?utm_source=chatgpt.com)

### **11.3 C#&#x20;**`Array.BinarySearch`

.NET provides:

```csharp
int index = Array.BinarySearch(values, target);
```

However, its contract differs from lower-bound search.

When duplicates exist, it does not guarantee returning the first occurrence.

When the value is absent, the return value is negative, encoding the insertion position through bitwise complement.

```csharp
int[] values = { 10, 20, 40 };

int result = Array.BinarySearch(values, 30);

int insertionIndex = result >= 0
    ? result
    : ~result;
```

The insertion index is 2.

For duplicated existing values, this conversion alone does not establish lower-bound semantics.

Consequently, directly comparing every lower-bound result with `Array.BinarySearch` would be an incorrect test oracle.

### **11.4 Oracle compatibility**

| Operation                                  | Python `bisect_left` | .NET `Array.BinarySearch` |
| ------------------------------------------ | -------------------- | ------------------------- |
| Return first qualifying index              | Yes                  | Not guaranteed            |
| Return first duplicate                     | Yes                  | Not guaranteed            |
| Return insertion position for absent value | Directly             | Encoded negative result   |
| Suitable direct lower-bound oracle         | Yes                  | No                        |

This illustrates an important principle:

**A standard-library function is only a valid oracle when its specification matches the implementation being tested.**

### **11.5 Python debugging tools**

Python provides several useful debugging facilities.

```python
breakpoint()
```

Common `pdb` commands:

| Command         | Behavior                                |
| --------------- | --------------------------------------- |
| `n`             | Execute next line                       |
| `s`             | Step into function                      |
| `r`             | Continue until current function returns |
| `c`             | Continue execution                      |
| `p expression`  | Evaluate and display expression         |
| `pp expression` | Pretty-print expression                 |
| `where`         | Display stack trace                     |
| `q`             | Quit debugger                           |

For lower-bound debugging:

```plaintext
(Pdb) p lo
(Pdb) p hi
(Pdb) p mid
(Pdb) p values[mid]
(Pdb) p hi - lo
```

The final expression directly observes the ranking function used in the termination proof.

### **11.6 Python bytecode inspection**

The `dis` module allows inspection of Python bytecode.

```python
import dis

dis.dis(lower_bound)
```

Relevant operations include local-variable access, arithmetic, indexed element access, comparison and conditional jumps.

Exact opcode names and specialization behavior vary across Python versions.

Bytecode inspection helps distinguish abstract algorithm operations from actual interpreter execution.

### **11.7 .NET debugging tools**

Visual Studio, Rider and VS Code with suitable C# debugging support provide:

| Facility                | Application                             |
| ----------------------- | --------------------------------------- |
| Breakpoints             | Stop at selected search iterations      |
| Conditional breakpoints | Stop when `hi - lo == 1`                |
| Watch window            | Inspect `lo`, `hi`, `mid`               |
| Call stack              | Diagnose recursion and nested calls     |
| Exception breakpoints   | Investigate overflow or invalid indices |
| Locals window           | Inspect current function state          |

A particularly useful conditional breakpoint for lower-bound search is:

```csharp
hi - lo == 1
```

Many boundary and termination defects become visible when the active interval contains exactly one element.

### **11.8 Source investigation status**

The Python standard-library `bisect_left` implementation was actually invoked during differential testing and benchmarking.

The pinned CPython source files, .NET runtime source files and debugger demonstrations were not independently inspected or executed during this lesson.

The source references are provided as investigation targets rather than verified line-by-line source findings.

## **12 — Performance benchmarking and optimization**

### **12.1 Benchmark objective**

Compare three implementations of the same lower-bound specification:

1. Linear reference oracle.
2. Standalone Python binary search.
3. Standard-library `bisect_left`.

This experiment illustrates both asymptotic improvement and implementation-level performance differences.

### **12.2 Benchmark harness**

```python
import random
import statistics
import time

from bisect import bisect_left


def benchmark(
    function,
    values,
    targets,
    repetitions=5
):

    def execute():

        return sum(
            function(values, target)
            for target in targets
        )

    # Warmup.
    execute()

    samples = []

    for _ in range(repetitions):

        start = time.perf_counter_ns()

        checksum = execute()

        elapsed = (
            time.perf_counter_ns() - start
        )

        samples.append(
            elapsed / 1_000_000
        )

    return {
        "median_ms": statistics.median(samples),
        "samples_ms": samples,
        "checksum": checksum
    }


rng = random.Random(42)

for n in (100, 10_000, 100_000):

    values = list(range(n))

    targets = [
        rng.randrange(-1, n + 1)
        for _ in range(100)
    ]

    for function in (
        linear_lower_bound,
        lower_bound,
        bisect_left
    ):

        result = benchmark(
            function,
            values,
            targets
        )

        print(
            n,
            function.__name__,
            result
        )
```

The actual experiment used the same benchmark structure, with the pseudorandom generator continuing from the randomized validation workload. Therefore, running this isolated listing generates different target sequences.

### **12.3 Actual benchmark environment**

| Parameter            | Configuration                |
| -------------------- | ---------------------------- |
| Runtime              | CPython 3.13.5               |
| Architecture         | x86-64                       |
| Array sizes          | 100, 10,000, 100,000         |
| Array contents       | Consecutive sorted integers  |
| Searches per batch   | 100                          |
| Warmup               | One batch per implementation |
| Repetitions          | Five                         |
| Reported statistic   | Median                       |
| Timer                | `time.perf_counter_ns()`     |
| Input construction   | Excluded                     |
| CPU model            | Not recorded                 |
| Allocation profiling | Not performed                |

### **12.4 Actual measured results**

All timings are milliseconds per batch of 100 searches.

| Array length | Linear oracle | Python binary | `bisect_left` |
| ------------ | ------------- | ------------- | ------------- |
| 100          | 0.12828       | 0.05133       | 0.00680       |
| 10,000       | 17.34163      | 0.12086       | 0.01673       |
| 100,000      | 178.43722     | 0.16065       | 0.01407       |

Linear oraclePython binary searchStandard-library bisect

0 ms50 ms100 ms150 ms200 ms10010,000100,000

Because the linear implementation dominates the chart's vertical scale, the two logarithmic implementations are easier to compare separately.

Python binary searchStandard-library bisect

0 ms0.045 ms0.09 ms0.135 ms0.18 ms10010,000100,000

### **12.5 Observed performance ratios**

At 100,000 elements:

Linear → Python binary

# **1,111×**

Observed median runtime ratio

Python binary → bisect

# **11.4×**

Observed median runtime ratio

The first improvement primarily reflects algorithm selection.

The second reflects implementation-level differences, including the C-accelerated standard-library execution path.

The experiment does not isolate the exact contribution of each runtime mechanism.

### **12.6 Average observed time per search**

For the 100,000-element workload:

| Implementation          | Batch median divided by 100 |
| ----------------------- | --------------------------- |
| Linear oracle           | 1,784.37 µs                 |
| Python binary           | 1.6065 µs                   |
| Standard-library bisect | 0.1407 µs                   |

These are batch-normalized measurements, not independently measured individual-call latencies.

They include the benchmark's iteration and checksum overhead.

### **12.7 Complexity versus measured performance**

Increasing the array length from 10,000 to 100,000 multiplies \\(n\\) by ten.

The linear implementation's observed growth is:

\\[ \frac{178.43722}{17.34163} \approx10.29 \\]

The binary implementation's observed growth is:

\\[ \frac{0.16065}{0.12086} \approx1.33 \\]

This is consistent with the difference between linear and logarithmic growth.

The standard-library timing decreased slightly between those two workloads. That does not establish that larger arrays make binary search faster. Small timing differences can arise from workload variation, cache behavior, scheduling and measurement noise.

### **12.8 Debugging instrumentation cost**

Consider three variants:

```python
lower_bound(values, target)

lower_bound_traced(values, target)

validate_sorted(values)
```

The traced implementation includes sortedness validation, invariant checks and trace-object allocation.

It solves the same search problem but performs additional diagnostic work.

For production systems, it is often appropriate to maintain separate execution paths:

| Mode                   | Behavior                                           |
| ---------------------- | -------------------------------------------------- |
| Development            | Detailed assertions and traces                     |
| CI validation          | Extensive differential and property testing        |
| Staging                | Representative workloads and selective diagnostics |
| Production             | Fast execution with essential contract enforcement |
| Incident investigation | Targeted diagnostic tracing                        |

Essential financial correctness checks should not be removed simply to improve performance.

### **12.9 Performance regression testing**

Suppose an optimized implementation originally has logarithmic complexity.

A future developer adds:

```python
values = sorted(values)
```

inside every search invocation.

The search still returns correct results, so functional tests may all pass.

But its runtime changes to include sorting or scanning costs.

A robust regression suite should therefore test both:

\\[ Correctness \\]

and:

\\[ Resource\ Consumption \\]

An operation-count test is often more deterministic than a wall-clock assertion.

```python
def maximum_binary_iterations(n):

    if n < 0:
        raise ValueError("Invalid length")

    return n.bit_length()
```

For this binary-search implementation:

```python
result = lower_bound_traced(
    list(range(1000)),
    500
)

assert result.comparisons <= 1000 .bit_length()
```

The comparison count verifies the search loop's bound. It does not detect unrelated work outside the loop, so allocation and end-to-end performance measurements remain useful.

### **12.10 Interactive complexity budget**

### **Search operation budget calculator**

Sorted array length: 100,000Number of searches: 1,000Worst-case linear comparisons

# **100,000,000**

Worst-case binary comparisons

# **17,000**

# **5882.4×**

Ratio of worst-case comparison budgets, not a measured runtime speedup.

### **12.11 Benchmark limitations**

The experiment did not include C# execution, allocation profiling, hardware performance counters, concurrent searches, alternative input representations or adversarial cache-access patterns.

The raw timing samples were not retained in the reported execution output.

The measured results should therefore be interpreted as a controlled lesson-local demonstration rather than a production performance guarantee.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Specification-first test design**

The most reliable starting point for test design is the specification rather than the implementation.

For lower-bound search:

\\[ p=\min\\{i:A[i]\ge x\\} \\]

with \\(n\\) as the sentinel result.

This immediately derives the following obligations.

| Specification clause                  | Test obligation                          |
| ------------------------------------- | ---------------------------------------- |
| Input is sorted                       | Validate or explicitly assume sortedness |
| First qualifying position             | Exercise duplicate values                |
| Greater than or equal                 | Test equality boundaries                 |
| Return length if absent above maximum | Exercise upper sentinel                  |
| Valid result between zero and length  | Verify index bounds                      |
| Read-only operation                   | Detect input mutation                    |
| Finite computation                    | Verify progress and termination          |

### **13.2 Oracle independence**

Consider two implementations:

```python
def candidate(values, target):
    return lower_bound(values, target)


def oracle(values, target):
    return lower_bound(values, target)
```

Differential testing these functions is useless for detecting defects in `lower_bound`.

Both execute the same code.

A better architecture uses distinct computational strategies.

Shared formal specification and input

**Linear oracle**

Sequential scan

**Binary candidate**

Interval elimination

Compare results and independently verify mathematical properties

Independence reduces correlated implementation defects.

It does not eliminate the possibility that both implementations misunderstand the same specification.

### **13.3 Weak property versus complete property**

Consider this test:

```python
assert 0 <= result <= len(values)
```

It checks a necessary property.

However, an implementation that always returns zero would pass.

A stronger property:

```python
assert all(
    value < target
    for value in values[:result]
)

assert all(
    value >= target
    for value in values[result:]
)
```

Together with index bounds, this completely characterizes the lower-bound result.

Not every algorithm has such a conveniently checkable complete postcondition.

For optimization problems, verifying feasibility may be easy while verifying global optimality may be computationally expensive.

### **13.4 Code coverage versus correctness coverage**

Common structural coverage metrics include:

| Metric             | Measures                                      |
| ------------------ | --------------------------------------------- |
| Statement coverage | Executed statements                           |
| Branch coverage    | Executed control-flow outcomes                |
| Condition coverage | Truth values of individual Boolean conditions |
| Path coverage      | Distinct execution paths                      |
| Mutation coverage  | Detected injected behavioral defects          |

Consider:

```python
def classify(x):

    if x >= 0:
        return "positive"

    return "negative"
```

Tests for `x = 5` and `x = -5` can achieve full statement and branch coverage.

But if the intended contract distinguishes zero from positive numbers, the defect remains undetected.

Coverage measures execution, not complete semantic correctness.

### **13.5 Adversarial input generation**

A high-quality algorithm generator should produce several input distributions.

| Distribution         | Typical defect exposed          |
| -------------------- | ------------------------------- |
| Empty                | Invalid initial access          |
| Singleton            | Off-by-one and progress defects |
| All equal            | Duplicate handling              |
| Strictly increasing  | Ordinary ordered search         |
| Duplicate-heavy      | Boundary semantics              |
| Extreme integers     | Overflow and underflow          |
| Target below minimum | Lower sentinel                  |
| Target above maximum | Upper sentinel                  |
| Very large input     | Complexity regressions          |
| Unsorted input       | Contract-validation defects     |

Uniform random generation alone may rarely produce important cases such as an entire array containing the same value.

A mixture of deliberately structured generators is usually more effective.

### **13.6 Pairwise combinatorial testing**

Suppose a test configuration has six independent dimensions:

- Array length.
- Duplicate density.
- Target position.
- Integer magnitude.
- Validation mode.
- Runtime configuration.

If each dimension has five possible settings, full Cartesian coverage requires:

\\[ 5^6=15625 \\]

Pairwise testing attempts to cover every combination of values across every pair of dimensions using fewer complete test configurations.

There are:

\\[ \binom62=15 \\]

dimension pairs.

Each pair has:

\\[ 5^2=25 \\]

value combinations.

Therefore, there are 375 pairwise coverage obligations.

This is not necessarily the number of test cases required, because one complete configuration covers multiple obligations simultaneously.

Pairwise testing is useful for configuration interactions, but it does not guarantee detection of defects requiring three or more interacting factors.

### **13.7 Failure classification**

When a test fails, classify the failure before modifying the algorithm.

| Failure class              | Investigation                                        |
| -------------------------- | ---------------------------------------------------- |
| Incorrect expected value   | Review oracle and specification                      |
| Invalid generated input    | Review preconditions                                 |
| Incorrect algorithm output | Inspect invariants and transitions                   |
| Exception                  | Examine arithmetic and indexing                      |
| Nontermination             | Examine ranking function                             |
| Unexpected mutation        | Inspect aliasing and object ownership                |
| Intermittent failure       | Examine shared state, scheduling and randomness      |
| Performance regression     | Examine operation counts, allocations and complexity |

A failed test is evidence of disagreement with an expectation. It is not automatically proof that the candidate implementation is the faulty component.

### **13.8 Debugging without guesswork**

A disciplined investigation uses hypotheses that can be tested.

Example:

```plaintext
Observed failure:
LowerBound([20,20,20],20) returns 3.

Hypothesis:
The comparison predicate treats equality
as belonging to the left partition.

Evidence:
Every equality comparison moves lo right.

Root cause:
The implementation uses <= instead of <.

Correction:
Restore the strict comparison.

Regression:
LowerBound([20],20) must return 0.
```

This is more effective than repeatedly changing loop boundaries until the example happens to pass.

### **13.9 Defensive programming**

Defensive programming explicitly enforces assumptions where appropriate.

```python
def safe_search(values, target):

    if values is None:

        raise TypeError(
            "values must not be None"
        )

    validate_sorted(values)

    return lower_bound(values, target)
```

However, not every internal function should repeatedly validate every property.

A useful architectural separation is:

```plaintext
External boundary
    ↓
Validate and normalize input
    ↓
Trusted internal representation
    ↓
Fast algorithm
```

For repeated searches against an immutable sorted collection, validating once can preserve logarithmic per-query performance.

If the collection is mutable, the sortedness guarantee must be maintained through controlled mutation or versioning.

### **13.10 Testing strategy selection matrix**

| Engineering requirement              | Preferred technique                          |
| ------------------------------------ | -------------------------------------------- |
| Verify known business examples       | Deterministic fixtures                       |
| Detect boundary mistakes             | Boundary-value testing                       |
| Validate optimized implementation    | Differential testing                         |
| Explore small complete domains       | Exhaustive testing                           |
| Explore large input spaces           | Randomized and property-based testing        |
| Verify transformation consistency    | Metamorphic testing                          |
| Evaluate test sensitivity            | Mutation testing                             |
| Diagnose incorrect state transitions | Invariant tracing                            |
| Prevent recurring defects            | Failure corpus replay                        |
| Detect scaling regressions           | Operation counts and benchmarks              |
| Validate runtime behavior            | Integration and environment-specific testing |

A mature algorithm engineering workflow combines these techniques rather than selecting only one.

## **14 — Guided LeetCode solutions**

No LeetCode assignments are included.

The lesson focuses on transferable testing, debugging, numerical correctness and algorithm-validation engineering.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Banking transaction threshold lookup**

Consider a fictional bank that maintains a sorted collection of transaction amounts expressed in integer cents.

| Index | Transaction amount |
| ----- | ------------------ |
| 0     | $10.00             |
| 1     | $25.00             |
| 2     | $50.00             |
| 3     | $50.00             |
| 4     | $100.00            |
| 5     | $250.00            |
| 6     | $500.00            |

A reporting rule requires identifying every transaction with an amount greater than or equal to a threshold.

Given:

\\[ A=[1000,2500,5000,5000,10000,25000,50000] \\]

and:

\\[ x=5000 \\]

the lower bound is:

\\[ p=2 \\]

The number of qualifying transactions is:

\\[ n-p=7-2=5 \\]

### **15.1 Interactive threshold engine**

### **Transaction threshold lookup**

Minimum transaction amount

## **$50.00**

0

$10.00

Excluded

1

$25.00

Excluded

2

$50.00

Qualifies

3

$50.00

Qualifies

4

$100.00

Qualifies

5

$250.00

Qualifies

6

$500.00

Qualifies

Lower-bound index

# **2**

Qualifying transactions

# **5**

### **15.2 Python laboratory implementation**

```python
def qualifying_transaction_count(
    sorted_amounts,
    threshold
):

    index = lower_bound(
        sorted_amounts,
        threshold
    )

    return len(sorted_amounts) - index


amounts = [
    1000,
    2500,
    5000,
    5000,
    10000,
    25000,
    50000
]

assert qualifying_transaction_count(
    amounts, 5000
) == 5

assert qualifying_transaction_count(
    amounts, 50000
) == 1

assert qualifying_transaction_count(
    amounts, 50001
) == 0

assert qualifying_transaction_count(
    amounts, 0
) == 7
```

### **15.3 C# laboratory implementation**

```csharp
public static int CountQualifyingTransactions(
    int[] sortedAmounts,
    int threshold)
{
    int position = LowerBound.Binary(
        sortedAmounts,
        threshold);

    return sortedAmounts.Length - position;
}
```

The count can be obtained in:

\\[ O(\log n) \\]

Returning all qualifying transaction records instead requires additional output work:

\\[ O(\log n+k) \\]

where \\(k\\) is the number of qualifying records.

### **15.4 Financial correctness considerations**

This simplified laboratory assumes:

- All monetary amounts use the same currency.
- Values use a consistent integer minor-unit representation.
- The input remains sorted and stable.
- Each element represents one transaction occurrence.
- The threshold is inclusive.

A real banking rule may also depend on customer identity, transaction status, business date, currency conversion and regulatory definitions.

An amount threshold alone is not a complete fraud detection or compliance system.

### **Laboratory 2 — Financial transaction range counting**

Suppose we need to count transactions whose amounts fall inside the inclusive range:

\\[ L\le a_i\le U \\]

The lower boundary is:

\\[ p=lower\\\_bound(A,L) \\]

The upper boundary is:

\\[ q=upper\\\_bound(A,U) \\]

Therefore:

\\[ \boxed{count=q-p} \\]

### **15.5 Standalone Python upper bound**

```python
def upper_bound(values, target):

    lo = 0
    hi = len(values)

    while lo < hi:

        mid = lo + (hi - lo) // 2

        if values[mid] <= target:

            lo = mid + 1

        else:

            hi = mid

    return lo


def count_in_range(
    values,
    minimum,
    maximum
):

    if minimum > maximum:

        raise ValueError(
            "Invalid range"
        )

    left = lower_bound(
        values,
        minimum
    )

    right = upper_bound(
        values,
        maximum
    )

    return right - left
```

### **15.6 Standalone C# upper bound**

```csharp
public static int UpperBound(
    int[] values,
    int target)
{
    ArgumentNullException.ThrowIfNull(values);

    int lo = 0;
    int hi = values.Length;

    while (lo < hi)
    {
        int mid = lo + (hi - lo) / 2;

        if (values[mid] <= target)
        {
            lo = mid + 1;
        }
        else
        {
            hi = mid;
        }
    }

    return lo;
}

public static int CountInRange(
    int[] values,
    int minimum,
    int maximum)
{
    if (minimum > maximum)
    {
        throw new ArgumentException(
            "Invalid range");
    }

    int left = LowerBound.Binary(
        values,
        minimum);

    int right = UpperBound(
        values,
        maximum);

    return right - left;
}
```

### **15.7 Important overflow avoidance**

An apparently convenient implementation is:

```csharp
int right = LowerBound.Binary(
    values,
    maximum + 1);
```

This fails when:

```csharp
maximum == int.MaxValue
```

The dedicated upper-bound algorithm avoids incrementing the target and therefore avoids this overflow defect.

### **15.8 Range-counting validation**

A simple reference oracle is:

```python
def reference_count_in_range(
    values,
    minimum,
    maximum
):

    return sum(
        minimum <= value <= maximum
        for value in values
    )
```

Useful deterministic cases:

| Values               | Minimum | Maximum | Expected |
| -------------------- | ------- | ------- | -------- |
| `[]`                 | 0       | 10      | 0        |
| `[5,5,5]`            | 5       | 5       | 3        |
| `[1,3,5]`            | 2       | 4       | 1        |
| `[1,3,5]`            | 6       | 10      | 0        |
| `[INT_MIN, INT_MAX]` | INT_MIN | INT_MAX | 2        |

The optimized range-counting algorithm performs two logarithmic searches.

\\[ T(n)=O(\log n) \\]

The reference implementation performs a linear scan.

\\[ T\_{reference}(n)=\Theta(n) \\]

### **Laboratory 3 — Exact monetary arithmetic and financial invariants**

A banking ledger must preserve exact monetary values.

Using binary floating-point for exact currency equality can introduce reconciliation defects.

### **15.9 Python decimal arithmetic**

```python
from decimal import Decimal

debit = Decimal("0.10")

credit = Decimal("0.20")

total = debit + credit

assert total == Decimal("0.30")
```

Constructing decimal values from strings avoids importing an existing binary floating-point approximation.

Prefer:

```python
Decimal("0.1")
```

rather than:

```python
Decimal(0.1)
```

when the intended input is the exact decimal value 0.1.

### **15.10 C# decimal arithmetic**

```csharp
decimal debit = 0.10m;

decimal credit = 0.20m;

decimal total = debit + credit;

Assert.Equal(0.30m, total);
```

Decimal arithmetic has finite precision and range. Multiplication, division and currency conversion can still require explicit rounding policies.

### **15.11 Integer minor-unit representation**

An alternative is to represent money using integer minor units.

```python
debit_cents = 10

credit_cents = 20

assert debit_cents + credit_cents == 30
```

For currencies and instruments with different decimal scales, the representation must carry the appropriate scale and currency metadata.

### **15.12 Double-entry ledger invariant**

For a balanced journal entry:

\\[ \sum Debits=\sum Credits \\]

Equivalently, using signed amounts:

\\[ \sum\_{i=1}^{n}a_i=0 \\]

Python:

```python
def validate_balanced_entry(
    signed_amounts
):

    if not signed_amounts:

        raise ValueError(
            "Journal entry must not be empty"
        )

    return sum(signed_amounts) == 0


assert validate_balanced_entry(
    [10000, -6000, -4000]
)

assert not validate_balanced_entry(
    [10000, -6000, -3999]
)
```

This verifies monetary balance only. It does not establish that the journal entry is otherwise valid, authorized or complete.

### **15.13 Overflow-safe C# ledger validation**

```csharp
using System.Numerics;

public static bool IsBalanced(
    long[] signedAmounts)
{
    ArgumentNullException.ThrowIfNull(
        signedAmounts);

    if (signedAmounts.Length == 0)
    {
        throw new ArgumentException(
            "Journal entry must not be empty");
    }

    BigInteger total = BigInteger.Zero;

    foreach (long amount in signedAmounts)
    {
        total += amount;
    }

    return total.IsZero;
}
```

Using `BigInteger` prevents fixed-width accumulation overflow.

The engineering tradeoff is that arbitrary-precision arithmetic has a cost dependent on operand bit length.

### **15.14 Financial metamorphic properties**

For a mathematical signed ledger sum:

\\[ Balance(A)=\sum A[i] \\]

Useful properties include:

**Permutation invariance**

\\[ Balance(\pi(A))=Balance(A) \\]

**Concatenation**

\\[ Balance(A\Vert B)=Balance(A)+Balance(B) \\]

**Reversal**

\\[ Balance(-A)=-Balance(A) \\]

**Zero-pair insertion**

\\[ Balance(A\Vert[x,-x])=Balance(A) \\]

These properties are valuable for validating optimized aggregation, parallel processing and partitioned reconciliation.

For fixed-width arithmetic, the transformations must also respect representable numeric ranges.

### **Laboratory 4 — Enterprise algorithm validation pipeline**

A conceptual banking algorithm delivery architecture should combine correctness evidence, performance evidence and controlled deployment.

**Algorithm source change**

Developer commit and peer review

**Static validation**

Types · Linters · Analyzers

**Unit validation**

Fixtures · Boundary cases

**Property validation**

Differential · Randomized

**Regression validation**

Historical failure corpus

**Financial invariant validation**

Balance · Currency · Precision · Identity

**Performance and resilience validation**

Complexity · Memory · Timeouts · Adversarial inputs

**Controlled release and audit evidence**

### **15.15 Suggested CI validation stages**

| Stage                | Validation                                           |
| -------------------- | ---------------------------------------------------- |
| Every commit         | Unit tests and deterministic regression fixtures     |
| Pull request         | Differential tests and bounded randomized validation |
| Scheduled validation | Larger exhaustive domains and mutation testing       |
| Release candidate    | Integration and financial invariant validation       |
| Performance gate     | Representative workloads and resource budgets        |
| Post-deployment      | Observability and business reconciliation            |

This is a proposed production architecture, not a deployed system.

### **15.16 Failure evidence record**

A production-quality failure report might contain:

```json
{
  "algorithm": "transaction_threshold_lookup",
  "failure_type": "incorrect_partition",
  "implementation": "binary_lower_bound",
  "seed": 42,
  "input": {
    "amounts": [1000, 5000, 5000],
    "threshold": 5000
  },
  "expected": 1,
  "actual": 3,
  "invariant": "first qualifying index",
  "environment": {
    "runtime": "recorded-at-execution",
    "build": "recorded-at-execution"
  }
}
```

This makes a failure reproducible and auditable.

Production evidence storage should apply appropriate access control, retention, redaction and data-classification policies.

### **15.17 Laboratory execution status**

The banking threshold, range-counting, ledger and CI examples are standalone instructional laboratories.

Their expected results follow from the specified fixtures and mathematical properties, but these exact laboratory listings were not separately executed during this lesson.

## **16 — Technical summary, official references and next lesson**

### **16.1 Core mathematical formulas**

| Concept                            | Formula                                   |
| ---------------------------------- | ----------------------------------------- |
| Lower-bound specification          | \\(\min(\\{i:A[i]\ge x\\}\cup\\{n\\})\\)  |
| Valid result interval              | \\(0\le p\le n\\)                         |
| Search ranking function            | \\(V=hi-lo\\)                             |
| Termination condition              | \\(V'\<V\\)                               |
| Maximum binary iterations          | \\(\lceil\log_2(n+1)\rceil\\)             |
| Unrestricted arrays                | \\(m^n\\)                                 |
| Sorted arrays                      | \\(\binom{m+n-1}{n}\\)                    |
| Sorted arrays up to length \\(N\\) | \\(\binom{m+N}{N}\\)                      |
| Random defect detection            | \\(1-(1-p)^N\\)                           |
| Mutation score                     | \\(100K/(M-E)\\)                          |
| Range count                        | \\(upper\\\_bound(U)-lower\\\_bound(L)\\) |
| Ledger balance                     | \\(\sum a_i=0\\)                          |

### **16.2 Complexity summary**

| Operation                        | Time                      | Auxiliary space     |
| -------------------------------- | ------------------------- | ------------------- |
| Linear lower bound               | \\(O(n)\\)                | \\(O(1)\\)          |
| Binary lower bound               | \\(O(\log n)\\)           | \\(O(1)\\)          |
| Binary upper bound               | \\(O(\log n)\\)           | \\(O(1)\\)          |
| Range counting                   | \\(O(\log n)\\)           | \\(O(1)\\)          |
| Sortedness validation            | \\(O(n)\\)                | \\(O(1)\\)          |
| Binary search with trace         | \\(O(\log n)\\)\*         | \\(O(\log n)\\)     |
| Differential test suite          | \\(O(Nn)\\)               | Generator-dependent |
| Exhaustive sorted-domain testing | \\(O(tN\binom{m+N}{N})\\) | Generator-dependent |
| Mutation testing                 | \\(O(MT\_{suite})\\)      | Runner-dependent    |

\*Excludes the initial sortedness validation, which makes the supplied traced API \\(O(n)\\) end to end.

### **16.3 Essential engineering distinctions**

| Concepts                               | Fundamental distinction                                         |
| -------------------------------------- | --------------------------------------------------------------- |
| Verification vs validation             | Implementation correctness versus requirement correctness       |
| Proof vs testing                       | Mathematical guarantee versus empirical evidence                |
| Coverage vs correctness                | Executed behavior versus valid behavior                         |
| Oracle vs candidate                    | Expected behavior versus implementation under test              |
| Random testing vs property testing     | Input exploration versus property-driven validation             |
| Differential vs metamorphic            | Compare implementations versus compare related executions       |
| Mutation testing vs regression testing | Evaluate test sensitivity versus prevent recurring defects      |
| Assertion vs validation                | Diagnostic assumption checking versus enforced runtime contract |
| Failure vs root cause                  | Observable symptom versus underlying defect                     |
| Overflow vs numerical precision        | Representable range versus representational accuracy            |
| Aliasing vs copying                    | Shared object identity versus independent storage               |

### **16.4 Actual lesson-local evidence**

### **Executed Python validation summary**

Exhaustive differential cases

4,158 / 4,158

Randomized differential cases

2,000 / 2,000

Metamorphic checks

8,000 / 8,000

Selected mutants detected

4 / 4

Measured median duration for 100 searches over 100,000 elements

Linear

## **178.44 ms**

Binary

## **0.161 ms**

Bisect

## **0.014 ms**

The actual executed experiment covered the core Python lower-bound implementations, standard-library comparison, four metamorphic relations, four controlled mutants and performance measurements.

Limitations and implementation decisions:

- Lower-bound binary search was selected as the principal instructional algorithm because its unique partition result supports strong correctness properties.
- The bounded exhaustive domain and four mutation operators were selected for this lesson; they do not represent complete coverage of all possible defects.
- The .NET SDK was unavailable, so C# compilation, xUnit execution and C# benchmarks remain unverified.
- The separate unittest suite, Hypothesis example, traced implementations, shrinker and banking laboratories were not independently executed.
- Runtime source references were not retrieved for line-by-line inspection.
- The established lesson structure and scope were followed from our preceding lesson and conversation context rather than independently re-reading the complete roadmap file in this turn.

### **16.5 Official and academic references**

| Reference                                                                                                                                                     | Subject                              |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [Python unittest](https://docs.python.org/3/library/unittest.html?utm_source=chatgpt.com)                                                                     | Unit testing                         |
| [Python bisect](https://docs.python.org/3/library/bisect.html?utm_source=chatgpt.com)                                                                         | Lower and upper bounds               |
| [Python pdb](https://docs.python.org/3/library/pdb.html?utm_source=chatgpt.com)                                                                               | Interactive debugging                |
| [Python dis](https://docs.python.org/3/library/dis.html?utm_source=chatgpt.com)                                                                               | Bytecode inspection                  |
| [Python decimal](https://docs.python.org/3/library/decimal.html?utm_source=chatgpt.com)                                                                       | Decimal arithmetic                   |
| [Python floating-point arithmetic](https://docs.python.org/3/tutorial/floatingpoint.html?utm_source=chatgpt.com)                                              | Numerical representation             |
| [pytest documentation](https://docs.pytest.org/?utm_source=chatgpt.com)                                                                                       | Python test framework                |
| [Hypothesis documentation](https://hypothesis.readthedocs.io/?utm_source=chatgpt.com)                                                                         | Property-based testing and shrinking |
| [xUnit.net](https://xunit.net/?utm_source=chatgpt.com)                                                                                                        | .NET unit testing                    |
| [Microsoft .NET unit testing](https://learn.microsoft.com/en-us/dotnet/core/testing/?utm_source=chatgpt.com)                                                  | .NET testing architecture            |
| [Microsoft checked and unchecked](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/checked-and-unchecked?utm_source=chatgpt.com) | Overflow semantics                   |
| [Microsoft Array.BinarySearch](https://learn.microsoft.com/en-us/dotnet/api/system.array.binarysearch?utm_source=chatgpt.com)                                 | Standard-library search contract     |
| [Stryker.NET](https://stryker-mutator.io/docs/stryker-net/introduction/?utm_source=chatgpt.com)                                                               | Mutation testing                     |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                        | .NET benchmarking                    |
| [MIT Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)               | Logic, probability and combinatorics |
| [Algorithms — tamnd](https://brain.tamnd.com/programming/algorithms/?utm_source=chatgpt.com)                                                                  | Supplementary algorithm reference    |

Recommended books:

| Book                                       | Authors                                    |
| ------------------------------------------ | ------------------------------------------ |
| *The Art of Software Testing*              | Glenford Myers, Corey Sandler, Tom Badgett |
| *Introduction to Algorithms*               | Cormen, Leiserson, Rivest, Stein           |
| *Why Programs Fail*                        | Andreas Zeller                             |
| *Software Testing: A Craftsman's Approach* | Paul C. Jorgensen                          |
| *Debugging*                                | David J. Agans                             |
| *Working Effectively with Legacy Code*     | Michael Feathers                           |

### **16.6 Engineering methodology to retain**

01

**Specify**

Define valid inputs, exact outputs and failure semantics.

02

**Prove**

Establish correctness, invariants and termination.

03

**Build an independent oracle**

Prefer a simple reference algorithm.

04

**Model the test domain**

Derive boundaries, partitions and adversarial cases.

05

**Validate**

Combine exhaustive, randomized and property-based testing.

06

**Challenge the test suite**

Inject controlled defects through mutation testing.

07

**Debug systematically**

Find the first incorrect state transition.

08

**Preserve failures**

Minimize counterexamples and replay them as regressions.

09

**Measure performance**

Verify complexity, execution costs and resource budgets.

10

**Maintain correctness**

Enforce contracts throughout optimization and deployment.

The central engineering principle of Lesson 007 is:

**A correct algorithm requires a correct specification, a valid mathematical argument, a faithful implementation and independent empirical validation.**

Testing is not a substitute for proof. Proof is not a substitute for testing. Performance optimization must preserve both.

## **Next lesson**

Lesson 008 is the next lesson in our foundational sequence. Its exact canonical title should be retrieved from the updated roadmap before starting.

The next lesson should integrate the foundational engineering disciplines covered so far, using self-contained implementations rather than a cumulative MiniDSA project.

## **Start Lesson 008**

Start Lesson 008. Confirm its canonical title from our updated DSA Engineering Master Roadmap.

Follow our established 16-section lesson standard. Teach in full technical detail.

Integrate formal problem specification, computational models, mathematical foundations, complexity analysis, correctness proofs, loop invariants, problem decomposition, exhaustive reference algorithms, optimization, deterministic testing, randomized testing, differential validation, metamorphic properties, mutation testing, debugging, performance benchmarking and enterprise banking applications wherever applicable to the canonical lesson scope.

Include standalone C# and Python implementations, internal diagrams, mathematical derivations, execution traces, practical laboratories and actual execution evidence where supported.

Distinguish actual implementation and validation results from illustrative code and proposed production architecture.

No cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

Start Lesson 008&#x20;
