# **Lesson 011 — Asymptotic Time Complexity**

## **Phase 02 — Discrete Mathematics & Complexity Analysis**

## **01 — Learning objectives and prerequisites**

In Lesson 010, we studied logarithms, growth functions, arithmetic and geometric summations, harmonic series, generating functions and mathematical workload models.

We now use those mathematical foundations to develop a rigorous framework for analyzing algorithm efficiency.

Asymptotic analysis allows us to reason about algorithms independently of a particular programming language, processor, operating system or hardware configuration.

However, asymptotic analysis is more than identifying whether an algorithm is \\(O(n)\\) or \\(O(n^2)\\). It requires understanding the computational model, input representation, mathematical bounds, worst-case behavior, problem-specific lower bounds and fundamental limits of computational tractability.

### **1.1 Learning objectives**

By the end of this lesson, you should understand:

| Area                     | Technical coverage                                                     |
| ------------------------ | ---------------------------------------------------------------------- |
| Computational cost       | Input size, primitive operations, cost functions                       |
| Asymptotic notation      | Big-O, Big-Omega, Big-Theta, little-o, little-omega                    |
| Mathematical proofs      | Constants, thresholds, inequalities and limits                         |
| Case analysis            | Best, worst, average and expected complexity                           |
| Growth classification    | Logarithmic, polynomial, quasipolynomial, exponential and factorial    |
| Multivariable complexity | Independent input dimensions and parameterized costs                   |
| Lower bounds             | Comparison models, decision trees and information theory               |
| Input encoding           | Numeric magnitude, bit length and pseudopolynomial complexity          |
| Complexity theory        | P, NP, co-NP, NP-hard and NP-complete                                  |
| Certificate verification | Polynomial-time verification and witness construction                  |
| Implementation           | Standalone C# and Python algorithms                                    |
| Performance engineering  | Instrumentation, empirical growth and scalability                      |
| Enterprise applications  | Banking reconciliation, transaction selection and workload forecasting |

### **1.2 Prerequisites**

This lesson builds upon the following concepts.

| Previous lesson | Required foundation                         |
| --------------- | ------------------------------------------- |
| Lesson 002      | Computational models and input encoding     |
| Lesson 003      | Control flow and execution tracing          |
| Lesson 005      | Algorithm correctness and invariants        |
| Lesson 006      | Foundational complexity analysis            |
| Lesson 007      | Testing and edge conditions                 |
| Lesson 009      | Discrete mathematics                        |
| Lesson 010      | Logarithms, summations and growth functions |

### **1.3 The central engineering problem**

Suppose a bank needs to process one million transactions.

Two algorithms solve the same problem correctly:

\\[ T_A(n)=1000n \\]

\\[ T_B(n)=n^2 \\]

For small inputs, Algorithm B may be faster.

For large inputs, Algorithm A eventually dominates.

| Input size | Algorithm A   | Algorithm B       | Less abstract work |
| ---------- | ------------- | ----------------- | ------------------ |
| 10         | 10,000        | 100               | B                  |
| 100        | 100,000       | 10,000            | B                  |
| 1,000      | 1,000,000     | 1,000,000         | Equal              |
| 10,000     | 10,000,000    | 100,000,000       | A                  |
| 1,000,000  | 1,000,000,000 | 1,000,000,000,000 | A                  |

Asymptotically:

\\[ T_A(n)\in\Theta(n) \\]

\\[ T_B(n)\in\Theta(n^2) \\]

The crossover point is:

\\[ 1000n=n^2 \\]

For positive \\(n\\):

\\[ n=1000 \\]

This illustrates the difference between **asymptotic superiority and practical superiority at a particular input size**.

## **02 — Fundamental concepts and terminology**

The updated master roadmap confirms that Lesson 011 covers formal asymptotic bounds, instrumented scans, comparison-based lower bounds, computational tractability, encoded bit length, polynomial-time certificate verification and synthetic subset-allocation experiments. The implementations below follow that scope and the standalone lesson policy.&#x20;

dsa-engineering-master-roadmap(1).md

dsa-lesson-standard(1).md



### **2.1 What is asymptotic analysis?**

Asymptotic analysis is the mathematical study of how a function behaves as its input grows toward infinity.

For algorithm analysis, we typically study:

\\[ n\rightarrow\infty \\]

where \\(n\\) represents a defined measure of input size.

We are interested in the growth of resource consumption:

\\[ T(n)=\text{time cost} \\]

\\[ S(n)=\text{space cost} \\]

Other resource functions are equally valid.

| Function   | Resource               |
| ---------- | ---------------------- |
| \\(C(n)\\) | Comparisons            |
| \\(A(n)\\) | Allocations            |
| \\(R(n)\\) | Memory reads           |
| \\(W(n)\\) | Memory writes          |
| \\(I(n)\\) | Storage I/O operations |
| \\(M(n)\\) | Network messages       |
| \\(B(n)\\) | Bytes transferred      |
| \\(E(n)\\) | Energy consumption     |

Asymptotic notation is not restricted to execution time.

### **2.2 What asymptotic analysis abstracts away**

Suppose an algorithm has the cost function:

\\[ T(n)=7n^2+30n+500 \\]

The three terms may represent:

- \\(7n^2\\): repeated processing.
- \\(30n\\): input preparation.
- \\(500\\): fixed initialization.

For sufficiently large \\(n\\), the quadratic term dominates.

\\[ T(n)\in\Theta(n^2) \\]

But the lower-order terms have not physically disappeared. They are omitted from the asymptotic classification because they do not change the eventual growth class.

### **2.3 Computational cost versus elapsed time**

Consider:

```python
def contains(values, target):

    for value in values:

        if value == target:
            return True

    return False
```

A mathematical model may count only equality comparisons.

A real processor performs substantially more work:

**Algorithm**

Compare each element with target

**Language runtime**

Iteration, indexing, type handling, equality dispatch

**Machine instructions**

Loads, branches, arithmetic and register operations

**Hardware execution**

CPU pipelines, caches, memory latency and branch prediction

Therefore:

\\[ \text{Abstract operations}\ne\text{CPU instructions} \\]

\\[ \text{CPU instructions}\ne\text{CPU cycles} \\]

\\[ \text{CPU cycles}\ne\text{elapsed time} \\]

An algorithmic proof and a performance benchmark answer different questions.

### **2.4 Defining input size correctly**

Input size must be explicitly defined.

| Problem                         | Appropriate input dimensions                |
| ------------------------------- | ------------------------------------------- |
| Array search                    | Number of elements \\(n\\)                  |
| String matching                 | Text length \\(n\\), pattern length \\(m\\) |
| Graph traversal                 | Vertices \\(V\\), edges \\(E\\)             |
| Matrix multiplication           | Matrix dimensions                           |
| Database join                   | Rows in each input relation                 |
| Integer multiplication          | Operand bit lengths                         |
| Subset sum                      | Number of values and their encoded lengths  |
| File processing                 | Records, bytes or blocks                    |
| Sorting variable-length strings | Number of strings and comparison costs      |

For example, multiplying two 32-bit integers and multiplying two million-bit integers are not equivalent computational tasks.

Treating both as a single constant-cost multiplication may be appropriate in one model but invalid in another.

### **2.5 The five principal asymptotic notations**

| Notation           | Meaning                       | Informal interpretation                             |
| ------------------ | ----------------------------- | --------------------------------------------------- |
| \\(O(g(n))\\)      | Asymptotic upper bound        | Grows no faster than \\(g\\), up to a constant      |
| \\(\Omega(g(n))\\) | Asymptotic lower bound        | Grows at least as fast as \\(g\\), up to a constant |
| \\(\Theta(g(n))\\) | Tight asymptotic bound        | Same growth order                                   |
| \\(o(g(n))\\)      | Strict asymptotic upper bound | Grows strictly slower                               |
| \\(\omega(g(n))\\) | Strict asymptotic lower bound | Grows strictly faster                               |

These notations describe mathematical relationships between functions.

They do not inherently describe best-case or worst-case behavior.

### **2.6 Big-O is not synonymous with worst case**

Consider linear search.

Its best-case cost is:

\\[ T\_{\text{best}}(n)=1 \\]

Its worst-case cost is:

\\[ T\_{\text{worst}}(n)=n \\]

Both statements are valid:

\\[ T\_{\text{best}}(n)\in O(1) \\]

\\[ T\_{\text{worst}}(n)\in O(n) \\]

Both also have tight bounds:

\\[ T\_{\text{best}}(n)\in\Theta(1) \\]

\\[ T\_{\text{worst}}(n)\in\Theta(n) \\]

Similarly, Big-Omega does not automatically mean best case.

**Case analysis chooses a cost function. Asymptotic notation describes that function.**

### **2.7 Big-O does not necessarily provide a tight bound**

For:

\\[ f(n)=3n+5 \\]

all of the following are mathematically true:

\\[ f(n)\in O(n) \\]

\\[ f(n)\in O(n^2) \\]

\\[ f(n)\in O(n^3) \\]

\\[ f(n)\in O(2^n) \\]

But the most informative standard classification is:

\\[ f(n)\in\Theta(n) \\]

This is why a technically valid upper bound can still be a poor description of algorithm behavior.

### **2.8 Functions versus sets of functions**

Formally, \\(O(g(n))\\) denotes a set of functions satisfying a mathematical condition.

Therefore:

\\[ f\in O(g) \\]

is more precise than:

\\[ f=O(g) \\]

The second notation is conventional and widely used in computer science.

It should not be interpreted as ordinary algebraic equality.

For example:

\\[ n=O(n^2) \\]

does not imply:

\\[ n^2=O(n) \\]

### **2.9 Complexity is not a property of a problem alone**

Distinguish three different objects.

| Object                   | Example                                          |
| ------------------------ | ------------------------------------------------ |
| Algorithm                | Linear search                                    |
| Algorithm implementation | C# loop over an integer array                    |
| Computational problem    | Determine whether a value exists in a collection |

A particular algorithm may require linear time, while another algorithm solving the same problem may require logarithmic or expected constant time under different representation assumptions.

For example:

| Representation       | Membership algorithm | Typical complexity                              |
| -------------------- | -------------------- | ----------------------------------------------- |
| Unsorted array       | Linear search        | \\(\Theta(n)\\) worst case                      |
| Sorted array         | Binary search        | \\(\Theta(\log n)\\) worst case                 |
| Balanced search tree | Tree traversal       | \\(O(\log n)\\) worst case                      |
| Hash table           | Hash lookup          | Expected \\(O(1)\\), under suitable assumptions |

Representation construction and maintenance costs must also be considered.

## **03 — Mathematical foundations**

### **3.1 Formal definition of Big-O**

Let \\(f\\) and \\(g\\) be eventually nonnegative functions, with \\(g\\) eventually positive.

We say:

\\[ f(n)\in O(g(n)) \\]

if and only if:

\\[ \exists c>0,\exists n_0\in\mathbb N, \quad \forall n\ge n_0: \quad 0\le f(n)\le cg(n) \\]

The constant \\(c\\) must not depend on \\(n\\).

The threshold \\(n_0\\) specifies where the bound begins to hold.

The inequality does not need to hold for every small input.

It only needs to hold beyond some finite threshold.

### **3.2 Formal proof of a Big-O bound**

Prove:

\\[ 5n^2+3n+10\in O(n^2) \\]

For \\(n\ge1\\):

\\[ n\le n^2 \\]

and:

\\[ 1\le n^2 \\]

Therefore:

\\[ 5n^2+3n+10 \le5n^2+3n^2+10n^2 \\]

\\[ =18n^2 \\]

Choose:

\\[ c=18,\qquad n_0=1 \\]

The formal condition is satisfied.

Hence:

\\[ \boxed{5n^2+3n+10\in O(n^2)} \\]

The constants are not unique.

For \\(n\ge10\\):

\\[ 3n\le0.3n^2 \\]

\\[ 10\le0.1n^2 \\]

Thus:

\\[ 5n^2+3n+10\le5.4n^2 \\]

Another valid choice is:

\\[ c=5.4,\qquad n_0=10 \\]

Increasing the threshold can permit a tighter multiplicative constant.

### **3.3 Interactive Big-O proof explorer**

For the function:

\\[ f(n)=5n^2+3n+10 \\]

we have:

\\[ \frac{f(n)}{n^2}=5+\frac3n+\frac{10}{n^2} \\]

This ratio decreases for positive \\(n\\).

Consequently, to prove the upper bound for every \\(n\ge n_0\\), it is sufficient to check the ratio at \\(n_0\\).

### **Big-O constants and threshold**

Multiplicative constant c: 6.0Threshold n₀: 5

f(n) / n²Constant c

Minimum valid constant for this threshold

# **6.0000**

Valid upper bound for every n ≥ 5

Horizontal axis uses logarithmic scaling. The proof relies on the monotonic ratio, not merely the plotted points.

### **3.4 Formal definition of Big-Omega**

We say:

\\[ f(n)\in\Omega(g(n)) \\]

if and only if:

\\[ \exists c>0,\exists n_0\in\mathbb N, \quad \forall n\ge n_0: \quad 0\le cg(n)\le f(n) \\]

For example:

\\[ f(n)=5n^2+3n+10 \\]

For \\(n\ge1\\):

\\[ f(n)\ge5n^2 \\]

Choose:

\\[ c=5,\qquad n_0=1 \\]

Therefore:

\\[ \boxed{f(n)\in\Omega(n^2)} \\]

### **3.5 Formal definition of Big-Theta**

We say:

\\[ f(n)\in\Theta(g(n)) \\]

if and only if:

\\[ \exists c_1,c_2>0,\exists n_0\in\mathbb N \\]

such that:

\\[ \forall n\ge n_0: \quad 0\le c_1g(n)\le f(n)\le c_2g(n) \\]

Equivalently:

\\[ \Theta(g)=O(g)\cap\Omega(g) \\]

For our example:

\\[ 5n^2\le5n^2+3n+10\le18n^2 \\]

for every \\(n\ge1\\).

Choose:

\\[ c_1=5,\qquad c_2=18,\qquad n_0=1 \\]

Therefore:

\\[ \boxed{5n^2+3n+10\in\Theta(n^2)} \\]

Big-Theta sandwiches the function between two constant multiples of the reference growth function.

### **3.6 Formal definition of little-o**

We say:

\\[ f(n)\in o(g(n)) \\]

if and only if:

\\[ \forall c>0,\exists n_0\in\mathbb N, \quad \forall n\ge n_0: \quad 0\le f(n)\<cg(n) \\]

Notice the important quantifier difference.

Big-O requires the existence of a suitable positive constant.

Little-o requires the inequality to eventually hold for **every** positive constant.

Example:

\\[ n\in o(n^2) \\]

Proof:

For any \\(c>0\\), choose:

\\[ n_0=\left\lfloor\frac1c\right\rfloor+1 \\]

Then:

\\[ n>\frac1c \\]

and therefore:

\\[ n\<cn^2 \\]

Hence:

\\[ \boxed{n\in o(n^2)} \\]

However:

\\[ 5n^2\notin o(n^2) \\]

because choosing \\(c=1\\) makes the required inequality impossible.

### **3.7 Formal definition of little-omega**

We say:

\\[ f(n)\in\omega(g(n)) \\]

if and only if:

\\[ \forall c>0,\exists n_0\in\mathbb N, \quad \forall n\ge n_0: \quad 0\le cg(n)\<f(n) \\]

For example:

\\[ n^2\in\omega(n) \\]

because for every positive constant \\(c\\), sufficiently large \\(n\\) satisfies:

\\[ cn\<n^2 \\]

### **3.8 Comparison using limits**

When \\(g(n)>0\\) eventually, consider:

\\[ L=\lim\_{n\to\infty}\frac{f(n)}{g(n)} \\]

| Limit                | Conclusion                                     |
| -------------------- | ---------------------------------------------- |
| \\(L=0\\)            | \\(f\in o(g)\\), hence \\(f\in O(g)\\)         |
| \\(0\<L<\infty\\)    | \\(f\in\Theta(g)\\)                            |
| \\(L=\infty\\)       | \\(f\in\omega(g)\\), hence \\(f\in\Omega(g)\\) |
| Limit does not exist | Use inequalities, limsup or liminf             |

Example:

\\[ \lim\_{n\to\infty} \frac{3n^2+5n+7}{n^2} \\]

\\[ =\lim\_{n\to\infty} \left(3+\frac5n+\frac7{n^2}\right) \\]

\\[ =3 \\]

Therefore:

\\[ 3n^2+5n+7\in\Theta(n^2) \\]

### **3.9 A limit is sufficient but not always necessary**

Consider:

\\[ f(n)=n(2+\sin n) \\]

Since:

\\[ -1\le\sin n\le1 \\]

we obtain:

\\[ n\le f(n)\le3n \\]

Therefore:

\\[ f(n)\in\Theta(n) \\]

Yet the ratio:

\\[ \frac{f(n)}n=2+\sin n \\]

does not converge.

The formal inequalities establish the tight bound without requiring a limit.

### **3.10 Asymptotic algebra**

For eventually nonnegative functions:

**Constant factors**

\\[ cf(n)\in\Theta(f(n)),\qquad c>0 \\]

**Addition**

\\[ f(n)+g(n)\in\Theta(\max(f(n),g(n))) \\]

**Multiplication**

If:

\\[ f\in\Theta(F),\qquad g\in\Theta(G) \\]

then:

\\[ fg\in\Theta(FG) \\]

**Transitivity**

If:

\\[ f\in O(g),\qquad g\in O(h) \\]

then:

\\[ f\in O(h) \\]

Proof:

\\[ f(n)\le c_1g(n) \\]

\\[ g(n)\le c_2h(n) \\]

Therefore:

\\[ f(n)\le c_1c_2h(n) \\]

beyond the larger of the two thresholds.

### **3.11 Dominant terms in polynomials**

Let:

\\[ P(n)=a_kn^k+a\_{k-1}n^{k-1}+\cdots+a_0 \\]

where \\(a_k>0\\).

Divide by the highest power:

\\[ \frac{P(n)}{n^k} = a_k+\frac{a\_{k-1}}n+\cdots+\frac{a_0}{n^k} \\]

Taking the limit:

\\[ \lim\_{n\to\infty}\frac{P(n)}{n^k}=a_k \\]

Therefore:

\\[ \boxed{P(n)\in\Theta(n^k)} \\]

This is the mathematical justification for retaining the highest-degree term.

### **3.12 Growth hierarchy**

For fixed positive constants \\(a,b\\), with \\(b>1\\), familiar growth functions can be ordered as:

\\[ 1 \prec \log\log n \prec \log n \prec \sqrt n \prec n \prec n\log n \prec n^2 \prec n^3 \prec 2^n \prec n! \prec n^n \\]

Here, \\(\prec\\) denotes strict asymptotic growth ordering.

For example:

\\[ n^2\in o(n^3) \\]

and:

\\[ n^3\in o(2^n) \\]

### **Interactive growth-rate comparison**

Input size n: 20

Constant

1

Logarithmic

4.32

Linear

20

Linearithmic

86.44

Quadratic

400

Cubic

8,000

Quasipolynomial

419,718.48

Exponential

1,048,576

Factorial

2.433e+18

Logarithmic bars represent abstract work functions, not measured runtime. Quasipolynomial example: n raised to log₂ n.

### **3.13 Logarithm bases**

From Lesson 010:

\\[ \log_a n=\frac{\log_b n}{\log_b a} \\]

For fixed bases \\(a,b>1\\), the denominator is constant.

Therefore:

\\[ \log_a n\in\Theta(\log_b n) \\]

However, exponential bases cannot generally be discarded.

For example:

\\[ \frac{2^n}{3^n} = \left(\frac23\right)^n \rightarrow0 \\]

Therefore:

\\[ 2^n\in o(3^n) \\]

Changing an exponential base changes its asymptotic growth order.

### **3.14 Best-case, worst-case and average-case definitions**

Let \\(I_n\\) denote the set of valid inputs of size \\(n\\).

Let \\(C(x)\\) denote the cost of executing an algorithm on input \\(x\\).

Assuming the extrema exist:

\\[ T\_{\text{best}}(n)=\min\_{x\in I_n}C(x) \\]

\\[ T\_{\text{worst}}(n)=\max\_{x\in I_n}C(x) \\]

For a specified probability distribution \\(P_n\\):

\\[ T\_{\text{avg}}(n) = \sum\_{x\in I_n}P_n(x)C(x) \\]

Average-case analysis is meaningless without a distribution or equivalent probabilistic assumptions.

### **3.15 Expected linear-search cost**

Assume:

- The array contains \\(n\ge1\\) elements.
- A successful target occurs exactly once.
- Its position is uniformly distributed.
- The probability of successful search is \\(p\\).

For successful search:

\\[ E[C\mid\text{success}] = \frac1n\sum\_{i=1}^{n}i \\]

Using the arithmetic sum:

\\[ =\frac1n\frac{n(n+1)}2 \\]

\\[ =\frac{n+1}2 \\]

For unsuccessful search:

\\[ E[C\mid\text{failure}]=n \\]

By the law of total expectation:

\\[ E[C] = p\frac{n+1}2+(1-p)n \\]

Simplify:

\\[ \boxed{E[C]=n\left(1-\frac p2\right)+\frac p2} \\]

### **Expected linear-search comparisons**

Array size: 1,000Probability of successful search: 80%

Best case

**1**

Expected case

**600.4**

Worst case

**1,000**

Successful target positions are assumed uniformly distributed. Different workload distributions can produce different expectations.

Under these assumptions, expected complexity remains:

\\[ \Theta(n) \\]

A workload where the target is almost always the first element could instead produce constant expected comparison cost.

### **3.16 Average-case versus randomized complexity**

For a deterministic algorithm, average-case complexity averages over input distributions.

For a randomized algorithm, expected complexity may average over the algorithm's random choices for a fixed input.

These are distinct.

A worst-case expected bound for a randomized algorithm can be expressed as:

\\[ \max\_{x\in I_n}E_R[C(x,R)] \\]

where \\(R\\) represents random choices.

This differs from:

\\[ E_X[C(X)] \\]

where \\(X\\) is a random input.

Amortized complexity is different again: it bounds the total cost of a sequence of operations and does not inherently require probability.

### **3.17 Multivariable asymptotic analysis**

Consider:

```python
for customer in customers:
    for transaction in transactions:
        compare(customer, transaction)
```

Let:

\\[ n=|\text{customers}| \\]

\\[ m=|\text{transactions}| \\]

The exact number of comparisons is:

\\[ nm \\]

Thus:

\\[ T(n,m)\in\Theta(nm) \\]

A suitable two-variable definition requires constants independent of both dimensions.

For example, beyond appropriate thresholds:

\\[ c_1nm\le T(n,m)\le c_2nm \\]

Replacing \\(nm\\) with \\(n^2\\) is justified only if a suitable relationship between \\(n\\) and \\(m\\) has been established.

### **3.18 Comparison-based lower bounds**

A lower bound for a computational problem describes work that every algorithm in a specified model must perform, under the stated conditions.

It is stronger than a lower bound for one particular implementation.

#### **Unsorted membership search**

Suppose an algorithm examines fewer than \\(n\\) elements of an unsorted array.

An adversary can construct two inputs:

- Input A: target absent.
- Input B: target present at an unexamined position.

The algorithm observes identical examined elements.

It therefore cannot distinguish the two inputs.

Any deterministic algorithm that must always answer correctly in this model must examine all \\(n\\) elements in some case.

Hence:

\\[ \boxed{T\_{\text{worst}}(n)\in\Omega(n)} \\]

Linear search also achieves \\(O(n)\\).

Therefore, it is asymptotically optimal for this problem in the stated model.

#### **Comparison-based sorting**

Assume \\(n\\) distinct elements.

There are:

\\[ n! \\]

possible relative input orderings.

A deterministic comparison sort can be represented as a binary decision tree.

Each comparison produces one of two outcomes.

Comparison decision tree for three distinct elements. Each leaf identifies a sorted ordering.

A binary tree of height \\(h\\) has at most:

\\[ 2^h \\]

leaves.

Correct sorting requires at least \\(n!\\) distinguishable leaves.

Therefore:

\\[ 2^h\ge n! \\]

Taking logarithms:

\\[ h\ge\log_2(n!) \\]

Using Stirling's approximation:

\\[ \ln(n!)= n\ln n-n+\frac12\ln(2\pi n)+O(1/n) \\]

Hence:

\\[ \log_2(n!)\in\Theta(n\log n) \\]

Therefore:

\\[ \boxed{T\_{\text{worst}}(n)\in\Omega(n\log n)} \\]

for deterministic comparison sorting.

This lower bound does not prohibit counting sort or radix sort from achieving better bounds under suitable key-domain and representation assumptions. Those algorithms exploit operations beyond arbitrary pairwise comparisons.

### **3.19 Numeric magnitude versus encoded input length**

Suppose the input is a positive integer \\(N\\).

Its binary representation requires:

\\[ L=\lfloor\log_2N\rfloor+1 \\]

bits.

Consider:

```python
for i in range(N):
    work()
```

The operation count is:

\\[ \Theta(N) \\]

But:

\\[ 2^{L-1}\le N<2^L \\]

Therefore, expressed in encoded input length:

\\[ \boxed{T(L)\in\Theta(2^L)} \\]

| Numeric magnitude | Binary length | Loop iterations |
| ----------------- | ------------- | --------------- |
| 255               | 8 bits        | 255             |
| 65,535            | 16 bits       | 65,535          |
| 4,294,967,295     | 32 bits       | 4,294,967,295   |
| \\(2^{64}-1\\)    | 64 bits       | \\(2^{64}-1\\)  |

An algorithm that appears linear in numeric magnitude can be exponential in the number of input bits.

This distinction is central to computational complexity theory.

### **3.20 Polynomial complexity**

An algorithm has polynomial worst-case time in encoded input length \\(L\\) if:

\\[ T(L)\in O(L^k) \\]

for some fixed constant \\(k\\).

Examples include:

\\[ O(L),\quad O(L^2),\quad O(L^3) \\]

and:

\\[ O(L\log L) \\]

because:

\\[ L\log L\in O(L^2) \\]

Polynomial time is a theoretical notion of tractability.

It does not guarantee practical efficiency.

An \\(O(L^{100})\\) algorithm is polynomial but generally impractical.

### **3.21 Quasipolynomial complexity**

Quasipolynomial time has the general form:

\\[ 2^{(\log L)^{O(1)}} \\]

A common example is:

\\[ L^{\log_2L} \\]

Using logarithm identities:

\\[ L^{\log_2L} = 2^{(\log_2L)^2} \\]

This grows faster than every fixed-degree polynomial but slower than \\(2^{L^\epsilon}\\) for every fixed \\(\epsilon>0\\).

### **3.22 Exponential and factorial complexity**

An exponential algorithm may require:

\\[ O(c^L),\qquad c>1 \\]

or more generally exponential time in a polynomial of \\(L\\).

Examples:

\\[ 2^n,\quad3^n,\quad4^n \\]

Common algorithmic sources include exhaustive subset enumeration and branching search.

Factorial complexity arises when enumerating permutations:

\\[ n! \\]

By Stirling's approximation:

\\[ n!\sim\sqrt{2\pi n}\left(\frac ne\right)^n \\]

Consequently:

\\[ n!\in 2^{\Theta(n\log n)} \\]

Factorial growth eventually exceeds \\(c^n\\) for every fixed \\(c>1\\).

### **3.23 Pseudopolynomial complexity**

Consider the subset-sum decision problem.

Given nonnegative integers:

\\[ a_1,a_2,\ldots,a_n \\]

and target \\(W\\), determine whether a subset sums exactly to \\(W\\).

A standard dynamic-programming algorithm uses:

\\[ O(nW) \\]

time and:

\\[ O(W) \\]

Boolean storage.

However, \\(W\\) requires only:

\\[ \Theta(\log(W+1)) \\]

bits to encode, with a minimum of one bit.

If:

\\[ W=2^b-1 \\]

then:

\\[ O(nW)=O(n2^b) \\]

Therefore, this algorithm is polynomial in the numeric target but not necessarily polynomial in encoded input length.

It is called **pseudopolynomial**.

| Target \\(W\\) | Target bit length | DP state slots |
| -------------- | ----------------- | -------------- |
| 100            | 7                 | 101            |
| 10,000         | 14                | 10,001         |
| 1,000,000      | 20                | 1,000,001      |
| 1,000,000,000  | 30                | 1,000,000,001  |

In financial applications, changing from dollars to integer cents can increase the target dimension by a factor of 100 without significantly increasing its encoded length.

That can substantially increase pseudopolynomial resource consumption.

### **3.24 Complexity theory: decision problems**

A decision problem produces a Boolean answer.

Examples:

| Problem            | Decision question                              |
| ------------------ | ---------------------------------------------- |
| Membership         | Does the collection contain the target?        |
| Graph reachability | Does a path exist between two vertices?        |
| Subset sum         | Does a subset sum exactly to \\(W\\)?          |
| Satisfiability     | Does a Boolean assignment satisfy the formula? |
| Hamiltonian cycle  | Does a cycle visit every vertex exactly once?  |

Complexity classes such as P and NP are formally defined for decision problems, often represented as languages over finite alphabets.

Optimization and search problems have related decision formulations, but they are not themselves decision languages.

### **3.25 Class P**

P is the class of decision problems solvable by a deterministic computational machine in polynomial time in the encoded input length.

Formally:

\\[ \mathrm P = \bigcup\_{k\ge1}\mathrm{DTIME}(L^k) \\]

Examples include:

- Graph reachability.
- Primality testing.
- Membership in an explicitly represented array.
- Whether two specified values in an array sum to a target.

### **3.26 Class NP**

NP stands for nondeterministic polynomial time.

A useful equivalent definition is based on certificates.

A decision language \\(A\\) belongs to NP if there exists a deterministic polynomial-time verifier \\(V\\) and a polynomial \\(p\\) such that:

\\[ x\in A \iff \exists w,\quad |w|\le p(|x|) \\]

and:

\\[ V(x,w)=1 \\]

Here:

- \\(x\\) is the encoded problem instance.
- \\(w\\) is a certificate or witness.
- \\(V\\) verifies the witness in polynomial time.

The witness must have polynomially bounded length.

NP does not mean non-polynomial.

### **3.27 Why P is contained in NP**

Suppose a decision problem belongs to P.

A polynomial-time verifier can ignore the witness and solve the problem directly.

Therefore:

\\[ \boxed{\mathrm P\subseteq\mathrm{NP}} \\]

Whether:

\\[ \mathrm P=\mathrm{NP} \\]

remains an unresolved fundamental problem in computer science.

### **3.28 NP-hard and NP-complete**

A problem is NP-hard under a specified reduction notion if every problem in NP can be reduced to it.

Using polynomial-time many-one reductions for decision languages:

\\[ \forall A\in\mathrm{NP},\quad A\le_p H \\]

A problem is NP-complete if:

\\[ H\in\mathrm{NP} \\]

and \\(H\\) is NP-hard.

Therefore:

\\[ \boxed{\mathrm{NP\text{-}complete} = \mathrm{NP}\cap\mathrm{NP\text{-}hard}} \\]

Important distinctions:

| Classification | Meaning                                                          |
| -------------- | ---------------------------------------------------------------- |
| P              | Polynomial-time solvable decision problems                       |
| NP             | Polynomial-time verifiable yes-certificates                      |
| NP-hard        | At least as hard as every NP problem under the chosen reductions |
| NP-complete    | Both NP-hard and in NP                                           |
| co-NP          | Complements of languages in NP                                   |

NP-hard problems need not belong to NP. Under broader definitions of reductions and problem types, they need not even be decision problems.

### **3.29 Polynomial-time reductions**

Suppose:

\\[ A\le_p B \\]

This means there exists a polynomial-time computable transformation \\(f\\) such that:

\\[ x\in A\iff f(x)\in B \\]

Instance x of A

Transformation f

Answer for A

Solver for B

If \\(B\\) has a polynomial-time solver, then \\(A\\) also has one.

This is the foundation of NP-hardness proofs.

Formal reduction construction will be developed later in Lesson 170, as specified by the roadmap.

### **3.30 Subset sum as a computational complexity example**

The general subset-sum decision problem with binary-encoded nonnegative integers is NP-complete.

However:

- Some instances are easy.
- Special cases can have efficient algorithms.
- Small targets can make pseudopolynomial dynamic programming practical.
- NP-completeness does not prove that every instance requires exponential time.
- An exponential implementation does not establish an exponential lower bound for the problem.

The distinction between algorithm complexity and problem complexity is essential.

## **04 — Internal architecture and memory layout**

Asymptotic analysis does not require a particular physical memory representation. Nevertheless, representation affects the cost model and practical performance.

We will study four standalone algorithms:

| Algorithm                | Purpose                             | Principal cost                             |
| ------------------------ | ----------------------------------- | ------------------------------------------ |
| Linear scan              | Find a target element               | Element comparisons                        |
| Quadratic scan           | Find two elements with a target sum | Pair evaluations                           |
| Exhaustive subset solver | Find a subset with a target sum     | Candidate subsets and element examinations |
| Certificate verifier     | Validate a proposed subset          | Certificate inspection and arithmetic      |

### **4.1 Linear scan architecture**

Consider the input:

\\[ A=[12,7,19,4,25,8] \\]

Target:

\\[ t=4 \\]

The logical algorithm state contains:

```plaintext
Input reference
Target value
Current index
Comparison counter
Result index
```

The algorithm does not need to copy the input.

Under a fixed-width word model, it uses constant auxiliary storage.

### **4.2 C# array representation**

A conceptual `int[]` representation in .NET is:

Each C# `int` has a 32-bit value representation.

Sequential traversal can benefit from spatial locality because consecutive values are stored together.

A typical 64-byte cache line can hold 16 four-byte integers, ignoring alignment and metadata effects.

Actual object headers, alignment, generated instructions and cache behavior depend on the runtime and hardware.

### **4.3 Python list representation**

A CPython list generally stores references to Python objects rather than embedding arbitrary Python integers directly into its element array.

This introduces potential reference indirection and object-level arithmetic overhead.

However, both the C# array scan and Python list scan remain:

\\[ \Theta(n) \\]

in the ordinary fixed-size element-comparison model.

Identical asymptotic complexity does not imply identical memory consumption or execution time.

### **4.4 Quadratic pair-search architecture**

Suppose we want two distinct array positions satisfying:

\\[ A[i]+A[j]=t \\]

with:

\\[ 0\le i\<j\<n \\]

For \\(n=6\\), the search space is triangular.

Only cells above the diagonal are evaluated.

This avoids:

- Comparing an element with itself.
- Processing both \\((i,j)\\) and \\((j,i)\\).
- Allocating an actual two-dimensional matrix.

The matrix is a visualization of the logical search space, not the physical storage representation.

### **4.5 Exponential subset-search architecture**

Given:

\\[ A=[3,5,7] \\]

each element has two possible states:

\\[ b_i\in\\{0,1\\} \\]

where one means selected and zero means excluded.

A subset can therefore be represented by a binary mask.

Conceptual include/exclude tree. The eight leaves represent all subsets; the numbers below them are subset sums.

For \\(n\\) elements:

\\[ \text{Number of leaves}=2^n \\]

A complete binary recursion tree has:

\\[ 1+2+4+\cdots+2^n \\]

nodes.

Therefore:

\\[ \boxed{\text{Total nodes}=2^{n+1}-1} \\]

Our implementation will enumerate masks iteratively rather than allocate this entire tree.

### **4.6 Solver versus verifier architecture**

**Problem instance**

Amounts: [3, 5, 7]

Target: 12

**Exhaustive solver**

Enumerates candidate subsets

000, 001, 010, …

Worst case: exponentially many candidates

**Certificate verifier**

Receives one proposed subset

Selected: 5, 7

Checks the sum in polynomial time

Verified result: 5 + 7 = 12

The solver must discover a valid witness.

The verifier only determines whether a supplied witness is valid.

That distinction is fundamental to NP.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Instrumented linear search**

The contract is:

```plaintext
Input:
    A finite sequence of integers
    A target integer

Output:
    First matching index, or -1
    Number of equality comparisons

Restrictions:
    Input is not modified
    Duplicate values are allowed
    Empty input is allowed
```

Pseudocode:

```plaintext
LINEAR-SEARCH(A, target)

    comparisons ← 0

    FOR i ← 0 TO length(A) - 1

        comparisons ← comparisons + 1

        IF A[i] = target
            RETURN (i, comparisons)

    RETURN (-1, comparisons)
```

Execution flow:

Initialize index and counterMore elements?Return not foundIncrement comparisoncounterElement equals target?Return first matching indexAdvance indexNoYesYesNo

The comparison counter measures one selected primitive operation. It does not count every assignment, branch or memory access.

### **5.2 Instrumented quadratic pair search**

The contract is:

```plaintext
Input:
    A finite sequence of integers
    A target sum

Output:
    Lexicographically first pair (i, j)
    Or no pair
    Number of candidate pairs evaluated

Restrictions:
    i < j
    Each position can be used only once
    Duplicate values at distinct positions are allowed
```

Pseudocode:

```plaintext
PAIR-SEARCH(A, target)

    comparisons ← 0

    FOR i ← 0 TO length(A) - 1

        FOR j ← i + 1 TO length(A) - 1

            comparisons ← comparisons + 1

            IF A[i] + A[j] = target
                RETURN ((i, j), comparisons)

    RETURN (NONE, comparisons)
```

The worst-case operation count is:

\\[ \sum\_{i=0}^{n-1}(n-i-1) \\]

\\[ =(n-1)+(n-2)+\cdots+1+0 \\]

Therefore:

\\[ \boxed{C(n)=\frac{n(n-1)}2} \\]

### **5.3 Exhaustive subset solver**

A binary mask represents whether each element is included.

For a sequence of length \\(n\\), enumerate:

\\[ 0,1,\ldots,2^n-1 \\]

For each mask:

\\[ S(mask)= \sum\_{i=0}^{n-1} A[i]\cdot bit(mask,i) \\]

If:

\\[ S(mask)=W \\]

the mask is a valid witness.

Pseudocode:

```plaintext
SUBSET-SEARCH(A, target)

    candidates ← 0

    FOR mask ← 0 TO 2^length(A) - 1

        candidates ← candidates + 1
        total ← 0

        FOR i ← 0 TO length(A) - 1

            IF bit(mask, i) = 1
                total ← total + A[i]

        IF total = target
            RETURN (mask, candidates)

    RETURN (NONE, candidates)
```

The mask implementation performs a fresh scan of the input for every candidate.

Its worst-case arithmetic-operation complexity is:

\\[ \Theta(n2^n) \\]

The number of candidates alone is:

\\[ \Theta(2^n) \\]

These are different cost functions.

### **5.4 Independent certificate verifier**

The certificate verifier must not trust a solver's claim that a witness is valid.

Its responsibilities include checking:

- The mask is nonnegative.
- No bits outside the input domain are selected.
- The selected values sum exactly to the target.

```plaintext
VERIFY(A, target, mask)

    IF mask < 0
        RETURN FALSE

    IF mask ≥ 2^length(A)
        RETURN FALSE

    total ← 0

    FOR i ← 0 TO length(A) - 1

        IF bit(mask, i) = 1
            total ← total + A[i]

    RETURN total = target
```

The verifier does not enumerate alternative subsets.

It evaluates one candidate.

### **5.5 Pseudopolynomial subset-sum algorithm**

For nonnegative integers, define:

\\[ R_i(s) \\]

as whether sum \\(s\\) can be formed using the first \\(i\\) elements.

Base cases:

\\[ R_0(0)=true \\]

\\[ R_0(s)=false,\qquad s>0 \\]

Recurrence:

\\[ R_i(s)=R\_{i-1}(s) \lor R\_{i-1}(s-a_i) \\]

where the second term is considered only when:

\\[ s\ge a_i \\]

We can compress the state into a one-dimensional Boolean array.

```plaintext
SUBSET-SUM-DP(A, target)

    reachable[0 ... target] ← FALSE
    reachable[0] ← TRUE

    FOR EACH value IN A

        FOR s ← target DOWN TO value

            reachable[s] ←
                reachable[s] OR reachable[s-value]

    RETURN reachable[target]
```

The descending traversal is essential.

Ascending traversal can reuse the same element multiple times, changing the problem from 0/1 subset sum into an unbounded selection problem.

## **06 — Step-by-step worked examples**

### **6.1 Linear-search execution trace**

Input:

\\[ A=[12,7,19,4,25,8] \\]

### **Linear-search execution visualizer**

Search target4 — middle position

Comparisons

# **0**

Result

## **Searching**

&#x20;ResetPreviousNext comparison&#x20;

For target four:

| Step | Index | Value | Match | Comparisons |
| ---- | ----- | ----- | ----- | ----------- |
| 1    | 0     | 12    | No    | 1           |
| 2    | 1     | 7     | No    | 2           |
| 3    | 2     | 19    | No    | 3           |
| 4    | 3     | 4     | Yes   | 4           |

Return:

\\[ (index,comparisons)=(3,4) \\]

### **6.2 Quadratic pair-search trace**

Input:

\\[ A=[3,8,4,7] \\]

Target:

\\[ t=11 \\]

The first evaluated pair is:

\\[ A[0]+A[1]=3+8=11 \\]

Therefore, the best-case comparison count is one.

Now change the target to 15.

| Step | Pair  | Values | Sum | Match |
| ---- | ----- | ------ | --- | ----- |
| 1    | (0,1) | 3,8    | 11  | No    |
| 2    | (0,2) | 3,4    | 7   | No    |
| 3    | (0,3) | 3,7    | 10  | No    |
| 4    | (1,2) | 8,4    | 12  | No    |
| 5    | (1,3) | 8,7    | 15  | Yes   |

The algorithm returns:

\\[ ((1,3),5) \\]

If the target is 100, all six pairs must be evaluated.

### **6.3 Interactive quadratic search**

### **Pair-search execution visualizer**

Target sum15 — late match

(0, 1)

3 + 8 = 11

(0, 2)

3 + 4 = 7

(0, 3)

3 + 7 = 10

(1, 2)

8 + 4 = 12

(1, 3)

8 + 7 = 15

(2, 3)

4 + 7 = 11

Candidate pairs evaluated: 0 / 6

ResetEvaluate next pair

### **6.4 Exhaustive subset-search trace**

Input:

\\[ A=[3,5,7] \\]

Target:

\\[ W=12 \\]

In the implementation, bit zero corresponds to array index zero.

| Mask | Binary | Selected values | Sum |
| ---- | ------ | --------------- | --- |
| 0    | 000    | Empty subset    | 0   |
| 1    | 001    | 3               | 3   |
| 2    | 010    | 5               | 5   |
| 3    | 011    | 3,5             | 8   |
| 4    | 100    | 7               | 7   |
| 5    | 101    | 3,7             | 10  |
| 6    | 110    | 5,7             | 12  |
| 7    | 111    | 3,5,7           | 15  |

The solver terminates at mask six.

The number of candidates evaluated is:

\\[ 7 \\]

Each candidate scans three positions.

Therefore:

\\[ \text{Element-position examinations}=7\times3=21 \\]

The verifier receives mask six and needs to inspect only three positions.

### **6.5 Dynamic-programming trace**

For the same input:

\\[ A=[3,5,7],\qquad W=12 \\]

the reachable sums evolve as follows.

**Initial state**

**After processing 3**

**After processing 5**

**After processing 7**

Each cell represents whether its corresponding sum is reachable. The target cell becomes reachable after processing seven.

The algorithm returns true because:

\\[ R_3(12)=true \\]

### **6.6 Edge conditions**

| Input                                    | Expected behavior           |
| ---------------------------------------- | --------------------------- |
| Empty linear-search input                | Not found, zero comparisons |
| Empty pair-search input                  | No pair, zero comparisons   |
| One-element pair-search input            | No pair                     |
| Duplicate values [5,5], target 10        | Valid pair (0,1)            |
| Empty subset input, target 0             | Valid empty subset          |
| Empty subset input, target 1             | No valid subset             |
| Negative certificate mask                | Rejected                    |
| Certificate selects nonexistent position | Rejected                    |
| Negative DP target                       | Rejected by contract        |
| Negative DP element                      | Rejected by contract        |

### **6.7 Counterexample: incorrect DP traversal**

Suppose:

\\[ A=[3],\qquad W=6 \\]

Initially:

\\[ R(0)=true \\]

If we update in ascending order:

1. At sum three, `reachable[3]` becomes true.
2. At sum six, the algorithm reads the newly updated `reachable[3]`.
3. It incorrectly concludes that sum six is reachable.

But only one element with value three exists.

Descending traversal prevents this same-iteration reuse.

## **07 — Correctness proofs and invariants**

### **7.1 Linear-search correctness**

Precondition:

\\[ A\text{ is a finite integer sequence} \\]

Postcondition:

If the algorithm returns \\(r\ge0\\), then:

\\[ A[r]=t \\]

and:

\\[ \forall k\<r,\quad A[k]\ne t \\]

If it returns \\(-1\\), then:

\\[ \forall k\in[0,n),\quad A[k]\ne t \\]

The loop invariant at the beginning of iteration \\(i\\) is:

\\[ \forall k\<i,\quad A[k]\ne t \\]

and:

\\[ comparisons=i \\]

**Initialization:** Before iteration zero, the examined prefix is empty. Both conditions hold.

**Maintenance:** If the current element is not the target, the examined prefix expands by one and the counter increases by one.

**Successful termination:** If \\(A[i]=t\\), the invariant guarantees that no earlier position matches. Therefore, \\(i\\) is the first matching index.

**Unsuccessful termination:** When \\(i=n\\), every element has been examined without finding a match.

The ranking function:

\\[ V(i)=n-i \\]

strictly decreases during every continuing iteration.

Therefore, the algorithm terminates and is totally correct.

### **7.2 Quadratic pair-search correctness**

Define the candidate domain:

\\[ D=\\{(i,j)\mid0\le i\<j\<n\\} \\]

Define lexicographic ordering:

\\[ (i_1,j_1)\prec(i_2,j_2) \\]

when:

\\[ i_1\<i_2 \\]

or:

\\[ i_1=i_2\land j_1\<j_2 \\]

The nested loops enumerate every member of \\(D\\) exactly once in lexicographic order.

The invariant before evaluating candidate \\((i,j)\\) is:

> Every preceding candidate pair has been evaluated and failed to satisfy the target-sum condition.

If the current candidate succeeds, it is the lexicographically first valid pair.

If the search terminates without a match, all candidates in \\(D\\) have failed.

Since \\(D\\) is finite, the algorithm terminates.

### **7.3 Exact pair-counter proof**

For each outer index \\(i\\), the number of valid inner indices is:

\\[ n-i-1 \\]

Therefore, if no early return occurs:

\\[ C(n)=\sum\_{i=0}^{n-1}(n-i-1) \\]

Substitute:

\\[ k=n-i-1 \\]

Then:

\\[ C(n)=\sum\_{k=0}^{n-1}k \\]

Using the arithmetic sum derived in Lesson 010:

\\[ \boxed{C(n)=\frac{n(n-1)}2} \\]

For \\(n\ge2\\):

\\[ \frac{n^2}{4} \le \frac{n(n-1)}2 \le \frac{n^2}{2} \\]

Choose:

\\[ c_1=\frac14,\qquad c_2=\frac12,\qquad n_0=2 \\]

This formally proves:

\\[ C(n)\in\Theta(n^2) \\]

### **7.4 Exhaustive subset solver correctness**

Every subset \\(S\\) of the index set:

\\[ \\{0,1,\ldots,n-1\\} \\]

corresponds to a unique binary mask:

\\[ m(S)=\sum\_{i\in S}2^i \\]

Conversely, every integer mask satisfying:

\\[ 0\le m<2^n \\]

corresponds to exactly one subset.

This establishes a bijection between subsets and masks.

The loop invariant before evaluating mask \\(m\\) is:

\\[ \forall k\<m,\quad S(k)\ne W \\]

where \\(S(k)\\) denotes the sum represented by mask \\(k\\).

If the algorithm returns mask \\(m\\), it satisfies:

\\[ S(m)=W \\]

If all \\(2^n\\) masks fail, no valid subset exists.

Termination follows from the finite mask domain.

### **7.5 Certificate verification proof**

A valid mask must satisfy:

\\[ 0\le m<2^n \\]

The verifier computes:

\\[ V(m)=\sum\_{i=0}^{n-1}b_iA[i] \\]

where:

\\[ b_i\in\\{0,1\\} \\]

The verifier accepts if and only if:

\\[ V(m)=W \\]

**Soundness:** If the verifier accepts, the selected positions form a valid subset whose sum equals the target.

**Completeness:** If a valid subset exists, its unique binary mask is accepted by the verifier.

Therefore:

\\[ \text{Instance is YES} \iff \exists m:\operatorname{Verify}(A,W,m)=true \\]

### **7.6 Polynomial-time verification in encoded bit length**

Suppose:

- There are \\(n\\) input integers.
- Each integer has at most \\(B\\) magnitude bits.
- The certificate contains \\(n\\) selection bits.

The sum of at most \\(n\\) nonnegative integers is bounded by:

\\[ n(2^B-1) \\]

The accumulator therefore requires at most approximately:

\\[ B+\lceil\log_2n\rceil \\]

magnitude bits.

Using ordinary binary addition, verification can be implemented with:

\\[ O(n(B+\log n)) \\]

bit operations, plus input parsing and target comparison.

The certificate length is:

\\[ n \\]

Both the certificate length and verification work are polynomial in the encoded input length.

This establishes membership of subset sum in NP.

It does not establish NP-hardness. That requires a separate reduction proof.

### **7.7 Dynamic-programming correctness**

The invariant after processing the first \\(i\\) values is:

\\[ reachable[s]=true \\]

if and only if some subset of those \\(i\\) values sums to \\(s\\).

**Initialization:** With zero processed values, only sum zero is reachable.

**Maintenance:** A subset using the first \\(i\\) values either excludes the new value or includes it.

If it excludes the new value:

\\[ R_i(s)=R\_{i-1}(s) \\]

If it includes the new value:

\\[ R_i(s)=R\_{i-1}(s-a_i) \\]

Combining the two possibilities gives:

\\[ R_i(s)=R\_{i-1}(s)\lor R\_{i-1}(s-a_i) \\]

Descending traversal ensures that for positive \\(a_i\\), the lower-index source state has not yet been modified in the current iteration.

For zero-valued elements, the update is idempotent and preserves reachability.

**Termination:** After all \\(n\\) values are processed:

\\[ reachable[W]=R_n(W) \\]

which is precisely the required answer.

### **7.8 Proof versus empirical validation**

| Evidence                         | What it establishes                                   |
| -------------------------------- | ----------------------------------------------------- |
| Formal correctness proof         | Correctness for all inputs satisfying the assumptions |
| Complexity proof                 | Mathematical growth bound under the cost model        |
| Exhaustive finite-domain testing | Correctness on every tested finite-domain instance    |
| Randomized testing               | Evidence against certain implementation defects       |
| Benchmark                        | Observed performance in a specific environment        |
| Growth-curve fitting             | Empirical behavior over measured input sizes          |

No finite benchmark proves an asymptotic bound for arbitrary input sizes.

## **08 — Time and space complexity**

### **8.1 Complete complexity comparison**

Assume fixed-width element operations unless otherwise specified.

| Algorithm              | Best-case work                      | Worst-case work    | Auxiliary storage               |
| ---------------------- | ----------------------------------- | ------------------ | ------------------------------- |
| Linear search          | \\(\Theta(1)\\)                     | \\(\Theta(n)\\)    | \\(O(1)\\) words                |
| Pair search            | \\(\Theta(1)\\)                     | \\(\Theta(n^2)\\)  | \\(O(1)\\) words                |
| Exhaustive mask solver | \\(\Theta(n)\\)                     | \\(\Theta(n2^n)\\) | Mask and accumulator            |
| Certificate verifier   | \\(\Theta(n)\\) for valid mask scan | \\(\Theta(n)\\)    | Accumulator and traversal state |
| Subset-sum DP          | Depends on values and target        | \\(O(n(W+1))\\)    | \\(\Theta(W+1)\\) Boolean slots |

Best-case scan bounds assume a nonempty candidate domain.

For the mask solver, the table counts the full scan of every candidate, including the empty subset.

### **8.2 Exact worst-case counts**

For the instrumented algorithms:

\\[ C\_{\text{linear}}(n)=n \\]

\\[ C\_{\text{pair}}(n)=\frac{n(n-1)}2 \\]

\\[ C\_{\text{subsets}}(n)=2^n \\]

\\[ C\_{\text{mask positions}}(n)=n2^n \\]

For \\(n=20\\):

| Operation                       | Exact count |
| ------------------------------- | ----------- |
| Linear comparisons              | 20          |
| Pair evaluations                | 190         |
| Subset candidates               | 1,048,576   |
| Mask-position examinations      | 20,971,520  |
| Single certificate examinations | 20          |

Linear search

**20**

Pair search

**190**

Subset candidates

**1,048,576**

Subset element examinations

**20,971,520**

Certificate verification

**20**

Exact abstract operation counts at n = 20. Logarithmic scale. The operation types differ between algorithms.

### **8.3 Exact DP update count**

For nonnegative input values \\(a_i\\) and target \\(W\\), the number of DP cell updates is:

\\[ U(A,W)= \sum\_{i=1}^{n} \max(0,W-a_i+1) \\]

If all values are zero:

\\[ U(A,W)=n(W+1) \\]

Therefore, the worst-case update count is:

\\[ \Theta(n(W+1)) \\]

The array initialization additionally requires:

\\[ \Theta(W+1) \\]

work.

For positive \\(n\\) and \\(W\\), this is conventionally summarized as:

\\[ O(nW) \\]

### **8.4 Arithmetic-operation complexity versus bit complexity**

The mask solver uses integers as masks.

A mask for \\(n\\) positions may require:

\\[ n \\]

bits.

Therefore, a constant number of mask objects does not imply constant bit-space consumption.

Similarly, operations such as:

```python
mask >> i
```

are not universally constant-time for arbitrary-precision integers.

The mathematical candidate count remains:

\\[ 2^n \\]

But physical bit-processing costs can add polynomial factors.

### **8.5 Output-sensitive complexity**

Suppose the requirement changes from finding one matching pair to returning all matching pairs.

Let \\(k\\) denote the number of output pairs.

Any algorithm that explicitly returns every pair must perform at least:

\\[ \Omega(k) \\]

output work.

For input containing \\(n\\) zeros and target zero:

\\[ k=\binom n2 \\]

Therefore:

\\[ k\in\Theta(n^2) \\]

Even an efficient indexed implementation cannot explicitly materialize all these results in subquadratic time.

However, if the requirement is only to count the pairs, a mathematical formula may avoid enumerating them.

### **8.6 Preprocessing and repeated-query complexity**

Suppose we have \\(n\\) unsorted records and \\(q\\) membership queries.

Repeated linear search costs:

\\[ T(n,q)\in O(nq) \\]

Alternatively, sort the records once:

\\[ O(n\log n) \\]

Then use binary search for each query:

\\[ O(q\log n) \\]

Total:

\\[ O(n\log n+q\log n) \\]

For many queries, preprocessing can significantly reduce total work.

For a single query, sorting may be unnecessary.

### **8.7 Complexity class versus algorithm selection**

Subset sum provides a useful example.

| Approach                     | Time model                             | Suitable situation                       |
| ---------------------------- | -------------------------------------- | ---------------------------------------- |
| Full mask enumeration        | \\(O(n2^n)\\)                          | Very small number of elements            |
| Recursive running-sum search | \\(O(2^n)\\) arithmetic steps          | Small search space, possible pruning     |
| Meet-in-the-middle           | Roughly \\(O(n2^{n/2})\\) with sorting | Moderate \\(n\\), large numeric values   |
| Boolean DP                   | \\(O(nW)\\)                            | Moderate nonnegative target              |
| Bitset DP                    | Word-parallel state updates            | Suitable bounded target                  |
| Certificate verification     | Polynomial                             | A proposed solution is already available |

These algorithms solve related versions of the same problem but exploit different input characteristics.

There is no single best algorithm independent of the workload.

## **09 — Implementation from scratch in C#**

### **9.1 Implementation contracts**

The C# implementation uses:

- `ReadOnlySpan<long>` for read-only traversal.
- `long` counters for linear and pair searches.
- `BigInteger` for exact subset masks, sums and candidate counters.
- Explicit bounds validation.
- Separate solver and verifier APIs.
- A guarded DP target to prevent accidental enormous allocations.

Target .NET 8 or later.

```bash
dotnet new console -n AsymptoticLab
cd AsymptoticLab
```

Replace `Program.cs` with the following standalone implementation.

### **9.2 Complete C# implementation**

```csharp

using System;
using System.Numerics;

public readonly record struct SearchResult(
    int Index,
    long Comparisons
);

public readonly record struct PairResult(
    int First,
    int Second,
    long Candidates
)
{
    public bool Found => First >= 0;
}

public readonly record struct SubsetResult(
    BigInteger? Mask,
    BigInteger Candidates,
    BigInteger PositionsExamined
)
{
    public bool Found => Mask.HasValue;
}

public readonly record struct DpResult(
    bool Found,
    long Updates
);

public static class Algorithms
{
    public static SearchResult LinearSearch(
        ReadOnlySpan<long> values,
        long target)
    {
        long comparisons = 0;

        for (int i = 0; i < values.Length; i++)
        {
            comparisons++;

            if (values[i] == target)
            {
                return new SearchResult(
                    i, comparisons);
            }
        }

        return new SearchResult(
            -1, comparisons);
    }

    public static PairResult PairSearch(
        ReadOnlySpan<long> values,
        long target)
    {
        long candidates = 0;

        for (int i = 0; i < values.Length; i++)
        {
            for (
                int j = i + 1;
                j < values.Length;
                j++)
            {
                candidates++;

                // Int128 can represent the sum
                // of any two signed long values.
                Int128 sum =
                    (Int128)values[i] + values[j];

                if (sum == target)
                {
                    return new PairResult(
                        i, j, candidates);
                }
            }
        }

        return new PairResult(
            -1, -1, candidates);
    }

    public static SubsetResult ExhaustiveSubset(
        ReadOnlySpan<long> values,
        BigInteger target,
        int maxElements = 24)
    {
        if (maxElements < 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(maxElements));
        }

        if (values.Length > maxElements)
        {
            throw new ArgumentException(
                "Exhaustive search limit exceeded.");
        }

        BigInteger limit =
            BigInteger.One << values.Length;

        BigInteger candidates = 0;
        BigInteger positions = 0;

        for (
            BigInteger mask = 0;
            mask < limit;
            mask++)
        {
            candidates++;

            BigInteger total = 0;

            for (int i = 0; i < values.Length; i++)
            {
                positions++;

                bool selected =
                    ((mask >> i) & BigInteger.One)
                    != BigInteger.Zero;

                if (selected)
                {
                    total += values[i];
                }
            }

            if (total == target)
            {
                return new SubsetResult(
                    mask,
                    candidates,
                    positions);
            }
        }

        return new SubsetResult(
            null,
            candidates,
            positions);
    }

    public static bool VerifySubset(
        ReadOnlySpan<long> values,
        BigInteger target,
        BigInteger mask)
    {
        if (mask.Sign < 0)
            return false;

        if (mask.GetBitLength() > values.Length)
            return false;

        BigInteger total = 0;

        for (int i = 0; i < values.Length; i++)
        {
            if (
                ((mask >> i) & BigInteger.One)
                != BigInteger.Zero)
            {
                total += values[i];
            }
        }

        return total == target;
    }

    public static DpResult SubsetSumDp(
        ReadOnlySpan<long> values,
        int target,
        int maxTarget = 1_000_000)
    {
        if (
            target < 0 ||
            maxTarget < 0 ||
            target > maxTarget)
        {
            throw new ArgumentOutOfRangeException(
                nameof(target));
        }

        foreach (long value in values)
        {
            if (value < 0)
            {
                throw new ArgumentException(
                    "DP requires nonnegative values.");
            }
        }

        var reachable =
            new bool[checked(target + 1)];

        reachable[0] = true;

        long updates = 0;

        foreach (long value in values)
        {
            if (value > target)
                continue;

            int v = (int)value;

            for (int s = target; s >= v; s--)
            {
                reachable[s] =
                    reachable[s] ||
                    reachable[s - v];

                updates++;
            }
        }

        return new DpResult(
            reachable[target],
            updates);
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

    public static void Main()
    {
        long[] values = { 3, 8, 4, 7 };

        var linear =
            Algorithms.LinearSearch(values, 4);

        Require(
            linear == new SearchResult(2, 3),
            "Linear search failed.");

        var pair =
            Algorithms.PairSearch(values, 15);

        Require(
            pair == new PairResult(1, 3, 5),
            "Pair search failed.");

        long[] subsetValues = { 3, 5, 7 };

        var subset =
            Algorithms.ExhaustiveSubset(
                subsetValues, 12);

        Require(
            subset.Mask == new BigInteger(6),
            "Subset search failed.");

        Require(
            subset.Candidates == 7 &&
            subset.PositionsExamined == 21,
            "Subset counters failed.");

        Require(
            Algorithms.VerifySubset(
                subsetValues, 12, 6),
            "Valid witness rejected.");

        Require(
            !Algorithms.VerifySubset(
                subsetValues, 12, 8),
            "Out-of-range witness accepted.");

        Require(
            !Algorithms.VerifySubset(
                subsetValues, 12, -1),
            "Negative witness accepted.");

        Require(
            Algorithms.SubsetSumDp(
                subsetValues, 12).Found,
            "DP failed.");

        Require(
            !Algorithms.SubsetSumDp(
                new long[] { 3 }, 6).Found,
            "DP reused an element.");

        Require(
            Algorithms.PairSearch(
                new long[] { 5, 5 }, 10).Found,
            "Duplicate positions failed.");

        Require(
            !Algorithms.PairSearch(
                new long[] { 5 }, 10).Found,
            "Single position reused.");

        Require(
            !Algorithms.PairSearch(
                new long[]
                {
                    long.MaxValue,
                    long.MaxValue
                },
                -2).Found,
            "Integer overflow false match.");

        Require(
            Algorithms.ExhaustiveSubset(
                Array.Empty<long>(), 0).Found,
            "Empty subset rejected.");

        Console.WriteLine(linear);
        Console.WriteLine(pair);
        Console.WriteLine(subset);

        Console.WriteLine(
            Algorithms.SubsetSumDp(
                subsetValues, 12));

        Console.WriteLine(
            "Deterministic checks passed.");
    }
}

```

### **9.3 Expected output**

```plaintext
SearchResult {
    Index = 2,
    Comparisons = 3
}

PairResult {
    First = 1,
    Second = 3,
    Candidates = 5,
    Found = True
}

SubsetResult {
    Mask = 6,
    Candidates = 7,
    PositionsExamined = 21,
    Found = True
}

DpResult {
    Found = True,
    Updates = 24
}

Deterministic checks passed.
```

The formatting of record output will ordinarily appear on single lines. The expanded formatting above is for readability.

These are expected results, not actual C# execution results.

### **9.4 Why use&#x20;**`Int128`**&#x20;for pair sums?**

Consider:

```csharp
long a = long.MaxValue;
long b = long.MaxValue;
```

The mathematical sum is:

\\[ 18,446,744,073,709,551,614 \\]

This cannot fit into a signed 64-bit integer.

An unchecked signed 64-bit addition can wrap to:

```plaintext
-2
```

A naive pair-search algorithm could therefore report a false match for target negative two.

Using:

```csharp
Int128 sum = (Int128)a + b;
```

preserves the exact sum of any two signed 64-bit values.

Algorithm correctness depends on the arithmetic model, not just the loop structure.

### **9.5 Counter capacity analysis**

A .NET span uses an integer length.

Even at the theoretical maximum positive signed 32-bit length:

\\[ n=2^{31}-1 \\]

the number of unordered pairs is:

\\[ \frac{n(n-1)}2 \\]

which fits within signed 64-bit range.

However:

\\[ 2^n \\]

quickly exceeds fixed-width counter capacity.

That is why the subset solver uses `BigInteger`.

### **9.6 Resource guardrails**

The exhaustive solver defaults to a maximum of 24 elements.

Even at that limit:

\\[ 2^{24}=16,777,216 \\]

candidate subsets may be evaluated.

With a full scan per candidate:

\\[ 24\times2^{24} = 402,653,184 \\]

position examinations are possible.

The guard is an educational safety boundary, not a guarantee of acceptable latency.

Production systems should also enforce cancellation, execution deadlines and workload-specific resource budgets.

### **9.7 C# execution status**

The available environment does not contain the .NET SDK.

Consequently, the C# listing has not been compiled or executed. Its expected behavior follows from the algorithmic contracts and mathematical derivations.

## **10 — Implementation from scratch in Python**

### **10.1 Complete standalone Python implementation**

The Python version uses exact integers and independent deterministic validation.

It requires only the standard library.

```python

from dataclasses import dataclass
from itertools import combinations, product
from typing import Sequence


@dataclass(frozen=True)
class SearchResult:
    index: int
    comparisons: int


@dataclass(frozen=True)
class PairResult:
    pair: tuple[int, int] | None
    candidates: int


@dataclass(frozen=True)
class SubsetResult:
    mask: int | None
    candidates: int
    positions_examined: int


@dataclass(frozen=True)
class DpResult:
    found: bool
    updates: int


def linear_search(
    values: Sequence[int],
    target: int
) -> SearchResult:

    comparisons = 0

    for i, value in enumerate(values):

        comparisons += 1

        if value == target:
            return SearchResult(
                i, comparisons
            )

    return SearchResult(
        -1, comparisons
    )


def pair_search(
    values: Sequence[int],
    target: int
) -> PairResult:

    candidates = 0

    for i in range(len(values)):

        for j in range(i + 1, len(values)):

            candidates += 1

            if values[i] + values[j] == target:

                return PairResult(
                    (i, j), candidates
                )

    return PairResult(
        None, candidates
    )


def exhaustive_subset(
    values: Sequence[int],
    target: int,
    max_elements: int = 24
) -> SubsetResult:

    n = len(values)

    if max_elements < 0 or n > max_elements:
        raise ValueError(
            "Exhaustive search limit exceeded"
        )

    candidates = 0
    positions = 0

    for mask in range(1 << n):

        candidates += 1

        total = 0

        for i, value in enumerate(values):

            positions += 1

            if (mask >> i) & 1:
                total += value

        if total == target:

            return SubsetResult(
                mask,
                candidates,
                positions
            )

    return SubsetResult(
        None,
        candidates,
        positions
    )


def verify_subset(
    values: Sequence[int],
    target: int,
    mask: int
) -> bool:

    if type(mask) is not int:
        return False

    if mask < 0:
        return False

    if mask.bit_length() > len(values):
        return False

    total = 0

    for i, value in enumerate(values):

        if (mask >> i) & 1:
            total += value

    return total == target


def subset_sum_dp(
    values: Sequence[int],
    target: int,
    max_target: int = 1_000_000
) -> DpResult:

    if (
        type(target) is not int
        or target < 0
        or target > max_target
    ):
        raise ValueError("Invalid target")

    if any(
        type(value) is not int or value < 0
        for value in values
    ):
        raise ValueError(
            "Nonnegative integer values required"
        )

    reachable = [False] * (target + 1)

    reachable[0] = True

    updates = 0

    for value in values:

        for s in range(target, value - 1, -1):

            reachable[s] = (
                reachable[s]
                or reachable[s - value]
            )

            updates += 1

    return DpResult(
        reachable[target],
        updates
    )


def subset_oracle(
    values: Sequence[int],
    target: int
) -> bool:

    for length in range(len(values) + 1):

        for selected in combinations(
            values, length
        ):

            if sum(selected) == target:
                return True

    return False


def validate():

    cases = 0

    for n in range(6):

        for values in product(
            range(3), repeat=n
        ):

            for target in range(8):

                linear = linear_search(
                    values, target
                )

                expected_index = next(
                    (
                        i
                        for i, value
                        in enumerate(values)
                        if value == target
                    ),
                    -1
                )

                assert (
                    linear.index == expected_index
                )

                expected_comparisons = (
                    expected_index + 1
                    if expected_index >= 0
                    else n
                )

                assert (
                    linear.comparisons
                    == expected_comparisons
                )

                pair = pair_search(
                    values, target
                )

                expected_pair = next(
                    (
                        (i, j)
                        for i, j in combinations(
                            range(n), 2
                        )
                        if values[i] + values[j]
                        == target
                    ),
                    None
                )

                assert pair.pair == expected_pair

                subset = exhaustive_subset(
                    values, target
                )

                expected_subset = subset_oracle(
                    values, target
                )

                dp = subset_sum_dp(
                    values, target
                )

                assert (
                    (subset.mask is not None)
                    == expected_subset
                    == dp.found
                )

                assert (
                    subset.positions_examined
                    == n * subset.candidates
                )

                if subset.mask is not None:

                    assert verify_subset(
                        values,
                        target,
                        subset.mask
                    )

                cases += 1

    assert not verify_subset(
        [3, 5, 7], 12, 8
    )

    assert not verify_subset(
        [3, 5, 7], 12, -1
    )

    assert not subset_sum_dp(
        [3], 6
    ).found

    assert pair_search(
        [5, 5], 10
    ).pair == (0, 1)

    assert exhaustive_subset(
        [], 0
    ).mask == 0

    return cases


if __name__ == "__main__":

    values = [3, 8, 4, 7]

    print(linear_search(values, 4))
    print(pair_search(values, 15))

    values = [3, 5, 7]

    print(exhaustive_subset(values, 12))
    print(subset_sum_dp(values, 12))

    print(
        "Validated instances:",
        validate()
    )

```

### **10.2 Expected output**

```plaintext
SearchResult(index=2, comparisons=3)

PairResult(pair=(1, 3), candidates=5)

SubsetResult(
    mask=6,
    candidates=7,
    positions_examined=21
)

DpResult(found=True, updates=24)

Validated instances: 2912
```

### **10.3 Python integer semantics**

Python integers have arbitrary precision, subject to available memory and runtime limits.

Therefore:

```python
x = 2**100
y = 2**100

print(x + y)
```

does not overflow a fixed 64-bit representation.

However, arbitrary precision does not make arithmetic free.

As integer magnitude increases:

- Numeric payload size increases.
- Addition may process more representation digits.
- Multiplication may use different internal algorithms.
- Bit shifts may allocate new integer objects.

This is why mathematical operation counts and bit complexity must be distinguished.

### **10.4 Actual exhaustive software validation**

I executed compact Python implementations of the four core algorithms and the DP reference against independent enumeration oracles.

The actual test domain was:

\\[ n\in\\{0,1,2,3,4,5\\} \\]

\\[ A[i]\in\\{0,1,2\\} \\]

\\[ target\in\\{0,1,\ldots,7\\} \\]

The number of distinct sequences was:

\\[ \sum\_{n=0}^{5}3^n \\]

\\[ =1+3+9+27+81+243 \\]

\\[ =364 \\]

Each sequence was tested with eight targets.

Therefore:

\\[ 364\times8=2912 \\]

Input-target instances

# **2,912 / 2,912**

Distinct input sequences

# **364**

Target values

# **8**

Assertion failures

# **0**

| Validation                                          | Actual result |
| --------------------------------------------------- | ------------- |
| Linear search versus independent first-match oracle | Passed        |
| Pair search versus combinations oracle              | Passed        |
| Exhaustive subset search versus enumeration oracle  | Passed        |
| DP decision versus enumeration oracle               | Passed        |
| Returned subset witness verification                | Passed        |

The actual execution used CPython 3.13.5 on x86-64.

The expanded class-based implementation in Section 10.1 was not separately executed.

### **10.5 Reproduce the executed validation kernels**

The following compact program reproduces the algorithmic validation approach used in the actual experiment.

```python

from itertools import combinations, product


def linear(a, t):

    c = 0

    for i, x in enumerate(a):

        c += 1

        if x == t:
            return i, c

    return -1, c


def pair(a, t):

    c = 0

    for i in range(len(a)):

        for j in range(i + 1, len(a)):

            c += 1

            if a[i] + a[j] == t:
                return (i, j), c

    return None, c


def subset(a, t):

    c = 0

    for mask in range(1 << len(a)):

        c += 1

        if sum(
            x for i, x in enumerate(a)
            if (mask >> i) & 1
        ) == t:

            return mask, c

    return None, c


def dp(a, t):

    r = [False] * (t + 1)

    r[0] = True

    for x in a:

        for s in range(t, x - 1, -1):

            r[s] |= r[s - x]

    return r[t]


def verify(a, t, mask):

    return (
        0 <= mask < (1 << len(a))
        and sum(
            x for i, x in enumerate(a)
            if (mask >> i) & 1
        ) == t
    )


cases = 0

for n in range(6):

    for a in product(range(3), repeat=n):

        for t in range(8):

            i, c = linear(a, t)

            assert i == next(
                (
                    i for i, x in enumerate(a)
                    if x == t
                ),
                -1
            )

            p, c = pair(a, t)

            assert p == next(
                (
                    (i, j)
                    for i, j in combinations(
                        range(n), 2
                    )
                    if a[i] + a[j] == t
                ),
                None
            )

            mask, c = subset(a, t)

            oracle = any(
                sum(p) == t
                for length in range(n + 1)
                for p in combinations(a, length)
            )

            assert (
                (mask is not None)
                == oracle
                == dp(a, t)
            )

            assert (
                mask is None
                or verify(a, t, mask)
            )

            cases += 1

print("Validated instances:", cases)

```

Actual result:

```plaintext
Validated instances: 2912
```

## **11 — Standard library and source-code investigation**

### **11.1 C# standard-library alternatives**

| API                       | Relevant behavior                      |
| ------------------------- | -------------------------------------- |
| `Array.IndexOf`           | Finds the first matching element       |
| `Array.BinarySearch`      | Searches a sorted array                |
| `List<T>.Contains`        | Membership search                      |
| `HashSet<T>.Contains`     | Hash-based membership                  |
| `Dictionary<TKey,TValue>` | Key-based lookup                       |
| `BigInteger`              | Arbitrary-precision integer arithmetic |
| `BitArray`                | Compact Boolean representation         |
| `Stopwatch`               | Elapsed-time measurement               |

### **11.2 Linear search versus library search**

A handwritten implementation:

```csharp
static int Find(
    ReadOnlySpan<int> values,
    int target)
{
    for (int i = 0; i < values.Length; i++)
    {
        if (values[i] == target)
            return i;
    }

    return -1;
}
```

A standard-library implementation:

```csharp
int index = Array.IndexOf(values, target);
```

Both have linear worst-case search complexity for an unsorted array.

However, runtime implementations may use optimized helpers, specialized comparisons or vectorized operations where appropriate.

For example, a vectorized implementation may examine several fixed-width elements using one SIMD instruction.

This reduces instruction counts and constant factors without changing the asymptotic class.

### **11.3 Python standard-library alternatives**

| API                      | Typical complexity                                     |
| ------------------------ | ------------------------------------------------------ |
| `list.index(x)`          | \\(O(n)\\) comparisons                                 |
| `x in list`              | \\(O(n)\\) comparisons                                 |
| `x in set`               | Expected \\(O(1)\\) under ordinary hashing assumptions |
| `bisect_left`            | \\(O(\log n)\\) comparisons                            |
| `itertools.combinations` | Output-dependent enumeration                           |
| `int.bit_length()`       | Representation-dependent integer operation             |
| `time.perf_counter_ns()` | Elapsed-time measurement                               |

### **11.4 Why built-in Python operations can be faster**

Consider:

```python
def contains_manual(values, target):

    for value in values:

        if value == target:
            return True

    return False
```

Compared with:

```python
target in values
```

The second operation can avoid repeated Python-level bytecode execution for the traversal because CPython implements list membership internally.

Both may perform a linear number of element comparisons.

Nevertheless, their practical execution costs differ.

User-defined equality operations may also have arbitrary complexity, so a statement such as \\(O(n)\\) assumes bounded comparison cost or counts comparisons rather than total time.

### **11.5 Python bytecode investigation**

The `dis` module exposes Python bytecode.

```python
import dis


def contains(values, target):

    for value in values:

        if value == target:
            return True

    return False


dis.dis(contains)
```

This is useful for investigating:

- Iteration instructions.
- Conditional branches.
- Equality operations.
- Return paths.
- Runtime-specific bytecode specialization.

Bytecode instructions are not the same as native CPU instructions.

Exact instruction names and specialization behavior depend on the Python release.

### **11.6 Bitset optimization for subset sum**

A Boolean DP array can be represented by an integer bitset.

Bit \\(s\\) indicates whether sum \\(s\\) is reachable.

Initially:

```python
reachable = 1
```

Only bit zero is set.

For each nonnegative value \\(x\\):

```python
reachable |= reachable << x
```

The shift represents adding \\(x\\) to every previously reachable sum.

A bounded implementation is:

```python
def subset_sum_bitset(values, target):

    if target < 0:
        raise ValueError("Invalid target")

    if any(x < 0 for x in values):
        raise ValueError(
            "Nonnegative values required"
        )

    reachable = 1

    mask = (1 << (target + 1)) - 1

    for value in values:

        if value <= target:

            reachable |= reachable << value

            reachable &= mask

    return bool(
        (reachable >> target) & 1
    )
```

The algorithm exploits word-level parallelism inside arbitrary-precision integer operations.

In an idealized word-RAM model with word size \\(w\\), the bitset operations can reduce the state-processing work toward:

\\[ O\left( n\left\lceil\frac{W+1}{w}\right\rceil \right) \\]

This is still pseudopolynomial in the numeric target.

The optimization changes the representation and processing granularity, not the fundamental target dependence.

### **11.7 Source-code investigation targets**

| Runtime        | Pinned source                                                                                                                                                     | Investigation                 |
| -------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------- |
| .NET 8         | [Array.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Array.cs?utm_source=chatgpt.com)                         | Array search APIs             |
| .NET 8         | [SpanHelpers.T.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/SpanHelpers.T.cs?utm_source=chatgpt.com)         | Generic span processing       |
| .NET 8         | [HashSet.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/HashSet.cs?utm_source=chatgpt.com) | Hash-based lookup             |
| .NET 8         | [BigInteger.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Runtime.Numerics/src/System/Numerics/BigInteger.cs?utm_source=chatgpt.com)     | Exact integer arithmetic      |
| CPython 3.13.5 | [listobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/listobject.c?utm_source=chatgpt.com)                                                        | List traversal and membership |
| CPython 3.13.5 | [setobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/setobject.c?utm_source=chatgpt.com)                                                          | Hash-table membership         |
| CPython 3.13.5 | [longobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/longobject.c?utm_source=chatgpt.com)                                                        | Arbitrary-precision integers  |
| CPython 3.13.5 | [itertoolsmodule.c](https://github.com/python/cpython/blob/v3.13.5/Modules/itertoolsmodule.c?utm_source=chatgpt.com)                                              | Combinatorial iterators       |

These are pinned source investigation references. Their contents were not freshly retrieved and audited during this lesson.

## **12 — Performance benchmarking and optimization**

### **12.1 Benchmark methodology**

The actual experiment measured three Python kernels:

1. Linear search.
2. Quadratic pair search.
3. Exhaustive subset search.

Each algorithm was given an input that prevented early termination.

All input elements were one, and the target was:

\\[ t=n+1 \\]

For the tested sizes, this target is absent from the linear search, impossible for a pair, and greater than the sum of every possible subset.

This produces full traversal of each search space.

| Parameter              | Configuration                      |
| ---------------------- | ---------------------------------- |
| Runtime                | CPython 3.13.5                     |
| Architecture           | x86-64                             |
| Repetitions            | Five per input size                |
| Input values           | All ones                           |
| Target                 | \\(n+1\\)                          |
| Timer                  | `time.perf_counter_ns()`           |
| Reported statistic     | Median                             |
| Warmup                 | One preliminary execution per size |
| CPU affinity           | Not controlled                     |
| CPU frequency          | Not measured                       |
| Concurrent system load | Not controlled                     |

### **12.2 Actual linear-search measurements**

0 ms0.1 ms0.2 ms0.3 ms0.4 ms1024204840968192

| Input size | Comparisons | Median time |
| ---------- | ----------- | ----------- |
| 1,024      | 1,024       | 0.0426 ms   |
| 2,048      | 2,048       | 0.0922 ms   |
| 4,096      | 4,096       | 0.1695 ms   |
| 8,192      | 8,192       | 0.3675 ms   |

Increasing input size eightfold increased the exact comparison count eightfold.

The median elapsed time increased by approximately:

\\[ \frac{0.3675}{0.0426}\approx8.63 \\]

The measured growth is broadly consistent with the mathematical linear model.

### **12.3 Actual quadratic-search measurements**

0 ms20 ms40 ms60 ms80 ms1282565121024

| Input size | Pair evaluations | Median time |
| ---------- | ---------------- | ----------- |
| 128        | 8,128            | 0.3790 ms   |
| 256        | 32,640           | 4.1154 ms   |
| 512        | 130,816          | 14.2003 ms  |
| 1,024      | 523,776          | 71.5857 ms  |

The exact operation-count increase was:

\\[ \frac{523776}{8128}\approx64.44 \\]

The measured median-time increase was approximately:

\\[ \frac{71.5857}{0.3790}\approx188.88 \\]

This is substantially larger than the theoretical operation-count increase.

The raw samples exhibit considerable variability. Therefore, these measurements should not be treated as a stable quadratic runtime calibration.

The mathematical pair-count proof remains valid independently of the timing noise.

### **12.4 Actual exhaustive subset-search measurements**

0 ms15 ms30 ms45 ms8101214

| Input size | Candidates | Position examinations | Median time |
| ---------- | ---------- | --------------------- | ----------- |
| 8          | 256        | 2,048                 | 0.1590 ms   |
| 10         | 1,024      | 10,240                | 3.0679 ms   |
| 12         | 4,096      | 49,152                | 8.9735 ms   |
| 14         | 16,384     | 229,376               | 37.5294 ms  |

Increasing \\(n\\) from eight to fourteen increases the number of subsets by:

\\[ 2^{14-8}=64 \\]

The number of position examinations increases by:

\\[ \frac{14\times2^{14}}{8\times2^8} =112 \\]

The median execution time increased by approximately 236 times.

Again, the measurements are noisy, but the exact candidate and position counts follow the derived formulas.

### **12.5 Raw timing samples**

All values are milliseconds.

| Algorithm | n     | Five actual samples                         |
| --------- | ----- | ------------------------------------------- |
| Linear    | 1,024 | 0.0714, 0.0443, 0.0426, 0.0421, 0.0420      |
| Linear    | 2,048 | 0.0922, 0.0910, 0.0990, 0.1005, 0.0864      |
| Linear    | 4,096 | 0.1655, 0.9526, 0.1707, 0.1692, 0.1695      |
| Linear    | 8,192 | 0.3385, 0.3378, 4.5541, 0.3675, 3.5579      |
| Pair      | 128   | 0.4027, 0.3790, 0.3544, 0.4821, 0.3529      |
| Pair      | 256   | 5.6736, 1.4894, 6.9085, 2.4082, 4.1154      |
| Pair      | 512   | 17.9990, 14.2003, 12.6386, 17.7907, 10.8286 |
| Pair      | 1,024 | 87.7873, 58.7725, 59.3691, 71.5857, 77.9301 |
| Subset    | 8     | 2.7452, 0.1711, 0.1580, 0.1590, 0.1575      |
| Subset    | 10    | 0.7512, 5.9998, 3.8977, 3.0679, 2.0529      |
| Subset    | 12    | 7.1033, 8.9735, 9.4061, 5.7296, 9.9501      |
| Subset    | 14    | 38.6175, 37.5294, 41.1610, 29.4507, 35.7116 |

A total of 60 timing samples were collected.

The large deviations in several samples indicate that this environment was unsuitable for precise microbenchmark calibration.

### **12.6 Empirical complexity exponent**

For an assumed polynomial model:

\\[ T(n)=cn^p \\]

we can estimate \\(p\\) using:

\\[ p= \frac{\ln(T(n_2)/T(n_1))} {\ln(n_2/n_1)} \\]

Using the first and last median measurements:

| Algorithm      | Theoretical polynomial exponent | Empirical estimate |
| -------------- | ------------------------------- | ------------------ |
| Linear scan    | 1                               | 1.04               |
| Quadratic scan | 2                               | 2.52               |

The quadratic estimate deviates substantially from two.

It would be incorrect to conclude that the pair-search algorithm has complexity \\(\Theta(n^{2.52})\\).

The exact loop count establishes its quadratic candidate complexity.

### **12.7 Reproducible benchmark harness**

This harness uses the compact `linear`, `pair` and `subset` functions from Section 10.5.

```python

import time
import statistics


experiments = [
    (
        linear,
        [1024, 2048, 4096, 8192]
    ),
    (
        pair,
        [128, 256, 512, 1024]
    ),
    (
        subset,
        [8, 10, 12, 14]
    )
]


for algorithm, sizes in experiments:

    for n in sizes:

        values = [1] * n

        target = n + 1

        expected = algorithm(
            values, target
        )

        samples = []

        for _ in range(5):

            start = time.perf_counter_ns()

            result = algorithm(
                values, target
            )

            elapsed = (
                time.perf_counter_ns() - start
            )

            assert result == expected

            samples.append(
                elapsed / 1_000_000
            )

        print({
            "algorithm": algorithm.__name__,
            "n": n,
            "operations": expected[1],
            "samples_ms": samples,
            "median_ms": statistics.median(
                samples
            )
        })

```

### **12.8 Production-grade benchmarking improvements**

For more reliable results:

- Run on dedicated or otherwise quiet hardware.
- Control CPU affinity and power-management settings where feasible.
- Separate setup from measured execution.
- Perform multiple warmup iterations.
- Use larger measurement batches for very short operations.
- Report distributions, not only the minimum or mean.
- Measure allocation and garbage-collection effects.
- Use BenchmarkDotNet for controlled .NET experiments.
- Use `pyperf` or `timeit` for more rigorous Python experiments.

### **12.9 Optimization: quadratic pair search to expected linear search**

A hash table can store previously encountered values.

For each current value \\(x\\), search for:

\\[ target-x \\]

If the complement has already been seen, a valid pair exists.

```python
def pair_exists_hash(values, target):

    seen = set()

    for value in values:

        if target - value in seen:
            return True

        seen.add(value)

    return False
```

Under ordinary hashing assumptions:

\\[ T(n)\in O(n) \\]

expected time.

Auxiliary storage:

\\[ S(n)\in O(n) \\]

However, this implementation answers whether any pair exists. It does not preserve the earlier lexicographically first index-pair contract.

Optimizing an algorithm must preserve its required semantics.

### **12.10 Preserving the first-pair contract**

A hash-based implementation can preserve the original ordering by scanning from right to left and maintaining the smallest suffix index for each value.

```python
def first_pair_hash(values, target):

    suffix = {}

    best = None

    for i in range(len(values) - 1, -1, -1):

        complement = target - values[i]

        if complement in suffix:

            best = (
                i,
                suffix[complement]
            )

        suffix[values[i]] = i

    return best
```

The suffix dictionary contains only indices greater than the current index.

Because the scan proceeds backward, later assignments retain the smallest known index for each value.

Whenever a pair is found, replacing `best` gives priority to the smaller first index.

Therefore, the final result is the lexicographically first pair.

Expected time:

\\[ O(n) \\]

Auxiliary storage:

\\[ O(n) \\]

Worst-case hash-table behavior and arbitrary-precision arithmetic costs require additional assumptions.

This optimized listing was not separately benchmarked.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Recognize common complexity patterns**

| Code structure                      | Typical cost                 |
| ----------------------------------- | ---------------------------- |
| One bounded operation               | \\(O(1)\\)                   |
| Single full traversal               | \\(\Theta(n)\\)              |
| Repeated halving                    | \\(\Theta(\log n)\\)         |
| Independent nested traversals       | \\(\Theta(nm)\\)             |
| All unordered pairs                 | \\(\Theta(n^2)\\)            |
| Full scan at each logarithmic level | \\(\Theta(n\log n)\\)        |
| Geometrically shrinking scans       | \\(\Theta(n)\\)              |
| All binary selections               | \\(\Theta(2^n)\\) candidates |
| All permutations                    | \\(\Theta(n!)\\) candidates  |
| Numeric-target state table          | Potentially pseudopolynomial |

### **13.2 Do not infer complexity from syntax alone**

Consider:

```python
for i in range(n):

    for j in range(10):

        work()
```

Despite two nested loops:

\\[ T(n)=10n \\]

Therefore:

\\[ T(n)\in\Theta(n) \\]

Now consider:

```python
for i in range(n):

    for j in range(i * i):

        work()
```

The total is:

\\[ \sum\_{i=0}^{n-1}i^2 \\]

Therefore:

\\[ T(n)\in\Theta(n^3) \\]

The actual loop bounds determine the mathematical cost.

### **13.3 Algorithm selection decision flow**

Define exact problemcontractIdentify input dimensionsDetermine required outputCan representation beimproved?Consider indexing sortinghashingAnalyze direct algorithmAccount for preprocessingand storageDerive time and spaceboundsSearch space exponential?Explore structure DP pruningor decompositionCompare practical constantsCheck encoded input sizeValidate correctnessBenchmark representativeworkloadsYesNoYesNo

### **13.4 Complexity trade-off matrix**

| Situation                               | Appropriate technique                      |
| --------------------------------------- | ------------------------------------------ |
| One query over unsorted data            | Linear scan                                |
| Many queries over static data           | Sorted index or hash index                 |
| Strict memory budget                    | In-place or low-storage algorithm          |
| Need all matching outputs               | Output-sensitive analysis                  |
| Small number of subset elements         | Exhaustive enumeration                     |
| Moderate numeric target                 | Pseudopolynomial DP                        |
| Large target but moderate element count | Meet-in-the-middle                         |
| Proposed solution already supplied      | Certificate verification                   |
| General NP-hard optimization            | Specialized exact or approximation methods |

### **13.5 Asymptotic complexity is not a latency guarantee**

An \\(O(1)\\) operation can still be slow.

For example:

- A remote lookup may have constant algorithmic complexity but substantial network latency.
- A hash-table lookup may incur cache misses.
- A constant-time allocation may occasionally trigger garbage collection.
- An indexed database lookup may wait for storage or locks.

Similarly, an \\(O(n)\\) sequential scan can be very fast for small, contiguous, cached data.

Engineering decisions should combine mathematical analysis with system-level measurements.

## **14 — Guided LeetCode solutions**

No LeetCode assignments are included.

This lesson remains fundamentals-only, consistent with the updated roadmap.

The concepts established here will later support the analysis of sorting, searching, hash tables, trees, graphs, dynamic programming, greedy algorithms, backtracking and advanced computational complexity.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Enterprise banking reconciliation scalability**

#### **15.1 Business scenario**

Suppose a reconciliation system processes \\(n\\) transaction records and searches for pairs whose amounts satisfy a business-defined matching rule.

The naive pairwise algorithm evaluates:

\\[ C(n)=\frac{n(n-1)}2 \\]

candidate pairs.

An indexed algorithm may reduce the expected search work toward linear growth if the matching rule can be expressed as a hashable complement condition.

### **Reconciliation workload model**

Transaction records: 100,000Assumed operation rate: 1,000,000 / secondQuadratic candidate evaluations

# **4,999,950,000**

Linear model

## **100.00 ms**

Quadratic model

## **1.39 hours**

Workload projection assuming equal abstract operation costs and constant processing rate. Not a measured banking-system latency estimate.

For one million transactions:

\\[ C(10^6)=499,999,500,000 \\]

At an illustrative rate of one million pair evaluations per second:

\\[ T=\frac{499,999,500,000}{1,000,000} \\]

\\[ =499,999.5\text{ seconds} \\]

Approximately:

\\[ 5.79\text{ days} \\]

This demonstrates why algorithm selection becomes an architectural concern at enterprise scale.

### **Laboratory 2 — Synthetic settlement allocation**

#### **15.2 Business problem**

A synthetic settlement engine receives a collection of transaction amounts.

It must determine whether a subset exactly matches a settlement obligation.

Use integer cents:

| Transaction | Amount |
| ----------- | ------ |
| TX001       | 12,500 |
| TX002       | 8,000  |
| TX003       | 17,500 |
| TX004       | 5,000  |
| TX005       | 22,000 |
| TX006       | 3,000  |

Settlement target:

\\[ W=30,000 \\]

One valid allocation is:

\\[ 12,500+17,500=30,000 \\]

This is a subset-sum instance.

#### **15.3 Interactive certificate verification**

### **Settlement certificate verifier**

Settlement target in cents

TX001

$125.00

TX002

$80.00

TX003

$175.00

TX004

$50.00

TX005

$220.00

TX006

$30.00

Selected total

# **$300.00**

Certificate mask

# **000101**

Difference from target: 0 cents

Valid settlement certificate

The verifier evaluates the supplied selection without searching all possible allocations.

#### **15.4 Exhaustive search versus verification**

For six transactions:

\\[ 2^6=64 \\]

possible subsets exist.

The first valid mask for the example is five:

\\[ 5=(000101)\_2 \\]

It selects positions zero and two.

Because enumeration begins at mask zero, the solver evaluates six candidates before finding this witness.

The verifier evaluates only the supplied mask.

For 40 transactions:

\\[ 2^{40}=1,099,511,627,776 \\]

possible subsets exist.

But a certificate still requires only 40 selection bits.

This is the distinction between searching a combinatorial space and checking one proposed solution.

### **Laboratory 3 — Exponential workload explorer**

### **Exhaustive subset-search scalability**

Number of transactions: 30Assumed candidate rate: 1,000,000 / secondWorst-case candidate subsets

# **1,073,741,824**

Idealized exhaustive-search duration

# **17.90 minutes**

Certificate size

## **30 bits**

Assumes a fixed complete-candidate processing rate. Actual per-candidate cost generally increases with input size.

### **15.5 Exponential growth table**

Assuming one million complete candidate evaluations per second:

| Elements | Candidate subsets         | Illustrative duration |
| -------- | ------------------------- | --------------------- |
| 20       | 1,048,576                 | 1.05 seconds          |
| 30       | 1,073,741,824             | 17.9 minutes          |
| 40       | 1,099,511,627,776         | 12.7 days             |
| 50       | 1,125,899,906,842,624     | 35.7 years            |
| 60       | 1,152,921,504,606,846,976 | 36,534 years          |

Adding ten elements multiplies the candidate space by:

\\[ 2^{10}=1024 \\]

Even a thousandfold hardware improvement buys only about ten additional elements under this model.

### **Laboratory 4 — Pseudopolynomial resource accounting**

#### **15.6 Target magnitude and DP memory**

Suppose the settlement target is represented in integer cents.

A Boolean DP algorithm requires:

\\[ W+1 \\]

state slots.

For a settlement target of $1 million:

\\[ W=100,000,000 \\]

Therefore:

\\[ W+1=100,000,001 \\]

Boolean state slots are required.

Different representations have different physical storage costs.

### **Subset-sum DP resource model**

Numeric target W: 100,000 centsNumber of transactions: 100Worst-case DP update count

# **10,000,100**

Target binary encoding length

## **17 bits**

| Ideal packed bitset        | 0.012 MiB |
| -------------------------- | --------- |
| One-byte Boolean slots     | 0.095 MiB |
| Eight-byte reference slots | 0.763 MiB |

Idealized payload estimates only. Excludes headers, alignment, spare capacity, temporary objects and allocator overhead.

### **15.7 Greatest-common-divisor reduction**

Suppose all transaction amounts and the target share a common divisor \\(g\\).

For example:

\\[ A=[12500,8000,17500,5000,22000,3000] \\]

\\[ W=30000 \\]

The greatest common divisor of the amounts is:

\\[ g=500 \\]

Divide every value and the target by 500:

\\[ A'=[25,16,35,10,44,6] \\]

\\[ W'=60 \\]

The transformed problem is equivalent because:

\\[ \sum\_{i\in S}a_i=W \iff \sum\_{i\in S}\frac{a_i}{g}=\frac Wg \\]

The DP state count decreases from:

\\[ 30001 \\]

to:

\\[ 61 \\]

This is a reduction of approximately:

\\[ 491.82\times \\]

The transformation is exact. It does not round or approximate financial amounts.

### **15.8 Standalone Python implementation**

```python
from math import gcd


def normalize_subset_sum(values, target):

    if target < 0 or any(
        x < 0 for x in values
    ):
        raise ValueError(
            "Nonnegative values required"
        )

    divisor = 0

    for value in values:
        divisor = gcd(divisor, value)

    if divisor == 0:

        return (
            ([], 0)
            if target == 0
            else None
        )

    if target % divisor != 0:
        return None

    return (
        [x // divisor for x in values],
        target // divisor
    )


values = [
    12500, 8000, 17500,
    5000, 22000, 3000
]

print(
    normalize_subset_sum(values, 30000)
)
```

Expected result:

```plaintext
([25, 16, 35, 10, 44, 6], 60)
```

If the target is not divisible by the common divisor, no subset can satisfy the target.

This provides an inexpensive mathematical rejection condition before allocating a DP table.

### **15.9 Standalone C# implementation**

```csharp
using System;
using System.Numerics;

static (long[] Values, long Target)?
    Normalize(long[] values, long target)
{
    ArgumentNullException.ThrowIfNull(values);

    if (target < 0)
        throw new ArgumentOutOfRangeException(
            nameof(target));

    BigInteger divisor = 0;

    foreach (long value in values)
    {
        if (value < 0)
            throw new ArgumentException(
                "Nonnegative values required.");

        divisor =
            BigInteger.GreatestCommonDivisor(
                divisor, value);
    }

    if (divisor.IsZero)
    {
        return target == 0
            ? (Array.Empty<long>(), 0L)
            : null;
    }

    long g = (long)divisor;

    if (target % g != 0)
        return null;

    var normalized = new long[values.Length];

    for (int i = 0; i < values.Length; i++)
        normalized[i] = values[i] / g;

    return (normalized, target / g);
}

var result = Normalize(
    new long[]
    {
        12500, 8000, 17500,
        5000, 22000, 3000
    },
    30000);

if (result.HasValue)
{
    Console.WriteLine(
        string.Join(", ", result.Value.Values));

    Console.WriteLine(result.Value.Target);
}
```

This optimization illustrates a general engineering principle: mathematical normalization can produce a much greater improvement than micro-optimizing the original loop.

### **Laboratory 5 — Algorithm crossover analysis**

#### **15.10 Constant factors versus growth rates**

Suppose:

\\[ T_A(n)=an \\]

and:

\\[ T_B(n)=bn^2 \\]

The positive crossover point is:

\\[ an=bn^2 \\]

\\[ \boxed{n^\*=\frac ab} \\]

### **Linear versus quadratic crossover**

Linear coefficient a: 1000Quadratic coefficient b: 1Positive crossover input size

# **1,000**

Axes are normalized to the selected crossover point. Below it, the quadratic model has lower cost; above it, the linear model has lower cost.

This model explains why hybrid algorithms are common.

A sorting implementation might use insertion sort for small subarrays and a more scalable algorithm for larger subarrays.

The crossover depends on:

- Input distribution.
- Memory locality.
- Language runtime.
- Comparison cost.
- Allocation behavior.
- Processor architecture.

Asymptotic analysis provides the growth model. Benchmarking helps determine practical thresholds.

### **15.11 Enterprise production considerations**

The banking examples are synthetic educational models.

A production settlement or reconciliation engine may additionally require:

| Concern               | Engineering implication                          |
| --------------------- | ------------------------------------------------ |
| Currency precision    | Exact integer or decimal arithmetic              |
| Transaction identity  | Distinct positions and stable identifiers        |
| Regulatory audit      | Reproducible allocation certificates             |
| Atomicity             | All-or-nothing settlement                        |
| Liquidity constraints | Additional feasibility dimensions                |
| Processing deadlines  | Search budgets and cancellation                  |
| Concurrent updates    | Snapshot consistency                             |
| Memory limits         | Guarded DP and search-space allocation           |
| Failure recovery      | Idempotent processing                            |
| Business correctness  | Independent verification of selected allocations |

These additional constraints can change the mathematical problem and invalidate a simple subset-sum formulation.

The laboratory listings in this section are illustrative standalone implementations and were not separately executed.

## **16 — Technical summary, official references and next lesson**

### **16.1 Formal notation reference**

| Notation            | Mathematical condition                             |
| ------------------- | -------------------------------------------------- |
| \\(f\in O(g)\\)     | Eventually \\(f\le cg\\) for some positive \\(c\\) |
| \\(f\in\Omega(g)\\) | Eventually \\(f\ge cg\\) for some positive \\(c\\) |
| \\(f\in\Theta(g)\\) | Eventually \\(c_1g\le f\le c_2g\\)                 |
| \\(f\in o(g)\\)     | Eventually \\(f\<cg\\) for every positive \\(c\\)  |
| \\(f\in\omega(g)\\) | Eventually \\(f>cg\\) for every positive \\(c\\)   |

### **16.2 Mathematical formula reference**

| Concept                       | Formula                         |
| ----------------------------- | ------------------------------- |
| Linear scan worst case        | \\(n\\)                         |
| Uniform successful search     | \\((n+1)/2\\)                   |
| Mixed search expectation      | \\(n(1-p/2)+p/2\\)              |
| Unordered pairs               | \\(n(n-1)/2\\)                  |
| Binary subset count           | \\(2^n\\)                       |
| Complete binary tree          | \\(2^{n+1}-1\\)                 |
| Mask enumeration work         | \\(n2^n\\)                      |
| Comparison-sort lower bound   | \\(\Omega(n\log n)\\)           |
| Positive integer bit length   | \\(\lfloor\log_2N\rfloor+1\\)   |
| Quasipolynomial example       | \\(2^{(\log_2n)^2}\\)           |
| Subset-sum DP                 | \\(O(nW)\\)                     |
| Empirical polynomial exponent | \\(\ln(T_2/T_1)/\ln(n_2/n_1)\\) |
| Linear-quadratic crossover    | \\(a/b\\)                       |

### **16.3 Computational complexity classification**

| Classification   | Meaning                                                          |
| ---------------- | ---------------------------------------------------------------- |
| Polynomial       | Bounded by a fixed power of encoded input length                 |
| Quasipolynomial  | Exponential in a polynomial of logarithmic input length          |
| Exponential      | Exponential growth in input length or a polynomial thereof       |
| Pseudopolynomial | Polynomial in numeric magnitudes, not necessarily encoded length |
| P                | Deterministic polynomial-time decision problems                  |
| NP               | Decision problems with polynomially verifiable certificates      |
| NP-hard          | Every NP problem reduces to the problem                          |
| NP-complete      | NP-hard and a member of NP                                       |
| co-NP            | Complements of NP decision languages                             |

### **16.4 Common misconceptions**

| Misconception                               | Correct interpretation                             |
| ------------------------------------------- | -------------------------------------------------- |
| Big-O means worst case                      | Big-O is an upper-bound notation                   |
| Big-Omega means best case                   | Big-Omega is a lower-bound notation                |
| Big-Theta means average case                | Big-Theta is a tight asymptotic bound              |
| Every nested loop is quadratic              | Complexity depends on actual loop bounds           |
| Constant factors never matter               | They matter in practical execution                 |
| Polynomial means fast                       | Polynomial algorithms may still be impractical     |
| NP means non-polynomial                     | NP means nondeterministic polynomial time          |
| Every NP problem is NP-complete             | P is contained in NP                               |
| NP-hard means proven exponential            | NP-hardness does not establish such a bound        |
| \\(O(nW)\\) is always polynomial time       | Numeric magnitude may be exponential in bit length |
| Benchmarks prove complexity                 | Benchmarks provide finite empirical evidence       |
| Constant object count means constant memory | Individual objects may grow in size                |

### **16.5 Actual execution evidence and limitations**

| Item                                       | Status                                            |
| ------------------------------------------ | ------------------------------------------------- |
| Canonical Lesson 011 title                 | Confirmed from updated roadmap                    |
| Updated 16-section standard                | Confirmed                                         |
| Exhaustive Python input-target validation  | 2,912 instances passed                            |
| Linear-search timing experiment            | 20 samples collected                              |
| Quadratic-search timing experiment         | 20 samples collected                              |
| Exhaustive subset timing experiment        | 20 samples collected                              |
| Assertion failures in executed experiments | Zero                                              |
| Complete expanded Python listing           | Not separately executed                           |
| C# implementation                          | Not compiled or executed                          |
| Banking laboratory listings                | Not separately executed                           |
| Runtime source-code audit                  | Pinned references provided; not freshly inspected |
| Benchmark environmental stability          | Significant timing variability observed           |

I selected linear membership search, exact pair-sum search and subset sum as the standalone algorithmic models. I also selected the finite validation domain, benchmark input sizes, synthetic banking amounts and resource guardrails. These are lesson-local engineering decisions rather than explicitly prescribed implementation details.

The noisy benchmark measurements should be used to understand experimental limitations, not to predict production performance.

### **16.6 Official and academic references**

| Reference                                                                                                                                                           | Subject                                                  |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------- |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)            | Mathematical proofs, summations and discrete mathematics |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                          | Asymptotic analysis and algorithms                       |
| [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com)          | Advanced analysis and computational complexity           |
| [MIT 6.045J — Automata, Computability and Complexity](https://ocw.mit.edu/courses/6-045j-automata-computability-and-complexity-spring-2011/?utm_source=chatgpt.com) | P, NP and reductions                                     |
| [Clay Mathematics Institute — P versus NP](https://www.claymath.org/millennium/p-vs-np/?utm_source=chatgpt.com)                                                     | Computational complexity open problem                    |
| [Python timeit](https://docs.python.org/3/library/timeit.html?utm_source=chatgpt.com)                                                                               | Execution-time measurement                               |
| [Python dis](https://docs.python.org/3/library/dis.html?utm_source=chatgpt.com)                                                                                     | Bytecode investigation                                   |
| [Python itertools](https://docs.python.org/3/library/itertools.html?utm_source=chatgpt.com)                                                                         | Combinatorial enumeration                                |
| [Microsoft BigInteger](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.biginteger?utm_source=chatgpt.com)                                              | Exact integer arithmetic                                 |
| [Microsoft Stopwatch](https://learn.microsoft.com/en-us/dotnet/api/system.diagnostics.stopwatch?utm_source=chatgpt.com)                                             | Elapsed-time measurement                                 |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                              | Controlled .NET benchmarking                             |
| [Algorithms — tamnd](https://brain.tamnd.com/programming/algorithms/?utm_source=chatgpt.com)                                                                        | Supplementary algorithm reference                        |

### **16.7 Recommended textbooks**

[Introduction to Algorithms, fourth edition by Thomas H. Cormen - Penguin Books Australia](https://images.openai.com/static-rsc-4/2tDTWhxbZPNAZYNfs6uKZpZToYHM5-ftV3Xhrv4I7CjpFy47q1WS_MU6f9CrRHpHLVeN1zfZIqL4Du7Rh8bv5_hNLrcxvJ5FWZhyMw193EylsNb_4h8ZdzA5iR6Mi87lgeCsnWoGxID-kp8BuF4RuX04T04VBaK0BkUIFgNk71I?purpose=inline)

**Introduction to Algorithms**

Growth functions, mathematical algorithm analysis, sorting lower bounds and NP-completeness.

[Concrete Mathematics: A Foundation for Computer Science, 2nd Edition | InformIT](https://images.openai.com/static-rsc-4/_H4rNoO82fvaoae6HQevrwFpIpLmjPDJklDEB-lNvdvJPSr4SVjEtAuC9pvLvne1w0fKG24_1Q-t_hJIxbEbfF9MXgiLS_YUZiLJtqfZLoC0ME97t3tsv6PdT1G9fNTndeHYOb8fpB0sLk5eEeQpiBVKLfgBG-k9UkGoRNMXISc?purpose=inline)

**Concrete Mathematics**

Summations, integer functions, combinatorics and asymptotic mathematics.

[Introduction to the Theory of Computation](https://images.openai.com/static-rsc-4/3ymvl6_I1jAVVFT3drQDrtqRyvGiC6yQuRjKJLgnZktse2lfwd8bkqVYPxAsybgOp5u5zvYrU82dMjtVTpHUhg1Md_4c4VTA6I4i4vyXVnWWqtg-y9x4I9Rk06CdgIXxF4BtDCprRW0MZ_-WtLVQHNrDn3N8_QA67aoi7golmwg?purpose=inline)

**Introduction to the Theory of Computation**

Computational models, decidability, complexity classes, polynomial-time reductions and NP-completeness.

[Computational Complexity | Cambridge University Press & Assessment](https://images.openai.com/static-rsc-4/jCNtjcaM3yyX12pAZzVXrhytIuFvscMcHjXLNiUlZIo9rinrEmmCmeP5NYiBPUUdLNQvWosrLh7NK3fZfC9FIlPg_htBPIofCwzum_PS_F9xYP7C37bZTyZ-5F1XgX-_iCw3NApYEKf2mo9l35n1BgAA29rKbrajL7swvxRTwkY?purpose=inline)

**Computational Complexity: A Modern Approach**

Advanced computational complexity theory and formal treatment of computational resources. Best revisited after mastering the foundational material.

### **16.8 Central engineering principles**

The essential distinction established in this lesson is between three levels of analysis.

**1. Algorithm analysis**

How much work does this particular algorithm perform?

\\(T(n)\in\Theta(n^2)\\)

**2. Problem complexity**

What computational resources are fundamentally required to solve this problem under a specified model?

\\(\Omega(n\log n)\\)

**3. Performance engineering**

How much time and memory does the actual implementation consume on a particular workload and system?

Measured latency, throughput, allocations, CPU and memory behavior.

These levels complement one another, but they are not interchangeable.

A rigorous DSA engineer should be able to derive a mathematical bound, establish correctness, understand the limits of the computational model, implement the algorithm and interpret actual performance evidence.

# **Next lesson**

## **Lesson 012 — Space Complexity & Resource Accounting**

The canonical title has been confirmed from the updated DSA Engineering Master Roadmap.&#x20;

dsa-engineering-master-roadmap(1).md



Lesson 012 will move from time consumption to memory and resource consumption.

### **Upcoming technical coverage**

| Area                  | Topics                                                    |
| --------------------- | --------------------------------------------------------- |
| Space complexity      | Total, auxiliary, input and output space                  |
| Memory accounting     | Peak live memory versus cumulative allocation             |
| Memory representation | Stack, heap, references, objects and alignment            |
| Recursion             | Stack frames, recursion depth and stack overflow          |
| Allocation            | Temporary objects, copying and resizing                   |
| Data structures       | Contiguous arrays versus reference-based storage          |
| Arithmetic            | Arbitrary-precision integer storage                       |
| Runtime behavior      | Garbage collection and object lifetime                    |
| C#                    | Allocation counters, `Span<T>`, stack and heap allocation |
| Python                | `sys.getsizeof`, `tracemalloc`, object references         |
| Optimization          | In-place transformations versus copying                   |
| Engineering labs      | Banking transaction batch memory budgets                  |

### **Reusable Lesson 012 prompt**

Start Lesson 012 — Space Complexity & Resource Accounting.

Continue Phase 02 — Discrete Mathematics & Complexity Analysis.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Teach me in full technical detail, including total space complexity, auxiliary space, input and output space, peak live memory, cumulative allocation, stack and heap memory, recursion depth, stack frames, object headers, alignment, padding, references, boxing, contiguous versus reference-based storage, arbitrary-precision integer storage, temporary allocations, copying, in-place algorithms, garbage collection, object lifetime, memory fragmentation, allocation amplification and time-space trade-offs.

Include mathematical derivations, internal memory-layout diagrams, execution traces, correctness invariants, standalone C# and Python implementations, allocation counters, memory sampling adapters, GC.GetAllocatedBytesForCurrentThread, BenchmarkDotNet memory diagnostics, sys.getsizeof, tracemalloc, copy-versus-in-place experiments, deterministic software validation, actual memory measurements where executable and enterprise banking memory-capacity laboratories.

Distinguish logical space complexity, allocated bytes, retained memory, peak live memory, managed heap usage and process resident memory. Clearly distinguish measured evidence from theoretical estimates.

No cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

&#x20;Copy promptStart Lesson 012&#x20;
