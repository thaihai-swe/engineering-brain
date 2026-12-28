# **Lesson 002 — Problem Specification & Computational Models**

Phase 01 — Computer Science & Algorithm Fundamentals

## **01 — Learning objectives and prerequisites**

Before designing an algorithm, a computer scientist must answer three fundamental questions:

1. **What problem are we solving?**
2. **How is the problem represented inside a computer?**
3. **Under which computational model are we analyzing the solution?**

An algorithm's correctness depends on its problem specification. Its complexity depends on its computational model.

Without these foundations, statements such as "this algorithm takes \\(O(n)\\) time" can be incomplete or misleading.

### **1.1 Learning objectives**

This lesson covers:

- Formal computational problem specifications.
- Input domains, output domains and input-output relations.
- Decision, search, optimization and function problems.
- Preconditions, postconditions and behavioral contracts.
- Random Access Machine (RAM) model.
- Unit-cost and word-RAM computational models.
- Comparison-based computational models.
- Input encoding and numeric representation.
- Word size and bit complexity.
- Polynomial versus pseudopolynomial complexity.
- Turing-machine architecture.
- Computability and decidability.
- Church–Turing thesis.
- Halting problem.
- Deterministic input generators and operation counters.
- Standalone C# and Python implementations.

### **1.2 Prerequisite knowledge**

From Lesson 001:

- Computational problems and algorithms.
- Mathematical functions.
- Input constraints.
- Abstract data types.
- Loop invariants.
- Basic time and space complexity.

No previous source code is required. All examples in this lesson are self-contained.

### **1.3 Why computational models matter**

Consider these statements:

| Statement                                      | Hidden assumption                                              |
| ---------------------------------------------- | -------------------------------------------------------------- |
| Array access takes constant time               | Random-access memory model                                     |
| Integer addition takes constant time           | Operands fit within a machine word                             |
| Binary search takes logarithmic time           | Sorted data with efficient indexed access                      |
| Hash table lookup takes expected constant time | Suitable hashing and distribution assumptions                  |
| Graph traversal takes linear time              | Linear in vertices plus edges, with appropriate representation |
| Matrix multiplication takes cubic time         | Conventional algorithm with constant-cost scalar operations    |

Every complexity claim is meaningful only under clearly stated assumptions.

## **02 — Fundamental concepts and terminology**

### **2.1 Computational problem specification**

A computational problem describes a relationship between valid inputs and acceptable outputs.

A general specification can be expressed as:

\\[ P=(X,Y,R) \\]

Where:

- \\(X\\): input domain.
- \\(Y\\): output domain.
- \\(R\subseteq X\times Y\\): relation specifying valid input-output pairs.

For a function problem with a unique result:

\\[ f:X\rightarrow Y \\]

For problems with multiple valid outputs, a relation is often more appropriate than a function.

### **2.2 Example: sorting specification**

Given an input sequence:

\\[ A=\langle a_1,a_2,\ldots,a_n\rangle \\]

Produce:

\\[ B=\langle b_1,b_2,\ldots,b_n\rangle \\]

Such that:

\\[ b_1\leq b_2\leq\cdots\leq b_n \\]

And:

\\[ Multiset(A)=Multiset(B) \\]

The second condition is important.

Returning a sorted sequence of unrelated numbers would satisfy the ordering condition but violate the requirement to preserve the original elements.

A complete specification must define all relevant properties of the output.

### **2.3 Specification versus implementation**

**Business requirement**

Find two payment records whose amounts total the required settlement amount.

**Formal problem specification**

Return distinct indices i and j such that their amounts sum to the target, or report that no such pair exists.

**Algorithm A**

Enumerate all pairs.

**Algorithm B**

Use a hash-based lookup.

**Computational model**

Define which operations are counted and how their costs are measured.

The problem specification should remain independent of the selected algorithm.

### **2.4 Four major computational problem types**

**Decision problem**\
Determine whether a property holds.

Does a matching payment pair exist?

Yes / No

**Search problem**\
Find a witness satisfying the required conditions.

Find the two matching payment records.

A valid pair of indices

**Optimization problem**\
Find the best feasible solution according to an objective.

Minimize settlement deviation from the target.

An optimal feasible solution

**Function problem**\
Compute a specified output value.

Calculate the number of matching payment pairs.

An integer

### **2.5 Decision problems**

A decision problem has a Boolean output.

Formally:

\\[ D:X\rightarrow\\{0,1\\} \\]

Consider a sequence of nonnegative integer payment amounts \\(A\\) and a target \\(t\\).

\\[ D(A,t)= \begin{cases} 1,&\exists i,j:\ 0\leq i\<j\<n,\ a_i+a_j=t\\\ 0,&\text{otherwise} \end{cases} \\]

Example:

```plaintext
Amounts = [40, 70, 20, 90]
Target  = 110

Output = True
```

A matching pair exists because:

\\[ 40+70=110 \\]

Decision problems are especially important in computability theory and computational complexity theory.

### **2.6 Search problems**

A search problem returns a witness satisfying a relation.

\\[ R(x,y) \\]

The goal is to find \\(y\\) such that:

\\[ R(x,y)=True \\]

For the preceding payment problem:

```plaintext
Input:  [40, 70, 20, 90], target = 110
Output: (0, 1)
```

Another valid output is:

```plaintext
(2, 3)
```

because:

\\[ 20+90=110 \\]

A search problem can have several acceptable results. Unless the specification requires a particular ordering, any valid witness is acceptable.

### **2.7 Optimization problems**

An optimization problem consists of:

- A feasible solution space.
- Constraints determining feasibility.
- An objective function.
- A direction of optimization.

Formally:

\\[ x^\*=\arg\min\_{x\in F}f(x) \\]

Or:

\\[ x^\*=\arg\max\_{x\in F}f(x) \\]

For settlement deviation minimization:

\\[ \min\_{0\leq i\<j\<n}|a_i+a_j-t| \\]

The objective is to find the pair whose total is closest to the target.

Unlike the exact-match decision problem, this optimization problem can return the best available pair even when no exact match exists, provided at least two records exist.

### **2.8 Function problems**

A function problem computes a specifically defined value.

For example, count every pair that satisfies the target:

\\[ F(A,t)=\sum\_{0\leq i\<j\<n}[a_i+a_j=t] \\]

Given:

```plaintext
Amounts = [40, 70, 20, 90]
Target  = 110
```

The result is:

```plaintext
2
```

Returning the first matching pair would not solve this counting problem.

### **2.9 Relationship between problem types**

| Problem type | Required output           | Can stop at first witness?              |
| ------------ | ------------------------- | --------------------------------------- |
| Decision     | Whether a witness exists  | Yes, if a witness is found              |
| Search       | One valid witness         | Yes, if any valid witness is acceptable |
| Counting     | Number of valid witnesses | Generally no                            |
| Optimization | Best feasible witness     | Only when optimality can be established |

This distinction directly affects algorithm design.

An algorithm for one problem type is not automatically a correct or efficient solution to another problem type.

## **03 — Mathematical foundations**

### **3.1 Formal input and output domains**

Before implementing the payment-pair search problem, define its domain precisely.

Let:

\\[ A=\langle a_0,a_1,\ldots,a\_{n-1}\rangle \\]

Where:

\\[ a_i\in\mathbb{Z},\qquad 0\leq a_i\leq 2^{63}-1 \\]

The target amount satisfies the same numeric constraints.

The output is either:

- A pair of distinct valid indices \\((i,j)\\).
- A distinguished value \\(\bot\\), representing no solution.

The search relation is:

\\[ R(A,t,i,j)= (0\leq i\<j\<n)\land(a_i+a_j=t) \\]

For a no-solution output:

\\[ F(A,t)=\bot \iff \neg\exists i,j:R(A,t,i,j) \\]

### **3.2 Complete behavioral contract**

| Requirement          | Specification                                          |
| -------------------- | ------------------------------------------------------ |
| Input                | Finite, stable sequence of nonnegative integer amounts |
| Target               | Nonnegative signed 64-bit integer                      |
| Output               | Matching indices or no solution                        |
| Index constraint     | Two distinct input positions                           |
| Duplicates           | Allowed as separate occurrences                        |
| Empty input          | No solution                                            |
| Single-element input | No solution                                            |
| Multiple solutions   | Return the lexicographically first index pair          |
| Invalid amount       | Reject the input                                       |
| Input mutation       | Not allowed                                            |

Lexicographically first means:

\\[ (i_1,j_1)<\_{\text{lex}}(i_2,j_2) \\]

if either:

\\[ i_1\<i_2 \\]

or:

\\[ i_1=i_2\land j_1\<j_2 \\]

This additional requirement makes the result deterministic when multiple witnesses exist.

### **3.3 Input size is not always numeric magnitude**

This is one of the most important distinctions in algorithm analysis.

Consider the integer:

\\[ x=1,000,000 \\]

Its numeric magnitude is one million.

But its binary representation contains only 20 bits.

\\[ \ell(x)=\lfloor\log_2x\rfloor+1 \quad\text{for }x\geq1 \\]

For zero, we conventionally use one bit in its ordinary binary encoding.

| Numeric value | Binary representation  | Encoded bit length |
| ------------- | ---------------------- | ------------------ |
| 1             | `1`                    | 1                  |
| 7             | `111`                  | 3                  |
| 15            | `1111`                 | 4                  |
| 255           | `11111111`             | 8                  |
| 65,535        | Sixteen ones           | 16                 |
| 1,000,000     | `11110100001001000000` | 20                 |
| 4,294,967,295 | Thirty-two ones        | 32                 |

An algorithm that performs one iteration for every integer from 1 to \\(x\\) has time complexity:

\\[ T(x)=\Theta(x) \\]

But if the actual input length is \\(L\\) bits:

\\[ 2^{L-1}\leq x\leq2^L-1 \\]

Then:

\\[ T(L)=\Theta(2^L) \\]

The same algorithm is linear in numeric magnitude but exponential in encoded input length.

### **3.4 Numeric magnitude versus encoded length**

### **Numeric magnitude and bit-length simulator**

Input bit length

## **16 bits**

Largest unsigned integer represented by these bits

# **65,535**

11111111 11111111

Decrement-to-zero iterations

# **65,535**

Right-shift-to-zero iterations

# **16**

The loops perform different elementary operations; this comparison illustrates numeric magnitude versus bit length, not a measured speedup.

### **3.5 Input encoding for sequences**

Suppose a transaction sequence contains \\(n\\) records, each consisting of:

- A 64-bit identifier.
- A 64-bit amount.

Ignoring record headers and sequence metadata, the encoded payload requires:

\\[ L=128n \\]

bits.

Under this fixed-width representation:

\\[ L=\Theta(n) \\]

Therefore, a linear scan is linear in both the record count and encoded payload length.

But if amounts are arbitrary-precision integers and each amount has a different bit length, the input size becomes closer to:

\\[ L=\sum\_{i=1}^{n}\ell(a_i)+L\_{\text{metadata}} \\]

We can no longer assume that all arithmetic operations have the same computational cost.

### **3.6 Polynomial complexity**

An algorithm is polynomial-time with respect to its encoded input length \\(L\\) if its time is bounded by:

\\[ O(L^k) \\]

for some fixed constant \\(k\\).

Examples include:

\\[ O(L),\quad O(L^2),\quad O(L^3) \\]

By contrast:

\\[ O(2^L) \\]

is exponential in the encoded input length.

### **3.7 Pseudopolynomial complexity**

A pseudopolynomial-time algorithm has a running time bounded by a polynomial in the numeric values of the input, rather than necessarily a polynomial in the number of bits required to encode those values.

Consider a dynamic programming algorithm with:

\\[ T(n,W)=O(nW) \\]

Where \\(W\\) is a numeric capacity.

If the capacity is encoded using \\(b\\) bits:

\\[ W\leq2^b-1 \\]

The worst-case time in terms of \\(b\\) can be:

\\[ O(n2^b) \\]

This is pseudopolynomial rather than necessarily polynomial in the binary-encoded input length.

Classic examples include:

- Dynamic programming for subset sum.
- Capacity-based knapsack algorithms.
- Some integer-weight and target-based algorithms.

We will study these in depth during the dynamic programming phases.

## **04 — Internal architecture and memory layout**

A computational model is a mathematical abstraction of a machine.

Its purpose is not necessarily to reproduce every hardware detail. Instead, it specifies which operations are available, what information is stored and how computational cost is measured.

### **4.1 Random Access Machine model**

The Random Access Machine (RAM) model represents a computer using:

- A program.
- An instruction pointer.
- Registers.
- Addressable memory.
- Elementary operations.
- Input and output mechanisms.

Typical abstract instructions include:

| Instruction         | Meaning                     |
| ------------------- | --------------------------- |
| `LOAD R1, address`  | Read a memory location      |
| `STORE address, R1` | Write a memory location     |
| `ADD R1, R2`        | Add register values         |
| `SUB R1, R2`        | Subtract register values    |
| `CMP R1, R2`        | Compare values              |
| `JUMP label`        | Change instruction position |
| `HALT`              | Terminate execution         |

The exact instruction set varies by formal model.

### **4.2 Random-access assumption**

The RAM abstraction treats accessing a valid memory address as an elementary operation whose cost does not depend on the address.

For example:

```plaintext
A[0]
A[100]
A[1000000]
```

These can all have constant abstract access cost.

Real computers have memory hierarchies, caching, address translation and variable latency. The RAM model deliberately abstracts those details away.

### **4.3 Unit-cost RAM model**

Under a unit-cost RAM model, the supported elementary operations have constant cost.

For example:

\\[ Cost(ADD)=1 \\]

\\[ Cost(CMP)=1 \\]

\\[ Cost(LOAD)=1 \\]

If a loop performs a fixed number of operations per iteration:

\\[ T(n)=c_0+c_1n \\]

Therefore:

\\[ T(n)=\Theta(n) \\]

This is a useful introductory approximation, especially when operands fit into normal fixed-width machine words.

However, giving constant cost to arbitrarily large integers can make the model unrealistically powerful.

### **4.4 Word-RAM model**

The word-RAM model introduces fixed-size machine words of \\(w\\) bits.

Common assumptions include:

- Memory is organized into addressable words.
- A word can represent a memory address.
- Basic arithmetic, comparisons and bitwise operations on a constant number of words have constant cost.
- Operations involving many words may require proportionally greater work.

To address \\(n\\) distinct memory locations, the address width must satisfy:

\\[ 2^w\geq n \\]

Hence:

\\[ w\geq\lceil\log_2n\rceil \\]

Many theoretical word-RAM analyses assume:

\\[ w=\Theta(\log n) \\]

This is a scalable mathematical model, not a statement that physical computers dynamically change their machine-word width.

### **4.5 Comparison model**

The comparison model restricts an algorithm's ability to learn ordering information.

An algorithm may compare two keys:

\\[ a_i\<a_j \\]

but cannot exploit arbitrary internal properties of the key representation to obtain ordering information.

This model is particularly useful for proving lower bounds on:

- Comparison-based sorting.
- Searching ordered collections.
- Selection algorithms.

For example, a comparison-based sorting algorithm cannot assume that integer bit patterns can be used directly for radix sorting.

Radix sort works under a richer model that permits digit or bit operations.

### **4.6 Bit-complexity model**

The bit-complexity model measures computational work in terms of individual bits or operations on bounded-size representations.

Consider adding two \\(b\\)-bit integers:

\\[ x+y \\]

A conventional ripple-carry addition performs work proportional to the number of bits:

\\[ T\_{\text{add}}(b)=O(b) \\]

Similarly, conventional schoolbook multiplication has:

\\[ T\_{\text{multiply}}(b)=O(b^2) \\]

More sophisticated multiplication algorithms can improve this bound.

The important point is that arbitrary-precision arithmetic is not automatically constant-time.

### **4.7 Multiword integer representation**

If each word contains \\(w\\) bits, representing a \\(b\\)-bit integer requires approximately:

\\[ k=\left\lceil\frac{b}{w}\right\rceil \\]

words, ignoring administrative metadata.

A straightforward addition algorithm uses:

\\[ O(k) \\]

word operations.

### **4.8 Computational model comparison**

| Model                    | Fundamental cost unit                        | Common application                        |
| ------------------------ | -------------------------------------------- | ----------------------------------------- |
| Unit-cost RAM            | Abstract instruction or arithmetic operation | Introductory complexity analysis          |
| Word-RAM                 | Bounded-width word operation                 | Data structures and algorithm engineering |
| Comparison model         | Key comparison                               | Sorting and searching lower bounds        |
| Bit model                | Bit-level work                               | Arbitrary-precision arithmetic            |
| Turing machine           | Machine transition                           | Computability and theoretical complexity  |
| External-memory model    | Block transfers                              | Database and storage algorithms           |
| Parallel work-span model | Work and dependency depth                    | Parallel algorithms                       |

We will study external-memory and parallel computational models in later lessons.

## **05 — Algorithm mechanics and execution diagrams**

### **5.1 Brute-force pair-search algorithm**

Our standalone search problem is:

> Find the lexicographically first pair of distinct payment positions whose amounts sum exactly to the target.

A straightforward solution enumerates every possible pair:

```plaintext
FUNCTION FindPair(A, target):

    Validate input

    checks ← 0

    FOR i ← 0 TO length(A) - 1:

        FOR j ← i + 1 TO length(A) - 1:

            checks ← checks + 1

            IF A[i] + A[j] = target:

                RETURN (i, j), checks

    RETURN NoSolution, checks
```

The implementation will compute the equality using safe subtraction rather than potentially overflowing fixed-width addition.

### **5.2 Search-space representation**

For five elements, valid index pairs are:

The condition \\(i\<j\\):

- Excludes pairing an element with itself.
- Excludes reversed duplicates.
- Establishes deterministic pair-enumeration order.

### **5.3 Overflow-safe equality**

A naïve fixed-width implementation might use:

```csharp
if (amounts[i] + amounts[j] == target)
```

However, adding two nonnegative 64-bit signed integers may overflow.

For our nonnegative domain, we can use:

\\[ a_i\leq t\land a_j=t-a_i \\]

This is equivalent to:

\\[ a_i+a_j=t \\]

When \\(a_i\leq t\\), subtracting \\(a_i\\) from \\(t\\) remains within the nonnegative signed 64-bit range.

The transformation is an example of preserving mathematical semantics while adapting to machine representation constraints.

It depends on the nonnegative input contract. A signed-amount domain would require different overflow reasoning.

### **5.4 Interactive pair-search execution trace**

Settlement target

110150160200

| Pair   | Calculation   | Result  |
| ------ | ------------- | ------- |
| (0, 1) | 40 + 70 = 110 | Pending |
| (0, 2) | 40 + 20 = 60  | Pending |
| (0, 3) | 40 + 90 = 130 | Pending |
| (1, 2) | 70 + 20 = 90  | Pending |
| (1, 3) | 70 + 90 = 160 | Pending |
| (2, 3) | 20 + 90 = 110 | Pending |

Pair checks

### **0 / 6**

Continue enumerating candidate pairs.

ResetPreviousNext check&#x20;

### **5.5 Decision problem derived from search**

A decision procedure can be implemented by invoking the search algorithm:

```plaintext
FUNCTION ExistsPair(A, target):

    result ← FindPair(A, target)

    RETURN result contains a witness
```

The returned Boolean is correct because the search algorithm returns a witness if and only if a valid pair exists.

For this particular problem, both decision and search can use the same enumeration procedure.

This does not establish that decision and search have equivalent complexity for every computational problem.

## **06 — Step-by-step worked examples**

### **6.1 Successful search**

```plaintext
Amounts = [40, 70, 20, 90]
Target  = 160
```

| Check | Indices | Amounts | Sum | Match? |
| ----- | ------- | ------- | --- | ------ |
| 1     | (0, 1)  | 40, 70  | 110 | No     |
| 2     | (0, 2)  | 40, 20  | 60  | No     |
| 3     | (0, 3)  | 40, 90  | 130 | No     |
| 4     | (1, 2)  | 70, 20  | 90  | No     |
| 5     | (1, 3)  | 70, 90  | 160 | Yes    |

Result:

```plaintext
Witness: (1, 3)
Pair checks: 5
```

Pair \\((2,3)\\) does not need to be inspected because the first valid witness has already been found.

### **6.2 Multiple witnesses**

```plaintext
Amounts = [40, 70, 20, 90]
Target  = 110
```

Two pairs satisfy the relation:

```plaintext
(0, 1)
(2, 3)
```

The algorithm returns:

```plaintext
(0, 1)
```

because it is lexicographically first.

### **6.3 Missing witness**

```plaintext
Amounts = [2, 4, 6]
Target  = 7
```

Possible sums are:

\\[ 2+4=6 \\]

\\[ 2+6=8 \\]

\\[ 4+6=10 \\]

No exact match exists.

Result:

```plaintext
Witness: None
Pair checks: 3
```

### **6.4 Duplicate values and distinct indices**

```plaintext
Amounts = [50, 50]
Target  = 100
```

Result:

```plaintext
Witness: (0, 1)
```

The values are equal, but they occupy distinct positions.

By comparison:

```plaintext
Amounts = [50]
Target  = 100
```

There is no solution because the same input position cannot be selected twice.

### **6.5 Overflow boundary**

Let:

\\[ M=2^{63}-1 \\]

Given:

```plaintext
Amounts = [M, 1, 0]
Target  = M
```

The first candidate pair has mathematical sum:

\\[ M+1=2^{63} \\]

This cannot be represented as a signed 64-bit integer.

Using safe subtraction:

```plaintext
Check pair (0, 1):

target - M = 0

1 == 0 → False
```

The next candidate:

```plaintext
Check pair (0, 2):

target - M = 0

0 == 0 → True
```

Result:

```plaintext
Witness: (0, 2)
Pair checks: 2
```

No overflowing addition is required.

### **6.6 Numeric-magnitude loop**

Consider an integer:

```plaintext
x = 15
```

Algorithm A repeatedly decrements it:

```plaintext
15 → 14 → 13 → ... → 1 → 0
```

Number of iterations:

\\[ 15 \\]

Algorithm B repeatedly shifts it right by one bit:

```plaintext
1111 → 0111 → 0011 → 0001 → 0000
```

Number of iterations:

\\[ 4 \\]

The first loop measures numeric magnitude. The second measures the number of significant bits for positive integers.

The two loops compute different quantities. Their comparison demonstrates why distinguishing numeric magnitude from bit length is fundamental to complexity analysis.

## **07 — Correctness proofs and invariants**

### **7.1 Search algorithm correctness**

To establish correctness, we need to show:

1. Every returned witness satisfies the required relation.
2. If the algorithm returns no solution, no valid witness exists.
3. The chosen witness is lexicographically first.
4. The algorithm terminates.

### **7.2 Search-space invariant**

Define the ordered set of valid candidate pairs:

\\[ P=\\{(i,j):0\leq i\<j\<n\\} \\]

Order the candidates lexicographically.

At the start of each candidate check, the invariant is:

> Every earlier candidate in the enumeration has been examined and does not satisfy the target equality.

### **7.3 Initialization**

Before the first pair check, no candidates have been examined.

The claim that all earlier candidates have failed holds vacuously.

Therefore, the invariant is initially true.

### **7.4 Maintenance**

Suppose the invariant holds before checking candidate \\((i,j)\\).

There are two cases.

**Case 1: The candidate is valid.**

\\[ a_i+a_j=t \\]

The algorithm returns \\((i,j)\\).

All earlier candidates are invalid according to the invariant. Consequently, the returned witness is the lexicographically first valid pair.

**Case 2: The candidate is invalid.**

\\[ a_i+a_j\ne t \\]

The algorithm advances to the next candidate.

Every previous candidate, including the newly examined candidate, has failed. Therefore, the invariant remains true.

### **7.5 Termination and completeness**

The candidate set is finite.

Its size is:

\\[ |P|=\binom{n}{2} \\]

Define the loop variant:

\\[ V=|P|-processedCandidates \\]

Each unsuccessful check reduces \\(V\\) by one.

The algorithm either:

- Returns a valid witness before all candidates are exhausted.
- Finishes checking every candidate.

If it finishes without a witness, the invariant establishes that all valid index pairs have failed.

Therefore:

\\[ \neg\exists i,j:R(A,t,i,j) \\]

The no-solution output is correct.

### **7.6 Correctness of overflow-safe subtraction**

For nonnegative values constrained to the input domain:

\\[ a_i+a_j=t \implies a_i\leq t \\]

Rearranging the equality:

\\[ a_j=t-a_i \\]

Conversely, if:

\\[ a_i\leq t \land a_j=t-a_i \\]

Then, using mathematical integers:

\\[ a_i+a_j=a_i+t-a_i=t \\]

Therefore:

\\[ a_i+a_j=t \iff a_i\leq t\land a_j=t-a_i \\]

This proves that the implementation's safe comparison satisfies the original specification.

### **7.7 Correctness of the bit-length loop**

For positive integer \\(x\\), each right shift computes:

\\[ x\_{k+1}=\left\lfloor\frac{x_k}{2}\right\rfloor \\]

After \\(k\\) iterations:

\\[ x_k=\left\lfloor\frac{x}{2^k}\right\rfloor \\]

The loop terminates when:

\\[ \left\lfloor\frac{x}{2^k}\right\rfloor=0 \\]

Equivalently:

\\[ 2^k>x \\]

The smallest integer \\(k\\) satisfying this condition is:

\\[ k=\lfloor\log_2x\rfloor+1 \\]

Thus, for positive inputs, the number of shifts equals the binary bit length.

For zero, the algorithm returns zero significant bits, matching the convention used by Python's `int.bit_length()`. This differs from the one-bit textual encoding `"0"`.

## **08 — Time and space complexity**

### **8.1 Deriving the pair-enumeration cost**

For an input containing \\(n\\) elements:

- The first element can be paired with \\(n-1\\) later elements.
- The second can be paired with \\(n-2\\) later elements.
- The third can be paired with \\(n-3\\) later elements.

The total number of candidates is:

\\[ W(n)=\sum\_{i=0}^{n-1}(n-i-1) \\]

Rearranging:

\\[ W(n)=0+1+2+\cdots+(n-1) \\]

Using the arithmetic-series formula:

\\[ W(n)=\frac{n(n-1)}{2} \\]

Equivalently:

\\[ W(n)=\binom{n}{2} \\]

Therefore, the worst-case number of candidate checks is:

\\[ W(n)=\frac{n^2-n}{2} \\]

And:

\\[ T\_{\text{worst}}(n)=\Theta(n^2) \\]

### **8.2 Best-case and worst-case behavior**

The search loop itself can terminate after a single pair check.

However, our implementation validates all input amounts before starting the search.

Therefore, for valid inputs of size \\(n\\):

| Case                    | Candidate checks     | Full runtime, including validation |
| ----------------------- | -------------------- | ---------------------------------- |
| First candidate matches | 1                    | \\(\Theta(n)\\)                    |
| Match discovered late   | Up to \\(n(n-1)/2\\) | Up to \\(\Theta(n^2)\\)            |
| No matching candidate   | \\(n(n-1)/2\\)       | \\(\Theta(n^2)\\)                  |

An average-case claim requires an explicit probability model for the input and target distributions. We will not assume that matches are uniformly distributed without evidence.

### **8.3 Complexity growth**

Linear scanAll candidate pairs

01.5K3K4.5K6K0255075100

The difference becomes substantial as \\(n\\) grows.

| Input records | Maximum pair checks |
| ------------- | ------------------- |
| 10            | 45                  |
| 100           | 4,950               |
| 1,000         | 499,500             |
| 10,000        | 49,995,000          |
| 100,000       | 4,999,950,000       |
| 1,000,000     | 499,999,500,000     |

### **8.4 Space complexity**

The pair-search algorithm maintains:

```plaintext
Input sequence reference
Target amount
Outer-loop index i
Inner-loop index j
Pair-check counter
Optional witness
```

It does not create a collection containing all possible pairs.

Under fixed-width word assumptions:

\\[ S\_{\text{auxiliary}}(n)=O(1) \\]

The input occupies:

\\[ S\_{\text{input}}(n)=O(n) \\]

Generating and materializing the input is separate from the algorithm's auxiliary-memory requirement.

If indices and the operation counter are treated as genuinely unbounded integers, the state requires logarithmically growing bit storage.

### **8.5 Comparison with other algorithms**

The same search problem can be approached using different techniques.

| Algorithm                    | Typical time        | Auxiliary storage        | Important condition                          |
| ---------------------------- | ------------------- | ------------------------ | -------------------------------------------- |
| Pair enumeration             | \\(O(n^2)\\)        | \\(O(1)\\)               | No preprocessing required                    |
| Hash complement search       | Expected \\(O(n)\\) | \\(O(n)\\)               | Ordinary hash assumptions                    |
| Sorting plus two pointers    | \\(O(n\log n)\\)    | Implementation-dependent | Sorting permitted; preserve original indices |
| Two pointers on sorted input | \\(O(n)\\)          | \\(O(1)\\)               | Input already sorted                         |

The faster variants must be designed carefully to honor our requirement to return the lexicographically first pair of original indices. Some textbook versions return any valid pair instead.

### **8.6 Comparison lower bounds**

A computational model can be used to prove what no algorithm operating within that model can improve beyond.

Consider sorting \\(n\\) distinct elements using comparisons.

There are:

\\[ n! \\]

possible input orderings.

Each binary comparison offers at most two outcomes for distinct elements.

A binary decision tree with height \\(h\\) has at most:

\\[ 2^h \\]

leaves.

To distinguish every possible ordering:

\\[ 2^h\geq n! \\]

Therefore:

\\[ h\geq\log_2(n!) \\]

Using the fact that the largest approximately \\(n/2\\) factors in \\(n!\\) are each at least \\(n/2\\):

\\[ n!\geq \left(\frac{n}{2}\right)^{\lfloor n/2\rfloor} \\]

Taking logarithms:

\\[ \log_2(n!) \geq \lfloor n/2\rfloor\log_2(n/2) \\]

Hence:

\\[ h=\Omega(n\log n) \\]

This is the comparison-based sorting lower bound.

Radix sorting can avoid this specific lower bound because it does not restrict itself to comparisons alone.

### **8.7 Bit complexity of the two numeric loops**

| Operation            | Iteration count                                     |
| -------------------- | --------------------------------------------------- |
| Repeated decrement   | \\(x\\)                                             |
| Repeated right shift | \\(\lfloor\log_2x\rfloor+1\\), for positive \\(x\\) |

Let \\(L\\) represent the binary bit length of \\(x\\).

For the decrement loop:

\\[ T\_{\text{iterations}}(L)=\Theta(2^L) \\]

For the shifting loop:

\\[ T\_{\text{iterations}}(L)=\Theta(L) \\]

However, if arbitrary-precision integers are used, each shift may require copying or manipulating multiple words.

Under a straightforward bit-cost implementation, the successive integer widths are approximately:

\\[ L,L-1,L-2,\ldots,1 \\]

The total upper-bound work becomes:

\\[ L+(L-1)+\cdots+1 =\frac{L(L+1)}{2} \\]

Thus, a straightforward implementation may take \\(O(L^2)\\) bit-level work despite performing only \\(\Theta(L)\\) loop iterations.

This is why operation counting and bit-level resource analysis must be distinguished.

### **8.8 Turing-machine computational model**

The RAM and word-RAM models help us analyze the efficiency of algorithms.

The Turing-machine model helps us investigate a more fundamental question:

**Which problems can be solved algorithmically at all?**

A deterministic Turing machine consists of:

- A potentially unbounded tape.
- A finite alphabet of tape symbols.
- A read/write head.
- A finite set of states.
- A transition function.
- An initial state.
- Accepting and rejecting halting states.

Unlike physical storage, the tape is a mathematical abstraction that permits an arbitrarily large finite portion to be used during computation.

### **8.9 Formal Turing-machine definition**

One standard deterministic Turing-machine definition is:

\\[ M=(Q,\Sigma,\Gamma,\delta,q_0,q\_{accept},q\_{reject}) \\]

Where:

| Symbol            | Meaning                                   |
| ----------------- | ----------------------------------------- |
| \\(Q\\)           | Finite set of machine states              |
| \\(\Sigma\\)      | Input alphabet                            |
| \\(\Gamma\\)      | Tape alphabet, including the blank symbol |
| \\(\delta\\)      | Transition function                       |
| \\(q_0\\)         | Initial state                             |
| \\(q\_{accept}\\) | Accepting halting state                   |
| \\(q\_{reject}\\) | Rejecting halting state                   |

A typical transition function is:

\\[ \delta: (Q\setminus\\{q\_{accept},q\_{reject}\\})\times\Gamma \rightarrow Q\times\Gamma\times\\{L,R\\} \\]

Given the current state and scanned symbol, one transition specifies:

1. The next state.
2. The symbol to write.
3. The direction in which the head moves.

### **8.10 Worked Turing-machine example: unary increment**

Unary notation represents a nonnegative number by repeating a symbol.

```plaintext
3 = 111
4 = 1111
```

We want to append one additional `1` to a unary input.

Define a scanning state \\(q_s\\):

| Current state | Read symbol | Write symbol | Move  | Next state  |
| ------------- | ----------- | ------------ | ----- | ----------- |
| \\(q_s\\)     | `1`         | `1`          | Right | \\(q_s\\)   |
| \\(q_s\\)     | Blank       | `1`          | Right | Halt/accept |

For valid unary input containing only `1` symbols, the machine scans to the first blank, writes `1` and terminates.

**Unary increment: 3 → 4**

Start with the head on the first symbol.

ResetPreviousNext transition

The machine performs four transitions for this three-symbol input.

For an input of \\(n\\) unary symbols:

\\[ T(n)=n+1=\Theta(n) \\]

If the same numeric value were represented in binary, its encoded length would be logarithmic in its magnitude.

### **8.11 Universal Turing machine**

A universal Turing machine can simulate another Turing machine using an encoding of:

- The simulated machine's transition rules.
- Its input.
- Its current simulated configuration.

Conceptually:

\\[ U(\langle M\rangle,x)=M(x) \\]

Here, \\(\langle M\rangle\\) denotes a finite encoding of the machine \\(M\\).

This is related to the stored-program concept: a computational procedure can itself be represented as data and interpreted by another computational system.

Universality does not imply that the simulation has the same running time or memory consumption as the simulated machine.

### **8.12 Computability and decidability**

A problem is computable when an algorithm exists that produces the required result for every valid input, under the relevant formal definition.

For a decision problem:

| Classification | Meaning                                                                        |
| -------------- | ------------------------------------------------------------------------------ |
| Decidable      | A machine always terminates with the correct yes/no answer                     |
| Recognizable   | A machine accepts every yes-instance but may fail to halt on some no-instances |
| Undecidable    | No algorithm always terminates with the correct answer for every instance      |

For example, our exact payment-pair decision problem is decidable.

The finite candidate space guarantees that an exhaustive search terminates.

### **8.13 Church–Turing thesis**

The Church–Turing thesis states, informally, that every effectively computable function can be computed by a Turing machine.

Other classical computational formalisms include:

- Lambda calculus.
- General recursive functions.
- Ordinary general-purpose programming languages under idealized resource assumptions.

These can express the same class of effectively computable functions under suitable formal interpretations.

The Church–Turing thesis is not itself a mathematical theorem about ordinary physical computers. The phrase *effectively computable* expresses an informal concept connected to formal models.

It also does not imply that different models are equally efficient.

### **8.14 The halting problem**

The halting problem asks whether an arbitrary program eventually stops when executed on a particular input.

Define a hypothetical universal decision algorithm:

\\[ H(P,x)= \begin{cases} 1,&P(x)\text{ eventually halts}\\\ 0,&P(x)\text{ runs forever} \end{cases} \\]

The question is whether such an algorithm exists for every possible program \\(P\\) and input \\(x\\).

The answer is no.

### **8.15 Halting-problem contradiction proof**

Assume that a total, always-correct halting decider \\(H\\) exists.

Construct a new program:

```plaintext
FUNCTION D(P):

    IF H(P, P) = HALTS:

        LOOP FOREVER

    ELSE:

        HALT
```

Now consider:

```plaintext
D(D)
```

There are two possibilities.

**Ask H whether D(D) halts**

**H predicts HALTS**

D deliberately loops forever.

Contradiction

**H predicts RUNS FOREVER**

D deliberately halts.

Contradiction

**No total, always-correct universal halting decider can exist.**

Both possible answers contradict the assumed correctness of \\(H\\).

Our original assumption must therefore be false.

### **8.16 Practical implications**

The halting problem does not mean we cannot prove that any particular algorithm terminates.

We successfully proved termination for pair enumeration using a decreasing finite loop variant.

It means that there is no universally correct termination detector for all arbitrary programs and inputs.

Practical engineering tools instead use:

- Restricted program analysis.
- Loop bounds.
- Invariants and ranking functions.
- Static analysis.
- Model checking over finite models.
- Timeouts and resource limits.

A timeout establishes that an operation has not finished within a particular budget. It does not prove that the operation will never finish.

### **8.17 Computability versus computational complexity**

| Question                                             | Discipline              |
| ---------------------------------------------------- | ----------------------- |
| Does a solving algorithm exist?                      | Computability theory    |
| Does a decision algorithm always terminate?          | Decidability theory     |
| How much time does a solving algorithm require?      | Time complexity         |
| How much memory does it require?                     | Space complexity        |
| Can it finish within a practical engineering budget? | Performance engineering |

A problem can be decidable yet computationally expensive.

For example, exhaustive enumeration of all subsets of a finite set always terminates, but its \\(2^n\\) search space becomes impractical as \\(n\\) grows.

## **09 — Implementation from scratch in C#**

Our C# laboratory implements four fundamental ideas:

1. Typed decision and search problem interfaces.
2. A deterministic payment-pair search.
3. Explicit operation counting.
4. Numeric-magnitude versus bit-length experiments.

### **9.1 Typed computational problem interfaces**

```csharp
using System;
using System.Collections.Generic;

public interface IDecisionProblem<TInput>
{
    bool Decide(TInput input);
}

public interface ISearchProblem<TInput, TResult>
{
    TResult Search(TInput input);
}
```

The interfaces define the logical contracts without prescribing the implementation.

### **9.2 Input and output representations**

```csharp
public sealed record PaymentInput(
    IReadOnlyList<long> Amounts,
    long Target
);

public readonly record struct PairWitness(
    int FirstIndex,
    int SecondIndex
);

public readonly record struct SearchResult(
    PairWitness? Witness,
    long PairChecks
)
{
    public bool Found => Witness.HasValue;
}
```

Notice that the result includes both:

- A functional result: the witness.
- A diagnostic result: the number of candidate checks.

These are logically separate concepts. The operation counter is included for educational instrumentation.

### **9.3 Pair-enumeration algorithm**

```csharp
public sealed class PaymentPairProblem :
    IDecisionProblem<PaymentInput>,
    ISearchProblem<PaymentInput, SearchResult>
{
    public SearchResult Search(PaymentInput input)
    {
        ArgumentNullException.ThrowIfNull(input);
        ArgumentNullException.ThrowIfNull(input.Amounts);

        if (input.Target < 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(input.Target));
        }

        IReadOnlyList<long> amounts = input.Amounts;

        foreach (long amount in amounts)
        {
            if (amount < 0)
            {
                throw new ArgumentException(
                    "Payment amounts must be nonnegative.");
            }
        }

        long checks = 0;

        for (int i = 0; i < amounts.Count; i++)
        {
            for (int j = i + 1; j < amounts.Count; j++)
            {
                checks++;

                // Avoid possible signed integer overflow.
                if (amounts[i] <= input.Target &&
                    amounts[j] == input.Target - amounts[i])
                {
                    return new SearchResult(
                        new PairWitness(i, j),
                        checks);
                }
            }
        }

        return new SearchResult(null, checks);
    }

    public bool Decide(PaymentInput input)
    {
        return Search(input).Found;
    }
}
```

The algorithm explicitly enumerates candidate pairs without delegating the core computation to a library search operation.

The complexity analysis assumes that `Amounts` supports constant-time indexing, as an array does. The `IReadOnlyList<T>` interface alone does not guarantee this property.

### **9.4 Deterministic input generation**

```csharp
public static class InputGenerator
{
    public static long[] GenerateEvenAmounts(int n)
    {
        if (n < 0)
        {
            throw new ArgumentOutOfRangeException(nameof(n));
        }

        long[] amounts = new long[n];

        for (int i = 0; i < n; i++)
        {
            amounts[i] = 2L * (1 + i % 5);
        }

        return amounts;
    }
}
```

For \\(n=12\\), the generator produces:

```plaintext
[2, 4, 6, 8, 10, 2, 4, 6, 8, 10, 2, 4]
```

Every value is even. Every pair sum is therefore even.

An odd target guarantees that no matching pair exists, creating a deterministic worst-case search fixture.

We use target `1` in the performance experiment.

### **9.5 Numeric-magnitude operation counter**

```csharp
public static class ComputationalModels
{
    public static long CountDecrements(long value)
    {
        if (value < 0 || value > 1_000_000)
        {
            throw new ArgumentOutOfRangeException(
                nameof(value),
                "Use a nonnegative value within the laboratory limit.");
        }

        long operations = 0;

        while (value > 0)
        {
            value--;
            operations++;
        }

        return operations;
    }

    public static int CountRightShifts(long value)
    {
        if (value < 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(value));
        }

        int operations = 0;

        while (value > 0)
        {
            value >>= 1;
            operations++;
        }

        return operations;
    }
}
```

The decrement loop includes an explicit laboratory resource limit. This prevents accidental execution on extremely large numeric inputs.

The right-shift loop returns the number of significant bits.

### **9.6 Standalone execution example and software checks**

Append this class to the preceding C# code in one console application.

```csharp
public static class Program
{
    private static void AssertEqual<T>(
        T expected,
        T actual)
    {
        if (!EqualityComparer<T>.Default.Equals(
                expected, actual))
        {
            throw new InvalidOperationException(
                $"Expected: {expected}; Actual: {actual}");
        }
    }

    public static void Main()
    {
        var problem = new PaymentPairProblem();

        var input = new PaymentInput(
            new long[] { 40, 70, 20, 90 },
            110);

        var result = problem.Search(input);

        Console.WriteLine($"Found: {result.Found}");
        Console.WriteLine($"Witness: {result.Witness}");
        Console.WriteLine($"Checks: {result.PairChecks}");

        // Multiple witnesses: first one selected.
        AssertEqual(
            new SearchResult(new PairWitness(0, 1), 1),
            result);

        // Empty input.
        AssertEqual(
            new SearchResult(null, 0),
            problem.Search(new PaymentInput(
                Array.Empty<long>(), 0)));

        // Distinct positions containing equal values.
        AssertEqual(
            true,
            problem.Decide(new PaymentInput(
                new long[] { 50, 50 }, 100)));

        // Single element cannot pair with itself.
        AssertEqual(
            false,
            problem.Decide(new PaymentInput(
                new long[] { 50 }, 100)));

        // Integer overflow boundary.
        AssertEqual(
            new SearchResult(new PairWitness(0, 2), 2),
            problem.Search(new PaymentInput(
                new long[] { long.MaxValue, 1, 0 },
                long.MaxValue)));

        // Deterministic worst-case input.
        long[] amounts =
            InputGenerator.GenerateEvenAmounts(100);

        var absent = problem.Search(
            new PaymentInput(amounts, 1));

        AssertEqual(4950L, absent.PairChecks);
        AssertEqual(false, absent.Found);

        // Computational model experiments.
        AssertEqual(
            255L,
            ComputationalModels.CountDecrements(255));

        AssertEqual(
            8,
            ComputationalModels.CountRightShifts(255));

        Console.WriteLine("All software checks passed.");
    }
}
```

Expected initial output:

```plaintext
Found: True
Witness: PairWitness { FirstIndex = 0, SecondIndex = 1 }
Checks: 1
All software checks passed.
```

**Execution status:** The C# source targets a modern .NET environment. The available execution environment does not have the .NET SDK, so compilation and execution remain unverified.

## **10 — Implementation from scratch in Python**

### **10.1 Search-result model**

```python
from dataclasses import dataclass
from typing import Sequence

MAX64 = (1 << 63) - 1


@dataclass(frozen=True, slots=True)
class SearchResult:
    witness: tuple[int, int] | None
    pair_checks: int
```

The Python representation preserves the same logical result contract as the C# implementation.

### **10.2 Input validation**

```python
def check_amount(value: int) -> None:

    if (
        type(value) is not int
        or not 0 <= value <= MAX64
    ):
        raise ValueError("invalid amount")
```

The explicit type check rejects Boolean values, despite Python's `bool` being a subclass of `int`.

The fixed input domain makes cross-language behavioral comparison meaningful.

### **10.3 Search problem implementation**

```python
def find_pair(
    amounts: Sequence[int],
    target: int
) -> SearchResult:

    check_amount(target)

    for amount in amounts:
        check_amount(amount)

    checks = 0

    for i in range(len(amounts)):

        for j in range(i + 1, len(amounts)):

            checks += 1

            if (
                amounts[i] <= target
                and amounts[j] == target - amounts[i]
            ):
                return SearchResult(
                    witness=(i, j),
                    pair_checks=checks
                )

    return SearchResult(
        witness=None,
        pair_checks=checks
    )
```

Although Python integers support arbitrary precision, using the same safe comparison rule makes the implementation directly comparable to C#.

### **10.4 Decision problem implementation**

```python
def exists(
    amounts: Sequence[int],
    target: int
) -> bool:

    return find_pair(
        amounts,
        target
    ).witness is not None
```

### **10.5 Deterministic input generator**

```python
def generate(n: int) -> list[int]:

    if n < 0:
        raise ValueError("negative length")

    return [
        2 * (1 + i % 5)
        for i in range(n)
    ]
```

Both C# and Python generators produce the same numeric fixtures for a given input length.

No dependency on a shared project or runtime-specific random-number generator is necessary.

### **10.6 Numeric operation counters**

```python
def magnitude_count(value: int) -> int:

    check_amount(value)

    if value > 1_000_000:
        raise ValueError("lab limit")

    operations = 0

    while value:

        value -= 1
        operations += 1

    return operations


def bit_count(value: int) -> int:

    check_amount(value)

    operations = 0

    while value:

        value >>= 1
        operations += 1

    return operations
```

The name `bit_count` here refers to the number of shifts until zero, not the population count of set bits.

### **10.7 Example invocation**

```python
amounts = [40, 70, 20, 90]

result = find_pair(amounts, 110)

print(result)
print(exists(amounts, 110))

print(magnitude_count(255))
print(bit_count(255))
```

Output:

```plaintext
SearchResult(witness=(0, 1), pair_checks=1)
True
255
8
```

### **10.8 Deterministic software tests**

```python
cases = [
    (
        [40, 70, 20, 90], 110,
        SearchResult((0, 1), 1)
    ),
    (
        [], 0,
        SearchResult(None, 0)
    ),
    (
        [5], 10,
        SearchResult(None, 0)
    ),
    (
        [5, 5], 10,
        SearchResult((0, 1), 1)
    ),
    (
        [0, 0], 0,
        SearchResult((0, 1), 1)
    ),
    (
        [MAX64, 1, 0], MAX64,
        SearchResult((0, 2), 2)
    ),
    (
        [2, 4, 6], 7,
        SearchResult(None, 3)
    ),
]

for amounts, target, expected in cases:

    assert find_pair(amounts, target) == expected

    assert exists(amounts, target) == (
        expected.witness is not None
    )
```

### **10.9 Independent differential reference**

Python's `itertools.combinations()` provides a useful independent mechanism for generating candidate index pairs.

```python
from itertools import combinations


def reference_search(amounts, target):

    return next(
        (
            (i, j)
            for i, j in combinations(
                range(len(amounts)), 2
            )
            if amounts[i] + amounts[j] == target
        ),
        None
    )
```

This reference uses mathematical integer addition rather than the production algorithm's subtraction-based equality.

That difference is useful for detecting mistakes in the overflow-safe transformation.

### **10.10 Randomized differential testing**

```python
import random

rng = random.Random(42)

for _ in range(400):

    amounts = [
        rng.randrange(21)
        for _ in range(rng.randrange(22))
    ]

    target = rng.randrange(41)

    actual = find_pair(amounts, target)
    expected = reference_search(amounts, target)

    assert actual.witness == expected

    assert exists(amounts, target) == (
        expected is not None
    )
```

### **10.11 Numeric-count reference validation**

```python
values = [
    0, 1, 2, 3, 7, 255, 4095, 65535
]

for value in values:

    assert magnitude_count(value) == value

    assert bit_count(value) == value.bit_length()
```

### **10.12 Actual software validation**

I executed the standalone Python implementations and validation cases during this lesson.

| Software test                            | Actual result              |
| ---------------------------------------- | -------------------------- |
| 7 deterministic search cases             | All passed                 |
| 4 invalid-input cases                    | All passed                 |
| 400 randomized oracle comparisons        | All passed                 |
| Decision/search agreement                | Passed across the fixtures |
| 8 numeric-magnitude and bit-length cases | All passed                 |

Runtime: CPython 3.12.16.

These tests validate implementation behavior. They are not a knowledge assessment.

## **11 — Standard library and source-code investigation**

### **11.1 C# numeric representations**

| Type         | Representation              | Notes                             |
| ------------ | --------------------------- | --------------------------------- |
| `byte`       | Unsigned 8-bit integer      | Small bounded domain              |
| `short`      | Signed 16-bit integer       | Fixed-width arithmetic            |
| `int`        | Signed 32-bit integer       | Common indexing and counting      |
| `long`       | Signed 64-bit integer       | Larger fixed-width values         |
| `ulong`      | Unsigned 64-bit integer     | Larger nonnegative domain         |
| `BigInteger` | Arbitrary-precision integer | Operand-dependent arithmetic cost |

A C# `long` is convenient for analyzing a bounded amount domain under a fixed-width computational model.

However, an exact sum of several valid `long` amounts is not guaranteed to fit inside `long`.

### **11.2 Checked arithmetic**

Consider:

```csharp
long a = long.MaxValue;
long b = 1;

long result = checked(a + b);
```

This raises an `OverflowException`.

By contrast:

```csharp
long result = unchecked(a + b);
```

The fixed-width integer result wraps around.

A computational model that assumes mathematical integers must not silently be implemented using wrapping arithmetic unless wrapping is explicitly part of the specification.

### **11.3 Python arbitrary-precision integers**

Python's ordinary integers support values beyond a machine word.

```python
x = (1 << 63) - 1

print(x + 1)
```

Expected output:

```plaintext
9223372036854775808
```

This avoids fixed-width overflow for the example, but arbitrary-precision arithmetic can require multiple internal digits and allocations.

### **11.4 Standard bit operations**

C# provides bit-oriented operations through `System.Numerics.BitOperations`.

For a nonnegative signed 64-bit value:

```csharp
using System.Numerics;

static int SignificantBitLength(long value)
{
    if (value < 0)
        throw new ArgumentOutOfRangeException(nameof(value));

    return value == 0
        ? 0
        : 64 - BitOperations.LeadingZeroCount((ulong)value);
}
```

Python provides:

```python
value = 65535

print(value.bit_length())
```

Expected output:

```plaintext
16
```

These are standard-library alternatives to our explicitly implemented shift loop.

Their actual runtime characteristics depend on the runtime implementation and operand representation.

### **11.5 Important source investigation targets**

| Runtime source area                     | Relevant behavior                      |
| --------------------------------------- | -------------------------------------- |
| CPython `Objects/longobject.c`          | Integer representation and arithmetic  |
| CPython `Include/cpython/longintrepr.h` | Internal integer digit representation  |
| .NET `BigInteger.cs`                    | Arbitrary-precision integer operations |
| .NET `BigIntegerCalculator`             | Multiword arithmetic                   |
| .NET `BitOperations.cs`                 | Bit-manipulation implementations       |

Official source repositories:

- [CPython](https://github.com/python/cpython?utm_source=chatgpt.com)
- [.NET Runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com)

We have verified the Python behavioral results using `int.bit_length()`. A pinned, line-by-line investigation of runtime source was not performed in this lesson, so the implementation paths above are future investigation targets.

## **12 — Performance benchmarking and optimization**

### **12.1 Experiment A: pair enumeration scaling**

We will measure the worst-case pair-search behavior using deterministic even-valued amounts and the odd target `1`.

This guarantees:

- No witness exists.
- Every candidate pair is examined.
- The operation count is exactly \\(n(n-1)/2\\).

### **12.2 Benchmark implementation**

```python
import statistics
import time


def benchmark(function):

    for _ in range(3):
        function()

    samples = []

    for _ in range(7):

        start = time.perf_counter_ns()

        result = function()

        elapsed = time.perf_counter_ns() - start

        samples.append(elapsed)

    return {
        "result": result,
        "median_ns": statistics.median(samples),
        "samples_ns": samples
    }


for n in (100, 300, 900):

    amounts = generate(n)

    measurement = benchmark(
        lambda: find_pair(amounts, 1)
    )

    expected_checks = n * (n - 1) // 2

    assert (
        measurement["result"].pair_checks
        == expected_checks
    )

    print(n, measurement)
```

Input generation occurs outside the measured interval.

Input validation and candidate enumeration occur inside it.

### **12.3 Actual benchmark environment**

| Parameter                  | Configuration                       |
| -------------------------- | ----------------------------------- |
| Runtime                    | CPython 3.12.16                     |
| Operating system           | Linux                               |
| Architecture               | x86-64                              |
| Processor reported by host | AMD EPYC 9V74                       |
| Input distribution         | Repeating even amounts from 2 to 10 |
| Search target              | 1, guaranteed absent                |
| Warmups                    | 3 per workload                      |
| Measured samples           | 7 per workload                      |
| Timer                      | `time.perf_counter_ns()`            |

### **12.4 Measured pair-search results**

| Input size | Actual pair checks | Median execution time |
| ---------- | ------------------ | --------------------- |
| 100        | 4,950              | 0.136 ms              |
| 300        | 44,850             | 1.468 ms              |
| 900        | 404,550            | 13.971 ms             |

0 ms4 ms8 ms12 ms16 ms100 records300 records900 records

Increasing the input size from 100 to 900 records increased the candidate checks by approximately:

\\[ \frac{404550}{4950}\approx81.73 \\]

This is consistent with quadratic search-space growth.

The measured runtime increased by approximately:

\\[ \frac{13.970976}{0.136462}\approx102.38 \\]

The difference between operation-count growth and measured-runtime growth illustrates the effects of runtime overhead, execution variability and hardware behavior.

### **12.5 Raw pair-search timing samples**

All times are in nanoseconds.

| Input size | Measured samples                                                     |
| ---------- | -------------------------------------------------------------------- |
| 100        | 137193, 136462, 136171, 135921, 946669, 466990, 133237               |
| 300        | 3709870, 2234280, 1381080, 1310055, 1283756, 1790264, 1467607        |
| 900        | 14398116, 13970976, 13699694, 14499851, 12931080, 14421851, 13819380 |

The smaller workloads show substantial timing variability. We have not isolated CPU scheduling, interpreter overhead or other possible causes.

The fixture also makes the first part of the safe comparison false for every candidate, so subtraction is consistently skipped. These times should not be generalized to other amount distributions.

### **12.6 Experiment B: numeric magnitude versus bit complexity**

For each selected bit width \\(b\\), generate:

\\[ x=2^b-1 \\]

Then execute:

- Repeated decrement.
- Repeated right shift.

Analytically:

\\[ C\_{\text{decrement}}(b)=2^b-1 \\]

\\[ C\_{\text{shift}}(b)=b \\]

### **12.7 Actual operation counts and timing results**

| Bit width | Numeric value | Decrement iterations | Shift iterations |
| --------- | ------------- | -------------------- | ---------------- |
| 8         | 255           | 255                  | 8                |
| 12        | 4,095         | 4,095                | 12               |
| 16        | 65,535        | 65,535               | 16               |

Measured median execution times:

| Bit width | Decrement    | Right shift |
| --------- | ------------ | ----------- |
| 8         | 5.518 μs     | 0.401 μs    |
| 12        | 148.449 μs   | 0.491 μs    |
| 16        | 2,029.768 μs | 0.570 μs    |

Decrement loop

Right-shift loop

0 μs550 μs1.1K μs1.6K μs2.2K μs8 bits12 bits16 bits

The loops compute different properties, so this is not a claim that one is a semantically equivalent replacement for the other.

### **12.8 Raw numeric-loop measurements**

Times are in nanoseconds.

| Bits | Loop      | Seven samples                                                 |
| ---- | --------- | ------------------------------------------------------------- |
| 8    | Decrement | 5629, 5618, 5508, 5528, 5498, 5518, 5498                      |
| 8    | Shift     | 470, 410, 401, 371, 370, 381, 411                             |
| 12   | Decrement | 164614, 146116, 188308, 148449, 119627, 164964, 119387        |
| 12   | Shift     | 510, 510, 511, 491, 481, 491, 481                             |
| 16   | Decrement | 1994896, 1978943, 2603625, 2230775, 2189123, 2008937, 2029768 |
| 16   | Shift     | 751, 701, 570, 580, 570, 560, 540                             |

For the 8-bit and 16-bit input families, the bit-width growth is only twofold, while the decrement iteration count increases by a factor of 257.

\\[ \frac{65535}{255}=257 \\]

This illustrates why numeric magnitude is not a substitute for encoded input length.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Problem-specification workflow**

A disciplined algorithm-design process begins before implementation.

1

**Identify the required output**

2

**Define the valid input domain**

3

**Specify input encoding and size**

4

**Define constraints and edge cases**

5

**Select a computational model**

6

**Derive a baseline algorithm**

7

**Prove correctness and termination**

8

**Analyze resource requirements**

9

**Evaluate optimization alternatives**

### **13.2 Brute force as a baseline**

Brute force is not necessarily bad algorithm design.

It is often valuable because:

- It is straightforward to specify.
- Its correctness is relatively easy to prove.
- It can provide a reference implementation.
- It works well for sufficiently small search spaces.
- It allows more sophisticated algorithms to be validated.

The engineering problem arises when brute force is used beyond the workload sizes for which it is suitable.

### **13.3 Hash-based complement search**

For any amount \\(a_i\\), the required complement is:

\\[ c=t-a_i \\]

The search can therefore be reframed as:

> Determine whether a distinct occurrence of the complement exists.

A hash table can help answer this question efficiently.

Under ordinary hash distribution assumptions, a carefully designed implementation can process the input in expected linear time with linear additional storage.

However, an implementation that immediately returns the first pair encountered in a left-to-right scan may not preserve the lexicographic witness-selection requirement.

We will study hash-based searching after learning the underlying hash table representation and collision-resolution mechanisms.

### **13.4 Sorted-data search**

If the amounts are already sorted, a two-pointer algorithm may inspect:

- The smallest remaining amount.
- The largest remaining amount.

Depending on the sum:

- Move the left pointer right.
- Move the right pointer left.
- Return a witness when the target is found.

The typical scan cost is:

\\[ O(n) \\]

When original indices and deterministic tie-breaking are required, those requirements must be incorporated explicitly.

### **13.5 Computational model selection matrix**

| Engineering problem        | Suitable model                              |
| -------------------------- | ------------------------------------------- |
| Array traversal            | RAM or word-RAM                             |
| Comparison-based sorting   | Comparison model                            |
| Large integer calculations | Bit or multiword model                      |
| Database index access      | External-memory or I/O model                |
| Parallel reductions        | Work-span model                             |
| Network algorithms         | Graph and communication models              |
| General decidability       | Turing-machine model                        |
| Actual application latency | Empirical runtime and hardware measurements |

A model should simplify the system without abstracting away the resource that matters most to the problem.

## **14 — Guided LeetCode solutions**

No LeetCode problems are assigned.

This lesson uses an original synthetic payment-pair example solely to teach:

- Problem specifications.
- Computational problem classifications.
- Deterministic search.
- Complexity models.
- Input encoding.
- Software correctness.

The fundamentals-only period continues through Lesson 022.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Payment-pair reconciliation**

A fictional banking batch-processing system needs to determine whether two eligible payment records can satisfy a requested settlement amount.

For this laboratory, all supplied records are assumed already eligible. The algorithm operates only on their amounts.

| Record | Amount in cents |
| ------ | --------------- |
| P1     | 40,000          |
| P2     | 70,000          |
| P3     | 20,000          |
| P4     | 90,000          |

Settlement target:

\\[ 110,000\text{ cents} \\]

### **15.1 Business-operation decomposition**

**Payment records and settlement target**

**Domain validation**

Amount range, currency and record eligibility

**Decision problem**

Does a mathematically feasible pair exist?

**Search problem**

Retrieve a valid witness.

**Accounting and business controls**

Independently validate allocation and authorization

**Settlement reporting**

The standalone amount-matching algorithm is implemented and tested. Record eligibility, authorization, allocation and actual settlement processing are proposed architectural components, not implemented production behavior.

### **15.2 Expected laboratory behavior**

```python
amounts = [40000, 70000, 20000, 90000]

print(exists(amounts, 110000))

print(find_pair(amounts, 110000))
```

Expected output:

```plaintext
True
SearchResult(witness=(0, 1), pair_checks=1)
```

Producing a mathematical witness does not automatically authorize a real payment or settlement.

### **Laboratory 2 — Computational budget analysis**

Assume a system can process a hypothetical 10 million candidate checks per second.

The estimated search time is:

\\[ T(n)=\frac{n(n-1)}{2R} \\]

Where \\(R\\) is the candidate-check processing rate.

### **Computational capacity simulator**

Batch records

Assumed pair checks per second

Worst-case candidate count

# **4,999,950,000**

Estimated seconds

# **499.995**

Estimated minutes

# **8.333**

Analytical estimate using a hypothetical constant processing rate. Not a measured production throughput or latency.

This type of calculation is valuable for batch-processing architecture and capacity planning.

### **Laboratory 3 — Timeout versus termination**

Consider an operation that searches a finite but extremely large candidate space.

Its theoretical termination may be guaranteed, yet the execution can exceed a business deadline.

An engineering system may implement:

```plaintext
START operation

WHILE work remains:

    IF deadline exceeded:
        RETURN Timeout

    Process next work item

RETURN Completed
```

There is an important semantic distinction between:

- `NoSolution`: the search space was fully examined and no witness exists.
- `Timeout`: execution stopped before a definitive result was established.

A financial or reporting system must not treat these statuses as equivalent.

The timeout demonstration is conceptual; a cancellable production implementation is outside this lesson.

### **Laboratory 4 — Unary versus binary encoding**

Suppose a payment capacity is:

\\[ W=1,000,000 \\]

In unary encoding, its representation would require one million repeated symbols.

In binary encoding, it requires only 20 significant bits.

A procedure performing \\(W\\) iterations is linear in unary input length but potentially exponential in binary input length.

| Representation | Encoded size      | Iterations |
| -------------- | ----------------- | ---------- |
| Unary          | 1,000,000 symbols | 1,000,000  |
| Binary         | 20 bits           | 1,000,000  |

The algorithm has not changed. Only its input representation has changed.

Nevertheless, the complexity classification can change because complexity is defined relative to the encoded input size.

### **15.3 Applications to other engineering disciplines**

| Domain                   | Relevant Lesson 002 concept                        |
| ------------------------ | -------------------------------------------------- |
| Database query optimizer | Cost model and algorithm selection                 |
| Database storage engine  | External-memory computational model                |
| Financial reconciliation | Search and decision problem specifications         |
| Batch scheduling         | Constraint satisfaction and optimization           |
| Distributed processing   | Communication and parallel computation cost        |
| Static program analysis  | Computability and decidability limits              |
| Application performance  | Unit-cost assumptions versus actual measured costs |
| Numerical computation    | Bit complexity and exact arithmetic                |

## **16 — Technical summary, official references and next lesson**

### **16.1 Fundamental concepts**

| Concept                    | Meaning                                                                    |
| -------------------------- | -------------------------------------------------------------------------- |
| Decision problem           | Determine whether a condition holds                                        |
| Search problem             | Find a witness satisfying a relation                                       |
| Optimization problem       | Find the best feasible solution                                            |
| Function problem           | Compute a specified result                                                 |
| Input encoding             | Concrete representation of the computational input                         |
| RAM model                  | Abstract random-access computing machine                                   |
| Unit-cost model            | Assigns constant cost to supported elementary operations                   |
| Word-RAM                   | Accounts for bounded-width machine words                                   |
| Comparison model           | Counts or restricts ordering comparisons                                   |
| Bit complexity             | Accounts for the size of numeric representations                           |
| Pseudopolynomial algorithm | Polynomial in numeric magnitudes rather than necessarily in encoded length |
| Turing machine             | Foundational model of computation                                          |
| Decidability               | Existence of an always-terminating decision procedure                      |
| Halting problem            | Undecidable general termination question                                   |

### **16.2 Complexity summary**

| Algorithm or operation                  | Time or operation-count complexity                   | Assumption                      |
| --------------------------------------- | ---------------------------------------------------- | ------------------------------- |
| Array indexing                          | \\(O(1)\\)                                           | Suitable RAM representation     |
| Fixed-width integer addition            | \\(O(1)\\)                                           | Word-RAM                        |
| Conventional \\(b\\)-bit addition       | \\(O(b)\\)                                           | Bit-cost model                  |
| Conventional \\(b\\)-bit multiplication | \\(O(b^2)\\)                                         | Schoolbook multiplication       |
| Pair enumeration                        | \\(\Theta(n^2)\\) worst case                         | Constant-time indexed access    |
| Decrement to zero                       | \\(\Theta(x)\\) iterations                           | Numeric magnitude \\(x\\)       |
| Right shift to zero                     | \\(\Theta(\log x)\\) iterations for positive \\(x\\) | Significant bit count           |
| Capacity-based DP                       | \\(O(nW)\\)                                          | Potentially pseudopolynomial    |
| Comparison-based sorting                | \\(\Omega(n\log n)\\) worst-case lower bound         | Distinct keys, comparison model |

### **16.3 Essential engineering principles**

1. A problem is not an algorithm.
2. A problem specification must define both valid inputs and acceptable outputs.
3. Decision, search, counting and optimization problems require different guarantees.
4. Complexity must be measured relative to an explicit computational model.
5. Numeric magnitude and encoded input length are fundamentally different.
6. Arbitrary-precision arithmetic is not necessarily constant-time.
7. Correctness and termination are separate proof obligations.
8. Decidability does not imply practical computational efficiency.
9. Timeouts are not equivalent to no-solution results.
10. Performance claims should distinguish analytical operation counts from measured runtime.

The Python implementations were actually validated against deterministic and randomized fixtures, and their benchmark samples were recorded above. The C# implementation and source-code investigation targets have not been independently compiled or inspected in detail in this environment.

### **16.4 Official and academic references**

| Reference                                                                                                                                                               | Relevant topics                                     |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------- |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                              | Computational models, algorithm design and analysis |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)                | Logic, counting, proofs and mathematical reasoning  |
| [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com)              | Advanced algorithms and computational models        |
| [MIT 6.045J — Automata, Computability and Complexity](https://ocw.mit.edu/courses/6-045j-automata-computability-and-complexity-spring-2011/?utm_source=chatgpt.com)     | Turing machines, decidability and computability     |
| [Python — Built-in Types](https://docs.python.org/3/library/stdtypes.html?utm_source=chatgpt.com)                                                                       | Integer representation and bit-oriented operations  |
| [Microsoft — C# Integral Numeric Types](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/builtin-types/integral-numeric-types?utm_source=chatgpt.com) | Fixed-width numeric types                           |
| [Microsoft — BigInteger](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.biginteger?utm_source=chatgpt.com)                                                | Arbitrary-precision integer arithmetic              |
| [Microsoft — BitOperations](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.bitoperations?utm_source=chatgpt.com)                                          | Standard bit-manipulation operations                |

## **Next lesson prompt**

## **Lesson 003 — Pseudocode, Control Flow & Tracing**

Start Lesson 003 — Pseudocode, Control Flow & Tracing.

Follow our updated DSA Engineering Master Roadmap and established 16-section lesson standard.

Teach me in full technical detail, including pseudocode conventions, variable states, assignment semantics, sequential execution, conditional branching, loops, nested loops, control-flow graphs, execution traces, state-transition systems, loop invariants, loop variants, termination proofs, operation counting, short-circuit evaluation, early termination, algorithm instrumentation, debugging and deterministic trace generation.

Include mathematical derivations, internal diagrams, worked examples, correctness proofs, complexity analysis, standalone C# and Python implementations, performance experiments, enterprise banking scenarios and practical laboratories.

No cumulative projects, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

Start Lesson 003&#x20;
