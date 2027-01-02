# **Lesson 013 — Recurrences & Master Theorem**

## **01 — Learning objectives and prerequisites**

The canonical title in our updated **DSA Engineering Master Roadmap** is **Recurrences & Master Theorem**, rather than the Best-Case, Worst-Case & Average-Case Analysis title proposed at the end of Lesson 012.

I have confirmed this against the latest roadmap and updated 16-section lesson standard. We will prioritize the canonical recurrence syllabus and incorporate input-sensitive analysis, randomized algorithms and expected running time where they are relevant to recursive algorithms.&#x20;

dsa-engineering-master-roadmap(1).md

dsa-lesson-standard(1).md



We continue **Phase 02 — Discrete Mathematics & Complexity Analysis**.

### **1.1 Why recurrence relations matter**

In previous lessons, we analyzed algorithms using operation counts, mathematical summations, asymptotic notation and memory accounting.

However, many important algorithms do not solve a problem directly. Instead, they:

1. Divide a problem into smaller subproblems.
2. Solve those subproblems recursively.
3. Combine their results.
4. Return the solution to the original problem.

This creates a mathematical dependency between the cost of a problem and the cost of smaller instances of that problem.

For example, merge sort divides an array into two halves, sorts each half recursively and merges the results.

\\[ T(n)=2T(n/2)+\Theta(n) \\]

This is a **recurrence relation**.

Solving it gives:

\\[ T(n)\in\Theta(n\log n) \\]

Understanding how to derive this result, rather than simply memorizing it, is the central objective of this lesson.

### **1.2 Prerequisite knowledge**

| Lesson                                       | Required foundation                              |
| -------------------------------------------- | ------------------------------------------------ |
| 005 — Algorithm Correctness & Invariants     | Inductive reasoning and termination              |
| 009 — Discrete Mathematics for DSA           | Mathematical functions, sequences and summations |
| 010                                          | Asymptotic analysis                              |
| 011                                          | Time complexity and operation counting           |
| 012 — Space Complexity & Resource Accounting | Recursion depth and live memory                  |

### **1.3 Learning objectives**

| Area                     | Technical coverage                                            |
| ------------------------ | ------------------------------------------------------------- |
| Recurrence fundamentals  | Recursive definitions, initial conditions, domains            |
| Mathematical methods     | Expansion, iteration, substitution, recursion trees           |
| Divide and conquer       | Balanced and unbalanced decomposition                         |
| Master Theorem           | Derivation, three cases, regularity conditions                |
| Advanced recurrences     | Characteristic roots and generating functions                 |
| Unequal partitions       | Akra–Bazzi theorem overview                                   |
| Input-sensitive analysis | Best, worst and expected recursive costs                      |
| Resource accounting      | Stack depth, total calls, peak live memory                    |
| Implementation           | Exact recurrence evaluators and work counters                 |
| Engineering laboratories | Banking reconciliation, partition skew, recursive aggregation |

### **1.4 The central distinction**

Consider these four recurrences:

| Recurrence           | Tight asymptotic bound |
| -------------------- | ---------------------- |
| \\(T(n)=T(n-1)+1\\)  | \\(\Theta(n)\\)        |
| \\(T(n)=T(n/2)+1\\)  | \\(\Theta(\log n)\\)   |
| \\(T(n)=2T(n/2)+1\\) | \\(\Theta(n)\\)        |
| \\(T(n)=2T(n/2)+n\\) | \\(\Theta(n\log n)\\)  |

Although all four describe recursive computations, their resource requirements differ substantially.

By the end of this lesson, you should understand the mathematical mechanisms responsible for each growth rate.

## **02 — Fundamental concepts and terminology**

### **2.1 What is a recurrence relation?**

A recurrence relation defines a sequence or function using previously defined values of that sequence or function.

For example:

\\[ F_n=F\_{n-1}+F\_{n-2} \\]

with:

\\[ F_0=0,\qquad F_1=1 \\]

defines the Fibonacci sequence.

The recurrence specifies the relationship between values. The initial conditions establish where the relationship begins.

A recurrence without sufficient initial conditions generally does not uniquely define a sequence.

### **2.2 Recursive function versus recurrence relation**

A recursive function is executable software.

```python
def factorial(n: int) -> int:
    if n < 0:
        raise ValueError("Negative input")

    if n <= 1:
        return 1

    return n * factorial(n - 1)
```

Its mathematical value recurrence is:

\\[ F(n)=nF(n-1) \\]

Its operation-count recurrence, assuming one multiplication per non-base call, is:

\\[ M(n)=M(n-1)+1 \\]

Its recursion-depth recurrence is:

\\[ D(n)=D(n-1)+1 \\]

These describe three different properties of the same function.

| Recurrence            | Describes                                    |
| --------------------- | -------------------------------------------- |
| Value recurrence      | Returned mathematical result                 |
| Time recurrence       | Computational work                           |
| Space recurrence      | Maximum working storage                      |
| Call recurrence       | Number of function invocations               |
| Allocation recurrence | Memory allocated throughout execution        |
| Span recurrence       | Critical-path work in a parallel computation |

Never assume that a recurrence describing the returned value also describes the execution cost.

### **2.3 Anatomy of a divide-and-conquer recurrence**

The standard form is:

\\[ \boxed{T(n)=aT(n/b)+f(n)} \\]

For merge sort:

\\[ a=2,\quad b=2,\quad f(n)\in\Theta(n) \\]

For binary search:

\\[ a=1,\quad b=2,\quad f(n)\in\Theta(1) \\]

For recursive matrix multiplication using eight ordinary block multiplications:

\\[ a=8,\quad b=2,\quad f(n)\in\Theta(n^2) \\]

Here, \\(n\\) denotes the matrix dimension rather than the total number of elements.

The meaning of the input-size variable must always be defined before constructing the recurrence.

### **2.4 Recurrence classifications**

| Classification              | Example                       |
| --------------------------- | ----------------------------- |
| Decrease by constant        | \\(T(n)=T(n-1)+n\\)           |
| Decrease by factor          | \\(T(n)=T(n/2)+1\\)           |
| Balanced divide and conquer | \\(T(n)=2T(n/2)+n\\)          |
| Unequal divide and conquer  | \\(T(n)=T(n/3)+T(2n/3)+n\\)   |
| Multiple previous terms     | \\(T(n)=T(n-1)+T(n-2)+1\\)    |
| Linear homogeneous          | \\(F_n=2F\_{n-1}+3F\_{n-2}\\) |
| Linear nonhomogeneous       | \\(F_n=2F\_{n-1}+n\\)         |
| Nonlinear                   | \\(F_n=F\_{n-1}^2+1\\)        |
| Probabilistic               | Expected quicksort cost       |

Different recurrence classes require different solution techniques.

The Master Theorem is not a universal recurrence solver.

### **2.5 Divide and conquer versus decrease and conquer**

**Divide and conquer**

\\(2T(n/2)+f(n)\\)

**Decrease and conquer**

\\(T(n/2)+f(n)\\)

Divide and conquer creates multiple recursive subproblems.

Decrease and conquer solves one smaller subproblem.

This difference affects total work even when the maximum recursion depth is identical.

### **2.6 Base cases and termination**

A valid recursive algorithm needs a well-founded progression toward a base case.

For example:

\\[ T(n)=2T(\lfloor n/2\rfloor)+n,\quad n>1 \\]

\\[ T(0)=T(1)=1 \\]

The argument strictly decreases whenever \\(n>1\\).

By contrast:

```python
def broken(n):
    if n == 0:
        return

    broken(n)
```

does not progress toward its base case for positive inputs.

The corresponding cost cannot be described as a finite terminating computation.

### **2.7 Exact versus asymptotic recurrences**

An exact recurrence might be:

\\[ T(n)=2T(n/2)+3n+5 \\]

An asymptotic recurrence might be:

\\[ T(n)=2T(n/2)+\Theta(n) \\]

The first permits exact calculations when the base case and domain are known.

The second deliberately abstracts away constant factors and lower-order terms.

Both are useful, but they answer different questions.

## **03 — Mathematical foundations**

### **3.1 Method 1 — Repeated substitution and expansion**

Consider:

\\[ T(n)=T(n-1)+c \\]

with:

\\[ T(1)=d \\]

Expand:

\\[ T(n)=T(n-2)+2c \\]

\\[ T(n)=T(n-3)+3c \\]

After \\(k\\) expansions:

\\[ T(n)=T(n-k)+kc \\]

The base case is reached when:

\\[ n-k=1 \\]

Therefore:

\\[ k=n-1 \\]

Substitute:

\\[ \boxed{T(n)=d+c(n-1)} \\]

For positive constant \\(c\\):

\\[ T(n)\in\Theta(n) \\]

### **3.2 Linear decrement with increasing work**

Consider:

\\[ T(n)=T(n-1)+n \\]

\\[ T(1)=1 \\]

Expanding:

\\[ T(n)=n+(n-1)+(n-2)+\cdots+1 \\]

Using the arithmetic-series identity:

\\[ \boxed{T(n)=\frac{n(n+1)}2} \\]

Therefore:

\\[ T(n)\in\Theta(n^2) \\]

For \\(n=1000\\):

\\[ T(1000)=500500 \\]

This recurrence appears in algorithms that process one element, then scan or process the remaining elements recursively.

### **3.3 Geometric decrement**

Consider:

\\[ T(n)=T(n/2)+1 \\]

Assume:

\\[ n=2^h,\qquad T(1)=1 \\]

Repeated expansion gives:

\\[ T(n)=T(n/2^k)+k \\]

The base case is reached when:

\\[ \frac n{2^k}=1 \\]

Therefore:

\\[ k=\log_2n \\]

and:

\\[ \boxed{T(n)=1+\log_2n} \\]

This is the fundamental recurrence behind logarithmic search.

### **3.4 Geometric decrement with linear local work**

Now consider:

\\[ T(n)=T(n/2)+n \\]

with \\(T(1)=1\\) and \\(n=2^h\\).

Expanding:

\\[ T(n)=n+\frac n2+\frac n4+\cdots+1 \\]

The finite geometric-series identity is:

\\[ \sum\_{i=0}^{h}r^i = \frac{1-r^{h+1}}{1-r} \\]

Using \\(r=1/2\\):

\\[ T(n)=2n-1 \\]

Therefore:

\\[ \boxed{T(n)\in\Theta(n)} \\]

A logarithmic recursion depth does not automatically imply logarithmic running time.

The work performed at each level must also be considered.

### **3.5 Method 2 — Recursion trees**

Consider:

\\[ T(n)=2T(n/2)+n \\]

with \\(T(1)=1\\).

For \\(n=8\\):

At level \\(i\\):

- Number of subproblems: \\(2^i\\).
- Size of each subproblem: \\(n/2^i\\).
- Local work per subproblem: \\(n/2^i\\).

Thus:

\\[ W_i=2^i\frac n{2^i}=n \\]

There are:

\\[ \log_2n+1 \\]

levels including the leaves.

Therefore:

\\[ \boxed{T(n)=n(\log_2n+1)} \\]

and:

\\[ T(n)\in\Theta(n\log n) \\]

### **3.6 General recursion-tree derivation**

Consider:

\\[ T(n)=aT(n/b)+cn^d \\]

Assume:

\\[ n=b^h,\quad a\ge1,\quad b>1,\quad c>0 \\]

and a positive constant base cost:

\\[ T(1)=t_0 \\]

The tree height is:

\\[ h=\log_bn \\]

At level \\(i\\):

\\[ N_i=a^i \\]

\\[ n_i=\frac n{b^i} \\]

The total nonrecursive work is:

\\[ W_i=a^ic\left(\frac n{b^i}\right)^d \\]

Simplify:

\\[ \boxed{W_i=cn^d\left(\frac a{b^d}\right)^i} \\]

The number of leaves is:

\\[ a^h=a^{\log_bn} \\]

Using logarithmic identities:

\\[ \boxed{a^{\log_bn}=n^{\log_ba}} \\]

Therefore, the complete exact expression under these assumptions is:

\\[ T(n)=cn^d \sum\_{i=0}^{h-1} \left(\frac a{b^d}\right)^i +t_0n^{\log_ba} \\]

This formula is the mathematical foundation of the polynomial cases of the Master Theorem.

### **3.7 Three possible recursion-tree behaviors**

Define:

\\[ p=\log_ba \\]

and:

\\[ r=\frac a{b^d}=b^{p-d} \\]

There are three possibilities.

**Leaf-dominated tree:&#x20;**\\(r>1\\)

Work grows toward the leaves.

\\(T(n)\in\Theta(n^p)\\)

**Balanced tree:&#x20;**\\(r=1\\)

Each level contributes the same asymptotic work.

\\(T(n)\in\Theta(n^p\log n)\\)

**Root-dominated tree:&#x20;**\\(r<1\\)

Work decreases geometrically toward the leaves.

\\(T(n)\in\Theta(n^d)\\)

### **3.8 Master Theorem — Formal statement**

For a recurrence of the form:

\\[ T(n)=aT(n/b)+f(n) \\]

where \\(a\ge1\\), \\(b>1\\) are constants, \\(f(n)\\) is asymptotically nonnegative and the base cost is positive and bounded, define:

\\[ p=\log_ba \\]

The classical Master Theorem provides three principal cases.

| Case | Condition                                              | Solution                |
| ---- | ------------------------------------------------------ | ----------------------- |
| 1    | \\(f(n)=O(n^{p-\epsilon})\\) for some \\(\epsilon>0\\) | \\(\Theta(n^p)\\)       |
| 2    | \\(f(n)=\Theta(n^p)\\)                                 | \\(\Theta(n^p\log n)\\) |
| 3    | \\(f(n)=\Omega(n^{p+\epsilon})\\) and regularity holds | \\(\Theta(f(n))\\)      |

The regularity condition for Case 3 is:

\\[ af(n/b)\le cf(n) \\]

for some constant \\(c<1\\) and all sufficiently large \\(n\\).

The condition ensures that total work decreases sufficiently quickly as the recursion moves downward.

### **3.9 Master Theorem Case 1 — Recursive work dominates**

Consider:

\\[ T(n)=8T(n/2)+n^2 \\]

Calculate:

\\[ p=\log_28=3 \\]

Compare:

\\[ f(n)=n^2 \\]

with:

\\[ n^p=n^3 \\]

The local work is polynomially smaller.

Choose:

\\[ \epsilon=1 \\]

Then:

\\[ n^2=O(n^{3-1}) \\]

Therefore:

\\[ \boxed{T(n)\in\Theta(n^3)} \\]

This is the standard recursive block matrix multiplication complexity.

### **3.10 Master Theorem Case 2 — Balanced work**

Consider:

\\[ T(n)=2T(n/2)+n \\]

Calculate:

\\[ p=\log_22=1 \\]

Since:

\\[ f(n)=\Theta(n^p) \\]

we obtain:

\\[ \boxed{T(n)\in\Theta(n\log n)} \\]

This is the conventional merge-sort recurrence.

### **3.11 Master Theorem Case 3 — Local work dominates**

Consider:

\\[ T(n)=2T(n/2)+n^2 \\]

Calculate:

\\[ p=1 \\]

Since:

\\[ n^2=\Omega(n^{1+1}) \\]

the polynomial-gap condition holds.

Check regularity:

\\[ 2f(n/2)=2(n/2)^2 \\]

\\[ =\frac{n^2}{2} \\]

Thus:

\\[ 2f(n/2)=\frac12f(n) \\]

Choose \\(c=1/2\\).

Therefore:

\\[ \boxed{T(n)\in\Theta(n^2)} \\]

### **3.12 Interactive Master Theorem explorer**

### **Explore divide-and-conquer recurrences**

\\[ T(n)=2T(n/2)+n^{1} \\]

Subproblems (a)2

Reduction factor (b)2

Local work exponent (d): 1.0Tree height: 5

Critical exponent

# **1.0000**

Input size

# **32**

Master Theorem case

## **Case 2**

Dominant growth\\(\Theta(n^{1}\log n)\\)

**Work at each recursion level**

Level 0 · 1 nodes

32

Level 1 · 2 nodes

32

Level 2 · 4 nodes

32

Level 3 · 8 nodes

32

Level 4 · 16 nodes

32

Level 5 · 32 nodes

32

**Total modeled work**

**192**

Assumes n is an exact power of b, unit coefficients and a base-case cost of one.

### **3.13 Extended Master Theorem**

A common extension handles logarithmic factors.

Suppose:

\\[ f(n)=\Theta(n^p\log^kn) \\]

Then, under the corresponding regularity and recurrence assumptions:

\\[ T(n)= \begin{cases} \Theta(n^p\log^{k+1}n),&k>-1\\\ \Theta(n^p\log\log n),&k=-1\\\ \Theta(n^p),&k<-1 \end{cases} \\]

For example:

\\[ T(n)=2T(n/2)+n\log n \\]

Here:

\\[ p=1,\quad k=1 \\]

Therefore:

\\[ \boxed{T(n)\in\Theta(n\log^2n)} \\]

Another example:

\\[ T(n)=2T(n/2)+\frac n{\log n} \\]

for sufficiently large \\(n\\), with separately defined small base cases.

Here:

\\[ k=-1 \\]

Therefore:

\\[ \boxed{T(n)\in\Theta(n\log\log n)} \\]

The classical three-case theorem alone does not cover every logarithmic boundary case.

### **3.14 When the Master Theorem cannot be applied**

| Recurrence                  | Reason                                      |
| --------------------------- | ------------------------------------------- |
| \\(T(n)=T(n-1)+n\\)         | Subproblem shrinks by subtraction           |
| \\(T(n)=T(n/3)+T(2n/3)+n\\) | Unequal subproblem sizes                    |
| \\(T(n)=T(n-1)+T(n-2)\\)    | Not fixed-factor decomposition              |
| \\(T(n)=nT(n/2)+n\\)        | Subproblem count is not constant            |
| \\(T(n)=T(\sqrt n)+1\\)     | Reduction is not by a constant factor       |
| \\(T(n)=2T(n/2)+n/\log n\\) | Classical polynomial-gap cases do not apply |

Do not force an algorithm into the Master Theorem when its recurrence does not satisfy the theorem's assumptions.

### **3.15 Method 3 — Substitution proof**

The substitution method consists of:

- Guessing an asymptotic or exact bound.
- Establishing a suitable induction hypothesis.
- Substituting that hypothesis into the recurrence.
- Proving that the desired bound follows.

Consider:

\\[ T(n)=2T(n/2)+n,\qquad T(1)=1 \\]

Guess:

\\[ T(n)=n\log_2n+n \\]

Assume the formula holds for \\(n/2\\).

Then:

\\[ T(n/2)=\frac n2\log_2(n/2)+\frac n2 \\]

Substitute:

\\[ T(n)=2\left[ \frac n2\log_2(n/2)+\frac n2 \right]+n \\]

\\[ =n(\log_2n-1)+n+n \\]

\\[ =n\log_2n+n \\]

The base case also holds:

\\[ T(1)=1\log_21+1=1 \\]

Therefore, by induction over powers of two:

\\[ \boxed{T(n)=n\log_2n+n} \\]

A recursion tree helps discover the solution. Substitution helps prove it.

### **3.16 Characteristic roots for linear recurrences**

Consider a second-order linear homogeneous recurrence:

\\[ F_n=c_1F\_{n-1}+c_2F\_{n-2} \\]

Assume a solution of the form:

\\[ F_n=r^n \\]

Substitute:

\\[ r^n=c_1r^{n-1}+c_2r^{n-2} \\]

The characteristic equation is:

\\[ \boxed{r^2-c_1r-c_2=0} \\]

For Fibonacci:

\\[ F_n=F\_{n-1}+F\_{n-2} \\]

the characteristic equation is:

\\[ r^2-r-1=0 \\]

The roots are:

\\[ \varphi=\frac{1+\sqrt5}{2} \\]

\\[ \psi=\frac{1-\sqrt5}{2} \\]

The general solution is:

\\[ F_n=A\varphi^n+B\psi^n \\]

Applying \\(F_0=0\\) and \\(F_1=1\\) yields Binet's formula:

\\[ \boxed{ F_n=\frac{\varphi^n-\psi^n}{\sqrt5} } \\]

Since \\(|\psi|<1\\):

\\[ F_n\in\Theta(\varphi^n) \\]

This describes Fibonacci values. The cost of naive recursive Fibonacci requires a separate recurrence, which happens to have the same exponential growth order.

### **3.17 Repeated characteristic roots**

Consider:

\\[ F_n=2F\_{n-1}-F\_{n-2} \\]

The characteristic equation is:

\\[ r^2-2r+1=0 \\]

\\[ (r-1)^2=0 \\]

The root \\(r=1\\) has multiplicity two.

The general solution is:

\\[ F_n=(A+Bn)1^n \\]

\\[ =A+Bn \\]

With \\(F_0=0\\) and \\(F_1=1\\):

\\[ F_n=n \\]

Repeated roots introduce polynomial factors into the solution.

### **3.18 Generating functions**

A generating function encodes a sequence as a formal power series:

\\[ G(x)=\sum\_{n=0}^{\infty}F_nx^n \\]

For Fibonacci:

\\[ G(x)=x+x^2+2x^3+3x^4+\cdots \\]

Using the recurrence:

\\[ G(x)-x=xG(x)+x^2G(x) \\]

Rearrange:

\\[ G(x)(1-x-x^2)=x \\]

Therefore:

\\[ \boxed{G(x)=\frac{x}{1-x-x^2}} \\]

The recurrence has been transformed into an algebraic expression.

Generating functions are especially useful in combinatorial enumeration, counting problems and advanced algorithm analysis.

They can be manipulated as formal power series without requiring numerical convergence.

### **3.19 Unequal partitions and the Akra–Bazzi theorem**

Consider:

\\[ T(n)=T(n/3)+T(2n/3)+n \\]

The classical Master Theorem does not apply directly.

The Akra–Bazzi theorem handles a broader family:

\\[ T(x)=\sum\_{i=1}^{k}a_iT(b_ix+h_i(x))+g(x) \\]

where:

\\[ a_i>0,\qquad 0\<b_i<1 \\]

Under appropriate regularity, perturbation and growth conditions, solve for \\(p\\):

\\[ \boxed{\sum\_{i=1}^{k}a_ib_i^p=1} \\]

Then:

\\[ \boxed{ T(x)\in\Theta\left( x^p\left[ 1+\int_1^x\frac{g(u)}{u^{p+1}}\\,du \right] \right) } \\]

For the unequal split:

\\[ (1/3)^p+(2/3)^p=1 \\]

Clearly:

\\[ p=1 \\]

Since \\(g(u)=u\\):

\\[ T(n)\in\Theta\left( n\left[1+\int_1^n\frac1u\\,du\right] \right) \\]

\\[ =\Theta(n(1+\ln n)) \\]

Therefore:

\\[ \boxed{T(n)\in\Theta(n\log n)} \\]

A partition does not need to be exactly balanced to achieve \\(n\log n\\) complexity. It must shrink sufficiently consistently.

### **3.20 Akra–Bazzi theorem — Additional worked examples**

Consider:

\\[ T(n)=T(n/2)+T(n/4)+n \\]

We must solve:

\\[ (1/2)^p+(1/4)^p=1 \\]

Let:

\\[ y=2^{-p} \\]

Then:

\\[ y+y^2=1 \\]

Solving the quadratic equation:

\\[ y=\frac{\sqrt5-1}{2} \\]

Therefore:

\\[ p=\log_2\varphi\approx0.69424 \\]

The nonrecursive work is linear:

\\[ g(n)=n \\]

Applying Akra–Bazzi:

\\[ T(n)\in\Theta\left( n^p\left[1+\int_1^n u^{-p}\\,du\right] \right) \\]

Since \\(p<1\\):

\\[ \int_1^n u^{-p}\\,du = \frac{n^{1-p}-1}{1-p} \\]

Therefore:

\\[ T(n)\in\Theta(n^pn^{1-p}) \\]

\\[ \boxed{T(n)\in\Theta(n)} \\]

The linear local work dominates the recursive contribution.

### **3.21 Akra–Bazzi assumptions**

The theorem is more general than the Master Theorem, but it still has mathematical restrictions.

A common formulation requires:

- Positive constant coefficients \\(a_i\\).
- Constant reduction factors \\(0\<b_i<1\\).
- Bounded positive base-case costs.
- Suitable polynomial-growth conditions on \\(g(x)\\).
- Sufficiently small perturbations, commonly \\(h_i(x)=O(x/\log^2x)\\).

Ordinary floor and ceiling adjustments are covered by suitable formulations because their perturbations are bounded.

The theorem does not automatically solve arbitrary data-dependent, nonlinear or probabilistic recurrences.

### **3.22 Numerical solution of the critical exponent**

The Akra–Bazzi critical exponent satisfies:

\\[ F(p)=\sum\_{i=1}^ka_ib_i^p-1=0 \\]

Its derivative is:

\\[ F'(p)= \sum\_{i=1}^ka_ib_i^p\ln b_i \\]

Since every \\(b_i\\) lies strictly between zero and one:

\\[ \ln b_i<0 \\]

Consequently:

\\[ F'(p)<0 \\]

The function is strictly decreasing.

This permits numerical root-finding using binary search or Newton's method.

For example:

```python
def critical_exponent(terms):
    if not terms:
        raise ValueError("Empty recurrence")

    if any(a <= 0 or not 0 < b < 1
           for a, b in terms):
        raise ValueError("Invalid coefficients")

    def f(p):
        return sum(a * b ** p
                   for a, b in terms) - 1

    low, high = -1.0, 1.0

    while f(low) < 0:
        low *= 2

    while f(high) > 0:
        high *= 2

    for _ in range(80):
        mid = (low + high) / 2

        if f(mid) > 0:
            low = mid
        else:
            high = mid

    return (low + high) / 2


print(critical_exponent([
    (1, 0.5),
    (1, 0.25)
]))
```

Expected result:

```plaintext
0.694241913630617...
```

This is an illustrative numerical solver using floating-point arithmetic, not a symbolic proof engine.

### **3.23 Nonstandard recurrence: square-root reduction**

Consider:

\\[ T(n)=T(\sqrt n)+1 \\]

with a constant base case for \\(n\le2\\).

After \\(k\\) recursive reductions:

\\[ n_k=n^{1/2^k} \\]

The base case is reached when:

\\[ n^{1/2^k}\le2 \\]

Taking logarithms:

\\[ \frac{\log_2n}{2^k}\le1 \\]

Therefore:

\\[ 2^k\ge\log_2n \\]

and:

\\[ k\ge\log_2\log_2n \\]

Thus:

\\[ \boxed{T(n)\in\Theta(\log\log n)} \\]

This recurrence is important in advanced data structures that recursively reduce the universe size.

## **04 — Internal architecture and memory layout**

### **4.1 Recursive execution is a state machine**

Every recursive invocation conceptually maintains:

| State              | Purpose                                      |
| ------------------ | -------------------------------------------- |
| Input parameters   | Identify the current subproblem              |
| Local variables    | Store temporary computation state            |
| Continuation       | Determine what happens after a child returns |
| Partial results    | Retain results from completed children       |
| Return destination | Deliver the result to the caller             |

Consider:

```python
def work(n):
    if n <= 1:
        return 1

    left = work(n // 2)
    right = work(n // 2)

    return left + right + n
```

The parent invocation must remain logically active while its children execute.

### **4.2 Recursion tree versus execution stack**

**Logical recursion tree**

**Simultaneously active calls during leftmost traversal**

Seven total logical calls, but only three simultaneously active calls along the highlighted path.

The recursion tree describes the complete computation.

The execution stack describes the currently active path through that computation.

### **4.3 Stack depth recurrence**

For sequential balanced recursion:

\\[ D(n)=D(n/2)+1 \\]

with:

\\[ D(1)=1 \\]

Therefore:

\\[ D(n)=\log_2n+1 \\]

For a maximally unbalanced recursive partition:

\\[ D(n)=D(n-1)+1 \\]

Therefore:

\\[ D(n)=n \\]

These algorithms may create the same total number of calls while requiring very different maximum stack depths.

### **4.4 Balanced versus unbalanced recursive architecture**

**Balanced partition**

Depth: 4 frames

**Unbalanced partition**

Depth: 8 frames

Both trees contain eight leaves and seven internal nodes.

Their depth and distribution of local work are different.

### **4.5 Recursion using array ranges**

A recursive algorithm should not necessarily create new arrays for every subproblem.

Consider an input array:

```plaintext
[12, 35, 18, 40, 22, 10, 15, 30]
```

Instead of copying the elements, pass:

```plaintext
(array, start, end)
```

This preserves the same logical recursive decomposition while avoiding unnecessary subarray allocations.

For a balanced traversal with bounded-size frames:

\\[ S\_{\text{auxiliary}}(n)\in\Theta(\log n) \\]

For recursive slicing, the allocation and memory recurrence may be different.

### **4.6 Explicit stack versus implicit recursion**

A recursive computation can often be transformed into an iterative computation using an explicit stack.

```python
def count_tree_nodes(n):
    if n < 1:
        raise ValueError("Invalid size")

    pending = [n]
    calls = 0

    while pending:
        size = pending.pop()
        calls += 1

        if size > 1:
            left = size // 2

            pending.append(size - left)
            pending.append(left)

    return calls
```

The explicit stack stores pending subproblems.

This avoids dependence on the language's recursive call-depth limit, but does not automatically eliminate the algorithm's underlying storage requirements.

The order in which children are pushed also affects the maximum number of pending entries.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 General divide-and-conquer algorithm**

```plaintext
SOLVE(problem)

    IF problem is a base case
        RETURN direct solution

    subproblems ← DIVIDE(problem)

    results ← empty collection

    FOR EACH subproblem

        result ← SOLVE(subproblem)

        STORE result

    RETURN COMBINE(results)
```

Receive problem of size nBase case?Return direct resultDivide into subproblemsSolve first subproblemSolve remaining subproblemsCombine child resultsReturn parent resultYesNo

The recurrence must account for the cost of dividing, solving and combining.

\\[ T(n)= \sum\_{i=1}^{a}T(n_i) +D(n)+C(n) \\]

Here, \\(D(n)\\) is division work and \\(C(n)\\) is combination work.

### **5.2 Exact work-counting model**

We will use a synthetic recursive workload throughout the implementation sections.

For each problem of size \\(n\\):

- If \\(n=1\\), charge one work unit.
- Otherwise, charge \\(n\\) local work units.
- Divide into two positive-size subproblems.
- Recursively process both.

Balanced decomposition:

\\[ B(n)=B(\lfloor n/2\rfloor) +B(\lceil n/2\rceil)+n \\]

Unbalanced decomposition:

\\[ U(n)=U(1)+U(n-1)+n \\]

Both have:

\\[ B(1)=U(1)=1 \\]

The implementations will return three measurements:

\\[ (\text{modeled work},\text{calls},\text{depth}) \\]

The work counter charges the mathematical cost without physically executing \\(n\\) operations at each node.

This distinction will be important when interpreting benchmarks.

### **5.3 Balanced partition pseudocode**

```plaintext
BALANCED(n)

    IF n = 1
        RETURN (1, 1, 1)

    leftSize ← floor(n / 2)

    rightSize ← n - leftSize

    left ← BALANCED(leftSize)

    right ← BALANCED(rightSize)

    work ← left.work + right.work + n

    calls ← left.calls + right.calls + 1

    depth ← max(left.depth, right.depth) + 1

    RETURN (work, calls, depth)
```

### **5.4 Interactive recursive workload explorer**

### **Recursive work and partitioning**

Input size: 16

BalancedUnbalanced

Modeled work

# **80**

Total calls

# **31**

Depth

# **5**

Level 0 · 1 calls

16 units

Level 1 · 2 calls

16 units

Level 2 · 4 calls

16 units

Level 3 · 8 calls

16 units

Level 4 · 16 calls

16 units

Each node charges its problem size as work. Completed leaves do not appear at subsequent levels.

### **5.5 Recursive work versus parallel span**

Suppose both child subproblems can execute concurrently.

Total work remains:

\\[ W(n)=2W(n/2)+n \\]

Therefore:

\\[ W(n)\in\Theta(n\log n) \\]

But if the combination step remains sequential, the critical-path recurrence becomes:

\\[ P(n)=P(n/2)+n \\]

Therefore:

\\[ P(n)\in\Theta(n) \\]

The theoretical parallelism is:

\\[ \frac{W(n)}{P(n)} \in\Theta(\log n) \\]

For \\(q\\) processors, an idealized lower bound on execution time is:

\\[ T_q(n)\ge \max\left( \frac{W(n)}q,P(n) \right) \\]

Real execution also includes scheduling, synchronization, memory bandwidth and communication costs.

This distinction is particularly important for distributed data processing and parallel database execution.

## **06 — Step-by-step worked examples**

### **6.1 Balanced recursive processing**

Consider eight banking transactions:

| Transaction | Amount in cents |
| ----------- | --------------- |
| TX001       | 1200            |
| TX002       | -300            |
| TX003       | 800             |
| TX004       | 400             |
| TX005       | -500            |
| TX006       | 2000            |
| TX007       | -100            |
| TX008       | 600             |

Suppose a reconciliation algorithm performs one unit of processing per transaction at every recursive partition level.

For the balanced partition:

| Level     | Subproblem sizes | Local work |
| --------- | ---------------- | ---------- |
| 0         | 8                | 8          |
| 1         | 4, 4             | 8          |
| 2         | 2, 2, 2, 2       | 8          |
| 3         | Eight singletons | 8          |
| **Total** | **15 calls**     | **32**     |

The exact modeled cost is:

\\[ B(8)=8(\log_28+1) \\]

\\[ =8(3+1)=32 \\]

Maximum recursion depth:

\\[ D(8)=4 \\]

### **6.2 Unbalanced recursive processing**

Now suppose the partitioning rule separates one transaction from all remaining transactions.

| Level     | Subproblem sizes | Local work |
| --------- | ---------------- | ---------- |
| 0         | 8                | 8          |
| 1         | 1, 7             | 8          |
| 2         | 1, 6             | 7          |
| 3         | 1, 5             | 6          |
| 4         | 1, 4             | 5          |
| 5         | 1, 3             | 4          |
| 6         | 1, 2             | 3          |
| 7         | 1, 1             | 2          |
| **Total** | **15 calls**     | **43**     |

The recurrence is:

\\[ U(n)=U(n-1)+n+1 \\]

with:

\\[ U(1)=1 \\]

Expanding:

\\[ U(n)=1+\sum\_{i=2}^n(i+1) \\]

Therefore:

\\[ \boxed{ U(n)=\frac{n(n+1)}2+n-1 } \\]

For \\(n=8\\):

\\[ U(8)=36+8-1=43 \\]

### **6.3 Scaling comparison**

Balanced workUnbalanced work

040K80K120K160K8163264128256512

| Input size | Balanced work | Unbalanced work | Work ratio |
| ---------- | ------------- | --------------- | ---------- |
| 8          | 32            | 43              | 1.34×      |
| 64         | 448           | 2,143           | 4.78×      |
| 256        | 2,304         | 33,151          | 14.39×     |
| 1,024      | 11,264        | 525,823         | 46.68×     |
| 1,048,576  | 22,020,096    | 549,757,386,751 | 24,966.17× |

These are analytical operation counts, not measured execution times.

### **6.4 Non-power-of-two input**

Consider:

\\[ B(5)=B(2)+B(3)+5 \\]

Calculate:

\\[ B(2)=1+1+2=4 \\]

\\[ B(3)=B(1)+B(2)+3=8 \\]

Therefore:

\\[ B(5)=4+8+5=17 \\]

Total calls:

\\[ 9 \\]

Maximum depth:

\\[ 4 \\]

The asymptotic bound remains:

\\[ \Theta(n\log n) \\]

But the exact formula \\(n(\log_2n+1)\\) applies directly only to powers of two.

### **6.5 Exact balanced cost for arbitrary positive integers**

Let:

\\[ h=\lfloor\log_2n\rfloor \\]

For floor/ceiling balanced splitting, the leaves occur at depths \\(h\\) and \\(h+1\\), with the root at depth zero.

Let:

- \\(x\\): leaves at depth \\(h\\).
- \\(y\\): leaves at depth \\(h+1\\).

Then:

\\[ x+y=n \\]

Using the full binary tree identity:

\\[ \frac{x}{2^h}+\frac{y}{2^{h+1}}=1 \\]

Solving:

\\[ x=2^{h+1}-n \\]

\\[ y=2n-2^{h+1} \\]

Every input element contributes one work unit at each node on its root-to-leaf path.

Therefore:

\\[ B(n)=x(h+1)+y(h+2) \\]

Simplifying:

\\[ \boxed{ B(n)=n(h+3)-2^{h+1} } \\]

For \\(n=5\\):

\\[ h=2 \\]

\\[ B(5)=5(5)-8=17 \\]

This formula provides an independent mathematical oracle for the recursive implementation.

### **6.6 Edge cases**

| Input                   | Required behavior                                           |
| ----------------------- | ----------------------------------------------------------- |
| \\(n=1\\)               | Work 1, calls 1, depth 1                                    |
| \\(n=2\\)               | Work 4, calls 3, depth 2                                    |
| \\(n=0\\)               | Rejected under our positive-size contract                   |
| Negative size           | Rejected                                                    |
| Very large \\(n\\)      | Use closed-form evaluation rather than expanding every node |
| Highly skewed recursion | Avoid unsafe native recursion depth                         |

The choice to reject zero-size problems is specific to this laboratory's contract. Other algorithms may legitimately define an empty-input base case.

## **07 — Correctness proofs and invariants**

### **7.1 Partition conservation invariant**

For a problem of size \\(n>1\\), the two child sizes satisfy:

\\[ n_L+n_R=n \\]

\\[ 1\le n_L\<n \\]

\\[ 1\le n_R\<n \\]

For balanced splitting:

\\[ n_L=\lfloor n/2\rfloor \\]

\\[ n_R=n-n_L \\]

For unbalanced splitting:

\\[ n_L=1,\qquad n_R=n-1 \\]

Both preserve the total problem size.

### **7.2 Termination proof**

Use the ranking function:

\\[ V(n)=n \\]

Every recursive child has a strictly smaller positive integer argument.

A strictly decreasing sequence of positive integers must terminate.

Consequently, every branch eventually reaches:

\\[ n=1 \\]

Both recursive algorithms terminate mathematically.

However, mathematical termination does not guarantee that a concrete runtime has sufficient stack capacity.

### **7.3 Correctness of the recursive work counter**

Define the specification:

\\[ W(n)= \begin{cases} 1,&n=1\\\ n+W(n_L)+W(n_R),&n>1 \end{cases} \\]

**Base case:** When \\(n=1\\), the implementation returns one work unit.

**Inductive hypothesis:** Assume the implementation returns the correct work for every positive problem size smaller than \\(n\\).

**Inductive step:** Both child sizes are smaller than \\(n\\). By the inductive hypothesis, both recursive calls return their correct work values.

The implementation adds the local cost \\(n\\):

\\[ W(n)=n+W(n_L)+W(n_R) \\]

This exactly matches the specification.

Therefore, by strong induction, the work counter is correct for every positive integer input, subject to successful execution and sufficient runtime resources.

### **7.4 Proof of the total call count**

Both partitioning strategies create a full binary recursion tree.

Each internal node has exactly two children.

Let:

- \\(I\\): internal nodes.
- \\(L\\): leaves.
- \\(N\\): total nodes.

Then:

\\[ N=I+L \\]

The number of edges is:

\\[ N-1=2I \\]

Therefore:

\\[ I+L-1=2I \\]

\\[ I=L-1 \\]

Since every singleton leaf represents one unit of the original problem:

\\[ L=n \\]

Thus:

\\[ \boxed{N=2n-1} \\]

Both algorithms create exactly \\(2n-1\\) recursive calls.

This proves that total recursive calls alone cannot distinguish their modeled work complexities.

### **7.5 Proof of balanced asymptotic complexity**

At any recursion level, active subproblem sizes sum to at most \\(n\\).

The maximum depth is:

\\[ \lceil\log_2n\rceil \\]

when counting edges.

Therefore:

\\[ B(n)\le n(\lceil\log_2n\rceil+1) \\]

For every level through depth \\(\lfloor\log_2n\rfloor\\), the complete input is represented.

Consequently:

\\[ B(n)\ge n(\lfloor\log_2n\rfloor+1) \\]

Combining the bounds:

\\[ \boxed{B(n)\in\Theta(n\log n)} \\]

for \\(n\ge2\\).

### **7.6 Proof of unbalanced asymptotic complexity**

We derived:

\\[ U(n)=\frac{n(n+1)}2+n-1 \\]

For sufficiently large \\(n\\):

\\[ U(n)\ge\frac{n^2}{2} \\]

and:

\\[ U(n)\le2n^2 \\]

Therefore:

\\[ \boxed{U(n)\in\Theta(n^2)} \\]

### **7.7 Substitution proof with an insufficient hypothesis**

Consider:

\\[ T(n)=2T(n/2)+1 \\]

We expect:

\\[ T(n)\in O(n) \\]

Suppose the induction hypothesis is:

\\[ T(n/2)\le c(n/2) \\]

Substitute:

\\[ T(n)\le2c(n/2)+1 \\]

\\[ =cn+1 \\]

This does not prove:

\\[ T(n)\le cn \\]

The proposed bound is correct, but the induction hypothesis is too weak.

Strengthen it:

\\[ T(n)\le cn-1 \\]

Then:

\\[ T(n)\le2(cn/2-1)+1 \\]

\\[ =cn-1 \\]

The strengthened hypothesis succeeds.

This is a common proof-engineering technique: introduce lower-order terms to make the inductive argument close.

### **7.8 Correctness versus complexity**

An algorithm can be:

- Correct but inefficient.
- Efficient on average but incorrect for certain inputs.
- Mathematically terminating but unsafe for a runtime's stack limits.
- Asymptotically optimal but unsuitable for a specific production workload.

Correctness proofs and complexity proofs establish different properties.

Neither should be substituted for the other.

## **08 — Time and space complexity**

### **8.1 Recurrence reference table**

Assume positive bounded base costs and bounded local arithmetic unless otherwise stated.

| Recurrence                  | Tight time bound                      | Sequential recursion depth |
| --------------------------- | ------------------------------------- | -------------------------- |
| \\(T(n)=T(n-1)+1\\)         | \\(\Theta(n)\\)                       | \\(\Theta(n)\\)            |
| \\(T(n)=T(n-1)+n\\)         | \\(\Theta(n^2)\\)                     | \\(\Theta(n)\\)            |
| \\(T(n)=T(n/2)+1\\)         | \\(\Theta(\log n)\\)                  | \\(\Theta(\log n)\\)       |
| \\(T(n)=T(n/2)+n\\)         | \\(\Theta(n)\\)                       | \\(\Theta(\log n)\\)       |
| \\(T(n)=2T(n/2)+1\\)        | \\(\Theta(n)\\)                       | \\(\Theta(\log n)\\)       |
| \\(T(n)=2T(n/2)+n\\)        | \\(\Theta(n\log n)\\)                 | \\(\Theta(\log n)\\)       |
| \\(T(n)=2T(n/2)+n^2\\)      | \\(\Theta(n^2)\\)                     | \\(\Theta(\log n)\\)       |
| \\(T(n)=3T(n/2)+n\\)        | \\(\Theta(n^{1.585})\\) approximately | \\(\Theta(\log n)\\)       |
| \\(T(n)=7T(n/2)+n^2\\)      | \\(\Theta(n^{2.807})\\) approximately | \\(\Theta(\log n)\\)       |
| \\(T(n)=8T(n/2)+n^2\\)      | \\(\Theta(n^3)\\)                     | \\(\Theta(\log n)\\)       |
| \\(T(n)=T(n/3)+T(2n/3)+n\\) | \\(\Theta(n\log n)\\)                 | \\(\Theta(\log n)\\)       |
| \\(T(n)=T(\sqrt n)+1\\)     | \\(\Theta(\log\log n)\\)              | \\(\Theta(\log\log n)\\)   |
| \\(T(n)=2T(n-1)+1\\)        | \\(\Theta(2^n)\\)                     | \\(\Theta(n)\\)            |

Stack storage is proportional to depth only when each frame has bounded-size state.

### **8.2 Best-case, worst-case and average-case functions**

We now incorporate the input-sensitive analysis requested in the previous lesson prompt.

Let:

\\[ I_n=\\{x:|x|=n\\} \\]

be the set of valid input instances of size \\(n\\).

Let \\(C(x)\\) denote the cost of executing an algorithm on instance \\(x\\).

Define:

\\[ T\_{\text{best}}(n)= \min\_{x\in I_n}C(x) \\]

\\[ T\_{\text{worst}}(n)= \max\_{x\in I_n}C(x) \\]

For a probability distribution \\(P_n\\) over the input domain:

\\[ T\_{\text{avg}}(n)= \sum\_{x\in I_n}P_n(x)C(x) \\]

Average-case complexity is meaningless without a defined input distribution.

Also, Big-O does not mean worst case, and Big-Omega does not mean best case. They are mathematical bounding relationships that can be applied to any of these cost functions.

### **8.3 Quicksort recurrence**

For quicksort on \\(n\\) distinct keys, suppose the pivot has rank \\(k\\), counting from zero.

The recursive subproblems contain:

\\[ k \\]

and:

\\[ n-k-1 \\]

elements.

For a partition operation performing \\(n-1\\) pivot comparisons:

\\[ C(n,k)= C(k)+C(n-k-1)+(n-1) \\]

#### **Balanced case**

When the pivot consistently divides the remaining elements approximately equally:

\\[ C(n)=2C(n/2)+\Theta(n) \\]

Therefore:

\\[ C(n)\in\Theta(n\log n) \\]

#### **Worst case**

When the pivot is consistently the smallest or largest element:

\\[ C(n)=C(n-1)+(n-1) \\]

Therefore:

\\[ C(n)=\frac{n(n-1)}2 \\]

\\[ \boxed{C(n)\in\Theta(n^2)} \\]

### **8.4 Expected quicksort comparisons**

Assume:

- All keys are distinct.
- Each pivot is chosen uniformly from its current subproblem.
- Partitioning compares every other element to the pivot once.

Let:

\\[ E_n=\mathbb E[C_n] \\]

The expected recurrence is:

\\[ E_n= n-1+ \frac1n \sum\_{k=0}^{n-1} (E_k+E\_{n-k-1}) \\]

By symmetry:

\\[ \boxed{ E_n=n-1+\frac2n\sum\_{k=0}^{n-1}E_k } \\]

with:

\\[ E_0=E_1=0 \\]

Multiply by \\(n\\):

\\[ nE_n=n(n-1)+2\sum\_{k=0}^{n-1}E_k \\]

For \\(n-1\\):

\\[ (n-1)E\_{n-1} =(n-1)(n-2)+2\sum\_{k=0}^{n-2}E_k \\]

Subtract:

\\[ nE_n=(n+1)E\_{n-1}+2(n-1) \\]

Dividing by \\(n(n+1)\\):

\\[ \frac{E_n}{n+1} = \frac{E\_{n-1}}n + \frac{2(n-1)}{n(n+1)} \\]

Solving the telescoping recurrence yields:

\\[ \boxed{ E_n=2(n+1)H_n-4n } \\]

where:

\\[ H_n=\sum\_{i=1}^n\frac1i \\]

Since:

\\[ H_n=\ln n+\gamma+O(1/n) \\]

we obtain:

\\[ \boxed{E_n\in\Theta(n\log n)} \\]

### **8.5 Alternative proof using indicator random variables**

Let the sorted keys be:

\\[ z_1,z_2,\ldots,z_n \\]

Define:

\\[ X\_{ij}= \begin{cases} 1,&z_i,z_j\text{ are compared}\\\ 0,&\text{otherwise} \end{cases} \\]

Then:

\\[ C_n=\sum\_{i\<j}X\_{ij} \\]

By linearity of expectation:

\\[ \mathbb E[C_n] = \sum\_{i\<j}\mathbb E[X\_{ij}] \\]

The two keys are compared exactly when one of them is the first pivot selected from:

\\[ z_i,z\_{i+1},\ldots,z_j \\]

Therefore:

\\[ P(X\_{ij}=1)=\frac2{j-i+1} \\]

Consequently:

\\[ \mathbb E[C_n] = \sum\_{i=1}^{n-1} \sum\_{j=i+1}^{n} \frac2{j-i+1} \\]

This simplifies to the same result:

\\[ 2(n+1)H_n-4n \\]

Importantly, linearity of expectation does not require the indicator variables to be independent.

### **8.6 Interactive quicksort cost comparison**

### **Quicksort comparison model**

Distinct keys: 1,000

Balanced pivot comparisons

**7,987**

Expected randomized comparisons

**10,986**

Worst-case comparisons

**499,500**

Worst-case work is approximately 45.5 times the expected randomized comparison count. Values are analytical, not benchmarks.

### **8.7 Randomized algorithms versus random inputs**

There are two distinct probability models.

For deterministic algorithms operating on random inputs:

\\[ \mathbb E\_{X\sim P_n}[C(X)] \\]

For randomized algorithms operating on a fixed input:

\\[ \mathbb E_R[C(x,R)] \\]

where \\(R\\) represents the algorithm's internal randomness.

Worst-case expected running time is:

\\[ \max\_{x\in I_n} \mathbb E_R[C(x,R)] \\]

For randomized quicksort with distinct keys, this is:

\\[ \Theta(n\log n) \\]

But the maximum over both inputs and possible random choices remains:

\\[ \Theta(n^2) \\]

Expected complexity is not a deterministic latency guarantee.

### **8.8 Inversion counts and adaptive algorithms**

An inversion is a pair of indices satisfying:

\\[ i\<j \\]

and:

\\[ A[i]>A[j] \\]

Define:

\\[ I(A)= \sum\_{i\<j}\mathbf1\_{A[i]>A[j]} \\]

For insertion sort, a conventional implementation performs exactly one element shift per inversion.

Its time complexity can be expressed as:

\\[ \boxed{T(A)\in\Theta(n+I(A))} \\]

For sorted input:

\\[ I(A)=0 \\]

Therefore:

\\[ T\_{\text{best}}(n)\in\Theta(n) \\]

For reverse-sorted distinct input:

\\[ I(A)=\binom n2 \\]

Therefore:

\\[ T\_{\text{worst}}(n)\in\Theta(n^2) \\]

For a uniformly random permutation, each pair has inversion probability \\(1/2\\).

Thus:

\\[ \mathbb E[I(A)] = \frac12\binom n2 \\]

\\[ =\frac{n(n-1)}4 \\]

Expected insertion-sort time is therefore quadratic under this distribution.

This illustrates how a structural property of the input can provide a more informative cost model than input size alone.

### **8.9 Expected work, variance and tail behavior**

For a random cost variable \\(X\\):

\\[ \operatorname{Var}(X) = \mathbb E[X^2]-\mathbb E[X]^2 \\]

Two algorithms may have the same expected cost but very different variance and tail behavior.

Markov's inequality provides:

\\[ P(X\ge t)\le\frac{\mathbb E[X]}t \\]

for nonnegative \\(X\\).

Chebyshev's inequality provides:

\\[ P(|X-\mu|\ge k\sigma)\le\frac1{k^2} \\]

These bounds are useful theoretically but may be too loose for production latency objectives.

A measured p99 latency requires a workload and a distribution of actual execution observations. It cannot be inferred directly from a Big-O expression.

## **09 — Implementation from scratch in C#**

### **9.1 Implementation architecture**

The standalone C# laboratory includes:

| Component           | Responsibility                                                     |
| ------------------- | ------------------------------------------------------------------ |
| `RecursiveWork`     | Traverse the recursive computation tree                            |
| `Evaluate`          | Evaluate a general integer recurrence without expanding every node |
| `BalancedFormula`   | Calculate the exact balanced cost                                  |
| `UnbalancedFormula` | Calculate the exact unbalanced cost                                |
| `ExpectedQuickSort` | Evaluate expected comparison counts                                |
| `Validate`          | Compare implementation results with mathematical oracles           |
| `Benchmark`         | Measure evaluator execution time                                   |

We use `BigInteger` for exact modeled work, rather than allowing fixed-width arithmetic overflow.

### **9.2 Complete standalone C# implementation**

Create a .NET console application:

```bash
dotnet new console -n RecurrenceLab
cd RecurrenceLab
```

Replace `Program.cs` with:

```csharp

using System;
using System.Diagnostics;
using System.Numerics;

public enum SplitMode
{
    Balanced,
    Unbalanced
}

public readonly record struct WorkStats(
    BigInteger Work,
    BigInteger Calls,
    int Depth
);

public static class Recurrences
{
    private static void ValidateSize(int n)
    {
        if (n < 1)
        {
            throw new ArgumentOutOfRangeException(
                nameof(n));
        }
    }

    public static WorkStats RecursiveWork(
        int n,
        SplitMode mode)
    {
        ValidateSize(n);

        if (mode != SplitMode.Balanced &&
            mode != SplitMode.Unbalanced)
        {
            throw new ArgumentOutOfRangeException(
                nameof(mode));
        }

        // Conservative educational guardrail.
        // This is not a universal runtime stack guarantee.
        if (n > 512)
        {
            throw new ArgumentOutOfRangeException(
                nameof(n),
                "Use an analytical evaluator for larger inputs.");
        }

        return Visit(n, mode);
    }

    private static WorkStats Visit(
        int n,
        SplitMode mode)
    {
        if (n == 1)
            return new WorkStats(1, 1, 1);

        int leftSize =
            mode == SplitMode.Balanced
                ? n / 2
                : 1;

        int rightSize = n - leftSize;

        WorkStats left = Visit(leftSize, mode);

        WorkStats right = Visit(rightSize, mode);

        return new WorkStats(
            left.Work + right.Work + n,
            left.Calls + right.Calls + 1,
            Math.Max(left.Depth, right.Depth) + 1
        );
    }

    // Evaluates:
    // T(n) = a*T(floor(n/b)) + n^d
    // T(0) = T(1) = 1
    public static BigInteger Evaluate(
        int n,
        int a,
        int b,
        int d)
    {
        if (n < 0)
            throw new ArgumentOutOfRangeException(
                nameof(n));

        if (a < 1)
            throw new ArgumentOutOfRangeException(
                nameof(a));

        if (b < 2)
            throw new ArgumentOutOfRangeException(
                nameof(b));

        if (d < 0)
            throw new ArgumentOutOfRangeException(
                nameof(d));

        BigInteger total = 0;

        BigInteger multiplicity = 1;

        int size = n;

        while (size > 1)
        {
            BigInteger local =
                BigInteger.Pow(size, d);

            total += multiplicity * local;

            multiplicity *= a;

            size /= b;
        }

        return total + multiplicity;
    }

    public static BigInteger BalancedFormula(
        int n)
    {
        ValidateSize(n);

        int h = BitOperations.Log2((uint)n);

        return
            (BigInteger)n * (h + 3)
            - (BigInteger.One << (h + 1));
    }

    public static BigInteger UnbalancedFormula(
        int n)
    {
        ValidateSize(n);

        BigInteger size = n;

        return size * (size + 1) / 2
               + size - 1;
    }

    public static double ExpectedQuickSort(
        int n)
    {
        if (n < 0)
            throw new ArgumentOutOfRangeException(
                nameof(n));

        if (n <= 1)
            return 0;

        double harmonic = 0;

        for (long i = 1; i <= n; i++)
            harmonic += 1.0 / i;

        return 2.0 * (n + 1.0) * harmonic
               - 4.0 * n;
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

    private static void Validate()
    {
        int checks = 0;

        for (int n = 1; n <= 256; n++)
        {
            WorkStats balanced =
                Recurrences.RecursiveWork(
                    n, SplitMode.Balanced);

            WorkStats unbalanced =
                Recurrences.RecursiveWork(
                    n, SplitMode.Unbalanced);

            BigInteger expectedCalls =
                2 * (BigInteger)n - 1;

            int expectedBalancedDepth =
                n == 1
                    ? 1
                    : BitOperations.Log2(
                        (uint)(n - 1)) + 2;

            Require(
                balanced.Work ==
                Recurrences.BalancedFormula(n),
                "Balanced work mismatch");

            Require(
                unbalanced.Work ==
                Recurrences.UnbalancedFormula(n),
                "Unbalanced work mismatch");

            Require(
                balanced.Calls == expectedCalls,
                "Balanced calls mismatch");

            Require(
                unbalanced.Calls == expectedCalls,
                "Unbalanced calls mismatch");

            Require(
                balanced.Depth ==
                expectedBalancedDepth,
                "Balanced depth mismatch");

            Require(
                unbalanced.Depth == n,
                "Unbalanced depth mismatch");

            checks += 2;
        }

        Require(
            Recurrences.Evaluate(8, 2, 2, 1)
            == 32,
            "General evaluator failed");

        Require(
            Recurrences.Evaluate(8, 2, 2, 0)
            == 15,
            "Constant toll evaluator failed");

        Require(
            Recurrences.Evaluate(8, 2, 2, 2)
            == 120,
            "Quadratic toll evaluator failed");

        Require(
            Math.Abs(
                Recurrences.ExpectedQuickSort(3)
                - 8.0 / 3.0
            ) < 1e-10,
            "Expected comparisons mismatch");

        Console.WriteLine(
            $"Validated recursive cases: {checks}");
    }

    private static void Benchmark(
        int n,
        SplitMode mode)
    {
        WorkStats result =
            Recurrences.RecursiveWork(n, mode);

        var samples = new double[5];

        for (int trial = 0;
             trial < samples.Length;
             trial++)
        {
            long start = Stopwatch.GetTimestamp();

            WorkStats measured =
                Recurrences.RecursiveWork(n, mode);

            long end = Stopwatch.GetTimestamp();

            samples[trial] =
                (end - start) * 1_000_000.0
                / Stopwatch.Frequency;

            Require(
                measured == result,
                "Benchmark result mismatch");
        }

        Array.Sort(samples);

        Console.WriteLine(
            $"n={n}, mode={mode}, " +
            $"work={result.Work}, " +
            $"calls={result.Calls}, " +
            $"depth={result.Depth}, " +
            $"median_us={samples[2]:F2}");
    }

    public static void Main()
    {
        Validate();

        foreach (int n in
                 new[] { 64, 128, 256, 512 })
        {
            Benchmark(n, SplitMode.Balanced);

            Benchmark(n, SplitMode.Unbalanced);
        }

        Console.WriteLine(
            Recurrences.BalancedFormula(
                1_048_576));

        Console.WriteLine(
            Recurrences.UnbalancedFormula(
                1_048_576));
    }
}

```

Run:

```bash
dotnet run -c Release
```

### **9.3 General recurrence evaluator mechanics**

The `Evaluate` method solves:

\\[ T(n)=aT(\lfloor n/b\rfloor)+n^d \\]

without recursively evaluating identical child arguments.

At level \\(i\\), it maintains:

\\[ size=\left\lfloor\frac n{b^i}\right\rfloor \\]

\\[ multiplicity=a^i \\]

\\[ total=\sum\_{j=0}^{i-1} a^j\left\lfloor\frac n{b^j}\right\rfloor^d \\]

At termination, it adds the total base-case contribution.

The evaluator requires:

\\[ O(\log_b n) \\]

loop iterations for \\(n\ge2\\).

This is not necessarily its bit-operation complexity because the `BigInteger` values can grow.

### **9.4 Expected deterministic results**

| Input | Balanced work | Unbalanced work | Calls |
| ----- | ------------- | --------------- | ----- |
| 1     | 1             | 1               | 1     |
| 2     | 4             | 4               | 3     |
| 5     | 17            | 19              | 9     |
| 8     | 32            | 43              | 15    |
| 64    | 448           | 2,143           | 127   |
| 512   | 5,120         | 131,839         | 1,023 |

The .NET SDK is unavailable in the current execution environment. The C# listing has therefore not been compiled or executed.

## **10 — Implementation from scratch in Python**

### **10.1 Complete standalone Python implementation**

The Python implementation uses arbitrary-precision integers and independently implements the same mathematical contracts.

```python

from dataclasses import dataclass
from enum import Enum
from fractions import Fraction
from functools import cache
from statistics import median
from time import perf_counter_ns


class SplitMode(Enum):
    BALANCED = "balanced"
    UNBALANCED = "unbalanced"


@dataclass(frozen=True, slots=True)
class WorkStats:
    work: int
    calls: int
    depth: int


def validate_size(n: int) -> None:
    if type(n) is not int or n < 1:
        raise ValueError(
            "Size must be a positive integer"
        )


def recursive_work(
    n: int,
    mode: SplitMode
) -> WorkStats:

    validate_size(n)

    if not isinstance(mode, SplitMode):
        raise ValueError("Invalid split mode")

    if n > 512:
        raise ValueError(
            "Use analytical evaluation "
            "for larger inputs"
        )

    def visit(size: int) -> WorkStats:

        if size == 1:
            return WorkStats(1, 1, 1)

        left_size = (
            size // 2
            if mode is SplitMode.BALANCED
            else 1
        )

        right_size = size - left_size

        left = visit(left_size)

        right = visit(right_size)

        return WorkStats(
            left.work + right.work + size,
            left.calls + right.calls + 1,
            max(left.depth, right.depth) + 1
        )

    return visit(n)


def evaluate(
    n: int,
    a: int,
    b: int,
    d: int
) -> int:

    if any(
        type(x) is not int
        for x in (n, a, b, d)
    ):
        raise TypeError(
            "Integer parameters required"
        )

    if n < 0 or a < 1 or b < 2 or d < 0:
        raise ValueError(
            "Invalid recurrence parameters"
        )

    total = 0

    multiplicity = 1

    size = n

    while size > 1:

        total += multiplicity * size ** d

        multiplicity *= a

        size //= b

    return total + multiplicity


def balanced_formula(n: int) -> int:

    validate_size(n)

    h = n.bit_length() - 1

    return n * (h + 3) - 2 ** (h + 1)


def unbalanced_formula(n: int) -> int:

    validate_size(n)

    return n * (n + 1) // 2 + n - 1


def expected_quicksort(n: int) -> Fraction:

    if type(n) is not int or n < 0:
        raise ValueError("Invalid size")

    harmonic = sum(
        (Fraction(1, i)
         for i in range(1, n + 1)),
        Fraction(0)
    )

    return 2 * (n + 1) * harmonic - 4 * n


def expected_quicksort_dp(n: int) -> Fraction:

    if type(n) is not int or n < 0:
        raise ValueError("Invalid size")

    expected = Fraction(0)

    prefix = Fraction(0)

    for size in range(1, n + 1):

        expected = (
            size - 1
            + Fraction(2, size) * prefix
        )

        prefix += expected

    return expected


@cache
def oracle(n: int, mode: SplitMode) -> int:

    if n == 1:
        return 1

    left = (
        n // 2
        if mode is SplitMode.BALANCED
        else 1
    )

    return (
        n
        + oracle(left, mode)
        + oracle(n - left, mode)
    )


def validate() -> None:

    cases = 0

    for n in range(1, 257):

        for mode in SplitMode:

            result = recursive_work(n, mode)

            assert result.work == oracle(n, mode)

            assert result.calls == 2 * n - 1

            if mode is SplitMode.BALANCED:

                assert (
                    result.work
                    == balanced_formula(n)
                )

                assert (
                    result.depth
                    == (n - 1).bit_length() + 1
                )

            else:

                assert (
                    result.work
                    == unbalanced_formula(n)
                )

                assert result.depth == n

            cases += 1

    for n in range(51):

        assert (
            expected_quicksort(n)
            == expected_quicksort_dp(n)
        )

    assert evaluate(8, 2, 2, 1) == 32

    assert evaluate(8, 2, 2, 0) == 15

    assert evaluate(8, 2, 2, 2) == 120

    print("Recursive cases:", cases)

    print("Expected-cost cases:", 51)


def benchmark(n: int, mode: SplitMode):

    expected = recursive_work(n, mode)

    samples = []

    for _ in range(5):

        start = perf_counter_ns()

        result = recursive_work(n, mode)

        elapsed = perf_counter_ns() - start

        assert result == expected

        samples.append(elapsed / 1000)

    print({
        "n": n,
        "mode": mode.value,
        "work": expected.work,
        "calls": expected.calls,
        "depth": expected.depth,
        "samples_us": samples,
        "median_us": median(samples)
    })


if __name__ == "__main__":

    validate()

    for n in (64, 128, 256, 512):

        for mode in SplitMode:

            benchmark(n, mode)

    print(
        "Large balanced:",
        balanced_formula(1_048_576)
    )

    print(
        "Large unbalanced:",
        unbalanced_formula(1_048_576)
    )

```

### **10.2 Exact arithmetic considerations**

The Python implementation uses `Fraction` for expected quicksort comparisons.

For example:

```python
print(expected_quicksort(3))
```

Expected:

```plaintext
8/3
```

This avoids floating-point rounding during small mathematical verification experiments.

However, exact rational arithmetic can become expensive for large \\(n\\), because numerators and denominators grow.

For large-scale approximate evaluation, a floating-point harmonic sum or a harmonic-number approximation may be more appropriate.

### **10.3 Iterative expected-cost evaluation**

A direct implementation of:

\\[ E_n=n-1+\frac2n\sum\_{k=0}^{n-1}E_k \\]

might repeatedly recompute the prefix sum.

That requires:

\\[ \Theta(n^2) \\]

arithmetic operations.

Maintaining:

\\[ P_n=\sum\_{k=0}^{n}E_k \\]

permits:

\\[ E_n=n-1+\frac2nP\_{n-1} \\]

\\[ P_n=P\_{n-1}+E_n \\]

The evaluator now requires:

\\[ \Theta(n) \\]

arithmetic operations and a constant number of rational objects.

This does not imply constant bit-space because those rational objects can grow.

### **10.4 General evaluator versus actual recursive execution**

Consider:

```python
evaluate(2 ** 20, 2, 2, 1)
```

The mathematical result is:

```plaintext
22020096
```

The recurrence evaluator only needs twenty non-base iterations.

An expanded recursive execution would contain:

\\[ 2(2^{20})-1=2,097,151 \\]

calls.

The evaluator is computing the modeled cost of the algorithm, not performing the original algorithm's complete workload.

This is analogous to a database optimizer estimating execution cost without executing the full query.

## **11 — Standard library and source-code investigation**

### **11.1 Runtime features relevant to recursion**

| C# / .NET                 | Python                    | Purpose                                |
| ------------------------- | ------------------------- | -------------------------------------- |
| `BigInteger`              | `int`                     | Arbitrary-precision integer arithmetic |
| `BitOperations.Log2`      | `int.bit_length()`        | Integer logarithm-related calculations |
| `Stack<T>`                | `list`                    | Explicit stack representation          |
| `Dictionary<TKey,TValue>` | `dict`                    | Memoization                            |
| Custom caching            | `functools.cache`         | Reuse computed subproblem results      |
| `Stopwatch`               | `perf_counter_ns()`       | Empirical timing                       |
| `Array.Sort`              | `list.sort()`             | Production sorting implementations     |
| Runtime stack limits      | `sys.getrecursionlimit()` | Recursive execution restrictions       |

### **11.2 .NET sorting architecture**

Modern .NET array sorting uses an introspective sorting strategy for relevant implementations.

Introsort combines:

- Quicksort-style partitioning.
- Insertion sort for sufficiently small partitions.
- Heapsort fallback when partition recursion becomes excessively deep.

The mathematical motivation is straightforward.

Quicksort typically offers efficient partition-based sorting, but its worst-case recurrence can be quadratic.

Heapsort provides:

\\[ O(n\log n) \\]

worst-case time.

Switching algorithms when the recursive partition depth becomes excessive protects the overall worst-case bound.

This is a conceptual algorithm-selection diagram, not an exact transcription of the runtime source.

### **11.3 Python sorting architecture**

CPython's list sorting implementation uses an adaptive stable merge-based sorting strategy, commonly described as Timsort with subsequent merge-policy refinements.

It identifies naturally ordered runs in the input.

For already sorted data, run detection can permit linear-time behavior.

For general input, the sorting algorithm maintains an \\(O(n\log n)\\) worst-case time bound.

The important lesson is that production sorting algorithms exploit input structure rather than relying on a single idealized recurrence for every input.

### **11.4 Memoization changes the computation graph**

Consider naive Fibonacci recursion:

Repeated subproblems are recomputed.

With memoization, the distinct subproblem dependency structure becomes a directed acyclic graph.

```python
from functools import cache


@cache
def fibonacci(n):
    if n < 0:
        raise ValueError("Negative input")

    if n <= 1:
        return n

    return fibonacci(n - 1) + fibonacci(n - 2)
```

The naive recursion tree contains exponentially many calls.

The memoized implementation computes only \\(n+1\\) distinct states, giving linear arithmetic-operation complexity under the unit-cost model.

The cached Fibonacci integers themselves require quadratic total numeric bit storage.

### **11.5 Pinned source-code investigation references**

| Runtime        | Source                                                                                                                                                                            | Investigation target                   |
| -------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------- |
| .NET 8         | [ArraySortHelper.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs?utm_source=chatgpt.com) | Introsort and recursion-depth fallback |
| .NET 8         | [BigInteger.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Runtime.Numerics/src/System/Numerics/BigInteger.cs?utm_source=chatgpt.com)                     | Exact arithmetic representation        |
| .NET 8         | [BitOperations.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Numerics/BitOperations.cs?utm_source=chatgpt.com)                | Integer logarithm implementation       |
| CPython 3.13.5 | [listobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/listobject.c?utm_source=chatgpt.com)                                                                        | Adaptive list sorting                  |
| CPython 3.13.5 | [listsort.txt](https://github.com/python/cpython/blob/v3.13.5/Objects/listsort.txt?utm_source=chatgpt.com)                                                                        | Sorting design rationale               |
| CPython 3.13.5 | [functools.py](https://github.com/python/cpython/blob/v3.13.5/Lib/functools.py?utm_source=chatgpt.com)                                                                            | Caching interfaces                     |
| CPython 3.13.5 | [longobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/longobject.c?utm_source=chatgpt.com)                                                                        | Integer arithmetic                     |

These are pinned investigation targets. Their source contents were not freshly retrieved or audited during this lesson.

## **12 — Performance benchmarking and optimization**

### **12.1 Actual execution environment**

I executed a compact Python recurrence work counter and mathematical validation harness.

| Parameter             | Configuration                       |
| --------------------- | ----------------------------------- |
| Python runtime        | CPython 3.13.5                      |
| Architecture          | x86-64                              |
| CPU                   | Intel Xeon Platinum 8573C           |
| Input sizes           | 64, 128, 256, 512                   |
| Input distribution    | Deterministic integer problem sizes |
| Partition strategies  | Balanced and maximally unbalanced   |
| Preliminary execution | One per benchmark configuration     |
| Timing repetitions    | Five                                |
| Timing API            | `perf_counter_ns()`                 |
| Timing statistic      | Median                              |
| CPU affinity          | Not controlled                      |
| .NET SDK              | Unavailable                         |

### **12.2 Actual validation results**

Recursive input configurations

# **512**

Assertion failures

# **0**

The executed validation covered every positive integer input from 1 through 256 under both partitioning strategies.

The work values were compared against a memoized recurrence evaluator. The unbalanced results were also compared with their exact closed-form formula, and every call count was checked against \\(2n-1\\).

The memoized oracle uses the same mathematical recurrence, so it provides an implementation cross-check rather than a completely independent mathematical specification.

### **12.3 Actual measured operation counts**

| n   | Partition  | Modeled work | Calls | Maximum depth |
| --- | ---------- | ------------ | ----- | ------------- |
| 64  | Balanced   | 448          | 127   | 7             |
| 64  | Unbalanced | 2,143        | 127   | 64            |
| 128 | Balanced   | 1,024        | 255   | 8             |
| 128 | Unbalanced | 8,383        | 255   | 128           |
| 256 | Balanced   | 2,304        | 511   | 9             |
| 256 | Unbalanced | 33,151       | 511   | 256           |
| 512 | Balanced   | 5,120        | 1,023 | 10            |
| 512 | Unbalanced | 131,839      | 1,023 | 512           |

The measured counters agree with the analytical recurrence results.

### **12.4 Actual recursion depth comparison**

Balanced depthUnbalanced depth

015030045060064128256512

At \\(n=512\\), the unbalanced implementation reaches 512 active recursive frames.

The balanced implementation reaches only ten.

This is a 51.2-fold difference in logical recursion depth.

### **12.5 Actual execution-time results**

Balanced evaluatorUnbalanced evaluator

0 µs75 µs150 µs225 µs300 µs64128256512

| n   | Balanced median | Unbalanced median |
| --- | --------------- | ----------------- |
| 64  | 11.76 µs        | 10.06 µs          |
| 128 | 22.28 µs        | 32.96 µs          |
| 256 | 42.06 µs        | 77.49 µs          |
| 512 | 88.22 µs        | 262.80 µs         |

These timings measure the recursive counter implementation, not the full modeled processing workload.

### **12.6 Raw benchmark samples**

All values are in microseconds.

| n   | Mode       | Five samples                           |
| --- | ---------- | -------------------------------------- |
| 64  | Balanced   | 16.91, 11.76, 11.21, 10.98, 38.55      |
| 64  | Unbalanced | 10.89, 10.06, 10.07, 10.01, 9.86       |
| 128 | Balanced   | 22.42, 22.28, 127.91, 21.93, 21.74     |
| 128 | Unbalanced | 32.20, 32.45, 160.29, 34.36, 32.96     |
| 256 | Balanced   | 42.06, 42.24, 41.29, 41.50, 42.10      |
| 256 | Unbalanced | 74.41, 112.08, 74.58, 172.91, 77.49    |
| 512 | Balanced   | 88.22, 87.16, 88.29, 86.94, 182.86     |
| 512 | Unbalanced | 250.89, 290.36, 254.56, 262.80, 366.36 |

A total of 40 timing samples were collected.

Several samples show substantial timing variability. Five repetitions are insufficient for meaningful production p95 or p99 estimates.

### **12.7 Why measured time differs from modeled work**

At \\(n=512\\):

Modeled work ratio

# **25.75×**

Measured evaluator time ratio

# **2.98×**

Why are these ratios different?

The evaluator executes:

```python
total = left_work + right_work + n
```

It charges \\(n\\) work units through one addition rather than executing a loop of \\(n\\) operations.

Both partition strategies therefore execute exactly:

\\[ 2n-1 \\]

recursive calls.

Under bounded arithmetic, both evaluator implementations have linear call-processing complexity.

The quadratic modeled cost describes a hypothetical algorithm that actually performs linear local work at each recursive node.

**A cost estimator's running time must not be confused with the running time of the algorithm it estimates.**

### **12.8 Reproduce the actual executed experiment**

```python

import functools
import platform
import statistics
import sys
import time


print(sys.version)

print(platform.machine())


def work(n, skew=False):

    if n <= 1:
        return 1, 1, 1

    a = 1 if skew else n // 2

    w, c, d = work(a, skew)

    x, y, z = work(n - a, skew)

    return (
        w + x + n,
        c + y + 1,
        max(d, z) + 1
    )


@functools.cache
def oracle(n, skew):

    if n <= 1:
        return 1

    a = 1 if skew else n // 2

    return (
        n
        + oracle(a, skew)
        + oracle(n - a, skew)
    )


for n in range(1, 257):

    for skew in (False, True):

        w, c, d = work(n, skew)

        assert w == oracle(n, skew)

        assert c == 2 * n - 1

        if skew:

            assert (
                w
                == n * (n + 1) // 2 + n - 1
            )


print("512 checks passed")


for n in (64, 128, 256, 512):

    for skew in (False, True):

        result = work(n, skew)

        samples = []

        for _ in range(5):

            start = time.perf_counter_ns()

            work(n, skew)

            elapsed = (
                time.perf_counter_ns() - start
            )

            samples.append(
                round(elapsed / 1000, 2)
            )

        print(
            n,
            skew,
            result,
            samples,
            statistics.median(samples)
        )

```

### **12.9 Materializing the modeled workload**

To measure the actual growth of a linear-local-work recursive algorithm, replace the constant-time charge with a loop:

```python
def execute_work(n, skew=False):

    if n <= 1:
        return 1

    local_work = 0

    for _ in range(n):
        local_work += 1

    left = 1 if skew else n // 2

    return (
        local_work
        + execute_work(left, skew)
        + execute_work(n - left, skew)
    )
```

This physically executes \\(n\\) loop increments at each non-base node.

The expected arithmetic-operation growth becomes:

\\[ T\_{\text{balanced}}(n) \in\Theta(n\log n) \\]

\\[ T\_{\text{unbalanced}}(n) \in\Theta(n^2) \\]

This additional benchmark is provided for reproduction but was not executed during the lesson.

### **12.10 Recurrence evaluation optimization**

| Evaluation strategy           | Work to evaluate the recurrence           | Working storage                    |
| ----------------------------- | ----------------------------------------- | ---------------------------------- |
| Expanded balanced recursion   | \\(\Theta(n)\\) calls                     | \\(\Theta(\log n)\\) frames        |
| Expanded unbalanced recursion | \\(\Theta(n)\\) calls                     | \\(\Theta(n)\\) frames             |
| Memoized balanced recurrence  | \\(O(\log n)\\) distinct sizes            | \\(O(\log n)\\) entries            |
| Level-by-level evaluator      | \\(O(\log n)\\) arithmetic steps          | Constant number of numeric objects |
| Exact closed form             | Constant number of arithmetic expressions | Constant number of numeric objects |

The last two rows require additional bit-complexity analysis for arbitrary-precision numbers.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Recognizing the recurrence from source code**

| Code pattern                               | Likely recurrence          |
| ------------------------------------------ | -------------------------- |
| One recursive call on `n - 1`              | \\(T(n-1)+f(n)\\)          |
| One recursive call on `n / 2`              | \\(T(n/2)+f(n)\\)          |
| Two recursive calls on halves              | \\(2T(n/2)+f(n)\\)         |
| Two calls on `n - 1`                       | \\(2T(n-1)+f(n)\\)         |
| Calls on `n - 1` and `n - 2`               | \\(T(n-1)+T(n-2)+f(n)\\)   |
| Recursive partition determined by input    | Input-sensitive recurrence |
| Recursive calls on unequal fixed fractions | Akra–Bazzi candidate       |
| Recursive calls with overlapping states    | Memoization candidate      |

### **13.2 Selecting a recurrence-solving technique**

Derive recurrence and basecasesConstant-size decrement?Expansion and summationEqual fixed-factorsubproblems?Master Theorem or recursiontreeUnequal fixed fractions?Akra-Bazzi or substitutionLinear constant-coefficientrecurrence?Characteristic roots orgenerating functionsRandom partition or input?Expected recurrence andprobabilitySpecialized expansion orboundsProve result and stateassumptionsYesNoYesNoYesNoYesNoYesNo

### **13.3 Important divide-and-conquer algorithms**

| Algorithm                      | Typical recurrence            | Time complexity                      |
| ------------------------------ | ----------------------------- | ------------------------------------ |
| Binary search                  | \\(T(n/2)+1\\)                | \\(\Theta(\log n)\\)                 |
| Merge sort                     | \\(2T(n/2)+n\\)               | \\(\Theta(n\log n)\\)                |
| Recursive maximum              | \\(2T(n/2)+1\\)               | \\(\Theta(n)\\)                      |
| Karatsuba multiplication       | \\(3T(n/2)+n\\)               | \\(\Theta(n^{\log_23})\\)            |
| Strassen matrix multiplication | \\(7T(n/2)+n^2\\)             | \\(\Theta(n^{\log_27})\\)            |
| Randomized quicksort           | Expected partition recurrence | \\(\Theta(n\log n)\\) expected       |
| Quicksort worst case           | \\(T(n-1)+n\\)                | \\(\Theta(n^2)\\)                    |
| Fast exponentiation            | \\(T(n/2)+1\\)                | \\(\Theta(\log n)\\) multiplications |

For Karatsuba, \\(n\\) represents operand digit or bit length. For Strassen, it represents matrix dimension. Fast exponentiation's arithmetic-operation bound excludes the potentially growing bit cost of its operands.

### **13.4 Divide-and-conquer engineering checklist**

When designing a recursive algorithm, identify the input-size parameter, number of children, child sizes, division cost, combination cost, base cases, termination measure, maximum recursion depth, retained intermediate results and opportunities for memoization.

A recurrence is only as accurate as the cost model from which it was derived.

### **13.5 Common analysis mistakes**

| Mistake                                                  | Correct approach                                     |
| -------------------------------------------------------- | ---------------------------------------------------- |
| Two recursive calls imply exponential time               | Examine how rapidly arguments shrink                 |
| Logarithmic depth implies logarithmic time               | Sum the work across all active nodes                 |
| Recursion tree equals stack size                         | Count simultaneously active frames                   |
| Every recurrence supports Master Theorem                 | Verify its mathematical conditions                   |
| Balanced and unbalanced trees have different call counts | They may have identical node counts                  |
| Memoization always uses linear bytes                     | Account for cached value sizes                       |
| Average case assumes uniform inputs automatically        | Specify the probability distribution                 |
| Expected time guarantees every execution                 | Analyze worst-case and tail behavior separately      |
| Stopwatch ticks are abstract operations                  | Keep empirical timing and mathematical work separate |

## **14 — Guided LeetCode solutions**

No LeetCode assignments are included.

Lesson 013 remains fundamentals-only, in accordance with our roadmap.

The mathematical techniques developed here will support later lessons involving binary search, recursion, backtracking, merge sort, quicksort, tree traversal, dynamic programming and advanced divide-and-conquer optimization.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Banking reconciliation partition strategy**

#### **15.1 Business scenario**

A bank performs end-of-day reconciliation over a batch of:

\\[ n=1,048,576=2^{20} \\]

transaction records.

Assume each recursive partition requires scanning its entire current group.

Two candidate partitioning strategies are considered.

**Strategy A:** Split records into approximately equal-sized groups.

**Strategy B:** Repeatedly isolate one record from the remaining group.

The modeled work for Strategy A is:

\\[ B(n)=n(\log_2n+1) \\]

\\[ =1,048,576(21) \\]

\\[ =22,020,096 \\]

The modeled work for Strategy B is:

\\[ U(n)=\frac{n(n+1)}2+n-1 \\]

\\[ =549,757,386,751 \\]

Balanced work units

# **22.02M**

21 active frames at maximum depth

Unbalanced work units

# **549.76B**

1,048,576 active frames at maximum depth

The unbalanced recursive implementation would be impractical on ordinary native call stacks.

#### **15.2 Interactive reconciliation cost model**

### **Reconciliation partition cost planner**

Input size: 2^20 = 1,048,576 recordsAssumed processing capacity: 10,000,000 work units/s

|                  | Balanced   | Unbalanced      |
| ---------------- | ---------- | --------------- |
| Work units       | 22,020,096 | 549,757,386,751 |
| Modeled duration | 2.202 s    | 15.27 h         |
| Recursion depth  | 21         | 1,048,576       |

Modeled work ratio: 24,966.2×. Assumes a constant processing rate and excludes I/O, scheduling and runtime overhead.

The duration estimates are hypothetical engineering calculations, not observed banking-system performance.

### **Laboratory 2 — Recursive transaction aggregation**

#### **15.3 Business contract**

Given a finite sequence of signed integer transaction amounts:

- Return the exact net amount.
- Do not mutate the input.
- Divide the input using index ranges.
- Count recursive calls and maximum depth.

For the earlier eight-record fixture:

\\[ 1200-300+800+400-500+2000-100+600 \\]

\\[ =4100 \\]

#### **15.4 Internal execution architecture**

The recursive combination cost is constant arithmetic work per internal node.

Therefore:

\\[ T(n)=2T(n/2)+\Theta(1) \\]

\\[ \boxed{T(n)\in\Theta(n)} \\]

This differs from the earlier reconciliation model because the local combination operation is constant rather than linear.

#### **15.5 Standalone Python implementation**

```python

from dataclasses import dataclass
from typing import Sequence


@dataclass(frozen=True)
class Summary:
    total: int
    calls: int
    depth: int


def recursive_sum(
    amounts: Sequence[int]
) -> Summary:

    def visit(start, end):

        length = end - start

        if length == 0:
            return Summary(0, 1, 1)

        if length == 1:
            return Summary(
                amounts[start], 1, 1
            )

        middle = start + length // 2

        left = visit(start, middle)

        right = visit(middle, end)

        return Summary(
            left.total + right.total,
            left.calls + right.calls + 1,
            max(left.depth, right.depth) + 1
        )

    return visit(0, len(amounts))


fixture = [
    1200, -300, 800, 400,
    -500, 2000, -100, 600
]

result = recursive_sum(fixture)

assert result.total == 4100

assert result.total == sum(fixture)

assert result.calls == 15

assert result.depth == 4

assert recursive_sum([]).total == 0

print(result)

```

Expected output:

```plaintext
Summary(total=4100, calls=15, depth=4)
```

#### **15.6 Standalone C# implementation**

```csharp

using System;

public readonly record struct Summary(
    Int128 Total,
    long Calls,
    int Depth
);

public static class TransactionAggregation
{
    public static Summary Sum(
        ReadOnlySpan<long> amounts)
    {
        if (amounts.IsEmpty)
            return new Summary(0, 1, 1);

        if (amounts.Length == 1)
            return new Summary(amounts[0], 1, 1);

        int middle = amounts.Length / 2;

        Summary left = Sum(amounts[..middle]);

        Summary right = Sum(amounts[middle..]);

        return new Summary(
            left.Total + right.Total,
            left.Calls + right.Calls + 1,
            Math.Max(left.Depth, right.Depth) + 1
        );
    }
}

public static class Program
{
    public static void Main()
    {
        long[] fixture =
        {
            1200, -300, 800, 400,
            -500, 2000, -100, 600
        };

        Summary result =
            TransactionAggregation.Sum(fixture);

        if (result.Total != 4100 ||
            result.Calls != 15 ||
            result.Depth != 4)
        {
            throw new InvalidOperationException(
                "Incorrect recursive aggregation");
        }

        Console.WriteLine(result);
    }
}

```

The C# implementation uses spans to avoid allocating new subarrays.

The `Int128` accumulator can represent the exact sum of an `int`-bounded number of signed 64-bit values.

For sequential aggregation, an iterative scan is generally simpler and uses less stack memory. Recursive aggregation becomes particularly relevant when processing hierarchical structures or when subproblems can execute independently.

### **Laboratory 3 — Partition skew and unequal recursive splits**

#### **15.7 Fixed-ratio partitioning**

Suppose a fraud-analysis service repeatedly partitions a dataset into groups of proportions:

\\[ \alpha \\]

and:

\\[ 1-\alpha \\]

where \\(0<\alpha\le1/2\\) is a constant.

The recurrence is:

\\[ T(n)=T(\alpha n)+T((1-\alpha)n)+cn \\]

Using Akra–Bazzi:

\\[ \alpha^p+(1-\alpha)^p=1 \\]

The solution is:

\\[ p=1 \\]

Therefore:

\\[ T(n)\in\Theta(n\log n) \\]

However, different partition ratios can have significantly different constant factors.

#### **15.8 Entropy-based derivation**

Assume a leading-term solution:

\\[ T(n)\approx Kn\ln n \\]

Substitute:

\\[ Kn\ln n \approx K\alpha n\ln(\alpha n) + K(1-\alpha)n\ln((1-\alpha)n) + cn \\]

Expanding and cancelling \\(Kn\ln n\\):

\\[ 0= Kn[\alpha\ln\alpha+ (1-\alpha)\ln(1-\alpha)] +cn \\]

Define binary entropy in natural-log units:

\\[ H(\alpha)= -\alpha\ln\alpha -(1-\alpha)\ln(1-\alpha) \\]

Then:

\\[ K=\frac c{H(\alpha)} \\]

The leading-term model is:

\\[ \boxed{ T(n)\approx\frac{cn\ln n}{H(\alpha)} } \\]

Entropy is maximized at:

\\[ \alpha=1/2 \\]

Balanced splitting therefore minimizes the leading coefficient in this idealized model.

#### **15.9 Interactive partition-skew model**

### **Partition skew and recursive work**

Smaller partition: 10%

90%

Partition entropy

# **0.3251**

Leading work vs. balanced

# **2.13×**

Both fixed-ratio strategies remain Θ(n log n). The ratio describes their modeled leading coefficients, not measured performance.

| Partition ratio | Approximate leading work relative to 50:50 |
| --------------- | ------------------------------------------ |
| 50:50           | 1.00×                                      |
| 40:60           | 1.03×                                      |
| 25:75           | 1.23×                                      |
| 10:90           | 2.13×                                      |
| 5:95            | 3.49×                                      |
| 1:99            | 12.38×                                     |

A fixed 1:99 partition is still asymptotically \\(n\log n\\).

But a partition of \\(1\\) record versus \\(n-1\\) records does not have a fixed positive split ratio. Its asymptotic behavior becomes quadratic under the linear-local-work model.

### **Laboratory 4 — Randomized quicksort comparison experiment**

#### **15.10 Purpose**

Validate the expected comparison-count model:

\\[ E_n=2(n+1)H_n-4n \\]

using deterministic random seeds and independently generated pivot choices.

#### **15.11 Python simulation**

```python
import random
from statistics import mean, median


def randomized_comparisons(n, rng):

    if n < 0:
        raise ValueError("Negative size")

    pending = [n]

    comparisons = 0

    while pending:

        size = pending.pop()

        if size <= 1:
            continue

        comparisons += size - 1

        pivot_rank = rng.randrange(size)

        pending.append(pivot_rank)

        pending.append(
            size - pivot_rank - 1
        )

    return comparisons


n = 1000

rng = random.Random(42)

samples = [
    randomized_comparisons(n, rng)
    for _ in range(1000)
]

harmonic = sum(
    1 / i for i in range(1, n + 1)
)

expected = (
    2 * (n + 1) * harmonic - 4 * n
)

print("Analytical expectation:", expected)

print("Simulated mean:", mean(samples))

print("Simulated median:", median(samples))

print("Maximum observed:", max(samples))
```

The analytical expectation for \\(n=1000\\) is approximately:

\\[ 10,985.91 \\]

comparisons.

The worst possible comparison count is:

\\[ 499,500 \\]

The simulation should produce an empirical mean near the analytical expectation, subject to sampling variation.

This simulation was not executed during the lesson, so no empirical mean or percentile is claimed.

### **Laboratory 5 — Workload-weighted banking performance**

#### **15.12 Mixed transaction workloads**

Suppose a banking reconciliation algorithm encounters three workload categories.

| Workload                  | Probability | Modeled work |
| ------------------------- | ----------- | ------------ |
| Balanced batches          | 90%         | 10,000       |
| Moderately skewed batches | 9%          | 30,000       |
| Pathological batches      | 1%          | 1,000,000    |

Expected work:

\\[ E[X] = 0.90(10000) + 0.09(30000) + 0.01(1000000) \\]

\\[ =9000+2700+10000 \\]

\\[ \boxed{E[X]=21700} \\]

The rare pathological workload contributes:

\\[ \frac{10000}{21700} \approx46.08\\% \\]

of total expected work.

03K6K9K12KBalancedModerate skewPathological

One percent of the workload contributes approximately 46% of the expected processing cost.

#### **15.13 Percentile interpretation**

Under the discrete cost distribution above, define:

\\[ Q(p)=\inf\\{x:F(x)\ge p\\} \\]

Then:

| Statistic | Modeled work |
| --------- | ------------ |
| p50       | 10,000       |
| p95       | 30,000       |
| p99       | 30,000       |
| p99.9     | 1,000,000    |
| Mean      | 21,700       |
| Maximum   | 1,000,000    |

This example demonstrates why p99 alone can miss important rare workloads.

Production engineering may require examining p99.9, maximum observed latency, workload categories and resource consumption separately.

### **Laboratory 6 — Distributed processing and recursive fan-out**

#### **15.14 Distributed architecture**

Reconciliation coordinatorPartition APartition BWorker A1Worker A2Worker B1Worker B2Partial result aggregationFinal reconciliation result

Suppose every recursive node incurs a fixed scheduling cost \\(s\\), and every internal node also scans its current partition.

The recurrence is:

\\[ T(n)=2T(n/2)+cn+s \\]

For \\(n=2^h\\), the exact modeled cost is:

\\[ T(n)=cn\log_2n+s(n-1)+nt_0 \\]

where \\(t_0\\) is the complete base-case cost.

The asymptotic result remains:

\\[ \Theta(n\log n) \\]

But the scheduling term:

\\[ s(n-1) \\]

can dominate practical workloads for small partitions.

#### **15.15 Recursive cutoff strategy**

Instead of recursively splitting until every subproblem contains one record, stop at a threshold \\(k\\).

For powers of two with \\(k\\) dividing \\(n\\):

\\[ \text{Depth}=\log_2(n/k) \\]

\\[ \text{Leaves}=n/k \\]

\\[ \text{Internal nodes}=n/k-1 \\]

\\[ \text{Total nodes}=2n/k-1 \\]

For:

\\[ n=1,048,576 \\]

and:

\\[ k=1024 \\]

the recursive architecture has:

\\[ 1024 \\]

leaf tasks and:

\\[ 2047 \\]

total nodes.

Without a cutoff, it would have:

\\[ 2,097,151 \\]

total nodes.

#### **15.16 Interactive task granularity model**

### **Recursive task granularity planner**

Input records: 1,048,576Leaf processing threshold: 1,024 recordsAssumed overhead per node: 100 µs

Leaf tasks

# **1,024**

Total recursive nodes

# **2,047**

Tree depth in edges

# **10**

Aggregate scheduling overhead

# **0.205 s**

Assumes balanced splitting and identical overhead for every node. Aggregate overhead is not parallel wall-clock duration.

This is a fundamental principle in parallel processing: finer-grained decomposition creates more parallelism opportunities, but excessive task granularity can make scheduling overhead dominate useful computation.

## **16 — Technical summary, official references and next lesson**

### **16.1 Mathematical formula reference**

| Concept                                | Formula                                        |
| -------------------------------------- | ---------------------------------------------- |
| Divide-and-conquer recurrence          | \\(T(n)=aT(n/b)+f(n)\\)                        |
| Critical exponent                      | \\(p=\log_ba\\)                                |
| Recursion-tree height                  | \\(\log_bn\\)                                  |
| Nodes at level \\(i\\)                 | \\(a^i\\)                                      |
| Subproblem size at level \\(i\\)       | \\(n/b^i\\)                                    |
| Polynomial local work per level        | \\(cn^d(a/b^d)^i\\)                            |
| Leaf count                             | \\(n^{\log_ba}\\)                              |
| Arithmetic series                      | \\(n(n+1)/2\\)                                 |
| Geometric series                       | \\((1-r^{h+1})/(1-r)\\)                        |
| Full binary tree calls                 | \\(2n-1\\), for \\(n\\) leaves                 |
| Balanced work, powers of two           | \\(n(\log_2n+1)\\)                             |
| Balanced work, arbitrary integers      | \\(n(h+3)-2^{h+1}\\)                           |
| Unbalanced work                        | \\(n(n+1)/2+n-1\\)                             |
| Akra–Bazzi exponent                    | \\(\sum a_ib_i^p=1\\)                          |
| Fibonacci characteristic equation      | \\(r^2-r-1=0\\)                                |
| Fibonacci generating function          | \\(x/(1-x-x^2)\\)                              |
| Expected quicksort comparisons         | \\(2(n+1)H_n-4n\\)                             |
| Expected random-permutation inversions | \\(n(n-1)/4\\)                                 |
| Binary partition entropy               | \\(-\alpha\ln\alpha-(1-\alpha)\ln(1-\alpha)\\) |

### **16.2 Master Theorem reference**

\\[ T(n)=aT(n/b)+f(n),\qquad p=\log_ba \\]

**Case 1 — Recursive work dominates**

\\(f(n)=O(n^{p-\epsilon})\\)

\\[ T(n)=\Theta(n^p) \\]

**Case 2 — Balanced work**

\\(f(n)=\Theta(n^p)\\)

\\[ T(n)=\Theta(n^p\log n) \\]

**Case 3 — Local work dominates**

\\(f(n)=\Omega(n^{p+\epsilon})\\)

With regularity:

\\(af(n/b)\le cf(n),\quad c<1\\)

\\[ T(n)=\Theta(f(n)) \\]

### **16.3 Comparison of recurrence-solving methods**

| Method                  | Best suited for                                  |
| ----------------------- | ------------------------------------------------ |
| Expansion               | Simple decrement and geometric recurrences       |
| Recursion tree          | Visualizing work across recursive levels         |
| Substitution            | Proving exact or asymptotic bounds               |
| Master Theorem          | Equal fixed-factor divide and conquer            |
| Extended Master Theorem | Logarithmic boundary factors                     |
| Characteristic roots    | Linear constant-coefficient recurrences          |
| Generating functions    | Sequence and combinatorial recurrences           |
| Akra–Bazzi              | Unequal fixed-ratio recursive subproblems        |
| Expected recurrence     | Randomized and distribution-sensitive algorithms |
| Numerical evaluation    | Exact finite-size cost estimation                |

### **16.4 Actual execution evidence and limitations**

| Item                                 | Status                                          |
| ------------------------------------ | ----------------------------------------------- |
| Canonical Lesson 013 title           | Confirmed from updated roadmap                  |
| Canonical Lesson 014 title           | Confirmed from updated roadmap                  |
| Python recursive validation          | 512 configurations passed                       |
| Assertion failures                   | Zero                                            |
| Python benchmark samples             | 40 actual measurements                          |
| Benchmark input sizes                | 64, 128, 256, 512                               |
| Expanded Python listing              | Not separately executed in full                 |
| C# implementations                   | Not compiled or executed                        |
| Exact rational expectation checks    | Included in listing; not executed               |
| Randomized quicksort simulation      | Provided; not executed                          |
| Physical linear-local-work benchmark | Provided; not executed                          |
| Runtime source audit                 | Pinned references provided; not freshly audited |
| Banking scenarios                    | Synthetic analytical laboratories               |

The .NET SDK was unavailable. The actual Python experiment measured recurrence-counter execution, not the complete hypothetical processing workload.

I selected the synthetic partitioning model, input sizes, recursion guardrails, banking fixtures and benchmark repetitions as lesson-local engineering decisions. The additional average-case analysis from the Lesson 012 prompt has been incorporated without replacing the canonical recurrence syllabus.

### **16.5 Official and academic references**

| Reference                                                                                                                                                  | Coverage                                     |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------- |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                 | Recursive algorithms and complexity          |
| [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com) | Divide and conquer and randomized algorithms |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)   | Recurrences, induction and probability       |
| [Microsoft — BigInteger](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.biginteger?utm_source=chatgpt.com)                                   | Exact integer arithmetic                     |
| [Microsoft — BitOperations](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.bitoperations?utm_source=chatgpt.com)                             | Integer bit operations                       |
| [Microsoft — Array.Sort](https://learn.microsoft.com/en-us/dotnet/api/system.array.sort?utm_source=chatgpt.com)                                            | Production sorting behavior                  |
| [Python — functools](https://docs.python.org/3/library/functools.html?utm_source=chatgpt.com)                                                              | Memoization and caching                      |
| [Python — fractions](https://docs.python.org/3/library/fractions.html?utm_source=chatgpt.com)                                                              | Exact rational arithmetic                    |
| [Python — Sorting HOWTO](https://docs.python.org/3/howto/sorting.html?utm_source=chatgpt.com)                                                              | Adaptive sorting                             |
| [Python — timeit](https://docs.python.org/3/library/timeit.html?utm_source=chatgpt.com)                                                                    | Benchmark methodology                        |
| [Python — sys](https://docs.python.org/3/library/sys.html?utm_source=chatgpt.com)                                                                          | Recursion limits and runtime information     |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                     | Controlled .NET benchmarking                 |

Supplementary community references:

- [Algorithm Cookbook](https://brain.tamnd.com/programming/algorithms/?utm_source=chatgpt.com)
- [CP-Algorithms](https://cp-algorithms.com/?utm_source=chatgpt.com)

### **16.6 Recommended textbooks**

| Book                                            | Authors                           | Relevant study areas                             |
| ----------------------------------------------- | --------------------------------- | ------------------------------------------------ |
| *Introduction to Algorithms*                    | Cormen, Leiserson, Rivest, Stein  | Recurrences and Master Theorem                   |
| *Algorithm Design*                              | Kleinberg, Tardos                 | Divide and conquer and proof techniques          |
| *Algorithms*                                    | Dasgupta, Papadimitriou, Vazirani | Recursive algorithms                             |
| *Concrete Mathematics*                          | Graham, Knuth, Patashnik          | Summations, recurrences and generating functions |
| *An Introduction to the Analysis of Algorithms* | Sedgewick, Flajolet               | Mathematical and probabilistic analysis          |
| *The Art of Computer Programming*               | Donald Knuth                      | Fundamental mathematical analysis                |

### **16.7 Central engineering principles**

The most important conclusions from Lesson 013 are:

**1. Derive the recurrence from the actual algorithm.** Count subproblems, their sizes and the work performed outside recursion.

**2. Recursion depth is not total work.** A logarithmic-depth tree may contain linear, polynomial or greater total computation.

**3. The Master Theorem has specific mathematical assumptions.** Use other techniques when those assumptions do not hold.

**4. Partition quality affects both complexity and resource consumption.** Balanced partitioning often reduces work, stack depth and processing skew.

**5. Distinguish recursive computation from recurrence evaluation.** A mathematical estimator can calculate the cost of a huge computation without executing that computation.

**6. Probability models must be explicit.** Average-case and randomized complexity depend on clearly defined distributions.

**7. Mathematical proofs, operation counts and benchmarks are complementary.** None alone provides a complete understanding of algorithm behavior.

# **Next lesson**

## **Lesson 014 — Induction, Contradiction & Exchange Proofs**

The canonical title has been confirmed from our updated DSA Engineering Master Roadmap.&#x20;

dsa-engineering-master-roadmap(1).md



Lesson 014 will deepen the mathematical proof techniques required to establish algorithm correctness, termination, optimality and complexity bounds.

| Area                       | Upcoming coverage                                                 |
| -------------------------- | ----------------------------------------------------------------- |
| Mathematical induction     | Weak, strong and structural induction                             |
| Well-founded reasoning     | Ranking functions and lexicographic orders                        |
| Contradiction              | Contrapositive and minimal counterexamples                        |
| Combinatorial reasoning    | Pigeonhole principle and finite collision bounds                  |
| Greedy algorithms          | Exchange arguments and optimality proofs                          |
| Correctness engineering    | Preconditions, postconditions and inductive invariants            |
| Counterexample engineering | Finite relation checking and counterexample minimization          |
| Implementation             | Standalone C# and Python proof-oriented algorithms                |
| Practical laboratories     | Banking allocation, scheduling and invalid optimization detection |

### **Reusable Lesson 014 prompt**

Start Lesson 014 — Induction, Contradiction & Exchange Proofs.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Continue Phase 02 — Discrete Mathematics & Complexity Analysis.

Teach me in full technical detail, including mathematical proof fundamentals, propositions, predicates, quantifiers, direct proofs, contrapositive proofs, proof by contradiction, weak induction, strong induction, structural induction, well-founded induction, induction hypotheses, strengthened induction hypotheses, minimal counterexamples, constructive and nonconstructive proofs, pigeonhole principle, finite collision lower bounds, ranking functions, lexicographic termination arguments, recursive correctness proofs, inductive invariants, exchange arguments, greedy-choice properties and optimality proofs.

Include mathematical derivations, formal proof templates, internal state diagrams, worked proofs, invalid proof demonstrations, counterexamples, algorithm correctness and termination arguments, standalone C# and Python implementations, inductive recursive functions, runtime assertions, deterministic finite relation checkers, counterexample minimization, exhaustive finite-domain validation, reproducible execution evidence and enterprise banking laboratories.

Distinguish mathematical proofs, proof sketches, empirical software validation, finite-domain verification and absence of observed failures.

No cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

&#x20;Copy promptStart Lesson 014&#x20;
