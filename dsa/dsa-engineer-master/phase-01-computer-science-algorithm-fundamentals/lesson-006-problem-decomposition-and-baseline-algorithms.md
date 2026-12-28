# **Lesson 006 — Problem Decomposition & Baseline Algorithms**

Phase 01 — Computer Science & Algorithm Fundamentals

The canonical title is confirmed from our updated **DSA Engineering Master Roadmap**. Lesson 006 is *Problem Decomposition & Baseline Algorithms*, rather than the proposed *Algorithm Complexity & Asymptotic Analysis* title at the end of Lesson 005.

The roadmap requires brute force, exhaustive search, problem decomposition, reduction, composition, search-space mathematics, reference oracles, synthetic banking transfer matching, decision-to-search transformations, optimization-to-decision transformations and introductory computability limits. We will incorporate the applicable complexity-analysis topics from the previous lesson prompt without disrupting the canonical curriculum sequence.&#x20;

dsa-engineering-master-roadmap(1).md



This lesson follows our updated 16-section standard, using independent C# and Python implementations without cumulative projects.&#x20;

dsa-lesson-standard(1).md



## **01 — Learning objectives and prerequisites**

### **1.1 Introduction**

One of the most important skills in algorithm engineering is transforming a complicated problem into a collection of smaller, precisely defined computational problems.

An inexperienced developer may immediately ask:

> Which algorithm or data structure should I use?

An algorithm engineer first establishes:

- What exactly is the problem?
- What constitutes a valid solution?
- What is the search space?
- Can the problem be decomposed?
- What is the simplest correct algorithm?
- Which constraints permit optimization?
- How can an optimized implementation be independently validated?

A baseline algorithm establishes a reliable starting point before introducing sophisticated optimizations.

Consider a banking reconciliation system containing the following transactions.

| Transaction | Amount in cents |
| ----------- | --------------- |
| T001        | 4,000           |
| T002        | 7,000           |
| T003        | 3,000           |
| T004        | 6,000           |
| T005        | 2,000           |

Suppose a reconciliation process needs to identify every pair of distinct transactions whose amounts sum to 10,000 cents.

The straightforward approach examines every possible pair.

The optimized approach may use hashing, sorting or indexing to eliminate unnecessary comparisons.

However, both implementations must satisfy exactly the same specification.

### **1.2 Learning objectives**

| Area                    | Technical objectives                                       |
| ----------------------- | ---------------------------------------------------------- |
| Problem decomposition   | Identify subproblems, dependencies and interfaces          |
| Baseline algorithms     | Design simple, correct reference implementations           |
| Brute force             | Enumerate and evaluate candidate solutions                 |
| Exhaustive search       | Establish completeness over a finite search space          |
| Combinatorics           | Derive Cartesian products, combinations and permutations   |
| Complexity              | Analyze polynomial, exponential and factorial growth       |
| Problem transformations | Convert one computational problem into another             |
| Reductions              | Prove preservation of solutions and decision answers       |
| Reference oracles       | Independently validate optimized algorithms                |
| Computational limits    | Understand tractability, intractability and undecidability |
| Implementation          | Develop standalone C# and Python algorithms                |
| Enterprise engineering  | Apply baseline and optimized algorithms to reconciliation  |

### **1.3 Prerequisites**

This lesson builds on the conceptual foundations of Lessons 001–005.

| Prerequisite           | Required knowledge                               |
| ---------------------- | ------------------------------------------------ |
| Computational thinking | Abstraction and algorithmic problem solving      |
| Problem specification  | Input domains and computational models           |
| Pseudocode             | Control flow and execution tracing               |
| Abstract Data Types    | Interfaces, contracts and representations        |
| Algorithm correctness  | Preconditions, postconditions and invariants     |
| Mathematics            | Sets, sequences, summations and elementary logic |

No source code from previous lessons is required.

### **1.4 Engineering principle**

\\[ \boxed{ \text{Specification} \rightarrow \text{Correct baseline} \rightarrow \text{Optimization} \rightarrow \text{Independent validation} } \\]

The baseline is not necessarily the implementation that will run in production.

It is the implementation against which more complicated solutions can be understood, compared and validated.

## **02 — Fundamental concepts and terminology**

### **2.1 Problem decomposition**

Problem decomposition is the process of dividing a computational problem into smaller subproblems whose solutions can be combined to satisfy the original specification.

Let:

\\[ P=\text{original problem} \\]

A decomposition may produce:

\\[ P_1,P_2,\ldots,P_k \\]

The original solution is constructed through a composition function:

\\[ Solution(P)= C(Solution(P_1),\ldots,Solution(P_k)) \\]

The subproblems may be independent or dependent.

**Original problem**

Reconcile banking transactions

**Validate**

Input contracts

**Match**

Candidate pairs

**Verify**

Output properties

**Compose results**

Produce reconciliation candidates

Decomposition reduces conceptual complexity, but it does not automatically reduce computational complexity.

Splitting an exponential algorithm into several functions does not make it polynomial.

### **2.2 Functional decomposition**

Functional decomposition divides a problem according to responsibilities.

For example:

```plaintext
RECONCILE-TRANSACTIONS

    Validate input

    Normalize transaction amounts

    Generate candidate pairs

    Evaluate matching conditions

    Return matching pairs
```

Each operation has a distinct contract.

This approach is particularly useful for maintainability, independent testing and separation of concerns.

### **2.3 Data decomposition**

Data decomposition divides an input into smaller regions.

Examples include:

| Technique              | Data partition                       |
| ---------------------- | ------------------------------------ |
| Merge sort             | Left and right halves                |
| Database partitioning  | Ranges of partition keys             |
| Parallel aggregation   | Independent input chunks             |
| Graph processing       | Vertex or edge partitions            |
| Banking reconciliation | Currency, date or account partitions |

Data decomposition is correct only when the partitioning strategy preserves all required relationships.

For example, partitioning transactions by date is invalid if legitimate matching pairs can cross date boundaries and the algorithm never examines cross-partition pairs.

### **2.4 Divide and conquer**

Divide and conquer is a particular algorithmic decomposition strategy.

It generally consists of:

1. Divide the original problem into smaller instances.
2. Solve the smaller instances recursively.
3. Combine their solutions.

A common recurrence is:

\\[ T(n)=aT(n/b)+f(n) \\]

Where:

- \\(a\\) is the number of recursive subproblems.
- \\(n/b\\) is the approximate size of each subproblem.
- \\(f(n)\\) is the cost of division and combination.

For merge sort:

\\[ T(n)=2T(n/2)+\Theta(n) \\]

which gives:

\\[ T(n)=\Theta(n\log n) \\]

Not every decomposition is divide and conquer. A sequential processing pipeline may contain no recursion at all.

### **2.5 Brute-force algorithms**

A brute-force algorithm solves a problem using a direct, straightforward computational strategy, usually without exploiting sophisticated structural properties.

Examples:

| Problem                 | Brute-force approach                           |
| ----------------------- | ---------------------------------------------- |
| Find a value            | Examine every element                          |
| Find matching pairs     | Examine every possible pair                    |
| Subset sum              | Examine every subset                           |
| Assignment optimization | Examine every assignment                       |
| Route optimization      | Examine every candidate ordering               |
| String matching         | Compare the pattern at every possible position |

Brute force is not inherently incorrect or inefficient.

For finding the minimum of an arbitrary unsorted array, the straightforward linear scan is already comparison-optimal, as established in Lesson 005.

### **2.6 Exhaustive search**

Exhaustive search systematically enumerates all candidates in a specified search space.

Let:

\\[ S=\text{candidate search space} \\]

\\[ Valid(x)=\text{candidate validity predicate} \\]

The feasible solution set is:

\\[ F=\\{x\in S:Valid(x)\\} \\]

For an enumeration problem, exhaustive search returns every member of \\(F\\).

For a decision problem, it can terminate as soon as a valid candidate is found.

For an optimization problem:

\\[ x^\*=\arg\min\_{x\in F}Cost(x) \\]

it may need to evaluate every feasible candidate to establish global optimality.

### **2.7 Brute force versus exhaustive search**

| Property                          | Brute force                 | Exhaustive search                                  |
| --------------------------------- | --------------------------- | -------------------------------------------------- |
| Primary idea                      | Direct computational method | Systematic candidate coverage                      |
| Always examines every candidate   | No                          | Yes, unless the contract permits early termination |
| Can use sophisticated enumeration | Usually simple              | Yes                                                |
| Guarantees completeness           | Requires proof              | Requires correct enumeration                       |
| Complexity                        | Depends on problem          | Depends on search-space size                       |

An exhaustive search may use recursion, iterative enumeration, bit masks or sophisticated traversal mechanisms.

### **2.8 Candidate generation and candidate evaluation**

These are separate responsibilities.

\\[ \text{Search} = \text{Candidate generation} + \text{Candidate evaluation} \\]

For transaction matching:

Candidate generation:

\\[ S=\\{(i,j):0\le i\<j\<n\\} \\]

Candidate evaluation:

\\[ Valid(i,j)\equiv A[i]+A[j]=T \\]

The generator must cover every legal candidate.

The evaluator must correctly classify each candidate.

A defect in either component can produce incorrect results.

### **2.9 Baseline algorithm**

A baseline algorithm is a reference implementation chosen primarily for simplicity, correctness, transparency and reproducibility.

A useful baseline normally has:

| Characteristic             | Purpose                    |
| -------------------------- | -------------------------- |
| Simple control flow        | Easier inspection          |
| Explicit specification     | Clear expected behavior    |
| Minimal optimization       | Fewer hidden assumptions   |
| Deterministic behavior     | Reproducible failures      |
| Independent implementation | Reduced shared-defect risk |
| Known resource limits      | Safe validation workloads  |

A baseline can be slow and still be valuable.

However, its correctness must be established rather than assumed.

### **2.10 Reference oracle**

A reference oracle is a mechanism used to determine the expected result of another implementation.

**Identical input fixture**

**Reference oracle**

Simple exhaustive search\\(\Theta(n^2)\\)

**Optimized candidate**

Hash-based matching\\(O(n+k)\text{ expected}\\)

**Compare normalized outputs**

Detect missing, duplicate or invalid solutions

Here, \\(k\\) denotes the number of matching pairs.

The oracle and optimized algorithm should ideally use different reasoning and implementation strategies.

Two nearly identical implementations can contain the same defect and agree on an incorrect answer.

### **2.11 The oracle problem**

Sometimes determining the expected result is itself difficult.

This is known as the test oracle problem.

Possible approaches include:

- Exhaustive reference implementations for small inputs.
- Independently derived mathematical formulas.
- Known-answer fixtures.
- Differential testing against established implementations.
- Metamorphic properties.
- Formal verification.

No single oracle technique is appropriate for every computational problem.

### **2.12 Computational problem categories**

| Category     | Required output                      |
| ------------ | ------------------------------------ |
| Decision     | Yes or no                            |
| Search       | One valid solution                   |
| Enumeration  | Every valid solution                 |
| Counting     | Number of valid solutions            |
| Optimization | Best feasible solution               |
| Verification | Whether a supplied solution is valid |

These categories are related but not interchangeable.

For pair matching:

- Decision: Does a matching pair exist?
- Search: Return one matching pair.
- Enumeration: Return all matching pairs.
- Counting: How many matching pairs exist?
- Optimization: Which pair is closest to the target?
- Verification: Does the supplied pair satisfy the target?

The required output category directly affects algorithm selection and complexity.

## **03 — Mathematical foundations**

### **3.1 Search-space definition**

A search space is the set of all candidates an algorithm may consider.

For a sequence:

\\[ A=\langle a_0,a_1,\ldots,a\_{n-1}\rangle \\]

the search space for single-element selection is:

\\[ S=\\{0,1,\ldots,n-1\\} \\]

Therefore:

\\[ |S|=n \\]

For pair selection, several different search spaces are possible.

### **3.2 Cartesian product**

Given sets \\(X\\) and \\(Y\\):

\\[ X\times Y = \\{(x,y):x\in X,y\in Y\\} \\]

If:

\\[ |X|=m,\quad |Y|=n \\]

then:

\\[ |X\times Y|=mn \\]

Example:

\\[ X=\\{A,B,C\\} \\]

\\[ Y=\\{1,2\\} \\]

Then:

\\[ X\times Y= \\{(A,1),(A,2),(B,1),(B,2),(C,1),(C,2)\\} \\]

There are six candidates.

Cartesian products occur naturally when combining independent choices.

### **3.3 Ordered pairs with repetition**

For \\(n\\) elements, if both pair positions can independently select any element:

\\[ |S|=n^2 \\]

For \\(n=3\\):

```plaintext
(0,0) (0,1) (0,2)
(1,0) (1,1) (1,2)
(2,0) (2,1) (2,2)
```

This search space includes self-pairs and both orderings of distinct pairs.

### **3.4 Ordered pairs without repetition**

If an element cannot be paired with itself:

\\[ i\ne j \\]

Then the first position has \\(n\\) choices, and the second has \\(n-1\\) choices.

\\[ |S|=n(n-1) \\]

Both \\((i,j)\\) and \\((j,i)\\) remain distinct candidates.

### **3.5 Unordered pairs without repetition**

If order does not matter, we can impose:

\\[ i\<j \\]

This removes self-pairs and symmetric duplicates.

The candidate count is:

\\[ \binom n2=\frac{n(n-1)}2 \\]

Derivation:

\\[ C(n)= (n-1)+(n-2)+\cdots+1 \\]

Using the arithmetic-series formula:

\\[ C(n)=\frac{n(n-1)}2 \\]

This is the search space used by our reference pair-enumeration algorithm.

### **Pair search-space visualizer**

Number of elements

## **6**

Valid candidates

Excluded pairs

Ordered with repetition

# **36**

Ordered distinct

# **30**

Unordered distinct

# **15**

The upper triangular region represents every unordered pair exactly once.

### **3.6 General combinations**

The number of ways to choose \\(k\\) distinct elements from \\(n\\), without considering order, is:

\\[ \binom nk= \frac{n!}{k!(n-k)!} \\]

For fixed \\(k\\):

\\[ \binom nk=\Theta(n^k) \\]

Examples:

| Selection      | Candidate count           |
| -------------- | ------------------------- |
| Single element | \\(n\\)                   |
| Pair           | \\(n(n-1)/2\\)            |
| Triple         | \\(n(n-1)(n-2)/6\\)       |
| Four elements  | \\(n(n-1)(n-2)(n-3)/24\\) |

For 100 elements:

\\[ \binom{100}{2}=4,950 \\]

\\[ \binom{100}{3}=161,700 \\]

\\[ \binom{100}{4}=3,921,225 \\]

Increasing the number of selected elements significantly increases the search space.

### **3.7 Permutations**

The number of possible orderings of \\(n\\) distinct elements is:

\\[ n!=n(n-1)\cdots2\cdot1 \\]

For four elements:

\\[ 4!=24 \\]

For ten elements:

\\[ 10!=3,628,800 \\]

For twenty elements:

\\[ 20!=2,432,902,008,176,640,000 \\]

Factorial search spaces appear in ordering, scheduling, assignment and routing problems.

Stirling's approximation provides a useful growth estimate:

\\[ n!\sim\sqrt{2\pi n} \left(\frac ne\right)^n \\]

Taking logarithms:

\\[ \ln(n!) = n\ln n-n+O(\ln n) \\]

Factorial growth eventually exceeds \\(c^n\\) for every fixed constant \\(c>1\\).

### **3.8 Subsets and power sets**

For each element, there are two independent choices:

- Include it.
- Exclude it.

For \\(n\\) elements:

\\[ |PowerSet(A)|=2^n \\]

The binomial theorem gives an equivalent derivation:

\\[ \sum\_{k=0}^{n}\binom nk=2^n \\]

For three elements:

The binary representation of a leaf identifies its inclusion decisions.

### **3.9 Generalized independent choices**

If a solution consists of \\(d\\) independent decisions with respectively:

\\[ b_1,b_2,\ldots,b_d \\]

possible choices, then:

\\[ |S|=\prod\_{i=1}^{d}b_i \\]

If each decision has exactly \\(b\\) choices:

\\[ |S|=b^d \\]

This is the foundation of exponential enumeration.

For a complete \\(b\\)-ary search tree of depth \\(d\\), where \\(b>1\\), the total number of nodes is:

\\[ N=\sum\_{i=0}^{d}b^i \\]

\\[ N=\frac{b^{d+1}-1}{b-1} \\]

Therefore:

\\[ N=\Theta(b^d) \\]

### **3.10 Search-space growth comparison**

| \\(n\\) | \\(n\\) | \\(\binom n2\\) | \\(2^n\\)     | \\(n!\\)                |
| ------- | ------- | --------------- | ------------- | ----------------------- |
| 5       | 5       | 10              | 32            | 120                     |
| 10      | 10      | 45              | 1,024         | 3,628,800               |
| 15      | 15      | 105             | 32,768        | \\(1.31\times10^{12}\\) |
| 20      | 20      | 190             | 1,048,576     | \\(2.43\times10^{18}\\) |
| 30      | 30      | 435             | 1,073,741,824 | \\(2.65\times10^{32}\\) |

LinearPair enumerationExponentialFactorial

091827362510152030

Vertical values represent log₁₀ of the candidate count. A value of 9 means approximately one billion candidates.

### **3.11 Candidate count versus total runtime**

Enumerating \\(M\\) candidates does not necessarily imply exactly \\(\Theta(M)\\) runtime.

Let:

\\[ G(x)=\text{candidate generation cost} \\]

\\[ E(x)=\text{candidate evaluation cost} \\]

Then:

\\[ T= \sum\_{x\in S}(G(x)+E(x)) \\]

If generation and evaluation are constant-cost:

\\[ T=\Theta(|S|) \\]

If evaluating each subset requires scanning \\(n\\) elements:

\\[ T=\Theta(n2^n) \\]

An incremental recursive subset algorithm can maintain the current sum in its state and reduce the total work to:

\\[ T=\Theta(2^n) \\]

under unit-cost arithmetic, assuming it does not materialize every subset.

The search-space size remains exponential. Only the work per candidate has improved.

### **3.12 Asymptotic notation**

The applicable complexity concepts from the preceding lesson prompt are introduced here.

**Big O — asymptotic upper bound**

\\[ f(n)\in O(g(n)) \\]

if there exist constants \\(c>0\\) and \\(n_0\\) such that:

\\[ 0\le f(n)\le cg(n) \\]

for every \\(n\ge n_0\\).

**Big Omega — asymptotic lower bound**

\\[ f(n)\in\Omega(g(n)) \\]

if:

\\[ f(n)\ge cg(n) \\]

for sufficiently large \\(n\\), with \\(c>0\\).

**Big Theta — asymptotically tight bound**

\\[ f(n)\in\Theta(g(n)) \\]

if there exist positive constants \\(c_1,c_2,n_0\\) such that:

\\[ c_1g(n)\le f(n)\le c_2g(n) \\]

for every \\(n\ge n_0\\).

For pair enumeration:

\\[ C(n)=\frac{n(n-1)}2 \\]

For \\(n\ge2\\):

\\[ \frac{n^2}{4} \le \frac{n(n-1)}2 \le \frac{n^2}{2} \\]

Choose:

\\[ c_1=\frac14,\quad c_2=\frac12,\quad n_0=2 \\]

Therefore:

\\[ \boxed{C(n)\in\Theta(n^2)} \\]

### **3.13 Strict asymptotic bounds**

Little-o describes strictly slower asymptotic growth.

\\[ f(n)\in o(g(n)) \\]

when, for every \\(c>0\\), eventually:

\\[ 0\le f(n)\<cg(n) \\]

For positive \\(g(n)\\), an equivalent limit characterization is:

\\[ \lim\_{n\rightarrow\infty}\frac{f(n)}{g(n)}=0 \\]

For example:

\\[ n\in o(n^2) \\]

Little-omega describes strictly faster asymptotic growth:

\\[ n^2\in\omega(n) \\]

These relationships help distinguish genuine asymptotic improvements from constant-factor optimizations.

### **3.14 Input-size definitions and bit complexity**

The meaning of \\(n\\) must be specified.

For an array problem:

\\[ n=\text{number of elements} \\]

For a numeric problem, the encoded input length may instead be:

\\[ b=\lfloor\log_2 M\rfloor+1 \\]

where \\(M\\) is a positive integer.

An algorithm performing \\(M\\) iterations has:

\\[ T(M)=\Theta(M) \\]

But because \\(M\\) may be proportional to \\(2^b\\):

\\[ T(b)=\Theta(2^b) \\]

An algorithm that appears linear in the numeric value may be exponential in its encoded bit length.

This distinction is fundamental when studying pseudopolynomial algorithms, computational hardness and reductions.

## **04 — Internal architecture and memory layout**

### **4.1 Formal pair-enumeration contract**

Our main implementation will solve the following problem.

Given:

\\[ A=\langle a_0,a_1,\ldots,a\_{n-1}\rangle \\]

and target \\(T\\), return:

\\[ R= \\{(i,j):0\le i\<j\<n \land a_i+a_j=T\\} \\]

The contract includes:

| Property              | Requirement                           |
| --------------------- | ------------------------------------- |
| Distinct indices      | A transaction cannot match itself     |
| Canonical orientation | Always \\(i\<j\\)                     |
| Duplicate amounts     | Supported                             |
| Duplicate pairs       | Forbidden                             |
| Negative amounts      | Supported                             |
| Empty input           | Return an empty result                |
| Input mutation        | Forbidden                             |
| Output order          | Unspecified                           |
| Arithmetic            | Exact within the stated numeric model |

The result contains transaction indices rather than amount pairs.

This is essential because two transactions with the same amount remain distinct transactions.

### **4.2 Baseline state representation**

The baseline algorithm maintains:

```plaintext
values
target
i
j
candidate_count
result_pairs
```

The algorithm does not need to store all candidate pairs simultaneously.

It generates one candidate, evaluates it and discards it unless it satisfies the matching predicate.

### **4.3 Streaming candidate generation**

A poor implementation might first construct all possible pairs:

```plaintext
Generate every pair
Store every pair
Filter stored pairs
Return matches
```

This requires:

\\[ \Theta(n^2) \\]

temporary candidate storage.

A better baseline combines generation and evaluation:

```plaintext
Generate one pair
Evaluate the pair
Store only if valid
Repeat
```

This requires:

\\[ \Theta(1) \\]

auxiliary search state, excluding the result.

Both algorithms examine the same search space, but their memory behavior differs significantly.

### **4.4 C# representation**

A suitable pair representation is:

```csharp
public readonly record struct IndexPair(
    int Left,
    int Right
);
```

A `record struct` is a value type.

When stored in a `List<IndexPair>`, its two integer fields are stored as part of the backing array's elements, rather than requiring a separate reference object for every pair.

The conceptual payload is two 32-bit integers per pair, or eight bytes before considering collection overhead and implementation-specific layout details.

### **4.5 Python representation**

A corresponding Python representation is:

```python
tuple[int, int]
```

In CPython, a tuple is an object containing references to its elements.

A list of pair tuples therefore has additional object and reference overhead compared with a densely stored C# value-type array.

**C# conceptual layout**

**CPython conceptual layout**

These are conceptual representations, not measured byte-level object layouts.

### **4.6 Optimized hash-based architecture**

The optimized algorithm maintains a mapping:

\\[ Seen[value]= \text{indices of previously processed occurrences} \\]

For each current element \\(a_j\\), calculate:

\\[ complement=T-a_j \\]

Every previously encountered index associated with that complement forms a valid pair.

Current element

**3,000 at index 2**

Compute complement

\\(10,000-3,000=7,000\\)

**Previously encountered values**

| Amount | Indices |
| ------ | ------- |
| 4,000  | `[0]`   |
| 7,000  | `[1]`   |

Emit pair `(1, 2)`

Insert `3,000 → [2]`

The optimized implementation uses additional memory to avoid enumerating nonmatching pairs.

This is a classic time-space tradeoff.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Baseline algorithm: exhaustive pair enumeration**

The simplest correct approach is to enumerate every pair of distinct indices exactly once.

```plaintext
FIND-ALL-PAIRS(A, target)

    n ← LENGTH(A)
    result ← empty collection
    examined ← 0

    FOR i ← 0 TO n - 2:

        FOR j ← i + 1 TO n - 1:

            examined ← examined + 1

            IF A[i] + A[j] = target:

                APPEND (i, j) TO result

    RETURN result, examined
```

The inner loop begins at `i + 1` for two reasons:

- It prevents matching an element with itself.
- It prevents examining both `(i,j)` and `(j,i)`.

The algorithm therefore enumerates combinations rather than permutations.

### **5.2 Control-flow architecture**

\#chatgpt-mermaid-\_r_a5l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a5l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a5l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a5l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a5l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a5l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a5l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a5l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a5l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a5l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a5l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a5l\_ p{margin:0;}#chatgpt-mermaid-\_r_a5l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a5l\_ .label text,#chatgpt-mermaid-\_r_a5l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5l\_ .node rect,#chatgpt-mermaid-\_r_a5l\_ .node circle,#chatgpt-mermaid-\_r_a5l\_ .node ellipse,#chatgpt-mermaid-\_r_a5l\_ .node polygon,#chatgpt-mermaid-\_r_a5l\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a5l\_ .rough-node .label text,#chatgpt-mermaid-\_r_a5l\_ .node .label text,#chatgpt-mermaid-\_r_a5l\_ .image-shape .label,#chatgpt-mermaid-\_r_a5l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a5l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a5l\_ .rough-node .label,#chatgpt-mermaid-\_r_a5l\_ .node .label,#chatgpt-mermaid-\_r_a5l\_ .image-shape .label,#chatgpt-mermaid-\_r_a5l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a5l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a5l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a5l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a5l\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a5l\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a5l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a5l\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a5l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a5l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a5l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a5l\_ .icon-shape,#chatgpt-mermaid-\_r_a5l\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a5l\_ .icon-shape p,#chatgpt-mermaid-\_r_a5l\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a5l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a5l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a5l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a5l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a5l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a5l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a5l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a5l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a5l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a5l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a5l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a5l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a5l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a5l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a5l\_ .node rect,#chatgpt-mermaid-\_r_a5l\_ .node circle,#chatgpt-mermaid-\_r_a5l\_ .node ellipse,#chatgpt-mermaid-\_r_a5l\_ .node polygon,#chatgpt-mermaid-\_r_a5l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a5l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a5l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a5l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a5l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Receive values and targetInitialize result and ii below n - 1?Return resultSet j = i + 1j below n?Increment iSum equals target?Append pairIncrement jNoYesNoYesYesNo

### **5.3 Optimized algorithm: complement lookup**

The matching condition is:

\\[ a_i+a_j=T \\]

Rearrange it:

\\[ a_i=T-a_j \\]

Instead of searching every previous element, calculate the required complement and look it up in a hash table.

```plaintext
FIND-ALL-PAIRS-HASH(A, target)

    seen ← empty hash table
    result ← empty collection

    FOR j ← 0 TO n - 1:

        current ← A[j]

        complement ← target - current

        IF complement EXISTS IN seen:

            FOR each i IN seen[complement]:

                APPEND (i, j) TO result

        APPEND j TO seen[current]

    RETURN result
```

The crucial operation order is:

```plaintext
1. Look up complement.
2. Emit matching pairs.
3. Insert current element.
```

Inserting the current element before searching could allow it to match itself.

### **5.4 Why a set is insufficient**

Consider:

```plaintext
A = [5, 5, 5, 5]
target = 10
```

A hash set can establish whether the value `5` has appeared.

However, it cannot directly identify every previous occurrence.

The required output is:

```plaintext
(0,1)
(0,2)
(0,3)
(1,2)
(1,3)
(2,3)
```

A dictionary mapping each amount to a list of indices preserves the necessary information.

| Required output          | Suitable hash representation     |
| ------------------------ | -------------------------------- |
| Whether a pair exists    | Set of values                    |
| One matching pair        | Value → one previous index       |
| Number of matching pairs | Value → occurrence count         |
| Every matching pair      | Value → list of previous indices |

Choosing the appropriate representation depends on the output specification.

### **5.5 Interactive baseline execution simulator**

### **Exhaustive pair-enumeration simulator**

Target amount in cents10,000 cents

Examined

# **0/10**

Matches

# **0**

Remaining

# **10**

\\(4000+7000=11000\\)

This candidate does not satisfy the matching predicate.

Discovered matching pairs

None yet

PreviousExamine pair Reset

### **5.6 General exhaustive-search architecture**

The same structure can be generalized:

```plaintext
EXHAUSTIVE-SEARCH(problem)

    state ← INITIAL-STATE(problem)

    FOR candidate IN GENERATE-CANDIDATES(state):

        IF SATISFIES-CONSTRAINTS(candidate):

            PROCESS-SOLUTION(candidate)
```

The `PROCESS-SOLUTION` operation depends on the problem category.

| Category     | Processing behavior                |
| ------------ | ---------------------------------- |
| Decision     | Return true immediately            |
| Search       | Return the candidate               |
| Enumeration  | Append the candidate               |
| Counting     | Increment a counter                |
| Optimization | Update the best feasible candidate |

This separates candidate enumeration from the required result semantics.

## **06 — Step-by-step worked examples**

### **6.1 Exhaustive banking transaction matching**

Input:

\\[ A=[4000,7000,3000,6000,2000] \\]

\\[ T=10000 \\]

Total candidates:

\\[ \binom52=10 \\]

| Step | Pair  | Calculation            | Match |
| ---- | ----- | ---------------------- | ----- |
| 1    | (0,1) | 4,000 + 7,000 = 11,000 | No    |
| 2    | (0,2) | 4,000 + 3,000 = 7,000  | No    |
| 3    | (0,3) | 4,000 + 6,000 = 10,000 | Yes   |
| 4    | (0,4) | 4,000 + 2,000 = 6,000  | No    |
| 5    | (1,2) | 7,000 + 3,000 = 10,000 | Yes   |
| 6    | (1,3) | 7,000 + 6,000 = 13,000 | No    |
| 7    | (1,4) | 7,000 + 2,000 = 9,000  | No    |
| 8    | (2,3) | 3,000 + 6,000 = 9,000  | No    |
| 9    | (2,4) | 3,000 + 2,000 = 5,000  | No    |
| 10   | (3,4) | 6,000 + 2,000 = 8,000  | No    |

Final result:

\\[ R=\\{(0,3),(1,2)\\} \\]

### **6.2 Hash-based execution trace**

The same input is processed in index order.

| j | Current | Complement | Previous matching indices | Emitted pairs |
| - | ------- | ---------- | ------------------------- | ------------- |
| 0 | 4,000   | 6,000      | None                      | None          |
| 1 | 7,000   | 3,000      | None                      | None          |
| 2 | 3,000   | 7,000      | `[1]`                     | (1,2)         |
| 3 | 6,000   | 4,000      | `[0]`                     | (0,3)         |
| 4 | 2,000   | 8,000      | None                      | None          |

Final result:

\\[ R=\\{(1,2),(0,3)\\} \\]

The order differs from the baseline, but the mathematical result set is identical.

### **6.3 Interactive hash-table execution**

### **Complement lookup simulator**

**Seen dictionary**

Empty

**Matching pairs**

None

Next complement lookup\\(10000-4000=6000\\)

Complement not found.

PreviousProcess elementReset

### **6.4 Duplicate-heavy input**

Input:

```plaintext
[5, 5, 5, 5]
target = 10
```

| Current index | Previously stored indices | New pairs |
| ------------- | ------------------------- | --------- |
| 0             | None                      | 0         |
| 1             | `[0]`                     | 1         |
| 2             | `[0,1]`                   | 2         |
| 3             | `[0,1,2]`                 | 3         |

Total:

\\[ 0+1+2+3=6 \\]

In general, if all \\(n\\) elements equal half the target:

\\[ k=\binom n2 \\]

Even the hash-based algorithm must produce quadratically many results.

### **6.5 Negative amounts**

Input:

```plaintext
[-5, 8, -2, 3]
target = 3
```

Matching pairs:

```plaintext
(0,1): -5 + 8 = 3
```

Negative numbers do not invalidate complement lookup.

However, they can invalidate other optimizations that assume all values are nonnegative.

### **6.6 Edge conditions**

| Input       | Target | Expected result |
| ----------- | ------ | --------------- |
| `[]`        | 0      | Empty           |
| `[5]`       | 10     | Empty           |
| `[5,5]`     | 10     | `(0,1)`         |
| `[0,0,0]`   | 0      | Three pairs     |
| `[1,2,3]`   | 100    | Empty           |
| `[-5,5]`    | 0      | `(0,1)`         |
| `[2,2,3,3]` | 5      | Four pairs      |

### **6.7 Counterexample: inserting before searching**

Incorrect algorithm:

```python
for j, value in enumerate(values):

    seen.setdefault(value, []).append(j)

    for i in seen.get(target - value, []):

        result.append((i, j))
```

For:

```plaintext
values = [5]
target = 10
```

It produces:

```plaintext
(0,0)
```

This violates:

\\[ i\<j \\]

The problem is not the hash table. It is the order of state transitions.

## **07 — Correctness proofs and invariants**

### **7.1 Formal baseline specification**

Define the legal candidate space:

\\[ S_n=\\{(i,j):0\le i\<j\<n\\} \\]

Define the matching predicate:

\\[ M(i,j)\equiv A[i]+A[j]=T \\]

The required result is:

\\[ R^\*=\\{p\in S_n:M(p)\\} \\]

A correct enumeration algorithm must establish:

**Soundness**

\\[ R\subseteq R^\* \\]

Every emitted pair is valid.

**Completeness**

\\[ R^\*\subseteq R \\]

Every valid pair is emitted.

Combining these:

\\[ R=R^\* \\]

The implementation must additionally avoid duplicate emissions.

### **7.2 Baseline loop invariant**

At the beginning of the outer iteration for index \\(i\\):

\\[ R= \\{(p,q)\in S_n: p\<i\land M(p,q)\\} \\]

In other words, all valid pairs whose first index precedes \\(i\\) have already been emitted.

Within the inner loop, before examining \\((i,j)\\):

\\[ R= \\{(p,q)\in S_n: p\<i\land M(p,q)\\} \\]

\\[ \cup \\{(i,q):i\<q\<j\land M(i,q)\\} \\]

This invariant describes exactly the processed region of the triangular search space.

### **7.3 Initialization**

Initially:

\\[ i=0,\quad R=\emptyset \\]

No legal pair has a first index smaller than zero.

Therefore, the outer invariant holds.

At the start of the first inner iteration:

\\[ j=i+1 \\]

No second index satisfies:

\\[ i\<q\<j \\]

The inner invariant also holds.

### **7.4 Maintenance**

Suppose the inner invariant holds before examining \\((i,j)\\).

There are two cases.

If:

\\[ M(i,j)=True \\]

the algorithm appends \\((i,j)\\).

Otherwise, it leaves the result unchanged.

After incrementing \\(j\\), the result contains exactly the valid pairs from the enlarged processed region.

Thus, the inner invariant is preserved.

When the inner loop finishes, every legal pair whose first index is \\(i\\) has been examined.

Incrementing \\(i\\) therefore preserves the outer invariant.

### **7.5 Exit correctness**

For \\(n\ge2\\), the outer loop completes when:

\\[ i=n-1 \\]

Every legal pair satisfies:

\\[ p\le n-2 \\]

Therefore:

\\[ p\<i \\]

The outer invariant implies:

\\[ R=R^\* \\]

For \\(n=0\\) or \\(n=1\\), the legal candidate space is empty, and the algorithm correctly returns an empty result.

### **7.6 Termination**

For the inner loop:

\\[ V\_{inner}=n-j \\]

For the outer loop:

\\[ V\_{outer}=n-1-i \\]

Each corresponding loop decreases its ranking function.

Alternatively, define the total number of unexamined legal pairs:

\\[ V=\binom n2-examined \\]

Every candidate evaluation reduces this quantity by one.

Since the candidate space is finite, enumeration terminates.

### **7.7 Uniqueness proof**

Each pair is emitted only during the unique iteration where:

\\[ i=p,\quad j=q \\]

Because both loop indices progress monotonically through their ranges, no legal pair is examined twice.

Consequently, the baseline cannot emit duplicate index pairs.

### **7.8 Hash-based loop invariant**

Before processing index \\(j\\), define:

\\[ Seen_j(v)= \\{i:0\le i\<j\land A[i]=v\\} \\]

The hash-table invariant is:

\\[ Seen[v]=Seen_j(v) \\]

for every value, interpreting absent keys as empty collections.

The output invariant is:

\\[ R= \\{(p,q): 0\le p\<q\<j \land A[p]+A[q]=T\\} \\]

These two invariants are sufficient to prove correctness.

### **7.9 Hash-based initialization**

Initially:

\\[ j=0 \\]

No elements have been processed.

Therefore:

\\[ Seen=\emptyset \\]

and:

\\[ R=\emptyset \\]

Both invariants hold.

### **7.10 Hash-based maintenance**

At index \\(j\\), compute:

\\[ c=T-A[j] \\]

By the hash-table invariant:

\\[ Seen[c]= \\{i:0\le i\<j\land A[i]=c\\} \\]

Substituting the definition of \\(c\\):

\\[ Seen[c]= \\{i:0\le i\<j \land A[i]+A[j]=T\\} \\]

Therefore, iterating over `Seen[c]` emits exactly the valid pairs whose second index is \\(j\\).

No other pairs need to be generated.

After emitting those pairs, insert \\(j\\) into:

\\[ Seen[A[j]] \\]

The dictionary now represents all indices smaller than \\(j+1\\).

Both invariants are preserved.

### **7.11 Hash-based exit and termination**

At termination:

\\[ j=n \\]

The output invariant becomes:

\\[ R= \\{(p,q): 0\le p\<q\<n \land A[p]+A[q]=T\\} \\]

Thus:

\\[ R=R^\* \\]

The ranking function:

\\[ V=n-j \\]

decreases once per outer iteration.

Each inner iteration traverses a finite list of previous indices.

The algorithm terminates under the assumed finite-input and terminating-dictionary-operation model.

### **7.12 Equivalence theorem**

Both implementations have been shown to satisfy the same specification.

Therefore:

\\[ R\_{baseline}=R^\* \\]

\\[ R\_{hash}=R^\* \\]

By transitivity:

\\[ \boxed{R\_{baseline}=R\_{hash}} \\]

This establishes semantic equivalence independently of their execution strategies.

Their runtime complexities may differ substantially.

### **7.13 Correctness versus arithmetic overflow**

The algebraic transformation:

\\[ a_i+a_j=T \iff a_i=T-a_j \\]

is valid over mathematical integers.

It is not automatically valid as implemented using unchecked fixed-width arithmetic when the intended contract is mathematical integer equality.

For example:

```csharp
int a = int.MaxValue;
int b = 1;
```

Under unchecked 32-bit arithmetic:

```plaintext
a + b = -2147483648
```

This could produce a false match.

Our C# implementation will accept 32-bit input amounts and a 64-bit target, perform widened addition and guard the complement calculation against overflow.

Python integers provide arbitrary-precision arithmetic, subject to available memory.

## **08 — Time and space complexity**

### **8.1 Exact baseline operation count**

The baseline evaluates:

\\[ C(n)=\sum\_{i=0}^{n-2}(n-i-1) \\]

Substitute:

\\[ r=n-i-1 \\]

Then:

\\[ C(n)=\sum\_{r=1}^{n-1}r \\]

Therefore:

\\[ \boxed{C(n)=\frac{n(n-1)}2} \\]

This is the exact number of candidate-sum comparisons.

### **8.2 Baseline runtime**

Let:

- \\(n\\): input length.
- \\(k\\): number of matching pairs.
- \\(c_e\\): candidate evaluation cost.
- \\(c_o\\): output emission cost.

Then:

\\[ T(n,k)= c_0+c_e\frac{n(n-1)}2+c_ok \\]

Since:

\\[ 0\le k\le\frac{n(n-1)}2 \\]

we obtain:

\\[ T(n,k)=\Theta(n^2) \\]

for the all-pairs enumeration contract under unit-cost arithmetic and amortized constant-time output append.

### **8.3 Best, average and worst cases**

For exhaustive enumeration:

| Case               | Matching pairs  | Candidates examined |
| ------------------ | --------------- | ------------------- |
| No matches         | 0               | \\(\binom n2\\)     |
| Sparse matches     | Small \\(k\\)   | \\(\binom n2\\)     |
| Every pair matches | \\(\binom n2\\) | \\(\binom n2\\)     |

The baseline has quadratic candidate-evaluation cost regardless of match distribution.

A decision algorithm that returns immediately after finding a match has different bounds:

\\[ T\_{best}(n)=\Theta(1) \\]

\\[ T\_{worst}(n)=\Theta(n^2) \\]

Average-case analysis requires a probability distribution over inputs or matching-pair positions.

### **8.4 Expected hash-based runtime**

The hash-based algorithm performs:

- \\(n\\) complement lookups.
- \\(n\\) insertions or updates.
- \\(k\\) pair emissions.

Under expected constant-time hash-table operations:

\\[ T(n,k)=\Theta(n+k) \\]

This is an **output-sensitive complexity bound**.

When:

\\[ k=O(n) \\]

the expected runtime is linear.

When:

\\[ k=\Theta(n^2) \\]

the runtime is quadratic.

### **8.5 Hash-table worst-case behavior**

Hash-table operations are not universally guaranteed to be constant-time.

Adversarial collisions, expensive hashing or implementation-specific behavior may increase operation costs.

For a conventional hash table with worst-case linear lookup:

\\[ T\_{worst}(n,k)=O(n^2+k) \\]

Therefore, expected and worst-case complexity must be distinguished.

The expected bound also assumes that integer hashing and equality comparisons have bounded cost.

### **8.6 Output-size lower bound**

Any algorithm explicitly returning \\(k\\) distinct pairs must perform at least:

\\[ \Omega(k) \\]

output work.

For:

```plaintext
A = [0, 0, ..., 0]
target = 0
```

every pair matches.

Therefore:

\\[ k=\frac{n(n-1)}2 \\]

and:

\\[ T(n)=\Omega(n^2) \\]

No algorithm can explicitly materialize every matching pair in universally linear time.

A compressed representation or a counting-only algorithm changes the output contract and may avoid this lower bound.

### **8.7 Space complexity**

| Algorithm                       | Auxiliary space   | Output space    |
| ------------------------------- | ----------------- | --------------- |
| Streaming baseline              | \\(\Theta(1)\\)   | \\(\Theta(k)\\) |
| Materialized candidate baseline | \\(\Theta(n^2)\\) | \\(\Theta(k)\\) |
| Hash-based enumeration          | \\(\Theta(n)\\)   | \\(\Theta(k)\\) |
| Hash-based decision             | \\(O(n)\\)        | \\(\Theta(1)\\) |
| Hash-based counting             | \\(O(n)\\)        | \\(\Theta(1)\\) |

The hash-based enumeration stores every processed index.

If there are \\(d\\) distinct values, it also maintains \\(d\\) dictionary entries.

Since:

\\[ d\le n \\]

the total auxiliary space remains:

\\[ \Theta(n) \\]

### **8.8 Search-space scalability calculator**

### **Exhaustive pair-search capacity estimator**

Input elements

## **10,000**

Assumed candidate evaluations per second10 million / secondExhaustive candidate count

# **49,995,000**

Estimated baseline duration

# **5.00 seconds**

Hash complement lookups

# **10,000**

Analytical estimates, not benchmark measurements. Hash lookups and candidate comparisons have different costs; result generation is excluded from the estimate.

### **8.9 Exponential search feasibility**

Suppose a hypothetical implementation can evaluate ten million candidates per second.

| Input size | Subsets                 | Estimated enumeration time |
| ---------- | ----------------------- | -------------------------- |
| 20         | 1,048,576               | 0.105 seconds              |
| 30         | 1,073,741,824           | 107 seconds                |
| 40         | \\(1.10\times10^{12}\\) | 30.5 hours                 |
| 50         | \\(1.13\times10^{15}\\) | 3.57 years                 |
| 60         | \\(1.15\times10^{18}\\) | 3,653 years                |

These estimates assume constant-cost candidate processing and uninterrupted execution.

They illustrate why improving hardware alone cannot generally solve exponential scaling problems.

### **8.10 Growth rates and asymptotic dominance**

For sufficiently large \\(n\\):

\\[ 1\prec\log n\prec n\prec n\log n \prec n^2\prec n^3\prec2^n\prec n! \\]

log₂ nnn log₂ nn²

03K6K9K12K1020304050100

Asymptotic notation describes growth, not absolute execution time.

### **8.11 Constant factors and crossover points**

Consider two hypothetical implementations:

\\[ T_A(n)=2n^2 \\]

\\[ T_B(n)=100n \\]

Solve the crossover:

\\[ 2n^2=100n \\]

For positive \\(n\\):

\\[ n=50 \\]

For \\(n<50\\), the quadratic implementation is cheaper under this model.

For \\(n>50\\), the linear implementation is cheaper.

### **Algorithm crossover explorer**

Input size

## **30**

Quadratic baseline: 2n²

1,800

Linear candidate: 100n

3,000

The quadratic baseline has lower modeled cost.

Illustrative cost functions. The actual crossover depends on implementation, workload and hardware.

This is why small-input baselines can sometimes be preferable in production.

### **8.12 Sequential, nested and dependent loops**

Sequential loops:

```python
for i in range(n):
    operation()

for j in range(n):
    operation()
```

\\[ T(n)=n+n=2n=\Theta(n) \\]

Independent nested loops:

```python
for i in range(n):
    for j in range(n):
        operation()
```

\\[ T(n)=n^2 \\]

Dependent triangular loops:

```python
for i in range(n):
    for j in range(i + 1, n):
        operation()
```

\\[ T(n)=\frac{n(n-1)}2=\Theta(n^2) \\]

Logarithmic loops:

```python
i = 1

while i < n:
    i *= 2
```

After \\(k\\) iterations:

\\[ i=2^k \\]

The loop stops when:

\\[ 2^k\ge n \\]

Therefore, for \\(n\ge1\\):

\\[ k=\lceil\log_2n\rceil \\]

Geometrically increasing inner work:

```python
i = 1

while i < n:
    for j in range(i):
        operation()

    i *= 2
```

For \\(n=2^k\\):

\\[ T(n)=1+2+4+\cdots+2^{k-1} \\]

\\[ T(n)=2^k-1=n-1 \\]

Thus:

\\[ T(n)=\Theta(n) \\]

A nested loop is not automatically quadratic.

## **09 — Implementation from scratch in C#**

### **9.1 Implementation contract**

The following standalone implementation targets modern .NET and uses:

| Component            | Representation              |
| -------------------- | --------------------------- |
| Transaction amounts  | `int[]`                     |
| Target               | `long`                      |
| Index pair           | Immutable record struct     |
| Baseline result      | List of matching pairs      |
| Work instrumentation | 64-bit counters             |
| Optimized index      | `Dictionary<int,List<int>>` |
| Arithmetic           | Widened and guarded         |

The 32-bit amount domain is an instructional choice. Production banking systems may require a different amount range and explicit currency metadata.

### **9.2 Complete standalone implementation**

```csharp
using System;
using System.Collections.Generic;
using System.Linq;

public readonly record struct IndexPair(
    int Left,
    int Right
);

public sealed record MatchResult(
    List<IndexPair> Pairs,
    long CandidatesExamined,
    long ComplementLookups
);

public static class PairMatching
{
    // Reference oracle.
    public static MatchResult Baseline(
        int[] values,
        long target)
    {
        ArgumentNullException.ThrowIfNull(values);

        var result = new List<IndexPair>();

        long examined = 0;

        for (int i = 0; i < values.Length; i++)
        {
            for (int j = i + 1;
                 j < values.Length;
                 j++)
            {
                examined++;

                long sum =
                    (long)values[i] + values[j];

                if (sum == target)
                {
                    result.Add(
                        new IndexPair(i, j));
                }
            }
        }

        return new MatchResult(
            result,
            examined,
            0);
    }

    // Optimized candidate.
    public static MatchResult HashBased(
        int[] values,
        long target)
    {
        ArgumentNullException.ThrowIfNull(values);

        var seen =
            new Dictionary<int, List<int>>();

        var result =
            new List<IndexPair>();

        long lookups = 0;

        // No sum of two Int32 values can
        // lie outside these boundaries.
        long minSum = 2L * int.MinValue;
        long maxSum = 2L * int.MaxValue;

        if (target < minSum ||
            target > maxSum)
        {
            return new MatchResult(
                result,
                0,
                0);
        }

        for (int j = 0;
             j < values.Length;
             j++)
        {
            int current = values[j];

            long complement =
                target - current;

            lookups++;

            if (complement >= int.MinValue &&
                complement <= int.MaxValue &&
                seen.TryGetValue(
                    (int)complement,
                    out var matchingIndices))
            {
                foreach (int i in matchingIndices)
                {
                    result.Add(
                        new IndexPair(i, j));
                }
            }

            if (!seen.TryGetValue(
                current,
                out var indices))
            {
                indices = new List<int>();

                seen.Add(
                    current,
                    indices);
            }

            indices.Add(j);
        }

        return new MatchResult(
            result,
            0,
            lookups);
    }

    public static long CandidateCount(int n)
    {
        if (n < 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(n));
        }

        return (long)n * (n - 1) / 2;
    }
}

public static class Program
{
    private static void Require(
        bool condition,
        string message)
    {
        if (!condition)
        {
            throw new Exception(message);
        }
    }

    private static void Compare(
        int[] values,
        long target)
    {
        int[] original =
            (int[])values.Clone();

        MatchResult baseline =
            PairMatching.Baseline(
                values,
                target);

        MatchResult optimized =
            PairMatching.HashBased(
                values,
                target);

        var expected =
            baseline.Pairs.ToHashSet();

        var actual =
            optimized.Pairs.ToHashSet();

        Require(
            expected.SetEquals(actual),
            "Result sets differ.");

        Require(
            expected.Count ==
                baseline.Pairs.Count,
            "Baseline contains duplicates.");

        Require(
            actual.Count ==
                optimized.Pairs.Count,
            "Optimized result contains duplicates.");

        Require(
            baseline.CandidatesExamined ==
                PairMatching.CandidateCount(
                    values.Length),
            "Incorrect candidate count.");

        Require(
            values.SequenceEqual(original),
            "Input was modified.");

        foreach (IndexPair pair in actual)
        {
            Require(
                pair.Left >= 0 &&
                pair.Left < pair.Right &&
                pair.Right < values.Length,
                "Invalid pair indices.");

            Require(
                (long)values[pair.Left] +
                    values[pair.Right] == target,
                "Invalid matching pair.");
        }
    }

    public static void Main()
    {
        Compare(
            new[] { 4000, 7000, 3000, 6000, 2000 },
            10000);

        Compare(Array.Empty<int>(), 0);

        Compare(new[] { 5 }, 10);

        Compare(new[] { 5, 5, 5, 5 }, 10);

        Compare(new[] { -5, 8, -2, 3 }, 3);

        Compare(new[] { 0, 0, 0 }, 0);

        Compare(
            new[] { int.MaxValue, int.MaxValue },
            2L * int.MaxValue);

        Compare(
            new[] { int.MinValue, int.MinValue },
            2L * int.MinValue);

        Compare(
            new[] { int.MaxValue, 1 },
            int.MinValue);

        Compare(
            new[] { 1, 2 },
            long.MaxValue);

        var fixture =
            new[] { 4000, 7000, 3000, 6000, 2000 };

        MatchResult reference =
            PairMatching.Baseline(
                fixture,
                10000);

        MatchResult candidate =
            PairMatching.HashBased(
                fixture,
                10000);

        Console.WriteLine(
            $"Matches: {reference.Pairs.Count}");

        Console.WriteLine(
            $"Baseline candidates: " +
            $"{reference.CandidatesExamined}");

        Console.WriteLine(
            $"Complement lookups: " +
            $"{candidate.ComplementLookups}");

        foreach (IndexPair pair in reference.Pairs)
        {
            Console.WriteLine(
                $"({pair.Left}, {pair.Right})");
        }

        Console.WriteLine(
            "Deterministic checks passed.");
    }
}
```

### **9.3 Running the implementation**

```bash
dotnet new console -n PairMatchingLab
cd PairMatchingLab
```

Replace `Program.cs` with the complete listing.

```bash
dotnet run -c Release
```

Expected output:

```plaintext
Matches: 2
Baseline candidates: 10
Complement lookups: 5
(0, 3)
(1, 2)
Deterministic checks passed.
```

### **9.4 Important implementation details**

**Widening before addition**

```csharp
long sum = (long)values[i] + values[j];
```

The cast must occur before the addition.

This would be incorrect for our mathematical integer contract:

```csharp
long sum = (long)(values[i] + values[j]);
```

The addition could already have overflowed before conversion.

**Complement range validation**

The optimized implementation first rejects targets outside the possible sum range.

It then calculates the complement using `long` and converts it to `int` only if representable.

**Duplicate handling**

The dictionary stores a list of indices rather than one index.

**Output comparison**

The tests use sets because the specification does not require identical result ordering.

They separately compare list lengths to set sizes to ensure duplicate emissions are not silently ignored.

### **9.5 Instrumentation interpretation**

`CandidatesExamined` and `ComplementLookups` represent different abstract operations.

A complement lookup can discover zero, one or many matching pairs.

The counters should not be interpreted as equivalent CPU instructions or directly interchangeable execution costs.

### **9.6 Execution status**

I checked the available execution environment for the .NET SDK. It was not available.

The C# implementation and deterministic tests are supplied as standalone code, but have not been compiled or executed here.

## **10 — Implementation from scratch in Python**

### **10.1 Complete standalone implementation**

The following two core functions are the same implementations used in the actual differential tests and performance experiment later in this lesson.

```python
from collections.abc import Sequence

IndexPair = tuple[int, int]


def baseline(
    values: Sequence[int],
    target: int
) -> list[IndexPair]:

    return [
        (i, j)
        for i in range(len(values))
        for j in range(i + 1, len(values))
        if values[i] + values[j] == target
    ]


def hashed(
    values: Sequence[int],
    target: int
) -> list[IndexPair]:

    seen: dict[int, list[int]] = {}

    result: list[IndexPair] = []

    for j, value in enumerate(values):

        complement = target - value

        for i in seen.get(complement, ()):

            result.append((i, j))

        seen.setdefault(value, []).append(j)

    return result
```

The input contract assumes a stable sequence of integers with constant-time indexing, such as a list or tuple.

The type hints document the intended input domain; they do not enforce it at runtime.

### **10.2 Explicit instrumented baseline**

For educational tracing, the comprehension can be expanded.

```python
from dataclasses import dataclass


@dataclass
class MatchResult:

    pairs: list[IndexPair]

    candidates_examined: int

    complement_lookups: int


def baseline_instrumented(
    values: Sequence[int],
    target: int
) -> MatchResult:

    result: list[IndexPair] = []

    examined = 0

    for i in range(len(values)):

        for j in range(i + 1, len(values)):

            examined += 1

            if values[i] + values[j] == target:

                result.append((i, j))

    return MatchResult(
        pairs=result,
        candidates_examined=examined,
        complement_lookups=0
    )
```

### **10.3 Instrumented hash-based implementation**

```python
def hashed_instrumented(
    values: Sequence[int],
    target: int
) -> MatchResult:

    seen: dict[int, list[int]] = {}

    result: list[IndexPair] = []

    lookups = 0

    for j, value in enumerate(values):

        complement = target - value

        lookups += 1

        for i in seen.get(complement, ()):

            result.append((i, j))

        seen.setdefault(value, []).append(j)

    return MatchResult(
        pairs=result,
        candidates_examined=0,
        complement_lookups=lookups
    )
```

Example invocation:

```python
values = [
    4000,
    7000,
    3000,
    6000,
    2000
]

target = 10000

reference = baseline_instrumented(
    values,
    target
)

candidate = hashed_instrumented(
    values,
    target
)

print(reference)

print(candidate)
```

Expected output:

```plaintext
MatchResult(
    pairs=[(0, 3), (1, 2)],
    candidates_examined=10,
    complement_lookups=0
)

MatchResult(
    pairs=[(1, 2), (0, 3)],
    candidates_examined=0,
    complement_lookups=5
)
```

### **10.4 Deterministic validation**

```python
def validate_result(
    values: Sequence[int],
    target: int,
    pairs: list[IndexPair]
) -> None:

    assert len(pairs) == len(set(pairs))

    for i, j in pairs:

        assert 0 <= i < j < len(values)

        assert values[i] + values[j] == target


def deterministic_tests() -> None:

    cases = [
        ([], 0, []),

        ([5], 10, []),

        ([5, 5], 10, [(0, 1)]),

        (
            [0, 0, 0],
            0,
            [(0, 1), (0, 2), (1, 2)]
        ),

        (
            [-5, 8, -2, 3],
            3,
            [(0, 1)]
        ),

        (
            [4000, 7000, 3000, 6000, 2000],
            10000,
            [(0, 3), (1, 2)]
        ),

        (
            [10**100, -(10**100)],
            0,
            [(0, 1)]
        )
    ]

    for values, target, expected in cases:

        original = values.copy()

        reference = baseline(values, target)

        candidate = hashed(values, target)

        assert sorted(reference) == sorted(expected)

        assert sorted(candidate) == sorted(expected)

        assert values == original

        validate_result(
            values,
            target,
            reference
        )

        validate_result(
            values,
            target,
            candidate
        )

    print("Deterministic checks passed")
```

### **10.5 Exhaustive differential testing**

We can validate both algorithms across every array of length zero through six over the domain:

\\[ D=\\{-2,-1,0,1,2\\} \\]

Every possible sum lies between −4 and 4.

Therefore, test every target in:

\\[ T=\\{-4,-3,\ldots,4\\} \\]

```python
from itertools import product


def exhaustive_validation() -> int:

    checked = 0

    for n in range(7):

        for values in product(
            range(-2, 3),
            repeat=n
        ):

            for target in range(-4, 5):

                expected = baseline(
                    values,
                    target
                )

                actual = hashed(
                    values,
                    target
                )

                assert sorted(expected) == sorted(actual)

                checked += 1

    return checked
```

Sorting the output lists ensures that differing enumeration order is ignored while duplicate multiplicity remains visible.

### **10.6 Deriving the exhaustive validation size**

There are:

\\[ \sum\_{n=0}^{6}5^n \\]

possible arrays.

Using the geometric-series formula:

\\[ \frac{5^7-1}{5-1} = 19,531 \\]

Each array is tested against nine targets.

Therefore:

\\[ 19,531\times9 = \boxed{175,779} \\]

input-target combinations.

### **10.7 Randomized differential testing**

```python
import random


def randomized_validation(
    trials: int = 1000,
    seed: int = 42
) -> None:

    rng = random.Random(seed)

    for _ in range(trials):

        n = rng.randrange(101)

        values = [
            rng.randrange(-100, 101)
            for _ in range(n)
        ]

        target = rng.randrange(-200, 201)

        expected = baseline(
            values,
            target
        )

        actual = hashed(
            values,
            target
        )

        assert sorted(expected) == sorted(actual)
```

This complements exhaustive small-state testing with larger arrays and a broader numeric domain.

### **10.8 Actual Python execution results**

I executed the baseline and hash-based core functions against the exhaustive and randomized validation domains.

Exhaustive input-target combinations

# **175,779**

All passed

Randomized comparisons

# **1,000**

All passed

| Validation parameter      | Actual result |
| ------------------------- | ------------- |
| Runtime                   | Python 3.13.5 |
| Architecture              | x86-64        |
| Exhaustive lengths        | 0–6           |
| Exhaustive element domain | −2 through 2  |
| Exhaustive targets        | −4 through 4  |
| Randomized lengths        | 0–100         |
| Randomized seed           | 42            |
| Differential failures     | 0             |

The executed core functions were the concise `baseline` and `hashed` implementations in Section 10.1.

The expanded instrumented versions and separate deterministic harness are supplied for local execution and were not separately run.

### **10.9 C# versus Python implementation tradeoffs**

| Property               | C#                                    | Python                                 |
| ---------------------- | ------------------------------------- | -------------------------------------- |
| Integer representation | Fixed-width `int` and `long`          | Arbitrary precision                    |
| Pair representation    | Value-type record struct              | Tuple object                           |
| Hash storage           | `Dictionary`                          | `dict`                                 |
| Dynamic result storage | `List<T>`                             | `list`                                 |
| Type checking          | Primarily compile-time                | Type hints are not runtime enforcement |
| Arithmetic overflow    | Requires explicit handling            | No fixed-width integer overflow        |
| Runtime allocation     | Managed objects and value-type arrays | Python objects and references          |

Both languages implement the same mathematical algorithm, but their practical cost models differ.

## **11 — Standard library and source-code investigation**

### **11.1 Python&#x20;**`itertools.combinations`

Python provides a standard-library mechanism for enumerating combinations.

```python
from itertools import combinations


def combinations_oracle(
    values: Sequence[int],
    target: int
) -> list[IndexPair]:

    result = []

    for i, j in combinations(
        range(len(values)),
        2
    ):

        if values[i] + values[j] == target:

            result.append((i, j))

    return result
```

The combinations iterator expresses the legal search space directly.

It avoids explicitly implementing the nested-loop boundaries.

The number of generated pairs remains:

\\[ \binom n2 \\]

### **11.2 Why combinations of indices matter**

Consider:

```python
values = [5, 5, 5]
```

Enumerating combinations of values produces:

```plaintext
(5,5)
(5,5)
(5,5)
```

These are three distinct positional combinations, but their displayed values are identical.

Enumerating indices instead produces:

```plaintext
(0,1)
(0,2)
(1,2)
```

This preserves transaction identity.

### **11.3 Python&#x20;**`itertools.product`

Cartesian-product enumeration:

```python
from itertools import product

for candidate in product(
    [0, 1],
    repeat=3
):
    print(candidate)
```

Output:

```plaintext
(0, 0, 0)
(0, 0, 1)
(0, 1, 0)
(0, 1, 1)
(1, 0, 0)
(1, 0, 1)
(1, 1, 0)
(1, 1, 1)
```

This provides a convenient reference implementation for independent binary choices.

The iterator does not need to materialize all eight outputs simultaneously.

However, `product` maintains input pools internally, so iterator-based enumeration does not imply zero auxiliary memory.

### **11.4 Python&#x20;**`dict`**&#x20;lookup**

Conceptually:

```python
indices = seen.get(complement, ())
```

performs a key lookup and returns the associated collection or an empty tuple.

The following operation:

```python
seen.setdefault(value, []).append(j)
```

ensures that an index list exists.

One subtle performance consideration is that the empty-list argument is evaluated before `setdefault` is called, even when the key already exists.

An alternative implementation is:

```python
indices = seen.get(value)

if indices is None:

    indices = []

    seen[value] = indices

indices.append(j)
```

This avoids constructing an unnecessary default list for existing keys, at the cost of different control flow.

Which variant is faster should be measured rather than assumed.

### **11.5 C#&#x20;**`Dictionary.TryGetValue`

```csharp
if (seen.TryGetValue(
    complement,
    out var indices))
{
    // Use indices.
}
```

This expresses lookup and existence checking in one API operation.

A less efficient pattern may perform two lookups:

```csharp
if (seen.ContainsKey(complement))
{
    var indices = seen[complement];
}
```

The dictionary's internal implementation determines the exact cost.

### **11.6 Runtime source investigation targets**

| Runtime        | Source file                 | Investigation focus                          |
| -------------- | --------------------------- | -------------------------------------------- |
| CPython 3.13.5 | `Modules/itertoolsmodule.c` | Product and combination iterators            |
| CPython 3.13.5 | `Objects/dictobject.c`      | Dictionary lookup and insertion              |
| CPython 3.13.5 | `Objects/listobject.c`      | Dynamic output growth                        |
| .NET 10        | `Dictionary.cs`             | Hash lookup, collision handling and resizing |
| .NET 10        | `List.cs`                   | Backing-array growth                         |

Pinned source references:

- [CPython itertools implementation](https://github.com/python/cpython/blob/v3.13.5/Modules/itertoolsmodule.c?utm_source=chatgpt.com)
- [CPython dictionary implementation](https://github.com/python/cpython/blob/v3.13.5/Objects/dictobject.c?utm_source=chatgpt.com)
- [CPython list implementation](https://github.com/python/cpython/blob/v3.13.5/Objects/listobject.c?utm_source=chatgpt.com)
- [.NET Dictionary implementation](https://github.com/dotnet/runtime/blob/v10.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/Dictionary.cs?utm_source=chatgpt.com)
- [.NET List implementation](https://github.com/dotnet/runtime/blob/v10.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/List.cs?utm_source=chatgpt.com)

These are pinned investigation targets. The exact source files were not retrieved and inspected during this lesson, so implementation-specific optimizations are not presented as verified source findings.

## **12 — Performance benchmarking and optimization**

### **12.1 Benchmark objective**

Compare the actual execution costs of:

1. Exhaustive pair enumeration.
2. Hash-based pair enumeration.

Both implementations return every matching index pair.

This is essential for a fair comparison.

Comparing an all-pairs baseline against an optimized algorithm that returns only the first pair would compare different computational problems.

### **12.2 Benchmark harness**

The following reproduces the structure of the executed Python experiment.

```python
import random
import statistics
import time


def benchmark(function, values, target):

    # Warmup.
    function(values, target)

    samples = []

    for _ in range(5):

        start = time.perf_counter_ns()

        function(values, target)

        elapsed = (
            time.perf_counter_ns() - start
        )

        samples.append(
            round(elapsed / 1_000_000, 5)
        )

    return samples, statistics.median(samples)


rng = random.Random(42)

for n in (100, 1000, 3000):

    values = [
        rng.randrange(
            -1000000,
            1000001
        )
        for _ in range(n)
    ]

    target = 0

    print(
        "Input size:",
        n,
        "Matches:",
        len(baseline(values, target))
    )

    for function in (baseline, hashed):

        samples, median = benchmark(
            function,
            values,
            target
        )

        print(
            function.__name__,
            samples,
            median
        )
```

### **12.3 Actual benchmark environment**

| Parameter            | Configuration                                 |
| -------------------- | --------------------------------------------- |
| Runtime              | Python 3.13.5                                 |
| Architecture         | x86-64                                        |
| Input sizes          | 100, 1,000, 3,000                             |
| Input distribution   | Uniformly generated integers                  |
| Integer range        | −1,000,000 through 1,000,000                  |
| Target               | 0                                             |
| Seed                 | 42                                            |
| Warmup               | One invocation per implementation and size    |
| Repetitions          | Five                                          |
| Timer                | `time.perf_counter_ns()`                      |
| Timing scope         | Algorithm execution including output creation |
| Input generation     | Excluded                                      |
| CPU model            | Not recorded for this experiment              |
| Allocation profiling | Not performed                                 |

### **12.4 Actual measured results**

All times are median milliseconds.

| Input size | Matches | Baseline  | Hash-based | Observed ratio |
| ---------- | ------- | --------- | ---------- | -------------- |
| 100        | 0       | 0.15019   | 0.01282    | 11.7×          |
| 1,000      | 1       | 19.20577  | 0.14661    | 131.0×         |
| 3,000      | 1       | 186.14123 | 0.56115    | 331.7×         |

Exhaustive baselineHash-based

0 ms55 ms110 ms165 ms220 ms1001,0003,000

Measured median runtime at 3,000 elements

Exhaustive baseline

**186.14123 ms**

Hash-based

**0.56115 ms**

# **331.7×**

Observed baseline-to-hash median ratio for this specific sparse-match workload.

### **12.5 Raw benchmark samples**

All values are milliseconds.

| n     | Algorithm | Five measured samples                                 |
| ----- | --------- | ----------------------------------------------------- |
| 100   | Baseline  | 0.15600, 0.15179, 0.15019, 0.14983, 0.14966           |
| 100   | Hash      | 0.01495, 0.01282, 0.01171, 0.01147, 0.10318           |
| 1,000 | Baseline  | 18.97149, 19.53566, 19.20577, 19.27486, 19.16788      |
| 1,000 | Hash      | 0.15513, 0.14661, 0.14527, 0.22346, 0.14145           |
| 3,000 | Baseline  | 201.89305, 186.03033, 186.14123, 187.46194, 185.52664 |
| 3,000 | Hash      | 0.51643, 0.48672, 0.75260, 0.56115, 0.56140           |

The 100-element hash workload contains a noticeably slower sample.

The cause was not investigated, so it should not be attributed to garbage collection, scheduling or another specific mechanism without evidence.

Using the median reduces sensitivity to isolated timing outliers.

### **12.6 Analytical operation counts**

| Input size | Baseline candidate comparisons | Hash complement attempts |
| ---------- | ------------------------------ | ------------------------ |
| 100        | 4,950                          | 100                      |
| 1,000      | 499,500                        | 1,000                    |
| 3,000      | 4,498,500                      | 3,000                    |

Baseline candidate evaluations

Complement attempts

01.5M3M4.5M6M1001,0003,000

These counts are derived mathematically from the implementation structure.

They are not hardware instruction measurements.

### **12.7 Measured scaling**

Increasing the input from 1,000 to 3,000 multiplies \\(n\\) by three.

The expected baseline growth is approximately:

\\[ 3^2=9 \\]

Observed baseline growth:

\\[ \frac{186.14123}{19.20577} \approx9.69 \\]

The sparse-output hash algorithm has expected linear growth.

Observed hash growth:

\\[ \frac{0.56115}{0.14661} \approx3.83 \\]

The measurements are consistent with the predicted difference in growth rates, but do not independently establish asymptotic complexity.

### **12.8 Dense-output workloads**

The measured experiment deliberately used a broad numeric range, producing very few matching pairs.

Consider instead:

```python
values = [0] * n
target = 0
```

Now:

\\[ k=\frac{n(n-1)}2 \\]

| n     | Output pairs |
| ----- | ------------ |
| 100   | 4,950        |
| 1,000 | 499,500      |
| 3,000 | 4,498,500    |

Both algorithms must produce all these pairs.

The optimized algorithm avoids unsuccessful candidate comparisons, but cannot avoid the required output work.

Dense-output benchmark timings were not measured in this lesson.

### **12.9 Benchmark limitations**

The experiment used a shared execution environment, five repetitions and one sparse-match input distribution per size.

It did not measure:

- Peak memory consumption or allocation volume.
- CPU cache misses or branch mispredictions.
- Adversarial hash collisions.
- Dense-output workloads.
- C# execution times.
- The actual small-input crossover point.

Consequently, the measured speedup should not be generalized to all workloads.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Problem transformations**

A problem transformation converts an instance of one computational problem into an instance of another.

Suppose:

\\[ f:X\rightarrow Y \\]

maps original instances into transformed instances.

If an algorithm solves the transformed problem:

\\[ y=f(x) \\]

we may recover an original solution through:

\\[ Solution_X(x)= g(x,Solution_Y(f(x))) \\]

A complete transformation requires both:

- Correct mapping of instances.
- Correct interpretation or reconstruction of solutions.

### **13.2 Reduction correctness versus reduction efficiency**

These are independent properties.

**Reduction correctness**

The transformed problem preserves the required answer.

**Reduction efficiency**

The transformation and solution reconstruction consume acceptable computational resources.

Suppose:

\\[ T_X(n) = T_f(n) + T_Y(m) + T_g(n,m) \\]

where:

\\[ m=|f(x)| \\]

Even if \\(T_Y(m)\\) is linear, the overall algorithm may be exponential if \\(f\\) produces an exponentially large transformed instance.

A correct reduction is not necessarily an efficient reduction.

### **13.3 Many-one reductions**

For decision problems represented as languages \\(L_A\\) and \\(L_B\\), a many-one reduction is a computable function \\(f\\) such that:

\\[ x\in L_A \iff f(x)\in L_B \\]

The equivalence must hold in both directions.

Original decision instance \\(x\\)

Problem A

Transformation \\(f(x)\\)

Solver for Problem B

**Yes**

Original answer: Yes

**No**

Original answer: No

If \\(f\\) is computable in polynomial time, this is a polynomial-time many-one reduction.

The reduction direction is important:

\\[ A\le_m B \\]

means that a solver for B can be used to solve A through the transformation.

It does not automatically imply that A can solve B.

### **13.4 Example: zero-sum pair to target-sum pair**

Define problem A:

> Does a sequence contain two distinct elements whose sum is zero?

Define problem B:

> Does a sequence contain two distinct elements whose sum equals a supplied target?

The reduction is:

\\[ f(A)=(A,0) \\]

Correctness:

\\[ \exists i\<j:A[i]+A[j]=0 \\]

if and only if the target-sum instance \\((A,0)\\) has a matching pair.

The transformation simply supplies the target zero.

It preserves yes and no answers and is polynomial-time computable.

### **13.5 A more substantive reduction: subset sum to partition**

The subset-sum decision problem asks:

> Given nonnegative integers \\(A\\) and target \\(T\\), does some subset sum to \\(T\\)?

The partition decision problem asks:

> Can a collection be divided into two groups with equal sums?

Let:

\\[ S=\sum\_{a\in A}a \\]

Assume:

\\[ 0\le T\le S \\]

Construct:

\\[ B=A\cup\\{2S-T,S+T\\} \\]

Here, the union denotes adding two new indexed elements, retaining duplicates.

The total is:

\\[ \sum B=S+(2S-T)+(S+T)=4S \\]

An equal partition must therefore have sum:

\\[ 2S \\]

For \\(S>0\\), the two new elements cannot belong to the same partition group because their sum is:

\\[ 3S>2S \\]

Thus, one group contains \\(2S-T\\), together with original elements summing to:

\\[ 2S-(2S-T)=T \\]

Conversely, if a subset of the original elements sums to \\(T\\), combining it with \\(2S-T\\) produces a group of sum \\(2S\\). The remaining elements also sum to \\(2S\\).

Therefore:

\\[ SubsetSum(A,T) \iff Partition(B) \\]

For \\(S=0\\), the valid target is zero, and both instances are trivially satisfiable.

Targets outside the valid range can be mapped directly to a fixed no-instance.

This transformation is polynomial in the encoded input length: summation and the construction of two additional integers require polynomial-time arithmetic.

The reduction establishes correctness independently of whether either problem has an efficient general solver.

### **13.6 Decision-to-search transformation**

A decision algorithm returns only:

```plaintext
True or False
```

A search algorithm must return a witness.

Suppose we have an oracle:

```python
exists_pair(values, target) -> bool
```

Can we recover a pair using only that oracle?

Yes, through repeated restriction of the input.

One simple strategy is:

1. Establish that a solution exists.
2. Tentatively remove an element.
3. Ask whether a solution still exists.
4. Keep the removal if the answer is yes.
5. Continue until no further removal preserves a solution.

For pair existence, an inclusion-minimal satisfiable collection contains exactly two elements.

The procedure uses repeated decision-oracle calls to construct a witness.

### **13.7 Standalone Python decision-to-search example**

```python
def pair_exists(values, target):

    seen = set()

    for value in values:

        if target - value in seen:

            return True

        seen.add(value)

    return False


def recover_pair_with_decision(
    values,
    target
):

    if not pair_exists(values, target):

        return None

    remaining = list(enumerate(values))

    position = 0

    while len(remaining) > 2:

        candidate = (
            remaining[:position]
            + remaining[position + 1:]
        )

        candidate_values = [
            value
            for _, value in candidate
        ]

        if pair_exists(
            candidate_values,
            target
        ):

            remaining = candidate

        else:

            position += 1

    return (
        remaining[0][0],
        remaining[1][0]
    )
```

The algorithm maintains the invariant:

\\[ ExistsPair(remaining,T)=True \\]

Every successful removal preserves satisfiability.

An element that cannot be removed without destroying satisfiability remains necessary after further removals, because the existence predicate is monotone under adding elements.

The algorithm therefore eventually reaches two elements that form a valid pair.

This is an illustrative oracle-based transformation, not the most efficient practical pair-search algorithm.

It can make \\(O(n)\\) oracle calls, each operating on up to \\(n\\) elements.

### **13.8 Optimization-to-decision transformation**

Consider the optimization problem:

\\[ OPT= \min\_{i\<j} |A[i]+A[j]-T| \\]

We want the pair whose sum is closest to the target.

Define a threshold decision predicate:

\\[ D(\delta)\equiv \exists i\<j: |A[i]+A[j]-T|\le\delta \\]

This predicate is monotonic.

If:

\\[ D(\delta)=True \\]

then:

\\[ D(\delta')=True \\]

for every:

\\[ \delta'\ge\delta \\]

The optimal value is the smallest threshold for which the decision predicate is true.

For integer thresholds bounded by \\(U\\), binary search requires:

\\[ O(\log(U+1)) \\]

decision calls, with constant additional handling for \\(U=0\\).

### **13.9 Interactive optimization-to-decision example**

### **Threshold decision oracle**

Input values: [2, 5, 9, 12]Target sum: 15Allowed error δ: 0

| Pair   | Sum | Error | Feasible |
| ------ | --- | ----- | -------- |
| 2 + 5  | 7   | 8     |          |
| 2 + 9  | 11  | 4     |          |
| 2 + 12 | 14  | 1     |          |
| 5 + 9  | 14  | 1     |          |
| 5 + 12 | 17  | 2     |          |
| 9 + 12 | 21  | 6     |          |

Decision result

# **False**

Optimal error

# **1**

### **13.10 Optimization value using binary search**

```python
def closest_pair_error(
    values,
    target
):

    if len(values) < 2:

        raise ValueError(
            "At least two values required"
        )

    def feasible(threshold):

        for i in range(len(values)):

            for j in range(
                i + 1,
                len(values)
            ):

                error = abs(
                    values[i]
                    + values[j]
                    - target
                )

                if error <= threshold:

                    return True

        return False

    low = 0

    high = abs(
        values[0]
        + values[1]
        - target
    )

    while low < high:

        middle = (
            low + (high - low) // 2
        )

        if feasible(middle):

            high = middle

        else:

            low = middle + 1

    return low
```

The binary-search invariant is:

\\[ OPT\in[low,high] \\]

The initial upper bound is feasible because it is the error of an actual pair.

If the midpoint is feasible:

\\[ OPT\le middle \\]

Otherwise:

\\[ OPT>middle \\]

The interval strictly shrinks until:

\\[ low=high=OPT \\]

This illustrative implementation uses a quadratic decision oracle.

Its worst-case runtime is:

\\[ O(n^2\log(U+1)) \\]

with constant-time return when \\(U=0\\).

A direct exhaustive optimization scan takes only:

\\[ \Theta(n^2) \\]

Therefore, this transformation is correct but not an optimization for this particular oracle.

It demonstrates why reduction correctness and efficiency must be evaluated separately.

### **13.11 Arbitrary computable versus polynomial-time reductions**

A computable reduction is required to terminate and preserve the specified answers.

A polynomial-time reduction additionally requires:

\\[ T_f(n)=O(n^c) \\]

for some fixed constant \\(c\\).

Suppose a transformation first solves the original problem using exponential exhaustive search and then produces a trivial yes-instance or no-instance of another problem.

The transformation may be computable and correct.

But it does not establish an efficient algorithm.

Polynomial-time reductions are particularly important in computational complexity because they preserve polynomial-time solvability through composition.

### **13.12 Tractability and intractability**

A problem is commonly regarded as theoretically tractable when it admits a polynomial-time algorithm under the relevant computational model.

Examples of polynomial bounds:

\\[ O(n),\quad O(n\log n),\quad O(n^2) \\]

Examples of superpolynomial bounds:

\\[ O(2^n),\quad O(n!) \\]

However, polynomial does not automatically mean practical.

An \\(O(n^{100})\\) algorithm can be unusable.

Similarly, exponential algorithms can be useful when the relevant input parameter is small.

### **13.13 Introduction to P, NP and NP-hardness**

| Class       | Informal definition                                                                                   |
| ----------- | ----------------------------------------------------------------------------------------------------- |
| P           | Decision problems solvable in polynomial time                                                         |
| NP          | Decision problems whose yes-instances have polynomial-size certificates verifiable in polynomial time |
| NP-hard     | At least as hard as every problem in NP under the specified reduction                                 |
| NP-complete | Problems that are both in NP and NP-hard                                                              |

An important relationship is:

\\[ P\subseteq NP \\]

Whether:

\\[ P=NP \\]

remains an open mathematical problem.

The existence of an exponential brute-force algorithm does not prove that the underlying problem requires exponential time.

Formal computational hardness will be studied later in the roadmap, particularly Lesson 170.

### **13.14 Computability limits**

Computational complexity asks:

> How many resources are required to solve a problem?

Computability asks:

> Does an algorithm solving the problem exist at all?

Some problems are undecidable.

The classical halting problem asks whether an arbitrary program terminates on a supplied input.

No algorithm can correctly decide this for every arbitrary program-input combination in the general model.

A standard contradiction argument assumes a universal halting decider \\(H(P,x)\\), then constructs a program that behaves oppositely to the prediction made about itself.

The contradiction shows that the assumed universal decider cannot exist.

This differs fundamentally from an algorithm being too slow.

| Problem category     | Meaning                                         |
| -------------------- | ----------------------------------------------- |
| Efficiently solvable | An appropriately efficient algorithm exists     |
| Expensively solvable | Known or required computational costs are large |
| Open complexity      | The best possible complexity is not established |
| Undecidable          | No total algorithm solves every valid instance  |

### **13.15 Pseudopolynomial complexity**

Consider subset sum with nonnegative integer inputs and target \\(T\\).

A dynamic programming algorithm may have runtime:

\\[ O(nT) \\]

This is polynomial in the numeric value \\(T\\).

However, representing \\(T\\) requires only:

\\[ b=\Theta(\log T) \\]

bits.

Consequently:

\\[ O(nT)=O(n2^b) \\]

in the worst case with respect to target bit length.

This is called pseudopolynomial complexity.

It is an important distinction for financial algorithms involving integer monetary amounts, capacities or budget constraints.

### **13.16 Algorithm selection framework**

| Requirement                                        | Candidate technique                                               |
| -------------------------------------------------- | ----------------------------------------------------------------- |
| Small input and transparent correctness            | Exhaustive baseline                                               |
| Find whether a pair exists                         | Hash set                                                          |
| Return one matching pair                           | Hash map to one index                                             |
| Return all matching pairs                          | Hash map to index lists                                           |
| Count matching pairs                               | Frequency map                                                     |
| Sorted input and pair existence                    | Two-pointer scan                                                  |
| Small subset-selection domain                      | Exhaustive subset enumeration                                     |
| Nonnegative integer subset sum with bounded target | Dynamic programming                                               |
| Large combinatorial optimization                   | Structural algorithms, pruning or approximation where appropriate |
| Validate optimized implementation                  | Independent bounded reference oracle                              |

The correct technique is derived from the problem's constraints and output requirements.

## **14 — Guided LeetCode solutions**

No LeetCode assignments are included.

This lesson concentrates on problem decomposition, reference algorithms, search-space derivations, reductions and implementation correctness before platform-specific practice.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Synthetic banking reconciliation oracle**

Consider a fictional batch of transaction records.

| Index | Transaction ID | Amount in cents |
| ----- | -------------- | --------------- |
| 0     | TX1001         | 4,000           |
| 1     | TX1002         | 7,000           |
| 2     | TX1003         | 3,000           |
| 3     | TX1004         | 6,000           |
| 4     | TX1005         | 2,000           |
| 5     | TX1006         | 4,000           |
| 6     | TX1007         | 6,000           |
| 7     | TX1008         | −2,000          |
| 8     | TX1009         | 12,000          |

Target:

\\[ T=10000 \\]

### **15.1 Search-space derivation**

There are nine transactions.

\\[ C(9)=\frac{9\times8}{2}=36 \\]

The baseline examines exactly 36 candidate pairs.

The expected matching pairs are:

| Pair  | Transaction IDs | Sum    |
| ----- | --------------- | ------ |
| (0,3) | TX1001 + TX1004 | 10,000 |
| (0,6) | TX1001 + TX1007 | 10,000 |
| (1,2) | TX1002 + TX1003 | 10,000 |
| (3,5) | TX1004 + TX1006 | 10,000 |
| (5,6) | TX1006 + TX1007 | 10,000 |
| (7,8) | TX1008 + TX1009 | 10,000 |

These expected results are derived directly from the fixture.

### **15.2 Standalone laboratory code**

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class Transaction:

    transaction_id: str

    amount_cents: int


transactions = [
    Transaction("TX1001", 4000),
    Transaction("TX1002", 7000),
    Transaction("TX1003", 3000),
    Transaction("TX1004", 6000),
    Transaction("TX1005", 2000),
    Transaction("TX1006", 4000),
    Transaction("TX1007", 6000),
    Transaction("TX1008", -2000),
    Transaction("TX1009", 12000)
]

amounts = [
    tx.amount_cents
    for tx in transactions
]

target = 10000

reference = baseline_instrumented(
    amounts,
    target
)

optimized = hashed_instrumented(
    amounts,
    target
)

assert sorted(reference.pairs) == sorted(
    optimized.pairs
)

assert reference.candidates_examined == 36

assert len(reference.pairs) == 6

for i, j in sorted(reference.pairs):

    left = transactions[i]

    right = transactions[j]

    print(
        left.transaction_id,
        right.transaction_id,
        left.amount_cents
        + right.amount_cents
    )
```

This laboratory uses only the standalone functions defined in this lesson.

The nine-transaction fixture and instrumented harness are provided with analytically derived expected results; this exact laboratory listing was not separately executed.

### **15.3 Production reconciliation architecture**

A realistic reconciliation engine requires additional constraints beyond equal monetary sums.

Transaction sources

Ledger · Payment events · Settlement records

Normalize and validate

Currency · Amount · Identity · Timestamp

Safe candidate partitioning

Currency · Business date · Account scope

**Bounded oracle**

Validation environment

**Optimized matcher**

Operational workload

Business-rule verification

Candidate conflicts · Duplicate events · Eligibility

Auditable reconciliation outcomes

The architecture is conceptual.

The implemented algorithms identify amount-based candidate pairs only.

They do not establish that two transactions represent the same economic event or that a candidate should be automatically settled.

### **15.4 Partitioning correctness**

Suppose matching requires equal currencies.

The global input can be partitioned by currency:

\\[ A=A\_{USD}\cup A\_{SGD}\cup A\_{EUR} \\]

If the specification prohibits cross-currency matching, independent matching within each partition is correct.

For partition sizes:

\\[ n_1,n_2,\ldots,n_p \\]

the total baseline work is:

\\[ C=\sum\_{r=1}^{p}\binom{n_r}{2} \\]

For equally sized partitions:

\\[ n_r=\frac np \\]

approximately:

\\[ C\approx p\frac{(n/p)^2}{2} \\]

\\[ C\approx\frac{n^2}{2p} \\]

Partitioning can reduce work substantially.

But partitioning by business date is only safe if the matching specification excludes cross-date pairs or separately processes them.

### **15.5 Partitioning capacity simulator**

### **Safe partitioning and candidate reduction**

Total transactions: 100,000Independent partitions: 10Global exhaustive candidates

# **4,999,950,000**

Partition-local candidates

# **499,950,000**

# **90.00% fewer candidates**

Assumes balanced partitions and a specification that prohibits every cross-partition match.

### **Laboratory 2 — Exhaustive subset-sum baseline**

Pair matching selects exactly two elements.

Subset sum generalizes the problem to any subset.

Given:

\\[ A=[3,5,8,10] \\]

and:

\\[ T=13 \\]

the search space contains:

\\[ 2^4=16 \\]

subsets.

Valid solutions include:

\\[ \\{3,10\\} \\]

and:

\\[ \\{5,8\\} \\]

### **15.6 Bit-mask enumeration**

Every subset can be represented using an \\(n\\)-bit integer.

For four elements:

| Mask   | Selected elements |
| ------ | ----------------- |
| `0000` | Empty             |
| `0001` | 3                 |
| `0010` | 5                 |
| `0011` | 3, 5              |
| `0100` | 8                 |
| `0110` | 5, 8              |
| `1001` | 3, 10             |
| `1111` | 3, 5, 8, 10       |

The bit test:

```python
mask & (1 << i)
```

determines whether element \\(i\\) belongs to the subset.

### **15.7 Python exhaustive subset-sum implementation**

```python
def subset_sum_baseline(
    values: Sequence[int],
    target: int
) -> list[tuple[int, ...]]:

    n = len(values)

    if n > 20:

        raise ValueError(
            "Input exceeds laboratory search budget"
        )

    result = []

    for mask in range(1 << n):

        total = 0

        indices = []

        for i in range(n):

            if mask & (1 << i):

                total += values[i]

                indices.append(i)

        if total == target:

            result.append(tuple(indices))

    return result
```

Expected invocation:

```python
print(
    subset_sum_baseline(
        [3, 5, 8, 10],
        13
    )
)
```

Expected output:

```plaintext
[(1, 2), (0, 3)]
```

Complexity:

\\[ T(n)=\Theta(n2^n) \\]

The input-size guard prevents accidentally initiating an unbounded educational workload.

### **15.8 Incremental recursive enumeration**

We can avoid recalculating the entire subset sum for every candidate.

```python
def subset_sum_incremental(
    values: Sequence[int],
    target: int
) -> list[tuple[int, ...]]:

    n = len(values)

    if n > 20:

        raise ValueError(
            "Input exceeds laboratory search budget"
        )

    result = []

    selected = []

    def search(index, current_sum):

        if index == n:

            if current_sum == target:

                result.append(
                    tuple(selected)
                )

            return

        # Exclude current element.
        search(
            index + 1,
            current_sum
        )

        # Include current element.
        selected.append(index)

        search(
            index + 1,
            current_sum + values[index]
        )

        # Restore parent state.
        selected.pop()

    search(0, 0)

    return result
```

The invariant at recursive entry is:

\\[ current\\\_sum= \sum\_{i\in selected}A[i] \\]

and every selected index is smaller than the current recursion index.

The include branch updates the sum incrementally.

The exclude branch preserves it.

The `pop()` operation restores the parent's selection state before returning.

### **15.9 Recursive enumeration complexity**

A complete binary tree of depth \\(n\\) has:

\\[ 2^{n+1}-1 \\]

nodes.

With constant work per internal node:

\\[ T\_{traversal}(n)=\Theta(2^n) \\]

However, returning each matching subset requires copying its indices.

Let:

\\[ L=\sum\_{s\in R}|s| \\]

be the total number of emitted indices.

Then:

\\[ T(n,L)=\Theta(2^n+L) \\]

Auxiliary recursion space:

\\[ S\_{aux}(n)=\Theta(n) \\]

Output space:

\\[ S\_{output}(n)=\Theta(k+L) \\]

where \\(k\\) is the number of returned subsets.

This is another example of output-sensitive analysis.

### **15.10 C# subset-sum baseline**

```csharp
using System;
using System.Collections.Generic;

public static class SubsetSearch
{
    public static List<int[]> Enumerate(
        int[] values,
        long target)
    {
        ArgumentNullException.ThrowIfNull(values);

        int n = values.Length;

        if (n > 20)
        {
            throw new ArgumentException(
                "Input exceeds search budget.");
        }

        var result = new List<int[]>();

        int limit = 1 << n;

        for (int mask = 0;
             mask < limit;
             mask++)
        {
            long total = 0;

            var selected = new List<int>();

            for (int i = 0; i < n; i++)
            {
                if ((mask & (1 << i)) != 0)
                {
                    total += values[i];

                    selected.Add(i);
                }
            }

            if (total == target)
            {
                result.Add(
                    selected.ToArray());
            }
        }

        return result;
    }
}
```

The 20-element guard also ensures that the shift expression remains within the intended 32-bit range.

These subset-sum implementations are standalone illustrative laboratory code and were not executed in this lesson.

### **Laboratory 3 — Reduction validation**

We can independently validate the subset-sum-to-partition transformation on a bounded domain.

```python
def subset_sum_exists(values, target):

    n = len(values)

    for mask in range(1 << n):

        total = 0

        for i in range(n):

            if mask & (1 << i):

                total += values[i]

        if total == target:

            return True

    return False


def partition_exists(values):

    total = sum(values)

    if total % 2 != 0:

        return False

    return subset_sum_exists(
        values,
        total // 2
    )


def reduce_subset_sum_to_partition(
    values,
    target
):

    if any(value < 0 for value in values):

        raise ValueError(
            "Nonnegative input required"
        )

    total = sum(values)

    if target < 0 or target > total:

        return [1]

    return [
        *values,
        2 * total - target,
        total + target
    ]
```

Validation harness:

```python
from itertools import product


def validate_reduction():

    checked = 0

    for n in range(5):

        for values in product(
            range(4),
            repeat=n
        ):

            for target in range(
                -1,
                sum(values) + 2
            ):

                transformed = (
                    reduce_subset_sum_to_partition(
                        values,
                        target
                    )
                )

                original_answer = (
                    subset_sum_exists(
                        values,
                        target
                    )
                )

                transformed_answer = (
                    partition_exists(
                        transformed
                    )
                )

                assert (
                    original_answer
                    == transformed_answer
                )

                checked += 1

    return checked
```

This laboratory demonstrates how to validate a reduction independently of its mathematical proof.

The code is supplied for reproduction and has not been executed here.

### **Laboratory 4 — Choosing a feasible oracle domain**

Reference oracles should have explicit resource budgets.

For pair enumeration:

\\[ \frac{n(n-1)}2\le B \\]

where \\(B\\) is the maximum permitted candidate count.

Solving the quadratic inequality:

\\[ n^2-n-2B\le0 \\]

gives:

\\[ n\le \frac{1+\sqrt{1+8B}}2 \\]

Therefore:

\\[ n\_{max}= \left\lfloor \frac{1+\sqrt{1+8B}}2 \right\rfloor \\]

For a budget of one million candidate evaluations:

\\[ n\_{max}=1414 \\]

For subset enumeration:

\\[ 2^n\le B \\]

Therefore:

\\[ n\_{max}=\lfloor\log_2B\rfloor \\]

With the same budget:

\\[ n\_{max}=19 \\]

### **Reference oracle budget calculator**

Maximum candidate evaluations1,000,000

Maximum pair-enumeration input

# **1,414**

Elements

Maximum subset-enumeration input

# **19**

Elements

Candidate-count limits only. Evaluation cost, output size, memory and execution deadlines may require smaller domains.

This provides a mathematical basis for choosing exhaustive-testing limits rather than selecting arbitrary input sizes.

## **16 — Technical summary, official references and next lesson**

### **16.1 Core mathematical formulas**

| Concept                     | Formula                                                 |
| --------------------------- | ------------------------------------------------------- |
| Cartesian product           | \\(\prod_i b_i\\)                                       |
| Ordered pairs               | \\(n^2\\)                                               |
| Ordered distinct pairs      | \\(n(n-1)\\)                                            |
| Unordered distinct pairs    | \\(n(n-1)/2\\)                                          |
| Combinations                | \\(\binom nk\\)                                         |
| Permutations                | \\(n!\\)                                                |
| Subsets                     | \\(2^n\\)                                               |
| Complete binary search tree | \\(2^{n+1}-1\\)                                         |
| Polynomial reduction        | \\(x\in A\iff f(x)\in B\\) with polynomial-time \\(f\\) |
| Threshold optimization      | \\(\min\\{\delta:D(\delta)\\}\\)                        |

### **16.2 Algorithm complexity summary**

| Algorithm                                 | Time                            | Auxiliary space          |
| ----------------------------------------- | ------------------------------- | ------------------------ |
| Exhaustive pair enumeration               | \\(\Theta(n^2)\\)               | \\(\Theta(1)\\)          |
| Hash pair enumeration                     | Expected \\(\Theta(n+k)\\)      | \\(\Theta(n)\\)          |
| Hash pair decision                        | Expected \\(O(n)\\)             | \\(O(n)\\)               |
| Hash pair counting                        | Expected \\(\Theta(n)\\)        | \\(O(n)\\)               |
| Exhaustive triple enumeration             | \\(\Theta(n^3)\\)               | \\(\Theta(1)\\)          |
| Bit-mask subset enumeration               | \\(\Theta(n2^n)\\)              | \\(O(n)\\)               |
| Incremental subset enumeration            | \\(\Theta(2^n+L)\\)             | \\(\Theta(n)\\)          |
| Permutation enumeration with full outputs | \\(\Theta(n\cdot n!)\\)         | Implementation-dependent |
| Binary threshold search                   | \\(O(\log(U+1))\\) oracle calls | Oracle-dependent         |

Here:

- \\(k\\) is the number of matching pairs.
- \\(L\\) is the total number of indices emitted across matching subsets.
- \\(U\\) is the upper threshold bound.

Auxiliary space excludes materialized output storage.

### **16.3 Fundamental engineering distinctions**

| Concepts                          | Essential distinction                                           |
| --------------------------------- | --------------------------------------------------------------- |
| Decomposition vs optimization     | Smaller conceptual components do not necessarily reduce runtime |
| Brute force vs exhaustive search  | Direct strategy versus systematic candidate coverage            |
| Decision vs enumeration           | One Boolean answer versus every valid solution                  |
| Soundness vs completeness         | No invalid outputs versus no missing outputs                    |
| Correctness vs efficiency         | Valid behavior versus resource consumption                      |
| Expected vs worst-case complexity | Distribution-dependent performance versus maximum cost          |
| Polynomial vs pseudopolynomial    | Encoded input length versus numeric magnitude                   |
| Computability vs complexity       | Existence of an algorithm versus cost of executing it           |
| Proof vs testing                  | Mathematical guarantee versus observed implementation evidence  |

### **16.4 Actual lesson-local evidence**

The two Python pair-matching core implementations agreed on all **175,779 exhaustive input-target combinations** and all **1,000 randomized cases**.

The measured sparse-match benchmark at 3,000 elements produced median times of 186.14123 ms for the exhaustive baseline and 0.56115 ms for the hash-based implementation.

The C# SDK was unavailable, so C# compilation and execution could not be performed. The expanded instrumentation, subset-sum laboratories, reduction-validation harness and pinned runtime source investigations remain unexecuted.

The pair-matching contract deliberately uses exact integer amounts, stable inputs, distinct indices and unspecified output order. The synthetic banking architecture is illustrative rather than a production reconciliation system.

### **16.5 Official and academic references**

| Reference                                                                                                                                                           | Relevant subject                              |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------- |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                          | Algorithm fundamentals and complexity         |
| [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com)          | Algorithm design, reductions and optimization |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)            | Combinatorics, logic and proofs               |
| [Open Data Structures](https://opendatastructures.org/?utm_source=chatgpt.com)                                                                                      | Data structures and cost models               |
| [Python itertools documentation](https://docs.python.org/3/library/itertools.html?utm_source=chatgpt.com)                                                           | Cartesian products and combinations           |
| [Python dictionary documentation](https://docs.python.org/3/library/stdtypes.html?utm_source=chatgpt.com#mapping-types-dict)                                        | Hash-based mappings                           |
| [.NET Dictionary documentation](https://learn.microsoft.com/en-us/dotnet/api/system.collections.generic.dictionary-2?utm_source=chatgpt.com)                        | Typed hash tables                             |
| [.NET checked and unchecked arithmetic](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/checked-and-unchecked?utm_source=chatgpt.com) | Arithmetic correctness                        |
| [Python time documentation](https://docs.python.org/3/library/time.html?utm_source=chatgpt.com)                                                                     | Performance measurement                       |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                              | Controlled .NET benchmarking                  |

Supplementary reference: [Algorithms — tamnd](https://brain.tamnd.com/programming/algorithms/?utm_source=chatgpt.com).

Recommended books:

- *Introduction to Algorithms* — Cormen, Leiserson, Rivest and Stein.
- *Algorithm Design* — Jon Kleinberg and Éva Tardos.
- *Introduction to the Theory of Computation* — Michael Sipser.
- *The Algorithm Design Manual* — Steven Skiena.

### **16.6 Engineering methodology to retain**

01

**Define the problem**

Specify inputs, outputs and constraints.

02

**Derive the search space**

Determine what constitutes a legal candidate.

03

**Decompose responsibilities**

Separate generation, evaluation and result construction.

04

**Build a correct baseline**

Prefer simplicity and transparent reasoning.

05

**Prove correctness**

Establish soundness, completeness and termination.

06

**Analyze computational costs**

Include search size, evaluation cost and output size.

07

**Exploit problem structure**

Use indexing, ordering, reductions or other valid transformations.

08

**Validate independently**

Compare the optimized candidate with a bounded oracle.

09

**Benchmark equivalent workloads**

Measure actual costs and document limitations.

The central principle of this lesson is:

**Establish a simple, correct baseline before attempting sophisticated optimization.**

A reference algorithm remains useful even after a faster implementation replaces it in production.

## **Next lesson prompt**

The canonical next lesson is confirmed from our updated roadmap: **Lesson 007 — Testing, Debugging & Edge Conditions.**&#x20;

dsa-engineering-master-roadmap(1).md



## **Lesson 007 — Testing, Debugging & Edge Conditions**

Start Lesson 007 — Testing, Debugging & Edge Conditions.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Teach me in full technical detail, including software testing fundamentals, algorithm validation, test oracles, unit testing, integration testing, property-based testing, differential testing, randomized testing, exhaustive finite-state testing, metamorphic testing, mutation testing, boundary-value analysis, equivalence partitioning, input-domain modeling, reproducible random seeds, counterexample generation, shrinking, failure corpus replay, regression testing, debugging methodology, execution tracing, assertions, defensive programming and runtime invariant verification.

Include empty inputs, null references, duplicate values, negative numbers, integer overflow, underflow, floating-point precision, NaN, invalid indices, off-by-one errors, aliasing, unintended mutation, termination defects, recursion limits and adversarial inputs.

Explain mathematical test-domain partitions, combinatorial coverage, oracle independence, false-positive and false-negative test outcomes, permutation invariance, scaling properties, and the distinction between empirical software validation and mathematical correctness proofs.

Include standalone C# implementations using xUnit where supported, Python implementations using unittest, pytest or property-based testing tools where supported, deterministic fixtures, reproducible randomized validation, mutation-based defect demonstrations, actual execution evidence and synthetic enterprise banking laboratories.

Distinguish actual software test results from illustrative implementations and proposed production designs.

No cumulative projects, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

Start Lesson 007&#x20;
