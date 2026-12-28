Lesson 005 — Algorithm Correctness & Invariants
Phase 01 — Computer Science & Algorithm Fundamentals
01 — Learning objectives and prerequisites
An algorithm is not correct simply because it produces the expected output for several example inputs.

An algorithm is correct when its behavior satisfies its specification for every valid input, under the assumptions of its computational model.

This distinction separates writing code that appears to work from engineering software whose behavior can be mathematically justified.

Consider the following minimum-finding algorithm:
def find_minimum(values):
    minimum = 0

    for value in values:
        if value < minimum:
            minimum = value

    return minimum


For the input:
[-5, 3, -2, 8]


It returns -5, which is correct.

However, for:
[5, 3, 8, 2]


It returns 0, which is incorrect.

The algorithm terminates, compiles or interprets successfully, and passes some inputs. Nevertheless, it violates its specification.

The problem is not its computational complexity. The problem is its correctness.
1.1 Learning objectives
By the end of this lesson, we will have covered the following technical foundations.
Area	Concepts
Formal specifications	Input domains, predicates, preconditions, postconditions
Mathematical logic	Quantifiers, implication, conjunction, negation
Program correctness	Partial correctness, total correctness
Formal verification	Hoare logic, weakest preconditions, frame conditions
Invariants	Loop, representation, class and system invariants
Proof techniques	Mathematical induction, structural induction, contradiction
Termination	Well-ordering, well-founded relations, ranking functions
System properties	Safety, liveness, conservation
Implementation	Standalone C# and Python algorithms
Software validation	Exhaustive testing, differential testing, counterexamples
Enterprise engineering	Banking ledger invariants and atomic state transitions
1.2 Prerequisite knowledge
This lesson builds on the preceding four lessons, particularly:
- Problem specifications and computational models.
- Pseudocode, control flow and execution tracing.
- Abstract Data Types and interface contracts.
- Abstract states, abstraction functions and representation invariants.
We will use elementary set theory, mathematical logic, sequences and basic arithmetic.
1.3 Why correctness matters in enterprise engineering
System	Correctness requirement
Database engine	Committed transactions preserve integrity constraints
B+ tree	Search ordering remains valid after insertion and deletion
Query optimizer	Rewritten queries preserve relational semantics
Distributed database	Replicas obey their consistency contract
Memory allocator	Allocated memory regions do not overlap
Payment system	Funds cannot be created accidentally
Task scheduler	Tasks obey the specified scheduling policy
Authentication system	Unauthorized access is rejected
A highly optimized incorrect algorithm remains incorrect.

Correctness is the foundation upon which performance engineering must be built.
02 — Fundamental concepts and terminology
2.1 What is algorithm correctness?
An algorithm \(A\) is correct with respect to specification \(Spec\) if, for every input in its valid domain, it terminates and produces an output satisfying that specification.

Let:
\[
D=\text{valid input domain}
\]

\[
R(x,y)=\text{required relationship between input and output}
\]

Then total correctness requires:
\[
\forall x\in D:
A(x)\downarrow\land R(x,A(x))
\]

The symbol \(\downarrow\) means that the computation terminates.

Correctness is always relative to a specification.

Without a specification, there is no precise mathematical definition of what constitutes a correct result.
2.2 Correctness verification pipeline
Problem specification

What behavior is required?

Formal contract

Preconditions · Postconditions · Invariants

Algorithm and implementation

Mathematical proof
All valid inputs under the model

Software validation
Actual implementation behavior


Justified correctness claim

Within explicitly stated assumptions


Mathematical proofs and software tests serve complementary purposes.

A proof may establish correctness of the algorithm's mathematical model, while software tests can detect discrepancies between that model and its implementation.
2.3 Preconditions
A precondition is a predicate that must hold before an operation begins for its normal-success contract to apply.

For a minimum-finding algorithm:
\[
P(A)\equiv A\ne null\land |A|>0
\]

The input must be a nonempty sequence.

For binary search:
\[
P(A)\equiv
\forall i,\ 0\le i<|A|-1:
A[i]\le A[i+1]
\]

The sequence must be sorted.

If an algorithm relies on sorted input but receives an unsorted sequence, its normal correctness proof does not apply.

A robust API should also document its behavior when a precondition is violated.
2.4 Postconditions
A postcondition describes what must be true after an operation completes successfully.

For a minimum-finding algorithm returning \(m\):
\[
Q(A,m)\equiv
m\in A
\land
\forall x\in A:m\le x
\]

This requires two independent properties:
Property	Meaning
Membership	The returned minimum is an actual input element
Lower bound	The returned minimum is no greater than any input element
Both properties are necessary.

Returning negative infinity would satisfy the lower-bound property for ordinary integers but violate membership.

Returning the first element would satisfy membership but might violate the lower-bound property.
2.5 Invariants
An invariant is a property that remains true at specified points during a computation or throughout a sequence of valid state transitions.

Common invariant categories:
Invariant	Example
Loop invariant	Current minimum is the minimum of the processed prefix
Representation invariant	Stack count does not exceed capacity
Class invariant	Account balance satisfies its permitted range
Structural invariant	Binary search tree ordering
System invariant	Sum of balances is conserved during internal transfers
Protocol invariant	A consensus term never decreases locally
An invariant need not hold at every individual machine instruction.

For example, a class invariant may temporarily be false during a private, isolated mutation, provided it is restored before the state becomes observable.
2.6 Partial correctness
Partial correctness establishes:
If the precondition holds and the algorithm terminates normally, its postcondition holds.

Formally:
\[
P(s)\land A(s)\downarrow
\Rightarrow Q(A(s))
\]

It does not establish termination.

Consider:
def algorithm():
    while True:
        pass


This algorithm never returns.

A partial-correctness assertion about its normal return value can hold vacuously because no normal return occurs.
2.7 Total correctness
Total correctness requires both:
\[
\boxed{
\text{Total correctness}
=
\text{Partial correctness}
+
\text{Termination}
}
\]

Partial correctness
Termination is not established.

Total correctness
Termination and output correctness established.


2.8 Soundness and completeness
These terms appear frequently in formal verification, logic and algorithm design.

For an algorithm that decides whether an input satisfies property \(P\):

Soundness:
\[
Accept(x)\Rightarrow P(x)
\]

Completeness:
\[
P(x)\Rightarrow Accept(x)
\]

A sound and complete decision algorithm accepts exactly the inputs satisfying the property, assuming it terminates on all relevant inputs.

For example, a duplicate-detection algorithm should:
- Never report a duplicate when none exists.
- Detect a duplicate whenever one exists.
2.9 Determinism versus correctness
A deterministic algorithm produces the same result for the same input and initial state, under a fixed execution model.

Determinism does not imply correctness.

Similarly, nondeterministic or randomized algorithms can be correct.

A minimum-finding algorithm returning an index of a minimum element may have several valid outputs when duplicate minimum values exist.

For:
[5, 2, 7, 2]


Both index 1 and index 3 are valid unless the specification requires the first occurrence.
2.10 Counterexamples
A counterexample is a valid input or execution that violates a claimed property.

To disprove:
\[
\forall x\in D:P(x)
\]

it is sufficient to establish:
\[
\exists x\in D:\neg P(x)
\]

One valid counterexample can disprove a universal correctness claim.

One million successful tests cannot generally prove that claim over an infinite or unexamined input domain.
03 — Mathematical foundations
3.1 Propositional logic
Propositions are statements with truth values.
Symbol	Operation	Meaning
\(\neg P\)	Negation	Not P
\(P\land Q\)	Conjunction	P and Q
\(P\lor Q\)	Disjunction	P or Q
\(P\Rightarrow Q\)	Implication	If P, then Q
\(P\Leftrightarrow Q\)	Equivalence	P if and only if Q
The implication truth table is particularly important in correctness reasoning.
P	Q	\(P\Rightarrow Q\)
True	True	True
True	False	False
False	True	True
False	False	True
An implication is false only when its premise is true and its conclusion is false.

This explains why partial correctness does not automatically imply termination.
3.2 Predicate logic and quantifiers
A predicate is a proposition parameterized by one or more values.
\[
P(x)\equiv x\ge0
\]

Universal quantification:
\[
\forall x\in D:P(x)
\]

Existential quantification:
\[
\exists x\in D:P(x)
\]

For a sequence \(A\), the sortedness predicate is:
\[
Sorted(A)\equiv
\forall i\in[0,n-2]:
A[i]\le A[i+1]
\]

The duplicate predicate is:
\[
HasDuplicate(A)\equiv
\exists i,j:
0\le i<j<n
\land A[i]=A[j]
\]

3.3 Negation of quantified properties
De Morgan's laws extend to quantifiers:
\[
\neg(\forall x:P(x))
\equiv
\exists x:\neg P(x)
\]

\[
\neg(\exists x:P(x))
\equiv
\forall x:\neg P(x)
\]

For a minimum candidate \(m\):
\[
\neg(\forall x\in A:m\le x)
\]

is equivalent to:
\[
\exists x\in A:x<m
\]

Therefore, finding any element smaller than the returned minimum disproves its lower-bound property.
3.4 Program state
A program state is a mapping from variables to values, together with relevant memory and external state.

For the minimum algorithm:
\[
\sigma=(A,n,i,m)
\]

Where:
- \(A\) is the input sequence.
- \(n\) is its length.
- \(i\) is the next index to process.
- \(m\) is the current minimum.
A statement transforms one state into another:
\[
\sigma\xrightarrow{C}\sigma'
\]

A program can therefore be modeled as a sequence of state transitions.
\[
\sigma_0\rightarrow\sigma_1
\rightarrow\cdots\rightarrow\sigma_k
\]

Correctness reasoning establishes properties over these states and transitions.
3.5 Hoare logic
Hoare logic provides a formal system for reasoning about imperative programs.

A Hoare triple is written:
\[
\{P\}\ C\ \{Q\}
\]

Where:
- \(P\) is the precondition.
- \(C\) is a program command.
- \(Q\) is the postcondition.
Under the conventional partial-correctness interpretation, if execution starts in a state satisfying \(P\) and terminates normally, the resulting state satisfies \(Q\).

Example:
\[
\{x=5\}
\quad x:=x+1
\quad\{x=6\}
\]

3.6 Assignment axiom
The assignment rule is:
\[
\{Q[E/x]\}
\quad x:=E
\quad\{Q\}
\]

The expression \(Q[E/x]\) means substituting expression \(E\) for the free occurrences of \(x\) in \(Q\).

Suppose:
x ← x + 3


Desired postcondition:
\[
x\ge10
\]

Substitute \(x+3\) for \(x\):
\[
x+3\ge10
\]

Simplify:
\[
x\ge7
\]

Thus:
\[
\{x\ge7\}
\quad x:=x+3
\quad\{x\ge10\}
\]

This assumes mathematical integer arithmetic. Fixed-width integer overflow requires additional reasoning.
3.7 Sequential composition rule
If:
\[
\{P\}\ C_1\ \{R\}
\]

and:
\[
\{R\}\ C_2\ \{Q\}
\]

then:
\[
\{P\}\ C_1;C_2\ \{Q\}
\]

Example:
x ← x + 2
x ← x × 3


Initial state:
\[
x=4
\]

Intermediate assertion:
\[
x=6
\]

Final assertion:
\[
x=18
\]

The intermediate assertion connects the two correctness proofs.
3.8 Conditional rule
For:
IF B:
    C1
ELSE:
    C2


We must establish:
\[
\{P\land B\}\ C_1\ \{Q\}
\]

and:
\[
\{P\land\neg B\}\ C_2\ \{Q\}
\]

Then:
\[
\{P\}
\quad
IF\ B\ THEN\ C_1\ ELSE\ C_2
\quad
\{Q\}
\]

Both possible branches must satisfy the required postcondition.
3.9 While-loop rule
Let \(I\) be a loop invariant and \(B\) the loop condition.

If:
\[
\{I\land B\}\ C\ \{I\}
\]

then:
\[
\{I\}
\quad WHILE\ B\ DO\ C
\quad
\{I\land\neg B\}
\]

This is a partial-correctness rule.

To establish total correctness, we additionally need a termination argument.
3.10 Rule of consequence
Suppose:
\[
P'\Rightarrow P
\]

\[
\{P\}\ C\ \{Q\}
\]

\[
Q\Rightarrow Q'
\]

Then:
\[
\{P'\}\ C\ \{Q'\}
\]

This allows a stronger precondition or weaker postcondition to be used when composing proofs.
3.11 Weakest preconditions
The weakest precondition \(wp(C,Q)\) describes the largest set of initial states from which command \(C\) is guaranteed to terminate successfully in a state satisfying \(Q\).

For a simple assignment:
\[
wp(x:=E,Q)=Q[E/x]
\]

For sequential commands:
\[
wp(C_1;C_2,Q)
=
wp(C_1,wp(C_2,Q))
\]

Consider:
x ← x + 2
x ← x × 3


Desired postcondition:
\[
x\ge30
\]

Work backward through the second statement:
\[
3x\ge30
\]

\[
x\ge10
\]

Now work backward through the first statement:
\[
x+2\ge10
\]

\[
x\ge8
\]

Therefore:
\[
wp(C,x\ge30)=x\ge8
\]

Weakest liberal preconditions, commonly denoted \(wlp\), concern partial correctness without requiring termination.
3.12 Interactive weakest-precondition derivation
Backward program reasoning
Addition constant: 2
Positive multiplier: 3

Required final lower bound: 30Required postcondition\(x\ge 30\)x ← x × 3
\(x\ge 10\)x ← x + 2
Weakest integer precondition\(x\ge 8\)

Test initial value: 8\(8\rightarrow 10\rightarrow 30\)Postcondition holds

Assumes mathematical integers and a positive multiplier.
3.13 Frame conditions
A frame condition specifies which parts of the state may change and which must remain unchanged.

For a read-only minimum-finding algorithm:
\[
A'=A
\]

The input sequence must remain unchanged.

For an account transfer between accounts \(a\) and \(b\):
\[
\forall k\notin\{a,b\}:
Balance'(k)=Balance(k)
\]

A conservation invariant alone is insufficient. The algorithm must also preserve unrelated account balances.
3.14 Mathematical induction
To prove property \(P(n)\) for every natural number \(n\):

Base case:
\[
P(0)
\]

Inductive step:
\[
\forall k\ge0:
P(k)\Rightarrow P(k+1)
\]

Conclusion:
\[
\forall n\ge0:P(n)
\]

Loop invariant proofs use a similar structure.

The base case establishes the invariant before the first iteration.

The inductive step establishes that each valid iteration preserves it.
3.15 Worked induction proof
Prove:
\[
\sum_{i=1}^{n}i=\frac{n(n+1)}2
\]

Base case \(n=0\):
\[
0=\frac{0(1)}2
\]

Assume:
\[
\sum_{i=1}^{k}i=\frac{k(k+1)}2
\]

Then:
\[
\sum_{i=1}^{k+1}i
=
\frac{k(k+1)}2+(k+1)
\]

\[
=
\frac{(k+1)(k+2)}2
\]

This establishes the formula for \(k+1\).

Therefore, it holds for every natural number \(n\).
3.16 Structural induction
Structural induction proves properties of recursively defined objects, such as trees, lists and expressions.

Consider a binary tree defined as:
\[
Tree=Empty\mid Node(Tree,Value,Tree)
\]

Define its size:
\[
Size(Empty)=0
\]

\[
Size(Node(L,v,R))
=
1+Size(L)+Size(R)
\]

To prove a recursive traversal visits exactly Size(Tree) nodes:
- Base case: an empty tree visits zero nodes.
- Inductive hypothesis: the traversal visits exactly the correct number of nodes in each subtree.
- Inductive step: visiting the left subtree, root and right subtree visits \(Size(L)+1+Size(R)\) nodes.
This assumes a finite, acyclic tree with disjoint subtrees.

Structural induction will become especially important when studying recursive algorithms, trees and graph representations.
3.17 Well-ordering principle
Every nonempty subset of the natural numbers has a least element.

Consequently, an infinite strictly decreasing sequence of natural numbers cannot exist.
\[
v_0>v_1>v_2>\cdots
\]

If every loop iteration strictly decreases a nonnegative integer, the loop cannot continue indefinitely.
3.18 Well-founded relations
A relation \(\prec\) is well-founded if every nonempty subset has a minimal element.

In the usual program-termination setting, this rules out infinite descending chains.

Examples of useful ranking domains include:
Domain	Example ranking
Natural numbers	Remaining elements
Finite sets ordered by strict inclusion	Unprocessed vertices
Lexicographic natural-number tuples	Nested loop progress
Finite tree structures	Remaining subtree size
A termination proof does not necessarily require a single integer counter.

For nested computations, a lexicographic pair may be more natural.
3.19 Ranking functions
A ranking function maps a program state to a well-founded domain.
\[
V:\Sigma\rightarrow\mathbb N
\]

A sufficient termination argument for a loop establishes:
\[
I\land B\Rightarrow V\ge0
\]

and:
\[
V(\sigma')<V(\sigma)
\]

for every completed loop-body transition.

The body itself must also terminate.

For the minimum-finding algorithm:
\[
V=n-i
\]

Each iteration increments \(i\), so:
\[
V'=n-(i+1)=V-1
\]

The remaining work decreases strictly until the loop exits.
3.20 Safety and liveness
Safety describes properties stating that something bad never happens.

Liveness describes properties stating that something desirable eventually happens.
System	Safety	Liveness
Banking ledger	Internal transfers conserve funds	Accepted transfers eventually reach a terminal outcome
Queue	No item is removed from an empty queue successfully	Eligible queued items eventually receive service
Lock manager	Incompatible exclusive ownership is prevented	Waiting transactions eventually progress under stated conditions
Algorithm	No invalid memory access	Computation eventually terminates
Liveness often requires environmental assumptions, such as fair scheduling, available resources or eventual communication.

A system can satisfy safety while making no progress.
04 — Internal architecture and memory layout
For this theory-focused lesson, the relevant architecture is the program state and its transitions, rather than a particular physical data structure.
4.1 Minimum-finding algorithm state
Consider:
A = [8, 3, 6, 2, 5]


The algorithm maintains:
n = 5
i = next unprocessed index
m = minimum of processed prefix


At an intermediate state:
i = 3
m = 3


The input array is not modified.

Only the local variables i and m change.
4.2 Loop invariant as a state predicate
The invariant is:
\[
I(A,i,m)\equiv
1\le i\le n
\land
m\in A[0:i]
\land
\forall j<i:m\le A[j]
\]

Here, \(A[0:i]\) denotes the half-open prefix containing indices \(0\) through \(i-1\).

The invariant captures three independent requirements:
Component	Purpose
Index bounds	Establishes valid processing progress
Membership	Prevents invented minimum values
Lower-bound property	Establishes correctness over processed elements
4.3 Valid and invalid program states
For:
A = [8, 3, 6, 2, 5]


i	m	Valid invariant?	Reason
1	8	Yes	Minimum of [8]
2	3	Yes	Minimum of [8,3]
3	3	Yes	Minimum of [8,3,6]
3	6	No	Processed element 3 is smaller
3	0	No	0 is not in the processed prefix
4	2	Yes	Minimum of [8,3,6,2]
6	2	No	Index exceeds length
An invariant characterizes the valid states at the chosen observation points.
4.4 State-transition architecture
Each transition preserves the invariant while reducing the remaining work.
4.5 Runtime representation considerations
In C#:
int[] values;
int index;
int minimum;


The array contains fixed-width Int32 elements.

In Python:
values: list[int]
index: int
minimum: int


A CPython list stores references to Python objects, and Python integers support arbitrary precision.

These runtime differences affect memory consumption and operation costs.

They do not change the mathematical minimum-finding invariant, provided the input values have a consistent total ordering.
05 — Algorithm mechanics and execution diagrams
5.1 Designing a correct minimum-finding algorithm
Before writing code, establish the specification.

Input: A nonempty, finite sequence of integers.

Output: The smallest integer appearing in the sequence.

Restrictions: The input must not be modified.

Failure behavior: Reject an empty input.

Computational assumption: The input remains stable during execution.

From this specification, we derive the algorithm:
FIND-MINIMUM(A)

    n ← LENGTH(A)

    IF n = 0:
        RAISE InvalidInput

    minimum ← A[0]

    index ← 1

    WHILE index < n:

        IF A[index] < minimum:

            minimum ← A[index]

        index ← index + 1

    RETURN minimum


The important design decision is initializing minimum using an actual element from the input.

This establishes the membership property immediately.
5.2 Control-flow graph
The loop invariant must hold whenever execution reaches the loop-condition evaluation.
5.3 Initialization, maintenance and termination
The standard invariant-proof methodology consists of three correctness obligations and one additional termination obligation.
Initialization

Establish that the invariant holds before the first iteration.
\(P\Rightarrow I_{initial}\)

Maintenance

Show that executing the loop body preserves the invariant.
\(\{I\land B\}\ C\ \{I\}\)

Exit correctness

Combine the invariant with the false loop condition to establish the postcondition.
\(I\land\neg B\Rightarrow Q\)

Termination

Establish that the loop cannot execute indefinitely.
\(0\le V' < V\)


The first three obligations establish partial correctness. The final obligation establishes termination.

Together, they establish total correctness.
5.4 Interactive execution simulator
Minimum-finding invariant simulator
Mixed valuesIndex i1

Minimum m8

Variant n − i4


Loop invariant
Holds

\(m=\min(8)=8\)Next comparison: 3 against 8. Update the minimum.

 PreviousNext iteration Reset

Observe that the minimum can change several times or never change at all.

The invariant holds in either case.

The termination argument depends on the index progressing, not on the minimum decreasing.
06 — Step-by-step worked examples
6.1 Typical mixed input
Consider:
\[
A=\langle8,3,6,2,5\rangle
\]

Initialization:
\[
m=8,\quad i=1,\quad n=5
\]

Iteration	Compared value	Old minimum	New minimum	New i	Variant \(n-i\)
Initial	—	—	8	1	4
1	3	8	3	2	3
2	6	3	3	3	2
3	2	3	2	4	1
4	5	2	2	5	0
Final result:
\[
m=2
\]

Total element comparisons:
\[
n-1=4
\]

Total minimum updates after initialization:
\[
2
\]

6.2 Ascending input
[1, 2, 3, 4, 5]


Processed prefix	Minimum
[1]	1
[1,2]	1
[1,2,3]	1
[1,2,3,4]	1
[1,2,3,4,5]	1
The algorithm performs four comparisons but no minimum updates after initialization.
6.3 Descending input
[5, 4, 3, 2, 1]


Processed prefix	Minimum
[5]	5
[5,4]	4
[5,4,3]	3
[5,4,3,2]	2
[5,4,3,2,1]	1
The algorithm performs four comparisons and four minimum updates.

The comparison count is unchanged, but the number of assignments differs.
6.4 Duplicate minimum values
[7, 2, 5, 2, 9]


The minimum value is 2.

If we also return its index, the specification must define whether the first or last minimum is required.

Using:
if values[i] < values[best_index]:
    best_index = i


preserves the first minimum.

Using:
if values[i] <= values[best_index]:
    best_index = i


preserves the last minimum.
Comparison operator	Returned minimum index
Strictly smaller <	1
Smaller or equal <=	3
Both algorithms return the correct minimum value. They implement different index-selection contracts.
6.5 Single-element input
[42]


Initialization:
\[
m=42,\quad i=1,\quad n=1
\]

The loop condition is immediately false.

The algorithm returns 42 without performing any element comparisons.

The invariant is established during initialization, and the postcondition follows immediately.
6.6 Empty input
[]


There is no minimum element belonging to the empty sequence.

The expression:
\[
\min(\emptyset)
\]

is undefined under our ordinary minimum-element contract.

The implementation must reject the input before attempting to access index zero.

Returning zero would introduce an undocumented result that is not a member of the input.
6.7 Counterexample: incorrect initialization
def incorrect_minimum(values):

    minimum = 0

    for value in values:

        if value < minimum:
            minimum = value

    return minimum


For:
[5, 8, 2]


The trace is:
Processed value	Minimum
Initial	0
5	0
8	0
2	0
The returned value satisfies:
\[
0\le5,\quad0\le8,\quad0\le2
\]

But:
\[
0\notin A
\]

The membership component of the postcondition fails.
6.8 Counterexample: off-by-one boundary
def incorrect_minimum(values):

    minimum = values[0]

    for i in range(1, len(values) - 1):

        if values[i] < minimum:
            minimum = values[i]

    return minimum


For:
[8, 6, 1]


Only index 1 is examined.

The algorithm returns 6 rather than 1.

The invariant may correctly describe the processed prefix, but the algorithm exits before processing the entire input.

This is an example of an incorrect exit condition rather than incorrect maintenance.
6.9 Counterexample: missing progress
def incorrect_minimum(values):

    minimum = values[0]
    i = 1

    while i < len(values):

        if values[i] < minimum:

            minimum = values[i]
            i += 1

    return minimum


For:
[1, 2]


The condition:
2 < 1


is false.

The index never advances.

The state repeats indefinitely:
\[
(i,m)=(1,1)
\]

The ranking function does not decrease.

This algorithm may preserve its loop invariant while violating total correctness.
6.10 Comparing failure categories
Defect	Failed proof obligation
Initialize minimum to zero	Initialization
Incorrect comparison operator	Maintenance
Skip the last element	Exit correctness
Increment only when minimum changes	Termination
Access index zero on empty input	Precondition handling
Modify the input unexpectedly	Frame condition
Return last duplicate when first is required	Tie-breaking postcondition
This classification helps identify where to investigate a correctness defect.
07 — Correctness proofs and invariants
7.1 Formal specification
Let:
\[
A=\langle a_0,a_1,\ldots,a_{n-1}\rangle
\]

with:
\[
n\ge1
\]

Assume the elements belong to a totally ordered domain and the sequence is not modified during execution.

Precondition:
\[
P\equiv n=|A|\land n\ge1
\]

Postcondition:
\[
Q\equiv
m\in A
\land
\forall j\in[0,n-1]:m\le a_j
\]

Frame condition:
\[
A'=A
\]

7.2 Define the loop invariant
At the beginning of each iteration:
\[
I\equiv
1\le i\le n
\land
m\in A[0:i]
\land
\forall j\in[0,i-1]:m\le a_j
\]

Equivalently:
\[
I\equiv
1\le i\le n
\land
m=\min(A[0:i])
\]

The expanded form is useful because it exposes membership and ordering as independent proof obligations.
7.3 Initialization proof
The algorithm initializes:
\[
i=1,\quad m=a_0
\]

Because \(n\ge1\):
\[
1\le i\le n
\]

The processed prefix contains exactly one element:
\[
A[0:1]=\langle a_0\rangle
\]

Therefore:
\[
m=a_0\in A[0:1]
\]

Also:
\[
m\le a_0
\]

because \(m=a_0\).

Thus:
\[
P\Rightarrow I
\]

The invariant holds before the first iteration.
7.4 Maintenance proof
Assume the invariant holds at the start of an iteration and the loop condition is true:
\[
I\land i<n
\]

The algorithm examines \(a_i\).

There are two possible cases.

Case 1 — The new element is smaller than the current minimum
\[
a_i<m
\]

The algorithm assigns:
\[
m'=a_i
\]

From the old invariant:
\[
\forall j<i:m\le a_j
\]

By transitivity:
\[
m'=a_i<m\le a_j
\]

Therefore:
\[
\forall j<i:m'\le a_j
\]

The new minimum also satisfies:
\[
m'\le a_i
\]

because \(m'=a_i\).

Furthermore:
\[
m'\in A[0:i+1]
\]

Hence the new minimum is a member and lower bound of the extended prefix.

Case 2 — The new element is not smaller
\[
a_i\ge m
\]

The algorithm leaves the minimum unchanged:
\[
m'=m
\]

The old invariant guarantees:
\[
\forall j<i:m'\le a_j
\]

The branch condition guarantees:
\[
m'\le a_i
\]

The old minimum remains a member of the extended prefix.

Therefore:
\[
m'=\min(A[0:i+1])
\]

In both cases, the algorithm increments:
\[
i'=i+1
\]

Since \(i<n\):
\[
1\le i'\le n
\]

Consequently:
\[
I(A,i',m')
\]

The invariant is preserved.
7.5 Exit correctness proof
When the loop terminates, its condition is false:
\[
\neg(i<n)
\]

Therefore:
\[
i\ge n
\]

The invariant guarantees:
\[
i\le n
\]

Combining these gives:
\[
i=n
\]

Substitute this into the invariant:
\[
m=\min(A[0:n])
\]

Since:
\[
A[0:n]=A
\]

we obtain:
\[
m=\min(A)
\]

Thus:
\[
I\land\neg B\Rightarrow Q
\]

Partial correctness is established.
7.6 Termination proof
Define the ranking function:
\[
V=n-i
\]

At loop entry:
\[
1\le i\le n
\]

Therefore:
\[
V\ge0
\]

Whenever the loop body executes:
\[
i<n
\]

so:
\[
V>0
\]

After the body:
\[
i'=i+1
\]

Consequently:
\[
V'=n-i'
\]

\[
=n-i-1
\]

\[
=V-1
\]

Thus:
\[
0\le V'<V
\]

Because natural numbers do not admit infinite strictly decreasing chains, the loop must terminate.

The loop body contains only terminating comparisons, assignments and index arithmetic under the stated model.
7.7 Frame-condition proof
The algorithm reads array elements but never assigns to them.

Its mutation set is:
\[
Modifies=\{i,m\}
\]

The input sequence is outside this mutation set.

Therefore:
\[
A'=A
\]

This assumes no concurrent mutation by another execution context.
7.8 Total correctness theorem
We have established:
\[
P\Rightarrow I_{initial}
\]

\[
\{I\land B\}\ C\ \{I\}
\]

\[
I\land\neg B\Rightarrow Q
\]

and:
\[
V\in\mathbb N\land V'<V
\]

Therefore, the minimum-finding algorithm terminates and returns the minimum element for every valid finite input.

This is a mathematical proof of the stated algorithm under the specified assumptions.

It is not merely an inference from test results.
7.9 Proving the first-minimum-index variant
Suppose the algorithm returns index \(b\), rather than the minimum value.

A stronger invariant is required:
\[
0\le b<i\le n
\]

\[
\forall j<i:A[b]\le A[j]
\]

\[
\forall j<b:A[j]>A[b]
\]

The final component establishes that no earlier index contains an equal minimum.

If the algorithm updates \(b\) only when a strictly smaller value is encountered, this property is preserved.

At termination:
\[
b=\min\left(
\arg\min_{0\le j<n}A[j]
\right)
\]

The algorithm returns the earliest occurrence of the minimum.
7.10 Strong versus weak invariants
Consider three candidate invariants:
Invariant	Assessment
\(i\ge0\)	Too weak to establish minimum correctness
\(m\in A[0:i]\)	Establishes membership but not minimality
\(m=\min(A[0:i])\land1\le i\le n\)	Sufficient for the proof
A useful invariant must be:
- Established by initialization.
- Preserved by every valid iteration.
- Strong enough to imply the postcondition when the loop exits.
An invariant that is true but insufficient for the final proof must be strengthened.
7.11 Invariant discovery from the postcondition
A practical derivation technique is to generalize the final postcondition.

Desired final property:
\[
m=\min(A[0:n])
\]

Replace the completed input boundary \(n\) with the progress variable \(i\):
\[
m=\min(A[0:i])
\]

Add the necessary boundary constraints:
\[
1\le i\le n
\]

The resulting invariant expresses partial progress toward the final result.

This technique is widely applicable to searching, counting, accumulation, sorting and partitioning algorithms.
7.12 Recursive minimum and structural induction
Consider a recursively defined nonempty sequence:
\[
Min(\langle x\rangle)=x
\]

\[
Min(\langle x\rangle\mathbin{\|}R)
=
\min(x,Min(R))
\]

where \(R\) is nonempty in the recursive case.

Base case:

A sequence of length one has its only element as its minimum.

Inductive hypothesis:

Assume the recursive call correctly returns the minimum of the shorter sequence \(R\).

Inductive step:

The smaller of \(x\) and \(Min(R)\) is a member of the original sequence and no greater than any element in it.

Termination:

The recursive argument decreases in length by one.

The recursive algorithm is therefore totally correct under a model allowing the required recursion depth.

In actual C# and Python runtimes, finite call-stack limits must also be considered.
08 — Time and space complexity
8.1 Exact comparison count
For an input containing \(n\ge1\) elements:
- Initialization examines the first element.
- Each remaining element is compared once with the current minimum.
Therefore:
\[
C(n)=n-1
\]

This is an exact comparison count, not merely an asymptotic estimate.
8.2 Time complexity
Under the unit-cost RAM model:
\[
T(n)=c_0+c_1(n-1)+c_2u
\]

Where:
- \(c_0\): initialization and final-return cost.
- \(c_1\): per-iteration overhead and comparison cost.
- \(c_2\): additional minimum-update cost.
- \(u\): number of successful minimum updates.
Since:
\[
0\le u\le n-1
\]

we obtain:
\[
T(n)=\Theta(n)
\]

Input distribution	Comparisons	Minimum updates
Ascending	\(n-1\)	0
Descending	\(n-1\)	\(n-1\)
All equal	\(n-1\)	0
Arbitrary	\(n-1\)	Between 0 and \(n-1\)
Best-case and worst-case time complexity are both linear.
8.3 Expected number of minimum updates
Assume the input consists of \(n\) distinct values arranged in a uniformly random permutation.

The probability that the \(k\)-th element is smaller than every preceding element is:
\[
Pr(Update_k)=\frac1k
\]

Define an indicator variable:
\[
X_k=
\begin{cases}
1,&\text{if element }k\text{ establishes a new minimum}\\
0,&\text{otherwise}
\end{cases}
\]

The expected number of updates after initialization is:
\[
E[U_n]
=
\sum_{k=2}^{n}E[X_k]
\]

By linearity of expectation:
\[
E[U_n]
=
\sum_{k=2}^{n}\frac1k
\]

Therefore:
\[
E[U_n]=H_n-1
\]

Where \(H_n\) is the \(n\)-th harmonic number.

Using:
\[
H_n\approx\ln n+\gamma
\]

we obtain:
\[
E[U_n]\approx\ln n+\gamma-1
\]

where:
\[
\gamma\approx0.57721566
\]

Element comparisonsExpected minimum updates

03K6K9K12K101001,00010,000













For 10,000 distinct randomly ordered elements:
\[
C(n)=9,999
\]

But:
\[
E[U_n]\approx8.788
\]

The algorithm must still examine every element, even though the minimum is expected to change relatively few times.
8.4 Lower-bound proof
Can a general comparison-based algorithm find the minimum using fewer than \(n-1\) comparisons in the worst case?

No.

Initially, all \(n\) elements are potential minimum candidates.

A comparison between two distinct elements can eliminate at most one candidate: the larger element.

To identify a unique minimum among \(n\) distinct elements, the algorithm must eliminate \(n-1\) candidates.

Therefore:
\[
C(n)\ge n-1
\]

Our algorithm achieves:
\[
C(n)=n-1
\]

It is comparison-optimal for the general minimum-finding problem.
8.5 Auxiliary space complexity
The iterative implementation stores a constant number of local variables:
n
i
minimum


Therefore:
\[
S_{aux}(n)=\Theta(1)
\]

The input itself requires storage proportional to its length.
\[
S_{input}(n)=\Theta(n)
\]

For the recursive implementation using indices rather than copied slices:
\[
S_{aux}(n)=\Theta(n)
\]

because of the recursive call stack.
8.6 Complexity of executable invariant checking
Suppose we validate the complete invariant at every iteration by scanning the processed prefix.

At iteration \(i\), verification requires:
\[
\Theta(i)
\]

work.

Total verification work:
\[
W(n)=\sum_{i=1}^{n}i
\]

\[
W(n)=\frac{n(n+1)}2
\]

Therefore:
\[
T_{checked}(n)=\Theta(n^2)
\]

Cost of repeatedly checking a full invariant
Input length1,000

Algorithm element comparisons999

Full-prefix lower-bound checks500,500


Analytical operation counts. Membership checks, temporary allocations and interpreter overhead are additional costs.
This illustrates an important distinction between proving an invariant mathematically and evaluating it repeatedly at runtime.

The proof does not add runtime complexity to the algorithm.

A full executable invariant checker can.
8.7 Bit complexity considerations
For C# int, comparison is a fixed-width operation.

For Python integers, comparison may require inspecting multiple internal digits when values are sufficiently large.

If the maximum integer bit length is \(b\), a conservative worst-case bound for the comparison work is:
\[
O(nb)
\]

rather than assuming every arbitrary-precision comparison is constant time.

Similarly, index arithmetic may have nonconstant bit cost in an unbounded theoretical model.

The conventional linear-time result assumes unit-cost operations over the relevant machine-word values.
09 — Implementation from scratch in C#
We will implement the minimum-finding algorithm, an executable invariant checker, a first-minimum-index algorithm and deterministic software validation.

The implementation is standalone and does not depend on any previous lesson's code.
9.1 Interface contract
public static int FindMinimum(
    ReadOnlySpan<int> values);


Contract	Requirement
Input	Read-only sequence of Int32 values
Empty input	Throw ArgumentException
Output	Minimum value appearing in the sequence
Duplicate values	Supported
Negative values	Supported
Integer boundaries	Supported
Input mutation	Not performed
Time complexity	\(O(n)\)
Auxiliary space	\(O(1)\)
ReadOnlySpan<int> provides a read-only view over contiguous elements.

It prevents mutation through that view, but does not guarantee that another reference or thread cannot modify the underlying storage.
9.2 Complete algorithm implementation
using System;

public static class MinimumAlgorithms
{
    public static int FindMinimum(
        ReadOnlySpan<int> values)
    {
        if (values.IsEmpty)
        {
            throw new ArgumentException(
                "Input must not be empty.",
                nameof(values));
        }

        int minimum = values[0];

        for (int i = 1; i < values.Length; i++)
        {
            if (values[i] < minimum)
            {
                minimum = values[i];
            }
        }

        return minimum;
    }

    public static int FindFirstMinimumIndex(
        ReadOnlySpan<int> values)
    {
        if (values.IsEmpty)
        {
            throw new ArgumentException(
                "Input must not be empty.",
                nameof(values));
        }

        int bestIndex = 0;

        for (int i = 1; i < values.Length; i++)
        {
            if (values[i] < values[bestIndex])
            {
                bestIndex = i;
            }
        }

        return bestIndex;
    }
}


Neither algorithm uses LINQ or an equivalent standard-library minimum operation.

The core comparison and state-transition logic is implemented explicitly.
9.3 Executable invariant verification
A complete invariant checker must validate:
1. The processed-prefix boundary.
2. Membership of the current minimum.
3. The lower-bound property.
public static class InvariantVerifier
{
    public static void VerifyMinimumInvariant(
        ReadOnlySpan<int> values,
        int processed,
        int minimum)
    {
        if (processed < 1 ||
            processed > values.Length)
        {
            throw new InvalidOperationException(
                "Processed boundary is invalid.");
        }

        bool foundMinimum = false;

        for (int i = 0; i < processed; i++)
        {
            if (values[i] == minimum)
            {
                foundMinimum = true;
            }

            if (values[i] < minimum)
            {
                throw new InvalidOperationException(
                    "Lower-bound invariant violated.");
            }
        }

        if (!foundMinimum)
        {
            throw new InvalidOperationException(
                "Membership invariant violated.");
        }
    }
}


This checker is independent of the main algorithm's minimum-update decision.

It verifies the entire processed prefix.
9.4 Instrumented algorithm
public static class VerifiedMinimum
{
    public static int FindMinimum(
        ReadOnlySpan<int> values)
    {
        if (values.IsEmpty)
        {
            throw new ArgumentException(
                "Input must not be empty.",
                nameof(values));
        }

        int n = values.Length;
        int i = 1;
        int minimum = values[0];

        InvariantVerifier.VerifyMinimumInvariant(
            values,
            i,
            minimum);

        while (i < n)
        {
            int previousVariant = n - i;

            if (values[i] < minimum)
            {
                minimum = values[i];
            }

            i++;

            int currentVariant = n - i;

            if (currentVariant < 0 ||
                currentVariant >= previousVariant)
            {
                throw new InvalidOperationException(
                    "Termination variant did not decrease.");
            }

            InvariantVerifier.VerifyMinimumInvariant(
                values,
                i,
                minimum);
        }

        return minimum;
    }
}


This version verifies both the loop invariant and the ranking-function decrease.

Its runtime complexity is quadratic because it rescans the entire processed prefix after each iteration.
9.5 Instrumentation architecture
Production algorithm
Linear scan\(\Theta(n)\)

Instrumented algorithm
Linear scan + prefix verification\(\Theta(n^2)\)


Same functional specification

Return an actual minimum element.


Instrumentation changes the cost of the implementation, not its intended functional contract.
9.6 Deterministic software tests
using System;
using System.Linq;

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

    private static void CheckMinimum(
        int[] input,
        int expected)
    {
        int[] original = (int[])input.Clone();

        int actual =
            MinimumAlgorithms.FindMinimum(input);

        int verified =
            VerifiedMinimum.FindMinimum(input);

        Require(
            actual == expected,
            "Incorrect minimum.");

        Require(
            verified == expected,
            "Verified algorithm returned wrong result.");

        Require(
            input.SequenceEqual(original),
            "Input was modified.");
    }

    private static void CheckEmptyInput()
    {
        try
        {
            MinimumAlgorithms.FindMinimum(
                Array.Empty<int>());
        }
        catch (ArgumentException)
        {
            return;
        }

        throw new Exception(
            "Expected ArgumentException.");
    }

    public static void Main()
    {
        CheckMinimum(
            new[] { 8, 3, 6, 2, 5 },
            2);

        CheckMinimum(
            new[] { 1, 2, 3, 4 },
            1);

        CheckMinimum(
            new[] { 4, 3, 2, 1 },
            1);

        CheckMinimum(
            new[] { 7, 7, 7 },
            7);

        CheckMinimum(
            new[] { -5, -9, -2 },
            -9);

        CheckMinimum(
            new[] { 42 },
            42);

        CheckMinimum(
            new[] { int.MaxValue, int.MinValue },
            int.MinValue);

        CheckEmptyInput();

        int firstMinimumIndex =
            MinimumAlgorithms.FindFirstMinimumIndex(
                new[] { 7, 2, 5, 2, 9 });

        Require(
            firstMinimumIndex == 1,
            "Incorrect duplicate tie-breaking.");

        Console.WriteLine(
            "Deterministic software checks passed.");
    }
}


LINQ is used only to verify that the input remains unchanged, not to implement the core algorithm.
9.7 Exhaustive small-state validation
For small finite domains, we can enumerate every possible input.

Choose:
\[
D=\{-2,-1,0,1,2\}
\]

For arrays of length \(k\), there are:
\[
|D|^k=5^k
\]

possible arrays.

The following C# implementation generates them recursively.
public static class ExhaustiveValidator
{
    public static long Run(int maxLength)
    {
        long checkedInputs = 0;

        int[] domain = { -2, -1, 0, 1, 2 };

        for (int length = 1;
             length <= maxLength;
             length++)
        {
            int[] values = new int[length];

            Enumerate(
                values,
                domain,
                0,
                ref checkedInputs);
        }

        return checkedInputs;
    }

    private static void Enumerate(
        int[] values,
        int[] domain,
        int position,
        ref long checkedInputs)
    {
        if (position == values.Length)
        {
            int expected = values.Min();

            int actual =
                MinimumAlgorithms.FindMinimum(values);

            int verified =
                VerifiedMinimum.FindMinimum(values);

            if (actual != expected ||
                verified != expected)
            {
                throw new Exception(
                    "Exhaustive validation failed.");
            }

            checkedInputs++;

            return;
        }

        foreach (int value in domain)
        {
            values[position] = value;

            Enumerate(
                values,
                domain,
                position + 1,
                ref checkedInputs);
        }
    }
}


Add this invocation to Main():
long count = ExhaustiveValidator.Run(7);

Console.WriteLine(
    $"Exhaustively checked {count:N0} inputs.");


Expected number of inputs:
\[
N=\sum_{k=1}^{7}5^k
\]

\[
N=\frac{5^8-5}{4}
\]

\[
N=97,655
\]

9.8 Running the standalone C# implementation
Create a local console application:
dotnet new console -n AlgorithmCorrectness
cd AlgorithmCorrectness


Combine the classes into Program.cs, placing the using directives at the top of the file.

Then execute:
dotnet run -c Release


Expected output:
Deterministic software checks passed.
Exhaustively checked 97,655 inputs.


Execution status: The .NET SDK is not installed in the available execution environment. The C# implementation is supplied but has not been compiled or executed here. Its output is expected rather than measured.
10 — Implementation from scratch in Python
10.1 Minimum-finding implementation
from collections.abc import Sequence


def find_minimum(values: Sequence[int]) -> int:

    if not values:
        raise ValueError(
            "Input must not be empty"
        )

    minimum = values[0]

    for i in range(1, len(values)):

        if values[i] < minimum:

            minimum = values[i]

    return minimum


The implementation assumes an ordinary stable sequence of integers with constant-time indexing, such as a list or tuple.

A custom Sequence implementation could have different indexing complexity.
10.2 First-minimum-index implementation
def find_first_minimum_index(
    values: Sequence[int]
) -> int:

    if not values:
        raise ValueError(
            "Input must not be empty"
        )

    best_index = 0

    for i in range(1, len(values)):

        if values[i] < values[best_index]:

            best_index = i

    return best_index


Example:
values = [7, 2, 5, 2, 9]

index = find_first_minimum_index(values)

print(index)
print(values[index])


Expected output:
1
2


10.3 Executable invariant checker
def verify_minimum_invariant(
    values: Sequence[int],
    processed: int,
    minimum: int
) -> None:

    assert 1 <= processed <= len(values), (
        "Invalid processed boundary"
    )

    assert minimum in values[:processed], (
        "Membership invariant violated"
    )

    assert all(
        minimum <= values[j]
        for j in range(processed)
    ), (
        "Lower-bound invariant violated"
    )


The membership check and the lower-bound check correspond directly to the mathematical invariant.

The slice:
values[:processed]


creates a temporary copy for ordinary lists and tuples in general, contributing additional allocation overhead.
10.4 Instrumented minimum algorithm
def find_minimum_verified(
    values: Sequence[int]
) -> int:

    if not values:
        raise ValueError(
            "Input must not be empty"
        )

    n = len(values)

    minimum = values[0]

    i = 1

    while True:

        verify_minimum_invariant(
            values,
            i,
            minimum
        )

        if i == n:

            return minimum

        previous_variant = n - i

        if values[i] < minimum:

            minimum = values[i]

        i += 1

        current_variant = n - i

        assert (
            0 <= current_variant
            < previous_variant
        ), "Termination variant violated"


This version checks:
- Initialization.
- Maintenance.
- Valid processed boundaries.
- Membership.
- The lower-bound property.
- Strict decrease of the ranking function.
10.5 Assertions versus production validation
Python assertions can be removed when running with optimization enabled:
python -O program.py


Therefore:
assert balance >= 0


should not be the only mechanism enforcing a critical production banking rule.

Use explicit validation for mandatory business constraints:
if balance < 0:

    raise ValueError(
        "Balance cannot be negative"
    )


Assertions are particularly useful for development-time verification of assumptions and internal invariants.

Mandatory security, financial and integrity checks should not disappear when optimization settings change.
10.6 Deterministic software validation
def run_deterministic_tests() -> None:

    cases = [
        ([8, 3, 6, 2, 5], 2),
        ([1, 2, 3, 4], 1),
        ([4, 3, 2, 1], 1),
        ([7, 7, 7], 7),
        ([-5, -9, -2], -9),
        ([42], 42),
        ([10**100, -(10**100)], -(10**100))
    ]

    for values, expected in cases:

        original = values.copy()

        assert find_minimum(values) == expected

        assert (
            find_minimum_verified(values)
            == expected
        )

        assert values == original

    assert find_first_minimum_index(
        [7, 2, 5, 2, 9]
    ) == 1

    try:

        find_minimum([])

    except ValueError:

        pass

    else:

        raise AssertionError(
            "Expected ValueError"
        )

    print("Deterministic checks passed")


10.7 Exhaustive testing
from itertools import product


def exhaustive_validation(
    max_length: int = 7
) -> int:

    domain = (-2, -1, 0, 1, 2)

    checked = 0

    for length in range(1, max_length + 1):

        for values in product(
            domain,
            repeat=length
        ):

            expected = min(values)

            actual = find_minimum(values)

            verified = find_minimum_verified(
                values
            )

            assert actual == expected

            assert verified == expected

            checked += 1

    return checked


The standard-library min() function serves as an independent reference oracle.

It is not used to implement the custom algorithm.
10.8 Randomized differential testing
import random


def randomized_validation(
    trials: int = 1000,
    seed: int = 42
) -> None:

    rng = random.Random(seed)

    for _ in range(trials):

        length = rng.randint(1, 100)

        values = [
            rng.randint(-10000, 10000)
            for _ in range(length)
        ]

        expected = min(values)

        actual = find_minimum(values)

        assert actual == expected


Using a deterministic seed makes the generated test sequence reproducible under the corresponding runtime and random-generation behavior.
10.9 Actual Python execution results
I executed the core minimum scan, a full-prefix invariant-checking variant and differential validation in the available Python environment.
Exhaustive input cases97,655
All passed

Randomized input cases1,000
All passed


Validation	Actual result
Exhaustive domain	Integers from −2 through 2
Exhaustive lengths	1 through 7
Basic algorithm versus min()	97,655 passed
Prefix-checked algorithm versus min()	97,655 passed
Randomized basic algorithm validation	1,000 passed
Random seed	42
Python runtime	3.13.5
Architecture	x86-64
The executed checked variant validated the prefix invariant at every iteration. The expanded diagnostic implementation shown above additionally checks the termination variant explicitly; that exact expanded listing was not separately executed.

The first-minimum-index and deterministic test harness listings are also supplied without claiming separate execution.
10.10 Exhaustive coverage growth
Maximum length	Cumulative input cases
1	5
2	30
3	155
4	780
5	3,905
6	19,530
7	97,655
8	488,280
9	2,441,405
10	12,207,030
03.5M7M10.5M14M12345678910













Exhaustive testing is powerful for small domains, but the state space grows exponentially.

Mathematical proofs avoid the need to enumerate every possible input.
11 — Standard library and source-code investigation
11.1 Standard-library minimum operations
C#:
using System.Linq;

int[] values = { 8, 3, 6, 2, 5 };

int minimum = values.Min();


Python:
values = [8, 3, 6, 2, 5]

minimum = min(values)


Both return 2 for this input.

In production software, standard-library operations are generally preferable when their contracts match the requirements.

Our custom implementations exist to study their algorithmic and mathematical foundations.
11.2 Comparing API contracts
Behavior	Custom C# algorithm	LINQ Min() for integers	Python min()
Nonempty integers	Minimum	Minimum	Minimum
Empty input	ArgumentException	InvalidOperationException	ValueError without default
Input mutation	No	No intrinsic mutation	No intrinsic mutation
Custom comparison key	Not supported	Available through relevant overloads or related APIs	Supported
Streaming iterable	Not supported	Supported	Supported
First minimum object	Value only	Use appropriate API	First encountered minimal item
Standard-library behavior can be more general than our intentionally narrow integer-sequence contract.
11.3 Python's default-value contract
Python supports:
minimum = min([], default=0)


This returns 0.

The operation now implements a different specification:
\[
Result(A,d)=
\begin{cases}
d,&A=\emptyset\\
\min(A),&A\ne\emptyset
\end{cases}
\]

The membership property is conditional on the input being nonempty.

This is an example of how an API extension changes its formal postcondition.
11.4 Comparison keys
payments = [
    {"id": "P1001", "amount": 500},
    {"id": "P1002", "amount": 200},
    {"id": "P1003", "amount": 800}
]

result = min(
    payments,
    key=lambda p: p["amount"]
)


The result is the original payment object whose comparison key is minimal.

The generalized postcondition becomes:
\[
r\in A
\land
\forall x\in A:
Key(r)\le Key(x)
\]

Correctness now depends on assumptions about the key function.

For example, a key function that changes its output unpredictably between calls may invalidate ordinary ordering assumptions.
11.5 Floating-point NaN and ordering assumptions
Our minimum proof assumes a total ordering.

IEEE floating-point NaN complicates this assumption.
nan = float("nan")

print(nan < 5)
print(nan > 5)
print(nan == nan)


Expected output:
False
False
False


Consequently, the logical implication:
\[
\neg(a<b)\Rightarrow a\ge b
\]

does not generally hold when NaN is involved.

The maintenance proof used this implication.

A floating-point minimum algorithm must therefore specify a NaN policy, such as rejection, propagation or ignoring NaN values.
11.6 Runtime source investigation targets
Runtime	Relevant source
CPython	Python/bltinmodule.c
.NET	System.Linq/src/System/Linq/Min.cs
.NET	System.Private.CoreLib span and comparison implementations
Reference source links:
- CPython 3.13.5 — built-in functions
- .NET 10 — LINQ minimum implementation
- Python built-in functions
- .NET Enumerable.Min documentation
These are source-investigation targets. I have not retrieved and inspected the pinned source files during this lesson, so no claims about their exact internal optimization paths are presented as verified source findings.
12 — Performance benchmarking and optimization
12.1 Benchmark objective
Compare three implementations of the same minimum-value operation:
Implementation	Expected complexity
Custom iterative minimum	\(O(n)\)
Minimum with full-prefix invariant checks	\(O(n^2)\)
Python built-in min()	\(O(n)\) for ordinary integer lists
The purpose is to demonstrate the practical cost of repeatedly evaluating a mathematical invariant.
12.2 Reproducible benchmark harness
import random
import statistics
import time


def benchmark(function, values):

    function(values)

    samples = []

    for _ in range(5):

        start = time.perf_counter_ns()

        function(values)

        elapsed = (
            time.perf_counter_ns() - start
        )

        samples.append(
            elapsed / 1_000_000
        )

    return {
        "median_ms": statistics.median(samples),
        "samples_ms": samples
    }


rng = random.Random(42)

# Reproduce the RNG advancement used
# by the preceding randomized validation.
for _ in range(1000):

    length = rng.randint(1, 100)

    for _ in range(length):

        rng.randint(-10000, 10000)


for n in (100, 1000, 5000):

    values = [
        rng.randrange(100000)
        for _ in range(n)
    ]

    for function in (
        find_minimum,
        find_minimum_verified,
        min
    ):

        result = benchmark(
            function,
            values
        )

        print(
            n,
            function.__name__,
            result
        )


The actual benchmark used the equivalent prefix-checked core with inline assertions, rather than the expanded diagnostic function and explicit ranking check shown in Section 10.

The expanded harness can be used to investigate the additional diagnostic overhead separately.
12.3 Actual benchmark environment
Parameter	Configuration
Runtime	CPython 3.13.5
Architecture	x86-64
Processor reported by host	AMD EPYC 9V74
Input	Random integers from 0 through 99,999
Input sizes	100, 1,000, 5,000
Seed	42
Warmup	One invocation per implementation and size
Measured repetitions	Five
Timer	time.perf_counter_ns()
Timing scope	Minimum operation, excluding input generation
Allocation profiling	Not performed
12.4 Actual measured results
All values are median execution times in milliseconds.
Elements	Custom scan	Prefix-checked scan	Built-in min()
100	0.0025	0.1808	0.0010
1,000	0.0233	15.9176	0.0085
5,000	0.1192	404.2583	0.0397
Measured runtime at 5,000 elements
Built-in min()

0.0397 ms

Custom scan

0.1192 ms

Prefix-checked scan

404.2583 ms

Logarithmic bar lengths are used to make the large runtime differences visible.
12.5 Raw benchmark samples
All samples are in milliseconds.
Elements	Implementation	Five measured samples
100	Custom	0.0036, 0.0030, 0.0025, 0.0024, 0.0023
100	Checked	0.1807, 0.1804, 0.1808, 0.1812, 0.1963
100	Built-in	0.0011, 0.0010, 0.0010, 0.0011, 0.0010
1,000	Custom	0.0239, 0.0236, 0.0233, 0.0233, 0.0233
1,000	Checked	15.9176, 15.8860, 15.9089, 16.0346, 16.0753
1,000	Built-in	0.0086, 0.0086, 0.0085, 0.0083, 0.0081
5,000	Custom	0.1195, 0.1449, 0.1192, 0.1181, 0.1185
5,000	Checked	401.2286, 406.4155, 403.6074, 404.2583, 408.5390
5,000	Built-in	0.0406, 0.0403, 0.0397, 0.0397, 0.0397
12.6 Measured scaling behavior
From 1,000 to 5,000 elements, the input size increases by a factor of five.

For the custom scan:
\[
\frac{0.1192}{0.0233}\approx5.12
\]

For the prefix-checked scan:
\[
\frac{404.2583}{15.9176}\approx25.40
\]

The theoretical growth factors are:
\[
\frac{5n}{n}=5
\]

and:
\[
\frac{(5n)^2}{n^2}=25
\]

Linear scan measured growth5.12×
Theoretical growth: 5×

Checked scan measured growth25.40×
Theoretical growth: 25×


The observed scaling is consistent with the mathematical complexity analysis.

It does not independently prove the asymptotic bounds.
12.7 Invariant-checking optimization
Full invariant verification is not the only validation strategy.
Strategy	Runtime cost	Limitation
Full prefix check every iteration	\(O(n^2)\)	Expensive
Final postcondition check	\(O(n)\)	Does not identify the first invalid intermediate state
Check local transition properties	\(O(n)\) total	Relies on the inductive argument and previous state validity
Sample selected iterations	Depends on sampling	May miss violations
Mathematical proof	No algorithm runtime overhead	Requires accurate model and implementation correspondence
Static formal verification	Tool-dependent	Requires specifications and supported verification model
A local transition check can establish that:
\[
m'=\min(m,A[i])
\]

\[
i'=i+1
\]

This is constant work per iteration.

If initialization is correct and every transition satisfies these properties, induction establishes the full prefix invariant.
12.8 Benchmark limitations
The recorded results are real measurements, but they are not universal performance guarantees.

The experiment used only five samples per workload, one warmup, a shared execution environment and one input distribution per size.

CPU affinity, garbage collection, allocation volume, cache misses and hardware counters were not independently controlled or measured.

A production-grade benchmark should additionally use repeated batches, more warmup, multiple input distributions and runtime-specific profiling.
13 — Problem-solving patterns and algorithm selection
13.1 The processed-prefix pattern
The minimum algorithm is an instance of a general pattern:
Initialize summary state

FOR each unprocessed element:

    Update summary state

RETURN summary state


The invariant describes the summary of the processed prefix.
Algorithm	Prefix invariant
Minimum	\(m=\min(A[0:i])\)
Maximum	\(m=\max(A[0:i])\)
Sum	\(s=\sum_{j<i}A[j]\)
Count	Number of matching elements in prefix
Linear search	No match in the examined prefix, until found
Duplicate detection	Set represents previously examined elements
This is one of the most reusable invariant-discovery patterns in algorithm engineering.
13.2 Accumulator pattern
Consider summation:
def sum_values(values):

    total = 0

    for value in values:

        total += value

    return total


Invariant:
\[
total=\sum_{j=0}^{i-1}A[j]
\]

Initialization:
\[
total=0
\]

The sum of an empty prefix is zero.

Maintenance:
\[
total'=total+A[i]
\]

Termination:
\[
i=n
\]

Therefore:
\[
total=\sum_{j=0}^{n-1}A[j]
\]

Unlike minimum, summation has a natural identity element.

This explains why zero is a correct initial accumulator for summation but not for minimum over arbitrary integers.
13.3 Identity elements and initialization
Operation	Identity element
Addition	0
Multiplication	1
Boolean conjunction	True
Boolean disjunction	False
Set union	Empty set
Minimum over extended real numbers	Positive infinity
Maximum over extended real numbers	Negative infinity
The identity must belong to the chosen mathematical model.

For an ordinary integer minimum API requiring an actual input element, initializing from the first element is simpler and avoids introducing a sentinel that might escape on empty input.
13.4 Search-space invariant pattern
Binary search uses a different kind of invariant.

Instead of maintaining a summary of the processed prefix, it maintains a candidate interval.

For a sorted array and target \(x\):
\[
x\in A
\Rightarrow
x\in A[low:high+1]
\]

The invariant states that if the target exists, it remains inside the candidate interval.

The termination variant can be:
\[
V=high-low+1
\]

Each iteration eliminates a portion of the candidate interval.

The diagram illustrates narrowing the search interval for target 23.

Binary search correctness and boundary conventions will be investigated more deeply in the searching lessons.
13.5 Partition invariant pattern
A partitioning algorithm may maintain several logical regions:

Possible invariant:
\[
\forall i<L:A[i]<pivot
\]

\[
\forall i\ge R:A[i]\ge pivot
\]

The unclassified region shrinks until every element belongs to a classified region.

A complete proof must also establish preservation of the original multiset of elements.

Ordering alone is insufficient: an algorithm that replaces every element with a convenient value could satisfy the ordering property while corrupting the input.
13.6 Conservation invariant pattern
Conservation invariants describe quantities that must remain unchanged during valid state transitions.

Examples:
System	Conserved quantity
In-place sorting	Multiset of input elements
Queue transfer	Items across source and destination
Internal funds transfer	Total balance
Resource allocator	Allocated plus available capacity
Inventory movement	Total stock across relevant locations
For a sorting algorithm:
\[
Multiset(A')=Multiset(A)
\]

For an internal funds transfer:
\[
\sum_i Balance'_i=\sum_i Balance_i
\]

These invariants help detect corruption that may not be visible from local output checks.
13.7 Lexicographic termination
Consider nested loops:
i = 0
j = 0

while i < n:

    if j < m:

        j += 1

    else:

        i += 1

        j = 0


Assume \(n,m\ge0\).

A single ranking function based only on j fails because j periodically resets.

Instead, define:
\[
V=(n-i,m-j)
\]

using lexicographic ordering.

During an inner iteration:
\[
n-i=\text{unchanged}
\]

\[
m-j' < m-j
\]

During an outer transition:
\[
n-i'<n-i
\]

The first component decreases even though the second component increases.

The lexicographic pair decreases strictly during every iteration.

This establishes termination.
13.8 Selecting a proof technique
Algorithm structure	Appropriate proof approach
Linear scan	Prefix invariant
Nested loops	Multiple invariants and lexicographic variants
Recursive algorithm	Mathematical or structural induction
Binary search	Candidate-region invariant
Sorting	Ordering and permutation invariants
Greedy algorithm	Exchange argument or stays-ahead proof
Dynamic programming	Induction over dependency order
Graph traversal	Reachability and frontier invariants
Concurrent object	State invariants and linearizability reasoning
Distributed protocol	Inductive safety and conditional liveness proofs
Later phases will develop these techniques in detail.
14 — Guided LeetCode solutions
No LeetCode assignments or platform problems are included in this lesson.

The focus remains on foundational engineering knowledge: deriving formal specifications, constructing invariants, proving termination and validating standalone implementations.
15 — Practical engineering laboratories and applications
Laboratory 1 — Counterexample construction and boundary-error injection
The objective is to demonstrate how software validation can expose defects in an algorithm's proof obligations.

Consider three intentionally incorrect algorithms.
def mutant_zero_initialization(values):

    minimum = 0

    for value in values:

        if value < minimum:

            minimum = value

    return minimum


def mutant_skip_last(values):

    minimum = values[0]

    for i in range(1, len(values) - 1):

        if values[i] < minimum:

            minimum = values[i]

    return minimum


def mutant_wrong_comparison(values):

    minimum = values[0]

    for i in range(1, len(values)):

        if values[i] > minimum:

            minimum = values[i]

    return minimum


We can systematically search for a counterexample using exhaustive enumeration.
from itertools import product


def find_counterexample(
    algorithm,
    max_length=3
):

    domain = (-2, -1, 0, 1, 2)

    for length in range(1, max_length + 1):

        for values in product(
            domain,
            repeat=length
        ):

            expected = min(values)

            actual = algorithm(values)

            if actual != expected:

                return {
                    "input": values,
                    "expected": expected,
                    "actual": actual
                }

    return None


Usage:
for algorithm in (
    mutant_zero_initialization,
    mutant_skip_last,
    mutant_wrong_comparison
):

    print(
        algorithm.__name__,
        find_counterexample(algorithm)
    )


Actual counterexample-search results
I executed an equivalent exhaustive search using the three mutant behaviors.
Defect	First counterexample	Expected	Actual
Zero initialization	[1]	1	0
Skip last element	[-1,-2]	−2	−1
Reversed comparison	[-2,-1]	−2	−1
These are shortest-length counterexamples under the selected enumeration order.
Why counterexample minimization matters
Large failing input[8, 4, 7, 9, 2, 6]

Minimal failing input[1]


A smaller counterexample isolates the initialization defect without introducing unnecessary loop behavior.

This technique is closely related to shrinking in property-based testing and mutation testing.
Laboratory 2 — Banking ledger conservation invariant
Consider a fictional banking ledger containing three accounts.
Account	Initial balance
A	$1,000
B	$500
C	$300
Total	$1,800
An internal transfer moves $200 from account A to account B.

Required postconditions:
\[
A'=A-200
\]

\[
B'=B+200
\]

\[
C'=C
\]

The total balance must remain unchanged:
\[
A'+B'+C'=A+B+C
\]

15.1 Formal ledger specification
Represent the ledger as:
\[
L:AccountId\rightarrow\mathbb N
\]

For this simplified model, balances are nonnegative integer cents.

Let:
- \(s\): source account.
- \(d\): destination account.
- \(x\): transfer amount.
Precondition:
\[
s\in dom(L)
\]

\[
d\in dom(L)
\]

\[
s\ne d
\]

\[
x>0
\]

\[
L(s)\ge x
\]

Postconditions:
\[
L'(s)=L(s)-x
\]

\[
L'(d)=L(d)+x
\]

Frame condition:
\[
\forall k\notin\{s,d\}:
L'(k)=L(k)
\]

Conservation invariant:
\[
\sum_{k\in dom(L)}L'(k)
=
\sum_{k\in dom(L)}L(k)
\]

Nonnegative balance invariant:
\[
\forall k\in dom(L):L'(k)\ge0
\]

15.2 Conservation proof
Let the initial source and destination balances be \(a\) and \(b\).

After transfer:
\[
a'=a-x
\]

\[
b'=b+x
\]

Therefore:
\[
a'+b'
=
(a-x)+(b+x)
\]

\[
=a+b
\]

Since all unrelated accounts remain unchanged:
\[
\sum L'=\sum L
\]

Nonnegative source balance follows from:
\[
a\ge x
\]

Thus:
\[
a-x\ge0
\]

The destination balance remains nonnegative because:
\[
b\ge0\land x>0
\]

This proves conservation and nonnegative balances for the specified mathematical transition.
15.3 Interactive ledger invariant simulator
Banking ledger conservation simulator
Account A
$1,000.00

Account B
$500.00

Account C
$300.00

Total balance$1,800.00

Conservation invariant
Preserved

Source accountAccount A
Destination accountAccount B

Transfer amount ($)
Execute transferInitial ledger is valid.

Reset ledgerFictional in-memory simulation. Amounts are rounded to integer cents. No actual financial transactions are performed.
15.4 Standalone C# ledger implementation
The following implementation creates a new ledger state rather than mutating the original.
using System;
using System.Numerics;

public static class Ledger
{
    public static long[] Transfer(
        ReadOnlySpan<long> balances,
        int source,
        int destination,
        long amount)
    {
        if (source < 0 ||
            source >= balances.Length ||
            destination < 0 ||
            destination >= balances.Length)
        {
            throw new ArgumentOutOfRangeException(
                "Account index is invalid.");
        }

        if (source == destination)
        {
            throw new ArgumentException(
                "Accounts must differ.");
        }

        if (amount <= 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(amount));
        }

        foreach (long balance in balances)
        {
            if (balance < 0)
            {
                throw new ArgumentException(
                    "Invalid initial ledger.");
            }
        }

        if (balances[source] < amount)
        {
            throw new InvalidOperationException(
                "Insufficient funds.");
        }

        long newSource = checked(
            balances[source] - amount);

        long newDestination = checked(
            balances[destination] + amount);

        long[] result = balances.ToArray();

        result[source] = newSource;

        result[destination] = newDestination;

        return result;
    }

    public static BigInteger Total(
        ReadOnlySpan<long> balances)
    {
        BigInteger total = BigInteger.Zero;

        foreach (long balance in balances)
        {
            total += balance;
        }

        return total;
    }
}


Important implementation decisions:
- long represents integer cents.
- checked arithmetic rejects destination overflow.
- BigInteger allows total-balance verification without overflowing a fixed-width sum.
- The original input is not modified.
- The complete resulting state is returned only after successful validation and calculation.
This is a pure state-transition model from the caller's perspective, assuming stable input. It is not a durable database transaction.
15.5 Standalone Python ledger implementation
from collections.abc import Sequence


def transfer(
    balances: Sequence[int],
    source: int,
    destination: int,
    amount: int
) -> tuple[int, ...]:

    if any(
        type(balance) is not int
        or balance < 0
        for balance in balances
    ):

        raise ValueError(
            "Invalid initial ledger"
        )

    if not (
        0 <= source < len(balances)
        and 0 <= destination < len(balances)
    ):

        raise ValueError(
            "Invalid account index"
        )

    if source == destination:

        raise ValueError(
            "Accounts must differ"
        )

    if type(amount) is not int or amount <= 0:

        raise ValueError(
            "Amount must be positive integer cents"
        )

    if balances[source] < amount:

        raise ValueError(
            "Insufficient funds"
        )

    result = list(balances)

    result[source] -= amount

    result[destination] += amount

    return tuple(result)


Example:
original = (100000, 50000, 30000)

updated = transfer(
    original,
    source=0,
    destination=1,
    amount=20000
)

assert original == (
    100000, 50000, 30000
)

assert updated == (
    80000, 70000, 30000
)

assert sum(original) == sum(updated)

assert all(
    balance >= 0
    for balance in updated
)


15.6 Exhaustive ledger-state validation
Choose a small finite model:
\[
Balances=\{0,1,2,3\}
\]

Three accounts produce:
\[
4^3=64
\]

possible initial states.

Source and destination indices each have three possible values.

Transfer amounts:
\[
Amounts=\{-1,0,1,2,3,4\}
\]

Therefore:
\[
64\times3\times3\times6=3456
\]

possible state-operation combinations.
from itertools import product


def validate_ledger():

    successful = 0
    rejected = 0

    for balances in product(
        range(4),
        repeat=3
    ):

        for source, destination, amount in product(
            range(3),
            range(3),
            range(-1, 5)
        ):

            valid = (
                source != destination
                and amount > 0
                and balances[source] >= amount
            )

            try:

                result = transfer(
                    balances,
                    source,
                    destination,
                    amount
                )

            except ValueError:

                assert not valid

                rejected += 1

                continue

            assert valid

            assert sum(result) == sum(balances)

            assert min(result) >= 0

            assert result[source] == (
                balances[source] - amount
            )

            assert result[destination] == (
                balances[destination] + amount
            )

            for k in range(3):

                if k not in (
                    source,
                    destination
                ):

                    assert (
                        result[k] == balances[k]
                    )

            successful += 1

    return successful, rejected


15.7 Actual ledger validation results
I executed the core transfer state transition against all 3,456 combinations in the specified finite model.
Total combinations3,456

Valid transfers576

Correct rejections2,880


Correct rejection
Valid transfer














Every successful transfer preserved:
- Total balance.
- Nonnegative balances.
- Exact source debit.
- Exact destination credit.
- Unchanged unrelated accounts.
The executed model used the core transfer rules on valid nonnegative integer initial states. The expanded Python listing adds explicit input-type and initial-ledger validation, which was not separately exercised.
15.8 Why conservation alone is insufficient
Suppose a transfer should debit account A by $200 and credit account B by $200.

A defective implementation instead credits account C.
A: -200
B: unchanged
C: +200


The total balance is still conserved.

However, the destination postcondition and frame condition are violated.

Therefore:
\[
Conservation\not\Rightarrow CorrectTransfer
\]

A robust specification requires several independent properties.
15.9 Atomicity and observable state
Consider an unsafe mutable implementation:
Debit source

Credit destination


Between these operations, the total balance is temporarily lower.

If another thread observes the intermediate state, or the process crashes after the debit, the invariant may be externally violated.

The standalone pure-transition implementations avoid exposing an intermediate result through their return values.

A real banking system additionally requires appropriate transaction isolation, atomic commit, durable logging, concurrency control, idempotency and reconciliation.

Those guarantees are outside the scope of this local algorithm implementation.
Laboratory 3 — Detecting a termination defect safely
Consider the faulty loop that increments its index only when a new minimum is found.

We can use a bounded execution harness rather than allowing the faulty algorithm to hang indefinitely.
def minimum_with_step_budget(
    values,
    budget=100
):

    if not values:

        raise ValueError("Empty input")

    minimum = values[0]

    i = 1

    steps = 0

    while i < len(values):

        if steps >= budget:

            raise RuntimeError(
                "Step budget exhausted"
            )

        old_variant = len(values) - i

        # Intentionally faulty transition.
        if values[i] < minimum:

            minimum = values[i]

            i += 1

        new_variant = len(values) - i

        if new_variant >= old_variant:

            raise RuntimeError(
                "Ranking function did not decrease"
            )

        steps += 1

    return minimum


For input:
[1, 2]


Expected diagnostic:
RuntimeError:
Ranking function did not decrease


The ranking check identifies the failure immediately.

A timeout or step budget is useful empirical protection, but exhausting a budget does not generally prove nontermination. A correct algorithm might simply require more steps.

For this particular mutant, the repeated unchanged state establishes the defect mathematically.
Laboratory 4 — Formal verification with Dafny
Dafny is a verification-aware programming language that supports contracts, loop invariants and termination annotations.

An illustrative minimum specification is:
method FindMinimum(a: array<int>)
    returns (m: int)

    requires a.Length > 0

    ensures exists k ::
        0 <= k < a.Length &&
        m == a[k]

    ensures forall k ::
        0 <= k < a.Length ==>
        m <= a[k]
{
    m := a[0];

    var i := 1;

    while i < a.Length

        invariant 1 <= i <= a.Length

        invariant exists k ::
            0 <= k < i &&
            m == a[k]

        invariant forall k ::
            0 <= k < i ==>
            m <= a[k]

        decreases a.Length - i
    {
        if a[i] < m
        {
            m := a[i];
        }

        i := i + 1;
    }
}


The annotations correspond directly to our mathematical proof.
Dafny annotation	Formal concept
requires	Precondition
ensures	Postcondition
invariant	Loop invariant
decreases	Termination ranking
modifies	Permitted heap mutation
Verification tools generate proof obligations and attempt to discharge them automatically.

The Dafny example is illustrative and has not been submitted to a verifier during this lesson.
15.10 Testing versus formal verification
Technique	Main purpose	Coverage
Unit testing	Check selected behavior	Specific cases
Boundary testing	Detect edge-condition defects	Selected boundaries
Differential testing	Compare implementations	Generated cases
Exhaustive finite testing	Enumerate a bounded domain	Complete within that domain
Property-based testing	Check general properties over generated inputs	Sampled cases
Mutation testing	Evaluate defect-detection ability	Selected artificial defects
Runtime assertions	Detect invalid execution states	Observed executions
Formal verification	Establish mathematical proof obligations	All modeled executions
The strongest engineering approach combines appropriate techniques rather than treating any single technique as sufficient for every system.
16 — Technical summary, official references and next lesson
16.1 Mathematical summary
Concept	Formal expression
Precondition	\(P\)
Postcondition	\(Q\)
Hoare triple	\(\{P\}C\{Q\}\)
Loop invariant	\(I\)
Initialization	\(P\Rightarrow I_{initial}\)
Maintenance	\(\{I\land B\}C\{I\}\)
Exit correctness	\(I\land\neg B\Rightarrow Q\)
Ranking function	\(V:\Sigma\rightarrow\mathbb N\)
Termination	\(0\le V'<V\)
Frame condition	Unmodified state remains unchanged
Weakest precondition	\(wp(C,Q)\)
Total correctness	Partial correctness plus termination
16.2 Minimum algorithm proof summary
Precondition\[
n=|A|\ge1
\]


Loop invariant\[
1\le i\le n\land m=\min(A[0:i])
\]


Termination variant\[
V=n-i,\qquad V'=V-1
\]


Postcondition\[
m\in A\land\forall x\in A:m\le x
\]


Frame condition\[
A'=A
\]



16.3 Complexity summary
Algorithm	Time	Auxiliary space
Iterative minimum	\(\Theta(n)\)	\(\Theta(1)\)
First-minimum index	\(\Theta(n)\)	\(\Theta(1)\)
Recursive minimum using indices	\(\Theta(n)\)	\(\Theta(n)\)
Full-prefix checked minimum, without slicing	\(\Theta(n^2)\)	\(\Theta(1)\)
Full-prefix checked minimum, with slicing	\(\Theta(n^2)\)	\(\Theta(n)\) peak
Local transition verification	\(\Theta(n)\)	\(\Theta(1)\)
Exhaustive validation through length \(n\), alphabet size \(d>1\)	\(\Theta(nd^n)\)*	\(O(n)\)*
Copy-based ledger transfer	\(\Theta(n)\)	\(\Theta(n)\)
* Assuming linear validation per generated input and streaming enumeration. Using the quadratic prefix checker changes exhaustive-validation time to \(\Theta(n^2d^n)\).
16.4 Implementation and execution evidence
Deliverable	Status
Python iterative minimum	Tested
Python prefix-checked minimum core	Tested
Exhaustive minimum validation	97,655 input cases passed
Randomized minimum validation	1,000 input cases passed
Counterexample search	Three defective behaviors detected
Ledger core exhaustive validation	3,456 combinations passed
Python benchmark	Nine workload configurations measured
Expanded Python diagnostics	Supplied, not separately executed
C# standalone implementations	Supplied, not compiled
Dafny verification example	Illustrative, not verified
Pinned runtime source inspection	Not performed
No cumulative project, ZIP file or downloadable package was created.

The integer minimum and immutable-result ledger models were selected as standalone examples. They deliberately exclude concurrency, floating-point ordering complications, durable transactions and external failures unless explicitly discussed.
16.5 Official and academic references
Reference	Relevant subject
MIT 6.006 — Introduction to Algorithms	Algorithm design and correctness
MIT — Mathematics for Computer Science	Logic, induction and mathematical proofs
Software Foundations	Formal logic and program verification
Dafny Documentation	Contracts, invariants and termination
TLA+	State-transition systems, safety and liveness
Open Data Structures	Data structure correctness
Microsoft — Checked and unchecked arithmetic	Integer overflow
Python — Assert statement	Executable assertions
Python — itertools	Exhaustive input generation
Python — time	Performance measurement
Algorithms reference — tamnd	Supplementary algorithm reference
Recommended academic books include Introduction to Algorithms by Cormen, Leiserson, Rivest and Stein; A Discipline of Programming by Edsger W. Dijkstra; and The Science of Programming by David Gries.
16.6 Engineering knowledge to retain
The most important principle from this lesson is that an algorithm should be derived from its specification, rather than implemented first and justified afterward.

A reliable design workflow is:
Define the valid input domain
            ↓
Specify the required output
            ↓
Identify state variables
            ↓
Derive the invariant
            ↓
Design valid state transitions
            ↓
Establish termination
            ↓
Prove the postcondition
            ↓
Implement the algorithm
            ↓
Validate the actual implementation
            ↓
Measure and optimize performance


This workflow applies to simple array algorithms, database internals, concurrent data structures, financial transaction systems and distributed protocols.
Next lesson prompt
Lesson 006 — Algorithm Complexity & Asymptotic Analysis
Proposed next lesson title; the exact canonical title in the latest roadmap has not been independently confirmed here.Start Lesson 006 — Algorithm Complexity & Asymptotic Analysis.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Teach me in full technical detail, including computational cost models, input-size definitions, primitive operation counting, time complexity, space complexity, auxiliary space, best-case, worst-case and average-case analysis, asymptotic upper and lower bounds, Big O, Big Omega, Big Theta, little o, little omega, formal definitions using constants and thresholds, growth-rate comparisons, logarithmic, linear, linearithmic, polynomial, exponential and factorial complexity, summation analysis, sequential and nested loops, dependent loop boundaries, triangular loops, geometric progression, logarithmic loops, multivariable complexity, bit complexity, output-sensitive complexity, asymptotic dominance, constant factors and practical crossover points.

Include mathematical derivations, internal execution diagrams, interactive complexity visualizations, worked traces, formal asymptotic proofs, standalone C# and Python implementations, operation-count instrumentation, deterministic software validation, reproducible performance benchmarks, raw measurement samples, enterprise banking workload scenarios and practical engineering laboratories.

Distinguish mathematical operation counts from measured execution times, and actual implementation results from illustrative or proposed designs.

No cumulative projects, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.
Start Lesson 006
