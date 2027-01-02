# **Lesson 012 — Space Complexity & Resource Accounting**

## **01 — Learning objectives and prerequisites**

In Lesson 011, we studied how algorithm execution time grows as the input size increases. We now investigate the second major computational resource: **memory**.

An algorithm can have excellent time complexity but still be unsuitable for production because of excessive memory consumption, temporary allocations, garbage collection pressure or recursion depth.

Consider three algorithms that process ten million banking transactions:

| Algorithm                       | Time complexity   | Auxiliary space                   |
| ------------------------------- | ----------------- | --------------------------------- |
| Sequential aggregation          | \\(\Theta(n)\\)   | \\(\Theta(1)\\) words             |
| Copy and transform              | \\(\Theta(n)\\)   | \\(\Theta(n)\\)                   |
| Construct all transaction pairs | \\(\Theta(n^2)\\) | \\(\Theta(n^2)\\) if materialized |

The first two algorithms have identical asymptotic time complexity but significantly different memory requirements.

This lesson continues **Phase 02 — Discrete Mathematics & Complexity Analysis**, following our established 16-section learning standard.

### **1.1 Learning objectives**

By the end of this lesson, you should understand the following engineering concepts.

| Area                   | Technical coverage                                                   |
| ---------------------- | -------------------------------------------------------------------- |
| Mathematical analysis  | Total space, auxiliary space, asymptotic space bounds                |
| Resource accounting    | Peak live memory, cumulative allocations, retained memory            |
| Memory architecture    | Stack, heap, virtual memory, physical memory                         |
| Object representation  | Headers, references, alignment, padding, boxing                      |
| Recursion              | Stack frames, recursion depth, stack overflow                        |
| Data representation    | Contiguous arrays, reference-based collections, packed storage       |
| Allocation mechanics   | Temporary objects, copying, resizing, allocation amplification       |
| Runtime memory         | Garbage collection, object lifetime, fragmentation                   |
| Advanced analysis      | Bit complexity, arbitrary-precision integers, output-sensitive space |
| Optimization           | In-place algorithms, streaming, pooling, buffer reuse                |
| C# engineering         | `Span<T>`, `stackalloc`, `ArrayPool<T>`, GC allocation counters      |
| Python engineering     | `sys.getsizeof`, `tracemalloc`, generators, `memoryview`             |
| Enterprise engineering | Banking batch processing, memory budgets and capacity planning       |

### **1.2 Prerequisite knowledge**

This lesson builds upon the preceding topics:

- Abstract data types and interface contracts.
- Algorithm correctness and invariants.
- Testing and edge conditions.
- Discrete mathematics and summations.
- Computational cost models.
- Asymptotic time complexity.

The central mathematical tools are Big-O, Big-Omega, Big-Theta, logarithms, geometric series and summation analysis.

## **02 — Fundamental concepts and terminology**

### **2.1 What is space complexity?**

Space complexity describes how the memory required by an algorithm grows as a function of its input size.

Let:

\\[ n=\text{input size} \\]

and:

\\[ S(n)=\text{memory required by the algorithm} \\]

If:

\\[ S(n)=4n+128 \\]

bytes, then:

\\[ S(n)\in\Theta(n) \\]

If:

\\[ S(n)=128 \\]

bytes independently of \\(n\\), then:

\\[ S(n)\in\Theta(1) \\]

As with time complexity, the asymptotic notation describes growth rather than exact physical resource consumption.

### **2.2 Input space, auxiliary space and output space**

A useful decomposition is:

\\[ S\_{\text{total}} = S\_{\text{input}} + S\_{\text{auxiliary}} + S\_{\text{output}} \\]

This simplified equation assumes the three categories refer to disjoint storage regions that are simultaneously live. Shared storage and different object lifetimes require more careful accounting.

| Category        | Definition                                   | Example                         |
| --------------- | -------------------------------------------- | ------------------------------- |
| Input space     | Storage occupied by the supplied input       | Transaction array               |
| Auxiliary space | Additional working storage                   | Temporary sorting buffer        |
| Output space    | Storage required by the returned result      | Filtered transaction array      |
| Total space     | All relevant simultaneously occupied storage | Input, working state and output |

Different textbooks use slightly different conventions. Throughout this lesson, auxiliary space excludes the supplied input and required output unless explicitly stated otherwise.

### **2.3 Example: sequential aggregation**

```python
def total_amount(amounts):
    total = 0

    for amount in amounts:
        total += amount

    return total
```

Under a fixed-width arithmetic model:

- Input space: \\(\Theta(n)\\).
- Auxiliary space: \\(\Theta(1)\\).
- Output space: \\(\Theta(1)\\).
- Total space: \\(\Theta(n)\\).

The algorithm does not allocate another collection proportional to the input size.

However, Python integers can grow beyond fixed-width representations. We will account for this distinction later.

### **2.4 Example: copy and transform**

```python
def double_amounts(amounts):
    result = []

    for amount in amounts:
        result.append(amount * 2)

    return result
```

The algorithm constructs an output containing \\(n\\) elements.

Therefore:

\\[ S\_{\text{output}}(n)\in\Theta(n) \\]

The output-excluding auxiliary space can remain constant in an abstract model that ignores resizing transients.

If the dynamically growing output array must temporarily coexist with its previous backing storage during resizing, the actual peak additional memory may also grow linearly.

### **2.5 Example: in-place transformation**

```python
def double_in_place(amounts):
    for i in range(len(amounts)):
        amounts[i] *= 2
```

No second result collection is created.

Under a bounded-width element model:

\\[ S\_{\text{auxiliary}}(n)\in\Theta(1) \\]

But the original input is modified.

This changes the interface contract.

| Property                      | Copy transformation | In-place transformation |
| ----------------------------- | ------------------- | ----------------------- |
| Original input preserved      | Yes                 | No                      |
| New output collection         | Yes                 | No                      |
| Additional collection storage | \\(\Theta(n)\\)     | \\(\Theta(1)\\)         |
| Aliasing risk                 | Lower               | Higher                  |
| Rollback after failure        | Easier              | Potentially difficult   |

In-place does not necessarily mean allocation-free.

For example, Python integers are immutable, so replacing a list element with a new integer may allocate a new integer object.

### **2.6 Common space complexity classes**

| Complexity            | Description                    | Example                                             |
| --------------------- | ------------------------------ | --------------------------------------------------- |
| \\(\Theta(1)\\)       | Constant working space         | Iterative fixed-width aggregation                   |
| \\(\Theta(\log n)\\)  | Logarithmic space              | Balanced recursive traversal                        |
| \\(\Theta(n)\\)       | Linear space                   | Auxiliary array                                     |
| \\(\Theta(n\log n)\\) | Linearithmic space             | Retaining copies across all merge-sort levels       |
| \\(\Theta(n^2)\\)     | Quadratic space                | Dense adjacency matrix                              |
| \\(\Theta(2^n)\\)     | Exponential space              | One state slot per subset                           |
| \\(\Theta(n2^n)\\)    | Exponential with linear factor | Materializing all subsets as full selection vectors |

### **Interactive space complexity explorer**

Input size n = 10

Constant

**1**

Logarithmic

**4**

Linear

**10**

Linearithmic

**34**

Quadratic

**100**

Exponential

**1,024**

Abstract storage units on a logarithmic visual scale. These are mathematical growth functions, not measured bytes.

### **2.7 Peak live memory**

Peak live memory is the maximum amount of simultaneously live memory during an execution.

Suppose an algorithm allocates three buffers sequentially.

Each buffer occupies 100 MiB and is released before the next is allocated.

Peak live buffer memory:

\\[ 100\text{ MiB} \\]

Cumulative allocated buffer memory:

\\[ 300\text{ MiB} \\]

These are different metrics.

### **2.8 Cumulative allocation**

Cumulative allocation measures the sum of allocation sizes over the execution interval.

\\[ A\_{\text{cumulative}} = \sum\_{i=1}^{k}a_i \\]

where \\(a_i\\) is the size of allocation event \\(i\\).

An algorithm can allocate and release a small temporary object millions of times.

It may have:

\\[ S\_{\text{peak}}\in\Theta(1) \\]

but:

\\[ A\_{\text{cumulative}}\in\Theta(n) \\]

This can cause substantial garbage collection or allocator overhead despite constant peak working space.

### **2.9 Memory metric distinctions**

| Metric                     | What it measures                                    |
| -------------------------- | --------------------------------------------------- |
| Logical space complexity   | Growth of algorithmic storage requirements          |
| Peak live memory           | Maximum simultaneously live storage                 |
| Cumulative allocated bytes | Total allocation traffic over an interval           |
| Retained memory            | Memory kept reachable by objects or roots           |
| Shallow object size        | Object's own representation                         |
| Deep object size           | Object graph storage, accounting for sharing        |
| Managed heap usage         | Runtime-managed heap memory under a defined metric  |
| Committed memory           | Memory committed by the runtime or OS               |
| RSS                        | Process pages currently resident in physical memory |
| Virtual address space      | Address ranges reserved or mapped by the process    |
| Allocation rate            | Allocated bytes per unit of time                    |

These metrics must never be treated as interchangeable.

## **03 — Mathematical foundations**

### **3.1 Formal asymptotic space bounds**

For nonnegative space functions \\(S(n)\\) and \\(g(n)\\):

\\[ S(n)\in O(g(n)) \\]

if:

\\[ \exists c>0,\exists n_0: \forall n\ge n_0,\quad S(n)\le cg(n) \\]

Similarly:

\\[ S(n)\in\Omega(g(n)) \\]

if:

\\[ \exists c>0,\exists n_0: \forall n\ge n_0,\quad S(n)\ge cg(n) \\]

A tight bound is:

\\[ S(n)\in\Theta(g(n)) \\]

when both conditions hold.

### **3.2 Formal proof of linear space**

Suppose:

\\[ S(n)=8n+64 \\]

For \\(n\ge1\\):

\\[ 8n\le8n+64\le72n \\]

Choose:

\\[ c_1=8,\qquad c_2=72,\qquad n_0=1 \\]

Therefore:

\\[ \boxed{S(n)\in\Theta(n)} \\]

### **3.3 Formal proof of quadratic space**

A dense matrix contains \\(n^2\\) elements, each occupying \\(b\\) bytes.

Assume a fixed metadata overhead \\(h\\).

\\[ S(n)=bn^2+h \\]

For \\(n\ge1\\):

\\[ bn^2\le S(n)\le(b+h)n^2 \\]

Therefore:

\\[ \boxed{S(n)\in\Theta(n^2)} \\]

For a matrix of signed 64-bit integers:

\\[ b=8 \\]

At \\(n=10,000\\):

\\[ S\_{\text{payload}}=8(10,000)^2 \\]

\\[ =800,000,000\text{ bytes} \\]

Approximately 762.94 MiB, excluding metadata.

### **3.4 Sequential versus overlapping allocations**

Suppose algorithm A uses:

\\[ S_A(n)=3n \\]

storage units, and algorithm B uses:

\\[ S_B(n)=5n \\]

If their working memory does not overlap:

\\[ S\_{\text{peak}}(n)=\max(3n,5n)=5n \\]

If both buffers remain live simultaneously:

\\[ S\_{\text{peak}}(n)=3n+5n=8n \\]

Both are:

\\[ \Theta(n) \\]

But the second requires 60% more peak working storage.

This difference can determine whether a production workload fits within a memory limit.

### **3.5 General allocation-lifetime model**

Let allocation \\(i\\) have:

- Size \\(a_i\\).
- Birth time \\(b_i\\).
- End-of-liveness time \\(d_i\\).

Define the live-memory function:

\\[ L(t)= \sum\_{i=1}^{k} a_i\mathbf{1}\_{[b_i,d_i)}(t) \\]

where the indicator equals one when allocation \\(i\\) is live at time \\(t\\).

Then:

\\[ \boxed{S\_{\text{peak}}=\max_tL(t)} \\]

and:

\\[ \boxed{A\_{\text{cumulative}}=\sum\_{i=1}^{k}a_i} \\]

The end of logical liveness does not necessarily mean that a garbage collector has reclaimed the allocation or returned its pages to the operating system.

### **3.6 Worked allocation-lifetime calculation**

| Buffer | Size   | Birth | End |
| ------ | ------ | ----- | --- |
| A      | 64 MiB | 0     | 4   |
| B      | 96 MiB | 2     | 6   |
| C      | 48 MiB | 5     | 8   |

Cumulative allocation:

\\[ 64+96+48=208\text{ MiB} \\]

Peak live memory:

\\[ \max(64,160,96,144,48)=160\text{ MiB} \\]

### **3.7 Word complexity versus bit complexity**

The ordinary word-RAM model treats a machine word as one storage unit.

A counter ranging from zero to \\(n\\) requires:

\\[ \lfloor\log_2 n\rfloor+1 \\]

bits for positive \\(n\\).

Consequently:

\\[ \Theta(1)\text{ words} \\]

can correspond to:

\\[ \Theta(\log n)\text{ bits} \\]

when the theoretical word size grows with the input domain.

Consider:

```python
value = 1 << n
```

The variable count is one.

However:

\\[ value=2^n \\]

Its binary representation requires:

\\[ n+1 \\]

bits.

Therefore:

\\[ S\_{\text{bits}}(n)\in\Theta(n) \\]

Counting variables is not a valid substitute for memory analysis.

### **3.8 Exact integer aggregation space**

Suppose each input amount has at most \\(B\\) magnitude bits.

The absolute value of the sum of \\(n\\) amounts is bounded by:

\\[ n(2^B-1) \\]

The accumulator requires at most approximately:

\\[ B+\lceil\log_2n\rceil \\]

magnitude bits.

Therefore, the accumulator's worst-case bit-space complexity is:

\\[ O(B+\log n) \\]

For fixed-width financial input values, \\(B\\) is constant, but the exact accumulator may still grow logarithmically with \\(n\\).

This is why an exact Python `int` or C# `BigInteger` aggregation is not strictly constant in bit-space.

### **3.9 Dynamic-array capacity growth**

Suppose a dynamic array doubles its capacity whenever full.

The capacities are:

\\[ 1,2,4,8,\ldots,2^k \\]

Cumulative backing-array capacity allocated:

\\[ A(k)=\sum\_{i=0}^{k}2^i \\]

Using the geometric-series formula:

\\[ A(k)=2^{k+1}-1 \\]

Let the final capacity be:

\\[ C=2^k \\]

Then:

\\[ A(k)=2C-1 \\]

During the last allocate-and-copy resize, the old and new buffers may coexist:

\\[ S\_{\text{resize}}=\frac C2+C \\]

\\[ =\frac{3C}{2} \\]

The asymptotic space complexity remains linear, but resizing introduces spare capacity, temporary overlap and allocation traffic.

Actual .NET and Python collection growth policies are implementation-specific; doubling is the mathematical model used here.

### **3.10 Allocation amplification**

Define:

\\[ R\_{\text{allocation}} = \frac{\text{cumulative allocated bytes}} {\text{logical useful payload bytes}} \\]

Suppose a processing pipeline handles 100 MiB of logical data but allocates 800 MiB over its execution.

\\[ R\_{\text{allocation}}=\frac{800}{100}=8 \\]

The pipeline has eightfold allocation amplification.

This does not necessarily imply that it ever holds 800 MiB simultaneously.

### **3.11 Memory units**

| Unit | Bytes         |
| ---- | ------------- |
| KB   | 1,000         |
| MB   | 1,000,000     |
| GB   | 1,000,000,000 |
| KiB  | 1,024         |
| MiB  | 1,048,576     |
| GiB  | 1,073,741,824 |

Throughout the physical memory calculations in this lesson, we use binary units such as MiB and GiB.

### **3.12 Space complexity of recursive algorithms**

For a recursive algorithm, memory consumption depends on the maximum number of simultaneously active calls, not necessarily the total number of calls.

Let:

\\[ d(n)=\text{maximum recursion depth} \\]

and:

\\[ f(n)=\text{storage per active frame} \\]

If every frame has bounded size:

\\[ S\_{\text{stack}}(n)\in\Theta(d(n)) \\]

More generally:

\\[ S\_{\text{stack}}(n) = \max\_{\text{active call path}} \sum\_{i=1}^{d(n)}f_i \\]

Consider three recursive algorithms.

| Algorithm                  | Total calls          | Maximum depth        | Stack space          |
| -------------------------- | -------------------- | -------------------- | -------------------- |
| Recursive linear traversal | \\(\Theta(n)\\)      | \\(\Theta(n)\\)      | \\(\Theta(n)\\)      |
| Recursive binary search    | \\(\Theta(\log n)\\) | \\(\Theta(\log n)\\) | \\(\Theta(\log n)\\) |
| Naive recursive Fibonacci  | Exponential          | \\(\Theta(n)\\)      | \\(\Theta(n)\\)      |

The Fibonacci example is particularly important.

An algorithm can have exponential time complexity while using only linear auxiliary space.

### **3.13 Recursion space recurrence**

Consider:

```python
def process(n):
    if n <= 1:
        return

    process(n // 2)
    process(n // 2)
```

Time recurrence:

\\[ T(n)=2T(n/2)+\Theta(1) \\]

Therefore:

\\[ T(n)\in\Theta(n) \\]

Space recurrence:

\\[ S(n)=S(n/2)+\Theta(1) \\]

Therefore:

\\[ S(n)\in\Theta(\log n) \\]

Why does the space recurrence not contain two recursive terms?

Because the first recursive call completes before the second begins. Their complete call stacks do not coexist.

If the two recursive calls execute concurrently, their memory lifetimes can overlap, and the analysis must change.

## **04 — Internal architecture and memory layout**

### **4.1 Process virtual memory architecture**

A running application operates within a virtual address space managed by the operating system.

Conceptual process memory regions. Actual placement, ordering and mapping depend on the operating system, runtime and address-space randomization.

The operating system maps virtual pages to physical memory when required.

An application's virtual address space can be much larger than its resident physical memory.

### **4.2 Stack memory**

The execution stack supports function calls and returns.

A native stack frame may contain:

- Return information.
- Saved registers.
- Local variables and spilled values.
- Function arguments that are not passed in registers.
- Runtime bookkeeping.
- Alignment padding.

Consider:

```csharp
static int Square(int x)
{
    int result = x * x;
    return result;
}

static int Calculate(int x)
{
    return Square(x) + 1;
}
```

A conceptual execution stack is:

A real optimizing compiler may inline `Square`, eliminate variables or keep values entirely in registers.

The source-code function structure does not guarantee a corresponding physical native stack layout.

### **4.3 Heap memory**

Heap storage supports dynamically allocated objects whose lifetimes need not follow function-call order.

```csharp
long[] amounts = new long[1000];
```

Conceptually:

The array reference may reside in a register, stack location or another object.

The array object itself is ordinarily allocated on the managed heap.

### **4.4 Value types versus reference types in C#**

Consider:

```csharp
public readonly record struct TransactionValue(
    long Id,
    long Amount
);

public sealed record TransactionObject(
    long Id,
    long Amount
);
```

Now allocate:

```csharp
var values = new TransactionValue[1000];

var objects = new TransactionObject[1000];
```

These arrays have different physical representations.

**Array of value types**

**Array of reference types**

Value-type elements are stored inline in the array payload.

Reference-type elements occupy reference slots. Each instantiated transaction object has separate object storage.

The reference array initially contains null references; allocating it does not automatically instantiate one thousand transaction objects.

### **4.5 Worked .NET object representation estimate**

Assume an illustrative 64-bit runtime layout:

- Reference: 8 bytes.
- Object header: 16 bytes.
- Array overhead: 24 bytes.
- Two `long` fields: 16 bytes.
- Object alignment: 8 bytes.

For one million inline transaction structs:

\\[ S\_{\text{struct}} \approx24+16n \\]

\\[ \approx16,000,024\text{ bytes} \\]

For one million separately instantiated transaction objects:

\\[ S\_{\text{objects}} \approx24+8n+32n \\]

\\[ \approx40,000,024\text{ bytes} \\]

| Representation                         | Estimated memory |
| -------------------------------------- | ---------------- |
| Struct array                           | 15.26 MiB        |
| Object array with instantiated objects | 38.15 MiB        |
| Difference                             | 22.89 MiB        |

Both representations have:

\\[ \Theta(n) \\]

space complexity.

But their estimated physical storage differs by approximately 2.5 times.

These are illustrative layout assumptions, not measurements of the available .NET runtime.

### **4.6 Alignment and padding**

Processors and runtimes commonly impose alignment requirements.

Define an alignment function:

\\[ \operatorname{align}(x,a) = a\left\lceil\frac xa\right\rceil \\]

where \\(a\\) is the alignment boundary.

Consider:

```csharp
using System.Runtime.InteropServices;

[StructLayout(LayoutKind.Sequential)]
public struct LayoutA
{
    public byte Status;
    public long Amount;
    public byte Currency;
}
```

Under an illustrative eight-byte alignment model:

The logical field payload is:

\\[ 1+8+1=10\text{ bytes} \\]

The illustrative aligned struct size is 24 bytes.

Reordering the fields:

```csharp
[StructLayout(LayoutKind.Sequential)]
public struct LayoutB
{
    public long Amount;
    public byte Status;
    public byte Currency;
}
```

may reduce the size to 16 bytes under the same assumptions.

For ten million records, saving eight bytes per record saves:

\\[ 8\times10^7=80,000,000\text{ bytes} \\]

Approximately 76.29 MiB.

Actual layouts must be verified with runtime tools such as `Unsafe.SizeOf<T>()` and, where appropriate, `Marshal.OffsetOf<T>()`.

### **4.7 Boxing**

Boxing converts a value type into an object representation.

```csharp
int value = 42;

object boxed = value;
```

Conceptually, the integer is copied into a boxed object.

Consider:

```csharp
var values = new List<int>();
```

versus:

```csharp
var values = new List<object>();
```

Adding integers to `List<object>` ordinarily requires boxing.

| Property                 | `List<int>`                     | `List<object>` containing boxed integers |
| ------------------------ | ------------------------------- | ---------------------------------------- |
| Element representation   | Inline integer                  | Object reference                         |
| Separate integer objects | Not required                    | Generally required                       |
| Reference indirection    | No per-element object reference | Yes                                      |
| Allocation traffic       | Lower                           | Potentially much higher                  |
| Asymptotic storage       | \\(\Theta(n)\\)                 | \\(\Theta(n)\\)                          |

Generics help avoid unnecessary boxing in strongly typed collections.

### **4.8 Python object representation**

CPython lists generally store references to Python objects.

```python
amounts = [1000, 2000, 3000]
```

Unlike C# `long[]`, a Python list of integers does not ordinarily store a contiguous sequence of unboxed signed 64-bit values.

A packed alternative is:

```python
from array import array

amounts = array("q", [1000, 2000, 3000])
```

The `array` module stores fixed-format numeric values in a contiguous buffer.

Its exact element width should be checked through:

```python
print(amounts.itemsize)
```

### **4.9 Array of structures versus structure of arrays**

Suppose every banking transaction contains:

- Transaction ID.
- Account ID.
- Amount.
- Timestamp.

Two common layouts are:

**Array of structures — AoS**

**Structure of arrays — SoA**

If an algorithm only aggregates transaction amounts, SoA permits scanning a contiguous amount column without loading unrelated fields.

Both layouts require linear storage, but SoA can reduce memory bandwidth consumption for analytical operations.

This is also one reason columnar representations are useful in database and data engineering systems.

## **05 — Algorithm mechanics and execution diagrams**

We will implement and analyze four standalone processing strategies:

| Strategy                   | Purpose                                                 |
| -------------------------- | ------------------------------------------------------- |
| Streaming aggregation      | Aggregate without materializing intermediate records    |
| Copy filtering             | Preserve the original input and return selected records |
| In-place compaction        | Reuse existing input storage                            |
| Reusable-buffer processing | Bound temporary memory by a configurable batch size     |

### **5.1 Streaming aggregation**

Business requirement:

> Calculate the total amount of all positive transactions.

Pseudocode:

```plaintext
SUM-POSITIVE(A)

    total ← 0

    FOR EACH amount IN A

        IF amount > 0
            total ← total + amount

    RETURN total
```

Read next transactionPositive amount?Update accumulatorMore transactions?Return totalYesNoYesNo

There is no need to retain all matching transactions.

Under fixed-width arithmetic:

\\[ T(n)\in\Theta(n) \\]

\\[ S\_{\text{auxiliary}}(n)\in\Theta(1) \\]

### **5.2 Copy filtering**

```plaintext
FILTER-COPY(A)

    result ← empty sequence

    FOR EACH amount IN A

        IF amount > 0
            APPEND amount TO result

    RETURN result
```

Let:

\\[ k=\text{number of positive transactions} \\]

The required output storage is:

\\[ \Theta(k) \\]

Worst case:

\\[ k=n \\]

Therefore, the additional collection storage is:

\\[ O(n) \\]

### **5.3 In-place stable compaction**

The objective is to move matching elements into the beginning of the existing array while preserving their relative order.

Use two logical positions:

- `read`: current element being examined.
- `write`: next destination position.

```plaintext
COMPACT-POSITIVE(A)

    write ← 0

    FOR read ← 0 TO length(A) - 1

        IF A[read] > 0

            A[write] ← A[read]

            write ← write + 1

    RETURN write
```

The returned value is the length of the valid prefix.

The backing array does not necessarily shrink.

### **5.4 Interactive in-place compaction**

### **Stable in-place compaction**

Retain positive transaction amounts.

Records examined

# **0 / 6**

Valid prefix length

# **0**

**Valid prefix:** []

ResetPreviousProcess next

### **5.5 Reusable-buffer processing**

Some processing tasks cannot be reduced to a single accumulator. They may require a working batch.

Instead of allocating one buffer per batch:

```plaintext
FOR EACH batch

    buffer ← ALLOCATE(batch_size)

    PROCESS batch USING buffer

    RELEASE buffer
```

allocate once and reuse:

```plaintext
buffer ← ALLOCATE(batch_size)

FOR EACH batch

    PROCESS batch USING buffer

RELEASE buffer
```

For \\(n\\) records and batch size \\(b\\):

\\[ q=\left\lceil\frac nb\right\rceil \\]

batches are required.

If each batch allocates a full buffer of \\(b\\) elements:

\\[ A\_{\text{fresh}}=qb \\]

With one reusable buffer:

\\[ A\_{\text{reuse}}=b \\]

Both may have peak buffer storage:

\\[ \Theta(b) \\]

But their cumulative buffer allocation differs significantly.

### **5.6 Lazy versus eager evaluation**

An eager pipeline materializes intermediate collections.

```python
positive = [x for x in amounts if x > 0]
doubled = [x * 2 for x in positive]
result = sum(doubled)
```

A lazy pipeline evaluates values as required.

```python
result = sum(
    x * 2
    for x in amounts
    if x > 0
)
```

The lazy pipeline can eliminate full intermediate collections.

However, lazy execution is not automatically constant-memory. Sorting, grouping, caching, lookahead and certain iterator operations may retain substantial state.

## **06 — Step-by-step worked examples**

### **6.1 Banking transaction fixture**

Use integer cents:

| Transaction | Amount | Positive? |
| ----------- | ------ | --------- |
| TX001       | 120    | Yes       |
| TX002       | -30    | No        |
| TX003       | 80     | Yes       |
| TX004       | 0      | No        |
| TX005       | -50    | No        |
| TX006       | 200    | Yes       |

Input:

\\[ A=[120,-30,80,0,-50,200] \\]

The expected positive total is:

\\[ 120+80+200=400 \\]

The expected filtered sequence is:

\\[ [120,80,200] \\]

### **6.2 Streaming aggregation trace**

| Iteration | Current amount | Previous total | New total |
| --------- | -------------- | -------------- | --------- |
| 1         | 120            | 0              | 120       |
| 2         | -30            | 120            | 120       |
| 3         | 80             | 120            | 200       |
| 4         | 0              | 200            | 200       |
| 5         | -50            | 200            | 200       |
| 6         | 200            | 200            | 400       |

The accumulator is updated without constructing an intermediate collection.

### **6.3 Copy filtering trace**

| Iteration | Amount | Result collection |
| --------- | ------ | ----------------- |
| 0         | —      | []                |
| 1         | 120    | [120]             |
| 2         | -30    | [120]             |
| 3         | 80     | [120,80]          |
| 4         | 0      | [120,80]          |
| 5         | -50    | [120,80]          |
| 6         | 200    | [120,80,200]      |

For fixed-width eight-byte amounts, the logical output payload occupies:

\\[ 3\times8=24\text{ bytes} \\]

The actual collection allocation may be larger because of headers and spare capacity.

### **6.4 In-place compaction trace**

| Read index | Amount | Write index after processing | Physical array         |
| ---------- | ------ | ---------------------------- | ---------------------- |
| 0          | 120    | 1                            | [120,-30,80,0,-50,200] |
| 1          | -30    | 1                            | [120,-30,80,0,-50,200] |
| 2          | 80     | 2                            | [120,80,80,0,-50,200]  |
| 3          | 0      | 2                            | [120,80,80,0,-50,200]  |
| 4          | -50    | 2                            | [120,80,80,0,-50,200]  |
| 5          | 200    | 3                            | [120,80,200,0,-50,200] |

Final logical result:

```plaintext
Valid length = 3
Valid prefix = [120, 80, 200]
```

The physical array still contains six elements.

The suffix is outside the returned logical result.

### **6.5 Why the suffix matters**

For an array of reference types, discarded objects may remain reachable through unused suffix positions.

Consider:

```plaintext
Before compaction:

[A, B, C, D, E, F]

After compaction:

[A, C, F, D, E, F]

Valid prefix length = 3
```

Objects `D` and `E` remain referenced by the array even though they are logically discarded.

This can cause unwanted memory retention.

For reference-containing C# spans:

```csharp
values[validLength..].Clear();
```

can clear those references.

For a Python list:

```python
del values[valid_length:]
```

removes the suffix from the logical list, although the underlying allocator and list capacity behavior may vary.

Neither operation guarantees that process RSS immediately decreases.

### **6.6 Recursive slicing versus index traversal**

Consider a recursive Python function:

```python
def recursive_sum(values):
    if not values:
        return 0

    return values[0] + recursive_sum(values[1:])
```

Each recursive call constructs a new slice.

The live slice lengths near maximum recursion depth are:

\\[ n-1,n-2,\ldots,1,0 \\]

Total additional element-reference slots:

\\[ \sum\_{i=1}^{n-1}i = \frac{n(n-1)}2 \\]

Therefore:

\\[ S\_{\text{auxiliary}}(n)\in\Theta(n^2) \\]

The recursive call frames additionally require linear space.

A better recursive implementation passes an index:

```python
def recursive_sum_index(values, i=0):
    if i == len(values):
        return 0

    return values[i] + recursive_sum_index(
        values, i + 1
    )
```

This avoids slice copying.

Auxiliary space becomes:

\\[ \Theta(n) \\]

because of recursion depth.

The iterative version reduces working state further:

```python
def iterative_sum(values):
    total = 0

    for value in values:
        total += value

    return total
```

Under bounded arithmetic:

\\[ S\_{\text{auxiliary}}(n)\in\Theta(1) \\]

### **6.7 Recursion space comparison**

**Recursive slicing**

**Θ(n²)**

Copies progressively smaller arrays

**Recursive indexing**

**Θ(n)**

Retains active call frames

**Iterative traversal**

**Θ(1)**

Retains only current working state

Qualitative comparison of growth classes, not a measured memory ratio.

## **07 — Correctness proofs and invariants**

Memory optimization must preserve the required behavior of the algorithm.

An algorithm that consumes less memory but changes the result, mutates forbidden input or loses required ordering is not a correct optimization.

### **7.1 Streaming aggregation invariant**

Let \\(A_0\\) denote the original input.

After processing the first \\(i\\) elements, the invariant is:

\\[ total= \sum\_{j=0}^{i-1} A_0[j]\mathbf{1}\_{A_0[j]>0} \\]

**Initialization:** Before processing any elements, the sum is zero.

**Maintenance:** If the current amount is positive, it is added exactly once. Otherwise, the accumulator is unchanged.

**Termination:** When \\(i=n\\), the accumulator equals the sum of every positive amount.

The ranking function:

\\[ V(i)=n-i \\]

strictly decreases during traversal.

The algorithm is totally correct, assuming exact arithmetic or an explicitly defined overflow contract.

### **7.2 Copy-filtering invariant**

After processing the first \\(i\\) elements:

\\[ result= \operatorname{filter}\_{x>0}(A_0[0:i]) \\]

This establishes:

- Every returned element satisfies the predicate.
- Every matching input occurrence is retained.
- Duplicate values are preserved.
- Relative ordering is preserved.
- The original input is not modified.

### **7.3 In-place compaction invariant**

At the beginning of iteration \\(r\\), let \\(w\\) be the write position.

The invariant consists of three conditions.

First:

\\[ 0\le w\le r\le n \\]

Second:

\\[ A[0:w] = \operatorname{filter}\_{x>0}(A_0[0:r]) \\]

Third:

\\[ A[r:n]=A_0[r:n] \\]

The third condition ensures that the unread input suffix remains intact.

### **7.4 Initialization proof**

Initially:

\\[ r=0,\qquad w=0 \\]

The valid prefix is empty.

The unread suffix is the entire original array.

All three invariant conditions hold.

### **7.5 Maintenance proof**

There are two cases.

**Case 1: Current element is not positive.**

The algorithm advances \\(r\\) without changing \\(w\\).

The filtered prefix remains correct.

**Case 2: Current element is positive.**

The algorithm writes:

\\[ A[w]\gets A[r] \\]

and increments \\(w\\).

Because:

\\[ w\le r \\]

the assignment cannot overwrite any future unread element.

The selected element is appended to the logical filtered prefix.

Relative order is preserved.

### **7.6 Termination proof**

When:

\\[ r=n \\]

the invariant implies:

\\[ A[0:w] = \operatorname{filter}\_{x>0}(A_0) \\]

Therefore, returning \\(w\\) identifies the complete correct result.

The suffix has no required value under this contract.

### **7.7 Proof of constant auxiliary space**

The algorithm maintains:

- One read position.
- One write position.
- The current element.
- A bounded amount of loop state.

No additional array proportional to \\(n\\) is created.

Therefore:

\\[ \boxed{S\_{\text{auxiliary}}(n)\in\Theta(1)} \\]

in the bounded-element word model.

The input itself still occupies:

\\[ \Theta(n) \\]

storage.

### **7.8 Proof of reusable-buffer correctness**

A reusable buffer must maintain the invariant:

> Every position read during processing has been initialized for the current batch.

Suppose a buffer has capacity \\(b\\), but the final batch contains only \\(k\\) elements, where:

\\[ k\<b \\]

Processing all \\(b\\) positions would potentially include stale values from a previous batch.

Correct processing must restrict access to:

\\[ buffer[0:k] \\]

Alternatively, unused positions must be initialized to values that are valid under the processing contract.

This is a common source of defects in buffer-pooling implementations.

### **7.9 Ownership and aliasing**

Consider:

```python
original = [120, -30, 80]

alias = original

compact_positive(original)
```

Both variables refer to the same mutable list.

The alias observes the mutation.

An in-place optimization is correct only if the API contract permits that behavior.

Important ownership conditions include:

| Ownership model             | Consequence                                          |
| --------------------------- | ---------------------------------------------------- |
| Exclusive mutable ownership | In-place transformation is generally possible        |
| Shared mutable ownership    | Synchronization or coordination may be required      |
| Immutable input contract    | Copying or a separate representation is required     |
| Borrowed buffer             | Lifetime and mutation restrictions must be respected |
| Pooled buffer               | No access after return to the pool                   |

Space complexity is inseparable from representation, ownership and lifetime contracts.

## **08 — Time and space complexity**

### **8.1 Complete complexity matrix**

Let:

- \\(n\\): input element count.
- \\(k\\): number of selected elements.
- \\(b\\): batch-buffer capacity.
- \\(B\\): maximum integer magnitude bit length.

| Algorithm                  | Time                                              | Auxiliary space, excluding required output | Output storage      |
| -------------------------- | ------------------------------------------------- | ------------------------------------------ | ------------------- |
| Streaming fixed-width sum  | \\(\Theta(n)\\)                                   | \\(\Theta(1)\\)                            | \\(\Theta(1)\\)     |
| Exact integer sum          | \\(O(n(B+\log n))\\) bit work                     | \\(O(B+\log n)\\) bits                     | Same order          |
| Preallocated copy filter   | \\(\Theta(n)\\)                                   | \\(\Theta(1)\\) words                      | \\(\Theta(k+1)\\)   |
| Dynamically growing filter | Amortized \\(\Theta(n)\\)                         | Up to \\(O(k+1)\\) during resize           | \\(\Theta(k+1)\\)   |
| In-place compaction        | \\(\Theta(n)\\)                                   | \\(\Theta(1)\\) words                      | Aliases input       |
| Reusable-buffer traversal  | \\(\Theta(n+b)\\) with full buffer initialization | \\(\Theta(b)\\)                            | Depends on contract |
| Recursive index sum        | \\(\Theta(n)\\)                                   | \\(\Theta(n)\\) frames                     | \\(\Theta(1)\\)     |
| Recursive slice sum        | \\(\Theta(n^2)\\)                                 | \\(\Theta(n^2)\\) reference slots          | \\(\Theta(1)\\)     |

The fixed-width rows assume bounded arithmetic and element-processing costs.

### **8.2 Output-sensitive space complexity**

If an algorithm returns every matching record, and \\(k\\) records match, then a conventional materialized result requires:

\\[ \Omega(k) \\]

output slots.

An algorithm cannot return an explicit collection of \\(k\\) independently addressable elements without representing those elements somehow.

However, alternative contracts can avoid materialization:

- Return an iterator.
- Return a view.
- Return a count.
- Return a compressed representation.
- Stream records to an external consumer.

These alternatives change the output representation or interface.

### **8.3 Materializing all pairs**

For \\(n\\) input records:

\\[ k=\binom n2 \\]

If each pair contains two signed 64-bit identifiers, the logical pair payload is 16 bytes.

Therefore:

\\[ S(n)=16\frac{n(n-1)}2 \\]

\\[ =8n(n-1) \\]

At \\(n=100,000\\):

\\[ S(n)=79,999,200,000\text{ bytes} \\]

Approximately 74.51 GiB.

A streaming pair iterator can avoid retaining all pairs simultaneously, reducing auxiliary memory to constant words while still requiring quadratic enumeration time.

### **8.4 Recursive divide-and-conquer memory**

Consider merge sort.

A conventional implementation with one reusable auxiliary array requires:

\\[ \Theta(n) \\]

buffer storage and:

\\[ \Theta(\log n) \\]

recursive stack space.

Total auxiliary space:

\\[ \Theta(n+\log n)=\Theta(n) \\]

A slicing-based implementation may cumulatively allocate:

\\[ \Theta(n\log n) \\]

element slots over all recursive levels.

But its peak live slice storage can remain linear if completed recursive subproblems are released appropriately.

The total allocations across the recursion tree must not be confused with the maximum simultaneously retained memory.

### **8.5 Recursion-tree lifetime analysis**

The total size of one geometrically shrinking active path is:

\\[ n+\frac n2+\frac n4+\cdots \\]

\\[ <2n \\]

Therefore, the active-path storage is linear.

If the implementation deliberately retains every level of the tree, the lifetime assumptions change.

### **8.6 Time-space trade-offs**

| Technique     | Time benefit                    | Space cost                                   |
| ------------- | ------------------------------- | -------------------------------------------- |
| Hash indexing | Faster repeated lookup          | Additional hash table                        |
| Memoization   | Avoid repeated computation      | Cached subproblem results                    |
| Prefix sums   | Constant-time range-sum queries | Linear prefix array                          |
| Lookup tables | Replace computation with lookup | Precomputed storage                          |
| Bitsets       | Compact Boolean state           | Encoding and bit operations                  |
| Streaming     | Lower retained memory           | Potential recomputation or restricted access |
| Compression   | Lower storage and bandwidth     | Encoding and decoding work                   |

There is no universal law requiring every reduction in time to increase space. Nevertheless, these trade-offs frequently appear in algorithm design.

### **8.7 Prefix-sum example**

For an array \\(A\\), define:

\\[ P[0]=0 \\]

\\[ P[i+1]=P[i]+A[i] \\]

A range sum becomes:

\\[ \sum\_{i=l}^{r-1}A[i] = P[r]-P[l] \\]

For \\(q\\) range-sum queries:

| Strategy         | Preprocessing   | Worst-case total query work | Auxiliary space |
| ---------------- | --------------- | --------------------------- | --------------- |
| Direct traversal | None            | \\(O(nq)\\)                 | \\(O(1)\\)      |
| Prefix sums      | \\(\Theta(n)\\) | \\(\Theta(q)\\)             | \\(\Theta(n)\\) |

The prefix array exchanges memory for reduced repeated-query computation.

This is a foundational pattern in DSA, database indexing and analytical processing.

## **09 — Implementation from scratch in C#**

### **9.1 Implementation design**

We will implement a standalone memory-accounting laboratory using .NET 8 or later.

The implementation includes:

| Component               | Responsibility                                  |
| ----------------------- | ----------------------------------------------- |
| `SumPositive`           | Exact streaming aggregation                     |
| `FilterCopy`            | Two-pass filtering with exact output allocation |
| `CompactPositive`       | Stable in-place filtering                       |
| `SumWithFreshBuffers`   | Allocate a buffer for each batch                |
| `SumWithReusableBuffer` | Reuse one buffer across batches                 |
| `SumWithPooledBuffer`   | Borrow and return an array from a pool          |
| `MemoryProbe`           | Measure managed allocation traffic              |
| `Validate`              | Deterministic software correctness checks       |

All amounts are signed 64-bit integer cents.

Exact sums use `Int128`. For an input span with an `int`-bounded length, `Int128` can represent the sum of all possible signed 64-bit elements without overflow.

### **9.2 Complete standalone C# implementation**

Create a console application:

```bash
dotnet new console -n SpaceComplexityLab
cd SpaceComplexityLab
```

Replace `Program.cs`:

```csharp

using System;
using System.Buffers;
using System.Diagnostics;
using System.Runtime.CompilerServices;

public static class Algorithms
{
    public static Int128 SumPositive(
        ReadOnlySpan<long> values)
    {
        Int128 total = 0;

        foreach (long value in values)
        {
            if (value > 0)
                total += value;
        }

        return total;
    }

    public static long[] FilterCopy(
        ReadOnlySpan<long> values)
    {
        int count = 0;

        foreach (long value in values)
        {
            if (value > 0)
                count++;
        }

        var result = new long[count];

        int write = 0;

        foreach (long value in values)
        {
            if (value > 0)
                result[write++] = value;
        }

        return result;
    }

    public static int CompactPositive(
        Span<long> values)
    {
        int write = 0;

        for (int read = 0;
             read < values.Length;
             read++)
        {
            long value = values[read];

            if (value > 0)
                values[write++] = value;
        }

        return write;
    }

    private static void ValidateBatchSize(
        int batchSize)
    {
        if (batchSize <= 0)
        {
            throw new ArgumentOutOfRangeException(
                nameof(batchSize));
        }
    }

    public static Int128 SumWithFreshBuffers(
        ReadOnlySpan<long> values,
        int batchSize)
    {
        ValidateBatchSize(batchSize);

        Int128 total = 0;

        int offset = 0;

        while (offset < values.Length)
        {
            int count = Math.Min(
                batchSize,
                values.Length - offset);

            var buffer = new long[count];

            values.Slice(offset, count)
                  .CopyTo(buffer);

            total += SumPositive(buffer);

            offset += count;
        }

        return total;
    }

    public static Int128 SumWithReusableBuffer(
        ReadOnlySpan<long> values,
        int batchSize)
    {
        ValidateBatchSize(batchSize);

        if (values.IsEmpty)
            return 0;

        var buffer = new long[
            Math.Min(batchSize, values.Length)];

        Int128 total = 0;

        int offset = 0;

        while (offset < values.Length)
        {
            int count = Math.Min(
                buffer.Length,
                values.Length - offset);

            Span<long> active =
                buffer.AsSpan(0, count);

            values.Slice(offset, count)
                  .CopyTo(active);

            total += SumPositive(active);

            offset += count;
        }

        return total;
    }

    public static Int128 SumWithPooledBuffer(
        ReadOnlySpan<long> values,
        int batchSize)
    {
        ValidateBatchSize(batchSize);

        if (values.IsEmpty)
            return 0;

        int requested = Math.Min(
            batchSize, values.Length);

        long[] buffer =
            ArrayPool<long>.Shared.Rent(requested);

        try
        {
            Int128 total = 0;

            int offset = 0;

            while (offset < values.Length)
            {
                int count = Math.Min(
                    requested,
                    values.Length - offset);

                Span<long> active =
                    buffer.AsSpan(0, count);

                values.Slice(offset, count)
                      .CopyTo(active);

                total += SumPositive(active);

                offset += count;
            }

            return total;
        }
        finally
        {
            // Clear sensitive financial data
            // before releasing pooled storage.
            buffer.AsSpan().Clear();

            ArrayPool<long>.Shared.Return(buffer);
        }
    }
}

public readonly record struct MemoryMeasurement(
    string Name,
    long AllocatedBytes,
    double ElapsedMilliseconds
);

public static class MemoryProbe
{
    public static MemoryMeasurement Measure<T>(
        string name,
        Func<T> operation)
    {
        long before =
            GC.GetAllocatedBytesForCurrentThread();

        long start =
            Stopwatch.GetTimestamp();

        T result = operation();

        long end =
            Stopwatch.GetTimestamp();

        long after =
            GC.GetAllocatedBytesForCurrentThread();

        GC.KeepAlive(result);

        double elapsed =
            (end - start) * 1000.0
            / Stopwatch.Frequency;

        return new MemoryMeasurement(
            name,
            after - before,
            elapsed);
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
        long[] original =
        {
            120, -30, 80, 0, -50, 200
        };

        long[] expected =
        {
            120, 80, 200
        };

        Require(
            Algorithms.SumPositive(original) == 400,
            "Aggregation failed.");

        Require(
            Algorithms.FilterCopy(original)
                      .AsSpan()
                      .SequenceEqual(expected),
            "Copy filtering failed.");

        long[] mutable =
            (long[])original.Clone();

        int validLength =
            Algorithms.CompactPositive(mutable);

        Require(
            validLength == 3,
            "Compaction length failed.");

        Require(
            mutable.AsSpan(0, validLength)
                   .SequenceEqual(expected),
            "Compaction result failed.");

        foreach (int batchSize in
                 new[] { 1, 2, 3, 4, 10 })
        {
            Require(
                Algorithms.SumWithFreshBuffers(
                    original, batchSize) == 400,
                "Fresh buffer failed.");

            Require(
                Algorithms.SumWithReusableBuffer(
                    original, batchSize) == 400,
                "Reusable buffer failed.");

            Require(
                Algorithms.SumWithPooledBuffer(
                    original, batchSize) == 400,
                "Pooled buffer failed.");
        }

        Require(
            Algorithms.SumPositive(
                Array.Empty<long>()) == 0,
            "Empty input failed.");

        Require(
            Algorithms.CompactPositive(
                new long[] { -1, 0, -2 }) == 0,
            "No-match compaction failed.");

        Require(
            Algorithms.SumPositive(
                new long[]
                {
                    long.MaxValue,
                    long.MaxValue
                })
            == (Int128)long.MaxValue * 2,
            "Exact arithmetic failed.");

        Console.WriteLine(
            "Deterministic checks passed.");
    }

    public static void Main()
    {
        Validate();

        const int n = 1_000_000;
        const int batchSize = 4096;

        var values = new long[n];

        for (int i = 0; i < n; i++)
        {
            values[i] =
                i % 2 == 0 ? i : -i;
        }

        Func<Int128> aggregate =
            () => Algorithms.SumPositive(values);

        Func<long[]> filter =
            () => Algorithms.FilterCopy(values);

        Func<Int128> fresh =
            () => Algorithms.SumWithFreshBuffers(
                values, batchSize);

        Func<Int128> reuse =
            () => Algorithms.SumWithReusableBuffer(
                values, batchSize);

        Func<Int128> pooled =
            () => Algorithms.SumWithPooledBuffer(
                values, batchSize);

        // Preliminary executions reduce
        // first-call initialization effects.
        aggregate();
        filter();
        fresh();
        reuse();
        pooled();

        for (int trial = 0; trial < 5; trial++)
        {
            Console.WriteLine(
                MemoryProbe.Measure(
                    "Aggregate", aggregate));

            Console.WriteLine(
                MemoryProbe.Measure(
                    "Copy filter", filter));

            Console.WriteLine(
                MemoryProbe.Measure(
                    "Fresh buffers", fresh));

            Console.WriteLine(
                MemoryProbe.Measure(
                    "Reusable buffer", reuse));

            Console.WriteLine(
                MemoryProbe.Measure(
                    "Pooled buffer", pooled));

            // Prepare mutable input outside
            // the measured interval.
            long[] mutable =
                (long[])values.Clone();

            Console.WriteLine(
                MemoryProbe.Measure(
                    "In-place compaction",
                    () => Algorithms
                        .CompactPositive(mutable)));
        }

        Console.WriteLine(
            $"long size: {Unsafe.SizeOf<long>()}");

        Console.WriteLine(
            $"Managed heap estimate: " +
            $"{GC.GetTotalMemory(false)} bytes");

        Console.WriteLine(
            $"Process working set: " +
            $"{Environment.WorkingSet} bytes");
    }
}

```

Run in Release configuration:

```bash
dotnet run -c Release
```

### **9.3 Expected functional results**

For the six-record banking fixture:

| Operation                    | Expected result |
| ---------------------------- | --------------- |
| Positive aggregation         | 400             |
| Copy filtering               | [120,80,200]    |
| In-place valid prefix length | 3               |
| Fresh-buffer aggregation     | 400             |
| Reusable-buffer aggregation  | 400             |
| Pooled-buffer aggregation    | 400             |

For the million-record benchmark fixture, the positive element count is:

\\[ k=499,999 \\]

The positive values are:

\\[ 2,4,6,\ldots,999,998 \\]

Their sum is:

\\[ 2\sum\_{i=1}^{499999}i \\]

\\[ =499999\times500000 \\]

\\[ =249,999,500,000 \\]

### **9.4 Theoretical allocation comparison**

For one million signed 64-bit values and a batch size of 4,096:

| Strategy              | Logical newly allocated array payload            |
| --------------------- | ------------------------------------------------ |
| Streaming aggregation | 0 bytes                                          |
| Copy filter           | 3,999,992 bytes                                  |
| In-place compaction   | 0 bytes                                          |
| Fresh batch buffers   | 8,000,000 bytes cumulatively                     |
| Reusable buffer       | 32,768 bytes                                     |
| Pooled buffer         | Depends on pool availability and rented capacity |

The fresh-buffer strategy creates:

\\[ \left\lceil\frac{1,000,000}{4096}\right\rceil =245 \\]

arrays.

The reusable strategy creates one array.

Ignoring headers:

\\[ \frac{8,000,000}{32,768} \approx244.14 \\]

The reusable buffer reduces logical cumulative buffer allocation by approximately 244 times.

These are derived payload calculations, not measured .NET allocation results.

### **9.5 Understanding&#x20;**`Span<T>`

A span represents a contiguous region of elements without necessarily owning that region.

```csharp
long[] values = { 10, 20, 30, 40 };

Span<long> middle = values.AsSpan(1, 2);

middle[0] = 999;
```

The original array becomes:

```plaintext
[10, 999, 30, 40]
```

Creating the span does not create a second array.

A span is a `ref struct` with lifetime restrictions intended to prevent invalid references.

Important distinctions:

- `Span<T>` is a view, not an owning collection.
- A span can reference heap-backed storage.
- A span can reference stack-allocated storage.
- Creating a slice does not copy its elements.
- A small span may refer to a much larger backing allocation.

For asynchronous APIs that require a memory region across suspension points, `Memory<T>` or another ownership-aware abstraction may be more appropriate.

### **9.6 Stack allocation with&#x20;**`stackalloc`

For small, bounded temporary buffers:

```csharp
static int CalculateChecksum(
    ReadOnlySpan<byte> input)
{
    Span<byte> scratch = stackalloc byte[64];

    scratch.Clear();

    int count = Math.Min(
        input.Length,
        scratch.Length);

    input[..count].CopyTo(scratch);

    int checksum = 0;

    for (int i = 0; i < count; i++)
        checksum += scratch[i];

    return checksum;
}
```

The scratch buffer uses stack storage rather than a managed array allocation.

However:

- Stack capacity is limited.
- Large or untrusted allocation sizes are dangerous.
- Repeated `stackalloc` inside a loop can accumulate stack usage until the method returns.
- Stack-allocated memory must not be assumed to contain zeros.
- Managed allocation counters do not include stack buffer bytes.

A safe design uses a small fixed threshold and a heap or pooled fallback for larger requests.

### **9.7&#x20;**`ArrayPool<T>`**&#x20;ownership model**

Request bufferRent from array poolInitialize active regionProcess active regionMore batches?Clear sensitive contentsReturn bufferDo not access returned arrayYesNo

An array pool may return an array larger than requested.

The caller must:

- Use only the valid active region.
- Avoid assuming the rented contents are initialized.
- Return the array exactly once.
- Return it to the appropriate pool.
- Avoid retaining references after return.
- Clear sensitive information where required.

Pooling reduces allocation traffic in suitable workloads but may increase retained process memory because the pool intentionally keeps reusable arrays.

### **9.8 BenchmarkDotNet memory diagnostics**

For more controlled .NET measurements, install BenchmarkDotNet in a separate standalone console application:

```bash
dotnet add package BenchmarkDotNet
```

Example benchmark:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

[MemoryDiagnoser]
public class FilterBenchmarks
{
    private long[] values = null!;

    [Params(1000, 10000, 100000)]
    public int N { get; set; }

    [GlobalSetup]
    public void Setup()
    {
        values = new long[N];

        for (int i = 0; i < N; i++)
            values[i] = i % 2 == 0 ? i : -i;
    }

    [Benchmark(Baseline = true)]
    public Int128 Streaming()
    {
        return Algorithms.SumPositive(values);
    }

    [Benchmark]
    public long[] CopyFilter()
    {
        return Algorithms.FilterCopy(values);
    }
}

public static class BenchmarkProgram
{
    public static void Main()
    {
        BenchmarkRunner.Run<FilterBenchmarks>();
    }
}
```

Include the `Algorithms` class from Section 09.2, without its original `Program` entry point.

The memory diagnoser reports managed allocation-related statistics. It is not a direct peak-live-memory profiler.

The .NET SDK is unavailable in the current execution environment, so these C# implementations and benchmark examples have not been compiled or executed.

## **10 — Implementation from scratch in Python**

### **10.1 Implementation design**

Python provides several different memory representations:

| Representation | Characteristics                                   |
| -------------- | ------------------------------------------------- |
| `list[int]`    | References to arbitrary-precision integer objects |
| `array('q')`   | Contiguous signed integer buffer                  |
| `bytearray`    | Mutable byte buffer                               |
| `memoryview`   | View over supported buffer storage                |
| Generator      | Lazy value production                             |
| Tuple          | Immutable reference sequence                      |

We will implement copy filtering, stable compaction, streaming aggregation and memory instrumentation using only the standard library.

### **10.2 Complete standalone Python implementation**

```python

from array import array
from dataclasses import dataclass
from itertools import product
from statistics import median
from time import perf_counter_ns
from typing import Iterable, Sequence
import gc
import sys
import tracemalloc


def sum_positive(
    values: Iterable[int]
) -> int:

    total = 0

    for value in values:

        if value > 0:
            total += value

    return total


def filter_copy(
    values: Iterable[int]
) -> list[int]:

    return [
        value
        for value in values
        if value > 0
    ]


def compact_positive(
    values: list[int]
) -> int:

    write = 0

    for read in range(len(values)):

        value = values[read]

        if value > 0:

            values[write] = value

            write += 1

    return write


def compact_and_truncate(
    values: list[int]
) -> int:

    length = compact_positive(values)

    del values[length:]

    return length


def filter_packed(
    values: Iterable[int]
) -> array:

    return array(
        "q",
        (
            value
            for value in values
            if value > 0
        )
    )


def sum_with_reusable_buffer(
    values: Sequence[int],
    batch_size: int
) -> int:

    if batch_size <= 0:
        raise ValueError(
            "Batch size must be positive"
        )

    if not values:
        return 0

    capacity = min(
        batch_size,
        len(values)
    )

    buffer = [0] * capacity

    total = 0

    for offset in range(
        0, len(values), capacity
    ):

        count = min(
            capacity,
            len(values) - offset
        )

        for i in range(count):

            buffer[i] = values[offset + i]

        for i in range(count):

            value = buffer[i]

            if value > 0:
                total += value

    return total


@dataclass(frozen=True)
class MemoryMeasurement:

    current_delta_bytes: int

    peak_delta_bytes: int


def measure_memory(operation):

    if tracemalloc.is_tracing():
        raise RuntimeError(
            "This probe requires exclusive "
            "tracemalloc ownership"
        )

    gc.collect()

    tracemalloc.start()

    try:

        baseline, _ = (
            tracemalloc.get_traced_memory()
        )

        tracemalloc.reset_peak()

        result = operation()

        current, peak = (
            tracemalloc.get_traced_memory()
        )

        measurement = MemoryMeasurement(
            current - baseline,
            peak - baseline
        )

        return result, measurement

    finally:

        tracemalloc.stop()


def measure_time(operation, repeats=5):

    if repeats <= 0:
        raise ValueError(
            "Repeats must be positive"
        )

    operation()

    samples = []

    for _ in range(repeats):

        start = perf_counter_ns()

        result = operation()

        elapsed = (
            perf_counter_ns() - start
        )

        samples.append(
            elapsed / 1_000_000
        )

        del result

    return samples, median(samples)


def validate():

    cases = 0

    for n in range(8):

        for values in product(
            (-1, 0, 1),
            repeat=n
        ):

            expected = [
                x for x in values
                if x > 0
            ]

            assert (
                filter_copy(values)
                == expected
            )

            assert (
                sum_positive(values)
                == sum(expected)
            )

            mutable = list(values)

            valid_length = (
                compact_positive(mutable)
            )

            assert (
                valid_length
                == len(expected)
            )

            assert (
                mutable[:valid_length]
                == expected
            )

            mutable = list(values)

            compact_and_truncate(mutable)

            assert mutable == expected

            assert (
                list(filter_packed(values))
                == expected
            )

            for batch_size in (1, 2, 5):

                assert (
                    sum_with_reusable_buffer(
                        values,
                        batch_size
                    )
                    == sum(expected)
                )

            cases += 1

    return cases


def main():

    fixture = [
        120, -30, 80, 0, -50, 200
    ]

    print(
        "Positive total:",
        sum_positive(fixture)
    )

    print(
        "Filtered:",
        filter_copy(fixture)
    )

    print(
        "Validated instances:",
        validate()
    )

    for n in (1000, 10000, 100000):

        values = [
            i if i % 2 == 0 else -i
            for i in range(n)
        ]

        operations = {
            "streaming":
                lambda: sum_positive(values),

            "copy":
                lambda: filter_copy(values),

            "packed":
                lambda: filter_packed(values),

            "reusable":
                lambda: sum_with_reusable_buffer(
                    values, 4096
                )
        }

        for name, operation in (
            operations.items()
        ):

            result, memory = measure_memory(
                operation
            )

            del result

            samples, middle = measure_time(
                operation
            )

            print({
                "n": n,
                "algorithm": name,
                "current_delta_bytes":
                    memory.current_delta_bytes,
                "peak_delta_bytes":
                    memory.peak_delta_bytes,
                "samples_ms": samples,
                "median_ms": middle
            })

    print(
        "Empty list size:",
        sys.getsizeof([])
    )

    print(
        "Integer zero size:",
        sys.getsizeof(0)
    )

    print(
        "Large integer size:",
        sys.getsizeof(2 ** 100)
    )


if __name__ == "__main__":
    main()

```

The packed-filter contract requires every retained value to fit the platform's signed `q` representation. Unlike a Python list, the packed array cannot represent arbitrary-size integers.

### **10.3 Expected functional output**

```plaintext
Positive total: 400
Filtered: [120, 80, 200]
Validated instances: 3280
```

Memory and timing results depend on the runtime, hardware, allocator and input representation.

### **10.4 Understanding&#x20;**`sys.getsizeof`

```python
import sys

values = [1000, 2000, 3000]

print(sys.getsizeof(values))
```

This measures the shallow size reported for the list.

It does not automatically include every integer object referenced by that list.

Consider:

```python
value = int("1000000")

a = [value, value, value]
```

The list contains three references to one integer object.

Summing the shallow sizes of every element occurrence would count the same object three times.

### **10.5 Shallow versus deep memory**

The deep size of this graph should count the shared integer object once.

A simplified graph traversal can track object identities.

### **10.6 Standalone deep-size estimator**

```python
import sys


def deep_size(root):

    seen = set()

    def visit(obj):

        identity = id(obj)

        if identity in seen:
            return 0

        seen.add(identity)

        size = sys.getsizeof(obj)

        if isinstance(obj, dict):

            for key, value in obj.items():

                size += visit(key)
                size += visit(value)

        elif isinstance(
            obj,
            (list, tuple, set, frozenset)
        ):

            for item in obj:
                size += visit(item)

        return size

    return visit(root)


value = int("1000000")

shared = [value, value, value]

print("Shallow:", sys.getsizeof(shared))
print("Deep:", deep_size(shared))
```

The `seen` set prevents:

- Double-counting shared objects.
- Infinite traversal through cyclic supported containers.

If the reachable object graph has \\(V\\) distinct objects and \\(E\\) references, the traversal requires approximately:

\\[ O(V+E) \\]

graph-processing work under ordinary hash-table assumptions.

The estimator itself requires:

\\[ O(V) \\]

identity-tracking storage, plus recursion frames.

It does not fully account for native buffers, arbitrary custom object fields, runtime-global objects or all extension types. It is an educational estimator, not a general-purpose heap profiler.

### **10.7 Memory views**

```python
from array import array

values = array("q", [10, 20, 30, 40])

view = memoryview(values)

middle = view[1:3]

middle[0] = 999

print(values)
```

Expected:

```plaintext
array('q', [10, 999, 30, 40])
```

The view shares the backing buffer.

This avoids the element-copying behavior of ordinary list slicing.

Compare:

```python
copied = values[1:3]
```

with:

```python
viewed = memoryview(values)[1:3]
```

The first constructs a new array containing the selected elements.

The second creates a view over existing storage.

A live exported buffer view can also restrict resizing operations on the backing object.

### **10.8 Small views can retain large buffers**

```python
buffer = bytearray(100_000_000)

small_view = memoryview(buffer)[:16]

del buffer
```

The small view can keep the original large backing allocation alive.

The view logically exposes only 16 bytes, but the retained backing storage may be approximately 100 MB.

This illustrates the difference between:

- View size.
- Referenced storage.
- Retained memory.

Zero-copy techniques can reduce allocation traffic while increasing retention duration.

### **10.9 Generator memory behavior**

```python
def positive_amounts(values):

    for value in values:

        if value > 0:
            yield value
```

A generator retains enough execution state to resume later.

```python
selected = positive_amounts(values)

total = sum(selected)
```

It avoids materializing all selected values.

However, the generator may retain a reference to the entire input iterable.

If the input is already a large list, the list remains allocated.

To obtain a genuinely bounded-memory end-to-end pipeline, the source must also support incremental processing.

For example:

```python
def read_amounts(path):

    with open(path, encoding="utf-8") as file:

        for line in file:
            yield int(line.strip())


total = sum_positive(
    read_amounts("transactions.txt")
)
```

This processes a file incrementally, subject to I/O buffering, maximum record size and parser state.

## **11 — Standard library and source-code investigation**

### **11.1 C# memory-related APIs**

| API                                      | Engineering purpose                          |
| ---------------------------------------- | -------------------------------------------- |
| `Span<T>`                                | Borrowed contiguous memory view              |
| `ReadOnlySpan<T>`                        | Read-only access through a span              |
| `Memory<T>`                              | Memory view suitable for broader lifetimes   |
| `ArrayPool<T>`                           | Reusable array storage                       |
| `MemoryPool<T>`                          | Ownership-aware memory rental                |
| `Unsafe.SizeOf<T>()`                     | Size of a value representation               |
| `GC.GetAllocatedBytesForCurrentThread()` | Managed allocation traffic on current thread |
| `GC.GetTotalAllocatedBytes()`            | Process-wide managed allocation accounting   |
| `GC.GetTotalMemory()`                    | Managed heap memory estimate                 |
| `GC.GetGCMemoryInfo()`                   | Garbage collection and heap statistics       |
| `Environment.WorkingSet`                 | Process physical memory usage metric         |
| `Stopwatch`                              | Elapsed-time measurement                     |

### **11.2 Managed allocation counters**

Consider:

```csharp
long before =
    GC.GetAllocatedBytesForCurrentThread();

var buffer = new byte[1_000_000];

long after =
    GC.GetAllocatedBytesForCurrentThread();

Console.WriteLine(after - before);

GC.KeepAlive(buffer);
```

The counter difference measures managed allocation traffic on the executing thread.

It is not:

- Peak live memory.
- Native allocation traffic.
- Stack usage.
- Process RSS.
- Memory allocated by other threads.

If the measured operation runs asynchronously and resumes on a different thread, a simple current-thread counter difference may be inappropriate.

### **11.3 Garbage collector heap metrics**

```csharp
var info = GC.GetGCMemoryInfo();

Console.WriteLine(
    info.HeapSizeBytes);

Console.WriteLine(
    info.FragmentedBytes);

Console.WriteLine(
    info.TotalCommittedBytes);
```

These properties expose different aspects of GC-managed memory.

Some information describes the state associated with a garbage collection rather than an instantaneous object-graph measurement.

Always inspect the API's metric semantics before constructing monitoring dashboards.

### **11.4 .NET garbage collection architecture**

The .NET managed heap uses generational garbage collection.

Conceptually:

Ordinary small objects typically begin in generation zero.

Surviving objects may be promoted.

Large objects and explicitly pinned allocations have additional placement considerations.

High allocation rates can trigger frequent collections even if the application has a small long-term retained object graph.

### **11.5 Large Object Heap considerations**

.NET ordinarily places objects of approximately 85,000 bytes or larger on the Large Object Heap, subject to runtime configuration and implementation details.

For a `long[]`, assuming 24 bytes of array overhead:

\\[ 24+8n\ge85000 \\]

Solving:

\\[ n\ge10622 \\]

Thus, arrays containing approximately ten to eleven thousand `long` elements can approach the usual large-object threshold.

Repeated allocation of large temporary buffers can create:

- Increased garbage collection pressure.
- Fragmentation.
- Larger committed heap regions.
- Increased latency variability.

Buffer reuse can help, but should be evaluated against retention and concurrency requirements.

### **11.6 CPython memory management**

CPython commonly combines:

1. Reference counting.
2. Cyclic garbage collection.
3. Object-specific allocation mechanisms.
4. Python and native memory allocators.

Consider:

```python
a = [1000, 2000]

b = a

del a
```

Deleting `a` removes one reference.

The list remains reachable through `b`.

Deleting the last reference to an ordinary acyclic object often permits immediate reclamation in CPython, but this does not imply that its memory pages are returned immediately to the operating system.

### **11.7 Cyclic references**

```python
a = []

a.append(a)

del a
```

The list references itself.

Simple reference counting cannot independently reclaim every unreachable reference cycle.

CPython's cyclic garbage collector handles eligible unreachable cycles.

The exact collection strategy and generation behavior depend on the Python release and build.

### **11.8 Memory fragmentation**

Fragmentation occurs when allocated and free memory are arranged in ways that reduce effective reuse.

**Before deallocation**

**After selected objects are released**

**After conceptual compaction**

External fragmentation refers to free space distributed among occupied regions.

Internal fragmentation refers to unused space within allocated blocks, such as alignment padding or allocator size-class rounding.

Managed runtimes differ in their ability to move objects and compact particular heap regions.

### **11.9 Python memory measurement APIs**

| API                               | What it provides                                 |
| --------------------------------- | ------------------------------------------------ |
| `sys.getsizeof()`                 | Shallow reported object size                     |
| `tracemalloc.get_traced_memory()` | Current and peak traced allocation sizes         |
| `tracemalloc.take_snapshot()`     | Snapshot of traced allocations                   |
| `gc.get_stats()`                  | Garbage collector statistics                     |
| `gc.get_referents()`              | Referents exposed through supported GC traversal |
| `resource.getrusage()`            | OS resource statistics on supported systems      |
| `array.array`                     | Packed numeric storage                           |
| `memoryview`                      | Shared buffer view                               |

`tracemalloc` traces allocations handled by supported Python allocation mechanisms after tracing begins.

It does not automatically account for every native allocation or every byte of process memory.

### **11.10 Allocation snapshot investigation**

```python
import tracemalloc

tracemalloc.start(10)

before = tracemalloc.take_snapshot()

values = [
    i * 1000
    for i in range(100_000)
]

after = tracemalloc.take_snapshot()

differences = after.compare_to(
    before,
    "lineno"
)

for entry in differences[:10]:
    print(entry)

tracemalloc.stop()
```

This identifies source locations associated with changes in traced allocations.

Snapshots are particularly useful when diagnosing retained memory growth.

They do not directly report the cumulative bytes allocated and freed between snapshots.

### **11.11 Pinned runtime source investigation**

| Runtime        | Source file                                                                                                                                                           | Investigation target                |
| -------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------- |
| .NET 8         | [List.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/List.cs?utm_source=chatgpt.com)           | Backing array and capacity growth   |
| .NET 8         | [Span.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Span.cs?utm_source=chatgpt.com)                               | Span representation and slicing     |
| .NET 8         | [SharedArrayPool.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Buffers/SharedArrayPool.cs?utm_source=chatgpt.com) | Array rental and reuse              |
| .NET 8         | [GC source directory](https://github.com/dotnet/runtime/tree/v8.0.0/src/coreclr/gc?utm_source=chatgpt.com)                                                            | Managed heap and garbage collection |
| CPython 3.13.5 | [listobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/listobject.c?utm_source=chatgpt.com)                                                            | List allocation and resizing        |
| CPython 3.13.5 | [longobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/longobject.c?utm_source=chatgpt.com)                                                            | Arbitrary-precision integer storage |
| CPython 3.13.5 | [obmalloc.c](https://github.com/python/cpython/blob/v3.13.5/Objects/obmalloc.c?utm_source=chatgpt.com)                                                                | Object memory allocation            |
| CPython 3.13.5 | [memoryobject.c](https://github.com/python/cpython/blob/v3.13.5/Objects/memoryobject.c?utm_source=chatgpt.com)                                                        | Memory-view implementation          |
| CPython 3.13.5 | [arraymodule.c](https://github.com/python/cpython/blob/v3.13.5/Modules/arraymodule.c?utm_source=chatgpt.com)                                                          | Packed numeric arrays               |

These are source investigation references for reproducing runtime-level analysis. Their exact contents were not freshly retrieved or audited during this lesson.

## **12 — Performance benchmarking and optimization**

### **12.1 Actual execution environment**

I executed Python memory measurements, timing experiments and deterministic compaction validation during this lesson.

| Parameter                    | Configuration                |
| ---------------------------- | ---------------------------- |
| Runtime                      | CPython 3.13.5               |
| Architecture                 | x86-64                       |
| Input sizes                  | 1,000; 10,000; 100,000       |
| Memory measurement           | `tracemalloc`                |
| Object size measurement      | `sys.getsizeof`              |
| Timing measurement           | `perf_counter_ns`            |
| Repetitions                  | Three per algorithm and size |
| Timing statistic             | Median                       |
| Input allocation             | Outside measured interval    |
| Memory tracing during timing | Disabled                     |
| CPU affinity                 | Not controlled               |
| .NET SDK                     | Unavailable                  |

The executed kernels are provided in Section 12.8. They are compact experimental variants, not the entire expanded implementation from Section 10.

### **12.2 Actual Python object-size measurements**

The following values were measured directly using `sys.getsizeof`.

| Object                                     | Measured shallow size |
| ------------------------------------------ | --------------------- |
| Integer `0`                                | 28 bytes              |
| Integer `2**100`                           | 40 bytes              |
| Empty list                                 | 56 bytes              |
| List containing 1,000 references to zero   | 8,056 bytes           |
| Packed `array('q')` containing 1,000 zeros | 8,080 bytes           |

List: 1,000 references

**8,056 B**

Packed array: 1,000 values

**8,080 B**

At first glance, the packed array appears slightly larger.

But the list contains 1,000 references to the same integer object, zero.

It does not contain 1,000 separately allocated integer objects.

For a list containing many distinct integer objects, deep storage can be considerably larger than its shallow size.

This is an important example of how a poorly chosen measurement can lead to an incorrect engineering conclusion.

### **12.3 Illustrative deep-storage model**

Using the measured 28-byte size of a small integer object and an eight-byte reference slot:

\\[ S\_{\text{list}}(n) \approx56+8n+28n \\]

\\[ =56+36n \\]

For a packed eight-byte integer array:

\\[ S\_{\text{packed}}(n) \approx80+8n \\]

For one million distinct small integer objects:

| Representation                           | Estimated object storage |
| ---------------------------------------- | ------------------------ |
| Python list and distinct integer objects | 34.33 MiB                |
| Packed signed 64-bit array               | 7.63 MiB                 |

The approximate ratio is:

\\[ \frac{36}{8}=4.5 \\]

This model excludes allocator rounding, list over-allocation, integer sharing and larger integer representations.

It is a derived estimate, not an actual million-element deep-heap measurement.

### **12.4 Actual peak traced memory experiment**

Four kernels were measured using the same preallocated input list:

```python
values = list(range(n))
```

The kernels were:

```python
sum(values)
```

```python
[x for x in values if x % 2 == 0]
```

```python
sum(x for x in values if x % 2 == 0)
```

```python
array("q", (
    x for x in values
    if x % 2 == 0
))
```

The two filtering kernels materialize even values. The streaming filtered sum computes an aggregate without materializing the filtered sequence.

These are different output contracts, so the experiment demonstrates memory behavior rather than proving that one operation is a drop-in replacement for another.

List filterPacked filterStreaming filtered sumBuilt-in sum

0 B150K B300K B450K B600K B1,00010,000100,000

| Input size | Built-in sum | List filter | Streaming filtered sum | Packed filter |
| ---------- | ------------ | ----------- | ---------------------- | ------------- |
| 1,000      | 48 B         | 4,208 B     | 408 B                  | 4,544 B       |
| 10,000     | 48 B         | 41,872 B    | 408 B                  | 41,432 B      |
| 100,000    | 48 B         | 444,368 B   | 408 B                  | 419,168 B     |

Values are median peak traced-memory deltas from three executions.

The input list and its existing integer objects were allocated before tracing started.

Consequently, these measurements describe additional traced allocations during each operation, not total process memory.

### **12.5 Interpretation of the results**

At \\(n=100,000\\):

List filtering peak

# **433.95 KiB**

Packed filtering peak

# **409.34 KiB**

Streaming filtered sum

# **408 B**

Built-in sum

# **48 B**

The list filter requires approximately:

\\[ \frac{444368}{408} \approx1089 \\]

times the additional traced peak memory of the streaming filtered sum.

However, the list filter returns 50,000 selected values, whereas the streaming sum returns one aggregate.

The difference is largely explained by the output contract.

The packed filter saves relatively little additional memory compared with the list filter in this experiment because the list filter reuses references to existing integer objects. It does not allocate 50,000 new integer objects.

If the source integers were newly generated rather than already retained in a list, the comparison could be substantially different.

### **12.6 Actual execution-time measurements**

Timing was performed separately from memory tracing.

Built-in sumList filterStreaming filtered sumPacked filter

0 ms3 ms6 ms9 ms12 ms1,00010,000100,000

| Input size | Built-in sum | List filter | Streaming filtered sum | Packed filter |
| ---------- | ------------ | ----------- | ---------------------- | ------------- |
| 1,000      | 0.0039 ms    | 0.0347 ms   | 0.0344 ms              | 0.0476 ms     |
| 10,000     | 0.0284 ms    | 0.3710 ms   | 0.7695 ms              | 0.4588 ms     |
| 100,000    | 0.4078 ms    | 7.8431 ms   | 9.5173 ms              | 10.1329 ms    |

All four algorithms perform linear traversal under bounded element-operation assumptions.

Their execution times differ because of:

- Python interpreter overhead.
- Predicate evaluation.
- Generator execution.
- Collection resizing.
- Conversion to packed numeric representation.
- Runtime-level implementation of built-in operations.

The built-in sum also performs less logical work because it does not evaluate the even-value predicate.

### **12.7 Raw experimental samples**

**Peak traced-memory samples, bytes**

| n       | Kernel      | Three samples             |
| ------- | ----------- | ------------------------- |
| 1,000   | Sum         | 48, 48, 48                |
| 1,000   | List filter | 4,208, 4,208, 4,208       |
| 1,000   | Streaming   | 408, 408, 1,548           |
| 1,000   | Packed      | 4,544, 4,544, 4,544       |
| 10,000  | Sum         | 48, 48, 48                |
| 10,000  | List filter | 41,872, 41,872, 41,872    |
| 10,000  | Streaming   | 408, 408, 408             |
| 10,000  | Packed      | 41,432, 41,432, 41,432    |
| 100,000 | Sum         | 48, 48, 48                |
| 100,000 | List filter | 444,368, 444,368, 444,368 |
| 100,000 | Streaming   | 408, 408, 408             |
| 100,000 | Packed      | 419,168, 419,168, 419,168 |

**Elapsed-time samples, milliseconds**

| n       | Kernel      | Three samples            |
| ------- | ----------- | ------------------------ |
| 1,000   | Sum         | 0.0094, 0.0039, 0.0036   |
| 1,000   | List filter | 0.0547, 0.0347, 0.0343   |
| 1,000   | Streaming   | 0.0357, 0.0343, 0.0344   |
| 1,000   | Packed      | 0.0476, 0.0450, 0.1668   |
| 10,000  | Sum         | 0.0284, 0.0283, 0.0291   |
| 10,000  | List filter | 0.3710, 0.5022, 0.3303   |
| 10,000  | Streaming   | 0.7695, 0.3405, 3.0512   |
| 10,000  | Packed      | 0.4588, 1.1291, 0.4319   |
| 100,000 | Sum         | 0.4078, 0.3809, 0.4540   |
| 100,000 | List filter | 9.1857, 7.8431, 7.6049   |
| 100,000 | Streaming   | 9.5173, 9.6533, 6.1706   |
| 100,000 | Packed      | 8.6803, 13.3684, 10.1329 |

A total of 36 memory samples and 36 timing samples were collected.

The timing variability, particularly for the generator experiment, limits the reliability of precise runtime comparisons.

### **12.8 Reproduce the actual executed experiment**

The following code reproduces the compact kernels used in the measurements.

```python

import array
import platform
import statistics
import sys
import time
import tracemalloc


print(sys.version)
print(platform.machine())


objects = [
    0,
    2 ** 100,
    [],
    [0] * 1000,
    array.array("q", [0]) * 1000
]


for obj in objects:

    print(
        type(obj).__name__,
        sys.getsizeof(obj)
    )


for n in (1000, 10000, 100000):

    values = list(range(n))

    operations = [
        (
            "sum",
            lambda: sum(values)
        ),
        (
            "copy",
            lambda: [
                x for x in values
                if x % 2 == 0
            ]
        ),
        (
            "stream",
            lambda: sum(
                x for x in values
                if x % 2 == 0
            )
        ),
        (
            "packed",
            lambda: array.array(
                "q",
                (
                    x for x in values
                    if x % 2 == 0
                )
            )
        )
    ]

    for name, operation in operations:

        peaks = []
        times = []

        for _ in range(3):

            tracemalloc.start()

            baseline = (
                tracemalloc
                .get_traced_memory()[0]
            )

            result = operation()

            current, peak = (
                tracemalloc
                .get_traced_memory()
            )

            tracemalloc.stop()

            peaks.append(
                peak - baseline
            )

            del result

            start = time.perf_counter_ns()

            result = operation()

            elapsed = (
                time.perf_counter_ns() - start
            )

            times.append(
                round(
                    elapsed / 1_000_000,
                    4
                )
            )

            del result

        print({
            "n": n,
            "algorithm": name,
            "peak_samples_bytes": peaks,
            "median_peak_bytes":
                statistics.median(peaks),
            "time_samples_ms": times,
            "median_time_ms":
                statistics.median(times)
        })

```

### **12.9 Actual deterministic compaction validation**

I also executed exhaustive finite-domain validation of the in-place compaction kernel.

The tested domain was:

\\[ n\in\\{0,1,\ldots,7\\} \\]

\\[ A[i]\in\\{-1,0,1\\} \\]

The number of distinct sequences is:

\\[ \sum\_{n=0}^{7}3^n \\]

\\[ =\frac{3^8-1}{3-1} \\]

\\[ =3280 \\]

Validated input sequences

# **3,280**

Assertion failures

# **0**

Actual executed validation kernel:

```python
from itertools import product

cases = 0

for n in range(8):

    for original in product(
        range(-1, 2),
        repeat=n
    ):

        values = list(original)

        write = 0

        for value in values:

            if value > 0:

                values[write] = value

                write += 1

        expected = [
            value
            for value in original
            if value > 0
        ]

        assert values[:write] == expected

        cases += 1

print("Validated:", cases)
```

Actual output:

```plaintext
Validated: 3280
```

This validates the compact compaction kernel against an independent filtering expression across the complete selected finite domain.

It does not establish that every expanded C# and Python listing in this lesson has been executed.

### **12.10 Copy-versus-in-place memory experiment**

The following additional experiment is provided for reproduction.

It is important to prepare the mutable input outside the measured interval. Otherwise, the input clone would incorrectly be attributed to the in-place algorithm.

```python
import tracemalloc

original = list(range(-50_000, 50_000))

mutable = original.copy()

tracemalloc.start()

valid_length = compact_positive(mutable)

current, peak = (
    tracemalloc.get_traced_memory()
)

tracemalloc.stop()

print("Valid length:", valid_length)
print("Current traced bytes:", current)
print("Peak traced bytes:", peak)
```

For copy filtering:

```python
tracemalloc.start()

result = filter_copy(original)

current, peak = (
    tracemalloc.get_traced_memory()
)

tracemalloc.stop()

print("Result length:", len(result))
print("Current traced bytes:", current)
print("Peak traced bytes:", peak)
```

Both operations produce 49,999 selected values logically.

The first modifies an existing list and returns a prefix length. The second allocates a separate result list.

This particular memory experiment was not executed during the lesson.

### **12.11 Optimization hierarchy**

Memory optimization should generally begin with algorithm and representation decisions before allocator-level tuning.

01

**Eliminate unnecessary materialization**

Stream aggregates instead of constructing unused collections.

02

**Choose a compact representation**

Use packed values, bitsets or column-oriented buffers.

03

**Reduce simultaneous liveness**

Release intermediate data when it is no longer needed.

04

**Reuse existing storage**

Use in-place operations and bounded reusable buffers.

05

**Reduce allocation traffic**

Avoid boxing, repeated resizing and temporary objects.

06

**Tune runtime memory behavior**

Investigate garbage collection, pooling and fragmentation.

An unnecessary quadratic output collection cannot be rescued merely by choosing a faster allocator.

## **13 — Problem-solving patterns and algorithm selection**

### **13.1 Recognizing memory complexity patterns**

| Code or design pattern                      | Typical auxiliary storage     |
| ------------------------------------------- | ----------------------------- |
| Fixed number of bounded counters            | \\(\Theta(1)\\)               |
| One temporary array of length \\(n\\)       | \\(\Theta(n)\\)               |
| Dense matrix                                | \\(\Theta(n^2)\\)             |
| Recursive halving with fixed-size frames    | \\(\Theta(\log n)\\)          |
| Recursive linear traversal                  | \\(\Theta(n)\\)               |
| Recursive copying of shrinking suffixes     | Potentially \\(\Theta(n^2)\\) |
| Hash table containing all distinct elements | \\(O(n)\\)                    |
| Fixed-capacity sliding window               | \\(O(k)\\)                    |
| Lazy enumeration of pairs                   | \\(O(1)\\) words              |
| Materialized enumeration of pairs           | \\(\Theta(n^2)\\) output      |
| Bitmask for \\(n\\) positions               | \\(\Theta(n)\\) bits          |

### **13.2 Nested loops do not imply quadratic space**

Consider:

```python
for i in range(n):

    for j in range(n):

        process(i, j)
```

If `process` uses bounded working storage and does not retain results:

\\[ T(n)\in\Theta(n^2) \\]

\\[ S\_{\text{auxiliary}}(n)\in\Theta(1) \\]

Now change the implementation:

```python
pairs = []

for i in range(n):

    for j in range(n):

        pairs.append((i, j))
```

The time complexity remains quadratic, but the materialized output requires:

\\[ \Theta(n^2) \\]

storage units.

The key question is not how many operations execute, but how much state remains simultaneously live.

### **13.3 Memoization versus recomputation**

Consider naive Fibonacci recursion:

```python
def fib(n):

    if n <= 1:
        return n

    return fib(n - 1) + fib(n - 2)
```

Under unit-cost arithmetic:

\\[ T(n)\in\Theta(\varphi^n) \\]

where:

\\[ \varphi=\frac{1+\sqrt5}{2} \\]

The recursion depth is linear.

Memoization:

```python
from functools import cache


@cache
def fib(n):

    if n <= 1:
        return n

    return fib(n - 1) + fib(n - 2)
```

reduces repeated subproblem computation.

Under unit-cost arithmetic:

\\[ T(n)\in\Theta(n) \\]

The cache retains linear entries.

But Fibonacci integers grow in bit length:

\\[ \log_2F_n\in\Theta(n) \\]

Storing all Fibonacci values through \\(F_n\\) requires:

\\[ \sum\_{i=1}^{n}\Theta(i) = \Theta(n^2) \\]

bits of numeric payload.

An iterative implementation retains only a constant number of Fibonacci values:

```python
def fib_iterative(n):

    if n < 0:
        raise ValueError("Negative input")

    a, b = 0, 1

    for _ in range(n):

        a, b = b, a + b

    return a
```

Its numeric working state requires:

\\[ \Theta(n) \\]

bits near termination.

This is another reason to distinguish constant object count from constant bit-space.

### **13.4 Bitsets versus Boolean collections**

A Boolean state array of length \\(n\\) may use one byte or one reference slot per state.

A packed bitset requires approximately:

\\[ \left\lceil\frac n8\right\rceil \\]

bytes of logical payload.

For one hundred million Boolean states:

| Representation             | Idealized payload |
| -------------------------- | ----------------- |
| Packed bits                | 11.92 MiB         |
| One-byte Boolean values    | 95.37 MiB         |
| Eight-byte reference slots | 762.94 MiB        |

The logical space complexity remains:

\\[ \Theta(n)\text{ bits} \\]

for fixed-size Boolean representations, but physical constants differ dramatically.

### **13.5 Algorithm selection flow**

Define input and outputcontractNeed materialized output?Consider streaming oraggregationMay input be modified?Consider in-placetransformationAllocate separate outputAnalyze retained stateWorking set fits budget?Batch compress partition orspillAnalyze allocation trafficValidate ownership andcorrectnessMeasure runtime memoryand latencyNoYesYesNoNoYes

### **13.6 Common memory defects**

| Defect                                  | Consequence                                |
| --------------------------------------- | ------------------------------------------ |
| Retaining unused suffix references      | Logically discarded objects remain live    |
| Unbounded memoization cache             | Long-term memory growth                    |
| Recursive slicing                       | Excessive copying and stack depth          |
| Materializing unnecessary intermediates | Increased peak memory                      |
| Returning pooled storage prematurely    | Invalid ownership and possible corruption  |
| Reading unused buffer capacity          | Stale or uninitialized data                |
| Keeping tiny views of large buffers     | Unexpected backing-storage retention       |
| Boxing large collections of values      | Additional objects and allocation pressure |
| Treating shallow size as deep size      | Incorrect capacity estimates               |
| Ignoring concurrent working sets        | Process memory exhaustion                  |

## **14 — Guided LeetCode solutions**

No LeetCode assignments are included.

This lesson remains focused on the mathematical and engineering foundations of memory consumption.

The techniques introduced here will later support array manipulation, two-pointer algorithms, sliding windows, recursion, sorting, dynamic programming, graph traversal and space-optimized algorithm design.

## **15 — Practical engineering laboratories and applications**

### **Laboratory 1 — Enterprise banking batch memory capacity**

#### **15.1 Business scenario**

A banking transaction-processing service receives a batch of ten million records.

Assume a packed logical transaction representation:

| Field           | Size     |
| --------------- | -------- |
| Transaction ID  | 8 bytes  |
| Account ID      | 8 bytes  |
| Amount in cents | 8 bytes  |
| Timestamp       | 8 bytes  |
| Status          | 1 byte   |
| Currency code   | 2 bytes  |
| Logical payload | 35 bytes |

Under an illustrative aligned representation, the record occupies 40 bytes.

Input storage:

\\[ 10,000,000\times40 = 400,000,000\text{ bytes} \\]

Approximately:

\\[ 381.47\text{ MiB} \\]

If the service creates two full-size intermediate copies:

\\[ S\_{\text{payload}} = 3\times400,000,000 \\]

\\[ =1,200,000,000\text{ bytes} \\]

Approximately:

\\[ 1.118\text{ GiB} \\]

This excludes runtime overhead, object headers, queues, network buffers and concurrent requests.

#### **15.2 Interactive memory capacity calculator**

### **Banking batch memory planner**

Records per worker: 10,000,000Physical bytes per record: 40Additional full-size copies: 2Concurrent workers: 4Memory budget: 8 GiB

Input per worker

# **381.47 MiB**

Concurrent payload

# **4.47 GiB**

Memory budget consumed

**55.9%**

Remaining theoretical headroom: 3.53 GiB.Assumes independent full-size input batches and simultaneous copies for every worker. Excludes runtime and operating-system overhead.

#### **15.3 Concurrent memory model**

Let:

- \\(c\\): concurrent workers.
- \\(n\\): records per worker.
- \\(b\\): bytes per record.
- \\(m\\): number of additional full-size copies.
- \\(H\\): shared baseline process memory.

Then:

\\[ M\_{\text{peak}} \approx H+cn b(1+m) \\]

This formula assumes that every worker reaches its maximum working-set size simultaneously.

If workers share immutable input storage, that shared storage should be counted only once.

### **Laboratory 2 — Batch size engineering**

#### **15.4 Problem definition**

Suppose a reconciliation service has:

- Total input: 100 million records.
- Record size: 64 bytes.
- Batch size: 100,000 records.
- Three simultaneously live batch buffers.
- Eight concurrent workers.

Per-worker buffer memory:

\\[ 100000\times64\times3 \\]

\\[ =19,200,000\text{ bytes} \\]

Total concurrent buffer memory:

\\[ 8\times19,200,000 \\]

\\[ =153,600,000\text{ bytes} \\]

Approximately 146.48 MiB.

The full input payload would occupy approximately 5.96 GiB if materialized.

Batching permits processing the workload with much smaller working buffers, assuming the source and downstream operations are also incremental.

#### **15.5 Interactive batch-size calculator**

### **Bounded-memory batch processing**

Total records: 100,000,000Records per batch: 100,000Bytes per record: 64Live buffers per worker: 3Concurrent workers: 8

Total logical batches

# **1,000**

Peak modeled buffers

# **146.48 MiB**

Full input payload

## **5.96 GiB**

One batch payload

## **6.10 MiB**

#### **15.6 Deriving a safe batch-size bound**

Suppose:

- Memory budget: \\(M\\).
- Baseline and reserved headroom: \\(H\\).
- Concurrent workers: \\(c\\).
- Buffers per worker: \\(p\\).
- Bytes per record: \\(b\\).

The constraint is:

\\[ H+cpbk\le M \\]

Solving for batch size \\(k\\):

\\[ \boxed{ k\_{\max} = \left\lfloor \frac{M-H}{cpb} \right\rfloor } \\]

Example:

\\[ M=4\text{ GiB} \\]

\\[ H=1\text{ GiB} \\]

\\[ c=8,\quad p=3,\quad b=64 \\]

Then:

\\[ k\_{\max} = \left\lfloor \frac{3\times2^{30}}{8\times3\times64} \right\rfloor \\]

\\[ =2,097,152 \\]

records per batch.

This is a theoretical upper bound under the simplified model. Production batch sizes should also account for latency targets, queueing, variable record sizes, temporary allocations and measured memory distributions.

### **Laboratory 3 — Allocation amplification and garbage collection pressure**

#### **15.7 Fresh allocations versus reuse**

Suppose a payment-processing service processes 10,000 batches.

Each batch requires a 1 MiB temporary buffer.

Fresh allocation strategy:

\\[ A\_{\text{fresh}} = 10000\times1\text{ MiB} \\]

\\[ =9.765625\text{ GiB} \\]

Reusable-buffer strategy:

\\[ A\_{\text{reuse}}=1\text{ MiB} \\]

Peak logical buffer storage may be one MiB in both cases if batches are sequential and buffers do not overlap.

Fresh cumulative allocation

# **9.77 GiB**

Reusable cumulative allocation

# **1 MiB**

Fresh peak buffer storage

**1 MiB**

Reusable peak buffer storage

**1 MiB**

Equal modeled peak buffer storage, but a 10,000-fold difference in cumulative buffer payload allocation.

#### **15.8 Allocation-rate calculation**

If the fresh-buffer strategy allocates one MiB per batch and processes 2,000 batches per second:

\\[ R\_{\text{allocation}} = 2000\times1\text{ MiB/s} \\]

\\[ =2000\text{ MiB/s} \\]

Approximately:

\\[ 1.953\text{ GiB/s} \\]

This allocation rate can be significant even when the retained application state is small.

A high allocation rate may increase allocator CPU consumption and garbage collection frequency.

Actual GC behavior depends on object sizes, survival rates, heap configuration and runtime policy.

### **Laboratory 4 — Memory-efficient fraud-rule state**

#### **15.9 Dense Boolean state**

Suppose an offline fraud-processing engine tracks whether each of 100 million densely numbered records has been inspected.

Using a packed bitset:

\\[ S= \left\lceil\frac{100000000}{8}\right\rceil \\]

\\[ =12,500,000\text{ bytes} \\]

Approximately 11.92 MiB.

Using an eight-byte reference slot per Boolean state:

\\[ S=800,000,000\text{ bytes} \\]

Approximately 762.94 MiB.

The idealized payload ratio is:

\\[ \frac{8}{1/8}=64 \\]

#### **15.10 Standalone Python bitset**

```python
class BitSet:

    def __init__(self, size):

        if size < 0:
            raise ValueError("Negative size")

        self.size = size

        self.data = bytearray(
            (size + 7) // 8
        )

    def _validate(self, index):

        if not 0 <= index < self.size:
            raise IndexError(index)

    def set(self, index):

        self._validate(index)

        byte_index = index // 8

        bit_index = index % 8

        self.data[byte_index] |= (
            1 << bit_index
        )

    def clear(self, index):

        self._validate(index)

        byte_index = index // 8

        bit_index = index % 8

        self.data[byte_index] &= (
            255 ^ (1 << bit_index)
        )

    def contains(self, index):

        self._validate(index)

        byte_index = index // 8

        bit_index = index % 8

        return bool(
            self.data[byte_index]
            & (1 << bit_index)
        )


visited = BitSet(100)

visited.set(13)

assert visited.contains(13)

visited.clear(13)

assert not visited.contains(13)
```

#### **15.11 Standalone C# bitset**

```csharp
using System;

public sealed class PackedBitSet
{
    private readonly byte[] data;

    public int Length { get; }

    public PackedBitSet(int length)
    {
        if (length < 0)
            throw new ArgumentOutOfRangeException(
                nameof(length));

        Length = length;

        int bytes = checked(
            (int)(((long)length + 7) / 8));

        data = new byte[bytes];
    }

    private void Validate(int index)
    {
        if ((uint)index >= (uint)Length)
            throw new ArgumentOutOfRangeException(
                nameof(index));
    }

    public void Set(int index)
    {
        Validate(index);

        data[index / 8] |=
            (byte)(1 << (index % 8));
    }

    public void Clear(int index)
    {
        Validate(index);

        data[index / 8] &=
            (byte)(255 ^ (1 << (index % 8)));
    }

    public bool Contains(int index)
    {
        Validate(index);

        return (
            data[index / 8]
            & (1 << (index % 8))
        ) != 0;
    }
}
```

#### **15.12 Bitset memory mapping**

For index \\(i\\):

\\[ byteIndex=\left\lfloor\frac i8\right\rfloor \\]

\\[ bitIndex=i\bmod8 \\]

For index 13:

\\[ byteIndex=1 \\]

\\[ bitIndex=5 \\]

The set, clear and membership operations use constant word-level work.

Storage:

\\[ \Theta(n)\text{ bits} \\]

The implementations are not thread-safe. Concurrent writes to different bits within the same byte can interfere unless appropriately synchronized.

A dense bitset is also unsuitable for an extremely sparse identifier domain unless identifiers are first mapped into a compact index space.

### **Laboratory 5 — Streaming transaction file processing**

#### **15.13 Business scenario**

A transaction export contains one signed integer amount per line.

The requirement is to calculate:

- Record count.
- Positive transaction count.
- Positive total.
- Negative total.
- Net amount.

There is no requirement to return every individual transaction.

Therefore, full input materialization is unnecessary.

#### **15.14 Standalone Python implementation**

```python

from dataclasses import dataclass
from typing import Iterable


@dataclass(frozen=True)
class TransactionSummary:

    records: int

    positive_count: int

    positive_total: int

    negative_total: int

    net_total: int


def summarize(
    amounts: Iterable[int]
) -> TransactionSummary:

    records = 0

    positive_count = 0

    positive_total = 0

    negative_total = 0

    for amount in amounts:

        records += 1

        if amount > 0:

            positive_count += 1

            positive_total += amount

        elif amount < 0:

            negative_total += amount

    return TransactionSummary(
        records,
        positive_count,
        positive_total,
        negative_total,
        positive_total + negative_total
    )


def read_amounts(path):

    with open(
        path,
        encoding="utf-8"
    ) as source:

        for line_number, line in enumerate(
            source, start=1
        ):

            try:

                yield int(line.strip())

            except ValueError as error:

                raise ValueError(
                    f"Invalid amount at "
                    f"line {line_number}"
                ) from error


if __name__ == "__main__":

    result = summarize(
        [120, -30, 80, 0, -50, 200]
    )

    print(result)

    # For a real input file:
    # print(summarize(
    #     read_amounts("transactions.txt")
    # ))

```

Expected result:

```plaintext
TransactionSummary(
    records=6,
    positive_count=3,
    positive_total=400,
    negative_total=-80,
    net_total=320
)
```

#### **15.15 Standalone C# implementation**

```csharp

using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Numerics;

public readonly record struct TransactionSummary(
    BigInteger Records,
    BigInteger PositiveCount,
    BigInteger PositiveTotal,
    BigInteger NegativeTotal,
    BigInteger NetTotal
);

public static class TransactionProcessor
{
    public static TransactionSummary Summarize(
        IEnumerable<long> amounts)
    {
        BigInteger records = 0;
        BigInteger positiveCount = 0;
        BigInteger positiveTotal = 0;
        BigInteger negativeTotal = 0;

        foreach (long amount in amounts)
        {
            records++;

            if (amount > 0)
            {
                positiveCount++;
                positiveTotal += amount;
            }
            else if (amount < 0)
            {
                negativeTotal += amount;
            }
        }

        return new TransactionSummary(
            records,
            positiveCount,
            positiveTotal,
            negativeTotal,
            positiveTotal + negativeTotal);
    }

    public static IEnumerable<long> ReadAmounts(
        string path)
    {
        foreach (string line in File.ReadLines(path))
        {
            if (!long.TryParse(
                    line,
                    NumberStyles.Integer,
                    CultureInfo.InvariantCulture,
                    out long amount))
            {
                throw new FormatException(
                    "Invalid transaction amount.");
            }

            yield return amount;
        }
    }
}

public static class Program
{
    public static void Main()
    {
        var result =
            TransactionProcessor.Summarize(
                new long[]
                {
                    120, -30, 80,
                    0, -50, 200
                });

        Console.WriteLine(result);

        // For a real input file:
        //
        // Console.WriteLine(
        //     TransactionProcessor.Summarize(
        //         TransactionProcessor.ReadAmounts(
        //             "transactions.txt")));
    }
}

```

The streaming implementations retain a constant number of numeric accumulators.

With arbitrary-precision arithmetic, their numeric storage grows with the bit lengths of counts and sums.

For fixed-width input amounts and \\(n\\) records:

\\[ S\_{\text{numeric}}(n)\in O(\log n) \\]

bits, apart from fixed-width constants and runtime overhead.

End-to-end memory also includes the I/O buffer and the current record representation.

### **Laboratory 6 — Bounded queues and backpressure**

#### **15.16 Producer-consumer memory growth**

Consider a transaction-ingestion pipeline.

Transaction producerBounded queueProcessing workersDatabase or downstreamserviceCapacity reached

Suppose:

\\[ \lambda=50000 \\]

records arrive per second, while:

\\[ \mu=40000 \\]

records are processed per second.

Under a simplified fluid model:

\\[ Q(t)=Q(0)+(\lambda-\mu)t \\]

Starting with an empty queue:

\\[ Q(t)=10000t \\]

After one hour:

\\[ Q(3600)=36,000,000 \\]

records.

At 128 bytes per queued record:

\\[ M=36,000,000\times128 \\]

\\[ =4,608,000,000\text{ bytes} \\]

Approximately 4.29 GiB.

The algorithm processing each individual transaction might use constant auxiliary space, yet the complete system can exhaust memory because its queue grows without bound.

#### **15.17 Interactive queue growth model**

### **Transaction queue memory model**

Arrival rate: 50,000 records/sProcessing rate: 40,000 records/sQueued bytes per record: 128Elapsed time: 60 minutesBounded queue capacity: 100,000 records

Unbounded backlog

# **36,000,000**

Unbounded queue payload

# **4.29 GiB**

Bounded maximum payload

## **12.21 MiB**

Time to reach capacity

## **10.00 s**

Deterministic fluid model with constant rates and an initially empty queue. Real systems also experience bursts, scheduling delays and variable service times.

A bounded queue converts unbounded memory growth into an explicit capacity-management problem.

Once full, the system must choose a valid policy:

- Apply backpressure.
- Persist work durably elsewhere.
- Scale processing capacity.
- Reject or defer new work according to the business contract.

For banking workloads, silently dropping financial transactions is generally not an acceptable default.

### **Laboratory 7 — Prefix sums and memory budgets**

#### **15.18 Repeated balance-range queries**

Suppose a ledger contains ten million signed 64-bit transaction amounts.

A prefix-sum index using fixed-width eight-byte accumulators would require:

\\[ 8(n+1) \\]

bytes.

At \\(n=10^7\\):

\\[ 80,000,008\text{ bytes} \\]

Approximately 76.29 MiB.

However, a signed 64-bit accumulator may overflow even when every individual transaction amount fits into 64 bits.

Using 16-byte `Int128` accumulators in C# increases the logical prefix payload to approximately 152.59 MiB.

#### **15.19 Interactive time-space trade-off**

### **Prefix-sum index cost model**

Input records: 1,000,000Range queries: 1,000Accumulator representation

8-byte fixed-width value

16-byte fixed-width value

| Direct full-range query examinations | 1,000,000,000 |
| ------------------------------------ | ------------- |
| Prefix construction additions        | 1,000,000     |
| Prefix query subtractions            | 1,000         |
| Additional index payload             | 15.26 MiB     |

Direct-query model assumes every query covers the full input. Real benefits depend on range lengths, update frequency and arithmetic costs.

This laboratory demonstrates the central time-space trade-off: an additional linear-size index can eliminate repeated linear scans.

## **16 — Technical summary, official references and next lesson**

### **16.1 Mathematical formula reference**

| Concept                            | Formula                                |
| ---------------------------------- | -------------------------------------- |
| Fixed-width array payload          | \\(nb\\)                               |
| Aligned representation size        | \\(a\lceil x/a\rceil\\)                |
| Dense matrix payload               | \\(bn^2\\)                             |
| Peak live memory                   | \\(\max_t L(t)\\)                      |
| Cumulative allocation              | \\(\sum_i a_i\\)                       |
| Allocation rate                    | Allocated bytes / elapsed time         |
| Allocation amplification           | Allocated bytes / useful payload bytes |
| Integer bit length                 | \\(\lfloor\log_2x\rfloor+1\\)          |
| Exact sum accumulator              | \\(O(B+\log n)\\) bits                 |
| Recursive stack space              | \\(\Theta(d)\\) for bounded frames     |
| Doubling-array cumulative capacity | \\(2C-1\\)                             |
| Last doubling-resize overlap       | \\(3C/2\\)                             |
| Recursive suffix copying           | \\(n(n-1)/2\\) reference slots         |
| Packed bitset payload              | \\(\lceil n/8\rceil\\) bytes           |
| Batch count                        | \\(\lceil n/b\rceil\\)                 |
| Concurrent batch buffers           | \\(cpbk\\) bytes                       |
| Maximum modeled batch size         | \\(\lfloor(M-H)/(cpb)\rfloor\\)        |
| Fluid queue growth                 | \\(\max(0,\lambda-\mu)t\\)             |

### **16.2 Space complexity reference**

| Algorithm or data structure           | Typical storage requirement    |
| ------------------------------------- | ------------------------------ |
| Iterative fixed-width aggregation     | \\(\Theta(1)\\) auxiliary      |
| Linear search                         | \\(\Theta(1)\\) auxiliary      |
| Iterative binary search               | \\(\Theta(1)\\) auxiliary      |
| Recursive binary search               | \\(\Theta(\log n)\\) auxiliary |
| In-place stable compaction            | \\(\Theta(1)\\) auxiliary      |
| Copy filtering                        | \\(\Theta(k)\\) output payload |
| Prefix-sum index                      | \\(\Theta(n)\\)                |
| Hash table                            | \\(O(n)\\)                     |
| Dense adjacency matrix                | \\(\Theta(n^2)\\)              |
| Adjacency list                        | \\(\Theta(V+E)\\)              |
| Standard buffered merge sort          | \\(\Theta(n)\\) auxiliary      |
| Recursive tree traversal              | \\(O(h)\\) stack frames        |
| Materialized subset selection vectors | \\(\Theta(n2^n)\\) output      |
| Packed Boolean state                  | \\(\Theta(n)\\) bits           |

### **16.3 Memory metric reference**

**Algorithmic memory**

Describes the mathematical storage requirements of an algorithm under a defined computational model.

\\(S(n)\in\Theta(n)\\)

**Allocation traffic**

Describes how much memory is allocated throughout execution, including objects that are subsequently released.

\\(A=\sum_i a_i\\)

**Peak live memory**

Describes the maximum simultaneously live storage.

\\(S\_{\mathrm{peak}}=\max_t L(t)\\)

**Retained memory**

Describes storage kept alive by reachable objects, references, caches, views and other ownership relationships.

**Runtime heap and process memory**

Describes runtime-managed regions, committed pages, native allocations, resident pages and other system-level memory metrics.

A complete memory investigation frequently requires measurements at all five levels.

### **16.4 Common misconceptions**

| Misconception                                       | Correct interpretation                                                    |
| --------------------------------------------------- | ------------------------------------------------------------------------- |
| One variable means constant space                   | The variable's representation may grow                                    |
| Big-O describes exact bytes                         | It describes asymptotic growth                                            |
| In-place means zero allocations                     | It means bounded additional working storage under the stated convention   |
| Nested loops require quadratic memory               | They may reuse constant working state                                     |
| Exponential time implies exponential space          | Time and space are independent resources                                  |
| Recursion space equals total calls                  | Maximum simultaneously active calls matter                                |
| Every local variable is stored on the stack         | Compilers and runtimes determine physical placement                       |
| Every value type is stored on the stack             | Value types can be embedded in heap objects                               |
| Every reference type variable is stored on the heap | References themselves can reside in registers, stack locations or objects |
| `sys.getsizeof` measures an entire object graph     | It generally reports shallow size                                         |
| `tracemalloc` measures process RSS                  | It measures supported traced allocations                                  |
| GC allocation counters measure peak memory          | They measure allocation traffic                                           |
| Garbage collection immediately reduces RSS          | Reclaimed memory may remain reserved by the allocator                     |
| Pooling always reduces memory usage                 | It may reduce allocation traffic while increasing retention               |
| A view owns only its visible bytes                  | It may retain a much larger backing allocation                            |
| Generators always use constant memory               | They may retain inputs or buffered state                                  |
| Streaming guarantees bounded process memory         | Every stage, queue and consumer must respect the memory budget            |

### **16.5 Actual execution evidence and limitations**

| Item                                   | Status                                          |
| -------------------------------------- | ----------------------------------------------- |
| Python runtime inspection              | CPython 3.13.5, x86-64                          |
| Shallow object-size measurements       | Five objects measured                           |
| Peak traced-memory experiments         | 36 actual samples                               |
| Execution-time experiments             | 36 actual samples                               |
| Exhaustive compaction validation       | 3,280 input sequences passed                    |
| Compaction assertion failures          | Zero                                            |
| Expanded Python implementation         | Not separately executed in full                 |
| C# implementations                     | Not compiled or executed                        |
| BenchmarkDotNet experiment             | Reproducible example provided; not executed     |
| Copy-versus-in-place memory comparison | Reproducible experiment provided; not executed  |
| Runtime source-code audit              | Pinned references provided; not freshly audited |
| Enterprise banking laboratories        | Synthetic educational models                    |
| Benchmark stability                    | Timing variability observed                     |

The .NET SDK was unavailable, preventing actual C# allocation measurements.

I selected the standalone algorithms, synthetic banking fixtures, illustrative object layouts, batch sizes and experimental input domains as lesson-local engineering decisions. The physical layout estimates should be verified against the target runtime before being used for production capacity planning.

The measured Python results describe the executed compact kernels and should not be interpreted as full-process memory measurements.

### **16.6 Official documentation and academic references**

| Reference                                                                                                                                                           | Technical coverage                    |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [MIT 6.006 — Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)                          | Algorithmic resource analysis         |
| [MIT 6.046J — Design and Analysis of Algorithms](https://ocw.mit.edu/courses/6-046j-design-and-analysis-of-algorithms-spring-2015/?utm_source=chatgpt.com)          | Advanced algorithm analysis           |
| [Microsoft — Fundamentals of garbage collection](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/fundamentals?utm_source=chatgpt.com)          | Managed heap and generational GC      |
| [Microsoft — Large Object Heap](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/large-object-heap?utm_source=chatgpt.com)                      | Large-object allocation behavior      |
| [Microsoft — Memory and Span usage guidelines](https://learn.microsoft.com/en-us/dotnet/standard/memory-and-spans/memory-t-usage-guidelines?utm_source=chatgpt.com) | Ownership, memory views and lifetimes |
| [Microsoft — ArrayPool](https://learn.microsoft.com/en-us/dotnet/api/system.buffers.arraypool-1?utm_source=chatgpt.com)                                             | Array reuse                           |
| [Microsoft — GC.GetAllocatedBytesForCurrentThread](https://learn.microsoft.com/en-us/dotnet/api/system.gc.getallocatedbytesforcurrentthread?utm_source=chatgpt.com) | Managed allocation accounting         |
| [Microsoft — stackalloc](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/operators/stackalloc?utm_source=chatgpt.com)                            | Stack allocation                      |
| [Microsoft — Boxing and unboxing](https://learn.microsoft.com/en-us/dotnet/csharp/programming-guide/types/boxing-and-unboxing?utm_source=chatgpt.com)               | Value-type object conversion          |
| [Python — tracemalloc](https://docs.python.org/3/library/tracemalloc.html?utm_source=chatgpt.com)                                                                   | Allocation tracing                    |
| [Python — sys.getsizeof](https://docs.python.org/3/library/sys.html?utm_source=chatgpt.com#sys.getsizeof)                                                           | Shallow object size                   |
| [Python — gc](https://docs.python.org/3/library/gc.html?utm_source=chatgpt.com)                                                                                     | Garbage collection                    |
| [Python — Memory management](https://docs.python.org/3/c-api/memory.html?utm_source=chatgpt.com)                                                                    | CPython allocator architecture        |
| [Python — array](https://docs.python.org/3/library/array.html?utm_source=chatgpt.com)                                                                               | Packed numeric storage                |
| [Python — memoryview](https://docs.python.org/3/library/stdtypes.html?utm_source=chatgpt.com#memory-views)                                                          | Shared buffer views                   |
| [BenchmarkDotNet — Diagnosers](https://benchmarkdotnet.org/articles/configs/diagnosers.html?utm_source=chatgpt.com)                                                 | Managed allocation diagnostics        |
| [Algorithms — tamnd](https://brain.tamnd.com/programming/algorithms/?utm_source=chatgpt.com)                                                                        | Supplementary algorithm reference     |

### **16.7 Recommended textbooks**

| Book                                           | Authors                          | Relevant topics                                        |
| ---------------------------------------------- | -------------------------------- | ------------------------------------------------------ |
| *Introduction to Algorithms*                   | Cormen, Leiserson, Rivest, Stein | Algorithmic time and space analysis                    |
| *Computer Systems: A Programmer's Perspective* | Bryant, O'Hallaron               | Memory hierarchy, virtual memory, allocation           |
| *The Garbage Collection Handbook*              | Jones, Hosking, Moss             | Garbage collection algorithms and memory management    |
| *The Art of Computer Programming*              | Donald Knuth                     | Mathematical resource analysis and data representation |
| *Designing Data-Intensive Applications*        | Martin Kleppmann                 | Storage, buffering and data-intensive architectures    |

### **16.8 Central engineering principles**

The most important conclusions from Lesson 012 are:

**First, count storage rather than variables.**

An integer, collection, cache or object graph can grow even when the number of named variables remains constant.

**Second, analyze memory lifetimes.**

Peak memory depends on which allocations coexist, not merely how many allocations occur.

**Third, separate logical and physical resource consumption.**

Two algorithms with identical asymptotic space complexity may have significantly different memory footprints because of object headers, references, alignment, padding and representation choices.

**Fourth, preserve correctness and ownership.**

In-place transformations, memory views and pooled buffers reduce copying only when their mutation and lifetime contracts are respected.

**Fifth, analyze the entire processing pipeline.**

A constant-space algorithm can still operate inside an unbounded-memory system if queues, caches, input sources or downstream consumers retain data indefinitely.

**Finally, measure the appropriate metric.**

Allocation traffic, peak live memory, retained memory, managed heap size and process RSS answer different engineering questions.

# **Next lesson**

## **Lesson 013 — Best-Case, Worst-Case & Average-Case Analysis**

The proposed next lesson will deepen our analysis of how algorithm resource consumption depends on input characteristics and probability distributions.

I have not independently reconfirmed the canonical Lesson 013 title from the latest roadmap during this turn. The following prompt therefore uses a proposed title and requests confirmation before proceeding.

### **Upcoming technical coverage**

| Area                     | Topics                                                      |
| ------------------------ | ----------------------------------------------------------- |
| Formal analysis          | Best-case, worst-case and average-case cost functions       |
| Input domains            | Input size, instance sets and input distributions           |
| Probability              | Random variables, expectation and conditional probability   |
| Mathematical analysis    | Indicator variables and linearity of expectation            |
| Distribution sensitivity | Uniform, skewed, sorted and adversarial inputs              |
| Searching                | Successful and unsuccessful search costs                    |
| Sorting                  | Input-order sensitivity and inversion counts                |
| Randomized algorithms    | Expected time and worst-case expected time                  |
| Engineering analysis     | Workload-weighted costs and tail behavior                   |
| Performance experiments  | Controlled input generators and reproducible benchmarks     |
| Banking applications     | Transaction skew, hot accounts and reconciliation workloads |

### **Reusable Lesson 013 prompt**

Start Lesson 013 — Best-Case, Worst-Case & Average-Case Analysis.

Confirm the canonical Lesson 013 title and scope from our updated DSA Engineering Master Roadmap before proceeding.

Continue Phase 02 — Discrete Mathematics & Complexity Analysis. Follow our established 16-section lesson standard.

Teach me in full technical detail, including input-instance cost functions, best-case analysis, worst-case analysis, average-case analysis, formal minimum and maximum cost functions, probability distributions, random variables, mathematical expectation, conditional expectation, indicator variables, linearity of expectation, uniform and nonuniform distributions, successful and unsuccessful search, input-order sensitivity, inversion counts, adaptive algorithms, adversarial inputs, randomized algorithms, expected running time, worst-case expected running time, workload-weighted analysis, variance, percentiles and tail behavior.

Include mathematical derivations, formal proofs, internal execution diagrams, interactive visualizations, worked examples, standalone C# and Python implementations, exact operation-count instrumentation, deterministic software validation, controlled input generators, reproducible benchmarks, raw measurement samples and enterprise banking laboratories.

Distinguish theoretical complexity bounds, expected operation counts, measured execution times and production latency distributions.

No cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

&#x20;Copy promptStart Lesson 013&#x20;
