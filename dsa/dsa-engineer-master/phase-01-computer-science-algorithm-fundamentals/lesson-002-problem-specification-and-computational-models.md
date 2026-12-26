# **DSA Engineering Master Roadmap v1.0**

## **Phase 01 — Computer Science & Algorithm Fundamentals**

# **Lesson 002 — Problem Specification & Computational Models**

Lesson

002 / 150

Difficulty

Foundational → Intermediate

Primary language

C# / .NET

Estimated learning time

5–8 hours

Prerequisite

Lesson 001

MiniDSA extension

Computational instrumentation

Learning standard

16 sections

LeetCode assignments

None

In Lesson 001, we established the relationship between data structures, algorithms, mathematical specifications, correctness, complexity and computer architecture.

In Lesson 002, we investigate the mathematical foundations behind algorithm analysis itself.

When we claim that array indexing takes \\(O(1)\\), binary search takes \\(O(\log n)\\), or sorting takes \\(O(n\log n)\\), we are making statements under specific assumptions about computation.

Those assumptions constitute a **computational model**.

Without understanding the model, complexity analysis becomes memorization rather than engineering.

This lesson will establish why the same algorithm can have different complexity under different computational models, why input size is not always the number of elements, and why an apparently efficient algorithm may become computationally infeasible when applied to large numerical inputs.

# **Section 01 — Learning objectives and prerequisites**

## **1.1 Learning objectives**

| Domain                      | Learning objective                                      |
| --------------------------- | ------------------------------------------------------- |
| Problem specification       | Define computational problems mathematically            |
| Input domains               | Distinguish valid, invalid and feasible inputs          |
| Output contracts            | Specify exact, approximate and multiple valid outputs   |
| Computational models        | Understand the abstraction of a computing machine       |
| RAM model                   | Analyze random-access memory operations                 |
| Word-RAM model              | Understand fixed-width machine-word computation         |
| Unit-cost model             | Identify assumptions behind constant-time operations    |
| Comparison model            | Analyze algorithms restricted to comparisons            |
| Bit complexity              | Calculate costs based on binary representation          |
| Input encoding              | Distinguish numerical magnitude from encoding length    |
| Pseudopolynomial complexity | Understand algorithms polynomial in numeric values      |
| Cost functions              | Derive exact theoretical operation counts               |
| C# engineering              | Build instrumented computational algorithms             |
| Experimentation             | Separate theoretical counts from empirical measurements |
| Enterprise banking          | Model realistic financial computational workloads       |

## **1.2 Prerequisites**

Lesson 001 introduced the required foundations:

- Sets, sequences, functions and predicates.
- Preconditions, postconditions and loop invariants.
- Basic time and space complexity.
- C# arrays, value types and `ReadOnlySpan<T>`.
- MiniDSA transaction aggregation and search.
- CPU execution and memory hierarchy.

We will extend these concepts rather than assume advanced algorithm knowledge.

## **1.3 Position within Phase 01**

Introduction to Data Structures, Algorithms & Computational Thinking

Previous lesson

002

Problem Specification & Computational Models

Current lesson

003

Pseudocode, Control Flow & Tracing

Next lesson

004

Abstract Data Types & Interface Contracts

Upcoming

005

Algorithm Correctness & Invariants

Upcoming

# **Section 02 — Computational problem specification**

## **2.1 What is a computational problem?**

A computational problem describes a relationship between valid inputs and acceptable outputs.

Formally, a computational problem can be represented as:

\\[ P=(I,O,R) \\]

Where:

| Symbol                     | Meaning                                         |
| -------------------------- | ----------------------------------------------- |
| \\(I\\)                    | Set of valid input instances                    |
| \\(O\\)                    | Set of possible outputs                         |
| \\(R\subseteq I\times O\\) | Relation defining acceptable input-output pairs |

For an input \\(x\in I\\), an output \\(y\in O\\) is valid when:

\\[ (x,y)\in R \\]

A problem may permit one valid output or multiple valid outputs.

An algorithm solves the problem if it terminates and produces an acceptable output for every valid input.

The problem specification exists independently of the algorithm used to solve it.

## **2.2 Example — Transaction search**

Suppose we must locate a transaction using its identifier.

Input:

\\[ X=(A,k) \\]

Where \\(A\\) is a finite sequence of transactions and \\(k\\) is the target transaction identifier.

Output:

\\[ r\in\\{-1,0,1,\ldots,n-1\\} \\]

A first-occurrence search contract is:

\\[ r=-1\iff \forall i\in[0,n),\ A_i.id\neq k \\]

Otherwise:

\\[ 0\leq r\<n \\]

\\[ A_r.id=k \\]

\\[ \forall j\<r,\ A_j.id\neq k \\]

The final condition is important. It specifies that the algorithm must return the first matching transaction rather than any matching transaction.

Without that condition, two different implementations could return different indices while both satisfying a weaker specification.

## **2.3 Problem versus instance**

A problem describes an entire class of computational tasks.

An instance is one particular input to that problem.

| Problem                 | Example instance                                              |
| ----------------------- | ------------------------------------------------------------- |
| Sorting                 | `[40, 10, 30, 20]`                                            |
| Searching               | Search for 30 in `[10, 20, 30]`                               |
| Shortest path           | Find a route from vertex A to D                               |
| Maximum value           | Find the maximum of `[5, 8, 2]`                               |
| Transaction aggregation | Sum five transactions                                         |
| Subset sum              | Determine whether `[3, 7, 9]` contains a subset summing to 10 |

Complexity analysis generally studies how the cost of solving instances changes with their size.

## **2.4 Categories of computational problems**

| Category             | Required output                 | Banking example                             |
| -------------------- | ------------------------------- | ------------------------------------------- |
| Decision             | Boolean answer                  | Does a duplicate transaction exist?         |
| Search               | A valid solution or witness     | Find a matching payment                     |
| Optimization         | Best feasible solution          | Minimize settlement costs                   |
| Counting             | Number of valid solutions       | Count qualifying transaction combinations   |
| Enumeration          | All valid solutions             | Generate all permitted settlement schedules |
| Function computation | Computed value                  | Calculate total account exposure            |
| Approximation        | Solution within a defined bound | Approximate portfolio allocation            |
| Online problem       | Decisions as inputs arrive      | Process real-time payment requests          |

These categories can require fundamentally different algorithms.

### **Decision versus search versus optimization**

Consider a set of payment amounts:

\\[ A=[3,5,7,9] \\]

Target:

\\[ B=12 \\]

Decision problem:

\\[ \exists S\subseteq A:\sum\_{x\in S}x=12 \\]

Answer: true.

Search problem: return a valid subset, such as \\([3,9]\\).

Counting problem: return the number of index-distinct subsets summing to 12. Here, the answer is two.

Optimization problem: find the subset with the greatest total not exceeding 12.

These are related problems, but their output contracts differ.

## **2.5 Input constraints**

Input constraints define which instances the algorithm must support.

Consider a transaction aggregation service.

| Constraint          | Example                                       |
| ------------------- | --------------------------------------------- |
| Cardinality         | At most 10 million transactions               |
| Numeric range       | Amounts within signed 64-bit range            |
| Uniqueness          | Transaction IDs must be unique                |
| Ordering            | Transactions may arrive unsorted              |
| Nullability         | Missing identifiers prohibited                |
| Currency            | All amounts use the same currency             |
| Mutability          | Input remains stable during execution         |
| Resource limits     | Maximum working memory of 512 MiB             |
| Latency requirement | Complete within a defined processing deadline |

Not all constraints are of the same kind.

Mathematical constraints define the valid problem domain. Operational constraints define the resources available to an implementation.

A mathematically correct algorithm can still be unsuitable for production because it violates latency or memory requirements.

## **2.6 Specification-driven engineering**

Consider two versions of account lookup.

**Specification A:** Account identifiers are unsorted.

A general comparison-based search may need to examine every element.

**Specification B:** Account identifiers are sorted in ascending order.

Binary search becomes possible.

The underlying business goal is unchanged, but the input guarantee changes the available algorithmic strategies.

This is why algorithm design should begin with the specification rather than with a memorized implementation.

# **Section 03 — Mathematical foundations and input encoding**

The canonical roadmap for Lesson 002 specifically requires the derivation of cost functions \\(C(n)\\), binary bit length, pseudopolynomial complexity, deterministic input generation and operation counters. The following sections implement that scope.&#x20;

dsa-engineering-master-roadmap.md



## **3.1 What is input size?**

One of the most important questions in algorithm analysis is:

**What exactly does&#x20;**\\(n\\)**&#x20;represent?**

Consider the following computational problems.

| Problem                 | Natural size parameters                                 |
| ----------------------- | ------------------------------------------------------- |
| Array traversal         | Number of elements \\(n\\)                              |
| String matching         | Text length \\(n\\), pattern length \\(m\\)             |
| Matrix multiplication   | Matrix dimensions                                       |
| Graph traversal         | Vertices \\(V\\), edges \\(E\\)                         |
| Integer multiplication  | Operand bit lengths                                     |
| Transaction aggregation | Transaction count and amount representation             |
| Subset sum              | Item count \\(n\\), target magnitude \\(B\\)            |
| Database join           | Left relation size \\(n\\), right relation size \\(m\\) |

A single variable is not always sufficient to describe computational cost.

For example, comparing every row of one relation against every row of another relation requires:

\\[ C(n,m)=nm \\]

It would be misleading to write \\(O(n^2)\\) unless we explicitly assume both relations have comparable cardinalities.

## **3.2 Input encoding**

Computers operate on encoded information.

Let an encoding function be:

\\[ E:I\rightarrow\\{0,1\\}^\* \\]

The encoded input length is:

\\[ L(x)=|E(x)| \\]

For a computational problem involving integers, the size of the input is often the number of bits required to represent those integers, not their numerical values.

Consider:

\\[ N=1,000,000 \\]

Its binary representation is:

```plaintext
11110100001001000000
```

It requires only 20 significant bits.

An algorithm that performs one million operations on this input is performing work based on the numerical magnitude, not the encoding length.

## **3.3 Deriving binary bit length**

For any positive integer \\(N\\), let \\(b\\) be the number of significant binary digits.

Then:

\\[ 2^{b-1}\leq N<2^b \\]

Taking logarithms:

\\[ b-1\leq\log_2N\<b \\]

Therefore:

\\[ \boxed{b=\lfloor\log_2N\rfloor+1} \\]

For zero, we conventionally use one digit when discussing its binary representation.

| Decimal value | Binary representation | Significant bits |
| ------------- | --------------------- | ---------------- |
| 0             | 0                     | 1                |
| 1             | 1                     | 1                |
| 2             | 10                    | 2                |
| 3             | 11                    | 2                |
| 4             | 100                   | 3                |
| 7             | 111                   | 3                |
| 8             | 1000                  | 4                |
| 15            | 1111                  | 4                |
| 16            | 10000                 | 5                |
| 255           | 11111111              | 8                |
| 256           | 100000000             | 9                |
| 1,000,000     | 11110100001001000000  | 20               |

## **3.4 Interactive binary encoding explorer**

Nonnegative integer

Numerical magnitude

# **1,000,000**

Significant bit length

# **20 bits**

1

1

1

1

0

1

0

0

0

0

1

0

0

1

0

0

0

0

0

0

Iterations of a magnitude-based loop

1,000,000

Iterations of a bit-shifting loop

20

The magnitude-based loop performs approximately 50,000 times as many iterations.

25565,5351,000,0004,294,967,295

The significant bit length is different from the physical storage width of a fixed-width C# integer.

For example, the value 255 requires eight significant bits but occupies 32 bits of payload when stored in an `int`.

## **3.5 Binary versus unary encoding**

Consider the integer 13.

| Encoding           | Representation     | Length     |
| ------------------ | ------------------ | ---------- |
| Unary              | `1111111111111`    | 13 symbols |
| Binary             | `1101`             | 4 bits     |
| Decimal            | `13`               | 2 digits   |
| Fixed-width UInt64 | 64-bit binary word | 64 bits    |

For unary encoding:

\\[ L\_{\text{unary}}(N)=\Theta(N) \\]

For binary encoding:

\\[ L\_{\text{binary}}(N)=\Theta(\log N) \\]

This difference has major implications for algorithm complexity.

An algorithm that performs \\(N\\) iterations is linear in the unary encoding length but exponential in the binary encoding length.

The representation changes the relationship between computational work and input size.

## **3.6 Encoding an array**

Suppose an array contains \\(n\\) integers, each represented using \\(w\\) bits.

Ignoring headers and encoding metadata:

\\[ L=nw \\]

For one million 64-bit integers:

\\[ L=1,000,000\times64 \\]

\\[ L=64,000,000\text{ bits} \\]

\\[ L=8,000,000\text{ bytes} \\]

Approximately:

\\[ 7.63\text{ MiB} \\]

If the integer width is fixed, \\(w\\) is a constant and:

\\[ L=\Theta(n) \\]

But if integer width grows with the input, \\(w\\) must remain part of the analysis.

## **3.7 Encoding a graph**

A graph with \\(V\\) vertices and \\(E\\) edges can be represented using different encodings.

| Representation   | Approximate structural space                                    |
| ---------------- | --------------------------------------------------------------- |
| Adjacency matrix | \\(\Theta(V^2)\\) entries                                       |
| Adjacency list   | \\(\Theta(V+E)\\) words                                         |
| Edge list        | \\(\Theta(E)\\) edge records, plus vertex information if needed |

A graph algorithm's cost may depend on both its abstract graph size and its physical representation.

For example, enumerating all neighbors of a vertex requires scanning an entire row in an adjacency matrix but only the stored neighbors in an adjacency list.

This is another reason why the computational model and data representation must be specified together.

# **Section 04 — Internal architecture and computational models**

## **4.1 What is a computational model?**

A computational model is a mathematical abstraction defining:

- How information is represented.
- Which operations are permitted.
- How memory can be accessed.
- What constitutes one computational step.
- How computational resources are measured.

Different models deliberately ignore different implementation details.

**Mathematical problem**

Input-output relation and constraints

**Algorithm**

Abstract computational procedure

**Computational model**

Permitted operations and cost assumptions

**Language implementation**

C# types, methods and collections

**Runtime**

.NET JIT, GC and memory management

**Physical machine**

CPU, caches, RAM, storage and network

The computational model is the bridge between an abstract algorithm and a cost analysis.

## **4.2 The Random Access Machine model**

The RAM model is a theoretical machine consisting of a program, registers, memory cells and primitive operations.

Its defining abstraction is that memory cells can be accessed directly using their addresses.

A RAM model may provide operations such as:

```plaintext
LOAD    R1, M[10]
LOAD    R2, M[20]
ADD     R3, R1, R2
STORE   M[30], R3
```

Under a unit-cost convention, each instruction costs one abstract time unit.

The four instructions therefore cost four units.

This is not a statement about actual CPU cycles.

## **4.3 Unit-cost RAM**

In a unit-cost RAM model, every permitted primitive instruction is assigned a constant cost.

A conventional simplified cost table is:

| Operation              | Abstract cost |
| ---------------------- | ------------- |
| Register assignment    | 1             |
| Memory read            | 1             |
| Memory write           | 1             |
| Integer addition       | 1             |
| Integer subtraction    | 1             |
| Comparison             | 1             |
| Conditional branch     | 1             |
| Indirect memory access | 1             |

The exact instruction set depends on the chosen model.

Multiplication, division and other operations may be included as unit-cost primitives in some variants but not others.

### **The unlimited-integer problem**

Suppose a model permits arbitrary-sized integers and treats every multiplication as one operation.

Start with:

\\[ x=2 \\]

Repeatedly square it:

\\[ x\leftarrow x^2 \\]

After \\(k\\) squarings:

\\[ x_k=2^{2^k} \\]

Its binary representation requires:

\\[ b_k=2^k+1 \\]

bits.

| Squarings | Result              | Bit length |
| --------- | ------------------- | ---------- |
| 0         | 2                   | 2          |
| 1         | 4                   | 3          |
| 2         | 16                  | 5          |
| 3         | 256                 | 9          |
| 4         | 65,536              | 17         |
| 5         | 4,294,967,296       | 33         |
| 20        | \\(2^{1,048,576}\\) | 1,048,577  |

The unlimited-integer unit-cost model counts only 20 multiplications in the last case, while explicitly representing the resulting integer requires over one million bits.

This exposes a serious limitation of treating arbitrarily large arithmetic as constant-cost computation.

## **4.4 The word-RAM model**

The word-RAM model addresses this problem by introducing a machine word of \\(w\\) bits.

Each memory cell stores one word.

Common assumptions include:

\\[ w\geq\lceil\log_2 n\rceil \\]

so that a word can address the relevant memory cells.

A frequently used theoretical setting is:

\\[ w=\Theta(\log n) \\]

The model usually treats selected operations on individual words as constant time.

A \\(b\\)-bit integer that exceeds the word width requires multiple words:

\\[ k=\left\lceil\frac{b}{w}\right\rceil \\]

For a 1,024-bit integer and 64-bit words:

\\[ k=\frac{1024}{64}=16 \\]

Operations on the entire integer can no longer automatically be considered single-word operations.

## **4.5 RAM versus word-RAM versus real hardware**

| Property           | Unit-cost RAM                      | Word-RAM                             | Physical computer                           |
| ------------------ | ---------------------------------- | ------------------------------------ | ------------------------------------------- |
| Memory access      | Abstract constant cost             | Abstract constant cost               | Depends on cache and memory                 |
| Integer width      | Model-dependent                    | \\(w\\) bits per word                | Fixed native widths and software extensions |
| Arithmetic         | Permitted operations cost one unit | Word operations cost one unit        | Instruction-dependent latency               |
| Memory capacity    | Mathematical abstraction           | Addressable word space               | Physically limited                          |
| Cache hierarchy    | Ignored                            | Usually ignored                      | Present                                     |
| Garbage collection | Ignored                            | Ignored                              | Runtime-dependent                           |
| Parallel execution | Usually sequential                 | Usually sequential                   | Multiple cores and SIMD                     |
| Purpose            | Algorithm analysis                 | Realistic integer algorithm analysis | Actual program execution                    |

A physical 64-bit processor is not identical to the theoretical word-RAM model.

The theoretical model permits a growing word width when analyzing arbitrarily large input families. A physical processor has finite address space, fixed instruction widths and finite resources.

## **4.6 Other computational models**

| Model                 | Primary resource or abstraction                     |
| --------------------- | --------------------------------------------------- |
| Turing machine        | Tape access and state transitions                   |
| Bit-cost model        | Operations on binary digits                         |
| Comparison model      | Key comparisons                                     |
| External-memory model | Transfers between memory and storage                |
| Cache-oblivious model | Memory transfers without explicit block-size tuning |
| PRAM                  | Parallel processors and shared memory               |
| Streaming model       | Limited memory and passes over input                |
| Distributed model     | Communication, rounds and local computation         |

Different models are useful for different engineering questions.

For example, a database external sort is often better analyzed using block transfers than using only CPU comparisons.

# **Section 05 — Algorithm mechanics and cost functions**

## **5.1 Defining a cost function**

Let \\(A\\) be an algorithm and \\(x\\) a particular input instance.

The execution produces a sequence of primitive operations:

\\[ o_1,o_2,\ldots,o_k \\]

Assign each operation a cost:

\\[ c(o_i) \\]

Then the total modeled cost is:

\\[ C_A(x)=\sum\_{i=1}^{k}c(o_i) \\]

If all operations have unit cost:

\\[ C_A(x)=k \\]

For inputs of size \\(n\\), define the worst-case cost:

\\[ C\_{\max}(n)=\max\_{|x|=n}C_A(x) \\]

Similarly:

\\[ C\_{\min}(n)=\min\_{|x|=n}C_A(x) \\]

Given a probability distribution \\(p(x)\\) over inputs of size \\(n\\):

\\[ C\_{\text{avg}}(n)=\sum\_{|x|=n}p(x)C_A(x) \\]

Average-case analysis requires a defined probability distribution. It is not simply the midpoint between best and worst cases.

## **5.2 Weighted cost model**

Different operations may have different weights.

Suppose an algorithm performs:

- \\(R\\) memory reads.
- \\(W\\) memory writes.
- \\(C\\) comparisons.
- \\(A\\) arithmetic operations.
- \\(B\\) branches.

A weighted model is:

\\[ T=\alpha R+\beta W+\gamma C+\delta A+\epsilon B \\]

Where the coefficients represent chosen abstract costs.

This can be more informative than counting all operations equally.

However, a simple weighted model still does not fully represent real CPU execution because operations may overlap, execute out of order or experience different cache behavior.

## **5.3 Deriving a linear loop cost**

Consider:

```csharp
long total = 0;

for (int i = 0; i < values.Length; i++)
{
    total += values[i];
}
```

Choose the following source-level cost convention.

| Operation               | Frequency |
| ----------------------- | --------- |
| Initialize total        | 1         |
| Initialize index        | 1         |
| Evaluate loop condition | n + 1     |
| Read array element      | n         |
| Add element             | n         |
| Assign accumulator      | n         |
| Increment index         | n         |
| Return result           | 1         |

Therefore:

\\[ C(n)=1+1+(n+1)+n+n+n+n+1 \\]

\\[ \boxed{C(n)=5n+4} \\]

This model treats the loop condition as one event and does not separately count every internal runtime operation.

A different model could count array-length reads, bounds checks or individual branch instructions.

The resulting coefficients might change, but the linear growth classification remains:

\\[ C(n)=\Theta(n) \\]

## **5.4 Execution trace**

### **Instrumented array traversal**

Index 0

## **12**

Index 1

## **7**

Index 2

## **25**

Index 3

## **4**

Elements read

# **0**

Additions

# **0**

Accumulator

# **0**

| Loop condition evaluations                        | 0     |
| ------------------------------------------------- | ----- |
| Accumulator assignments, including initialization | 1     |
| Index increments                                  | 0     |
| Modeled total operations                          | **2** |

ResetPreviousExecute iteration

The final step includes the failed loop condition and return. Final modeled cost: 5 × 4 + 4 = 24.

## **5.5 Nested-loop cost**

Consider:

```csharp
for (int i = 0; i < n; i++)
{
    for (int j = 0; j < m; j++)
    {
        Process(i, j);
    }
}
```

Counting only calls to `Process`:

\\[ C(n,m)=\sum\_{i=0}^{n-1}\sum\_{j=0}^{m-1}1 \\]

\\[ C(n,m)=nm \\]

If \\(m=n\\):

\\[ C(n)=n^2 \\]

If the inner loop depends on the outer loop:

```csharp
for (int i = 0; i < n; i++)
{
    for (int j = 0; j < i; j++)
    {
        Process(i, j);
    }
}
```

Then:

\\[ C(n)=\sum\_{i=0}^{n-1}i \\]

\\[ \boxed{C(n)=\frac{n(n-1)}{2}} \\]

**Independent loops**

n² operations; n = 6 gives 36.

**Dependent loops**

n(n−1)/2 operations; n = 6 gives 15.

The number of syntactically nested loops does not, by itself, establish complexity. The iteration domains determine the cost.

# **Section 06 — Worked examples across computational models**

## **6.1 Example A — Constant-time array access**

```csharp
static long Read(long[] values, int index)
{
    return values[index];
}
```

Under the word-RAM model, assume the index, element and relevant addresses fit into machine words.

The conceptual address calculation is:

\\[ address=base+8\times index \\]

The operation requires a constant number of word operations.

Therefore:

\\[ T(n)=\Theta(1) \\]

On a physical machine, the access may hit L1 cache, another cache level or main memory.

The measured latency is not necessarily constant across all accesses, even though the abstract complexity is constant.

## **6.2 Example B — Integer addition**

Consider:

```csharp
long result = checked(a + b);
```

If both operands are signed 64-bit integers, the arithmetic uses fixed-width values.

Under a conventional word-RAM model:

\\[ T=\Theta(1) \\]

Now consider:

```csharp
BigInteger result = a + b;
```

If each operand contains \\(b\\) significant bits, an arbitrary-precision addition algorithm may need to process all its digits or words.

For a word width \\(w\\):

\\[ T(b,w)=O\left(\left\lceil\frac{b}{w}\right\rceil\right) \\]

The worst-case cost is linear in the number of words.

Under a bit-level model, ordinary binary addition requires:

\\[ T(b)=\Theta(b) \\]

in the worst case.

The C# operator looks identical, but its computational cost is different.

## **6.3 Carry propagation**

Consider:

\\[ 11111111_2+1_2 \\]

The result is:

\\[ 100000000_2 \\]

Hardware adders can use sophisticated parallel carry mechanisms. The diagram illustrates the logical dependency of a simple digit-by-digit addition algorithm, not the exact circuitry of a modern processor.

## **6.4 Example C — Integer multiplication**

For two \\(b\\)-bit integers, classical schoolbook multiplication performs up to \\(b^2\\) elementary bit products.

Therefore:

\\[ T(b)=\Theta(b^2) \\]

for the straightforward schoolbook algorithm.

More advanced algorithms improve this bound.

| Algorithm                 | Representative bit/digit complexity                 |
| ------------------------- | --------------------------------------------------- |
| Schoolbook multiplication | \\(O(b^2)\\)                                        |
| Karatsuba                 | \\(O(b^{\log_2 3})\\)                               |
| Toom-Cook variants        | Subquadratic                                        |
| FFT-based approaches      | Near-linear or quasi-linear, depending on algorithm |

Karatsuba uses the recurrence:

\\[ T(b)=3T(b/2)+O(b) \\]

which gives:

\\[ T(b)=O(b^{1.585}) \\]

We will investigate recurrence relations and divide-and-conquer mathematics in later lessons.

For now, the key point is that multiplication is not universally a constant-time operation.

## **6.5 Example D — Halving a number**

```csharp
static int CountHalvings(ulong value)
{
    int count = 0;

    while (value != 0)
    {
        value >>= 1;
        count++;
    }

    return count;
}
```

For:

\\[ N=13 \\]

The execution is:

| Iteration | Before shift | Binary | After shift |
| --------- | ------------ | ------ | ----------- |
| 1         | 13           | 1101   | 6           |
| 2         | 6            | 110    | 3           |
| 3         | 3            | 11     | 1           |
| 4         | 1            | 1      | 0           |

Exactly four iterations are executed.

For positive \\(N\\):

\\[ C(N)=\lfloor\log_2N\rfloor+1 \\]

If \\(b\\) is the significant bit length:

\\[ C(b)=b \\]

Thus, the same iteration count can be described as logarithmic in numerical magnitude and linear in binary encoding length.

For actual `ulong` values, the loop is bounded by 64 iterations. Unbounded asymptotic statements refer to a generalized input family, not an infinitely large fixed-width C# integer.

# **Section 07 — Correctness reasoning and comparison-model lower bounds**

## **7.1 The comparison model**

In the comparison model, algorithms obtain information about the ordering of keys by comparing them.

A comparison may return:

\\[ a\<b,\quad a=b,\quad a>b \\]

For sorting distinct keys, each comparison has two possible outcomes.

The model is particularly useful for studying:

- Sorting.
- Searching.
- Minimum and maximum selection.
- Ordered data structures.
- Comparison-based priority queues.

It deliberately abstracts away the internal representation of keys.

For example, comparing two 64-bit integers and comparing two long strings may each count as one comparison, even though their actual computational costs differ.

## **7.2 Decision trees**

A deterministic comparison-based sorting algorithm can be represented by a decision tree.

Consider three distinct values \\(a,b,c\\).

There are:

\\[ 3!=6 \\]

possible orderings.

Each root-to-leaf path corresponds to an execution of the sorting algorithm.

The tree height represents its worst-case number of comparisons.

## **7.3 Sorting lower-bound derivation**

For \\(n\\) distinct elements, there are:

\\[ n! \\]

possible permutations.

A binary decision tree of height \\(h\\) can contain at most:

\\[ 2^h \\]

leaves.

To distinguish all permutations:

\\[ 2^h\geq n! \\]

Taking logarithms:

\\[ h\geq\log_2(n!) \\]

Therefore:

\\[ \boxed{h\geq\lceil\log_2(n!)\rceil} \\]

Using Stirling's approximation:

\\[ n!\approx\sqrt{2\pi n}\left(\frac ne\right)^n \\]

Taking logarithms:

\\[ \log_2(n!) = n\log_2n-n\log_2e+O(\log n) \\]

Since:

\\[ \log_2e\approx1.4427 \\]

We obtain:

\\[ \log_2(n!)= n\log_2n-1.4427n+O(\log n) \\]

Consequently, every deterministic comparison-based sorting algorithm has a worst-case comparison lower bound of:

\\[ \boxed{\Omega(n\log n)} \\]

This is a mathematical limitation of the model, not a limitation of C# or any particular processor.

## **7.4 Comparison lower-bound explorer**

Distinct elements

# **10**

Minimum worst-case comparisons

# **22**

Representative n log₂ n

# **33**

Pairwise comparison count

45

The information-theoretic lower bound is not necessarily achievable exactly for every input size.

## **7.5 Can sorting be faster than&#x20;**\\(n\log n\\)**?**

Yes, if the algorithm operates outside the comparison model.

For example, counting sort uses integer keys to address an auxiliary frequency array.

If the key range has size \\(K\\):

\\[ T(n,K)=\Theta(n+K) \\]

When:

\\[ K=O(n) \\]

The resulting time complexity is linear.

This does not contradict the comparison lower bound because counting sort obtains information from key representations and direct indexing, not exclusively from comparisons.

The lesson is that lower bounds are meaningful only relative to their computational assumptions.

## **7.6 Correctness of the halving algorithm**

Consider the halving algorithm from Section 06.

Let \\(N\\) be the original nonnegative input.

At the beginning of iteration \\(k\\), the invariant is:

\\[ value=\left\lfloor\frac{N}{2^k}\right\rfloor \\]

and:

\\[ count=k \\]

### **Initialization**

Initially:

\\[ k=0 \\]

\\[ value=N=\left\lfloor\frac{N}{2^0}\right\rfloor \\]

The invariant holds.

### **Maintenance**

The right shift divides the unsigned integer by two, rounding down:

\\[ value'=\left\lfloor\frac{value}{2}\right\rfloor \\]

Therefore:

\\[ value'=\left\lfloor\frac{N}{2^{k+1}}\right\rfloor \\]

The counter is incremented to \\(k+1\\).

The invariant is preserved.

### **Termination**

For every positive `value`, shifting right produces a strictly smaller nonnegative value.

Eventually:

\\[ value=0 \\]

For positive \\(N\\), the smallest \\(k\\) satisfying this condition is:

\\[ k=\lfloor\log_2N\rfloor+1 \\]

The algorithm is correct and terminates.

For \\(N=0\\), it executes zero iterations.

# **Section 08 — Complexity analysis and pseudopolynomial algorithms**

## **8.1 Polynomial complexity**

An algorithm is polynomial-time in the encoded input length \\(L\\) when its worst-case running time satisfies:

\\[ T(L)=O(L^k) \\]

for some fixed constant \\(k\geq0\\).

Examples include:

\\[ O(L),\quad O(L^2),\quad O(L^3) \\]

By contrast:

\\[ O(2^L) \\]

is exponential.

The distinction is based on the length of the input encoding, not merely the name of a variable appearing in the source code.

## **8.2 Pseudopolynomial complexity**

An algorithm is commonly described as pseudopolynomial when its running time is polynomial in numerical input magnitudes and other size parameters, but not necessarily polynomial in their binary encoding lengths.

Consider:

```csharp
static ulong CountTo(ulong target)
{
    ulong count = 0;

    for (ulong i = 0; i < target; i++)
    {
        count++;
    }

    return count;
}
```

Counting loop-body executions:

\\[ C(N)=N \\]

At first glance:

\\[ T(N)=\Theta(N) \\]

appears linear.

However, if the binary encoding length is \\(b\\):

\\[ 2^{b-1}\leq N<2^b \\]

Consequently:

\\[ T(b)=\Theta(2^b) \\]

under the generalized unit-cost word-operation model.

The algorithm is linear in numerical magnitude but exponential in significant input bit length.

The toy function is intentionally inefficient; returning `target` directly would compute the same result. Its purpose is to isolate the relationship between encoding length and iteration count.

## **8.3 Magnitude versus bit-length growth**

Binary input length

# **20 bits**

Maximum unsigned value with this many bits

# **1,048,575**

Magnitude-based loop

1,048,575

Bit-shifting loop

20

Bars use logarithmic scaling for visibility.Hypothetical time at 100 million iterations per second

## **10.485750 ms**

Illustrative calculation, not a measured runtime.

| Significant bits | Maximum magnitude          | Halving iterations |
| ---------------- | -------------------------- | ------------------ |
| 8                | 255                        | 8                  |
| 16               | 65,535                     | 16                 |
| 24               | 16,777,215                 | 24                 |
| 32               | 4,294,967,295              | 32                 |
| 40               | 1,099,511,627,775          | 40                 |
| 64               | 18,446,744,073,709,551,615 | 64                 |

Increasing the bit length by one approximately doubles the maximum numerical magnitude.

## **8.4 Genuine pseudopolynomial example — Subset sum**

Suppose a bank has a collection of indivisible payment obligations.

\\[ A=[3,5,7,9] \\]

We need to determine whether some subset has a total exactly equal to:

\\[ B=12 \\]

Define a Boolean state:

\\[ DP[i,s] \\]

It is true if a subset of the first \\(i\\) items sums to \\(s\\).

The recurrence is:

\\[ DP[i,s]=DP[i-1,s] \\]

or, when \\(s\geq A\_{i-1}\\):

\\[ DP[i,s]=DP[i-1,s]\lor DP[i-1,s-A\_{i-1}] \\]

The initial state is:

\\[ DP[0,0]=true \\]

All other states in the initial row are false.

### **Reachable payment totals**

Target 12 becomes reachable after processing 7, using 5 + 7. Another valid subset is 3 + 9.

The table contains:

\\[ (n+1)(B+1) \\]

states.

Assuming constant-cost Boolean and word operations:

\\[ T(n,B)=O(nB) \\]

The two-dimensional implementation uses:

\\[ S(n,B)=O(nB) \\]

A one-dimensional implementation can reduce auxiliary space to:

\\[ S(B)=O(B) \\]

However, the target \\(B\\) is encoded using approximately:

\\[ b=\log_2B \\]

bits.

Substituting the relationship \\(B=\Theta(2^b)\\):

\\[ T(n,b)=O(n2^b) \\]

This is pseudopolynomial complexity.

## **8.5 Why this matters in banking**

Suppose a settlement optimizer uses a dynamic programming state for every minor currency unit.

| Settlement target | Minor units at scale 2 | Boolean states in a 1D table |
| ----------------- | ---------------------- | ---------------------------- |
| 100               | 10,000                 | 10,001                       |
| 10,000            | 1,000,000              | 1,000,001                    |
| 1,000,000         | 100,000,000            | 100,000,001                  |
| 1,000,000,000     | 100,000,000,000        | 100,000,000,001              |

For the largest example, a hypothetical byte-per-state representation would require approximately 100 GB before other overhead.

Even a bit-packed representation would require approximately 12.5 GB.

The numerical representation of money therefore has a direct impact on algorithm feasibility.

Using floating-point amounts to reduce the state space is not a generally valid solution: it can introduce rounding errors and change the exact financial problem.

Possible alternatives include exact common-divisor scaling, sparse reachable-state representations, meet-in-the-middle algorithms or specialized optimization solvers. Their suitability depends on the constraints.

## **8.6 Complexity terminology summary**

| Classification               | Example                                   |
| ---------------------------- | ----------------------------------------- |
| Constant                     | Fixed-width integer addition              |
| Logarithmic in magnitude     | Repeated integer halving                  |
| Linear in bit length         | Classical binary addition                 |
| Polynomial in encoded length | Comparison sorting of fixed-width keys    |
| Pseudopolynomial             | Subset sum DP with numeric target \\(B\\) |
| Exponential                  | Enumerating every subset of \\(n\\) items |

The input encoding must be specified before classifying an algorithm as polynomial-time.

# **Section 09 — C# implementation from scratch**

## **9.1 MiniDSA implementation objectives**

In Lesson 001, we introduced the transaction domain model and basic algorithms.

In Lesson 002, we extend MiniDSA with infrastructure for analyzing computational work independently of execution time.

The new components are:

| Component                | Responsibility                             |
| ------------------------ | ------------------------------------------ |
| `OperationCounts`        | Immutable snapshot of computational events |
| `OperationCounter`       | Mutable operation-count instrumentation    |
| `DeterministicRandom`    | Reproducible pseudorandom number generator |
| `InputGenerator`         | Generate controlled input distributions    |
| `InstrumentedAlgorithms` | Execute algorithms and collect counts      |
| `ComplexityExperiments`  | Compare theoretical and observed counts    |
| `ExperimentResult`       | Represent reproducible experiment results  |

## **9.2 Internal architecture**

\#chatgpt-mermaid-\_r_5u2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5u2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5u2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5u2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5u2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5u2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5u2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5u2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5u2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5u2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5u2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5u2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5u2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5u2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5u2\_ p{margin:0;}#chatgpt-mermaid-\_r_5u2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5u2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5u2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5u2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5u2\_ .label text,#chatgpt-mermaid-\_r_5u2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5u2\_ .node rect,#chatgpt-mermaid-\_r_5u2\_ .node circle,#chatgpt-mermaid-\_r_5u2\_ .node ellipse,#chatgpt-mermaid-\_r_5u2\_ .node polygon,#chatgpt-mermaid-\_r_5u2\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5u2\_ .rough-node .label text,#chatgpt-mermaid-\_r_5u2\_ .node .label text,#chatgpt-mermaid-\_r_5u2\_ .image-shape .label,#chatgpt-mermaid-\_r_5u2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5u2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5u2\_ .rough-node .label,#chatgpt-mermaid-\_r_5u2\_ .node .label,#chatgpt-mermaid-\_r_5u2\_ .image-shape .label,#chatgpt-mermaid-\_r_5u2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5u2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5u2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5u2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5u2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5u2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5u2\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5u2\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5u2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5u2\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5u2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5u2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5u2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5u2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5u2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5u2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5u2\_ .icon-shape,#chatgpt-mermaid-\_r_5u2\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5u2\_ .icon-shape p,#chatgpt-mermaid-\_r_5u2\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5u2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5u2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5u2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5u2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5u2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5u2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5u2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5u2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5u2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5u2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5u2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5u2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5u2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5u2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5u2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5u2\_ .node rect,#chatgpt-mermaid-\_r_5u2\_ .node circle,#chatgpt-mermaid-\_r_5u2\_ .node ellipse,#chatgpt-mermaid-\_r_5u2\_ .node polygon,#chatgpt-mermaid-\_r_5u2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5u2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5u2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5u2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5u2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5u2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Experiment configurationDeterministic input generatorInput datasetInstrumented algorithmAlgorithm resultOperation counterImmutable counter snapshotTheoretical cost modelExperiment resultSoftware verificationCSV experiment report

The important architectural decision is to separate the following concerns:

\\[ Algorithm\neq Instrumentation\neq Benchmark \\]

The algorithm computes a result.

Instrumentation counts explicitly defined computational events.

Benchmarking measures empirical resource consumption.

Combining these concerns without clear separation makes it difficult to interpret results correctly.

## **9.3 Extended repository structure**

```plaintext
MiniDSA/
├── src/
│   └── MiniDSA.Core/
│       ├── Domain/
│       │   └── BankTransaction.cs
│       ├── Algorithms/
│       │   ├── TransactionAlgorithms.cs
│       │   ├── BatchSummary.cs
│       │   └── InstrumentedAlgorithms.cs
│       ├── Instrumentation/
│       │   ├── OperationCounts.cs
│       │   ├── OperationCounter.cs
│       │   └── InstrumentedResult.cs
│       └── Generation/
│           ├── DeterministicRandom.cs
│           ├── InputDistribution.cs
│           └── InputGenerator.cs
├── tests/
│   └── MiniDSA.Tests/
│       ├── TransactionAlgorithmsTests.cs
│       ├── InstrumentationTests.cs
│       └── InputGeneratorTests.cs
├── labs/
│   └── MiniDSA.Labs/
│       ├── Program.cs
│       └── ComplexityExperiments.cs
├── results/
│   └── lesson-002-operation-counts.csv
└── docs/
    ├── lesson-001.md
    └── lesson-002.md
```

This is an additive extension to the Lesson 001 design. We are not replacing the previous transaction algorithms.

The formal MiniDSA repository and version milestone will be completed according to the later roadmap lessons.

## **9.4 Implementing the operation-count model**

`Instrumentation/OperationCounts.cs`

```csharp
namespace MiniDSA.Core.Instrumentation;

public readonly record struct OperationCounts(
    long Reads,
    long Writes,
    long Comparisons,
    long Arithmetic,
    long Branches,
    long Bitwise,
    long Iterations
)
{
    public long PrimitiveTotal => checked(
        Reads +
        Writes +
        Comparisons +
        Arithmetic +
        Branches +
        Bitwise
    );
}
```

### **Why exclude iterations from&#x20;**`PrimitiveTotal`**?**

An iteration is a higher-level structural event.

An iteration may already contain reads, comparisons, arithmetic and branches.

Adding iterations to the primitive total would mix abstraction levels and potentially double-count computational work.

Therefore, iterations are recorded separately.

## **9.5 Mutable operation counter**

`Instrumentation/OperationCounter.cs`

```csharp
namespace MiniDSA.Core.Instrumentation;

public sealed class OperationCounter
{
    private long _reads;
    private long _writes;
    private long _comparisons;
    private long _arithmetic;
    private long _branches;
    private long _bitwise;
    private long _iterations;

    public void Read()
        => _reads = checked(_reads + 1);

    public void Write()
        => _writes = checked(_writes + 1);

    public void Compare()
        => _comparisons = checked(_comparisons + 1);

    public void Arithmetic()
        => _arithmetic = checked(_arithmetic + 1);

    public void Branch()
        => _branches = checked(_branches + 1);

    public void Bitwise()
        => _bitwise = checked(_bitwise + 1);

    public void Iteration()
        => _iterations = checked(_iterations + 1);

    public OperationCounts Snapshot()
    {
        return new OperationCounts(
            _reads,
            _writes,
            _comparisons,
            _arithmetic,
            _branches,
            _bitwise,
            _iterations
        );
    }

    public void Reset()
    {
        _reads = 0;
        _writes = 0;
        _comparisons = 0;
        _arithmetic = 0;
        _branches = 0;
        _bitwise = 0;
        _iterations = 0;
    }
}
```

### **Design characteristics**

| Property              | Implementation            |
| --------------------- | ------------------------- |
| Counter type          | Signed 64-bit integer     |
| Overflow handling     | Checked arithmetic        |
| Mutability            | Internal counter state    |
| Result representation | Immutable snapshot        |
| Thread safety         | Not thread-safe           |
| Intended ownership    | One counter per execution |
| Instrumentation space | Θ(1)                      |

The counter is deliberately not thread-safe.

Adding synchronization would introduce additional overhead and complexity unrelated to the current sequential computational model.

Parallel operation accounting will be addressed when we study parallel algorithms.

## **9.6 Instrumented result**

`Instrumentation/InstrumentedResult.cs`

```csharp
namespace MiniDSA.Core.Instrumentation;

public readonly record struct InstrumentedResult<T>(
    T Value,
    OperationCounts Counts
);
```

This separates the algorithm's actual output from its instrumentation metadata.

For example:

```plaintext
InstrumentedResult<long>
    Value = 60000

    Counts
        Reads       = 5
        Writes      = 5
        Comparisons = 6
        Arithmetic  = 10
        Branches    = 6
        Bitwise     = 0
        Iterations  = 5
```

These counts follow the instrumentation convention implemented below, not the earlier \\(5n+4\\) source-level convention.

Different cost conventions can coexist, provided their definitions are explicit.

## **9.7 Deterministic input generation**

Randomized inputs are useful for software testing and complexity experiments.

However, an experiment must be reproducible.

For a deterministic generator:

\\[ X=G(seed,n,distribution) \\]

The same seed, input length, distribution and generator implementation must produce the same sequence.

We will implement a simple Xorshift32 generator.

`Generation/DeterministicRandom.cs`

```csharp
namespace MiniDSA.Core.Generation;

public sealed class DeterministicRandom
{
    private uint _state;

    public DeterministicRandom(uint seed)
    {
        if (seed == 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(seed),
                "Xorshift32 requires a nonzero seed.");
        }

        _state = seed;
    }

    public uint NextUInt32()
    {
        uint x = _state;

        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;

        _state = x;

        return x;
    }

    public int NextInt(int exclusiveUpperBound)
    {
        if (exclusiveUpperBound <= 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(exclusiveUpperBound));
        }

        return (int)(
            NextUInt32() % (uint)exclusiveUpperBound);
    }
}
```

### **Internal state transition**

The generator maintains one 32-bit unsigned state.

Current state x

32-bit unsigned integer

x = x XOR (x << 13)

Left shift and exclusive OR

x = x XOR (x >> 17)

Right shift and exclusive OR

x = x XOR (x << 5)

Left shift and exclusive OR

Store and return x

Next deterministic state

Each state transition uses a fixed number of word-level operations.

Under a 32-bit word-operation model:

\\[ T=\Theta(1) \\]

\\[ S=\Theta(1) \\]

Important limitations:

- Xorshift32 is not cryptographically secure.
- A zero state would remain zero, which is why it is prohibited.
- The modulo-based bounded generator can introduce distribution bias.
- It is suitable for deterministic educational datasets, not security-sensitive banking operations.

Production financial identifiers, authentication tokens and cryptographic keys must use appropriate cryptographically secure generation mechanisms.

## **9.8 Input distributions**

`Generation/InputDistribution.cs`

```csharp
namespace MiniDSA.Core.Generation;

public enum InputDistribution
{
    Ascending,
    Descending,
    Random,
    Constant,
    DuplicateHeavy
}
```

Different input distributions expose different algorithmic behaviors.

**Ascending**

**Descending**

**Random**

**Duplicate-heavy**

For example, insertion sort behaves differently on already sorted and reverse-sorted inputs.

Linear aggregation, by contrast, still processes every element regardless of ordering.

## **9.9 Implementing the input generator**

`Generation/InputGenerator.cs`

```csharp
namespace MiniDSA.Core.Generation;

public static class InputGenerator
{
    public static int[] Create(
        int length,
        InputDistribution distribution,
        uint seed = 42)
    {
        if (length < 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(length));
        }

        if (!Enum.IsDefined(distribution))
        {
            throw new ArgumentOutOfRangeException(
                nameof(distribution));
        }

        var random = new DeterministicRandom(seed);

        var values = new int[length];

        for (int i = 0; i < length; i++)
        {
            values[i] = distribution switch
            {
                InputDistribution.Ascending
                    => i,

                InputDistribution.Descending
                    => length - 1 - i,

                InputDistribution.Random
                    => random.NextInt(1_000_000),

                InputDistribution.Constant
                    => 7,

                InputDistribution.DuplicateHeavy
                    => random.NextInt(8),

                _ => throw new InvalidOperationException()
            };
        }

        return values;
    }
}
```

### **Complexity analysis**

For every distribution, the generator writes exactly \\(n\\) array elements.

Under fixed-width arithmetic:

\\[ T(n)=\Theta(n) \\]

The returned array requires:

\\[ S\_{\text{output}}(n)=\Theta(n) \\]

Auxiliary working memory:

\\[ S\_{\text{aux}}(n)=\Theta(1) \\]

Input generation must occur outside the measured algorithm region unless the experiment explicitly includes generation cost.

## **9.10 Instrumented algorithms**

`Algorithms/InstrumentedAlgorithms.cs`

```csharp
using MiniDSA.Core.Instrumentation;

namespace MiniDSA.Core.Algorithms;

public static class InstrumentedAlgorithms
{
    public static InstrumentedResult<long> Sum(
        ReadOnlySpan<int> values)
    {
        var counter = new OperationCounter();

        long total = 0;
        int i = 0;

        while (true)
        {
            counter.Compare();
            counter.Branch();

            if (i >= values.Length)
                break;

            counter.Iteration();

            counter.Read();
            int value = values[i];

            counter.Arithmetic();
            total = checked(total + value);

            counter.Write();

            counter.Arithmetic();
            i++;
        }

        return new InstrumentedResult<long>(
            total,
            counter.Snapshot());
    }

    public static InstrumentedResult<int> LinearSearch(
        ReadOnlySpan<int> values,
        int target)
    {
        var counter = new OperationCounter();

        int i = 0;

        while (true)
        {
            counter.Compare();
            counter.Branch();

            if (i >= values.Length)
                break;

            counter.Iteration();
            counter.Read();

            int value = values[i];

            counter.Compare();
            counter.Branch();

            if (value == target)
            {
                return new InstrumentedResult<int>(
                    i,
                    counter.Snapshot());
            }

            counter.Arithmetic();
            i++;
        }

        return new InstrumentedResult<int>(
            -1,
            counter.Snapshot());
    }

    public static InstrumentedResult<ulong> MagnitudeLoop(
        ulong target,
        ulong maxIterations = 10_000_000)
    {
        if (target > maxIterations)
        {
            throw new ArgumentOutOfRangeException(
                nameof(target),
                "Experiment exceeds iteration budget.");
        }

        var counter = new OperationCounter();

        ulong value = 0;

        while (true)
        {
            counter.Compare();
            counter.Branch();

            if (value >= target)
                break;

            counter.Iteration();
            counter.Arithmetic();

            value++;
        }

        return new InstrumentedResult<ulong>(
            value,
            counter.Snapshot());
    }

    public static InstrumentedResult<int> BitLengthLoop(
        ulong value)
    {
        var counter = new OperationCounter();

        int count = 0;

        while (true)
        {
            counter.Compare();
            counter.Branch();

            if (value == 0)
                break;

            counter.Iteration();

            counter.Bitwise();
            value >>= 1;

            counter.Arithmetic();
            count++;
        }

        return new InstrumentedResult<int>(
            count,
            counter.Snapshot());
    }
}
```

## **9.11 Instrumentation contract**

We explicitly define what is being counted.

| Counter     | Meaning in this implementation        |
| ----------- | ------------------------------------- |
| Reads       | Explicit input-array element reads    |
| Writes      | Explicit accumulator updates in `Sum` |
| Comparisons | Instrumented loop and key comparisons |
| Arithmetic  | Instrumented additions and increments |
| Branches    | Instrumented conditional decisions    |
| Bitwise     | Explicit shift operations             |
| Iterations  | Completed loop-body entries           |

We do not count every local-variable assignment, method call, allocation, bounds check or instruction executed by the counter itself.

The instrumentation is therefore a selected source-level event model.

It is not a complete RAM interpreter or hardware performance counter.

## **9.12 Exact operation-count derivation**

For `Sum`, with \\(n\\) elements:

\\[ Reads=n \\]

\\[ Writes=n \\]

\\[ Comparisons=n+1 \\]

\\[ Arithmetic=2n \\]

\\[ Branches=n+1 \\]

\\[ Bitwise=0 \\]

Therefore:

\\[ C(n)=n+n+(n+1)+2n+(n+1) \\]

\\[ \boxed{C(n)=6n+2} \\]

For \\(n=5\\):

\\[ C(5)=32 \\]

For `MagnitudeLoop`:

\\[ Comparisons=N+1 \\]

\\[ Branches=N+1 \\]

\\[ Arithmetic=N \\]

Therefore:

\\[ \boxed{C(N)=3N+2} \\]

For `BitLengthLoop`, where \\(b\\) is the number of iterations:

\\[ Comparisons=b+1 \\]

\\[ Branches=b+1 \\]

\\[ Arithmetic=b \\]

\\[ Bitwise=b \\]

Therefore:

\\[ \boxed{C(b)=4b+2} \\]

These exact formulas are derived from the implemented instrumentation contract.

They are not CPU instruction counts.

# **Section 10 — C# implementation alternatives and reference algorithms**

## **10.1 Computing significant bit length**

There are several ways to calculate the significant bit length of an unsigned integer.

### **Version A — Explicit bit shifting**

```csharp
public static int BitLengthByShift(ulong value)
{
    int count = 0;

    while (value != 0)
    {
        value >>= 1;
        count++;
    }

    return count;
}
```

For positive input:

\\[ Iterations=\lfloor\log_2N\rfloor+1 \\]

For zero, this function returns zero, representing the number of significant non-leading-zero bits.

That differs from the one-character textual representation `"0"`.

### **Version B — .NET bit operations**

```csharp
using System.Numerics;

public static int BitLengthIntrinsic(ulong value)
{
    return 64 - BitOperations.LeadingZeroCount(value);
}
```

For:

```plaintext
value = 13
```

The 64-bit representation contains 60 leading zero bits.

Therefore:

\\[ 64-60=4 \\]

This implementation uses the .NET bit-operation API, which may be mapped to specialized hardware instructions or an optimized software fallback.

### **Version C — Arbitrary precision**

```csharp
using System.Numerics;

public static long BigIntegerBitLength(BigInteger value)
{
    if (value.Sign < 0)
    {
        throw new ArgumentOutOfRangeException(
            nameof(value));
    }

    return value.GetBitLength();
}
```

Unlike `ulong`, `BigInteger` supports values larger than 64 bits.

The representation and operation costs must therefore account for operand size.

## **10.2 Comparison of approaches**

| Approach                    | Representation      | Computational consideration                           |
| --------------------------- | ------------------- | ----------------------------------------------------- |
| Explicit shifting           | `ulong`             | At most 64 loop iterations                            |
| Leading-zero count          | `ulong`             | Fixed-width optimized operation                       |
| `BigInteger.GetBitLength()` | Arbitrary precision | Depends on internal representation and implementation |
| Convert to binary string    | Text                | Additional formatting and allocation                  |
| Floating-point logarithm    | Floating point      | Precision risks near powers of two                    |

Avoid using floating-point logarithms as an exact integer bit-length implementation without handling numerical precision carefully.

For example:

```csharp
int bits = (int)Math.Log2(value) + 1;
```

may produce incorrect results for certain large integer values because conversion to floating point can lose precision.

## **10.3 C# numeric representation decision matrix**

| Type         | Payload width | Representation                  | Typical application                       |
| ------------ | ------------- | ------------------------------- | ----------------------------------------- |
| `byte`       | 8 bits        | Unsigned integer                | Binary data                               |
| `int`        | 32 bits       | Signed integer                  | Array indices                             |
| `uint`       | 32 bits       | Unsigned integer                | Bit manipulation                          |
| `long`       | 64 bits       | Signed integer                  | Transaction identifiers and minor units   |
| `ulong`      | 64 bits       | Unsigned integer                | Bit masks and counters                    |
| `Int128`     | 128 bits      | Signed integer                  | Wider fixed-width arithmetic              |
| `decimal`    | 128 bits      | Decimal-oriented representation | Financial decimal calculations            |
| `double`     | 64 bits       | Binary floating point           | Scientific and approximate calculations   |
| `BigInteger` | Variable      | Arbitrary-precision integer     | Unbounded mathematical integer arithmetic |

The payload width is not necessarily the total memory footprint of a boxed value or containing object.

## **10.4 Numeric limits explorer**

intuintlongulongInt128

Payload width

# **64 bits**

Payload size

# **8 bytes**

Minimum value

−9,223,372,036,854,775,808

Maximum value

9,223,372,036,854,775,807

Maximum hexadecimal value

0x7FFFFFFFFFFFFFFF

## **10.5 Checked versus unchecked arithmetic**

Consider:

```csharp
long balance = long.MaxValue;

long next = unchecked(balance + 1);
```

The resulting value wraps around to:

```plaintext
-9223372036854775808
```

With checked arithmetic:

```csharp
long next = checked(balance + 1);
```

the operation throws `OverflowException`.

Mathematical specification:

\\[ r=a+b \\]

Machine specification:

\\[ r=a+b \\]

provided the result is representable; otherwise, report overflow.

The second specification is more accurate for checked fixed-width computation.

In banking systems, silent wraparound can violate fundamental financial invariants.

# **Section 11 — Runtime internals and source-code investigation**

## **11.1 Fixed-width addition**

Consider:

```csharp
public static long Add(long a, long b)
{
    return checked(a + b);
}
```

Representative CIL:

```asm
ldarg.0
ldarg.1
add.ovf
ret
```

| Instruction | Meaning                                |
| ----------- | -------------------------------------- |
| `ldarg.0`   | Load first operand                     |
| `ldarg.1`   | Load second operand                    |
| `add.ovf`   | Signed addition with overflow checking |
| `ret`       | Return the result                      |

On an appropriate x86-64 JIT compilation path, the conceptual machine operations might resemble:

```asm
mov rax, operand_a
add rax, operand_b
jo  overflow_handler
ret
```

On ARM64, a corresponding implementation might use an addition instruction that updates condition flags and a conditional branch.

These are illustrative sequences, not disassembly captured from this lesson's C# code.

## **11.2 BigInteger internal representation**

A large integer can be represented as a sign and a sequence of fixed-width limbs.

For a limb base:

\\[ \beta=2^w \\]

The represented magnitude is:

\\[ N=\sum\_{i=0}^{k-1}a_i\beta^i \\]

Where:

\\[ 0\leq a_i<\beta \\]

Consider a conceptual 128-bit integer stored using four 32-bit limbs.

Actual runtime implementations may optimize small integers, choose different limb representations or use specialized arithmetic paths.

## **11.3 Limb-based addition**

For two nonnegative integers:

\\[ A=\sum\_{i=0}^{k-1}a_i\beta^i \\]

\\[ B=\sum\_{i=0}^{k-1}b_i\beta^i \\]

At limb \\(i\\):

\\[ s_i=a_i+b_i+carry_i \\]

The resulting limb is:

\\[ r_i=s_i\bmod\beta \\]

The outgoing carry is:

\\[ carry\_{i+1}=\left\lfloor\frac{s_i}{\beta}\right\rfloor \\]

Pseudocode:

```plaintext
carry ← 0

FOR i ← 0 TO k - 1
    sum ← A[i] + B[i] + carry

    result[i] ← sum MOD base

    carry ← sum DIV base
END FOR

IF carry ≠ 0
    append carry to result
END IF
```

Under constant-cost limb arithmetic:

\\[ T(k)=\Theta(k) \\]

For \\(b\\)-bit operands and \\(w\\)-bit limbs:

\\[ k=\left\lceil\frac bw\right\rceil \\]

Therefore:

\\[ T(b,w)=\Theta\left(\left\lceil\frac bw\right\rceil\right) \\]

for this straightforward equal-length addition procedure.

## **11.4 Hardware intrinsics**

Modern processors may provide instructions for operations such as:

| Operation            | Representative hardware support              |
| -------------------- | -------------------------------------------- |
| Count leading zeros  | LZCNT, CLZ                                   |
| Count trailing zeros | TZCNT or architecture-specific sequences     |
| Population count     | POPCNT or architecture-specific instructions |
| Vector addition      | SIMD instructions                            |
| Bit shifts           | Native shift instructions                    |

The .NET runtime can use these capabilities when supported.

This illustrates another computational-model distinction.

An algorithm that counts set bits individually may require multiple abstract iterations, while a hardware population-count instruction can perform the operation on one fixed-width word.

For an arbitrary-length bit sequence, however, processing multiple words still incurs a cost dependent on the sequence length.

## **11.5 Source-code investigation references**

| Component                | Official source                                                                                                                                                  |
| ------------------------ | ---------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `BigInteger`             | [BigInteger.cs](https://github.com/dotnet/runtime/blob/main/src/libraries/System.Runtime.Numerics/src/System/Numerics/BigInteger.cs?utm_source=chatgpt.com)      |
| Large-integer arithmetic | [System.Runtime.Numerics source](https://github.com/dotnet/runtime/tree/main/src/libraries/System.Runtime.Numerics/src/System/Numerics?utm_source=chatgpt.com)   |
| Bit operations           | [BitOperations.cs](https://github.com/dotnet/runtime/blob/main/src/libraries/System.Private.CoreLib/src/System/Numerics/BitOperations.cs?utm_source=chatgpt.com) |
| Random generation        | [Random.cs](https://github.com/dotnet/runtime/blob/main/src/libraries/System.Private.CoreLib/src/System/Random.cs?utm_source=chatgpt.com)                        |
| JIT implementation       | [CoreCLR JIT](https://github.com/dotnet/runtime/tree/main/src/coreclr/jit?utm_source=chatgpt.com)                                                                |
| Intermediate language    | [ECMA-335 CLI specification](https://ecma-international.org/publications-and-standards/standards/ecma-335/?utm_source=chatgpt.com)                               |

For reproducible investigation, record your installed .NET version and inspect the matching runtime source tag.

The links above are source entry points; the current runtime source was not independently inspected or pinned during this lesson.

# **Section 12 — Engineering trade-offs and computational-model selection**

## **12.1 Which computational model should we use?**

| Engineering problem                | Recommended analytical model                 |
| ---------------------------------- | -------------------------------------------- |
| Array indexing                     | Word-RAM                                     |
| Fixed-width integer algorithms     | Word-RAM                                     |
| Arbitrary-precision arithmetic     | Bit-cost or limb-operation model             |
| Comparison sorting                 | Comparison model                             |
| String sorting                     | Character/byte comparisons plus memory costs |
| Database external sorting          | External-memory model                        |
| In-memory hash table               | Word-RAM plus expected-cost assumptions      |
| Streaming transaction aggregation  | Streaming model                              |
| Distributed transaction processing | Communication and distributed-system model   |
| Actual C# performance              | Empirical runtime and hardware measurements  |

No single model answers every engineering question.

## **12.2 Comparison count versus actual comparison cost**

Consider sorting account identifiers.

### **Fixed-width integer identifiers**

```csharp
long a = 100001;
long b = 100002;

bool result = a < b;
```

Under the word-RAM model:

\\[ T\_{\text{compare}}=\Theta(1) \\]

### **String identifiers**

```csharp
string a = "CUSTOMER-000000000001";
string b = "CUSTOMER-000000000002";

int result = string.CompareOrdinal(a, b);
```

A lexicographic comparison may need to examine a long common prefix.

If the maximum key length is \\(m\\):

\\[ T\_{\text{compare}}=O(m) \\]

in a character-level model.

A comparison sort performing \\(O(n\log n)\\) comparisons can consequently require:

\\[ O(mn\log n) \\]

character-level work in the worst case.

Both algorithms have the same comparison-count complexity, but not necessarily the same character-processing complexity.

## **12.3 Memory access versus storage access**

Suppose a banking transaction store contains one million records, each occupying 128 bytes.

Total payload:

\\[ 1,000,000\times128=128,000,000\text{ bytes} \\]

Approximately 122.07 MiB.

Assume storage transfers use 4 KiB blocks and records are densely packed.

Records per block:

\\[ B=\frac{4096}{128}=32 \\]

Sequential block transfers:

\\[ \left\lceil\frac{1,000,000}{32}\right\rceil =31,250 \\]

A poorly localized access pattern could require up to one block transfer per record in a simplified model with ineffective caching.

Modeled block transfers

Sequential scan

31,250

Scattered accesses — upper scenario

1,000,000

Potential 32× difference in block-transfer counts under the stated simplified assumptions.

Both algorithms may process \\(n\\) records and therefore have linear CPU-operation complexity.

Their external-memory behavior can differ substantially.

This is directly relevant to SQL Server, PostgreSQL and other database engines, where logical row processing and physical page I/O are different resources.

## **12.4 Multi-resource cost vectors**

Instead of collapsing all resource consumption into a single scalar, we can represent cost as a vector.

\\[ C(A,x)= \begin{bmatrix} CPU\\\ Memory\\\ IO\\\ Network\\\ Allocations \end{bmatrix} \\]

For a distributed banking workload, a more useful performance model might be:

\\[ T\approx T\_{\text{CPU}}+ T\_{\text{IO}}+ T\_{\text{network}}+ T\_{\text{coordination}} \\]

This additive model is only an approximation when operations overlap.

Real systems may pipeline computation, issue concurrent I/O and execute operations in parallel.

## **12.5 Engineering model-selection framework**

\#chatgpt-mermaid-\_r_632\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_632\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_632\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_632\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_632\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_632\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_632\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_632\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_632\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_632\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_632\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_632\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_632\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_632\_ p{margin:0;}#chatgpt-mermaid-\_r_632\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_632\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_632\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_632\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_632\_ .label text,#chatgpt-mermaid-\_r_632\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_632\_ .node rect,#chatgpt-mermaid-\_r_632\_ .node circle,#chatgpt-mermaid-\_r_632\_ .node ellipse,#chatgpt-mermaid-\_r_632\_ .node polygon,#chatgpt-mermaid-\_r_632\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .rough-node .label text,#chatgpt-mermaid-\_r_632\_ .node .label text,#chatgpt-mermaid-\_r_632\_ .image-shape .label,#chatgpt-mermaid-\_r_632\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_632\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .rough-node .label,#chatgpt-mermaid-\_r_632\_ .node .label,#chatgpt-mermaid-\_r_632\_ .image-shape .label,#chatgpt-mermaid-\_r_632\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_632\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_632\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_632\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_632\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_632\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_632\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_632\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_632\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_632\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_632\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_632\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_632\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_632\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_632\_ .icon-shape,#chatgpt-mermaid-\_r_632\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_632\_ .icon-shape p,#chatgpt-mermaid-\_r_632\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_632\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_632\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_632\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_632\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_632\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_632\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_632\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_632\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_632\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_632\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .node rect,#chatgpt-mermaid-\_r_632\_ .node circle,#chatgpt-mermaid-\_r_632\_ .node ellipse,#chatgpt-mermaid-\_r_632\_ .node polygon,#chatgpt-mermaid-\_r_632\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_632\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_632\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_632\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_632\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Define computationalproblemIdentify input representationIdentify dominant resourceDominant resource?Word-RAMComparison modelBit-cost modelExternal-memory modelDistributed modelDerive theoretical boundsImplement and verifyMeasure actual workloadWord operationsKey comparisonsLarge numeric operandsStorage transfersCommunication

Theoretical analysis helps eliminate unsuitable algorithmic approaches before expensive implementation work begins.

Empirical measurement helps distinguish practical implementations within the remaining feasible choices.

# **Section 13 — Enterprise banking scenarios and practical laboratories**

## **13.1 Scenario A — Transaction reconciliation**

Suppose a bank must reconcile two datasets.

| Dataset                  | Records   |
| ------------------------ | --------- |
| Internal ledger          | 5,000,000 |
| External settlement file | 5,000,000 |

The problem specification requires identifying matched transaction IDs, unmatched records and inconsistent amounts.

### **Approach 1 — Nested-loop matching**

For each internal transaction, scan the external dataset.

Worst-case comparison count:

\\[ C(n,m)=nm \\]

\\[ C=5,000,000^2 \\]

\\[ C=25,000,000,000,000 \\]

### **Approach 2 — Sort and merge**

Sort both datasets by transaction identifier, then merge them.

Representative comparison complexity:

\\[ O(n\log n+m\log m+n+m) \\]

For equal input sizes:

\\[ O(n\log n) \\]

### **Approach 3 — Hash-based reconciliation**

Build a hash index over one dataset and probe it using the other.

Under suitable hashing and expected constant-cost lookup assumptions:

\\[ T(n,m)=O(n+m) \\]

Additional memory:

\\[ S(m)=O(m) \\]

| Strategy                  | Time model                 | Additional resources              |
| ------------------------- | -------------------------- | --------------------------------- |
| Nested loops              | Θ(nm) worst case           | Low working memory                |
| Sort and merge            | O(n log n + m log m)       | Sorting resources                 |
| Hash matching             | Expected O(n+m)            | Hash index memory                 |
| External sort and merge   | Block-transfer dependent   | Temporary storage                 |
| Partitioned hash matching | Expected linear local work | Partitioning and storage overhead |

Production reconciliation also requires explicit duplicate-key semantics, currency consistency, status handling and durable audit records.

The computational problem is more than finding equal IDs.

## **13.2 Scenario B — Settlement optimization**

Suppose a bank has 10,000 payment obligations and must select a subset satisfying a liquidity target.

A target of one million currency units represented in cents gives:

\\[ B=100,000,000 \\]

A dense subset-sum dynamic programming algorithm requires on the order of:

\\[ nB=10,000\times100,000,000 \\]

\\[ =10^{12} \\]

state-processing operations.

Even if the input file itself is relatively small, the numerical target creates a massive computational state space.

### **Exact common-divisor scaling**

Suppose every payment amount and the target are divisible by 100.

Then:

\\[ g=100 \\]

Define:

\\[ a_i'=\frac{a_i}{g} \\]

\\[ B'=\frac Bg \\]

The original equality:

\\[ \sum\_{i\in S}a_i=B \\]

is equivalent to:

\\[ \sum\_{i\in S}a_i'=B' \\]

The transformed target is:

\\[ B'=1,000,000 \\]

The representative state-processing count becomes:

\\[ 10,000\times1,000,000=10^{10} \\]

This is a 100-fold reduction in the dense DP state dimension.

The improvement is exact because the scaling preserves the mathematical problem.

Arbitrary rounding would not provide the same guarantee.

## **13.3 Scenario C — Financial aggregation and overflow**

Suppose each transaction amount has an absolute value bounded by:

\\[ M=10^{12} \\]

minor units.

The batch contains:

\\[ n=10^7 \\]

transactions.

A conservative absolute bound on intermediate sums is:

\\[ \left|\sum\_{i=0}^{k-1}a_i\right| \leq kM\leq nM \\]

Therefore:

\\[ nM=10^{19} \\]

But:

\\[ long.MaxValue\approx9.22\times10^{18} \\]

A signed 64-bit accumulator cannot guarantee that every valid batch is representable.

Possible engineering choices include wider fixed-width arithmetic, arbitrary-precision arithmetic, stronger domain constraints or a documented overflow-rejection policy.

### **Interactive accumulator capacity calculator**

Maximum transaction count

10,000,000

Maximum absolute amount

10^12 minor units

Conservative absolute sum bound

# **10,000,000,000,000,000,000**

Signed Int64

Not guaranteed

Signed Int128

Guaranteed by bound

This conservative bound assumes all transaction amounts could have the same sign. It does not predict the actual batch total.

## **13.4 Laboratory A — Compare element count and numeric magnitude**

This is the primary practical laboratory specified by the roadmap.

Compare three algorithms:

```csharp
// Algorithm A: element-count-based traversal
for (int i = 0; i < values.Length; i++)
{
    Process(values[i]);
}
```

```csharp
// Algorithm B: magnitude-based traversal
for (ulong i = 0; i < target; i++)
{
    Process(i);
}
```

```csharp
// Algorithm C: significant-bit traversal
while (target != 0)
{
    target >>= 1;
}
```

Their iteration counts are:

\\[ C_A(n)=n \\]

\\[ C_B(N)=N \\]

\\[ C_C(N)=\lfloor\log_2N\rfloor+1 \\]

For Algorithm A, \\(n\\) is the number of input elements.

For Algorithm B, \\(N\\) is a numeric value encoded in the input.

The first two loops look similar, but their complexity relative to encoded input length differs.

## **13.5 Laboratory B — Implement reproducible experiments**

`ComplexityExperiments.cs`

```csharp
using MiniDSA.Core.Algorithms;
using MiniDSA.Core.Generation;

public static class ComplexityExperiments
{
    public static void RunArrayExperiments()
    {
        int[] sizes =
        [
            10,
            100,
            1_000,
            10_000,
            100_000
        ];

        Console.WriteLine(
            "N,Iterations,PrimitiveTotal,ExpectedTotal");

        foreach (int n in sizes)
        {
            int[] values = InputGenerator.Create(
                n,
                InputDistribution.Random,
                seed: 42);

            var result =
                InstrumentedAlgorithms.Sum(values);

            long expected = checked(6L * n + 2);

            if (result.Counts.PrimitiveTotal != expected)
            {
                throw new InvalidOperationException(
                    "Operation-count model mismatch.");
            }

            Console.WriteLine(
                $"{n}," +
                $"{result.Counts.Iterations}," +
                $"{result.Counts.PrimitiveTotal}," +
                $"{expected}");
        }
    }

    public static void RunMagnitudeExperiments()
    {
        int[] bitLengths =
        [
            4, 8, 12, 16, 20
        ];

        Console.WriteLine(
            "Bits,Magnitude,MagnitudeIterations," +
            "ShiftIterations");

        foreach (int bits in bitLengths)
        {
            ulong target = (1UL << bits) - 1;

            var magnitude =
                InstrumentedAlgorithms.MagnitudeLoop(
                    target);

            var shifting =
                InstrumentedAlgorithms.BitLengthLoop(
                    target);

            Console.WriteLine(
                $"{bits}," +
                $"{target}," +
                $"{magnitude.Counts.Iterations}," +
                $"{shifting.Counts.Iterations}");
        }
    }
}
```

Laboratory entry point:

```csharp
ComplexityExperiments.RunArrayExperiments();

Console.WriteLine();

ComplexityExperiments.RunMagnitudeExperiments();
```

## **13.6 Expected array experiment output**

These values are mathematically derived from the instrumentation contract.

| Array length | Iterations | Primitive total |
| ------------ | ---------- | --------------- |
| 10           | 10         | 62              |
| 100          | 100        | 602             |
| 1,000        | 1,000      | 6,002           |
| 10,000       | 10,000     | 60,002          |
| 100,000      | 100,000    | 600,002         |

0200K400K600K800K1025,01050,01075,010100000

The operation count increases linearly with array length.

## **13.7 Laboratory C — Input-distribution experiments**

Run the summation algorithm over every supported distribution.

```csharp
foreach (InputDistribution distribution
         in Enum.GetValues<InputDistribution>())
{
    int[] values = InputGenerator.Create(
        100_000,
        distribution,
        seed: 42);

    var result =
        InstrumentedAlgorithms.Sum(values);

    Console.WriteLine(
        $"{distribution}: " +
        $"{result.Counts.PrimitiveTotal}");
}
```

Expected modeled count:

| Distribution    | Primitive operations |
| --------------- | -------------------- |
| Ascending       | 600,002              |
| Descending      | 600,002              |
| Random          | 600,002              |
| Constant        | 600,002              |
| Duplicate-heavy | 600,002              |

The input values change, but the control flow of this summation algorithm does not depend on their values.

For search and sorting algorithms, the distribution can influence the number of executed operations.

## **13.8 Laboratory D — Linear search distribution**

For a sequence of \\(n\\) distinct elements, place the target at different positions.

| Target position  | Element comparisons |
| ---------------- | ------------------- |
| First            | 1                   |
| Quarter position | Approximately n/4   |
| Middle           | Approximately n/2   |
| Last             | n                   |
| Absent           | n                   |

Array length

## **1,000**

Target at first position

Target at middle position

Target at last position

Target absent

Element comparisons

# **501**

Result index

# **500**

Full modeled primitive count

3,005

For a successful search requiring \\(k\\) element comparisons, the implemented counter records:

\\[ Reads=k \\]

\\[ Comparisons=2k \\]

\\[ Branches=2k \\]

\\[ Arithmetic=k-1 \\]

Thus:

\\[ \boxed{C\_{\text{success}}(k)=6k-1} \\]

For an unsuccessful search:

\\[ \boxed{C\_{\text{failure}}(n)=6n+2} \\]

The difference arises from the additional failed loop-condition evaluation and the absence of an early return.

# **Section 14 — MiniDSA integration, software verification and benchmarks**

## **14.1 Implementation status**

### **Lesson 002 — Implementation evidence**

C# operation counter

Provided

Deterministic generator

Provided

Instrumented algorithms

Provided

Exact cost derivations

Completed

Independent reference experiment

Executed

C# compilation

Not executed

C# regression tests

Not executed

BenchmarkDotNet timings

Not measured

I checked the available execution environment. The .NET CLI is not available, so I cannot claim that the C# implementation has compiled or passed its unit tests.

I did execute an independent Python reference experiment to verify the magnitude-loop and bit-shifting iteration counts. Python is used here only as a verification mechanism; C# remains the primary implementation language for this lesson.

## **14.2 Actual reference experiment results**

The executed reference experiment was equivalent to:

```python
for bits in (8, 12, 16, 20):
    n = 2**bits - 1

    magnitude_iterations = sum(
        1 for _ in range(n)
    )

    value = n
    shift_iterations = 0

    while value:
        value >>= 1
        shift_iterations += 1

    print(
        bits,
        n,
        magnitude_iterations,
        shift_iterations
    )
```

The actual output was:

| Bits | Numerical magnitude | Executed magnitude iterations | Executed shift iterations |
| ---- | ------------------- | ----------------------------- | ------------------------- |
| 8    | 255                 | 255                           | 8                         |
| 12   | 4,095               | 4,095                         | 12                        |
| 16   | 65,535              | 65,535                        | 16                        |
| 20   | 1,048,575           | 1,048,575                     | 20                        |

### **Executed iteration-count experiment**

**8-bit input**

Magnitude loop

255

Bit-shifting loop

8

**12-bit input**

Magnitude loop

4,095

Bit-shifting loop

12

**16-bit input**

Magnitude loop

65,535

Bit-shifting loop

16

**20-bit input**

Magnitude loop

1,048,575

Bit-shifting loop

20

Actual reference iteration counts. Bar lengths use logarithmic scaling. No wall-clock performance claims are made.

The executed counts agree with the mathematical predictions for all four tested inputs.

This verifies those specific reference experiments, not the entire C# package.

## **14.3 Unit tests — Instrumentation**

`InstrumentationTests.cs`

```csharp
using MiniDSA.Core.Algorithms;
using MiniDSA.Core.Instrumentation;
using Xunit;

namespace MiniDSA.Tests;

public class InstrumentationTests
{
    [Fact]
    public void Counter_TracksPrimitiveEvents()
    {
        var counter = new OperationCounter();

        counter.Read();
        counter.Read();
        counter.Compare();
        counter.Arithmetic();
        counter.Iteration();

        OperationCounts counts = counter.Snapshot();

        Assert.Equal(2L, counts.Reads);
        Assert.Equal(1L, counts.Comparisons);
        Assert.Equal(1L, counts.Arithmetic);
        Assert.Equal(1L, counts.Iterations);

        Assert.Equal(4L, counts.PrimitiveTotal);
    }

    [Fact]
    public void Counter_ResetClearsState()
    {
        var counter = new OperationCounter();

        counter.Read();
        counter.Compare();

        counter.Reset();

        Assert.Equal(
            default(OperationCounts),
            counter.Snapshot());
    }

    [Fact]
    public void Sum_ReturnsCorrectValueAndCounts()
    {
        int[] values = [10, 20, 30, 40];

        var result =
            InstrumentedAlgorithms.Sum(values);

        Assert.Equal(100L, result.Value);
        Assert.Equal(4L, result.Counts.Reads);
        Assert.Equal(4L, result.Counts.Writes);
        Assert.Equal(5L, result.Counts.Comparisons);
        Assert.Equal(8L, result.Counts.Arithmetic);
        Assert.Equal(5L, result.Counts.Branches);
        Assert.Equal(4L, result.Counts.Iterations);

        Assert.Equal(
            26L,
            result.Counts.PrimitiveTotal);
    }

    [Fact]
    public void Sum_EmptyInput()
    {
        var result = InstrumentedAlgorithms.Sum(
            Array.Empty<int>());

        Assert.Equal(0L, result.Value);
        Assert.Equal(0L, result.Counts.Iterations);
        Assert.Equal(2L, result.Counts.PrimitiveTotal);
    }

    [Fact]
    public void LinearSearch_FirstElement()
    {
        int[] values = [10, 20, 30];

        var result =
            InstrumentedAlgorithms.LinearSearch(
                values, 10);

        Assert.Equal(0, result.Value);
        Assert.Equal(1L, result.Counts.Iterations);
        Assert.Equal(5L, result.Counts.PrimitiveTotal);
    }

    [Fact]
    public void LinearSearch_MissingElement()
    {
        int[] values = [10, 20, 30];

        var result =
            InstrumentedAlgorithms.LinearSearch(
                values, 99);

        Assert.Equal(-1, result.Value);
        Assert.Equal(3L, result.Counts.Iterations);
        Assert.Equal(20L, result.Counts.PrimitiveTotal);
    }

    [Theory]
    [InlineData(0, 0)]
    [InlineData(1, 1)]
    [InlineData(2, 2)]
    [InlineData(7, 3)]
    [InlineData(8, 4)]
    [InlineData(255, 8)]
    [InlineData(256, 9)]
    public void BitLengthLoop_ReturnsExpected(
        int value,
        int expected)
    {
        var result =
            InstrumentedAlgorithms.BitLengthLoop(
                (ulong)value);

        Assert.Equal(expected, result.Value);

        Assert.Equal(
            (long)expected,
            result.Counts.Iterations);

        Assert.Equal(
            4L * expected + 2,
            result.Counts.PrimitiveTotal);
    }

    [Fact]
    public void BitLengthLoop_MaximumUInt64()
    {
        var result =
            InstrumentedAlgorithms.BitLengthLoop(
                ulong.MaxValue);

        Assert.Equal(64, result.Value);
        Assert.Equal(64L, result.Counts.Iterations);
    }

    [Fact]
    public void MagnitudeLoop_RespectsBudget()
    {
        Assert.Throws<ArgumentOutOfRangeException>(
            () => InstrumentedAlgorithms.MagnitudeLoop(
                target: 100,
                maxIterations: 10));
    }
}
```

## **14.4 Unit tests — Deterministic input generator**

`InputGeneratorTests.cs`

```csharp
using MiniDSA.Core.Generation;
using Xunit;

namespace MiniDSA.Tests;

public class InputGeneratorTests
{
    [Fact]
    public void SameSeed_ProducesSameSequence()
    {
        int[] first = InputGenerator.Create(
            1_000,
            InputDistribution.Random,
            seed: 42);

        int[] second = InputGenerator.Create(
            1_000,
            InputDistribution.Random,
            seed: 42);

        Assert.Equal(first, second);
    }

    [Fact]
    public void AscendingDistribution_IsCorrect()
    {
        int[] actual = InputGenerator.Create(
            5,
            InputDistribution.Ascending);

        Assert.Equal(
            new[] { 0, 1, 2, 3, 4 },
            actual);
    }

    [Fact]
    public void DescendingDistribution_IsCorrect()
    {
        int[] actual = InputGenerator.Create(
            5,
            InputDistribution.Descending);

        Assert.Equal(
            new[] { 4, 3, 2, 1, 0 },
            actual);
    }

    [Fact]
    public void DuplicateHeavy_RespectsValueRange()
    {
        int[] values = InputGenerator.Create(
            10_000,
            InputDistribution.DuplicateHeavy);

        Assert.All(
            values,
            value => Assert.InRange(value, 0, 7));
    }

    [Fact]
    public void EmptyInput_ReturnsEmptyArray()
    {
        int[] values = InputGenerator.Create(
            0,
            InputDistribution.Random);

        Assert.Empty(values);
    }

    [Fact]
    public void NegativeLength_IsRejected()
    {
        Assert.Throws<ArgumentOutOfRangeException>(
            () => InputGenerator.Create(
                -1,
                InputDistribution.Random));
    }

    [Fact]
    public void ZeroSeed_IsRejected()
    {
        Assert.Throws<ArgumentOutOfRangeException>(
            () => new DeterministicRandom(0));
    }
}
```

## **14.5 Differential testing**

The instrumented summation implementation should return the same result as an independent reference.

```csharp
[Fact]
public void InstrumentedSum_MatchesReference()
{
    for (uint seed = 1; seed <= 100; seed++)
    {
        int[] values = InputGenerator.Create(
            1_000,
            InputDistribution.Random,
            seed);

        long expected = values.Sum(
            value => (long)value);

        var actual =
            InstrumentedAlgorithms.Sum(values);

        Assert.Equal(expected, actual.Value);

        Assert.Equal(
            6L * values.Length + 2,
            actual.Counts.PrimitiveTotal);
    }
}
```

This test verifies two independent properties:

\\[ ActualResult=ReferenceResult \\]

and:

\\[ ActualCount=TheoreticalCount \\]

An algorithm can return the correct result while its instrumentation is incorrect. Conversely, correct operation counts do not prove that the returned result is correct.

Both properties must be tested.

## **14.6 Regression testing**

From the MiniDSA repository root:

```bash
dotnet restore

dotnet build -c Release

dotnet test -c Release
```

The complete regression suite should include the Lesson 001 transaction algorithms as well as the Lesson 002 instrumentation and generator tests.

No existing test should be removed merely because a new computational component has been introduced.

## **14.7 BenchmarkDotNet experiment**

Instrumentation changes program execution.

An instrumented summation loop performs additional counter updates and method calls. Its measured runtime is not the same as that of an uninstrumented summation loop.

We should benchmark them separately.

```csharp
using BenchmarkDotNet.Attributes;
using MiniDSA.Core.Algorithms;
using MiniDSA.Core.Generation;

[MemoryDiagnoser]
public class ComputationalModelBenchmarks
{
    [Params(1_000, 100_000, 1_000_000)]
    public int N { get; set; }

    private int[] _values = null!;

    [GlobalSetup]
    public void Setup()
    {
        _values = InputGenerator.Create(
            N,
            InputDistribution.Random,
            seed: 42);
    }

    [Benchmark(Baseline = true)]
    public long UninstrumentedSum()
    {
        long total = 0;

        for (int i = 0; i < _values.Length; i++)
        {
            total = checked(total + _values[i]);
        }

        return total;
    }

    [Benchmark]
    public long InstrumentedSum()
    {
        return InstrumentedAlgorithms
            .Sum(_values)
            .Value;
    }
}
```

Entry point:

```csharp
using BenchmarkDotNet.Running;

BenchmarkRunner.Run<ComputationalModelBenchmarks>();
```

Run:

```bash
dotnet run \
  --project labs/MiniDSA.Labs \
  -c Release
```

## **14.8 What the benchmark should record**

| Measurement                  | Purpose                      |
| ---------------------------- | ---------------------------- |
| Mean execution time          | Central performance estimate |
| Error and standard deviation | Measurement variability      |
| Allocated bytes              | Managed allocation cost      |
| Garbage collections          | GC behavior                  |
| Input size                   | Scaling parameter            |
| Runtime version              | Reproducibility              |
| CPU architecture             | Hardware context             |
| Build configuration          | Optimization context         |
| Generator seed               | Input reproducibility        |

Do not use the measured runtime of the instrumented algorithm to infer the exact CPU cost of each abstract operation.

## **14.9 Three levels of performance evidence**

**Level 1 — Mathematical derivation**

\\(C(n)=6n+2\\)Proves the count under the defined cost model.

**Level 2 — Executed instrumentation**

Counts selected events during actual program execution.

Verifies whether the implementation agrees with the theoretical model.

**Level 3 — Empirical benchmarking**

Measures elapsed time, allocations and other resources.

Describes performance in a specific runtime and hardware environment.

These three levels complement each other. They are not interchangeable.

# **Section 15 — Guided computational applications**

Lesson 002 remains fundamentals-only, with no LeetCode assignments, consistent with the roadmap's deliberate fundamentals-first curriculum.&#x20;

dsa-engineering-master-roadmap.md



## **15.1 Application A — Comparing linear and logarithmic search**

Suppose a bank maintains a sorted array of account identifiers.

A linear search may examine every element.

A binary search repeatedly eliminates approximately half of the remaining search interval.

For an initial interval of size \\(n\\), after \\(k\\) halving steps:

\\[ Remaining\leq\left\lfloor\frac{n}{2^k}\right\rfloor \\]

To reduce the interval to zero, a sufficient number of steps is:

\\[ k=\lfloor\log_2n\rfloor+1 \\]

For a conventional binary search using one three-way key comparison per iteration, this is the worst-case comparison bound for positive \\(n\\).

### **Binary search — conceptual execution**

Target = 70. Three key comparisons are performed in this particular execution.

| Input size  | Worst-case linear comparisons | Worst-case binary comparisons |
| ----------- | ----------------------------- | ----------------------------- |
| 100         | 100                           | 7                             |
| 1,000       | 1,000                         | 10                            |
| 10,000      | 10,000                        | 14                            |
| 1,000,000   | 1,000,000                     | 20                            |
| 100,000,000 | 100,000,000                   | 27                            |

Binary search is not universally superior.

Its logarithmic guarantee depends on ordered input and efficient access to the middle element.

A linked list does not provide the same constant-time positional access as an array.

We will derive and implement binary search in detail in its dedicated roadmap lessons.

## **15.2 Application B — Information-theoretic searching**

Suppose a search problem has \\(n+1\\) distinguishable possible outcomes, including an absent result.

If an algorithm obtains only one binary answer per decision, its decision tree requires at least:

\\[ n+1 \\]

leaves.

Consequently:

\\[ 2^h\geq n+1 \\]

\\[ h\geq\lceil\log_2(n+1)\rceil \\]

This establishes an information-theoretic lower bound for that binary-decision formulation.

It does not automatically establish the same exact comparison bound for a model allowing three-way comparisons, direct addressing or hashing.

The permitted operation set determines how much information an algorithm can obtain per step.

## **15.3 Application C — Output-size lower bounds**

Consider a banking reporting requirement that generates every unordered pair of suspicious transactions.

For \\(n\\) transactions, the output contains:

\\[ K=\binom n2 \\]

\\[ K=\frac{n(n-1)}2 \\]

If every pair must be explicitly emitted, the algorithm requires at least:

\\[ \Omega(K) \\]

output operations under a constant-size-record output model.

For \\(n=100,000\\):

\\[ K=4,999,950,000 \\]

If each output pair contains two 64-bit identifiers:

\\[ 16K=79,999,200,000\text{ bytes} \\]

Approximately 80 GB of raw output.

No algorithm can explicitly produce all these pairs in sublinear time relative to the output size under this model.

Sometimes the computational bottleneck is the problem specification itself.

Possible alternatives include returning only qualifying pairs, aggregating counts, streaming results or using a compressed representation. Each alternative changes or refines the output contract.

## **15.4 Application D — Why database indexes have different cost models**

Consider:

```sql
SELECT *
FROM Transactions
WHERE TransactionId = @TransactionId;
```

Without a suitable index, a database may scan a large portion of the table.

With a B+ tree index, the engine can navigate through index pages.

Suppose an idealized tree has fanout:

\\[ F=256 \\]

The approximate navigation depth for one billion keys is:

\\[ h\approx\lceil\log\_{256}(10^9)\rceil \\]

\\[ h\approx4 \\]

The actual tree height depends on page occupancy, key widths, leaf capacity and implementation details.

This is why database algorithm analysis often emphasizes page transfers rather than individual integer comparisons.

An index lookup can involve several computational models simultaneously:

\\[ T\_{\text{lookup}}= T\_{\text{page navigation}}+ T\_{\text{in-page search}}+ T\_{\text{row retrieval}} \\]

The in-page search may use comparison-based reasoning. Page navigation may use an external-memory model. Actual latency depends on the buffer pool, cache state, storage and concurrency.

This connects foundational DSA directly to database internals engineering.

# **Section 16 — Engineering summary, references and next steps**

## **16.1 Master concept summary**

| Concept                 | Core understanding                                                  |
| ----------------------- | ------------------------------------------------------------------- |
| Computational problem   | Relation between valid inputs and acceptable outputs                |
| Problem instance        | One concrete input                                                  |
| Input domain            | Set of permitted instances                                          |
| Output contract         | Conditions defining a valid result                                  |
| Encoding                | Representation of input information                                 |
| Input size              | Length or structural size of the chosen representation              |
| Numerical magnitude     | Value represented by the input                                      |
| Bit length              | Number of significant binary digits                                 |
| Computational model     | Abstraction defining permitted operations and costs                 |
| RAM model               | Random-access abstract machine                                      |
| Unit-cost model         | Constant cost for selected primitive operations                     |
| Word-RAM                | Computation using bounded-width machine words                       |
| Comparison model        | Analysis based on key comparisons                                   |
| Bit-cost model          | Analysis accounting for operand bit lengths                         |
| Cost function           | Mathematical accounting of computational work                       |
| Lower bound             | Minimum required resources under a model                            |
| Pseudopolynomial        | Polynomial in numerical magnitudes, not necessarily encoding length |
| Deterministic generator | Reproducible input production                                       |
| Instrumentation         | Counting defined execution events                                   |
| Benchmarking            | Measuring empirical execution costs                                 |

## **16.2 Essential mathematical formulas**

Significant binary bit length, N > 0

\\[ b=\lfloor\log_2N\rfloor+1 \\]

Relationship between magnitude and bit length

\\[ 2^{b-1}\leq N<2^b \\]

Number of words required

\\[ k=\left\lceil\frac bw\right\rceil \\]

General computational cost

\\[ C_A(x)=\sum\_{i=1}^{k}c(o_i) \\]

Unordered pair enumeration

\\[ C(n)=\frac{n(n-1)}2 \\]

Comparison sorting lower bound

\\[ h\geq\lceil\log_2(n!)\rceil \\]

Subset sum pseudopolynomial complexity

\\[ T(n,B)=O(nB) \\]

Lesson 002 instrumented summation cost

\\[ C(n)=6n+2 \\]

## **16.3 Important misconceptions**

| Misconception                                   | Correct understanding                                                |
| ----------------------------------------------- | -------------------------------------------------------------------- |
| Input size always means array length            | Input size depends on the problem and encoding                       |
| A large integer is a large input                | A large magnitude can have a short binary encoding                   |
| Addition always takes O(1)                      | Arbitrary-precision addition depends on operand length               |
| RAM access always takes equal physical time     | Constant-time access is a model assumption                           |
| A linear loop is always polynomial-time         | A magnitude-based loop may be exponential in encoded length          |
| Sorting always requires n log n operations      | The lower bound applies to comparison sorting                        |
| Big O is independent of the computational model | Complexity claims depend on the permitted operations and their costs |
| One comparison always has the same cost         | String and large-integer comparisons can process multiple words      |
| Stopwatch ticks are abstract operations         | They measure elapsed time in a particular environment                |
| Operation counters count CPU instructions       | They count explicitly instrumented events                            |
| A correct algorithm is automatically practical  | Resource constraints can make a correct algorithm infeasible         |
| A random seed guarantees all reproducibility    | The generator implementation and configuration also matter           |

## **16.4 Official and academic references**

### **Computer science and algorithm foundations**

| Reference                                                                                                                                                  | Recommended study                            |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------- |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                 | Computational models, algorithm analysis     |
| [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com) | Lower bounds, dynamic programming            |
| [MIT 6.042J — Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/?utm_source=chatgpt.com)   | Mathematical reasoning, counting, logarithms |
| [Open Data Structures](https://opendatastructures.org/?utm_source=chatgpt.com)                                                                             | Word-RAM assumptions and data structures     |
| [Princeton Algorithms](https://algs4.cs.princeton.edu/?utm_source=chatgpt.com)                                                                             | Algorithm analysis and comparison sorting    |
| [NIST Dictionary of Algorithms and Data Structures](https://xlinux.nist.gov/dads/?utm_source=chatgpt.com)                                                  | Formal algorithm terminology                 |

### **C# and .NET engineering**

| Reference                                                                                                                                                      | Recommended study                  |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------- |
| [C# integral numeric types](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/builtin-types/integral-numeric-types?utm_source=chatgpt.com)    | Fixed-width integer representation |
| [BigInteger documentation](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.biginteger?utm_source=chatgpt.com)                                     | Arbitrary-precision arithmetic     |
| [BitOperations documentation](https://learn.microsoft.com/en-us/dotnet/api/system.numerics.bitoperations?utm_source=chatgpt.com)                               | Bit-level primitives               |
| [Checked and unchecked statements](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/statements/checked-and-unchecked?utm_source=chatgpt.com) | Overflow semantics                 |
| [.NET runtime source](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                                                | Implementation investigation       |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                                                         | Empirical performance measurement  |
| [xUnit.net](https://xunit.net/?utm_source=chatgpt.com)                                                                                                         | Software verification              |

### **Recommended textbooks**

| Textbook                                     | Relevant coverage                                           |
| -------------------------------------------- | ----------------------------------------------------------- |
| Introduction to Algorithms                   | Foundations, sorting lower bounds, computational complexity |
| The Algorithm Design Manual                  | Algorithm modeling and engineering                          |
| Open Data Structures                         | Word-RAM and representation                                 |
| Introduction to the Theory of Computation    | Computational models and complexity theory                  |
| Computer Systems: A Programmer's Perspective | Machine representation and execution                        |

## **16.5 Lesson implementation deliverables**

### **Lesson 002 progress checklist**

0/13

Study formal problem specification

Understand input domains and output contracts

Derive binary bit-length formulas

Understand RAM and word-RAM models

Study comparison-model lower bounds

Understand bit complexity and pseudopolynomial costs

Implement OperationCounts and OperationCounter

Implement deterministic input generation

Implement instrumented algorithms

Run software unit and regression tests

Run magnitude-versus-bit-length experiments

Run BenchmarkDotNet experiments

Record assumptions, results and implementation decisions

Implementation and learning progress tracker only. No knowledge assessment.

## **16.6 Master roadmap progress**

Lessons delivered

# **2 / 150**

Curriculum coverage

# **1.33%**

Phase

# **01 / 20**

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

006

Remaining foundational problem-solving techniques

007

Testing, Debugging & Edge Conditions

008

Fundamentals Project: Algorithm Toolkit

Delivered lessons are not automatically considered mastered or implementation-verified.

## **16.7 Implementation decisions and limitations**

For this lesson, I retained the Lesson 001 architecture and introduced additive C# components rather than declaring a new formal MiniDSA release.

I selected Xorshift32 as a simple reproducible educational generator, defined an explicit source-level instrumentation convention and imposed an iteration budget on magnitude-based experiments to avoid accidentally executing billions of iterations.

The C# code and software tests are provided inline, not as a compiled repository. Actual .NET compilation, regression testing and benchmark measurements remain outstanding because the available environment does not contain the .NET CLI. The independent reference iteration-count experiment was executed successfully.

# **Next lesson — Lesson 003**

## **Pseudocode, Control Flow & Tracing**

The canonical roadmap specifies variables, branching, loops, nested loops, trace tables, state transitions, finite termination, operation counting and instrumented transaction-filter tracing for Lesson 003.&#x20;

dsa-engineering-master-roadmap.md



We will build on the computational models established in this lesson and investigate how an algorithm evolves through individual execution states.

| Topic                    | Planned coverage                                                  |
| ------------------------ | ----------------------------------------------------------------- |
| Pseudocode               | Language-independent algorithm representation                     |
| Variables                | State, assignment and mutation                                    |
| Expressions              | Evaluation order and computational cost                           |
| Branching                | Conditional execution and decision trees                          |
| Iteration                | `for`, `while`, `do-while`                                        |
| Nested loops             | Iteration domains and exact counts                                |
| Control flow             | Control-flow graphs and basic blocks                              |
| State transitions        | Mathematical execution-state modeling                             |
| Trace tables             | Step-by-step execution evidence                                   |
| Loop termination         | Variants and finite termination                                   |
| Short-circuit evaluation | Conditional evaluation semantics                                  |
| MiniDSA                  | Trace events, instrumented traversal and conditional accumulation |
| Banking laboratory       | Transaction filtering and reconciliation traces                   |

## **Reusable Lesson 003 prompt**

Start Lesson 003 — Pseudocode, Control Flow & Tracing.\
\
Follow our DSA Engineering Master Roadmap v1.0 and established 16-section learning standard.\
\
Teach me in full technical detail, including pseudocode conventions, variables, expressions, assignment semantics, branching, sequential execution, loops, nested loops, short-circuit evaluation, control-flow graphs, basic blocks, state transitions, trace tables, loop variants, finite termination, mathematical operation-count derivations, internal architecture, execution diagrams, worked examples, correctness reasoning, complexity analysis, C# implementations, enterprise banking scenarios and practical laboratories.\
\
Extend MiniDSA from Lesson 002 with instrumented traversal, conditional accumulation, immutable execution trace events, deterministic trace generation, software unit tests and reproducible complexity experiments. Reuse the operation counters and deterministic input generators where applicable. Trace the same banking transaction filter manually and programmatically.\
\
Distinguish theoretical derivations, actual executed results and proposed implementation behavior.\
\
Prioritize deep DSA fundamentals before LeetCode problem solving. No knowledge assessment.

&#x20;Copy Lesson 003 prompt

**The central principle of Lesson 002:** An algorithm's complexity is not an intrinsic property of its source code alone. It depends on the computational problem, input representation, permitted operations and resource-cost model.

Before analyzing any algorithm, establish:

\\[ \boxed{ \text{Problem} + \text{Encoding} + \text{Computational Model} + \text{Cost Function} } \\]

Only then can its complexity be interpreted correctly and translated into reliable engineering decisions.
