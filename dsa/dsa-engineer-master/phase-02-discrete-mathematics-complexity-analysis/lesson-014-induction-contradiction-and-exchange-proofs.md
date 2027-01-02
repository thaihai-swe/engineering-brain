# **Lesson 014 — Induction, Contradiction & Exchange Proofs**

## **01 — Learning objectives and prerequisites**

An algorithm that produces correct results for one million test cases is not necessarily correct for every valid input.

Testing provides empirical evidence. Mathematical proofs establish that a property holds throughout a specified domain, provided the assumptions and reasoning are valid.

As we continue Phase 02 — Discrete Mathematics & Complexity Analysis, we will move from analyzing how much work an algorithm performs to establishing why an algorithm is correct, why it terminates and why its solution is optimal.

This lesson builds on Lesson 005 — Algorithm Correctness & Invariants and Lesson 013's recurrence analysis.

### **1.1 Learning objectives**

By the end of this lesson, you should understand the following mathematical and engineering techniques.

| Area                       | Technical coverage                                       |
| -------------------------- | -------------------------------------------------------- |
| Mathematical logic         | Propositions, predicates, quantifiers, implications      |
| Direct proofs              | Deriving conclusions from assumptions                    |
| Contrapositive proofs      | Establishing equivalent implications                     |
| Contradiction              | Proving impossibility                                    |
| Weak induction             | Establishing sequential properties                       |
| Strong induction           | Reasoning over multiple smaller subproblems              |
| Structural induction       | Recursive data structures                                |
| Well-founded induction     | Generalized termination and correctness                  |
| Minimal counterexamples    | Reasoning about the smallest possible failure            |
| Pigeonhole principle       | Collision and impossibility bounds                       |
| Ranking functions          | Algorithm termination                                    |
| Exchange arguments         | Greedy algorithm optimality                              |
| Counterexample engineering | Finding and minimizing invalid inputs                    |
| Software verification      | Assertions, exhaustive checking and differential testing |
| Enterprise engineering     | Banking scheduling, allocation and reconciliation        |

### **1.2 Prerequisites**

The mathematical foundations from our previous lessons remain important.

| Previous lesson | Required foundation                             |
| --------------- | ----------------------------------------------- |
| Lesson 002      | Problem specifications and computational models |
| Lesson 004      | Abstract data types and interface contracts     |
| Lesson 005      | Preconditions, postconditions and invariants    |
| Lesson 007      | Testing, debugging and edge conditions          |
| Lesson 009      | Sets, relations, functions and logic            |
| Lesson 013      | Recurrences and recursive decomposition         |

### **1.3 The four dimensions of algorithm verification**

These properties are logically distinct.

A sorting algorithm may terminate and produce a permutation of its input, but the permutation might not be sorted.

A scheduling algorithm may produce a valid schedule without producing the optimal schedule.

An algorithm may be correct and optimal but require exponential execution time.

We must prove each required property separately.

The latest roadmap confirms Lesson 014's canonical scope, including strong induction, minimal counterexamples, structural induction, pigeonhole reasoning, lexicographic ranking, constructive and nonconstructive proofs, and exchange arguments. It also requires a deterministic finite relation checker and a scheduling counterexample laboratory. We will follow the updated standalone 16-section standard.&#x20;

dsa-engineering-master-roadmap(1).md

dsa-lesson-standard(1).md



## **02 — Fundamental concepts and terminology**

### **2.1 What is a mathematical proof?**

A mathematical proof is a sequence of logically justified statements establishing that a conclusion follows from specified assumptions.

An algorithm correctness proof generally has the following structure:

\\[ \text{Precondition} \implies \text{Algorithm satisfies postcondition} \\]

For total correctness, we must additionally establish termination.

For example, consider:

```python
def maximum(values):
    result = values[0]

    for value in values:
        if value > result:
            result = value

    return result
```

The intended specification is:

\\[ \operatorname{maximum}(A)=\max(A) \\]

But this specification is incomplete unless we establish the valid input domain.

**Preconditions:**

- The input is a finite, nonempty sequence.
- Its elements belong to a totally ordered domain.
- The input remains unchanged during execution.

**Postconditions:**

\\[ r\in A \\]

\\[ \forall x\in A,\quad x\le r \\]

The first postcondition establishes that the returned value belongs to the input. The second establishes that no input element is greater.

Both are necessary.

Returning positive infinity might satisfy the second condition for finite integers, but would violate the first.

### **2.2 Fundamental proof terminology**

| Term             | Meaning                                          |
| ---------------- | ------------------------------------------------ |
| Axiom            | An accepted starting assumption                  |
| Definition       | The precise meaning of a mathematical object     |
| Proposition      | A statement that is true or false                |
| Predicate        | A statement depending on one or more variables   |
| Lemma            | An intermediate result supporting a larger proof |
| Theorem          | A mathematical statement established by proof    |
| Corollary        | A result following from an established theorem   |
| Hypothesis       | An assumption used in reasoning                  |
| Invariant        | A property preserved during computation          |
| Counterexample   | An instance that disproves a universal claim     |
| Witness          | An instance demonstrating an existential claim   |
| Contradiction    | Derivation of logically incompatible statements  |
| Ranking function | A measure that decreases during computation      |

### **2.3 Proof techniques overview**

| Technique               | Primary application                                |
| ----------------------- | -------------------------------------------------- |
| Direct proof            | Arithmetic and logical properties                  |
| Contrapositive          | Implications whose reverse-negative form is easier |
| Contradiction           | Impossibility and uniqueness                       |
| Weak induction          | Sequential algorithms and sums                     |
| Strong induction        | Recursive decomposition                            |
| Structural induction    | Trees, lists and recursive expressions             |
| Well-founded induction  | General recursive correctness                      |
| Minimal counterexample  | Proving no smallest failure can exist              |
| Pigeonhole principle    | Collision and counting bounds                      |
| Exchange argument       | Greedy optimization                                |
| Exhaustive finite proof | Completely enumerated finite domains               |

These techniques are not mutually exclusive. A single algorithm proof may combine induction, contradiction and an exchange argument.

### **2.4 Correctness versus optimality**

Let \\(F(x)\\) denote the set of feasible solutions for input \\(x\\).

An algorithm returning \\(s\\) is correct with respect to feasibility if:

\\[ s\in F(x) \\]

For a minimization problem with objective function \\(c\\), optimality additionally requires:

\\[ \forall t\in F(x),\quad c(s)\le c(t) \\]

For a maximization problem:

\\[ \forall t\in F(x),\quad c(s)\ge c(t) \\]

For example, a banking batch scheduler may return a collection of nonoverlapping jobs.

That establishes feasibility.

It does not establish that the scheduler selected the maximum possible number of jobs.

### **2.5 Evidence hierarchy**

| Evidence                          | What it establishes                                                |
| --------------------------------- | ------------------------------------------------------------------ |
| One successful example            | Correctness for that example                                       |
| Randomized testing                | Observed behavior on sampled inputs                                |
| Property-based testing            | Observed satisfaction of specified properties                      |
| Exhaustive finite-domain checking | Correctness over the enumerated domain, assuming a correct checker |
| Mathematical proof                | A theorem over the stated mathematical domain                      |
| Machine-checked proof             | A theorem verified within a formal logical system                  |

Even a machine-checked proof depends on its formal specification, assumptions and trusted verification infrastructure.

## **03 — Mathematical foundations**

### **3.1 Propositions and logical connectives**

Let \\(P\\) and \\(Q\\) be propositions.

| Expression               | Meaning                |
| ------------------------ | ---------------------- |
| \\(\neg P\\)             | Not P                  |
| \\(P\land Q\\)           | P and Q                |
| \\(P\lor Q\\)            | P or Q                 |
| \\(P\Rightarrow Q\\)     | P implies Q            |
| \\(P\Leftrightarrow Q\\) | P if and only if Q     |
| \\(P\oplus Q\\)          | Exactly one of P and Q |

The truth table for implication is particularly important.

| P     | Q     | \\(P\Rightarrow Q\\) |
| ----- | ----- | -------------------- |
| False | False | True                 |
| False | True  | True                 |
| True  | False | False                |
| True  | True  | True                 |

An implication is false only when its premise is true and its conclusion is false.

This is precisely the structure of a counterexample to an algorithm contract.

### **3.2 Quantifiers**

Universal quantification:

\\[ \forall x\in D,\quad P(x) \\]

means that the predicate holds for every element in domain \\(D\\).

Existential quantification:

\\[ \exists x\in D,\quad P(x) \\]

means that at least one element satisfies the predicate.

The negation rules are:

\\[ \neg(\forall x,\ P(x)) \iff \exists x,\ \neg P(x) \\]

\\[ \neg(\exists x,\ P(x)) \iff \forall x,\ \neg P(x) \\]

Therefore, disproving a universal algorithm correctness claim requires only one valid counterexample.

### **3.3 Quantifier ordering**

Consider:

\\[ \forall x\ \exists y:\ y>x \\]

This is true over the integers.

For every integer, another larger integer exists.

But:

\\[ \exists y\ \forall x:\ y>x \\]

is false over the integers.

There is no single integer greater than every integer.

This distinction matters in algorithm complexity.

The definition of Big-O requires:

\\[ \exists c>0,\exists n_0, \forall n\ge n_0: f(n)\le cg(n) \\]

The constants must work for all sufficiently large inputs. They cannot be selected independently for every input size.

### **3.4 Direct proof**

**Theorem:** The sum of two even integers is even.

Let \\(a,b\\) be even integers.

By definition:

\\[ a=2k,\qquad b=2m \\]

for integers \\(k,m\\).

Then:

\\[ a+b=2k+2m \\]

\\[ =2(k+m) \\]

Since \\(k+m\\) is an integer, \\(a+b\\) is even.

This is a direct proof because we derive the conclusion directly from the assumptions.

#### **Engineering application: transaction conservation**

Suppose a transfer moves an amount \\(x\\) from account \\(A\\) to account \\(B\\).

\\[ A'=A-x \\]

\\[ B'=B+x \\]

Then:

\\[ A'+B'=(A-x)+(B+x) \\]

\\[ \boxed{A'+B'=A+B} \\]

This proves conservation of the combined balance under exact arithmetic.

It does not independently prove sufficient funds, authorization, atomicity or isolation. Those require additional conditions.

### **3.5 Contrapositive proof**

An implication:

\\[ P\Rightarrow Q \\]

is logically equivalent to:

\\[ \neg Q\Rightarrow\neg P \\]

The latter is called the contrapositive.

| Form           | Expression                    | Equivalent to original? |
| -------------- | ----------------------------- | ----------------------- |
| Original       | \\(P\Rightarrow Q\\)          | Yes                     |
| Contrapositive | \\(\neg Q\Rightarrow\neg P\\) | Yes                     |
| Converse       | \\(Q\Rightarrow P\\)          | Not generally           |
| Inverse        | \\(\neg P\Rightarrow\neg Q\\) | Not generally           |

**Theorem:** If \\(n^2\\) is even, then \\(n\\) is even.

Prove the contrapositive.

Assume \\(n\\) is odd:

\\[ n=2k+1 \\]

Then:

\\[ n^2=(2k+1)^2 \\]

\\[ =4k^2+4k+1 \\]

\\[ =2(2k^2+2k)+1 \\]

Therefore, \\(n^2\\) is odd.

Consequently:

\\[ n^2\text{ even}\Rightarrow n\text{ even} \\]

### **3.6 Proof by contradiction**

To prove proposition \\(P\\):

1. Assume \\(\neg P\\).
2. Derive a logical contradiction.
3. Conclude \\(P\\).

Symbolically:

\\[ \neg P\Rightarrow\bot \\]

where \\(\bot\\) denotes contradiction.

#### **Example: uniqueness of a minimum**

Suppose a finite nonempty set of integers has two distinct minimum values \\(a\\) and \\(b\\).

Because \\(a\\) is a minimum:

\\[ a\le b \\]

Because \\(b\\) is a minimum:

\\[ b\le a \\]

By antisymmetry:

\\[ a=b \\]

This contradicts the assumption that they are distinct.

Therefore, the minimum value is unique.

Notice that the index containing the minimum need not be unique. Multiple array elements may contain the same minimum value.

### **3.7 Weak mathematical induction**

Suppose we want to prove:

\\[ \forall n\ge n_0,\quad P(n) \\]

Weak induction requires two components.

**Base case:**

\\[ P(n_0) \\]

**Inductive step:**

\\[ \forall k\ge n_0,\quad P(k)\Rightarrow P(k+1) \\]

Together, they establish the proposition for every integer \\(n\ge n_0\\).

Induction does not require executing infinitely many cases. It establishes a rule that propagates truth throughout the domain.

### **3.8 Worked induction proof: arithmetic series**

Prove:

\\[ \sum\_{i=1}^{n}i=\frac{n(n+1)}2 \\]

for every nonnegative integer \\(n\\).

**Base case:&#x20;**\\(n=0\\)

\\[ \sum\_{i=1}^{0}i=0 \\]

and:

\\[ \frac{0(0+1)}2=0 \\]

Therefore, the base case holds.

**Induction hypothesis:**

Assume:

\\[ \sum\_{i=1}^{k}i=\frac{k(k+1)}2 \\]

**Inductive step:**

\\[ \sum\_{i=1}^{k+1}i = \sum\_{i=1}^{k}i+(k+1) \\]

Substitute the induction hypothesis:

\\[ =\frac{k(k+1)}2+(k+1) \\]

\\[ =\frac{k(k+1)+2(k+1)}2 \\]

\\[ =\frac{(k+1)(k+2)}2 \\]

This is exactly the required formula for \\(k+1\\).

Therefore:

\\[ \boxed{ \sum\_{i=1}^{n}i=\frac{n(n+1)}2 } \\]

This proof supports the exact operation-count calculations used in quadratic algorithm analysis.

### **3.9 Strong mathematical induction**

Strong induction permits assuming the proposition for every smaller valid input.

The inductive step becomes:

\\[ \left( \forall j,\ n_0\le j\<k:\ P(j) \right) \Rightarrow P(k) \\]

This is especially useful for recursive algorithms whose subproblems are not simply \\(n-1\\).

Weak and strong induction are equivalent in proving power over the natural numbers. Strong induction is often more convenient.

### **3.10 Strong induction proof: prime factorization existence**

**Theorem:** Every integer \\(n\ge2\\) is a product of one or more primes.

**Base case:** \\(2\\) is prime.

**Induction hypothesis:** Every integer from \\(2\\) through \\(n-1\\) can be expressed as a product of primes.

**Inductive step:**

If \\(n\\) is prime, the result follows immediately.

Otherwise:

\\[ n=ab \\]

where:

\\[ 2\le a\<n,\qquad 2\le b\<n \\]

By the induction hypothesis, both \\(a\\) and \\(b\\) are products of primes.

Their product is therefore also a product of primes.

This proves existence of prime factorization.

It does not prove uniqueness of prime factorization, which requires additional reasoning.

### **3.11 Strong induction and divide-and-conquer algorithms**

Suppose an algorithm divides an input of size \\(n\\) into two subproblems:

\\[ n_L=\lfloor n/2\rfloor \\]

\\[ n_R=\lceil n/2\rceil \\]

For \\(n\ge2\\):

\\[ 1\le n_L\<n \\]

\\[ 1\le n_R\<n \\]

Strong induction allows us to assume correctness for both subproblems.

The remaining obligation is to prove that combining their correct solutions produces a correct solution to the original problem.

This is the standard correctness architecture for merge sort, recursive aggregation, binary-tree processing and many divide-and-conquer algorithms.

### **3.12 Structural induction**

Structural induction operates on recursively defined objects rather than directly on integers.

Consider a binary tree:

\\[ Tree::=Empty\mid Node(value,left,right) \\]

To prove a property \\(P(T)\\) for every finite binary tree:

**Base case:**

\\[ P(Empty) \\]

**Structural step:**

\\[ P(L)\land P(R) \Rightarrow P(Node(v,L,R)) \\]

Structural induction is foundational for reasoning about trees, linked lists, abstract syntax trees, recursive expressions and compiler transformations.

### **3.13 Structural induction proof: tree edge count**

**Theorem:** A finite nonempty binary tree containing \\(n\\) nodes has \\(n-1\\) edges.

For a singleton tree:

\\[ n=1,\qquad e=0 \\]

The theorem holds.

For a general tree, let its nonempty child subtrees be \\(T_1,\ldots,T_k\\), where \\(k\in\\{0,1,2\\}\\).

By structural induction:

\\[ e(T_i)=n(T_i)-1 \\]

The parent contributes one edge to each nonempty child.

Therefore:

\\[ e(T)=\sum\_{i=1}^{k}(e(T_i)+1) \\]

\\[ =\sum\_{i=1}^{k}n(T_i) \\]

Since:

\\[ n(T)=1+\sum\_{i=1}^{k}n(T_i) \\]

we obtain:

\\[ \boxed{e(T)=n(T)-1} \\]

The proof assumes a genuine tree without cycles or shared child nodes.

### **3.14 Well-founded relations**

A strict relation \\(\prec\\) is well-founded when every nonempty subset has a minimal element.

In the usual mathematical setting, this excludes infinite descending chains:

\\[ x_0\succ x_1\succ x_2\succ\cdots \\]

The natural numbers under ordinary strict ordering are well-founded.

The integers under ordinary strict ordering are not:

\\[ 0>-1>-2>-3>\cdots \\]

Well-foundedness is essential for generalizing induction and proving termination.

### **3.15 Ranking functions**

A ranking function maps algorithm states into a well-founded domain.

\\[ V:S\rightarrow W \\]

For every nonterminal transition:

\\[ s\rightarrow s' \\]

we require:

\\[ V(s')\prec V(s) \\]

If every nonterminal state makes progress and the ranking strictly decreases, an infinite execution is impossible.

For a loop processing an array:

```python
i = 0

while i < n:
    process(i)
    i += 1
```

A suitable ranking function is:

\\[ V(i)=n-i \\]

Assuming `process(i)` terminates, every iteration decreases the ranking by one.

### **3.16 Lexicographic ranking**

Some algorithms contain nested state transitions where one variable increases while another decreases.

A single variable may therefore be insufficient to prove termination.

Define lexicographic ordering over pairs of natural numbers:

\\[ (a,b)\prec\_{\text{lex}}(c,d) \\]

if:

\\[ a\<c \\]

or:

\\[ a=c\land b\<d \\]

Consider:

```python
outer = 3
inner = 2

while outer > 0:
    if inner > 0:
        inner -= 1
    else:
        outer -= 1
        inner = 2
```

The ranking function is:

\\[ V=(outer,inner) \\]

The state transition:

\\[ (3,0)\rightarrow(2,2) \\]

increases the second component, but decreases the first.

Therefore, the pair decreases lexicographically.

Every transition decreases the lexicographic rank, even when the inner counter resets.

For initial outer value \\(a\\) and reset value \\(b\\), this particular loop executes:

\\[ a(b+1) \\]

iterations.

Its termination follows from well-foundedness, while its exact iteration count follows from the specific transition rules.

### **3.17 Minimal counterexample principle**

Suppose a proposition \\(P(n)\\) is claimed to hold for every natural number.

Assume it is false.

Then the set:

\\[ C=\\{n\in\mathbb N:\neg P(n)\\} \\]

is nonempty.

By well-ordering, \\(C\\) has a smallest element \\(m\\).

Therefore:

\\[ \neg P(m) \\]

but:

\\[ \forall k\<m,\quad P(k) \\]

If we can use these smaller valid cases to prove \\(P(m)\\), we derive a contradiction.

Consequently, no counterexample exists.

This technique is closely related to strong induction.

### **3.18 Constructive versus nonconstructive proofs**

A constructive proof establishes existence by providing a witness or a method to obtain one.

For example:

\\[ \exists x\in\mathbb Z:\ x^2=49 \\]

A constructive proof supplies \\(x=7\\).

A nonconstructive proof may establish that an object exists without identifying it.

For example, a counting argument can establish that a hash collision must exist without providing the colliding keys.

| Property                           | Constructive | Nonconstructive                         |
| ---------------------------------- | ------------ | --------------------------------------- |
| Establishes existence              | Yes          | Yes                                     |
| Provides a witness or construction | Yes          | Not necessarily                         |
| Automatically efficient            | No           | No                                      |
| Useful for algorithm design        | Frequently   | Frequently for bounds and impossibility |

An existence proof does not automatically provide an efficient algorithm.

### **3.19 Pigeonhole principle**

If \\(n\\) objects are distributed among \\(m\\) containers and \\(n>m\\), at least one container contains two or more objects.

More generally:

\\[ \boxed{ \max_i b_i\ge\left\lceil\frac nm\right\rceil } \\]

where \\(b_i\\) is the number of objects in container \\(i\\), and \\(m\ge1\\).

**Proof by contradiction:**

Assume every container contains fewer than \\(\lceil n/m\rceil\\) objects.

Then:

\\[ b_i\le\left\lceil\frac nm\right\rceil-1 \\]

Therefore:

\\[ \sum\_{i=1}^{m}b_i \le m\left(\left\lceil\frac nm\right\rceil-1\right) \<n \\]

This contradicts the fact that all \\(n\\) objects were distributed.

### **3.20 Interactive pigeonhole model**

### **Finite collision lower bound**

Objects: 17Containers: 5

Guaranteed maximum occupancy

# **4**

Minimum excess objects beyond one per container

# **12**

The diagram shows a balanced distribution that achieves the smallest possible maximum occupancy.

### **3.21 Minimum number of colliding pairs**

The pigeonhole principle guarantees that a collision exists, but we can derive a stronger bound.

For bucket occupancies:

\\[ b_1,b_2,\ldots,b_m \\]

the number of unordered pairs sharing a bucket is:

\\[ C=\sum\_{i=1}^{m}\binom{b_i}{2} \\]

Suppose two buckets contain \\(a\\) and \\(b\\) objects, with:

\\[ a\ge b+2 \\]

Moving one object from the larger bucket to the smaller changes the collision count by:

\\[ \Delta= \binom{a-1}{2}+\binom{b+1}{2} -\binom a2-\binom b2 \\]

Simplifying:

\\[ \Delta=b-a+1<0 \\]

Therefore, an uneven distribution cannot minimize collisions when two bucket occupancies differ by at least two.

Let:

\\[ n=qm+r,\qquad 0\le r\<m \\]

The minimum occurs when \\(r\\) buckets contain \\(q+1\\) objects and the remaining \\(m-r\\) buckets contain \\(q\\).

Hence:

\\[ \boxed{ C\_{\min} = r\binom{q+1}{2} +(m-r)\binom q2 } \\]

This is itself an exchange argument: moving an object from one bucket to another improves the objective.

### **3.22 Worked collision calculation**

Suppose a banking routing system distributes 1,000 transaction identifiers among 128 buckets.

\\[ 1000=7(128)+104 \\]

Therefore:

\\[ q=7,\qquad r=104 \\]

The guaranteed maximum occupancy is:

\\[ \left\lceil\frac{1000}{128}\right\rceil=8 \\]

The minimum number of colliding pairs is:

\\[ 104\binom82+24\binom72 \\]

\\[ =104(28)+24(21) \\]

\\[ \boxed{C\_{\min}=3416} \\]

This is a deterministic lower bound, independent of whether the hash function behaves randomly.

For independent uniform hashing, the expected number of colliding pairs is instead:

\\[ \mathbb E[C]=\binom{1000}{2}\frac1{128} \\]

\\[ =3902.34375 \\]

The deterministic lower bound and probabilistic expectation are different mathematical quantities.

### **3.23 Comparison sorting lower bound**

The pigeonhole principle also supports the decision-tree lower bound for comparison sorting.

For \\(n\\) distinct elements, there are:

\\[ n! \\]

possible input orderings.

A deterministic binary comparison decision tree of height \\(h\\) has at most:

\\[ 2^h \\]

leaves.

To distinguish every possible ordering:

\\[ 2^h\ge n! \\]

Therefore:

\\[ h\ge\lceil\log_2(n!)\rceil \\]

Using Stirling's approximation:

\\[ \ln(n!)=n\ln n-n+O(\ln n) \\]

we obtain:

\\[ \boxed{h\in\Omega(n\log n)} \\]

This is a worst-case comparison lower bound. It does not apply directly to noncomparison algorithms such as counting sort or radix sort.

## **04 — Internal architecture and memory layout**

### **4.1 Proof-oriented algorithm architecture**

A proof-oriented implementation separates the public contract, algorithm state, invariants and validation evidence.

Runtime assertions can check individual executions of an invariant.

The mathematical proof establishes why the invariant must hold for all valid executions.

### **4.2 Recursive summation architecture**

Our first standalone implementation will calculate the exact sum of the first \\(n\\) natural numbers.

\\[ S(n)= \begin{cases} 0,&n=0\\\ n+S(n-1),&n>0 \end{cases} \\]

The public contract is:

\\[ n\in\mathbb N \\]

The postcondition is:

\\[ S(n)=\frac{n(n+1)}2 \\]

For \\(n=4\\):

Each logical frame contains its input, continuation and child result.

The actual runtime frame layout depends on the compiler, interpreter, optimization level and execution environment.

### **4.3 Finite relation checker representation**

A binary relation over:

\\[ D=\\{0,1,\ldots,n-1\\} \\]

can be represented as a Boolean adjacency matrix:

\\[ M[i,j]= \begin{cases} 1,&(i,j)\in R\\\ 0,&(i,j)\notin R \end{cases} \\]

Consider:

\\[ R=\\{(0,0),(1,1),(2,2),(0,1),(1,2)\\} \\]

**Relation matrix**

**Transitivity failure**

The relation contains \\(0R1\\) and \\(1R2\\), but not \\(0R2\\).

Thus, the tuple:

\\[ (0,1,2) \\]

is a counterexample to transitivity.

### **4.4 Counterexample representation**

A useful counterexample report contains the violated property, relevant input values, expected behavior and observed behavior.

For the relation above:

```json
{
  "property": "transitivity",
  "witness": [0, 1, 2],
  "premise": true,
  "conclusion": false
}
```

This is substantially more useful than returning only `false`.

The witness enables deterministic reproduction and provides a concrete explanation of why the property fails.

### **4.5 Scheduling problem representation**

Our second major laboratory uses interval scheduling.

Each job contains:

```plaintext
Job
 ├── ID
 ├── Start time
 └── End time
```

Intervals are half-open:

\\[ [start,end) \\]

Two intervals are compatible when one finishes at or before the other begins.

Thus, the intervals \\([0,2)\\) and \\([2,4)\\) do not overlap.

The objective is to maximize the number of selected compatible jobs on one resource.

This is an unweighted optimization problem. Weighted scheduling will require different reasoning.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Proof-oriented recursive summation**

```plaintext
SUM(n)

    REQUIRE n >= 0

    IF n = 0
        RETURN 0

    child ← SUM(n - 1)

    ASSERT child = (n - 1)n / 2

    result ← child + n

    ASSERT result = n(n + 1) / 2

    RETURN result
```

The recursive call establishes the smaller subproblem result.

The assertion checks the property corresponding to the induction hypothesis.

The final assertion checks the postcondition for the current input.

### **5.2 Recursive correctness proof template**

Receive valid inputBase case?Prove direct resultConstruct smallersubproblemsProve ranking decreasesApply induction hypothesisCombine correct child resultsProve parent postconditionReturn correct resultYesNo

The critical obligations are that recursive arguments remain valid, become strictly smaller and produce sufficient information to construct the parent solution.

### **5.3 Finite relation checking**

A transitive relation satisfies:

\\[ \forall i,j,k\in D: (M[i,j]\land M[j,k]) \Rightarrow M[i,k] \\]

A deterministic checker enumerates all triples in lexicographic order.

```plaintext
CHECK-TRANSITIVITY(M)

    FOR i FROM 0 TO n - 1
        FOR j FROM 0 TO n - 1
            FOR k FROM 0 TO n - 1

                IF M[i,j] AND M[j,k]
                   AND NOT M[i,k]

                    RETURN (i,j,k)

    RETURN no counterexample
```

Because enumeration is lexicographic, the first returned witness is the lexicographically smallest violating triple.

### **5.4 Counterexample minimization**

A large failing input can be difficult to understand.

Counterexample minimization attempts to remove irrelevant input components while preserving the failure.

```plaintext
MINIMIZE-FAILURE(input)

    REQUIRE input fails

    REPEAT
        changed ← false

        FOR EACH removable element
            candidate ← input without element

            IF candidate still fails
                input ← candidate
                changed ← true
                BREAK

    UNTIL NOT changed

    RETURN input
```

This produces a deletion-minimal counterexample under the chosen transformation.

It does not necessarily produce the globally smallest counterexample.

That distinction is important in property-based testing and automated debugging.

### **5.5 Greedy algorithms**

A greedy algorithm makes a locally preferred choice at each step.

A typical structure is:

```plaintext
GREEDY(input)

    solution ← empty

    WHILE candidates remain

        candidate ← locally preferred candidate

        IF candidate is feasible
            add candidate to solution

        remove candidate from consideration

    RETURN solution
```

The difficult question is not how to implement the local choice.

The difficult question is whether that local choice is guaranteed to lead to a globally optimal solution.

### **5.6 Greedy-choice property**

A problem admits a particular greedy choice when at least one optimal solution contains that choice.

This does not mean every optimal solution must contain it.

For an optimization problem \\(P\\), suppose \\(g\\) is the greedy choice.

We must establish:

\\[ \exists O\in OPT(P):g\in O \\]

Then we reduce the remaining problem and prove that the same reasoning applies recursively.

### **5.7 Exchange argument architecture**

Suppose an optimal solution is:

\\[ O=(o_1,o_2,\ldots,o_k) \\]

and the greedy algorithm chooses \\(g_1\\).

An exchange argument constructs:

\\[ O'=(g_1,o_2,\ldots,o_k) \\]

and proves:

\\[ O'\in F(P) \\]

and, for a maximization problem:

\\[ value(O')\ge value(O) \\]

Because \\(O\\) was already optimal, \\(O'\\) must also be optimal.

The exchange must preserve feasibility and objective value. Merely replacing an element does not constitute a valid proof.

## **06 — Step-by-step worked examples**

### **6.1 Recursive summation trace**

For \\(n=5\\):

| Call | Child result | Local addition | Returned result |
| ---- | ------------ | -------------- | --------------- |
| S(0) | —            | —              | 0               |
| S(1) | 0            | 1              | 1               |
| S(2) | 1            | 2              | 3               |
| S(3) | 3            | 3              | 6               |
| S(4) | 6            | 4              | 10              |
| S(5) | 10           | 5              | 15              |

The exact number of recursive calls is:

\\[ C(n)=n+1 \\]

The number of additions is:

\\[ A(n)=n \\]

The maximum logical frame depth is:

\\[ D(n)=n+1 \\]

### **6.2 Invalid induction proof**

Consider the false claim:

> Every nonnegative integer is even.

The base case \\(0\\) is even.

Suppose someone attempts the inductive step:

\\[ k=2m \\]

Then:

\\[ k+1=2m+1 \\]

The result is odd, not even.

The base case is correct, but the inductive implication fails.

A successful base case alone cannot establish a universal property.

### **6.3 Invalid recurrence optimization**

Consider:

```python
def original(n):
    if n == 0:
        return 0

    return n + original(n - 1)
```

A developer proposes:

```python
def optimized(n):
    return n * n // 2
```

The smallest nonnegative counterexample is:

\\[ n=1 \\]

Original:

\\[ S(1)=1 \\]

Proposed optimization:

\\[ \lfloor1^2/2\rfloor=0 \\]

The correct closed form is:

\\[ \frac{n(n+1)}2 \\]

The invalid optimization has the correct asymptotic magnitude, \\(\Theta(n^2)\\) for the returned numerical value, but it does not preserve correctness.

Asymptotic equivalence of numerical expressions is not functional equivalence.

### **6.4 Interval scheduling fixture**

Suppose a bank has one reconciliation worker and six jobs.

| Job | Start | End | Duration |
| --- | ----- | --- | -------- |
| A   | 0     | 6   | 6        |
| B   | 1     | 3   | 2        |
| C   | 3     | 5   | 2        |
| D   | 5     | 7   | 2        |
| E   | 6     | 9   | 3        |
| F   | 7     | 10  | 3        |

Possible greedy rules include earliest start, shortest duration and earliest finish.

Only earliest finish is guaranteed to maximize the number of compatible intervals under this problem's assumptions.

### **6.5 Interactive greedy scheduling trace**

### **Greedy interval scheduling**

Earliest finishEarliest start

Selected jobs

# **B, C, D, F**

Total

# **4**

Job B: [1, 3)

Accepted

Job C: [3, 5)

Accepted

Job A: [0, 6)

Overlaps previous selection

Job D: [5, 7)

Accepted

Job E: [6, 9)

Overlaps previous selection

Job F: [7, 10)

Accepted

Earliest finish selects four jobs: B, C, D and F.

Earliest start selects only A and E.

Both produce feasible schedules. Only the first achieves the optimal cardinality.

### **6.6 Smallest earliest-start counterexample**

Consider:

| Job | Interval |
| --- | -------- |
| A   | [0,3)    |
| B   | [1,2)    |
| C   | [2,3)    |

Earliest start chooses A and rejects B and C.

The optimal solution chooses B and C.

Thus:

\\[ |G|=1,\qquad |OPT|=2 \\]

Three intervals are sufficient to disprove earliest-start optimality.

Three are also necessary: with at most two intervals, either both are compatible and earliest-start selects both, or they overlap and the maximum feasible cardinality is one.

### **6.7 Counterexample to shortest-duration scheduling**

Consider:

| Job | Interval | Duration |
| --- | -------- | -------- |
| A   | [0,4)    | 4        |
| B   | [3,5)    | 2        |
| C   | [4,8)    | 4        |

The shortest-duration rule selects B.

But B overlaps both A and C.

The optimal solution selects A and C.

Therefore, selecting the shortest job first is not generally optimal.

### **6.8 Weighted scheduling counterexample**

Consider three jobs:

| Job | Interval | Business value |
| --- | -------- | -------------- |
| A   | [0,2)    | 10             |
| B   | [2,4)    | 10             |
| C   | [0,4)    | 100            |

Earliest finish selects A and B:

\\[ value=20 \\]

The maximum-value solution selects C:

\\[ value=100 \\]

The original greedy proof applies to maximizing job count, not total business value.

Changing the objective invalidates the theorem's applicability.

## **07 — Correctness proofs and invariants**

### **7.1 Total correctness of recursive summation**

Define:

\\[ P(n): S(n)=\frac{n(n+1)}2 \\]

The proof from Section 3.8 establishes the postcondition by induction.

Termination follows from the ranking:

\\[ V(n)=n \\]

Each recursive call changes:

\\[ n\rightarrow n-1 \\]

while preserving nonnegativity.

Therefore, the mathematical algorithm is totally correct over the natural numbers.

A concrete implementation still needs to account for finite stack capacity and integer representation.

### **7.2 Correctness of the finite transitivity checker**

**Soundness:** If the checker returns \\((i,j,k)\\), its return condition guarantees:

\\[ M[i,j]=1 \\]

\\[ M[j,k]=1 \\]

\\[ M[i,k]=0 \\]

Therefore, the returned triple is a valid counterexample.

**Completeness:** If a counterexample exists, it belongs to \\(D^3\\). The checker enumerates every element of \\(D^3\\) unless it has already found another counterexample.

Consequently, it cannot return success while an unchecked counterexample exists.

**Minimality:** The checker enumerates triples in lexicographic order. All preceding triples have been checked and did not violate transitivity.

Therefore, the first returned triple is lexicographically minimal.

**Termination:** The three loops have finite bounds.

### **7.3 Reflexivity, symmetry and antisymmetry**

The same checking architecture supports other relation properties.

Reflexivity:

\\[ \forall i,\quad M[i,i] \\]

Symmetry:

\\[ \forall i,j,\quad M[i,j]\Rightarrow M[j,i] \\]

Antisymmetry:

\\[ \forall i,j,\quad (M[i,j]\land M[j,i])\Rightarrow i=j \\]

Irreflexivity:

\\[ \forall i,\quad\neg M[i,i] \\]

A partial order is reflexive, antisymmetric and transitive.

An equivalence relation is reflexive, symmetric and transitive.

### **7.4 Correctness of deletion-based minimization**

Let \\(F(x)\\) mean that input \\(x\\) reproduces a failure.

The minimizer starts with:

\\[ F(x_0)=true \\]

It replaces the current input only when:

\\[ F(x')=true \\]

Therefore, the invariant is:

\\[ \boxed{F(x)=true} \\]

Every accepted deletion decreases input length by one.

Thus, the ranking function:

\\[ V(x)=|x| \\]

strictly decreases.

At termination, no single-element deletion preserves the failure.

This establishes one-element deletion minimality, not global minimality.

For example, a failure predicate might hold for inputs of lengths 4 and 2, but not length 3. Starting from length 4, a single-deletion minimizer cannot reach length 2.

### **7.5 Formal interval scheduling specification**

Let:

\\[ J=\\{j_1,\ldots,j_n\\} \\]

Each job has:

\\[ s_j\<e_j \\]

A feasible schedule is a sequence of distinct jobs:

\\[ S=(j\_{i_1},\ldots,j\_{i_k}) \\]

satisfying:

\\[ e\_{j\_{i_r}}\le s\_{j\_{i\_{r+1}}} \\]

for every adjacent pair.

The objective is:

\\[ \max\_{S\in F(J)}|S| \\]

The earliest-finish algorithm sorts jobs by nondecreasing end time and accepts each job compatible with the last accepted job.

### **7.6 Exchange proof of earliest-finish optimality**

Let \\(g\\) be a job with the earliest finishing time among all jobs.

Let:

\\[ O=(o_1,o_2,\ldots,o_k) \\]

be an optimal schedule, ordered chronologically.

By the greedy selection rule:

\\[ e_g\le e\_{o_1} \\]

Since \\(O\\) is feasible:

\\[ e\_{o_1}\le s\_{o_2} \\]

Therefore:

\\[ e_g\le s\_{o_2} \\]

Construct:

\\[ O'=(g,o_2,\ldots,o_k) \\]

The new schedule remains feasible.

If \\(g\ne o_1\\), it cannot already occur later in \\(O\\): positive-duration intervals and chronological compatibility would imply \\(e_g>e\_{o_1}\\), contradicting the earliest-finish property.

Thus:

\\[ |O'|=|O|=k \\]

Therefore, \\(O'\\) is also optimal.

We have established that at least one optimal solution begins with the greedy choice.

### **7.7 Optimal substructure**

After selecting \\(g\\), define the residual problem:

\\[ J_g=\\{j\in J:s_j\ge e_g\\} \\]

Suppose the suffix of the exchanged optimal schedule were not optimal for \\(J_g\\).

Then a better suffix would exist.

Replacing the suffix with that better solution would produce a schedule larger than \\(O'\\).

That contradicts optimality.

Therefore, the residual problem also has an optimal solution that can be found using the same greedy rule.

### **7.8 Completing the greedy proof by strong induction**

**Base case:** For an empty job set, the empty schedule is optimal.

**Induction hypothesis:** Earliest-finish scheduling is optimal for every job set containing fewer than \\(n\\) jobs.

**Inductive step:** For a set of \\(n\\) jobs:

The exchange argument establishes an optimal solution beginning with \\(g\\).

The residual problem contains fewer than \\(n\\) jobs.

By the induction hypothesis, the greedy algorithm optimally solves the residual problem.

Therefore, the complete greedy schedule is optimal.

\\[ \boxed{ |Greedy(J)|=|OPT(J)| } \\]

This proof combines exchange reasoning, contradiction and strong induction.

### **7.9 Alternative proof: greedy stays ahead**

Let:

\\[ G=(g_1,\ldots,g_m) \\]

be the greedy schedule and:

\\[ O=(o_1,\ldots,o_k) \\]

an optimal schedule.

We prove:

\\[ e\_{g_i}\le e\_{o_i} \\]

for every index where both jobs exist.

The base case follows from earliest finish.

For the inductive step, assume:

\\[ e\_{g_i}\le e\_{o_i} \\]

Because \\(O\\) is feasible:

\\[ s\_{o\_{i+1}}\ge e\_{o_i}\ge e\_{g_i} \\]

Thus, \\(o\_{i+1}\\) is available after the greedy algorithm selects \\(g_i\\).

The greedy algorithm chooses an available job with the earliest end:

\\[ e\_{g\_{i+1}}\le e\_{o\_{i+1}} \\]

If \\(m\<k\\), then \\(o\_{m+1}\\) would remain compatible after \\(g_m\\), contradicting the greedy algorithm's termination.

Hence:

\\[ m\ge k \\]

Since the greedy schedule is feasible and \\(O\\) is optimal:

\\[ m\le k \\]

Therefore:

\\[ m=k \\]

This is another common greedy proof pattern.

### **7.10 Exchange argument validity checklist**

| Proof obligation     | Question                                         |
| -------------------- | ------------------------------------------------ |
| Feasibility          | Does the exchanged solution remain valid?        |
| Objective            | Is the exchanged solution at least as good?      |
| Distinctness         | Does the exchange introduce duplicate choices?   |
| Progress             | Does the residual problem become smaller?        |
| Optimal substructure | Is the remaining solution independently optimal? |
| Base case            | Is the smallest problem solved correctly?        |

Failing any one of these obligations may invalidate a greedy algorithm proof.

## **08 — Time and space complexity**

### **8.1 Recursive summation**

The recurrence is:

\\[ T(n)=T(n-1)+\Theta(1) \\]

Therefore:

\\[ T(n)\in\Theta(n) \\]

Maximum auxiliary stack storage:

\\[ S(n)\in\Theta(n) \\]

The closed-form implementation requires a constant number of arithmetic operations:

\\[ S(n)=\frac{n(n+1)}2 \\]

Under the unit-cost arithmetic model, this is \\(O(1)\\) time and space.

Under a bit-complexity model, an input containing \\(b\\) bits requires multiplication of approximately \\(b\\)-bit operands, so the cost depends on the integer multiplication algorithm.

### **8.2 Relation checking**

| Property      | Worst-case checks | Auxiliary space excluding matrix |
| ------------- | ----------------- | -------------------------------- |
| Reflexivity   | \\(n\\)           | \\(O(1)\\)                       |
| Irreflexivity | \\(n\\)           | \\(O(1)\\)                       |
| Symmetry      | \\(n^2\\)         | \\(O(1)\\)                       |
| Antisymmetry  | \\(n^2\\)         | \\(O(1)\\)                       |
| Transitivity  | \\(n^3\\)         | \\(O(1)\\)                       |

The adjacency matrix requires:

\\[ \Theta(n^2) \\]

Boolean entries.

A sparse relation representation can avoid examining some impossible premises, but its cost depends on relation density and adjacency structure.

### **8.3 Exhaustive relation enumeration**

A relation over \\(n\\) elements has \\(n^2\\) possible ordered pairs.

Each pair is either present or absent.

Therefore, the number of distinct relations is:

\\[ \boxed{2^{n^2}} \\]

| Domain size | Possible relations |
| ----------- | ------------------ |
| 1           | 2                  |
| 2           | 16                 |
| 3           | 512                |
| 4           | 65,536             |
| 5           | 33,554,432         |
| 6           | 68,719,476,736     |

Exhaustively checking transitivity for all relations has a worst-case bound of:

\\[ O(n^3 2^{n^2}) \\]

This rapid growth demonstrates why mathematical proofs are indispensable.

### **8.4 Greedy scheduling complexity**

The algorithm first sorts the jobs:

\\[ T\_{\text{sort}}(n)=O(n\log n) \\]

It then scans them once:

\\[ T\_{\text{scan}}(n)=\Theta(n) \\]

Therefore:

\\[ \boxed{T(n)=O(n\log n)} \\]

If the input is already sorted by finish time, the selection phase requires linear time.

The implementations in this lesson copy and sort the input and construct an output list. Their total additional storage is \\(O(n)\\), including the output.

### **8.5 Exhaustive scheduling oracle**

Every job can be included or excluded.

Therefore, a set of \\(n\\) jobs has:

\\[ 2^n \\]

candidate subsets.

A straightforward oracle can sort the jobs once, enumerate every subset and test compatibility in linear time per subset.

Its worst-case time is:

\\[ O(n\log n+n2^n) \\]

Its working storage is \\(O(n)\\) when subsets are generated one at a time.

### **8.6 Scaling comparison**

n log₂ n modelNumber of subsets

0300K600K900K1.2M48121620

| Jobs | Candidate subsets     |
| ---- | --------------------- |
| 10   | 1,024                 |
| 20   | 1,048,576             |
| 30   | 1,073,741,824         |
| 40   | 1,099,511,627,776     |
| 50   | 1,125,899,906,842,624 |

The exhaustive oracle is useful for validating small inputs. The proven greedy algorithm is suitable for much larger inputs.

### **8.7 Counterexample minimization complexity**

For an input of \\(n\\) elements, a deletion minimizer may attempt up to \\(n\\) deletions before accepting one.

Across all accepted reductions:

\\[ n+(n-1)+\cdots+1 \\]

Therefore, the worst-case number of failure-predicate evaluations is:

\\[ O(n^2) \\]

If one predicate evaluation costs \\(F(n)\\), a conservative bound is:

\\[ O(n^2F(n)+n^3) \\]

The additional cubic term accounts for copying candidate sequences of length \\(O(n)\\) during \\(O(n^2)\\) attempts.

Alternative representations can reduce copying overhead.

## **09 — Implementation from scratch in C#**

### **9.1 Implementation architecture**

We will implement six independent proof-oriented algorithms in a single standalone console application.

| Component         | Responsibility                                  |
| ----------------- | ----------------------------------------------- |
| `RecursiveSum`    | Recursive computation with inductive assertions |
| `SumFormula`      | Mathematically derived reference implementation |
| `CheckRelation`   | Deterministic relation property checking        |
| `Schedule`        | Earliest-finish and earliest-start scheduling   |
| `OptimalCount`    | Exhaustive reference oracle                     |
| `MinimizeFailure` | Deletion-based counterexample minimization      |

The implementation uses:

- `BigInteger` for exact mathematical summation.
- Typed records for job intervals and counterexamples.
- Explicit exceptions for invalid inputs.
- Runtime checks that remain active in Release builds.
- Deterministic ordering and tie-breaking.
- Explicit operation counters.

### **9.2 Complete standalone implementation**

Create a .NET 8 or later console application:

```bash
dotnet new console -n ProofEngineeringLab
cd ProofEngineeringLab
```

Replace `Program.cs` with:

```csharp

using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Numerics;

public readonly record struct SumResult(
    BigInteger Value,
    long Calls,
    long Additions
);

public readonly record struct Job(
    int Id,
    long Start,
    long End
);

public enum RelationProperty
{
    Reflexive,
    Irreflexive,
    Symmetric,
    Antisymmetric,
    Transitive
}

public readonly record struct Witness(
    int I,
    int J,
    int? K = null
);

public readonly record struct RelationResult(
    Witness? Violation,
    long Checks
)
{
    public bool Holds => Violation is null;
}

public readonly record struct ScheduleResult(
    Job[] Selected,
    long Checks
);

public static class ProofAlgorithms
{
    public static void Require(
        bool condition,
        string message)
    {
        if (!condition)
            throw new InvalidOperationException(
                message);
    }

    // -----------------------------------------
    // 1. Mathematical induction
    // -----------------------------------------

    public static BigInteger SumFormula(int n)
    {
        if (n < 0)
            throw new ArgumentOutOfRangeException(
                nameof(n));

        BigInteger value = n;

        return value * (value + 1) / 2;
    }

    public static SumResult RecursiveSum(int n)
    {
        // Educational recursion guardrail.
        if (n < 0 || n > 512)
            throw new ArgumentOutOfRangeException(
                nameof(n));

        return Visit(n);
    }

    private static SumResult Visit(int n)
    {
        if (n == 0)
            return new SumResult(0, 1, 0);

        SumResult child = Visit(n - 1);

        Require(
            child.Value == SumFormula(n - 1),
            "Induction hypothesis violated");

        BigInteger result = child.Value + n;

        Require(
            result == SumFormula(n),
            "Postcondition violated");

        return new SumResult(
            result,
            child.Calls + 1,
            child.Additions + 1
        );
    }

    // -----------------------------------------
    // 2. Finite relation verification
    // -----------------------------------------

    public static RelationResult CheckRelation(
        bool[,] matrix,
        RelationProperty property)
    {
        ArgumentNullException.ThrowIfNull(matrix);

        int n = matrix.GetLength(0);

        if (n != matrix.GetLength(1))
            throw new ArgumentException(
                "Relation matrix must be square");

        if (!Enum.IsDefined(property))
            throw new ArgumentOutOfRangeException(
                nameof(property));

        long checks = 0;

        if (property == RelationProperty.Reflexive ||
            property == RelationProperty.Irreflexive)
        {
            for (int i = 0; i < n; i++)
            {
                checks++;

                bool violation =
                    property ==
                        RelationProperty.Reflexive
                    ? !matrix[i, i]
                    : matrix[i, i];

                if (violation)
                    return new RelationResult(
                        new Witness(i, i),
                        checks);
            }

            return new RelationResult(null, checks);
        }

        for (int i = 0; i < n; i++)
        {
            for (int j = 0; j < n; j++)
            {
                if (property ==
                    RelationProperty.Transitive)
                {
                    for (int k = 0; k < n; k++)
                    {
                        checks++;

                        if (matrix[i, j] &&
                            matrix[j, k] &&
                            !matrix[i, k])
                        {
                            return new RelationResult(
                                new Witness(i, j, k),
                                checks);
                        }
                    }
                }
                else
                {
                    checks++;

                    bool violation =
                        property ==
                            RelationProperty.Symmetric
                        ? matrix[i, j] &&
                          !matrix[j, i]
                        : i != j &&
                          matrix[i, j] &&
                          matrix[j, i];

                    if (violation)
                        return new RelationResult(
                            new Witness(i, j),
                            checks);
                }
            }
        }

        return new RelationResult(null, checks);
    }

    // -----------------------------------------
    // 3. Interval scheduling
    // -----------------------------------------

    private static Job[] ValidateJobs(
        IEnumerable<Job> input)
    {
        ArgumentNullException.ThrowIfNull(input);

        Job[] jobs = input.ToArray();

        var ids = new HashSet<int>();

        foreach (Job job in jobs)
        {
            if (job.Start >= job.End)
                throw new ArgumentException(
                    "Invalid interval");

            if (!ids.Add(job.Id))
                throw new ArgumentException(
                    "Duplicate job ID");
        }

        return jobs;
    }

    public static ScheduleResult Schedule(
        IEnumerable<Job> input,
        bool earliestStart = false)
    {
        Job[] jobs = ValidateJobs(input);

        Array.Sort(jobs, (a, b) =>
        {
            int first = earliestStart
                ? a.Start.CompareTo(b.Start)
                : a.End.CompareTo(b.End);

            if (first != 0)
                return first;

            int second = earliestStart
                ? a.End.CompareTo(b.End)
                : a.Start.CompareTo(b.Start);

            return second != 0
                ? second
                : a.Id.CompareTo(b.Id);
        });

        var selected = new List<Job>();

        long? lastEnd = null;

        long checks = 0;

        foreach (Job job in jobs)
        {
            checks++;

            if (lastEnd is null ||
                job.Start >= lastEnd.Value)
            {
                selected.Add(job);

                lastEnd = job.End;
            }
        }

        return new ScheduleResult(
            selected.ToArray(),
            checks);
    }

    // -----------------------------------------
    // 4. Exhaustive scheduling oracle
    // -----------------------------------------

    public static int OptimalCount(
        IEnumerable<Job> input)
    {
        Job[] jobs = ValidateJobs(input);

        int n = jobs.Length;

        if (n > 20)
            throw new ArgumentException(
                "Exhaustive oracle limited to 20 jobs");

        Array.Sort(jobs, (a, b) =>
        {
            int c = a.Start.CompareTo(b.Start);

            return c != 0
                ? c
                : a.End.CompareTo(b.End);
        });

        int best = 0;

        ulong limit = 1UL << n;

        for (ulong mask = 0; mask < limit; mask++)
        {
            long? lastEnd = null;

            int count = 0;

            bool feasible = true;

            for (int i = 0; i < n; i++)
            {
                if ((mask & (1UL << i)) == 0)
                    continue;

                Job job = jobs[i];

                if (lastEnd.HasValue &&
                    job.Start < lastEnd.Value)
                {
                    feasible = false;
                    break;
                }

                lastEnd = job.End;

                count++;
            }

            if (feasible && count > best)
                best = count;
        }

        return best;
    }

    // -----------------------------------------
    // 5. Counterexample minimization
    // -----------------------------------------

    public static T[] MinimizeFailure<T>(
        IEnumerable<T> input,
        Func<T[], bool> fails)
    {
        ArgumentNullException.ThrowIfNull(input);
        ArgumentNullException.ThrowIfNull(fails);

        T[] current = input.ToArray();

        if (!fails(current))
            throw new ArgumentException(
                "Input must reproduce the failure");

        while (true)
        {
            bool changed = false;

            for (int i = 0; i < current.Length; i++)
            {
                T[] candidate = current
                    .Where((_, index) => index != i)
                    .ToArray();

                if (fails(candidate))
                {
                    current = candidate;

                    changed = true;

                    break;
                }
            }

            if (!changed)
                return current;
        }
    }
}

public static class Program
{
    private static void Validate()
    {
        // Validate inductive summation.
        for (int n = 0; n <= 512; n++)
        {
            SumResult result =
                ProofAlgorithms.RecursiveSum(n);

            ProofAlgorithms.Require(
                result.Value ==
                    ProofAlgorithms.SumFormula(n),
                "Incorrect sum");

            ProofAlgorithms.Require(
                result.Calls == n + 1,
                "Incorrect call count");

            ProofAlgorithms.Require(
                result.Additions == n,
                "Incorrect addition count");
        }

        // Validate a known relation counterexample.
        bool[,] relation =
        {
            { true,  true,  false },
            { false, true,  true  },
            { false, false, true  }
        };

        RelationResult checkedRelation =
            ProofAlgorithms.CheckRelation(
                relation,
                RelationProperty.Transitive);

        ProofAlgorithms.Require(
            checkedRelation.Violation ==
                new Witness(0, 1, 2),
            "Incorrect relation witness");

        // Validate scheduling.
        Job[] jobs =
        {
            new(1, 0, 6),
            new(2, 1, 3),
            new(3, 3, 5),
            new(4, 5, 7),
            new(5, 6, 9),
            new(6, 7, 10)
        };

        ScheduleResult greedy =
            ProofAlgorithms.Schedule(jobs);

        int optimal =
            ProofAlgorithms.OptimalCount(jobs);

        ProofAlgorithms.Require(
            greedy.Selected.Length == optimal,
            "Greedy schedule is not optimal");

        ProofAlgorithms.Require(
            optimal == 4,
            "Incorrect optimal cardinality");

        // Minimize the false optimization.
        Job[] minimized =
            ProofAlgorithms.MinimizeFailure(
                jobs,
                candidate =>
                    ProofAlgorithms.Schedule(
                        candidate,
                        earliestStart: true)
                        .Selected.Length
                    <
                    ProofAlgorithms.OptimalCount(
                        candidate));

        Console.WriteLine(
            "Recursive validation: 513 inputs");

        Console.WriteLine(
            $"Transitivity witness: " +
            $"{checkedRelation.Violation}");

        Console.WriteLine(
            $"Optimal schedule size: {optimal}");

        Console.WriteLine(
            "Minimized counterexample:");

        foreach (Job job in minimized)
            Console.WriteLine(job);
    }

    private static void Benchmark()
    {
        foreach (int n in new[] { 8, 12, 16 })
        {
            Job[] jobs = Enumerable
                .Range(0, n)
                .Select(i => new Job(i, i, i + 2))
                .ToArray();

            // Preliminary execution.
            ProofAlgorithms.Schedule(jobs);
            ProofAlgorithms.OptimalCount(jobs);

            var greedySamples = new double[5];
            var oracleSamples = new double[5];

            for (int i = 0; i < 5; i++)
            {
                long start = Stopwatch.GetTimestamp();

                int greedy = ProofAlgorithms
                    .Schedule(jobs)
                    .Selected.Length;

                long middle = Stopwatch.GetTimestamp();

                int optimal = ProofAlgorithms
                    .OptimalCount(jobs);

                long end = Stopwatch.GetTimestamp();

                ProofAlgorithms.Require(
                    greedy == optimal,
                    "Benchmark correctness failure");

                greedySamples[i] =
                    (middle - start) * 1000.0
                    / Stopwatch.Frequency;

                oracleSamples[i] =
                    (end - middle) * 1000.0
                    / Stopwatch.Frequency;
            }

            Array.Sort(greedySamples);
            Array.Sort(oracleSamples);

            Console.WriteLine(
                $"n={n}, " +
                $"greedy_ms={greedySamples[2]:F6}, " +
                $"oracle_ms={oracleSamples[2]:F6}");
        }
    }

    public static void Main()
    {
        Validate();

        Benchmark();
    }
}

```

Run:

```bash
dotnet run -c Release
```

### **9.3 Important implementation decisions**

#### **Exact arithmetic**

This expression is unsafe for sufficiently large `int` values:

```csharp
int result = n * (n + 1) / 2;
```

The multiplication can overflow before division occurs.

The implementation instead widens the operand before performing arithmetic:

```csharp
BigInteger value = n;

return value * (value + 1) / 2;
```

The mathematical proof assumes exact arithmetic. The implementation must preserve that assumption.

#### **Safe comparison**

The scheduling comparator uses:

```csharp
a.End.CompareTo(b.End)
```

rather than:

```csharp
(int)(a.End - b.End)
```

Subtraction-based comparison can overflow or lose information through narrowing conversion.

An invalid comparator can invalidate the sorting assumptions required by the greedy proof.

#### **Runtime assertions**

`Debug.Assert` is useful during development, but calls may be omitted from Release builds.

Our `Require` method remains active and throws an exception if a proof obligation fails during execution.

These checks supplement the proof; they do not replace it.

### **9.4 Operation-counter semantics**

| Counter                 | Meaning                                       |
| ----------------------- | --------------------------------------------- |
| `Calls`                 | Number of recursive invocations               |
| `Additions`             | Number of recursive sum-combination additions |
| `RelationResult.Checks` | Number of candidate tuples examined           |
| `ScheduleResult.Checks` | Number of job acceptance decisions            |

The addition counter does not count arithmetic inside diagnostic assertions.

Similarly, the scheduling counter excludes sorting comparisons.

These definitions prevent accidental comparisons between incompatible cost metrics.

The .NET SDK is unavailable in the current execution environment, so this C# listing has not been compiled or executed.

## **10 — Implementation from scratch in Python**

### **10.1 Complete standalone implementation**

The Python implementation follows the same mathematical contracts independently.

```python

from dataclasses import dataclass
from enum import Enum
from itertools import combinations, product
from typing import Callable, Iterable, TypeVar
from statistics import median
from time import perf_counter_ns


T = TypeVar("T")


def require(condition: bool, message: str):
    if not condition:
        raise RuntimeError(message)


# -----------------------------------------
# 1. Mathematical induction
# -----------------------------------------

@dataclass(frozen=True, slots=True)
class SumResult:
    value: int
    calls: int
    additions: int


def sum_formula(n: int) -> int:

    if type(n) is not int or n < 0:
        raise ValueError("Invalid input")

    return n * (n + 1) // 2


def recursive_sum(n: int) -> SumResult:

    if type(n) is not int or not 0 <= n <= 512:
        raise ValueError("Input outside supported range")

    def visit(k: int) -> SumResult:

        if k == 0:
            return SumResult(0, 1, 0)

        child = visit(k - 1)

        require(
            child.value == sum_formula(k - 1),
            "Induction hypothesis violated"
        )

        result = child.value + k

        require(
            result == sum_formula(k),
            "Postcondition violated"
        )

        return SumResult(
            result,
            child.calls + 1,
            child.additions + 1
        )

    return visit(n)


# -----------------------------------------
# 2. Finite relation verification
# -----------------------------------------

class RelationProperty(Enum):
    REFLEXIVE = "reflexive"
    IRREFLEXIVE = "irreflexive"
    SYMMETRIC = "symmetric"
    ANTISYMMETRIC = "antisymmetric"
    TRANSITIVE = "transitive"


@dataclass(frozen=True, slots=True)
class RelationResult:
    violation: tuple[int, ...] | None
    checks: int

    @property
    def holds(self) -> bool:
        return self.violation is None


def check_relation(
    matrix: list[list[bool]],
    property_name: RelationProperty
) -> RelationResult:

    n = len(matrix)

    if any(len(row) != n for row in matrix):
        raise ValueError("Matrix must be square")

    if any(
        type(value) is not bool
        for row in matrix
        for value in row
    ):
        raise TypeError("Boolean entries required")

    if not isinstance(property_name, RelationProperty):
        raise ValueError("Invalid property")

    checks = 0

    if property_name in (
        RelationProperty.REFLEXIVE,
        RelationProperty.IRREFLEXIVE
    ):

        for i in range(n):

            checks += 1

            violation = (
                not matrix[i][i]
                if property_name
                   is RelationProperty.REFLEXIVE
                else matrix[i][i]
            )

            if violation:
                return RelationResult((i, i), checks)

        return RelationResult(None, checks)

    for i in range(n):

        for j in range(n):

            if property_name is RelationProperty.TRANSITIVE:

                for k in range(n):

                    checks += 1

                    if (
                        matrix[i][j]
                        and matrix[j][k]
                        and not matrix[i][k]
                    ):
                        return RelationResult(
                            (i, j, k), checks
                        )

            else:

                checks += 1

                if property_name is RelationProperty.SYMMETRIC:

                    violation = (
                        matrix[i][j]
                        and not matrix[j][i]
                    )

                else:

                    violation = (
                        i != j
                        and matrix[i][j]
                        and matrix[j][i]
                    )

                if violation:
                    return RelationResult(
                        (i, j), checks
                    )

    return RelationResult(None, checks)


# -----------------------------------------
# 3. Interval scheduling
# -----------------------------------------

@dataclass(frozen=True, slots=True)
class Job:
    id: int
    start: int
    end: int


@dataclass(frozen=True, slots=True)
class ScheduleResult:
    selected: tuple[Job, ...]
    checks: int


def validate_jobs(
    input_jobs: Iterable[Job]
) -> list[Job]:

    jobs = list(input_jobs)

    ids = set()

    for job in jobs:

        if not isinstance(job, Job):
            raise TypeError("Job required")

        if any(
            type(value) is not int
            for value in (job.id, job.start, job.end)
        ):
            raise TypeError("Integer fields required")

        if job.start >= job.end:
            raise ValueError("Invalid interval")

        if job.id in ids:
            raise ValueError("Duplicate job ID")

        ids.add(job.id)

    return jobs


def schedule(
    input_jobs: Iterable[Job],
    earliest_start: bool = False
) -> ScheduleResult:

    jobs = validate_jobs(input_jobs)

    if earliest_start:

        jobs.sort(
            key=lambda j: (j.start, j.end, j.id)
        )

    else:

        jobs.sort(
            key=lambda j: (j.end, j.start, j.id)
        )

    selected = []

    last_end = None

    checks = 0

    for job in jobs:

        checks += 1

        if last_end is None or job.start >= last_end:

            selected.append(job)

            last_end = job.end

    return ScheduleResult(
        tuple(selected),
        checks
    )


# -----------------------------------------
# 4. Exhaustive scheduling oracle
# -----------------------------------------

def optimal_count(
    input_jobs: Iterable[Job]
) -> int:

    jobs = validate_jobs(input_jobs)

    n = len(jobs)

    if n > 20:
        raise ValueError("Oracle limited to 20 jobs")

    jobs.sort(
        key=lambda j: (j.start, j.end, j.id)
    )

    best = 0

    for mask in range(1 << n):

        last_end = None

        count = 0

        feasible = True

        for i, job in enumerate(jobs):

            if not (mask & (1 << i)):
                continue

            if (
                last_end is not None
                and job.start < last_end
            ):
                feasible = False
                break

            last_end = job.end

            count += 1

        if feasible:
            best = max(best, count)

    return best


# -----------------------------------------
# 5. Counterexample minimization
# -----------------------------------------

def minimize_failure(
    input_values: Iterable[T],
    fails: Callable[[tuple[T, ...]], bool]
) -> tuple[T, ...]:

    current = tuple(input_values)

    if not fails(current):
        raise ValueError("Input does not fail")

    while True:

        for i in range(len(current)):

            candidate = (
                current[:i] + current[i + 1:]
            )

            if fails(candidate):

                current = candidate

                break

        else:

            return current


# -----------------------------------------
# 6. Independent relation oracle
# -----------------------------------------

def transitivity_oracle(
    matrix: list[list[bool]]
) -> tuple[int, int, int] | None:

    n = len(matrix)

    edges = {
        (i, j)
        for i in range(n)
        for j in range(n)
        if matrix[i][j]
    }

    violations = [
        (i, j, k)
        for i, j in edges
        for j2, k in edges
        if j == j2 and (i, k) not in edges
    ]

    return min(violations, default=None)


# -----------------------------------------
# 7. Exhaustive software validation
# -----------------------------------------

def validate_relations():

    total = 0

    for n in range(5):

        count = 0

        for bits in product(
            (False, True),
            repeat=n * n
        ):

            matrix = [
                list(bits[i*n:(i+1)*n])
                for i in range(n)
            ]

            actual = check_relation(
                matrix,
                RelationProperty.TRANSITIVE
            )

            expected = transitivity_oracle(matrix)

            require(
                actual.violation == expected,
                "Relation oracle mismatch"
            )

            count += 1

        total += count

        print("Relation domain:", n, "cases:", count)

    return total


def validate_scheduling():

    intervals = list(
        combinations(range(5), 2)
    )

    universe = [
        Job(i, start, end)
        for i, (start, end)
        in enumerate(intervals)
    ]

    cases = 0

    smallest_failure = None

    for n in range(len(universe) + 1):

        for jobs in combinations(universe, n):

            expected = optimal_count(jobs)

            greedy = schedule(jobs)

            require(
                len(greedy.selected) == expected,
                "Earliest-finish counterexample"
            )

            false_optimization = schedule(
                jobs,
                earliest_start=True
            )

            if (
                smallest_failure is None
                and len(false_optimization.selected)
                    < expected
            ):
                smallest_failure = jobs

            cases += 1

    return cases, smallest_failure


def validate():

    for n in range(513):

        result = recursive_sum(n)

        require(
            result.value == sum_formula(n),
            "Sum mismatch"
        )

        require(
            result.calls == n + 1,
            "Call-count mismatch"
        )

        require(
            result.additions == n,
            "Addition-count mismatch"
        )

    relation_cases = validate_relations()

    scheduling_cases, failure = validate_scheduling()

    print("Recursive cases:", 513)

    print("Relation cases:", relation_cases)

    print("Scheduling cases:", scheduling_cases)

    print("Smallest scheduling failure:", failure)

    require(failure is not None, "Expected a failure")

    minimized = minimize_failure(
        failure,
        lambda jobs:
            len(schedule(jobs, True).selected)
            < optimal_count(jobs)
    )

    require(
        len(minimized) == 3,
        "Unexpected minimum counterexample"
    )


# -----------------------------------------
# 8. Performance benchmark
# -----------------------------------------

def benchmark():

    for n in (8, 12, 16):

        jobs = [
            Job(i, i, i + 2)
            for i in range(n)
        ]

        for function in (schedule, optimal_count):

            function(jobs)

            samples = []

            for _ in range(5):

                start = perf_counter_ns()

                function(jobs)

                elapsed = perf_counter_ns() - start

                samples.append(elapsed / 1_000_000)

            print({
                "n": n,
                "algorithm": function.__name__,
                "median_ms": median(samples),
                "samples_ms": samples
            })


if __name__ == "__main__":

    validate()

    benchmark()

```

Run:

```bash
python proof_engineering_lab.py
```

### **10.2 Python-specific considerations**

Python integers support arbitrary precision, so the recursive sum does not suffer from fixed-width integer overflow.

However, Python does not provide unlimited recursion depth.

The educational guardrail of 512 is intended to keep this example within ordinary recursion limits. It is not a universal guarantee for every interpreter configuration or existing call-stack depth.

The implementation uses explicit runtime checks rather than relying exclusively on:

```python
assert condition
```

Python assertions can be disabled when running with optimization:

```bash
python -O proof_engineering_lab.py
```

Public input validation should not depend on assertions that may be disabled.

### **10.3 Independent oracle design**

The matrix-based checker and set-based oracle represent the same relation differently.

**Implementation under test**

Boolean matrix

Enumerates ordered triples.

**Reference oracle**

Set of ordered pairs

```plaintext
(0,0) (0,1)
(1,1) (1,2)
(2,2)
```

Composes existing relation edges and finds missing edges.

Using different representations reduces the risk that both implementations contain exactly the same implementation error.

It does not eliminate the possibility of a shared specification error.

### **10.4 Exhaustive finite scheduling universe**

The scheduling validator constructs all positive-duration intervals whose endpoints belong to:

\\[ D=\\{0,1,2,3,4\\} \\]

There are:

\\[ \binom52=10 \\]

possible distinct intervals.

The validator examines every subset:

\\[ 2^{10}=1024 \\]

Each subset is compared with an exhaustive optimal scheduling oracle.

Across all 1,024 input subsets, the total number of candidate subsets considered by the oracle is:

\\[ \sum\_{k=0}^{10}\binom{10}{k}2^k \\]

Using the binomial theorem:

\\[ \boxed{3^{10}=59,049} \\]

This provides a useful example of nested combinatorial enumeration.

### **10.5 Global minimum versus local minimum**

The exhaustive scheduling validator enumerates input sets in increasing cardinality.

Therefore, its first discovered failure has minimum cardinality within the enumerated universe.

The deletion minimizer provides a different guarantee.

| Technique                             | Guarantee                                              |
| ------------------------------------- | ------------------------------------------------------ |
| Single-element deletion               | No individual deletion preserves failure               |
| Cardinality-ordered exhaustive search | Globally smallest cardinality within the finite domain |
| Lexicographic witness enumeration     | First witness under the defined ordering               |
| Randomized shrinking                  | Smaller observed counterexample, depending on strategy |

The full Python listing is provided for reproduction. Actual execution evidence from compact implementations of the core algorithms is reported in Section 12.

## **11 — Standard library and source-code investigation**

### **11.1 Runtime features relevant to proof engineering**

| Purpose                  | C# / .NET                  | Python                   |
| ------------------------ | -------------------------- | ------------------------ |
| Exact integer arithmetic | `BigInteger`               | `int`                    |
| Immutable result records | `readonly record struct`   | Frozen dataclasses       |
| Ordered sorting          | `Array.Sort`               | `list.sort()`            |
| Set membership           | `HashSet<T>`               | `set`                    |
| Runtime checks           | Exceptions, `Debug.Assert` | Exceptions, `assert`     |
| Exhaustive combinations  | Custom enumeration         | `itertools.combinations` |
| Cartesian products       | Nested loops               | `itertools.product`      |
| Timing                   | `Stopwatch`                | `perf_counter_ns()`      |
| Unit testing             | xUnit, NUnit               | unittest, pytest         |
| Property-based testing   | FsCheck                    | Hypothesis               |

### **11.2 Sorting comparator contracts**

A sorting algorithm relies on properties of its comparison relation.

For a strict ordering, important properties include:

**Irreflexivity:**

\\[ \neg(a\<a) \\]

**Asymmetry:**

\\[ a\<b\Rightarrow\neg(b\<a) \\]

**Transitivity:**

\\[ a\<b\land b\<c\Rightarrow a\<c \\]

For strict weak ordering, the induced equivalence relation must also be transitive.

Consider a deliberately invalid comparator:

```csharp
int Compare(int a, int b)
{
    if (a == b)
        return 0;

    if ((a + 1) % 3 == b)
        return -1;

    return 1;
}
```

Over the domain:

\\[ D=\\{0,1,2\\} \\]

it establishes:

\\[ 0<1,\quad1<2,\quad2<0 \\]

This is cyclic and nontransitive.

No linear ordering can satisfy all three comparisons.

A sorting implementation cannot guarantee a mathematically meaningful sorted result when its comparator violates the required contract.

### **11.3 Equality and hashing contracts**

Hash-based collections rely on an important implication:

\\[ a=b\Rightarrow hash(a)=hash(b) \\]

The converse is not required:

\\[ hash(a)=hash(b) \not\Rightarrow a=b \\]

Distinct objects may share a hash value.

The pigeonhole principle proves that collisions must exist whenever the key domain is larger than the hash-output domain.

Hash-based collections must therefore distinguish hash equality from actual key equality.

### **11.4 Structural induction and recursive runtime objects**

Consider an immutable linked-list representation:

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class Node:
    value: int
    next: "Node | None" = None
```

A recursive length function:

```python
def length(node):
    if node is None:
        return 0

    return 1 + length(node.next)
```

can be proved correct by structural induction, assuming the structure is finite and acyclic.

If a malformed representation permits cycles, the proof's assumptions no longer hold.

The algorithm would need cycle detection, a stronger representation invariant or a different traversal contract.

### **11.5 Pinned runtime source investigation targets**

| Runtime        | Source file                                                                                                                                                                       | Investigation focus                           |
| -------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------- |
| .NET 8         | [ArraySortHelper.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs?utm_source=chatgpt.com) | Comparison-based sorting                      |
| .NET 8         | [HashSet.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/HashSet.cs?utm_source=chatgpt.com)                 | Equality and hash contracts                   |
| .NET 8         | [BigInteger.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Runtime.Numerics/src/System/Numerics/BigInteger.cs?utm_source=chatgpt.com)                     | Exact arithmetic                              |
| CPython 3.13.5 | [listobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/listobject.c?utm_source=chatgpt.com)                                                                        | Sorting and comparison behavior               |
| CPython 3.13.5 | [setobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/setobject.c?utm_source=chatgpt.com)                                                                          | Hash-table membership                         |
| CPython 3.13.5 | [itertoolsmodule.c](https://github.com/python/cpython/blob/v3.13.5/Modules/itertoolsmodule.c?utm_source=chatgpt.com)                                                              | Combination and Cartesian-product enumeration |
| CPython 3.13.5 | [longobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/longobject.c?utm_source=chatgpt.com)                                                                        | Arbitrary-precision integer operations        |

These are pinned source-code investigation references. Their contents were not freshly retrieved or audited during this lesson.

### **11.6 Formal verification with Dafny**

Runtime assertions check properties during individual executions.

A verification-oriented language such as Dafny can express proof obligations directly.

```plaintext
method Sum(n: nat) returns (s: nat)
    ensures 2 * s == n * (n + 1)
    decreases n
{
    if n == 0 {
        s := 0;
    } else {
        var child := Sum(n - 1);

        s := child + n;

        assert 2 * child == (n - 1) * n;

        assert 2 * s == n * (n + 1);
    }
}
```

The important annotations are:

| Annotation  | Purpose                       |
| ----------- | ----------------------------- |
| `requires`  | Preconditions                 |
| `ensures`   | Postconditions                |
| `invariant` | Loop invariants               |
| `decreases` | Termination measure           |
| `assert`    | Intermediate proof obligation |

The example illustrates the correspondence between mathematical induction and verification-oriented code. It has not been run through the Dafny verifier here.

## **12 — Performance benchmarking and optimization**

### **12.1 Actual execution environment**

I executed compact Python implementations of the scheduling algorithms, exhaustive scheduling oracle, matrix transitivity checker and independent set-based relation oracle.

| Parameter              | Configuration                             |
| ---------------------- | ----------------------------------------- |
| Python runtime         | CPython 3.13.5                            |
| Architecture           | x86-64                                    |
| Scheduling universe    | All distinct intervals with endpoints 0–4 |
| Relation domain sizes  | 0–4                                       |
| Benchmark sizes        | 8, 12, 16 jobs                            |
| Preliminary executions | One per configuration                     |
| Timing repetitions     | Five                                      |
| Timing API             | `perf_counter_ns()`                       |
| Reported statistic     | Median                                    |
| CPU affinity           | Not controlled                            |
| .NET SDK               | Unavailable                               |

### **12.2 Actual exhaustive relation validation**

Finite relations checked

# **66,067**

Oracle mismatches

# **0**

Every possible binary relation over domains of sizes zero through four was checked.

| Domain size | Matrix entries | Relations checked | Mismatches |
| ----------- | -------------- | ----------------- | ---------- |
| 0           | 0              | 1                 | 0          |
| 1           | 1              | 2                 | 0          |
| 2           | 4              | 16                | 0          |
| 3           | 9              | 512               | 0          |
| 4           | 16             | 65,536            | 0          |
| **Total**   |                | **66,067**        | **0**      |

For every relation, the matrix checker returned exactly the same lexicographically smallest transitivity witness as the independent set-based oracle, or both returned no witness.

This is exhaustive evidence for the enumerated domains, not a universal proof for arbitrarily large matrices.

### **12.3 Actual exhaustive scheduling validation**

Scheduling input sets checked

# **1,024**

Earliest-finish optimality failures

# **0**

The executed experiment also found the first minimum-cardinality counterexample to earliest-start scheduling:

```plaintext
((0, 3), (1, 2), (2, 3))
```

This agrees with our mathematical counterexample in Section 6.

### **12.4 Actual benchmark measurements**

Earliest finish

Exhaustive oracle

0 ms15 ms30 ms45 ms60 ms81216

| Jobs | Greedy median | Exhaustive median | Observed ratio |
| ---- | ------------- | ----------------- | -------------- |
| 8    | 0.001502 ms   | 0.187693 ms       | 125×           |
| 12   | 0.001753 ms   | 4.200254 ms       | 2,396×         |
| 16   | 0.002153 ms   | 43.769783 ms      | 20,329×        |

Actual local measurements of compact Python implementations. They exclude the expanded public validation and result-record construction used in Section 10.

At 16 jobs, the exhaustive oracle examines:

\\[ 2^{16}=65,536 \\]

candidate subsets.

The greedy selection phase examines only 16 jobs after sorting.

The enormous difference follows from the algorithms' fundamentally different search-space growth.

These microbenchmarks should not be treated as production latency estimates. Five repetitions and microsecond-scale execution times are particularly sensitive to runtime and system noise.

### **12.5 Reproduce the executed core experiment**

The following compact harness reproduces the main validation and benchmark experiment.

```python

import itertools
import time
import statistics


def greedy(jobs, early=False):

    selected = []

    end = -1

    ordered = sorted(
        jobs,
        key=lambda j:
            (j[0], j[1])
            if early
            else (j[1], j[0])
    )

    for start, finish in ordered:

        if start >= end:

            selected.append((start, finish))

            end = finish

    return len(selected)


def oracle(jobs):

    ordered = sorted(jobs)

    best = 0

    for mask in range(1 << len(ordered)):

        end = -1

        count = 0

        for i, (start, finish) in enumerate(ordered):

            if mask >> i & 1:

                if start < end:
                    break

                end = finish

                count += 1

        else:

            best = max(best, count)

    return best


universe = list(
    itertools.combinations(range(5), 2)
)

count = 0

smallest_failure = None

for n in range(len(universe) + 1):

    for jobs in itertools.combinations(universe, n):

        expected = oracle(jobs)

        assert greedy(jobs) == expected

        count += 1

        if (
            smallest_failure is None
            and greedy(jobs, True) != expected
        ):
            smallest_failure = jobs

print(count, smallest_failure)


def witness(matrix, n):

    for i in range(n):

        for j in range(n):

            for k in range(n):

                if (
                    matrix[i*n+j]
                    and matrix[j*n+k]
                    and not matrix[i*n+k]
                ):
                    return i, j, k

    return None


for n in range(5):

    count = 0

    for matrix in itertools.product(
        (False, True),
        repeat=n*n
    ):

        edges = {
            (i, j)
            for i in range(n)
            for j in range(n)
            if matrix[i*n+j]
        }

        violations = sorted(
            (i, j, k)
            for i, j in edges
            for j2, k in edges
            if j == j2 and (i, k) not in edges
        )

        expected = (
            violations[0]
            if violations
            else None
        )

        assert witness(matrix, n) == expected

        count += 1

    print("relations", n, count)


for n in (8, 12, 16):

    jobs = [(i, i + 2) for i in range(n)]

    for function in (greedy, oracle):

        function(jobs)

        samples = []

        for _ in range(5):

            start = time.perf_counter_ns()

            function(jobs)

            elapsed = (
                time.perf_counter_ns() - start
            )

            samples.append(elapsed / 1e6)

        print(
            n,
            function.__name__,
            statistics.median(samples)
        )

```

The compact harness assumes nonnegative interval endpoints, which is why it can initialize the last finishing time to `-1`. The expanded public implementations support negative endpoints using an explicit absent value.

### **12.6 Optimizing transitivity verification with bitsets**

A Boolean matrix can also be represented as a collection of bitsets.

Let \\(B_i\\) be the set of vertices reachable directly from vertex \\(i\\).

Transitivity requires:

\\[ j\in B_i\Rightarrow B_j\subseteq B_i \\]

Using bitwise operations:

\\[ B_j\land\neg B_i=0 \\]

must hold whenever \\(j\in B_i\\).

```python
def bitset_transitivity(rows):

    n = len(rows)

    if any(len(row) != n for row in rows):
        raise ValueError("Square matrix required")

    bits = [
        sum(1 << j for j, value in enumerate(row)
            if value)
        for row in rows
    ]

    for i in range(n):

        for j in range(n):

            if not (bits[i] & (1 << j)):
                continue

            missing = bits[j] & ~bits[i]

            if missing:

                lowest = missing & -missing

                k = lowest.bit_length() - 1

                return i, j, k

    return None
```

For a machine-word bitset representation with word size \\(w\\), each row-subset check can require approximately:

\\[ \left\lceil\frac nw\right\rceil \\]

word operations.

The worst-case relation checking cost becomes:

\\[ O\left(n^2\left\lceil\frac nw\right\rceil\right) \\]

This can significantly reduce work relative to scalar triple enumeration.

Python's arbitrary-precision integers are not fixed-width machine words, so their bitwise-operation costs depend on operand length.

The bitset implementation is an additional optimization example and was not executed during the lesson.

### **12.7 Proof-guided optimization**

A safe optimization must preserve the original contract.

Original specificationCorrect reference algorithmProposed optimizationDerive equivalence proofDifferential validationPerformance measurementCorrect and beneficial?Adopt optimizationReject or reviseYesNo

The ordering matters.

Performance improvement cannot compensate for violating the algorithm's correctness contract.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Selecting the appropriate proof technique**

| Problem characteristic                               | Preferred technique     |
| ---------------------------------------------------- | ----------------------- |
| Arithmetic transformation                            | Direct proof            |
| Implication easier to prove in reverse-negative form | Contrapositive          |
| Claimed impossibility                                | Contradiction           |
| Sequential loop property                             | Weak induction          |
| Multiple smaller recursive subproblems               | Strong induction        |
| Recursive data structure                             | Structural induction    |
| Complex state transitions                            | Well-founded induction  |
| Nested counters and resets                           | Lexicographic ranking   |
| Smallest hypothetical failure                        | Minimal counterexample  |
| Limited output domain                                | Pigeonhole principle    |
| Locally optimal selection                            | Exchange argument       |
| Greedy prefix comparison                             | Stays-ahead proof       |
| Small finite state space                             | Exhaustive verification |

### **13.2 Common greedy algorithm proof patterns**

Greedy algorithms are not universally correct. Different problem structures require different optimality arguments.

| Algorithm                                         | Typical proof technique                    |
| ------------------------------------------------- | ------------------------------------------ |
| Interval scheduling                               | Exchange argument                          |
| Fractional knapsack                               | Exchange argument                          |
| Minimum spanning tree                             | Cut property and exchange                  |
| Dijkstra's algorithm                              | Greedy invariant and contradiction         |
| Huffman coding                                    | Exchange and induction                     |
| Earliest-deadline scheduling for maximum lateness | Adjacent exchange                          |
| Greedy coin change                                | Denomination-specific proof, if one exists |

We will study these algorithms individually in later phases.

### **13.3 Optimal substructure is not sufficient for greedy selection**

A problem may have optimal substructure without admitting a particular greedy rule.

Consider coin denominations:

\\[ \\{1,3,4\\} \\]

Target:

\\[ 6 \\]

The largest-coin-first rule selects:

\\[ 4+1+1 \\]

Three coins.

But the optimal solution is:

\\[ 3+3 \\]

Two coins.

The problem has optimal substructure, but the largest-coin-first rule does not have the required greedy-choice property for these denominations.

Dynamic programming is an appropriate alternative.

### **13.4 Strengthening an induction hypothesis**

Sometimes the desired theorem is true, but its induction hypothesis is insufficient to prove the next case.

Suppose a recursive function returns a sorted sequence.

Proving only:

\\[ Sorted(result) \\]

is insufficient to establish a correct sorting algorithm.

The function could return an empty sequence for every input.

A stronger property is:

\\[ Sorted(result) \land Multiset(result)=Multiset(input) \\]

This establishes both ordering and preservation of input elements.

For stable sorting, we need another property preserving the relative order of equal-key elements.

Strengthening the specification often makes the inductive proof both more useful and easier to complete.

### **13.5 Common proof failures**

| Mistake                                                  | Why it fails                                         |
| -------------------------------------------------------- | ---------------------------------------------------- |
| Checking several examples and claiming a theorem         | Finite samples do not establish a universal property |
| Assuming the conclusion                                  | Circular reasoning                                   |
| Proving the converse instead of the original implication | The statements are not generally equivalent          |
| Omitting the base case                                   | Induction has no starting point                      |
| Applying induction to a larger recursive argument        | The induction hypothesis does not cover it           |
| Ignoring arithmetic overflow                             | Implementation may violate mathematical assumptions  |
| Ignoring malformed cyclic structures                     | Structural induction may not apply                   |
| Proving feasibility but claiming optimality              | These are distinct properties                        |
| Assuming every greedy choice is safe                     | Requires an exchange or equivalent proof             |
| Confusing deletion-minimal with globally minimum         | Different guarantees                                 |
| Proving an invariant without termination                 | Establishes only partial correctness                 |

## **14 — Guided LeetCode solutions**

No LeetCode assignments are included.

Lesson 014 remains fundamentals-only under our updated roadmap.

The proof techniques developed here will later support binary search, sorting, recursion, backtracking, greedy algorithms, dynamic programming, tree algorithms, shortest paths, minimum spanning trees and advanced optimization.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Banking ledger conservation by induction**

#### **15.1 Business scenario**

A bank maintains a ledger containing \\(n\\) accounts.

Let the account balances be:

\\[ B=(b_1,b_2,\ldots,b_n) \\]

Define the total balance:

\\[ L(B)=\sum\_{i=1}^{n}b_i \\]

An internal transfer of amount \\(x\\) from account \\(i\\) to account \\(j\\), with \\(i\ne j\\), changes exactly two balances:

\\[ b_i'=b_i-x \\]

\\[ b_j'=b_j+x \\]

All other balances remain unchanged.

#### **15.2 Single-transfer conservation proof**

\\[ L(B')= \sum\_{k\notin\\{i,j\\}}b_k +(b_i-x)+(b_j+x) \\]

Therefore:

\\[ L(B')=L(B) \\]

#### **15.3 Multiple-transfer induction proof**

Let \\(B_t\\) denote the ledger after \\(t\\) valid internal transfers.

We want to establish:

\\[ L(B_t)=L(B_0) \\]

for every \\(t\ge0\\).

**Base case:**

\\[ L(B_0)=L(B_0) \\]

**Induction hypothesis:**

\\[ L(B_k)=L(B_0) \\]

**Inductive step:**

The single-transfer conservation theorem gives:

\\[ L(B\_{k+1})=L(B_k) \\]

Using the induction hypothesis:

\\[ L(B\_{k+1})=L(B_0) \\]

Thus:

\\[ \boxed{ \forall t\ge0,\quad L(B_t)=L(B_0) } \\]

This proof applies to a closed ledger under exact arithmetic and valid atomic internal transfers. External deposits, withdrawals, fees and currency conversions require additional accounting terms.

#### **15.4 Worked banking fixture**

| Account   | Initial balance | After transfer 1 | After transfer 2 |
| --------- | --------------- | ---------------- | ---------------- |
| A         | 10,000          | 7,000            | 7,000            |
| B         | 5,000           | 8,000            | 6,000            |
| C         | 2,000           | 2,000            | 4,000            |
| **Total** | **17,000**      | **17,000**       | **17,000**       |

All amounts are integer cents.

Transfer 1 moves 3,000 cents from A to B.

Transfer 2 moves 2,000 cents from B to C.

#### **15.5 Standalone Python implementation**

```python
def transfer(
    balances: tuple[int, ...],
    source: int,
    destination: int,
    amount: int
) -> tuple[int, ...]:

    n = len(balances)

    if not (
        0 <= source < n
        and 0 <= destination < n
    ):
        raise IndexError("Invalid account")

    if source == destination:
        raise ValueError("Same account")

    if any(
        type(x) is not int or x < 0
        for x in balances
    ):
        raise ValueError("Invalid balance")

    if type(amount) is not int or amount <= 0:
        raise ValueError("Invalid amount")

    if balances[source] < amount:
        raise ValueError("Insufficient funds")

    before = sum(balances)

    result = list(balances)

    result[source] -= amount

    result[destination] += amount

    if sum(result) != before:
        raise RuntimeError("Conservation failure")

    return tuple(result)


ledger = (10000, 5000, 2000)

ledger = transfer(ledger, 0, 1, 3000)

ledger = transfer(ledger, 1, 2, 2000)

assert ledger == (7000, 6000, 4000)

assert sum(ledger) == 17000
```

#### **15.6 Standalone C# implementation**

```csharp
using System;
using System.Numerics;

public static class Ledger
{
    public static BigInteger[] Transfer(
        BigInteger[] balances,
        int source,
        int destination,
        BigInteger amount)
    {
        ArgumentNullException.ThrowIfNull(balances);

        if ((uint)source >= (uint)balances.Length ||
            (uint)destination >= (uint)balances.Length)
        {
            throw new ArgumentOutOfRangeException();
        }

        if (source == destination || amount <= 0)
            throw new ArgumentException();

        BigInteger before = 0;

        foreach (BigInteger balance in balances)
        {
            if (balance < 0)
                throw new ArgumentException();

            before += balance;
        }

        if (balances[source] < amount)
            throw new InvalidOperationException(
                "Insufficient funds");

        BigInteger[] result =
            (BigInteger[])balances.Clone();

        result[source] -= amount;

        result[destination] += amount;

        BigInteger after = 0;

        foreach (BigInteger balance in result)
            after += balance;

        if (before != after)
            throw new InvalidOperationException(
                "Conservation failure");

        return result;
    }
}
```

Both implementations intentionally copy the ledger and perform full-balance validation. Their time and auxiliary-space costs are linear in the number of accounts under bounded arithmetic.

A production ledger would require database transactions, concurrency control, idempotency and durable audit records. Those properties are outside this mathematical conservation proof.

### **Laboratory 2 — Hash collision capacity planning**

#### **15.7 Business scenario**

A transaction-processing service distributes transaction identifiers across a fixed number of logical hash buckets.

We want to calculate unavoidable occupancy and collision bounds without assuming random hashing.

### **Hash collision lower-bound calculator**

Number of distinct identifiers

Number of buckets

Guaranteed maximum bucket occupancy

# **16**

Minimum colliding pairs

# **7,135,680**

Minimum excess identifiers

# **934,464**

Expected pairs under uniform independent hashing

# **7,629,386.9**

Deterministic bounds use exact integer arithmetic. The expected pair count assumes independent uniform bucket assignments.

#### **15.8 Engineering interpretation**

These collision bounds do not directly predict hash-table lookup latency.

Actual performance depends on collision resolution, load factor, resizing policy, cache locality, key distribution and adversarial input behavior.

A proof of unavoidable collisions is not a proof that a hash-table implementation will perform poorly.

### **Laboratory 3 — Banking batch scheduling optimization**

#### **15.9 Business requirements**

A reconciliation worker can execute only one job at a time.

The business objective is to maximize the number of completed jobs within their fixed execution intervals.

Pending batch jobsValidate time intervalsSort by finishing timeSelect compatible jobsFeasible optimal schedule

The earliest-finish algorithm is mathematically appropriate under these assumptions:

| Requirement       | Assumption          |
| ----------------- | ------------------- |
| Resource capacity | One worker          |
| Job intervals     | Fixed               |
| Execution         | Nonpreemptive       |
| Job duration      | Strictly positive   |
| Objective         | Maximum job count   |
| Dependencies      | None                |
| Business weights  | Equal               |
| Compatibility     | Half-open intervals |

#### **15.10 When the theorem stops applying**

Suppose the bank adds regulatory priority, financial exposure, job dependencies or different processing resources.

The original proof no longer automatically establishes optimality.

| Changed requirement           | Potential alternative                              |
| ----------------------------- | -------------------------------------------------- |
| Different job values          | Weighted interval scheduling                       |
| Multiple identical workers    | Interval partitioning or multi-resource scheduling |
| Job dependencies              | DAG scheduling                                     |
| Flexible deadlines            | Deadline-based scheduling algorithms               |
| Multiple resource constraints | Constraint programming or integer optimization     |
| Online job arrivals           | Online scheduling and competitive analysis         |

A senior engineer must identify when a changed business requirement invalidates an existing mathematical guarantee.

### **Laboratory 4 — Counterexample minimization engineering**

#### **15.11 Failure reduction workflow**

Suppose an optimized scheduler fails on a dataset containing thousands of jobs.

The original failure may be difficult to diagnose.

A minimizer repeatedly removes jobs while preserving:

\\[ |Greedy\_{\text{incorrect}}(J)|<|OPT(J)| \\]

The exhaustive oracle is practical only for small datasets, so real systems may use a trusted polynomial-time reference algorithm as the failure predicate.

### **Reducing a scheduling counterexample**

Remaining jobs

# **6**

Earliest start

# **4**

Optimal count

# **5**

ResetRemove irrelevant job

The failure remains present after every accepted deletion. The final three-job instance is sufficient to explain the defect.

#### **15.12 Failure evidence**

A useful engineering failure report would contain:

```json
{
  "algorithm": "earliest-start scheduling",
  "contract": "maximize compatible job count",
  "interval_semantics": "half-open",
  "input": [
    {"id": "A", "start": 0, "end": 3},
    {"id": "B", "start": 1, "end": 2},
    {"id": "C", "start": 2, "end": 3}
  ],
  "expected_count": 2,
  "observed_count": 1,
  "failure_type": "suboptimal solution",
  "minimum_cardinality": 3
}
```

The failure report records a concrete reproducible defect rather than an ambiguous assertion that the algorithm is incorrect.

### **Laboratory 5 — Lexicographic termination of batch processing**

#### **15.13 Business scenario**

A banking service processes a finite number of batches, each containing a finite number of pending records.

When a batch finishes, the service advances to the next batch and resets its remaining-record counter.

Define the state:

\\[ s=(b,r) \\]

where:

- \\(b\\) is the number of remaining batches, including the active batch.
- \\(r\\) is the number of remaining records in the active batch.

The transitions are:

\\[ (b,r)\rightarrow(b,r-1) \\]

when \\(r>0\\), and:

\\[ (b,0)\rightarrow(b-1,r\_{\text{next}}) \\]

when another batch remains.

The lexicographic ranking:

\\[ V(s)=(b,r) \\]

strictly decreases under both transitions.

Therefore, the algorithm terminates if the initial workload is finite and each record-processing operation terminates.

#### **15.14 Standalone Python implementation**

```python
def process_batches(batch_sizes):

    sizes = tuple(batch_sizes)

    if any(
        type(n) is not int or n < 0
        for n in sizes
    ):
        raise ValueError("Invalid batch size")

    b = len(sizes)

    r = sizes[0] if b else 0

    processed = 0

    transitions = 0

    while b > 0:

        previous = (b, r)

        if r > 0:

            r -= 1

            processed += 1

        else:

            b -= 1

            r = sizes[len(sizes) - b] if b else 0

        if not (b, r) < previous:
            raise RuntimeError("Ranking did not decrease")

        transitions += 1

    return processed, transitions


assert process_batches([3, 0, 2]) == (5, 8)
```

For batch sizes \\(r_1,\ldots,r_b\\), the exact transition count is:

\\[ \boxed{ T=b+\sum\_{i=1}^{b}r_i } \\]

The ranking function proves termination, while the transition analysis provides the exact operation count.

#### **15.15 Distributed-system limitation**

If new batches can arrive indefinitely, the number of remaining batches may increase.

The original ranking proof would no longer establish termination of the entire service.

An always-running service instead requires properties such as per-request termination, bounded waiting, fairness and progress under specified workload assumptions.

### **Laboratory 6 — Detecting invalid financial optimization**

#### **15.16 Business scenario**

A developer attempts to optimize transaction aggregation by changing:

\\[ \sum\_{i=1}^{n}round(x_i) \\]

into:

\\[ round\left(\sum\_{i=1}^{n}x_i\right) \\]

The transformation is not generally valid.

Assume decimal amounts rounded to two decimal places using round-half-up.

Consider:

\\[ x_1=0.004,\qquad x_2=0.004 \\]

Rounding each amount first:

\\[ round(0.004)+round(0.004)=0.00 \\]

Aggregating first:

\\[ round(0.008)=0.01 \\]

Therefore:

\\[ \boxed{ \sum round(x_i) \ne round\left(\sum x_i\right) } \\]

#### **15.17 Python demonstration**

```python
from decimal import Decimal, ROUND_HALF_UP


def money_round(value):

    return value.quantize(
        Decimal("0.01"),
        rounding=ROUND_HALF_UP
    )


amounts = [
    Decimal("0.004"),
    Decimal("0.004")
]

original = sum(
    money_round(x) for x in amounts
)

optimized = money_round(sum(amounts))

assert original == Decimal("0.00")

assert optimized == Decimal("0.01")

assert original != optimized
```

#### **15.18 C# demonstration**

```csharp
using System;

decimal[] amounts = { 0.004m, 0.004m };

decimal original = 0m;

decimal total = 0m;

foreach (decimal amount in amounts)
{
    original += Math.Round(
        amount,
        2,
        MidpointRounding.AwayFromZero);

    total += amount;
}

decimal optimized = Math.Round(
    total,
    2,
    MidpointRounding.AwayFromZero);

Console.WriteLine(original);   // 0.00
Console.WriteLine(optimized);  // 0.01
```

This illustrates why optimization requires semantic equivalence, not merely algebraic similarity.

The business specification must determine the correct rounding stage.

## **16 — Technical summary, official references and next lesson**

### **16.1 Mathematical proof reference**

| Technique              | Core mathematical structure                                  |
| ---------------------- | ------------------------------------------------------------ |
| Direct proof           | \\(P\Rightarrow Q\\)                                         |
| Contrapositive         | \\(\neg Q\Rightarrow\neg P\\)                                |
| Contradiction          | \\(\neg P\Rightarrow\bot\\)                                  |
| Weak induction         | \\(P(n_0)\\), \\(P(k)\Rightarrow P(k+1)\\)                   |
| Strong induction       | \\((\forall j\<k,\ P(j))\Rightarrow P(k)\\)                  |
| Structural induction   | Child properties imply parent property                       |
| Well-founded induction | Properties of smaller states imply current property          |
| Minimal counterexample | Assume the smallest failure and derive contradiction         |
| Ranking function       | \\(V(s')\prec V(s)\\)                                        |
| Exchange argument      | Replace a choice while preserving feasibility and optimality |
| Stays-ahead proof      | Greedy prefixes dominate competing prefixes                  |

### **16.2 Important formulas**

| Concept                                    | Formula                              |
| ------------------------------------------ | ------------------------------------ |
| Arithmetic sum                             | \\(n(n+1)/2\\)                       |
| Recursive summation calls                  | \\(n+1\\)                            |
| Recursive summation additions              | \\(n\\)                              |
| Tree edge count                            | \\(n-1\\), for a nonempty tree       |
| Guaranteed maximum bucket occupancy        | \\(\lceil n/m\rceil\\)               |
| Minimum colliding pairs                    | \\(r\binom{q+1}{2}+(m-r)\binom q2\\) |
| Expected uniform hash collisions           | \\(\binom n2/m\\)                    |
| Comparison sorting lower bound             | \\(\lceil\log_2(n!)\rceil\\)         |
| Number of binary relations                 | \\(2^{n^2}\\)                        |
| Number of candidate subsets                | \\(2^n\\)                            |
| Number of intervals from \\(k\\) endpoints | \\(\binom k2\\)                      |
| Nested batch transitions                   | \\(b+\sum r_i\\)                     |

### **16.3 Complexity reference**

| Algorithm                       | Time complexity                    | Auxiliary storage                              |
| ------------------------------- | ---------------------------------- | ---------------------------------------------- |
| Recursive summation             | \\(\Theta(n)\\) arithmetic steps   | \\(\Theta(n)\\) frames                         |
| Closed-form summation           | \\(O(1)\\) arithmetic steps        | Constant numeric objects                       |
| Reflexivity checker             | \\(O(n)\\)                         | \\(O(1)\\)                                     |
| Symmetry checker                | \\(O(n^2)\\)                       | \\(O(1)\\)                                     |
| Transitivity checker            | \\(O(n^3)\\)                       | \\(O(1)\\)                                     |
| Exhaustive relation enumeration | \\(O(n^3 2^{n^2})\\)               | \\(O(n^2)\\) for a scalar matrix-based checker |
| Earliest-finish scheduling      | \\(O(n\log n)\\)                   | \\(O(n)\\) in our implementations              |
| Exhaustive scheduling           | \\(O(n2^n+n\log n)\\)              | \\(O(n)\\)                                     |
| Deletion minimization           | \\(O(n^2)\\) predicate evaluations | \\(O(n)\\) live sequence storage               |

These bounds assume bounded-cost primitive operations unless otherwise specified. Arbitrary-precision arithmetic requires separate bit-complexity analysis. The expanded Python relation checker also performs quadratic input validation before checking the requested property.

### **16.4 Actual execution evidence and limitations**

| Item                               | Status                                            |
| ---------------------------------- | ------------------------------------------------- |
| Updated canonical roadmap          | Confirmed                                         |
| Updated 16-section standard        | Confirmed                                         |
| Exhaustive transitivity validation | 66,067 relations passed                           |
| Exhaustive scheduling validation   | 1,024 input sets passed                           |
| Earliest-start counterexample      | Actually discovered                               |
| Minimum counterexample cardinality | Three intervals                                   |
| Python performance measurements    | 30 actual timing samples                          |
| Expanded Python listing            | Not executed in full                              |
| Recursive summation validation     | Provided, not executed                            |
| Other relation property checks     | Provided, not exhaustively executed               |
| Counterexample minimizer           | Provided, not separately executed                 |
| C# implementations                 | Not compiled or executed                          |
| Dafny example                      | Not formally verified                             |
| Bitset optimization                | Provided, not executed                            |
| Runtime source-code audit          | Pinned references provided, not freshly inspected |
| Additional banking laboratories    | Synthetic analytical examples, not executed       |

I selected the scheduling universe, deterministic tie-breaking policies, recursion guardrails, exact-arithmetic representations, benchmark sizes and banking fixtures as lesson-local engineering decisions.

The actual benchmarks measure compact Python implementations rather than the complete public APIs. The mathematical proofs are presented as human-readable proofs, not machine-verified certificates.

### **16.5 Official and academic references**

| Reference                                                                                                                                                  | Study area                                   |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------- |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)   | Induction, contradiction, logic and counting |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                 | Algorithm correctness                        |
| [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com) | Greedy algorithms and optimality             |
| [Dafny Reference Manual](https://dafny.org/dafny/DafnyRef/DafnyRef?utm_source=chatgpt.com)                                                                 | Formal specifications and verification       |
| [Microsoft — BigInteger](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.biginteger?utm_source=chatgpt.com)                                   | Exact arithmetic                             |
| [Microsoft — IComparer](https://learn.microsoft.com/en-us/dotnet/api/system.collections.generic.icomparer-1?utm_source=chatgpt.com)                        | Comparison contracts                         |
| [Python — itertools](https://docs.python.org/3/library/itertools.html?utm_source=chatgpt.com)                                                              | Exhaustive enumeration                       |
| [Python — assert statement](https://docs.python.org/3/reference/simple_stmts.html?utm_source=chatgpt.com#the-assert-statement)                             | Runtime assertions                           |
| [Python — decimal](https://docs.python.org/3/library/decimal.html?utm_source=chatgpt.com)                                                                  | Exact decimal arithmetic                     |
| [Hypothesis documentation](https://hypothesis.readthedocs.io/?utm_source=chatgpt.com)                                                                      | Property-based testing and shrinking         |
| [FsCheck documentation](https://fscheck.github.io/FsCheck/?utm_source=chatgpt.com)                                                                         | .NET property-based testing                  |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                     | Controlled .NET benchmarks                   |

### **16.6 Recommended textbooks**

| Book                                        | Relevant study areas                         |
| ------------------------------------------- | -------------------------------------------- |
| *Introduction to Algorithms*                | Induction, greedy algorithms and correctness |
| *Algorithm Design*                          | Exchange arguments and stays-ahead proofs    |
| *How to Prove It*                           | Mathematical proof methodology               |
| *Discrete Mathematics and Its Applications* | Logic, induction and combinatorics           |
| *Concrete Mathematics*                      | Mathematical reasoning and summations        |
| *The Art of Computer Programming*           | Rigorous algorithm analysis                  |

### **16.7 Central engineering principles**

**1. A proof is only as valid as its assumptions.** Mathematical correctness does not automatically cover overflow, concurrency, malformed inputs or runtime resource limits.

**2. Induction is the mathematical foundation of recursive correctness.** Prove the base case, establish smaller valid subproblems and prove that their solutions combine correctly.

**3. Termination requires well-founded progress.** A decreasing variable is insufficient unless its domain prevents infinite descent.

**4. Greedy algorithms require an optimality argument.** A locally attractive choice is not automatically globally optimal.

**5. Counterexamples are valuable engineering evidence.** One valid counterexample is sufficient to disprove a universal correctness claim.

**6. Finite verification and mathematical proof are complementary.** Exhaustive testing can detect implementation defects, while proofs establish general properties under stated assumptions.

**7. Optimization must preserve semantics.** Faster execution of an incorrect algorithm is not a successful optimization.

# **Next lesson**

## **Lesson 015 — Amortized & Expected Analysis**

The canonical title and scope have been confirmed from our updated DSA Engineering Master Roadmap.&#x20;

dsa-engineering-master-roadmap(1).md



Lesson 015 will introduce the mathematical techniques needed to understand why an individual data-structure operation can be expensive while a long sequence of operations remains efficient.

For example, appending to a dynamic array may occasionally require copying every existing element, yet its amortized insertion complexity remains constant under geometric capacity growth.

### **Upcoming coverage**

| Area                    | Technical topics                                                 |
| ----------------------- | ---------------------------------------------------------------- |
| Amortized analysis      | Aggregate, accounting and potential methods                      |
| Dynamic arrays          | Capacity doubling and geometric series                           |
| Stack operations        | Multipop and aggregate costs                                     |
| Queues                  | Two-stack queue transfer costs                                   |
| Binary counters         | Bit-flip amortization                                            |
| Probability foundations | Sample spaces, events and conditional probability                |
| Bayes' theorem          | Total probability and posterior probabilities                    |
| Random variables        | Bernoulli, binomial and geometric distributions                  |
| Expected analysis       | Linearity of expectation and indicator variables                 |
| Statistical foundations | Variance, covariance and independence                            |
| Hashing                 | Expected collision counts                                        |
| Adversarial workloads   | Worst-case versus expected and amortized guarantees              |
| Implementation          | Standalone C# and Python operation-sequence simulators           |
| Banking laboratories    | Resize bursts, queue transfers and transaction workload modeling |

### **Reusable Lesson 015 prompt**

Start Lesson 015 — Amortized & Expected Analysis.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Continue Phase 02 — Discrete Mathematics & Complexity Analysis.

Teach me in full technical detail, including aggregate analysis, accounting method, potential method, amortized versus worst-case versus expected complexity, geometric capacity growth, dynamic array resizing, shrinking policies, resize thrashing, stack multipop, binary counters, two-stack queues, operation-sequence analysis, adversarial inputs, sample spaces, events, conditional probability, total probability, Bayes' theorem, pairwise and mutual independence, Bernoulli, binomial and geometric distributions, expectation, variance, covariance, indicator random variables, linearity of expectation, union bound and expected hash collision analysis.

Include mathematical derivations, formal amortized proofs, potential functions, nonnegative potential conditions, telescoping sums, internal memory diagrams, step-by-step operation traces, standalone C# and Python implementations of dynamic arrays, two-stack queues and operation-sequence simulators, explicit actual and amortized cost counters, exhaustive and deterministic validation, reproducible benchmarks, runtime source-code investigation and enterprise banking laboratories.

Distinguish actual execution evidence, mathematical proofs, probabilistic assumptions and hypothetical performance models.

No cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

&#x20;Copy promptStart Lesson 015&#x20;
