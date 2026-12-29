# **Lesson 010 — Logarithms, Summations & Growth Rates**

**Phase 02 — Discrete Mathematics & Complexity Analysis**

I confirmed the canonical title and scope against our updated `dsa-engineering-master-roadmap(1).md`, dated December 28, 2026.

Lesson 010 is **Logarithms, Summations & Growth Rates**, rather than Counting, Combinatorics & Probability Foundations as tentatively proposed at the end of Lesson 009.

The updated roadmap also explicitly requires finite and infinite series, telescoping sums, harmonic numbers, generating functions as formal power series, coefficient extraction, combinatorial recurrences, exact convolution and synthetic banking batching laboratories. We will cover all of these topics.&#x20;

dsa-engineering-master-roadmap(1).md

dsa-engineering-master-roadmap(1).md



This lesson establishes the mathematical machinery needed to derive algorithmic complexity instead of simply memorizing complexity classes.

## **01 — Learning objectives and prerequisites**

### **1.1 Learning objectives**

By the end of this lesson, you should understand how to derive the computational cost of an algorithm directly from its control flow, mathematical structure and input representation.

| Knowledge area         | Engineering capability                                       |
| ---------------------- | ------------------------------------------------------------ |
| Exponents              | Model repeated multiplication and expanding search spaces    |
| Logarithms             | Analyze repeated halving and hierarchical structures         |
| Arithmetic sums        | Analyze dependent nested loops                               |
| Geometric sums         | Analyze recursive trees and exponentially changing workloads |
| Harmonic sums          | Analyze divisor enumeration and diminishing workloads        |
| Telescoping sums       | Simplify apparently expensive summations                     |
| Growth rates           | Compare algorithm scalability                                |
| Infinite series        | Understand convergence and bounded cumulative work           |
| Formal power series    | Encode discrete counting problems                            |
| Coefficient extraction | Retrieve exact combinatorial counts                          |
| Convolution            | Combine independent counting distributions                   |
| Recurrences            | Express computational work in terms of smaller subproblems   |
| Exact arithmetic       | Avoid overflow and floating-point counting errors            |
| Instrumentation        | Verify mathematical operation-count models                   |

### **1.2 Prerequisite knowledge**

This lesson builds on the conceptual foundations of Lessons 001–009.

| Previous knowledge                | Application in Lesson 010                                    |
| --------------------------------- | ------------------------------------------------------------ |
| Computational models              | Define what constitutes an operation                         |
| Pseudocode and control flow       | Translate loops into summations                              |
| Abstract data types               | Distinguish logical operations from physical implementations |
| Correctness and invariants        | Prove mathematical counting algorithms                       |
| Memory and numeric representation | Understand integer arithmetic costs                          |
| Experimental methodology          | Separate measured performance from theoretical complexity    |
| Discrete mathematics              | Manipulate finite sets, functions and sequences              |

No previous source code or cumulative project is required.

### **1.3 The central engineering question**

Consider these four algorithms:

```python
# Algorithm A
for i in range(n):
    work()
```

```python
# Algorithm B
for i in range(n):
    for j in range(i):
        work()
```

```python
# Algorithm C
while n > 0:
    work()
    n //= 2
```

```python
# Algorithm D
for i in range(1, n + 1):
    for j in range(0, n, i):
        work()
```

Their operation counts have very different mathematical structures.

| Algorithm | Mathematical model                    | Growth       |
| --------- | ------------------------------------- | ------------ |
| A         | \\(\sum\_{i=0}^{n-1}1\\)              | Linear       |
| B         | \\(\sum\_{i=0}^{n-1}i\\)              | Quadratic    |
| C         | Repeated integer halving              | Logarithmic  |
| D         | \\(\sum\_{i=1}^{n}\lceil n/i\rceil\\) | Linearithmic |

The objective is to understand why these growth rates arise, how to prove them and how to verify them experimentally.

## **02 — Fundamental concepts and terminology**

### **2.1 Mathematical vocabulary**

| Term                   | Meaning                                    | Example                       |
| ---------------------- | ------------------------------------------ | ----------------------------- |
| Sequence               | Ordered collection of terms                | \\(1,2,3,4,\ldots\\)          |
| Series                 | Sum of sequence terms                      | \\(1+2+3+4+\cdots\\)          |
| Arithmetic progression | Constant additive difference               | \\(2,5,8,11\\)                |
| Geometric progression  | Constant multiplicative ratio              | \\(2,4,8,16\\)                |
| Exponent               | Number describing a power                  | \\(2^8\\)                     |
| Logarithm              | Inverse of exponentiation                  | \\(\log_2 256=8\\)            |
| Polynomial             | Sum of nonnegative integer powers          | \\(3n^2+2n+1\\)               |
| Exponential            | Variable appears in the exponent           | \\(2^n\\)                     |
| Harmonic number        | Sum of reciprocal integers                 | \\(H_n=\sum\_{i=1}^n1/i\\)    |
| Recurrence             | Definition using smaller indexed terms     | \\(T(n)=T(n-1)+n\\)           |
| Generating function    | Series encoding a sequence as coefficients | \\(1+x+x^2+\cdots\\)          |
| Convolution            | Combination of coefficient sequences       | \\(c_k=\sum\_{i+j=k}a_ib_j\\) |

### **2.2 Input size versus numeric magnitude**

This distinction is essential for advanced algorithm analysis.

Suppose an algorithm receives the integer:

\\[ N=1,000,000 \\]

Its numeric magnitude is one million.

However, its binary representation requires only:

\\[ \lfloor\log_2 N\rfloor+1=20 \\]

bits.

An algorithm that performs \\(N\\) iterations therefore performs one million iterations on an integer encoded using only 20 bits.

If:

\\[ b=\lfloor\log_2 N\rfloor+1 \\]

then:

\\[ 2^{b-1}\le N<2^b \\]

Consequently:

\\[ \Theta(N)=\Theta(2^b) \\]

for positive integers when expressing the magnitude in terms of bit length.

An algorithm can be linear in numeric magnitude but exponential in encoded input length.

This distinction will become especially important when studying pseudopolynomial algorithms, knapsack, integer arithmetic and computational complexity classes.

### **2.3 Growth versus actual execution time**

Algorithmic growth describes how computational work changes as input increases.

Actual execution time also depends on:

- Processor architecture, cache locality and memory latency.
- Runtime implementation, JIT compilation and interpreter overhead.
- Branch prediction, allocation and garbage collection.
- Data distribution, concurrency and external I/O.

A mathematical operation count is not a wall-clock measurement.

For example:

\\[ T(n)=3n+5 \\]

might count abstract primitive operations, but it does not mean the algorithm takes \\(3n+5\\) nanoseconds.

### **2.4 Common growth families**

**1**

Constant

Direct array indexing

**log₂ n**

Logarithmic

Repeated halving, balanced tree lookup

**n**

Linear

Sequential scanning

**n log₂ n**

Linearithmic

Merge sort

**n²**

Quadratic

Pairwise comparisons

**n³**

Cubic

Naive matrix multiplication

**2ⁿ**

Exponential

Subset enumeration

**n!**

Factorial

Permutation enumeration

Illustrative growth ordering, not a quantitative chart. Formal comparisons follow below.

For sufficiently large \\(n\\), the ordering is:

\\[ 1\prec\log n\prec n\prec n\log n \prec n^2\prec n^3\prec2^n\prec n! \\]

Here, \\(f\prec g\\) means that \\(f(n)/g(n)\\) tends to zero as \\(n\\) tends to infinity.

## **03 — Mathematical foundations**

### **3.1 Exponentiation**

For a positive integer \\(k\\):

\\[ a^k=\underbrace{a\times a\times\cdots\times a}\_{k\text{ factors}} \\]

Important identities for positive bases include:

\\[ a^0=1 \\]

\\[ a^ma^n=a^{m+n} \\]

\\[ \frac{a^m}{a^n}=a^{m-n} \\]

\\[ (a^m)^n=a^{mn} \\]

\\[ a^{-n}=\frac1{a^n} \\]

Exponentiation appears throughout DSA.

A binary decision tree of depth \\(d\\) can have up to:

\\[ 2^d \\]

leaves.

A search space containing \\(n\\) independent binary choices contains:

\\[ 2^n \\]

possible assignments.

### **3.2 Logarithms**

The logarithm is the inverse operation of exponentiation.

\\[ \log_b x=y\iff b^y=x \\]

The real-valued definition requires:

\\[ b>0,\qquad b\ne1,\qquad x>0 \\]

Examples:

\\[ \log_2 8=3 \\]

\\[ \log_2 1024=10 \\]

\\[ \log\_{10}1000000=6 \\]

Common bases:

| Notation          | Base    | Application                       |
| ----------------- | ------- | --------------------------------- |
| \\(\log_2 n\\)    | 2       | Binary algorithms and bit lengths |
| \\(\ln n\\)       | \\(e\\) | Mathematical analysis             |
| \\(\log\_{10}n\\) | 10      | Decimal magnitude                 |
| \\(\log_b n\\)    | \\(b\\) | General branching structures      |

### **3.3 Logarithmic identities**

For positive \\(x,y\\) and a valid base:

\\[ \log_b(xy)=\log_bx+\log_by \\]

\\[ \log_b(x/y)=\log_bx-\log_by \\]

\\[ \log_b(x^k)=k\log_bx \\]

A common mistake is assuming:

\\[ \log_b(x+y)=\log_bx+\log_by \\]

This is generally false.

For example:

\\[ \log_2(4+4)=3 \\]

but:

\\[ \log_2 4+\log_2 4=4 \\]

### **3.4 Deriving the change-of-base formula**

Let:

\\[ y=\log_bx \\]

By definition:

\\[ b^y=x \\]

Take logarithms in another valid base \\(a\\):

\\[ \log_a(b^y)=\log_ax \\]

Apply the power identity:

\\[ y\log_ab=\log_ax \\]

Therefore:

\\[ \boxed{\log_bx=\frac{\log_ax}{\log_ab}} \\]

For fixed bases greater than one:

\\[ \log_a n=\Theta(\log_b n) \\]

Changing the logarithm base changes the result by a constant multiplicative factor.

However, the base matters when calculating exact tree heights, comparison counts or storage-page accesses.

### **3.5 Repeated halving**

Consider:

```python
while n > 0:
    n //= 2
```

After \\(k\\) iterations:

\\[ n_k=\left\lfloor\frac{n_0}{2^k}\right\rfloor \\]

Termination requires:

\\[ \left\lfloor\frac{n_0}{2^k}\right\rfloor=0 \\]

Equivalently:

\\[ 2^k>n_0 \\]

For \\(n_0\ge1\\), the smallest such integer is:

\\[ \boxed{k=\lfloor\log_2 n_0\rfloor+1} \\]

For \\(n_0=0\\), the iteration count is zero.

More generally, repeated division by an integer \\(b\ge2\\) until zero requires:

\\[ \lfloor\log_b n\rfloor+1 \\]

iterations for positive \\(n\\).

### **3.6 Floor and ceiling distinctions**

Consider three superficially similar loops.

| Loop                           | Exact iteration count for \\(n\ge1\\) |
| ------------------------------ | ------------------------------------- |
| Divide by 2 while \\(n>0\\)    | \\(\lfloor\log_2n\rfloor+1\\)         |
| Divide by 2 while \\(n>1\\)    | \\(\lfloor\log_2n\rfloor\\)           |
| Double from 1 while \\(i\<n\\) | \\(\lceil\log_2n\rceil\\)             |

For \\(n=9\\):

```plaintext
Halve until zero: 9 → 4 → 2 → 1 → 0
4 iterations

Halve until one:  9 → 4 → 2 → 1
3 iterations

Double until ≥ 9: 1 → 2 → 4 → 8 → 16
4 iterations
```

All three algorithms are logarithmic, but their exact counts differ.

### **3.7 Summation notation**

The notation:

\\[ \sum\_{i=a}^{b}f(i) \\]

means:

\\[ f(a)+f(a+1)+\cdots+f(b) \\]

An empty sum is defined as zero.

Useful identities:

\\[ \sum\_{i=1}^{n}c=cn \\]

\\[ \sum\_{i=1}^{n}cf(i) =c\sum\_{i=1}^{n}f(i) \\]

\\[ \sum\_{i=1}^{n}(f(i)+g(i)) =\sum\_{i=1}^{n}f(i)+\sum\_{i=1}^{n}g(i) \\]

These identities allow us to simplify computational cost expressions.

### **3.8 Arithmetic progression**

An arithmetic sequence has the form:

\\[ a_i=a+(i-1)d \\]

where:

- \\(a\\) is the first term.
- \\(d\\) is the common difference.
- \\(i\\) is the term index.

Its sum is:

\\[ \boxed{ S_n=\frac n2(2a+(n-1)d) } \\]

Equivalently:

\\[ S_n=\frac n2(a_1+a_n) \\]

### **3.9 Deriving the triangular-number formula**

Let:

\\[ S=1+2+3+\cdots+n \\]

Reverse the sequence:

\\[ S=n+(n-1)+(n-2)+\cdots+1 \\]

Add corresponding terms:

\\[ 2S=(n+1)+(n+1)+\cdots+(n+1) \\]

There are \\(n\\) terms.

Therefore:

\\[ 2S=n(n+1) \\]

\\[ \boxed{\sum\_{i=1}^{n}i=\frac{n(n+1)}2} \\]

This formula is fundamental to pairwise comparison algorithms.

### **3.10 Sums of powers**

Several frequently used identities are:

\\[ \sum\_{i=1}^{n}1=n \\]

\\[ \sum\_{i=1}^{n}i=\frac{n(n+1)}2 \\]

\\[ \sum\_{i=1}^{n}i^2 =\frac{n(n+1)(2n+1)}6 \\]

\\[ \sum\_{i=1}^{n}i^3 =\left(\frac{n(n+1)}2\right)^2 \\]

For any fixed real \\(p\ge0\\):

\\[ \sum\_{i=1}^{n}i^p=\Theta(n^{p+1}) \\]

An elementary proof uses upper and lower bounds.

Upper bound:

\\[ \sum\_{i=1}^{n}i^p\le n\cdot n^p=n^{p+1} \\]

Lower bound: consider only the last half of the terms.

\\[ \sum\_{i=1}^{n}i^p \ge \frac n2\left(\frac n2\right)^p \\]

up to integer rounding.

Thus:

\\[ \sum\_{i=1}^{n}i^p \ge\frac{n^{p+1}}{2^{p+1}} \\]

Both bounds differ only by constant factors.

### **3.11 Geometric progression**

A geometric sequence has the form:

\\[ a_i=ar^i \\]

where \\(r\\) is the common ratio.

The finite geometric sum is:

\\[ S_n=a+ar+ar^2+\cdots+ar^{n-1} \\]

Multiply by \\(r\\):

\\[ rS_n=ar+ar^2+\cdots+ar^n \\]

Subtract:

\\[ S_n-rS_n=a-ar^n \\]

Therefore:

\\[ \boxed{ S_n=a\frac{1-r^n}{1-r} } \\]

for \\(r\ne1\\).

For \\(r=1\\):

\\[ S_n=an \\]

A particularly important identity is:

\\[ \boxed{ 1+2+4+\cdots+2^k=2^{k+1}-1 } \\]

### **3.12 Geometrically shrinking workloads**

Consider:

\\[ n+\frac n2+\frac n4+\frac n8+\cdots \\]

Factor out \\(n\\):

\\[ n\left(1+\frac12+\frac14+\frac18+\cdots\right) \\]

The infinite geometric sum equals two.

Therefore:

\\[ n+\frac n2+\frac n4+\cdots=2n \\]

For finite integer-halving workloads:

\\[ n+\lfloor n/2\rfloor+\lfloor n/4\rfloor+\cdots<2n \\]

This explains why some algorithms contain logarithmically many stages but perform only linear total work.

### **3.13 Infinite series and convergence**

An infinite series is defined through the limit of its partial sums.

\\[ \sum\_{i=0}^{\infty}a_i = \lim\_{k\to\infty}\sum\_{i=0}^{k}a_i \\]

The series converges if this limit exists as a finite real number.

For a geometric series:

\\[ \sum\_{i=0}^{\infty}ar^i =\frac a{1-r} \\]

when:

\\[ |r|<1 \\]

For a nonzero \\(a\\), the geometric series diverges when \\(|r|\ge1\\).

### **Geometric partial sums approaching 2**

Partial sumLimit

0.91.21.51.82.101234567

An infinite mathematical series can provide a finite upper bound on the total work of a terminating algorithm.

### **3.14 Telescoping sums**

A telescoping sum contains terms that cancel.

Consider:

\\[ \sum\_{i=1}^{n}(a_i-a\_{i+1}) \\]

Expanding:

\\[ (a_1-a_2)+(a_2-a_3)+\cdots+(a_n-a\_{n+1}) \\]

All intermediate terms cancel.

Therefore:

\\[ \boxed{ \sum\_{i=1}^{n}(a_i-a\_{i+1}) =a_1-a\_{n+1} } \\]

Example:

\\[ \frac1{i(i+1)} =\frac1i-\frac1{i+1} \\]

Consequently:

\\[ \sum\_{i=1}^{n}\frac1{i(i+1)} =1-\frac1{n+1} \\]

The infinite series converges to one.

Telescoping sums will also appear in amortized analysis, particularly when analyzing potential-function differences.

### **3.15 Harmonic numbers**

The \\(n\\)-th harmonic number is:

\\[ H_n=\sum\_{i=1}^{n}\frac1i \\]

For example:

\\[ H_4=1+\frac12+\frac13+\frac14 =\frac{25}{12} \\]

Although the individual terms approach zero, the infinite harmonic series diverges.

A useful asymptotic approximation is:

\\[ H_n=\ln n+\gamma+O(1/n) \\]

where:

\\[ \gamma\approx0.5772156649 \\]

is the Euler–Mascheroni constant.

### **3.16 Deriving harmonic bounds**

The function:

\\[ f(x)=\frac1x \\]

is positive and decreasing for \\(x>0\\).

Using integral comparisons:

\\[ \int_1^{n+1}\frac{dx}{x} \le H_n \\]

and:

\\[ H_n\le1+\int_1^n\frac{dx}{x} \\]

Therefore:

\\[ \boxed{ \ln(n+1)\le H_n\le1+\ln n } \\]

Consequently:

\\[ H_n=\Theta(\log n) \\]

### **3.17 Harmonic growth in nested loops**

Consider:

```python
for i in range(1, n + 1):
    for j in range(i, n + 1, i):
        work()
```

The inner loop executes:

\\[ \left\lfloor\frac ni\right\rfloor \\]

times.

The total count is:

\\[ D(n)=\sum\_{i=1}^{n}\left\lfloor\frac ni\right\rfloor \\]

Because:

\\[ x-1<\lfloor x\rfloor\le x \\]

we obtain:

\\[ nH_n-n\<D(n)\le nH_n \\]

Since \\(H_n=\Theta(\log n)\\):

\\[ \boxed{D(n)=\Theta(n\log n)} \\]

This summation counts ordered positive-integer pairs \\((i,j)\\) satisfying:

\\[ ij\le n \\]

It also equals the cumulative divisor count:

\\[ D(n)=\sum\_{k=1}^{n}\tau(k) \\]

where \\(\tau(k)\\) is the number of positive divisors of \\(k\\).

### **3.18 Comparing polynomial and exponential growth**

A polynomial has a fixed exponent:

\\[ n^k \\]

An exponential has a fixed base greater than one and a growing exponent:

\\[ a^n \\]

For any fixed \\(k>0\\) and \\(a>1\\):

\\[ \lim\_{n\to\infty}\frac{n^k}{a^n}=0 \\]

One proof uses logarithms.

\\[ \ln\left(\frac{n^k}{a^n}\right) =k\ln n-n\ln a \\]

Since:

\\[ \frac{\ln n}{n}\to0 \\]

the negative linear term eventually dominates.

Therefore:

\\[ k\ln n-n\ln a\to-\infty \\]

and:

\\[ \frac{n^k}{a^n}\to0 \\]

This explains why even high-degree polynomial algorithms eventually scale better than exponential algorithms.

It does not imply that every polynomial algorithm is practical.

### **3.19 Growth families beyond the basic classes**

| Growth family      | Example           |
| ------------------ | ----------------- |
| Polylogarithmic    | \\((\log n)^3\\)  |
| Sublinear          | \\(\sqrt n\\)     |
| Linear             | \\(n\\)           |
| Linearithmic       | \\(n\log n\\)     |
| Polynomial         | \\(n^5\\)         |
| Quasipolynomial    | \\(n^{\log n}\\)  |
| Subexponential     | \\(2^{\sqrt n}\\) |
| Exponential        | \\(3^n\\)         |
| Factorial          | \\(n!\\)          |
| Double exponential | \\(2^{2^n}\\)     |

The formal definitions of complexity bounds will be developed in Lesson 011.

### **3.20 Formal power series**

A formal power series is an algebraic representation of a sequence:

\\[ A(x)=\sum\_{n=0}^{\infty}a_nx^n \\]

For example, the sequence:

\\[ 1,1,1,1,\ldots \\]

is represented by:

\\[ A(x)=1+x+x^2+x^3+\cdots \\]

As a formal series:

\\[ (1-x)A(x)=1 \\]

Therefore:

\\[ A(x)=\frac1{1-x} \\]

The important distinction is that \\(x\\) is a formal symbol.

We do not need to substitute a real number for \\(x\\), and we do not need an analytic convergence argument to manipulate its coefficients.

### **3.21 Coefficient extraction**

The notation:

\\[ [x^k]A(x) \\]

means the coefficient of \\(x^k\\) in \\(A(x)\\).

For:

\\[ A(x)=2+3x+5x^2+7x^3 \\]

we have:

\\[ [x^0]A(x)=2 \\]

\\[ [x^2]A(x)=5 \\]

\\[ [x^5]A(x)=0 \\]

Generating functions encode counting information into coefficients.

### **3.22 Multiplication and convolution**

Let:

\\[ A(x)=\sum\_{i\ge0}a_ix^i \\]

and:

\\[ B(x)=\sum\_{j\ge0}b_jx^j \\]

Their product is:

\\[ A(x)B(x) =\sum\_{i,j\ge0}a_ib_jx^{i+j} \\]

Collecting terms with the same degree gives:

\\[ C(x)=\sum\_{k\ge0}c_kx^k \\]

where:

\\[ \boxed{ c_k=\sum\_{i=0}^{k}a_ib\_{k-i} } \\]

This operation is called discrete convolution.

For a fixed \\(k\\), only finitely many pairs contribute to its coefficient. This is why formal power-series multiplication does not require analytic convergence.

### **3.23 Combinatorial interpretation**

Suppose \\(a_i\\) counts the ways to construct an object of size \\(i\\), and \\(b_j\\) counts the ways to construct a second object of size \\(j\\).

If the choices are independent and the total size is additive:

\\[ k=i+j \\]

then:

\\[ a_ib_j \\]

counts the combinations of the two object types with those sizes.

Summing over every valid split gives:

\\[ c_k=\sum\_{i+j=k}a_ib_j \\]

This is the mathematical basis of many counting dynamic-programming algorithms.

### **3.24 Generating functions and combinatorial recurrences**

Consider the Fibonacci recurrence:

\\[ F_0=0,\qquad F_1=1 \\]

\\[ F_n=F\_{n-1}+F\_{n-2} \\]

Define:

\\[ F(x)=\sum\_{n\ge0}F_nx^n \\]

Multiplying by \\(x\\) and \\(x^2\\):

\\[ F(x)-xF(x)-x^2F(x)=x \\]

Therefore:

\\[ \boxed{ F(x)=\frac{x}{1-x-x^2} } \\]

The recurrence is encoded into a rational formal generating function.

A similar method can count ordered arrangements of batches of size one or two.

Let:

\\[ W_0=1,\qquad W_1=1 \\]

and:

\\[ W_n=W\_{n-1}+W\_{n-2} \\]

Then:

\\[ W(x)=\frac1{1-x-x^2} \\]

and:

\\[ W_n=F\_{n+1} \\]

We will implement and independently validate this counting model later in the lesson.

## **04 — Internal architecture and memory layout**

### **4.1 From source code to mathematical cost**

The cost-analysis pipeline is:

**Source algorithm**

Loops, branches, recursive calls and data access

**Computational model**

Define the primitive operations being counted

**Execution trace**

Identify iteration counts and state transitions

**Mathematical expression**

Construct summations, logarithms or recurrences

**Simplification**

Derive exact formulas and asymptotic bounds

**Instrumentation**

Verify counts against deterministic execution

**Performance measurement**

Measure actual runtime separately

The mathematical expression should be derived before using a timer.

Otherwise, measured performance may be interpreted incorrectly.

### **4.2 Abstract loop machine**

Consider:

```csharp
long count = 0;

for (int i = 0; i < n; i++)
{
    count++;
}
```

The abstract machine maintains:

```plaintext
Loop state
├── n      : input bound
├── i      : current iteration
├── count  : completed work operations
└── pc     : current control-flow position
```

For \\(n\ge0\\):

| Operation             | Count     |
| --------------------- | --------- |
| Initialization of `i` | 1         |
| Condition evaluation  | \\(n+1\\) |
| Increment of `i`      | \\(n\\)   |
| Increment of `count`  | \\(n\\)   |

If every listed operation has unit cost, excluding initialization of `count`:

\\[ T(n)=3n+2 \\]

If only loop-body executions are counted:

\\[ W(n)=n \\]

Both are valid models, provided the counted operation is explicitly defined.

### **4.3 Nested-loop control flow**

Initialize i = 0i below n?Return countInitialize j = 0j below i?Increment work counterIncrement jIncrement iNoYesYesNo

The inner-loop bound depends on the outer-loop state.

Therefore, multiplying the maximum bounds gives only an upper bound:

\\[ W(n)\le n^2 \\]

The exact count requires summation:

\\[ W(n)=\sum\_{i=0}^{n-1}i \\]

\\[ W(n)=\frac{n(n-1)}2 \\]

### **4.4 Fixed-width integer representation**

In C#:

```csharp
long n = 1_000_000;
```

A `long` represents a signed 64-bit integer.

Its maximum value is:

\\[ 2^{63}-1 =9,223,372,036,854,775,807 \\]

An exact formula may overflow even when its final mathematical result fits the type.

For example:

```csharp
long result = n * (n + 1) / 2;
```

The multiplication occurs before the division.

If the intermediate product exceeds `long.MaxValue`, the computation can overflow.

Using `BigInteger` before multiplication avoids this problem.

```csharp
BigInteger result =
    (BigInteger)n * ((BigInteger)n + 1) / 2;
```

Casting after multiplication is too late.

### **4.5 Arbitrary-precision integer representation**

Large integers can be represented as multiple machine-sized digits.

For a representation base \\(B\\):

\\[ N=s\sum\_{i=0}^{L-1}d_iB^i \\]

The number of digits grows logarithmically with the numeric magnitude.

Consequently, arbitrary-precision addition and multiplication are not necessarily constant-time operations.

This matters when analyzing formulas that return very large results, such as:

\\[ 2^n,\qquad n!,\qquad F_n \\]

### **4.6 Formal power-series memory representation**

A truncated polynomial:

\\[ A(x)=1+2x+3x^2 \\]

can be represented as:

```plaintext
Index:        0     1     2
Coefficient: [1]   [2]   [3]
Degree:       x⁰    x¹    x²
```

The array index is the exponent.

The stored value is the coefficient.

For a maximum retained degree \\(K\\):

```plaintext
Coefficient array
├── coefficient[0]
├── coefficient[1]
├── ...
└── coefficient[K]
```

The representation contains \\(K+1\\) coefficient slots.

In Python, a list stores references to integer objects. In C#, a `BigInteger[]` stores `BigInteger` values, which may reference additional backing storage for large magnitudes.

Thus the logical coefficient count is not the same as the total physical byte count.

### **4.7 Convolution data flow**

Let:

\\[ A=[1,2,3] \\]

\\[ B=[4,5] \\]

Each pair of coefficients contributes to index \\(i+j\\).

The resulting polynomial is:

\\[ 4+13x+22x^2+15x^3 \\]

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Linear loop**

```python
for i in range(n):
    count += 1
```

Mathematical model:

\\[ W(n)=\sum\_{i=0}^{n-1}1=n \\]

Every additional input element contributes one additional work operation.

### **5.2 Independent nested loops**

```python
for i in range(n):
    for j in range(n):
        count += 1
```

\\[ W(n)=\sum\_{i=0}^{n-1} \sum\_{j=0}^{n-1}1 \\]

\\[ W(n)=\sum\_{i=0}^{n-1}n=n^2 \\]

### **5.3 Dependent nested loops**

```python
for i in range(n):
    for j in range(i):
        count += 1
```

\\[ W(n)=0+1+2+\cdots+(n-1) \\]

\\[ \boxed{W(n)=\frac{n(n-1)}2} \\]

This is also the number of unordered pairs of distinct elements:

\\[ \binom n2 \\]

### **5.4 Interactive nested-loop visualization**

IndependentDependent

Input size n = 6

Executed body operations

# **15**

Exact formula\\(\frac{n(n-1)}{2}\\)

Blue cells represent executed loop-body operations.

Both algorithms have quadratic growth, even though the dependent version performs approximately half as many body operations.

### **5.5 Logarithmic loop**

```python
while n > 0:
    count += 1
    n //= 2
```

For \\(n=32\\):

k = 0

32

k = 1

16

k = 2

8

k = 3

4

k = 4

2

k = 5

1

k = 6

0

Six divisions are required to reduce 32 to zero.

The exact count is:

\\[ \lfloor\log_2 32\rfloor+1=6 \\]

### **5.6 Logarithmic stages with linear total work**

```python
m = n

while m > 0:
    for i in range(m):
        count += 1

    m //= 2
```

The outer loop is logarithmic.

However, the inner workload shrinks geometrically.

\\[ W(n)=\sum\_{k\ge0}\left\lfloor\frac n{2^k}\right\rfloor \\]

The sum satisfies:

\\[ n\le W(n)<2n \\]

Therefore:

\\[ W(n)=\Theta(n) \\]

It would be incorrect to conclude that the algorithm is necessarily \\(\Theta(n\log n)\\) simply because it contains a linear loop inside a logarithmic loop.

### **5.7 Exact halving-work identity**

A stronger identity exists:

\\[ \boxed{ \sum\_{k\ge0}\left\lfloor\frac n{2^k}\right\rfloor =2n-\operatorname{popcount}(n) } \\]

Here, \\(\operatorname{popcount}(n)\\) counts the one-bits in the binary representation of \\(n\\).

For:

\\[ n=13=(1101)\_2 \\]

we obtain:

\\[ 13+6+3+1=23 \\]

and:

\\[ 2(13)-3=23 \\]

This identity connects geometric summations with binary representation.

### **5.8 Linearithmic nested loops**

```python
for i in range(n):
    m = n

    while m > 0:
        count += 1
        m //= 2
```

Unlike the previous example, every outer iteration repeats the complete logarithmic process.

\\[ W(n)=n(\lfloor\log_2n\rfloor+1) \\]

Therefore:

\\[ W(n)=\Theta(n\log n) \\]

### **5.9 Recursive expansion and geometric growth**

Consider:

```python
def visit(depth):
    if depth == 0:
        return

    visit(depth - 1)
    visit(depth - 1)
```

The total number of function calls, including base cases, is:

\\[ C(d)=1+2C(d-1) \\]

with:

\\[ C(0)=1 \\]

| Level | Calls |
| ----- | ----- |
| 0     | 1     |
| 1     | 2     |
| 2     | 4     |
| 3     | 8     |

The total number of calls is:

\\[ C(d)=\sum\_{k=0}^{d}2^k \\]

\\[ \boxed{C(d)=2^{d+1}-1} \\]

The total work is exponential in depth, while the maximum simultaneous recursion depth is linear in depth.

Time complexity and auxiliary space complexity are different properties.

### **5.10 Recursive divide-and-conquer with linear work per level**

Consider the recurrence:

\\[ T(n)=2T(n/2)+n \\]

for powers of two, with \\(T(1)=1\\).

Level 0

n

n

Level 1

n/2

n/2

n

Level 2

n/4

n/4

n/4

n/4

n

Level 3

n/8

n/8

n/8

n/8

n/8

n/8

n/8

n/8

n

Every level performs total work n, despite increasing numbers of subproblems.

There are:

\\[ \log_2n+1 \\]

levels.

Thus:

\\[ T(n)=n(\log_2n+1) \\]

and:

\\[ T(n)=\Theta(n\log n) \\]

This is the mathematical pattern behind merge sort and many divide-and-conquer algorithms.

## **06 — Step-by-step worked examples**

### **6.1 Exact operation counts for n = 8**

| Algorithm                    | Expanded calculation    | Operations |
| ---------------------------- | ----------------------- | ---------- |
| Linear                       | \\(1+1+\cdots+1\\)      | 8          |
| Square nested loop           | \\(8\times8\\)          | 64         |
| Triangular loop              | \\(0+1+\cdots+7\\)      | 28         |
| Halving to zero              | \\(8\to4\to2\to1\to0\\) | 4          |
| Geometrically shrinking scan | \\(8+4+2+1\\)           | 15         |
| Linear × halving             | \\(8\times4\\)          | 32         |
| Divisor enumeration          | \\(8+4+2+2+1+1+1+1\\)   | 20         |

### **6.2 Interactive growth-rate calculator**

Input size: 16

Constant

1

Halving iterations

5

Linear

16

Linear × halving

80

Quadratic

256

Cubic

4,096

Exponential

65,536

Factorial

20,922,789,888,000

Bars use logarithmic scaling. Counts are mathematical values, not measured runtime.

### **6.3 Comparison at powers of two**

| n     | \\(\log_2n\\) | \\(n\\) | \\(n\log_2n\\) | \\(n^2\\) | \\(n^3\\)     |
| ----- | ------------- | ------- | -------------- | --------- | ------------- |
| 8     | 3             | 8       | 24             | 64        | 512           |
| 16    | 4             | 16      | 64             | 256       | 4,096         |
| 32    | 5             | 32      | 160            | 1,024     | 32,768        |
| 64    | 6             | 64      | 384            | 4,096     | 262,144       |
| 128   | 7             | 128     | 896            | 16,384    | 2,097,152     |
| 256   | 8             | 256     | 2,048          | 65,536    | 16,777,216    |
| 1,024 | 10            | 1,024   | 10,240         | 1,048,576 | 1,073,741,824 |

The doubling factors are:

| Growth function       | \\(f(2n)/f(n)\\)  |
| --------------------- | ----------------- |
| Constant              | 1                 |
| Logarithmic           | \\(1+1/\log_2n\\) |
| Linear                | 2                 |
| Linearithmic          | \\(2+2/\log_2n\\) |
| Quadratic             | 4                 |
| Cubic                 | 8                 |
| Exponential \\(2^n\\) | \\(2^n\\)         |

### **6.4 Exponential growth and theoretical execution time**

Assume an idealized machine performs exactly one billion counted operations per second.

| n  | \\(2^n\\) operations                  | Hypothetical time  |
| -- | ------------------------------------- | ------------------ |
| 20 | 1,048,576                             | 1.05 ms            |
| 30 | 1,073,741,824                         | 1.07 seconds       |
| 40 | 1,099,511,627,776                     | 18.3 minutes       |
| 50 | 1,125,899,906,842,624                 | 13.0 days          |
| 60 | 1,152,921,504,606,846,976             | 36.5 years         |
| 80 | Approximately \\(1.21\times10^{24}\\) | 38.3 million years |

These are analytical estimates under an assumed constant operation rate, not benchmark measurements.

### **6.5 Harmonic-loop trace for n = 12**

Consider:

```python
for i in range(1, 13):
    for j in range(i, 13, i):
        count += 1
```

| i         | Values of j        | Operations |
| --------- | ------------------ | ---------- |
| 1         | 1, 2, …, 12        | 12         |
| 2         | 2, 4, 6, 8, 10, 12 | 6          |
| 3         | 3, 6, 9, 12        | 4          |
| 4         | 4, 8, 12           | 3          |
| 5         | 5, 10              | 2          |
| 6         | 6, 12              | 2          |
| 7–12      | One multiple each  | 6          |
| **Total** |                    | **35**     |

Thus:

\\[ D(12)=35 \\]

### **6.6 Worked convolution example**

Let:

\\[ A(x)=1+2x+3x^2 \\]

\\[ B(x)=4+5x \\]

The coefficients are calculated as follows:

| Degree | Calculation     | Coefficient |
| ------ | --------------- | ----------- |
| 0      | \\(1(4)\\)      | 4           |
| 1      | \\(1(5)+2(4)\\) | 13          |
| 2      | \\(2(5)+3(4)\\) | 22          |
| 3      | \\(3(5)\\)      | 15          |

Therefore:

\\[ A(x)B(x)=4+13x+22x^2+15x^3 \\]

### **6.7 Truncated convolution**

Suppose we need only coefficients through degree two.

Then:

\\[ A(x)B(x)\bmod x^3 =4+13x+22x^2 \\]

The degree-three contribution is unnecessary.

Because all degrees are nonnegative, discarded higher-degree terms cannot later contribute to a lower degree through ordinary multiplication.

This property is essential to bounded counting algorithms.

### **6.8 Banking batch arrangements**

Suppose a synthetic settlement processor supports batches containing either one or two transactions.

We count ordered batch-size arrangements for four transactions.

```plaintext
1 + 1 + 1 + 1
1 + 1 + 2
1 + 2 + 1
2 + 1 + 1
2 + 2
```

There are five arrangements.

Let:

\\[ W_n=\text{number of ordered batch arrangements for }n \\]

The first batch contains either one or two transactions.

Therefore:

\\[ W_n=W\_{n-1}+W\_{n-2} \\]

with:

\\[ W_0=1,\qquad W_1=1 \\]

The sequence is:

| Transactions | Arrangements |
| ------------ | ------------ |
| 0            | 1            |
| 1            | 1            |
| 2            | 2            |
| 3            | 3            |
| 4            | 5            |
| 5            | 8            |
| 6            | 13           |
| 7            | 21           |
| 8            | 34           |

The generating function is:

\\[ W(x)=\frac1{1-x-x^2} \\]

This is a counting model, not a recommendation that a real banking system should use these batch sizes.

## **07 — Correctness proofs and invariants**

### **7.1 Correctness of the linear counting model**

Consider:

```python
count = 0

for i in range(n):
    count += 1
```

Precondition:

\\[ n\in\mathbb Z\_{\ge0} \\]

Postcondition:

\\[ count=n \\]

Loop invariant:

\\[ count=i \\]

at the beginning of iteration \\(i\\).

**Initialization**

Before the first iteration:

\\[ i=0,\qquad count=0 \\]

The invariant holds.

**Maintenance**

Assume:

\\[ count=i \\]

After executing the body:

\\[ count'=count+1=i+1 \\]

The invariant remains true for the next iteration.

**Termination**

The loop terminates after \\(n\\) iterations.

Therefore:

\\[ count=n \\]

The counting model is correct.

### **7.2 Correctness of the triangular counting model**

Consider:

```python
count = 0

for i in range(n):
    for j in range(i):
        count += 1
```

The outer-loop invariant is:

\\[ count=\frac{i(i-1)}2 \\]

At the beginning of inner iteration \\(j\\):

\\[ count=\frac{i(i-1)}2+j \\]

After completing the inner loop:

\\[ count=\frac{i(i-1)}2+i \\]

Simplify:

\\[ count=\frac{i(i+1)}2 \\]

This is precisely the required invariant for outer iteration \\(i+1\\):

\\[ \frac{(i+1)((i+1)-1)}2 \\]

At termination:

\\[ i=n \\]

Therefore:

\\[ \boxed{count=\frac{n(n-1)}2} \\]

### **7.3 Inductive proof of the arithmetic sum**

We prove:

\\[ \sum\_{i=1}^{n}i=\frac{n(n+1)}2 \\]

**Base case:**

For \\(n=0\\):

\\[ 0=\frac{0(0+1)}2 \\]

**Inductive hypothesis:**

Assume:

\\[ \sum\_{i=1}^{k}i=\frac{k(k+1)}2 \\]

**Inductive step:**

\\[ \sum\_{i=1}^{k+1}i =\frac{k(k+1)}2+(k+1) \\]

Factor:

\\[ =\frac{(k+1)(k+2)}2 \\]

This is the required formula for \\(k+1\\).

Therefore, the identity holds for every nonnegative integer \\(n\\).

### **7.4 Correctness and termination of repeated halving**

Consider:

```python
m = n
count = 0

while m > 0:
    m //= 2
    count += 1
```

The invariant is:

\\[ m=\left\lfloor\frac n{2^{count}}\right\rfloor \\]

Initialization follows from:

\\[ m=n=\left\lfloor\frac n{2^0}\right\rfloor \\]

Maintenance follows from the integer-division identity:

\\[ \left\lfloor \frac{\lfloor n/2^k\rfloor}{2} \right\rfloor = \left\lfloor\frac n{2^{k+1}}\right\rfloor \\]

For termination, choose the ranking function:

\\[ V(m)=m \\]

Whenever \\(m>0\\):

\\[ 0\le\lfloor m/2\rfloor\<m \\]

The ranking function strictly decreases over the nonnegative integers.

Therefore, the loop terminates.

At termination:

\\[ \left\lfloor\frac n{2^{count}}\right\rfloor=0 \\]

For positive \\(n\\), this gives:

\\[ count=\lfloor\log_2n\rfloor+1 \\]

### **7.5 Proof of the binary halving-work identity**

We want to prove:

\\[ \sum\_{k\ge0}\left\lfloor\frac n{2^k}\right\rfloor =2n-\operatorname{popcount}(n) \\]

Represent \\(n\\) in binary:

\\[ n=\sum\_{j=0}^{L-1}b_j2^j \\]

where:

\\[ b_j\in\\{0,1\\} \\]

Dividing by \\(2^k\\) and taking the floor removes the lowest \\(k\\) bits:

\\[ \left\lfloor\frac n{2^k}\right\rfloor =\sum\_{j=k}^{L-1}b_j2^{j-k} \\]

Sum over \\(k\\):

\\[ S=\sum\_{k=0}^{L-1} \sum\_{j=k}^{L-1}b_j2^{j-k} \\]

Reverse the summation order:

\\[ S=\sum\_{j=0}^{L-1}b_j \sum\_{k=0}^{j}2^{j-k} \\]

The inner geometric sum is:

\\[ \sum\_{k=0}^{j}2^{j-k}=2^{j+1}-1 \\]

Therefore:

\\[ S=\sum\_{j=0}^{L-1}b_j(2^{j+1}-1) \\]

\\[ =2\sum\_{j=0}^{L-1}b_j2^j -\sum\_{j=0}^{L-1}b_j \\]

Hence:

\\[ \boxed{S=2n-\operatorname{popcount}(n)} \\]

This is an exact identity, not merely an asymptotic bound.

### **7.6 Proof of harmonic-series divergence without calculus**

Partition the harmonic series into groups:

\\[ 1+\frac12+ \left(\frac13+\frac14\right)+ \left(\frac15+\cdots+\frac18\right)+\cdots \\]

Each group after the initial term contains twice as many elements as the previous group.

For the group ending at \\(2^k\\):

- There are \\(2^{k-1}\\) terms.
- Every term is at least \\(1/2^k\\).

Therefore, each group contributes at least:

\\[ 2^{k-1}\frac1{2^k}=\frac12 \\]

Consequently:

\\[ H\_{2^m}\ge1+\frac m2 \\]

As \\(m\\) grows without bound, so does \\(H\_{2^m}\\).

Therefore, the harmonic series diverges.

This proof also provides a discrete explanation of logarithmic harmonic growth.

### **7.7 Correctness of truncated convolution**

Let:

\\[ A=(a_0,\ldots,a\_{p-1}) \\]

\\[ B=(b_0,\ldots,b\_{q-1}) \\]

We want to compute:

\\[ c_k=\sum\_{i+j=k}a_ib_j \\]

for every:

\\[ 0\le k\le K \\]

The algorithm initializes all output coefficients to zero.

It then visits each valid pair \\((i,j)\\) satisfying:

\\[ i+j\le K \\]

and performs:

\\[ c\_{i+j}\leftarrow c\_{i+j}+a_ib_j \\]

The invariant is:

> Each output coefficient equals the sum of contributions from exactly the coefficient pairs processed so far that have the corresponding total degree.

Initialization holds because no pairs have been processed and every output coefficient is zero.

Each iteration adds exactly one valid contribution.

At termination, every valid pair has been processed exactly once.

Therefore:

\\[ c_k=\sum\_{i+j=k}a_ib_j \\]

for every retained degree.

### **7.8 Why truncation is mathematically safe**

Define:

\\[ \operatorname{trunc}\_K(A) =\sum\_{i=0}^{K}a_ix^i \\]

For ordinary formal power series with nonnegative exponents:

\\[ \operatorname{trunc}\_K(AB) = \operatorname{trunc}\_K \left( \operatorname{trunc}\_K(A) \operatorname{trunc}\_K(B) \right) \\]

Any discarded term has degree greater than \\(K\\).

Multiplying it by another term of nonnegative degree cannot reduce its degree.

Therefore, it cannot affect a retained coefficient.

This reasoning would not generally apply to representations allowing negative exponents.

### **7.9 Correctness of the batching recurrence**

Let \\(W_n\\) count ordered compositions of \\(n\\) using parts one and two.

For \\(n\ge2\\), partition all valid compositions into two disjoint sets:

- Compositions beginning with one.
- Compositions beginning with two.

Removing the first part gives a bijection between the first category and compositions of \\(n-1\\).

Similarly, removing the first part from the second category gives a bijection with compositions of \\(n-2\\).

Thus:

\\[ W_n=W\_{n-1}+W\_{n-2} \\]

The base cases are:

\\[ W_0=1 \\]

because there is one empty composition, and:

\\[ W_1=1 \\]

because the only composition is \\((1)\\).

This proves the recurrence by combinatorial decomposition.

### **7.10 Counterexamples to common analysis errors**

| Incorrect assumption                                                     | Counterexample                                                                 |
| ------------------------------------------------------------------------ | ------------------------------------------------------------------------------ |
| Every nested loop is quadratic                                           | An inner loop that always runs five times gives linear work                    |
| Every halving algorithm is logarithmic                                   | Scanning the remaining elements at every halving stage gives linear total work |
| Every recursive algorithm is exponential                                 | Binary search makes one recursive call per level                               |
| A logarithm can distribute over addition                                 | \\(\log_2(4+4)\ne\log_24+\log_24\\)                                            |
| Terms approaching zero imply convergence                                 | The harmonic series                                                            |
| A constant number of arithmetic operations means constant bit complexity | Multiplication of arbitrary-precision integers                                 |
| Polynomial algorithms are always practical                               | An algorithm requiring \\(n^{20}\\) operations                                 |
| Faster benchmarks prove better asymptotic complexity                     | Constant factors can dominate small inputs                                     |

## **08 — Time and space complexity**

### **8.1 Exact operation-count summary**

We count loop-body work operations, not machine instructions.

| Algorithm                    | Exact count                             | Growth                |
| ---------------------------- | --------------------------------------- | --------------------- |
| Linear scan                  | \\(n\\)                                 | \\(\Theta(n)\\)       |
| Square nested loops          | \\(n^2\\)                               | \\(\Theta(n^2)\\)     |
| Triangular loops             | \\(n(n-1)/2\\)                          | \\(\Theta(n^2)\\)     |
| Halving to zero              | \\(\lfloor\log_2n\rfloor+1\\)           | \\(\Theta(\log n)\\)  |
| Geometrically shrinking scan | \\(2n-\operatorname{popcount}(n)\\)     | \\(\Theta(n)\\)       |
| Linear × halving             | \\(n(\lfloor\log_2n\rfloor+1)\\)        | \\(\Theta(n\log n)\\) |
| Divisor enumeration          | \\(\sum\_{i=1}^{n}\lfloor n/i\rfloor\\) | \\(\Theta(n\log n)\\) |
| Full binary recursion        | \\(2^{d+1}-1\\)                         | \\(\Theta(2^d)\\)     |

Logarithmic formulas in this table assume positive input. The implemented count functions return zero for empty workloads.

### **8.2 Convolution complexity**

Let:

\\[ p=|A|,\qquad q=|B| \\]

Full direct convolution processes:

\\[ pq \\]

coefficient pairs.

Under a unit-cost arithmetic model:

\\[ T(p,q)=\Theta(pq) \\]

For nonempty inputs, the full output contains:

\\[ p+q-1 \\]

coefficients.

For truncated convolution through degree \\(K\\), the exact number of multiply-accumulate operations is:

\\[ M(p,q,K)= \sum\_{i=0}^{\min(p-1,K)} \min(q,K-i+1) \\]

When both input sequences contain at least \\(K+1\\) coefficients:

\\[ M=\sum\_{i=0}^{K}(K-i+1) \\]

Therefore:

\\[ \boxed{M=\frac{(K+1)(K+2)}2} \\]

The kernel requires:

\\[ \Theta(K^2) \\]

arithmetic operations in that dense case.

Output storage requires:

\\[ \Theta(K+1) \\]

coefficient slots.

### **8.3 Arithmetic complexity versus bit complexity**

Suppose every input coefficient satisfies:

\\[ |a_i|<2^B,\qquad |b_j|<2^B \\]

A product requires at most approximately \\(2B\\) magnitude bits.

A coefficient may accumulate up to:

\\[ r=\min(p,q,K+1) \\]

products.

Its magnitude is bounded by:

\\[ |c_k|\<r2^{2B} \\]

Therefore, a sufficient magnitude-bit bound is:

\\[ 2B+\lceil\log_2r\rceil \\]

The actual arithmetic cost depends on the integer representation and multiplication algorithm.

If \\(M(B)\\) denotes the cost of multiplying two \\(B\\)-bit integers, a useful upper-bound model for direct convolution is:

\\[ O\left( pq\left(M(B)+B+\log r\right) \right) \\]

for nonempty inputs.

The simpler \\(\Theta(pq)\\) statement counts arithmetic operations rather than individual bit operations.

### **8.4 Fibonacci and batching recurrence complexity**

The iterative recurrence:

```python
a, b = 1, 1

for i in range(2, n + 1):
    a, b = b, a + b
```

performs a linear number of additions.

Under unit-cost arithmetic:

\\[ T(n)=\Theta(n) \\]

It retains a constant number of integer values.

However:

\\[ W_n=F\_{n+1} \\]

and Fibonacci numbers grow exponentially in numeric magnitude.

Using Binet's formula:

\\[ F_n=\frac{\varphi^n-\psi^n}{\sqrt5} \\]

where:

\\[ \varphi=\frac{1+\sqrt5}{2} \\]

we obtain:

\\[ \log_2F_n=\Theta(n) \\]

Therefore, the result itself requires \\(\Theta(n)\\) bits.

With conventional linear-cost arbitrary-precision addition, the cumulative bit work is:

\\[ \sum\_{i=1}^{n}\Theta(i) =\Theta(n^2) \\]

A rolling recurrence uses:

- \\(O(1)\\) integer objects or logical numeric slots.
- \\(\Theta(n)\\) bits for their numeric payloads.

Storing every recurrence value instead requires \\(\Theta(n^2)\\) numeric payload bits.

### **8.5 Formula evaluation versus enumeration**

Consider the triangular number.

Enumeration:

```python
count = 0

for i in range(n):
    for j in range(i):
        count += 1
```

Formula:

```python
count = n * (n - 1) // 2
```

| Approach               | Arithmetic-operation model            |
| ---------------------- | ------------------------------------- |
| Explicit enumeration   | \\(\Theta(n^2)\\)                     |
| Sum one row at a time  | \\(\Theta(n)\\)                       |
| Closed-form evaluation | \\(\Theta(1)\\) arithmetic operations |

The formula is dramatically more efficient when only the count is required.

However, if the application must actually process or output every pair, the formula cannot replace that work.

The output requirement itself imposes a quadratic lower bound.

### **8.6 Complexity of exact logarithm computation**

Computing:

```python
n.bit_length()
```

returns the binary bit length of a nonnegative integer.

For a positive integer:

\\[ n.bit\\\_length()=\lfloor\log_2n\rfloor+1 \\]

This avoids repeatedly dividing the integer.

The physical complexity depends on whether the runtime already stores the number of representation digits and can inspect the most significant digit directly.

Do not assume that calculating an exact integer logarithm requires a floating-point logarithm or a loop over all possible powers.

## **09 — Implementation from scratch in C#**

### **9.1 Implementation design**

The standalone C# laboratory contains four mathematical components.

| Component       | Responsibility                                       |
| --------------- | ---------------------------------------------------- |
| `CountModels`   | Exact loop counts and closed-form formulas           |
| `SeriesMath`    | Arithmetic, geometric and harmonic sums              |
| `FormalSeries`  | Truncated exact coefficient convolution              |
| `BatchCounting` | Ordered batch arrangements and recurrence validation |

The implementation uses:

- `BigInteger` for exact integer formulas and coefficients.
- Explicit counters for instrumented loops.
- Exact rational arithmetic for small harmonic-number demonstrations.
- Input validation to prevent invalid mathematical domains.
- Deterministic software assertions.

### **9.2 Complete standalone implementation**

Target .NET 8 or later.

```bash
dotnet new console -n GrowthRateLab
cd GrowthRateLab
```

Replace `Program.cs` with the following.

```csharp

using System;
using System.Numerics;
using System.Collections.Generic;

public readonly record struct LoopCounts(
    BigInteger Linear,
    BigInteger Triangular,
    long Halving,
    BigInteger ShrinkingWork
);

public static class CountModels
{
    private static void Validate(int n)
    {
        if (n < 0)
            throw new ArgumentOutOfRangeException(
                nameof(n));
    }

    public static LoopCounts Instrumented(int n)
    {
        Validate(n);

        BigInteger linear = 0;
        BigInteger triangular = 0;
        BigInteger shrinking = 0;

        long halving = 0;

        for (int i = 0; i < n; i++)
        {
            linear++;

            for (int j = 0; j < i; j++)
                triangular++;
        }

        int m = n;

        while (m > 0)
        {
            halving++;
            shrinking += m;

            m /= 2;
        }

        return new LoopCounts(
            linear,
            triangular,
            halving,
            shrinking);
    }

    public static LoopCounts Formula(int n)
    {
        Validate(n);

        BigInteger x = n;

        long bitLength =
            x.GetBitLength();

        int ones =
            BitOperations.PopCount((uint)n);

        return new LoopCounts(
            x,
            x * (x - 1) / 2,
            bitLength,
            2 * x - ones);
    }

    public static BigInteger SquareCount(
        BigInteger n)
    {
        if (n.Sign < 0)
            throw new ArgumentOutOfRangeException(
                nameof(n));

        return n * n;
    }

    public static BigInteger DivisorWork(int n)
    {
        Validate(n);

        BigInteger count = 0;

        for (long i = 1; i <= n; i++)
            count += n / i;

        return count;
    }

    public static BigInteger
        DivisorWorkGrouped(int n)
    {
        Validate(n);

        BigInteger count = 0;

        long left = 1;

        while (left <= n)
        {
            long quotient = n / left;

            long right = n / quotient;

            count +=
                (BigInteger)quotient *
                (right - left + 1);

            left = right + 1;
        }

        return count;
    }
}

public readonly record struct Rational
{
    public BigInteger Numerator { get; }

    public BigInteger Denominator { get; }

    public Rational(
        BigInteger numerator,
        BigInteger denominator)
    {
        if (denominator.IsZero)
            throw new DivideByZeroException();

        if (denominator.Sign < 0)
        {
            numerator = -numerator;
            denominator = -denominator;
        }

        BigInteger gcd =
            BigInteger.GreatestCommonDivisor(
                BigInteger.Abs(numerator),
                denominator);

        Numerator = numerator / gcd;
        Denominator = denominator / gcd;
    }

    public static Rational operator +(
        Rational a,
        Rational b)
    {
        return new Rational(
            a.Numerator * b.Denominator +
            b.Numerator * a.Denominator,

            a.Denominator * b.Denominator);
    }

    public override string ToString()
    {
        return $"{Numerator}/{Denominator}";
    }
}

public static class SeriesMath
{
    public static BigInteger ArithmeticSum(
        BigInteger first,
        BigInteger difference,
        int terms)
    {
        if (terms < 0)
            throw new ArgumentOutOfRangeException(
                nameof(terms));

        BigInteger n = terms;

        return n *
            (2 * first + (n - 1) * difference)
            / 2;
    }

    public static BigInteger GeometricSum(
        BigInteger first,
        BigInteger ratio,
        int terms)
    {
        if (terms < 0)
            throw new ArgumentOutOfRangeException(
                nameof(terms));

        if (ratio == BigInteger.One)
            return first * terms;

        return first *
            (BigInteger.Pow(ratio, terms) - 1)
            / (ratio - 1);
    }

    public static Rational HarmonicExact(int n)
    {
        if (n < 0)
            throw new ArgumentOutOfRangeException(
                nameof(n));

        Rational result = new Rational(0, 1);

        for (long i = 1; i <= n; i++)
        {
            result += new Rational(1, i);
        }

        return result;
    }

    public static double HarmonicApproximate(int n)
    {
        if (n < 0)
            throw new ArgumentOutOfRangeException(
                nameof(n));

        double sum = 0;
        double compensation = 0;

        // Kahan compensated summation.
        for (long i = 1; i <= n; i++)
        {
            double y = 1.0 / i - compensation;

            double t = sum + y;

            compensation = (t - sum) - y;

            sum = t;
        }

        return sum;
    }
}

public static class FormalSeries
{
    public static (
        BigInteger[] Coefficients,
        long MultiplyAccumulates
    ) Convolve(
        IReadOnlyList<BigInteger> a,
        IReadOnlyList<BigInteger> b,
        int maxDegree)
    {
        ArgumentNullException.ThrowIfNull(a);
        ArgumentNullException.ThrowIfNull(b);

        if (maxDegree < 0)
            throw new ArgumentOutOfRangeException(
                nameof(maxDegree));

        var result =
            new BigInteger[checked(maxDegree + 1)];

        long operations = 0;

        int aLimit =
            Math.Min(a.Count, result.Length);

        for (int i = 0; i < aLimit; i++)
        {
            int bLimit =
                Math.Min(b.Count, result.Length - i);

            for (int j = 0; j < bLimit; j++)
            {
                result[i + j] += a[i] * b[j];

                operations++;
            }
        }

        return (result, operations);
    }
}

public static class BatchCounting
{
    public static BigInteger Count(int n)
    {
        if (n < 0)
            throw new ArgumentOutOfRangeException(
                nameof(n));

        if (n <= 1)
            return BigInteger.One;

        BigInteger previous = 1;
        BigInteger current = 1;

        for (long i = 2; i <= n; i++)
        {
            BigInteger next =
                previous + current;

            previous = current;
            current = next;
        }

        return current;
    }

    public static BigInteger CountBySeries(int n)
    {
        if (n < 0)
            throw new ArgumentOutOfRangeException(
                nameof(n));

        var batch =
            new BigInteger[] { 0, 1, 1 };

        var power =
            new BigInteger[checked(n + 1)];

        power[0] = 1;

        BigInteger result = power[n];

        // Sum coefficients from
        // 1 + B(x) + B(x)^2 + ... + B(x)^n.
        for (long k = 1; k <= n; k++)
        {
            power = FormalSeries.Convolve(
                power, batch, n).Coefficients;

            result += power[n];
        }

        return result;
    }
}

public static class Program
{
    private static void Require(
        bool condition,
        string message)
    {
        if (!condition)
            throw new InvalidOperationException(
                message);
    }

    public static void Main()
    {
        for (int n = 0; n <= 256; n++)
        {
            Require(
                CountModels.Instrumented(n) ==
                CountModels.Formula(n),

                $"Loop-count mismatch at {n}");

            Require(
                CountModels.DivisorWork(n) ==
                CountModels.DivisorWorkGrouped(n),

                $"Divisor-count mismatch at {n}");
        }

        Require(
            SeriesMath.ArithmeticSum(1, 1, 100)
                == 5050,
            "Arithmetic sum failed");

        Require(
            SeriesMath.GeometricSum(1, 2, 10)
                == 1023,
            "Geometric sum failed");

        Require(
            SeriesMath.HarmonicExact(4) ==
                new Rational(25, 12),
            "Harmonic sum failed");

        var convolution = FormalSeries.Convolve(
            new BigInteger[] { 1, 2, 3 },
            new BigInteger[] { 4, 5 },
            3);

        BigInteger[] expected =
            { 4, 13, 22, 15 };

        Require(
            convolution.Coefficients
                .AsSpan()
                .SequenceEqual(expected),

            "Convolution failed");

        for (int n = 0; n <= 20; n++)
        {
            Require(
                BatchCounting.Count(n) ==
                BatchCounting.CountBySeries(n),

                $"Batch-count mismatch at {n}");
        }

        Console.WriteLine(
            CountModels.Formula(8));

        Console.WriteLine(
            string.Join(
                ", ",
                convolution.Coefficients));

        Console.WriteLine(
            $"H(4) = {SeriesMath.HarmonicExact(4)}");

        Console.WriteLine(
            $"Batch arrangements for 20: " +
            BatchCounting.Count(20));

        Console.WriteLine(
            "Deterministic validation passed.");
    }
}

```

### **9.3 Expected output**

```plaintext
LoopCounts {
    Linear = 8,
    Triangular = 28,
    Halving = 4,
    ShrinkingWork = 15
}

4, 13, 22, 15

H(4) = 25/12

Batch arrangements for 20: 10946

Deterministic validation passed.
```

This is the mathematically expected output. The C# program was not executed in this environment.

### **9.4 Exact logarithms with&#x20;**`GetBitLength`

A tempting implementation is:

```csharp
int count = (int)Math.Log2(n) + 1;
```

This introduces unnecessary floating-point arithmetic.

For sufficiently large integers, floating-point conversion can round a value immediately below a power of two to the power itself.

That may produce an incorrect integer logarithm.

The exact alternative is:

```csharp
BigInteger n = BigInteger.Pow(2, 100) - 1;

long bits = n.GetBitLength();
```

Expected result:

```plaintext
100
```

For positive integers, the bit length directly provides the number of halving-to-zero iterations.

### **9.5 Quotient grouping optimization**

The divisor-work function calculates:

\\[ D(n)=\sum\_{i=1}^{n}\left\lfloor\frac ni\right\rfloor \\]

A direct summation requires \\(n\\) integer divisions.

However, consecutive values of \\(i\\) often produce the same quotient.

For \\(n=12\\):

| Left index | Right index | Quotient | Contribution |
| ---------- | ----------- | -------- | ------------ |
| 1          | 1           | 12       | 12           |
| 2          | 2           | 6        | 6            |
| 3          | 3           | 4        | 4            |
| 4          | 4           | 3        | 3            |
| 5          | 6           | 2        | 4            |
| 7          | 12          | 1        | 6            |
| **Total**  |             |          | **35**       |

If:

\\[ q=\left\lfloor\frac nL\right\rfloor \\]

then the largest index with that quotient is:

\\[ R=\left\lfloor\frac nq\right\rfloor \\]

The entire interval contributes:

\\[ q(R-L+1) \\]

The algorithm can jump directly to:

\\[ L\leftarrow R+1 \\]

The number of distinct floor quotients is \\(O(\sqrt n)\\):

- At most \\(\lfloor\sqrt n\rfloor\\) indices lie in the initial small-index region.
- Beyond that region, the quotient is at most approximately \\(\sqrt n\\).

Thus the grouped algorithm uses \\(O(\sqrt n)\\) quotient groups under a unit-cost arithmetic model.

This is an important example of optimizing an algorithm through mathematical structure rather than low-level code changes.

### **9.6 C# implementation limitations**

The environment does not contain the `dotnet` executable. Consequently, the complete C# implementation remains uncompiled and unexecuted.

The exact-rational structure is educational. In production, its default struct value would also need consideration because a default-initialized struct bypasses its validating constructor.

## **10 — Implementation from scratch in Python**

### **10.1 Standalone implementation**

The following program requires only the Python standard library.

```python

from dataclasses import dataclass
from fractions import Fraction
from itertools import product
from math import fsum


def require_nonnegative(n):

    if type(n) is not int or n < 0:
        raise ValueError(
            "Expected a nonnegative integer"
        )


@dataclass(frozen=True)
class LoopCounts:

    linear: int
    triangular: int
    halving: int
    shrinking_work: int


def instrumented_counts(n):

    require_nonnegative(n)

    linear = 0
    triangular = 0
    halving = 0
    shrinking = 0

    for i in range(n):

        linear += 1

        for j in range(i):

            triangular += 1

    m = n

    while m:

        halving += 1
        shrinking += m

        m //= 2

    return LoopCounts(
        linear,
        triangular,
        halving,
        shrinking
    )


def formula_counts(n):

    require_nonnegative(n)

    return LoopCounts(
        linear=n,

        triangular=n * (n - 1) // 2,

        halving=n.bit_length(),

        shrinking_work=(
            2 * n - n.bit_count()
        )
    )


def arithmetic_sum(first, difference, terms):

    require_nonnegative(terms)

    return (
        terms
        * (2 * first + (terms - 1) * difference)
        // 2
    )


def geometric_sum(first, ratio, terms):

    require_nonnegative(terms)

    if ratio == 1:
        return first * terms

    return (
        first * (ratio ** terms - 1)
        // (ratio - 1)
    )


def harmonic_exact(n):

    require_nonnegative(n)

    result = Fraction(0, 1)

    for i in range(1, n + 1):

        result += Fraction(1, i)

    return result


def harmonic_approximate(n):

    require_nonnegative(n)

    return fsum(
        1.0 / i
        for i in range(1, n + 1)
    )


def divisor_work(n):

    require_nonnegative(n)

    return sum(
        n // i
        for i in range(1, n + 1)
    )


def divisor_work_grouped(n):

    require_nonnegative(n)

    total = 0
    left = 1

    while left <= n:

        quotient = n // left

        right = n // quotient

        total += (
            quotient
            * (right - left + 1)
        )

        left = right + 1

    return total


@dataclass(frozen=True)
class ConvolutionResult:

    coefficients: tuple[int, ...]
    multiply_accumulates: int


def convolve(a, b, max_degree):

    require_nonnegative(max_degree)

    a = tuple(a)
    b = tuple(b)

    if any(type(x) is not int for x in a + b):

        raise TypeError(
            "Integer coefficients required"
        )

    result = [0] * (max_degree + 1)

    operations = 0

    for i in range(
        min(len(a), max_degree + 1)
    ):

        limit = min(
            len(b),
            max_degree - i + 1
        )

        for j in range(limit):

            result[i + j] += a[i] * b[j]

            operations += 1

    return ConvolutionResult(
        tuple(result),
        operations
    )


def convolution_oracle(a, b, max_degree):

    require_nonnegative(max_degree)

    return tuple(
        sum(
            x * y

            for i, x in enumerate(a)

            for j, y in enumerate(b)

            if i + j == degree
        )

        for degree in range(max_degree + 1)
    )


def count_batches(n):

    require_nonnegative(n)

    if n <= 1:
        return 1

    previous = 1
    current = 1

    for _ in range(2, n + 1):

        previous, current = (
            current,
            previous + current
        )

    return current


def count_batches_by_series(n):

    require_nonnegative(n)

    batch = (0, 1, 1)

    power = (1,) + (0,) * n

    result = power[n]

    for _ in range(n):

        power = convolve(
            power, batch, n
        ).coefficients

        result += power[n]

    return result


def count_batches_oracle(n):

    require_nonnegative(n)

    count = 0

    for length in range(n + 1):

        for arrangement in product(
            (1, 2),
            repeat=length
        ):

            if sum(arrangement) == n:

                count += 1

    return count


if __name__ == "__main__":

    for n in range(257):

        assert instrumented_counts(n) == (
            formula_counts(n)
        )

        assert divisor_work(n) == (
            divisor_work_grouped(n)
        )

    assert arithmetic_sum(1, 1, 100) == 5050

    assert geometric_sum(1, 2, 10) == 1023

    assert harmonic_exact(4) == Fraction(25, 12)

    result = convolve(
        [1, 2, 3],
        [4, 5],
        3
    )

    assert result.coefficients == (
        4, 13, 22, 15
    )

    assert result.multiply_accumulates == 6

    for n in range(13):

        assert count_batches(n) == (
            count_batches_oracle(n)
        )

        assert count_batches(n) == (
            count_batches_by_series(n)
        )

    print(formula_counts(8))

    print(result)

    print("H(4):", harmonic_exact(4))

    print("W(20):", count_batches(20))

    print("Deterministic validation passed.")

```

### **10.2 Exact rational versus approximate harmonic numbers**

Python's `Fraction` stores a rational number as a normalized numerator and denominator.

```python
from fractions import Fraction

x = Fraction(1, 2)
y = Fraction(1, 3)

print(x + y)
```

Result:

```plaintext
5/6
```

For harmonic numbers:

| n | Exact harmonic number | Approximate value |
| - | --------------------- | ----------------- |
| 1 | \\(1\\)               | 1.000000          |
| 2 | \\(3/2\\)             | 1.500000          |
| 3 | \\(11/6\\)            | 1.833333          |
| 4 | \\(25/12\\)           | 2.083333          |
| 5 | \\(137/60\\)          | 2.283333          |
| 6 | \\(49/20\\)           | 2.450000          |

Exact rational arithmetic is useful for mathematical verification.

It can become expensive for large harmonic numbers because numerator and denominator magnitudes grow and each normalization requires a greatest-common-divisor computation.

For numerical estimates, floating-point summation is often more appropriate.

### **10.3 Independent convolution oracle**

The production-style convolution implementation distributes contributions into output slots.

The oracle uses a different traversal strategy: it calculates each output coefficient independently by examining all possible input pairs.

This reduces the likelihood that the reference and optimized implementations share the same indexing error.

For example, a faulty implementation might use:

```python
result[i] += a[i] * b[j]
```

instead of:

```python
result[i + j] += a[i] * b[j]
```

The independent coefficient oracle detects this error for suitable inputs.

### **10.4 Actual exhaustive software validation**

I executed compact Python kernels for the following three experiments.

Loop-count input cases

# **257 / 257**

Convolution comparisons

# **9,600 / 9,600**

Batch-count input cases

# **13 / 13**

Assertion failures

# **0**

| Experiment                   | Actual input domain                 |
| ---------------------------- | ----------------------------------- |
| Loop-count validation        | Every integer from 0 through 256    |
| Convolution validation       | Coefficient sequences of length 0–3 |
| Coefficient values           | −1, 0, 1                            |
| Retained convolution degrees | 0–5                                 |
| Batch recurrence             | Every integer from 0 through 12     |
| Batch oracle                 | Exhaustive ordered enumeration      |
| Runtime                      | CPython 3.13.5                      |
| Architecture                 | x86-64                              |

The convolution test domain includes:

\\[ 1+3+3^2+3^3=40 \\]

possible coefficient sequences.

For every ordered pair of sequences and six truncation bounds:

\\[ 40\times40\times6=9,600 \\]

comparisons were executed.

The loop-count experiment verified four counts per input: linear, triangular, halving and shrinking workload.

### **10.5 Reproduce the executed validation kernels**

The following code corresponds to the compact algorithms used in the actual experiment.

```python

from itertools import product


def counts(n):

    a = b = c = d = 0

    for i in range(n):

        a += 1

        for j in range(i):
            b += 1

    m = n

    while m:

        c += 1
        d += m

        m //= 2

    return a, b, c, d


def conv(a, b, k):

    c = [0] * (k + 1)

    for i, x in enumerate(a):

        for j in range(
            min(len(b), k - i + 1)
        ):

            c[i + j] += x * b[j]

    return c


for n in range(257):

    assert counts(n) == (
        n,
        n * (n - 1) // 2,
        n.bit_length(),
        2 * n - n.bit_count()
    )


sequences = [
    p
    for length in range(4)
    for p in product(
        range(-1, 2),
        repeat=length
    )
]

checks = 0

for a in sequences:

    for b in sequences:

        for k in range(6):

            expected = [
                sum(
                    x * y
                    for i, x in enumerate(a)
                    for j, y in enumerate(b)
                    if i + j == degree
                )
                for degree in range(k + 1)
            ]

            assert conv(a, b, k) == expected

            checks += 1


def ways(n):

    a = [1] + [0] * n

    for i in range(1, n + 1):

        a[i] = (
            a[i - 1]
            + (a[i - 2] if i >= 2 else 0)
        )

    return a[n]


for n in range(13):

    expected = sum(
        sum(p) == n
        for length in range(n + 1)
        for p in product(
            (1, 2),
            repeat=length
        )
    )

    assert ways(n) == expected


print("Loop cases:", 257)
print("Convolution cases:", checks)
print("Batch cases:", 13)

```

The actual experiment completed successfully with 9,600 convolution comparisons and no assertion failures.

The full standalone listing in Section 10.1 contains additional functions and validations that were not separately executed.

### **10.6 Boundary conditions**

| Input                      | Expected mathematical behavior            |
| -------------------------- | ----------------------------------------- |
| \\(n=0\\)                  | All loop-work counts are zero             |
| \\(n=1\\)                  | One halving operation                     |
| \\(n=2^k\\)                | \\(k+1\\) halving operations              |
| \\(n=2^k-1\\)              | \\(k\\) halving operations                |
| Zero geometric terms       | Empty sum equals zero                     |
| Geometric ratio one        | Sum equals first term × term count        |
| Negative integer ratio     | Finite alternating geometric sum          |
| Empty coefficient sequence | All retained output coefficients are zero |
| Maximum degree zero        | Only the constant coefficient is retained |
| Negative maximum degree    | Rejected                                  |
| Zero transactions          | Exactly one empty batching arrangement    |

Boundary conditions are particularly important around powers of two and empty combinatorial structures.

## **11 — Standard library and source-code investigation**

### **11.1 C# numeric and mathematical APIs**

| API                                | Purpose                                              |
| ---------------------------------- | ---------------------------------------------------- |
| `Math.Log`                         | Floating-point logarithm                             |
| `Math.Log2`                        | Floating-point base-two logarithm                    |
| `Math.Pow`                         | Floating-point exponentiation                        |
| `BigInteger.Pow`                   | Exact integer exponentiation                         |
| `BigInteger.GetBitLength`          | Integer bit length                                   |
| `BitOperations.Log2`               | Integer floor-logarithm for supported unsigned types |
| `BitOperations.PopCount`           | Number of set bits                                   |
| `BigInteger.GreatestCommonDivisor` | Exact GCD                                            |
| `Stopwatch`                        | Elapsed-time measurement                             |

### **11.2 Integer versus floating-point exponentiation**

Consider:

```csharp
double x = Math.Pow(2, 100);
```

This particular power of two is exactly representable in binary floating point.

However:

```csharp
double y = Math.Pow(2, 100) + 1;
```

cannot retain the additional one because the representable spacing near \\(2^{100}\\) is much larger than one.

For exact combinatorial arithmetic:

```csharp
BigInteger y =
    BigInteger.Pow(2, 100) + 1;
```

retains the exact value.

### **11.3 Python numeric APIs**

| API                    | Purpose                                          |
| ---------------------- | ------------------------------------------------ |
| `math.log`             | Floating-point logarithm                         |
| `math.log2`            | Floating-point base-two logarithm                |
| `int.bit_length`       | Exact binary length                              |
| `int.bit_count`        | Exact population count                           |
| `pow`                  | Exponentiation, including modular exponentiation |
| `math.pow`             | Floating-point exponentiation                    |
| `math.fsum`            | Accurate floating-point summation                |
| `fractions.Fraction`   | Exact rational arithmetic                        |
| `math.gcd`             | Greatest common divisor                          |
| `time.perf_counter_ns` | High-resolution elapsed-time measurement         |

### **11.4 Integer logarithm boundary example**

```python
import math

n = 2**100 - 1

print(n.bit_length())
print(math.log2(n))
```

The exact bit length is:

```plaintext
100
```

A floating-point logarithm can round to `100.0`.

Consequently:

```python
int(math.log2(n)) + 1
```

can incorrectly return 101.

For exact integer counting, use integer operations.

### **11.5 Exponentiation by squaring**

Naive exponentiation:

```python
def power_naive(a, n):

    result = 1

    for _ in range(n):
        result *= a

    return result
```

requires \\(n\\) multiplications.

Exponentiation by squaring:

```python
def power_binary(a, n):

    if n < 0:
        raise ValueError(
            "Nonnegative exponent required"
        )

    result = 1

    while n:

        if n & 1:
            result *= a

        n >>= 1

        if n:
            a *= a

    return result
```

uses a logarithmic number of multiplication steps.

For positive \\(n\\), this particular implementation performs:

\\[ \operatorname{popcount}(n) \\]

result multiplications and:

\\[ \lfloor\log_2n\rfloor \\]

squaring operations.

Total:

\\[ \lfloor\log_2n\rfloor+ \operatorname{popcount}(n) \\]

However, the operands can become very large. A logarithmic number of multiplications does not imply logarithmic total bit complexity.

### **11.6 Internal exponentiation trace**

For:

\\[ 3^{13} \\]

the exponent is:

\\[ 13=(1101)\_2 \\]

| Iteration | Remaining exponent | Current base | Result after conditional multiplication |
| --------- | ------------------ | ------------ | --------------------------------------- |
| 0         | 13                 | 3            | 3                                       |
| 1         | 6                  | 9            | 3                                       |
| 2         | 3                  | 81           | 243                                     |
| 3         | 1                  | 6,561        | 1,594,323                               |

Therefore:

\\[ 3^{13}=1,594,323 \\]

The invariant is:

\\[ result\cdot a^n=A^N \\]

where \\(A,N\\) are the original base and exponent.

This establishes correctness of the binary exponentiation transformation.

### **11.7 Source-code investigation references**

The following pinned source files are relevant to the implementation mechanisms studied in this lesson.

| Runtime        | Source file                                                                                                                                                        | Investigation                                             |
| -------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | --------------------------------------------------------- |
| .NET 8         | [BigInteger.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Runtime.Numerics/src/System/Numerics/BigInteger.cs?utm_source=chatgpt.com)      | Arbitrary-precision integer representation and arithmetic |
| .NET 8         | [BitOperations.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Numerics/BitOperations.cs?utm_source=chatgpt.com) | Bit counting and integer logarithms                       |
| .NET 8         | [Stopwatch.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Diagnostics/Stopwatch.cs?utm_source=chatgpt.com)      | Elapsed-time measurement                                  |
| CPython 3.13.5 | [longobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/longobject.c?utm_source=chatgpt.com)                                                         | Integer operations, exponentiation and bit length         |
| CPython 3.13.5 | [mathmodule.c](https://github.com/python/cpython/blob/v3.13.5/Modules/mathmodule.c?utm_source=chatgpt.com)                                                         | Mathematical functions and summation                      |
| CPython 3.13.5 | [fractions.py](https://github.com/python/cpython/blob/v3.13.5/Lib/fractions.py?utm_source=chatgpt.com)                                                             | Rational arithmetic and normalization                     |
| CPython 3.13.5 | [timemodule.c](https://github.com/python/cpython/blob/v3.13.5/Modules/timemodule.c?utm_source=chatgpt.com)                                                         | Runtime timing APIs                                       |

These links are source investigation targets. I have not freshly retrieved and audited their contents during this lesson.

## **12 — Performance benchmarking and optimization**

### **12.1 Benchmark objective**

The primary experiment measures the relationship between:

\\[ W(n)=\frac{n(n-1)}2 \\]

and the actual execution time of a Python triangular nested loop.

We deliberately use an explicit counting loop rather than its closed-form equivalent so that the measured workload grows quadratically.

### **12.2 Actual benchmark configuration**

| Parameter        | Configuration                      |
| ---------------- | ---------------------------------- |
| Runtime          | CPython 3.13.5                     |
| Architecture     | x86-64                             |
| Input sizes      | 256, 512, 1,024, 2,048             |
| Workload         | Triangular nested loop             |
| Repetitions      | Five per input size                |
| Warmup           | One correctness execution per size |
| Timer            | `time.perf_counter_ns()`           |
| Statistic        | Median elapsed time                |
| Count validation | Compared against exact formula     |
| CPU affinity     | Not controlled                     |
| CPU frequency    | Not measured                       |

### **12.3 Actual measured results**

0 ms15 ms30 ms45 ms60 ms25651210242048

| Input size | Exact body operations | Median time | Time growth |
| ---------- | --------------------- | ----------- | ----------- |
| 256        | 32,640                | 0.566 ms    | —           |
| 512        | 130,816               | 2.543 ms    | 4.49×       |
| 1,024      | 523,776               | 12.509 ms   | 4.92×       |
| 2,048      | 2,096,128             | 48.221 ms   | 3.86×       |

Input size increase

# **8×**

Exact operation increase

# **64.22×**

Measured runtime increase

# **85.13×**

Formula validation failures

# **0**

The mathematical operation count grows almost exactly as \\(n^2\\).

The measured runtime broadly follows quadratic growth, but does not increase by exactly the same factor because real execution includes additional costs and environmental variability.

### **12.4 Raw measured timing samples**

All values are milliseconds.

| n     | Five measured samples                  |
| ----- | -------------------------------------- |
| 256   | 0.566, 0.569, 0.633, 0.549, 0.535      |
| 512   | 2.476, 2.466, 2.543, 2.806, 3.124      |
| 1,024 | 12.211, 13.630, 12.509, 12.333, 13.734 |
| 2,048 | 50.813, 48.221, 45.462, 47.948, 83.561 |

The final sample at \\(n=2048\\) demonstrates noticeable timing variability.

Using the median reduces the influence of this unusually slow observation, but does not remove all experimental noise.

### **12.5 Empirical growth exponent**

Suppose measured runtime approximately follows:

\\[ T(n)=cn^p \\]

Then:

\\[ \frac{T(2n)}{T(n)}=2^p \\]

Taking logarithms:

\\[ \boxed{ p=\log_2\left(\frac{T(2n)}{T(n)}\right) } \\]

Using the actual measurements:

| Input transition | Observed exponent |
| ---------------- | ----------------- |
| 256 → 512        | 2.17              |
| 512 → 1,024      | 2.30              |
| 1,024 → 2,048    | 1.95              |

The theoretical exponent is two.

The measurements are broadly consistent with quadratic growth, but four input sizes cannot establish an asymptotic complexity class.

### **12.6 Reproduce the benchmark**

```python

import statistics
import time


def triangular(n):

    count = 0

    for i in range(n):

        for j in range(i):

            count += 1

    return count


for n in (256, 512, 1024, 2048):

    expected = n * (n - 1) // 2

    assert triangular(n) == expected

    samples = []

    for _ in range(5):

        start = time.perf_counter_ns()

        triangular(n)

        elapsed = (
            time.perf_counter_ns() - start
        )

        samples.append(
            elapsed / 1_000_000
        )

    print({
        "n": n,
        "operations": expected,
        "median_ms": statistics.median(samples),
        "samples_ms": samples
    })

```

### **12.7 Optimization through mathematical transformation**

Consider three implementations that return exactly the same count.

```python
def count_v1(n):

    total = 0

    for i in range(n):
        for j in range(i):
            total += 1

    return total
```

```python
def count_v2(n):

    total = 0

    for i in range(n):
        total += i

    return total
```

```python
def count_v3(n):

    return n * (n - 1) // 2
```

**V1 — Explicit enumeration**

49,995,000 body increments

**V2 — Summation**

10,000 additions

**V3 — Closed form**

3 arithmetic operations

Analytical comparison at n = 10,000. Logarithmic bar scale. These are not measured execution times.

The third version performs subtraction, multiplication and integer division.

Its improvement comes from replacing enumeration with a mathematically equivalent formula.

### **12.8 When the formula cannot replace the loop**

Suppose the original loop performs a fraud-analysis operation for each transaction pair:

```python
for i in range(n):
    for j in range(i):
        compare_transactions(
            transactions[i],
            transactions[j]
        )
```

The triangular formula can calculate how many comparisons would occur.

It cannot determine the results of those comparisons.

To reduce actual computational work, the algorithm would need to exploit additional structure, such as indexing, sorting, partitioning or a more efficient comparison strategy.

This distinction is fundamental:

**Counting the work is not the same as performing the work.**

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Recognize the mathematical structure**

| Code pattern                                     | Mathematical technique                      |
| ------------------------------------------------ | ------------------------------------------- |
| Fixed number of operations                       | Constant function                           |
| Loop over every element                          | Constant summation                          |
| Inner bound depends linearly on outer index      | Arithmetic summation                        |
| Inner bound depends quadratically on outer index | Sum of squares                              |
| Repeated multiplication or division              | Logarithm                                   |
| Shrinking work per stage                         | Geometric summation                         |
| Multiples of each integer                        | Harmonic summation                          |
| Repeated differences                             | Telescoping sum                             |
| Recursive subproblems                            | Recurrence relation                         |
| Independent size-based choices                   | Coefficient convolution                     |
| Counting ordered compositions                    | Generating functions or dynamic programming |

### **13.2 Analyze the actual loop bounds**

Compare these algorithms.

**Algorithm A**

```python
for i in range(n):
    for j in range(n):
        work()
```

\\[ T_A(n)=n^2 \\]

**Algorithm B**

```python
for i in range(n):
    for j in range(i):
        work()
```

\\[ T_B(n)=\frac{n(n-1)}2 \\]

**Algorithm C**

```python
for i in range(n):
    for j in range(i * i):
        work()
```

\\[ T_C(n)=\sum\_{i=0}^{n-1}i^2 \\]

\\[ =\frac{(n-1)n(2n-1)}6 \\]

\\[ =\Theta(n^3) \\]

All three algorithms contain two syntactically nested loops.

Their growth rates are determined by the bounds, not merely by the number of loop statements.

### **13.3 Add sequential workloads**

```python
for i in range(n):
    work()

for j in range(n * n):
    work()
```

The workloads are sequential.

\\[ T(n)=n+n^2 \\]

Therefore:

\\[ T(n)=\Theta(n^2) \\]

Multiplication would be incorrect because the loops are not nested.

### **13.4 Analyze independent input dimensions**

```python
for customer in customers:
    for account in accounts:
        work()
```

Let:

\\[ n=|\text{customers}| \\]

\\[ m=|\text{accounts}| \\]

The exact count is:

\\[ nm \\]

The complexity is:

\\[ \Theta(nm) \\]

It should not automatically be written as \\(\Theta(n^2)\\) unless a relationship between \\(n\\) and \\(m\\) has been established.

### **13.5 Use geometric sums for hierarchical processing**

Consider a hierarchy in which every level processes half as many records as the preceding level.

\\[ n+\frac n2+\frac n4+\cdots \\]

Total work:

\\[ \Theta(n) \\]

Compare that with a hierarchy where every level processes \\(n\\) records:

\\[ n+n+\cdots+n \\]

Across logarithmically many levels:

\\[ \Theta(n\log n) \\]

This distinction appears in sorting, hierarchical indexes, memory allocators and distributed aggregation.

### **13.6 Use telescoping sums for cumulative state changes**

Suppose a data structure has a nonnegative potential:

\\[ \Phi(D) \\]

Define amortized cost:

\\[ \hat c_i=c_i+\Phi(D_i)-\Phi(D\_{i-1}) \\]

Summing over \\(m\\) operations:

\\[ \sum\_{i=1}^{m}\hat c_i = \sum\_{i=1}^{m}c_i+ \sum\_{i=1}^{m} (\Phi(D_i)-\Phi(D\_{i-1})) \\]

The potential differences telescope:

\\[ \sum\_{i=1}^{m}\hat c_i = \sum\_{i=1}^{m}c_i+ \Phi(D_m)-\Phi(D_0) \\]

Therefore:

\\[ \sum\_{i=1}^{m}c_i = \sum\_{i=1}^{m}\hat c_i+ \Phi(D_0)-\Phi(D_m) \\]

If the initial potential is zero and the final potential is nonnegative:

\\[ \sum\_{i=1}^{m}c_i \le \sum\_{i=1}^{m}\hat c_i \\]

This is a preview of potential-method amortized analysis.

### **13.7 Select an appropriate counting algorithm**

Suppose we need the number of ordered batch arrangements for \\(n\\) transactions.

| Approach                        | Appropriate use                                            |
| ------------------------------- | ---------------------------------------------------------- |
| Exhaustive enumeration          | Small independent correctness oracle                       |
| Recursive recurrence            | Mathematical explanation                                   |
| Memoized recursion              | Repeated subproblem demonstration                          |
| Iterative recurrence            | Efficient exact computation                                |
| Generating-function convolution | Flexible composition of counting constraints               |
| Matrix exponentiation           | Faster recurrence evaluation in arithmetic-operation terms |
| Fibonacci fast doubling         | Specialized efficient computation                          |

The generating function is valuable because it exposes mathematical structure and generalizes to more complicated constraints.

It is not necessarily the fastest implementation for a simple Fibonacci recurrence.

## **14 — Guided LeetCode solutions**

No LeetCode assignments are included.

This lesson remains entirely fundamentals-focused, as specified by the updated roadmap.

The mathematical techniques will later support complexity analysis of binary search, sorting, heap operations, graph traversal, dynamic programming, backtracking, string processing and randomized algorithms.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Algorithm scalability explorer**

#### **15.1 Compare work under a processing budget**

Assume an illustrative computational budget of:

\\[ B=10^8 \\]

abstract operations.

For a linear algorithm:

\\[ n\le B \\]

For a quadratic algorithm:

\\[ n^2\le B \\]

\\[ n\le\sqrt B=10,000 \\]

For a cubic algorithm:

\\[ n\le\sqrt[3]B\approx464 \\]

For an exponential algorithm:

\\[ 2^n\le B \\]

\\[ n\le\lfloor\log_2B\rfloor=26 \\]

### **Maximum input size under a fixed work budget**

Operation budget: 100,000,000

Linear — n

100,000,000

Linearithmic — n log₂ n

4,523,071

Quadratic — n²

10,000

Cubic — n³

464

Exponential — 2ⁿ

26

Idealized operation-count limits with unit coefficients. Bars use logarithmic scaling.

The same computational budget supports radically different input sizes depending on the growth function.

### **Laboratory 2 — Enterprise banking transaction reconciliation**

#### **15.2 Pairwise transaction comparison**

Suppose a reconciliation service compares every unordered pair of distinct transactions within a processing batch.

For \\(n\\) transactions:

\\[ C(n)=\binom n2=\frac{n(n-1)}2 \\]

| Transactions | Pairwise comparisons |
| ------------ | -------------------- |
| 100          | 4,950                |
| 1,000        | 499,500              |
| 10,000       | 49,995,000           |
| 100,000      | 4,999,950,000        |
| 1,000,000    | 499,999,500,000      |

At enterprise scale, a naive pairwise algorithm can become prohibitively expensive.

#### **15.3 Partitioning by account**

Suppose transactions are partitioned into groups with sizes:

\\[ n_1,n_2,\ldots,n_k \\]

where:

\\[ \sum\_{i=1}^{k}n_i=n \\]

If the business rule only requires comparisons within the same account, the total work becomes:

\\[ C\_{\text{partitioned}} = \sum\_{i=1}^{k}\frac{n_i(n_i-1)}2 \\]

For equally sized groups:

\\[ n_i=n/k \\]

assuming divisibility.

Then:

\\[ C\_{\text{partitioned}} = k\frac{(n/k)(n/k-1)}2 \\]

\\[ =\frac{n^2}{2k}-\frac n2 \\]

For large balanced groups, the reduction is approximately a factor of \\(k\\).

#### **15.4 Interactive partitioning model**

Transactions: 100,000Account partitions: 100Unpartitioned pairwise comparisons

# **4,999,950,000**

Balanced within-account comparisons

# **49,950,000**

Analytical reduction factor

# **100.1×**

Assumes balanced partitions and a business rule requiring only within-account comparisons.

Partitioning is valid only when it preserves the original business requirement.

If cross-account comparisons are required for fraud detection or reconciliation, simply discarding them changes the algorithm's semantics.

#### **15.5 Python implementation**

```python
from collections import Counter


def pair_count(n):

    return n * (n - 1) // 2


def reconciliation_work(account_ids):

    counts = Counter(account_ids)

    return sum(
        pair_count(size)
        for size in counts.values()
    )


account_ids = (
    ["A001"] * 100
    + ["A002"] * 200
    + ["A003"] * 300
)

unpartitioned = pair_count(
    len(account_ids)
)

partitioned = reconciliation_work(
    account_ids
)

print(unpartitioned)
print(partitioned)
```

Expected result:

```plaintext
179700
69700
```

The count calculation is linear in the number of input records under ordinary hashing assumptions.

It does not perform the actual reconciliation comparisons.

#### **15.6 C# implementation**

```csharp
using System;
using System.Linq;
using System.Numerics;
using System.Collections.Generic;

static BigInteger PairCount(BigInteger n)
{
    return n * (n - 1) / 2;
}

static BigInteger ReconciliationWork(
    IEnumerable<string> accountIds)
{
    var counts =
        new Dictionary<string, BigInteger>();

    foreach (string id in accountIds)
    {
        counts.TryGetValue(id, out var count);

        counts[id] = count + 1;
    }

    BigInteger result = 0;

    foreach (var count in counts.Values)
    {
        result += PairCount(count);
    }

    return result;
}

var accounts =
    Enumerable.Repeat("A001", 100)
        .Concat(
            Enumerable.Repeat("A002", 200))
        .Concat(
            Enumerable.Repeat("A003", 300))
        .ToArray();

Console.WriteLine(
    PairCount(accounts.Length));

Console.WriteLine(
    ReconciliationWork(accounts));
```

### **Laboratory 3 — Hierarchical database index analysis**

#### **15.7 Logarithmic search in B+ trees**

Consider an idealized B+ tree with effective internal fanout \\(b\\).

The number of nodes reachable at internal level \\(h\\) is approximately:

\\[ b^h \\]

If each leaf can store \\(L\\) records, an idealized full tree with \\(h\\) internal levels can accommodate:

\\[ N\approx Lb^h \\]

Solving for \\(h\\):

\\[ h\approx\log_b(N/L) \\]

For a fully packed idealized tree, the minimum sufficient internal depth is:

\\[ h=\max\left(0, \left\lceil\log_b(N/L)\right\rceil \right) \\]

Indexed records: 1,000,000,000Internal fanout: 200Assumed leaf capacity: 200 records

Idealized internal depth

# **3**

Root-to-leaf page visits

# **4**

Schematic tree, not a literal rendering of its full fanout. Real index height depends on occupancy, key width, page format and engine implementation.

This mathematical model explains why database indexes can navigate enormous datasets using relatively few tree levels.

A page visit is not necessarily a physical disk read: upper-level pages may already reside in the buffer pool.

### **Laboratory 4 — Synthetic settlement batching with generating functions**

#### **15.8 Business problem**

A synthetic settlement system processes \\(n\\) transactions in ordered batches.

Allowed batch sizes are:

\\[ S=\\{1,2,4\\} \\]

Transactions retain their original order. We count only the possible sequences of batch sizes, not permutations of transaction identities.

Define the single-batch generating function:

\\[ B(x)=x+x^2+x^4 \\]

Exactly \\(k\\) batches are represented by:

\\[ B(x)^k \\]

Therefore, any number of batches is represented by:

\\[ W(x)=\sum\_{k=0}^{\infty}B(x)^k \\]

Since \\(B(x)\\) has zero constant coefficient, the formal geometric-series identity is valid:

\\[ \boxed{ W(x)=\frac1{1-x-x^2-x^4} } \\]

The recurrence follows:

\\[ W_n=W\_{n-1}+W\_{n-2}+W\_{n-4} \\]

with:

\\[ W_0=1 \\]

and:

\\[ W_n=0\quad\text{for }n<0 \\]

#### **15.9 Worked coefficient extraction**

For four transactions:

\\[ [x^4]W(x) \\]

The possible batch arrangements are:

```plaintext
1 + 1 + 1 + 1
1 + 1 + 2
1 + 2 + 1
2 + 1 + 1
2 + 2
4
```

Therefore:

\\[ W_4=6 \\]

Breakdown by number of batches:

| Number of batches | Generating-function term | Arrangements |
| ----------------- | ------------------------ | ------------ |
| 1                 | \\([x^4]B(x)\\)          | 1            |
| 2                 | \\([x^4]B(x)^2\\)        | 1            |
| 3                 | \\([x^4]B(x)^3\\)        | 3            |
| 4                 | \\([x^4]B(x)^4\\)        | 1            |
| **Total**         |                          | **6**        |

#### **15.10 Interactive batching arrangement counter**

Number of transactions: 8Allowed batch sizes

1

2

3

4

5

Single-batch generating function\\(B(x)=x+x^{2}+x^{4}\\)Exact number of ordered arrangements

# **55**

Recent recurrence values

W(3)

3

W(4)

6

W(5)

10

W(6)

18

W(7)

31

W(8)

55

#### **15.11 Standalone Python implementation**

```python
def count_arrangements(n, sizes):

    if type(n) is not int or n < 0:
        raise ValueError("Invalid transaction count")

    sizes = tuple(sizes)

    if any(
        type(s) is not int or s <= 0
        for s in sizes
    ):
        raise ValueError(
            "Batch sizes must be positive integers"
        )

    sizes = tuple(sorted(set(sizes)))

    dp = [0] * (n + 1)

    dp[0] = 1

    for i in range(1, n + 1):

        for size in sizes:

            if size > i:
                break

            dp[i] += dp[i - size]

    return dp[n]


assert count_arrangements(
    4, [1, 2, 4]
) == 6

print(
    count_arrangements(20, [1, 2, 4])
)
```

#### **15.12 Standalone C# implementation**

```csharp
using System;
using System.Linq;
using System.Numerics;
using System.Collections.Generic;

static BigInteger CountArrangements(
    int n,
    IEnumerable<int> batchSizes)
{
    if (n < 0)
        throw new ArgumentOutOfRangeException(
            nameof(n));

    int[] sizes = batchSizes
        .Distinct()
        .OrderBy(x => x)
        .ToArray();

    if (sizes.Any(x => x <= 0))
        throw new ArgumentException(
            "Batch sizes must be positive.");

    var dp =
        new BigInteger[checked(n + 1)];

    dp[0] = BigInteger.One;

    for (int i = 1; i < dp.Length; i++)
    {
        foreach (int size in sizes)
        {
            if (size > i)
                break;

            dp[i] += dp[i - size];
        }
    }

    return dp[n];
}

Console.WriteLine(
    CountArrangements(
        4,
        new[] { 1, 2, 4 }));
```

For \\(s\\) distinct permitted batch sizes, the recurrence kernel requires:

\\[ O(ns) \\]

arithmetic operations and:

\\[ O(n) \\]

coefficient slots.

Sorting and deduplicating the batch-size input introduces additional preprocessing work.

### **15.13 Enumeration versus counting**

For batch sizes one and two:

\\[ W_n=F\_{n+1} \\]

| Transactions | Valid ordered arrangements  |
| ------------ | --------------------------- |
| 10           | 89                          |
| 20           | 10,946                      |
| 30           | 1,346,269                   |
| 40           | 165,580,141                 |
| 50           | 20,365,011,074              |
| 100          | 573,147,844,013,817,084,101 |

061218241020304050100

The number of arrangements grows exponentially.

Nevertheless, the recurrence computes the exact count using a polynomial amount of bit work.

This demonstrates a critical distinction in algorithm design:

- Enumerating every valid solution can require exponential time.
- Counting those solutions may be much cheaper when the problem has exploitable structure.

This is one of the central motivations for dynamic programming and generating functions.

### **15.14 Enterprise applicability and limitations**

The batching example is a synthetic combinatorial model.

A real settlement system may also impose transaction dependencies, liquidity constraints, currency restrictions, cut-off times, atomicity requirements, maximum batch values and failure-recovery rules.

Those constraints can change the recurrence or invalidate the independence assumptions behind a simple generating function.

The banking laboratory implementations in this section are instructional examples. They were not separately executed or deployed.

## **16 — Technical summary, official references and next lesson**

### **16.1 Mathematical formula reference**

| Concept                              | Formula                                          |
| ------------------------------------ | ------------------------------------------------ |
| Change of base                       | \\(\log_bx=\ln x/\ln b\\)                        |
| Integer bit length                   | \\(\lfloor\log_2n\rfloor+1\\)                    |
| Arithmetic sum                       | \\(n(a_1+a_n)/2\\)                               |
| Triangular number                    | \\(n(n+1)/2\\)                                   |
| Unordered pair count                 | \\(n(n-1)/2\\)                                   |
| Sum of squares                       | \\(n(n+1)(2n+1)/6\\)                             |
| Sum of cubes                         | \\([n(n+1)/2]^2\\)                               |
| Finite geometric sum                 | \\(a(1-r^n)/(1-r)\\)                             |
| Infinite geometric sum               | \\(a/(1-r)\\), for \\(\|r\|<1\\)                 |
| Harmonic number                      | \\(H_n=\sum\_{i=1}^{n}1/i\\)                     |
| Harmonic bounds                      | \\(\ln(n+1)\le H_n\le1+\ln n\\)                  |
| Telescoping sum                      | \\(\sum\_{i=1}^{n}(a_i-a\_{i+1})=a_1-a\_{n+1}\\) |
| Halving-work identity                | \\(2n-\operatorname{popcount}(n)\\)              |
| Binary recursion-tree size           | \\(2^{d+1}-1\\)                                  |
| Coefficient convolution              | \\(c_k=\sum\_{i+j=k}a_ib_j\\)                    |
| Fibonacci generating function        | \\(x/(1-x-x^2)\\)                                |
| Ordered batching generating function | \\(1/(1-B(x))\\)                                 |

### **16.2 Complexity reference**

| Mathematical structure         | Typical growth                          |
| ------------------------------ | --------------------------------------- |
| Constant sum                   | \\(\Theta(n)\\)                         |
| Arithmetic sum                 | \\(\Theta(n^2)\\)                       |
| Sum of \\(p\\)-th powers       | \\(\Theta(n^{p+1})\\)                   |
| Repeated halving               | \\(\Theta(\log n)\\)                    |
| Geometrically shrinking work   | \\(\Theta(n)\\)                         |
| Harmonic sum                   | \\(\Theta(\log n)\\)                    |
| Divisor-enumeration work       | \\(\Theta(n\log n)\\)                   |
| Grouped divisor counting       | \\(O(\sqrt n)\\) arithmetic steps       |
| Full binary recursion          | \\(\Theta(2^d)\\)                       |
| Direct convolution             | \\(\Theta(pq)\\) arithmetic operations  |
| Dense truncated convolution    | \\(\Theta(K^2)\\) arithmetic operations |
| Fixed-size batching recurrence | \\(\Theta(n)\\) arithmetic operations   |

### **16.3 The engineering analysis workflow**

1

**Define the input**

Identify input dimensions, encoded size and valid domains.

2

**Define the cost model**

Choose comparisons, additions, allocations, page visits or another measurable operation.

3

**Translate control flow**

Express loops and recursive calls as sums, logarithms or recurrences.

4

**Derive the mathematical result**

Obtain exact counts, closed forms and asymptotic bounds.

5

**Prove correctness**

Establish invariants, termination and mathematical equivalence.

6

**Validate independently**

Compare instrumented execution against formulas or independent oracles.

7

**Benchmark**

Measure actual elapsed time separately from abstract work.

8

**Optimize**

Exploit mathematical structure without changing required semantics.

### **16.4 Actual execution evidence and limitations**

| Validation item                           | Status                                   |
| ----------------------------------------- | ---------------------------------------- |
| Canonical roadmap title and scope         | Confirmed from updated roadmap           |
| Loop-count experiment                     | 257 input cases passed                   |
| Exact convolution experiment              | 9,600 comparisons passed                 |
| Batch-count recurrence versus enumeration | 13 input cases passed                    |
| Python triangular-loop benchmark          | 20 timing samples collected              |
| Complete standalone Python listing        | Not separately executed                  |
| Complete C# listing                       | Not compiled or executed                 |
| Banking laboratory listings               | Not separately executed                  |
| Runtime source-code audit                 | References provided; not freshly audited |

The actual experiments used CPython 3.13.5 on x86-64. The .NET SDK was unavailable.

I selected the coefficient domain \\(\\{-1,0,1\\}\\), sequence lengths zero through three, loop inputs zero through 256, batch sizes one and two for exhaustive validation, and the triangular-loop benchmark sizes. These were lesson-local engineering decisions rather than requirements explicitly specified in the roadmap.

The previous lesson's proposed probability and combinatorics scope was not carried over wholesale because it conflicts with the confirmed canonical Lesson 010 topic. Combinatorial counting was included where required for generating functions and recurrences.

### **16.5 Official and academic references**

| Reference                                                                                                                                                  | Subject                                          |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------ |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)   | Summations, recurrences and discrete mathematics |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                 | Algorithm analysis                               |
| [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com) | Advanced mathematical algorithm analysis         |
| [Python math](https://docs.python.org/3/library/math.html?utm_source=chatgpt.com)                                                                          | Mathematical operations and accurate summation   |
| [Python fractions](https://docs.python.org/3/library/fractions.html?utm_source=chatgpt.com)                                                                | Exact rational arithmetic                        |
| [Python integer methods](https://docs.python.org/3/library/stdtypes.html?utm_source=chatgpt.com#additional-methods-on-integer-types)                       | Bit length and population count                  |
| [Python timeit](https://docs.python.org/3/library/timeit.html?utm_source=chatgpt.com)                                                                      | Controlled timing experiments                    |
| [Microsoft BigInteger](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.biginteger?utm_source=chatgpt.com)                                     | Arbitrary-precision arithmetic                   |
| [Microsoft BitOperations](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.bitoperations?utm_source=chatgpt.com)                               | Integer bit operations                           |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                     | .NET performance benchmarking                    |
| [Algorithms — tamnd](https://brain.tamnd.com/programming/algorithms/?utm_source=chatgpt.com)                                                               | Supplementary algorithm reference                |

### **16.6 Recommended textbooks**

**Concrete Mathematics**

Particularly relevant to this lesson: sums, integer functions, number theory, binomial coefficients, generating functions and asymptotic techniques.

**generatingfunctionology**

A specialized mathematical reference for formal generating functions, coefficient extraction and combinatorial recurrences.

**Introduction to Algorithms**

A foundational reference for growth functions, summations, recurrence relations and algorithmic complexity.

### **16.7 Central principle**

The most important conclusion from Lesson 010 is:

**Algorithmic complexity is derived from mathematical structure, not from the superficial appearance of source code.**

A nested loop is not automatically quadratic. A logarithmic number of stages does not automatically imply logarithmic total work. An exponential number of possible solutions does not necessarily require exponential work to count them.

The correct analysis depends on the actual workload, input representation, arithmetic model and required output.

# **Next lesson**

## **Lesson 011 — Asymptotic Time Complexity**

The canonical title and scope have also been confirmed from the updated roadmap.&#x20;

dsa-engineering-master-roadmap(1).md



Lesson 011 will build directly on the logarithms, summations and growth functions established here.

The required coverage includes:

- Formal Big-O, Big-Omega and Big-Theta definitions.
- Little-o and little-omega notation.
- Upper, lower and tight asymptotic bounds.
- Mathematical constants \\(c\\) and \\(n_0\\).
- Best-case, worst-case and average-case complexity.
- Dominant terms and asymptotic simplification.
- Multiple independent input dimensions.
- Comparison-based lower-bound foundations.
- Polynomial, quasipolynomial and exponential complexity.
- Pseudopolynomial algorithms and encoded input length.
- Introduction to P, NP, NP-hard and NP-complete.
- Polynomial-time certificate verification.
- Tractability and limitations of empirical extrapolation.
- Standalone instrumented C# and Python implementations.
- Polynomial and exponential toy solvers.
- Independent witness verification.
- Deterministic software validation and actual performance experiments.
- Enterprise banking scalability laboratories.

## **Reusable Lesson 011 prompt**

Start Lesson 011 — Asymptotic Time Complexity.

Continue Phase 02 — Discrete Mathematics & Complexity Analysis.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Teach me in full technical detail, including formal Big-O, Big-Omega, Big-Theta, little-o and little-omega notation, asymptotic upper and lower bounds, constants and thresholds, mathematical proofs, dominant terms, best-case, worst-case and average-case complexity, independent input dimensions, comparison-based lower bounds, polynomial, quasipolynomial, exponential and pseudopolynomial complexity, encoded input length, tractability, P, NP, NP-hard, NP-complete and polynomial-time certificate verification.

Include internal diagrams, mathematical derivations, worked execution traces, standalone C# and Python implementations of instrumented linear and quadratic scans, polynomial and exponential toy solvers, independent witness verification, exhaustive small-state software validation, controlled performance benchmarks, growth curves and enterprise banking scalability laboratories.

Distinguish actual execution results from analytical evidence and conceptual architecture.

No cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

&#x20;Copy promptStart Lesson 011&#x20;
