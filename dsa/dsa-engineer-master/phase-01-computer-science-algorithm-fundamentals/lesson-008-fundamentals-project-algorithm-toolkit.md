# **Lesson 008 — Fundamentals Capstone: Algorithm Contracts & Testing**

## **01 — Learning objectives and prerequisites**

This is the final lesson of **Phase 01 — DSA Fundamentals**.

I confirmed the canonical title against our latest updated `dsa-engineering-master-roadmap(1).md`, dated December 28, 2026. The updated roadmap replaces the former toolkit project with a standalone fundamentals capstone, emphasizing algorithm contracts, API naming, error policies, trace hooks, deterministic tie-breaking, benchmark contracts and reproducible validation evidence.&#x20;

dsa-engineering-master-roadmap(1).md



This lesson also follows our updated 16-section learning standard for all 200 lessons. No previous implementation files are required.&#x20;

dsa-lesson-standard(1).md



### **1.1 Purpose of this capstone**

Throughout Lessons 001–007, we studied the individual foundations of algorithm engineering.

We will now integrate them into a complete engineering methodology that can be applied to future algorithms and data structures.

| Previous lesson                                      | Application in this capstone                          |
| ---------------------------------------------------- | ----------------------------------------------------- |
| 001 — DSA fundamentals                               | Algorithmic thinking and representation               |
| 002 — Problem specification and computational models | Formal input-output contracts and cost models         |
| 003 — Pseudocode, control flow and tracing           | State transitions and execution traces                |
| 004 — Abstract data types and interface contracts    | Public APIs, behavioral guarantees and representation |
| 005 — Algorithm correctness and invariants           | Mathematical correctness and termination              |
| 006 — Algorithm design                               | Reference algorithms, decomposition and optimization  |
| 007 — Testing, debugging and edge conditions         | Independent validation and failure reproduction       |

The objective is not simply to implement an algorithm that returns the expected result.

The objective is to construct an algorithm whose behavior is:

- Formally specified.
- Mathematically justified.
- Deterministic under equivalent conditions.
- Independently testable.
- Observable through execution traces.
- Safe under its documented numeric and input constraints.
- Measurable through reproducible experiments.
- Maintainable when its implementation changes.

### **1.2 Central engineering case study**

We will use a synthetic banking transaction reconciliation problem.

Given a sequence of signed transaction amounts and a reconciliation target, find two distinct transaction positions whose amounts sum exactly to the target.

For example:

```plaintext
Transaction amounts in cents:

Index:       0       1       2       3
Amount:    700     300     500     500

Target:   1000
```

Two valid solutions exist:

```plaintext
(0, 1): 700 + 300 = 1000

(2, 3): 500 + 500 = 1000
```

Returning either pair would satisfy a basic pair-search specification.

However, enterprise software often requires deterministic results when multiple solutions exist.

Our contract will require the **lexicographically smallest valid index pair**.

Therefore:

```plaintext
Expected result: (0, 1)
```

This introduces a subtle engineering challenge: an optimized algorithm may find a valid solution without finding the solution required by the contract.

We will derive:

| Implementation        | Computational strategy                             |
| --------------------- | -------------------------------------------------- |
| Reference algorithm   | Exhaustive pair enumeration                        |
| Optimized algorithm   | Reverse traversal with a hash index                |
| Alternative algorithm | Sorting and two-pointer search                     |
| Validation system     | Differential, exhaustive and metamorphic testing   |
| Diagnostic system     | Structured trace events and operation counters     |
| Benchmark system      | Equivalent workloads and reproducible measurements |

### **1.3 The complete algorithm engineering lifecycle**

**Requirements and formal specification**

Define exactly which result is correct.

**API and representation contracts**

Define types, ownership, error semantics and numeric limits.

**Reference implementation**

Construct a simple independent correctness oracle.

**Optimized algorithm**

Exploit mathematical structure and appropriate data structures.

**Correctness proof**

Establish invariants, completeness and deterministic selection.

**Software validation**

Test boundaries, properties and independent implementations.

**Observability and debugging**

Record meaningful state transitions and operation counts.

**Performance measurement**

Measure equivalent workloads under documented conditions.

**Reproducible engineering evidence**

Preserve inputs, outputs, assumptions and execution results.

The hash table used in this lesson is a supporting abstraction. Detailed hash-table implementation, collision resolution and resizing internals will be covered later in the roadmap.

## **02 — Fundamental concepts and terminology**

### **2.1 Algorithm contracts**

An algorithm contract defines the obligations of both the caller and the implementation.

A useful contract can be modeled as:

\\[ C=(D,P,Q,E,F,R) \\]

where:

| Symbol  | Meaning                            |
| ------- | ---------------------------------- |
| \\(D\\) | Input domain                       |
| \\(P\\) | Preconditions                      |
| \\(Q\\) | Postconditions                     |
| \\(E\\) | Error behavior                     |
| \\(F\\) | Side-effect and frame conditions   |
| \\(R\\) | Resource or performance guarantees |

A complete contract describes more than the return type.

For example:

```csharp
IndexPair? FindPair(long[] amounts, long target);
```

The method signature does not tell us whether:

- Negative amounts are permitted.
- The same transaction can be used twice.
- Duplicate amounts are permitted.
- The input must be sorted.
- The input can be modified.
- Multiple valid solutions are resolved deterministically.
- Arithmetic overflow is permitted.
- A missing solution returns `null` or throws an exception.

These are behavioral contract requirements.

### **2.2 Design by contract**

Design by contract is commonly associated with Bertrand Meyer and the Eiffel programming language.

Its fundamental components are:

| Component       | Responsibility                                          |
| --------------- | ------------------------------------------------------- |
| Precondition    | What must hold before execution                         |
| Postcondition   | What the implementation guarantees after execution      |
| Invariant       | What must remain true during relevant state transitions |
| Frame condition | Which state may or may not be modified                  |

Using Hoare logic:

\\[ \\{P\\}\ Algorithm\ \\{Q\\} \\]

If the precondition holds and the algorithm terminates correctly, the postcondition must hold.

For total correctness, we additionally establish termination.

### **2.3 Formal API contract for this lesson**

| Contract element   | Definition                                    |
| ------------------ | --------------------------------------------- |
| Input              | Finite sequence of signed 64-bit integers     |
| Target             | Signed 64-bit integer                         |
| Ordering           | Input may be unsorted                         |
| Duplicates         | Permitted                                     |
| Negative values    | Permitted                                     |
| Empty sequence     | Permitted                                     |
| Index reuse        | Prohibited                                    |
| Multiple solutions | Return lexicographically smallest pair        |
| No solution        | Return `null` in C#, `None` in Python         |
| Null input         | Reject                                        |
| Arithmetic         | Exact mathematical addition                   |
| Mutation           | Input must remain unchanged                   |
| Concurrency        | Caller must prevent mutation during execution |
| Output             | Two zero-based indices or absence of a result |

The shared numeric domain is:

\\[ -2^{63}\le a_i,t\le2^{63}-1 \\]

The mathematical sum of two input values can exceed that range. Therefore, intermediate arithmetic must be handled safely.

### **2.4 Logical contract versus implementation contract**

The logical contract describes what the function computes.

The implementation contract describes additional operational guarantees.

| Logical contract                   | Implementation contract            |
| ---------------------------------- | ---------------------------------- |
| Return the correct pair            | Use a hash-based search            |
| Select smallest valid indices      | Traverse from right to left        |
| Return absence when no pair exists | Use nullable result representation |
| Preserve input values              | Store lookup state separately      |
| Compare exact sums                 | Widen intermediate arithmetic      |

Multiple implementations can satisfy the same logical contract.

This separation allows us to replace an implementation without changing the externally observable behavior.

### **2.5 API naming**

Names should communicate meaningful behavioral differences.

```plaintext
find_pair
find_any_pair
find_first_completed_pair
find_lexicographic_pair
find_all_pairs
count_pairs
```

These are not interchangeable operations.

| API                       | Intended semantics                     |
| ------------------------- | -------------------------------------- |
| `find_any_pair`           | Return any valid pair                  |
| `find_lexicographic_pair` | Return smallest pair by index ordering |
| `find_all_pairs`          | Return every valid pair                |
| `count_pairs`             | Return number of valid pairs           |
| `contains_pair`           | Return whether a valid pair exists     |

For this lesson, we use:

```plaintext
FindPairReference
FindPairIndexed
```

Both implement exactly the same deterministic logical contract.

### **2.6 Error policy**

Distinguish normal absence from invalid input.

| Situation                    | C#                          | Python          |
| ---------------------------- | --------------------------- | --------------- |
| No matching pair             | `null`                      | `None`          |
| Empty input                  | `null`                      | `None`          |
| Null input                   | `ArgumentNullException`     | `TypeError`     |
| Invalid element type         | Prevented by typed API      | `TypeError`     |
| Outside signed 64-bit domain | Prevented by typed API      | `OverflowError` |
| Internal invariant failure   | `InvalidOperationException` | `RuntimeError`  |

A missing solution is a legitimate result, not an exceptional condition.

### **2.7 Determinism and tie-breaking**

Determinism means that the same valid input produces the same logical result.

It does not mean that execution time, memory addresses or internal hash-table layout must be identical.

Consider:

```plaintext
Amounts = [1, 4, 6, 9]
Target  = 10
```

Valid pairs:

```plaintext
(0, 3)
(1, 2)
```

A forward-scanning hash algorithm encounters `(1, 2)` first.

An exhaustive algorithm that enumerates pairs in lexicographic order encounters `(0, 3)` first.

Both find valid pairs, but they implement different selection policies.

**First completed pair**

# **(1, 2)**

Minimizes the second index encountered during a forward scan.

**Lexicographically smallest**

# **(0, 3)**

Minimizes the first index, then the second index.

A performance optimization that changes the tie-breaking policy is a behavioral regression.

### **2.8 Standalone example structure**

A maintainable standalone algorithm example separates its responsibilities without requiring a large application framework.

```plaintext
Standalone algorithm example
│
├── Public contract
│   ├── Input types
│   ├── Output types
│   └── Error policy
│
├── Reference implementation
│
├── Optimized implementation
│
├── Diagnostic instrumentation
│   ├── Trace events
│   └── Operation counters
│
├── Local validation fixtures
│
└── Benchmark entry point
```

In a larger production codebase, these components might reside in separate modules or assemblies.

For this lesson, we will keep each language implementation self-contained.

## **03 — Mathematical foundations**

### **3.1 Input-output relation**

Let:

\\[ A=(a_0,a_1,\ldots,a\_{n-1}) \\]

and let \\(t\\) be the reconciliation target.

Define the set of valid pairs:

\\[ S(A,t)= \\{ (i,j): 0\le i\<j\<n \land a_i+a_j=t \\} \\]

The output function is:

\\[ f(A,t)= \begin{cases} \min\_{\mathrm{lex}}S(A,t), & S(A,t)\ne\emptyset\\\ \bot, & S(A,t)=\emptyset \end{cases} \\]

Here, \\(\bot\\) denotes the absence of a solution.

### **3.2 Lexicographic ordering**

For two pairs:

\\[ p=(i_1,j_1) \\]

\\[ q=(i_2,j_2) \\]

define:

\\[ p<\_{\mathrm{lex}}q \\]

if:

\\[ i_1\<i_2 \\]

or:

\\[ i_1=i_2\land j_1\<j_2 \\]

For example:

\\[ (0,9)<\_{\mathrm{lex}}(1,2) \\]

even though:

\\[ 9>2 \\]

The first index has priority.

This is a total ordering over valid index pairs.

Because the candidate set is finite, every nonempty candidate set has a unique lexicographic minimum.

### **3.3 Search-space cardinality**

For \\(n\\) transactions, the number of distinct unordered pairs is:

\\[ \binom n2 \\]

Derivation:

\\[ (n-1)+(n-2)+\cdots+1 \\]

\\[ =\sum\_{k=1}^{n-1}k \\]

\\[ =\frac{n(n-1)}2 \\]

Therefore, an exhaustive reference implementation may need to examine:

\\[ \boxed{\frac{n(n-1)}2} \\]

pairs.

| Transactions | Possible pairs  |
| ------------ | --------------- |
| 10           | 45              |
| 100          | 4,950           |
| 1,000        | 499,500         |
| 10,000       | 49,995,000      |
| 100,000      | 4,999,950,000   |
| 1,000,000    | 499,999,500,000 |

At large input sizes, the quadratic search space becomes impractical.

### **3.4 Interactive search-space calculator**

### **Exhaustive versus indexed search work**

Number of transactions: 10,000Maximum exhaustive pair comparisons

# **49,995,000**

Reverse-indexed search iterations

# **10,000**

Pair comparisons per indexed iteration, as a ratio of abstract work counts

# **4,999.5×**

These are analytical operation counts, not measured runtime speedups. A hash-table iteration involves more than one primitive operation.

### **3.5 Algebraic transformation**

The original condition is:

\\[ a_i+a_j=t \\]

Rearranging:

\\[ a_j=t-a_i \\]

Define the complement:

\\[ c_i=t-a_i \\]

Instead of enumerating every possible \\(j\\), we can maintain an index that answers whether the complement exists among eligible transaction positions.

This transforms a pair-enumeration problem into a sequence of dictionary lookups.

### **3.6 Suffix-index abstraction**

For a position \\(i\\), define the suffix:

\\[ A\_{>i}=(a\_{i+1},\ldots,a\_{n-1}) \\]

Define a partial map:

\\[ M_i(v)= \min\\{j:i\<j\<n\land a_j=v\\} \\]

If no such index exists, \\(M_i(v)\\) is undefined.

Then the best valid pair beginning at \\(i\\) is:

\\[ p_i=(i,M_i(t-a_i)) \\]

provided the complement exists.

Our overall result is:

\\[ \min\_{\mathrm{lex}}\\{p_i:p_i\text{ exists}\\} \\]

The key insight is that we do not need to store every suffix occurrence.

For each distinct value, storing its smallest eligible index is sufficient.

### **3.7 Reverse traversal**

Process the array in descending index order:

\\[ n-1,n-2,\ldots,0 \\]

Before processing index \\(i\\), the dictionary contains only indices greater than \\(i\\).

This automatically enforces:

\\[ i\<j \\]

After checking for a complement, insert or overwrite:

\\[ M[a_i]\leftarrow i \\]

Because the traversal is descending, the newly inserted index is smaller than every previously stored occurrence of that value.

Therefore, overwriting preserves the smallest-index requirement.

### **3.8 Numeric range and exact arithmetic**

The signed 64-bit range is:

\\[ [-2^{63},2^{63}-1] \\]

The mathematical complement:

\\[ t-a_i \\]

can lie outside that range.

Its minimum possible value is:

\\[ -2^{63}-(2^{63}-1) =-2^{64}+1 \\]

Its maximum possible value is:

\\[ (2^{63}-1)-(-2^{63}) =2^{64}-1 \\]

A signed 128-bit integer can represent every possible complement exactly.

In C#, we can use `Int128` for intermediate arithmetic.

In Python, ordinary integers support arbitrary precision.

If a complement is outside the signed 64-bit range, no input element can equal it. The algorithm can safely skip the lookup.

### **3.9 Why unchecked overflow is dangerous**

Consider:

```plaintext
Amounts = [INT64_MAX, 1]

Target  = INT64_MIN
```

Mathematically:

\\[ (2^{63}-1)+1=2^{63} \\]

But:

\\[ INT64\\\_MIN=-2^{63} \\]

They are not equal.

Unchecked signed 64-bit arithmetic may wrap the sum to `INT64_MIN`, producing a false match.

In financial systems, this is a correctness defect, not merely a numerical inconvenience.

### **3.10 Computational cost model**

For the principal analysis, assume:

- Constant-time array indexing.
- Bounded 64-bit input values.
- Constant-time widened arithmetic.
- Expected constant-time hash-table lookup.
- Amortized constant-time insertion under ordinary hash-table assumptions.

Under these assumptions:

\\[ T\_{\mathrm{reference}}(n)=O(n^2) \\]

\\[ E[T\_{\mathrm{indexed}}(n)]=O(n) \\]

The hash-based complexity is an expected/amortized result, not an unconditional worst-case guarantee.

For arbitrary-precision inputs of bit length \\(b\\), arithmetic, comparison and hashing may have costs dependent on \\(b\\).

## **04 — Internal architecture and memory layout**

### **4.1 Architecture of the standalone algorithm**

\#chatgpt-mermaid-\_r_bpg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bpg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bpg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bpg\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bpg\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bpg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bpg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bpg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bpg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bpg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bpg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpg\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bpg\_ p{margin:0;}#chatgpt-mermaid-\_r_bpg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpg\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpg\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bpg\_ .label text,#chatgpt-mermaid-\_r_bpg\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpg\_ .node rect,#chatgpt-mermaid-\_r_bpg\_ .node circle,#chatgpt-mermaid-\_r_bpg\_ .node ellipse,#chatgpt-mermaid-\_r_bpg\_ .node polygon,#chatgpt-mermaid-\_r_bpg\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bpg\_ .rough-node .label text,#chatgpt-mermaid-\_r_bpg\_ .node .label text,#chatgpt-mermaid-\_r_bpg\_ .image-shape .label,#chatgpt-mermaid-\_r_bpg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bpg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bpg\_ .rough-node .label,#chatgpt-mermaid-\_r_bpg\_ .node .label,#chatgpt-mermaid-\_r_bpg\_ .image-shape .label,#chatgpt-mermaid-\_r_bpg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bpg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bpg\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpg\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpg\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bpg\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bpg\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bpg\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bpg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bpg\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bpg\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bpg\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpg\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bpg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bpg\_ .icon-shape,#chatgpt-mermaid-\_r_bpg\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bpg\_ .icon-shape p,#chatgpt-mermaid-\_r_bpg\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bpg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bpg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bpg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bpg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bpg\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bpg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bpg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bpg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bpg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bpg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bpg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bpg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bpg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bpg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bpg\_ .node rect,#chatgpt-mermaid-\_r_bpg\_ .node circle,#chatgpt-mermaid-\_r_bpg\_ .node ellipse,#chatgpt-mermaid-\_r_bpg\_ .node polygon,#chatgpt-mermaid-\_r_bpg\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bpg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bpg\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bpg\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bpg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CallerPublic APIInput contract validationReference searchIndexed searchSuffix dictionaryBest candidateOptional trace hookResult comparisonPostcondition verificationValidation evidence

The reference and optimized algorithms are independent execution paths.

The optimized algorithm does not call the reference implementation internally. Otherwise, the quadratic reference cost would eliminate the performance advantage.

### **4.2 Logical state representation**

The indexed algorithm maintains four principal state components:

| Component         | Responsibility                          |
| ----------------- | --------------------------------------- |
| Input array       | Original transaction amounts            |
| Current index     | Position currently being examined       |
| Suffix dictionary | Smallest eligible index for each amount |
| Best candidate    | Smallest valid pair discovered so far   |

For:

```plaintext
A = [1, 4, 6, 9]
t = 10
```

suppose the algorithm has already processed positions 3 and 2.

The dictionary is a secondary lookup representation.

It does not replace or reorder the original array.

### **4.3 C# memory representation**

The C# implementation uses:

```csharp
long[] amounts;

Dictionary<long, int> suffix;

IndexPair? best;
```

Conceptually:

```plaintext
Managed array
┌──────────┬──────────┬──────────┬──────────┐
│ Int64: 1 │ Int64: 4 │ Int64: 6 │ Int64: 9 │
└──────────┴──────────┴──────────┴──────────┘

Dictionary
├── Bucket array
├── Entry array
│   ├── Hash metadata
│   ├── Collision-chain metadata
│   ├── Int64 key
│   └── Int32 value
├── Count and capacity metadata
└── Comparer

Nullable IndexPair
├── HasValue
└── Value
    ├── First index
    └── Second index
```

A `long[]` stores contiguous 64-bit integer elements.

A generic `Dictionary<long,int>` can store its value-type keys and values without requiring ordinary per-entry boxing.

The exact dictionary layout, alignment, entry size and capacity strategy are runtime implementation details.

### **4.4 Python memory representation**

The Python implementation uses:

```python
amounts: list[int]

suffix: dict[int, int]

best: tuple[int, int] | None
```

Conceptually:

```plaintext
Python list
┌───────┬───────┬───────┬───────┐
│ Ref 0 │ Ref 1 │ Ref 2 │ Ref 3 │
└───┬───┴───┬───┴───┬───┴───┬───┘
    │       │       │       │
    ▼       ▼       ▼       ▼
  int(1)  int(4)  int(6)  int(9)

Python dictionary
├── Hash-table index structure
├── Entry storage
├── References to integer keys
└── References to integer values

Result
└── Tuple
    ├── Reference to first index
    └── Reference to second index
```

Unlike C# fixed-width primitive arrays, a CPython list stores references to Python objects.

Python integer objects also carry representation metadata.

Consequently, two implementations with the same asymptotic memory complexity can have substantially different actual memory consumption.

### **4.5 Ownership and mutation policy**

The input is borrowed, not transferred.

The algorithm owns its temporary dictionary and candidate state.

| Object              | Owner               | Mutation permitted?                  |
| ------------------- | ------------------- | ------------------------------------ |
| Input array or list | Caller              | Not during execution                 |
| Suffix dictionary   | Algorithm           | Yes                                  |
| Candidate pair      | Algorithm           | Replaced as better candidates appear |
| Trace event         | Diagnostic consumer | Immutable event representation       |
| Returned pair       | Caller              | Value or immutable tuple             |

The read-only contract does not automatically make a mutable input thread-safe.

For example, another thread could modify an array while the search is executing.

A production API must choose between:

- Requiring caller-controlled synchronization.
- Accepting immutable data.
- Creating an independent snapshot.
- Using a versioned representation.

Snapshotting costs \\(O(n)\\) time and space, even before the search begins.

### **4.6 Trace-hook architecture**

A trace hook receives structured events describing important algorithm state transitions.

A suitable event contains:

```plaintext
TraceEvent
├── current_index
├── current_amount
├── mathematical_complement
├── matched_index
├── best_candidate
└── dictionary_size
```

The trace consumer might:

- Print a human-readable execution trace.
- Record diagnostic events.
- Count algorithm operations.
- Capture a failing execution.
- Visualize state transitions.

The algorithm should not require console output to perform its computation.

A callback-based design separates computation from observation.

\#chatgpt-mermaid-\_r_bs2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bs2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bs2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bs2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bs2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bs2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bs2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bs2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bs2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bs2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bs2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bs2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bs2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bs2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bs2\_ p{margin:0;}#chatgpt-mermaid-\_r_bs2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bs2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bs2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bs2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bs2\_ .label text,#chatgpt-mermaid-\_r_bs2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bs2\_ .node rect,#chatgpt-mermaid-\_r_bs2\_ .node circle,#chatgpt-mermaid-\_r_bs2\_ .node ellipse,#chatgpt-mermaid-\_r_bs2\_ .node polygon,#chatgpt-mermaid-\_r_bs2\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bs2\_ .rough-node .label text,#chatgpt-mermaid-\_r_bs2\_ .node .label text,#chatgpt-mermaid-\_r_bs2\_ .image-shape .label,#chatgpt-mermaid-\_r_bs2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bs2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bs2\_ .rough-node .label,#chatgpt-mermaid-\_r_bs2\_ .node .label,#chatgpt-mermaid-\_r_bs2\_ .image-shape .label,#chatgpt-mermaid-\_r_bs2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bs2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bs2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bs2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bs2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bs2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bs2\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bs2\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bs2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bs2\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bs2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bs2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bs2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bs2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bs2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bs2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bs2\_ .icon-shape,#chatgpt-mermaid-\_r_bs2\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bs2\_ .icon-shape p,#chatgpt-mermaid-\_r_bs2\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bs2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bs2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bs2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bs2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bs2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bs2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bs2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bs2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bs2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bs2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bs2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bs2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bs2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bs2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bs2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bs2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bs2\_ .node rect,#chatgpt-mermaid-\_r_bs2\_ .node circle,#chatgpt-mermaid-\_r_bs2\_ .node ellipse,#chatgpt-mermaid-\_r_bs2\_ .node polygon,#chatgpt-mermaid-\_r_bs2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bs2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bs2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bs2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bs2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bs2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Algorithm iterationUpdate internal stateConstruct trace eventOptional callbackConsoleTrace collectorDiagnostic logger

The contract must also specify callback behavior. In our standalone implementation, callback exceptions propagate to the caller, and callbacks must not mutate the input.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Exhaustive reference algorithm**

```plaintext
FIND-PAIR-REFERENCE(A, target)

    FOR i FROM 0 TO LENGTH(A) - 1:

        FOR j FROM i + 1 TO LENGTH(A) - 1:

            IF EXACT-SUM(A[i], A[j]) = target:

                RETURN (i, j)

    RETURN NONE
```

The outer loop enumerates first indices in ascending order.

The inner loop enumerates second indices in ascending order.

Therefore, the first valid pair is automatically the lexicographic minimum.

### **5.2 Exhaustive search-space representation**

For four input elements, the possible index pairs form a triangular search space.

Only cells satisfying \\(i\<j\\) are valid.

The diagonal is excluded because a transaction cannot be paired with itself.

### **5.3 Optimized indexed algorithm**

```plaintext
FIND-PAIR-INDEXED(A, target)

    suffix ← EMPTY MAP
    best ← NONE

    FOR i FROM LENGTH(A) - 1 DOWN TO 0:

        complement ← EXACT-SUBTRACT(target, A[i])

        IF complement IS REPRESENTABLE:

            IF suffix CONTAINS complement:

                j ← suffix[complement]

                best ← (i, j)

        suffix[A[i]] ← i

    RETURN best
```

There are three important implementation decisions.

**First, lookup before insertion.**

The dictionary must contain only positions strictly greater than the current position.

**Second, overwrite existing dictionary values.**

Reverse traversal means that the new occurrence has a smaller index than previous occurrences.

**Third, do not return immediately after the first match.**

The first match encountered during reverse traversal may have a larger first index than a later match.

### **5.4 Control-flow diagram**

\#chatgpt-mermaid-\_r_bsh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bsh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bsh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bsh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bsh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bsh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bsh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bsh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bsh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bsh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bsh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bsh\_ p{margin:0;}#chatgpt-mermaid-\_r_bsh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bsh\_ .label text,#chatgpt-mermaid-\_r_bsh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsh\_ .node rect,#chatgpt-mermaid-\_r_bsh\_ .node circle,#chatgpt-mermaid-\_r_bsh\_ .node ellipse,#chatgpt-mermaid-\_r_bsh\_ .node polygon,#chatgpt-mermaid-\_r_bsh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bsh\_ .rough-node .label text,#chatgpt-mermaid-\_r_bsh\_ .node .label text,#chatgpt-mermaid-\_r_bsh\_ .image-shape .label,#chatgpt-mermaid-\_r_bsh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bsh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bsh\_ .rough-node .label,#chatgpt-mermaid-\_r_bsh\_ .node .label,#chatgpt-mermaid-\_r_bsh\_ .image-shape .label,#chatgpt-mermaid-\_r_bsh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bsh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bsh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bsh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bsh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bsh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bsh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bsh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bsh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bsh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bsh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bsh\_ .icon-shape,#chatgpt-mermaid-\_r_bsh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bsh\_ .icon-shape p,#chatgpt-mermaid-\_r_bsh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bsh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bsh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bsh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bsh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bsh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bsh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bsh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bsh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bsh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bsh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bsh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bsh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bsh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bsh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bsh\_ .node rect,#chatgpt-mermaid-\_r_bsh\_ .node circle,#chatgpt-mermaid-\_r_bsh\_ .node ellipse,#chatgpt-mermaid-\_r_bsh\_ .node polygon,#chatgpt-mermaid-\_r_bsh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bsh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bsh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bsh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bsh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Initialize empty dictionaryand no resultSet i = n - 1i is nonnegative?Return best candidateCalculate exact complementRepresentable and present?Replace best with i andmatching indexKeep previous candidateStore amount with currentindexDecrement iNoYesYesNo

### **5.5 Interactive algorithm execution**

### **Reverse-indexed pair-search simulator**

Multiple solutions: [1, 4, 6, 9]

Target amount

## **10**

Step 0 / 4

## **1**

Index 0

## **4**

Index 1

## **6**

Index 2

## **9**

Index 3

Complement

# **—**

Best candidate

# **None**

**Suffix dictionary after this step**

Empty

Initialize the empty dictionary and begin from the rightmost position.

PreviousNext stepReset

### **5.6 Why forward scanning is insufficient**

A conventional forward-scanning pair-search algorithm often returns immediately after discovering a matching complement.

That approach is appropriate for an any-valid-pair contract.

It is not sufficient for our deterministic selection contract.

```plaintext
A = [1, 4, 6, 9]
Target = 10
```

Forward traversal finds `(1,2)` before reaching index 3.

The required result is `(0,3)`.

It is possible to design a correct forward-scanning variant that retains the best pair and the smallest prior index for each value. Reverse traversal is selected here because its suffix invariant and candidate replacement rules are particularly simple.

## **06 — Step-by-step worked examples**

### **6.1 Typical case with multiple solutions**

```plaintext
A = [1, 4, 6, 9]
t = 10
```

| i | Amount | Complement | Dictionary before lookup | Match | Best    |
| - | ------ | ---------- | ------------------------ | ----- | ------- |
| 3 | 9      | 1          | Empty                    | None  | None    |
| 2 | 6      | 4          | `9→3`                    | None  | None    |
| 1 | 4      | 6          | `9→3, 6→2`               | 2     | `(1,2)` |
| 0 | 1      | 9          | `9→3, 6→2, 4→1`          | 3     | `(0,3)` |

Final result:

\\[ (0,3) \\]

The exhaustive algorithm examines:

```plaintext
(0,1): 1 + 4 = 5
(0,2): 1 + 6 = 7
(0,3): 1 + 9 = 10
```

It performs three pair comparisons before returning.

The indexed algorithm performs four iterations.

For small inputs, the optimized algorithm may perform more abstract operations than the early-exiting reference algorithm.

Asymptotic improvement does not guarantee improvement on every individual input.

### **6.2 Duplicate-heavy input**

```plaintext
A = [5, 5, 5, 5]
t = 10
```

| i | Stored index for 5 before lookup | Candidate | Stored index after insertion |
| - | -------------------------------- | --------- | ---------------------------- |
| 3 | None                             | None      | 3                            |
| 2 | 3                                | `(2,3)`   | 2                            |
| 1 | 2                                | `(1,2)`   | 1                            |
| 0 | 1                                | `(0,1)`   | 0                            |

Result:

\\[ (0,1) \\]

If the implementation inserted each value only once, the dictionary would retain index 3.

It would eventually return `(0,3)`.

That pair is valid but violates the tie-breaking contract.

### **6.3 Negative transaction amounts**

```plaintext
A = [-300, 700, 300, -700]
t = 0
```

Valid pairs:

```plaintext
(0,2): -300 + 300 = 0
(1,3): 700 - 700 = 0
```

The required result is:

```plaintext
(0,2)
```

Negative values do not require a special search strategy because the algebraic transformation remains valid over the integers.

### **6.4 Empty input**

```plaintext
A = []
t = 100
```

Initial reverse index:

\\[ i=n-1=-1 \\]

The loop executes zero times.

The result is `None` or `null`.

### **6.5 Single-element input**

```plaintext
A = [500]
t = 1000
```

The complement is 500.

However, the suffix dictionary is empty when index 0 is examined.

The algorithm correctly returns no solution.

If insertion occurred before lookup, the implementation could incorrectly return `(0,0)`.

### **6.6 Extreme integer input**

Let:

\\[ L=-2^{63},\qquad H=2^{63}-1 \\]

| Input     | Target  | Expected |
| --------- | ------- | -------- |
| `[H, 1]`  | \\(L\\) | None     |
| `[L, -1]` | \\(H\\) | None     |
| `[L, H]`  | −1      | `(0,1)`  |
| `[H, 0]`  | \\(H\\) | `(0,1)`  |
| `[L, 0]`  | \\(L\\) | `(0,1)`  |
| `[L, L]`  | 0       | None     |

These cases distinguish exact mathematical arithmetic from wrapped fixed-width arithmetic.

### **6.7 Common implementation defects**

| Defect                         | Counterexample          | Incorrect behavior                      |
| ------------------------------ | ----------------------- | --------------------------------------- |
| Insert before lookup           | `[5]`, target 10        | Reuses index 0                          |
| Return first forward match     | `[1,4,6,9]`, target 10  | Returns `(1,2)`                         |
| Return first reverse match     | `[1,4,6,9]`, target 10  | Returns `(1,2)`                         |
| Never overwrite duplicate key  | `[5,5,5]`, target 10    | Returns `(0,2)`                         |
| Unchecked addition             | `[H,1]`, target \\(L\\) | False match                             |
| Sort input in place            | `[9,1,4,6]`             | Mutates input and changes index meaning |
| Return default pair on absence | `[]`                    | Ambiguous or invalid `(0,0)`            |

These counterexamples become valuable regression fixtures.

## **07 — Correctness proofs and invariants**

### **7.1 Reference algorithm correctness**

The reference algorithm enumerates pairs in the order:

\\[ (0,1),(0,2),\ldots,(0,n-1), \\]

\\[ (1,2),(1,3),\ldots,(1,n-1), \\]

continuing until the final pair.

This is exactly lexicographic ordering.

If the algorithm returns a pair \\(p\\), then:

1. \\(p\\) satisfies the mathematical sum condition.
2. Every lexicographically smaller pair was already examined.
3. None of those smaller pairs satisfied the condition.

Therefore:

\\[ p=\min\_{\mathrm{lex}}S(A,t) \\]

If the algorithm returns absence, every possible valid index pair was examined without a match.

Both loops are finite, establishing termination.

### **7.2 Suffix dictionary invariant**

At the beginning of iteration \\(i\\), define:

\\[ D_i=\\{a_j:i\<j\<n\\} \\]

The dictionary satisfies:

\\[ dom(M)=D_i \\]

and for every \\(v\in D_i\\):

\\[ M[v]=\min\\{j:i\<j\<n\land a_j=v\\} \\]

In words:

> Every dictionary key represents a value in the processed suffix, and its stored index is the smallest occurrence of that value in the suffix.

### **7.3 Candidate invariant**

Define:

\\[ S_i= \\{ (p,q)\in S(A,t):p>i \\} \\]

At the beginning of iteration \\(i\\), the candidate satisfies:

\\[ best= \begin{cases} \min\_{\mathrm{lex}}S_i,&S_i\ne\emptyset\\\ \bot,&S_i=\emptyset \end{cases} \\]

The candidate is the best pair whose first index has already been processed.

### **7.4 Initialization**

Before the first iteration:

\\[ i=n-1 \\]

No indices exist beyond \\(n-1\\).

Therefore:

\\[ D_i=\emptyset \\]

The empty dictionary satisfies the suffix invariant.

No pair can have its first index greater than \\(n-1\\).

Thus:

\\[ S_i=\emptyset \\]

The initial absent candidate satisfies the candidate invariant.

### **7.5 Maintenance: complement exists**

Suppose:

\\[ c=t-a_i \\]

exists in the dictionary.

By the suffix invariant:

\\[ j=M[c] \\]

is the smallest eligible index satisfying:

\\[ j>i \\]

and:

\\[ a_j=c \\]

Therefore:

\\[ a_i+a_j=a_i+(t-a_i)=t \\]

The pair `(i,j)` is valid.

Furthermore, it is the smallest valid pair whose first index is \\(i\\).

Every previously discovered pair has a first index greater than \\(i\\).

Consequently:

\\[ (i,j)<\_{\mathrm{lex}}best \\]

whenever a previous candidate exists.

Replacing the previous candidate is therefore correct.

### **7.6 Maintenance: complement does not exist**

If the complement is absent from the suffix dictionary, no eligible index \\(j>i\\) satisfies:

\\[ a_j=t-a_i \\]

Thus no valid pair begins at index \\(i\\).

Preserving the previous candidate is correct.

If the complement lies outside the input numeric domain, it likewise cannot match any input element.

### **7.7 Maintenance: dictionary update**

After the complement lookup, execute:

\\[ M[a_i]\leftarrow i \\]

For every previously stored occurrence \\(j\\):

\\[ i\<j \\]

Therefore, index \\(i\\) becomes the smallest occurrence of value \\(a_i\\) in the expanded suffix.

Other keys remain unchanged.

The dictionary invariant is preserved for the next iteration.

### **7.8 Termination**

Define the ranking function:

\\[ V=i+1 \\]

During active execution:

\\[ V>0 \\]

Each iteration decrements \\(i\\) by one.

Therefore:

\\[ V'=V-1 \\]

The nonnegative integer ranking function strictly decreases until it reaches zero.

Assuming individual dictionary operations and callbacks terminate, the algorithm terminates after exactly \\(n\\) iterations.

### **7.9 Exit correctness**

At termination:

\\[ i=-1 \\]

The processed candidate set becomes:

\\[ S\_{-1} = \\{(p,q)\in S(A,t):p>-1\\} \\]

Every valid first index is nonnegative.

Therefore:

\\[ S\_{-1}=S(A,t) \\]

The candidate invariant establishes:

\\[ \boxed{best=f(A,t)} \\]

This proves both correctness and deterministic tie-breaking.

### **7.10 Frame-condition proof**

The algorithm reads elements from the input but performs no writes to the input representation.

All mutations affect only:

- The local suffix dictionary.
- The local candidate.
- Local diagnostic counters.

Assuming the trace callback and caller obey their own nonmutation obligations, the original input remains unchanged.

### **7.11 Metamorphic relations**

Useful mathematical properties for validating the implementation include:

**Translation**

\\[ f(A+c,t+2c)=f(A,t) \\]

because:

\\[ (a_i+c)+(a_j+c)=t+2c \iff a_i+a_j=t \\]

**Nonzero scaling**

For \\(k\ne0\\):

\\[ f(kA,kt)=f(A,t) \\]

The valid index-pair set remains unchanged.

Both properties require transformed values and targets to remain inside the specified numeric domain.

**Append monotonicity**

If a solution already exists in \\(A\\), appending elements cannot make the lexicographic minimum worse.

\\[ f(A\Vert B,t)\le\_{\mathrm{lex}}f(A,t) \\]

provided \\(f(A,t)\ne\bot\\).

The existing pair remains available, although a newly appended element may create a better pair.

**Permutation caveat**

Existence of a valid pair is permutation-invariant.

The returned index pair generally is not.

This distinction matters when designing metamorphic tests for order-sensitive contracts.

## **08 — Time and space complexity**

### **8.1 Reference implementation**

For an input without a solution:

\\[ C(n)=\sum\_{i=0}^{n-1}(n-i-1) \\]

\\[ C(n)=\frac{n(n-1)}2 \\]

Worst-case time:

\\[ T(n)=\Theta(n^2) \\]

Best-case time, when the first pair matches:

\\[ T\_{\mathrm{best}}(n)=\Theta(1) \\]

Auxiliary space:

\\[ S(n)=\Theta(1) \\]

These are core search costs, excluding optional full input validation.

### **8.2 Indexed implementation**

Let:

- \\(n\\): number of input elements.
- \\(u\\): number of distinct input values.
- \\(q\\): number of representable complements.
- \\(h\\): number of successful complement lookups.

The algorithm performs exactly:

\\[ n \\]

iterations and:

\\[ n \\]

dictionary updates.

The number of logical lookup attempts is:

\\[ 0\le q\le n \\]

The number of candidate replacements is:

\\[ 0\le h\le n-1 \\]

Under ordinary hash-table assumptions:

\\[ E[T(n)]=\Theta(n) \\]

Auxiliary space:

\\[ S(n)=O(u) \\]

where:

\\[ u\le n \\]

Worst-case auxiliary space:

\\[ S(n)=O(n) \\]

### **8.3 Hash-table worst-case behavior**

Hash-table operations are not universally constant-time.

Collisions, resizing, poor hash distributions and adversarial inputs can increase their cost.

If each dictionary operation requires \\(O(n)\\) work, the complete indexed algorithm can require:

\\[ O(n^2) \\]

The correct engineering statement is:

> Expected linear time under ordinary hashing assumptions, with potentially quadratic worst-case behavior.

Later hash-table lessons will derive these costs in greater detail.

### **8.4 Analytical operation counts**

For an input with no matching pair and all complements representable:

| n      | Reference comparisons | Indexed iterations | Logical lookups | Dictionary updates |
| ------ | --------------------- | ------------------ | --------------- | ------------------ |
| 100    | 4,950                 | 100                | 100             | 100                |
| 500    | 124,750               | 500                | 500             | 500                |
| 2,000  | 1,999,000             | 2,000              | 2,000           | 2,000              |
| 10,000 | 49,995,000            | 10,000             | 10,000          | 10,000             |

These counters measure different abstract operations. A dictionary lookup is not equivalent to one integer comparison.

### **8.5 Trace and validation overhead**

| Execution mode                           | Additional cost                   |
| ---------------------------------------- | --------------------------------- |
| Constant-size counters                   | \\(O(1)\\) space                  |
| Streaming trace callback                 | Callback-dependent                |
| Store every trace event                  | \\(O(n)\\) space                  |
| Copy complete dictionary every iteration | Up to \\(O(n^2)\\) time and space |
| Validate all Python input values         | \\(O(n)\\) time                   |
| Independent reference comparison         | \\(O(n^2)\\) worst-case time      |

A common observability mistake is capturing the entire algorithm state at every iteration.

For a distinct-value input, copying the growing dictionary requires:

\\[ 1+2+\cdots+n = \frac{n(n+1)}2 \\]

entry copies.

Instrumentation can accidentally transform a linear algorithm into a quadratic one.

### **8.6 Alternative algorithms**

| Approach              | Time                | Auxiliary space          | Contract considerations                     |
| --------------------- | ------------------- | ------------------------ | ------------------------------------------- |
| Exhaustive search     | \\(O(n^2)\\)        | \\(O(1)\\)               | Natural lexicographic order                 |
| Reverse hash index    | Expected \\(O(n)\\) | \\(O(n)\\)               | Requires suffix-minimum invariant           |
| Balanced search tree  | \\(O(n\log n)\\)    | \\(O(n)\\)               | More predictable comparison-based bound     |
| Sort and two pointers | \\(O(n\log n)\\)    | Representation-dependent | Must preserve indices and handle tie groups |
| Direct-address table  | \\(O(n+R)\\)        | \\(O(R)\\)               | Requires bounded value range \\(R\\)        |

Ordinary two-pointer search after sorting finds a valid value pair efficiently, but additional logic is necessary to guarantee the smallest original index pair.

### **8.7 Output-sensitive complexity**

If the requirement changes from returning one pair to returning every pair, the output itself may be quadratic.

For:

\\[ A=[5,5,\ldots,5] \\]

and:

\\[ t=10 \\]

every distinct pair is valid.

The output size is:

\\[ k=\frac{n(n-1)}2 \\]

Any algorithm that explicitly emits every pair must perform:

\\[ \Omega(k) \\]

output work.

Changing the contract can change the achievable complexity, even when the input representation remains identical.

## **09 — Implementation from scratch in C#**

### **9.1 Implementation requirements**

The standalone C# implementation uses .NET 8 or later and includes:

- Explicit result and trace types.
- Nullable result semantics.
- Exact arithmetic using `Int128`.
- Independent exhaustive reference implementation.
- Reverse-indexed implementation.
- Operation counters.
- Optional diagnostic callbacks.
- Deterministic software tests.

The core algorithm is implemented directly. `Dictionary` is used as a supporting data structure rather than as a library implementation of the complete pair-search algorithm.

### **9.2 Complete standalone implementation**

Create a console application:

```bash
dotnet new console -n AlgorithmContractsLab
cd AlgorithmContractsLab
```

Replace `Program.cs` with:

```csharp

using System;
using System.Collections.Generic;

public readonly record struct IndexPair(
    int First,
    int Second
);

public readonly record struct SearchMetrics(
    long Iterations,
    long PairComparisons,
    long LookupAttempts,
    long DictionaryUpdates,
    long CandidateUpdates
);

public readonly record struct SearchResult(
    IndexPair? Pair,
    SearchMetrics Metrics
);

public readonly record struct TraceEvent(
    int Index,
    long Amount,
    Int128 Complement,
    int? MatchedIndex,
    IndexPair? Best,
    int DictionarySize
);

public static class PairSearch
{
    /// <summary>
    /// Returns the lexicographically smallest pair
    /// of distinct indices whose exact sum is target.
    /// Returns null when no solution exists.
    /// Does not modify the input.
    /// </summary>
    public static SearchResult FindPairReference(
        long[] amounts,
        long target)
    {
        ArgumentNullException.ThrowIfNull(amounts);

        long comparisons = 0;
        long iterations = 0;

        for (int i = 0; i < amounts.Length; i++)
        {
            iterations++;

            for (int j = i + 1;
                 j < amounts.Length;
                 j++)
            {
                comparisons++;

                Int128 sum =
                    (Int128)amounts[i] + amounts[j];

                if (sum == target)
                {
                    return new SearchResult(
                        new IndexPair(i, j),
                        new SearchMetrics(
                            iterations,
                            comparisons,
                            0,
                            0,
                            1));
                }
            }
        }

        return new SearchResult(
            null,
            new SearchMetrics(
                iterations,
                comparisons,
                0,
                0,
                0));
    }

    /// <summary>
    /// Implements the same contract as the reference
    /// search using a reverse suffix dictionary.
    ///
    /// Expected time: O(n).
    /// Auxiliary space: O(u), where u is the number
    /// of distinct input values.
    ///
    /// The caller must not modify amounts during
    /// execution. Trace callbacks must also preserve
    /// the input and terminate normally.
    /// </summary>
    public static SearchResult FindPairIndexed(
        long[] amounts,
        long target,
        Action<TraceEvent>? trace = null)
    {
        ArgumentNullException.ThrowIfNull(amounts);

        var suffix = new Dictionary<long, int>();

        IndexPair? best = null;

        long iterations = 0;
        long lookups = 0;
        long updates = 0;
        long candidateUpdates = 0;

        for (int i = amounts.Length - 1;
             i >= 0;
             i--)
        {
            iterations++;

            long amount = amounts[i];

            Int128 complement =
                (Int128)target - amount;

            int? matchedIndex = null;

            if (complement >= long.MinValue &&
                complement <= long.MaxValue)
            {
                lookups++;

                if (suffix.TryGetValue(
                    (long)complement,
                    out int j))
                {
                    matchedIndex = j;

                    best = new IndexPair(i, j);

                    candidateUpdates++;
                }
            }

            // Lookup must happen before insertion.
            // Overwriting preserves the minimum
            // eligible suffix index.
            suffix[amount] = i;

            updates++;

            trace?.Invoke(new TraceEvent(
                i,
                amount,
                complement,
                matchedIndex,
                best,
                suffix.Count));
        }

        return new SearchResult(
            best,
            new SearchMetrics(
                iterations,
                0,
                lookups,
                updates,
                candidateUpdates));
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
            throw new InvalidOperationException(
                message);
        }
    }

    private static void TestCase(
        long[] amounts,
        long target,
        IndexPair? expected)
    {
        long[] snapshot =
            (long[])amounts.Clone();

        SearchResult reference =
            PairSearch.FindPairReference(
                amounts, target);

        SearchResult indexed =
            PairSearch.FindPairIndexed(
                amounts, target);

        Require(
            reference.Pair == expected,
            "Reference result mismatch.");

        Require(
            indexed.Pair == expected,
            "Indexed result mismatch.");

        Require(
            indexed.Metrics.Iterations ==
            amounts.Length,
            "Iteration count mismatch.");

        Require(
            indexed.Metrics.DictionaryUpdates ==
            amounts.Length,
            "Update count mismatch.");

        for (int i = 0; i < amounts.Length; i++)
        {
            Require(
                amounts[i] == snapshot[i],
                "Input was modified.");
        }
    }

    public static void Main()
    {
        TestCase(
            new long[] { 1, 4, 6, 9 },
            10,
            new IndexPair(0, 3));

        TestCase(
            new long[] { 5, 5, 5 },
            10,
            new IndexPair(0, 1));

        TestCase(
            Array.Empty<long>(),
            0,
            null);

        TestCase(
            new long[] { 5 },
            10,
            null);

        TestCase(
            new long[] { -3, 7, 3, -7 },
            0,
            new IndexPair(0, 2));

        TestCase(
            new long[] { long.MaxValue, 1 },
            long.MinValue,
            null);

        TestCase(
            new long[] { long.MinValue, -1 },
            long.MaxValue,
            null);

        TestCase(
            new long[] {
                long.MinValue,
                long.MaxValue
            },
            -1,
            new IndexPair(0, 1));

        Console.WriteLine(
            "Deterministic tests passed.");

        SearchResult result =
            PairSearch.FindPairIndexed(
                new long[] { 1, 4, 6, 9 },
                10,
                trace: e =>
                {
                    Console.WriteLine(e);
                });

        Console.WriteLine(result);
    }
}

```

Run:

```bash
dotnet run -c Release
```

### **9.3 Expected diagnostic output**

For `[1,4,6,9]` and target 10:

| Index | Amount | Complement | Match | Best    | Dictionary size |
| ----- | ------ | ---------- | ----- | ------- | --------------- |
| 3     | 9      | 1          | None  | None    | 1               |
| 2     | 6      | 4          | None  | None    | 2               |
| 1     | 4      | 6          | 2     | `(1,2)` | 3               |
| 0     | 1      | 9          | 3     | `(0,3)` | 4               |

Expected indexed metrics:

```plaintext
Iterations:         4
PairComparisons:    0
LookupAttempts:     4
DictionaryUpdates:  4
CandidateUpdates:   2
```

`PairComparisons` counts exhaustive sum comparisons, not internal dictionary key comparisons.

### **9.4 Why&#x20;**`Int128`**&#x20;is appropriate**

Consider the following calculation:

```csharp
Int128 complement =
    (Int128)target - amount;
```

The cast occurs before subtraction.

That is important.

The following alternative is unsafe:

```csharp
Int128 complement =
    (Int128)(target - amount);
```

Here, the subtraction occurs using `long` arithmetic before the result is widened.

If overflow has already occurred, widening cannot recover the mathematical result.

The correct general rule is:

**Widen operands before performing an operation that may exceed their original representation.**

### **9.5 Deterministic result representation**

```csharp
public readonly record struct IndexPair(
    int First,
    int Second
);
```

This provides a small value-type result with generated value equality.

The nullable wrapper:

```csharp
IndexPair?
```

distinguishes:

```plaintext
No solution
```

from:

```plaintext
A valid pair of indices
```

Using `(0,0)` as an absence sentinel would weaken the type contract.

### **9.6 Randomized differential testing**

The following method can be added inside the `Program` class and invoked from `Main`.

```csharp
public static void RandomizedTests()
{
    const int seed = 42;

    var random = new Random(seed);

    for (int trial = 0; trial < 2000; trial++)
    {
        int n = random.Next(0, 51);

        var amounts = new long[n];

        for (int i = 0; i < n; i++)
        {
            amounts[i] = random.Next(5) switch
            {
                0 => long.MinValue,
                1 => long.MaxValue,
                _ => random.Next(-100, 101)
            };
        }

        long target = random.Next(5) switch
        {
            0 => long.MinValue,
            1 => long.MaxValue,
            _ => random.Next(-200, 201)
        };

        var expected =
            PairSearch.FindPairReference(
                amounts, target);

        var actual =
            PairSearch.FindPairIndexed(
                amounts, target);

        if (expected.Pair != actual.Pair)
        {
            throw new InvalidOperationException(
                $"Seed={seed}; Trial={trial}; " +
                $"Target={target}; " +
                $"Amounts=[{string.Join(",", amounts)}]");
        }
    }

    Console.WriteLine(
        "2000 randomized cases passed.");
}
```

This generator deliberately includes extreme integer values rather than relying exclusively on uniform small-number generation.

### **9.7 C# execution status**

I checked the available environment for the `dotnet` executable. It was not available.

The C# implementation, deterministic tests and randomized validation method are provided for local execution. They have not been compiled or executed here.

## **10 — Implementation from scratch in Python**

### **10.1 Python API considerations**

Python type annotations are not automatically enforced at runtime.

For example:

```python
def search(amounts: list[int], target: int):
    ...
```

does not prevent callers from supplying strings, floating-point numbers or integers outside the signed 64-bit domain.

To maintain the same behavioral contract as the C# implementation, we will explicitly validate the Python input domain.

The implementation separates:

- Public validated APIs.
- Internal trusted search kernels.
- Structured diagnostic information.

This allows us to distinguish algorithm cost from input-validation cost.

### **10.2 Complete standalone Python implementation**

```python

from dataclasses import dataclass
from collections.abc import Callable

INT64_MIN = -(1 << 63)
INT64_MAX = (1 << 63) - 1

type IndexPair = tuple[int, int]


@dataclass(frozen=True, slots=True)
class SearchMetrics:

    iterations: int
    pair_comparisons: int
    lookup_attempts: int
    dictionary_updates: int
    candidate_updates: int


@dataclass(frozen=True, slots=True)
class SearchResult:

    pair: IndexPair | None
    metrics: SearchMetrics


@dataclass(frozen=True, slots=True)
class TraceEvent:

    index: int
    amount: int
    complement: int
    matched_index: int | None
    best: IndexPair | None
    dictionary_size: int


def validate_int64(value: int) -> None:

    # bool is a subclass of int in Python.
    # This contract deliberately rejects bool.
    if type(value) is not int:

        raise TypeError(
            "Expected an integer"
        )

    if not INT64_MIN <= value <= INT64_MAX:

        raise OverflowError(
            "Value outside signed 64-bit range"
        )


def validate_input(
    amounts: list[int] | tuple[int, ...],
    target: int
) -> None:

    if not isinstance(amounts, (list, tuple)):

        raise TypeError(
            "Expected a list or tuple"
        )

    validate_int64(target)

    for amount in amounts:

        validate_int64(amount)


def _reference_core(
    amounts,
    target
) -> SearchResult:

    comparisons = 0
    iterations = 0

    for i, amount in enumerate(amounts):

        iterations += 1

        for j in range(i + 1, len(amounts)):

            comparisons += 1

            if amount + amounts[j] == target:

                return SearchResult(
                    (i, j),
                    SearchMetrics(
                        iterations,
                        comparisons,
                        0,
                        0,
                        1
                    )
                )

    return SearchResult(
        None,
        SearchMetrics(
            iterations,
            comparisons,
            0,
            0,
            0
        )
    )


def _indexed_core(
    amounts,
    target,
    trace=None
) -> SearchResult:

    suffix: dict[int, int] = {}

    best: IndexPair | None = None

    iterations = 0
    lookups = 0
    updates = 0
    candidate_updates = 0

    for i in range(len(amounts) - 1, -1, -1):

        iterations += 1

        amount = amounts[i]

        complement = target - amount

        matched_index = None

        if INT64_MIN <= complement <= INT64_MAX:

            lookups += 1

            matched_index = suffix.get(complement)

            if matched_index is not None:

                best = (i, matched_index)

                candidate_updates += 1

        suffix[amount] = i

        updates += 1

        if trace is not None:

            trace(
                TraceEvent(
                    index=i,
                    amount=amount,
                    complement=complement,
                    matched_index=matched_index,
                    best=best,
                    dictionary_size=len(suffix)
                )
            )

    return SearchResult(
        best,
        SearchMetrics(
            iterations,
            0,
            lookups,
            updates,
            candidate_updates
        )
    )


def find_pair_reference(
    amounts: list[int] | tuple[int, ...],
    target: int
) -> SearchResult:

    """Return the smallest valid index pair."""

    validate_input(amounts, target)

    return _reference_core(amounts, target)


def find_pair_indexed(
    amounts: list[int] | tuple[int, ...],
    target: int,
    trace: Callable[[TraceEvent], None] | None = None
) -> SearchResult:

    """
    Return the lexicographically smallest valid pair.

    Input must remain unchanged during execution.
    Trace callbacks must not mutate the input.

    Expected time: O(n).
    Auxiliary space: O(u).
    """

    validate_input(amounts, target)

    return _indexed_core(
        amounts,
        target,
        trace
    )


if __name__ == "__main__":

    amounts = [1, 4, 6, 9]

    result = find_pair_indexed(
        amounts,
        10,
        trace=print
    )

    print(result)

    assert result.pair == (0, 3)

    assert find_pair_indexed(
        [5, 5, 5], 10
    ).pair == (0, 1)

    assert find_pair_indexed(
        [], 0
    ).pair is None

    assert find_pair_indexed(
        [INT64_MAX, 1],
        INT64_MIN
    ).pair is None

```

This listing uses the `type` alias syntax introduced in Python 3.12.

### **10.3 Avoiding truthiness defects**

A common Python dictionary lookup pattern is:

```python
matched_index = suffix.get(complement)

if matched_index:
    ...
```

This is generally unsafe when zero is a valid stored index because:

```python
bool(0) == False
```

Prefer:

```python
if matched_index is not None:
    ...
```

In the specific reverse-traversal algorithm, an eligible matching suffix index cannot be zero. Nevertheless, explicit absence testing is the clearer and more reusable API pattern.

### **10.4 Deterministic unit tests**

Save the implementation as `pair_search.py`.

```python
import unittest

from pair_search import (
    INT64_MIN,
    INT64_MAX,
    find_pair_reference,
    find_pair_indexed
)


class PairSearchTests(unittest.TestCase):

    def test_deterministic_cases(self):

        cases = [
            ([], 0, None),

            ([5], 10, None),

            ([5, 5], 10, (0, 1)),

            ([5, 5, 5], 10, (0, 1)),

            ([1, 4, 6, 9], 10, (0, 3)),

            ([-3, 7, 3, -7], 0, (0, 2)),

            (
                [INT64_MAX, 1],
                INT64_MIN,
                None
            ),

            (
                [INT64_MIN, INT64_MAX],
                -1,
                (0, 1)
            )
        ]

        for amounts, target, expected in cases:

            with self.subTest(
                amounts=amounts,
                target=target
            ):

                snapshot = amounts.copy()

                reference = find_pair_reference(
                    amounts, target
                )

                indexed = find_pair_indexed(
                    amounts, target
                )

                self.assertEqual(
                    reference.pair,
                    expected
                )

                self.assertEqual(
                    indexed.pair,
                    expected
                )

                self.assertEqual(
                    amounts,
                    snapshot
                )

                self.assertEqual(
                    indexed.metrics.iterations,
                    len(amounts)
                )

    def test_invalid_inputs(self):

        with self.assertRaises(TypeError):

            find_pair_indexed(None, 0)

        with self.assertRaises(TypeError):

            find_pair_indexed([True, 1], 2)

        with self.assertRaises(TypeError):

            find_pair_indexed([1.5, 2], 3)

        with self.assertRaises(OverflowError):

            find_pair_indexed(
                [INT64_MAX + 1],
                0
            )

    def test_trace_contract(self):

        events = []

        result = find_pair_indexed(
            [1, 4, 6, 9],
            10,
            trace=events.append
        )

        self.assertEqual(
            len(events),
            4
        )

        self.assertEqual(
            [e.index for e in events],
            [3, 2, 1, 0]
        )

        self.assertEqual(
            events[-1].best,
            result.pair
        )


if __name__ == "__main__":

    unittest.main()
```

Run:

```bash
python -m unittest -v
```

### **10.5 Exhaustive finite-domain validation**

Unlike the lower-bound search in Lesson 007, this algorithm accepts unsorted inputs and has order-sensitive output semantics.

We must therefore enumerate all ordered sequences rather than only sorted sequences.

For a value domain containing five elements and maximum length six:

\\[ C=\sum\_{n=0}^{6}5^n \\]

\\[ C=\frac{5^7-1}{4} =19531 \\]

Using nine targets:

\\[ 19531\times9 = 175779 \\]

The exhaustive validation procedure is:

```python
from itertools import product


def exhaustive_validation():

    cases = 0

    for n in range(7):

        for amounts in product(
            range(-2, 3),
            repeat=n
        ):

            for target in range(-4, 5):

                expected = find_pair_reference(
                    amounts,
                    target
                ).pair

                actual = find_pair_indexed(
                    amounts,
                    target
                ).pair

                assert expected == actual, (
                    amounts,
                    target,
                    expected,
                    actual
                )

                cases += 1

    return cases
```

The finite domain includes empty inputs, negative values, zero, duplicates, multiple solutions and no-solution cases.

### **10.6 Actual executed validation**

I executed compact versions of the exhaustive and reverse-indexed search kernels in the available Python environment.

Exhaustive differential cases

# **175,779**

All passed

Randomized differential cases

# **2,000**

All passed

Append-zero differential checks

# **2,000**

All passed

Equivalent-input repeat checks

# **2,000**

All passed

| Parameter                   | Actual configuration              |
| --------------------------- | --------------------------------- |
| Python runtime              | CPython 3.13.5                    |
| Architecture                | x86-64                            |
| Exhaustive lengths          | 0–6                               |
| Exhaustive values           | −2 through 2                      |
| Exhaustive targets          | −4 through 4                      |
| Random seed                 | 42                                |
| Randomized lengths          | 0–50                              |
| Extreme values              | Signed 64-bit minimum and maximum |
| Observed assertion failures | 0                                 |

The actual execution used compact kernels without the dataclass wrappers, public validation or trace callbacks.

The complete instrumented listing and its separate unittest suite have not been independently executed.

### **10.7 Reproducing the actual validation experiment**

The following compact implementations correspond to the executed search kernels.

```python
import itertools
import random

L = -(1 << 63)
H = (1 << 63) - 1


def reference(a, t):

    for i, x in enumerate(a):

        for j in range(i + 1, len(a)):

            if x + a[j] == t:

                return i, j

    return None


def indexed(a, t):

    m = {}
    best = None

    for i in range(len(a) - 1, -1, -1):

        c = t - a[i]

        if L <= c <= H and c in m:

            best = (i, m[c])

        m[a[i]] = i

    return best


checked = 0

for n in range(7):

    for a in itertools.product(
        range(-2, 3),
        repeat=n
    ):

        for t in range(-4, 5):

            assert reference(a, t) == indexed(a, t)

            checked += 1

print("Exhaustive cases:", checked)


rng = random.Random(42)

for _ in range(2000):

    a = [
        rng.choice([
            L,
            H,
            rng.randrange(-100, 101)
        ])
        for _ in range(rng.randrange(51))
    ]

    t = rng.choice([
        L,
        H,
        rng.randrange(-200, 201)
    ])

    p = indexed(a, t)

    assert p == reference(a, t)

    assert indexed(a + [0], t) == reference(
        a + [0], t
    )

    assert indexed(
        [x for x in a], t
    ) == p

print("Randomized cases: 2000")
```

The compact indexed kernel uses membership testing followed by dictionary indexing. The full implementation uses `dict.get`, so their constant-factor performance can differ.

### **10.8 Additional metamorphic validation**

The following tests extend the executed experiment and are supplied for local reproduction.

```python
import random


def metamorphic_validation():

    rng = random.Random(42)

    for _ in range(2000):

        amounts = [
            rng.randrange(-100, 101)
            for _ in range(rng.randrange(51))
        ]

        target = rng.randrange(-200, 201)

        original = indexed(amounts, target)

        # Translation invariance.
        translated = [x + 7 for x in amounts]

        assert indexed(
            translated,
            target + 14
        ) == original

        # Nonzero scaling.
        scaled = [x * -3 for x in amounts]

        assert indexed(
            scaled,
            target * -3
        ) == original

        # Append monotonicity.
        extended = amounts + [0, 10, -10]

        candidate = indexed(
            extended,
            target
        )

        if original is not None:

            assert candidate is not None

            assert candidate <= original
```

These properties follow from the mathematical specification in Section 07.

This exact metamorphic listing was not part of the executed validation run.

### **10.9 Controlled mutation testing**

A mutation runner can deliberately introduce the following defects:

```python
def mutant(a, t, mode):

    suffix = {}
    best = None

    for i in range(len(a) - 1, -1, -1):

        if mode == "insert_first":

            suffix[a[i]] = i

        complement = t - a[i]

        if complement in suffix:

            best = (i, suffix[complement])

            if mode == "early_return":

                return best

        if mode == "never_overwrite":

            suffix.setdefault(a[i], i)

        else:

            suffix[a[i]] = i

    return best
```

Analytically derived counterexamples:

| Mutation        | Input       | Target | Correct | Mutated |
| --------------- | ----------- | ------ | ------- | ------- |
| Insert first    | `[5]`       | 10     | None    | `(0,0)` |
| Early return    | `[1,4,6,9]` | 10     | `(0,3)` | `(1,2)` |
| Never overwrite | `[5,5,5]`   | 10     | `(0,1)` | `(0,2)` |

These mutation examples were derived by tracing the code. The mutation runner was not executed in the current experiment.

## **11 — Standard library and source-code investigation**

### **11.1 C#&#x20;**`Dictionary<TKey,TValue>`

The optimized implementation depends on three dictionary operations:

```csharp
var suffix = new Dictionary<long, int>();

suffix.TryGetValue(key, out int index);

suffix[key] = currentIndex;
```

The public contract provides key-value lookup and replacement semantics.

Conceptually, lookup involves:

```plaintext
Key
 ↓
Hash calculation
 ↓
Bucket selection
 ↓
Candidate entry inspection
 ↓
Equality comparison
 ↓
Value retrieval or absence
```

The exact collision-resolution and capacity-management mechanisms depend on the .NET runtime implementation.

### **11.2&#x20;**`TryGetValue`**&#x20;versus repeated lookup**

Prefer:

```csharp
if (suffix.TryGetValue(
    complement,
    out int j))
{
    best = new IndexPair(i, j);
}
```

over:

```csharp
if (suffix.ContainsKey(complement))
{
    best = new IndexPair(
        i,
        suffix[complement]);
}
```

The second version requests membership testing and then another lookup.

The first expresses both operations through one API call.

### **11.3 Python dictionary operations**

Python offers several relevant interfaces.

| Operation                  | Behavior                           |
| -------------------------- | ---------------------------------- |
| `key in d`                 | Membership test                    |
| `d[key]`                   | Retrieve value or raise `KeyError` |
| `d.get(key)`               | Retrieve value or default          |
| `d[key] = value`           | Insert or replace                  |
| `d.setdefault(key, value)` | Insert only when absent            |

The last distinction is critical.

```python
suffix[amount] = i
```

preserves the smallest suffix index during reverse traversal.

Using:

```python
suffix.setdefault(amount, i)
```

would preserve the first index encountered during reverse traversal, which is the largest occurrence.

The data structure would remain internally valid, but the algorithm-specific invariant would fail.

### **11.4 Logical dictionary state versus physical storage**

This diagram is an abstract hash-table lookup, not an exact representation of either CPython or .NET dictionary memory layout.

### **11.5 Runtime source investigation targets**

| Runtime | Source file     | Investigation subject                            |
| ------- | --------------- | ------------------------------------------------ |
| .NET    | `Dictionary.cs` | Lookup, insertion, resizing and collision chains |
| .NET    | `Int128.cs`     | Widened integer arithmetic                       |
| CPython | `dictobject.c`  | Dictionary lookup and storage                    |
| CPython | `longobject.c`  | Arbitrary-precision integer arithmetic           |
| CPython | `listobject.c`  | List storage and indexed access                  |

Pinned source references:

- [.NET 8.0.0 Dictionary.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/Dictionary.cs?utm_source=chatgpt.com)
- [.NET 8.0.0 Int128.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Int128.cs?utm_source=chatgpt.com)
- [CPython 3.13.5 dictobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/dictobject.c?utm_source=chatgpt.com)
- [CPython 3.13.5 longobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/longobject.c?utm_source=chatgpt.com)
- [CPython 3.13.5 listobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/listobject.c?utm_source=chatgpt.com)

These files are supplied as pinned investigation targets. Their contents were not independently retrieved and inspected line by line during this lesson.

### **11.6 Standard-library abstractions are not complete algorithms**

A dictionary provides:

\\[ Key\rightarrow Value \\]

It does not automatically establish:

- Which index should be stored.
- Whether duplicates should overwrite.
- Which traversal direction is correct.
- Whether an element may match itself.
- Which solution should be returned.

These are algorithm-design decisions.

A significant part of DSA engineering is learning to construct problem-specific invariants using general-purpose data structures.

## **12 — Performance benchmarking and optimization**

### **12.1 Benchmark contract**

A benchmark must specify exactly what is being measured.

Define:

\\[ B=(W,E,M,P,S) \\]

where:

| Symbol  | Meaning                         |
| ------- | ------------------------------- |
| \\(W\\) | Workload and input distribution |
| \\(E\\) | Execution environment           |
| \\(M\\) | Measurement mechanism           |
| \\(P\\) | Experimental procedure          |
| \\(S\\) | Reported statistics             |

A runtime number without this context is difficult to interpret or reproduce.

### **12.2 Correctness before measurement**

Before comparing two implementations, establish:

\\[ f\_{\mathrm{reference}}(A,t) = f\_{\mathrm{indexed}}(A,t) \\]

for the benchmark workload.

Otherwise, a faster implementation might simply perform less required work or return a different result.

For example, comparing an any-pair algorithm that exits immediately against a lexicographic-minimum algorithm would not necessarily be a fair comparison.

### **12.3 Actual benchmark workload**

The executed experiment used:

\\[ A=[0,1,2,\ldots,n-1] \\]

and:

\\[ t=-1 \\]

Because every input value is nonnegative, no valid pair exists.

This creates a worst-case reference workload requiring exhaustive pair enumeration.

| Parameter               | Actual configuration                       |
| ----------------------- | ------------------------------------------ |
| Runtime                 | CPython 3.13.5                             |
| Architecture            | x86-64                                     |
| Input sizes             | 100, 500, 2,000                            |
| Input distribution      | Consecutive nonnegative integers           |
| Target                  | −1                                         |
| Expected result         | None                                       |
| Warmup                  | One verified invocation per implementation |
| Repetitions             | Five                                       |
| Timer                   | `time.perf_counter_ns()`                   |
| Reported statistic      | Median                                     |
| Input generation        | Excluded                                   |
| Dictionary construction | Included                                   |
| Trace collection        | Excluded                                   |
| Public input validation | Excluded                                   |

### **12.4 Actual measured results**

All timings are milliseconds per complete search.

| Input size | Reference median | Indexed median | Observed runtime ratio |
| ---------- | ---------------- | -------------- | ---------------------- |
| 100        | 0.1256 ms        | 0.0100 ms      | 12.56×                 |
| 500        | 4.0699 ms        | 0.0488 ms      | 83.40×                 |
| 2,000      | 65.3044 ms       | 0.1980 ms      | 329.82×                |

Exhaustive referenceReverse hash index

0 ms20 ms40 ms60 ms80 ms1005002,000

Reference at n = 2,000

# **65.304 ms**

Indexed at n = 2,000

# **0.198 ms**

Reference pair comparisons

# **1,999,000**

Indexed iterations

# **2,000**

The measured improvement applies to this specific no-solution workload and these compact Python implementations.

### **12.5 Raw timing samples**

The actual recorded samples are:

| n     | Implementation | Samples in milliseconds                     |
| ----- | -------------- | ------------------------------------------- |
| 100   | Reference      | 0.1279, 0.1256, 0.1249, 0.1404, 0.1248      |
| 100   | Indexed        | 0.0112, 0.0104, 0.0100, 0.0100, 0.0097      |
| 500   | Reference      | 3.7464, 4.2543, 3.9014, 4.1846, 4.0699      |
| 500   | Indexed        | 0.0513, 0.0493, 0.0473, 0.0474, 0.0488      |
| 2,000 | Reference      | 70.8607, 64.5554, 64.5162, 67.6168, 65.3044 |
| 2,000 | Indexed        | 0.2018, 0.1972, 0.1959, 0.1980, 0.2128      |

Reporting raw samples makes the median calculation independently verifiable.

### **12.6 Empirical scaling analysis**

Increasing \\(n\\) from 500 to 2,000 multiplies the input size by four.

For the reference algorithm:

\\[ \frac{65.3044}{4.0699} \approx16.05 \\]

The theoretical quadratic growth factor is approximately:

\\[ 4^2=16 \\]

For the indexed algorithm:

\\[ \frac{0.1980}{0.0488} \approx4.06 \\]

The theoretical linear growth factor is:

\\[ 4 \\]

The observed measurements are consistent with the analytical complexity models for this workload.

They do not independently prove the asymptotic bounds.

### **12.7 Benchmark reproduction code**

Using the compact `reference` and `indexed` functions from Section 10.7:

```python
import statistics
import time


for n in (100, 500, 2000):

    amounts = list(range(n))

    target = -1

    for function in (reference, indexed):

        # Correctness verification and warmup.
        assert function(
            amounts,
            target
        ) is None

        samples = []

        for _ in range(5):

            start = time.perf_counter_ns()

            function(amounts, target)

            elapsed = (
                time.perf_counter_ns() - start
            )

            samples.append(
                round(elapsed / 1_000_000, 4)
            )

        print({
            "n": n,
            "algorithm": function.__name__,
            "samples_ms": samples,
            "median_ms": statistics.median(samples)
        })
```

Timing results will vary between machines and executions.

### **12.8 Workload-sensitive performance**

The reference algorithm exits when it discovers the first valid pair.

Therefore, the location of the correct result strongly influences its cost.

### **Workload-sensitive operation explorer**

Input size: 2,000Position of first valid pair

First possible pair

First pair beginning at the middle index

No valid pair

Reference pair comparisons

# **1,999,000**

Indexed iterations

# **2,000**

Analytical work counts for the core algorithms. Dictionary operations and pair comparisons have different execution costs.

A realistic benchmark suite should include:

| Workload           | Purpose                                     |
| ------------------ | ------------------------------------------- |
| Immediate match    | Measure reference best case                 |
| Late match         | Measure expensive successful search         |
| No match           | Measure exhaustive worst case               |
| All equal          | Measure duplicate-heavy dictionary behavior |
| High distinctness  | Measure dictionary memory growth            |
| Extreme integers   | Measure numeric-boundary handling           |
| Adversarial hashes | Investigate collision sensitivity           |

The executed benchmark covered the no-match, high-distinctness workload only.

### **12.9 Measuring allocations**

In Python, allocation behavior can be investigated using `tracemalloc`.

```python
import tracemalloc

amounts = list(range(10000))

tracemalloc.start()

result = indexed(amounts, -1)

current, peak = tracemalloc.get_traced_memory()

tracemalloc.stop()

print("Current bytes:", current)
print("Peak bytes:", peak)
```

This should be run separately from the main timing experiment because allocation tracing introduces measurement overhead.

In .NET, useful facilities include:

```csharp
GC.GetAllocatedBytesForCurrentThread();
```

and BenchmarkDotNet's memory diagnoser.

Neither Python nor C# allocation measurements were performed in the actual experiment.

### **12.10 Performance optimization opportunities**

| Optimization                              | Potential benefit           | Required safeguard                       |
| ----------------------------------------- | --------------------------- | ---------------------------------------- |
| Use one dictionary lookup                 | Reduce repeated lookup work | Preserve absence semantics               |
| Preallocate dictionary capacity           | Reduce resizing             | Avoid excessive memory reservation       |
| Disable trace collection                  | Reduce allocations          | Preserve required production diagnostics |
| Validate immutable input once             | Avoid repeated validation   | Maintain ownership guarantees            |
| Use bounded direct addressing             | Predictable lookup cost     | Ensure value range is sufficiently small |
| Replace arbitrary-precision intermediates | Reduce arithmetic overhead  | Preserve exact arithmetic                |

Optimization must preserve the logical contract.

The reference oracle and regression corpus provide evidence that the optimized implementation has not changed behavior.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Pattern: derive the contract before choosing the algorithm**

A common mistake is recognizing a familiar problem and immediately applying a memorized solution.

For this lesson:

```plaintext
Find two numbers whose sum equals a target.
```

That description is incomplete.

The actual requirements include:

```plaintext
Return the smallest original index pair.

Preserve duplicate occurrences.

Never reuse an index.

Perform exact arithmetic.

Preserve input order and contents.
```

These requirements determine which familiar algorithms are valid.

### **13.2 Pattern: exhaustive oracle first**

A simple reference implementation provides several benefits:

| Benefit                | Engineering value          |
| ---------------------- | -------------------------- |
| Easy to reason about   | Lower proof complexity     |
| Independent strategy   | Strong differential oracle |
| Natural enumeration    | Predictable tie-breaking   |
| Small-domain execution | Exhaustive validation      |
| Failure reproduction   | Clear expected result      |

The reference implementation does not need to be suitable for production-scale workloads.

It must be suitable for trustworthy validation.

### **13.3 Pattern: algebraic reduction**

The original search condition:

\\[ a_i+a_j=t \\]

becomes:

\\[ a_j=t-a_i \\]

This is an example of reducing a combinatorial search to a lookup problem.

Related patterns appear throughout DSA:

| Original problem            | Reduced representation   |
| --------------------------- | ------------------------ |
| Pair-sum search             | Complement dictionary    |
| Duplicate detection         | Membership set           |
| Frequency counting          | Value-to-count map       |
| Prefix-sum search           | Prefix-to-index map      |
| Grouping equivalent records | Canonical-key dictionary |
| Repeated computation        | Memoization table        |

The important skill is recognizing which previously computed information can eliminate repeated work.

### **13.4 Pattern: store sufficient information**

For each value, our dictionary stores only the smallest eligible index.

It does not store every matching index.

This is sufficient because the contract asks for one lexicographically smallest pair.

If the requirement were to return all pairs, storing one index would no longer be sufficient.

This illustrates a general principle:

> Choose the smallest state representation that preserves every distinction required by the output contract.

### **13.5 Pattern: deterministic tie-breaking**

Deterministic ordering is important in many enterprise systems.

| Application             | Possible tie-breaking policy              |
| ----------------------- | ----------------------------------------- |
| Transaction matching    | Smallest immutable transaction ID         |
| Job scheduling          | Priority, then arrival sequence           |
| Query result ordering   | Sort key, then unique record ID           |
| Shortest-path selection | Distance, then deterministic predecessor  |
| Cache eviction          | Access timestamp, then entry ID           |
| Financial allocation    | Priority, then stable business identifier |

Without an explicit tie-breaking rule, two correct implementations may produce different results.

That can complicate auditability, replay and distributed reconciliation.

### **13.6 Pattern: separate logical and physical optimization**

A logical optimization changes the computational strategy:

\\[ O(n^2)\rightarrow O(n) \\]

A physical optimization changes how the selected strategy executes:

```plaintext
Repeated lookup → single lookup

Dynamic allocation → preallocation

Full tracing → selective tracing
```

Logical optimization usually provides the largest improvement at scale.

Physical optimization remains important once the correct asymptotic strategy has been selected.

### **13.7 Pattern: define error semantics deliberately**

There are three distinct categories of outcomes.

\#chatgpt-mermaid-\_r_c9j\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c9j\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c9j\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c9j\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c9j\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9j\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c9j\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c9j\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c9j\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c9j\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c9j\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c9j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9j\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9j\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c9j\_ p{margin:0;}#chatgpt-mermaid-\_r_c9j\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9j\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9j\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9j\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c9j\_ .label text,#chatgpt-mermaid-\_r_c9j\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9j\_ .node rect,#chatgpt-mermaid-\_r_c9j\_ .node circle,#chatgpt-mermaid-\_r_c9j\_ .node ellipse,#chatgpt-mermaid-\_r_c9j\_ .node polygon,#chatgpt-mermaid-\_r_c9j\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c9j\_ .rough-node .label text,#chatgpt-mermaid-\_r_c9j\_ .node .label text,#chatgpt-mermaid-\_r_c9j\_ .image-shape .label,#chatgpt-mermaid-\_r_c9j\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c9j\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c9j\_ .rough-node .label,#chatgpt-mermaid-\_r_c9j\_ .node .label,#chatgpt-mermaid-\_r_c9j\_ .image-shape .label,#chatgpt-mermaid-\_r_c9j\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c9j\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c9j\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9j\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9j\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c9j\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c9j\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c9j\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c9j\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c9j\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c9j\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c9j\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9j\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9j\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c9j\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c9j\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c9j\_ .icon-shape,#chatgpt-mermaid-\_r_c9j\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c9j\_ .icon-shape p,#chatgpt-mermaid-\_r_c9j\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c9j\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c9j\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c9j\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c9j\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c9j\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c9j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c9j\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c9j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c9j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9j\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c9j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c9j\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c9j\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c9j\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c9j\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c9j\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c9j\_ .node rect,#chatgpt-mermaid-\_r_c9j\_ .node circle,#chatgpt-mermaid-\_r_c9j\_ .node ellipse,#chatgpt-mermaid-\_r_c9j\_ .node polygon,#chatgpt-mermaid-\_r_c9j\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c9j\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c9j\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c9j\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c9j\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c9j\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Algorithm invocationValid input?Contract exceptionSolution exists?Normal absence resultValid resultNoYesNoYes

Returning absence for invalid input hides caller defects.

Throwing an exception for ordinary absence unnecessarily complicates control flow.

A well-designed API distinguishes these cases.

### **13.8 Pattern: protect the performance contract**

An implementation can remain functionally correct while becoming much slower.

For example:

```python
for i in range(len(amounts) - 1, -1, -1):

    snapshot = suffix.copy()

    # Continue searching.
```

The copied snapshot may be unnecessary for correctness.

However, it changes the total computational work to:

\\[ \Theta(n^2) \\]

A complete engineering validation strategy therefore considers:

\\[ Behavioral\ correctness \\]

\\[ Resource\ correctness \\]

\\[ Operational\ reliability \\]

### **13.9 Algorithm selection decision guide**

| Requirement                             | Suitable approach                 |
| --------------------------------------- | --------------------------------- |
| Small input and simplest implementation | Exhaustive search                 |
| Large input and ordinary hash behavior  | Hash-indexed search               |
| Strict comparison-based time bound      | Balanced search tree              |
| Small bounded numeric domain            | Direct-address table              |
| Input already sorted                    | Consider two-pointer search       |
| All matching pairs required             | Output-sensitive enumeration      |
| Exact deterministic original indices    | Explicit index-aware tie-breaking |
| Severe memory constraints               | Consider time-space tradeoffs     |

There is no universally optimal algorithm independent of its contract, workload and resource constraints.

## **14 — Guided LeetCode solutions**

No LeetCode assignments are included in Lesson 008.

The updated roadmap reserves Lessons 001–022 for fundamentals-first instruction.

The transaction pair-search example is used as an original standalone engineering laboratory, with stricter deterministic selection, numeric-domain, observability and validation contracts than an ordinary introductory pair-search problem.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Deterministic banking reconciliation**

Consider a fictional settlement system containing the following transactions.

| Original index | Transaction ID | Amount    |
| -------------- | -------------- | --------- |
| 0              | TX-1001        | $700.00   |
| 1              | TX-1002        | $300.00   |
| 2              | TX-1003        | $500.00   |
| 3              | TX-1004        | $500.00   |
| 4              | TX-1005        | −$200.00  |
| 5              | TX-1006        | $1,200.00 |

Target:

\\[ t=\\$1,000.00 \\]

Represented in integer cents:

\\[ t=100000 \\]

Valid pairs include:

\\[ (0,1),\quad(2,3),\quad(4,5) \\]

The deterministic selection is:

\\[ (0,1) \\]

### **Deterministic reconciliation simulator**

Settlement target

## **$1,000.00**

0

**TX-1001**

Selected transaction

$700.00

1

**TX-1002**

Selected transaction

$300.00

2

**TX-1003**

Available transaction

$500.00

3

**TX-1004**

Available transaction

$500.00

4

**TX-1005**

Available transaction

−$200.00

5

**TX-1006**

Available transaction

$1,200.00

Valid pairs

# **3**

Selected index pair

# **(0, 1)**

All valid pairs: (0, 1), (2, 3), (4, 5)

### **15.1 Python transaction adapter**

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class Transaction:

    transaction_id: str

    amount_cents: int

    currency: str


def reconcile_pair(
    transactions,
    target_cents,
    currency
):

    identifiers = set()

    for tx in transactions:

        if tx.currency != currency:

            raise ValueError(
                "Mixed currencies are not permitted"
            )

        if tx.transaction_id in identifiers:

            raise ValueError(
                "Duplicate transaction identity"
            )

        identifiers.add(tx.transaction_id)

    amounts = [
        tx.amount_cents
        for tx in transactions
    ]

    result = find_pair_indexed(
        amounts,
        target_cents
    )

    if result.pair is None:

        return None

    i, j = result.pair

    return (
        transactions[i].transaction_id,
        transactions[j].transaction_id
    )
```

Example:

```python
transactions = [
    Transaction("TX-1001", 70000, "SGD"),
    Transaction("TX-1002", 30000, "SGD"),
    Transaction("TX-1003", 50000, "SGD"),
    Transaction("TX-1004", 50000, "SGD")
]

assert reconcile_pair(
    transactions,
    100000,
    "SGD"
) == ("TX-1001", "TX-1002")
```

### **15.2 C# transaction adapter**

```csharp
public sealed record Transaction(
    string TransactionId,
    long AmountCents,
    string Currency
);

public static class Reconciliation
{
    public static (
        string First,
        string Second
    )? FindTransactionPair(
        Transaction[] transactions,
        long targetCents,
        string currency)
    {
        ArgumentNullException.ThrowIfNull(
            transactions);

        ArgumentNullException.ThrowIfNull(
            currency);

        var ids = new HashSet<string>(
            StringComparer.Ordinal);

        var amounts =
            new long[transactions.Length];

        for (int i = 0;
             i < transactions.Length;
             i++)
        {
            Transaction tx = transactions[i];

            ArgumentNullException.ThrowIfNull(tx);

            if (!StringComparer.Ordinal.Equals(
                tx.Currency, currency))
            {
                throw new ArgumentException(
                    "Mixed currencies are not permitted.");
            }

            if (string.IsNullOrWhiteSpace(
                tx.TransactionId))
            {
                throw new ArgumentException(
                    "Invalid transaction identity.");
            }

            if (!ids.Add(tx.TransactionId))
            {
                throw new ArgumentException(
                    "Duplicate transaction identity.");
            }

            amounts[i] = tx.AmountCents;
        }

        SearchResult result =
            PairSearch.FindPairIndexed(
                amounts,
                targetCents);

        if (result.Pair is not IndexPair pair)
        {
            return null;
        }

        return (
            transactions[pair.First].TransactionId,
            transactions[pair.Second].TransactionId
        );
    }
}
```

The adapters demonstrate domain validation, identity preservation and separation between the financial record representation and the core algorithm.

The C# adapter additionally rejects blank transaction IDs; the Python adapter would need the equivalent validation to make the domain adapters fully contract-compatible.

### **15.3 Business ordering versus physical ordering**

Our algorithm selects the smallest original array index.

But database query results do not necessarily have a stable order unless ordering is explicitly specified.

For example:

```sql
SELECT
    TransactionId,
    AmountCents,
    Currency
FROM SettlementTransactions
WHERE SettlementBatchId = @BatchId
ORDER BY
    BusinessSequence,
    TransactionId;
```

The ordering columns must collectively provide deterministic ordering for eligible records.

Otherwise, the same logical transaction set may produce different selected pairs on different executions.

The deterministic algorithm contract depends on a deterministic input representation.

### **15.4 Production correctness boundary**

Pair matching alone does not establish that two transactions should be reconciled.

A real banking workflow must additionally consider:

- Currency and settlement-date compatibility.
- Transaction eligibility and authorization.
- Immutable business identity.
- Concurrent updates.
- Previously reconciled records.
- Idempotent processing.
- Transactional persistence.
- Audit and reconciliation evidence.

A search result identifies a candidate pair. It does not authorize or commit a financial operation.

### **Laboratory 2 — Common engineering evidence manifest**

The updated roadmap explicitly requires a common evidence manifest containing input encoding, seed, preconditions, expected result, observed result, operation counts, runtime version and compilation status.

### **15.5 Why evidence manifests matter**

Suppose a developer reports:

```plaintext
The optimized algorithm is correct and 300 times faster.
```

That statement is difficult to verify without knowing:

```plaintext
Which implementation?

Which input?

Which output contract?

Which runtime?

Which workload?

Which test generator?

Which timing procedure?
```

An evidence manifest makes these assumptions explicit.

### **15.6 Example evidence schema**

```json
{
  "schema_version": 1,
  "algorithm": "lexicographic_pair_search",
  "contract": {
    "index_base": 0,
    "numeric_domain": "signed_int64",
    "arithmetic": "exact",
    "tie_break": "lexicographic_index_pair",
    "input_mutation": "prohibited"
  },
  "input": {
    "encoding": "decimal_strings",
    "amounts": ["1", "4", "6", "9"],
    "target": "10"
  },
  "preconditions": {
    "stable_input": true,
    "distinct_indices_required": true
  },
  "expected_result": [0, 3],
  "observed_result": [0, 3],
  "validation": {
    "status": "passed",
    "method": "differential"
  },
  "operation_counts": {
    "indexed_iterations": 4,
    "logical_lookup_attempts": 4,
    "dictionary_updates": 4,
    "candidate_updates": 2,
    "evidence_type": "analytical"
  },
  "environment": {
    "runtime": "CPython 3.13.5",
    "architecture": "x86_64",
    "execution_scope": "compact_search_kernel",
    "csharp_compilation": "not_executed"
  }
}
```

This example combines a result covered by the executed exhaustive domain with analytically derived operation counts.

The counts were not collected from an executed instrumented version.

### **15.7 Why encode Int64 values as decimal strings?**

JSON itself permits integer number syntax.

However, some JSON consumers represent numbers using IEEE binary64 floating-point values.

Binary64 cannot exactly represent every signed 64-bit integer.

Its commonly used safe integer range is:

\\[ [-(2^{53}-1),2^{53}-1] \\]

For example:

```json
{
  "amount": 9223372036854775807
}
```

may lose precision when consumed by software using binary64 numbers.

A cross-language evidence format can instead use:

```json
{
  "amount": "9223372036854775807"
}
```

The schema must explicitly define the string as a decimal-encoded integer.

This preserves the original value when consumers parse it using appropriate integer types.

### **15.8 Python evidence serialization**

```python
import hashlib
import json


def encode_input(amounts, target):

    payload = {
        "amounts": [
            str(value)
            for value in amounts
        ],
        "target": str(target)
    }

    encoded = json.dumps(
        payload,
        sort_keys=True,
        separators=(",", ":"),
        ensure_ascii=True
    ).encode("utf-8")

    return encoded


def input_fingerprint(amounts, target):

    encoded = encode_input(
        amounts,
        target
    )

    return hashlib.sha256(
        encoded
    ).hexdigest()
```

A stable fingerprint helps identify identical serialized inputs.

It does not replace the original input or prove that the input is authentic.

For cross-language reproducibility, every implementation must use the same serialization rules, including key ordering, whitespace, encoding and numeric representation.

### **15.9 Evidence classification**

| Evidence label            | Meaning                                            |
| ------------------------- | -------------------------------------------------- |
| Analytical                | Derived mathematically                             |
| Executed                  | Observed from actual program execution             |
| Measured                  | Collected using a documented measurement procedure |
| Implemented, not executed | Source supplied but execution unverified           |
| Illustrative              | Example or conceptual design                       |
| Proposed                  | Architecture not deployed or implemented           |

These distinctions prevent expected behavior from being misrepresented as observed behavior.

### **Laboratory 3 — Regression corpus and failure reproduction**

A regression corpus should preserve known counterexamples independently of the current implementation.

Example:

```json
{
  "cases": [
    {
      "id": "tie-breaking-001",
      "amounts": ["1", "4", "6", "9"],
      "target": "10",
      "expected": [0, 3]
    },
    {
      "id": "duplicate-index-001",
      "amounts": ["5"],
      "target": "10",
      "expected": null
    },
    {
      "id": "duplicate-overwrite-001",
      "amounts": ["5", "5", "5"],
      "target": "10",
      "expected": [0, 1]
    },
    {
      "id": "overflow-001",
      "amounts": [
        "9223372036854775807",
        "1"
      ],
      "target": "-9223372036854775808",
      "expected": null
    }
  ]
}
```

Replay:

```python
import json


def replay_corpus(path):

    with open(path, encoding="utf-8") as file:

        corpus = json.load(file)

    for case in corpus["cases"]:

        amounts = [
            int(value)
            for value in case["amounts"]
        ]

        target = int(case["target"])

        expected = (
            tuple(case["expected"])
            if case["expected"] is not None
            else None
        )

        actual = find_pair_indexed(
            amounts,
            target
        ).pair

        if actual != expected:

            raise AssertionError({
                "case_id": case["id"],
                "expected": expected,
                "actual": actual
            })
```

### **15.10 Regression evidence lifecycle**

\#chatgpt-mermaid-\_r_ccf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ccf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ccf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ccf\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ccf\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ccf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ccf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ccf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ccf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ccf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ccf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ccf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ccf\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ccf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ccf\_ p{margin:0;}#chatgpt-mermaid-\_r_ccf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ccf\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ccf\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ccf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ccf\_ .label text,#chatgpt-mermaid-\_r_ccf\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ccf\_ .node rect,#chatgpt-mermaid-\_r_ccf\_ .node circle,#chatgpt-mermaid-\_r_ccf\_ .node ellipse,#chatgpt-mermaid-\_r_ccf\_ .node polygon,#chatgpt-mermaid-\_r_ccf\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ccf\_ .rough-node .label text,#chatgpt-mermaid-\_r_ccf\_ .node .label text,#chatgpt-mermaid-\_r_ccf\_ .image-shape .label,#chatgpt-mermaid-\_r_ccf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ccf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ccf\_ .rough-node .label,#chatgpt-mermaid-\_r_ccf\_ .node .label,#chatgpt-mermaid-\_r_ccf\_ .image-shape .label,#chatgpt-mermaid-\_r_ccf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ccf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ccf\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ccf\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ccf\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ccf\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ccf\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ccf\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ccf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ccf\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ccf\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ccf\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ccf\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ccf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ccf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ccf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ccf\_ .icon-shape,#chatgpt-mermaid-\_r_ccf\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ccf\_ .icon-shape p,#chatgpt-mermaid-\_r_ccf\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ccf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ccf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ccf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ccf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ccf\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ccf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ccf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ccf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ccf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ccf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ccf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ccf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ccf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ccf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ccf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ccf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ccf\_ .node rect,#chatgpt-mermaid-\_r_ccf\_ .node circle,#chatgpt-mermaid-\_r_ccf\_ .node ellipse,#chatgpt-mermaid-\_r_ccf\_ .node polygon,#chatgpt-mermaid-\_r_ccf\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ccf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ccf\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ccf\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ccf\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ccf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Discover failureCapture exact inputMinimize counterexampleVerify expected resultindependentlyCorrect implementationAdd permanent regressionfixtureReplay on future changes

A discovered defect becomes reusable engineering knowledge.

The regression corpus should remain useful even when the optimized implementation is replaced.

### **Laboratory 4 — Enterprise validation and deployment architecture**

Consider a conceptual banking reconciliation service.

**Transaction ingestion**

Immutable IDs, amount encoding, currency and eligibility

**Contract validation**

Numeric domain, stable ordering, duplicate identity policy

**Reference oracle**

Bounded offline validation

**Optimized search**

Production candidate selection

**Business eligibility verification**

Authorization, transaction status, settlement constraints

**Transactional persistence**

Concurrency control, idempotency, atomic state transitions

**Audit and reconciliation evidence**

Selected identities, contract version, outcome and trace correlation

### **15.11 Separation of algorithm and application responsibilities**

| Algorithm responsibility             | Application responsibility                        |
| ------------------------------------ | ------------------------------------------------- |
| Identify a mathematically valid pair | Determine business eligibility                    |
| Return deterministic indices         | Establish stable record ordering                  |
| Preserve input                       | Control concurrent modifications                  |
| Handle numeric boundaries            | Define currency and rounding policy               |
| Provide diagnostic events            | Apply logging and data-redaction policy           |
| Return absence                       | Determine business workflow for unmatched records |
| Minimize computational cost          | Maintain service-level objectives                 |

This separation prevents the core algorithm from becoming tightly coupled to infrastructure or business workflow concerns.

### **15.12 Validation pipeline**

| Stage                  | Validation                                     |
| ---------------------- | ---------------------------------------------- |
| Local development      | Deterministic fixtures and invariant traces    |
| Continuous integration | Unit and differential testing                  |
| Scheduled validation   | Larger exhaustive domains and mutation testing |
| Release validation     | Performance and memory measurements            |
| Integration testing    | Transactional behavior and concurrency         |
| Production monitoring  | Reconciliation accuracy and operational health |

The reference implementation can be used for bounded offline validation and sampled comparisons where the quadratic cost is acceptable.

It should not automatically be executed against every large production batch.

### **15.13 Laboratory execution status**

The transaction adapters, evidence serialization, regression replay and deployment architecture are instructional examples.

The exact listings were not separately executed, and no banking service, database integration or production infrastructure was deployed.

The actual executed evidence is limited to the compact Python search kernels, differential validation and benchmark experiment.

## **16 — Technical summary, official references and next lesson**

### **16.1 Core mathematical formulas**

| Concept                      | Formula                                                                  |
| ---------------------------- | ------------------------------------------------------------------------ |
| Valid index pair             | \\(0\le i\<j\<n\\)                                                       |
| Pair condition               | \\(a_i+a_j=t\\)                                                          |
| Deterministic result         | \\(\min\_{\mathrm{lex}}S(A,t)\\)                                         |
| Complement                   | \\(c=t-a_i\\)                                                            |
| Search-space cardinality     | \\(n(n-1)/2\\)                                                           |
| Suffix index                 | \\(M_i(v)=\min\\{j>i:a_j=v\\}\\)                                         |
| Termination ranking function | \\(V=i+1\\)                                                              |
| Exhaustive test-domain size  | \\(t\sum\_{k=0}^{N}m^k\\), where \\(t\\) is the number of tested targets |
| Translation property         | \\(f(A+c,t+2c)=f(A,t)\\)                                                 |
| Scaling property             | \\(f(kA,kt)=f(A,t),\ k\ne0\\)                                            |

### **16.2 Complexity summary**

| Algorithm or operation             | Time                                 | Auxiliary space          |
| ---------------------------------- | ------------------------------------ | ------------------------ |
| Exhaustive reference, worst case   | \\(\Theta(n^2)\\)                    | \\(\Theta(1)\\)          |
| Exhaustive reference, best case    | \\(\Theta(1)\\)                      | \\(\Theta(1)\\)          |
| Reverse-indexed search, expected   | \\(\Theta(n)\\)                      | \\(O(u)\\)               |
| Reverse-indexed search, worst case | \\(O(n^2)\\)                         | \\(O(n)\\)               |
| Full input validation              | \\(\Theta(n)\\)                      | \\(\Theta(1)\\)          |
| Trace-event collection             | \\(\Theta(n)\\) additional work      | \\(\Theta(n)\\)          |
| Full dictionary snapshot per step  | \\(O(n^2)\\)                         | \\(O(n^2)\\) if retained |
| Enumerating all valid pairs        | At least \\(\Omega(k)\\) output work | Output-dependent         |

Here, \\(u\\) is the number of distinct input values and \\(k\\) is the number of emitted pairs.

The reference best-case bound describes the trusted search kernel, excluding full Python input validation.

### **16.3 Actual execution evidence**

### **Standalone capstone validation**

Exhaustive differential validation

175,779 / 175,779

Randomized differential validation

2,000 / 2,000

Append-zero differential validation

2,000 / 2,000

Equivalent-input repeat validation

2,000 / 2,000

Measured no-solution workload, n = 2,000

Reference

## **65.3044 ms**

Indexed

## **0.1980 ms**

Runtime ratio

## **329.8×**

C# compilation and execution were unavailable because the .NET SDK was not installed.

### **16.4 Engineering decisions and limitations**

The following decisions were made for this lesson:

| Decision                         | Rationale                                                     |
| -------------------------------- | ------------------------------------------------------------- |
| Transaction pair reconciliation  | Integrates contracts, proofs, numeric safety and optimization |
| Lexicographic index ordering     | Provides unique deterministic output                          |
| Signed 64-bit input domain       | Establishes a shared C# and Python numeric contract           |
| `Int128` intermediates in C#     | Prevents fixed-width intermediate overflow                    |
| Reverse dictionary traversal     | Simplifies deterministic suffix invariants                    |
| Exhaustive domain of lengths 0–6 | Provides tractable complete finite-domain validation          |
| No-solution benchmark            | Demonstrates worst-case exhaustive search growth              |

The updated roadmap and lesson standard were retrieved and checked directly. The Python experiment was actually executed, including the raw timing samples reported above.

The full instrumented implementations, mutation runner, additional metamorphic tests, transaction adapters and evidence-manifest code remain unverified by execution. Runtime source files were not independently inspected. CPU model, allocation measurements and C# performance measurements were not collected.

### **16.5 Official and academic references**

| Reference                                                                                                                                                     | Subject                              |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                    | Algorithm design and data structures |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)      | Discrete mathematics and proofs      |
| [Python data structures](https://docs.python.org/3/tutorial/datastructures.html?utm_source=chatgpt.com)                                                       | Lists, dictionaries and sets         |
| [Python built-in types](https://docs.python.org/3/library/stdtypes.html?utm_source=chatgpt.com)                                                               | Integer and dictionary semantics     |
| [Python dataclasses](https://docs.python.org/3/library/dataclasses.html?utm_source=chatgpt.com)                                                               | Structured immutable results         |
| [Python itertools](https://docs.python.org/3/library/itertools.html?utm_source=chatgpt.com)                                                                   | Exhaustive input generation          |
| [Python unittest](https://docs.python.org/3/library/unittest.html?utm_source=chatgpt.com)                                                                     | Software validation                  |
| [Python time](https://docs.python.org/3/library/time.html?utm_source=chatgpt.com)                                                                             | Performance measurement              |
| [Microsoft Dictionary](https://learn.microsoft.com/en-us/dotnet/api/system.collections.generic.dictionary-2?utm_source=chatgpt.com)                           | Generic hash dictionary              |
| [Microsoft Int128](https://learn.microsoft.com/en-us/dotnet/api/system.int128?utm_source=chatgpt.com)                                                         | Widened arithmetic                   |
| [Microsoft C# records](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/builtin-types/record?utm_source=chatgpt.com)                        | Value-oriented result representation |
| [Microsoft checked and unchecked](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/checked-and-unchecked?utm_source=chatgpt.com) | Overflow behavior                    |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                        | Controlled .NET benchmarking         |
| [RFC 8259 — JSON](https://www.rfc-editor.org/rfc/rfc8259?utm_source=chatgpt.com)                                                                              | Cross-language data encoding         |

Supplementary reference: [Algorithms — tamnd](https://brain.tamnd.com/programming/algorithms/?utm_source=chatgpt.com).

Recommended books include *Introduction to Algorithms* by Cormen, Leiserson, Rivest and Stein; *The Algorithm Design Manual* by Steven Skiena; and *Object-Oriented Software Construction* by Bertrand Meyer.

### **16.6 Phase 01 — Foundations consolidated**

With Lesson 008, we have reached the end of the foundational phase of our DSA Engineering Master Roadmap.

| Lesson | Fundamental engineering discipline            |
| ------ | --------------------------------------------- |
| 001    | Computational thinking                        |
| 002    | Formal specification and computational models |
| 003    | Control flow and execution tracing            |
| 004    | Abstract data types and interface contracts   |
| 005    | Correctness proofs and invariants             |
| 006    | Algorithm design methodology                  |
| 007    | Testing, debugging and edge conditions        |
| 008    | Integrated algorithm engineering              |

These foundations will be applied repeatedly throughout the remaining curriculum.

The next phase introduces more rigorous mathematical tools for reasoning about algorithms, their correctness and their resource consumption.

### **16.7 The algorithm engineering standard to retain**

01

**Specification**

Precisely define valid inputs, outputs and deterministic selection.

02

**Representation**

Choose state that preserves every required distinction.

03

**Reference algorithm**

Construct an independent and understandable correctness oracle.

04

**Optimization**

Eliminate unnecessary work through mathematical structure.

05

**Proof**

Establish initialization, maintenance, termination and postconditions.

06

**Implementation**

Preserve contracts under actual language and runtime semantics.

07

**Validation**

Combine deterministic, exhaustive, differential and property-based tests.

08

**Observability**

Expose meaningful state transitions without unnecessary overhead.

09

**Measurement**

Compare equivalent workloads using reproducible experiments.

10

**Evidence**

Distinguish mathematical guarantees, executed results and proposed designs.

The central principle of this capstone is:

**An algorithm is not merely a sequence of instructions that produces an answer. It is an implementation of a mathematical and operational contract whose correctness, resource consumption and behavior must be independently defensible.**

## **Next lesson — Phase 02: Discrete Mathematics & Complexity Analysis**

### **Lesson 009 — Discrete Mathematics for DSA**

The canonical title and scope are confirmed from the updated roadmap.&#x20;

dsa-engineering-master-roadmap(1).md



The next lesson will cover:

- Sets, subsets, multisets and power sets.
- Union, intersection, difference and Cartesian products.
- Relations, equivalence relations and partitions.
- Reflexivity, symmetry, antisymmetry and transitivity.
- Functions, injectivity, surjectivity and bijectivity.
- Partial orders, strict orders and total orders.
- Hasse diagrams, lattices and well-orders.
- Propositional logic, predicate logic and quantifiers.
- Boolean algebra.
- Directed reachability.
- Finite-state machines.
- Standalone finite-set operations and relation validation in C# and Python.
- Synthetic banking customer, account and transaction relationships.

## **Reusable next-lesson prompt**

Start Lesson 009 — Discrete Mathematics for DSA.

Begin Phase 02 — Discrete Mathematics & Complexity Analysis.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Teach me in full technical detail, including sets, multisets, power sets, set algebra, Cartesian products, relations, equivalence relations, partitions, reflexivity, symmetry, antisymmetry, transitivity, functions, injective and surjective mappings, bijections, partial orders, strict orders, total orders, Hasse diagrams, lattices, well-orders, propositional logic, predicate logic, quantifiers, Boolean algebra, directed reachability and finite-state machines.

Include mathematical derivations, formal proofs, internal diagrams, worked examples, standalone C# and Python implementations of finite-set operations and relation checks, deterministic and exhaustive software validation, operation counters, standard-library investigation, performance experiments and enterprise banking laboratories.

Distinguish actual execution results from analytical evidence and proposed architecture.

No cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

&#x20;Copy promptStart Lesson 009&#x20;
