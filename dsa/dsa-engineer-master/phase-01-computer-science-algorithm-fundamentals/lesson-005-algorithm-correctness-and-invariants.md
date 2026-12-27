# **Lesson 005 — Algorithm Correctness & Invariants**

**DSA Engineering Master Roadmap v1.0**

Phase 01 — Computer Science & Algorithm Fundamentals

Current lesson

# **005 / 150**

Phase progress

# **5 / 8**

Curriculum coverage

# **3.33%**

Primary language

**C# / .NET**

Engineering project

**MiniDSA — Correctness Layer**

Learning approach

Fundamentals first

Estimated study time

10–14 hours

## **Lesson overview**

In Lesson 002, we studied computational models and operation counting. In Lesson 003, we introduced pseudocode, control flow, computational states and deterministic execution traces. In Lesson 004, we studied abstract data types, interface contracts, abstraction functions and representation invariants.

Lesson 005 brings these concepts together into a formal engineering discipline: **establishing that an algorithm produces the correct result for every valid input and terminates when required.**

An algorithm that produces the correct answer for one million test cases may still contain a correctness defect. An algorithm that is mathematically correct may still be implemented incorrectly because of integer overflow, invalid memory access, mutable aliases or concurrency.

We must understand both mathematical correctness and implementation correctness.

**Problem specification**

What must the algorithm accomplish?

**Mathematical model**

What states, inputs and outputs are permitted?

**Algorithm design**

How does the computation transform state?

**Correctness proof**

Why does every valid execution satisfy the specification?

**Concrete implementation**

Does the C# implementation preserve the mathematical model?

**Software verification**

What reproducible evidence supports the implementation?

# **Section 01 — Learning objectives and prerequisites**

## **1.1 Learning objectives**

By the end of this lesson, you should understand the engineering principles behind:

| Domain                | Learning objective                                           |
| --------------------- | ------------------------------------------------------------ |
| Formal specification  | Express required behavior using mathematical predicates      |
| Mathematical logic    | Reason about implication, equivalence and quantifiers        |
| Induction             | Prove properties over arbitrary input sizes                  |
| Hoare logic           | Reason formally about imperative programs                    |
| Weakest preconditions | Derive sufficient input conditions from required outputs     |
| Loop invariants       | Establish correctness throughout iterative execution         |
| Loop variants         | Prove termination                                            |
| Recursive correctness | Prove base cases and recursive steps                         |
| Data refinement       | Connect abstract specifications to concrete implementations  |
| Safety and liveness   | Distinguish valid behavior from eventual progress            |
| Counterexamples       | Discover and reproduce incorrect behavior                    |
| C# engineering        | Implement reusable verification infrastructure               |
| Banking systems       | Preserve financial and transaction invariants                |
| Software testing      | Apply deterministic, property-based and differential testing |

## **1.2 Prerequisites**

| Previous lesson | Required knowledge                                                   |
| --------------- | -------------------------------------------------------------------- |
| Lesson 001      | Algorithms, data structures and computational thinking               |
| Lesson 002      | Problem specification, computational models and operation counters   |
| Lesson 003      | Program state, control flow and immutable execution traces           |
| Lesson 004      | ADTs, contracts, abstraction functions and representation invariants |

No advanced data structure knowledge is required.

Binary search will be introduced as a correctness case study rather than as an interview problem. Its full algorithmic treatment belongs to a later phase.

## **1.3 Lesson structure**

We will follow the established 16-section learning standard, emphasizing mathematical foundations, internal execution mechanics, formal proofs, C# implementation, practical experiments and enterprise engineering applications.

No LeetCode exercises or learner knowledge assessments are included. Software tests are used exclusively to verify implementations.

# **Section 02 — Fundamental concepts and terminology**

## **2.1 What is algorithm correctness?**

Let an algorithm be represented by:

\\[ A:D\rightarrow R \\]

Where:

- \\(D\\) is the domain of valid inputs.
- \\(R\\) is the domain of possible results.
- \\(S(x,y)\\) is a specification relating input \\(x\\) to acceptable output \\(y\\).

An algorithm is totally correct when, for every valid input, it terminates and returns a result satisfying the specification.

\\[ \boxed{\forall x\in D,\quad S(x,A(x))} \\]

This notation assumes \\(A(x)\\) terminates and is defined for every \\(x\in D\\).

For stateful algorithms, the specification must additionally describe changes to computational state.

## **2.2 Algorithm versus specification**

Consider finding the maximum element of a nonempty integer array.

The specification is:

\\[ m\in A \\]

\\[ \forall i\in[0,n),\quad A[i]\leq m \\]

These conditions establish that:

1. The result is an actual element of the array.
2. No array element is greater than the result.

The specification does not prescribe an implementation.

Possible implementations include:

| Implementation                         | Time complexity                                                   |
| -------------------------------------- | ----------------------------------------------------------------- |
| Sequential traversal                   | \\(\Theta(n)\\)                                                   |
| Sorting and selecting the last element | Typically \\(\Theta(n\log n)\\) with comparison sorting           |
| Divide-and-conquer maximum             | \\(\Theta(n)\\)                                                   |
| Parallel reduction                     | \\(\Theta(n)\\) total work, potentially \\(\Theta(\log n)\\) span |

All can satisfy the same functional specification while exhibiting different resource behavior.

## **2.3 Partial correctness**

Partial correctness means:

> If the algorithm starts in a valid state and terminates normally, its result satisfies the postcondition.

It does not independently establish termination.

Consider:

```csharp
public static int ReturnZero(int n)
{
    while (n != 0)
    {
        // No state modification.
    }

    return 0;
}
```

Postcondition:

\\[ result=0 \\]

Whenever the function returns normally, its result is zero.

However, for any nonzero input, the loop does not terminate.

The function is partially correct with respect to this postcondition, but not totally correct over all integers.

## **2.4 Total correctness**

Total correctness requires:

\\[ \boxed{ \text{Total correctness} = \text{Partial correctness} + \text{Termination} } \\]

**Partial correctness**

Valid input

Algorithm

Correct result, if it returns

Termination is not guaranteed.

**Total correctness**

Valid input

Algorithm

Guaranteed termination with correct result

Both obligations are established.

## **2.5 Functional and nonfunctional correctness**

| Correctness dimension      | Example requirement                                |
| -------------------------- | -------------------------------------------------- |
| Functional                 | Binary search returns a valid matching index       |
| Memory safety              | No invalid array access                            |
| Arithmetic safety          | No unintended integer overflow                     |
| Representation correctness | Queue head and count remain valid                  |
| Resource correctness       | Memory usage remains within a specified bound      |
| Concurrent correctness     | Operations preserve permitted concurrent histories |
| Financial correctness      | A transfer conserves total funds                   |
| Security correctness       | Unauthorized operations cannot modify state        |

A proof is always relative to a specification and a computational model.

Proving one property does not automatically prove every other property.

## **2.6 Verification versus validation**

Verification asks whether the implementation satisfies its specification.

Validation asks whether the specification itself captures the actual requirements.

For example, a banking transfer algorithm may correctly implement:

\\[ B'=B-x \\]

But if the specification omitted the prohibition against unauthorized overdrafts, the implementation may satisfy an inadequate specification.

This is a specification defect rather than necessarily an algorithm implementation defect.

# **Section 03 — Mathematical logic and formal specifications**

## **3.1 Propositional logic**

A proposition is a statement that evaluates to either true or false.

Examples:

\\[ P:n\geq0 \\]

\\[ Q:i\<n \\]

\\[ R:A[i]=target \\]

Propositions are the building blocks of program specifications.

\| Operator | Meaning | C# equivalent |\
\|---|---|---|\
\| \\(\neg P\\) | Negation | `!p` |\
\| \\(P\land Q\\) | Conjunction | `p && q` |\
\| \\(P\lor Q\\) | Disjunction | `p || q` |\
\| \\(P\Rightarrow Q\\) | Implication | `!p || q` |\
\| \\(P\Leftrightarrow Q\\) | Equivalence | `p == q` for booleans |

## **3.2 Truth tables**

| P     | Q     | P ∧ Q | P ∨ Q | P ⇒ Q | P ⇔ Q |
| ----- | ----- | ----- | ----- | ----- | ----- |
| True  | True  | True  | True  | True  | True  |
| True  | False | False | True  | False | False |
| False | True  | False | True  | True  | False |
| False | False | False | False | True  | True  |

Implication is especially important for conditional guarantees.

\\[ balance\geq amount \Rightarrow balance-amount\geq0 \\]

An implication is false only when its premise is true and its conclusion is false.

### **Interactive propositional logic laboratory**

Proposition P is true

Proposition Q is true

\\(¬P\\)

False

\\(P ∧ Q\\)

False

\\(P ∨ Q\\)

True

\\(P ⇒ Q\\)

False

\\(P ⇔ Q\\)

False

Change either proposition to observe how logical expressions behave.

## **3.3 De Morgan's laws**

Two important logical identities are:

\\[ \neg(P\land Q)\equiv\neg P\lor\neg Q \\]

\\[ \neg(P\lor Q)\equiv\neg P\land\neg Q \\]

Consider the valid array index condition:

\\[ 0\leq i\land i\<n \\]

Its negation is:

\\[ i<0\lor i\geq n \\]

C# implementation:

```csharp
if (index < 0 || index >= items.Length)
{
    throw new ArgumentOutOfRangeException(
        nameof(index));
}
```

The exception guard is derived directly from the negation of the valid-input predicate.

## **3.4 Predicate logic**

A predicate is a proposition parameterized by one or more variables.

For example:

\\[ P(x):x\geq0 \\]

Unlike a fixed proposition, its truth depends on the supplied value.

For a collection:

\\[ P(A,i):A[i]\geq0 \\]

This predicate is meaningful only when \\(i\\) is a valid index.

Domain restrictions are therefore part of rigorous reasoning.

## **3.5 Universal quantification**

The universal quantifier means that a property holds for every member of a domain.

\\[ \forall i\in[0,n),\quad A[i]\geq0 \\]

C# equivalent:

```csharp
bool AllNonNegative(int[] values)
{
    foreach (int value in values)
    {
        if (value < 0)
            return false;
    }

    return true;
}
```

LINQ equivalent:

```csharp
bool valid = values.All(x => x >= 0);
```

The universal predicate over an empty collection is true. This is known as vacuous truth.

## **3.6 Existential quantification**

The existential quantifier means that at least one member satisfies a property.

\\[ \exists i\in[0,n),\quad A[i]=target \\]

C# equivalent:

```csharp
bool exists = values.Any(x => x == target);
```

An existential predicate over an empty collection is false.

## **3.7 Negating quantified expressions**

\\[ \neg\forall x,\ P(x) \equiv \exists x,\ \neg P(x) \\]

\\[ \neg\exists x,\ P(x) \equiv \forall x,\ \neg P(x) \\]

This provides the mathematical foundation for counterexample generation.

To disprove:

\\[ \forall x\in D,\ P(x) \\]

we need only find one valid input:

\\[ x_0\in D \\]

such that:

\\[ \neg P(x_0) \\]

## **3.8 Quantifier ordering**

Quantifier order matters.

\\[ \forall x\in\mathbb Z,\ \exists y\in\mathbb Z: y>x \\]

This is true because for every integer \\(x\\), we can choose \\(y=x+1\\).

However:

\\[ \exists y\in\mathbb Z,\ \forall x\in\mathbb Z: y>x \\]

is false because no single integer exceeds every integer.

Incorrect quantifier ordering can produce specifications that are impossible to implement.

## **3.9 Mathematical specification of sortedness**

An array is nondecreasing when:

\\[ \forall i\in[0,n-1),\quad A[i]\leq A[i+1] \\]

Equivalently:

\\[ \forall i,j: 0\leq i\<j\<n \Rightarrow A[i]\leq A[j] \\]

The first formulation checks adjacent pairs.

The second formulation checks every ordered pair.

For ordinary integer ordering, transitivity establishes their equivalence.

| Validation strategy | Comparisons for valid array |
| ------------------- | --------------------------- |
| Adjacent pairs      | \\(n-1\\), for \\(n\geq1\\) |
| All pairs           | \\(n(n-1)/2\\)              |

This illustrates how mathematical equivalence can lead to a more efficient verification algorithm.

## **3.10 Preconditions, postconditions and frame conditions**

A complete operation contract can contain:

| Contract component         | Purpose                           |
| -------------------------- | --------------------------------- |
| Preconditions              | Required initial state            |
| Postconditions             | Guaranteed final state            |
| Frame conditions           | State that must remain unchanged  |
| Exceptional postconditions | Guarantees on failure             |
| Representation invariants  | Validity of concrete object state |
| Termination guarantees     | Whether completion is required    |
| Complexity guarantees      | Resource bounds                   |

Consider a function that sums an array.

Precondition:

\\[ A\neq null \\]

Postcondition:

\\[ result=\sum\_{i=0}^{n-1}A\_{\text{old}}[i] \\]

Frame condition:

\\[ A\_{\text{new}}=A\_{\text{old}} \\]

The `old` notation refers to the state at function entry.

This prevents an implementation from modifying the input array while computing the sum.

# **Section 04 — Mathematical induction and proof techniques**

## **4.1 Direct proof**

A direct proof starts from known premises and derives the desired conclusion.

Suppose:

\\[ a\geq b\geq0 \\]

Subtracting \\(b\\) from both sides of \\(a\geq b\\):

\\[ a-b\geq0 \\]

This proves that an authorized debit cannot create a negative balance when the amount is nonnegative and does not exceed the available balance.

The proof assumes exact arithmetic. Machine integer arithmetic requires separate overflow reasoning.

## **4.2 Proof by contradiction**

To prove a statement \\(P\\), assume \\(\neg P\\) and derive a contradiction.

For example, suppose a nonempty finite integer array has two different maximum values \\(a\\) and \\(b\\).

By the definition of maximum:

\\[ a\geq b \\]

\\[ b\geq a \\]

By antisymmetry:

\\[ a=b \\]

This contradicts the assumption that they are different.

The maximum value is therefore unique, although its array index need not be unique.

## **4.3 Mathematical induction**

Mathematical induction establishes a property for all natural numbers.

To prove:

\\[ \forall n\geq0,\ P(n) \\]

we establish:

**Base case**

\\[ P(0) \\]

**Inductive step**

\\[ P(k)\Rightarrow P(k+1) \\]

Together, these imply that the property holds for every nonnegative integer.

## **4.4 Worked proof — sum of the first n integers**

We want to prove:

\\[ \sum\_{i=1}^{n}i=\frac{n(n+1)}2 \\]

### **Base case: n = 0**

\\[ \sum\_{i=1}^{0}i=0 \\]

\\[ \frac{0(0+1)}2=0 \\]

Therefore, the base case holds.

### **Inductive hypothesis**

Assume:

\\[ \sum\_{i=1}^{k}i=\frac{k(k+1)}2 \\]

### **Inductive step**

\\[ \sum\_{i=1}^{k+1}i = \sum\_{i=1}^{k}i+(k+1) \\]

Substitute the inductive hypothesis:

\\[ =\frac{k(k+1)}2+(k+1) \\]

Factor:

\\[ =\frac{(k+1)(k+2)}2 \\]

This is precisely the required formula for \\(k+1\\).

Therefore:

\\[ \boxed{\forall n\geq0,\quad \sum\_{i=1}^{n}i=\frac{n(n+1)}2} \\]

## **4.5 Strong induction**

Strong induction permits the inductive step to assume every smaller case.

\\[ \left(\forall j\<k,\ P(j)\right) \Rightarrow P(k) \\]

This is especially useful for:

- Divide-and-conquer algorithms.
- Recursive tree algorithms.
- Recursive binary search.
- Algorithms with multiple smaller recursive subproblems.
- Structural data type proofs.

Ordinary induction and strong induction are logically equivalent over the natural numbers, but strong induction often produces a more natural proof.

## **4.6 Structural induction**

Structural induction establishes properties over recursively defined objects.

A binary tree is defined recursively as either:

\\[ Tree=Empty \\]

or:

\\[ Tree=Node(value,left,right) \\]

Suppose we define:

\\[ size(Empty)=0 \\]

\\[ size(Node)=1+size(left)+size(right) \\]

To prove the size function counts all nodes correctly:

- Establish correctness for the empty tree.
- Assume correctness for both child trees.
- Show that adding one counts the root exactly once.

This proof assumes a finite tree without cycles or shared nodes counted under a different identity-based interpretation.

## **4.7 Mathematical proof versus empirical evidence**

| Method                    | What it establishes                                          |
| ------------------------- | ------------------------------------------------------------ |
| Direct proof              | Logical consequence of stated assumptions                    |
| Induction                 | Property across arbitrary valid inductive cases              |
| Exhaustive finite testing | Correctness over a completely enumerated finite domain       |
| Randomized testing        | Evidence from sampled executions                             |
| Differential testing      | Agreement with a selected reference                          |
| Runtime assertions        | Selected predicates hold at observed execution points        |
| Formal verification       | Proof obligations discharged within a specified formal model |

Testing and proofs are complementary rather than interchangeable.

# **Section 05 — Hoare logic and weakest preconditions**

## **5.1 The Hoare triple**

Hoare logic provides a formal system for reasoning about imperative programs.

\\[ \boxed{\\{P\\}\ C\ \\{Q\\}} \\]

Where:

- \\(P\\) is the precondition.
- \\(C\\) is a command or program.
- \\(Q\\) is the postcondition.

The ordinary partial-correctness interpretation is:

If \\(P\\) holds before executing \\(C\\), and \\(C\\) terminates normally, then \\(Q\\) holds afterward.

**Precondition P**

\\(x\geq0\\)

**Command C**\
`x = x + 1`

**Postcondition Q**

\\(x\geq1\\)

Valid over mathematical integers. Fixed-width machine integers require overflow constraints.

## **5.2 Assignment axiom**

For assignment:

\\[ x:=E \\]

The assignment rule is:

\\[ \boxed{\\{Q[E/x]\\}\ x:=E\ \\{Q\\}} \\]

The notation \\(Q[E/x]\\) means substitute expression \\(E\\) for the free occurrences of \\(x\\) in \\(Q\\).

Suppose the required postcondition is:

\\[ x>10 \\]

And the command is:

\\[ x:=x+3 \\]

Substitute:

\\[ x+3>10 \\]

Simplify:

\\[ x>7 \\]

Therefore:

\\[ \\{x>7\\}\ x:=x+3\ \\{x>10\\} \\]

## **5.3 Sequential composition**

If:

\\[ \\{P\\}\ C_1\ \\{R\\} \\]

and:

\\[ \\{R\\}\ C_2\ \\{Q\\} \\]

then:

\\[ \boxed{\\{P\\}\ C_1;C_2\ \\{Q\\}} \\]

The intermediate assertion \\(R\\) connects the two commands.

Example:

```plaintext
x = x + 2
x = x * 3
```

Desired postcondition:

\\[ x\geq15 \\]

Work backward through the multiplication:

\\[ 3x\geq15 \\]

\\[ x\geq5 \\]

Work backward through the addition:

\\[ x+2\geq5 \\]

\\[ x\geq3 \\]

The weakest precondition over mathematical integers is \\(x\geq3\\).

## **5.4 Conditional rule**

For a conditional command:

```plaintext
if B:
    C1
else:
    C2
```

We establish:

\\[ \\{P\land B\\}\ C_1\ \\{Q\\} \\]

\\[ \\{P\land\neg B\\}\ C_2\ \\{Q\\} \\]

Both branches must establish the required postcondition.

### **Worked example — absolute value**

```csharp
long AbsInt32(int x)
{
    long value = x;

    if (value < 0)
        value = -value;

    return value;
}
```

Postcondition:

\\[ result\geq0 \land result=|x| \\]

If \\(x<0\\), the first branch negates the value.

If \\(x\geq0\\), the value remains unchanged.

Using `long` permits the absolute value of `int.MinValue`:

\\[ |-2147483648|=2147483648 \\]

This result cannot be represented by an `int`.

The choice of representation is part of implementation correctness.

## **5.5 Rule of consequence**

Suppose:

\\[ P'\Rightarrow P \\]

\\[ \\{P\\}\ C\ \\{Q\\} \\]

\\[ Q\Rightarrow Q' \\]

Then:

\\[ \\{P'\\}\ C\ \\{Q'\\} \\]

This permits strengthening preconditions and weakening postconditions when constructing a proof.

Be careful: behavioral subtyping has a different requirement. A substitutable implementation must not strengthen the caller's required precondition or weaken its promised postcondition relative to the base contract.

## **5.6 Weakest preconditions**

The weakest precondition, written \\(wp(C,Q)\\), characterizes the initial states from which command \\(C\\) is guaranteed to terminate and establish \\(Q\\).

For partial correctness, the related concept is the weakest liberal precondition, \\(wlp(C,Q)\\).

For terminating mathematical assignments, they coincide.

| Command       | Weakest precondition rule                                        |
| ------------- | ---------------------------------------------------------------- |
| `skip`        | \\(Q\\)                                                          |
| \\(x:=E\\)    | \\(Q[E/x]\\)                                                     |
| \\(C_1;C_2\\) | \\(wp(C_1,wp(C_2,Q))\\)                                          |
| Conditional   | \\((B\Rightarrow wp(C_1,Q))\land(\neg B\Rightarrow wp(C_2,Q))\\) |

These rules assume the expressions and guards themselves are well-defined and terminate.

## **5.7 Worked example — safe financial debit**

Consider:

```csharp
balance = checked(balance - amount);
```

Desired postcondition:

\\[ balance'\geq0 \\]

Substitute:

\\[ balance-amount\geq0 \\]

Rearrange:

\\[ balance\geq amount \\]

The financial domain additionally requires:

\\[ amount>0 \\]

If both variables are nonnegative `long` values and:

\\[ 0\<amount\leq balance\leq long.MaxValue \\]

then subtraction is representable and the resulting balance is nonnegative.

Thus, the complete domain-aware precondition is:

\\[ \boxed{0\<amount\leq balance\leq long.MaxValue} \\]

## **5.8 Weakest preconditions and array safety**

Consider:

```csharp
int value = array[index];
```

The expression is defined only when:

\\[ array\neq null \\]

\\[ 0\leq index\<array.Length \\]

To establish:

\\[ value\geq0 \\]

the required precondition includes:

\\[ array[index]\geq0 \\]

The complete precondition is therefore:

\\[ array\neq null \land 0\leq index\<n \land array[index]\geq0 \\]

Formal reasoning must account for both functional requirements and expression safety.

# **Section 06 — Loop invariants and iterative correctness**

## **6.1 What is a loop invariant?**

A loop invariant is a mathematical predicate that remains true at designated points during every iteration of a loop.

Consider:

```csharp
long sum = 0;
int i = 0;

while (i < values.Length)
{
    sum += values[i];
    i++;
}
```

The important question is not merely what `sum` contains at the end.

We want to describe what `sum` means at every intermediate execution state.

The invariant is:

\\[ I(i,sum): \quad 0\leq i\leq n \land sum=\sum\_{k=0}^{i-1}A[k] \\]

In other words:

> At the beginning of every iteration, `sum` equals the sum of all elements processed so far, and `i` identifies the next unprocessed element.

This establishes a mathematical relationship between computational state and algorithmic progress.

## **6.2 Anatomy of a loop correctness proof**

Loop correctness requires initialization, maintenance and exit reasoning. Total correctness additionally requires termination.

The three partial-correctness obligations are:

**Initialization**

\\[ P\Rightarrow I \\]

More precisely, the initialization commands must establish \\(I\\) from \\(P\\).

**Maintenance**

\\[ \\{I\land B\\}\ C\ \\{I\\} \\]

**Exit**

\\[ I\land\neg B\Rightarrow Q \\]

Where \\(B\\) is the loop guard and \\(C\\) is the loop body.

## **6.3 Formal proof — sequential array summation**

### **Specification**

Precondition:

\\[ A\neq null \\]

Postcondition:

\\[ result=\sum\_{k=0}^{n-1}A[k] \\]

Frame condition:

\\[ A'=A \\]

### **Initialization**

Initially:

\\[ i=0,\qquad sum=0 \\]

The empty sum is defined as zero:

\\[ \sum\_{k=0}^{-1}A[k]=0 \\]

Therefore, the invariant holds before the first iteration.

### **Maintenance**

Assume the invariant holds:

\\[ sum=\sum\_{k=0}^{i-1}A[k] \\]

The loop guard guarantees:

\\[ i\<n \\]

Therefore, accessing \\(A[i]\\) is valid.

Execute:

\\[ sum'=sum+A[i] \\]

Substitute the invariant:

\\[ sum'=\sum\_{k=0}^{i-1}A[k]+A[i] \\]

\\[ sum'=\sum\_{k=0}^{i}A[k] \\]

The index becomes:

\\[ i'=i+1 \\]

Hence:

\\[ sum'=\sum\_{k=0}^{i'-1}A[k] \\]

The invariant is preserved.

### **Exit**

At loop exit:

\\[ i\geq n \\]

The invariant also guarantees:

\\[ i\leq n \\]

Therefore:

\\[ i=n \\]

Substituting into the invariant:

\\[ \boxed{sum=\sum\_{k=0}^{n-1}A[k]} \\]

The postcondition follows.

## **6.4 Interactive loop invariant execution**

### **Array traversal — prefix invariant**

0

## **4**

Next

1

## **-2**

Waiting

2

## **7**

Waiting

3

## **0**

Waiting

4

## **3**

Waiting

Index i

# **0**

Accumulator

# **0**

Remaining

# **5**

Invariant at current loop boundary

\\[ sum=\sum\_{k=0}^{0-1}A[k]=0 \\]

&#x20;Invariant holds

ResetPreviousNext iteration

Mathematical state simulation. Green cells are processed; the blue cell is the next element.

## **6.5 Worked execution trace**

For:

\\[ A=[4,-2,7,0,3] \\]

| Loop boundary | i | sum | Processed prefix | Invariant |
| ------------- | - | --- | ---------------- | --------- |
| 0             | 0 | 0   | []               | True      |
| 1             | 1 | 4   | [4]              | True      |
| 2             | 2 | 2   | [4,-2]           | True      |
| 3             | 3 | 9   | [4,-2,7]         | True      |
| 4             | 4 | 9   | [4,-2,7,0]       | True      |
| 5             | 5 | 12  | [4,-2,7,0,3]     | True      |

The invariant is not simply `sum >= 0`. Such a predicate would be false for many valid arrays containing negative numbers.

A useful invariant must capture the algorithm's intended mathematical meaning.

## **6.6 Strong versus weak invariants**

Consider these candidate invariants:

| Candidate                       | Assessment                                           |
| ------------------------------- | ---------------------------------------------------- |
| `true`                          | Always preserved, but useless for proving the result |
| \\(i\geq0\\)                    | Useful but insufficient                              |
| \\(0\leq i\leq n\\)             | Establishes index bounds                             |
| \\(sum=\sum\_{k=0}^{i-1}A[k]\\) | Captures accumulated result                          |
| Both bounds and prefix sum      | Sufficient for the correctness proof                 |

An invariant must be strong enough to derive the postcondition at loop exit, but weak enough to be established initially and preserved by every iteration.

## **6.7 Loop invariants versus representation invariants**

| Loop invariant                       | Representation invariant             |
| ------------------------------------ | ------------------------------------ |
| Describes algorithmic progress       | Describes valid data structure state |
| Holds at specified loop boundaries   | Holds at required object boundaries  |
| Often depends on iteration variables | Depends on object representation     |
| Usually temporary                    | Usually persists across operations   |
| Proves algorithm correctness         | Proves representation validity       |

An algorithm manipulating a data structure may need both simultaneously.

For example, resizing a circular queue requires maintaining a loop invariant describing copied elements while ensuring that the final queue representation satisfies its representation invariant.

# **Section 07 — Loop variants and termination proofs**

## **7.1 Why invariants do not prove termination**

Consider:

```csharp
int i = 0;

while (i < n)
{
    // i never changes
}
```

The invariant:

\\[ 0\leq i\leq n \\]

may remain true indefinitely.

However, for positive \\(n\\), the algorithm never terminates.

A loop invariant establishes preservation of correctness properties. A loop variant establishes progress toward termination.

## **7.2 Loop variant**

A loop variant is a measure of remaining computational work that strictly decreases in a well-founded domain.

For sequential traversal:

\\[ \boxed{V=n-i} \\]

We must prove:

\\[ V\geq0 \\]

and, whenever the loop body executes:

\\[ V'\<V \\]

For the traversal:

\\[ i'=i+1 \\]

Therefore:

\\[ V'=n-(i+1) \\]

\\[ V'=V-1 \\]

A nonnegative integer cannot decrease strictly forever.

The loop terminates.

## **7.3 Well-founded ordering**

An ordering is well-founded when it admits no infinite descending chain.

| Domain                   | Ordering               | Well-founded? |
| ------------------------ | ---------------------- | ------------- |
| Natural numbers          | Strict decrease        | Yes           |
| All integers             | Strict decrease        | No            |
| Positive real numbers    | Strict decrease        | No            |
| Finite set cardinalities | Strict decrease        | Yes           |
| Finite tree heights      | Strict decrease        | Yes           |
| Natural-number tuples    | Lexicographic decrease | Yes           |

For example:

\\[ 1,\frac12,\frac14,\frac18,\ldots \\]

is an infinite strictly decreasing sequence of positive real numbers.

Therefore, demonstrating that a positive real-valued quantity decreases is not sufficient by itself to establish termination.

## **7.4 Total correctness rule for loops**

For a natural-number-valued variant \\(V\\), the proof obligations are:

\\[ P\Rightarrow I \\]

\\[ I\land B\Rightarrow V>0 \\]

\\[ \\{I\land B\land V=v\\}\ C\ \\{I\land0\leq V\<v\\} \\]

\\[ I\land\neg B\Rightarrow Q \\]

The loop body must itself terminate.

Together, these establish total correctness.

## **7.5 Nested loops and lexicographic variants**

Consider:

```csharp
for (int i = 0; i < rows; i++)
{
    for (int j = 0; j < columns; j++)
    {
        Process(i, j);
    }
}
```

A suitable lexicographic variant for the flattened control state is:

\\[ V=(rows-i,\ columns-j) \\]

Within an inner loop, the second component decreases.

When the outer loop advances, the first component decreases, even though the inner index resets.

Lexicographic comparison prioritizes the first component.

For example:

\\[ (3,0)>(2,5) \\]

This permits termination proofs for computations in which one measure temporarily increases while a more significant measure decreases.

## **7.6 Termination and complexity**

A decreasing variant can sometimes establish an iteration bound.

If:

\\[ V_0=n \\]

and each iteration decreases the variant by at least one:

\\[ Iterations\leq n \\]

If each iteration reduces the remaining measure by at least half:

\\[ V\_{k+1}\leq\left\lfloor\frac{V_k}{2}\right\rfloor \\]

then:

\\[ V_k\leq\left\lfloor\frac{n}{2^k}\right\rfloor \\]

This leads to logarithmic iteration bounds.

Termination proofs can therefore contribute directly to complexity analysis.

However, the number of iterations alone does not determine total runtime. The cost of each iteration must also be considered.

# **Section 08 — Recursive correctness and inductive reasoning**

## **8.1 Recursive algorithm structure**

A recursive algorithm generally requires:

- A base case.
- One or more recursive cases.
- A measure demonstrating that recursive arguments become smaller.
- A rule for combining recursive results.

Consider recursive summation:

```csharp
public static long SumRecursive(
    int[] values,
    int length)
{
    ArgumentNullException.ThrowIfNull(values);

    if (length < 0 || length > values.Length)
        throw new ArgumentOutOfRangeException(
            nameof(length));

    if (length == 0)
        return 0;

    return checked(
        SumRecursive(values, length - 1)
        + values[length - 1]);
}
```

The mathematical specification is:

\\[ Sum(A,n)=\sum\_{i=0}^{n-1}A[i] \\]

## **8.2 Recursive execution architecture**

Recursive summation of [1,2,3,4]. Each call reduces the remaining length.

## **8.3 Formal recursive correctness proof**

Define:

\\[ P(n): Sum(A,n)=\sum\_{i=0}^{n-1}A[i] \\]

Base case:

\\[ Sum(A,0)=0 \\]

The empty sum is zero, so \\(P(0)\\) holds.

Inductive hypothesis:

\\[ Sum(A,k)=\sum\_{i=0}^{k-1}A[i] \\]

Inductive step:

\\[ Sum(A,k+1)=Sum(A,k)+A[k] \\]

Substituting the hypothesis:

\\[ Sum(A,k+1)= \sum\_{i=0}^{k-1}A[i]+A[k] \\]

\\[ =\sum\_{i=0}^{k}A[i] \\]

Therefore, \\(P(k+1)\\) holds.

Termination follows because the argument decreases from \\(n\\) to zero.

## **8.4 Recursive complexity**

The recurrence is:

\\[ T(n)=T(n-1)+\Theta(1) \\]

Expanding:

\\[ T(n)=T(n-2)+2\Theta(1) \\]

Eventually:

\\[ T(n)=T(0)+n\Theta(1) \\]

Thus:

\\[ T(n)=\Theta(n) \\]

Auxiliary call-stack space:

\\[ S(n)=\Theta(n) \\]

The iterative equivalent uses constant auxiliary space.

## **8.5 Mathematical termination versus runtime completion**

The recursive algorithm terminates in the abstract computational model.

Nevertheless, the C# implementation may exhaust the available call stack for a sufficiently large input.

| Mathematical model                    | Concrete .NET execution                                 |
| ------------------------------------- | ------------------------------------------------------- |
| Unbounded recursion resources assumed | Finite thread stack                                     |
| Exact arithmetic                      | Fixed-width integer arithmetic                          |
| Valid memory assumed                  | Allocation and runtime failures possible                |
| Recursive termination proved          | Successful completion additionally depends on resources |

The mathematical proof is not a guarantee against `StackOverflowException` or environmental failure.

For large sequential workloads, an iterative implementation is generally more appropriate.

# **Section 09 — Data refinement and ADT correctness**

Lesson 004 introduced the abstraction function and representation invariant. We now use them to construct formal correctness arguments.

## **9.1 The data refinement diagram**

Let:

\\[ AF:R\_{\text{valid}}\rightarrow A \\]

For a concrete operation producing new state \\(r'\\) and output \\(y\\), correctness requires:

\\[ RI(r') \\]

and:

\\[ (AF(r'),y)=op_A(AF(r),x) \\]

This formulation verifies both the abstract state transition and the returned result.

## **9.2 Formal proof — array stack push**

Concrete representation:

\\[ r=(buffer,count) \\]

Representation invariant:

\\[ 0\leq count\leq capacity \\]

Abstraction function:

\\[ AF(r)=buffer[0:count] \\]

Abstract push:

\\[ push(S,x)=S\mathbin{\\|}[x] \\]

Where \\(\\|\\) denotes sequence concatenation.

Concrete operation:

```csharp
if (_count == _buffer.Length)
    Grow();

_buffer[_count] = value;
_count++;
```

### **Case A — sufficient capacity**

The old count is \\(n\\).

After the write:

\\[ buffer'[n]=x \\]

After increment:

\\[ count'=n+1 \\]

The abstraction function becomes:

\\[ AF(r')=buffer'[0:n+1] \\]

Since the previous occupied prefix is unchanged:

\\[ AF(r')=AF(r)\mathbin{\\|}[x] \\]

The abstract push specification is satisfied.

### **Case B — insufficient capacity**

The resize operation copies every occupied element to the same logical position.

Therefore:

\\[ AF(r\_{\text{resized}})=AF(r) \\]

After resizing, Case A applies.

Thus, push is correct in both cases, assuming successful allocation and copying.

## **9.3 Formal proof — array stack pop**

Precondition:

\\[ count>0 \\]

Abstract state:

\\[ S=[s_0,\ldots,s\_{n-1}] \\]

Concrete implementation:

```csharp
_count--;

T value = _buffer[_count];

_buffer[_count] = default!;

return value;
```

After decrement:

\\[ count'=n-1 \\]

Returned value:

\\[ result=buffer[n-1]=s\_{n-1} \\]

New abstract state:

\\[ AF(r')=[s_0,\ldots,s\_{n-2}] \\]

Therefore:

\\[ \boxed{pop(S)= ([s_0,\ldots,s\_{n-2}],s\_{n-1})} \\]

Clearing the unused slot does not change the abstract stack.

It can, however, affect garbage-collection behavior by releasing a retained reference.

## **9.4 Formal proof — circular queue enqueue**

Concrete representation:

\\[ r=(buffer,head,count,C) \\]

Abstraction function:

\\[ AF(r)\_i=buffer[(head+i)\bmod C] \\]

For:

\\[ 0\leq i\<count \\]

The insertion index is:

\\[ tail=(head+count)\bmod C \\]

When:

\\[ count\<C \\]

the tail is not occupied by any logical queue element.

Suppose otherwise:

\\[ (head+count)\bmod C=(head+i)\bmod C \\]

for some \\(0\leq i\<count\\).

Then:

\\[ count-i\equiv0\pmod C \\]

But:

\\[ 0\<count-i\<C \\]

No positive integer strictly smaller than \\(C\\) is divisible by \\(C\\).

Contradiction.

Therefore, the insertion slot is free.

Writing the new value and increasing the count establishes:

\\[ AF(r')=AF(r)\mathbin{\\|}[x] \\]

## **9.5 Formal proof — circular queue dequeue**

Suppose:

\\[ Q=[q_0,q_1,\ldots,q\_{n-1}] \\]

The implementation reads:

\\[ result=buffer[head]=q_0 \\]

Then updates:

\\[ head'=(head+1)\bmod C \\]

\\[ count'=n-1 \\]

For every valid new logical index \\(i\\):

\\[ AF(r')\_i= buffer[(head'+i)\bmod C] \\]

Substituting:

\\[ AF(r')\_i= buffer[(head+1+i)\bmod C] \\]

Therefore:

\\[ AF(r')\_i=Q\_{i+1} \\]

Hence:

\\[ \boxed{AF(r')=[q_1,\ldots,q\_{n-1}]} \\]

The implementation preserves FIFO semantics.

## **9.6 Circular queue resize loop invariant**

During resizing, let `next` be the new backing array.

A suitable copy-loop invariant is:

\\[ 0\leq i\leq count \\]

\\[ \forall k\<i,\quad next[k]=buffer[(head+k)\bmod C] \\]

At termination:

\\[ i=count \\]

Therefore, every logical element has been copied in the correct order.

Setting the new head to zero preserves the abstract queue.

Old circular representation — head = 3, count = 4

0

30

1

40

2

—

3

10

4

20

Logical copy order: index 3 → 4 → 0 → 1New representation — head = 0

10

0

20

1

30

2

40

3

—

4

—

5

—

6

—

7

—

8

—

9

\\[ AF(r\_{old})=AF(r\_{new})=[10,20,30,40] \\]

The resize changes the concrete representation without changing the abstract state.

# **Section 10 — MiniDSA correctness infrastructure**

## **10.1 Engineering extension**

We will add a correctness-verification layer without changing the existing Lesson 004 ADT interfaces.

The previous interfaces remain:

```csharp
IStack<T>
IQueue<T>
ISequence<T>
ISetAdt<T>
IMap<TKey, TValue>
IRepresentationCheck
```

The new infrastructure will support:

| Component                | Responsibility                                |
| ------------------------ | --------------------------------------------- |
| Verification context     | Runtime assertion evaluation                  |
| Verification event       | Immutable verification evidence               |
| Loop variant monitor     | Detect nondecreasing progress measures        |
| Algorithm specifications | Reusable mathematical predicates              |
| Verified algorithms      | Algorithms with optional runtime verification |
| Counterexample generator | Deterministic failing-input discovery         |
| Property runner          | Reproducible software property testing        |
| Differential verifier    | Compare implementations with reference models |

## **10.2 Proposed internal architecture**

\#chatgpt-mermaid-\_r_29s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_29s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_29s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_29s\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_29s\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_29s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_29s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_29s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_29s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_29s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_29s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_29s\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_29s\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_29s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_29s\_ p{margin:0;}#chatgpt-mermaid-\_r_29s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_29s\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_29s\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_29s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_29s\_ .label text,#chatgpt-mermaid-\_r_29s\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_29s\_ .node rect,#chatgpt-mermaid-\_r_29s\_ .node circle,#chatgpt-mermaid-\_r_29s\_ .node ellipse,#chatgpt-mermaid-\_r_29s\_ .node polygon,#chatgpt-mermaid-\_r_29s\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_29s\_ .rough-node .label text,#chatgpt-mermaid-\_r_29s\_ .node .label text,#chatgpt-mermaid-\_r_29s\_ .image-shape .label,#chatgpt-mermaid-\_r_29s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_29s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_29s\_ .rough-node .label,#chatgpt-mermaid-\_r_29s\_ .node .label,#chatgpt-mermaid-\_r_29s\_ .image-shape .label,#chatgpt-mermaid-\_r_29s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_29s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_29s\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_29s\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_29s\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_29s\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_29s\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_29s\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_29s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_29s\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_29s\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_29s\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_29s\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_29s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_29s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_29s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_29s\_ .icon-shape,#chatgpt-mermaid-\_r_29s\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_29s\_ .icon-shape p,#chatgpt-mermaid-\_r_29s\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_29s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_29s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_29s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_29s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_29s\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_29s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_29s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_29s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_29s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_29s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_29s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_29s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_29s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_29s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_29s\_ .node rect,#chatgpt-mermaid-\_r_29s\_ .node circle,#chatgpt-mermaid-\_r_29s\_ .node ellipse,#chatgpt-mermaid-\_r_29s\_ .node polygon,#chatgpt-mermaid-\_r_29s\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_29s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_29s\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_29s\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_29s\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_29s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Algorithm specificationPreconditionsPostconditionsFrame conditionsLoop invariantsTermination variantsVerification contextMiniDSA algorithmsOperation counterImmutable verification eventsExisting trace bufferDeterministic generatorProperty and differentialtestsReference implementationCounterexample report

## **10.3 Repository extension**

```plaintext
MiniDSA/
├── src/MiniDSA.Core/
│   ├── Contracts/                 # Lesson 004
│   ├── Collections/               # Lesson 004
│   ├── Instrumentation/           # Lesson 002
│   ├── Generation/                # Lesson 002
│   ├── Tracing/                   # Lesson 003
│   ├── Verification/
│   │   ├── VerificationKind.cs
│   │   ├── VerificationEvent.cs
│   │   ├── VerificationException.cs
│   │   ├── VerificationContext.cs
│   │   ├── LoopVariantMonitor.cs
│   │   └── AlgorithmSpecifications.cs
│   └── Algorithms/
│       ├── VerifiedTraversal.cs
│       ├── VerifiedBinarySearch.cs
│       └── VerifiedTransfer.cs
├── tests/MiniDSA.Tests/
│   ├── VerificationTests.cs
│   ├── TraversalPropertyTests.cs
│   ├── BinarySearchPropertyTests.cs
│   ├── AdtRefinementTests.cs
│   └── FinancialInvariantTests.cs
└── labs/MiniDSA.Labs/
    ├── CounterexampleLab.cs
    └── CorrectnessExperiments.cs
```

This is an additive source-level extension. The preceding lessons supplied inline C# code rather than a compiled repository, so the directory structure represents the intended integration.

## **10.4 Verification event**

`Verification/VerificationEvent.cs`

```csharp
namespace MiniDSA.Core.Verification;

public enum VerificationKind
{
    Precondition,
    Postcondition,
    FrameCondition,
    LoopInvariant,
    RepresentationInvariant,
    TerminationVariant
}

public readonly record struct VerificationEvent(
    long Sequence,
    VerificationKind Kind,
    string Name,
    bool Passed
);
```

Each event contains immutable scalar data.

The event does not retain references to mutable collections.

## **10.5 Verification exception**

```csharp
namespace MiniDSA.Core.Verification;

public sealed class VerificationException
    : Exception
{
    public VerificationKind Kind { get; }

    public string PredicateName { get; }

    public VerificationException(
        VerificationKind kind,
        string predicateName)
        : base(
            $"{kind} failed: {predicateName}")
    {
        Kind = kind;
        PredicateName = predicateName;
    }
}
```

The exception identifies which verification obligation failed.

## **10.6 Verification context**

```csharp
using System.Collections.Immutable;
using MiniDSA.Core.Tracing;

namespace MiniDSA.Core.Verification;

public sealed class VerificationContext
{
    private readonly TraceBuffer<VerificationEvent>
        _events;

    private long _sequence;

    public bool Enabled { get; }

    public VerificationContext(
        bool enabled = true,
        int maxEvents = 100_000)
    {
        Enabled = enabled;

        _events =
            new TraceBuffer<VerificationEvent>(
                maxEvents);
    }

    public ImmutableArray<VerificationEvent>
        Events => _events.Snapshot();

    public long DroppedEvents =>
        _events.DroppedEvents;

    public void Check(
        VerificationKind kind,
        string name,
        Func<bool> predicate)
    {
        if (!Enabled)
            return;

        ArgumentNullException.ThrowIfNull(predicate);

        bool passed = predicate();

        _events.Add(new VerificationEvent(
            _sequence++,
            kind,
            name,
            passed));

        if (!passed)
        {
            throw new VerificationException(
                kind,
                name);
        }
    }

    public void Invariant(
        string name,
        Func<bool> predicate)
    {
        Check(
            VerificationKind.LoopInvariant,
            name,
            predicate);
    }

    public void Postcondition(
        string name,
        Func<bool> predicate)
    {
        Check(
            VerificationKind.Postcondition,
            name,
            predicate);
    }
}
```

### **Why use&#x20;**`Func<bool>`**?**

Consider:

```csharp
verification.Check(
    kind,
    name,
    ExpensivePredicate());
```

If the predicate is evaluated before entering `Check`, disabling verification does not eliminate its computational cost.

Using:

```csharp
() => ExpensivePredicate()
```

defers predicate evaluation until the verification context decides whether to execute it.

Delegate construction and invocation may still introduce overhead.

Mandatory public argument validation must remain active even when optional diagnostics are disabled.

## **10.7 Loop variant monitor**

```csharp
namespace MiniDSA.Core.Verification;

public sealed class LoopVariantMonitor
{
    private long _previous;

    private readonly VerificationContext _context;

    public LoopVariantMonitor(
        long initial,
        VerificationContext context)
    {
        ArgumentNullException.ThrowIfNull(context);

        _context = context;
        _previous = initial;

        _context.Check(
            VerificationKind.TerminationVariant,
            "Initial variant is nonnegative",
            () => initial >= 0);
    }

    public void Observe(long current)
    {
        _context.Check(
            VerificationKind.TerminationVariant,
            "Variant strictly decreases",
            () => current >= 0 &&
                  current < _previous);

        _previous = current;
    }
}
```

This monitor detects observed violations of a selected termination measure.

It does not automatically prove that every possible execution decreases the measure. It also cannot detect a loop that becomes stuck before calling `Observe`.

## **10.8 Verification policy**

| Check type                             | Production policy             |
| -------------------------------------- | ----------------------------- |
| Null argument validation               | Always enabled                |
| Array bounds validation                | Always enabled                |
| Financial amount validation            | Always enabled                |
| Checked arithmetic                     | Always enabled where required |
| Expensive loop invariant recomputation | Diagnostic                    |
| Full input frame comparison            | Diagnostic                    |
| Representation validation              | According to risk and cost    |
| Immutable execution traces             | Configurable and bounded      |
| Exhaustive finite-domain tests         | Development or CI             |

Correctness-critical business guards must never depend exclusively on optional debug assertions.

# **Section 11 — Verified C# algorithms**

## **11.1 Reusable specification functions**

`Verification/AlgorithmSpecifications.cs`

```csharp
namespace MiniDSA.Core.Verification;

public static class AlgorithmSpecifications
{
    public static long PrefixSum(
        int[] values,
        int length)
    {
        ArgumentNullException.ThrowIfNull(values);

        if (length < 0 || length > values.Length)
            throw new ArgumentOutOfRangeException(
                nameof(length));

        long sum = 0;

        for (int i = 0; i < length; i++)
        {
            sum = checked(sum + values[i]);
        }

        return sum;
    }

    public static long PositivePrefixSum(
        int[] values,
        int length)
    {
        ArgumentNullException.ThrowIfNull(values);

        if (length < 0 || length > values.Length)
            throw new ArgumentOutOfRangeException(
                nameof(length));

        long sum = 0;

        for (int i = 0; i < length; i++)
        {
            if (values[i] > 0)
                sum = checked(sum + values[i]);
        }

        return sum;
    }

    public static bool IsSorted(int[] values)
    {
        ArgumentNullException.ThrowIfNull(values);

        for (int i = 1; i < values.Length; i++)
        {
            if (values[i - 1] > values[i])
                return false;
        }

        return true;
    }
}
```

These functions favor specification clarity rather than sophisticated optimization.

## **11.2 Invariant-aware array traversal**

`Algorithms/VerifiedTraversal.cs`

```csharp
using MiniDSA.Core.Instrumentation;
using MiniDSA.Core.Verification;

namespace MiniDSA.Core.Algorithms;

public static class VerifiedTraversal
{
    public static long Sum(
        int[] values,
        VerificationContext? verification = null,
        OperationCounter? counter = null)
    {
        ArgumentNullException.ThrowIfNull(values);

        int n = values.Length;
        int i = 0;

        long sum = 0;

        int[]? original =
            verification?.Enabled == true
                ? (int[])values.Clone()
                : null;

        LoopVariantMonitor? variant =
            verification?.Enabled == true
                ? new LoopVariantMonitor(
                    n, verification)
                : null;

        void CheckInvariant()
        {
            verification?.Invariant(
                "Valid traversal prefix",
                () =>
                    i >= 0 &&
                    i <= n &&
                    sum ==
                    AlgorithmSpecifications
                        .PrefixSum(values, i));
        }

        CheckInvariant();

        while (i < n)
        {
            int value = values[i];

            counter?.Read();

            sum = checked(sum + value);

            i++;

            variant?.Observe(n - i);

            CheckInvariant();
        }

        verification?.Postcondition(
            "Complete array sum",
            () => sum ==
                AlgorithmSpecifications
                    .PrefixSum(values, n));

        verification?.Check(
            VerificationKind.FrameCondition,
            "Input array unchanged",
            () => original is not null &&
                  values.AsSpan()
                      .SequenceEqual(original));

        return sum;
    }
}
```

This implementation assumes that another thread or external alias does not mutate the input during execution.

The frame snapshot can detect some violations, but it is not a synchronization mechanism.

## **11.3 Arithmetic correctness**

Why use `long` rather than `int`?

An array of `int` values may contain:

\\[ int.MaxValue=2^{31}-1 \\]

Summing only two such values gives:

\\[ 2(2^{31}-1)=4294967294 \\]

This exceeds `int.MaxValue`.

For a one-dimensional `int[]` with length bounded by `int.MaxValue`, even the largest possible positive sum is bounded by:

\\[ (2^{31}-1)^2 \\]

\\[ =4611686014132420609 \\]

This is smaller than:

\\[ long.MaxValue=9223372036854775807 \\]

The corresponding negative bound also fits within `long`.

Therefore, `long` is sufficient for exact summation of such an `int[]`.

This reasoning would not automatically apply to a `long[]`.

## **11.4 Conditional accumulation**

Consider the requirement:

> Sum only positive transaction amounts.

Specification:

\\[ result=\sum\_{k=0}^{n-1} \begin{cases} A[k],&A[k]>0\\\ 0,&A[k]\leq0 \end{cases} \\]

The loop invariant is:

\\[ sum=\sum\_{\substack{0\leq k\<i\\\A[k]>0}}A[k] \\]

C# implementation:

```csharp
public static long SumPositive(
    int[] values,
    VerificationContext? verification = null,
    OperationCounter? counter = null)
{
    ArgumentNullException.ThrowIfNull(values);

    int i = 0;
    long sum = 0;

    int[]? original =
        verification?.Enabled == true
            ? (int[])values.Clone()
            : null;

    void CheckInvariant()
    {
        verification?.Invariant(
            "Positive prefix accumulation",
            () =>
                i >= 0 &&
                i <= values.Length &&
                sum ==
                AlgorithmSpecifications
                    .PositivePrefixSum(values, i));
    }

    CheckInvariant();

    while (i < values.Length)
    {
        int value = values[i];

        counter?.Read();

        if (value > 0)
            sum = checked(sum + value);

        i++;

        CheckInvariant();
    }

    verification?.Postcondition(
        "All positive elements accumulated",
        () => sum ==
            AlgorithmSpecifications
                .PositivePrefixSum(
                    values,
                    values.Length));

    verification?.Check(
        VerificationKind.FrameCondition,
        "Input unchanged",
        () => original is not null &&
              values.AsSpan()
                  .SequenceEqual(original));

    return sum;
}
```

## **11.5 Conditional accumulation correctness proof**

Assume the invariant holds at iteration \\(i\\).

There are two cases.

### **Case A — positive element**

\\[ A[i]>0 \\]

The algorithm adds the current element:

\\[ sum'=sum+A[i] \\]

Therefore, the positive-prefix specification remains satisfied.

### **Case B — nonpositive element**

\\[ A[i]\leq0 \\]

The accumulator remains unchanged:

\\[ sum'=sum \\]

Since the current element contributes zero to the specified result, the invariant remains satisfied.

In both cases:

\\[ i'=i+1 \\]

The variant:

\\[ V=n-i \\]

decreases by one.

Thus, the algorithm is totally correct under its stated execution assumptions.

## **11.6 Worked banking accumulation**

Suppose transaction amounts are:

\\[ [120,-50,0,300,-20,80] \\]

| Index | Amount | Include? | Positive accumulator |
| ----- | ------ | -------- | -------------------- |
| 0     | 120    | Yes      | 120                  |
| 1     | -50    | No       | 120                  |
| 2     | 0      | No       | 120                  |
| 3     | 300    | Yes      | 420                  |
| 4     | -20    | No       | 420                  |
| 5     | 80     | Yes      | 500                  |

The final positive accumulation is 500.

The ordinary signed sum is 430.

Both results are correct for their respective specifications.

This illustrates why a precise problem specification must precede algorithm implementation.

# **Section 12 — Binary search correctness masterclass**

## **12.1 Why binary search is a valuable proof case**

Binary search is conceptually simple, but incorrect implementations frequently contain:

- Off-by-one errors.
- Invalid midpoint calculations.
- Incorrect boundary updates.
- Nonterminating loops.
- Incorrect duplicate handling.
- Unspecified behavior on empty inputs.
- Missing sortedness assumptions.

We will implement the lower-bound form because its specification is particularly precise.

## **12.2 Lower-bound mathematical specification**

Given a nondecreasing array \\(A\\) and target \\(t\\), return an index \\(p\\) such that:

\\[ 0\leq p\leq n \\]

\\[ \forall i\<p,\quad A[i]\<t \\]

\\[ \forall i\in[p,n),\quad A[i]\geq t \\]

The returned index is the first position whose value is at least the target, or \\(n\\) if no such position exists.

Examples:

| Array       | Target | Lower bound |
| ----------- | ------ | ----------- |
| [1,3,3,3,7] | 3      | 1           |
| [1,3,3,3,7] | 4      | 4           |
| [1,3,3,3,7] | 8      | 5           |
| [1,3,3,3,7] | 0      | 0           |
| []          | 3      | 0           |

## **12.3 Half-open search interval**

The search maintains:

\\[ [lo,hi) \\]

The loop invariant is:

\\[ 0\leq lo\leq hi\leq n \\]

\\[ \forall i\<lo,\quad A[i]\<t \\]

\\[ \forall i\geq hi,\ i\<n \Rightarrow A[i]\geq t \\]

The unresolved elements lie in the interval between the established left and right partitions.

The answer position lies in the inclusive boundary range \\([lo,hi]\\).

## **12.4 Interactive binary search invariant simulator**

### **Lower-bound binary search**

Target

# **9**

0

2

1

4

2

4

3

7

4

9

mid

5

12

6

15

7

18

8

21

Known less than target

Unresolved

Known at least target

lo

# **0**

hi

# **9**

Variant hi − lo

# **9**

**Next state transition**\
\\(A[4]=9\geq9\\)Set `hi` to 4.

ResetBackNext iteration

Each step preserves the partition invariant and strictly decreases the unresolved interval.

## **12.5 C# implementation**

`Algorithms/VerifiedBinarySearch.cs`

```csharp
using MiniDSA.Core.Instrumentation;
using MiniDSA.Core.Verification;

namespace MiniDSA.Core.Algorithms;

public static class VerifiedBinarySearch
{
    public static int LowerBound(
        int[] values,
        int target,
        VerificationContext? verification = null,
        OperationCounter? counter = null)
    {
        ArgumentNullException.ThrowIfNull(values);

        int lo = 0;
        int hi = values.Length;

        verification?.Check(
            VerificationKind.Precondition,
            "Input is nondecreasing",
            () => AlgorithmSpecifications
                .IsSorted(values));

        int[]? original =
            verification?.Enabled == true
                ? (int[])values.Clone()
                : null;

        LoopVariantMonitor? variant =
            verification?.Enabled == true
                ? new LoopVariantMonitor(
                    hi - lo, verification)
                : null;

        void CheckInvariant()
        {
            verification?.Invariant(
                "Valid search interval",
                () => PartitionInvariant(
                    values, target, lo, hi));
        }

        CheckInvariant();

        while (lo < hi)
        {
            int mid = lo + (hi - lo) / 2;

            int value = values[mid];

            counter?.Read();

            if (value < target)
                lo = mid + 1;
            else
                hi = mid;

            variant?.Observe(hi - lo);

            CheckInvariant();
        }

        verification?.Postcondition(
            "Lower-bound partition established",
            () => PartitionInvariant(
                values, target, lo, lo));

        verification?.Check(
            VerificationKind.FrameCondition,
            "Input array unchanged",
            () => original is not null &&
                  values.AsSpan()
                      .SequenceEqual(original));

        return lo;
    }

    private static bool PartitionInvariant(
        int[] values,
        int target,
        int lo,
        int hi)
    {
        if (lo < 0 ||
            lo > hi ||
            hi > values.Length)
        {
            return false;
        }

        for (int i = 0; i < lo; i++)
        {
            if (values[i] >= target)
                return false;
        }

        for (int i = hi; i < values.Length; i++)
        {
            if (values[i] < target)
                return false;
        }

        return true;
    }
}
```

The sortedness requirement remains a caller precondition when diagnostics are disabled.

Validating sortedness unconditionally would require linear time and eliminate the logarithmic end-to-end complexity of a single search.

An alternative production design is to construct a validated immutable sorted collection once and perform multiple searches over it.

## **12.6 Formal initialization proof**

Initially:

\\[ lo=0,\qquad hi=n \\]

The left excluded region is empty.

The right excluded region is empty.

Both universal predicates hold vacuously.

Therefore, the invariant holds.

## **12.7 Formal maintenance proof**

The midpoint is:

\\[ mid=lo+\left\lfloor\frac{hi-lo}{2}\right\rfloor \\]

Because:

\\[ lo\<hi \\]

we obtain:

\\[ lo\leq mid\<hi \\]

### **Case A — midpoint value is smaller than target**

\\[ A[mid]\<t \\]

Sortedness guarantees:

\\[ \forall i\leq mid,\quad A[i]\leq A[mid]\<t \\]

Therefore, setting:

\\[ lo'=mid+1 \\]

preserves the left partition invariant.

The right partition remains unchanged.

### **Case B — midpoint value is at least target**

\\[ A[mid]\geq t \\]

Sortedness guarantees:

\\[ \forall i\geq mid,\quad A[i]\geq A[mid]\geq t \\]

Therefore, setting:

\\[ hi'=mid \\]

preserves the right partition invariant.

The left partition remains unchanged.

Thus, both branches preserve the complete invariant.

## **12.8 Formal termination proof**

Define:

\\[ V=hi-lo \\]

The invariant guarantees:

\\[ V\geq0 \\]

When the loop executes:

\\[ V>0 \\]

In Case A:

\\[ V'=hi-(mid+1)\<V \\]

In Case B:

\\[ V'=mid-lo\<V \\]

In both cases:

\\[ 0\leq V'\<V \\]

Therefore, termination follows.

## **12.9 Exit proof**

At exit:

\\[ lo\geq hi \\]

The invariant guarantees:

\\[ lo\leq hi \\]

Hence:

\\[ lo=hi=p \\]

Substitute into the partition invariant:

\\[ \forall i\<p,\quad A[i]\<t \\]

\\[ \forall i\geq p,\ i\<n \Rightarrow A[i]\geq t \\]

This is precisely the lower-bound specification.

## **12.10 Exact search using lower bound**

```csharp
public static int FindFirst(
    int[] values,
    int target,
    VerificationContext? verification = null)
{
    int index = VerifiedBinarySearch.LowerBound(
        values,
        target,
        verification);

    if (index < values.Length &&
        values[index] == target)
    {
        return index;
    }

    return -1;
}
```

This returns the first occurrence when duplicates exist.

The additional equality check distinguishes a matching element from a valid insertion position.

## **12.11 Midpoint overflow reasoning**

An unsafe midpoint calculation is:

```csharp
int mid = (lo + hi) / 2;
```

For:

\\[ lo=1,500,000,000 \\]

\\[ hi=2,000,000,000 \\]

the intermediate sum is:

\\[ 3,500,000,000 \\]

This exceeds `int.MaxValue`.

The safer expression is:

```csharp
int mid = lo + (hi - lo) / 2;
```

Under the invariant:

\\[ 0\leq lo\leq hi\leq int.MaxValue \\]

both subtraction and final addition are representable.

The mathematical invariant therefore contributes directly to machine arithmetic safety.

# **Section 13 — Complexity of algorithms and verification**

## **13.1 Traversal without verification**

For an array of length \\(n\\), the traversal performs:

\\[ n \\]

element reads.

Under the selected operation-counting convention:

\\[ Reads(n)=n \\]

Time:

\\[ T(n)=\Theta(n) \\]

Auxiliary space:

\\[ S(n)=\Theta(1) \\]

This excludes optional diagnostic snapshots and traces.

## **13.2 Traversal with full invariant verification**

The invariant recomputes the prefix sum after each iteration.

At loop boundary \\(i\\), recomputation reads \\(i\\) elements.

Total invariant reads:

\\[ R(n)=\sum\_{i=0}^{n}i \\]

\\[ \boxed{R(n)=\frac{n(n+1)}2} \\]

The final postcondition recomputes another \\(n\\) elements.

Including the main traversal:

\\[ R\_{\text{total}}(n) = \frac{n(n+1)}2+2n \\]

This excludes frame comparisons and snapshot copying.

Therefore:

\\[ T\_{\text{verified}}(n)=\Theta(n^2) \\]

The mathematical algorithm remains linear. The fully instrumented diagnostic execution becomes quadratic.

## **13.3 Interactive verification cost analyzer**

Input elements

# **1,000**

Core algorithm reads

# **1,000**

Invariant recomputation reads

# **500,500**

Additional reads per core read

# **501.5×**

Combined selected reads

# **502,500**

Theoretical counts for full prefix verification and final postcondition checking. Excludes snapshot, frame-checking and trace costs.

## **13.4 Binary search complexity derivation**

Let the current unresolved interval length be:

\\[ m=hi-lo \\]

Each iteration establishes:

\\[ m'\leq\left\lfloor\frac m2\right\rfloor \\]

After \\(k\\) iterations:

\\[ m_k\leq\left\lfloor\frac n{2^k}\right\rfloor \\]

To guarantee an empty interval:

\\[ 2^k>n \\]

For positive \\(n\\), the maximum iteration count is:

\\[ \boxed{k\_{\max}=\lfloor\log_2n\rfloor+1} \\]

Equivalently, including the empty-array case:

\\[ k\_{\max}=\lceil\log_2(n+1)\rceil \\]

Thus:

\\[ T(n)=\Theta(\log n) \\]

for nonempty arrays in the worst case.

Linear traversal readsBinary search maximum reads

01.5K3K4.5K116642561,0244,096

| Array size    | Maximum binary search iterations |
| ------------- | -------------------------------- |
| 10            | 4                                |
| 100           | 7                                |
| 1,000         | 10                               |
| 10,000        | 14                               |
| 100,000       | 17                               |
| 1,000,000     | 20                               |
| 1,000,000,000 | 30                               |

## **13.5 Binary search with invariant verification**

The full partition validator may examine up to \\(n\\) elements at each loop boundary.

There are \\(O(\log n)\\) boundaries.

Therefore, worst-case diagnostic time is:

\\[ O(n\log n) \\]

Additionally:

- Sortedness validation costs \\(O(n)\\).
- Frame snapshots require \\(O(n)\\) memory.
- Frame comparison costs \\(O(n)\\).
- Trace storage depends on the configured event limit.

## **13.6 Complexity comparison**

| Algorithm              | Normal time         | Full diagnostic time       | Normal auxiliary space |
| ---------------------- | ------------------- | -------------------------- | ---------------------- |
| Sequential sum         | Θ(n)                | Θ(n²)                      | Θ(1)                   |
| Positive accumulation  | Θ(n)                | Θ(n²)                      | Θ(1)                   |
| Recursive sum          | Θ(n)                | Depends on checks          | Θ(n)                   |
| Lower-bound search     | Θ(log n) worst case | O(n log n)                 | Θ(1)                   |
| Array stack push       | Amortized Θ(1)      | Depends on validation      | Θ(1), except growth    |
| Circular queue dequeue | Θ(1)                | Θ(1) for bounds validation | Θ(1)                   |

For a fair benchmark, verification overhead and core algorithm work must be measured separately.

# **Section 14 — Safety, liveness and enterprise banking correctness**

## **14.1 Safety properties**

A safety property states that something undesirable never happens.

Examples:

\\[ balance\geq0 \\]

\\[ 0\leq count\leq capacity \\]

\\[ \text{A committed transaction ID is not applied twice} \\]

A safety violation can be demonstrated by a finite execution prefix containing the invalid state.

## **14.2 Liveness properties**

A liveness property states that something desirable eventually happens.

Examples:

- Every accepted request eventually receives a response.
- Every eligible queued transaction eventually completes.
- A terminating algorithm eventually returns.
- A recovery process eventually restores service.

**Safety**

No forbidden state is reached.

**Liveness**

Required progress eventually occurs.

A banking service that rejects every transaction might preserve balance safety but fail its service liveness requirements.

## **14.3 Financial conservation invariant**

For a closed two-account transfer:

\\[ A'=A-x \\]

\\[ B'=B+x \\]

Adding:

\\[ A'+B'=A-x+B+x \\]

Therefore:

\\[ \boxed{A'+B'=A+B} \\]

For multiple accounts:

\\[ \sum\_{i=1}^{m}Balance_i' = \sum\_{i=1}^{m}Balance_i \\]

This assumes no deposits, withdrawals, fees, interest or currency conversion.

Those operations require an expanded accounting model.

## **14.4 Financial transfer preconditions**

For a transfer of amount \\(x\\):

\\[ A\geq0 \\]

\\[ B\geq0 \\]

\\[ x>0 \\]

\\[ A\geq x \\]

\\[ B\leq long.MaxValue-x \\]

The last condition prevents destination balance overflow.

## **14.5 Pure verified transfer implementation**

A useful engineering improvement over the Lesson 004 mutable processor is to separate financial calculation from state publication.

```csharp
using System.Numerics;
using MiniDSA.Core.Verification;

namespace MiniDSA.Core.Algorithms;

public readonly record struct BalancePair(
    long Source,
    long Destination);

public static class VerifiedTransfer
{
    public static bool TryTransfer(
        BalancePair before,
        long amount,
        out BalancePair after,
        VerificationContext? verification = null)
    {
        after = before;

        if (before.Source < 0 ||
            before.Destination < 0 ||
            amount <= 0 ||
            before.Source < amount)
        {
            return false;
        }

        if (before.Destination >
            long.MaxValue - amount)
        {
            return false;
        }

        long source = checked(
            before.Source - amount);

        long destination = checked(
            before.Destination + amount);

        var candidate = new BalancePair(
            source,
            destination);

        verification?.Postcondition(
            "Nonnegative balances",
            () => candidate.Source >= 0 &&
                  candidate.Destination >= 0);

        verification?.Postcondition(
            "Conservation of funds",
            () =>
                (BigInteger)before.Source +
                before.Destination
                ==
                (BigInteger)candidate.Source +
                candidate.Destination);

        verification?.Postcondition(
            "Exact transfer amount",
            () =>
                before.Source - candidate.Source
                    == amount &&
                candidate.Destination -
                    before.Destination
                    == amount);

        after = candidate;

        return true;
    }
}
```

`BigInteger` is used in the diagnostic conservation predicate because the combined balance of two valid `long` accounts may exceed `long.MaxValue`.

Each individual balance is representable, but their total need not be.

## **14.6 Failure-state contract**

For a rejected transfer:

\\[ success=false \Rightarrow after=before \\]

For an accepted transfer:

\\[ success=true \Rightarrow after.Source=before.Source-x \\]

\\[ after.Destination=before.Destination+x \\]

This pure operation returns a proposed new state without directly mutating an external account store.

That makes correctness reasoning simpler.

## **14.7 Interactive financial invariant laboratory**

### **Verified financial state transition**

Source balance

1,000

Destination balance

500

Transfer amount

300

Source after

# **700**

Change: -300

Destination after

# **800**

Change: +300

Operation outcome

Accepted

Total before1,500

Total after1,500

Conservation invariant preserved

Nonnegative balance invariant preserved

Illustrative integer minor units. Rejected operations leave both balances unchanged.

## **14.8 Why local correctness is insufficient in concurrent banking systems**

Suppose an account contains 100 units.

Two concurrent transactions each attempt to debit 80.

| Step | Transaction T1      | Transaction T2      |
| ---- | ------------------- | ------------------- |
| 1    | Reads balance = 100 |                     |
| 2    |                     | Reads balance = 100 |
| 3    | Validates 100 ≥ 80  |                     |
| 4    |                     | Validates 100 ≥ 80  |
| 5    | Writes balance = 20 |                     |
| 6    |                     | Writes balance = 20 |

Each transaction independently satisfies its local calculation.

Nevertheless, both debits may be accepted while only one debit is reflected in the final balance.

This is a lost-update anomaly.

If both destinations are credited, financial conservation can be violated.

The problem is not the subtraction algorithm. It is the absence of an appropriate atomic concurrency protocol.

## **14.9 Production banking correctness architecture**

\#chatgpt-mermaid-\_r_2cc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2cc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2cc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2cc\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_2cc\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2cc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2cc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2cc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2cc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2cc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2cc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2cc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2cc\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2cc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2cc\_ p{margin:0;}#chatgpt-mermaid-\_r_2cc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2cc\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2cc\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2cc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2cc\_ .label text,#chatgpt-mermaid-\_r_2cc\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2cc\_ .node rect,#chatgpt-mermaid-\_r_2cc\_ .node circle,#chatgpt-mermaid-\_r_2cc\_ .node ellipse,#chatgpt-mermaid-\_r_2cc\_ .node polygon,#chatgpt-mermaid-\_r_2cc\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_2cc\_ .rough-node .label text,#chatgpt-mermaid-\_r_2cc\_ .node .label text,#chatgpt-mermaid-\_r_2cc\_ .image-shape .label,#chatgpt-mermaid-\_r_2cc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2cc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2cc\_ .rough-node .label,#chatgpt-mermaid-\_r_2cc\_ .node .label,#chatgpt-mermaid-\_r_2cc\_ .image-shape .label,#chatgpt-mermaid-\_r_2cc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2cc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2cc\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2cc\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2cc\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_2cc\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_2cc\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2cc\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2cc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2cc\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_2cc\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2cc\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2cc\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2cc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2cc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_2cc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2cc\_ .icon-shape,#chatgpt-mermaid-\_r_2cc\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_2cc\_ .icon-shape p,#chatgpt-mermaid-\_r_2cc\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_2cc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2cc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_2cc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2cc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2cc\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2cc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2cc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2cc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2cc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2cc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2cc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2cc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2cc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_2cc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2cc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2cc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_2cc\_ .node rect,#chatgpt-mermaid-\_r_2cc\_ .node circle,#chatgpt-mermaid-\_r_2cc\_ .node ellipse,#chatgpt-mermaid-\_r_2cc\_ .node polygon,#chatgpt-mermaid-\_r_2cc\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2cc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2cc\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2cc\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2cc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_2cc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transfer requestAuthorization and inputvalidationBegin database transactionIdempotency andconcurrency controlRead consistent accountstateVerified financial calculationPersist debit and creditentriesValidate accountinginvariantsAtomic commitDurable audit andreconciliation

The in-memory MiniDSA implementation models the calculation layer.

It does not implement database atomicity, isolation, crash recovery, durable idempotency or distributed transaction coordination.

Those guarantees must be established at their respective system layers.

# **Section 15 — Counterexamples, software tests and executed experiments**

## **15.1 Counterexample-driven engineering**

A counterexample is a valid input or execution history that violates a claimed property.

Suppose an algorithm claims:

\\[ \forall A,\quad Sum(A)\geq0 \\]

A minimal counterexample is:

\\[ A=[-1] \\]

The result is:

\\[ Sum(A)=-1 \\]

Therefore, the claimed property is false.

Counterexamples help identify whether the defect lies in:

| Defect type    | Example                                            |
| -------------- | -------------------------------------------------- |
| Specification  | Incorrect assumption that every sum is nonnegative |
| Implementation | Incorrect loop boundary                            |
| Representation | Queue count exceeds capacity                       |
| Arithmetic     | Overflow during accumulation                       |
| Termination    | Search interval fails to shrink                    |
| Concurrency    | Lost update                                        |
| Test oracle    | Reference implementation contains the same defect  |

## **15.2 Common defective algorithms**

| Defect                                | Counterexample                | Consequence                   |
| ------------------------------------- | ----------------------------- | ----------------------------- |
| Sum starts at index 1                 | [5]                           | Returns 0 instead of 5        |
| Sum uses `i <= Length`                | []                            | Invalid array access          |
| Maximum starts at zero                | [-5,-2]                       | Returns nonexistent maximum 0 |
| Positive sum includes negatives       | [-1,2]                        | Returns 1 instead of 2        |
| Binary search uses `lo = mid`         | [1], target 2                 | Interval does not decrease    |
| Lower bound uses `<= target`          | [2,2], target 2               | Returns upper bound instead   |
| Queue copies physical order           | Wrapped queue                 | FIFO order corrupted          |
| Transfer ignores destination overflow | Destination = `long.MaxValue` | Overflow or invalid balance   |

## **15.3 Deterministic counterexample generation**

Instead of depending entirely on random inputs, enumerate all short arrays over a small finite alphabet.

Let:

\\[ \Sigma=\\{-1,0,1\\} \\]

The number of arrays of length \\(k\\) is:

\\[ |\Sigma|^k=3^k \\]

For maximum length \\(m\\):

\\[ N=\sum\_{k=0}^{m}3^k \\]

Using the geometric-series identity:

\\[ \boxed{N=\frac{3^{m+1}-1}{2}} \\]

For \\(m=7\\):

\\[ N=\frac{3^8-1}{2}=3280 \\]

This permits exhaustive testing over a meaningful finite domain.

## **15.4 C# exhaustive input generator**

```csharp
namespace MiniDSA.Core.Generation;

public static class ExhaustiveArrays
{
    public static IEnumerable<int[]> Generate(
        int[] alphabet,
        int maxLength)
    {
        ArgumentNullException.ThrowIfNull(alphabet);

        if (alphabet.Length == 0)
            throw new ArgumentException(
                "Alphabet cannot be empty.");

        if (maxLength < 0 || maxLength > 10)
            throw new ArgumentOutOfRangeException(
                nameof(maxLength));

        int[] symbols = (int[])alphabet.Clone();

        for (int length = 0;
             length <= maxLength;
             length++)
        {
            var buffer = new int[length];

            foreach (var result in Expand(
                symbols, buffer, 0))
            {
                yield return result;
            }
        }
    }

    private static IEnumerable<int[]> Expand(
        int[] alphabet,
        int[] buffer,
        int index)
    {
        if (index == buffer.Length)
        {
            yield return (int[])buffer.Clone();

            yield break;
        }

        foreach (int value in alphabet)
        {
            buffer[index] = value;

            foreach (var result in Expand(
                alphabet,
                buffer,
                index + 1))
            {
                yield return result;
            }
        }
    }
}
```

Cloning is essential because otherwise the generator would expose a repeatedly mutated backing buffer.

The maximum-length restriction is an educational resource guard. A large alphabet can still produce an impractically large workload.

## **15.5 Counterexample finder**

```csharp
using System.Collections.Immutable;

public readonly record struct Counterexample(
    ImmutableArray<int> Input,
    string Property,
    string Details);

public static class CounterexampleFinder
{
    public static Counterexample? Find(
        IEnumerable<int[]> inputs,
        string propertyName,
        Func<int[], bool> property)
    {
        foreach (int[] input in inputs)
        {
            var snapshot = input.ToImmutableArray();

            try
            {
                if (!property((int[])input.Clone()))
                {
                    return new Counterexample(
                        snapshot,
                        propertyName,
                        "Predicate returned false.");
                }
            }
            catch (Exception ex)
            {
                return new Counterexample(
                    snapshot,
                    propertyName,
                    ex.GetType().Name);
            }
        }

        return null;
    }
}
```

The finder returns the first observed failure in enumeration order.

If arrays are generated by increasing length, the first failure is length-minimal within the enumerated domain.

It is not necessarily globally minimal under every possible definition of input simplicity.

The broad exception handler is suitable for this educational test harness, but a production runner should distinguish implementation failures from infrastructure failures and cancellation.

## **15.6 Laboratory — discovering a defective sum**

```csharp
static long BuggySum(int[] values)
{
    long sum = 0;

    for (int i = 1; i < values.Length; i++)
        sum += values[i];

    return sum;
}
```

Run:

```csharp
var failure = CounterexampleFinder.Find(
    ExhaustiveArrays.Generate(
        [-1, 0, 1], 7),
    "Sum equals reference",
    values =>
        BuggySum(values) ==
        values.Sum(x => (long)x));
```

Expected first counterexample:

```plaintext
Input: [-1]
Expected: -1
Actual: 0
```

This result follows from the specified enumeration order. The C# harness itself has not been executed.

## **15.7 Exhaustive traversal software test**

```csharp
using MiniDSA.Core.Algorithms;
using MiniDSA.Core.Generation;
using MiniDSA.Core.Verification;
using Xunit;

public class TraversalPropertyTests
{
    [Fact]
    public void ExhaustiveArrays_MatchReference()
    {
        foreach (var values in
            ExhaustiveArrays.Generate(
                [-1, 0, 1], 7))
        {
            var verification =
                new VerificationContext();

            long expected =
                values.Sum(x => (long)x);

            long actual =
                VerifiedTraversal.Sum(
                    values,
                    verification);

            Assert.Equal(expected, actual);

            Assert.All(
                verification.Events,
                e => Assert.True(e.Passed));

            Assert.Equal(
                0L,
                verification.DroppedEvents);
        }
    }

    [Fact]
    public void ExtremeIntegers_AreHandled()
    {
        int[] values =
        [
            int.MaxValue,
            int.MaxValue,
            int.MinValue
        ];

        long expected =
            values.Sum(x => (long)x);

        Assert.Equal(
            expected,
            VerifiedTraversal.Sum(values));
    }
}
```

## **15.8 Metamorphic properties**

Sometimes an independent reference implementation is expensive or unavailable.

Metamorphic testing verifies relationships between multiple executions.

For summation:

\\[ Sum(A\mathbin{\\|}B)=Sum(A)+Sum(B) \\]

For permutation:

\\[ Sum(Permute(A))=Sum(A) \\]

For adding zero:

\\[ Sum(A\mathbin{\\|}[0])=Sum(A) \\]

For positive accumulation:

\\[ PositiveSum(A)\geq0 \\]

\\[ PositiveSum(A)\geq Sum(A) \\]

These properties are useful, but no single one fully characterizes the intended algorithm.

For example, an implementation that always returns zero satisfies permutation invariance.

Multiple complementary properties and independent reference comparisons are preferable.

## **15.9 Deterministic property-based test**

Reuse the Lesson 002 `DeterministicRandom` generator.

```csharp
[Theory]
[InlineData(42)]
[InlineData(123)]
[InlineData(999)]
public void SumConcatenationLaw(int seed)
{
    var rng =
        new DeterministicRandom((uint)seed);

    for (int trial = 0;
         trial < 1000;
         trial++)
    {
        int[] a = Enumerable
            .Range(0, rng.NextInt(100))
            .Select(_ => rng.NextInt(201) - 100)
            .ToArray();

        int[] b = Enumerable
            .Range(0, rng.NextInt(100))
            .Select(_ => rng.NextInt(201) - 100)
            .ToArray();

        long combined =
            VerifiedTraversal.Sum(
                a.Concat(b).ToArray());

        long separate =
            VerifiedTraversal.Sum(a) +
            VerifiedTraversal.Sum(b);

        Assert.Equal(separate, combined);
    }
}
```

The seed and trial index permit reproducibility.

A complete property-testing framework should also retain the generated input and support counterexample shrinking.

## **15.10 Binary search differential testing**

```csharp
public class BinarySearchPropertyTests
{
    private static int ReferenceLowerBound(
        int[] values,
        int target)
    {
        int i = 0;

        while (i < values.Length &&
               values[i] < target)
        {
            i++;
        }

        return i;
    }

    [Fact]
    public void ExhaustiveSearch_MatchesLinearOracle()
    {
        foreach (int[] values in
            ExhaustiveArrays.Generate(
                [-1, 0, 1], 7))
        {
            Array.Sort(values);

            for (int target = -2;
                 target <= 2;
                 target++)
            {
                var verification =
                    new VerificationContext();

                int expected =
                    ReferenceLowerBound(
                        values, target);

                int actual =
                    VerifiedBinarySearch.LowerBound(
                        values,
                        target,
                        verification);

                Assert.Equal(expected, actual);
            }
        }
    }
}
```

The reference implementation uses linear traversal rather than binary search.

This reduces the risk of duplicating the same boundary-update defect in both implementations.

The workload contains:

\\[ 3280\times5=16400 \\]

search cases, including repeated sorted arrays arising from different original permutations.

## **15.11 Stack and queue refinement testing**

The previous Lesson 004 contract tests remain applicable.

We now explicitly check the abstract refinement laws.

```csharp
[Fact]
public void Stack_PushPop_RefinementLaw()
{
    IStack<int> stack =
        new ArrayStack<int>();

    stack.Push(10);
    stack.Push(20);

    int oldCount = stack.Count;

    stack.Push(30);

    Assert.Equal(30, stack.Pop());
    Assert.Equal(oldCount, stack.Count);
    Assert.Equal(20, stack.Peek());

    ((IRepresentationCheck)stack)
        .ValidateRepresentation();
}
```

Queue refinement:

```csharp
[Fact]
public void Queue_EnqueueDequeue_PreservesFifo()
{
    var queue = new CircularQueue<int>(4);

    queue.Enqueue(10);
    queue.Enqueue(20);

    queue.Enqueue(30);

    Assert.Equal(10, queue.Dequeue());
    Assert.Equal(20, queue.Dequeue());
    Assert.Equal(30, queue.Dequeue());

    Assert.Equal(0, queue.Count);

    queue.ValidateRepresentation();
}
```

These tests should be combined with the previous randomized operation histories and wraparound-resize tests.

## **15.12 Financial property tests**

```csharp
using System.Numerics;
using Xunit;

public class FinancialInvariantTests
{
    [Theory]
    [InlineData(1000L, 500L, 300L)]
    [InlineData(1000L, 0L, 1000L)]
    [InlineData(1000L, 500L, 1001L)]
    [InlineData(1000L, 500L, -1L)]
    [InlineData(1L, long.MaxValue, 1L)]
    public void Transfer_PreservesContract(
        long source,
        long destination,
        long amount)
    {
        var before = new BalancePair(
            source,
            destination);

        bool success =
            VerifiedTransfer.TryTransfer(
                before,
                amount,
                out var after,
                new VerificationContext());

        if (!success)
        {
            Assert.Equal(before, after);
            return;
        }

        Assert.True(after.Source >= 0);
        Assert.True(after.Destination >= 0);

        BigInteger oldTotal =
            (BigInteger)before.Source +
            before.Destination;

        BigInteger newTotal =
            (BigInteger)after.Source +
            after.Destination;

        Assert.Equal(oldTotal, newTotal);

        Assert.Equal(
            amount,
            before.Source - after.Source);

        Assert.Equal(
            amount,
            after.Destination -
                before.Destination);
    }
}
```

For stronger verification, the test should additionally calculate whether each request ought to succeed and compare that expected decision with the returned Boolean. Otherwise, an implementation that rejects every request could pass these particular conditional assertions.

## **15.13 Actual executed correctness experiments**

I executed independent Python reference experiments during this lesson, rather than reporting the proposed C# tests as executed.

Executed reference experiment workload

## **79,680**

Total generated cases and operation steps

Exhaustive traversal inputs

3,280

Lower-bound search cases

16,400

Stack and circular queue operation steps

30,000

Financial transfer attempts

30,000

All executed assertions passed

### **Experiment methodology**

| Experiment             | Executed methodology                                                       | Result                 |
| ---------------------- | -------------------------------------------------------------------------- | ---------------------- |
| Traversal              | All arrays of lengths 0–7 over 1; ordinary and positive prefix invariants  | 3,280 inputs passed    |
| Binary search          | Sorted generated arrays, targets -2 through 2, compared with `bisect_left` | 16,400 cases passed    |
| Stack and queue        | Three deterministic seeds; 10,000 generated steps per seed                 | 30,000 steps passed    |
| Financial conservation | Three deterministic seeds; 10,000 transfer attempts per seed               | 30,000 attempts passed |

The stack experiment compared a Python list stack against a separate reversed-sequence model.

The circular queue experiment used a custom circular backing array and compared its logical contents against `collections.deque` after every generated step.

The financial experiment checked conservation of an initial total of 3,000 units and nonnegative balances after every attempted transfer.

## **15.14 Reproducible Python experiment source**

The following reproduces the core exhaustive traversal and binary search experiments.

```python
from itertools import product
from bisect import bisect_left

traversal_cases = 0
search_cases = 0

for n in range(8):
    for values in product((-1, 0, 1), repeat=n):

        total = 0
        positive = 0

        for i, value in enumerate(values):
            assert total == sum(values[:i])

            assert positive == sum(
                x for x in values[:i]
                if x > 0
            )

            total += value
            positive += max(value, 0)

        assert total == sum(values)

        assert positive == sum(
            x for x in values if x > 0
        )

        traversal_cases += 1

        ordered = sorted(values)

        for target in range(-2, 3):
            lo, hi = 0, n

            while lo < hi:
                assert all(
                    x < target
                    for x in ordered[:lo]
                )

                assert all(
                    x >= target
                    for x in ordered[hi:]
                )

                mid = lo + (hi - lo) // 2

                if ordered[mid] < target:
                    lo = mid + 1
                else:
                    hi = mid

            assert lo == bisect_left(
                ordered, target
            )

            search_cases += 1

print(traversal_cases)
print(search_cases)
```

Actual output from the executed experiment:

```plaintext
3280
16400
```

The randomized experiments used Python's `random.Random` with seeds 42, 123 and 999.

These are not identical to the MiniDSA Xorshift32 workloads.

## **15.15 Evidence interpretation**

The executed results establish that the tested Python reference algorithms satisfied their assertions over the tested domain and sampled operation histories.

They do not establish:

- Successful compilation of the proposed C# implementation.
- Correct integration with every previous MiniDSA component.
- Correctness for every possible C# input.
- Correctness under concurrent execution.
- Correctness of financial persistence or transaction recovery.
- Empirical .NET performance characteristics.

The formal proofs establish general properties under their explicitly stated mathematical assumptions. The experiments provide additional implementation evidence within their tested scope.

## **15.16 MiniDSA verification status**

| Engineering deliverable           | Status                |
| --------------------------------- | --------------------- |
| Mathematical correctness proofs   | Completed             |
| Loop invariant derivations        | Completed             |
| Termination proofs                | Completed             |
| Stack and queue refinement proofs | Completed             |
| C# verification infrastructure    | Source provided       |
| C# invariant-aware traversal      | Source provided       |
| C# verified binary search         | Source provided       |
| C# financial transfer model       | Source provided       |
| Counterexample generator          | Source provided       |
| C# software property tests        | Source provided       |
| Python reference experiments      | Executed successfully |
| C# compilation                    | Not executed          |
| Full xUnit regression suite       | Not executed          |
| BenchmarkDotNet measurements      | Not executed          |

**Execution limitation:** I checked the available environment, and the .NET CLI is unavailable. Therefore, the C# source remains an uncompiled additive proposal, consistent with the limitations reported in Lesson 004.

No C# test results or benchmark timings have been fabricated.

# **Section 16 — Engineering summary, references and next lesson**

## **16.1 Master concept summary**

| Concept                    | Essential understanding                                    |
| -------------------------- | ---------------------------------------------------------- |
| Specification              | Defines acceptable algorithm behavior                      |
| Precondition               | Required initial state                                     |
| Postcondition              | Required final state                                       |
| Frame condition            | Defines what must remain unchanged                         |
| Partial correctness        | Correct result if normal termination occurs                |
| Total correctness          | Partial correctness plus termination                       |
| Propositional logic        | Reasoning about Boolean propositions                       |
| Predicate logic            | Reasoning about parameterized properties                   |
| Universal quantification   | Property holds for every domain member                     |
| Existential quantification | Property holds for at least one member                     |
| Induction                  | Establishes properties over arbitrary natural numbers      |
| Strong induction           | Uses all smaller cases                                     |
| Hoare logic                | Formal reasoning about imperative commands                 |
| Weakest precondition       | Weakest sufficient initial condition for total correctness |
| Loop invariant             | Property preserved at loop boundaries                      |
| Loop variant               | Well-founded measure of remaining work                     |
| Data refinement            | Concrete implementation preserves abstract behavior        |
| Safety                     | Forbidden behavior never occurs                            |
| Liveness                   | Required progress eventually occurs                        |
| Counterexample             | Valid case that disproves a claim                          |
| Differential testing       | Comparison with an independent reference                   |
| Metamorphic testing        | Verification of relationships between executions           |

## **16.2 Essential mathematical formula reference**

Total correctness

\\[ Total=Partial+Termination \\]

Hoare triple

\\[ \\{P\\}\ C\ \\{Q\\} \\]

Assignment axiom

\\[ \\{Q[E/x]\\}\ x:=E\ \\{Q\\} \\]

Weakest precondition composition

\\[ wp(C_1;C_2,Q)=wp(C_1,wp(C_2,Q)) \\]

Mathematical induction

\\[ P(0)\land \forall k(P(k)\Rightarrow P(k+1)) \\]

Loop maintenance

\\[ \\{I\land B\\}\ C\ \\{I\\} \\]

Loop exit obligation

\\[ I\land\neg B\Rightarrow Q \\]

Termination variant

\\[ 0\leq V'\<V \\]

Prefix sum invariant

\\[ sum=\sum\_{k=0}^{i-1}A[k] \\]

Binary search midpoint

\\[ mid=lo+\left\lfloor\frac{hi-lo}{2}\right\rfloor \\]

Binary search maximum iterations

\\[ k\_{\max}=\lceil\log_2(n+1)\rceil \\]

Exhaustive finite input count

\\[ N=\frac{3^{m+1}-1}{2} \\]

Financial conservation

\\[ \sum_i Balance_i'=\sum_i Balance_i \\]

## **16.3 Common engineering mistakes**

| Mistake                                                         | Correct engineering principle                              |
| --------------------------------------------------------------- | ---------------------------------------------------------- |
| Testing only the final output                                   | Verify intermediate invariants                             |
| Assuming invariant preservation proves termination              | Establish a decreasing variant                             |
| Assuming every decreasing number proves termination             | Require a well-founded domain                              |
| Using mathematical integers without considering overflow        | Prove machine representability                             |
| Treating passing tests as a universal proof                     | Separate empirical and mathematical evidence               |
| Using a reference with the same algorithm                       | Prefer independent implementations                         |
| Disabling mandatory validation for performance                  | Separate business guards from diagnostics                  |
| Ignoring frame conditions                                       | Specify and verify permitted mutations                     |
| Measuring instrumented execution as ordinary performance        | Separate algorithm and verification costs                  |
| Assuming local financial correctness implies global consistency | Establish atomicity and concurrency guarantees             |
| Checking only successful transfers                              | Verify expected success and failure behavior               |
| Treating conservation as complete financial correctness         | Also verify authorization, uniqueness and accounting rules |

## **16.4 Official and academic references**

### **Mathematical foundations**

| Reference                                                                                                                                                          | Recommended coverage                               |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | -------------------------------------------------- |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)           | Logic, induction, proofs and invariants            |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                         | Algorithm correctness and complexity               |
| [MIT 6.031 — Specifications](https://web.mit.edu/6.031/www/sp21/classes/06-specifications/?utm_source=chatgpt.com)                                                 | Preconditions, postconditions and contracts        |
| [MIT 6.031 — Abstraction Functions and Rep Invariants](https://web.mit.edu/6.031/www/sp21/classes/11-abstraction-functions-rep-invariants/?utm_source=chatgpt.com) | Data refinement                                    |
| [Software Foundations](https://softwarefoundations.cis.upenn.edu/?utm_source=chatgpt.com)                                                                          | Machine-checked proofs and Hoare logic             |
| [Dafny Documentation](https://dafny.org/latest/DafnyRef/DafnyRef?utm_source=chatgpt.com)                                                                           | Automated verification, invariants and termination |

### **C# and software engineering**

| Reference                                                                                                                                                         | Recommended coverage                 |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| [C# checked and unchecked statements](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/checked-and-unchecked?utm_source=chatgpt.com) | Arithmetic correctness               |
| [.NET BigInteger](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.biginteger?utm_source=chatgpt.com)                                                 | Arbitrary-precision arithmetic       |
| [.NET unit testing](https://learn.microsoft.com/en-us/dotnet/core/testing/?utm_source=chatgpt.com)                                                                | Software verification infrastructure |
| [FsCheck](https://fscheck.github.io/FsCheck/?utm_source=chatgpt.com)                                                                                              | Property-based testing for .NET      |
| [xUnit](https://xunit.net/?utm_source=chatgpt.com)                                                                                                                | Deterministic software tests         |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                            | Reproducible performance measurement |
| [TLA+](https://lamport.azurewebsites.net/tla/tla.html?utm_source=chatgpt.com)                                                                                     | State machines, safety and liveness  |

These are established study references; their current revisions were not independently fetched during this lesson.

## **16.5 Recommended textbooks**

**Introduction to Algorithms**

Loop invariants, correctness proofs, algorithm design and mathematical analysis.

**A Discipline of Programming**

Predicate transformers, weakest preconditions and deriving programs from specifications.

**The Science of Programming**

Formal reasoning about imperative programs and systematic correctness derivation.

**How to Prove It**

Mathematical logic, quantifiers, induction and proof construction.

**Specifying Systems**

State-based specifications, temporal logic, safety and liveness in concurrent systems.

## **16.6 MiniDSA cumulative engineering progress**

### **MiniDSA implementation tracker**

17 / 20

Computational models and operation counters

Lesson 002

Deterministic input generation

Lesson 002

Immutable execution traces

Lesson 003

Generic ADT interfaces

Lesson 004

Stack and queue reference implementations

Lesson 004

List, set and map reference implementations

Lesson 004

Representation invariant validators

Lesson 004

Verification context and events

Lesson 005

Loop variant monitor

Lesson 005

Reusable algorithm specifications

Lesson 005

Invariant-aware traversal

Lesson 005

Conditional accumulation

Lesson 005

Verified lower-bound binary search

Lesson 005

Financial conservation model

Lesson 005

Exhaustive counterexample generation

Lesson 005

Property and differential test source

Lesson 005

Executed reference correctness experiments

Lesson 005

Integrated C# compilation

Pending

Complete regression test execution

Pending

Empirical .NET benchmarks

Pending

Source delivery and mathematical design are tracked separately from successful compilation and executed regression testing.

## **16.7 Lesson 005 study progress**

### **Lesson 005 learning tracker**

0 / 22

Formal specifications and computational correctness

Partial and total correctness

Propositional and predicate logic

Quantifiers and logical equivalence

Mathematical and strong induction

Hoare logic and assignment axioms

Weakest preconditions

Frame and exceptional conditions

Loop invariant construction

Initialization, maintenance and exit proofs

Loop variants and well-founded termination

Recursive correctness

Stack and queue data refinement

Invariant-aware C# traversal

Conditional accumulation proofs

Binary search partition invariants

Arithmetic overflow correctness

Safety and liveness

Financial conservation invariants

Counterexample generation

Property-based and differential testing

Verification complexity overhead

Personal study tracking only. No knowledge assessment.

## **16.8 Master roadmap progress**

Lessons delivered

# **5 / 150**

Overall coverage

# **3.33%**

Phase 01

# **62.5%**

001

Introduction to Data Structures, Algorithms & Computational Thinking

002

Problem Specification & Computational Models

003

Pseudocode, Control Flow & Tracing

004

Abstract Data Types & Interface Contracts

005

Algorithm Correctness & Invariants

Progress measures delivered curriculum, not assessed mastery.

# **Next lesson — Lesson 006**

## **Problem Decomposition & Algorithm Design Fundamentals**

Having established formal specifications and correctness reasoning, the natural next step is learning how to derive algorithms systematically from complex requirements.

The following is the proposed continuation of Phase 01.

| Topic                    | Planned coverage                                         |
| ------------------------ | -------------------------------------------------------- |
| Problem decomposition    | Breaking complex requirements into smaller problems      |
| Abstraction              | Selecting relevant state and ignoring irrelevant details |
| Functional decomposition | Designing reusable computational components              |
| Top-down design          | Refining high-level specifications into executable steps |
| Bottom-up design         | Composing verified primitives                            |
| Stepwise refinement      | Transforming specifications into algorithms              |
| State-space modeling     | States, transitions and reachable configurations         |
| Dependency graphs        | Ordering dependent computational tasks                   |
| Algorithm composition    | Preserving correctness across components                 |
| Contract composition     | Connecting preconditions and postconditions              |
| Brute-force design       | Establishing a correct baseline                          |
| Incremental optimization | Improving algorithms without changing semantics          |
| MiniDSA                  | Composable algorithm execution infrastructure            |
| Banking laboratory       | Decomposing transaction-processing workflows             |

## **Reusable Lesson 006 prompt**

Start Lesson 006 — Problem Decomposition & Algorithm Design Fundamentals.\
\
Follow our DSA Engineering Master Roadmap v1.0 and established 16-section learning standard.\
\
Teach me in full technical detail, including problem decomposition, abstraction, functional decomposition, top-down design, bottom-up design, stepwise refinement, state-space modeling, dependency graphs, algorithm composition, contract composition, brute-force reference algorithms, incremental optimization, modular correctness proofs, mathematical derivations, internal architecture, execution diagrams, complexity analysis, worked examples, C# implementations, enterprise banking scenarios and practical laboratories.\
\
Extend MiniDSA from Lesson 005 with reusable composable algorithm components, explicit input/output contracts, deterministic execution pipelines, dependency-aware execution, intermediate state validation, immutable operation traces, property-based software tests, differential testing and reproducible experiments.\
\
Reuse the existing generic ADT interfaces, operation counters, deterministic input generators, immutable trace infrastructure, verification context, loop invariant checks and termination monitors where applicable.\
\
Include an integrated banking transaction-processing laboratory that decomposes input validation, duplicate detection, account lookup, financial calculation, invariant verification and result publication into independently specified components.\
\
Distinguish mathematical proofs, actual executed results and proposed implementation behavior. Preserve existing MiniDSA contracts and clearly report compilation and regression-testing limitations.\
\
Prioritize deep DSA fundamentals before LeetCode problem solving. No knowledge assessment.

&#x20;Copy Lesson 006 promptStart Lesson 006

## **The central principle of Lesson 005**

**Do not merely write an algorithm and hope that it works. Derive it from a specification, establish its invariants, prove its termination and verify its implementation.**

**Specification**

What must be true?

**Precondition**

What assumptions are permitted?

**Invariant**

What must remain true during execution?

**Variant**

Why must execution terminate?

**Postcondition**

Why is the final result correct?

**Implementation**

Does concrete execution preserve the proof assumptions?

**Verification**

What reproducible evidence supports the implementation?

This reasoning framework will remain fundamental throughout the remaining 145 lessons. Whether we implement sorting algorithms, hash tables, balanced trees, graph traversal, dynamic programming or advanced data structures, correctness will be derived from specifications and invariants rather than memorized from existing solutions.
