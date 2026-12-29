# **Lesson 009 — Discrete Mathematics for DSA**

## **Phase 02 — Discrete Mathematics & Complexity Analysis**

## **01 — Learning objectives and prerequisites**

Discrete mathematics provides the mathematical language used to specify, design, analyze and prove algorithms.

During Phase 01, we established the engineering foundations of algorithm development: computational models, interface contracts, correctness proofs, invariants, testing and reproducible performance measurement.

Phase 02 develops the mathematical foundations underlying those techniques.

Discrete mathematics is particularly important because computer programs operate on discrete representations:

- Integers, bits and finite sequences.
- Sets, maps and mathematical relations.
- Graphs, trees and networks.
- Logical predicates and Boolean expressions.
- Finite computational states.
- Combinatorial search spaces.
- Discrete state transitions.

Unlike continuous mathematics, which frequently studies continuously varying quantities, discrete mathematics primarily studies distinct, countable structures.

### **1.1 Learning objectives**

By the end of this lesson, we will have developed the mathematical foundations necessary to understand:

| Mathematical concept  | DSA application                                      |
| --------------------- | ---------------------------------------------------- |
| Sets and multisets    | Hash sets, duplicate detection, frequency counting   |
| Cartesian products    | Nested iteration, relational joins, search spaces    |
| Power sets            | Subset enumeration, backtracking, bitmask algorithms |
| Relations             | Graphs, databases, dependency systems                |
| Equivalence relations | Union-find, grouping, connected components           |
| Functions             | Hashing, mappings, transformations                   |
| Partial orders        | Dependency graphs, topological sorting               |
| Lattices              | Dataflow analysis, permission systems                |
| Propositional logic   | Conditional execution and Boolean expressions        |
| Predicate logic       | Algorithm contracts and correctness                  |
| Quantifiers           | Formal specifications and invariants                 |
| Reachability          | Graph traversal and transitive closure               |
| Finite-state machines | Parsers, protocol engines and workflow systems       |

### **1.2 Prerequisites**

This lesson assumes familiarity with:

- Variables, loops, functions and conditional execution.
- Arrays, dictionaries and basic collections.
- Abstract data types and interface contracts.
- Mathematical induction and loop invariants at an introductory level.
- Basic time and space complexity.
- C# and Python programming fundamentals.

All implementations in this lesson are standalone.

### **1.3 Central engineering case study**

We will use a synthetic enterprise banking ecosystem containing customers, accounts, transactions, permissions and transaction-processing states.

The mathematical model includes:

\\[ C=\\{\text{customers}\\} \\]

\\[ A=\\{\text{accounts}\\} \\]

\\[ T=\\{\text{transactions}\\} \\]

\\[ R\subseteq C\times A \\]

where \\(R\\) represents the customer-account ownership relation.

A customer may own multiple accounts. An account may have multiple owners. An account may have multiple transactions.

These relationships can be represented mathematically before choosing a database schema, graph representation or algorithm.

### **1.4 Mathematical foundations across computer science**

**Discrete mathematics**

Sets, logic, relations, functions and combinatorics

**Data structures**

Sets, maps, trees and graphs

**Algorithm design**

Search, recursion and optimization

**Correctness**

Predicates, proofs and invariants

**Complexity**

Counting, growth and recurrence

**Computer systems engineering**

Databases, compilers, distributed systems, security and networking

## **02 — Fundamental concepts and terminology**

### **2.1 Sets**

A set is a collection of distinct mathematical objects.

For example:

\\[ A=\\{1,2,3,4\\} \\]

The objects belonging to a set are called elements or members.

Membership is expressed as:

\\[ 2\in A \\]

Nonmembership is expressed as:

\\[ 7\notin A \\]

Sets have two fundamental properties:

1. Element order is irrelevant.
2. Duplicate occurrences are irrelevant.

Therefore:

\\[ \\{1,2,3\\}=\\{3,2,1\\}=\\{1,1,2,3\\} \\]

This differs fundamentally from arrays and sequences.

### **2.2 Sets, sequences and multisets**

| Property              | Set          | Sequence  | Multiset            |
| --------------------- | ------------ | --------- | ------------------- |
| Ordering matters      | No           | Yes       | No                  |
| Duplicates matter     | No           | Yes       | Yes                 |
| Positional indexing   | No           | Yes       | No                  |
| Membership            | Yes          | Yes       | Yes                 |
| Multiplicity          | 0 or 1       | Countable | Explicit            |
| Python representation | `set`        | `list`    | `Counter`           |
| C# representation     | `HashSet<T>` | `List<T>` | `Dictionary<T,int>` |

Consider the transaction amounts:

```plaintext
[100, 200, 100, 300, 200]
```

Their set representation is:

\\[ \\{100,200,300\\} \\]

Their multiset representation is:

\\[ \\{100^2,200^2,300^1\\} \\]

Their sequence representation preserves every position:

\\[ (100,200,100,300,200) \\]

Selecting the wrong mathematical abstraction can destroy information required by the algorithm.

For example, converting transactions to a set of amounts would incorrectly eliminate separate transactions having identical amounts.

### **2.3 Cardinality**

The cardinality of a finite set is its number of distinct elements.

\\[ A=\\{10,20,30\\} \\]

\\[ |A|=3 \\]

For a multiset \\(M\\), define a multiplicity function:

\\[ m_M(x)\in\mathbb N_0 \\]

Its total cardinality is:

\\[ |M|=\sum_x m_M(x) \\]

For the preceding transaction multiset:

\\[ |M|=2+2+1=5 \\]

Its distinct-element cardinality is three.

### **2.4 Empty set**

The empty set contains no elements:

\\[ \emptyset=\\{\\} \\]

\\[ |\emptyset|=0 \\]

The following objects are different:

| Object                | Meaning                                         |
| --------------------- | ----------------------------------------------- |
| \\(\emptyset\\)       | Set containing no elements                      |
| \\(\\{\emptyset\\}\\) | Set containing one element, itself an empty set |
| \\(\\{0\\}\\)         | Set containing the integer zero                 |
| `None` / `null`       | Programming representation of absence           |

In Python:

```python
empty = set()

empty_dictionary = {}
```

The expression `{}` creates a dictionary, not a set.

### **2.5 Subsets and proper subsets**

A set \\(A\\) is a subset of \\(B\\) if every element of \\(A\\) also belongs to \\(B\\).

\\[ A\subseteq B \iff \forall x\\;(x\in A\Rightarrow x\in B) \\]

A proper subset additionally requires inequality:

\\[ A\subsetneq B \iff A\subseteq B\land A\ne B \\]

For example:

\\[ \\{1,2\\}\subsetneq\\{1,2,3\\} \\]

Every set is a subset of itself:

\\[ A\subseteq A \\]

The empty set is a subset of every set:

\\[ \emptyset\subseteq A \\]

### **2.6 Set equality**

Two sets are equal precisely when they contain the same elements.

\\[ A=B \iff A\subseteq B\land B\subseteq A \\]

Equivalently:

\\[ A=B \iff \forall x\\;(x\in A\Leftrightarrow x\in B) \\]

This is called the principle of extensionality.

### **2.7 Universal sets**

A universal set \\(U\\) establishes the domain under consideration.

For a banking permission system:

\\[ U=\\{\text{READ},\text{WRITE},\text{APPROVE},\text{AUDIT}\\} \\]

A user's permission set might be:

\\[ P=\\{\text{READ},\text{AUDIT}\\} \\]

The complement of \\(P\\) is defined relative to \\(U\\):

\\[ P^c=U\setminus P \\]

Without a specified universe, a complement is generally ambiguous.

### **2.8 Relations and functions**

A binary relation from \\(A\\) to \\(B\\) is a subset of their Cartesian product:

\\[ R\subseteq A\times B \\]

A function is a special relation that associates each domain element with exactly one codomain element.

\\[ f:A\rightarrow B \\]

Every function is a relation, but not every relation is a function.

### **2.9 Mathematical structures**

| Structure            | Formal representation           |
| -------------------- | ------------------------------- |
| Set                  | \\(A\\)                         |
| Sequence             | \\((a_0,a_1,\ldots,a\_{n-1})\\) |
| Multiset             | Multiplicity function           |
| Relation             | \\(R\subseteq A\times B\\)      |
| Function             | \\(f:A\rightarrow B\\)          |
| Directed graph       | \\(G=(V,E)\\)                   |
| Partial order        | \\((P,\preceq)\\)               |
| Finite-state machine | \\((Q,\Sigma,\delta,q_0,F)\\)   |

These structures form a common mathematical foundation for many apparently unrelated software systems.

## **03 — Mathematical foundations**

### **3.1 Set algebra**

The principal set operations are union, intersection, difference, symmetric difference and complement.

**Union**

\\[ A\cup B=\\{x:x\in A\lor x\in B\\} \\]

**Intersection**

\\[ A\cap B=\\{x:x\in A\land x\in B\\} \\]

**Difference**

\\[ A\setminus B=\\{x:x\in A\land x\notin B\\} \\]

**Symmetric difference**

\\[ A\triangle B=(A\setminus B)\cup(B\setminus A) \\]

**Complement**

\\[ A^c=U\setminus A \\]

### **3.2 Interactive set algebra visualizer**

U = {1, 2, 3, 4, 5, 6} · A = {1, 2, 3} · B = {3, 4, 5}Union — A ∪ B

## **A ∪ B**

# **{1, 2, 3, 4, 5}**

### **3.3 Laws of set algebra**

| Law                      | Mathematical identity                       |
| ------------------------ | ------------------------------------------- |
| Commutative union        | \\(A\cup B=B\cup A\\)                       |
| Commutative intersection | \\(A\cap B=B\cap A\\)                       |
| Associativity            | \\((A\cup B)\cup C=A\cup(B\cup C)\\)        |
| Distributivity           | \\(A\cap(B\cup C)=(A\cap B)\cup(A\cap C)\\) |
| Idempotence              | \\(A\cup A=A\\)                             |
| Identity                 | \\(A\cup\emptyset=A\\)                      |
| Domination               | \\(A\cap\emptyset=\emptyset\\)              |
| Absorption               | \\(A\cup(A\cap B)=A\\)                      |
| Complement               | \\(A\cup A^c=U\\)                           |
| Double complement        | \\((A^c)^c=A\\)                             |

These laws allow algorithms to simplify expressions without changing their mathematical results.

For example:

\\[ (A\cap B)\cup A=A \\]

An implementation need not calculate the intersection if the final result is simply \\(A\\).

### **3.4 De Morgan's laws**

\\[ (A\cup B)^c=A^c\cap B^c \\]

\\[ (A\cap B)^c=A^c\cup B^c \\]

These laws connect set algebra with Boolean logic.

Proof of the first law:

\\[ x\in(A\cup B)^c \\]

\\[ \Leftrightarrow x\notin A\cup B \\]

\\[ \Leftrightarrow\neg(x\in A\lor x\in B) \\]

\\[ \Leftrightarrow x\notin A\land x\notin B \\]

\\[ \Leftrightarrow x\in A^c\cap B^c \\]

Since membership is equivalent for every element in the universe, the two sets are equal.

### **3.5 Inclusion-exclusion principle**

For two finite sets:

\\[ |A\cup B|=|A|+|B|-|A\cap B| \\]

The intersection is subtracted because its elements were counted twice.

For three finite sets:

\\[ \begin{aligned} |A\cup B\cup C| ={}&|A|+|B|+|C|\\\ &-|A\cap B|-|A\cap C|\\\ &-|B\cap C|+|A\cap B\cap C| \end{aligned} \\]

Banking example:

- 10,000 retail customers.
- 6,000 investment customers.
- 2,000 customers belonging to both categories.

The number of distinct customers is:

\\[ 10000+6000-2000=14000 \\]

Adding category counts without accounting for overlap produces incorrect reporting.

### **3.6 Multiset algebra**

Let \\(m_A(x)\\) and \\(m_B(x)\\) denote multiplicities.

Multiset union:

\\[ m\_{A\cup B}(x)=\max(m_A(x),m_B(x)) \\]

Multiset intersection:

\\[ m\_{A\cap B}(x)=\min(m_A(x),m_B(x)) \\]

Multiset addition:

\\[ m\_{A\uplus B}(x)=m_A(x)+m_B(x) \\]

Multiset difference:

\\[ m\_{A\setminus B}(x) =\max(0,m_A(x)-m_B(x)) \\]

Multiset addition is not the same operation as multiset union.

For example:

\\[ A=\\{5^3,7^1\\} \\]

\\[ B=\\{5^2,9^1\\} \\]

| Operation    | Result                  |
| ------------ | ----------------------- |
| Union        | \\(\\{5^3,7^1,9^1\\}\\) |
| Intersection | \\(\\{5^2\\}\\)         |
| Addition     | \\(\\{5^5,7^1,9^1\\}\\) |
| Difference   | \\(\\{5^1,7^1\\}\\)     |

This distinction appears in SQL `UNION` versus `UNION ALL`, inventory accounting and frequency-based algorithms.

### **3.7 Cartesian products**

The Cartesian product of two sets is:

\\[ A\times B=\\{(a,b):a\in A\land b\in B\\} \\]

If:

\\[ A=\\{1,2\\} \\]

\\[ B=\\{x,y,z\\} \\]

then:

\\[ A\times B= \\{(1,x),(1,y),(1,z),(2,x),(2,y),(2,z)\\} \\]

Its cardinality is:

\\[ |A\times B|=|A||B| \\]

For \\(k\\) finite sets:

\\[ \left|\prod\_{i=1}^{k}A_i\right| =\prod\_{i=1}^{k}|A_i| \\]

This is the mathematical foundation of nested loops, SQL cross joins and combinatorial configuration generation.

### **3.8 Power sets**

The power set of \\(A\\) is the set of all subsets of \\(A\\).

\\[ \mathcal P(A)=\\{S:S\subseteq A\\} \\]

For:

\\[ A=\\{a,b,c\\} \\]

the power set contains:

\\[ \emptyset,\\{a\\},\\{b\\},\\{c\\}, \\{a,b\\},\\{a,c\\},\\{b,c\\},\\{a,b,c\\} \\]

Its cardinality is:

\\[ \boxed{|\mathcal P(A)|=2^{|A|}} \\]

Each element has two independent choices: included or excluded.

### **3.9 Power-set growth**

Number of distinct elements: 20Number of subsets

# **1,048,576**

Time to enumerate at an assumed 1 million subsets per second

# **1.05 seconds**

Illustrative throughput assumption, not a measured benchmark. Materializing or processing each subset can require additional work.

09M18M27M36M510152025

This exponential growth is why exhaustive subset search becomes impractical even for relatively modest input sizes.

### **3.10 Binary relations**

A binary relation on a set \\(A\\) is:

\\[ R\subseteq A\times A \\]

Consider:

\\[ A=\\{1,2,3\\} \\]

\\[ R=\\{(1,1),(1,2),(2,3)\\} \\]

The relation can be represented as a Boolean predicate:

\\[ R(x,y)= \begin{cases} 1,&(x,y)\in R\\\ 0,&\text{otherwise} \end{cases} \\]

For a finite set of \\(n\\) elements:

\\[ |A\times A|=n^2 \\]

Every ordered pair can independently belong or not belong to the relation.

Therefore, the number of possible binary relations is:

\\[ \boxed{2^{n^2}} \\]

For \\(n=3\\), there are 512 possible relations.

For \\(n=4\\), there are 65,536.

### **3.11 Properties of binary relations**

| Property         | Formal definition                    |
| ---------------- | ------------------------------------ |
| Reflexive        | \\(\forall x\in A,\ xRx\\)           |
| Irreflexive      | \\(\forall x\in A,\ \neg xRx\\)      |
| Symmetric        | \\(xRy\Rightarrow yRx\\)             |
| Antisymmetric    | \\(xRy\land yRx\Rightarrow x=y\\)    |
| Asymmetric       | \\(xRy\Rightarrow\neg yRx\\)         |
| Transitive       | \\(xRy\land yRz\Rightarrow xRz\\)    |
| Total/comparable | \\(xRy\lor yRx\\), for all \\(x,y\\) |

Antisymmetry is frequently misunderstood.

It does not mean that the relation is not symmetric.

It means that two distinct elements cannot be related in both directions.

The equality relation is both symmetric and antisymmetric.

### **3.12 Equivalence relations**

An equivalence relation is reflexive, symmetric and transitive.

For example, define:

\\[ x\sim y\iff x\bmod3=y\bmod3 \\]

On:

\\[ A=\\{0,1,2,3,4,5,6,7,8\\} \\]

the equivalence classes are:

\\[ [0]=\\{0,3,6\\} \\]

\\[ [1]=\\{1,4,7\\} \\]

\\[ [2]=\\{2,5,8\\} \\]

Equivalence relations divide a set into disjoint equivalence classes.

### **3.13 Partitions**

A partition of \\(A\\) is a collection of nonempty subsets:

\\[ \Pi=\\{B_1,B_2,\ldots,B_k\\} \\]

such that:

\\[ \bigcup\_{i=1}^{k}B_i=A \\]

and:

\\[ B_i\cap B_j=\emptyset \quad\text{for }i\ne j \\]

Every element belongs to exactly one partition block.

There is a fundamental correspondence:

\\[ \boxed{\text{Equivalence relations} \longleftrightarrow \text{Partitions}} \\]

An equivalence relation generates a partition through its equivalence classes.

Conversely, a partition generates an equivalence relation by defining two elements as equivalent when they belong to the same block.

This correspondence underlies disjoint-set union, clustering by equivalence, database grouping and connected-component algorithms.

### **3.14 Functions**

A function:

\\[ f:A\rightarrow B \\]

must associate each element of \\(A\\) with exactly one element of \\(B\\).

Terminology:

| Term     | Meaning                                        |
| -------- | ---------------------------------------------- |
| Domain   | Allowed input set \\(A\\)                      |
| Codomain | Declared output set \\(B\\)                    |
| Image    | Outputs actually attained                      |
| Preimage | Inputs mapping to a specified output or subset |

The image is:

\\[ f(A)=\\{f(x):x\in A\\} \\]

and:

\\[ f(A)\subseteq B \\]

A mathematical function is not necessarily equivalent to a programming function that depends on mutable external state, performs side effects or sometimes fails to terminate.

### **3.15 Injective, surjective and bijective functions**

**Injective — one-to-one**

\\[ f(x)=f(y)\Rightarrow x=y \\]

**Surjective — onto**

\\[ \forall b\in B,\ \exists a\in A:f(a)=b \\]

**Bijective**

A function that is both injective and surjective.

**Injective**

**Surjective**

**Bijective**

For finite sets:

- Injectivity requires \\(|A|\le |B|\\).
- Surjectivity requires \\(|A|\ge |B|\\).
- Bijectivity requires \\(|A|=|B|\\).

These cardinality conditions are necessary, not sufficient for a particular mapping to possess the corresponding property.

### **3.16 Pigeonhole principle**

If more than \\(m\\) objects are placed into \\(m\\) containers, at least one container must contain multiple objects.

For a function:

\\[ h:A\rightarrow B \\]

if:

\\[ |A|>|B| \\]

then \\(h\\) cannot be injective.

This explains why a fixed-width hash function cannot assign unique hash values to every possible input.

For example, a 32-bit hash has at most:

\\[ 2^{32}=4,294,967,296 \\]

possible outputs.

Any larger input domain necessarily contains collisions.

### **3.17 Function composition**

Given:

\\[ f:A\rightarrow B \\]

\\[ g:B\rightarrow C \\]

their composition is:

\\[ g\circ f:A\rightarrow C \\]

defined by:

\\[ (g\circ f)(x)=g(f(x)) \\]

Composition is associative:

\\[ h\circ(g\circ f)=(h\circ g)\circ f \\]

It is not generally commutative.

This concept appears in data-processing pipelines, function chaining, query execution and compiler transformations.

### **3.18 Partial orders**

A partial order is a relation that is:

- Reflexive.
- Antisymmetric.
- Transitive.

The pair:

\\[ (P,\preceq) \\]

is called a partially ordered set, or poset.

Set inclusion is a partial order:

\\[ A\preceq B\iff A\subseteq B \\]

Not every pair of elements must be comparable.

For example:

\\[ \\{a\\}\not\subseteq\\{b\\} \\]

and:

\\[ \\{b\\}\not\subseteq\\{a\\} \\]

### **3.19 Strict orders and total orders**

A strict partial order is irreflexive and transitive.

It is consequently asymmetric.

For a non-strict partial order:

\\[ x\prec y \iff x\preceq y\land x\ne y \\]

A total order additionally requires every pair of elements to be comparable.

Integer ordering is total:

\\[ \forall x,y\in\mathbb Z,\quad x\le y\lor y\le x \\]

Set inclusion is generally only partial.

This distinction matters when implementing sorting comparators and dependency scheduling.

### **3.20 Hasse diagrams**

A Hasse diagram represents a finite partial order while omitting:

- Reflexive self-edges.
- Edges implied by transitivity.

For the power set of a three-element set, ordered by inclusion:

Each upward path represents increasing inclusion.

### **3.21 Lattices**

A lattice is a poset in which every pair of elements has:

- A unique greatest lower bound, called the meet.
- A unique least upper bound, called the join.

Notation:

\\[ a\wedge b=\operatorname{meet}(a,b) \\]

\\[ a\vee b=\operatorname{join}(a,b) \\]

For the power-set lattice:

\\[ A\wedge B=A\cap B \\]

\\[ A\vee B=A\cup B \\]

Consider permission sets:

\\[ P=\\{\text{READ},\text{WRITE}\\} \\]

\\[ Q=\\{\text{READ},\text{AUDIT}\\} \\]

Their meet is:

\\[ P\wedge Q=\\{\text{READ}\\} \\]

Their join is:

\\[ P\vee Q=\\{\text{READ},\text{WRITE},\text{AUDIT}\\} \\]

Lattices appear in compiler dataflow analysis, abstract interpretation, security labels and some conflict-free replicated data types.

### **3.22 Well-orders**

A well-order is a total order in which every nonempty subset has a least element.

The natural numbers under ordinary ordering form a well-ordered set:

\\[ (\mathbb N,\le) \\]

The integers under ordinary ordering do not.

For example, the set of all negative integers has no least element.

Well-ordering is important for:

- Mathematical induction.
- Strong induction.
- Recursive algorithm termination.
- Ranking functions.
- Well-founded recursion.

If an algorithm repeatedly decreases a nonnegative integer ranking function, it cannot continue indefinitely.

### **3.23 Propositional logic**

A proposition is a statement having a truth value.

The fundamental logical operators are:

| Operator      | Symbol                   | Meaning            |
| ------------- | ------------------------ | ------------------ |
| Negation      | \\(\neg P\\)             | NOT                |
| Conjunction   | \\(P\land Q\\)           | AND                |
| Disjunction   | \\(P\lor Q\\)            | OR                 |
| Exclusive OR  | \\(P\oplus Q\\)          | XOR                |
| Implication   | \\(P\Rightarrow Q\\)     | If P, then Q       |
| Biconditional | \\(P\Leftrightarrow Q\\) | P if and only if Q |

### **3.24 Truth tables**

| P | Q | AND | OR | XOR | Implication | Biconditional |
| - | - | --- | -- | --- | ----------- | ------------- |
| 0 | 0 | 0   | 0  | 0   | 1           | 1             |
| 0 | 1 | 0   | 1  | 1   | 1           | 0             |
| 1 | 0 | 0   | 1  | 1   | 0           | 0             |
| 1 | 1 | 1   | 1  | 0   | 1           | 1             |

Implication is equivalent to:

\\[ P\Rightarrow Q\equiv\neg P\lor Q \\]

It is false only when the premise is true and the conclusion is false.

### **3.25 Predicate logic and quantifiers**

A predicate is a logical expression depending on one or more variables.

For example:

\\[ P(x)\equiv x>0 \\]

The universal quantifier:

\\[ \forall x\in A,\ P(x) \\]

states that every element satisfies the predicate.

The existential quantifier:

\\[ \exists x\in A,\ P(x) \\]

states that at least one element satisfies it.

Algorithm examples:

\\[ \forall i,\quad A[i]\ge0 \\]

Every array element is nonnegative.

\\[ \exists i,\quad A[i]=t \\]

The target exists in the array.

A sorted-array contract is:

\\[ \forall i\in\\{0,\ldots,n-2\\}, \quad A[i]\le A[i+1] \\]

### **3.26 Quantifier negation**

\\[ \neg\forall x\\,P(x) \equiv \exists x\\,\neg P(x) \\]

\\[ \neg\exists x\\,P(x) \equiv \forall x\\,\neg P(x) \\]

To disprove a universal correctness claim, a single counterexample is sufficient.

This is why a single failing input can invalidate an algorithm's claimed correctness, while many successful tests do not generally constitute a complete proof.

### **3.27 Vacuous truth**

For an empty domain:

\\[ \forall x\in\emptyset,\ P(x) \\]

is true.

There is no counterexample.

However:

\\[ \exists x\in\emptyset,\ P(x) \\]

is false.

Python reflects these semantics:

```python
all([])  # True
any([])  # False
```

An empty binary relation on an empty carrier set is reflexive, symmetric, antisymmetric and transitive.

On a nonempty carrier set, the empty relation is not reflexive.

### **3.28 Boolean algebra**

Boolean algebra operates over:

\\[ \mathbb B=\\{0,1\\} \\]

Its operations satisfy laws analogous to set algebra.

For a universe \\(U\\), every subset \\(A\\) can be represented by a characteristic function:

\\[ \chi_A:U\rightarrow\\{0,1\\} \\]

where:

\\[ \chi_A(x)= \begin{cases} 1,&x\in A\\\ 0,&x\notin A \end{cases} \\]

Consequently:

\\[ \chi\_{A\cup B}(x)=\chi_A(x)\lor\chi_B(x) \\]

\\[ \chi\_{A\cap B}(x)=\chi_A(x)\land\chi_B(x) \\]

This establishes the mathematical connection between sets, Boolean arrays, bitmaps and bitwise operations.

### **3.29 Directed reachability**

Given a directed graph:

\\[ G=(V,E) \\]

a vertex \\(v\\) is reachable from \\(u\\) if there exists a directed path from \\(u\\) to \\(v\\).

The positive-length transitive closure is:

\\[ R^+=\bigcup\_{k\ge1}R^k \\]

The reflexive-transitive closure is:

\\[ R^\*=I\cup R^+ \\]

where:

\\[ I=\\{(x,x):x\in V\\} \\]

The distinction is important:

- \\(R^+\\) requires at least one edge.
- \\(R^\*\\) permits a zero-length path.

### **3.30 Finite-state machines**

A deterministic finite automaton is formally represented as:

\\[ M=(Q,\Sigma,\delta,q_0,F) \\]

where:

| Symbol       | Meaning             |
| ------------ | ------------------- |
| \\(Q\\)      | Finite state set    |
| \\(\Sigma\\) | Input alphabet      |
| \\(\delta\\) | Transition function |
| \\(q_0\\)    | Initial state       |
| \\(F\\)      | Accepting state set |

The transition function is:

\\[ \delta:Q\times\Sigma\rightarrow Q \\]

A formal DFA has a total transition function.

Application workflow engines often use partial transition functions and reject unsupported state-event combinations.

We will implement that distinction explicitly in the banking laboratory.

## **04 — Internal architecture and memory layout**

### **4.1 Mathematical abstraction versus physical representation**

A mathematical set has no prescribed memory layout.

The same abstract set:

\\[ S=\\{1,3,5,7\\} \\]

can be represented using several different data structures.

**Sorted array**

1

3

5

7

Contiguous ordered elements; supports binary search.

**Hash table — illustrative layout**

—

1

—

3

—

5

—

7

Elements placed according to a hashing strategy.

**Bitmap**

0

0

1

1

0

2

1

3

0

4

1

5

0

6

1

7

Each bit indicates membership in a bounded integer universe.

**Binary search tree**

Ordered node-based representation; operation costs depend on tree height.

All four representations implement the same mathematical membership relation.

Their computational characteristics differ.

| Representation       | Membership          | Insertion                                                  | Space           |
| -------------------- | ------------------- | ---------------------------------------------------------- | --------------- |
| Unsorted array       | \\(O(n)\\)          | Amortized \\(O(1)\\) append, excluding uniqueness checking | \\(O(n)\\)      |
| Sorted array         | \\(O(\log n)\\)     | \\(O(n)\\)                                                 | \\(O(n)\\)      |
| Hash set             | Expected \\(O(1)\\) | Expected amortized \\(O(1)\\)                              | \\(O(n)\\)      |
| Balanced search tree | \\(O(\log n)\\)     | \\(O(\log n)\\)                                            | \\(O(n)\\)      |
| Bitmap               | \\(O(1)\\)          | \\(O(1)\\)                                                 | \\(O(U)\\) bits |

Here, \\(U\\) denotes the size of the indexed universe.

A bitmap is particularly efficient when the universe is bounded and relatively dense.

It can be extremely inefficient when identifiers are sparse and have very large numeric values.

### **4.2 Bitmap representation**

For a universe:

\\[ U=\\{0,1,\ldots,7\\} \\]

consider:

\\[ A=\\{0,2,4,6\\} \\]

\\[ B=\\{2,3,6,7\\} \\]

Represent membership using eight bits, with bit \\(i\\) corresponding to element \\(i\\).

```plaintext
Element index:   7 6 5 4 3 2 1 0

A:               0 1 0 1 0 1 0 1
B:               1 1 0 0 1 1 0 0
```

Set operations become bitwise operations:

```plaintext
Union:           1 1 0 1 1 1 0 1
Intersection:    0 1 0 0 0 1 0 0
Difference A-B:  0 0 0 1 0 0 0 1
Symmetric diff:  1 0 0 1 1 0 0 1
```

Mathematically:

\\[ A\cup B\leftrightarrow a\\;|\\;b \\]

\\[ A\cap B\leftrightarrow a\\;\\&\\;b \\]

\\[ A\triangle B\leftrightarrow a\\;\oplus\\;b \\]

\\[ A\setminus B\leftrightarrow a\\;\\&\\;\neg b \\]

### **4.3 Interactive bitmap laboratory**

Toggle membership bits to change either set.

**Set A**

70

61

50

41

30

21

10

01

{0, 2, 4, 6}

**Set B**

71

61

50

40

31

21

10

00

{2, 3, 6, 7}

**Union**

{0, 2, 3, 4, 6, 7}

11011101

**Intersection**

{2, 6}

01000100

**Difference A − B**

{0, 4}

00010001

**Symmetric difference**

{0, 3, 4, 7}

10011001

A set containing up to 64 possible integer elements can be represented by a single C# `ulong`.

Python's arbitrary-precision integers allow bitsets larger than a single machine word.

However, operations on arbitrarily large integers are not universally constant-time.

### **4.4 Bitmap memory calculation**

For a universe of one million possible identifiers:

\\[ U=1,000,000 \\]

a raw bitmap requires:

\\[ \left\lceil\frac{U}{8}\right\rceil =125,000\text{ bytes} \\]

Approximately:

\\[ 122.07\text{ KiB} \\]

An array of one million 64-bit integers requires:

\\[ 1,000,000\times8 =8,000,000\text{ bytes} \\]

Approximately 7.63 MiB.

These figures exclude container metadata, alignment and allocator overhead.

The bitmap is smaller in this dense-universe example, but it cannot directly represent arbitrary 64-bit identifiers without remapping or an impractically large universe.

### **4.5 Relation representations**

Consider:

\\[ R=\\{(0,1),(0,2),(1,2),(2,3)\\} \\]

on:

\\[ V=\\{0,1,2,3\\} \\]

The relation can be represented as an edge set:

```plaintext
{(0,1), (0,2), (1,2), (2,3)}
```

An adjacency list:

```plaintext
0 → [1,2]
1 → [2]
2 → [3]
3 → []
```

An adjacency matrix:

\\[ M= \begin{bmatrix} 0&1&1&0\\\ 0&0&1&0\\\ 0&0&0&1\\\ 0&0&0&0 \end{bmatrix} \\]

Or packed bitmap rows:

```plaintext
Row 0: 0110
Row 1: 0100
Row 2: 1000
Row 3: 0000
```

Each representation supports different operations efficiently.

### **4.6 Dense versus sparse relations**

Let:

\\[ n=|V|,\qquad m=|R| \\]

Relation density is:

\\[ \rho=\frac{m}{n^2} \\]

For a directed relation allowing self-edges:

\\[ 0\le\rho\le1 \\]

| Representation      | Space             | Edge membership                  | Enumerate outgoing edges      |
| ------------------- | ----------------- | -------------------------------- | ----------------------------- |
| Edge list           | \\(O(m)\\)        | \\(O(m)\\)                       | \\(O(m)\\) without indexing   |
| Hash edge set       | \\(O(m)\\)        | Expected \\(O(1)\\)              | \\(O(m)\\) without indexing   |
| Adjacency list      | \\(O(n+m)\\)      | \\(O(d(u))\\) for unsorted lists | \\(O(d(u))\\)                 |
| Adjacency hash sets | \\(O(n+m)\\)      | Expected \\(O(1)\\)              | \\(O(d(u))\\) logical entries |
| Boolean matrix      | \\(O(n^2)\\)      | \\(O(1)\\)                       | \\(O(n)\\)                    |
| Packed matrix       | \\(O(n^2)\\) bits | \\(O(1)\\) indexed bit access    | Representation-dependent      |

Here, \\(d(u)\\) is the outgoing degree of vertex \\(u\\).

For example, a directed graph with 100,000 vertices and 300,000 edges is sparse.

Its full adjacency matrix would contain:

\\[ 100000^2=10^{10} \\]

Boolean entries.

Even packed into bits, the matrix requires approximately 1.25 GB of raw storage.

An adjacency-list representation is usually much more appropriate for this graph.

### **4.7 Relation composition and Boolean matrix multiplication**

Given:

\\[ R\subseteq A\times B \\]

\\[ S\subseteq B\times C \\]

define:

\\[ S\circ R= \\{(a,c):\exists b,\ aRb\land bSc\\} \\]

The intermediate element \\(b\\) connects the two relations.

Using Boolean matrices:

\\[ M\_{S\circ R}[i,j] = \bigvee_k \left( M_R[i,k]\land M_S[k,j] \right) \\]

Unlike ordinary arithmetic matrix multiplication, this uses:

- AND instead of multiplication.
- OR instead of addition.

This operation is closely related to relational database joins and graph path computation.

### **4.8 Finite-state machine representation**

A deterministic transition function can be represented by:

```plaintext
State × Event → Next state
```

Possible physical implementations include:

| Representation                 | Appropriate use                   |
| ------------------------------ | --------------------------------- |
| Nested conditional expressions | Small transition systems          |
| Switch expression              | Small fixed state and event enums |
| Dictionary keyed by pair       | Sparse transition systems         |
| Two-dimensional array          | Dense finite transition systems   |
| Generated transition table     | Parsers and protocol engines      |

For a dense transition table with \\(q\\) states and \\(s\\) event symbols:

\\[ \text{Entries}=qs \\]

A dictionary is more suitable when only a small fraction of state-event combinations are valid.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Set union algorithm**

```plaintext
UNION(A, B)

    result ← empty set

    FOR each x IN A:
        INSERT x INTO result

    FOR each x IN B:
        INSERT x INTO result

    RETURN result
```

The insertion operation must preserve uniqueness.

For hash-set-backed implementations, expected time is:

\\[ O(|A|+|B|) \\]

assuming ordinary hashing behavior.

### **5.2 Set intersection algorithm**

```plaintext
INTERSECTION(A, B)

    IF SIZE(A) > SIZE(B):
        SWAP A AND B

    result ← empty set

    FOR each x IN A:

        IF x EXISTS IN B:

            INSERT x INTO result

    RETURN result
```

When both inputs are already hash sets, iterating over the smaller input minimizes the number of membership checks.

Expected time:

\\[ O(\min(|A|,|B|)) \\]

This bound excludes the cost of constructing the input hash sets.

### **5.3 Power-set enumeration**

Each subset corresponds to a binary inclusion vector.

For:

\\[ A=\\{a,b,c\\} \\]

| Mask | Subset            |
| ---- | ----------------- |
| 000  | \\(\emptyset\\)   |
| 001  | \\(\\{a\\}\\)     |
| 010  | \\(\\{b\\}\\)     |
| 011  | \\(\\{a,b\\}\\)   |
| 100  | \\(\\{c\\}\\)     |
| 101  | \\(\\{a,c\\}\\)   |
| 110  | \\(\\{b,c\\}\\)   |
| 111  | \\(\\{a,b,c\\}\\) |

Pseudocode:

```plaintext
POWER-SET(A)

    n ← LENGTH(A)

    FOR mask FROM 0 TO 2^n - 1:

        subset ← empty set

        FOR i FROM 0 TO n - 1:

            IF bit i of mask is 1:

                ADD A[i] TO subset

        EMIT subset
```

This requires distinct input elements to generate each mathematical subset exactly once.

### **5.4 Recursive subset generation**

The same search space can be represented as a binary decision tree.

At each level, the algorithm decides whether to exclude or include one element.

This is a foundational backtracking pattern.

### **5.5 Relation-property validation**

For a finite carrier set \\(V\\), reflexivity can be checked by examining every diagonal pair.

```plaintext
IS-REFLEXIVE(V, R)

    FOR each x IN V:

        IF (x,x) NOT IN R:

            RETURN false

    RETURN true
```

Symmetry:

```plaintext
IS-SYMMETRIC(R)

    FOR each (x,y) IN R:

        IF (y,x) NOT IN R:

            RETURN false

    RETURN true
```

Antisymmetry:

```plaintext
IS-ANTISYMMETRIC(R)

    FOR each (x,y) IN R:

        IF x ≠ y AND (y,x) IN R:

            RETURN false

    RETURN true
```

Transitivity:

```plaintext
IS-TRANSITIVE(R)

    FOR each (x,y) IN R:

        FOR each (u,z) IN R:

            IF y = u AND (x,z) NOT IN R:

                RETURN false

    RETURN true
```

The final algorithm is deliberately simple. Its worst-case pair-enumeration cost is quadratic in the number of relation edges.

### **5.6 Indexed transitivity checking**

Build an outgoing adjacency index:

\\[ N^+(x)=\\{y:xRy\\} \\]

Transitivity requires:

\\[ \forall(x,y)\in R,\quad N^+(y)\subseteq N^+(x) \\]

This produces:

```plaintext
FOR each edge (x,y):

    FOR each z IN outgoing[y]:

        IF z NOT IN outgoing[x]:

            RETURN false
```

The algorithm now enumerates actual two-edge paths rather than every pair of unrelated edges.

Its work depends on the graph's degree distribution.

### **5.7 Warshall's transitive closure algorithm**

Given a relation matrix \\(M\\), Warshall's algorithm computes reachability.

```plaintext
TRANSITIVE-CLOSURE(M)

    FOR k FROM 0 TO n - 1:

        FOR i FROM 0 TO n - 1:

            FOR j FROM 0 TO n - 1:

                M[i,j] ← M[i,j] OR
                         (M[i,k] AND M[k,j])

    RETURN M
```

The central recurrence is:

\\[ M\_{ij}^{(k)} = M\_{ij}^{(k-1)} \lor \left( M\_{ik}^{(k-1)} \land M\_{kj}^{(k-1)} \right) \\]

At stage \\(k\\), the algorithm allows vertex \\(k\\) as an additional intermediate vertex.

### **5.8 Packed-row Warshall optimization**

Instead of storing individual Boolean cells, store each row as a bitset.

If:

\\[ M[i,k]=1 \\]

then every vertex reachable from \\(k\\) is also reachable from \\(i\\).

Therefore:

\\[ row_i\leftarrow row_i\lor row_k \\]

Pseudocode:

```plaintext
FOR k FROM 0 TO n - 1:

    FOR i FROM 0 TO n - 1:

        IF bit k of row[i] is set:

            row[i] ← row[i] OR row[k]
```

This replaces an explicit inner loop over individual columns with a bitwise operation over a packed representation.

The optimization changes the physical representation and execution strategy, not the mathematical closure being computed.

## **06 — Step-by-step worked examples**

### **6.1 Banking customer set reconciliation**

Suppose:

\\[ R=\\{101,102,103,104\\} \\]

represents retail customers, and:

\\[ I=\\{103,104,105\\} \\]

represents investment customers.

Then:

| Operation                      | Result                          |
| ------------------------------ | ------------------------------- |
| All distinct customers         | \\(\\{101,102,103,104,105\\}\\) |
| Customers in both groups       | \\(\\{103,104\\}\\)             |
| Retail-only customers          | \\(\\{101,102\\}\\)             |
| Investment-only customers      | \\(\\{105\\}\\)                 |
| Customers in exactly one group | \\(\\{101,102,105\\}\\)         |

The inclusion-exclusion formula gives:

\\[ 4+3-2=5 \\]

distinct customers.

### **6.2 Relation classification**

Consider:

\\[ V=\\{0,1,2\\} \\]

\\[ R=\\{(0,0),(1,1),(2,2),(0,1),(1,2)\\} \\]

Its matrix is:

\\[ \begin{bmatrix} 1&1&0\\\ 0&1&1\\\ 0&0&1 \end{bmatrix} \\]

**Reflexive:** yes, every diagonal pair exists.

**Symmetric:** no, `(0,1)` exists but `(1,0)` does not.

**Antisymmetric:** yes, no distinct pair exists in both directions.

**Transitive:** no, `(0,1)` and `(1,2)` exist but `(0,2)` does not.

Adding:

\\[ (0,2) \\]

makes the relation a partial order.

It also becomes a total order on this particular carrier set.

### **6.3 Interactive relation-property analyzer**

### **Finite relation analyzer**

Carrier set: {0, 1, 2}. Toggle any matrix cell to add or remove an ordered pair.

0

1

2

0

110

1

011

2

001

Reflexive

True

Symmetric

False

Antisymmetric

True

Transitive

False

Total

False

Equivalence relation

False

Partial order

False

Total order

False

IdentityTotal orderUniversalEmpty

### **6.4 Function classification in banking**

Let:

\\[ A=\\{A_1,A_2,A_3,A_4\\} \\]

be bank accounts, and:

\\[ B=\\{B_1,B_2,B_3\\} \\]

be branches.

Define the servicing-branch function:

\\[ f(A_1)=B_1 \\]

\\[ f(A_2)=B_1 \\]

\\[ f(A_3)=B_2 \\]

\\[ f(A_4)=B_3 \\]

The mapping is:

- A total function, because every account has exactly one servicing branch.
- Not injective, because two accounts map to \\(B_1\\).
- Surjective, because every declared branch is represented.
- Not bijective.

If the business model allows an account to have multiple servicing branches, the relationship is no longer a function from accounts to individual branches. It could instead be modeled as a relation or as a function into the power set of branches.

### **6.5 Transitive closure execution**

Start with:

\\[ R=\\{(0,1),(1,2),(2,3)\\} \\]

Initial matrix:

\\[ M= \begin{bmatrix} 0&1&0&0\\\ 0&0&1&0\\\ 0&0&0&1\\\ 0&0&0&0 \end{bmatrix} \\]

When intermediate vertex 1 is allowed:

\\[ 0\rightarrow1\rightarrow2 \\]

Therefore, add `(0,2)`.

When intermediate vertex 2 is allowed:

\\[ 0\rightarrow2\rightarrow3 \\]

\\[ 1\rightarrow2\rightarrow3 \\]

Therefore, add `(0,3)` and `(1,3)`.

The final closure is:

\\[ R^+=\\{ (0,1),(0,2),(0,3), (1,2),(1,3),(2,3) \\} \\]

### **6.6 Interactive Warshall execution**

### **Warshall transitive closure simulator**

Initial graph: 0 → 1 → 2 → 3

**Initial relation**

0/4

0

1

2

3

0

## **0**

## **1**

## **0**

## **0**

1

## **0**

## **0**

## **1**

## **0**

2

## **0**

## **0**

## **0**

## **1**

3

## **0**

## **0**

## **0**

## **0**

Newly discovered reachability

Reachable ordered pairs: 3

PreviousNext stageReset

### **6.7 Finite-state banking workflow**

Consider a simplified payment lifecycle.

Example transition table:

| Current state | Event     | Next state |
| ------------- | --------- | ---------- |
| Created       | Validate  | Validated  |
| Validated     | Authorize | Authorized |
| Validated     | Reject    | Rejected   |
| Validated     | Cancel    | Cancelled  |
| Authorized    | Settle    | Settled    |
| Authorized    | Cancel    | Cancelled  |

Unsupported transitions are rejected.

For example:

```plaintext
Created + Settle → Invalid transition
```

A workflow engine can enforce these rules using a mathematical transition relation rather than scattering inconsistent conditions throughout application code.

## **07 — Correctness proofs and invariants**

### **7.1 Correctness of set union**

Let the input sets be \\(A\\) and \\(B\\).

The algorithm inserts every element of \\(A\\), followed by every element of \\(B\\), into a result set.

After processing the first \\(k\\) elements of the concatenated enumeration, the invariant is:

\\[ S_k=\\{x_0,x_1,\ldots,x\_{k-1}\\} \\]

where \\(S_k\\) denotes the distinct elements processed so far.

**Initialization**

Before processing any element:

\\[ S_0=\emptyset \\]

The invariant holds.

**Maintenance**

For the next element \\(x_k\\):

\\[ S\_{k+1}=S_k\cup\\{x_k\\} \\]

The result contains exactly the distinct elements encountered so far.

**Termination**

After processing both input sets:

\\[ S=A\cup B \\]

Therefore, the union algorithm is correct.

### **7.2 Correctness of set intersection**

Let the algorithm iterate over \\(A\\), testing membership in \\(B\\).

After processing a subset \\(P\subseteq A\\), maintain:

\\[ S=P\cap B \\]

If the next element \\(x\\) belongs to \\(B\\), insert it into \\(S\\).

Otherwise, leave \\(S\\) unchanged.

At termination:

\\[ P=A \\]

Therefore:

\\[ S=A\cap B \\]

Swapping the input sets to iterate over the smaller one is valid because intersection is commutative.

### **7.3 Proof of power-set cardinality**

We prove:

\\[ |\mathcal P(A)|=2^{|A|} \\]

using mathematical induction.

**Base case**

For:

\\[ |A|=0 \\]

the only subset is the empty set.

\\[ |\mathcal P(\emptyset)|=1=2^0 \\]

**Inductive hypothesis**

Assume every set of \\(n\\) elements has \\(2^n\\) subsets.

**Inductive step**

Let:

\\[ B=A\cup\\{x\\} \\]

where \\(x\notin A\\).

Every subset of \\(B\\) belongs to exactly one of two categories:

1. Subsets not containing \\(x\\).
2. Subsets containing \\(x\\).

The first category contains \\(2^n\\) subsets.

The second category is obtained by adding \\(x\\) to every subset of \\(A\\), so it also contains \\(2^n\\) subsets.

Thus:

\\[ |\mathcal P(B)| =2^n+2^n =2^{n+1} \\]

The theorem follows by induction.

### **7.4 Correctness of bitmask subset enumeration**

Let:

\\[ A=(a_0,a_1,\ldots,a\_{n-1}) \\]

be an enumeration of distinct elements.

Define:

\\[ g(b)=\\{a_i:b_i=1\\} \\]

where:

\\[ b\in\\{0,1\\}^n \\]

To prove the enumeration is complete and contains no duplicate subsets, establish that \\(g\\) is bijective.

**Injectivity**

If two bit vectors differ, there exists some position \\(i\\) where their bits differ.

Because the elements are distinct, exactly one corresponding subset contains \\(a_i\\).

Therefore, the subsets differ.

**Surjectivity**

For any subset \\(S\subseteq A\\), construct:

\\[ b_i= \begin{cases} 1,&a_i\in S\\\ 0,&a_i\notin S \end{cases} \\]

Then:

\\[ g(b)=S \\]

Thus every subset has exactly one bitmask representation.

### **7.5 Equivalence classes form a partition**

Let \\(\sim\\) be an equivalence relation on \\(A\\).

Define:

\\[ [x]=\\{y\in A:x\sim y\\} \\]

We must prove that the equivalence classes cover \\(A\\), are nonempty and are pairwise disjoint or equal.

**Nonempty and covering**

Reflexivity establishes:

\\[ x\sim x \\]

Therefore:

\\[ x\in[x] \\]

Every element belongs to at least one class.

**Disjointness**

Suppose:

\\[ [x]\cap[y]\ne\emptyset \\]

Then some \\(z\\) belongs to both classes:

\\[ x\sim z,\qquad y\sim z \\]

By symmetry:

\\[ z\sim y \\]

By transitivity:

\\[ x\sim y \\]

Now take any \\(w\in[x]\\).

Because \\(y\sim x\\) and \\(x\sim w\\):

\\[ y\sim w \\]

Thus:

\\[ [x]\subseteq[y] \\]

By the same argument:

\\[ [y]\subseteq[x] \\]

Therefore:

\\[ [x]=[y] \\]

Any two distinct equivalence classes are disjoint.

### **7.6 Correctness of the pigeonhole principle**

Assume \\(n\\) objects are assigned to \\(m\\) containers, with:

\\[ n>m \\]

Suppose every container holds at most one object.

Then the total number of objects cannot exceed:

\\[ m\times1=m \\]

This contradicts \\(n>m\\).

Therefore, at least one container must contain two or more objects.

A stronger form states that at least one container contains at least:

\\[ \left\lceil\frac nm\right\rceil \\]

objects, for \\(m>0\\).

This theorem is foundational to hashing, load distribution and combinatorial arguments.

### **7.7 Correctness of transitivity validation**

The definition is:

\\[ \forall x,y,z\in V,\quad (xRy\land yRz)\Rightarrow xRz \\]

The edge-pair algorithm examines every pair of relation edges.

Whenever their endpoints connect, it verifies the required composed edge.

If it returns false, it has found a concrete counterexample:

\\[ xRy\land yRz\land\neg xRz \\]

If it completes without finding such a counterexample, every relevant two-edge path satisfies the transitivity condition.

Therefore, the relation is transitive.

### **7.8 Warshall's loop invariant**

Let:

\\[ K_k=\\{0,1,\ldots,k-1\\} \\]

At the beginning of outer iteration \\(k\\), maintain:

> \\(M[i,j]\\) is true exactly when a positive-length directed path exists from \\(i\\) to \\(j\\) whose internal vertices belong to \\(K_k\\).

**Initialization**

For \\(k=0\\):

\\[ K_0=\emptyset \\]

A positive-length path without internal vertices consists of one direct edge.

The initial adjacency matrix therefore satisfies the invariant.

**Maintenance**

When vertex \\(k\\) becomes available as an intermediate vertex, a qualifying path either:

- Does not require \\(k\\) internally.
- Can be decomposed into a path from \\(i\\) to \\(k\\), followed by a path from \\(k\\) to \\(j\\).

This yields:

\\[ M\_{ij}'= M\_{ij}\lor(M\_{ik}\land M\_{kj}) \\]

If a path visits \\(k\\) repeatedly, redundant cycles can be removed so that a suitable decomposition still exists.

The in-place update is valid because, during stage \\(k\\), the truth values in row \\(k\\) and column \\(k\\) do not change under this recurrence:

\\[ M\_{ik}\lor(M\_{ik}\land M\_{kk})=M\_{ik} \\]

and:

\\[ M\_{kj}\lor(M\_{kk}\land M\_{kj})=M\_{kj} \\]

These identities follow from Boolean absorption.

**Termination**

After processing all \\(n\\) vertices, every vertex is permitted as an intermediate vertex.

Thus:

\\[ M[i,j]=1 \iff (i,j)\in R^+ \\]

### **7.9 Correctness of packed-row Warshall**

The scalar recurrence is:

\\[ M\_{ij}'=M\_{ij}\lor(M\_{ik}\land M\_{kj}) \\]

For fixed \\(i,k\\), there are two cases.

If:

\\[ M\_{ik}=0 \\]

then:

\\[ M\_{ij}'=M\_{ij} \\]

for every \\(j\\).

No row update is needed.

If:

\\[ M\_{ik}=1 \\]

then:

\\[ M\_{ij}'=M\_{ij}\lor M\_{kj} \\]

for every \\(j\\).

This is exactly a bitwise OR between packed rows \\(i\\) and \\(k\\).

Therefore, the packed-row implementation is mathematically equivalent to scalar Warshall.

### **7.10 Closure minimality**

The transitive closure \\(R^+\\) is the smallest transitive relation containing \\(R\\).

Let \\(S\\) be any transitive relation satisfying:

\\[ R\subseteq S \\]

Every path of length one belongs to \\(S\\).

By induction on path length, if a path from \\(x\\) to \\(y\\) belongs to \\(S\\), and an edge from \\(y\\) to \\(z\\) belongs to \\(R\subseteq S\\), then transitivity implies:

\\[ (x,z)\in S \\]

Thus every reachable pair belongs to \\(S\\).

Consequently:

\\[ R^+\subseteq S \\]

This establishes minimality.

Useful closure identities follow:

\\[ R\subseteq R^+ \\]

\\[ (R^+)^+=R^+ \\]

\\[ R\subseteq S\Rightarrow R^+\subseteq S^+ \\]

These are extensivity, idempotence and monotonicity.

### **7.11 Finite-state machine safety invariant**

Let the permitted transition relation be:

\\[ T\subseteq Q\times\Sigma\times Q \\]

The workflow invariant is:

> Every successfully applied event changes the state according to a transition contained in \\(T\\).

Initially:

\\[ q=q_0 \\]

For an event \\(e\\), the implementation checks whether:

\\[ (q,e,q')\in T \\]

If so, it assigns:

\\[ q\leftarrow q' \\]

Otherwise, it rejects the event without changing the state.

By induction over the successfully applied event sequence, every resulting state is reachable through permitted transitions.

This establishes transition safety.

It does not establish liveness. For example, the workflow may remain in `Validated` indefinitely if no further event arrives.

## **08 — Time and space complexity**

### **8.1 Set-operation complexity**

Assume two existing hash sets of sizes \\(n\\) and \\(m\\), with ordinary expected constant-time membership and insertion.

| Operation                      | Expected time            | Result space       |
| ------------------------------ | ------------------------ | ------------------ |
| Union                          | \\(O(n+m)\\)             | \\(O(n+m)\\)       |
| Intersection                   | \\(O(\min(n,m))\\)       | \\(O(\min(n,m))\\) |
| Difference \\(A\setminus B\\)  | \\(O(n)\\)               | \\(O(n)\\)         |
| Symmetric difference           | \\(O(n+m)\\)             | \\(O(n+m)\\)       |
| Subset test                    | \\(O(n)\\)               | \\(O(1)\\)         |
| Set equality                   | \\(O(n+m)\\) upper bound | \\(O(1)\\)         |
| Complement relative to \\(U\\) | \\(O(\|U\|)\\)           | \\(O(\|U\|)\\)     |

These are abstract algorithm bounds. Particular runtime implementations can also be affected by allocated capacity, deleted slots, resizing, hash computation and equality-comparison costs.

### **8.2 Cartesian-product complexity**

For:

\\[ |A|=n,\qquad |B|=m \\]

the product contains:

\\[ nm \\]

ordered pairs.

Explicit enumeration requires:

\\[ \Theta(nm) \\]

time.

Materializing all pairs requires:

\\[ \Theta(nm) \\]

result space.

A lazy generator can avoid storing the complete output, although it still requires quadratic output work when \\(n=m\\).

### **8.3 Power-set enumeration complexity**

There are:

\\[ 2^n \\]

subsets.

If the algorithm scans all \\(n\\) membership bits for every subset:

\\[ T(n)=\Theta(n2^n) \\]

The total number of element occurrences across all subsets is:

\\[ \sum\_{S\subseteq A}|S| =n2^{n-1} \\]

for \\(n\ge1\\).

Proof: each of the \\(n\\) elements belongs to exactly half of all subsets.

Consequently, explicitly materializing all subsets as collections requires:

\\[ \Theta(n2^n) \\]

total element storage.

A lazy iterator that retains only the current subset uses \\(O(n)\\) auxiliary space, excluding retained outputs.

### **8.4 Relation-property complexity**

Let:

\\[ n=|V|,\qquad m=|R| \\]

Assume expected constant-time hash membership.

| Property                   | Basic validation cost |
| -------------------------- | --------------------- |
| Reflexivity                | \\(O(n)\\)            |
| Irreflexivity              | \\(O(n)\\)            |
| Symmetry                   | \\(O(m)\\)            |
| Antisymmetry               | \\(O(m)\\)            |
| Transitivity by edge pairs | \\(O(m^2)\\)          |
| Totality                   | \\(O(n^2)\\)          |
| Equivalence relation       | \\(O(n+m^2)\\)        |
| Partial order              | \\(O(n+m^2)\\)        |

For a dense relation:

\\[ m=\Theta(n^2) \\]

The edge-pair transitivity checker can therefore require:

\\[ O(n^4) \\]

work.

This is not the best possible transitivity-validation algorithm.

### **8.5 Indexed transitivity complexity**

The number of two-edge paths is:

\\[ P_2= \sum\_{v\in V}d^-(v)d^+(v) \\]

where:

- \\(d^-(v)\\) is the incoming degree.
- \\(d^+(v)\\) is the outgoing degree.

An adjacency-indexed checker requires:

\\[ O(n+m+P_2) \\]

expected time, including construction of the adjacency index.

Since:

\\[ P_2\le n^3 \\]

its worst-case upper bound is cubic in the number of vertices.

For sparse graphs, the actual number of two-edge paths may be substantially smaller.

### **8.6 Warshall complexity**

The scalar algorithm has three nested loops.

\\[ T(n)=\Theta(n^3) \\]

for the unconditional scalar recurrence.

The conditional implementation that skips unreachable intermediate vertices has:

\\[ O(n^3) \\]

worst-case time and can perform less work for some inputs.

Matrix storage:

\\[ S(n)=\Theta(n^2) \\]

Boolean entries.

The packed implementation performs:

\\[ n^2 \\]

logical bit tests and at most:

\\[ n^2 \\]

row OR operations.

For a word-RAM representation using \\(w\\)-bit words, each packed row requires:

\\[ L=\left\lceil\frac nw\right\rceil \\]

words.

A row OR costs:

\\[ O(L) \\]

Therefore:

\\[ T(n)=O\left(n^2\left\lceil\frac nw\right\rceil\right) \\]

and packed matrix storage is:

\\[ O\left(n\left\lceil\frac nw\right\rceil\right) \\]

machine words.

For \\(n\\) much larger than \\(w\\), this is often expressed as:

\\[ O(n^3/w+n^2) \\]

This is a word-operation analysis, not a guarantee of a corresponding wall-clock speedup.

### **8.7 Reachability alternatives**

| Algorithm                    | Time                         | Suitable workload               |
| ---------------------------- | ---------------------------- | ------------------------------- |
| Single-source BFS or DFS     | \\(O(n+m)\\)                 | Reachability from one source    |
| BFS or DFS from every vertex | \\(O(n(n+m))\\)              | Sparse all-pairs reachability   |
| Scalar Warshall              | \\(O(n^3)\\)                 | Matrix-oriented dense relations |
| Packed Warshall              | \\(O(n^2\lceil n/w\rceil)\\) | Bit-parallel closure            |
| DAG-specific propagation     | Representation-dependent     | Acyclic dependency systems      |

A single-source graph traversal is preferable when only one reachability query is required.

Computing every reachable pair can be unnecessary.

### **8.8 Space-time trade-off**

Suppose a system repeatedly asks whether one permission role inherits another.

Two strategies are possible:

**On-demand traversal**

- Store direct inheritance edges.
- Execute a graph search for each query.
- Lower preprocessing cost.
- Potentially higher query latency.

**Precomputed transitive closure**

- Calculate every reachable role pair.
- Answer subsequent queries using indexed membership.
- Higher preprocessing and storage cost.
- Requires maintenance when relationships change.

The appropriate choice depends on:

\\[ \text{Query frequency} \\]

\\[ \text{Update frequency} \\]

\\[ \text{Graph size and density} \\]

\\[ \text{Memory and latency constraints} \\]

## **09 — Implementation from scratch in C#**

### **9.1 Implementation architecture**

We will implement a standalone discrete-mathematics laboratory containing:

| Component            | Responsibility                                     |
| -------------------- | -------------------------------------------------- |
| `FiniteSets`         | Set algebra, Cartesian products and power sets     |
| `FiniteRelation`     | Finite relation representation and property checks |
| `RelationProperties` | Structured mathematical classification             |
| `ClosureMetrics`     | Logical operation counters                         |
| `Program`            | Deterministic validation and worked examples       |

The mathematical algorithms are implemented directly. Standard hash sets, arrays and `BigInteger` provide supporting storage and numeric representations.

### **9.2 Complete standalone implementation**

Target .NET 8 or later.

```bash
dotnet new console -n DiscreteMathLab
cd DiscreteMathLab
```

Replace `Program.cs` with the following:

```csharp

using System;
using System.Collections.Generic;
using System.Linq;
using System.Numerics;

public static class FiniteSets
{
    public static HashSet<T> Union<T>(
        HashSet<T> a,
        HashSet<T> b)
        where T : notnull
    {
        RequireCompatibleComparers(a, b);

        var result = new HashSet<T>(a.Comparer);

        foreach (T x in a)
            result.Add(x);

        foreach (T x in b)
            result.Add(x);

        return result;
    }

    public static HashSet<T> Intersection<T>(
        HashSet<T> a,
        HashSet<T> b)
        where T : notnull
    {
        RequireCompatibleComparers(a, b);

        if (a.Count > b.Count)
            (a, b) = (b, a);

        var result = new HashSet<T>(a.Comparer);

        foreach (T x in a)
        {
            if (b.Contains(x))
                result.Add(x);
        }

        return result;
    }

    public static HashSet<T> Difference<T>(
        HashSet<T> a,
        HashSet<T> b)
        where T : notnull
    {
        RequireCompatibleComparers(a, b);

        var result = new HashSet<T>(a.Comparer);

        foreach (T x in a)
        {
            if (!b.Contains(x))
                result.Add(x);
        }

        return result;
    }

    public static HashSet<T> SymmetricDifference<T>(
        HashSet<T> a,
        HashSet<T> b)
        where T : notnull
    {
        return Union(
            Difference(a, b),
            Difference(b, a));
    }

    public static bool IsSubset<T>(
        HashSet<T> a,
        HashSet<T> b)
        where T : notnull
    {
        RequireCompatibleComparers(a, b);

        if (a.Count > b.Count)
            return false;

        foreach (T x in a)
        {
            if (!b.Contains(x))
                return false;
        }

        return true;
    }

    public static HashSet<T> Complement<T>(
        HashSet<T> universe,
        HashSet<T> a)
        where T : notnull
    {
        if (!IsSubset(a, universe))
        {
            throw new ArgumentException(
                "Set must belong to the universe.");
        }

        return Difference(universe, a);
    }

    public static IEnumerable<(T, U)>
        CartesianProduct<T, U>(
            IReadOnlyList<T> a,
            IReadOnlyList<U> b)
    {
        // Preconditions:
        // Inputs contain distinct elements.
        // Inputs remain stable during enumeration.

        foreach (T x in a)
        {
            foreach (U y in b)
                yield return (x, y);
        }
    }

    public static IEnumerable<T[]> PowerSet<T>(
        IReadOnlyList<T> items)
        where T : notnull
    {
        ArgumentNullException.ThrowIfNull(items);

        T[] snapshot = items.ToArray();

        if (snapshot.Length > 20)
        {
            throw new ArgumentException(
                "Laboratory limit: 20 elements.");
        }

        if (new HashSet<T>(snapshot).Count
            != snapshot.Length)
        {
            throw new ArgumentException(
                "Input elements must be distinct.");
        }

        return Enumerate(snapshot);
    }

    private static IEnumerable<T[]> Enumerate<T>(
        T[] items)
    {
        int count = 1 << items.Length;

        for (int mask = 0; mask < count; mask++)
        {
            var subset = new List<T>();

            for (int i = 0; i < items.Length; i++)
            {
                if ((mask & (1 << i)) != 0)
                    subset.Add(items[i]);
            }

            yield return subset.ToArray();
        }
    }

    private static void RequireCompatibleComparers<T>(
        HashSet<T> a,
        HashSet<T> b)
    {
        ArgumentNullException.ThrowIfNull(a);
        ArgumentNullException.ThrowIfNull(b);

        if (!Equals(a.Comparer, b.Comparer))
        {
            throw new ArgumentException(
                "Incompatible equality comparers.");
        }
    }
}

public readonly record struct RelationProperties(
    bool Reflexive,
    bool Symmetric,
    bool Antisymmetric,
    bool Transitive,
    bool Total)
{
    public bool Equivalence =>
        Reflexive && Symmetric && Transitive;

    public bool PartialOrder =>
        Reflexive && Antisymmetric && Transitive;

    public bool TotalOrder =>
        PartialOrder && Total;
}

public readonly record struct ClosureMetrics(
    long BitTests,
    long RowOrOperations
);

public sealed class FiniteRelation
{
    private readonly HashSet<(int, int)> _edges;

    public int Size { get; }

    public int EdgeCount => _edges.Count;

    public FiniteRelation(
        int size,
        IEnumerable<(int, int)> edges)
    {
        ArgumentNullException.ThrowIfNull(edges);

        if (size < 0)
            throw new ArgumentOutOfRangeException(
                nameof(size));

        Size = size;
        _edges = new HashSet<(int, int)>();

        foreach (var (x, y) in edges)
        {
            ValidateVertex(x);
            ValidateVertex(y);

            _edges.Add((x, y));
        }
    }

    private void ValidateVertex(int x)
    {
        if (x < 0 || x >= Size)
        {
            throw new ArgumentOutOfRangeException(
                nameof(x));
        }
    }

    public bool Contains(int x, int y)
    {
        ValidateVertex(x);
        ValidateVertex(y);

        return _edges.Contains((x, y));
    }

    public bool IsReflexive()
    {
        for (int i = 0; i < Size; i++)
        {
            if (!_edges.Contains((i, i)))
                return false;
        }

        return true;
    }

    public bool IsSymmetric()
    {
        foreach (var (x, y) in _edges)
        {
            if (!_edges.Contains((y, x)))
                return false;
        }

        return true;
    }

    public bool IsAntisymmetric()
    {
        foreach (var (x, y) in _edges)
        {
            if (x != y &&
                _edges.Contains((y, x)))
            {
                return false;
            }
        }

        return true;
    }

    public bool IsTransitiveReference()
    {
        foreach (var (x, y) in _edges)
        {
            foreach (var (u, z) in _edges)
            {
                if (y == u &&
                    !_edges.Contains((x, z)))
                {
                    return false;
                }
            }
        }

        return true;
    }

    public bool IsTransitiveIndexed()
    {
        var outgoing = new HashSet<int>[Size];

        for (int i = 0; i < Size; i++)
            outgoing[i] = new HashSet<int>();

        foreach (var (x, y) in _edges)
            outgoing[x].Add(y);

        foreach (var (x, y) in _edges)
        {
            foreach (int z in outgoing[y])
            {
                if (!outgoing[x].Contains(z))
                    return false;
            }
        }

        return true;
    }

    public bool IsTotal()
    {
        for (int x = 0; x < Size; x++)
        {
            for (int y = x; y < Size; y++)
            {
                if (!_edges.Contains((x, y)) &&
                    !_edges.Contains((y, x)))
                {
                    return false;
                }
            }
        }

        return true;
    }

    public RelationProperties Classify()
    {
        return new RelationProperties(
            IsReflexive(),
            IsSymmetric(),
            IsAntisymmetric(),
            IsTransitiveIndexed(),
            IsTotal());
    }

    public FiniteRelation ScalarClosure(
        bool reflexive = false)
    {
        var matrix = new bool[Size, Size];

        foreach (var (x, y) in _edges)
            matrix[x, y] = true;

        if (reflexive)
        {
            for (int i = 0; i < Size; i++)
                matrix[i, i] = true;
        }

        for (int k = 0; k < Size; k++)
        {
            for (int i = 0; i < Size; i++)
            {
                if (!matrix[i, k])
                    continue;

                for (int j = 0; j < Size; j++)
                {
                    matrix[i, j] =
                        matrix[i, j] || matrix[k, j];
                }
            }
        }

        var result = new List<(int, int)>();

        for (int i = 0; i < Size; i++)
        {
            for (int j = 0; j < Size; j++)
            {
                if (matrix[i, j])
                    result.Add((i, j));
            }
        }

        return new FiniteRelation(Size, result);
    }

    public (
        FiniteRelation Relation,
        ClosureMetrics Metrics
    ) PackedClosure(bool reflexive = false)
    {
        var rows = new BigInteger[Size];

        foreach (var (x, y) in _edges)
            rows[x] |= BigInteger.One << y;

        if (reflexive)
        {
            for (int i = 0; i < Size; i++)
                rows[i] |= BigInteger.One << i;
        }

        long bitTests = 0;
        long rowOrs = 0;

        for (int k = 0; k < Size; k++)
        {
            BigInteger mask = BigInteger.One << k;

            for (int i = 0; i < Size; i++)
            {
                bitTests++;

                if ((rows[i] & mask)
                    != BigInteger.Zero)
                {
                    rows[i] |= rows[k];
                    rowOrs++;
                }
            }
        }

        var result = new List<(int, int)>();

        for (int i = 0; i < Size; i++)
        {
            for (int j = 0; j < Size; j++)
            {
                if ((rows[i] &
                    (BigInteger.One << j))
                    != BigInteger.Zero)
                {
                    result.Add((i, j));
                }
            }
        }

        return (
            new FiniteRelation(Size, result),
            new ClosureMetrics(bitTests, rowOrs)
        );
    }

    public bool SameRelation(FiniteRelation other)
    {
        return Size == other.Size &&
            _edges.SetEquals(other._edges);
    }

    public IEnumerable<(int, int)> Edges()
    {
        // Deterministic presentation order.
        return _edges
            .OrderBy(e => e.Item1)
            .ThenBy(e => e.Item2);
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
        var a = new HashSet<int> { 1, 2, 3 };
        var b = new HashSet<int> { 3, 4, 5 };

        Require(
            FiniteSets.Union(a, b).SetEquals(
                new[] { 1, 2, 3, 4, 5 }),
            "Union failure.");

        Require(
            FiniteSets.Intersection(a, b)
                .SetEquals(new[] { 3 }),
            "Intersection failure.");

        Require(
            FiniteSets.Difference(a, b)
                .SetEquals(new[] { 1, 2 }),
            "Difference failure.");

        Require(
            FiniteSets.PowerSet(
                new[] { 1, 2, 3 }).Count() == 8,
            "Power-set failure.");

        var relation = new FiniteRelation(
            4,
            new[] { (0, 1), (1, 2), (2, 3) });

        Require(
            !relation.IsTransitiveReference(),
            "Unexpected transitivity.");

        var scalar = relation.ScalarClosure();
        var packed = relation.PackedClosure();

        Require(
            scalar.SameRelation(packed.Relation),
            "Closure mismatch.");

        Require(
            packed.Relation.EdgeCount == 6,
            "Incorrect closure size.");

        Require(
            packed.Relation.IsTransitiveIndexed(),
            "Closure must be transitive.");

        Require(
            packed.Metrics.BitTests == 16,
            "Unexpected operation count.");

        foreach (var edge in packed.Relation.Edges())
            Console.WriteLine(edge);

        Console.WriteLine(packed.Metrics);

        Console.WriteLine(
            "Deterministic validation passed.");
    }
}

```

### **9.3 Expected output**

```plaintext
(0, 1)
(0, 2)
(0, 3)
(1, 2)
(1, 3)
(2, 3)

ClosureMetrics {
    BitTests = 16,
    RowOrOperations = 6
}

Deterministic validation passed.
```

The output formatting of the record may differ slightly.

### **9.4 Equality comparer contracts**

Mathematical set operations assume a consistent notion of element equality.

In C#:

```csharp
var a = new HashSet<string>(
    StringComparer.Ordinal);

var b = new HashSet<string>(
    StringComparer.OrdinalIgnoreCase);
```

These sets do not necessarily represent the same equality semantics.

For example:

```plaintext
"ACCOUNT-01"
"account-01"
```

are distinct under ordinal case-sensitive equality but equivalent under ordinal case-insensitive equality.

Our implementation conservatively requires comparer compatibility.

Comparer-object equality is not a complete mathematical test for whether two arbitrary custom comparers implement equivalent semantics. Production APIs should explicitly define and control their equality policy.

### **9.5 Why&#x20;**`BigInteger`**&#x20;is used**

A `ulong` can represent a set of up to 64 indexed elements.

For larger relations, `BigInteger` provides an accessible packed-row representation without manually implementing a dynamic array of machine words.

```csharp
rows[x] |= BigInteger.One << y;
```

This sets the bit corresponding to vertex \\(y\\).

```csharp
rows[i] |= rows[k];
```

This merges the reachable vertices of row \\(k\\) into row \\(i\\).

`BigInteger` is immutable. Operations can allocate or copy internal storage, so it is not necessarily as efficient as an explicitly mutable packed `ulong[]` representation.

### **9.6 Fixed-width bitmap boundary**

C# shift operations require careful handling.

For example:

```csharp
ulong mask = 1UL << 64;
```

does not create a 65-bit value. C# masks the shift count for fixed-width integral operands.

Therefore, a 64-bit bitmap API must validate that every element index belongs to:

\\[ [0,63] \\]

The standalone relation implementation uses `BigInteger` to avoid this particular fixed-width limitation.

### **9.7 C# execution status**

The available execution environment does not contain the `dotnet` executable.

The C# implementation and deterministic test program have therefore not been compiled or executed here. The output above is derived from the algorithm and its mathematical contract.

## **10 — Implementation from scratch in Python**

### **10.1 Python representation choices**

| Mathematical structure | Python representation               |
| ---------------------- | ----------------------------------- |
| Finite set             | `set`                               |
| Immutable set          | `frozenset`                         |
| Multiset               | Dictionary of multiplicities        |
| Ordered pair           | `tuple`                             |
| Binary relation        | `set[tuple[int, int]]`              |
| Function               | Dictionary                          |
| Adjacency matrix       | Nested lists                        |
| Packed relation row    | Arbitrary-precision integer         |
| Transition function    | Dictionary keyed by state and event |

Python provides concise representations, but their equality, hashing, mutability and numeric semantics must still match the mathematical contract.

### **10.2 Complete standalone implementation**

The following listing targets Python 3.10 or later.

```python

from dataclasses import dataclass
from collections import Counter


def set_union(a, b):

    result = set()

    for x in a:
        result.add(x)

    for x in b:
        result.add(x)

    return result


def set_intersection(a, b):

    if len(a) > len(b):
        a, b = b, a

    result = set()

    for x in a:
        if x in b:
            result.add(x)

    return result


def set_difference(a, b):

    result = set()

    for x in a:
        if x not in b:
            result.add(x)

    return result


def symmetric_difference(a, b):

    return set_union(
        set_difference(a, b),
        set_difference(b, a)
    )


def is_subset(a, b):

    if len(a) > len(b):
        return False

    for x in a:
        if x not in b:
            return False

    return True


def complement(universe, a):

    if not is_subset(a, universe):
        raise ValueError(
            "Set is outside the universe"
        )

    return set_difference(universe, a)


def cartesian_product(a, b):

    # Preconditions:
    # a and b are finite, reiterable collections
    # of distinct elements.

    for x in a:
        for y in b:
            yield x, y


def power_set(items):

    snapshot = tuple(items)

    if len(snapshot) > 20:
        raise ValueError(
            "Laboratory limit: 20 elements"
        )

    if len(set(snapshot)) != len(snapshot):
        raise ValueError(
            "Elements must be distinct"
        )

    def enumerate_subsets():

        n = len(snapshot)

        for mask in range(1 << n):

            subset = []

            for i in range(n):

                if mask & (1 << i):
                    subset.append(snapshot[i])

            yield frozenset(subset)

    return enumerate_subsets()


def multiset_operations(a, b):

    ca = Counter(a)
    cb = Counter(b)

    keys = set(ca) | set(cb)

    union = {}
    intersection = {}
    addition = {}
    difference = {}

    for x in keys:

        p = ca[x]
        q = cb[x]

        union[x] = max(p, q)
        addition[x] = p + q

        if min(p, q) > 0:
            intersection[x] = min(p, q)

        if p > q:
            difference[x] = p - q

    return {
        "union": union,
        "intersection": intersection,
        "addition": addition,
        "difference": difference
    }


@dataclass(frozen=True)
class RelationProperties:

    reflexive: bool
    symmetric: bool
    antisymmetric: bool
    transitive: bool
    total: bool

    @property
    def equivalence(self):

        return (
            self.reflexive
            and self.symmetric
            and self.transitive
        )

    @property
    def partial_order(self):

        return (
            self.reflexive
            and self.antisymmetric
            and self.transitive
        )

    @property
    def total_order(self):

        return self.partial_order and self.total


@dataclass(frozen=True)
class ClosureMetrics:

    bit_tests: int
    row_or_operations: int


@dataclass(frozen=True)
class FiniteRelation:

    size: int
    edges: frozenset

    def __init__(self, size, edges):

        if type(size) is not int or size < 0:
            raise ValueError(
                "Invalid carrier size"
            )

        checked = set()

        for x, y in edges:

            if (
                type(x) is not int
                or type(y) is not int
                or not 0 <= x < size
                or not 0 <= y < size
            ):
                raise ValueError(
                    "Edge outside carrier set"
                )

            checked.add((x, y))

        object.__setattr__(
            self, "size", size
        )

        object.__setattr__(
            self, "edges", frozenset(checked)
        )

    def is_reflexive(self):

        for x in range(self.size):

            if (x, x) not in self.edges:
                return False

        return True

    def is_symmetric(self):

        for x, y in self.edges:

            if (y, x) not in self.edges:
                return False

        return True

    def is_antisymmetric(self):

        for x, y in self.edges:

            if x != y and (y, x) in self.edges:
                return False

        return True

    def is_transitive_reference(self):

        for x, y in self.edges:

            for u, z in self.edges:

                if (
                    y == u
                    and (x, z) not in self.edges
                ):
                    return False

        return True

    def is_transitive_indexed(self):

        outgoing = [
            set()
            for _ in range(self.size)
        ]

        for x, y in self.edges:
            outgoing[x].add(y)

        for x, y in self.edges:

            for z in outgoing[y]:

                if z not in outgoing[x]:
                    return False

        return True

    def is_total(self):

        for x in range(self.size):

            for y in range(x, self.size):

                if (
                    (x, y) not in self.edges
                    and (y, x) not in self.edges
                ):
                    return False

        return True

    def classify(self):

        return RelationProperties(
            reflexive=self.is_reflexive(),
            symmetric=self.is_symmetric(),
            antisymmetric=self.is_antisymmetric(),
            transitive=self.is_transitive_indexed(),
            total=self.is_total()
        )

    def scalar_closure(self, reflexive=False):

        n = self.size

        matrix = [
            [False] * n
            for _ in range(n)
        ]

        for x, y in self.edges:
            matrix[x][y] = True

        if reflexive:

            for i in range(n):
                matrix[i][i] = True

        for k in range(n):

            for i in range(n):

                if matrix[i][k]:

                    for j in range(n):

                        matrix[i][j] = (
                            matrix[i][j]
                            or matrix[k][j]
                        )

        result = {
            (i, j)
            for i in range(n)
            for j in range(n)
            if matrix[i][j]
        }

        return FiniteRelation(n, result)

    def packed_closure(self, reflexive=False):

        n = self.size
        rows = [0] * n

        for x, y in self.edges:
            rows[x] |= 1 << y

        if reflexive:

            for i in range(n):
                rows[i] |= 1 << i

        bit_tests = 0
        row_ors = 0

        for k in range(n):

            mask = 1 << k

            for i in range(n):

                bit_tests += 1

                if rows[i] & mask:

                    rows[i] |= rows[k]

                    row_ors += 1

        result = {
            (i, j)
            for i in range(n)
            for j in range(n)
            if rows[i] & (1 << j)
        }

        return (
            FiniteRelation(n, result),
            ClosureMetrics(bit_tests, row_ors)
        )


if __name__ == "__main__":

    a = {1, 2, 3}
    b = {3, 4, 5}

    assert set_union(a, b) == {1, 2, 3, 4, 5}

    assert set_intersection(a, b) == {3}

    assert set_difference(a, b) == {1, 2}

    assert len(list(power_set([1, 2, 3]))) == 8

    relation = FiniteRelation(
        4,
        [(0, 1), (1, 2), (2, 3)]
    )

    scalar = relation.scalar_closure()

    packed, metrics = relation.packed_closure()

    assert scalar == packed

    assert len(packed.edges) == 6

    assert packed.is_transitive_indexed()

    assert metrics.bit_tests == 16

    print(sorted(packed.edges))
    print(metrics)

    print("Deterministic validation passed.")

```

### **10.3 Python integer equality caveat**

Python considers:

```python
True == 1
```

to be true.

They also have compatible hash values.

Consequently:

```python
len({True, 1})
```

returns one.

Similarly:

```python
len({1, 1.0})
```

returns one.

This behavior is consistent with Python's numeric equality model but may violate a domain-specific identity contract.

For financial identifiers and finite relation vertices, the implementation explicitly requires ordinary integers:

```python
type(x) is int
```

rather than:

```python
isinstance(x, int)
```

The generic set helpers, by contrast, intentionally retain ordinary Python equality semantics.

### **10.4 Independent transitive-closure oracle**

To validate Warshall, we need a reference algorithm based on a different computational strategy.

Start with \\(R\\) and repeatedly add every implied two-edge connection until no additional edges can be discovered.

```python
def closure_oracle(size, edges):

    result = set(edges)

    while True:

        additions = {
            (x, z)
            for x, y in result
            for u, z in result
            if y == u
        }

        expanded = result | additions

        if expanded == result:
            return result

        result = expanded
```

This is a fixed-point algorithm.

The relation grows monotonically:

\\[ R_0\subseteq R_1\subseteq R_2 \subseteq\cdots \\]

Because the carrier is finite, at most \\(n^2\\) distinct ordered pairs can exist.

Eventually:

\\[ R\_{k+1}=R_k \\]

At this point, the relation is transitive.

This oracle is inefficient for large dense relations but useful for independent correctness validation.

### **10.5 Exhaustive relation validation**

For a carrier of size \\(n\\), there are:

\\[ 2^{n^2} \\]

possible relations.

We can exhaustively validate every relation on carrier sizes zero through three.

| Carrier size | Possible relations |
| ------------ | ------------------ |
| 0            | 1                  |
| 1            | 2                  |
| 2            | 16                 |
| 3            | 512                |
| **Total**    | **531**            |

For each relation, compare:

1. Packed Warshall closure.
2. Independent fixed-point closure.
3. Direct transitivity classification.
4. Whether closure changes the original relation.

The mathematical property is:

\\[ R\text{ is transitive} \iff R^+=R \\]

### **10.6 Actual executed validation results**

I executed an exhaustive experiment using compact Python implementations of relation classification, packed Warshall and the independent fixed-point oracle.

Relations exhaustively validated

# **531 / 531**

Assertion failures

# **0**

Equivalence relations found

# **9**

Partial orders found

# **24**

The experiment also identified 187 transitive relations across the four carrier sizes.

| Validation parameter                     | Actual configuration           |
| ---------------------------------------- | ------------------------------ |
| Runtime                                  | CPython 3.13.5                 |
| Architecture                             | x86-64                         |
| Carrier sizes                            | 0, 1, 2, 3                     |
| Input generation                         | Exhaustive bitmask enumeration |
| Random seed                              | Not applicable                 |
| Closure oracle                           | Repeated relation composition  |
| Closure mismatches                       | 0                              |
| Transitivity/closure identity mismatches | 0                              |

The counts include the empty relation on the empty carrier.

### **10.7 Reproduce the executed experiment**

The following compact kernels correspond to the actual validation experiment.

```python

from itertools import product


def properties(n, r):

    reflexive = all(
        (i, i) in r
        for i in range(n)
    )

    symmetric = all(
        (b, a) in r
        for a, b in r
    )

    antisymmetric = all(
        a == b or (b, a) not in r
        for a, b in r
    )

    transitive = all(
        (a, d) in r
        for a, b in r
        for c, d in r
        if b == c
    )

    return (
        reflexive,
        symmetric,
        antisymmetric,
        transitive
    )


def packed_closure(n, r):

    rows = [0] * n

    for a, b in r:
        rows[a] |= 1 << b

    for k in range(n):

        for i in range(n):

            if rows[i] >> k & 1:
                rows[i] |= rows[k]

    return {
        (i, j)
        for i in range(n)
        for j in range(n)
        if rows[i] >> j & 1
    }


def closure_oracle(n, r):

    result = set(r)

    while True:

        expanded = result | {
            (a, d)
            for a, b in result
            for c, d in result
            if b == c
        }

        if expanded == result:
            return result

        result = expanded


total = 0
equivalences = 0
partial_orders = 0
transitive_relations = 0

for n in range(4):

    pairs = list(
        product(range(n), repeat=2)
    )

    for mask in range(1 << len(pairs)):

        relation = {
            p
            for i, p in enumerate(pairs)
            if mask >> i & 1
        }

        ref, sym, anti, trans = properties(
            n, relation
        )

        actual = packed_closure(n, relation)

        expected = closure_oracle(n, relation)

        assert actual == expected

        assert trans == (actual == relation)

        equivalences += ref and sym and trans

        partial_orders += ref and anti and trans

        transitive_relations += trans

        total += 1


print("Relations:", total)
print("Equivalence relations:", equivalences)
print("Partial orders:", partial_orders)
print("Transitive relations:", transitive_relations)

```

Actual output:

```plaintext
Relations: 531
Equivalence relations: 9
Partial orders: 24
Transitive relations: 187
```

### **10.8 Mathematical cross-check using Bell numbers**

The number of equivalence relations on a labeled \\(n\\)-element set equals the number of its partitions.

These counts are called Bell numbers.

| n | Bell number |
| - | ----------- |
| 0 | 1           |
| 1 | 1           |
| 2 | 2           |
| 3 | 5           |
| 4 | 15          |
| 5 | 52          |
| 6 | 203         |

Across carrier sizes zero through three:

\\[ 1+1+2+5=9 \\]

This agrees with the executed experiment.

Similarly, the counts of partial orders on labeled sets of sizes zero through three are:

\\[ 1,\ 1,\ 3,\ 19 \\]

Their sum is:

\\[ 24 \\]

This provides an additional combinatorial cross-check of the classification results.

### **10.9 Deterministic regression fixtures**

| Carrier        | Relation                       | Expected classification                                 |
| -------------- | ------------------------------ | ------------------------------------------------------- |
| Empty          | Empty                          | Equivalence and partial order                           |
| One element    | Empty                          | Not reflexive; transitive                               |
| Three elements | Identity                       | Equivalence and partial order                           |
| Three elements | Universal relation             | Equivalence, not antisymmetric                          |
| Three elements | Integer \\(\le\\)              | Total order                                             |
| Three elements | Directed chain without closure | Not transitive                                          |
| Three elements | Directed cycle                 | Not antisymmetric if closed into universal reachability |

The distinction between the empty carrier and a nonempty carrier with no edges is particularly important.

### **10.10 Additional metamorphic tests**

Using the standalone `FiniteRelation` implementation:

```python
def validate_closure_properties(relation):

    closure, _ = relation.packed_closure()

    # Extensivity.
    assert relation.edges <= closure.edges

    # Transitivity.
    assert closure.is_transitive_indexed()

    # Idempotence.
    repeated, _ = closure.packed_closure()

    assert repeated == closure

    # Agreement with scalar Warshall.
    assert closure == relation.scalar_closure()

    # Reflexive-transitive closure.
    reflexive, _ = relation.packed_closure(
        reflexive=True
    )

    assert reflexive.is_reflexive()
    assert reflexive.is_transitive_indexed()

    expected = closure.edges | {
        (i, i)
        for i in range(relation.size)
    }

    assert reflexive.edges == expected
```

Additional set-algebra properties:

```python
def validate_set_properties(a, b, c, universe):

    assert set_union(a, b) == set_union(b, a)

    assert set_intersection(a, b) == (
        set_intersection(b, a)
    )

    assert set_union(a, a) == a

    assert set_intersection(a, a) == a

    assert set_union(a, set()) == a

    assert set_intersection(a, set()) == set()

    assert set_intersection(
        a, set_union(b, c)
    ) == set_union(
        set_intersection(a, b),
        set_intersection(a, c)
    )

    assert complement(
        universe, set_union(a, b)
    ) == set_intersection(
        complement(universe, a),
        complement(universe, b)
    )
```

These additional listings are provided for local execution. They were not part of the actual exhaustive experiment.

## **11 — Standard library and source-code investigation**

### **11.1 C#&#x20;**`HashSet<T>`

The .NET standard library already provides implementations of common set operations.

```csharp
var a = new HashSet<int> { 1, 2, 3 };
var b = new HashSet<int> { 3, 4, 5 };

var result = new HashSet<int>(a);

result.UnionWith(b);
```

The resulting set contains:

```plaintext
1, 2, 3, 4, 5
```

Relevant APIs:

| API                   | Mathematical operation |
| --------------------- | ---------------------- |
| `UnionWith`           | Union                  |
| `IntersectWith`       | Intersection           |
| `ExceptWith`          | Difference             |
| `SymmetricExceptWith` | Symmetric difference   |
| `IsSubsetOf`          | Subset                 |
| `IsProperSubsetOf`    | Proper subset          |
| `IsSupersetOf`        | Superset               |
| `SetEquals`           | Set equality           |
| `Overlaps`            | Nonempty intersection  |

An important distinction is that methods such as `UnionWith` modify the receiving set.

```csharp
a.UnionWith(b);
```

This changes `a`.

Our standalone set-operation functions return new sets instead, preserving their inputs.

### **11.2 C# hash-set internal architecture**

Conceptually, `HashSet<T>` maintains:

```plaintext
HashSet<T>
│
├── Bucket array
│
├── Entry array
│   ├── Hash code
│   ├── Collision-chain information
│   └── Stored value
│
├── Equality comparer
│
├── Count and capacity information
│
└── Free-entry management
```

The hash code determines where the implementation initially searches.

Equality determines whether two values represent the same set element.

A hash collision does not establish equality.

The required hash/equality contract is:

\\[ x=y\Rightarrow h(x)=h(y) \\]

The converse is not required:

\\[ h(x)=h(y)\not\Rightarrow x=y \\]

### **11.3 Mutable keys and representation invariants**

Consider a mutable object whose hash code depends on an editable identifier.

If the identifier changes after insertion into a hash set, the object's new hash code may no longer correspond to its original storage location.

Conceptually:

```plaintext
Insert object with ID = 101
    ↓
Stored according to hash(101)
    ↓
Modify ID to 202
    ↓
Lookup searches according to hash(202)
```

The mathematical set membership abstraction has now been undermined by violating the physical data structure's representation requirements.

Use immutable keys or ensure that equality-relevant fields remain stable while objects are stored in hash-based collections.

### **11.4 Python set operations**

Python supports mathematical set algebra directly.

```python
a = {1, 2, 3}
b = {3, 4, 5}

union = a | b

intersection = a & b

difference = a - b

symmetric_difference = a ^ b

subset = a <= b
```

Equivalent method forms include:

```python
a.union(b)

a.intersection(b)

a.difference(b)

a.symmetric_difference(b)

a.issubset(b)
```

Mutation semantics differ:

```python
c = a | b
```

creates a new set.

```python
a |= b
```

updates the existing set.

### **11.5 CPython set architecture**

CPython implements sets using a hash-table representation with open addressing.

A conceptual table contains:

```plaintext
Slot
├── Key reference
└── Cached hash
```

Slots can be:

- Unused.
- Occupied by an active key.
- Marked as deleted.

Deleted-slot markers allow lookup probe sequences to remain valid after removal.

The implementation uses probing strategies and resizing to maintain efficient lookup under ordinary workloads.

Detailed collision resolution, probe sequences, tombstones and load-factor mathematics will be studied in the dedicated hash-table lessons.

### **11.6 Python&#x20;**`frozenset`

A `frozenset` is immutable and hashable, provided its elements are hashable.

This permits mathematical sets of sets.

```python
subsets = {
    frozenset(),
    frozenset({1}),
    frozenset({2}),
    frozenset({1, 2})
}
```

An ordinary mutable `set` cannot be inserted as an element of another ordinary set.

```python
# Raises TypeError.
invalid = {{1, 2}, {3, 4}}
```

The immutability requirement protects hash-table invariants.

### **11.7 Python&#x20;**`Counter`**&#x20;as a multiset**

```python
from collections import Counter

a = Counter([5, 5, 5, 7])
b = Counter([5, 5, 9])
```

The mathematical operations correspond to:

| Operation             | Python    |
| --------------------- | --------- |
| Maximum multiplicity  | `a \\| b` |
| Minimum multiplicity  | `a & b`   |
| Addition              | `a + b`   |
| Truncated subtraction | `a - b`   |

However, `Counter` can also store zero or negative counts.

```python
c = Counter({"A": -2, "B": 0})
```

Such a counter is not directly a classical multiset with strictly positive stored multiplicities.

When using `Counter` as a mathematical multiset, define whether nonpositive counts are permitted, normalized or rejected.

### **11.8&#x20;**`itertools.product`

The Cartesian product is available through:

```python
from itertools import product

result = product(
    [1, 2],
    ["a", "b", "c"]
)

print(list(result))
```

Output:

```plaintext
[(1, 'a'), (1, 'b'), (1, 'c'),
 (2, 'a'), (2, 'b'), (2, 'c')]
```

The output is generated incrementally, but `itertools.product` consumes and stores its input pools before generating combinations.

It is therefore not appropriate for arbitrary infinite input iterables.

It also preserves duplicate input occurrences. Deduplication is required when the intended mathematical input is a set rather than a sequence.

### **11.9 Python arbitrary-precision integer internals**

A Python integer is represented internally using a sign and a sequence of numeric digits or limbs.

Conceptually:

\\[ x=s\sum\_{i=0}^{L-1}d_iB^i \\]

where:

- \\(s\\) is the sign.
- \\(B\\) is an internal power-of-two base.
- \\(d_i\\) are representation digits.

Inspect the runtime's digit configuration with:

```python
import sys

print(sys.int_info)
```

On common 64-bit CPython builds, each internal digit carries 30 value bits.

When we execute:

```python
rows[i] |= rows[k]
```

CPython performs the bitwise operation across the internal integer representation in native code.

This can avoid a large number of interpreted Python-level loop iterations.

It does not eliminate the underlying work of processing the packed digits.

### **11.10 Source-code investigation targets**

The following pinned source files are useful for studying the supporting representations.

| Runtime        | Source                                                                                                                                                            | Investigation                                         |
| -------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------- |
| .NET 8         | [HashSet.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/HashSet.cs?utm_source=chatgpt.com) | Hash-set storage and set operations                   |
| .NET 8         | [BigInteger.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Runtime.Numerics/src/System/Numerics/BigInteger.cs?utm_source=chatgpt.com)     | Arbitrary-precision arithmetic and bitwise operations |
| .NET 8         | [BitArray.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Collections/src/System/Collections/BitArray.cs?utm_source=chatgpt.com)           | Packed Boolean collections                            |
| CPython 3.13.5 | [setobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/setobject.c?utm_source=chatgpt.com)                                                          | Set probing, insertion and algebra                    |
| CPython 3.13.5 | [longobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/longobject.c?utm_source=chatgpt.com)                                                        | Integer representation and bitwise operations         |
| CPython 3.13.5 | [itertoolsmodule.c](https://github.com/python/cpython/blob/v3.13.5/Modules/itertoolsmodule.c?utm_source=chatgpt.com)                                              | Cartesian-product iteration                           |
| CPython 3.13.5 | [collections module](https://github.com/python/cpython/blob/v3.13.5/Lib/collections/__init__.py?utm_source=chatgpt.com)                                           | Counter and multiset-like operations                  |

These are source investigation references, not a claim that every listed implementation was retrieved and audited during this lesson.

## **12 — Performance benchmarking and optimization**

### **12.1 Benchmark objective**

We will compare two mathematically equivalent transitive-closure implementations:

- Scalar Boolean-matrix Warshall.
- Packed integer-row Warshall.

The objective is to investigate how representation affects actual execution time even when the mathematical recurrence is identical.

### **12.2 Experimental workload**

The graph is a directed chain:

\\[ 0\rightarrow1\rightarrow2 \rightarrow\cdots\rightarrow n-1 \\]

The input contains:

\\[ m=n-1 \\]

edges.

The transitive closure contains:

\\[ |R^+|=\frac{n(n-1)}2 \\]

edges.

Although the input graph is sparse, its closure is relatively dense.

| Vertices | Input edges | Closure edges |
| -------- | ----------- | ------------- |
| 32       | 31          | 496           |
| 64       | 63          | 2,016         |
| 128      | 127         | 8,128         |

This is a useful example of output expansion.

Sparse input does not guarantee sparse output.

### **12.3 Actual benchmark configuration**

| Parameter                       | Configuration                       |
| ------------------------------- | ----------------------------------- |
| Runtime                         | CPython 3.13.5                      |
| Architecture                    | x86-64                              |
| Input sizes                     | 32, 64, 128                         |
| Graph distribution              | Directed chain                      |
| Warmup                          | One correctness comparison per size |
| Repetitions                     | Five per implementation             |
| Timer                           | `time.perf_counter_ns()`            |
| Statistic                       | Median elapsed time                 |
| Input generation                | Excluded                            |
| Matrix construction             | Included                            |
| Closure computation             | Included                            |
| Output edge-set materialization | Included                            |
| Instrumentation counters        | Excluded                            |

Both implementations return the complete closure as a set of ordered pairs.

The experiment verified their outputs were equal before collecting timing samples.

### **12.4 Actual measured results**

Scalar WarshallPacked Warshall

0 ms15 ms30 ms45 ms60 ms3264128

| Vertices | Scalar median | Packed median | Observed speedup |
| -------- | ------------- | ------------- | ---------------- |
| 32       | 0.6965 ms     | 0.1183 ms     | 5.89×            |
| 64       | 5.4835 ms     | 0.5251 ms     | 10.44×           |
| 128      | 42.2918 ms    | 2.6549 ms     | 15.93×           |

Scalar Warshall, n = 128

# **42.292 ms**

Packed Warshall, n = 128

# **2.655 ms**

These are actual measured results from the compact Python kernels.

They are not theoretical estimates or C# performance results.

### **12.5 Raw timing samples**

All values are milliseconds.

| n   | Algorithm | Five measured samples                       |
| --- | --------- | ------------------------------------------- |
| 32  | Scalar    | 0.7349, 0.7206, 0.6951, 0.6814, 0.6965      |
| 32  | Packed    | 0.1255, 0.1183, 0.1147, 0.1156, 0.1362      |
| 64  | Scalar    | 6.0178, 5.4934, 5.4835, 5.4823, 5.4776      |
| 64  | Packed    | 0.5251, 0.5380, 0.5057, 0.5414, 0.5040      |
| 128 | Scalar    | 41.1848, 43.0092, 42.2918, 42.2769, 42.7210 |
| 128 | Packed    | 2.9099, 2.6165, 2.6549, 2.7154, 2.5513      |

### **12.6 Why the scalar algorithm grows rapidly**

For the directed-chain workload, the number of reachable predecessors of intermediate vertex \\(k\\) is \\(k\\).

The conditional scalar implementation therefore performs:

\\[ \sum\_{k=0}^{n-1}kn \\]

inner-loop updates.

Simplifying:

\\[ n\frac{n(n-1)}2 \\]

\\[ =\frac{n^2(n-1)}2 \\]

Thus the number of scalar column-update iterations grows cubically.

The packed implementation performs:

\\[ n^2 \\]

bit tests and:

\\[ \frac{n(n-1)}2 \\]

logical row OR operations for this particular workload.

| n   | Scalar column updates | Packed bit tests | Packed row ORs |
| --- | --------------------- | ---------------- | -------------- |
| 32  | 15,872                | 1,024            | 496            |
| 64  | 129,024               | 4,096            | 2,016          |
| 128 | 1,040,384             | 16,384           | 8,128          |
| 256 | 8,355,840             | 65,536           | 32,640         |

These counts are analytical. They were not collected using instrumented benchmark kernels.

### **12.7 Empirical scaling analysis**

When the input size doubles from 64 to 128:

For scalar Warshall:

\\[ \frac{42.2918}{5.4835}\approx7.71 \\]

For packed Warshall:

\\[ \frac{2.6549}{0.5251}\approx5.06 \\]

A cubic algorithm has an idealized doubling factor of eight.

The scalar result is consistent with that growth model.

The packed result reflects several costs:

- Quadratic Python-level loop iterations.
- Increasing arbitrary-precision integer widths.
- Integer shifting and bitwise operations.
- Allocation and copying.
- Quadratic output materialization.

Three measured input sizes are insufficient to establish an empirical asymptotic complexity class.

### **12.8 Interactive operation-count model**

### **Directed-chain closure work model**

Number of vertices: 128Scalar column-update iterations

# **1,040,384**

Packed logical bit tests

# **16,384**

Packed logical row OR operations

# **8,128**

Raw packed matrix payload, excluding padding and object overhead

## **2 KiB**

These are analytical operation and storage models, not measured execution times.

### **12.9 Benchmark reproduction code**

Use the compact `packed_closure` function from Section 10.7.

```python
import statistics
import time


def scalar_closure(n, edges):

    matrix = [
        [False] * n
        for _ in range(n)
    ]

    for a, b in edges:
        matrix[a][b] = True

    for k in range(n):

        for i in range(n):

            if matrix[i][k]:

                for j in range(n):

                    matrix[i][j] = (
                        matrix[i][j]
                        or matrix[k][j]
                    )

    return {
        (i, j)
        for i in range(n)
        for j in range(n)
        if matrix[i][j]
    }


for n in (32, 64, 128):

    edges = {
        (i, i + 1)
        for i in range(n - 1)
    }

    assert scalar_closure(
        n, edges
    ) == packed_closure(
        n, edges
    )

    for function in (
        scalar_closure,
        packed_closure
    ):

        samples = []

        for _ in range(5):

            start = time.perf_counter_ns()

            function(n, edges)

            elapsed = (
                time.perf_counter_ns() - start
            )

            samples.append(
                elapsed / 1_000_000
            )

        print({
            "vertices": n,
            "algorithm": function.__name__,
            "median_ms": statistics.median(
                samples
            ),
            "samples_ms": samples
        })
```

The benchmark includes conversion of the resulting matrix or packed rows into an edge set.

A production reachability index might retain the packed rows instead.

That would eliminate the need to materialize every reachable pair.

### **12.10 Output materialization optimization**

Consider the following API:

```python
closure = compute_packed_rows(graph)

reachable = bool(
    closure[source] & (1 << target)
)
```

This representation supports direct membership queries without converting the closure into:

```python
set[tuple[int, int]]
```

For a dense closure, the latter may contain millions of Python tuple objects.

The packed representation can therefore improve both computation and retained memory.

This illustrates an important engineering principle:

**The most efficient internal representation can lose its advantage if the public API forces unnecessary expansion into a more expensive output representation.**

### **12.11 Additional optimization opportunities**

| Optimization            | Benefit                          | Trade-off                                |
| ----------------------- | -------------------------------- | ---------------------------------------- |
| Cache bit masks         | Avoid repeated shifts            | Additional storage                       |
| Retain packed rows      | Avoid tuple materialization      | Less convenient generic output           |
| Use mutable word arrays | Reduce large-integer allocations | More implementation complexity           |
| Iterate only set bits   | Improve sparse-row enumeration   | Density-dependent performance            |
| Use adjacency traversal | Avoid dense matrix               | Repeated traversal for all-pairs queries |
| Exploit DAG ordering    | Reduce redundant propagation     | Requires acyclic graph                   |
| Compress vertex IDs     | Enable compact bitmaps           | Mapping and maintenance overhead         |

The actual benchmark did not measure these alternatives separately.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Pattern: translate requirements into mathematical structures**

A useful first step is to identify the mathematical object hidden inside a software requirement.

| Requirement                      | Mathematical model     |
| -------------------------------- | ---------------------- |
| Remove duplicate identifiers     | Set                    |
| Count repeated transactions      | Multiset               |
| Preserve arrival order           | Sequence               |
| Represent account ownership      | Relation               |
| Assign each account a branch     | Function               |
| Group equivalent entities        | Partition              |
| Model dependency constraints     | Partial order          |
| Model possible state transitions | Finite-state machine   |
| Discover indirect relationships  | Transitive closure     |
| Combine permission capabilities  | Set algebra or lattice |

This translation often reveals the appropriate algorithm before implementation begins.

### **13.2 Pattern: choose identity before deduplication**

Suppose two banking records contain:

```plaintext
TX-101, amount = 500
TX-102, amount = 500
```

They have the same amount but different transaction identities.

If the intended mathematical set is a set of transactions, deduplicating by amount is incorrect.

Define equality according to the problem contract:

\\[ x\sim y \iff x.\text{TransactionId} = y.\text{TransactionId} \\]

Different equality definitions produce different equivalence classes.

### **13.3 Pattern: recognize many-to-many relationships**

A relation is more general than a function.

```plaintext
Customer → Account
```

may be many-to-many.

```plaintext
Account → Servicing branch
```

may be many-to-one.

```plaintext
Transaction ID → Transaction record
```

should normally be a unique-key lookup under the declared data model.

Mistaking a relation for a function can lead to overwriting valid associations.

For example:

```python
owner_to_account[customer_id] = account_id
```

retains only one account per customer.

A relation-preserving representation is:

```python
owner_to_accounts[customer_id].add(account_id)
```

or a set of customer-account pairs.

### **13.4 Pattern: use equivalence relations for grouping**

Suppose records are grouped by currency.

\\[ x\sim y \iff currency(x)=currency(y) \\]

This is an equivalence relation.

It produces disjoint currency groups.

However, a similarity rule such as:

\\[ x\sim y \iff |amount(x)-amount(y)|\le10 \\]

is not necessarily transitive.

Consider amounts:

```plaintext
100, 110, 120
```

The first is similar to the second.

The second is similar to the third.

But the first is not similar to the third.

Treating this similarity relation as an equivalence relation can produce unexpected grouping behavior.

Computing connected components would create its connectivity-based equivalence closure, which is a different business rule.

### **13.5 Pattern: distinguish partial ordering from total ordering**

Consider three engineering tasks:

```plaintext
A: Validate transaction
B: Check fraud rules
C: Commit settlement
```

Suppose both A and B must complete before C, but A and B are independent.

The dependency relation is partial.

Both:

```plaintext
A, B, C
```

and:

```plaintext
B, A, C
```

are valid linear extensions of the partial order.

This leads naturally to topological sorting.

A partial order should not be passed directly to an ordinary comparison sort as though every pair were comparable.

### **13.6 Pattern: logical predicates as filters**

Set comprehension:

\\[ S=\\{x\in U:P(x)\\} \\]

corresponds directly to filtering.

Python:

```python
eligible = {
    tx.id
    for tx in transactions
    if tx.approved and tx.amount > 0
}
```

C#:

```csharp
var eligible = transactions
    .Where(tx =>
        tx.Approved &&
        tx.Amount > 0)
    .Select(tx => tx.Id)
    .ToHashSet();
```

The predicate determines membership.

The final collection type determines whether order and multiplicity are retained.

### **13.7 Pattern: quantifiers and short-circuit evaluation**

Universal quantification:

```python
all(tx.approved for tx in transactions)
```

Existential quantification:

```python
any(tx.amount > limit for tx in transactions)
```

The universal check can terminate as soon as a counterexample appears.

The existential check can terminate as soon as a witness appears.

C# equivalents:

```csharp
transactions.All(tx => tx.Approved);

transactions.Any(tx => tx.Amount > limit);
```

This mathematical interpretation helps explain both correctness and early-termination complexity.

### **13.8 Pattern: select sparse or dense representations**

| Situation                       | Preferred starting representation |
| ------------------------------- | --------------------------------- |
| Small bounded integer universe  | Bitmap                            |
| Arbitrary sparse identifiers    | Hash set                          |
| Ordered membership queries      | Sorted array or balanced tree     |
| Sparse relationship graph       | Adjacency list                    |
| Dense relationship graph        | Matrix or packed rows             |
| Repeated all-pairs reachability | Precomputed closure, if feasible  |
| Single reachability query       | BFS or DFS                        |
| Immutable mathematical sets     | Immutable set representation      |

The mathematical structure determines the required operations.

The workload determines the most appropriate physical implementation.

### **13.9 Pattern: compute a fixed point**

Many algorithms repeatedly apply a transformation until the state no longer changes.

\\[ X\_{k+1}=F(X_k) \\]

A fixed point satisfies:

\\[ F(X^\*)=X^\* \\]

The closure oracle is an example:

\\[ F(R)=R\cup(R\circ R) \\]

Other examples include:

- Compiler dataflow analysis.
- Recursive database queries.
- Permission inheritance.
- Dependency propagation.
- Static program analysis.
- Graph connectivity propagation.

A monotone, inflationary transformation over a finite lattice must eventually stabilize.

For the relation lattice:

\\[ \mathcal P(V\times V) \\]

each strict increase adds at least one new ordered pair.

Therefore, the number of strict increases is bounded by:

\\[ n^2 \\]

This establishes termination independently of the specific input graph.

## **14 — Guided LeetCode solutions**

No LeetCode assignments are included in this lesson.

We continue the fundamentals-first curriculum. The set, relation, closure and state-machine examples are standalone engineering laboratories rather than coding-platform exercises.

The concepts introduced here will support later work involving hash sets, graphs, bit manipulation, backtracking, topological sorting, disjoint-set union and dynamic programming.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Customer-account relationship analysis**

#### **15.1 Business model**

Consider the following synthetic banking data.

| Customer | Accounts owned |
| -------- | -------------- |
| C001     | A001, A002     |
| C002     | A002, A003     |
| C003     | A004           |
| C004     | None           |

The customer set is:

\\[ C=\\{C001,C002,C003,C004\\} \\]

The account set is:

\\[ A=\\{A001,A002,A003,A004\\} \\]

The ownership relation is:

\\[ \begin{aligned} R=\\{& (C001,A001),\\\ &(C001,A002),\\\ &(C002,A002),\\\ &(C002,A003),\\\ &(C003,A004)\\} \end{aligned} \\]

This relation is not a total function from customers to accounts because some customers own multiple accounts and one customer owns none.

#### **15.2 Relational projections**

The domain projection is:

\\[ \pi_C(R)=\\{c:\exists a,\ (c,a)\in R\\} \\]

The account projection is:

\\[ \pi_A(R)=\\{a:\exists c,\ (c,a)\in R\\} \\]

Customers without accounts:

\\[ C\setminus\pi_C(R) \\]

Result:

\\[ \\{C004\\} \\]

Accounts without owners:

\\[ A\setminus\pi_A(R) \\]

Result:

\\[ \emptyset \\]

#### **15.3 Python implementation**

```python
from collections import defaultdict

customers = {
    "C001", "C002", "C003", "C004"
}

accounts = {
    "A001", "A002", "A003", "A004"
}

ownership = {
    ("C001", "A001"),
    ("C001", "A002"),
    ("C002", "A002"),
    ("C002", "A003"),
    ("C003", "A004")
}

customer_accounts = defaultdict(set)
account_owners = defaultdict(set)

for customer, account in ownership:

    if customer not in customers:
        raise ValueError("Unknown customer")

    if account not in accounts:
        raise ValueError("Unknown account")

    customer_accounts[customer].add(account)

    account_owners[account].add(customer)


customers_without_accounts = (
    customers - set(customer_accounts)
)

accounts_without_owners = (
    accounts - set(account_owners)
)

joint_accounts = {
    account
    for account, owners in account_owners.items()
    if len(owners) > 1
}

assert customers_without_accounts == {"C004"}

assert accounts_without_owners == set()

assert joint_accounts == {"A002"}

print("Unserved customers:",
      customers_without_accounts)

print("Joint accounts:",
      joint_accounts)
```

Expected result:

```plaintext
Unserved customers: {'C004'}
Joint accounts: {'A002'}
```

#### **15.4 C# implementation**

```csharp
using System;
using System.Collections.Generic;
using System.Linq;

var customers = new HashSet<string>
{
    "C001", "C002", "C003", "C004"
};

var accounts = new HashSet<string>
{
    "A001", "A002", "A003", "A004"
};

var ownership = new HashSet<(string, string)>
{
    ("C001", "A001"),
    ("C001", "A002"),
    ("C002", "A002"),
    ("C002", "A003"),
    ("C003", "A004")
};

var customerAccounts =
    new Dictionary<string, HashSet<string>>();

var accountOwners =
    new Dictionary<string, HashSet<string>>();

foreach (var (customer, account) in ownership)
{
    if (!customers.Contains(customer) ||
        !accounts.Contains(account))
    {
        throw new InvalidOperationException(
            "Invalid ownership relationship.");
    }

    if (!customerAccounts.TryGetValue(
        customer, out var owned))
    {
        owned = new HashSet<string>();

        customerAccounts[customer] = owned;
    }

    owned.Add(account);

    if (!accountOwners.TryGetValue(
        account, out var owners))
    {
        owners = new HashSet<string>();

        accountOwners[account] = owners;
    }

    owners.Add(customer);
}

var unservedCustomers = customers
    .Except(customerAccounts.Keys)
    .ToHashSet();

var jointAccounts = accountOwners
    .Where(pair => pair.Value.Count > 1)
    .Select(pair => pair.Key)
    .ToHashSet();

Console.WriteLine(
    string.Join(", ", unservedCustomers));

Console.WriteLine(
    string.Join(", ", jointAccounts));
```

This example demonstrates how a mathematical relation can be indexed in both directions.

The reverse index avoids repeatedly scanning the entire ownership relation when retrieving account owners.

#### **15.5 Relational database correspondence**

A relational database can represent the same structure.

```sql
CREATE TABLE CustomerAccount
(
    CustomerId VARCHAR(30) NOT NULL,
    AccountId  VARCHAR(30) NOT NULL,

    PRIMARY KEY (CustomerId, AccountId),

    FOREIGN KEY (CustomerId)
        REFERENCES Customer(CustomerId),

    FOREIGN KEY (AccountId)
        REFERENCES Account(AccountId)
);
```

The composite primary key enforces uniqueness of each ordered pair.

Foreign keys enforce membership in the declared customer and account domains.

A query for joint accounts:

```sql
SELECT
    AccountId,
    COUNT(*) AS OwnerCount
FROM CustomerAccount
GROUP BY AccountId
HAVING COUNT(*) > 1;
```

Customers without accounts:

```sql
SELECT c.CustomerId
FROM Customer AS c
WHERE NOT EXISTS
(
    SELECT 1
    FROM CustomerAccount AS ca
    WHERE ca.CustomerId = c.CustomerId
);
```

The `NOT EXISTS` query corresponds to:

\\[ \\{c\in C:\neg\exists a,\ (c,a)\in R\\} \\]

SQL normally uses bag semantics and three-valued logic involving `NULL`, so it is not identical to classical set algebra in every situation.

The declared non-null keys in this example avoid some of those differences.

### **Laboratory 2 — Banking permission lattice and inheritance**

#### **15.6 Permission model**

Let:

\\[ U= \\{\text{READ},\text{WRITE}, \text{APPROVE},\text{AUDIT}\\} \\]

Define roles:

| Role     | Direct permissions |
| -------- | ------------------ |
| Viewer   | READ               |
| Operator | READ, WRITE        |
| Approver | APPROVE            |
| Auditor  | READ, AUDIT        |

The power set:

\\[ \mathcal P(U) \\]

contains:

\\[ 2^4=16 \\]

possible permission sets.

Ordered by inclusion, these sets form a Boolean lattice.

#### **15.7 Interactive permission-set operations**

**Role A**

READ

WRITE

APPROVE

AUDIT

**Role B**

READ

WRITE

APPROVE

AUDIT

Join — combined permissions

**READ, WRITE, AUDIT**

Meet — common permissions

**READ**

A is a subset of B

**False**

B is a subset of A

**False**

Separation-of-duties check for the combined setNo conflict under the illustrative WRITE/APPROVE policy.

The lattice join calculates combined capabilities.

It does not establish that granting those combined capabilities is authorized.

A banking system may impose additional separation-of-duties constraints.

#### **15.8 Role inheritance relation**

Suppose:

```plaintext
SeniorOperator inherits Operator
Operator inherits Viewer
Viewer inherits BaseUser
```

Define the relation:

\\[ xRy\iff x\text{ directly inherits }y \\]

The direct relation is not necessarily transitive as stored.

Its closure establishes indirect inheritance.

SeniorOperatorOperatorViewerBaseUserIndirect inheritanceIndirect inheritanceIndirect inheritance

Using the packed closure implementation from Section 10:

```python
roles = [
    "SeniorOperator",
    "Operator",
    "Viewer",
    "BaseUser"
]

relation = FiniteRelation(
    4,
    [(0, 1), (1, 2), (2, 3)]
)

closure, metrics = relation.packed_closure(
    reflexive=True
)

effective_roles = {
    roles[j]
    for i, j in closure.edges
    if i == 0
}

assert effective_roles == set(roles)
```

Reflexive-transitive closure is used because a role also includes its own directly assigned permissions.

#### **15.9 Detecting inheritance cycles**

For a direct role-inheritance graph that must be acyclic, compute positive-length transitive closure.

A cycle exists precisely when:

\\[ \exists x,\quad(x,x)\in R^+ \\]

Implementation:

```python
def has_cycle(relation):

    closure, _ = relation.packed_closure()

    return any(
        (i, i) in closure.edges
        for i in range(relation.size)
    )
```

Do not use reflexive-transitive closure for this check.

It deliberately adds every diagonal pair, even when no cycle exists.

For large graphs, a dedicated DFS or topological-sort-based cycle detector is generally more efficient than computing the entire closure.

### **Laboratory 3 — Function validation and partition construction**

#### **15.10 Function classification**

A finite mapping can be validated mathematically before using it as a business lookup.

```python
def classify_function(
    domain,
    codomain,
    mapping
):

    if set(mapping) != set(domain):

        return {
            "function": False,
            "reason": "Domain coverage mismatch"
        }

    values = list(mapping.values())

    image = set(values)

    if not image <= set(codomain):

        return {
            "function": False,
            "reason": "Output outside codomain"
        }

    injective = len(image) == len(values)

    surjective = image == set(codomain)

    return {
        "function": True,
        "injective": injective,
        "surjective": surjective,
        "bijective": injective and surjective
    }
```

Example:

```python
domain = {"A1", "A2", "A3"}

codomain = {"B1", "B2"}

mapping = {
    "A1": "B1",
    "A2": "B1",
    "A3": "B2"
}

result = classify_function(
    domain,
    codomain,
    mapping
)
```

Expected classification:

```plaintext
function: True
injective: False
surjective: True
bijective: False
```

This function assumes the mapping has already been represented as a dictionary. If raw input contains conflicting duplicate keys, those conflicts must be detected before dictionary construction silently replaces earlier values.

#### **15.11 Partition by a function**

Every function:

\\[ f:A\rightarrow B \\]

induces an equivalence relation on its domain:

\\[ x\sim y \iff f(x)=f(y) \\]

The equivalence classes are the nonempty fibers of \\(f\\).

For branch assignments:

```python
from collections import defaultdict

def partition_by_mapping(mapping):

    groups = defaultdict(set)

    for account, branch in mapping.items():

        groups[branch].add(account)

    return {
        frozenset(group)
        for group in groups.values()
    }
```

Expected partition:

\\[ \\{\\{A1,A2\\},\\{A3\\}\\} \\]

This is the mathematical foundation of grouping by a key.

#### **15.12 Partition validation**

```python
def is_partition(universe, blocks):

    universe = set(universe)

    seen = set()

    for block in blocks:

        block = set(block)

        if not block:
            return False

        if not block <= universe:
            return False

        if seen & block:
            return False

        seen |= block

    return seen == universe
```

The algorithm validates three properties:

- Every block is nonempty.
- Blocks are pairwise disjoint.
- Their union equals the original universe.

Expected time is linear in the total number of element occurrences examined, under ordinary hashing assumptions.

### **Laboratory 4 — Finite-state transaction processing**

#### **15.13 Formal workflow specification**

Define:

\\[ Q=\\{ Created,Validated,Authorized, Settled,Rejected,Cancelled \\} \\]

and:

\\[ \Sigma= \\{Validate,Authorize,Settle,Reject,Cancel\\} \\]

Initial state:

\\[ q_0=Created \\]

Terminal states:

\\[ F=\\{Settled,Rejected,Cancelled\\} \\]

The business workflow uses a partial transition function.

An unsupported transition is rejected without changing the current state.

#### **15.14 Standalone Python implementation**

```python
from enum import Enum, auto


class State(Enum):

    CREATED = auto()
    VALIDATED = auto()
    AUTHORIZED = auto()
    SETTLED = auto()
    REJECTED = auto()
    CANCELLED = auto()


class Event(Enum):

    VALIDATE = auto()
    AUTHORIZE = auto()
    SETTLE = auto()
    REJECT = auto()
    CANCEL = auto()


TRANSITIONS = {
    (
        State.CREATED,
        Event.VALIDATE
    ): State.VALIDATED,

    (
        State.VALIDATED,
        Event.AUTHORIZE
    ): State.AUTHORIZED,

    (
        State.VALIDATED,
        Event.REJECT
    ): State.REJECTED,

    (
        State.VALIDATED,
        Event.CANCEL
    ): State.CANCELLED,

    (
        State.AUTHORIZED,
        Event.SETTLE
    ): State.SETTLED,

    (
        State.AUTHORIZED,
        Event.CANCEL
    ): State.CANCELLED
}


class InvalidTransition(Exception):
    pass


def transition(state, event):

    key = (state, event)

    if key not in TRANSITIONS:

        raise InvalidTransition(
            f"{state.name} + {event.name}"
        )

    return TRANSITIONS[key]


def replay(events):

    state = State.CREATED

    for event in events:

        state = transition(state, event)

    return state


assert replay([
    Event.VALIDATE,
    Event.AUTHORIZE,
    Event.SETTLE
]) == State.SETTLED


assert replay([
    Event.VALIDATE,
    Event.REJECT
]) == State.REJECTED


try:

    transition(
        State.CREATED,
        Event.SETTLE
    )

except InvalidTransition:

    print("Invalid transition rejected")
```

#### **15.15 Standalone C# implementation**

```csharp
using System;
using System.Collections.Generic;

public enum PaymentState
{
    Created,
    Validated,
    Authorized,
    Settled,
    Rejected,
    Cancelled
}

public enum PaymentEvent
{
    Validate,
    Authorize,
    Settle,
    Reject,
    Cancel
}

public static class PaymentWorkflow
{
    private static readonly Dictionary<
        (PaymentState, PaymentEvent),
        PaymentState
    > Transitions = new()
    {
        [(PaymentState.Created,
          PaymentEvent.Validate)] =
            PaymentState.Validated,

        [(PaymentState.Validated,
          PaymentEvent.Authorize)] =
            PaymentState.Authorized,

        [(PaymentState.Validated,
          PaymentEvent.Reject)] =
            PaymentState.Rejected,

        [(PaymentState.Validated,
          PaymentEvent.Cancel)] =
            PaymentState.Cancelled,

        [(PaymentState.Authorized,
          PaymentEvent.Settle)] =
            PaymentState.Settled,

        [(PaymentState.Authorized,
          PaymentEvent.Cancel)] =
            PaymentState.Cancelled
    };

    public static PaymentState Transition(
        PaymentState state,
        PaymentEvent paymentEvent)
    {
        if (!Transitions.TryGetValue(
            (state, paymentEvent),
            out var next))
        {
            throw new InvalidOperationException(
                $"Invalid transition: " +
                $"{state} + {paymentEvent}");
        }

        return next;
    }

    public static PaymentState Replay(
        IEnumerable<PaymentEvent> events)
    {
        var state = PaymentState.Created;

        foreach (var paymentEvent in events)
        {
            state = Transition(
                state,
                paymentEvent);
        }

        return state;
    }
}
```

The transition function is pure with respect to workflow state: it returns a new state rather than mutating an external payment record.

The caller is responsible for persisting the state transition safely.

#### **15.16 Interactive transaction-state simulator**

Current transaction state

# **Created**

Apply a transaction event

ValidateAuthorizeSettleRejectCancel



**Transition history**

No events applied.Reset transaction

#### **15.17 Production workflow limitations**

The finite-state machine establishes which transitions are logically permitted.

It does not independently provide:

| Production requirement   | Additional mechanism                 |
| ------------------------ | ------------------------------------ |
| Durable state            | Transactional database               |
| Concurrent updates       | Version checking or locking          |
| Duplicate event handling | Idempotency keys                     |
| Atomic financial changes | Database transactions                |
| Event ordering           | Sequence numbers and ordering policy |
| Auditability             | Durable transition records           |
| Authorization            | Identity and policy enforcement      |
| Recovery                 | Retry and reconciliation mechanisms  |

For example, two concurrent workers might both read the `Authorized` state and attempt settlement.

A valid transition table alone cannot prevent duplicate financial effects.

A database-level compare-and-set operation could enforce the expected prior state and version:

```sql
UPDATE Payment
SET
    State = 'Settled',
    Version = Version + 1
WHERE PaymentId = @PaymentId
  AND State = 'Authorized'
  AND Version = @ExpectedVersion;
```

The caller must verify the affected-row count and coordinate the financial side effects within an appropriate transactional and idempotency design.

### **Laboratory 5 — Enterprise banking graph architecture**

#### **15.18 Integrated mathematical model**

A banking platform contains several different mathematical structures operating simultaneously.

**Enterprise banking entities**

Customers, accounts, transactions, roles and branches

**Identity sets**

Unique entity membership

**Ownership relations**

Many-to-many associations

**Assignment functions**

Account-to-branch mapping

**Equivalence partitions**

Currency and customer groups

**Permission lattices**

Capability ordering and combination

**Dependency graphs**

Processing order and reachability

**Finite-state transaction workflows**

Permitted business-state transitions

**Transactional persistence and operational controls**

Concurrency, authorization, durability and audit evidence

The mathematical model establishes the logical rules.

The physical architecture determines how those rules are enforced under real workloads, failures and concurrent execution.

#### **15.19 Reproducible validation evidence**

Following the engineering methodology established in Lesson 008, the actual exhaustive relation experiment can be summarized as:

```json
{
  "lesson": "009",
  "experiment": "finite_relation_validation",
  "input_encoding": "relation_bitmask",
  "carrier_sizes": [0, 1, 2, 3],
  "generation": "exhaustive",
  "seed": null,
  "expected_case_count": 531,
  "observed_case_count": 531,
  "closure_algorithm": "packed_warshall",
  "reference_algorithm": "fixed_point_composition",
  "observed_assertion_failures": 0,
  "classification_counts": {
    "equivalence_relations": 9,
    "partial_orders": 24,
    "transitive_relations": 187
  },
  "runtime": "CPython 3.13.5",
  "architecture": "x86_64",
  "csharp_compilation": "not_executed"
}
```

The banking laboratories, complete standalone classes and workflow examples are instructional implementations. They were not separately executed or deployed.

## **16 — Technical summary, official references and next lesson**

### **16.1 Core mathematical formulas**

| Concept                      | Formula                                         |
| ---------------------------- | ----------------------------------------------- |
| Subset                       | \\(A\subseteq B\iff\forall x\in A,\ x\in B\\)   |
| Union                        | \\(A\cup B\\)                                   |
| Intersection                 | \\(A\cap B\\)                                   |
| Difference                   | \\(A\setminus B\\)                              |
| Symmetric difference         | \\((A\setminus B)\cup(B\setminus A)\\)          |
| Complement                   | \\(U\setminus A\\)                              |
| Inclusion-exclusion          | \\(\|A\cup B\|=\|A\|+\|B\|-\|A\cap B\|\\)       |
| Cartesian-product size       | \\(\|A\|\|B\|\\)                                |
| Power-set size               | \\(2^n\\)                                       |
| Number of binary relations   | \\(2^{n^2}\\)                                   |
| Equivalence relation         | Reflexive, symmetric, transitive                |
| Partial order                | Reflexive, antisymmetric, transitive            |
| Total order                  | Partial order with comparability                |
| Bijection                    | Injective and surjective                        |
| Function composition         | \\((g\circ f)(x)=g(f(x))\\)                     |
| Implication                  | \\(\neg P\lor Q\\)                              |
| Universal negation           | \\(\neg\forall xP(x)\equiv\exists x\neg P(x)\\) |
| Transitive closure           | \\(R^+=\bigcup\_{k\ge1}R^k\\)                   |
| Reflexive-transitive closure | \\(R^\*=I\cup R^+\\)                            |
| Warshall recurrence          | \\(M\_{ij}\lor(M\_{ik}\land M\_{kj})\\)         |

### **16.2 Complexity summary**

| Algorithm                       | Time complexity                                        | Space complexity                       |
| ------------------------------- | ------------------------------------------------------ | -------------------------------------- |
| Hash-set union                  | Expected \\(O(n+m)\\)                                  | \\(O(n+m)\\) output                    |
| Hash-set intersection           | Expected \\(O(\min(n,m))\\)                            | Output-dependent                       |
| Cartesian product               | \\(\Theta(nm)\\)                                       | \\(O(nm)\\) if materialized            |
| Power-set enumeration           | \\(\Theta(n2^n)\\)                                     | \\(O(n)\\) working space when streamed |
| Reflexivity check               | Expected \\(O(n)\\)                                    | \\(O(1)\\)                             |
| Symmetry check                  | Expected \\(O(m)\\)                                    | \\(O(1)\\)                             |
| Basic transitivity check        | Expected \\(O(m^2)\\)                                  | \\(O(1)\\)                             |
| Indexed transitivity check      | Expected \\(O(n+m+P_2)\\)                              | \\(O(n+m)\\)                           |
| Scalar Warshall                 | \\(O(n^3)\\)                                           | \\(O(n^2)\\) Boolean entries           |
| Packed Warshall                 | \\(O(n^2\lceil n/w\rceil)\\) word-model closure kernel | \\(O(n^2)\\) bits, ignoring padding    |
| Dictionary-based FSM transition | Expected \\(O(1)\\)                                    | \\(O(t)\\) transition storage          |

The packed Warshall bound describes a word-array kernel. The supplied arbitrary-precision implementations have additional allocation, bit-extraction and output-materialization costs.

### **16.3 Actual execution evidence**

### **Lesson 009 — Experimental results**

**Exhaustive closure validation**

Packed Warshall versus independent fixed-point oracle

**531/531**

**Transitivity identity validation**

Direct classification versus closure equality

**531/531**

Actual benchmark at 128 vertices

Scalar

## **42.292 ms**

Packed

## **2.655 ms**

Speedup

## **15.93×**

C# compilation unavailable. Full standalone listings and banking laboratories remain unverified by execution.

### **16.4 Engineering decisions and limitations**

| Decision                                  | Rationale                                                      |
| ----------------------------------------- | -------------------------------------------------------------- |
| Integer-indexed finite carrier            | Simplifies relation representation and exhaustive enumeration  |
| Hash-backed set operations                | Demonstrates general-purpose finite-set semantics              |
| Packed integer rows                       | Demonstrates Boolean algebra and bit-parallel computation      |
| Fixed-point reference oracle              | Provides an independent closure algorithm                      |
| Exhaustive carrier sizes 0–3              | Covers every relation within a tractable finite domain         |
| Directed-chain benchmark                  | Demonstrates sparse input with dense closure                   |
| Power-set laboratory limit of 20 elements | Reduces accidental exponential resource consumption            |
| Banking role and payment examples         | Connects mathematical abstractions with enterprise engineering |

I followed the Lesson 009 scope established in Lesson 008 and the existing 16-section lesson standard. I did not independently reopen the roadmap file in this turn.

The compact Python relation-validation and performance experiments were actually executed. The complete standalone C# and Python listings, additional metamorphic tests, banking adapters and workflow examples were not independently executed.

The .NET SDK was unavailable. Runtime source files were supplied as investigation references rather than freshly inspected source-code evidence. CPU model, memory allocations and peak-memory consumption were not measured.

### **16.5 Official and academic references**

| Reference                                                                                                                                                | Subject                                           |
| -------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------- |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com) | Discrete mathematics, logic, relations and proofs |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)               | Algorithmic applications                          |
| [Discrete Mathematics: An Open Introduction](https://discrete.openmathbooks.org/?utm_source=chatgpt.com)                                                 | Sets, functions, logic and combinatorics          |
| [Python built-in types](https://docs.python.org/3/library/stdtypes.html?utm_source=chatgpt.com)                                                          | Sets, integers and Boolean operations             |
| [Python collections](https://docs.python.org/3/library/collections.html?utm_source=chatgpt.com)                                                          | Counter and collection abstractions               |
| [Python itertools](https://docs.python.org/3/library/itertools.html?utm_source=chatgpt.com)                                                              | Cartesian products and combinatorial iteration    |
| [Microsoft HashSet](https://learn.microsoft.com/en-us/dotnet/api/system.collections.generic.hashset-1?utm_source=chatgpt.com)                            | Generic set implementation                        |
| [Microsoft BigInteger](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.biginteger?utm_source=chatgpt.com)                                   | Arbitrary-precision integer representation        |
| [Microsoft BitArray](https://learn.microsoft.com/en-us/dotnet/api/system.collections.bitarray?utm_source=chatgpt.com)                                    | Packed Boolean storage                            |
| [Algorithms — tamnd](https://brain.tamnd.com/programming/algorithms/?utm_source=chatgpt.com)                                                             | Supplementary algorithm reference                 |

Recommended textbooks:

**Discrete Mathematics and Its Applications**

Kenneth H. Rosen — comprehensive coverage of discrete mathematical structures and their computer science applications.

**Concrete Mathematics**

Ronald Graham, Donald Knuth and Oren Patashnik — advanced mathematical techniques for algorithm analysis.

**Introduction to Algorithms**

Mathematical foundations, correctness proofs, complexity analysis and advanced algorithms.

### **16.6 The mathematical foundation of DSA**

1

**Sets**

Define membership and uniqueness.

2

**Relations**

Define associations and dependencies.

3

**Functions**

Define deterministic mappings.

4

**Equivalence**

Define grouping and partitions.

5

**Ordering**

Define comparison and precedence.

6

**Logic**

Define conditions and correctness.

7

**Boolean algebra**

Enable compact representations and bit-parallel computation.

8

**Reachability**

Define direct and indirect connectivity.

9

**State machines**

Define valid computational behavior.

The central principle of this lesson is:

**Discrete mathematics defines what computational structures mean. Data structures determine how those structures are represented, and algorithms determine how they are transformed efficiently while preserving their mathematical properties.**

## **Next lesson**

### **Lesson 010 — Counting, Combinatorics & Probability Foundations**

The proposed next mathematical topic develops the counting techniques necessary for analyzing search spaces, recursive algorithms, randomized algorithms and computational complexity. Its canonical roadmap title should be confirmed before starting.

The intended coverage includes:

- Addition and multiplication principles.
- Factorials and permutations.
- Combinations and binomial coefficients.
- Permutations with repeated elements.
- Combinations with repetition.
- Pascal's identity and Pascal's triangle.
- Binomial theorem and multinomial coefficients.
- Inclusion-exclusion principle.
- Pigeonhole principle and generalized counting arguments.
- Stars and bars.
- Derangements and introductory Catalan numbers.
- Discrete probability spaces.
- Conditional probability and independence.
- Bayes' theorem.
- Random variables, expectation and variance.
- Linearity of expectation.
- Indicator random variables.
- Birthday paradox and hash collision probability.
- Expected algorithmic cost.
- Exact combinatorial arithmetic and overflow handling.
- Standalone C# and Python implementations.
- Exhaustive software validation and controlled performance experiments.
- Enterprise banking risk, allocation and transaction-processing laboratories.

## **Reusable next-lesson prompt**

Start Lesson 010. Confirm its canonical title and scope from our updated DSA Engineering Master Roadmap.

Continue Phase 02 — Discrete Mathematics & Complexity Analysis.

Follow our established 16-section lesson standard. Teach me in full technical detail, including counting principles, combinatorics, permutations, combinations, binomial coefficients, discrete probability, expectation, variance, indicator variables, hash collision probability and their algorithmic applications, where consistent with the canonical roadmap scope.

Include mathematical derivations, formal proofs, internal diagrams, worked examples, standalone C# and Python implementations, standard-library investigation, exhaustive software validation, operation counters, controlled performance experiments and enterprise banking laboratories.

Distinguish actual execution results from analytical evidence and proposed architecture.

No cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

&#x20;Copy promptStart Lesson 010&#x20;
